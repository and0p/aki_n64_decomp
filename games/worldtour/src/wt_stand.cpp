// wt_stand.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_stand.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800A06F8: health regeneration.
// - Op 0 restarts the slot's timer (s16 per slot at 0x800F0618).
// - Op 1 counts it, and every 60 ticks (90 while flags_lo 0x40000000, bleeding) adds the attribute record's
//   byte +1 (+2 while bleeding) to health (wrestler_add_health mode 1).
// Revenge: health_regen (0x800BF548).
// - The timer table is 0x800F0618.
// - The slow bit is flags_lo 0x40000000 (Revenge flags_hi 0x04).
// - The amounts are read as s8 (lb).
void health_regen(Wrestler *w, s16 op) {
    if (op == 0) {
        mem_w16(0x800F0618u + 2u * (u32)(s32)w->slot, 0);  // the slot's regen timer
        return;
    }
    if (op != 1)
        return;
    u32 timer_addr = 0x800F0618u + 2u * (u32)(s32)w->slot;
    mem_w16(timer_addr, (u16)(mem_s16(timer_addr) + 1));
    s16 interval;
    s8 amount;
    if (w->flags_lo & flags_lo::Bled) {  // bleeding (64-bit test: the flags_hi half masked with 0)
        interval = 90;
        amount = mem_s8(w->attrs + 2);  // attrs: the N64 address of the attribute record (header)
    } else {
        interval = 60;
        amount = mem_s8(w->attrs + 1);
    }
    timer_addr = 0x800F0618u + 2u * (u32)(s32)w->slot;  // re-read by the original
    if (mem_s16(timer_addr) < interval)
        return;
    mem_w16(timer_addr, 0);
    wrestler_add_health(w, (s16)amount, 1);
}

// N64 0x800A7EE4: state 0x01, standing. In order:
// - the head look and the debug spirit shortcut;
// - nothing until the fight has started;
// - the match-over exits;
// - the elimination / illegal-man / ring-out exits;
// - the turn toward the opponent, health and spirit upkeep, the special pose;
// - the walk and the standing inputs in order.
// Revenge: state_01_standing (0x8009DD60). Much smaller:
// - Debug (0x800F16E0 bit 0) with Start pressed: 15 spirit ticks (op 3) with flags_lo 0x1000, else spirit 100.
// - Nothing more until the match start flags 0x800F16C2 have bit 0x02 (fight).
// - Match over (g_match_flags 0x40): with flags_lo 0x80 the ring taunt 0x16, on the apron 0x55 (dir =
//   ring_zone), on the floor 0x62 (no return between them); else the turn (flags_lo 0x14) and walk_step.
// - flags_lo 0x100 (out of the match) sets 0x200; opponent_switch_nearest (Revenge opponent_switch_nearest).
// - Out and in the ring: 0x75 (eliminated, leave); elimination tag out: 0x76; stand_flags_update: 0x70;
//   ring-out rule 0x04 on the floor and not out: 0x62.
// - No input clearing, no over-the-top rule, no trip counter / runner slot, no tag_reach_flags_update;
//   spirit is spirit_update(w, 1) (Revenge spirit_update(w, o, 1)).
// - flags_lo 0x1000 without 0x2000: the special pose 0x17.
// - The input order is input_apron_dpad, input_apron_moves, climb, c-up (d-pad half); crowd weapon (high half);
//   then run, R, strike, grapple, L, c-up opponent, input_stick. No flip or tag handler here.
// The N64 reads some flags through g_cur_wrestler2 (0x800F1670), the second copy of g_cur_wrestler; the
// host keeps one pointer.
void state_01_standing() {
    g_cur_wrestler->flags_hi |= flags_hi::HeadLook;  // head look (flags_lo | 0)
    if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (g_cur_pressed & btn::Start)) {  // debug: Start
        if (g_cur_wrestler->flags_lo & flags_lo::Special) {  // special (the flag of the special pose below)
            for (u16 i = 0; i < 15; i++)
                spirit_update(g_cur_wrestler, 3);
        } else {
            g_cur_wrestler->spirit = 100;
        }
    }
    if (!(mem_u16(A_MATCH_START_FLAGS) & match_start_flags::FightStarted))  // match start flags: 0x02 fight
        return;
    if (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver) {  // winner decided
        if (g_cur_wrestler->flags_lo & flags_lo::WonFall) {  // (read through g_cur_wrestler2) won the fall
            if (g_cur_wrestler->flags_lo & flags_lo::InRing)  // in the ring
                wrestler_set_state_now(g_cur_wrestler, state::Taunt);  // 0x16 (state_16_taunt)
            if (g_cur_wrestler->flags_lo & flags_lo::OnApron) {  // on the apron
                g_cur_wrestler->dir = g_cur_wrestler->ring_zone;
                wrestler_set_state_now(g_cur_wrestler, state::ClimbOnto);  // 0x55 (state_55_climb_onto)
            }
            if (g_cur_wrestler->flags_lo & flags_lo::OnFloor)  // on the floor
                wrestler_set_state_now(g_cur_wrestler, state::WalkToClimb);  // 0x62 (state_62_walk_to_climb)
            return;
        }
        if (g_cur_wrestler->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))  // in the ring or on the floor
            // 0x800F072C: s32, the angle toward the opponent (Revenge's A_FACING_TO_OPPONENT)
            wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 341, 0x10000000ull);
        walk_step(g_cur_wrestler, g_cur_opponent, 0, 0, mem_f32(A_OPP_DISTANCE));
        return;
    }
    if (g_cur_wrestler->flags_lo & flags_lo::Out)  // (g_cur_wrestler2) out of the match
        g_cur_wrestler->flags_lo |= flags_lo::OutSettled;  // (g_cur_wrestler2)
    if (opponent_switch_nearest(g_cur_wrestler, g_cur_buttons, g_cur_pressed))
        return;
    if ((g_cur_wrestler->flags_lo & flags_lo::Out) && (g_cur_wrestler->flags_lo & flags_lo::InRing)) {  // out (g_cur_wrestler2), in the ring
        wrestler_set_state_now(g_cur_wrestler, state::EliminatedLeaveRing);  // 0x75 (state_75_eliminated_leave_ring)
        return;
    }
    // A team match (0x200), tag rules on (not 0x40), elimination (0x80), and out of the match (g_cur_wrestler2)
    if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && !(mem_u16(A_MATCH_RULES) & match_rules::NoTag) &&
        (mem_u16(A_MATCH_RULES) & match_rules::EliminationTag) && (g_cur_wrestler->flags_lo & flags_lo::Out)) {
        wrestler_set_state_now(g_cur_wrestler, state::EliminatedCollapse);  // 0x76 (state_76_eliminated_collapse)
        return;
    }
    if (stand_flags_update(g_cur_wrestler)) {
        wrestler_set_state_now(g_cur_wrestler, state::IllegalManReturn);  // 0x70 (state_70_illegal_man_return)
        return;
    }
    // Rule 0x04, on the floor, not out of the match (g_cur_wrestler2)
    if ((mem_u16(A_MATCH_RULES) & match_rules::InRingOnly) && (g_cur_wrestler->flags_lo & flags_lo::OnFloor) &&
        !(g_cur_wrestler->flags_lo & flags_lo::Out)) {
        wrestler_set_state_now(g_cur_wrestler, state::WalkToClimb);  // 0x62 (state_62_walk_to_climb)
        return;
    }
    if (g_cur_wrestler->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))  // in the ring or on the floor
        // 0x800F072C: s32, the angle toward the opponent (Revenge's A_FACING_TO_OPPONENT)
        wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 341, 0x10000000ull);
    g_cur_wrestler->down_count = 0;
    health_regen(g_cur_wrestler, 1);
    spirit_update(g_cur_wrestler, 1);
    // flags_lo 0x1000 without 0x2000 (one load of flags_lo for both tests)
    if ((g_cur_wrestler->flags_lo & flags_lo::Special) && !(g_cur_wrestler->flags_lo & flags_lo::SpecialPosed)) {
        wrestler_set_state_now(g_cur_wrestler, state::SpecialPose);  // 0x17 (state_17_special_pose)
        return;
    }
    // walk_step's result as a word: the low half is the d-pad gate, the high half the crowd-weapon gate.
    u32 walk_gates = walk_step(g_cur_wrestler, g_cur_opponent, g_cur_buttons, 0, mem_f32(A_OPP_DISTANCE));
    u16 gate = (u16)walk_gates;
    if (gate != 0) {
        if (input_apron_dpad(g_cur_wrestler, g_cur_buttons, gate, 1))
            return;
        if (input_apron_moves(g_cur_wrestler, g_cur_opponent, g_cur_buttons, g_cur_pressed, gate))
            return;
        if (input_climb_turnbuckle(g_cur_wrestler, g_cur_pressed, g_cur_buttons, gate))
            return;
        if (input_c_up(g_cur_wrestler, g_cur_buttons, g_cur_pressed, gate))
            return;
    }
    gate = (u16)(walk_gates >> 16);
    if (gate != 0) {
        if (input_crowd_weapon(g_cur_wrestler, g_cur_buttons, g_cur_pressed, gate))
            return;
    }
    // The f32 distance is passed in a3 (a GPR: it follows integer arguments)
    if (input_run(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE)))
        return;
    if (input_r(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE)))
        return;
    // 0x800F0720: the RDRAM record of the opponent (dx, distance, dz, angle), by address
    if (input_strike(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
        return;
    if (input_grapple(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
        return;
    if (input_l(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
        return;
    if (input_cup_opponent(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
        return;
    input_stick(g_cur_wrestler, g_cur_far);
}

// N64 0x800AECE0: handler of state 0x55 (the second rope in/out state): calls its body.
// Revenge: state_61_climb_onto (0x800A4E84). No difference found.
void state_55_climb_onto() {
    state_55_climb_onto_body();
}

// N64 0x800B93F0: A pressed with a move to make between the ring and the floor (1 when it acted).
// Revenge: input_apron_moves (0x800DE9C0). Takes (w, o, held, pressed, dpad); A is tested only inside
// each case, and the moves differ:
// - Unless rule 0x04: vec_xz_dist_angle from w's joint 1 to o's (always called); with A, w in the ring and
//   o on the floor: dir = dpad_to_side_any(w, dpad), and if the side's angle (0x800E7030 by dir) is within
//   512 of the angle to o: state 0x58, weapon_drop (no trait test in either game).
// - Unless rule 0x04, with A, w on the apron, header trait 0x10000 and the held d-pad toward the floor
//   (0x800E7070 by ring_zone): state 0x59 (Revenge needs o on the floor and trait 0x100000).
// - With A, w on the apron, trait 0x100000, the d-pad bits toward the ring (0x800E7078 by ring_zone) and
//   wrestler_may_act: state 0x5B (Revenge needs o in the ring, trait 0x2000000).
// - No downed-opponent case (Revenge's 0x65).
s32 input_apron_moves(Wrestler *w, Wrestler *o, u16 held, u16 pressed, u16 dpad) {
    if (!(mem_u16(A_MATCH_RULES) & match_rules::InRingOnly)) {  // rule 0x04 off
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } toward;  // sp+36: vec_xz_dist_angle's out record
        vec_xz_dist_angle(&w->point_120, &o->point_120, &toward);
        if (pressed & btn::A) {
            // 64-bit flag tests throughout: the flags_hi halves are masked with 0.
            if ((w->flags_lo & flags_lo::InRing) && (o->flags_lo & flags_lo::OnFloor)) {  // w in the ring, o on the floor
                w->dir = dpad_to_side_any(w, dpad);
                // s32 per side at 0x800E7030: the side's angle (Revenge's A_SIDE_ANGLES)
                if (abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), toward.angle)) < 513) {
                    wrestler_set_state_now(w, state::RopeTaunt);  // 0x58 (state_58_rope_taunt)
                    weapon_drop(w);
                    return 1;
                }
            }
            if ((w->flags_lo & flags_lo::OnApron) &&  // on the apron
                (mem_u32(w->attrs + 0x1C) & 0x10000) &&  // header traits
                // u16 per ring_zone at 0x800E7070: ? the d-pad toward the floor from that side
                (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->ring_zone) & held)) {
                wrestler_set_state_now(w, state::ApronDiveMove271);  // 0x59 (state_59_apron_dive_move271)
                return 1;
            }
        }
    }
    if ((pressed & btn::A) && (w->flags_lo & flags_lo::OnApron) &&  // on the apron
        (mem_u32(w->attrs + 0x1C) & 0x100000) &&  // header traits
        // u16 per ring_zone at 0x800E7078: ? the d-pad toward the ring from that side
        (mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)w->ring_zone) & dpad) &&
        wrestler_may_act(w)) {
        wrestler_set_state_now(w, state::ApronToRingMove);  // 0x5B (state_5B_apron_to_ring_move)
        return 1;
    }
    return 0;
}

// N64 0x800BAC04: L held from standing (1 when it acted). `toward` is the RDRAM record of the opponent at
// 0x800F0720 (distance at +4, angle to it at +0x0C).
// - The weapon dropped first; input_stir at the distance: ground_side |= 0x10.
// - Both in the ring, the opponent running (flags_lo 0x4000) whipped (flags86 0x20), its facing within 112
//   of the angle to it or 1936 or more off: the trip (0x18).
// - In the ring or on the floor: the grapple evade (0x53).
// Revenge: input_l (0x800E022C). weapon_drop once up front instead of per case; input_stir (with
// ground_side 0x10) where Revenge has cover_try; no dazed-opponent spin pair; no noncombatant test.
s32 input_l(Wrestler *w, Wrestler *o, u16 held, u32 toward) {
    if (!(held & btn::L))
        return 0;
    weapon_drop(w);
    if (input_stir(w, o, mem_f32(toward + 4))) {  // the f32 distance, passed in a2
        w->ground_side |= 0x10;
        return 1;
    }
    // 64-bit flag tests throughout: the flags_hi halves are masked with 0.
    if ((w->flags_lo & flags_lo::InRing) && (o->flags_lo & flags_lo::InRing) &&  // both in the ring
        (o->flags_lo & flags_lo::Running) &&  // running
        (o->flags86 & flags86::Whipped)) {  // whipped
        s32 facing_diff = abs_i(angle_diff(o->facing, mem_s32(toward + 0xC)));
        if (facing_diff < 113 || facing_diff >= 1936) {
            wrestler_set_state_now(w, state::DuckingRunner);  // 0x18 (state_18_ducking_runner)
            return 1;
        }
    }
    if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) {  // in the ring or on the floor
        wrestler_set_state_now(w, state::GrappleEvade);  // 0x53 (state_53_grapple_evade)
        return 1;
    }
    return 0;
}

// N64 0x800BB134: the last standing input: with the stick pushed (g_input_far) the weapon is dropped and
// the taunt (0x16) starts. 1 when it acted.
// Revenge: input_stick (0x800E06C0). No grapple-attempt branch (Revenge's move_allowed(w, o, 86) test);
// takes (w, far) only and always goes to the taunt.
s32 input_stick(Wrestler *w, s8 far) {
    if (far == 0)
        return 0;
    weapon_drop(w);
    wrestler_set_state_now(w, state::Taunt);  // 0x16 (state_16_taunt)
    return 1;
}

// N64 0x800D84A4: the crowd-weapon grab 0x6F, facing the side the d-pad gives. 1 when it acted.
// - Needs: on the floor, C-up, the d-pad toward the crowd barrier (the bit of 0x800E708E by dpad_dir8,
//   also held) and no weapon (flags_hi 0x2000 of g_cur_wrestler2).
// Revenge: input_crowd_weapon (0x800E2400).
// - The weapon test (g_cur_wrestler2's flags_hi 0x2000) replaces Revenge's d-pad 0x2800 test.
// - dir is dpad_to_side's result with no | 0x2000 on sides 1 / 3.
s32 input_crowd_weapon(Wrestler *w, u16 held, u16 pressed, u16 sides) {
    if (!(w->flags_lo & flags_lo::OnFloor))  // on the floor (flags_hi & 0 is tested too)
        return 0;
    if (!(pressed & btn::CUp))
        return 0;
    // holding a weapon; the original reads it through g_cur_wrestler2 (0x800F1670), not w
    if (g_cur_wrestler->flags_hi & flags_hi::HoldingWeapon)
        return 0;
    s16 dpad_dir = (s16)dpad_dir8(sides);
    // u16 per d-pad direction at 0x800E708E
    if (!(mem_u16(A_DPAD_BUTTONS + 2u * (u32)(s32)dpad_dir) & (held & sides)))
        return 0;
    w->dir = (s16)dpad_to_side(sides);
    wrestler_set_state_now(w, state::CrowdWeaponGrab);  // 0x6F (state_6F_crowd_weapon_grab)
    return 1;
}

// N64 0x800DD200: whether a wrestler may act.
// - Yes outside team matches (match type 0x200), with tag rules off (rule 0x40), for the legal man
//   (flags_lo 0x2) or while the partner's flags_hi (partner_flags[0]) has 0x800.
// - Otherwise yes only while a legal wrestler still in the match (not flags_lo 0x100) is on the floor
//   (flags_lo 0x10).
// Revenge: wrestler_may_act (0x800D8DF0). The partner test is the single bit 0x800 (Revenge 0x6000).
s32 wrestler_may_act(Wrestler *w) {
    if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag))  // not a team match
        return 1;
    if (mem_u16(A_MATCH_RULES) & match_rules::NoTag)  // tag rules off
        return 1;
    // 64-bit tests: the flags_hi / partner_flags[1] halves are masked with 0.
    if (w->flags_lo & flags_lo::Legal)  // legal
        return 1;
    if (w->partner_flags[0] & flags_hi::InHold)  // the partner's flags_hi
        return 1;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // empty slot
            continue;
        if (other->flags_lo & flags_lo::Out)  // out of the match
            continue;
        if (!(other->flags_lo & flags_lo::Legal))  // not legal
            continue;
        if (other->flags_lo & flags_lo::OnFloor)  // on the floor
            return 1;
    }
    return 0;
}

// N64 0x800A05E0: adds `delta` to health, capped at health_max and floored at 0.
// - Mode 0 keeps |delta| as the slot's last damage (g_last_damage).
// - Mode 2 clears it.
// - Any other mode neither.
// Revenge: wrestler_add_health (0x800BF338).
// - No run-in roll at 0 health, no hit flash on a loss.
// - The per-slot table is g_last_damage (0x800F0610).
void wrestler_add_health(Wrestler *w, s16 delta, s16 mode) {
    w->health = (s16)(w->health + delta);
    if (w->health_max < w->health)
        w->health = w->health_max;
    if (!(w->health > 0))
        w->health = 0;
    switch (mode) {
    case 0:
        // s16 per slot; the slot (lb) is not checked
        mem_w16(A_LAST_HEALTH_CHANGE + 2u * (u32)(s32)w->slot, (u16)abs_i(delta));
        break;
    case 2:
        mem_w16(A_LAST_HEALTH_CHANGE + 2u * (u32)(s32)w->slot, 0);
        break;
    default:
        break;
    }
}

// N64 0x800A5DEC: at the end of a taunt, the opponent may stir.
// - Needs: lying in the same place (both in the ring or both on the floor) and not busy.
// - With a 30 % chance: animation 3052 (3053 face down), state 0x28 at step 4.
// Revenge: taunt_stir_check (0x800A7828).
// - The chance_check(300) is always rolled (no taunt counter skip) and comes before the down / busy tests.
// - The opponent gets its own animation (3052 / 3053) and goes through wrestler_set_state_now(0x28)
//   instead of having the state written by hand.
// - No RERUN set.
void taunt_stir_check(Wrestler *w, Wrestler *o) {
    // 64-bit flag tests: the flags_hi halves are masked with 0 except where noted.
    u32 shared_flags = w->flags_lo & o->flags_lo;
    // not both in the ring (4) or both on the floor (0x10)
    if (!((shared_flags & flags_lo::InRing) || (shared_flags & flags_lo::OnFloor)))
        return;
    if (!chance_check(300))
        return;
    if (!(o->flags_lo & flags_lo::Down))  // the opponent not down
        return;
    if (o->flags_hi & flags_hi::Busy)  // the opponent busy (the flags_lo half masked with 0)
        return;
    s16 anim;
    if (o->flags_lo & flags_lo::FaceDown)  // face down
        anim = 3053;
    else
        anim = 3052;
    wrestler_set_anim(o, anim, 6);
    wrestler_set_state_now(o, state::LyingDown);  // 0x28
    o->state_step = 4;  // the stay-down path
}

// N64 0x800A9880: state 0x08 (on the apron, entered by R): plays animation 3364, then stands.
// Revenge: state_09_apron_dodge (0x8009F774). No keep_in_bounds_self or tag_reach_flags_update; the
// animation is 3364 with mode 0 (Revenge 4253, mode 2).
void state_08_apron_dodge() {
    switch (g_cur_wrestler->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, 3364, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_state_now(g_cur_wrestler, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x800AA614: state 0x16, the taunt (move 148, 153 on the apron), a second taunt (move 150) and the
// post-match pose (animation 3420, turning toward the opponent).
// Revenge: state_17_taunt (0x800A01B0). Far smaller: no special taunt, no stick-down crouch, no double
// taunt with the partner, no stick-angle switch, no move stat counting, no apron line, no slide.
// By step:
// - Step 0: the winner decided (g_match_flags 0x40): g_match_flags 0x20, step 4. Else move 148 (153 with
//   flags_lo 0x08, on the apron) from the own move set, its animation (mode 3), step 1.
// - Step 1: the inputs (run, R, strike, grapple, L, cup opponent) each end the state; keep_in_bounds_self
//   (4.0); at the animation's end apply_damage(w, w, o), anim_end_apply, stand, taunt_stir_check.
// - Step 2: move 150 (mode 1), step 3. (Nothing here sets step 2.)
// - Step 3: keep_in_bounds_self (4.0); at the animation's end the same ending into state 0x27.
// - Step 4: animation 3420 (mode 3), step 5.
// - Step 5: keep_in_bounds_self (4.0) and turn toward the opponent (113 per frame).
void state_16_taunt() {
    switch ((u16)g_cur_wrestler->state_step) {  // lhu: a negative step falls to the default
    case 0: {
        if (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver) {  // the winner is decided
            mem_w8(A_MATCH_FLAGS, (u8)(mem_u8(A_MATCH_FLAGS) | match_flags::PostMatchPose));  // the post-match pose
            g_cur_wrestler->state_step = 4;
            return;
        }
        s16 move_id;
        if (g_cur_wrestler->flags_lo & flags_lo::OnApron)  // on the apron (64-bit test: the flags_hi half masked with 0)
            move_id = 153;
        else
            move_id = 148;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move_id);
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        if (input_run(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE)))
            return;
        if (input_r(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE)))
            return;
        if (input_strike(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))  // &g_opp_angle
            return;
        if (input_grapple(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
            return;
        if (input_l(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
            return;
        if (input_cup_opponent(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
            return;
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::Standing);
        taunt_stir_check(g_cur_wrestler, g_cur_opponent);
        return;
    case 2: {
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 150);
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        taunt_stir_check(g_cur_wrestler, g_cur_opponent);
        return;
    case 4:
        wrestler_set_anim(g_cur_wrestler, 3420, 3);  // the post-match pose
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 5:
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        // 0x800F072C: s32, the angle toward the opponent (Revenge's A_FACING_TO_OPPONENT)
        wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 113, 0);
        return;
    default:
        return;
    }
}

// N64 0x800B9DA0: C-down held: the run or the running ground attack. 1 when C-down was held.
// - Drops the weapon (first, on every path).
// - With no d-pad direction held tries the running ground attack.
// - Else (or when that does not start) runs (state 0x03).
// Revenge: input_run (0x800DF214).
// - Takes (w, o, held, dist).
// - No leapfrog over a down wrestler ahead (no probe, no angle test); instead, without a d-pad direction,
//   cover_try(w, o, dist).
s32 input_run(Wrestler *w, Wrestler *o, u16 held, f32 dist) {
    if (!(held & btn::CDown))
        return 0;
    weapon_drop(w);
    if (!(held & btn::DPad) && cover_try(w, o, dist))
        return 1;
    wrestler_set_state_now(w, state::Running);  // 0x03
    return 1;
}

// N64 0x800B9FE8: R held: the apron dodge, the pick-up or the block. 1 when R was held.
// - On the apron: state 0x08.
// - Else drops the weapon, and at a down opponent in the same place within lying_body_dist + 90 picks it
//   up (0x2D / 0x2E as a pair).
// - Else blocks (0x39).
// Revenge: input_r (0x800DF3E4).
// - The apron case is the same.
// - The reach is lying_body_dist + 90.0 (Revenge 100.0), and the busy and same-place tests come after the
//   distance.
// - The pair is linked by hand (wrestler_set_state on both, flags_hi 4, flags_lo 0x06000000 / 0x02000000,
//   w->pair_slot, o->opponent).
// - No corner pull-down case.
s32 input_r(Wrestler *w, Wrestler *o, u16 held, f32 dist) {
    if (!(held & btn::R))
        return 0;
    // 64-bit flag tests throughout: the flags_hi halves are masked with 0 except where noted.
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        wrestler_set_state_now(w, state::ApronDodge);  // 0x08
        return 1;
    }
    weapon_drop(w);
    if (o->flags_lo & flags_lo::Down) {  // the opponent down
        f32 reach = lying_body_dist(&o->pos, &w->point_120, o->facing);
        // 0x800E8608: f64 90.0
        if ((f64)dist < (f64)reach + 90.0) {
            u32 shared_flags = w->flags_lo & o->flags_lo;
            if (!(o->flags_hi & flags_hi::Busy) &&  // the opponent not busy (the flags_lo half masked with 0)
                // both in the ring (4) or both on the floor (0x10)
                ((shared_flags & flags_lo::InRing) || (shared_flags & flags_lo::OnFloor))) {
                // Link the pair: flags_hi Busy on both, flags_lo PairLeader and Updated (updated this frame)
                // on w, Updated on o.
                w->flags_hi |= flags_hi::Busy;
                w->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
                o->flags_hi |= flags_hi::Busy;
                o->flags_lo |= flags_lo::Updated;
                wrestler_set_state(w, state::PickUpDownedOpponentAttacker);  // 0x2D
                wrestler_set_state(o, state::PickUpDownedOpponentDefender);  // 0x2E
                w->pair_slot = o->slot;
                o->opponent = w->slot;
                return 1;
            }
        }
    }
    wrestler_set_state_now(w, state::Blocking);  // 0x39
    return 1;
}

// N64 0x800BA1E8: C-down pressed toward a corner: climbs the turnbuckle (state 0x09, step 1). 1 when it
// climbed.
// Revenge: input_climb_turnbuckle (0x800DF5C4).
// - Takes (w, pressed, held, dpad); C-down is tested first for both cases.
// - In the ring: the corner from nearest_corner(w, 0, 1) and the d-pad (held) touching the corner's mask
//   (u16 per corner at 0x800E78C0), corner free: up, then weapon_drop. No can_climb_turnbuckle, no corner
//   taunt (0x18), no A / in_byte cases.
// - On the apron: the climb test is inline (flags_lo 0x1000 or header trait 0x4000), the side mask is
//   0x800E78C8, the side choice is dpad_vs_zone and its bit is flags_hi 0x20; no weapon_drop there.
s32 input_climb_turnbuckle(Wrestler *w, u16 pressed, u16 held, u16 dpad) {
    if (!(pressed & btn::CDown))
        return 0;
    // 64-bit flag tests throughout: the flags_hi halves are masked with 0 except where noted.
    if (w->flags_lo & flags_lo::InRing) {  // in the ring
        s16 corner = nearest_corner(w, nullptr, 1);  // the corner w is at, or -1
        w->dir = corner;
        if (corner != ring_corner::None && (mem_u16(0x800E78C0u + 2u * (u32)(s32)w->dir) & held) &&  // the d-pad at the corner
            corner_free(w)) {
            wrestler_set_state_now(w, state::TurnbucklePerch);  // 0x09
            w->state_step = 1;
            weapon_drop(w);
            return 1;
        }
    }
    if (!(w->flags_lo & flags_lo::OnApron))  // not on the apron
        return 0;
    // ? may climb: flags_lo Special, or the move-set header's traits (+0x1C) bit 0x4000
    if (!(w->flags_lo & flags_lo::Special) && !(mem_u32(w->attrs + 0x1C) & 0x4000))
        return 0;
    // u16 per ring_zone at 0x800E78C8: the d-pad along that side
    if (!(mem_u16(0x800E78C8u + 2u * (u32)(s32)w->ring_zone) & dpad & held))
        return 0;
    w->flags_hi &= ~(u32)flags_hi::CounterClockwise;  // 64-bit and: the flags_lo half kept
    s16 side = w->ring_zone;
    if (dpad_vs_zone(w, dpad) == 1) {
        w->flags_hi |= flags_hi::CounterClockwise;  // the corner before the side
        side = (s16)((side - 1) & 3);
    }
    w->dir = side;
    if (!corner_free(w))
        return 0;
    wrestler_set_state_now(w, state::TurnbucklePerch);  // 0x09
    w->state_step = 1;
    return 1;
}

// N64 0x800BB194: whether the corner w->dir names is free: false when a wrestler in play (w included) at
// the same dir is slumped in it (0x13) or on the turnbuckle (0x09).
// Revenge: corner_free (0x800E07DC). The slump test has no step limit; no third state (Revenge 0x18).
s32 corner_free(Wrestler *w) {
    for (s16 i = 0; i < 4; i++) {
        if (g_wrestlers[i].roster_id == -1)  // the slot is empty
            continue;
        if (g_wrestlers[i].dir != w->dir)
            continue;
        if (g_wrestlers[i].state == state::SlumpedInCorner)  // 0x13
            return 0;
        if (g_wrestlers[i].state == state::TurnbucklePerch)  // 0x09
            return 0;
    }
    return 1;
}

}  // namespace wt
