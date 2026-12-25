// wt_ai.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_ai.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800DD7B8: whether the CPU w, in the ring (the legal bit is not tested), wants to tag out (1) in a tag
// match with tag rules: with health 51+ away from its tag-in value, or after 2701+ frames in with the partner on
// the apron, on a 25% roll.
// Revenge: ai_wants_tag_out (0x800D9270). No difference found beyond the numbers (in the ring flags_lo 0x4,
// partner on the apron flags_lo 0x8; the tables 0x800F1D30 / 0x800F1D38).
// - Only with flags_lo 0x4 (InRing: in the ring), a tag match (match type 0x200), tag rules on
//   (rules 0x40 clear).
// - Health 51+ away, up or down, from the tag-in value (A_TAG_HEALTH): chance_check(250).
// - Otherwise, after 2701+ frames in (A_TAG_TIMER), with the partner (slot ^ 1) present and its flags_lo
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
// spirit and escape; the distance between the two pelvises in x and y (sideways and height, not depth; 20%
// cap); then the where-class bit of AI flags 0x10000-0x1000000 by where each of the two stands (ring / apron /
// floor).
// Revenge: ai_update_perception (0x800ADB44). Different:
// - every cap is 0.3 (Revenge 0.1 / 0.3 / 0.1 / 0.2 / 0.3 / 0.3), and the order is own health, opponent's
//   health, own spirit, opponent's spirit, own escape, opponent's escape;
// - the distance is measured anew (vec_xy_dist_angle between the two point_120s: x and y), not taken from the
//   block's dist (x and z);
// - the ring / apron bits are flags_lo 0x4 / 0x8.
// - Where-class: self in the ring 0x10000 / 0x20000 / 0x40000 (opponent in the ring / on the apron /
//   elsewhere); self on the apron 0x80000 / 0x100000 / 0x200000; elsewhere 0x400000 / 0x800000 / 0x1000000.
void ai_update_perception() {
    g_ai_cur_block->self_health_p = (s16)(s32)ai_perceive((f32)g_ai_self->health, 0.3f);  // own health
    g_ai_cur_block->opp_health_p = (s16)(s32)ai_perceive((f32)g_ai_opp->health, 0.3f);   // opponent's health
    g_ai_cur_block->self_spirit_p = (s16)(s32)ai_perceive((f32)g_ai_self->spirit, 0.3f);  // own spirit
    g_ai_cur_block->opp_spirit_p = (s16)(s32)ai_perceive((f32)g_ai_opp->spirit, 0.3f);   // opponent's spirit
    g_ai_cur_block->self_escape_p = (s16)(s32)ai_perceive((f32)g_ai_self->escape, 0.3f);  // own escape counter
    g_ai_cur_block->opp_escape_p = (s16)(s32)ai_perceive((f32)g_ai_opp->escape, 0.3f);   // opponent's escape counter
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
        g_ai_cur_block->mode_timer = (s16)(roll & 0xC);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    }
    case 1:
        g_ai_cur_block->held = btn::R;
        g_ai_cur_block->mode_timer = (s16)(g_ai_cur_block->mode_timer - 1);
        if (g_ai_cur_block->mode_timer < 0)
            ai_set_mode(ai_mode::Think);
        break;
    }
}

// N64 0x800E02D4: AI mode 7: a run (C-down, with a d-pad direction) and an attack at its end.
// Revenge: ai_mode_7_run_and_strike (0x800AE8E8). Different:
// - the skill roll is on skill x 1.3;
// - against an opponent of class 6 / 10 it holds R and L together (0x30), not one of them on a 50% roll;
// - in step 2 the states 6 and 7 wait too;
// - the run direction comes from ai_run_strike_dir (Revenge's ai_run_strike_dir).
// - Step 0: C-down, and the d-pad of the run direction (ai_run_strike_dir, d-pad table 0x800E7090) added:
//   with AI flag 0x02 when the learnt s16 +0x1C of the CPU's A_AI_MOVE_REACH record is below its +0x14,
//   else on a 50% roll; nothing for direction -1. Step 1.
// - Step 1: running (3), at the run's state_step 2: within 170 (perceived) on a roll of skill x 1.3 against
//   an opponent of class 6 or 10 holds R | L and goes to step 2; otherwise within a learnt reach (f32 +0x18
//   of A_AI_MOVE_REACH with run_flags 0x01, else +0x10) holds B and goes to step 2. Rebounding (4): step 2.
//   Anything else: mode 0.
// - Step 2: running: presses the whole d-pad; rebounding (4), 6 or 7 waits; anything else mode 0.
void ai_mode_7_run_and_strike() {
    switch (g_ai_cur_block->step) {
    case 0: {
        g_ai_cur_block->held = btn::CDown;
        s16 dir = ai_run_strike_dir();
        if (g_ai_cur_block->flags & ai_flags::UseLearntTiming) {  // AI flag 0x02
            if (dir != -1) {
                // A_AI_MOVE_REACH[slot]: s16 +0x14 / +0x1C (learnt hit frames of moves 125 / 126).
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
            // A_AI_MOVE_REACH[slot]: f32 +0x18 with run_flags 0x01, else f32 +0x10 (learnt strike reaches).
            if (g_ai_self->run_flags & run_flags::Directed)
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
            g_ai_cur_block->mode_timer = 15;
            g_ai_cur_block->step = 3;
            if (chance_check(500))
                g_ai_cur_block->mode_buttons = btn::DPad;  // 0x0F00
            else
                g_ai_cur_block->mode_buttons = 0;
            return;
        }
        if (g_ai_cur_block->opp_class != 5)
            ai_set_mode(ai_mode::Think);
        break;
    case 2:
        if ((f64)g_ai_cur_block->dist_p < 100.0) {
            g_ai_cur_block->mode_timer = 10;
            g_ai_cur_block->step = 3;
            if (chance_check(500))
                g_ai_cur_block->mode_buttons = btn::DPad;  // 0x0F00
            else
                g_ai_cur_block->mode_buttons = 0;
            return;
        }
        if (g_ai_cur_block->opp_class != 5)
            ai_set_mode(ai_mode::Think);
        break;
    case 3:
        g_ai_cur_block->mode_timer = (s16)(g_ai_cur_block->mode_timer - 1);
        if (g_ai_cur_block->mode_timer > 0)
            g_ai_cur_block->held = (u16)(g_ai_cur_block->mode_buttons | btn::A);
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
// - Step 0: on a skill roll, when the opponent's perceived escape (+0x22) is above the learnt hit frame of
//   the ground strike (A_AI_MOVE_REACH s16 +0x34, move 155, with the opponent's flags_lo 0x8000, face down;
//   else +0x2C, move 154) + 25: mode 10.
//   Otherwise B and step 1.
// - Step 1: waits while the CPU is in state 78 (the ground attack), then mode 0.
void ai_mode_12_strike_downed() {
    switch (g_ai_cur_block->step) {
    case 0:
        if (chance_check(g_ai_cur_block->skill)) {
            s16 threshold;
            // flags_hi & 0 / flags_lo & FaceDown of the opponent: only flags_lo counts.
            // A_AI_MOVE_REACH[slot]: s16 +0x34 / +0x2C (learnt hit frames of the ground strikes, moves 155 / 154).
            if (g_ai_opp->flags_lo & flags_lo::FaceDown)
                threshold = mem_s16(A_AI_MOVE_REACH + (u32)(g_ai_self->slot * 64) + 0x34);
            else
                threshold = mem_s16(A_AI_MOVE_REACH + (u32)(g_ai_self->slot * 64) + 0x2C);
            threshold = (s16)(threshold + 25);
            if (threshold < g_ai_cur_block->opp_escape_p) {  // the opponent's perceived escape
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
// (30-39 on a 1% roll), then picks a d-pad direction (table 0x800E7BA0: Up / Down / none) and a button,
// or, from a weak grapple, whips instead (mode 8); in the strike combo (state 0x44) keeps it going.
// Revenge: ai_mode_14_lockup_choose (0x800AF670). Different code:
// - no L / C-down / d-pad-table / weighted-pick-of-buttons cases and no step 3;
// - the wait is (roll & 0xF) + 5 (30 below a roll of 10) instead of the size-class tables;
// - the step 1 cases go by grapple_flags bits 0x02 (strong), 0x01 (SPECIAL ready), 0x08 (rear), and header
//   trait bits 0x01 / 0x80 of both wrestlers;
// - the d-pad comes from ai_weighted_pick (0x800E7BA0);
// - the mode-0 exits go through ai_set_mode.
// - Step 0: the wait in the block's +0x0E; step 1.
// - Step 1 (in 0x3E, else mode 0): when the wait runs out (below 0):
//   - grapple_flags 0x02: a d-pad held; trait 0x01: A 10% / B; else SPECIAL ready (grapple_flags 0x01): 25% A / B
//     50 / 50, else 75% the stick (80), else A+B; else A / B 50 / 50. The button is held too; step 2.
//   - else, without grapple_flags 0x0A: a whip (mode 8) on a roll of 250 (SPECIAL ready, the opponent
//     without flags_lo 0x1000), 0 (either trait 0x80, the opponent's after a skill roll) or 100.
//   - else (or no whip): a d-pad held and A / B 50 / 50 pressed and held; step 2.
// - Step 2: waits in 0x3E; in 0x44 10%: A (SPECIAL ready: 25% A, 50% the stick, else A+B) pressed, a d-pad
//   held with it; else B pressed and one of B / Up / Right / Down / Left held; anything else mode 0.
void ai_mode_14_lockup_choose() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        s16 roll = rand_pool_next();
        if (roll < 10)
            g_ai_cur_block->mode_timer = (s16)((roll & 0xF) + 30);
        else
            g_ai_cur_block->mode_timer = (s16)((roll & 0xF) + 5);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        if (g_ai_self->state != state::LockupAttacker) {  // 0x3E grapple (attacker)
            ai_set_mode(ai_mode::Think);  // mode 0 (think)
            return;
        }
        g_ai_cur_block->mode_timer = (s16)(g_ai_cur_block->mode_timer - 1);
        if (g_ai_cur_block->mode_timer >= 0)
            return;
        if (g_ai_self->grapple_flags & grapple_flags::Strong) {  // strong grapple (grapple_flags 2)
            g_ai_cur_block->held = (u16)ai_weighted_pick(0x800E7BA0u);  // (bound, d-pad) pairs: Up / Down / none
            if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & 0x1) {  // header traits (+0x1C) bit 0
                if (chance_check(100))
                    g_ai_cur_block->pressed = btn::A;  // A
                else
                    g_ai_cur_block->pressed = btn::B;  // B
            } else if (g_ai_self->grapple_flags & grapple_flags::FinisherMode) {  // SPECIAL ready (grapple_flags 1)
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
        if (!(g_ai_self->grapple_flags & (grapple_flags::Strong | grapple_flags::Rear))) {  // (Strong is already clear here)
            s16 chance;
            // The original tests a 64-bit flags pair of g_cur_opponent2 (0x800F1674) with a high-word mask
            // of 0: only flags_lo counts.
            // SPECIAL ready; the opponent not in SPECIAL
            if ((g_ai_self->grapple_flags & grapple_flags::FinisherMode) && !(g_cur_opponent->flags_lo & flags_lo::Special)) {
                chance = 250;
            } else if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & 0x80) {  // own header trait 0x80
                chance = 0;
            } else if ((mem_u32(g_ai_opp->attrs + offsetof(WrestlerAttrs, traits)) & 0x80) && chance_check(g_ai_cur_block->skill)) {
                // the opponent's header trait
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
        if (g_ai_self->grapple_flags & grapple_flags::FinisherMode) {  // SPECIAL ready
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
    if (g_ai_cur_block->self_health_p >= 129)  // own perceived health
        rate = 0.9f;
    else if (g_ai_cur_block->self_health_p >= 65)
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
    if (g_ai_cur_block->self_health_p >= 129)  // own perceived health
        rate = 1.3f;
    else if (g_ai_cur_block->self_health_p >= 65)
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
        g_ai_cur_block->mode_timer = (s16)((rand_pool_next() & 0x1F) + 8);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    g_ai_cur_block->mode_timer = (s16)(g_ai_cur_block->mode_timer - 1);
    if (g_ai_cur_block->mode_timer < 0) {
        if (wrestler_may_act(g_ai_self) && g_ai_cur_block->opp_state_at_mode == g_ai_opp->state &&
            170.0 < (f64)g_ai_cur_block->dist_p && chance_check(200)) {  // f64 at 0x800E9320
            ai_set_mode(ai_mode::RunAndStrike);  // mode 7
            return;
        }
        ai_set_mode(ai_mode::Think);  // mode 0 (think); the tests below still run
    }
    if ((f64)g_ai_cur_block->dist_p < 130.0)  // f64 at 0x800E9328
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
    if (g_ai_cur_block->self_class != 1 || g_ai_cur_block->opp_state_at_mode != g_ai_opp->state)  // not standing
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E2324: AI mode 21: from the floor or the apron, C-up pressed with the d-pad toward the ring's centre
// held, to climb in (state 0x55).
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
// through the ropes, or from the apron down to the floor (state 0x54).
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
            // s32 angle per dir8 0-7 at A_DPAD_ANGLES + 4 (0x800E70A0).
            s32 diff = abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)outward),
                                        mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)to_opp)));
            if (diff < 768) {
                s16 side;
                if (chance_check(500))
                    side = 2;
                else
                    side = -2;
                // u16 d-pad per dir8
                g_ai_cur_block->mode_buttons = mem_u16(A_DIR8_BUTTONS + 2u * (u32)((to_opp + side) & 7));
                g_ai_cur_block->mode_timer = (s16)((rand_pool_next() & 0x1F) + 5);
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
        // u16 d-pad per dir8
        g_ai_cur_block->mode_buttons = mem_u16(A_DIR8_BUTTONS + 2u * (u32)((to_opp + offset) & 7));
        g_ai_cur_block->mode_timer = (s16)((rand_pool_next() & 0x1F) + 5);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    g_ai_cur_block->held = g_ai_cur_block->mode_buttons;
    g_ai_cur_block->mode_timer = (s16)(g_ai_cur_block->mode_timer - 1);
    if (g_ai_cur_block->mode_timer < 0) {
        if (g_ai_cur_block->opp_state_at_mode == g_ai_opp->state) {
            if (chance_check(400) && 170.0 < (f64)g_ai_cur_block->dist_p) {  // f64 at 0x800E9330
                ai_set_mode(ai_mode::RunAndStrike);  // mode 7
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
// Revenge: ai_mode_30_run_away (0x800B1240). Same steps; the distance from the centre is vec_xy_dist_angle (x and y,
// see below) instead of an x/z distance; mode 0 through ai_set_mode.
// - Step 0: the direction and C-down held; the wait (+0x0E) (rand & 7) + 8; step 1.
// - Step 1: countdown; below 0: the whole d-pad pressed, step 2.
// - Step 2: running (3): the whole d-pad pressed; rebound (4): wait; else mode 0.
void ai_mode_30_run_away() {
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
            // s32 angle per dir8 0-7 at A_DPAD_ANGLES + 4 (0x800E70A0).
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
        // d-pad per dir8 + C-down
        g_ai_cur_block->held = (u16)(mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)run_dir) | btn::CDown);
        g_ai_cur_block->mode_timer = (s16)((rand_pool_next() & 0x7) + 8);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        g_ai_cur_block->mode_timer = (s16)(g_ai_cur_block->mode_timer - 1);
        if (g_ai_cur_block->mode_timer < 0) {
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
// (A_AI_MOVE_REACH entry 4). A rebound goes on to step 2, which waits out the rebound and states 6 / 7.
// Revenge: ai_mode_35_running_corner_strike (0x800B19AC). Same steps; the far branch holds L+R (0x30) instead of R;
// the reach is A_AI_MOVE_REACH entry 4 (slot 128) at 0x800F1890; mode 0 through ai_set_mode.
// - Step 0: hold C-down, step 1.
// - Step 1: running (3), its step 2: the far or the near branch; rebound (4): step 2; else mode 0.
// - Step 2: running (3): the whole d-pad pressed; 4, 6, 7: wait; else mode 0.
void ai_mode_35_running_strike() {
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
            if (g_ai_cur_block->opp_class != 14 && chance_check(g_ai_cur_block->skill) &&  // 14: in or sent to a corner
                160.0 < (f64)g_ai_cur_block->dist_p) {
                if (chance_check(500))
                    g_ai_cur_block->pressed = btn::DPad;  // the whole d-pad
                else
                    g_ai_cur_block->held = (u16)(btn::L | btn::R);  // L+R
                g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                return;
            }
            // A_AI_MOVE_REACH[slot] entry 4: the learned reach of slot 128 (64 bytes a wrestler).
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
    if (g_ai_cur_block->self_health_p >= 129)  // own perceived health
        rate = 0.9f;
    else if (g_ai_cur_block->self_health_p >= 65)
        rate = 1.0f;
    else
        rate = 1.2f;
    rate = (f32)((f64)rate * 0.5);
    if (chance_check((s16)(s32)((f32)g_ai_cur_block->skill * rate))) {
        if (chance_check((s16)(s32)((f64)g_ai_cur_block->skill * 1.5))) {
            if (g_ai_cur_block->opp_class == 10) {  // a grapple attempt
                if (chance_check(800))
                    g_ai_cur_block->mode_buttons = btn::A;  // A
                else
                    g_ai_cur_block->mode_buttons = btn::L;  // L
            } else if (g_ai_cur_block->opp_class == 6) {  // striking
                g_ai_cur_block->mode_buttons = btn::R;  // R (block)
            } else {
                g_ai_cur_block->mode_buttons = btn::B;  // B
            }
        } else {
            g_ai_cur_block->mode_buttons = btn::B;  // B
        }
        g_ai_cur_block->pressed = g_ai_cur_block->mode_buttons;
        g_ai_cur_block->held = g_ai_cur_block->mode_buttons;
    } else {
        g_ai_cur_block->held = g_ai_cur_block->mode_buttons;  // keep holding the last button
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

// N64 0x800E4DE0: AI mode 43, a strike (B) at an oncoming runner (the two face each other), within the reach the
// CPU has learned for strike entry 7, then a wait while the strike (state 0x1F) runs.
// Revenge: ai_mode_43_strike_facing (0x800B2934). Same test, but:
// - two steps: step 0 is the standing test, step 1 waits in state 0x1F and ends the mode on leaving it;
// - not standing in step 0 ends the mode; there is no opponent-class end test;
// - the reach is A_AI_MOVE_REACH[slot] entry 7 (f32 +0x38 plus s16 +0x3C x 10).
void ai_mode_43_strike_facing() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        if (g_ai_self->state != state::Standing) {  // not standing
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (abs_i(angle_diff(g_ai_self->facing, g_ai_opp->facing)) < 1025)
            return;
        // A_AI_MOVE_REACH[slot]: entry 7 (+0x38 reach f32, +0x3C s16 added x 10), 64 bytes a slot.
        u32 entry = A_AI_MOVE_REACH + ((u32)(s32)g_ai_self->slot << 6);
        f32 reach = (f32)((f64)mem_s16(entry + 0x3C) * 10.0 + (f64)mem_f32(entry + 0x38));
        if (g_ai_cur_block->dist_p < reach) {
            g_ai_cur_block->held = btn::B;  // B
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        }
    } else if (step == 1) {
        if (g_ai_self->state != state::StrikeAtRunner)  // 0x1F: the strike
            ai_set_mode(ai_mode::Think);
    }
}

// N64 0x800E4F8C: AI mode 44, walking a while toward a ring corner: corner 0 (slot bit 1 set) or corner 2,
// the d-pad direction from joint 1 toward it, held for 6-21 frames while standing.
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
        g_ai_cur_block->mode_buttons = mem_u16(A_DIR8_BUTTONS + (u32)(s32)dir * 2u);
        s16 roll = rand_pool_next();
        g_ai_cur_block->mode_timer = (s16)((roll & 0xF) + 5);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
    } else if (step == 1) {
        g_ai_cur_block->held = g_ai_cur_block->mode_buttons;
        g_ai_cur_block->mode_timer = (s16)(g_ai_cur_block->mode_timer - 1);
        if (g_ai_cur_block->mode_timer < 0)
            ai_set_mode(ai_mode::Think);
        if (g_ai_self->state != state::Standing)  // not standing
            ai_set_mode(ai_mode::Think);
    }
}

// N64 0x80092AE4: writes a HUD text quad's four vertices (vtx_set_xy) for `sprite` (s16 width / height at
// +8 / +10, its vertices at +12) placed at (x, y) by the anchors and scales, coloured r, g, b, a; copies the
// sprite's display list (+16) to `node` +16 when a node is given.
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
// through (jalr) unchecked. Entries 0-47 checked against the table data: entry N is ai_mode_N's address.
void ai_mode_run(s16 mode) {
    switch (mode) {
    case ai_mode::Think: ai_mode_0_think(); return;
    case ai_mode::EngageNearbyOpponent: ai_mode_1_engage(); return;
    case ai_mode::GrappleApproach: ai_mode_2_grapple_approach(); return;
    case ai_mode::StrikeThenReact: ai_mode_3_strike(); return;
    case ai_mode::ShortBlockHold: ai_mode_4_hold_r(); return;
    case ai_mode::PinDownedOpponent: ai_mode_5_pin(); return;
    case ai_mode::Strike: ai_mode_6_strong_strike(); return;
    case ai_mode::RunAndStrike: ai_mode_7_run_and_strike(); return;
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
    case ai_mode::RunAwayFromOpponent: ai_mode_30_run_away(); return;
    case ai_mode::HoldBlock: ai_mode_31_hold_block(); return;
    case ai_mode::TimedBlock: ai_mode_32_timed_block(); return;
    case ai_mode::WalkToDownedOpponent: ai_mode_33_approach_downed(); return;
    case ai_mode::TauntAtOpponent: ai_mode_34_taunt_hold(); return;
    case ai_mode::RunThenMove: ai_mode_35_running_strike(); return;
    case ai_mode::FlipDownedOpponent: ai_mode_36_flip_over(); return;
    case ai_mode::StruggleWhileDazed: ai_mode_37_react_dazed(); return;
    case ai_mode::GetUp: ai_mode_38_get_up(); return;
    case ai_mode::Wander: ai_mode_39_wander(); return;
    case ai_mode::DodgeDive: ai_mode_40_dodge_dive(); return;
    case ai_mode::WalkToPerchedOpponent: ai_mode_41_move_to_corner(); return;
    case ai_mode::RunToPerchedOpponent: ai_mode_42_move_to_corner_run(); return;
    case ai_mode::StrikeOncomingRunner: ai_mode_43_strike_facing(); return;
    case ai_mode::WalkTowardCorner: ai_mode_44_walk_to_corner(); return;
    case ai_mode::WalkToPartnerAndTag: ai_mode_45_tag(); return;
    case ai_mode::WaitOutWhip: ai_mode_46_whip_wait(); return;
    case ai_mode::GoOutsideToOpponent: ai_mode_47_go_outside(); return;
    default: break;
    }
    WT_UNDECOMPILED("ai_mode_run: mode out of range (unchecked in the original)");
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
    case 9: ai_set_mode(ai_mode::StruggleWhileDazed); break;  // 37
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
// Revenge: may_act_b (0x800DEEE8). No difference found.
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
// Revenge: grapple_attempt_target (0x800CE748). The catch-runner case (grapple_flags 0x4) has no angle test (only
// within 90); the apron case (grapple_flags 0x2000) uses joint 17 for both points within 30 (Revenge joints 17 / 18
// within 35); the plain case is a point 43 ahead of the body point within 56 (Revenge grapple_hand_reach).
// - grapple_flags 0x4 (catch runner): each candidate whose body point (+0x5C) is within 90 of the grappler's.
// - Otherwise, per candidate: grappler on the floor (flags_lo 0x10) at one in the ring (flags_lo 0x4): joints
//   17 / 19 (+0x15C / +0x17C) within 45 of its body point; else grapple_flags 0x2000 (apron): joint 17 (+0x15C)
//   twice, within 30; else the point 43 ahead of the grappler's body point (facing) within 56.
s8 grapple_attempt_target(Wrestler *w) {
    if (w->anim_frame < w->anim_player[ap::HitStart])  // +0x360 window start
        return -1;
    if (w->anim_player[ap::HitEnd] < w->anim_frame)  // +0x361 window end
        return -1;
    s8 targets[4];  // sp+100: hit_candidates fills four entries (-1 when unused)
    hit_candidates(w, 0, targets);
    s16 i;  // sp+96
    if (w->grapple_flags & grapple_flags::Grab) {  // catch runner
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
        // on the floor, at one in the ring
        if ((w->flags_lo & flags_lo::OnFloor) && (g_wrestlers[candidate].flags_lo & flags_lo::InRing)) {
            point_a = w->joints[15];  // joint 17
            point_b = w->joints[17];  // joint 19
            reach = 45.0f;
        } else if (w->grapple_flags & grapple_flags::FromApron) {  // apron reach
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
// - 3 (run): not whipped (run_flags 0x20) 2; whipped, itself 5, else to a corner (run_flags 0x08) 14, else 5.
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
        if (w->run_flags & run_flags::Whipped) {  // whipped
            if (w->slot == self->slot)
                situation = 5;
            else if (w->run_flags & run_flags::ToCorner)  // to a corner
                situation = 14;
            else
                situation = 5;
        } else {
            situation = 2;
        }
        break;
    case state::RunningRopeRebound:  // 4
        if (w->run_flags & run_flags::Whipped)  // whipped
            situation = 5;
        break;
    case state::RunningShoulderBlock: case state::CornerReboundStrike: case state::ApronStrikeIntoRing:
    case state::ApronStrikeDownToFloor: case state::ApronStrikeAlongApron: case state::StrongStrike:
    case state::StrikeAtRunner: case state::GetUpAttack: case state::WeaponSwingLight:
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

// N64 0x8009F7E8: a 12-bit angle to one of 8 directions: (angle + 6400) / 512 (C division, truncating), & 7, as
// s16. 6400 = 4096 + 2048 + 256: the direction opposite the angle.
// (Revenge's angle_dir8_back (0x800D3614), which adds 2048 and calls angle_dir8 (+ 4352): a missed pairing.)
// Revenge: angle_dir8_back (0x800D3614).
s16 angle_dir8_back(s32 angle) {
    angle = angle + 6400;
    angle = angle / 512;
    angle = angle & 7;
    return (s16)angle;
}

// N64 0x800B5590: sets up the CPU AI block of `slot`: the slot's difficulty (g_cpu_level, reset to 1 when
// outside 0-2), flags 0, a00 0, mode 0, and skill = g_ai_skill_by_level[level] + (rand_pool_next() % 60 - 30),
// at least 0.
// Revenge: ai_state_init (0x800A97A0).
void ai_state_init(s8 slot) {
    s16 adjust;
    // The original does not check the slot.
    if ((u32)slot >= 4) WT_UNDECOMPILED("slot out of range (unchecked in the original)");
    s16 level = mem_s16(A_CPU_LEVEL + slot * 2);
    if (level < 0 || level >= 3)
        mem_w16(A_CPU_LEVEL + slot * 2, cpu_level::Normal);
    g_ai_blocks[slot].flags = 0;
    g_ai_blocks[slot].level = mem_s16(A_CPU_LEVEL + slot * 2);
    g_ai_blocks[slot].a00 = 0;
    g_ai_blocks[slot].mode = 0;
    g_ai_blocks[slot].skill = mem_s16(A_AI_SKILL_BY_LEVEL + g_ai_blocks[slot].level * 2);
    adjust = (s16)(rand_pool_next() % 60 - 30);  // -30 .. +29 (div; remainder of a signed value)
    g_ai_blocks[slot].skill = (s16)(g_ai_blocks[slot].skill + adjust);
    if (g_ai_blocks[slot].skill < 0)
        g_ai_blocks[slot].skill = 0;
}

// N64 0x800B5A8C: AI mode 0's decision, by the CPU's situation class (block self_class): standing (1) runs
// the decision for each where-flag set in the block's flags word (several can run in one call); getting up
// (15) mode 38; grappling (16) mode 14; whipped runner (19) mode 46.
// - flags 0x1110000 and 0x20000: ai_decide_in_ring (each, so both bits run it twice); 0x40000 ai_vs_floor;
//   0x200000 ai_vs_apron_to_floor; 0x80000 ai_decide_apron_vs_ring; 0x400000 ai_decide_floor_vs_ring; 0x800000
//   ai_decide_floor_vs_apron.
// Revenge: ai_choose_mode (0x800A9D5C).
void ai_choose_mode() {
    switch (g_ai_cur_block->self_class) {
    case 1:  // standing
        if (g_ai_cur_block->flags & ai_flags::SamePlace)  // both in the same place
            ai_decide_in_ring();
        if (g_ai_cur_block->flags & ai_flags::RingVsApron)
            ai_decide_in_ring();
        if (g_ai_cur_block->flags & ai_flags::RingVsFloor)  // self in the ring, opponent on the floor
            ai_vs_floor();
        if (g_ai_cur_block->flags & ai_flags::ApronVsFloor)  // self on the apron, opponent on the floor
            ai_vs_apron_to_floor();
        if (g_ai_cur_block->flags & ai_flags::ApronVsRing)  // self on the apron, opponent in the ring
            ai_decide_apron_vs_ring();
        if (g_ai_cur_block->flags & ai_flags::FloorVsRing)  // self on the floor, opponent in the ring
            ai_decide_floor_vs_ring();
        if (g_ai_cur_block->flags & ai_flags::FloorVsApron)  // self on the floor, opponent on the apron
            ai_decide_floor_vs_apron();
        break;
    case 15:
        ai_set_mode(ai_mode::GetUp);  // 38
        break;
    case 16:
        ai_set_mode(ai_mode::LockupChooseAction);  // 14
        break;
    case 19:
        ai_set_mode(ai_mode::WaitOutWhip);  // 46
        break;
    }
}

// N64 0x800B5C48: the CPU's decision standing near its opponent: the floor / 4-way / tag target checks,
// tag-match handling, a corner chase, then by perceived distance and the opponent's class.
// - ai_maybe_climb_in, ai_try_switch_target, ai_check_target_tag: done when one acts.
// - flags_lo 0x8 (? on the apron as the illegal partner) in a two-team match without rule 0x40 and without
//   flags_lo 0x2: mode 44 (and the code goes on).
// - ai_wants_tag_out: mode 45, done.
// - flags_lo 0x8: on a 200 roll, mode 21 on an 800 roll else 22, done.
// - Opponent class 17: ai_vs_turnbuckle.
// - Perceived distance over 200: mode 26 over 250 on a 250 roll, else 25.
// - Opponent class 1: on a 500 roll table 0x800E760C; else under 130 table 0x800E75A4, under 160 table
//   0x800E75D4, else 0x800E7568.
// - Otherwise by ai_read_opponent's class (6 .. 15): a handler or table 0x800E7568; others table 0x800E762C.
// Revenge: ai_decide_in_ring (0x800AA290).
void ai_decide_in_ring() {
    if (ai_maybe_climb_in() != 0)
        return;
    if (ai_try_switch_target() != 0)
        return;
    if (ai_check_target_tag() != 0)
        return;
    // 64-bit flag tests below: the flags_hi half is masked with 0.
    if ((g_ai_self->flags_lo & flags_lo::OnApron) && (mem_u16(A_MATCH_TYPE) & match_type::Tag) &&
        !(mem_u16(A_MATCH_RULES) & match_rules::NoTag)) {
        if (!(g_ai_self->flags_lo & flags_lo::Legal))
            ai_set_mode(ai_mode::WalkTowardCorner);  // 44; no return: the checks below still run
    }
    if (ai_wants_tag_out(g_ai_self) != 0) {
        ai_set_mode(ai_mode::WalkToPartnerAndTag);  // 45
        return;
    }
    if ((g_ai_self->flags_lo & flags_lo::OnApron) && chance_check(200) != 0) {
        if (chance_check(800) != 0)
            ai_set_mode(ai_mode::HeadForRing);  // 21
        else
            ai_set_mode(ai_mode::DropOffApron);  // 22
        return;
    }
    if (g_ai_cur_block->opp_class == 17) {
        ai_vs_turnbuckle();
        return;
    }
    if (200.0 < (f64)g_ai_cur_block->dist_p) {
        if (250.0 < (f64)g_ai_cur_block->dist_p && chance_check(250) != 0)
            ai_set_mode(ai_mode::Run);  // 26
        else
            ai_set_mode(ai_mode::HeadForOpponent);  // 25
        return;
    }
    if (g_ai_cur_block->opp_class == 1) {
        if (chance_check(500) != 0)
            ai_pick_mode_weighted(0x800E760C);
        else if ((f64)g_ai_cur_block->dist_p < 130.0)
            ai_pick_mode_weighted(0x800E75A4);
        else if ((f64)g_ai_cur_block->dist_p < 160.0)
            ai_pick_mode_weighted(0x800E75D4);
        else
            ai_pick_mode_weighted(0x800E7568);
        return;
    }
    // Jump table 0x800E8520 over class - 6.
    switch (ai_read_opponent()) {
    case 6:
        ai_vs_attacker();
        break;
    case 7:
    case 15:
        ai_pick_mode_weighted(0x800E7568);
        break;
    case 8:
        ai_vs_downed();
        break;
    case 9:
    case 13:
        ai_vs_dazed();
        break;
    case 10:
        ai_vs_grappler();
        break;
    case 11:
        ai_decide_mid();
        break;
    case 12:
        ai_decide_close();
        break;
    case 14:
        ai_vs_cornered();
        break;
    default:
        ai_pick_mode_weighted(0x800E762C);
        break;
    }
}

// N64 0x800B6010: CPU AI in the ring with the opponent on the floor: the early target checks, then a table
// when a ring-out count is late; with traits 0x300 a dive (mode 47) when the opponent is far enough; else a
// mode from a table.
// Revenge: ai_vs_floor (0x800AA9A0). The early checks are ai_try_switch_target and ai_check_target_tag (no
// corner-climb check); the late-count test is fewer than 5 counts left; the traits word is header +0x1C with
// mask 0x300 (0x100 for the 280 distance); the chances are 200 (class 9) and 50 (class 1).
// - Any early check that acts ends the decision.
// - Ring-out count on with fewer than 5 counts left: table 0x800E765C.
// - Traits 0x300: opponent class 9, perceived opponent escape 61 or more and a 200 chance: mode 47 when the
//   distance is over 280 (traits 0x100) or 490. Then opponent class 1 and a 50 chance: the same test.
// - Otherwise table 0x800E7638.
void ai_vs_floor() {
    if (ai_try_switch_target() != 0)
        return;
    if (ai_check_target_tag() != 0)
        return;
    if (mem_s8(A_COUNTOUT_SETTING) != countout::Off && mem_s8(A_COUNTOUT_LEFT) < 5) {  // ring-out count on, late
        ai_pick_mode_weighted(0x800E765C);
        return;
    }
    // attrs points at the wrestler's header in RDRAM; +0x1C is its traits word.
    if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & 0x300) {
        if (g_ai_cur_block->opp_class == 9 && g_ai_cur_block->opp_escape_p >= 61 && chance_check(200) != 0) {
            f32 limit;
            if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & 0x100)
                limit = 280.0f;
            else
                limit = 490.0f;
            if (limit < g_ai_cur_block->dist_p) {
                ai_set_mode(ai_mode::GoOutsideToOpponent);  // 47: dive
                return;
            }
        }
        if (g_ai_cur_block->opp_class == 1 && chance_check(50) != 0) {
            f32 limit;
            if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & 0x100)
                limit = 280.0f;
            else
                limit = 490.0f;
            if (limit < g_ai_cur_block->dist_p) {
                ai_set_mode(ai_mode::GoOutsideToOpponent);  // 47: dive
                return;
            }
        }
    }
    ai_pick_mode_weighted(0x800E7638);
}

// N64 0x800B6238: CPU AI on the apron with the opponent on the floor: the early target checks, else mode 21.
// Revenge: ai_vs_apron_to_floor (0x800AABA0). The early checks are ai_try_switch_target and ai_check_target_tag
// (no corner-climb check).
void ai_vs_apron_to_floor() {
    if (ai_try_switch_target() != 0)
        return;
    if (ai_check_target_tag() != 0)
        return;
    ai_set_mode(ai_mode::HeadForRing);
}

// N64 0x800B6290: the CPU on the apron with its opponent in the ring.
// - The 4-way and tag target checks first.
// - In a two-team match without rule 0x40 and without flags_lo 0x2: mode 21 (climb in) while the partner's
//   flags_hi has 0x800, else table 0x800E7674.
// - Any other match: mode 21.
// Revenge: ai_decide_apron_vs_ring (0x800AABF8).
void ai_decide_apron_vs_ring() {
    if (ai_try_switch_target() != 0)
        return;
    if (ai_check_target_tag() != 0)
        return;
    // 64-bit flag tests: the flags_hi / partner_flags[1] halves are masked with 0.
    if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && !(mem_u16(A_MATCH_RULES) & match_rules::NoTag) &&
        !(g_ai_self->flags_lo & flags_lo::Legal)) {
        if (g_ai_self->partner_flags[0] & flags_hi::InHold)  // the partner's flags_hi
            ai_set_mode(ai_mode::HeadForRing);  // 21
        else
            ai_pick_mode_weighted(0x800E7674);
        return;
    }
    ai_set_mode(ai_mode::HeadForRing);  // 21
}

// N64 0x800B6388: the CPU on the floor with its opponent in the ring: the floor / 4-way / tag target checks,
// then ai_vs_turnbuckle against an opponent of class 17, else table 0x800E768C.
// Revenge: ai_decide_floor_vs_ring (0x800AAFF4).
void ai_decide_floor_vs_ring() {
    if (ai_maybe_climb_in() != 0)
        return;
    if (ai_try_switch_target() != 0)
        return;
    if (ai_check_target_tag() != 0)
        return;
    if (g_ai_cur_block->opp_class == 17) {
        ai_vs_turnbuckle();
        return;
    }
    ai_pick_mode_weighted(0x800E768C);
}

// N64 0x800B6428: the CPU on the floor with its opponent on the apron: the floor / 4-way / tag target
// checks, then table 0x800E76A4.
void ai_decide_floor_vs_apron() {
    if (ai_maybe_climb_in() != 0)
        return;
    if (ai_try_switch_target() != 0)
        return;
    if (ai_check_target_tag() != 0)
        return;
    ai_pick_mode_weighted(0x800E76A4);
}

// N64 0x800B649C: the opponent's class as the CPU reads it: the block's opp_class, except that when a roll
// on the CPU's skill fails, a striker (6) is read as grappling (10) and the reverse, and classes 7 / 18 as
// 10 or 6 on a 500 roll.
s16 ai_read_opponent() {
    s16 opp_class = g_ai_cur_block->opp_class;
    if (chance_check(g_ai_cur_block->skill) == 0) {
        switch (g_ai_cur_block->opp_class) {
        case 10:
            opp_class = 6;
            break;
        case 6:
            opp_class = 10;
            break;
        case 7:
        case 18:
            if (chance_check(500) != 0)
                opp_class = 10;
            else
                opp_class = 6;
            break;
        }
    }
    return opp_class;
}

// N64 0x800B6598: CPU AI on the floor (flags_lo 0x10) and not 0x100: climbs back in (mode 21) and returns 1
// when the ring-out count has fewer than 6 counts left, or, with no ring-out count, on a 100 chance; else 0.
// Revenge: ai_maybe_climb_in (0x800AB0E8). With a count on, no chance roll (Revenge: 200 x (6 - left)); with
// none, a 100 chance (Revenge: 20).
s32 ai_maybe_climb_in() {
    // The original tests the 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (!(g_ai_self->flags_lo & flags_lo::OnFloor))
        return 0;
    if (g_ai_self->flags_lo & flags_lo::Out)
        return 0;
    if (mem_s8(A_COUNTOUT_SETTING) == countout::Off) {  // no ring-out count
        if (chance_check(100) != 0) {
            ai_set_mode(ai_mode::HeadForRing);
            return 1;
        }
        return 0;
    }
    if (mem_s8(A_COUNTOUT_LEFT) < 6) {
        ai_set_mode(ai_mode::HeadForRing);
        return 1;
    }
    return 0;
}

// N64 0x800B665C: everyone-for-themselves matches (match type 0x400): presses C-right (switch target) and
// returns 1 when:
// - the opponent is farther than 230 (perceived), or,
// - unless the CPU has flags_lo 0x100 or 0xC, the opponent has flags_lo 0x100.
// Else 0.
// Revenge: ai_try_switch_target (0x800AB1B0).
s32 ai_try_switch_target() {
    if (mem_u16(A_MATCH_TYPE) & match_type::Elimination) {
        // 64-bit flag tests: the flags_hi halves are masked with 0.
        if ((g_ai_self->flags_lo & flags_lo::Out) || (g_ai_self->flags_lo & (flags_lo::InRing | flags_lo::OnApron))) {
            if (230.0 < (f64)g_ai_cur_block->dist_p) {
                g_ai_cur_block->pressed = btn::CRight;  // 1: switch target
                return 1;
            }
        } else {
            if (230.0 < (f64)g_ai_cur_block->dist_p) {
                g_ai_cur_block->pressed = btn::CRight;  // 1: switch target
                return 1;
            }
            s8 opponent_slot = g_ai_self->opponent;
            // The original does not check the opponent index.
            if ((u32)opponent_slot >= 4) WT_UNDECOMPILED("g_ai_self->opponent out of range (unchecked in the original)");
            if (g_wrestlers[opponent_slot].flags_lo & flags_lo::Out) {  // the opponent is out (eliminated)
                g_ai_cur_block->pressed = btn::CRight;  // 1: switch target
                return 1;
            }
        }
    }
    return 0;
}

// N64 0x800B6790: empty function (jr ra). No callers found by the index.
void nullsub_18() {
}

// N64 0x800B67A0: CPU AI in a two-team match (match type 0x200, not rule 0x40): presses C-right (block
// pressed = 1, switch target) and returns 1 when its target (+0x343) is the wrong one, as below; else 0.
// Revenge: ai_check_target_tag (0x800AB2B4). No difference found beyond the masks: flags_lo 8 (apron),
// 4 (ring), 2 (legal), and the target index at +0x343.
// - Self on the apron (8) without 2: target without 2 and on the apron -> press.
// - Then self in the ring (4) with 2: target without 2 and not in the ring -> press.
s32 ai_check_target_tag() {
    if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag))  // two teams
        return 0;
    if (mem_u16(A_MATCH_RULES) & match_rules::NoTag)
        return 0;
    // The original tests each 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (g_ai_self->flags_lo & flags_lo::OnApron) {  // self on the apron
        if (!(g_ai_self->flags_lo & flags_lo::Legal)) {
            s8 target_slot = g_ai_self->opponent;  // +0x343, lb
            // the original does not check
            if ((u32)target_slot >= 4) WT_UNDECOMPILED("ai_check_target_tag: target slot out of range");
            u32 target_flags = g_wrestlers[target_slot].flags_lo;
            if (!(target_flags & flags_lo::Legal) && (target_flags & flags_lo::OnApron)) {
                g_ai_cur_block->pressed = btn::CRight;  // 1: switch target
                return 1;
            }
        }
    }
    if (!(g_ai_self->flags_lo & flags_lo::InRing))  // self in the ring
        return 0;
    if (!(g_ai_self->flags_lo & flags_lo::Legal))
        return 0;
    s8 target_slot = g_ai_self->opponent;  // +0x343, lb
    // the original does not check
    if ((u32)target_slot >= 4) WT_UNDECOMPILED("ai_check_target_tag: target slot out of range");
    u32 target_flags = g_wrestlers[target_slot].flags_lo;
    if (target_flags & flags_lo::Legal)
        return 0;
    if (target_flags & flags_lo::InRing)
        return 0;
    g_ai_cur_block->pressed = btn::CRight;  // 1: switch target
    return 1;
}

// N64 0x800B6958: empty function (jr ra). No callers found by the index.
void nullsub_19() {
}

// N64 0x800B6968: CPU AI against a grappling opponent: a mode from a table by the distance; close in, with a
// chance of skill x 1.3, table 0x800E7730 when the opponent is in state 0x3D with grapple_flags 0x2.
// Revenge: ai_vs_grappler (0x800AB560). No difference found beyond the tables and numbers.
// - Distance over 200: table 0x800E76BC; over 160: 0x800E76E0.
// - Else the chance (skill x 1.3 in f64, truncated), then state 0x3D: grapple_flags 0x2 -> 0x800E7730, else
//   0x800E7718; no chance or another state: 0x800E7718.
void ai_vs_grappler() {
    if (200.0 < (f64)g_ai_cur_block->dist_p) {
        ai_pick_mode_weighted(0x800E76BC);
        return;
    }
    if (160.0 < (f64)g_ai_cur_block->dist_p) {
        ai_pick_mode_weighted(0x800E76E0);
        return;
    }
    // 1.3 is the f64 at 0x800E8558; cvt.w.d with the rounding mode set to truncate.
    if (chance_check((s16)(s32)((f64)g_ai_cur_block->skill * 1.3)) != 0 && g_ai_opp->state == state::GrappleAttempt) {
        if (g_ai_opp->grapple_flags & grapple_flags::Strong)  // strong grapple
            ai_pick_mode_weighted(0x800E7730);
        else
            ai_pick_mode_weighted(0x800E7718);
        return;
    }
    ai_pick_mode_weighted(0x800E7718);
}

// N64 0x800B6AD0: CPU AI against a striking opponent: farther than 190 a pick from the table at 0x800E775C;
// otherwise a block, the timed block (mode 32) on a chance of 300 when its perceived health is under 200,
// else the plain block (mode 31).
// - dist_p > 190.0 (f64): ai_pick_mode_weighted(0x800E775C).
// - chance_check(300) and self_health_p < 200: mode 32. Else mode 31.
// Revenge: ai_vs_attacker (0x800AB64C).
void ai_vs_attacker() {
    if (190.0 < (f64)g_ai_cur_block->dist_p) {  // f64 at 0x800E8560
        ai_pick_mode_weighted(0x800E775Cu);
        return;
    }
    if (chance_check(300) && g_ai_cur_block->self_health_p < 200) {  // own perceived health
        ai_set_mode(ai_mode::TimedBlock);  // 32
        return;
    }
    ai_set_mode(ai_mode::HoldBlock);  // 31
}

// N64 0x800B6B78: CPU AI against a downed opponent: taunt, pin, walk over, or a table pick.
// - Perceived opponent escape (opp_escape_p) 91 or more and own perceived health (self_health_p) under 120: on a chance
//   of (A_LAST_HEALTH_CHANGE[opponent] / 10) * 50, mode 34 (taunt).
// - Not SPECIAL (flags_lo 0x1000), perceived opponent health (opp_health_p) under 25, opp_escape_p 91 or more, on a
//   chance of 150: mode 5 (pin).
// - Farther than the opponent's body_radius_toward + 90: mode 33 (walk over).
// - opp_escape_p 91 or more, on a chance of 50: mode 36.
// - Otherwise a table pick: 0x800E7788 with skill 100 or more, else 0x800E77AC.
// Revenge: ai_vs_downed (0x800AB780).
void ai_vs_downed() {
    if (g_ai_cur_block->opp_escape_p >= 91 && g_ai_cur_block->self_health_p < 120) {
        // s16 per slot: the damage of the last hit the opponent took (lb slot, not checked)
        s16 chance = (s16)((mem_s16(A_LAST_HEALTH_CHANGE + (u32)((s32)g_ai_opp->slot * 2)) / 10) * 50);
        if (chance_check(chance)) {
            ai_set_mode(ai_mode::TauntAtOpponent);  // 34
            return;
        }
    }
    // 64-bit flag test: the flags_hi half is masked with 0.
    if (!(g_ai_self->flags_lo & flags_lo::Special)  // SPECIAL
        && g_ai_cur_block->opp_health_p < 25      // perceived opponent health
        && g_ai_cur_block->opp_escape_p >= 91     // perceived opponent escape
        && chance_check(150)) {
        ai_set_mode(ai_mode::PinDownedOpponent);  // 5
        return;
    }
    f32 reach = (f32)((f64)body_radius_toward(&g_ai_opp->pos, &g_ai_self->point_120, g_ai_opp->facing)
                      + 90.0);  // f64 at 0x800E8568
    if (reach < g_ai_cur_block->dist) {  // c.lt.s
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // 33
        return;
    }
    if (g_ai_cur_block->opp_escape_p >= 91 && chance_check(50)) {
        ai_set_mode(ai_mode::FlipDownedOpponent);  // 36
        return;
    }
    if (g_ai_cur_block->skill < 100)
        ai_pick_mode_weighted(0x800E77ACu);
    else
        ai_pick_mode_weighted(0x800E7788u);
}

// N64 0x800B6D9C: CPU AI against a dazed opponent or one about to rise (situation classes 9 and 13).
// Revenge: ai_vs_dazed (0x800AB96C), not ai_vs_downed (Revenge's handler for a downed
// opponent, class 8). No flags_lo SPECIAL / finisher tests, no corner climb, no evade roll; the taunt chance
// comes from the perceived opponent escape, not the per-slot health change; the near choice is a table pick.
// - Perceived opponent escape (opp_escape_p) 91 or more and own perceived health (self_health_p) under 120: on a chance
//   of (opp_escape_p / 30) * 30 + 30, mode 34 (taunt).
// - Farther than 130: mode 33 (walk over).
// - Opponent class 13 (about to rise): mode 19 (wait and watch).
// - Otherwise a table pick: 0x800E77D0 with skill 100 or more, else 0x800E77E8.
void ai_vs_dazed() {
    if (g_ai_cur_block->opp_escape_p >= 91 && g_ai_cur_block->self_health_p < 120) {
        s16 chance = (s16)((g_ai_cur_block->opp_escape_p / 30) * 30 + 30);
        if (chance_check(chance)) {
            ai_set_mode(ai_mode::TauntAtOpponent);  // 34
            return;
        }
    }
    if (130.0 < (f64)g_ai_cur_block->dist) {  // the f64 at 0x800E8570
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // 33
        return;
    }
    if (g_ai_cur_block->opp_class == 13) {
        ai_set_mode(ai_mode::WaitAndWatch);  // 19
        return;
    }
    if (g_ai_cur_block->skill < 100)
        ai_pick_mode_weighted(0x800E77E8u);
    else
        ai_pick_mode_weighted(0x800E77D0u);
}

// N64 0x800B6EEC: CPU AI against a staggered opponent.
// - Over 100 away (f32 compare) and a skill chance: mode 7 (a running attack, ai.md), AI flag 0x02.
// - Else over 130 away (f64 compare): mode 33.
// - Else a weighted pick: table 0x800E7820 with skill under 100, else 0x800E7808.
// Revenge: ai_vs_attacker (0x800AB64C). Not the same function. The same function in Revenge is ai_decide_mid
// (0x800ABC40):
// - it has no AI flag 0x02;
// - it has one table (0x800E35E0) for both skills;
// - it tests "under 130" before choosing mode 33.
// Revenge: ai_decide_mid (0x800ABC40).
void ai_decide_mid() {
    if (g_ai_cur_block->dist_p > 100.0f && chance_check(g_ai_cur_block->skill)) {
        ai_set_mode(ai_mode::RunAndStrike);  // 7: a running attack (ai.md)
        g_ai_cur_block->flags |= ai_flags::UseLearntTiming;  // AI flag 0x02
        return;
    }
    if (130.0 < (f64)g_ai_cur_block->dist_p) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // 33
        return;
    }
    if (g_ai_cur_block->skill < 100)
        ai_pick_mode_weighted(0x800E7820u);  // (bound, mode, flags) triples, low skill
    else
        ai_pick_mode_weighted(0x800E7808u);  // (bound, mode, flags) triples
}

// N64 0x800B6FFC: CPU AI against an opponent in situation class 12.
// - Farther than 130: mode 33 (walk over).
// - Then (without returning) a table pick that replaces it: 0x800E7838 with skill 100 or more, else
//   0x800E7850.
// Revenge: ai_decide_close (0x800ABCD8).
void ai_decide_close() {
    if (130.0 < (f64)g_ai_cur_block->dist_p)  // f64 at 0x800E8580
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // 33; the original goes on to the pick below
    if (g_ai_cur_block->skill < 100)
        ai_pick_mode_weighted(0x800E7850u);
    else
        ai_pick_mode_weighted(0x800E7838u);
}

// N64 0x800B7090: CPU AI against a cornered opponent: a running corner attack (mode 35) on a skill chance when
// over 130 away; a taunt (mode 34) with perceived opponent escape 61 or more, perceived opponent health under
// 50 and a 50 chance; else a table by the perceived opponent escape.
// Revenge: ai_vs_cornered (0x800ABD50). The skill-chance branch here sets mode 35 directly when over 130 away
// (Revenge: a table when over 160) and comes first; the taunt thresholds are 61 / 50 (Revenge 91 / 40); the
// last table choice is by escape 31 or more only.
// - Skill chance and distance over 130: mode 35.
// - Escape 61+, health under 50 and a 50 chance: mode 34.
// - Escape 31 or more: table 0x800E7868, else 0x800E7874.
void ai_vs_cornered() {
    // 130.0 is the f64 at 0x800E8588.
    if (chance_check(g_ai_cur_block->skill) != 0 && 130.0 < (f64)g_ai_cur_block->dist_p) {
        ai_set_mode(ai_mode::RunThenMove);
        return;
    }
    if (g_ai_cur_block->opp_escape_p >= 61 && g_ai_cur_block->opp_health_p < 50 && chance_check(50) != 0) {
        ai_set_mode(ai_mode::TauntAtOpponent);
        return;
    }
    if (g_ai_cur_block->opp_escape_p >= 31)
        ai_pick_mode_weighted(0x800E7868);
    else
        ai_pick_mode_weighted(0x800E7874);
}

// N64 0x800B71A0: CPU AI against an opponent on the turnbuckle: sets block +0x00 to 4, then picks AI mode 39,
// 40, 41 or 42 from the CPU's flags_lo (4 / 8 / 0x10), the corner distance on the opponent's side (block
// corners[opponent dir]), the opponent's state (9, steps 3/4/7) and skill chances. Without any of the three
// flags it sets no mode.
// Revenge: ai_vs_turnbuckle (0x800ABE20). No difference found beyond the masks, the state number and offsets.
// - flags_lo 4 (ring):
//   - Corner distance over 380 -> 39.
//   - Else the opponent in state 9 at step 3, 4 or 7 and a skill chance: corner distance under 200 -> 41,
//     else step 3 -> 42, else 40.
//   - Otherwise a skill chance -> 40, else 39.
// - flags_lo 8 (apron): 40.
// - flags_lo 0x10 (floor): corner distance under 380 -> 40, else 39.
void ai_vs_turnbuckle() {
    g_ai_cur_block->a00 = 4;
    // 64-bit flag tests: the flags_hi half is masked with 0 (never set) throughout.
    if (g_ai_self->flags_lo & flags_lo::InRing) {  // in the ring
        s16 dir = g_ai_opp->dir;
        if ((u32)dir >= 4) WT_UNDECOMPILED("corner index (opponent dir) out of range");  // the original does not check
        // 380.0 is the f64 at 0x800E8590.
        if ((f64)g_ai_cur_block->corners[dir] > 380.0) {
            ai_set_mode(ai_mode::Wander);
            return;
        }
        Wrestler *o = g_ai_opp;
        if (o->state == state::TurnbucklePerch &&
            (o->state_step == 3 || o->state_step == 4 || o->state_step == 7) &&
            chance_check(g_ai_cur_block->skill) != 0) {
            dir = g_ai_opp->dir;
            // the original does not check
            if ((u32)dir >= 4) WT_UNDECOMPILED("corner index (opponent dir) out of range");
            if ((f64)g_ai_cur_block->corners[dir] < 200.0)
                ai_set_mode(ai_mode::WalkToPerchedOpponent);
            else if (g_ai_opp->state_step == 3)
                ai_set_mode(ai_mode::RunToPerchedOpponent);
            else
                ai_set_mode(ai_mode::DodgeDive);
            return;
        }
        if (chance_check(g_ai_cur_block->skill) != 0)
            ai_set_mode(ai_mode::DodgeDive);
        else
            ai_set_mode(ai_mode::Wander);
        return;
    }
    if (g_ai_self->flags_lo & flags_lo::OnApron) {  // on the apron
        ai_set_mode(ai_mode::DodgeDive);
        return;
    }
    if (g_ai_self->flags_lo & flags_lo::OnFloor) {  // on the floor
        s16 dir = g_ai_opp->dir;
        if ((u32)dir >= 4) WT_UNDECOMPILED("corner index (opponent dir) out of range");  // the original does not check
        // 380.0 is the f64 at 0x800E8598.
        if ((f64)g_ai_cur_block->corners[dir] < 380.0)
            ai_set_mode(ai_mode::DodgeDive);
        else
            ai_set_mode(ai_mode::Wander);
    }
}

// N64 0x800C95E0: resets wrestler `slot`'s 8 entries of A_AI_MOVE_REACH (64 bytes per wrestler, 8 per entry):
// reach 150.0, hit frame 15, count 0.
// Revenge: ai_strike_reach_reset (0x800C2B20).
void ai_learn_reset(s8 slot) {
    for (s16 i = 0; i < 8; i++) {
        u32 entry = A_AI_MOVE_REACH + (u32)((s32)slot << 6) + (u32)((s32)i << 3);
        mem_wf32(entry, 150.0f);   // f32 reach
        mem_w16(entry + 0x4, 15);  // s16 hit frame
        mem_w16(entry + 0x6, 0);   // s16 count
    }
}

// N64 0x800CD894: the CPU learns a strike's reach, on the move's hit frame (anim_player[ap::HitStart]).
// - The x/z distance from the striker's position to its striking joint (move_params hit_joint) plus 15 goes
//   into the slot's record for the strike kind (A_AI_MOVE_REACH, 0x800F1870), as does the frame.
// - Later strikes average with what is there, and the record counts them.
// Revenge: ai_learn_strike_reach (0x800C5FBC).
// - Move numbers are this game's (5 / 123 -> 0, 6 / 124 -> 1, 125 -> 2, 126 -> 3, 128 -> 4, 154 -> 5,
//   155 -> 6, 4 / 122 -> 7).
// - Another move does not return early but goes on with the kind unset.
// - The joint points are indexed from +0x4C (joint 1 = +0x5C), Revenge's from +0x5C.
// - The records: 0x800F1870 + slot * 64 + kind * 8: f32 reach, s16 frame (+4), s16 count (+6).
void ai_learn_strike_reach(Wrestler *w) {
    if (w->anim_frame != (s32)w->anim_player[ap::HitStart])  // lh against lbu +0x360
        return;
    s8 slot = w->slot;  // lb
    s16 kind;
    switch (w->move_num) {  // lh +0x372
    case 5: case 123: kind = 0; break;
    case 6: case 124: kind = 1; break;
    case 125: kind = 2; break;
    case 126: kind = 3; break;
    case 128: kind = 4; break;
    case 154: kind = 5; break;
    case 155: kind = 6; break;
    case 4: case 122: kind = 7; break;
    default:
        // ? the original does not return: it goes on with the kind's stack slot unset (whatever it held).
        WT_UNDECOMPILED("strike kind unset: move not a learnt strike");
    }
    s32 joint = (s32)(s8)w->move_params[0x0B];  // hit_joint, lb +0x383
    // The wrestler's joint points from +0x4C, 16 bytes apart (joint 1 is +0x5C point_120). A signed offset
    // (lb, sll 4, addu, addiu 76): not wf, whose u32 offset would wrap on a 64-bit host.
    f32 distance = vec_xz_dist_angle(&w->pos, (Vec3 *)((u8 *)w + (0x4C + 16 * joint)), nullptr);
    f32 reach = (f32)((f64)distance + 15.0);
    u32 rec = A_AI_MOVE_REACH + (u32)((s32)slot * 64) + (u32)((s32)kind * 8);
    if (mem_s16(rec + 6) == 0) {
        mem_wf32(rec, reach);
        mem_w16(rec + 4, (u16)w->anim_player[ap::HitStart]);
    } else {
        f32 sum = mem_f32(rec) + reach;
        mem_wf32(rec, (f32)((f64)sum / 2.0));
        s32 frame = (s32)mem_s16(rec + 4) + (s32)w->anim_player[ap::HitStart];
        mem_w16(rec + 4, (u16)(frame / 2));  // bgez / addiu 1 / sra 1: rounds toward zero
    }
    mem_w16(rec + 6, (u16)(mem_s16(rec + 6) + 1));
}

// N64 0x800DF244: ai_set_mode, then flags_lo 0x1000000 (rerun the new state now) on the CPU's own wrestler, so
// the mode's input is acted on this frame.
// (Revenge's ai_set_mode_now (0x800AD98C): a missed pairing; there ai_set_mode is inlined and the bit is
// 0x10000000.)
// Revenge: ai_set_mode_now (0x800AD98C).
void ai_set_mode_now(s16 mode) {
    ai_set_mode(mode);
    // A 64-bit OR of (flags_hi, flags_lo) with (0, 0x1000000): flags_hi is written back unchanged.
    g_ai_self->flags_lo = g_ai_self->flags_lo | flags_lo::RunAgain;  // rerun the new state now
    g_ai_self->flags_hi = g_ai_self->flags_hi;
}

// N64 0x800DF298: a weighted pick of the CPU's next mode.
// Revenge: ai_pick_mode_weighted (0x800ADA38). Sets the mode through ai_set_mode (Revenge inlines it),
// then ORs the entry's flags into the AI flags.
// - The table in RDRAM: 6-byte entries (s16 threshold, s16 mode, u16 AI flags), ended by threshold -1.
// - Walks to the first entry whose threshold is not below a rand_pool_next roll (or the -1 entry).
void ai_pick_mode_weighted(u32 table) {
    s16 roll = rand_pool_next();
    if (mem_s16(table) != -1) {
        do {
            if (!(mem_s16(table) < roll))
                break;
            table += 6;
        } while (mem_s16(table) != -1);
    }
    ai_set_mode(mem_s16(table + 2));
    g_ai_cur_block->flags |= mem_u16(table + 4);
}

// N64 0x800DF4A8: the ring quarter of a wrestler from the signs of its point_120 x and z: x > 0 and
// z > 0: 0; x > 0 only: 1; neither: 2; z > 0 only: 3 (the comparisons are 0 < value, so 0 and NaN count
// as not above).
// Revenge: ring_quadrant (0x800ADAE4). No difference found (the result is an s16 here).
s16 ring_quadrant(Wrestler *w) {
    s16 quarter;
    if (0.0f < w->point_120.x) {
        if (0.0f < w->point_120.z)
            quarter = 0;
        else
            quarter = 1;
    } else {
        if (0.0f < w->point_120.z)
            quarter = 3;
        else
            quarter = 2;
    }
    return quarter;
}

// N64 0x800DF9E8: AI mode 0: ai_choose_mode.
// Revenge: ai_mode_0_think (0x800AE1B8). No difference found (Revenge's callee is ai_choose_mode).
void ai_mode_0_think() {
    ai_choose_mode();
}

// N64 0x800DFBC0: AI mode 2: a grapple attempt by A that hands over to mode 1 (engage) at its step 1.
// Revenge: ai_mode_2_grapple_approach (0x800AE37C). The modes are set through ai_set_mode (Revenge
// inlines it); the states are 1, 0x27 and 0x3D.
// - Step 0: holds A, step 1.
// - Step 1: standing (1) or settling (0x27): mode 1 at step 1; in the grapple attempt (0x3D): holds A;
//   anything else: mode 0.
void ai_mode_2_grapple_approach() {
    switch (g_ai_cur_block->step) {
    case 0:
        g_ai_cur_block->held = btn::A;
        g_ai_cur_block->step++;
        return;
    case 1:
        switch (g_ai_self->state) {
        case state::Standing:
        case state::SettleAfterAnimation:  // 0x27
            ai_set_mode(ai_mode::EngageNearbyOpponent);
            g_ai_cur_block->step = 1;
            return;
        case state::GrappleAttempt:  // 0x3D
            g_ai_cur_block->held = btn::A;
            return;
        default:
            ai_set_mode(ai_mode::Think);
            return;
        }
    default:
        return;
    }
}

// N64 0x800E007C: AI mode 5: holds C-down while the opponent has flags_lo 0x10000 (lying for the pin),
// else mode 0.
// Revenge: ai_mode_5_pin (0x800AE75C). Another body: no steps; Revenge holds L for one frame, then mode 0.
void ai_mode_5_pin() {
    if (g_ai_opp->flags_lo & flags_lo::Down)  // the opponent lying (ai.md: the pin)
        g_ai_cur_block->held = btn::CDown;
    else
        ai_set_mode(ai_mode::Think);
}

// N64 0x800E00E0: AI mode 6: holds B through a strike, with the d-pad (0x0F00) added by the learned
// hit frames or on a roll.
// Revenge: ai_mode_6_strong_strike (0x800AE7C8). The states are 0x1D (hold B) and 0x1E (wait); the
// learned frames are A_AI_MOVE_REACH's first two records (s16 +0x04 and +0x0C, 64 bytes per slot); the
// d-pad is ORed into the held word; mode 0 through ai_set_mode.
// - Step 0: holds B, step 1.
// - Step 1, in the strike (0x1D): holds B.
//   - With AI flag 0x02: record 1's hit frame below record 0's: the d-pad added; equal: on a 50% roll the
//     d-pad added; otherwise nothing more.
//   - Without the flag: on a 50% roll the d-pad added.
// - Step 1, in the strong strike (0x1E): waits.
// - Step 1, anything else: mode 0.
void ai_mode_6_strong_strike() {
    switch (g_ai_cur_block->step) {
    case 0:
        g_ai_cur_block->held = btn::B;
        g_ai_cur_block->step++;
        return;
    case 1:
        switch (g_ai_self->state) {
        case state::Strike: {  // 0x1D
            g_ai_cur_block->held = btn::B;
            if (g_ai_cur_block->flags & ai_flags::UseLearntTiming) {
                s8 slot = g_ai_self->slot;
                u32 learned = A_AI_MOVE_REACH + (u32)((s32)slot << 6);
                if (mem_s16(learned + 0xC) < mem_s16(learned + 0x4)) {
                    g_ai_cur_block->held |= btn::DPad;
                } else if (mem_s16(learned + 0xC) == mem_s16(learned + 0x4)) {
                    if (chance_check(500))
                        g_ai_cur_block->held |= btn::DPad;
                }
            } else {
                if (chance_check(500))
                    g_ai_cur_block->held |= btn::DPad;
            }
            return;
        }
        case state::StrongStrike:  // 0x1E: wait
            return;
        default:
            ai_set_mode(ai_mode::Think);
            return;
        }
    default:
        return;
    }
}

// N64 0x800E0710: the dir8 (0-7) the CPU runs toward relative to its opponent.
// Revenge: ai_run_strike_dir (0x800AEBF0). No difference found.
// - An even dir 2i for the first ring side i (side angles, s32 table 0x800E7030) whose angle is within 170 of
//   the angle to the opponent (block +0x38).
// - Else an odd dir 2i + 1 for the first corner i (f32 x / z pairs at 0x800E6FF0) whose angle from the CPU's
//   point_120 is within 170 of it.
// - -1 when none is.
s16 ai_run_strike_dir() {
    for (s16 i = 0; i < 4; i++) {
        // the ring sides' angles, s32 table at 0x800E7030 (Revenge's A_SIDE_ANGLES)
        if (abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)i), g_ai_cur_block->angle)) < 170)
            return (s16)(i * 2);
    }
    for (s16 i = 0; i < 4; i++) {
        Vec3 corner;  // sp+56
        // the ring corners, (x, z) f32 pairs (Revenge's A_RING_CORNERS)
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)i);
        corner.y = 0.0f;  // ? the original leaves y (sp+60) unwritten; vec_xz_dist_angle reads only x and z
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)i);
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } toward;  // sp+40: vec_xz_dist_angle's out record (angle at sp+52)
        vec_xz_dist_angle(&g_ai_self->point_120, &corner, &toward);
        if (abs_i(angle_diff(toward.angle, g_ai_cur_block->angle)) < 170)
            return (s16)(i * 2 + 1);
    }
    return -1;
}

// N64 0x800E08A8: AI mode 8, the whip and after: C-down plus a random d-pad direction for one frame (the whip
// input in the lock-up), then waits while the CPU whips, settles or locks up; standing, waits while the
// opponent runs from the whip, then on
// the opponent's class 5 rolls for mode 43 (30%) or mode 9; any other case mode 0.
// Revenge: ai_mode_8_whip_follow_up (0x800AED24). What differs:
// - World Tour has an extra first step (holds and presses C-down + a random d-pad direction from the table
//   0x800E7090).
// - The wait states are 10 (whip attacker), 39 (settle) and also 62 (lockup attacker).
// - The final roll is rand_pool_next() < 300 with no on-the-floor test.
// - The modes are set through ai_set_mode.
// - Step 0: d-pad bits of entry (rand_pool_next() % 8) of 0x800E7090, | C-down, held and pressed; step 1.
// - Step 1: own state 10, 39 or 62: wait. Standing (1): the opponent in 11 (whip runner) waits; the
//   opponent's class 5: step 2; else mode 0. Any other own state: mode 0.
// - Step 2: a roll below 300: mode 43, else mode 9.
void ai_mode_8_whip_follow_up() {
    switch (g_ai_cur_block->step) {
    case 0: {
        s16 roll = rand_pool_next();
        // 0x800E7090: u16[8] d-pad bits per dir8 (signed % 8: the original also handles a negative roll).
        g_ai_cur_block->held = (u16)(mem_u16(A_DIR8_BUTTONS + (u32)((s32)(roll % 8) * 2)) | btn::CDown);
        g_ai_cur_block->pressed = g_ai_cur_block->held;
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    }
    case 1:
        switch (g_ai_self->state) {
        case state::Standing:  // 1
            if (g_ai_opp->state != state::IrishWhipRunner) {  // 11: wait while the opponent runs
                if (g_ai_cur_block->opp_class == 5)
                    g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                else
                    ai_set_mode(ai_mode::Think);
            }
            break;
        case state::IrishWhipAttacker:     // 10
        case state::SettleAfterAnimation:  // 39
        case state::LockupAttacker:        // 62
            break;
        default:
            ai_set_mode(ai_mode::Think);
            break;
        }
        break;
    case 2: {
        s16 roll = rand_pool_next();
        if (roll < 300)
            ai_set_mode(ai_mode::StrikeOncomingRunner);  // 43
        else
            ai_set_mode(ai_mode::CatchRunner);  // 9
        break;
    }
    }
}

// N64 0x800E0E28: AI mode 10: holds R for one frame, then waits while the CPU picks the opponent up
// (state 45), then mode 0.
// Revenge: ai_mode_10_pickup (0x800AF1B8). No difference found beyond the numbers (state 45); mode 0 is set
// through ai_set_mode.
void ai_mode_10_pickup() {
    switch (g_ai_cur_block->step) {
    case 0:
        g_ai_cur_block->held = btn::R;  // 16
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    case 1:
        if (g_ai_self->state != state::PickUpDownedOpponentAttacker)  // 45: wait while picking up
            ai_set_mode(ai_mode::Think);
        break;
    }
}

// N64 0x800E0EDC: AI mode 11: holds L (evade), then a roll for another evade-type mode.
// Revenge: ai_mode_11_counter_l (0x800AF23C). No difference found beyond the numbers (states 1, 39 and the
// wait state 83; the distance 130.0 is an f64 constant at 0x800E92D8); the modes are set through
// ai_set_mode.
// - Step 0: holds L (0x20); step 1.
// - Step 1: in state 83 (grapple evade): wait. In state 1 or 39: within 130 of the opponent, on a skill
//   roll and with the opponent's class 10, a roll below 500 picks mode 11, below 750 mode 28, else mode 29.
//   A failed test, or any other state: mode 0.
void ai_mode_11_counter_l() {
    switch (g_ai_cur_block->step) {
    case 0:
        g_ai_cur_block->held = btn::L;  // 32
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    case 1:
        switch (g_ai_self->state) {
        case state::Standing:              // 1
        case state::SettleAfterAnimation:  // 39
            if ((f64)g_ai_cur_block->dist_p < 130.0 &&  // f64 constant 0x800E92D8
                chance_check(g_ai_cur_block->skill) && g_ai_cur_block->opp_class == 10) {
                s16 roll = rand_pool_next();
                if (roll < 500)
                    ai_set_mode(ai_mode::PressLButton);  // 11 (this mode again)
                else if (roll < 750)
                    ai_set_mode(ai_mode::GrappleEvade);  // 28
                else
                    ai_set_mode(ai_mode::WaitThenGrapple);  // 29
                return;
            }
            ai_set_mode(ai_mode::Think);
            break;
        case state::GrappleEvade:  // 83: wait
            break;
        default:
            ai_set_mode(ai_mode::Think);
            break;
        }
        break;
    }
}

// N64 0x800E122C: AI mode 13: holds A into a ground grapple or hold (states 51 / 53); on the floor presses R
// (break) while the ring-out count left is under 4; any other state: mode 0.
// Revenge: ai_mode_13_grapple (0x800AF52C).
// - Step 0 always holds A (no A+B on low perceived spirit).
// - Step 1 presses R with only two tests, on the floor (flags_lo 0x10) and g_countout_left < 4 (Revenge also
//   tests a match rule bit and the count-out option, with < 3).
// - Mode 0 is set through ai_set_mode.
void ai_mode_13_grapple() {
    switch (g_ai_cur_block->step) {
    case 0:
        g_ai_cur_block->held = btn::A;  // 0x8000
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    case 1:
        switch (g_ai_self->state) {
        case state::GroundGrappleAttacker:  // 51
        case state::GroundHoldAttacker:     // 53
            // flags_hi & 0 / flags_lo & 0x10: the 64-bit flag pair tested as two words; 0x10 = on the floor.
            if (((g_ai_self->flags_hi & 0u) != 0 || (g_ai_self->flags_lo & flags_lo::OnFloor) != 0) &&
                mem_s8(A_COUNTOUT_LEFT) < 4)
                g_ai_cur_block->pressed = btn::R;  // 16
            break;
        default:
            ai_set_mode(ai_mode::Think);
            break;
        }
        break;
    }
}

// N64 0x800E19F4: AI mode 15: holds C-down toward an opponent slumped in a corner (state 19), then grapples
// (mode 2).
// Revenge: ai_mode_15_run_at_cornered (0x800AFDAC). No difference found beyond the numbers (state 19); the
// modes are set through ai_set_mode.
// - Step 0: the opponent in 19: holds C-down; else mode 0. Either way step + 1 (so mode 0 is left at step 1).
// - Step 1: goes on to step 2 once the CPU's class is not 2.
// - Step 2: the opponent still in 19: with the CPU's class 1, mode 2; the opponent out of 19: mode 0.
void ai_mode_15_run_at_cornered() {
    switch (g_ai_cur_block->step) {
    case 0:
        if (g_ai_opp->state == state::SlumpedInCorner)  // 19
            g_ai_cur_block->held = btn::CDown;  // 4
        else
            ai_set_mode(ai_mode::Think);
        // The mode-0 path falls through here too: the original leaves mode 0 with step 1.
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    case 1:
        if (g_ai_cur_block->self_class != 2)
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    case 2:
        if (g_ai_opp->state == state::SlumpedInCorner) {  // 19
            if (g_ai_cur_block->self_class == 1)
                ai_set_mode(ai_mode::GrappleApproach);  // 2
        } else {
            ai_set_mode(ai_mode::Think);
        }
        break;
    }
}

// N64 0x800E1DF4: AI mode 18: reflex: a roll on skill x a rate from the CPU's perceived health presses
// A+B+L+R (mash out of pins, holds and knockdowns); then, unless the CPU's class is 4, 8 or 14, mode 0
// (re-run this frame).
// Revenge: ai_mode_18_ground_hold (0x800B0090).
// - The rate is computed inline (Revenge calls ai_struggle_rate): 0.9 with perceived health (+0x16) >= 129,
//   1.0 with >= 65, else 1.2, then halved in f64.
// - The roll and the press come first and happen every frame, before the class test (Revenge tests the class
//   first).
// - The class test leaves through ai_set_mode_now, not a plain mode 0.
void ai_mode_18_ground_hold() {
    f32 rate;
    if (g_ai_cur_block->self_health_p >= 129)
        rate = 0.9f;  // f32 constant 0x800E9318
    else if (g_ai_cur_block->self_health_p >= 65)
        rate = 1.0f;
    else
        rate = 1.2f;  // f32 constant 0x800E931C
    rate = (f32)((f64)rate * 0.5);  // f64 0x3FE00000_00000000
    // cvt.w.s with the rounding mode set to truncate; the s32 goes to chance_check's s16 parameter.
    if (chance_check((s16)(s32)((f32)g_ai_cur_block->skill * rate)))
        g_ai_cur_block->pressed = btn::A | btn::B | btn::L | btn::R;  // 0xC030
    switch (g_ai_cur_block->self_class) {
    case 4:
    case 8:
    case 14:
        break;
    default:
        ai_set_mode_now(ai_mode::Think);
        break;
    }
}

// N64 0x800E213C: AI mode 20: steers at the opponent for 1-16 frames while the CPU's class is 1.
// Revenge: ai_mode_20_walk_to_opponent_timed (0x800B0360).
// - Tests the CPU's class 1 (block +0x14) where Revenge tests the standing state; no ring-zone test and no
//   mode 21.
// - The d-pad comes from ai_steer, or from ai_steer_axis on the floor (flags_lo 0x10), not from a dir8 table.
// - The reach test is xz_within on point_120.
// - Step 0 (class 1, else mode 0): clears the held buttons, the timer (+0x0E) = rand_pool_next() & 15; step 1.
// - Step 1 (class 1, else mode 0): within 100 of the opponent: mode 0, but the code goes on (step 0 then).
//   Holds the steering d-pad, counts the timer down; below 0: mode 0.
void ai_mode_20_walk_to_opponent_timed() {
    switch (g_ai_cur_block->step) {
    case 0:
        if (g_ai_cur_block->self_class == 1) {
            g_ai_cur_block->held = 0;
            s16 roll = rand_pool_next();
            g_ai_cur_block->mode_timer = (s16)(roll & 0xF);
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        } else {
            ai_set_mode(ai_mode::Think);
        }
        break;
    case 1:
        if (g_ai_cur_block->self_class == 1) {
            if (xz_within(&g_ai_self->point_120, &g_ai_opp->point_120, 100.0f, nullptr))
                ai_set_mode(ai_mode::Think);
            // (no return: the original goes on to steer and count down after setting mode 0)
            // flags_hi & 0 / flags_lo & 0x10: the 64-bit flag pair tested as two words; 0x10 = on the floor.
            if ((g_ai_self->flags_hi & 0u) != 0 || (g_ai_self->flags_lo & flags_lo::OnFloor) != 0)
                g_ai_cur_block->held = ai_steer_axis();
            else
                g_ai_cur_block->held = ai_steer();
            g_ai_cur_block->mode_timer = (s16)(g_ai_cur_block->mode_timer - 1);
            if (g_ai_cur_block->mode_timer < 0)
                ai_set_mode(ai_mode::Think);
        } else {
            ai_set_mode(ai_mode::Think);
        }
        break;
    }
}

// N64 0x800E25D4: AI mode 23: the CPU off the floor and the opponent on the floor: presses A and steers at
// the opponent (a dive to the floor); otherwise mode 0.
// Revenge: ai_mode_23_dive_to_floor (0x800B0830). No steps and no state test. Every frame:
// - The CPU on the floor (flags_lo 0x10) or the opponent not on the floor gives mode 0.
// - Else A is pressed and the d-pad comes from ai_steer (Revenge: a dir8 table, a class-1 test, a wait on its
//   state 0x64 and a second step).
void ai_mode_23_dive_to_floor() {
    // flags_hi & 0 / flags_lo & 0x10: the 64-bit flag pairs tested as two words; 0x10 = on the floor.
    if ((g_ai_self->flags_hi & 0u) != 0 || (g_ai_self->flags_lo & flags_lo::OnFloor) != 0 ||
        !((g_ai_opp->flags_hi & 0u) != 0 || (g_ai_opp->flags_lo & flags_lo::OnFloor) != 0)) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    g_ai_cur_block->pressed = btn::A;  // 0x8000
    g_ai_cur_block->held = ai_steer();
}

// N64 0x800E2674: AI mode 24: pushes the stick to 80 (the taunt input) for one frame, then mode 0.
// Revenge: ai_mode_24_taunt (0x800B09A4). No difference found; mode 0 is set through ai_set_mode.
void ai_mode_24_taunt() {
    g_ai_cur_block->stick[0] = 80;
    ai_set_mode(ai_mode::Think);
}

// N64 0x800E26AC: AI mode 25: while the CPU's class is 1, steers at the opponent (by axis on the floor)
// until within 200, then mode 0; any other class: mode 0.
// Revenge: ai_mode_25_walk_to_opponent (0x800B09E8).
// - Tests the CPU's class 1 (block +0x14) where Revenge tests the standing state; no ring-zone test and no
//   mode 21.
// - The d-pad comes from ai_steer / ai_steer_axis (on the floor, flags_lo 0x10), not a dir8 table.
// - The distance is 200.0 (Revenge 160); no second mode-0 test on the opponent's state.
void ai_mode_25_walk_to_opponent() {
    if (g_ai_cur_block->self_class == 1) {
        // flags_hi & 0 / flags_lo & 0x10: the 64-bit flag pair tested as two words; 0x10 = on the floor.
        if ((g_ai_self->flags_hi & 0u) != 0 || (g_ai_self->flags_lo & flags_lo::OnFloor) != 0)
            g_ai_cur_block->held = ai_steer_axis();
        else
            g_ai_cur_block->held = ai_steer();
        if ((f64)g_ai_cur_block->dist_p < 200.0)  // f64 0x40690000_00000000 (inline)
            ai_set_mode(ai_mode::Think);
    } else {
        ai_set_mode(ai_mode::Think);
    }
}

// N64 0x800E2790: AI mode 26: a run at the opponent: C-down held to start the run, then, running within 200
// of the opponent, the whole d-pad pressed to stop in reach; the d-pad stays pressed while the run lasts.
// Revenge: ai_mode_26_run (0x800B0B74). Same steps; the stop distance is 200 (Revenge 130); a running CPU
// further away waits without a mode change, as in Revenge; mode 0 through ai_set_mode.
// - Step 0: hold C-down; step 1.
// - Step 1: running (3): under 200 (dist_p), the whole d-pad pressed, step 2; rebound (4): step 2; else mode 0.
// - Step 2: running or rebound (3, 4): the whole d-pad pressed; else mode 0.
void ai_mode_26_run() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->held = btn::CDown;  // C-down: run
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {  // 3: run
            if ((f64)g_ai_cur_block->dist_p < 200.0) {  // f64 0x4069000000000000, built in registers
                g_ai_cur_block->pressed = btn::DPad;  // the whole d-pad: stop
                g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
            }
            return;
        }
        if (own_state == state::RunningRopeRebound) {  // 4: rebound
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
            return;
        }
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
        return;
    }
    if (step != 2)
        return;
    s16 own_state = g_ai_self->state;
    if (own_state == state::Running || own_state == state::RunningRopeRebound) {  // 3 run, 4 rebound
        g_ai_cur_block->pressed = btn::DPad;  // the whole d-pad
        return;
    }
    ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E2D4C: AI mode 28: waits out the counter wait (ai_evade_timer), then holds L (evade) and waits
// while the CPU is in state 0x53 (evade).
// Revenge: ai_mode_28_evade_grapple (0x800B0FD4). No difference found beyond the numbers (state 0x53) and
// mode 0 through ai_set_mode; the wait comes from ai_evade_timer (Revenge's ai_evade_timer).
// - Step 0: the wait (block +0x0E) from ai_evade_timer; step 1.
// - Step 1: count it down; at 0 or below, hold L and go to step 2.
// - Step 2: wait while in state 0x53; then mode 0.
void ai_mode_28_evade_grapple() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        s16 wait = ai_evade_timer();
        g_ai_cur_block->mode_timer = wait;
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        g_ai_cur_block->mode_timer = (s16)(g_ai_cur_block->mode_timer - 1);
        if (g_ai_cur_block->mode_timer <= 0) {
            g_ai_cur_block->held = btn::L;  // L: evade
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        }
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state != state::GrappleEvade)  // 0x53 evade
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E2E80: the counter wait for AI modes 28 / 29.
// - Opponent in state 0x3D (grapple attempt): the frames until its anim player byte +0x360
//   (anim_player[ap::HitStart]) less one, or 0 when a chance_check of skill x 0.8 fails.
// - Any other opponent state: 0.
// - Never below 0.
// (Revenge's ai_evade_timer (0x800B10B8): a missed pairing. Differences:
// - the roll is skill x 0.8 (f64, truncated) where Revenge rolls the plain skill, and it is made after the
//   frames are worked out;
// - anim_frame is read with lh (Revenge reads it u16).)
// Revenge: ai_evade_timer (0x800B10B8).
s16 ai_evade_timer() {
    s16 wait;  // sp+30
    if (g_ai_opp->state == state::GrappleAttempt) {  // 0x3D
        // anim_player[ap::HitStart] (+0x360, lbu): the start of the attack window; anim_frame read with lh
        wait = (s16)((s32)g_ai_opp->anim_player[ap::HitStart] - (s32)g_ai_opp->anim_frame - 1);
        // f64 0.8 at 0x800E9338; the product is truncated toward zero (cvt.w.d under round-to-zero)
        if (chance_check((s16)(s32)((f64)g_ai_cur_block->skill * 0.8)) == 0)
            wait = 0;
    } else {
        wait = 0;
    }
    if (wait < 0)
        wait = 0;
    return wait;
}

// N64 0x800E2F68: AI mode 29: waits out the counter wait (ai_evade_timer), then holds A (grapple first) and
// goes to mode 1 at its step 1.
// Revenge: ai_mode_29_wait_then_grapple (0x800B113C). Same steps; the wait is a call to ai_evade_timer
// (Revenge inlines the test); mode 1 is set through ai_set_mode, then the step is set to 1.
// - Step 0: the wait (block +0x0E) from ai_evade_timer; step 1.
// - Step 1: count it down; at 0 or below, hold A, mode 1, step 1.
void ai_mode_29_wait_then_grapple() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        s16 wait = ai_evade_timer();
        g_ai_cur_block->mode_timer = wait;
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    g_ai_cur_block->mode_timer = (s16)(g_ai_cur_block->mode_timer - 1);
    if (g_ai_cur_block->mode_timer <= 0) {
        g_ai_cur_block->held = btn::A;  // A: grapple
        ai_set_mode(ai_mode::EngageNearbyOpponent);  // mode 1 (engage)
        g_ai_cur_block->step = 1;  // entered at its step 1
    }
}

// N64 0x800E3310: AI mode 31: holds R (block); in step 1 keeps holding it and, on a skill roll (against an
// opponent of class 6 only once its anim_frame is past its anim player byte +0x361), goes to step 2, which
// waits while the CPU is in state 0x39 (block), then mode 0.
// Revenge: ai_mode_31_hold_block (0x800B1440). Different plan:
// - Revenge holds R while the CPU blocks and the opponent's state and animation last, then mode 0.
// - Here step 1 holds R until a skill roll passes (gated on the opponent's anim frame when its class is 6)
//   and step 2 waits out the block state; mode 0 through ai_set_mode.
// - Step 0: hold R; step 1.
// - Step 1: hold R; class 6: past anim player byte 9 and a skill roll: step 2; other class: a skill roll: step 2.
// - Step 2: wait while in state 0x39 (block); then mode 0.
void ai_mode_31_hold_block() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->held = btn::R;  // R: block
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        g_ai_cur_block->held = btn::R;  // R: block
        if (g_ai_cur_block->opp_class == 6) {
            // +0x361: AnimPlayer.hit_end (u8) against anim_frame (s16).
            if ((s32)g_ai_opp->anim_player[ap::HitEnd] < (s32)g_ai_opp->anim_frame && chance_check(g_ai_cur_block->skill))
                g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        } else {
            if (chance_check(g_ai_cur_block->skill))
                g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        }
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state != state::Blocking)  // 0x39 block
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E34A8: AI mode 32: a timed block: waits out ai_block_timer's frames, then holds R and waits while
// the CPU is in state 0x39 (block); with no wait it goes straight to mode 31.
// Revenge: ai_mode_32_block_dive (0x800B1530). Same steps; the block state is 0x39; mode changes through
// ai_set_mode, and the zero test re-reads the stored wait.
// - Step 0: the wait (block +0x0E) from ai_block_timer; 0: mode 31; else step 1.
// - Step 1: count it down; at 0 or below, hold R and go to step 2.
// - Step 2: wait while in state 0x39; then mode 0.
void ai_mode_32_timed_block() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->mode_timer = ai_block_timer();
        if (g_ai_cur_block->mode_timer == 0) {
            ai_set_mode(ai_mode::HoldBlock);  // mode 31 (block)
            return;
        }
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        g_ai_cur_block->mode_timer = (s16)(g_ai_cur_block->mode_timer - 1);
        if (g_ai_cur_block->mode_timer <= 0) {
            g_ai_cur_block->held = btn::R;  // R: block
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        }
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state != state::Blocking)  // 0x39 block
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E3608: the wait for AI mode 32: against an opponent of class 6, its anim player byte +0x360 minus
// its anim_frame (as s16), or 0 when a roll at 80% of the skill fails; 0 for any other class; never below 0.
// Revenge: ai_block_timer (0x800B1634).
// - Only class 6 counts (Revenge 6, 23, 17).
// - The roll is skill x 0.8 (truncated) instead of the skill; no "- 1".
// - The subtraction is made before the roll (Revenge rolls first).
s16 ai_block_timer() {
    s16 wait;  // sp+0x1E
    if (g_ai_cur_block->opp_class == 6) {
        // +0x360: AnimPlayer.hit_start (u8) minus anim_frame (s16), kept to 16 bits.
        wait = (s16)((s32)g_ai_opp->anim_player[ap::HitStart] - (s32)g_ai_opp->anim_frame);
        // f64 0.8 at 0x800E9340; cvt.w.d with the rounding mode set to toward zero.
        if (!chance_check((s16)(s32)((f64)g_ai_cur_block->skill * 0.8)))
            wait = 0;
    } else {
        wait = 0;
    }
    if (wait < 0)
        wait = 0;
    return wait;
}

// N64 0x800E36EC: AI mode 33: walk to a downed opponent: the d-pad toward it (ai_steer, or ai_steer_axis when
// the CPU is on the floor) held until within reach (the opponent's body_radius_toward + 85 when its class is 8,
// else 125), the opponent's state changes, or the CPU's class is not 1.
// Revenge: ai_mode_33_approach_downed (0x800B16D0).
// - Step 0 has no switch to mode 21 for a CPU in another zone: flags_lo 0x10 picks ai_steer_axis over
//   ai_steer (Revenge: the dir8 table).
// - The last test is the CPU's class (not 1) instead of its state (standing); mode 0 through ai_set_mode.
// - Step 0: the d-pad (block +0x0A); step 1.
// - Step 1: hold it; under the reach (dist), mode 0; then, independently, mode 0 when the opponent's state
//   changed since the mode started, and mode 0 when the CPU's class is not 1.
void ai_mode_33_approach_downed() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        // The original loads flags_hi but tests it against a 0 mask (never set); flags_lo 0x10: on the floor.
        if ((g_ai_self->flags_hi & 0) != 0 || (g_ai_self->flags_lo & flags_lo::OnFloor) != 0)
            g_ai_cur_block->mode_buttons = ai_steer_axis();  // the d-pad from the x and z differences
        else
            g_ai_cur_block->mode_buttons = ai_steer();  // the d-pad toward the opponent (dir8)
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    g_ai_cur_block->held = g_ai_cur_block->mode_buttons;
    f32 reach;  // sp+0x24
    if (g_ai_cur_block->opp_class == 8) {
        Wrestler *o = g_ai_opp;
        f32 body_dist = body_radius_toward(&o->pos, &g_ai_self->point_120, o->facing);
        reach = (f32)((f64)body_dist + 85.0);  // f64 at 0x800E9348
    } else {
        reach = 125.0f;
    }
    if (g_ai_cur_block->dist < reach)
        ai_set_mode(ai_mode::Think);  // mode 0 (think); the tests below still run
    if (g_ai_cur_block->opp_state_at_mode != g_ai_opp->state)
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
    if (g_ai_cur_block->self_class != 1)  // not standing
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E38C0: AI mode 34: a taunt: the far-stick value (block s8 +0x0C) to 80, then waits while the CPU is
// in state 0x16 (taunt) and the opponent's state is unchanged.
// Revenge: ai_mode_34_taunt_hold (0x800B18E0). Same steps; the taunt state is 0x16; mode 0 through ai_set_mode.
// - Step 0: stick to 80; step 1.
// - Step 1: mode 0 when the opponent's state changed since the mode started, and (independently) when the
//   CPU is not in state 0x16.
void ai_mode_34_taunt_hold() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->stick[0] = 80;
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_cur_block->opp_state_at_mode != g_ai_opp->state)
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
    if (g_ai_self->state != state::Taunt)  // 0x16 taunt
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E3C64: AI mode 36: step 0 holds C-up (0x08); step 1 goes to mode 0 once the CPU leaves state 0x2B
// (flip a downed opponent over).
// Revenge: ai_mode_36_c_left (0x800B1BB8). C-up instead of C-left; the state is 0x2B; mode 0 through
// ai_set_mode.
void ai_mode_36_flip_over() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->held = btn::CUp;  // C-up
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state != state::FlipDownedOpponentAttacker)  // 0x2B (state_2B_flip_downed_opponent_attacker)
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E45B4: AI mode 39: wander: a random d-pad direction held for 10-17 frames, then a new one, while the
// CPU's class is 1 and the opponent's state is unchanged.
// Revenge: ai_mode_39_wait_long (0x800B2354). Different:
// - Revenge waits 150 frames without input; here a random d-pad (dir8 table 0x800E7090) is held and, when
//   the 8-15 frame wait runs out, step 0 picks a new one (the mode does not end).
// - The class / opponent-state test runs only while the wait lasts; mode 0 through ai_set_mode.
// - Step 0: a random d-pad into block +0x0A and held; the wait (+0x0E) (rand & 7) + 8; step 1.
// - Step 1: hold the d-pad; count down; below 0: back to step 0; else mode 0 when the class is not 1 or the
//   opponent's state changed.
void ai_mode_39_wander() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        s16 roll = rand_pool_next();
        g_ai_cur_block->mode_buttons = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(roll & 7));  // u16 d-pad per dir8
        g_ai_cur_block->held = g_ai_cur_block->mode_buttons;
        g_ai_cur_block->mode_timer = (s16)((rand_pool_next() & 0x7) + 8);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    g_ai_cur_block->held = g_ai_cur_block->mode_buttons;
    g_ai_cur_block->mode_timer = (s16)(g_ai_cur_block->mode_timer - 1);
    if (g_ai_cur_block->mode_timer < 0) {
        g_ai_cur_block->step = 0;  // a new direction next frame
        return;
    }
    if (g_ai_cur_block->self_class != 1 || g_ai_cur_block->opp_state_at_mode != g_ai_opp->state)
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E4758: AI mode 40: runs away from an opponent on the turnbuckle, until clear of its corner.
// Revenge: ai_mode_40_dodge_dive (0x800B242C). Step 1 has no "not running: go to step 2" test (it only needs
// block +0x00 = 4); the d-pad table is 0x800E7090; the mode change is a call to ai_set_mode.
// - Step 0: hold C-down (0x04) and the d-pad pointing from the opponent to the CPU (dir8 table 0x800E7090).
// - Step 1: only when the block's +0x00 is 4. When the corner distance (+0x40 indexed by the opponent's dir) is
//   over 380, or the opponent's situation class is not 17, press the whole d-pad (0x0F00) and go to step 2.
// - Step 2: running (state 3), press the whole d-pad; in state 4 (run rebound), wait; otherwise mode 0.
void ai_mode_40_dodge_dive() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        s16 dir = dir8_to(&g_ai_opp->point_120, &g_ai_self->point_120);
        // 0x800E7090: u16 d-pad bits per dir8 (Revenge's A_DIR8_BUTTONS); | 0x04 (C-down).
        g_ai_cur_block->held = (u16)(mem_u16(A_DIR8_BUTTONS + (u32)((s32)dir * 2)) | btn::CDown);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        AiBlock *block = g_ai_cur_block;
        if (block->a00 != 4)
            return;
        s16 dir = g_ai_opp->dir;
        // the original does not check
        if ((u32)dir >= 4) WT_UNDECOMPILED("ai_mode_40_dodge_dive: opponent dir indexes past the block's four f32 at +0x40");
        if (!(380.0 < (f64)block->corners[(s32)dir])) {  // +0x40
            if (block->opp_class == 17)
                return;
        }
        g_ai_cur_block->pressed = btn::DPad;  // 0x0F00: the whole d-pad
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 2)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state == state::Running) {  // 3
        g_ai_cur_block->pressed = btn::DPad;  // 0x0F00: the whole d-pad
        return;
    }
    if (self_state == state::RunningRopeRebound)  // 4
        return;
    ai_set_mode(ai_mode::Think);  // mode 0
}

// N64 0x800E4938: AI mode 41: against an opponent at a turnbuckle (block +0x00 = 4), hold the d-pad toward its
// corner while standing; with the opponent on the turnbuckle (state 9) at step 3, 4 or 7 and that corner within
// 160, go to mode 1 (grapple it off); otherwise back to mode 0.
// Revenge: ai_mode_41_move_to_corner (0x800B25B4). Opponent's turnbuckle state is 9 here (0x0A there); the
// d-pad table is 0x800E7080; the mode changes are calls to ai_set_mode. No other difference found.
// - Step 0: with block +0x00 = 4, block +0x0A = the d-pad for the opponent's dir; hold block +0x0A; step 1.
// - Step 1: hold block +0x0A. Not standing (state 1): mode 0. Block +0x00 not 4: nothing more. Opponent in
//   state 9, step 3 / 4 / 7: corner distance under 160 -> mode 1, else wait. Opponent anywhere else: mode 0.
void ai_mode_41_move_to_corner() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        if (g_ai_cur_block->a00 == 4) {
            // 0x800E7080: u16 d-pad per side (4 entries), indexed by the opponent's dir (Revenge's A_CORNER_DPAD).
            g_ai_cur_block->mode_buttons = mem_u16(A_CORNER_DPAD + (u32)((s32)g_ai_opp->dir * 2));
        }
        AiBlock *block = g_ai_cur_block;
        block->held = block->mode_buttons;
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    AiBlock *block = g_ai_cur_block;
    block->held = block->mode_buttons;
    if (g_ai_self->state != state::Standing) {  // 1
        ai_set_mode(ai_mode::Think);  // mode 0
        return;
    }
    if (g_ai_cur_block->a00 != 4)
        return;
    Wrestler *o = g_ai_opp;
    if (o->state == state::TurnbucklePerch  // 9
        && (o->state_step == 3 || o->state_step == 4 || o->state_step == 7)) {
        s16 dir = g_ai_opp->dir;
        // the original does not check
        if ((u32)dir >= 4) WT_UNDECOMPILED("ai_mode_41_move_to_corner: opponent dir indexes past the block's four f32 at +0x40");
        if ((f64)g_ai_cur_block->corners[(s32)dir] < 160.0)  // +0x40
            ai_set_mode(ai_mode::EngageNearbyOpponent);  // mode 1
        return;
    }
    ai_set_mode(ai_mode::Think);  // mode 0
}

// N64 0x800E4B3C: AI mode 42: against an opponent at a turnbuckle (block +0x00 = 4), hold the d-pad toward its
// corner with C-down for one frame (a run), then press the whole d-pad (0x0F00, stop) on every running frame, at any
// distance: step 1 always runs on into step 2, so its within-160 test only moves the step on.
// Revenge: ai_mode_42_move_to_corner_run (0x800B2740). Opponent's turnbuckle state is 9 here (0x0A there); the
// d-pad table is 0x800E7080; the mode changes are calls to ai_set_mode. No other difference found.
// - Step 0: with block +0x00 = 4, hold the d-pad for the opponent's dir (u16 table 0x800E7080) | 0x04; step 1.
// - Step 1: running (state 3) with block +0x00 = 4: opponent in state 9 at step 3 / 4 / 7: press 0x0F00 and go
//   to step 2 only when its corner is within 160; opponent anywhere else: press 0x0F00 and go to step 2. State 4:
//   nothing. Any other state: mode 0. Then the step 2 code runs as well.
// - Step 2: running: press 0x0F00; state 4: nothing; else mode 0.
void ai_mode_42_move_to_corner_run() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        if (g_ai_cur_block->a00 == 4) {
            // 0x800E7080: u16 d-pad per side (4 entries), indexed by the opponent's dir; | 0x04 (C-down).
            g_ai_cur_block->held = (u16)(mem_u16(A_CORNER_DPAD + (u32)((s32)g_ai_opp->dir * 2)) | btn::CDown);
        }
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {  // 3
            if (g_ai_cur_block->a00 == 4) {
                Wrestler *o = g_ai_opp;
                if (o->state == state::TurnbucklePerch  // 9
                    && (o->state_step == 3 || o->state_step == 4 || o->state_step == 7)) {
                    s16 dir = g_ai_opp->dir;
                    // the original does not check
                    if ((u32)dir >= 4) WT_UNDECOMPILED("ai_mode_42_move_to_corner_run: opponent dir indexes past the block's four f32 at +0x40");
                    if ((f64)g_ai_cur_block->corners[(s32)dir] < 160.0) {  // +0x40
                        g_ai_cur_block->pressed = btn::DPad;  // 0x0F00
                        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                    }
                } else {
                    g_ai_cur_block->pressed = btn::DPad;  // 0x0F00
                    g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                }
            }
        } else if (self_state != state::RunningRopeRebound) {  // neither 3 nor 4
            ai_set_mode(ai_mode::Think);  // mode 0; the step 2 code below runs as well
        }
    } else if (step != 2) {
        return;
    }
    // Step 2, and the end of step 1.
    s16 self_state = g_ai_self->state;
    if (self_state == state::Running) {  // 3
        g_ai_cur_block->pressed = btn::DPad;  // 0x0F00
        return;
    }
    if (self_state == state::RunningRopeRebound)  // 4
        return;
    ai_set_mode(ai_mode::Think);  // mode 0
}

// N64 0x800E5154: AI mode 45 (tag): walk toward the partner and tag in.
// Revenge: ai_mode_45_tag (0x800B2BDC). The partner's apron bit is flags_lo 0x08; the partner's tag-waiting state
// is 0x73 (0x81 there); the d-pad table is 0x800E7090; the mode changes are calls to ai_set_mode.
// - Hold the d-pad toward the partner (slot ^ 1; dir8 table 0x800E7090).
// - Partner's flags_lo 0x08 (on the apron) clear: mode 0.
// - Partner in state 1 or 0x73: within 80, press 0x08 (C-up: the tag); then stay while the CPU stands (state 1),
//   otherwise mode 0. Partner in any other state: mode 0.
void ai_mode_45_tag() {
    s8 partner = (s8)(g_ai_self->slot ^ 1);
    if ((u32)partner >= 4) WT_UNDECOMPILED("ai_mode_45_tag: partner slot out of range");  // the original does not check
    s16 dir = dir8_to(&g_ai_self->point_120, &g_wrestlers[partner].point_120);
    // 0x800E7090: u16 d-pad bits per dir8 (Revenge's A_DIR8_BUTTONS).
    g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + (u32)((s32)dir * 2));
    // 64-bit flag test of the partner: the flags_hi half is masked with 0 (never set); flags_lo 0x08 is the
    // apron bit (Revenge's flags_lo::OnApron).
    if ((g_wrestlers[partner].flags_hi & 0) == 0 && (g_wrestlers[partner].flags_lo & flags_lo::OnApron) == 0) {
        ai_set_mode(ai_mode::Think);  // mode 0
        return;
    }
    s16 partner_state = g_wrestlers[partner].state;
    if (partner_state != state::Standing && partner_state != state::ApronPartnerWaiting) {  // 1, 0x73
        ai_set_mode(ai_mode::Think);  // mode 0
        return;
    }
    f32 distance = vec_xz_dist_angle(&g_ai_self->point_120, &g_wrestlers[partner].point_120, nullptr);
    if ((f64)distance < 80.0)
        g_ai_cur_block->pressed = btn::CUp;  // 0x08 (C-up: the tag)
    if (g_ai_self->state != state::Standing)  // 1
        ai_set_mode(ai_mode::Think);  // mode 0
}

// N64 0x800E5330: AI mode 46: while the CPU whips (state 0x0A) it goes on to mode 8 (whip follow-up) at step 1;
// in state 0x0B it waits; any other state: mode 0.
void ai_mode_46_whip_wait() {
    s16 own_state = g_ai_self->state;
    if (own_state == state::IrishWhipAttacker) {  // 0x0A
        ai_set_mode(ai_mode::WhipFollowUp);  // 8
        g_ai_cur_block->step = 1;
        return;
    }
    if (own_state == state::IrishWhipRunner)  // 0x0B: wait
        return;
    ai_set_mode(ai_mode::Think);  // mode 0
}

// N64 0x800E53BC: AI mode 47: a run with A held, ending in a running move off the side (state 0x57) or, after
// the rope rebound, a running R / L+R move or a taunt.
// - Step 0: hold C-down (run); step 1.
// - Step 1: running (0x03): hold A; in state 0x57: step 2; rebound (0x04): step 3; else mode 0.
// - Step 2: state 0x57: wait; else mode 0.
// - Step 3: running (0x03): hold and press L + R (0x30); rebound (0x04) or taunt (0x16): wait; 0x06 or 0x27:
//   stick[0] = 80; else mode 0.
// Revenge: ai_mode_46_go_outside (0x800B2D9C).
void ai_mode_47_go_outside() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->held = btn::CDown;  // 4: run
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {  // 3
            g_ai_cur_block->held = btn::A;  // 0x8000
        } else if (own_state == state::RunningMoveOffTheSide) {  // 0x57 (87)
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        } else if (own_state == state::RunningRopeRebound) {  // 4
            g_ai_cur_block->step = 3;
        } else {
            ai_set_mode(ai_mode::Think);  // mode 0
        }
        return;
    }
    if (step == 2) {
        if (g_ai_self->state != state::RunningMoveOffTheSide)  // 0x57 (87)
            ai_set_mode(ai_mode::Think);  // mode 0
        return;
    }
    if (step != 3)
        return;
    // jump table 0x800E9360 on state - 3
    switch (g_ai_self->state) {
    case 3:  // running
        g_ai_cur_block->held = btn::L | btn::R;     // 48
        g_ai_cur_block->pressed = btn::L | btn::R;  // 48
        break;
    case 4:   // rope rebound
    case 22:  // 0x16 taunt
        break;
    case 6:   // 0x06 running R-button move
    case 39:  // 0x27 settle after an animation
        g_ai_cur_block->stick[0] = 80;  // sb +0x0C
        break;
    default:
        ai_set_mode(ai_mode::Think);  // mode 0
        break;
    }
}

// N64 0x800E55E8: the d-pad bits pointing from the CPU to its opponent: dir8_to between the two joint-1
// points, through the u16 table at 0x800E7090 (8 entries).
u16 ai_steer() {
    s16 dir = dir8_to(&g_ai_self->point_120, &g_ai_opp->point_120);  // sp+30
    return mem_u16(A_DIR8_BUTTONS + (u32)((s32)dir * 2));  // d-pad bits per eight-way direction
}

// N64 0x800E5644: on the floor: the d-pad bits toward the opponent by axis: left / right when the x difference
// (opponent - self, joint 1) is over 12 in size, down / up when the z difference is.
u16 ai_steer_axis() {
    u16 buttons = 0;  // sp+30
    f32 delta;        // sp+24
    delta = g_ai_opp->point_120.x - g_ai_self->point_120.x;
    if (12.0 < (f64)absf(delta)) {  // f64 0x4028000000000000, built in registers
        if (delta < 0.0f)
            buttons = (u16)(buttons | btn::DLeft);   // 0x200
        else
            buttons = (u16)(buttons | btn::DRight);  // 0x100
    }
    delta = g_ai_opp->point_120.z - g_ai_self->point_120.z;
    if (12.0 < (f64)absf(delta)) {
        if (delta < 0.0f)
            buttons = (u16)(buttons | btn::DDown);  // 0x400
        else
            buttons = (u16)(buttons | btn::DUp);    // 0x800
    }
    return buttons;
}

// N64 0x8009F828: the eight-way direction (0-7) from `from` to `to`: vec_xz_dist_angle's angle plus 4352 (0x1100),
// / 512 (truncating), & 7, as s16 (the angle is written back into the record first).
// (Revenge's dir8_to (0x800D3650): a missed pairing; the result is s16 here, s32 there.)
// Revenge: dir8_to (0x800D3650).
s16 dir8_to(Vec3 *from, Vec3 *to) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } toward;  // sp+24: vec_xz_dist_angle's out record
    vec_xz_dist_angle(from, to, &toward);
    toward.angle = toward.angle + 4352;
    return (s16)((toward.angle / 512) & 7);
}
}  // namespace wt
