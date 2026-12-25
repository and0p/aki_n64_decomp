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
        amount = mem_s8(w->attrs + offsetof(WrestlerAttrs, regen_bled));  // attrs: the N64 address of the attribute record (header)
    } else {
        interval = 60;
        amount = mem_s8(w->attrs + offsetof(WrestlerAttrs, regen));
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
    // out (g_cur_wrestler2), in the ring
    if ((g_cur_wrestler->flags_lo & flags_lo::Out) && (g_cur_wrestler->flags_lo & flags_lo::InRing)) {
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
            // w in the ring, o on the floor
            if ((w->flags_lo & flags_lo::InRing) && (o->flags_lo & flags_lo::OnFloor)) {
                w->dir = dpad_to_side_any(w, dpad);
                // s32 per side at 0x800E7030: the side's angle (Revenge's A_SIDE_ANGLES)
                if (abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), toward.angle)) < 513) {
                    wrestler_set_state_now(w, state::RopeTaunt);  // 0x58 (state_58_rope_taunt)
                    weapon_drop(w);
                    return 1;
                }
            }
            if ((w->flags_lo & flags_lo::OnApron) &&  // on the apron
                (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x10000) &&  // header traits
                // u16 per ring_zone at 0x800E7070: the d-pad away from the ring on that side
                (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->ring_zone) & held)) {
                wrestler_set_state_now(w, state::ApronDiveMove271);  // 0x59 (state_59_apron_dive_move271)
                return 1;
            }
        }
    }
    if ((pressed & btn::A) && (w->flags_lo & flags_lo::OnApron) &&  // on the apron
        (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x100000) &&  // header traits
        // u16 per ring_zone at 0x800E7078: the d-pad toward the ring from that side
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
// - Both in the ring, the opponent running (flags_lo 0x4000) whipped (run_flags 0x20), its facing within 112
//   of the angle to it or 1936 or more off: the duck under the runner (0x18).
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
        (o->run_flags & run_flags::Whipped)) {  // whipped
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
// - Mode 0 keeps |delta| as the slot's last damage (A_LAST_HEALTH_CHANGE).
// - Mode 2 clears it.
// - Any other mode neither.
// Revenge: wrestler_add_health (0x800BF338).
// - No run-in roll at 0 health, no hit flash on a loss.
// - The per-slot table is A_LAST_HEALTH_CHANGE (0x800F0610).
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
// - With a 30 % chance: animation 3052 (3053 face down), state 0x28 at step 4: it gets up dazed (0x29).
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
    o->state_step = 4;  // the dazed get-up path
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
// - Step 2: move 150 (mode 1), step 3. (Entered here from states 0x3B and 0x3C.)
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
        // on the apron (64-bit test: the flags_hi half masked with 0)
        if (g_cur_wrestler->flags_lo & flags_lo::OnApron)
            move_id = 153;
        else
            move_id = 148;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move_id);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        if (input_run(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE)))
            return;
        if (input_r(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE)))
            return;
        if (input_strike(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))  // &A_OPP_REL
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
        s16 anim = move_anim_id(g_cur_wrestler, 0);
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

// N64 0x800B9DA0: C-down held: the run or the cover. 1 when C-down was held.
// - Drops the weapon (first, on every path).
// - With no d-pad direction held tries the cover of a lying opponent (cover_try, 0x2F / 0x30).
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
// - Else drops the weapon, and at a down opponent in the same place within body_radius_toward + 90 picks it
//   up (0x2D / 0x2E as a pair).
// - Else blocks (0x39).
// Revenge: input_r (0x800DF3E4).
// - The apron case is the same.
// - The reach is body_radius_toward + 90.0 (Revenge 100.0), and the busy and same-place tests come after the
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
        f32 reach = body_radius_toward(&o->pos, &w->point_120, o->facing);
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
//   taunt (0x18), no A / stick_pushed cases.
// - On the apron: the climb test is inline (flags_lo 0x1000 or header trait 0x4000), the side mask is
//   0x800E78C8, the side choice is dpad_vs_zone and its bit is flags_hi 0x20; no weapon_drop there.
s32 input_climb_turnbuckle(Wrestler *w, u16 pressed, u16 held, u16 dpad) {
    if (!(pressed & btn::CDown))
        return 0;
    // 64-bit flag tests throughout: the flags_hi halves are masked with 0 except where noted.
    if (w->flags_lo & flags_lo::InRing) {  // in the ring
        s16 corner = nearest_corner(w, nullptr, 1);  // the corner w is at, or -1
        w->dir = corner;
        // the d-pad at the corner
        if (corner != ring_corner::None && (mem_u16(0x800E78C0u + 2u * (u32)(s32)w->dir) & held) &&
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
    if (!(w->flags_lo & flags_lo::Special) && !(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x4000))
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

// N64 0x800A52D8: which ring corner (0..3) a point is near, -1 if none.
// - The point is `point` (or w's point_120 when null).
// - The corners are the x/z pairs at 0x800E6FF0 (8 bytes apart).
// - The radius depends on `kind`: 0: 43.840622, 1: 56.568542, 2: 73.539108, 3: 70.710678 (f32 at
//   0x800E7FA0..0x800E7FAC).
// Revenge: nearest_corner (0x800D33C4).
s16 nearest_corner(Wrestler *w, Vec3 *point, s16 kind) {
    // ? the radius (sp+72) is not set when kind is not 0..3: the original then reads an uninitialised stack
    // slot. The decomp starts at 0.
    f32 radius = 0.0f;
    switch (kind) {
    case 0:
        radius = mem_f32(0x800E7FA0);  // 43.84062194824219
        break;
    case 1:
        radius = mem_f32(0x800E7FA4);  // 56.56854248046875
        break;
    case 2:
        radius = mem_f32(0x800E7FA8);  // 73.53910827636719
        break;
    case 3:
        radius = mem_f32(0x800E7FAC);  // 70.71067810058594
        break;
    }
    // sp+56: the original copies 16 bytes (x, y, z and the word after them); only x and z are used.
    Vec3 target;
    if (point == nullptr)
        target = w->point_120;  // +0x5C..+0x68 (the fourth word, +0x68, is not used)
    else
        target = *point;
    for (s16 i = 0; i < 4; i++) {
        Vec3 corner;  // sp+40
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)i);  // corner i x
        corner.y = 0.0f;  // ? sp+44 is never written by the original; xz_within reads only x and z
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)i);  // corner i z
        if (xz_within(&corner, &target, radius, nullptr))
            return i;
    }
    return -1;
}

// N64 0x800A61E0: C-right switches the opponent w focuses on (+0x343) to the nearest other wrestler that is not
// the current one (nor, in a two-team match, w's partner slot ^ 1), with opponent_switch_hook. Returns 1 when
// it switched, else 0. `held` is not read.
// Revenge: opponent_switch_nearest (0x800A7B38).
s32 opponent_switch_nearest(Wrestler *w, u16 held, u16 pressed) {
    (void)held;
    struct Entry {  // wrestler_dist_list's 12-byte entry
        s8 slot;
        u8 pad[3];
        f32 distance;
        s32 angle;
    };
    Entry list[4];  // sp+36
    if ((pressed & btn::CRight) == 0)
        return 0;
    wrestler_dist_list(w, &w->point_120, list, 0);
    if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) != 0) {  // two teams: drop the partner (slot ^ 1)
        for (s16 i = 0; i < 4; i++) {
            if (list[i].slot != -1 && list[i].slot == (w->slot ^ 1))
                list[i].slot = -1;
        }
    }
    for (s16 i = 0; i < 4; i++) {
        if (list[i].slot != -1 && list[i].slot == w->opponent)  // lb +0x343
            list[i].slot = -1;
    }
    for (s16 i = 0; i < 4; i++) {
        if (list[i].slot != -1) {
            w->opponent = list[i].slot;  // sb +0x343
            opponent_switch_hook(w->slot, w->opponent);
            return 1;
        }
    }
    return 0;
}

// N64 0x800B02D8: state 0x00, the match intro: the whole state is state_00_pre_bell_body.
void state_00_pre_bell() {
    state_00_pre_bell_body();
}

// N64 0x800B9664: going round a corner of the apron. `mode` 0 zeroes this slot's hold counter; `mode` 1, on the apron
// (flags_lo 0x8) with a d-pad direction along the side (dpad_vs_zone) in both `buttons` and `dpad`, counts
// the frames it is held and from the 13th on, when no other wrestler is turning round the same corner, starts
// the corner walk (state 0x02). Returns 1 when it did.
// Revenge: input_apron_dpad (0x800DECAC). No difference found beyond offsets and masks (on the apron is flags_lo
// 0x8, counter-clockwise is flags_hi 0x20, the counter at 0x800F1978).
// - No d-pad side or no button: the counter is zeroed.
// - apron_walk_allowed (Revenge's may_act_b) must pass before the count.
// - dir, the corner: ring_zone, or ring_zone - 1 & 3 counter-clockwise (side 1); flags_hi 0x20 set
//   counter-clockwise, cleared otherwise.
s32 input_apron_dpad(Wrestler *w, u16 buttons, u16 dpad, s16 mode) {
    s8 slot = w->slot;  // lb
    // 0x800F1978: s16 per slot, the frames the apron walk has been held (Revenge 0x800F98D0).
    switch (mode) {
    case 0:
        mem_w16(0x800F1978u + (u32)((s32)slot * 2), 0);
        return 0;
    case 1: {
        // The original also tests flags_hi & 0 (never set).
        if (!(w->flags_lo & flags_lo::OnApron))
            return 0;
        s16 side = (s16)dpad_vs_zone(w, dpad);
        if (side == 0 || (buttons & dpad) == 0) {
            mem_w16(0x800F1978u + (u32)((s32)slot * 2), 0);
            return 0;
        }
        if (apron_walk_allowed(w, dpad) == 0)
            return 0;
        u32 counter_addr = 0x800F1978u + (u32)((s32)slot * 2);
        mem_w16(counter_addr, (u16)(mem_s16(counter_addr) + 1));
        if (mem_s16(0x800F1978u + (u32)((s32)slot * 2)) < 13)
            return 0;
        s16 dir = w->ring_zone;  // lh
        if (side == 1)  // counter-clockwise
            dir = (s16)((dir - 1) & 3);
        s16 i;
        for (i = 0; i < 4; i = (s16)(i + 1)) {
            if (g_wrestlers[i].roster_id != -1 && g_wrestlers[i].state == state::ApronCornerWalk &&
                g_wrestlers[i].dir == dir)
                break;  // someone is already turning round that corner
        }
        if (i != 4)
            return 0;
        w->flags_hi &= ~flags_hi::CounterClockwise;  // the original also ands flags_lo with -1
        if (side == 1)
            w->flags_hi |= flags_hi::CounterClockwise;  // the original also ors 0 into flags_lo
        w->dir = dir;
        wrestler_set_state_now(w, state::ApronCornerWalk);  // 0x02
        return 1;
    }
    default:
        return 0;
    }
}

// N64 0x800B9A94: C-up at the ropes. Returns 1 when it started a state (or a tag), 0 when not.
// Revenge: input_c_up (0x800DEF84). What differs:
// - Places are flags_lo 0x04 ring / 0x08 apron / 0x10 floor.
// - The ring branch drops the weapon first and calls tag_try_partner (one argument).
// - The apron branch takes dir from ring_zone (+0x32) instead of calling ring_zone_of, has no tag-match /
//   illegal-man logic (tag_try_partner, then apron_enter_try) and its "over the ropes" branch is gated by
//   match rule 0x04, not may_leave_ring.
// - The floor branch needs flags_lo 0x100 clear, has no illegal_check and drops the weapon after the state.
// What it does:
// - In the ring (flags_lo 0x04) with C-up pressed and the 8-way direction's bits (table 0x800E708E) in
//   buttons & dpad: dir = dpad_to_side, weapon_drop, a tag (tag_try_partner) or state 0x54.
// - On the apron (flags_lo 0x08): dir = ring_zone. With the side's bit (0x800E7078) in buttons & dpad and
//   C-up: tag_try_partner, else apron_enter_try (1 when either acts). Then with C-up and the side's other bit
//   (0x800E7070) and match rule 0x04 clear: dir = dpad_to_side_any, state 0x54.
// - On the floor (flags_lo 0x10, not 0x100) with C-up: dir = ring_zone_of(point_120); with the side's
//   bit (0x800E7078) in buttons & dpad: state 0x55, weapon_drop.
s32 input_c_up(Wrestler *w, u16 buttons, u16 pressed, u16 dpad) {
    // The original also tests flags_hi & 0 (never set) with each flags_lo test.
    if ((w->flags_lo & flags_lo::InRing) && (pressed & btn::CUp)) {  // in the ring
        u16 toward = (u16)(buttons & dpad);  // sp+38
        s16 direction = (s16)dpad_dir8(dpad);
        // 0x800E708E: u16 per 8-way direction, the d-pad bits that count as toward the ropes.
        if (mem_u16(A_DPAD_BUTTONS + (u32)((s32)direction * 2)) & toward) {
            w->dir = (s16)dpad_to_side(toward);
            weapon_drop(w);
            if (!tag_try_partner(w))
                wrestler_set_state_now(w, state::DropDown);  // 0x54
            return 1;
        }
    }
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        w->dir = w->ring_zone;
        // 0x800E7078: u16 per side, the d-pad bits toward the ring (Revenge's 0x800E3CD8).
        if ((mem_u16(A_SIDE_IN_DPAD + (u32)((s32)w->dir * 2)) & (u16)(buttons & dpad)) && (pressed & btn::CUp)) {
            if (tag_try_partner(w))
                return 1;
            if (apron_enter_try(w))
                return 1;
        }
        if (pressed & btn::CUp) {
            // 0x800E7070: u16 per side, the d-pad bits away from the ring (Revenge's 0x800E3CD0).
            if (mem_u16(A_SIDE_DPAD + (u32)((s32)w->dir * 2)) & (u16)(buttons & dpad)) {
                if (!(mem_u16(A_MATCH_RULES) & match_rules::InRingOnly)) {
                    w->dir = dpad_to_side_any(w, dpad);
                    wrestler_set_state_now(w, state::DropDown);  // 0x54
                    return 1;
                }
            }
        }
    }
    if (!(w->flags_lo & flags_lo::OnFloor))  // on the floor
        return 0;
    if (w->flags_lo & flags_lo::Out)
        return 0;
    if (!(pressed & btn::CUp))
        return 0;
    w->dir = ring_zone_of(&w->point_120);
    if (!(mem_u16(A_SIDE_IN_DPAD + (u32)((s32)w->dir * 2)) & (u16)(buttons & dpad)))
        return 0;
    wrestler_set_state_now(w, state::ClimbOnto);  // 0x55
    weapon_drop(w);
    return 1;
}

// N64 0x800BA850: A held from standing (1 when it acted). `toward` is the RDRAM record of the opponent at
// 0x800F0720 (distance at +4).
// Revenge: input_a (0x800DFDD4). Here:
// - The weapon is dropped before input_stir (Revenge releases it after input_stir succeeds, and again
//   only for flags_lo 0x9, before the floor reach or the strike).
// - The strike instead of a grapple is by the move-set header's trait 0x2 (Revenge: flags_lo 0x9).
// - No reach from the floor into the ring, and on the apron apron_strike_start picks the strike
//   (Revenge picks 0x1B-0x1D here by zone and by where the opponent is).
// - Always: flags_hi 0x80 cleared.
// - A held: flags_hi 0x200000 cleared, the weapon dropped; input_stir at the distance.
// - flags_hi 0x80 set when w was in state 0x16 / 0x17 (taunting).
// - Header trait 0x2 (the wrestler does not grapple): flags_hi 0x200000 set, then apron_strike_start on
//   the apron (flags_lo 0x08), else the strike 0x1D. Otherwise the grapple attempt 0x3D.
s32 input_grapple(Wrestler *w, Wrestler *o, u16 held, u32 toward) {
    w->flags_hi &= ~(u32)flags_hi::FromTaunt;  // the original also ands flags_lo with -1
    if (!(held & btn::A))
        return 0;
    w->flags_hi &= ~(u32)flags_hi::StrikeFromA;  // the original also ands flags_lo with -1
    weapon_drop(w);
    if (input_stir(w, o, mem_f32(toward + 4)))  // the f32 distance, passed in a2
        return 1;
    if (w->state == state::Taunt || w->state == state::SpecialPose)  // 0x16 / 0x17
        w->flags_hi |= flags_hi::FromTaunt;  // the original also ors 0 into flags_lo
    // attrs holds the N64 address of the move-set header; its traits word at +0x1C
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x2) {
        w->flags_hi |= flags_hi::StrikeFromA;  // A taken as a strike; the original also ors 0 into flags_lo
        if (w->flags_lo & flags_lo::OnApron) {  // on the apron (the flags_hi half is masked with 0)
            apron_strike_start(w, o, held, toward);
            return 1;
        }
        wrestler_set_state_now(w, state::Strike);  // 0x1D
        return 1;
    }
    wrestler_set_state_now(w, state::GrappleAttempt);  // 0x3D
    return 1;
}

// N64 0x800C1A68: body of state 0x55 (state_55_climb_onto): in through the ropes, from the floor onto the apron
// and on into the ring while C-up is held, or from the apron into the ring.
// Revenge: state_61_climb_onto_body (0x800C129C). Six steps, not four:
// - Step 0 always sets the ring bit first (flags_lo 0x10 -> 0x4), then tests the apron bit 0x8; from the apron
//   the animation is 3337 / 3338 / 3339 / 3343 by the header traits 0x400 / 0x800 / 0x1000 / 0x2000 (any of
//   0x3C00 and health_eff >= 128), else 3336, then step 5. From the floor: flags_lo 0x8, no weapon release,
//   anim_pick 1, pair_scripted_place.
// - Step 1: flags_hi 0x4, pair_slide_step, then 3027 (no weapon test).
// - Step 2 pushes apart and keeps in bounds (mask 0xC00 / 0x300 by dir bit 0) and goes on by C-up and
//   wrestler_may_act (anim_id + 2, step 3) or drops the ring bit (anim_id + 1, step 4).
// - Steps 3-5 push apart / keep in bounds, then state 0x27 at the animation's end.
// In order:
// - Step 0: flags_lo 0x10 cleared, 0x4 set. On the apron (flags_lo 0x8): the animation above (mode 2), step 5,
//   done. Otherwise flags_lo 0x8, anim_pick(1) (mode 0), pair_scripted_place, on into step 1.
// - Step 1: flags_hi 0x4; when pair_slide_step is done, 3027 (mode 2) and the next step.
// - Step 2: wrestler_push_apart / keep_in_bounds_self 6.0; at the animation's end, C-up held and wrestler_may_act:
//   anim_id + 2 and step 3; else flags_lo 0x4 cleared, anim_id + 1 and step 4 (mode 0).
// - Steps 3, 4, 5: wrestler_push_apart / keep_in_bounds_self 6.0; at the animation's end, anim_end_apply and
//   state 0x27.
void state_55_climb_onto_body() {
    Wrestler *w = g_cur_wrestler;
    u16 mask;  // the push / bounds mask: 0xC00 with dir bit 0, else 0x300
    switch (w->state_step) {  // the original's jump table takes steps 0-5 (lhu, unsigned compare)
    case 0: {
        // Into the ring: flags_lo OnFloor cleared, InRing set; the original also ands flags_hi with -1.
        w->flags_lo &= ~(u32)flags_lo::OnFloor;
        w->flags_lo |= flags_lo::InRing;
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::OnApron)) {  // on the apron
            s16 anim;
            if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x3C00) && !(wrestler_health_eff(w) < 128)) {  // header traits (+0x1C)
                // ? anim is a stack local not set when none of the four bits below is set (cannot happen: one
                // of 0x3C00 is set); 0 here. The last bit set wins.
                anim = 0;
                if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x400)
                    anim = 3337;
                if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x800)
                    anim = 3338;
                if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x1000)
                    anim = 3339;
                if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x2000)
                    anim = 3343;
            } else {
                anim = 3336;
            }
            wrestler_set_anim(w, anim, 2);
            w->state_step = 5;
            return;
        }
        w->flags_lo |= flags_lo::OnApron;  // onto the apron
        wrestler_set_anim(w, anim_pick(w, 1, mem_f32(A_OPP_DISTANCE)), 0);
        pair_scripted_place(w, nullptr);
        w->state_step++;
    }
        [[fallthrough]];
    case 1:
        w->flags_hi |= flags_hi::Busy;  // the original also ors 0 into flags_lo
        // (The original also computes the 0xC00 / 0x300 mask into a stack local here and never reads it.)
        if (pair_slide_step(w, nullptr) != 0) {
            wrestler_set_anim(w, 3027, 2);
            w->state_step++;
        }
        return;
    case 2: {
        mask = (w->dir & 1) ? 3072 : 768;
        wrestler_push_apart(w, mask, -1, 2);
        keep_in_bounds_self(w, 6.0f, mask, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        s16 anim_step;
        if ((g_cur_buttons & btn::CUp) && wrestler_may_act(w)) {
            anim_step = 2;  // on into the ring
            w->state_step++;
        } else {
            // Stays on the apron: flags_lo InRing cleared; the original also ands flags_hi with -1.
            w->flags_lo &= ~(u32)flags_lo::InRing;
            anim_step = 1;
            w->state_step = 4;
        }
        wrestler_set_anim(w, (s16)(w->anim_id + anim_step), 0);
        return;
    }
    case 3:
    case 4:
    case 5:
        // Three identical copies in the original.
        mask = (w->dir & 1) ? 3072 : 768;
        wrestler_push_apart(w, mask, -1, 2);
        keep_in_bounds_self(w, 6.0f, mask, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800DD368: tag, the illegal man: whether it should go back to the apron. Returns 1 when
// flags_hi 0x20000 (out of place too long) is set after setting flags_hi 0x10000 (out of place).
// Revenge: stand_flags_update (0x800D8F44). What differs:
// - Only 0x10000 is cleared when allowed (Revenge clears two bits).
// - The turnbuckle test is state 9 at step 4 or later.
// - The team's two zones are the s16 pair at 0x800E7AD0 + 4 when slot bit 1 is set (the second team),
//   else + 0.
// - A wrestler that may act (wrestler_may_act): flags_hi 0x10000 cleared, returns 0.
// - State 9 (turnbuckle) at step 4 or later: flags_hi |= 0x10000, returns flags_hi 0x20000.
// - On the apron (flags_lo 0x08) in one of the team's two zones: flags_hi 0x10000 cleared, returns 0;
//   in another zone: flags_hi |= 0x10000, returns flags_hi 0x20000.
// - Otherwise flags_hi |= 0x10000, returns flags_hi 0x20000.
s32 stand_flags_update(Wrestler *w) {
    if (wrestler_may_act(w)) {
        w->flags_hi &= (u32)~flags_hi::OutOfPlace;  // no longer out of place
        return 0;
    }
    if (w->state == state::TurnbucklePerch && w->state_step >= 4) {
        w->flags_hi |= flags_hi::OutOfPlace;
        return (w->flags_hi & flags_hi::OutOfPlaceTooLong) ? 1 : 0;
    }
    if (w->flags_lo & flags_lo::OnApron) {
        s16 team = (w->slot & 2) ? 1 : 0;
        u32 zones = 0x800E7AD0 + (u32)(team * 4);  // s16[2][2]: each team's two apron zones
        if (mem_s16(zones) == w->ring_zone || mem_s16(zones + 2) == w->ring_zone) {
            w->flags_hi &= (u32)~flags_hi::OutOfPlace;
            return 0;
        }
        w->flags_hi |= flags_hi::OutOfPlace;
        return (w->flags_hi & flags_hi::OutOfPlaceTooLong) ? 1 : 0;
    }
    w->flags_hi |= flags_hi::OutOfPlace;
    return (w->flags_hi & flags_hi::OutOfPlaceTooLong) ? 1 : 0;
}

// N64 0x800E57A0: state 0x00 (match start), the body: the entrance pose (move slot 146) until the bell, then
// standing, or the apron for the illegal tag partner.
// - Every frame: flags_hi 0x400000 (the AI skips its mode).
// - Step 0: wrestler_anim_invalidate; step 1, and on into step 1 the same frame.
// - Step 1: move slot 146 (entrance pose) and its animation (mode 3); step 2.
// - Step 2: keep_in_bounds_self (8.0, joints 0xFFFFE); flags_hi 0x8000 -> torn_mask_apply(slot); flags_lo
//   0x40000000 (bleeding) -> blood_apply(slot). At the bell (0x800F16C2 bit 0x1): joint_radii_init, then the
//   illegal partner (slot 1 or 3, tag match needing tags) goes to state 0x70; anyone else takes the base stand
//   animation and state 0x01. Before the bell: state 0x74 when this slot's bit in the table at 0x800E7BC0 is set
//   in 0x800F16C2 and its bit in 0x800E7BB8 is not.
// Revenge: state_00_pre_bell (0x8009DC18). Medium confidence.
void state_00_pre_bell_body() {
    // A 64-bit OR of (flags_hi, flags_lo) with (0x400000, 0): flags_lo is written back unchanged.
    g_cur_wrestler->flags_lo = g_cur_wrestler->flags_lo | 0u;
    g_cur_wrestler->flags_hi = g_cur_wrestler->flags_hi | flags_hi::InIntro;  // the AI skips its mode
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        wrestler_anim_invalidate(g_cur_wrestler);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        // falls into step 1
    } else if (step != 1) {
        if (step != 2)
            return;
        keep_in_bounds_self(g_cur_wrestler, 8.0f, 0, 0xFFFFE);
        // flags_hi & MaskTorn / flags_lo & 0: the 64-bit flag pair tested as two words; the torn mask
        if ((g_cur_wrestler->flags_hi & flags_hi::MaskTorn) != 0 || (g_cur_wrestler->flags_lo & 0u) != 0)
            torn_mask_apply(g_cur_slot);
        // flags_hi & 0 / flags_lo & Bled: bleeding
        if ((g_cur_wrestler->flags_hi & 0u) != 0 || (g_cur_wrestler->flags_lo & flags_lo::Bled) != 0)
            blood_apply(g_cur_slot);
        if (mem_u16(A_MATCH_START_FLAGS) & match_start_flags::BellRung) {  // match start flags: the bell
            joint_radii_init(g_cur_wrestler);
            // two teams; tagging needed
            if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && !(mem_u16(A_MATCH_RULES) & match_rules::NoTag) &&
                (g_cur_slot == 1 || g_cur_slot == 3)) {
                wrestler_set_state(g_cur_wrestler, state::IllegalManReturn);  // 0x70: to the apron
                return;
            }
            s16 anim = anim_pick(g_cur_wrestler, 1, mem_f32(A_OPP_DISTANCE));
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            wrestler_set_state(g_cur_wrestler, state::Standing);  // 0x01
            return;
        }
        // per-slot intro bits (u16 tables at 0x800E7BB8 and 0x800E7BC0, indexed by slot)
        if (!(mem_u16(A_INTRO_DONE_BITS + (u32)((s32)g_cur_slot * 2)) & mem_u16(A_MATCH_START_FLAGS)) &&
            (mem_u16(0x800E7BC0 + (u32)((s32)g_cur_slot * 2)) & mem_u16(A_MATCH_START_FLAGS))) {
            wrestler_set_state(g_cur_wrestler, state::IntroPose);  // 0x74: the intro pose state
        }
        return;
    }
    // step 1
    wrestler_start_move(g_cur_wrestler, g_cur_slot, 146);  // entrance pose
    s16 anim = move_anim_id(g_cur_wrestler, 0);
    wrestler_set_anim(g_cur_wrestler, anim, 3);
    g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
}

// N64 0x800A5860: lists the other wrestlers by xz distance from *point, nearest first. list holds four 12-byte
// entries {s8 slot; f32 distance; s32 angle}; unused entries keep slot -1.
// Revenge: wrestler_dist_list (0x800A7418). The excluding flag is flags_hi 0x200 (0x800 in Revenge).
// - All four slots set to -1.
// - Each record i (0..3): skipped when its roster_id is -1, when i is w's slot, when need_flags is nonzero and
//   the record has none of those flag bits, or when its flags_hi has 0x200; otherwise appended with the
//   distance and angle from *point to its point_120.
// - Then sorted by distance ascending (an exchange sort: entry j swaps with entry i when j's distance < i's).
void wrestler_dist_list(Wrestler *w, const Vec3 *point, void *list, u64 need_flags) {
    struct Entry {
        s8 slot;
        u8 pad[3];
        f32 distance;
        s32 angle;
    };
    Entry *entries = (Entry *)list;
    u32 need_hi = (u32)(need_flags >> 32);  // sp+80
    u32 need_lo = (u32)need_flags;          // sp+84
    for (s16 i = 0; i < 4; i++)
        entries[i].slot = -1;
    s16 count = 0;  // sp+58
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in this slot
            continue;
        if (i == w->slot)  // lb: the slot read signed
            continue;
        if (need_hi != 0 || need_lo != 0) {
            if ((other->flags_hi & need_hi) == 0 && (other->flags_lo & need_lo) == 0)
                continue;
        }
        // flags_hi Airborne (the original also tests flags_lo & 0: never)
        if ((other->flags_hi & flags_hi::Airborne) != 0)
            continue;
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } dist_angle;  // sp+40: vec_xz_dist_angle's out record
        vec_xz_dist_angle((Vec3 *)point, &other->point_120, &dist_angle);
        entries[count].slot = (s8)i;
        entries[count].distance = dist_angle.distance;
        entries[count].angle = dist_angle.angle;
        count = (s16)(count + 1);
    }
    for (s16 i = 0; i < count - 1; i++) {
        for (s16 j = (s16)(i + 1); j < count; j++) {
            if (entries[j].distance < entries[i].distance) {  // c.lt.s
                Entry swap = entries[i];
                entries[i] = entries[j];
                entries[j] = swap;
            }
        }
    }
}

// N64 0x800AAAB8: state 0x17: the SPECIAL activation pose. Marks SPECIAL as shown (flags_lo 0x2000), drops a held
// weapon and plays animation 3421 (mode 3), or 3422 (mode 2) on the apron; the pose can be cut short by run, R,
// strike, grapple, L or C-up input, else at its end the wrestler goes to 0x27.
// Revenge: state_18_corner_taunt (0x800A0FFC). Not the same function: Revenge's state plays scripted move 192
// with pair_scripted_place / pair_slide_step; this one is decompiled from the asm alone.
// - Step 0: flags_lo |= 0x2000, weapon_drop, animation by flags_lo 0x8 (apron), step 1.
// - Step 1: input_run, input_r, input_strike, input_grapple, input_l, input_cup_opponent in turn, stopping at
//   the first that takes over; otherwise keep_in_bounds_self(4.0, 0, 2) and, at the end of the animation, the
//   last frame is applied and the state goes to 0x27 now.
void state_17_special_pose() {
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        g_cur_wrestler->flags_lo |= flags_lo::SpecialPosed;  // the 64-bit or (flags_hi | 0)
        weapon_drop(g_cur_wrestler);
        // The 64-bit test of 0x8 (flags_hi & 0): on the apron
        if (g_cur_wrestler->flags_lo & flags_lo::OnApron)
            wrestler_set_anim(g_cur_wrestler, 3422, 2);
        else
            wrestler_set_anim(g_cur_wrestler, 3421, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    } else if (step == 1) {
        // A_OPP_DISTANCE's word goes in a3 (f32 in an integer register).
        if (input_run(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE)) != 0)
            return;
        if (input_r(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE)) != 0)
            return;
        if (input_strike(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL) != 0)
            return;
        if (input_grapple(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL) != 0)
            return;
        if (input_l(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL) != 0)
            return;
        if (input_cup_opponent(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL) != 0)
            return;
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
    }
}

// N64 0x80098354: does nothing; opponent_switch_nearest calls it with the wrestler's slot and its new opponent
// (+0x343) after switching targets. Neither argument is read.
// Revenge: nullsub_3 (0x80096E2C) (a missed pairing). Two arguments here (one there).
void opponent_switch_hook(s8 slot, s8 target) {
    (void)slot;
    (void)target;
}

}  // namespace wt
