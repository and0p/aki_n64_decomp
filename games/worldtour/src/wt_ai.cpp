// wt_ai.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_ai.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800DD7B8: whether the CPU's legal man w wants to tag out (1) in a tag match with tag rules: after
// losing 51+ health since tagging in, or after 2701+ frames in with the partner on the apron, on a 25% roll.
// Revenge: ai_wants_tag_out (0x800D9270). No difference found beyond the numbers (in the ring flags_lo 0x4,
// partner on the apron flags_lo 0x8; the tables 0x800F1D30 / 0x800F1D38).
// - Only with flags_lo 0x4 (InRing: in the ring), a tag match (match type 0x200), tag rules on
//   (rules 0x40 clear).
// - Lost 51+ health since tagging in (g_tag_in_health): chance_check(250).
// - Otherwise, after 2701+ frames in (g_tag_time_in), with the partner (slot ^ 1) present and its flags_lo
//   0x8 set (on the apron): chance_check(250).
s32 ai_wants_tag_out(Wrestler *w) {
    // flags_hi & 0 / flags_lo & InRing: the 64-bit flag pair tested as two words.
    if (!(w->flags_lo & flags_lo::InRing))
        return 0;
    if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag))  // two teams (tag match)
        return 0;
    if (mem_u16(A_MATCH_RULES) & match_rules::NoTag)  // tag rules off
        return 0;
    s16 want = 0;
    if (abs_i(mem_s16(A_TAG_HEALTH + w->slot * 2) - w->health) >= 51) {
        if (chance_check(250))
            want = 1;
    } else if (mem_s16(A_TAG_TIMER + w->slot * 2) >= 2701) {
        s8 partner = (s8)(w->slot ^ 1);
        if ((u32)partner >= 4)
            WT_UNDECOMPILED("ai_wants_tag_out: partner slot out of range");  // the original does not check
        if (g_wrestlers[partner].slot != -1) {
            // flags_hi & 0 / flags_lo & OnApron: the partner on the apron.
            if (g_wrestlers[partner].flags_lo & flags_lo::OnApron) {
                if (chance_check(250))
                    want = 1;
            }
        }
    }
    if (want != 0)
        return 1;
    return 0;
}

// N64 0x800DF360: the CPU's noisy reading of a value: the error e = value x (1 - skill / 1000), at most
// value x cap; the result value + e x roll / 1000 - e / 2 for a random roll (rand_pool_next, 0..999), not
// below 0. Doubles where the original converts.
// Revenge: ai_perceive (0x800ADE4C). Same, but the doubles are divisions here (skill / 1000.0,
// roll / 1000.0, error / 2.0, not x 0.001 / x 0.5), the sum is (roll / 1000 x e + value) - e / 2 in that
// order, and value x cap is computed first.
f32 ai_perceive(f32 value, f32 cap) {
    f32 max_error = value * cap;
    f32 fraction = (f32)(1.0 - (f64)g_ai_cur_block->skill / 1000.0);
    f32 error = value * fraction;
    if (max_error < error)
        error = max_error;
    s16 roll = rand_pool_next();
    f32 result = (f32)((f64)roll / 1000.0 * (f64)error + (f64)value - (f64)error / 2.0);
    if ((f64)result < 0.0)
        result = 0.0f;
    return result;
}

// N64 0x800DF548: the CPU's perceived values (ai_perceive, all with a 30% cap): own and opponent's health,
// spirit and escape; the x/z distance between the two pelvises (20% cap); then the where-class bit of AI
// flags 0x10000-0x1000000 by where each of the two stands (ring / apron / floor).
// Revenge: ai_update_perception (0x800ADB44). Different:
// - every cap is 0.3 (Revenge 0.1 / 0.3 / 0.1 / 0.2 / 0.3 / 0.3), and the order is own health, opponent's
//   health, own spirit, opponent's spirit, own escape, opponent's escape;
// - the distance is measured anew (vec_xy_dist_angle between the two point_120s), not taken from the block's dist;
// - the ring / apron bits are flags_lo 0x4 / 0x8.
// - Where-class: self in the ring 0x10000 / 0x20000 / 0x40000 (opponent in the ring / on the apron /
//   elsewhere); self on the apron 0x80000 / 0x100000 / 0x200000; elsewhere 0x400000 / 0x800000 / 0x1000000.
void ai_update_perception() {
    g_ai_cur_block->a16 = (s16)(s32)ai_perceive((f32)g_ai_self->health, 0.3f);  // own health
    g_ai_cur_block->a24 = (s16)(s32)ai_perceive((f32)g_ai_opp->health, 0.3f);   // opponent's health
    g_ai_cur_block->a18 = (s16)(s32)ai_perceive((f32)g_ai_self->spirit, 0.3f);  // own spirit
    g_ai_cur_block->a26 = (s16)(s32)ai_perceive((f32)g_ai_opp->spirit, 0.3f);   // opponent's spirit
    g_ai_cur_block->a1a = (s16)(s32)ai_perceive((f32)g_ai_self->escape, 0.3f);  // own escape counter
    g_ai_cur_block->a28 = (s16)(s32)ai_perceive((f32)g_ai_opp->escape, 0.3f);   // opponent's escape counter
    f32 distance = vec_xy_dist_angle(&g_ai_self->point_120, &g_ai_opp->point_120, nullptr);
    g_ai_cur_block->dist_p = ai_perceive(distance, 0.2f);
    g_ai_cur_block->flags &= (u32)~ai_flags::WhereClass;  // clear the where-class bits 0x10000-0x1000000
    // Each test is a 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    u32 where;
    if (g_ai_self->flags_lo & flags_lo::InRing) {  // self in the ring
        if (g_ai_opp->flags_lo & flags_lo::InRing)
            where = ai_flags::RingVsRing;  // opponent in the ring
        else if (g_ai_opp->flags_lo & flags_lo::OnApron)
            where = ai_flags::RingVsApron;  // opponent on the apron
        else
            where = ai_flags::RingVsFloor;  // opponent elsewhere (the floor)
    } else if (g_ai_self->flags_lo & flags_lo::OnApron) {  // self on the apron
        if (g_ai_opp->flags_lo & flags_lo::InRing)
            where = ai_flags::ApronVsRing;
        else if (g_ai_opp->flags_lo & flags_lo::OnApron)
            where = ai_flags::ApronVsApron;
        else
            where = ai_flags::ApronVsFloor;
    } else {  // self elsewhere (the floor)
        if (g_ai_opp->flags_lo & flags_lo::InRing)
            where = ai_flags::FloorVsRing;
        else if (g_ai_opp->flags_lo & flags_lo::OnApron)
            where = ai_flags::FloorVsApron;
        else
            where = ai_flags::FloorVsFloor;
    }
    g_ai_cur_block->flags |= where;
}

// N64 0x800DFA10: AI mode 1, a grapple attempt: A, then a follow-up mode by the CPU's state.
// Revenge: ai_mode_1_engage (0x800AE1D4). No difference found beyond the numbers (states 1 / 39 go on,
// 61 waits); the mode is set through ai_set_mode, not inline.
// - Step 0: A; step 1.
// - Step 1, standing (1) or settling (39): within 160 (perceived) on a skill roll, against an opponent of
//   class 6 mode 31 (block), of class 10 75% mode 11 else mode 29; otherwise mode 0.
// - Step 1, while its own grapple attempt (61) runs: waits.
// - Step 1, anything else: mode 0.
void ai_mode_1_engage() {
    switch (g_ai_cur_block->step) {
    case 0:
        g_ai_cur_block->held = btn::A;
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    case 1:
        switch (g_ai_self->state) {
        case state::Standing:
        case state::SettleAfterAnimation:  // 39
            if ((f64)g_ai_cur_block->dist_p < 160.0 && chance_check(g_ai_cur_block->skill)) {
                switch (g_ai_cur_block->opp_class) {
                case 6:
                    ai_set_mode(ai_mode::HoldBlock);  // 31
                    return;
                case 10:
                    if (chance_check(750))
                        ai_set_mode(ai_mode::PressLButton);  // 11
                    else
                        ai_set_mode(ai_mode::WaitThenGrapple);  // 29
                    return;
                }
            }
            ai_set_mode(ai_mode::Think);
            break;
        case state::GrappleAttempt:  // 61: wait
            break;
        default:
            ai_set_mode(ai_mode::Think);
            break;
        }
        break;
    }
}

// N64 0x800DFCD4: AI mode 3: a strike (B, half the time with the whole d-pad) and, once standing again, a
// repeat or a reaction to the opponent.
// Revenge: ai_mode_3_strike (0x800AE46C). Different: the repeat within 160 is chance_check(250) alone (no
// skill roll before it); the step-1 state is 29 (Revenge's 30); the mode is set through ai_set_mode.
// - Step 0: held B; 50% held B | d-pad instead; step 1.
// - Step 1: in state 29 (strike) step 2, else mode 0.
// - Step 2: waits until standing (state 1). Then within 160 (perceived): 25% back to step 0; else on a
//   skill roll: an opponent standing (1) or blocking (57) mode 1; class 6 holds R, class 10 50% A else L;
//   then mode 0 (also without the roll or out of reach).
void ai_mode_3_strike() {
    switch (g_ai_cur_block->step) {
    case 0:
        g_ai_cur_block->held = btn::B;
        if (chance_check(500))
            g_ai_cur_block->held = (u16)(btn::B | btn::DPad);  // 0x4F00
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    case 1:
        if (g_ai_self->state == state::Strike) {  // 29
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        } else {
            ai_set_mode(ai_mode::Think);
        }
        break;
    case 2:
        switch (g_ai_self->state) {
        case state::Standing:
            if ((f64)g_ai_cur_block->dist_p < 160.0) {
                if (chance_check(250)) {
                    g_ai_cur_block->step = 0;
                    return;
                }
                if (chance_check(g_ai_cur_block->skill)) {
                    switch (g_ai_opp->state) {
                    case state::Standing:
                    case state::Blocking:  // 57
                        ai_set_mode(ai_mode::EngageNearbyOpponent);  // 1
                        return;
                    }
                    switch (g_ai_cur_block->opp_class) {
                    case 6:
                        g_ai_cur_block->held = btn::R;
                        break;
                    case 10:
                        if (chance_check(500))
                            g_ai_cur_block->held = btn::A;
                        else
                            g_ai_cur_block->held = btn::L;
                        break;
                    }
                }
            }
            ai_set_mode(ai_mode::Think);
            break;
        case state::Strike:                // 29: wait
        case state::SettleAfterAnimation:  // 39: wait
            break;
        default:  // wait (the same target as 29 / 39)
            break;
        }
        break;
    }
}

// N64 0x800DFF84: AI mode 4: holds R for a short random time (rand_pool_next & 0xC, then down below 0).
// Revenge: ai_mode_4_hold_r (0x800AE6B4). No difference found (the timer is the block's +0x0E, read with
// lh; the mode is set through ai_set_mode).
// - Step 0: holds R and sets the timer to rand_pool_next & 0xC; step 1.
// - Step 1: holds R and counts the timer down; mode 0 once it goes below 0.
void ai_mode_4_hold_r() {
    switch (g_ai_cur_block->step) {
    case 0: {
        g_ai_cur_block->held = btn::R;
        s16 roll = rand_pool_next();
        g_ai_cur_block->a0e = (s16)(roll & 0xC);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    }
    case 1:
        g_ai_cur_block->held = btn::R;
        g_ai_cur_block->a0e = (s16)(g_ai_cur_block->a0e - 1);
        if (g_ai_cur_block->a0e < 0)
            ai_set_mode(ai_mode::Think);
        break;
    }
}

// N64 0x800E02D4: AI mode 7: a run (C-down, with a d-pad direction) and an attack at its end.
// Revenge: ai_mode_7_evade (0x800AE8E8). Different:
// - the skill roll is on skill x 1.3;
// - against an opponent of class 6 / 10 it holds R and L together (0x30), not one of them on a 50% roll;
// - in step 2 the states 6 and 7 wait too;
// - the run direction comes from ai_evade_direction (Revenge's ai_evade_direction).
// - Step 0: C-down, and the d-pad of the run direction (ai_evade_direction, d-pad table 0x800E7090) added:
//   with AI flag 0x02 when the learnt s16 +0x1C of the CPU's g_strike_learn record is below its +0x14,
//   else on a 50% roll; nothing for direction -1. Step 1.
// - Step 1: running (3), at the run's state_step 2: within 170 (perceived) on a roll of skill x 1.3 against
//   an opponent of class 6 or 10 holds R | L and goes to step 2; otherwise within a learnt reach (f32 +0x18
//   of g_strike_learn with flags86 0x01, else +0x10) holds B and goes to step 2. Rebounding (4): step 2.
//   Anything else: mode 0.
// - Step 2: running: presses the whole d-pad; rebounding (4), 6 or 7 waits; anything else mode 0.
void ai_mode_7_evade() {
    switch (g_ai_cur_block->step) {
    case 0: {
        g_ai_cur_block->held = btn::CDown;
        s16 dir = ai_evade_direction();
        if (g_ai_cur_block->flags & ai_flags::UseLearntTiming) {  // AI flag 0x02
            if (dir != -1) {
                // g_strike_learn[slot]: s16 +0x14 / +0x1C (learnt counts).
                u32 learn_record = A_AI_MOVE_REACH + (u32)(g_ai_self->slot * 64);
                if (mem_s16(learn_record + 0x1C) < mem_s16(learn_record + 0x14))
                    // 0x800E7090: u16[8] d-pad bits per direction (Revenge's dir8 buttons table)
                    g_ai_cur_block->held = (u16)(g_ai_cur_block->held | mem_u16(A_DIR8_BUTTONS + (u32)(dir * 2)));
            }
        } else if (dir != -1) {
            if (chance_check(500))
                g_ai_cur_block->held = (u16)(g_ai_cur_block->held | mem_u16(A_DIR8_BUTTONS + (u32)(dir * 2)));
        }
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    }
    case 1:
        switch (g_ai_self->state) {
        case state::Running: {  // 3
            if (g_ai_self->state_step != 2)
                break;
            if ((f64)g_ai_cur_block->dist_p < 170.0 &&
                chance_check((s16)(s32)((f64)g_ai_cur_block->skill * 1.3))) {
                switch (g_ai_cur_block->opp_class) {
                case 6:
                case 10:
                    g_ai_cur_block->held = (u16)(btn::R | btn::L);  // 0x30
                    g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                    return;
                }
            }
            f32 reach;
            // g_strike_learn[slot]: f32 +0x18 with flags86 0x01, else f32 +0x10 (learnt strike reaches).
            if (g_ai_self->flags86 & flags86::Directed)
                reach = mem_f32(A_AI_MOVE_REACH + (u32)(g_ai_self->slot * 64) + 0x18);
            else
                reach = mem_f32(A_AI_MOVE_REACH + (u32)(g_ai_self->slot * 64) + 0x10);
            if (g_ai_cur_block->dist_p < reach) {
                g_ai_cur_block->held = btn::B;
                g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
            }
            break;
        }
        case state::RunningRopeRebound:  // 4
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
            break;
        default:
            ai_set_mode(ai_mode::Think);
            break;
        }
        break;
    case 2:
        switch (g_ai_self->state) {
        case state::Running:  // 3
            g_ai_cur_block->pressed = btn::DPad;  // the whole d-pad
            break;
        case state::RunningRopeRebound:    // 4
        case state::RunningRButtonMove:    // 6
        case state::RunningShoulderBlock:  // 7
            break;
        default:
            ai_set_mode(ai_mode::Think);
            break;
        }
        break;
    }
}

// N64 0x800E0AA4: AI mode 9, meeting a runner face to face: once facing it, waits for it to come within
// 150 (or 100), then holds A (with the d-pad half the time) for a few frames into the grapple attempt.
// Revenge: ai_mode_9_meet_runner (0x800AEEC8). Different:
// - no SPECIAL / header-trait stick case;
// - step 0 picks step 1 on chance_check(700) (not 500);
// - steps 1 / 2 are 150 / 100 with timers 15 / 10 (Revenge 200 / 150 with 15 / 3), and pick a held d-pad
//   word (block +0x0A: 0x0F00 on a 50% roll, else 0) that step 3 holds with A;
// - step 4 holds nothing, and waits in state 61 or 72;
// - the mode is set through ai_set_mode.
// - Step 0: facing 1793+ away from the opponent's facing: step 1 (70%) or 2. Otherwise: opponent class
//   not 5: mode 0.
// - Steps 1 / 2: perceived distance under 150 / 100: timer 15 / 10, step 3, d-pad word 0x0F00 or 0 50 / 50.
//   Otherwise: opponent class not 5: mode 0.
// - Step 3: counts the timer down; while above 0 holds A | the d-pad word. Standing (1) waits, the grapple
//   attempt (61) goes to step 4, anything else mode 0.
// - Step 4: in state 61 or 72 waits; anything else mode 0.
void ai_mode_9_meet_runner() {
    switch ((u16)g_ai_cur_block->step) {  // the original switches on the step read with lhu
    case 0: {
        s32 apart = abs_i(angle_diff(g_ai_self->facing, g_ai_opp->facing));
        if (apart >= 1793) {
            if (chance_check(700))
                g_ai_cur_block->step = 1;
            else
                g_ai_cur_block->step = 2;
            return;
        }
        if (g_ai_cur_block->opp_class != 5)
            ai_set_mode(ai_mode::Think);
        break;
    }
    case 1:
        if ((f64)g_ai_cur_block->dist_p < 150.0) {  // f64 constant 0x800E92D0
            g_ai_cur_block->a0e = 15;
            g_ai_cur_block->step = 3;
            if (chance_check(500))
                g_ai_cur_block->a0a = btn::DPad;  // 0x0F00
            else
                g_ai_cur_block->a0a = 0;
            return;
        }
        if (g_ai_cur_block->opp_class != 5)
            ai_set_mode(ai_mode::Think);
        break;
    case 2:
        if ((f64)g_ai_cur_block->dist_p < 100.0) {
            g_ai_cur_block->a0e = 10;
            g_ai_cur_block->step = 3;
            if (chance_check(500))
                g_ai_cur_block->a0a = btn::DPad;  // 0x0F00
            else
                g_ai_cur_block->a0a = 0;
            return;
        }
        if (g_ai_cur_block->opp_class != 5)
            ai_set_mode(ai_mode::Think);
        break;
    case 3:
        g_ai_cur_block->a0e = (s16)(g_ai_cur_block->a0e - 1);
        if (g_ai_cur_block->a0e > 0)
            g_ai_cur_block->held = (u16)(g_ai_cur_block->a0a | btn::A);
        switch (g_ai_self->state) {
        case state::Standing:  // wait
            break;
        case state::GrappleAttempt:  // 61
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
            break;
        default:
            ai_set_mode(ai_mode::Think);
            break;
        }
        break;
    case 4:
        switch (g_ai_self->state) {
        case state::GrappleAttempt:              // 61
        case state::CatchWhippedRunnerAttacker:  // 72
            break;
        default:
            ai_set_mode(ai_mode::Think);
            break;
        }
        break;
    }
}

// N64 0x800E10A4: AI mode 12: against a downed opponent, a pick-up (mode 10) or a ground strike (B).
// Revenge: ai_mode_12_strike_downed (0x800AF3DC). No difference found beyond the numbers (the opponent's
// flags_lo 0x8000 picks the learnt threshold; state 78); the threshold is an s16 (lh), the mode set through
// ai_set_mode.
// - Step 0: on a skill roll, when the opponent's perceived escape (+0x22) is above a learnt s16 of the CPU's
//   g_strike_learn record (+0x34 with the opponent's flags_lo 0x8000, else +0x2C) + 25: mode 10.
//   Otherwise B and step 1.
// - Step 1: waits while the CPU is in state 78 (the ground attack), then mode 0.
void ai_mode_12_strike_downed() {
    switch (g_ai_cur_block->step) {
    case 0:
        if (chance_check(g_ai_cur_block->skill)) {
            s16 threshold;
            // flags_hi & 0 / flags_lo & FaceDown of the opponent: only flags_lo counts.
            // g_strike_learn[slot]: s16 +0x34 / +0x2C (learnt escape thresholds).
            if (g_ai_opp->flags_lo & flags_lo::FaceDown)
                threshold = mem_s16(A_AI_MOVE_REACH + (u32)(g_ai_self->slot * 64) + 0x34);
            else
                threshold = mem_s16(A_AI_MOVE_REACH + (u32)(g_ai_self->slot * 64) + 0x2C);
            threshold = (s16)(threshold + 25);
            if (threshold < g_ai_cur_block->a28) {  // the opponent's perceived escape
                ai_set_mode(ai_mode::PickUpDownedOpponent);  // 10
                return;
            }
        }
        g_ai_cur_block->held = btn::B;
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    case 1:
        if (g_ai_self->state != state::BareHandedGroundAttack)  // 78
            ai_set_mode(ai_mode::Think);
        break;
    }
}

// N64 0x800E1350: AI mode 14: grappling as attacker in the lock-up (state 0x3E). Waits 5-20 frames
// (30-45 on a 1% roll), then picks a d-pad direction (table 0x800E7BA0: Up / Down / none) and a button,
// or, from a weak grapple, whips instead (mode 8); in the strike combo (state 0x44) keeps it going.
// Revenge: ai_mode_14_lockup_choose (0x800AF670). Different code:
// - no L / C-down / d-pad-table / weighted-pick-of-buttons cases and no step 3;
// - the wait is (roll & 0xF) + 5 (30 below a roll of 10) instead of the size-class tables;
// - the step 1 cases go by flags78 bits 0x02 (strong or rear), 0x01 (SPECIAL ready), 0x08, and header
//   trait bits 0x01 / 0x80 of both wrestlers;
// - the d-pad comes from ai_weighted_pick (0x800E7BA0);
// - the mode-0 exits go through ai_set_mode.
// - Step 0: the wait in the block's +0x0E; step 1.
// - Step 1 (in 0x3E, else mode 0): when the wait runs out (below 0):
//   - flags78 0x02: a d-pad held; trait 0x01: A 10% / B; else SPECIAL ready (flags78 0x01): 25% A / B
//     50 / 50, else 75% the stick (80), else A+B; else A / B 50 / 50. The button is held too; step 2.
//   - else, without flags78 0x0A: a whip (mode 8) on a roll of 250 (SPECIAL ready, the opponent
//     without flags_lo 0x1000), 0 (either trait 0x80, the opponent's after a skill roll) or 100.
//   - else (or no whip): a d-pad held and A / B 50 / 50 pressed and held; step 2.
// - Step 2: waits in 0x3E; in 0x44 10%: A (SPECIAL ready: 25% A, 50% the stick, else A+B) pressed, a d-pad
//   held with it; else B pressed and one of B / Up / Right / Down / Left held; anything else mode 0.
void ai_mode_14_lockup_choose() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        s16 roll = rand_pool_next();
        if (roll < 10)
            g_ai_cur_block->a0e = (s16)((roll & 0xF) + 30);
        else
            g_ai_cur_block->a0e = (s16)((roll & 0xF) + 5);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        if (g_ai_self->state != state::LockupAttacker) {  // 0x3E grapple (attacker)
            ai_set_mode(ai_mode::Think);  // mode 0 (think)
            return;
        }
        g_ai_cur_block->a0e = (s16)(g_ai_cur_block->a0e - 1);
        if (g_ai_cur_block->a0e >= 0)
            return;
        if (g_ai_self->flags78 & flags78::Strong) {  // strong grapple (grapple_ctx 2)
            g_ai_cur_block->held = (u16)ai_weighted_pick(0x800E7BA0u);  // (bound, d-pad) pairs: Up / Down / none
            if (mem_u32(g_ai_self->attrs + 0x1C) & 0x1) {  // header traits (+0x1C) bit 0
                if (chance_check(100))
                    g_ai_cur_block->pressed = btn::A;  // A
                else
                    g_ai_cur_block->pressed = btn::B;  // B
            } else if (g_ai_self->flags78 & flags78::FinisherMode) {  // SPECIAL ready (grapple_ctx 1)
                if (chance_check(250)) {
                    if (chance_check(500))
                        g_ai_cur_block->pressed = btn::A;  // A
                    else
                        g_ai_cur_block->pressed = btn::B;  // B
                } else if (chance_check(750)) {
                    g_ai_cur_block->stick[0] = 80;  // the stick: the special move
                } else {
                    g_ai_cur_block->pressed = (u16)(btn::A | btn::B);  // A+B
                }
            } else if (chance_check(500)) {
                g_ai_cur_block->pressed = btn::A;  // A
            } else {
                g_ai_cur_block->pressed = btn::B;  // B
            }
            g_ai_cur_block->held = (u16)(g_ai_cur_block->held | g_ai_cur_block->pressed);
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
            return;
        }
        if (!(g_ai_self->flags78 & (flags78::Strong | flags78::Rear))) {  // (Strong is already clear here)
            s16 chance;
            // The original tests a 64-bit flags pair of g_cur_opponent2 (0x800F1674) with a high-word mask
            // of 0: only flags_lo counts.
            if ((g_ai_self->flags78 & flags78::FinisherMode) && !(g_cur_opponent->flags_lo & flags_lo::Special)) {  // SPECIAL ready; the opponent not in SPECIAL
                chance = 250;
            } else if (mem_u32(g_ai_self->attrs + 0x1C) & 0x80) {  // own header trait 0x80
                chance = 0;
            } else if ((mem_u32(g_ai_opp->attrs + 0x1C) & 0x80) && chance_check(g_ai_cur_block->skill)) {  // the opponent's
                chance = 0;
            } else {
                chance = 100;
            }
            if (chance_check(chance)) {
                ai_set_mode(ai_mode::WhipFollowUp);  // mode 8: whip
                return;
            }
        }
        g_ai_cur_block->held = (u16)ai_weighted_pick(0x800E7BA0u);  // (bound, d-pad) pairs: Up / Down / none
        if (chance_check(500))
            g_ai_cur_block->pressed = btn::A;  // A
        else
            g_ai_cur_block->pressed = btn::B;  // B
        g_ai_cur_block->held = (u16)(g_ai_cur_block->held | g_ai_cur_block->pressed);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 2)
        return;
    s16 own_state = g_ai_self->state;
    if (own_state == state::LockupAttacker)  // 0x3E grapple: wait
        return;
    if (own_state != state::StrikeExchangeAttacker) {  // not 0x44 strike combo
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
        return;
    }
    if (chance_check(100)) {
        if (g_ai_self->flags78 & flags78::FinisherMode) {  // SPECIAL ready
            if (chance_check(250))
                g_ai_cur_block->pressed = btn::A;  // A
            else if (chance_check(500))
                g_ai_cur_block->stick[0] = 80;  // the stick: the special move
            else
                g_ai_cur_block->pressed = (u16)(btn::A | btn::B);  // A+B
        } else {
            g_ai_cur_block->pressed = btn::A;  // A
        }
        s16 dpad = ai_weighted_pick(0x800E7BA0u);  // (bound, d-pad) pairs: Up / Down / none
        g_ai_cur_block->held = (u16)(dpad | g_ai_cur_block->pressed);
        return;
    }
    g_ai_cur_block->pressed = btn::B;  // B
    switch ((u32)(s32)rand_pool_next() % 5u) {  // jump table 0x800E92E0 (divu)
    case 0:
        g_ai_cur_block->held = btn::B;  // B
        break;
    case 1:
        g_ai_cur_block->held = btn::DUp;  // up
        break;
    case 2:
        g_ai_cur_block->held = btn::DRight;  // right
        break;
    case 3:
        g_ai_cur_block->held = btn::DDown;  // down
        break;
    case 4:
        g_ai_cur_block->held = btn::DLeft;  // left
        break;
    }
}

// N64 0x800E1B48: AI mode 16: struggling while grappled as defender (own class 3).
// Revenge: ai_mode_16_grappled_struggle (0x800AFEC8). No x 1.2 boost for a skill under 700; mode 0 through
// ai_set_mode.
// - A roll on skill x rate presses A+B+L+R (0xC030); the rate is 0.9 at 129+ perceived health, 1.0 at
//   65-128, 1.2 below 65, x 0.6.
// - Mode 0 once the class is not 3.
void ai_mode_16_grappled_struggle() {
    f32 rate;
    if (g_ai_cur_block->a16 >= 129)  // own perceived health
        rate = 0.9f;
    else if (g_ai_cur_block->a16 >= 65)
        rate = 1.0f;
    else
        rate = 1.2f;
    rate = (f32)((f64)rate * 0.6);  // f64 at 0x800E9300
    if (chance_check((s16)(s32)((f32)g_ai_cur_block->skill * rate)))
        g_ai_cur_block->pressed = (u16)(btn::A | btn::B | btn::L | btn::R);  // A+B+L+R
    if (g_ai_cur_block->self_class != 3)  // no longer grappled as defender
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E1C8C: AI mode 17: being whipped (own class 5): tries the reversal.
// Revenge: ai_mode_17_whip_reverse (0x800AFFE0). Different:
// - the rate is inlined with its own bands (1.3 / 1.0 / 0.9, a healthy CPU reverses more) instead of
//   ai_struggle_rate;
// - the button is B or A 50 / 50 instead of B;
// - mode 0 through ai_set_mode.
// Here:
// - A roll on skill x rate (1.3 at 129+ perceived health, 1.0 at 65-128, 0.9 below 65, x 0.6) presses B or
//   A 50 / 50 (the reversal).
// - Mode 0 once the class is not 5.
void ai_mode_17_whip_reverse() {
    f32 rate;
    if (g_ai_cur_block->a16 >= 129)  // own perceived health
        rate = 1.3f;
    else if (g_ai_cur_block->a16 >= 65)
        rate = 1.0f;
    else
        rate = 0.9f;
    rate = (f32)((f64)rate * 0.6);  // f64 at 0x800E9310
    if (chance_check((s16)(s32)((f32)g_ai_cur_block->skill * rate))) {
        if (chance_check(500))
            g_ai_cur_block->pressed = btn::B;  // B
        else
            g_ai_cur_block->pressed = btn::A;  // A
    }
    if (g_ai_cur_block->self_class != 5)  // no longer being whipped
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E1F64: AI mode 19: standing and watching for 8-39 frames.
// Revenge: ai_mode_19_wait (0x800B015C). Different:
// - the wait is (rand & 0x1F) + 8 (Revenge rand % 28 + 8);
// - the standing test is the own class (1) instead of the state, and it and the 130 / opponent-state tests
//   run every frame, also after the wait ran out and mode 0 was set (so mode 0 can be set two or three
//   times in a frame);
// - mode changes through ai_set_mode.
// - Step 0: the wait (block +0x0E); step 1.
// - Step 1: the countdown. When the wait runs out (below 0): a CPU that may act, the opponent's state
//   unchanged and more than 170 away goes to mode 7 on a 20% roll, else mode 0.
// - Step 1, every frame: it also ends (mode 0) within 130, or once the CPU is not standing (class 1) or
//   the opponent's state changed.
void ai_mode_19_wait() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->a0e = (s16)((rand_pool_next() & 0x1F) + 8);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    g_ai_cur_block->a0e = (s16)(g_ai_cur_block->a0e - 1);
    if (g_ai_cur_block->a0e < 0) {
        if (wrestler_may_act(g_ai_self) && g_ai_cur_block->opp_state_at_mode == g_ai_opp->state &&
            170.0 < (f64)g_ai_cur_block->dist_p && chance_check(200)) {  // f64 at 0x800E9320
            ai_set_mode(ai_mode::EvadeAndCounter);  // mode 7
            return;
        }
        ai_set_mode(ai_mode::Think);  // mode 0 (think); the tests below still run
    }
    if ((f64)g_ai_cur_block->dist_p < 130.0)  // f64 at 0x800E9328
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
    if (g_ai_cur_block->self_class != 1 || g_ai_cur_block->opp_state_at_mode != g_ai_opp->state)  // not standing
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E2324: AI mode 21: from the floor, C-up pressed with the d-pad toward the ring's centre held, to
// climb in (state 0x55).
// Revenge: ai_mode_21_apron (0x800B0518). The direction is angle_dir8_back of the CPU's position angle
// (vec_xz_angle) with the d-pad table 0x800E7090; standing, step 0 just waits (no tag-match / apron test);
// no flags_lo exit test after step 0; the climbing state is 0x55; mode changes through ai_set_mode.
// - Step 0: C-up pressed, the d-pad held; standing (1): wait; in 0x55: step 1; else mode 0.
// - Step 1: C-up held on a 50% roll; waits in 0x55, else mode 0.
void ai_mode_21_apron() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->pressed = btn::CUp;  // C-up
        s32 angle = vec_xz_angle(g_ai_self->pos.x, g_ai_self->pos.z);
        s16 dir = angle_dir8_back(angle);  // half a turn added: toward the centre
        g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)dir);  // u16 d-pad per dir8
        s16 own_state = g_ai_self->state;
        if (own_state == state::Standing)  // stand: wait
            return;
        if (own_state == state::ClimbOnto) {  // 0x55 climbing in
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
            return;
        }
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
        return;
    }
    if (step != 1)
        return;
    if (chance_check(500))
        g_ai_cur_block->held = btn::CUp;  // C-up
    if (g_ai_self->state != state::ClimbOnto)  // 0x55
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E2498: AI mode 22: C-up pressed with the d-pad toward the opponent (ai_steer) held, to go out
// through the ropes (state 0x54).
// Revenge: ai_mode_22_leave_ring (0x800B06F0). No difference found beyond the numbers: the d-pad comes from
// ai_steer (the same dir8 / table lookup), the state is 0x54, mode 0 through ai_set_mode.
// - Step 0: C-up pressed, the d-pad held; standing (1): wait; in 0x54: step 1; else mode 0.
// - Step 1: C-up held on a 50% roll; waits in 0x54, else mode 0.
void ai_mode_22_leave_ring() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->pressed = btn::CUp;  // C-up
        g_ai_cur_block->held = ai_steer();  // the d-pad toward the opponent
        s16 own_state = g_ai_self->state;
        if (own_state == state::Standing)  // stand: wait
            return;
        if (own_state == state::DropDown) {  // 0x54 through the ropes
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
            return;
        }
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
        return;
    }
    if (step != 1)
        return;
    if (chance_check(500))
        g_ai_cur_block->held = btn::CUp;  // C-up
    if (g_ai_self->state != state::DropDown)  // 0x54
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E2950: AI mode 27: circling the opponent: picks a d-pad direction (toward the opponent 40% of the
// time, else 2-6 eighths of a turn off it; two eighths either way when the CPU is far from the centre and
// its outward direction is within 768 of the direction to the opponent) for 5-36 frames.
// Revenge: ai_mode_27_approach (0x800B0C90). Same plan, but:
// - the distance from the centre is vec_xy_dist_angle (x and y, see below);
// - the dead "roll < 400" test is in the source;
// - step 1 holds first, then counts;
// - when the wait runs out an unchanged opponent state (any state, not only other than 1) gives 40% mode 7
//   beyond 170, else 25% a new plan (Revenge 15%), else mode 0;
// - the standing / opponent-state tests use the own class (1) and run every frame, also after mode 0 was
//   set;
// - mode changes through ai_set_mode.
// - Step 0: the d-pad (block +0x0A) and the wait (+0x0E); step 1.
// - Step 1: holds the d-pad; counts down; the tests above.
void ai_mode_27_approach() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        Vec3 centre;  // sp+0x24: the ring's centre
        centre.x = 0.0f;
        // ? The original never writes y (sp+0x28 keeps stack garbage), and vec_xy_dist_angle reads +0 and +4 (x and
        // y), so the "from the centre" distance below uses point_120.y minus that garbage. 0 here.
        centre.y = 0.0f;
        centre.z = 0.0f;
        s16 to_opp = dir8_to(&g_ai_self->point_120, &g_ai_opp->point_120);
        f32 from_centre = vec_xy_dist_angle(&centre, &g_ai_self->point_120, nullptr);
        if (100.0 < (f64)from_centre) {
            s16 outward = dir8_to(&centre, &g_ai_self->point_120);
            // s32 angle per dir8 0-7 at g_dir8_angles + 4 (0x800E70A0).
            s32 diff = abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)outward),
                                        mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)to_opp)));
            if (diff < 768) {
                s16 side;
                if (chance_check(500))
                    side = 2;
                else
                    side = -2;
                g_ai_cur_block->a0a = mem_u16(A_DIR8_BUTTONS + 2u * (u32)((to_opp + side) & 7));  // u16 d-pad per dir8
                g_ai_cur_block->a0e = (s16)((rand_pool_next() & 0x1F) + 5);
                g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                return;
            }
        }
        s16 offset;
        s16 roll = rand_pool_next();
        if (roll < 400) {
            offset = 0;
        } else if (roll < 400) {  // (never true: the same roll was just tested)
            if (chance_check(500))
                offset = 1;
            else
                offset = -1;
        } else {
            offset = (s16)((s32)rand_pool_next() % 5 + 2);
        }
        g_ai_cur_block->a0a = mem_u16(A_DIR8_BUTTONS + 2u * (u32)((to_opp + offset) & 7));  // u16 d-pad per dir8
        g_ai_cur_block->a0e = (s16)((rand_pool_next() & 0x1F) + 5);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    g_ai_cur_block->held = g_ai_cur_block->a0a;
    g_ai_cur_block->a0e = (s16)(g_ai_cur_block->a0e - 1);
    if (g_ai_cur_block->a0e < 0) {
        if (g_ai_cur_block->opp_state_at_mode == g_ai_opp->state) {
            if (chance_check(400) && 170.0 < (f64)g_ai_cur_block->dist_p) {  // f64 at 0x800E9330
                ai_set_mode(ai_mode::EvadeAndCounter);  // mode 7
                return;
            }
            if (chance_check(250)) {
                g_ai_cur_block->step = (s16)(g_ai_cur_block->step - 1);  // a new plan
                return;
            }
        }
        ai_set_mode(ai_mode::Think);  // mode 0 (think); the test below still runs
    }
    if (g_ai_cur_block->self_class != 1 || g_ai_cur_block->opp_state_at_mode != g_ai_opp->state)  // not standing
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E3060: AI mode 30: backing off: runs away from the opponent (the dir8 from it to the CPU, turned
// two eighths either way when the CPU is far from the centre and its outward direction is within 768 of
// it), C-down held with the d-pad, for 8-15 frames; then the whole d-pad pressed while running, until the
// run ends.
// Revenge: ai_mode_30_run_at (0x800B1240). Same steps; the distance from the centre is vec_xy_dist_angle (x and y,
// see below) instead of an x/z distance; mode 0 through ai_set_mode.
// - Step 0: the direction and C-down held; the wait (+0x0E) (rand & 7) + 8; step 1.
// - Step 1: countdown; below 0: the whole d-pad pressed, step 2.
// - Step 2: running (3): the whole d-pad pressed; rebound (4): wait; else mode 0.
void ai_mode_30_run_at() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        Vec3 centre;  // sp+0x24: the ring's centre
        centre.x = 0.0f;
        // ? The original never writes y (sp+0x28 keeps stack garbage), and vec_xy_dist_angle reads +0 and +4 (x and
        // y), so the "from the centre" distance below uses point_120.y minus that garbage. 0 here.
        centre.y = 0.0f;
        centre.z = 0.0f;
        s16 run_dir = dir8_to(&g_ai_opp->point_120, &g_ai_self->point_120);  // away from the opponent
        f32 from_centre = vec_xy_dist_angle(&centre, &g_ai_self->point_120, nullptr);
        if (100.0 < (f64)from_centre) {
            s16 outward = dir8_to(&centre, &g_ai_self->point_120);
            // s32 angle per dir8 0-7 at g_dir8_angles + 4 (0x800E70A0).
            s32 diff = abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)outward),
                                        mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)run_dir)));
            if (diff < 768) {
                s16 side;
                if (chance_check(500))
                    side = 2;
                else
                    side = -2;
                run_dir = (s16)((run_dir + side) & 7);
            }
        }
        g_ai_cur_block->held = (u16)(mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)run_dir) | btn::CDown);  // d-pad per dir8 + C-down
        g_ai_cur_block->a0e = (s16)((rand_pool_next() & 0x7) + 8);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        g_ai_cur_block->a0e = (s16)(g_ai_cur_block->a0e - 1);
        if (g_ai_cur_block->a0e < 0) {
            g_ai_cur_block->pressed = btn::DPad;  // the whole d-pad: stop the run
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        }
        return;
    }
    if (step != 2)
        return;
    s16 own_state = g_ai_self->state;
    if (own_state == state::Running) {  // run
        g_ai_cur_block->pressed = btn::DPad;  // the whole d-pad
        return;
    }
    if (own_state == state::RunningRopeRebound)  // rebound: wait
        return;
    ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E3998: AI mode 35: a running attack: C-down to start a run; running, at the run's step 2: against
// an opponent not in class 14 and on a skill roll, past 160 either the whole d-pad pressed or L+R held
// (50 / 50); otherwise B held when the true distance is under the learned corner-strike reach
// (g_strike_learn entry 4). A rebound goes on to step 2, which waits out the rebound and states 6 / 7.
// Revenge: ai_mode_35_grapple_move (0x800B19AC). Same steps; the far branch holds L+R (0x30) instead of R;
// the reach is g_strike_learn entry 4 (slot 128) at 0x800F1890; mode 0 through ai_set_mode.
// - Step 0: hold C-down, step 1.
// - Step 1: running (3), its step 2: the far or the near branch; rebound (4): step 2; else mode 0.
// - Step 2: running (3): the whole d-pad pressed; 4, 6, 7: wait; else mode 0.
void ai_mode_35_grapple_move() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->held = btn::CDown;  // C-down: run
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {  // run
            if (g_ai_self->state_step != 2)
                return;
            if (g_ai_cur_block->opp_class != 14 && chance_check(g_ai_cur_block->skill) &&  // 14: whipped into the corner
                160.0 < (f64)g_ai_cur_block->dist_p) {
                if (chance_check(500))
                    g_ai_cur_block->pressed = btn::DPad;  // the whole d-pad
                else
                    g_ai_cur_block->held = (u16)(btn::L | btn::R);  // L+R
                g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                return;
            }
            // g_strike_learn[slot] entry 4: the learned reach of slot 128 (64 bytes a wrestler).
            if (g_ai_cur_block->dist < mem_f32(A_AI_MOVE_REACH + 0x20u + 64u * (u32)(s32)g_ai_self->slot)) {
                g_ai_cur_block->held = btn::B;  // B
                g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
            }
            return;
        }
        if (own_state == state::RunningRopeRebound) {  // rebound
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
            return;
        }
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
        return;
    }
    if (step != 2)
        return;
    s16 own_state = g_ai_self->state;
    if (own_state == state::Running) {  // run
        g_ai_cur_block->pressed = btn::DPad;  // the whole d-pad
        return;
    }
    if (own_state == state::RunningRopeRebound || own_state == state::RunningRButtonMove ||
        own_state == state::RunningShoulderBlock)  // 4, 6, 7: wait
        return;
    ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E3D18: AI mode 37: struggling while dazed (own class 9).
// Revenge: ai_mode_37_react_dazed (0x800B1C3C). Different:
// - the rate is inlined (x 0.5) instead of ai_struggle_rate;
// - the second roll is skill x 1.5 (not 1.25);
// - class 10 gives A 80% (not 50%); only class 6 gives R (not 6 / 17 / 23);
// - the end test is the own class (9) instead of states 45-47, and the new mode reruns at once.
// Here:
// - A roll on skill x rate (0.9 at 129+ perceived health, 1.0 at 65-128, 1.2 below 65, x 0.5).
// - Passing it, a skill x 1.5 roll picks the button by the opponent's class (10: A 80% or L; 6: R; else B),
//   B when it fails; the button goes into +0x0A and is pressed and held.
// - Failing the first roll only holds +0x0A again.
// - Then, out of class 9, mode 0 run at once (ai_set_mode_now).
void ai_mode_37_react_dazed() {
    f32 rate;
    if (g_ai_cur_block->a16 >= 129)  // own perceived health
        rate = 0.9f;
    else if (g_ai_cur_block->a16 >= 65)
        rate = 1.0f;
    else
        rate = 1.2f;
    rate = (f32)((f64)rate * 0.5);
    if (chance_check((s16)(s32)((f32)g_ai_cur_block->skill * rate))) {
        if (chance_check((s16)(s32)((f64)g_ai_cur_block->skill * 1.5))) {
            if (g_ai_cur_block->opp_class == 10) {  // a grapple attempt
                if (chance_check(800))
                    g_ai_cur_block->a0a = btn::A;  // A
                else
                    g_ai_cur_block->a0a = btn::L;  // L
            } else if (g_ai_cur_block->opp_class == 6) {  // striking
                g_ai_cur_block->a0a = btn::R;  // R (block)
            } else {
                g_ai_cur_block->a0a = btn::B;  // B
            }
        } else {
            g_ai_cur_block->a0a = btn::B;  // B
        }
        g_ai_cur_block->pressed = g_ai_cur_block->a0a;
        g_ai_cur_block->held = g_ai_cur_block->a0a;
    } else {
        g_ai_cur_block->held = g_ai_cur_block->a0a;  // keep holding the last button
    }
    if (g_ai_cur_block->self_class != 9)  // no longer dazed
        ai_set_mode_now(ai_mode::Think);  // mode 0 (think), run this frame
}

// N64 0x800E3F94: AI mode 38, getting up (state 0x3C): R (0x10) through the crouch, then a reaction to
// what the opponent does (L, B, or a counter mode once up).
// Revenge: ai_mode_38_get_up (0x800B1E04). Same three steps, but:
// - the reactions in the crouch never hold A and never end the mode: B sets step 2 (wait for the get-up
//   attack), L counts the step on;
// - opponent's state unchanged since the mode started: chance_check(50) (not 150), then 0-449 L and step 1,
//   450-899 B and step 2, 900+ step 1;
// - the skill roll's reactions: opponent class 1 or 10 B and step 2, class 6 L and step 1, else re-note the
//   opponent's state (no class 18);
// - failing the skill roll: 0-449 B and step 2 (not A / B and mode 0), 450-899 L and step 1, 900+ nothing
//   held and step 1.
// - Step 0, get-up step 2 (the crouch): far (160+) or not near (block flags 0x01110000 clear): step on.
//   Else R, and facing within 170 of the angle to the opponent (+0x38): the reactions above.
// - Step 0, get-up steps 0-1: a skill roll within 160 holds R; later steps: step on.
// - Step 0 end: not in state 0x3C: mode 0.
// - Step 1: in 0x3C wait; standing (1) or settling (0x27): a skill roll, then class 6 R, class 10 mode
//   29 / 28 by chance_check(500); anything else mode 0.
// - Step 2: not in state 0x20 (get-up attack): mode 0.
void ai_mode_38_get_up() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        if (g_ai_self->state_step == 2) {
            // SamePlace (0x01110000): the where-class bits for both in the same place.
            if ((f64)g_ai_cur_block->dist_p < 160.0 && (g_ai_cur_block->flags & ai_flags::SamePlace)) {
                g_ai_cur_block->held = btn::R;  // R
                s32 facing_off = abs_i(angle_diff(g_ai_self->facing, g_ai_cur_block->angle));
                if (facing_off < 170) {
                    if (g_ai_cur_block->opp_state_at_mode != g_ai_opp->state) {
                        // The opponent has changed state since the mode started.
                        if (chance_check(800)) {
                            if (chance_check(g_ai_cur_block->skill)) {
                                s16 opp_class = g_ai_cur_block->opp_class;
                                if (opp_class == 1 || opp_class == 10) {
                                    g_ai_cur_block->held |= btn::B;  // B
                                    g_ai_cur_block->step = 2;
                                } else if (opp_class == 6) {
                                    g_ai_cur_block->held |= btn::L;  // L
                                    g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                                } else {
                                    g_ai_cur_block->opp_state_at_mode = g_ai_opp->state;
                                }
                            } else {
                                s16 roll = rand_pool_next();
                                if (roll < 450) {
                                    g_ai_cur_block->held |= btn::B;  // B
                                    g_ai_cur_block->step = 2;
                                } else if (roll < 900) {
                                    g_ai_cur_block->held |= btn::L;  // L
                                    g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                                } else {
                                    g_ai_cur_block->held = 0;
                                    g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                                }
                            }
                        }
                    } else if (chance_check(50)) {
                        // The opponent has not changed state since the mode started.
                        s16 roll = rand_pool_next();
                        if (roll < 450) {
                            g_ai_cur_block->held |= btn::L;  // L
                            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                        } else if (roll < 900) {
                            g_ai_cur_block->held |= btn::B;  // B
                            g_ai_cur_block->step = 2;
                        } else {
                            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                        }
                    }
                }
            } else {
                g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
            }
        } else if (g_ai_self->state_step < 2) {
            if (chance_check(g_ai_cur_block->skill) && (f64)g_ai_cur_block->dist_p < 160.0)
                g_ai_cur_block->held = btn::R;  // R
        } else {
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        }
        if (g_ai_self->state != state::GetUp)  // 0x3C get-up
            ai_set_mode(ai_mode::Think);
    } else if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Standing || own_state == state::SettleAfterAnimation) {  // 1 / 0x27
            if (chance_check(g_ai_cur_block->skill)) {
                s16 opp_class = g_ai_cur_block->opp_class;
                if (opp_class == 6) {
                    g_ai_cur_block->held = btn::R;  // R
                } else if (opp_class == 10) {
                    if (chance_check(500))
                        ai_set_mode(ai_mode::WaitThenGrapple);  // 29
                    else
                        ai_set_mode(ai_mode::GrappleEvade);  // 28
                } else {
                    ai_set_mode(ai_mode::Think);
                }
            } else {
                ai_set_mode(ai_mode::Think);
            }
        } else if (own_state == state::GetUp) {  // 0x3C get-up: wait
        } else {
            ai_set_mode(ai_mode::Think);
        }
    } else if (step == 2) {
        if (g_ai_self->state != state::GetUpAttack)  // 0x20 get-up attack
            ai_set_mode(ai_mode::Think);
    }
}

// N64 0x800E4DE0: AI mode 43, a strike (B) at an opponent facing away, within the reach the CPU has learned
// for strike entry 7, then a wait while the strike (state 0x1F) runs.
// Revenge: ai_mode_43_strike_facing (0x800B2934). Same test, but:
// - two steps: step 0 is the standing test, step 1 waits in state 0x1F and ends the mode on leaving it;
// - not standing in step 0 ends the mode; there is no opponent-class end test;
// - the reach is g_strike_learn[slot] entry 7 (f32 +0x38 plus s16 +0x3C x 10).
void ai_mode_43_strike_facing() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        if (g_ai_self->state != state::Standing) {  // not standing
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (abs_i(angle_diff(g_ai_self->facing, g_ai_opp->facing)) < 1025)
            return;
        // g_strike_learn[slot]: entry 7 (+0x38 reach f32, +0x3C s16 added x 10), 64 bytes a slot.
        u32 entry = A_AI_MOVE_REACH + ((u32)(s32)g_ai_self->slot << 6);
        f32 reach = (f32)((f64)mem_s16(entry + 0x3C) * 10.0 + (f64)mem_f32(entry + 0x38));
        if (g_ai_cur_block->dist_p < reach) {
            g_ai_cur_block->held = btn::B;  // B
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        }
    } else if (step == 1) {
        if (g_ai_self->state != state::StrikeAtReturningWhippedRunner)  // 0x1F: the strike
            ai_set_mode(ai_mode::Think);
    }
}

// N64 0x800E4F8C: AI mode 44, walking a while toward a ring corner: corner 0 (slot bit 1 set) or corner 2,
// the d-pad direction from joint 1 toward it, held for 5-20 frames while standing.
// Revenge: ai_mode_44_walk_zone (0x800B2A78). Same role (a d-pad held for a random time), but:
// - the direction is toward a corner point (table 0x800E7010) by slot bit 1, through dir8_to and the
//   d-pad table 0x800E7090, not by the CPU's ring zone;
// - the time is (roll & 15) + 5, not roll % 18 + 8;
// - the end tests are the time running out and not standing (state 1), not class 1; both are tested, so
//   ai_set_mode can run twice in one call.
void ai_mode_44_walk_to_corner() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        s16 corner = (g_ai_self->slot & 2) ? ring_corner::FarRight : ring_corner::NearLeft;
        Vec3 corner_spot;
        // 0x800E7010: corner positions (f32 x, z per corner, 8 bytes each).
        corner_spot.x = mem_f32(A_CORNER_SPOTS + (u32)(s32)corner * 8u);
        // ? the original never sets corner_spot.y (stack garbage); dir8_to reads only x and z.
        corner_spot.y = 0.0f;
        corner_spot.z = mem_f32(A_CORNER_SPOTS_Z + (u32)(s32)corner * 8u);
        s16 dir = dir8_to(&g_ai_self->point_120, &corner_spot);
        // 0x800E7090: d-pad bits per direction 0-7.
        g_ai_cur_block->a0a = mem_u16(A_DIR8_BUTTONS + (u32)(s32)dir * 2u);
        s16 roll = rand_pool_next();
        g_ai_cur_block->a0e = (s16)((roll & 0xF) + 5);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
    } else if (step == 1) {
        g_ai_cur_block->held = g_ai_cur_block->a0a;
        g_ai_cur_block->a0e = (s16)(g_ai_cur_block->a0e - 1);
        if (g_ai_cur_block->a0e < 0)
            ai_set_mode(ai_mode::Think);
        if (g_ai_self->state != state::Standing)  // not standing
            ai_set_mode(ai_mode::Think);
    }
}

// N64 0x80092AE4: writes a HUD text quad's four vertices (vtx_set_xy) for `sprite` (s16 width / height at
// +8 / +10, its vertices at +12) placed at (x, y) by the anchors and scales, coloured r, g, b, a; copies the
// sprite's texture (+16) to `node` +16 when a node is given.
// Revenge: hud_text (0x800907A0). Texture coordinates 32 and 32 x (size - 1) - 1 (Revenge 31 and 32 x size - 1).
// - left / top: (f32)x - scaled width x anchor_x, (f32)y - scaled height x anchor_y, in f32;
// - right / bottom: (f64)x + scaled width x (1.0 - anchor_x), the same for y, in f64;
// - vertices: (left, top), (left, bottom), (right, top), (right, bottom).
void hud_text(u32 node, u32 sprite, s16 x, s16 y, f32 anchor_x, f32 anchor_y, f32 scale_x, f32 scale_y, u8 r,
              u8 g, u8 b, u8 a) {
    s16 width = mem_s16(sprite + 8);
    f32 scaled_width = (f32)width * scale_x;
    s16 height = mem_s16(sprite + 10);
    s16 left = (s16)(s32)((f32)x - scaled_width * anchor_x);                           // sp+74
    s16 right = (s16)(s32)((f64)x + (f64)scaled_width * (1.0 - (f64)anchor_x));        // sp+72
    s16 s_far = (s16)((width - 1) << 5);                                                 // sp+66
    s16 t_far = (s16)((height - 1) << 5);                                                // sp+64
    f32 scaled_height = (f32)height * scale_y;
    s16 top = (s16)(s32)((f32)y - scaled_height * anchor_y);                            // sp+70
    s16 bottom = (s16)(s32)((f64)y + (f64)scaled_height * (1.0 - (f64)anchor_y));      // sp+68
    u32 verts = mem_u32(sprite + 12);
    vtx_set_xy(verts, left, top, 32, 32, r, g, b, a);
    verts += 16;
    s16 t_last = (s16)(t_far - 1);
    vtx_set_xy(verts, left, bottom, 32, t_last, r, g, b, a);
    verts += 16;
    s16 s_last = (s16)(s_far - 1);
    vtx_set_xy(verts, right, top, s_last, 32, r, g, b, a);
    verts += 16;
    vtx_set_xy(verts, right, bottom, s_last, t_last, r, g, b, a);
    if (node)
        mem_w32(node + 16, mem_u32(sprite + 16));
}

// No N64 address: the AI mode table g_ai_modes (A_AI_MODES, 0x800E7AE0, 48 entries), which ai_update calls
// through (jalr) unchecked. Entries 0-45 checked against the table data: entry N is ai_mode_N's address.
// Modes 46 and 47 (0x800E5330, 0x800E53BC) are not decompiled yet and stop (as Revenge's ai_mode_run).
void ai_mode_run(s16 mode) {
    switch (mode) {
    case ai_mode::Think: ai_mode_0_think(); return;
    case ai_mode::EngageNearbyOpponent: ai_mode_1_engage(); return;
    case ai_mode::GrappleApproach: ai_mode_2_grapple_approach(); return;
    case ai_mode::StrikeThenReact: ai_mode_3_strike(); return;
    case ai_mode::ShortBlockHold: ai_mode_4_hold_r(); return;
    case ai_mode::PinDownedOpponent: ai_mode_5_pin(); return;
    case ai_mode::Strike: ai_mode_6_strong_strike(); return;
    case ai_mode::EvadeAndCounter: ai_mode_7_evade(); return;
    case ai_mode::WhipFollowUp: ai_mode_8_whip_follow_up(); return;
    case ai_mode::CatchRunner: ai_mode_9_meet_runner(); return;
    case ai_mode::PickUpDownedOpponent: ai_mode_10_pickup(); return;
    case ai_mode::PressLButton: ai_mode_11_counter_l(); return;
    case ai_mode::StrikeDownedOpponent: ai_mode_12_strike_downed(); return;
    case ai_mode::Grapple: ai_mode_13_grapple(); return;
    case ai_mode::LockupChooseAction: ai_mode_14_lockup_choose(); return;
    case ai_mode::RunAtCorneredOpponent: ai_mode_15_run_at_cornered(); return;
    case ai_mode::StruggleWhileHeldInLockup: ai_mode_16_grappled_struggle(); return;
    case ai_mode::ReverseWhip: ai_mode_17_whip_reverse(); return;
    case ai_mode::GroundHold: ai_mode_18_ground_hold(); return;
    case ai_mode::WaitAndWatch: ai_mode_19_wait(); return;
    case ai_mode::WalkToOpponentBriefly: ai_mode_20_walk_to_opponent_timed(); return;
    case ai_mode::HeadForRing: ai_mode_21_apron(); return;
    case ai_mode::DropOffApron: ai_mode_22_leave_ring(); return;
    case ai_mode::DiveAtOpponentOnFloor: ai_mode_23_dive_to_floor(); return;
    case ai_mode::Taunt: ai_mode_24_taunt(); return;
    case ai_mode::HeadForOpponent: ai_mode_25_walk_to_opponent(); return;
    case ai_mode::Run: ai_mode_26_run(); return;
    case ai_mode::WalkTowardOpponent: ai_mode_27_approach(); return;
    case ai_mode::GrappleEvade: ai_mode_28_evade_grapple(); return;
    case ai_mode::WaitThenGrapple: ai_mode_29_wait_then_grapple(); return;
    case ai_mode::RunAtOpponent: ai_mode_30_run_at(); return;
    case ai_mode::HoldBlock: ai_mode_31_hold_block(); return;
    case ai_mode::BlockDive: ai_mode_32_block_dive(); return;
    case ai_mode::WalkToDownedOpponent: ai_mode_33_approach_downed(); return;
    case ai_mode::TauntAtOpponent: ai_mode_34_taunt_hold(); return;
    case ai_mode::RunThenMove: ai_mode_35_grapple_move(); return;
    case ai_mode::FlipDownedOpponent: ai_mode_36_flip_over(); return;
    case ai_mode::ReactToDazedOpponent: ai_mode_37_react_dazed(); return;
    case ai_mode::GetUp: ai_mode_38_get_up(); return;
    case ai_mode::Wander: ai_mode_39_wander(); return;
    case ai_mode::DodgeDive: ai_mode_40_dodge_dive(); return;
    case ai_mode::WalkOutOfCorner: ai_mode_41_move_from_corner(); return;
    case ai_mode::WalkOutOfCornerAlternate: ai_mode_42_move_from_corner_run(); return;
    case ai_mode::StrikeWhenOpponentFacesAway: ai_mode_43_strike_facing(); return;
    case ai_mode::WalkTowardCorner: ai_mode_44_walk_to_corner(); return;
    case ai_mode::WalkToPartnerAndTag: ai_mode_45_tag(); return;
    default: break;
    }
    WT_UNDECOMPILED("an AI mode not decompiled yet (g_ai_modes, A_AI_MODES)");
}

// N64 0x800B5780: the CPU's frame for g_cur_index: sets the AI pointers, clears the pad it writes, classifies
// both wrestlers, perceives, measures, sets a mode by its own class, then runs the mode (g_ai_modes).
// Revenge: ai_update (0x800A9924). No partner / partner's-opponent pointers, no lying-body distance, no
// opponent quarter, no zones; the class overrides are 3 -> 16, 4 / 8 / 14 -> 18, 5 -> 17, 9 -> 37, all
// unconditional (no "only when new" set); no override for the opponent's state; no apron timer; the mode is
// not run while flags_hi 0x400000 is set.
// - Pointers: self, opponent (host), the block (host).
// - Held and pressed cleared, stick byte 0 cleared.
// - Classes: own (+0x14), the opponent's seen by the CPU (+0x1C); ai_update_perception.
// - vec_xz_dist_angle to the opponent into +0x2C (dx, distance, dz, angle); the four corners' distances
//   (+0x40); own ring quarter (+0x3C).
// - By its own class: the mode.
// - Clears flags_lo 0x1000000 (rerun the new state now).
// - Unless flags_hi 0x400000: the mode runs.
void ai_update() {
    s8 slot = g_cur_slot;
    s8 opp_slot = g_cur_opp_slot;
    // The original does not check the slots.
    if ((u32)(s32)slot >= 4) WT_UNDECOMPILED("ai_update: g_cur_index out of range");
    g_ai_self = &g_wrestlers[slot];
    if ((u32)(s32)opp_slot >= 4) WT_UNDECOMPILED("ai_update: g_opp_index out of range");
    g_ai_opp = &g_wrestlers[opp_slot];
    g_ai_cur_block = &g_ai_blocks[slot];
    g_ai_cur_block->held = 0;
    g_ai_cur_block->pressed = 0;
    g_ai_cur_block->stick[0] = 0;
    g_ai_cur_block->self_class = ai_situation(g_ai_self, g_ai_self);
    g_ai_cur_block->opp_class = ai_situation(g_ai_opp, g_ai_self);
    ai_update_perception();
    // The return value (the distance) is dropped: the out record holds dx, distance, dz, angle.
    vec_xz_dist_angle(&g_ai_self->point_120, &g_ai_opp->point_120, &g_ai_cur_block->dx);
    for (s16 i = 0; i < 4; i++) {
        Vec3 corner;  // sp+28
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)i);  // ring corner points, f32 (x, z) pairs (230.0 ...)
        corner.y = 0.0f;  // ? the original leaves y (sp+32) unwritten; vec_xz_dist_angle reads only x and z
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)i);
        f32 distance = vec_xz_dist_angle(&g_ai_self->point_120, &corner, nullptr);
        g_ai_cur_block->corners[i] = distance;
    }
    g_ai_cur_block->self_quarter = ring_quadrant(g_ai_self);
    // Jump table 0x800E84E0 by class - 3.
    switch (g_ai_cur_block->self_class) {
    case 3: ai_set_mode(ai_mode::StruggleWhileHeldInLockup); break;  // 16
    case 4: case 8: case 14: ai_set_mode(ai_mode::GroundHold); break;  // 18
    case 5: ai_set_mode(ai_mode::ReverseWhip); break;  // 17
    case 9: ai_set_mode(ai_mode::ReactToDazedOpponent); break;  // 37
    default: break;
    }
    // A 64-bit clear of (flags_hi:flags_lo) 0x1000000: flags_lo "rerun the new state now"; flags_hi is
    // rewritten unchanged.
    g_ai_self->flags_lo &= (u32)~flags_lo::RunAgain;
    // A 64-bit test of flags_hi 0x400000 (the flags_lo mask is 0).
    if ((g_ai_self->flags_hi & flags_hi::InIntro) == 0)
        ai_mode_run(g_ai_cur_block->mode);  // g_ai_modes[mode] (0x800E7AE0), called through the table
}

// N64 0x800B9954: whether the wrestler walking on the apron may go on (1) given the d-pad; called by
// input_apron_dpad.
// Revenge: apron_walk_dpad (0x800DA5E8). Wrong pairing: Revenge's is a tag-match test by slot (legal man,
// partner, partner flags, may stay inside); this one only shares the wrestler_may_act call.
// - Returns 1 when it may act (wrestler_may_act).
// - Otherwise returns 0 when `buttons` holds the d-pad direction for its team and ring_zone (team B, slot & 2:
//   zone 0 Left, 1 Down; team A: zone 2 Right, 3 Up), else 1.
s32 apron_walk_allowed(Wrestler *w, u16 buttons) {
    if (wrestler_may_act(w))
        return 1;
    u16 dpad = 0;  // sp+38
    if (w->slot & 2) {  // team B (slots 2, 3)
        switch (w->ring_zone) {
        case ring_side::Far: dpad = btn::DLeft; break;
        case ring_side::Right: dpad = btn::DDown; break;
        default: break;
        }
    } else {
        switch (w->ring_zone) {
        case ring_side::Near: dpad = btn::DRight; break;
        case ring_side::Left: dpad = btn::DUp; break;
        default: break;
        }
    }
    if (buttons & dpad)
        return 0;
    return 1;
}

// N64 0x800C5210: the grapple contact test: inside the reach animation's active window (anim_player +8 to +9),
// returns the first candidate of hit_candidates(w, 0) the grappler reaches, as its slot, or -1.
// Revenge: grapple_attempt_target (0x800CE748). The catch-runner case (flags78 0x4) has no angle test (only
// within 90); the apron case (flags78 0x2000) uses joint 17 for both points within 30 (Revenge joints 17 / 18
// within 35); the plain case is a point 43 ahead of the body point within 56 (Revenge grapple_hand_reach).
// - flags78 0x4 (catch runner): each candidate whose body point (+0x5C) is within 90 of the grappler's.
// - Otherwise, per candidate: grappler on the floor (flags_lo 0x10) at one in the ring (flags_lo 0x4): joints
//   17 / 19 (+0x15C / +0x17C) within 45 of its body point; else flags78 0x2000 (apron): joint 17 (+0x15C)
//   twice, within 30; else the point 43 ahead of the grappler's body point (facing) within 56.
s8 grapple_attempt_target(Wrestler *w) {
    if (w->anim_frame < w->anim_player[ap::HitStart])  // +0x360 window start
        return -1;
    if (w->anim_player[ap::HitEnd] < w->anim_frame)  // +0x361 window end
        return -1;
    s8 targets[4];  // sp+100: hit_candidates fills four entries (-1 when unused)
    hit_candidates(w, 0, targets);
    s16 i;  // sp+96
    if (w->flags78 & flags78::Grab) {  // catch runner
        i = 0;
        if (targets[i] == -1)
            return -1;
        do {
            s8 candidate = targets[i];  // sp+99
            // The original does not check the slot.
            if ((u32)(s32)candidate >= 4) WT_UNDECOMPILED("grapple_attempt_target: candidate slot out of range");
            if (xz_within(&w->point_120, &g_wrestlers[candidate].point_120, 90.0f, nullptr))
                return candidate;
            i = (s16)(i + 1);
            // The original reads on until a -1 with no bound; unreachable: hit_candidates never lists the
            // grappler itself, so at most three are filled.
            if (i >= 4) WT_UNDECOMPILED("grapple_attempt_target: no -1 in the four candidates");
        } while (targets[i] != -1);
        return -1;
    }

    // The original first copies joints 9 and 17 (+0xDC / +0x15C) into the two points; every path that uses
    // the points copies them again first.
    Vec4 point_a = w->joints[7];   // sp+76
    Vec4 point_b = w->joints[15];  // sp+60
    f32 reach;                     // sp+92
    i = 0;
    if (targets[i] == -1)
        return -1;
    do {
        s8 candidate = targets[i];  // sp+99
        // The original does not check the slot.
        if ((u32)(s32)candidate >= 4) WT_UNDECOMPILED("grapple_attempt_target: candidate slot out of range");
        // Both tests are 64-bit with a flags_hi mask of 0: only flags_lo counts.
        if ((w->flags_lo & flags_lo::OnFloor) && (g_wrestlers[candidate].flags_lo & flags_lo::InRing)) {  // on the floor, at one in the ring
            point_a = w->joints[15];  // joint 17
            point_b = w->joints[17];  // joint 19
            reach = 45.0f;
        } else if (w->flags78 & flags78::FromApron) {  // apron reach
            point_a = w->joints[15];  // joint 17
            point_b = w->joints[15];  // joint 17 again
            reach = 30.0f;
        } else {
            Vec3 offset;  // sp+44
            offset.x = 0.0f;
            offset.y = 0.0f;  // ? the original leaves y (sp+48) unwritten; point_at_offset reads only x and z
            offset.z = 43.0f;
            Vec3 ahead = {0.0f, 0.0f, 0.0f};  // sp+28; y is never written (point_at_offset writes x and z)
            point_at_offset(&w->point_120, &offset, w->facing, &ahead);
            if (xz_within(&ahead, &g_wrestlers[candidate].point_120, 56.0f, nullptr))
                return candidate;
            i = (s16)(i + 1);
            if (i >= 4) WT_UNDECOMPILED("grapple_attempt_target: no -1 in the four candidates");
            continue;
        }
        if (xz_within((Vec3 *)&point_a, &g_wrestlers[candidate].point_120, reach, nullptr))
            return candidate;
        if (xz_within((Vec3 *)&point_b, &g_wrestlers[candidate].point_120, reach, nullptr))
            return candidate;
        i = (s16)(i + 1);
        // The original reads on until a -1 with no bound; unreachable (at most three candidates).
        if (i >= 4) WT_UNDECOMPILED("grapple_attempt_target: no -1 in the four candidates");
    } while (targets[i] != -1);
    return -1;
}

// N64 0x800DEEF0: a wrestler's situation class for the CPU from its state, step and flags; `self` is the CPU.
// Unlisted states (and states 0 or below, or above 97) give 0.
// Revenge: ai_situation (0x800AD7B0). The same idea with this game's states and classes (1-19, no 20-23);
// returns an s16; KnockedDown with hit_flags 0x4000 (stagger) gives 11 (no such case in Revenge).
// State: class.
// - 1, 22, 23: 1.
// - 3 (run): not whipped (flags86 0x20) 2; whipped, itself 5, else to a corner (flags86 0x08) 14, else 5.
// - 4: whipped 5, else 0.
// - 7, 21, 26-28, 30-34: 6. 29: step 2+ 6.
// - 9: steps 3, 4, 7 17. 11: 19. 19: 14.
// - 36: hit_flags 0x4000 11. 37, 50, 54, 56, 64, 65: 4.
// - 40: steps under 4 8, step 4 13. 41: 9. 42: 12.
// - 57: 18. 60: 15. 61: step 3+ 10. 62: 16. 63: step 2 3. 69: 3.
// - 80: 8. 83: 7. 93-97: 17.
s16 ai_situation(Wrestler *w, Wrestler *self) {
    s16 situation = 0;  // sp+6
    // Jump table 0x800E90F0 by state - 1 (states 1..97).
    switch (w->state) {
    case state::Standing: case state::Taunt: case state::SpecialPose:  // 1, 0x16, 0x17
        situation = 1;
        break;
    case state::Running:  // 3
        if (w->flags86 & flags86::Whipped) {  // whipped
            if (w->slot == self->slot)
                situation = 5;
            else if (w->flags86 & flags86::ToCorner)  // to a corner
                situation = 14;
            else
                situation = 5;
        } else {
            situation = 2;
        }
        break;
    case state::RunningRopeRebound:  // 4
        if (w->flags86 & flags86::Whipped)  // whipped
            situation = 5;
        break;
    case state::RunningShoulderBlock: case state::CornerReboundStrike: case state::ApronStrikeIntoRing:
    case state::ApronStrikeDownToFloor: case state::ApronStrikeAlongApron: case state::StrongStrike:
    case state::StrikeAtReturningWhippedRunner: case state::GetUpAttack: case state::WeaponSwingLight:
    case state::WeaponSwingHard:  // 7, 0x15, 0x1A-0x1C, 0x1E-0x22
        situation = 6;
        break;
    case state::TurnbucklePerch:  // 9
        switch (w->state_step) {
        case 3: case 4: case 7: situation = 17; break;
        default: break;
        }
        break;
    case state::IrishWhipRunner:  // 0x0B
        situation = 19;
        break;
    case state::SlumpedInCorner:  // 0x13
        situation = 14;
        break;
    case state::Strike:  // 0x1D
        if (!(w->state_step < 2))
            situation = 6;
        break;
    case state::KnockedDown:  // 0x24
        if (w->hit_flags & hit_flags::KnockedBack)  // stagger reaction
            situation = 11;
        break;
    case state::TechnicalKnockoutStagger: case state::PinDefender: case state::GroundHoldDefender:
    case state::PinFromMoveDefender: case state::LockupStruggleAttacker:
    case state::LockupStruggleDefender:  // 0x25, 0x32, 0x36, 0x38, 0x40, 0x41
        situation = 4;
        break;
    case state::LyingDown:  // 0x28
        if (w->state_step < 4)
            situation = 8;
        else if (w->state_step == 4)
            situation = 13;
        break;
    case state::Dazed:  // 0x29
        situation = 9;
        break;
    case state::OffBalance:  // 0x2A
        situation = 12;
        break;
    case state::Blocking:  // 0x39
        situation = 18;
        break;
    case state::GetUp:  // 0x3C
        situation = 15;
        break;
    case state::GrappleAttempt:  // 0x3D
        if (!(w->state_step < 3))
            situation = 10;
        break;
    case state::LockupAttacker:  // 0x3E
        situation = 16;
        break;
    case state::LockupDefender:  // 0x3F
        if (w->state_step == 2)
            situation = 3;
        break;
    case state::StrikeExchangeDefender:  // 0x45
        situation = 3;
        break;
    case state::HitWhileDown:  // 0x50
        situation = 8;
        break;
    case state::GrappleEvade:  // 0x53
        situation = 7;
        break;
    case state::TurnbuckleDiveMoves256And257: case state::TurnbuckleDiveMoves263And264:
    case state::TurnbuckleDiveMoves261And262: case state::TurnbuckleDiveMove279:
    case state::TurnbuckleDiveMove280:  // 0x5D-0x61
        situation = 17;
        break;
    default:
        break;
    }
    return situation;
}

// N64 0x800DF1D4: sets the CPU's mode: step 0, the opponent's state noted (+0x24), block flags 0x07 cleared.
// Revenge: ai_set_mode (0x800AD958). No difference found.
void ai_set_mode(s16 mode) {
    g_ai_cur_block->mode = mode;
    g_ai_cur_block->step = 0;
    g_ai_cur_block->opp_state_at_mode = g_ai_opp->state;
    g_ai_cur_block->flags &= (u32)~ai_flags::ModeBits;  // block flags bits 0-2
}

// N64 0x800DF948: a weighted pick: walks a table of (s16 bound, s16 value) pairs ended by bound -1 and returns
// the value of the first entry whose bound is not below a random-pool roll (0..999). `table` is the table's
// N64 address (e.g. 0x800E7BA0: Up / Down / none, a third each).
// Revenge: ai_weighted_pick (0x800ADF40). When the table ends (or is empty) the original has no return value:
// v0 still holds the roll, so the roll comes back (Revenge returns 0).
s16 ai_weighted_pick(u32 table) {
    s16 roll = rand_pool_next();  // sp+30
    if (mem_s16(table) != -1) {
        do {
            if (!(mem_s16(table) < roll))
                return mem_s16(table + 2);
            table += 4;
        } while (mem_s16(table) != -1);
    }
    // ? no return statement in the original: v0 is still rand_pool_next's result (sign-extended s16).
    return roll;
}

}  // namespace wt
