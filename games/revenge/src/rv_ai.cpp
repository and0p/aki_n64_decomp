// rv_ai.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_ai.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800ADB44: the CPU's perceived values (ai_perceive), then its where-class flags.
// No Mercy: ai_update_perception (0x800FD188). Same idea, but:
// - the perceived values are s16 fields of the block (+0x16 / +0x18 / +0x1A own health / spirit / escape,
//   +0x24 / +0x26 / +0x28 the opponent's);
// - the opponent's escape is always perceived (no state switch, no TKO 60);
// - the distance is the perceived copy of +0x3C into +0x34; no height difference, no regions;
// - the where-class is one of nine bits 0x10000-0x1000000 in the AI flags word (cleared with 0xFE00FFFF
//   first);
// - no cage cases and no mode flags (trait, illegal man, over-the-top).
// Here:
// - Perceived: own health (0.1), opponent's health (0.3), own spirit (0.1), opponent's spirit (0.2), own
//   escape (0.3), opponent's escape (0.3), the distance (0.2).
// - Where-class by flags_lo 0x40 / 0x80 (ring / apron) of self, then of the opponent:
//   self in the ring: 0x10000 / 0x20000 / 0x40000; self on the apron: 0x80000 / 0x100000 / 0x200000;
//   elsewhere: 0x400000 / 0x800000 / 0x1000000.
void ai_update_perception() {
    AiBlock *block;
    block = g_ai_cur_block;
    block->self_health_p = (s16)(s32)ai_perceive((f32)g_ai_self->health, 0.1f);  // own health
    block = g_ai_cur_block;
    block->opp_health_p = (s16)(s32)ai_perceive((f32)g_ai_opp->health, 0.3f);  // opponent's health
    block = g_ai_cur_block;
    block->self_spirit_p = (s16)(s32)ai_perceive((f32)g_ai_self->spirit, 0.1f);  // own spirit
    block = g_ai_cur_block;
    block->opp_spirit_p = (s16)(s32)ai_perceive((f32)g_ai_opp->spirit, 0.2f);  // opponent's spirit
    block = g_ai_cur_block;
    block->self_escape_p = (s16)(s32)ai_perceive((f32)g_ai_self->escape, 0.3f);  // own escape counter
    block = g_ai_cur_block;
    block->opp_escape_p = (s16)(s32)ai_perceive((f32)g_ai_opp->escape, 0.3f);  // opponent's escape counter
    block = g_ai_cur_block;
    f32 distance = ai_perceive(block->dist, 0.2f);  // +0x3C: the true distance
    block = g_ai_cur_block;
    block->dist_p = distance;
    block->flags &= ~(u32)ai_flags::WhereClass;
    // The original tests each 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    u32 self_lo = g_ai_self->flags_lo;
    u32 where;
    if (self_lo & flags_lo::InRing) {  // self in the ring
        u32 opp_lo = g_ai_opp->flags_lo;
        if (opp_lo & flags_lo::InRing)
            where = ai_flags::RingVsRing;  // opponent in the ring
        else if (opp_lo & flags_lo::OnApron)
            where = ai_flags::RingVsApron;  // on the apron
        else
            where = ai_flags::RingVsFloor;
    } else if (self_lo & flags_lo::OnApron) {  // self on the apron
        u32 opp_lo = g_ai_opp->flags_lo;
        if (opp_lo & flags_lo::InRing)
            where = ai_flags::ApronVsRing;
        else if (opp_lo & flags_lo::OnApron)
            where = ai_flags::ApronVsApron;
        else
            where = ai_flags::ApronVsFloor;
    } else {  // self elsewhere (the floor)
        u32 opp_lo = g_ai_opp->flags_lo;
        if (opp_lo & flags_lo::InRing)
            where = ai_flags::FloorVsRing;
        else if (opp_lo & flags_lo::OnApron)
            where = ai_flags::FloorVsApron;
        else
            where = ai_flags::FloorVsFloor;
    }
    block = g_ai_cur_block;
    block->flags |= where;
}

// N64 0x800ADE4C: the CPU's noisy reading of a value: the error e = value x (1 - skill / 1000), at most
// value x cap; the result value + e x 0.001 x r - e x 0.5 for a random r (rand_pool_next, as s16), not
// below 0. Doubles where the original converts.
// No Mercy: ai_perceive (0x800FD6DC). No difference found (the skill is the block's s16 +0x12; the roll is
// sign-extended from 16 bits).
f32 ai_perceive(f32 value, f32 cap) {
    f32 error = value * (f32)(1.0 - (f64)g_ai_cur_block->skill * 0.001);
    f32 max_error = value * cap;
    if (max_error < error)
        error = max_error;
    s16 roll = rand_pool_next();
    f64 error_double = (f64)error;
    f32 result = (f32)((f64)value + error_double * 0.001 * (f64)roll - error_double * 0.5);
    if ((f64)result < 0.0)
        result = 0.0f;
    return result;
}

// N64 0x800ADF40: not an AI mode: a weighted pick. Walks a table of (s16 threshold, s16 value) pairs
// ended by threshold -1 and returns the value of the first entry whose threshold is not below a random-pool
// roll; 0 when the table ends (or is empty). `table` is the table's N64 address.
// No Mercy: ai_mode_7_hold_r (0x800FEA94). Not the same function: nothing in common (the symbol file's earlier name,
// ai_weighted_pick, is what the code does).
s16 ai_weighted_pick(u32 table) {
    s16 roll = rand_pool_next();
    u32 entry = table;
    if (mem_s16(entry) == -1)
        return 0;
    do {
        if (!(mem_s16(entry) < roll))
            return mem_s16(entry + 2);
        entry += 4;
    } while (mem_s16(entry) != -1);
    return 0;
}

// N64 0x800AEEC8: AI mode 9, meeting a runner face to face: A (or, SPECIAL with header trait +0x38
// 0x1000, the stick) when it is near, then held through the grapple attempt (state 0x44).
// No Mercy: ai_mode_16_meet_runner (0x80100174).
// - Five steps, not four: step 0 (facing it) goes to step 1 (the 200 window, 15 frames) by
//   chance_check(500), else to step 2 (150, 3 frames), and always to step 2 for a SPECIAL wrestler with
//   header trait +0x38 0x1000 (in place of No Mercy's mode-number tests); both then go to step 3.
// - The give-up test is the opponent class (+0x22) not 5, checked only while not yet facing it / not yet near.
// - Steps 3 / 4 test the CPU's own state (1 stand: keep, 0x44 grapple attempt: on) instead of its situation
//   class.
// - The timer is the block's u16 +0x0E.
// Here:
// - Step 0: the two facings 1793 or more apart (within 255 of head-on): on to step 1 or 2 (above).
// - Steps 1 / 2: perceived distance under 200 / 150: timer 15 / 3, step 3.
// - Steps 0-2 otherwise: opponent class not 5: mode 0.
// - Step 3: while the timer runs, A, or the stick byte +0x0C 80 for the SPECIAL trait wrestler; standing
//   waits, state 0x44 goes to step 4, anything else mode 0.
// - Step 4: in state 0x44, A while the timer runs; else mode 0.
void ai_mode_9_meet_runner() {
    AiBlock *block = g_ai_cur_block;
    switch (block->step) {
    case 0:
        if (abs_i(angle_diff(g_ai_self->facing, g_ai_opp->facing)) < 1793)
            break;  // not facing each other yet
        if ((g_ai_self->flags_lo & flags_lo::FinisherMode) && (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits_hi)) & 0x1000)) {
            g_ai_cur_block->step = 2;
            return;
        }
        if (chance_check(500)) {
            g_ai_cur_block->step = 1;
            return;
        }
        g_ai_cur_block->step = 2;
        return;
    case 1:
        if ((f64)block->dist_p < 200.0) {
            block->mode_timer = 15;
            block->step = 3;
            return;
        }
        break;
    case 2:
        if ((f64)block->dist_p < 150.0) {
            block->mode_timer = 3;
            block->step = 3;
            return;
        }
        break;
    case 3: {
        block->mode_timer = (u16)(block->mode_timer - 1);
        if ((s16)block->mode_timer > 0) {
            Wrestler *self = g_ai_self;
            if ((self->flags_lo & flags_lo::FinisherMode) && (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits_hi)) & 0x1000))
                block->stick[0] = 80;
            else
                g_ai_cur_block->held = btn::A;  // A
        }
        s16 own_state = g_ai_self->state;
        if (own_state == state::Standing)  // stand: wait
            return;
        if (own_state == state::GrappleAttempt) {  // 0x44 grapple_attempt
            g_ai_cur_block->step++;
            return;
        }
        block = g_ai_cur_block;  // mode 0 (think)
        block->mode = ai_mode::Think;
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    case 4:
        if (g_ai_self->state != state::GrappleAttempt) {  // 0x44 grapple_attempt
            block = g_ai_cur_block;  // mode 0 (think)
            block->mode = ai_mode::Think;
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
            return;
        }
        block = g_ai_cur_block;
        block->mode_timer = (u16)(block->mode_timer - 1);
        if ((s16)block->mode_timer > 0)
            block->held = btn::A;  // A
        return;
    default:
        return;
    }
    // Steps 0-2 not done: the opponent no longer in class 5 gives up.
    block = g_ai_cur_block;
    if (block->opp_class == 5)
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B1E04: AI mode 38, getting up (state 0x43): R (0x10) through the crouch, then a reaction to
// what the opponent does.
// No Mercy: ai_mode_54_get_up (0x80105354). Same shape, but:
// - no tag / elimination help check (far away: just step 1);
// - the same-place test is the where-class bits 0x01110000;
// - before the skill roll, the opponent's state unchanged since the mode started gives a separate
//   chance_check(150) branch, and otherwise a chance_check(800) gate;
// - the skill-roll reactions go by opponent class 6 (L, step 1), 1 (B / A by chance_check(500)), 10 (B),
//   18 (A), else only re-noting the opponent's state (no move-217 strike chance, no in-hold test);
// - failing the roll the 0-449 A/B pick is reversed (A on the chance);
// - the end test is the CPU's own state 0x43 instead of situation 24;
// - step 1 tests the CPU's state (0x2B / 1) and goes to mode 29 / 28 against class 10;
// - a new step 2 waits in state 0x21.
// Here:
// - Step 0, get-up step 2 (the crouch): far (160+) or not in the same place (0x01110000 clear): step 1. Else R,
//   and facing within 170 of the angle to the opponent (+0x44):
//   - opponent's state unchanged: chance_check(150), then a roll: 0-449 L and step 1, 450-899 B / A then
//     mode 0, 900+ step 1;
//   - else chance_check(800), then the skill roll: by the opponent's class (above); failing it a roll:
//     0-449 A / B then mode 0, 450-899 L and step 1, 900+ nothing held and step 1.
// - Step 0, later get-up steps: step 1; earlier ones: a skill roll within 160 holds R.
// - Step 0 end: not in state 0x43: mode 0.
// - Step 1: in 0x43 wait; standing (1) or settling (0x2B): a skill roll, then class 6 R, class 10 mode 29 /
//   28; anything else mode 0.
// - Step 2: not in state 0x21: mode 0.
void ai_mode_38_get_up() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::GetUp)  // 0x43 get_up: wait
            return;
        // 0x2B settle / stand
        if ((own_state == state::SettleAfterAnimation || own_state == state::Standing) &&
            chance_check(g_ai_cur_block->skill)) {
            block = g_ai_cur_block;
            s16 opp_class = block->opp_class;
            if (opp_class == 6) {
                block->held = btn::R;  // R
                return;
            }
            if (opp_class == 10) {
                if (chance_check(500)) {
                    block = g_ai_cur_block;
                    block->mode = ai_mode::WaitThenGrapple;  // counter_grapple
                } else {
                    block = g_ai_cur_block;
                    block->mode = ai_mode::GrappleEvade;  // counter_evade
                }
                block->step = 0;
                block->flags &= ~(u32)ai_flags::ModeBits;
                block->opp_state_at_mode = g_ai_opp->state;
                return;
            }
        }
        block = g_ai_cur_block;  // mode 0 (think)
        block->mode = ai_mode::Think;
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (step == 2) {
        if (g_ai_self->state == state::GetUpAttack)  // 0x21 getup_attack
            return;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (step != 0)
        return;

    Wrestler *self = g_ai_self;
    s16 getup_step = self->state_step;
    if (getup_step == 2) {
        if (!((f64)block->dist_p < 160.0) || !(block->flags & ai_flags::SamePlace)) {
            g_ai_cur_block->step++;
        } else {
            block->held = btn::R;  // R
            if (abs_i(angle_diff(self->facing, block->angle)) < 170) {  // +0x44: the angle to the opponent
                block = g_ai_cur_block;
                if (block->opp_state_at_mode == g_ai_opp->state) {
                    // The opponent has not changed state since the mode started.
                    if (chance_check(150)) {
                        s16 roll = rand_pool_next();
                        if (roll < 450) {
                            block = g_ai_cur_block;
                            block->held |= btn::L;  // L
                            block->step++;
                        } else if (roll < 900) {
                            if (chance_check(500))
                                g_ai_cur_block->held |= btn::B;  // B
                            else
                                g_ai_cur_block->held |= btn::A;  // A
                            block = g_ai_cur_block;  // mode 0 (think)
                            block->mode = ai_mode::Think;
                            block->step = 0;
                            block->opp_state_at_mode = g_ai_opp->state;
                            block->flags &= ~(u32)ai_flags::ModeBits;
                        } else {
                            g_ai_cur_block->step++;
                        }
                    }
                } else if (chance_check(800)) {
                    if (chance_check(g_ai_cur_block->skill)) {
                        block = g_ai_cur_block;
                        u16 button;
                        switch (block->opp_class) {
                        case 6:
                            block->held |= btn::L;  // L
                            block->step++;
                            break;
                        case 1:
                            button = chance_check(500) ? btn::B : btn::A;  // B : A
                            block = g_ai_cur_block;
                            block->held |= button;
                            block->mode = ai_mode::Think;  // mode 0 (think)
                            block->step = 0;
                            block->flags &= ~(u32)ai_flags::ModeBits;
                            block->opp_state_at_mode = g_ai_opp->state;
                            break;
                        case 10:
                            block->mode = ai_mode::Think;  // mode 0 (think)
                            block->step = 0;
                            block->held |= btn::B;  // B
                            block->flags &= ~(u32)ai_flags::ModeBits;
                            block->opp_state_at_mode = g_ai_opp->state;
                            break;
                        case 18:
                            block->mode = ai_mode::Think;  // mode 0 (think)
                            block->step = 0;
                            block->held |= btn::A;  // A
                            block->flags &= ~(u32)ai_flags::ModeBits;
                            block->opp_state_at_mode = g_ai_opp->state;
                            break;
                        default:
                            g_ai_cur_block->opp_state_at_mode = g_ai_opp->state;
                            break;
                        }
                    } else {
                        s16 roll = rand_pool_next();
                        if (roll < 450) {
                            u16 button = chance_check(500) ? btn::A : btn::B;  // A : B
                            block = g_ai_cur_block;
                            block->held |= button;
                            block->mode = ai_mode::Think;  // mode 0 (think)
                            block->step = 0;
                            block->flags &= ~(u32)ai_flags::ModeBits;
                            block->opp_state_at_mode = g_ai_opp->state;
                        } else if (roll < 900) {
                            block = g_ai_cur_block;
                            block->held |= btn::L;  // L
                            block->step++;
                        } else {
                            block = g_ai_cur_block;
                            block->held = 0;
                            block->step++;
                        }
                    }
                }
            }
        }
    } else if (getup_step >= 2) {
        block->step = (s16)(step + 1);
    } else if (chance_check(block->skill)) {
        block = g_ai_cur_block;
        if ((f64)block->dist_p < 160.0)
            block->held = btn::R;  // R
    }
    if (g_ai_self->state == state::GetUp)  // 0x43 get_up
        return;
    block = g_ai_cur_block;  // mode 0 (think)
    block->mode = ai_mode::Think;
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B2A78: AI mode 44, walking a while by ring zone and slot: the d-pad along the zone (left / right
// in zones 0 / 2, down / up in 1 / 3, by slot bit 2) for 9-26 frames, while in class 1.
// No Mercy: ai_mode_60_walk_zone (0x80105BDC). Same, but the time is roll % 18 + 8 (not + 25), kept in the
// block's u16 +0x0E, the d-pad in u16 +0x0A; a zone outside 0-3 stores an unset register (No Mercy: 0).
void ai_mode_44_walk_zone() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        s16 zone = block->self_zone;
        u16 dpad;
        if (zone == ring_side::Far || zone == ring_side::Near)
            dpad = (g_ai_self->slot & 2) ? btn::DRight : btn::DLeft;  // D-right : D-left
        else if (zone == ring_side::Right || zone == ring_side::Left)
            dpad = (g_ai_self->slot & 2) ? btn::DUp : btn::DDown;  // D-up : D-down
        else
            // ? the original stores a2 as it came in from ai_update's call (never set here).
            RV_UNDECOMPILED("ai_mode_44_walk_zone: own zone outside 0-3 stores an unset register");
        g_ai_cur_block->mode_buttons = dpad;
        s16 roll = rand_pool_next();
        block = g_ai_cur_block;
        block->step++;
        block->mode_timer = (u16)(roll % 18 + 8);
        return;
    }
    if (step != 1)
        return;
    block->mode_timer = (u16)(block->mode_timer - 1);
    block->held = block->mode_buttons;
    if ((s16)block->mode_timer >= 0 && block->self_class == 1)
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B31F0: AI mode 48, from the ring or the apron toward an opponent: a chance from the opponent's
// perceived escape counter, then (in the ring) the d-pad toward its side with C-up + C-down until the
// climb, or (on the apron) lining up with it along the side, then A and the side's d-pad (the dive in),
// ending in state 0x69, or after a rebound run with the whole d-pad.
// No Mercy: ai_mode_67_vs_carried (0x80106D44). Same idea, but:
// - step 0 is a chance_check of 10 x the opponent's perceived escape (No Mercy: no roll in the ring, never
//   under the over-the-top rule, and a tag test on the apron);
// - step 1 follows the CPU's state (0x2B / 0x60 / 0x86 wait; run / 0x89 / 0x8A hold the d-pad; rebound
//   step 5; standing on the apron step 2), not its situation class;
// - lines up within 15 on the side's axis (No Mercy: within 341 of straight across), then goes by opponent
//   class (6, 8-12) or a chance;
// - step 4 waits in state 0x69; step 5 (the d-pad while running) is Revenge's own.
// Here:
// - Step 0: in the ring or on the apron, chance_check(10 x perceived escape): on the apron step 2; in the
//   ring the d-pad toward the opponent's side | 0x0C, step 1.
// - Step 1: by state (above); else mode 0.
// - Step 2: on the apron, opponent in the ring: zones 0 / 2 D-left / D-right by the x offset, 1 / 3 D-down /
//   D-up by the z offset; within 15: classes 6 and 8-12 step 3; an opponent with flags_hi 0x10 releases the
//   d-pad; else chance_check(500) step 3 or mode 0.
// - Step 3: A pressed, the side's d-pad held, step 4.
// - Step 4: state 0x69 waits; else mode 0.
// - Step 5: running presses the whole d-pad; rebound (4) waits; else mode 0.
void ai_mode_48_walk_to_edge_and_dive() {
    AiBlock *block = g_ai_cur_block;
    switch (block->step) {
    case 0:
        if (!(g_ai_self->flags_lo & (flags_lo::InRing | flags_lo::OnApron)))  // not in the ring or on the apron
            break;
        if (!chance_check((s16)(g_ai_cur_block->opp_escape_p * 10)))  // perceived opponent escape x 10
            break;
        if (g_ai_self->flags_lo & flags_lo::OnApron) {  // on the apron
            g_ai_cur_block->step = 2;
            return;
        }
        block = g_ai_cur_block;
        {
            // 0x800E3CD0: u16 d-pad per ring zone (toward that side).
            u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)block->opp_zone);
            block->step++;
            dpad |= (btn::CUp | btn::CDown);  // C-up + C-down
            block->mode_buttons = dpad;
            block->held = dpad;
        }
        return;
    case 1: {
        Wrestler *self = g_ai_self;
        s16 own_state = self->state;
        if (own_state == state::SettleAfterAnimation)  // 0x2B settle
            return;
        if (own_state < state::SettleAfterAnimation + 1) {
            if (own_state == state::Running) {  // run
                g_ai_cur_block->held = g_ai_cur_block->mode_buttons;
                return;
            }
            if (own_state == state::RunningRopeRebound) {  // run_rebound
                g_ai_cur_block->step = 5;
                return;
            }
            if (own_state == state::Standing) {  // stand
                if (self->flags_lo & flags_lo::OnApron) {  // on the apron
                    g_ai_cur_block->step++;
                    return;
                }
            }
            break;
        }
        if (own_state == state::RunOffOrOntoEdge)  // 0x86 climb
            return;
        if (own_state < state::RunOffOrOntoEdge + 1) {
            if (own_state == state::DropDown)  // 0x60 getting out of the ring
                return;
            break;
        }
        // 0x89 leapfrog / 0x8A run_dodge
        if (own_state < state::RunningLeapOverDownedOpponent + 1 && !(own_state < state::LeapOverDownedOpponent)) {
            g_ai_cur_block->held = g_ai_cur_block->mode_buttons;
            return;
        }
        break;
    }
    case 2: {
        if (!(g_ai_self->flags_lo & flags_lo::OnApron))  // not on the apron
            break;
        if (!(g_ai_opp->flags_lo & flags_lo::InRing))  // opponent not in the ring
            break;
        s16 zone = g_ai_cur_block->self_zone;
        f32 offset;
        if (zone == ring_side::Far || zone == ring_side::Near) {
            offset = g_ai_opp->point_120.x - g_ai_self->point_120.x;
            if ((f64)offset < 0.0)
                g_ai_cur_block->held = btn::DLeft;  // D-left
            else
                g_ai_cur_block->held = btn::DRight;  // D-right
        } else if (zone == ring_side::Right || zone == ring_side::Left) {
            offset = g_ai_opp->point_120.z - g_ai_self->point_120.z;
            if ((f64)offset < 0.0)
                g_ai_cur_block->held = btn::DDown;  // D-down
            else
                g_ai_cur_block->held = btn::DUp;  // D-up
        } else {
            // ? absf is called with f12 as it came in (never set here).
            RV_UNDECOMPILED("ai_mode_48_walk_to_edge_and_dive: own zone outside 0-3 reads an unset f12");
        }
        if (!((f64)absf(offset) < 15.0))
            return;
        block = g_ai_cur_block;
        s16 opp_class = block->opp_class;
        if (opp_class == 6 || (opp_class >= 8 && opp_class < 13)) {
            block->step++;
            return;
        }
        if (g_ai_opp->flags_hi & flags_hi::Busy) {
            g_ai_cur_block->held = 0;
            return;
        }
        if (!chance_check(500))
            break;
        g_ai_cur_block->step++;
        return;
    }
    case 3: {
        block = g_ai_cur_block;
        // 0x800E3CD8: u16 d-pad per ring zone (the second half of the 0x800E3CD0 table, the way in).
        u16 dpad = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)block->self_zone);
        block->pressed = btn::A;  // A
        block->step++;
        block->held = dpad;
        return;
    }
    case 4:
        if (g_ai_self->state == state::ApronToRingMove)  // 0x69
            return;
        break;
    case 5: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {  // run
            g_ai_cur_block->pressed = btn::DPad;  // the whole d-pad
            return;
        }
        if (own_state == state::RunningRopeRebound)  // run_rebound
            return;
        break;
    }
    default:
        return;
    }
    block = g_ai_cur_block;  // mode 0 (think)
    block->mode = ai_mode::Think;
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B3F24: AI mode 56, against a downed opponent (state 0x2C): walk away from it (turned a quarter
// either way when that leads out past 150 from the ring's centre) until 20 further than +0x58, then run
// (C-down) and B when back inside that distance; the whole d-pad while still running.
// No Mercy: ai_mode_77_c_left_or_strike_at_downed_opponent (0x80107A64), its steps 4-7. Against that:
// - no first part (turning the opponent over with C-left, setting it up): only the run;
// - step 1 does not give up at a wall, and tests the opponent's state 0x2C, not its situation class;
// - step 3 goes on to a step 4 at a rebound (4) or state 0x56 (No Mercy: mode 119 at a rebound);
// - step 4 presses the d-pad while running.
// Here:
// - Step 0: the dir8 from the opponent to self; past 150 from the centre with the outward dir8 within 768
//   of it: 2 either way (chance_check(500)); its d-pad into +0x0A, step 1.
// - Step 1: standing: far enough step 2, else hold the d-pad; not standing mode 0. Opponent not in 0x2C:
//   mode 0.
// - Step 2: C-down, step 3.
// - Step 3: rebound / 0x56 step 4; running: B pressed and held inside +0x58; else mode 0.
// - Step 4: rebound / 0x56 wait; running: the whole d-pad pressed; else mode 0.
void ai_mode_56_run() {
    AiBlock *block = g_ai_cur_block;
    switch (block->step) {
    case 0: {
        Vec3 centre;  // the ring's centre: x and z 0 (y is not set by the original and not read)
        centre.x = 0.0f;
        centre.y = 0.0f;
        centre.z = 0.0f;
        s32 dir = dir8_to(&g_ai_opp->point_120, &g_ai_self->point_120);
        f32 from_centre = vec_xz_dist_angle(&centre, &g_ai_self->point_120, nullptr);
        if (150.0 < (f64)from_centre) {
            s32 out_dir = dir8_to(&centre, &g_ai_self->point_120);
            // 0x800E3D00: s32 angle per dir8.
            s32 out_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)out_dir);
            s32 dir_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)dir);
            if (abs_i(angle_diff(out_angle, dir_angle)) < 768)
                dir = (dir + (chance_check(500) ? 2 : -2)) & 7;
        }
        block = g_ai_cur_block;
        // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
        block->mode_buttons = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);
        block->step++;
        return;
    }
    case 1:
        if (g_ai_self->state == state::Standing) {  // stand
            block = g_ai_cur_block;
            if ((f64)block->body_dist + 20.0 < (f64)block->dist)
                block->step++;
            else
                block->held = block->mode_buttons;
        } else {
            block = g_ai_cur_block;  // mode 0 (think)
            block->mode = ai_mode::Think;
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
        }
        if (g_ai_opp->state == state::LyingDown)  // 0x2C down
            return;
        block = g_ai_cur_block;  // mode 0 (think)
        block->mode = ai_mode::Think;
        block->step = 0;
        block->flags &= ~(u32)ai_flags::ModeBits;
        block->opp_state_at_mode = g_ai_opp->state;
        return;
    case 2:
        block->held = btn::CDown;  // C-down
        block->step++;
        return;
    case 3: {
        s16 own_state = g_ai_self->state;
        // run_rebound / 0x56
        if (own_state == state::RunningRopeRebound || own_state == state::RunningGroundAttack) {
            g_ai_cur_block->step++;
            return;
        }
        if (own_state == state::Running) {  // run
            block = g_ai_cur_block;
            if (block->dist < block->body_dist) {
                block->pressed = btn::B;  // B
                block->held = btn::B;
            }
            return;
        }
        break;
    }
    case 4: {
        s16 own_state = g_ai_self->state;
        // run_rebound / 0x56
        if (own_state == state::RunningRopeRebound || own_state == state::RunningGroundAttack)
            return;
        if (own_state == state::Running) {  // run
            g_ai_cur_block->pressed = btn::DPad;  // the whole d-pad
            return;
        }
        break;
    }
    default:
        return;
    }
    block = g_ai_cur_block;  // mode 0 (think)
    block->mode = ai_mode::Think;
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B44B8: AI mode 61, a quarter turn round the opponent's facing, either way, while standing; close
// (under 120) a skill roll (skill x 0.2) then chance_check of that 0/1 result goes to mode 32 (timed block).
// No Mercy: ai_mode_86_circle_then_block (0x80108238). Same, but:
// - no on-the-apron test before the near check;
// - the d-pad (dir8 table 0x800E3CF0) is kept in the block's u16 +0x0A;
// - the skill roll's argument is truncated to s16 and the roll's result passed on as s8.
void ai_mode_61_circle_then_block() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        s32 dir = angle_dir8(g_ai_opp->facing);
        if (chance_check(500))
            dir += 2;
        else
            dir -= 2;
        block = g_ai_cur_block;
        // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
        block->mode_buttons = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(dir & 7));
        block->step++;
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state != state::Standing) {  // not standing: mode 0 (think)
        block->mode = ai_mode::Think;
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
    } else {
        if ((f64)block->dist_p < 120.0) {
            u8 skill_roll = chance_check((s16)(s32)((f64)block->skill * 0.2));
            if (chance_check((s8)skill_roll)) {
                block = g_ai_cur_block;
                block->mode = ai_mode::BlockDive;  // timed_block
                block->step = 0;
                block->opp_state_at_mode = g_ai_opp->state;
                block->flags &= ~(u32)ai_flags::ModeBits;
                return;
            }
        }
        block = g_ai_cur_block;
        block->held = block->mode_buttons;
    }
    block = g_ai_cur_block;
    if (block->opp_state_at_mode == g_ai_opp->state)
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800D3614: the direction 0-7 opposite an angle (angle_dir8 of the angle plus half a turn), as s16.
// No Mercy: angle_dir8_back (0x8012E198). No difference found (the result is sign-extended from 16 bits).
s16 angle_dir8_back(s32 angle) {
    return (s16)angle_dir8(angle + 2048);
}

// N64 0x800D3638: the direction 0-7 nearest an angle ((angle + 4352) / 512, truncating, wrapped to 8).
// No Mercy: angle_dir8 (0x8012E1CC). No difference found.
s32 angle_dir8(s32 angle) { return ((angle + 4352) / 512) & 7; }

// N64 0x800D9270: whether the CPU w, in the ring (the legal bit is not tested), wants to tag out (1) in a tag match
// with tag rules.
// No Mercy: ai_wants_tag_out (0x800FB4C0). Much simpler here: no partner-on-apron-reach test up front,
// no spirit, opponent-situation or ring-quarter tests; the health loss and time in
// come from two per-slot s16 tables, not the AI block; the roll is chance_check(250).
// - Only with flags_lo 0x40 (in the ring), tag match (match type 0x200), tag rules on (rules 0x40 clear).
// - Health 51+ away, up or down, from the tag-in value (table 0x800F9848): a chance_check(250) roll.
// - Otherwise, after 2,701+ frames in (table 0x800F9850), with the partner (slot ^ 1) present
//   (slot != -1) and its flags_lo 0x80 set (on the apron): a chance_check(250) roll.
s32 ai_wants_tag_out(const Wrestler *w) {
    // flags_hi & 0 / flags_lo & 0x40: the 64-bit flag pair tested as two words.
    if (!(w->flags_lo & flags_lo::InRing))
        return 0;
    if (!(mem_u16(A_MATCH_TYPE) & (match_type::Tag >> 16)))  // tag match (halfword read of the u32)
        return 0;
    if (mem_u16(A_MATCH_RULES) & (match_rules::NoTag >> 16))     // tag rules off (halfword read of the u32)
        return 0;
    s32 want = 0;
    s32 slot = (s8)w->slot;
    // 0x800F9848: per-slot s16, the health the wrestler had when tagged in (No Mercy's tag_health).
    if (abs_i(mem_s16(A_TAG_HEALTH + slot * 2) - w->health) >= 51) {
        want = chance_check(250) != 0 ? 1 : 0;
    } else {
        // 0x800F9850: per-slot s16, frames since tagged in (No Mercy's tag_state).
        if (mem_s16(A_TAG_TIMER + slot * 2) < 2701)
            return 0;
        s32 partner_slot = (s8)(slot ^ 1);
        if ((u32)partner_slot >= 4)
            RV_UNDECOMPILED("ai_wants_tag_out: partner slot out of range");  // the original does not check
        const Wrestler *partner = &g_wrestlers[partner_slot];
        if ((s8)partner->slot == -1)
            return 0;
        // flags_hi & 0 / flags_lo & 0x80: partner on the apron.
        if (!(partner->flags_lo & flags_lo::OnApron))
            return 0;
        if (chance_check(250))
            want = 1;
    }
    return want != 0 ? 1 : 0;
}

// N64 0x800DA5E8: whether the wrestler in a slot, as an illegal man, may be in the ring (1) in a tag match with tag
// rules: not the legal man and with a partner; then always while its partner_flags 0x6000 are set,
// else when it may act (wrestler_may_act) or may stay inside (may_stay_inside).
// No Mercy: illegal_man_may_be_in_ring (0x80138B14). The partner-flag case returns 1 outright (No Mercy returns
// 0 there when a second flag, NoPartnerSave, is also set).
s32 illegal_man_may_be_in_ring(s8 slot) {
    // the original does not check
    if ((u32)(s32)slot >= 4) RV_UNDECOMPILED("illegal_man_may_be_in_ring: slot out of range");
    const Wrestler *w = &g_wrestlers[slot];
    if (!(mem_u16(A_MATCH_TYPE) & (match_type::Tag >> 16)))  // tag match (halfword read of the u32)
        return 0;
    if (mem_u16(A_MATCH_RULES) & (match_rules::NoTag >> 16))     // tag rules off
        return 0;
    // flags_hi & 0 / flags_lo & 0x200: the legal man.
    if (w->flags_lo & flags_lo::Legal)
        return 0;
    if ((s8)w->partner == (s8)w->slot)  // no partner
        return 0;
    // partner_flags[0] & 0x6000 / partner_flags[1] & 0: partner in a hold (No Mercy's InHold).
    if (w->partner_flags[0] & flags_hi::InHold)
        return 1;
    if (wrestler_may_act(w))
        return 1;
    if (may_stay_inside(w))
        return 1;
    return 0;
}

// N64 0x800907A0: writes a HUD text quad's four vertices (vtx_set_xy) for `sprite` (s16 width / height at
// +8 / +10, its vertices at +12) placed at (x, y) by the anchors and scales, coloured r, g, b, a; copies the
// sprite's display list (+16) to `node` +16 when a node is given.
// No Mercy: ai_history_count (0x800F0E78). Not the same function: nothing in common. The code is No Mercy's hud_text
// (0x800DC85C) with the style as arguments instead of a record, the vertices at sprite +12 (not +20), the
// display list at +16 (not +24), texture coordinates 31 / 32 x size - 1 (not 48 / 32 x size - 16), and each
// vertex written by vtx_set_xy.
// - left / top: (f32)x - scaled width x anchor_x, (f32)y - scaled height x anchor_y, in f32;
// - right / bottom: (f64)x + scaled width x (1.0 - anchor_x), the same for y, in f64;
// - vertices: (left, top), (left, bottom), (right, top), (right, bottom).
void hud_text(u32 node, u32 sprite, s16 x, s16 y, f32 anchor_x, f32 anchor_y, f32 scale_x, f32 scale_y, u8 r,
              u8 g, u8 b, u8 a) {
    u32 verts = mem_u32(sprite + 12);
    s16 width = mem_s16(sprite + 8);
    s16 height = mem_s16(sprite + 10);
    f32 scaled_width = (f32)width * scale_x;
    f64 right_part = (f64)scaled_width * (1.0 - (f64)anchor_x);
    f32 scaled_height = (f32)height * scale_y;
    s16 left = (s16)(s32)((f32)x - scaled_width * anchor_x);
    s16 top = (s16)(s32)((f32)y - scaled_height * anchor_y);
    f64 bottom_part = (f64)scaled_height * (1.0 - (f64)anchor_y);
    s32 right = (s32)((f64)x + right_part);
    s32 bottom = (s32)((f64)y + bottom_part);
    s16 s_far = (s16)(32 * width - 1);
    s16 t_far = (s16)(32 * height - 1);
    vtx_set_xy(verts, left, top, 31, 31, r, g, b, a);
    vtx_set_xy(verts + 16, left, (s16)bottom, 31, t_far, r, g, b, a);
    vtx_set_xy(verts + 32, (s16)right, top, s_far, 31, r, g, b, a);
    vtx_set_xy(verts + 48, (s16)right, (s16)bottom, s_far, t_far, r, g, b, a);
    if (node)
        mem_w32(node + 16, mem_u32(sprite + 16));
}

// N64 0x800A97A0: sets up a slot's AI block from its CPU level (u16 per slot at 0x8007E2A8, 3+ reset to 1).
// No Mercy: ai_mode_124_walk_dir (0x8010BFC8). Not the same function: nothing in common (an AI mode there; here the
// block's set-up, called by wrestler_reset: at the match's start and when state 0x8F brings a wrestler in).
// - Flags, mode and +0x00 cleared; the level kept at +0x10.
// - The skill from the level's table entry (0x800E3370), moved by a roll of -20..19 and held to 10..990.
// - +0x32 a roll of 0..7 (the re-pick countdown ai_choose_mode uses).
void ai_state_init(s8 slot) {
    u32 level_addr = 0x8007E2A8 + 2u * (u32)(s32)slot;  // the slot's CPU level (u16[4])
    if (mem_u16(level_addr) >= 3)
        mem_w16(level_addr, cpu_level::Normal);
    if ((u32)slot >= 4)
        RV_UNDECOMPILED("slot out of range (the original does not check)");
    AiBlock *block = &g_ai_blocks[slot];
    block->flags = 0;
    block->level = (s16)mem_u16(level_addr);  // +0x10: the CPU level
    s16 level = block->level;
    block->mode = ai_mode::Think;
    block->skill = (s16)mem_u16(0x800E3370 + 2u * (u32)(s32)level);  // the skill for each level (s16[])
    block->a00 = 0;
    s16 skill_roll = rand_pool_next();
    block->skill = (s16)((u16)block->skill + (s32)skill_roll % 40 - 20);
    if (block->skill < 10)
        block->skill = 10;
    if (block->skill >= 991)
        block->skill = 990;
    s16 focus_roll = rand_pool_next();
    block->focus_count = (s16)((s32)focus_roll % 8);
}

// No N64 address: the AI mode table g_ai_modes (0x800E3660, 62 entries), which ai_update calls through
// (jalr) unchecked: all 62 modes (54 / 55 and 57-60 share a handler); a mode outside the table stops, naming it.
void ai_mode_run(s16 mode) {
    // The table g_ai_modes (0x800E3660): the original jumps through entry `mode` (jalr), unchecked.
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
    case ai_mode::BlockDive: ai_mode_32_block_dive(); return;
    case ai_mode::WalkToDownedOpponent: ai_mode_33_approach_downed(); return;
    case ai_mode::TauntAtOpponent: ai_mode_34_taunt_hold(); return;
    case ai_mode::RunThenMove: ai_mode_35_running_corner_strike(); return;
    case ai_mode::FlipDownedOpponent: ai_mode_36_c_left(); return;
    case ai_mode::StruggleWhileDazed: ai_mode_37_react_dazed(); return;
    case ai_mode::GetUp: ai_mode_38_get_up(); return;
    case ai_mode::LongWait: ai_mode_39_wait_long(); return;
    case ai_mode::DodgeDive: ai_mode_40_dodge_dive(); return;
    case ai_mode::WalkToPerchedOpponent: ai_mode_41_move_to_corner(); return;
    case ai_mode::RunToPerchedOpponent: ai_mode_42_move_to_corner_run(); return;
    case ai_mode::StrikeOncomingRunner: ai_mode_43_strike_facing(); return;
    case ai_mode::WalkRandomlyByZone: ai_mode_44_walk_zone(); return;
    case ai_mode::WalkToPartnerAndTag: ai_mode_45_tag(); return;
    case ai_mode::GoOutsideToOpponent: ai_mode_46_go_outside(); return;
    case ai_mode::RunToCornerAndClimb: ai_mode_47_run_to_corner_and_climb(); return;
    case ai_mode::WalkToEdgeAndDive: ai_mode_48_walk_to_edge_and_dive(); return;
    case ai_mode::RunInDirection: ai_mode_49_running_strike(); return;
    case ai_mode::HoldCaughtKick: ai_mode_50_kick_catch(); return;
    case ai_mode::BreakOutOfCaughtKick: ai_mode_51_leg_caught(); return;
    case ai_mode::WalkDownTheRing: ai_mode_52_walk_down(); return;
    case ai_mode::WalkToTeamCorner: ai_mode_53_walk_to_team_corner(); return;
    case ai_mode::CLeftAtDownedOpponentVariant1: ai_mode_54_c_left_then_strike(); return;
    case ai_mode::CLeftAtDownedOpponentVariant2: ai_mode_54_c_left_then_strike(); return;
    case ai_mode::BackOffAndRunAtDownedOpponent: ai_mode_56_run(); return;
    case ai_mode::GroundGrappleFaceUp: ai_mode_57_c_left_or_ground_hold(); return;
    case ai_mode::GroundGrappleFaceDown: ai_mode_57_c_left_or_ground_hold(); return;
    case ai_mode::GroundGrappleFaceUpAlternate: ai_mode_57_c_left_or_ground_hold(); return;
    case ai_mode::GroundGrappleFaceDownAlternate: ai_mode_57_c_left_or_ground_hold(); return;
    case ai_mode::CircleThenBlock: ai_mode_61_circle_then_block(); return;
    default: break;
    }
    RV_UNDECOMPILED("an AI mode outside the table (g_ai_modes, A_AI_MODES)");
}

// N64 0x800A9924: the CPU's frame: sets the AI pointers, clears the pad it writes, classifies both
// wrestlers, perceives, measures, then the overrides by situation, then runs the mode (g_ai_modes).
// No Mercy: ai_think (0x800FC810). Not the same function (the ladder match's decision there); the code is No Mercy's
// ai_update (0x800F03F0). Against that:
// - the slot comes from g_cur_slot / g_cur_opp_slot (not an argument and the record's opponent);
// - no move set, list, height difference, personality bytes or point copies;
// - the distance and angle go to the block through vec_xz_dist_angle's out record (+0x38 .. +0x44);
// - the corners are (x, z) pairs (8 bytes each);
// - ai_situation takes no previous class;
// - no reaction to a taunting opponent; one in the TKO stagger (state 41) gives mode 34 / 39 (No Mercy reads it as
//   class 15);
// - no run timer; the apron timer (+0x30, the legal man on the apron) is the same;
// - the situation overrides have other classes and modes;
// - no floor timer, watchdog or mode history.
// Here:
// - Pointers: self, opponent (host), the partner's record (0x800FAF80) and the partner's opponent's
//   (0x800FADDC), the block (host).
// - Stick byte 0, held and pressed cleared.
// - Classes: own (+0x14), the opponent's seen by the CPU (+0x22); ai_update_perception.
// - vec_xz_dist_angle to the opponent into +0x38 (dx, distance +0x3C, dz, angle +0x44); the four corners'
//   distances (+0x48); the opponent's body distance + 90 (+0x58); both ring quarters (+0x1C / +0x2A) and
//   zones (+0x1E / +0x2C); clears flags_lo 0x10000000.
// - By its own class: 3 → mode 16, 5 → 17 (both even when already in it); 4 / 8 / 14 → 18, 9 / 12 / 22 → 37,
//   15 → 38, 16 → 14, 19 → 8, 20 → 50, 21 → 51 (only when new).
// - The opponent in state 41: 30% mode 34, else 39 (only when new).
// - flags_lo 0x200 and 0x80 (on the apron) for 151 frames (+0x30): mode 0.
// - The mode runs.
void ai_update() {
    s8 slot = (s8)g_cur_slot;
    s8 opp_slot = (s8)g_cur_opp_slot;
    if ((u32)slot >= 4 || (u32)opp_slot >= 4)
        RV_UNDECOMPILED("slot out of range (the original does not check)");
    Wrestler *self = &g_wrestlers[slot];
    g_ai_self = self;
    g_ai_opp = &g_wrestlers[opp_slot];
    // 0x800FAF80: the partner's record (No Mercy's A_AI_PARTNER), an N64 pointer.
    mem_w32(A_AI_PARTNER, A_WRESTLERS + 944u * (u32)(s32)self->partner);
    s8 partner = self->partner;
    if ((u32)partner >= 4)
        RV_UNDECOMPILED("partner slot out of range (the original does not check)");
    s8 partner_opp = g_wrestlers[partner].opponent;
    g_ai_cur_block = &g_ai_blocks[slot];
    // 0x800FADDC: the partner's opponent's record (No Mercy's A_AI_PARTNER_OPP), an N64 pointer.
    mem_w32(A_AI_PARTNER_OPP, A_WRESTLERS + 944u * (u32)(s32)partner_opp);
    AiBlock *block = g_ai_cur_block;
    block->stick[0] = 0;
    block->held = 0;
    block->pressed = 0;
    s32 own_class = ai_situation(g_ai_self, g_ai_self);
    g_ai_cur_block->self_class = (s16)own_class;
    s32 opp_class = ai_situation(g_ai_opp, g_ai_self);
    g_ai_cur_block->opp_class = (s16)opp_class;
    ai_update_perception();
    // The return value (the distance) is dropped: the out record holds dx, distance, dz, angle.
    vec_xz_dist_angle(&g_ai_self->point_120, &g_ai_opp->point_120, &g_ai_cur_block->dx);
    for (s16 i = 0; i < 4; i++) {
        Vec3 corner;
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)i);  // the ring corners, (x, z) f32 pairs
        corner.y = 0.0f;  // ? the original leaves y (sp+20) unwritten; vec_xz_dist_angle reads only x and z
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)i);
        f32 distance = vec_xz_dist_angle(&g_ai_self->point_120, &corner, nullptr);
        g_ai_cur_block->corners[i] = distance;  // +0x48
    }
    f32 lying_dist = body_radius_toward(&g_ai_opp->pos, &g_ai_self->point_120, g_ai_opp->facing);
    g_ai_cur_block->body_dist = (f32)((f64)lying_dist + 90.0);
    s32 quarter = ring_quadrant(g_ai_self);
    g_ai_cur_block->self_quarter = (s16)quarter;
    quarter = ring_quadrant(g_ai_opp);
    g_ai_cur_block->opp_quarter = (s16)quarter;
    s32 zone = ring_zone_of(&g_ai_self->point_120);
    g_ai_cur_block->self_zone = (s16)zone;
    zone = ring_zone_of(&g_ai_opp->point_120);
    block = g_ai_cur_block;
    block->opp_zone = (s16)zone;
    self = g_ai_self;
    self->flags_hi &= 0xFFFFFFFFu;  // rewritten unchanged
    self->flags_lo &= ~(u32)flags_lo::RunAgain;
    switch (block->self_class) {
    case 3: ai_set_mode(ai_mode::StruggleWhileHeldInLockup); break;  // grappled_struggle
    case 5: ai_set_mode(ai_mode::ReverseWhip); break;  // whip_reverse
    case 4: case 8: case 14: ai_set_mode_if_new(ai_mode::GroundHold); break;  // reflex_mash
    case 9: case 12: case 22: ai_set_mode_if_new(ai_mode::StruggleWhileDazed); break;  // react_dazed
    case 15: ai_set_mode_if_new(ai_mode::GetUp); break;  // get_up
    case 16: ai_set_mode_if_new(ai_mode::LockupChooseAction); break;  // lockup_choose
    case 19: ai_set_mode_if_new(ai_mode::WhipFollowUp); break;  // whip
    case 20: ai_set_mode_if_new(ai_mode::HoldCaughtKick); break;  // ai_pick_strike_move
    case 21: ai_set_mode_if_new(ai_mode::BreakOutOfCaughtKick); break;
    default: break;
    }
    if (g_ai_opp->state == state::TechnicalKnockoutStagger)  // 0x29
        ai_set_mode_if_new(chance_check(300) ? ai_mode::TauntAtOpponent : ai_mode::LongWait);  // taunt : wait
    self = g_ai_self;
    if ((self->flags_lo & flags_lo::Legal) && (self->flags_lo & flags_lo::OnApron)) {
        block = g_ai_cur_block;
        block->apron_time = (s16)(block->apron_time + 1);
        if (block->apron_time >= 151) {
            block->apron_time = 0;
            ai_set_mode(ai_mode::Think);  // think
        }
    } else {
        g_ai_cur_block->apron_time = 0;
    }
    ai_mode_run(g_ai_cur_block->mode);  // g_ai_modes[mode] (0x800E3660), called through the table
}

// N64 0x800A9D5C: the CPU's mode-0 choice (the opponent to work on, then the deciders by where-class).
// No Mercy: ai_decide_move_list (0x800F8F48). Not the same function (a move list pick there); the code is the start of
// No Mercy's ai_choose_mode (0x800F0EF0) for a following wrestler. Against that:
// - the gate is flags_lo 0x01 (No Mercy role_flags 0x01, with no "no other marked" check);
// - the focus bits are block flags 0x08 (looking) / 0x10 (locked on) (No Mercy 0x04 / 0x08), the last state
//   +0x20 and the countdown +0x32;
// - the hurt states are others;
// - a locked-on CPU keeps on within 300 (point_in_reach) or while sharing a place (flags_lo 0x1C0) with its
//   opponent;
// - a wrestler found working on it becomes its opponent directly (No Mercy presses C-right); then 0x800ADFB8
//   (No Mercy ai_decide_ring_simple);
// - the run-in part (flags_lo 0x02, No Mercy's role_flags 0x02) sets the opponent itself (No Mercy presses C-right);
//   the deciders by where-class are fewer.
// Here:
// - flags_lo 0x01: in the states 17-19, 40, 59, 61, 63, 74, 76, 78, 80, 82, 84, 87 each new one counts +0x32
//   down; below 0 it sets flags 0x08 and re-rolls 0..7; other states only note the state.
//   - flags 0x10: when the opponent is out of reach (300) and shares no place (flags_lo 0x1C0): flags 0x08
//     and 0x10 cleared, done. Otherwise on to the run-in part.
//   - flags 0x08: slot ^ 1's opposite (slot & 1) ^ 1, then that | 2: one whose opponent is the CPU within 120
//     becomes its opponent, flags 0x10, done. None: 0x800ADFB8, done.
//   - neither: 0x800ADFB8, done.
// - flags_lo 0x02: without flags_lo 0x20, another present wrestler (+0x02 not -1) with flags_lo 0x02 and 0x20
//   is needed, else 0x800ADFB8, done. An opponent that is its partner: partner ^ 1 (flags_lo 0x20), else
//   slot ^ 1.
// - Own class 1 (standing): the deciders by where-class flag (ai_update_perception): 0x1110000 or 0x20000
//   0x800AA290 (ai_decide_in_ring; only one bit is ever set), 0x40000 ai_vs_floor, 0x200000
//   ai_vs_apron_to_floor, 0x80000 0x800AABF8, 0x400000 / 0x800000 0x800AAFF4.
void ai_choose_mode() {
    Wrestler *self = g_ai_self;
    if (self->flags_lo & flags_lo::RingsideAlly) {
        AiBlock *block;
        switch (self->state) {
        case state::RunIntoWall: case state::RunIntoBarrier: case state::RunKnockoutFall:
        case state::KnockedDown: case state::GroundGrappleDefender: case state::GroundHoldDefender:
        case state::PinFromMoveDefender: case state::MoveDefender: case state::StrikeExchangeDefender:
        case state::MoveFollowUpDefender: case state::CatchWhippedRunnerDefender: case state::ChainMoveDefender:
        case state::CarryMoveDefender: case state::HitWhileDown:
            block = g_ai_cur_block;
            if (!(block->flags & ai_flags::Refocus)) {
                s16 own_state = g_ai_self->state;
                if (block->last_state != own_state) {
                    block->last_state = own_state;
                    block->focus_count = (s16)(block->focus_count - 1);
                    if (block->focus_count < 0) {
                        block->flags |= ai_flags::Refocus;
                        s16 roll = rand_pool_next();
                        g_ai_cur_block->focus_count = (s16)((s32)roll % 8);
                    }
                }
            }
            break;
        default:
            g_ai_cur_block->last_state = g_ai_self->state;
            break;
        }
        u32 flags = g_ai_cur_block->flags;
        if (flags & ai_flags::LockedOn) {
            // Locked on: drop it when out of reach and sharing no place.
            if (!point_in_reach(&g_ai_self->point_120, &g_ai_opp->point_120, 300.0f, nullptr)) {
                // The 64-bit test's high word mask is 0: only flags_lo counts.
                if (!(g_ai_self->flags_lo & (g_ai_opp->flags_lo & flags_lo::AnyPlace))) {
                    g_ai_cur_block->flags &= ~(u32)(ai_flags::Refocus | ai_flags::LockedOn);
                    return;
                }
            }
        } else {
            if (!(flags & ai_flags::Refocus)) {
                ai_decide_ring_simple();
                return;
            }
            // Looking: a wrestler on the other side working on the CPU within 120 becomes its opponent.
            Wrestler *cpu = g_ai_self;
            u8 own_slot = cpu->slot;
            s32 candidate = (own_slot & 1) ^ 1;
            bool found = false;
            if (g_wrestlers[candidate].opponent == (s8)own_slot &&
                point_in_reach(&cpu->point_120, &g_wrestlers[candidate].point_120, 120.0f, nullptr)) {
                found = true;
            } else {
                candidate = candidate | 2;
                s16 other_slot = (s16)candidate;
                if (g_wrestlers[other_slot].opponent == (s8)g_ai_self->slot &&
                    point_in_reach(&g_ai_self->point_120, &g_wrestlers[other_slot].point_120, 120.0f, nullptr))
                    found = true;
            }
            if (!found) {
                ai_decide_ring_simple();
                return;
            }
            g_ai_self->opponent = (s8)candidate;
            g_ai_cur_block->flags |= ai_flags::LockedOn;
            return;
        }
    }
    // The run-in part (flags_lo 0x02); the high word masks are 0: only flags_lo counts.
    self = g_ai_self;
    if (self->flags_lo & flags_lo::RunIn) {
        if (!(self->flags_lo & flags_lo::FreshRunIn)) {
            s8 own_slot = (s8)self->slot;
            s16 i;
            for (i = 0; i < 4; i++) {
                if (i == own_slot)
                    continue;
                Wrestler *other = &g_wrestlers[i];
                if (other->roster_id == -1)  // +0x02 -1: no wrestler in this slot
                    continue;
                if (!(other->flags_lo & flags_lo::RunIn))
                    continue;
                if (other->flags_lo & flags_lo::FreshRunIn)
                    break;
            }
            if (i == 4) {
                ai_decide_ring_simple();
                return;
            }
        }
        self = g_ai_self;
        s8 partner = self->partner;
        if (self->opponent == partner) {
            if (self->flags_lo & flags_lo::FreshRunIn)
                self->opponent = (s8)(partner ^ 1);
            else
                self->opponent = (s8)(self->slot ^ 1);
        }
    }
    AiBlock *block = g_ai_cur_block;
    if (block->self_class != 1)  // not standing
        return;
    if (block->flags & ai_flags::SamePlace)
        ai_decide_in_ring();
    if (g_ai_cur_block->flags & ai_flags::RingVsApron)
        ai_decide_in_ring();
    if (g_ai_cur_block->flags & ai_flags::RingVsFloor)
        ai_vs_floor();
    if (g_ai_cur_block->flags & ai_flags::ApronVsFloor)
        ai_vs_apron_to_floor();
    if (g_ai_cur_block->flags & ai_flags::ApronVsRing)
        ai_decide_apron_vs_ring();
    if (g_ai_cur_block->flags & ai_flags::FloorVsRing)
        ai_decide_floor_vs_ring();
    if (g_ai_cur_block->flags & ai_flags::FloorVsApron)
        ai_decide_floor_vs_ring();
}

// N64 0x800ABCD8: close quarters: a skill roll and the perceived distance choose the CPU's next mode.
// No Mercy: ai_decide_close (0x800F6D30). Not the same function, the name only (there it answers a grapple attempt, as
// ai_vs_grappler does; here the opponent is in class 12: off balance, or steps 5 / 6 of its grapple attempt): no
// opponent / running / trait tests, no distance bands or lists; one skill roll, one distance (130) and one table, else
// modes 33 / 39 by ai_set_mode.
// - On the roll, within 130: a pick from the mode table 0x800E35F8 (ai_pick_mode_weighted).
// - On the roll, out of that range: mode 33.
// - No roll: mode 39 (a long wait).
void ai_decide_close() {
    s16 mode = ai_mode::LongWait;
    if (chance_check(g_ai_cur_block->skill)) {
        if (!(130.0 < (f64)g_ai_cur_block->dist_p)) {
            ai_pick_mode_weighted(0x800E35F8);  // the close-quarters mode table
            return;
        }
        mode = ai_mode::WalkToDownedOpponent;
    }
    ai_set_mode(mode);
}

// N64 0x800AD7B0: a wrestler's situation class for the CPU from its state, step and run_flags; `self` is the
// CPU. Unlisted states (and states 0 or below, or above 111) give 0.
// No Mercy: ai_situation (0x800FCBB0). The same idea with other numbers: no previous class (no state kept),
// no misc_flags classes; the classes go to 23 and the states and their classes are Revenge's own.
// State: class.
// - 1, 23: 1.
// - 3 (run): not whipped (run_flags 0x20) 2; whipped, itself or not to a corner (run_flags 0x08) 5, else 14.
// - 4: whipped 5, else 0.
// - 7, 22, 27-29, 31-35: 6. 30: step 2+ 6.
// - 10: steps 3-4 and 7 17. 11: 19. 20: 14.
// - 41, 57, 61, 63, 71, 72: 4.
// - 44: steps under 4 8, step 4 13. 45: 9. 46: 12. 47: 22.
// - 64: 18. 67: 15.
// - 68 (grapple attempt): steps 0-3 1, 4 / 7 / 8 10, 5 / 6 12.
// - 69: 16. 70: step 2 3. 76: 3. 87: 8.
// - 93: 20. 94: 21. 95: 7.
// - 99, 100, 103-106: 23. 107-111: 17.
s32 ai_situation(const Wrestler *w, const Wrestler *self) {
    s32 situation = 0;
    switch (w->state) {
    case state::Standing: case state::Taunt:
        situation = 1;
        break;
    case state::Running: {
        u16 run_flags = w->run_flags;
        situation = 2;
        if (!(run_flags & run_flags::Whipped))
            break;
        if ((s8)w->slot == (s8)self->slot) {
            situation = 5;
            break;
        }
        situation = 5;
        if (!(run_flags & run_flags::ToCorner))
            break;
        situation = 14;
        break;
    }
    case state::RunningRopeRebound:
        if (w->run_flags & run_flags::Whipped)
            situation = 5;
        break;
    case state::RunningShoulderBlock: case state::CornerReboundStrike: case state::ApronStrikeIntoRing:
    case state::ApronStrikeDownToFloor: case state::ApronStrikeAlongApron: case state::StrongStrike:
    case state::StrikeAtRunner: case state::GetUpAttack: case state::WeaponSwingLight:
    case state::WeaponSwingHard:
        situation = 6;
        break;
    case state::TurnbucklePerch: {
        s16 step = w->state_step;
        if (step < 3)
            break;
        if (step < 5)
            situation = 17;
        else if (step == 7)
            situation = 17;
        break;
    }
    case state::IrishWhipAttacker:
        situation = 19;
        break;
    case state::SlumpedInCorner:
        situation = 14;
        break;
    case state::Strike:
        if (w->state_step >= 2)
            situation = 6;
        break;
    case state::TechnicalKnockoutStagger: case state::PinDefender: case state::GroundHoldDefender:
    case state::PinFromMoveDefender: case state::LockupStruggleAttacker: case state::LockupStruggleDefender:
        situation = 4;
        break;
    case state::LyingDown: {
        s16 step = w->state_step;
        if (step < 4)
            situation = 8;
        else if (step == 4)
            situation = 13;
        break;
    }
    case state::Dazed:
        situation = 9;
        break;
    case state::OffBalance:
        situation = 12;
        break;
    case state::KnockedBack:
        situation = 22;
        break;
    case state::Blocking:
        situation = 18;
        break;
    case state::GetUp:
        situation = 15;
        break;
    case state::GrappleAttempt:  // 0x44 grapple attempt
        switch (w->state_step) {
        case 0: case 1: case 2: case 3: situation = 1; break;
        case 4: case 7: case 8: situation = 10; break;
        case 5: case 6: situation = 12; break;
        default: break;
        }
        break;
    case state::LockupAttacker:
        situation = 16;
        break;
    case state::LockupDefender:
        if (w->state_step == 2)
            situation = 3;
        break;
    case state::StrikeExchangeDefender:
        situation = 3;
        break;
    case state::HitWhileDown:
        situation = 8;
        break;
    case state::CaughtLegHolder:
        situation = 20;
        break;
    case state::CaughtLegHeld:
        situation = 21;
        break;
    case state::GrappleEvade:
        situation = 7;
        break;
    case state::RunningMoveOffTheSide: case state::RopeTaunt: case state::ApronDiveMove271:
    case state::ApronDiveMove272: case state::ApronToRingMove: case state::RunningFlyingMove:
        situation = 23;
        break;
    case state::TurnbuckleDiveMoves256And257: case state::TurnbuckleDiveMoves263And264:
    case state::TurnbuckleDiveMoves261And262: case state::TurnbuckleDiveMove279: case state::TurnbuckleDiveMove280:
        situation = 17;
        break;
    default:
        break;
    }
    return situation;
}

// N64 0x800AD958: sets the CPU's mode: step 0, the opponent's state noted (+0x2E), flags 0x07 cleared.
// No Mercy: ai_set_mode (0x800FCEB4). Fields of the block (mode and step s16, no timer); flags 0x07 cleared
// and none set (No Mercy clears 0x03 and sets 0x01).
void ai_set_mode(s16 mode) {
    AiBlock *block = g_ai_cur_block;
    block->mode = mode;
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AD9E8: ai_set_mode when the mode differs (written out, not a call).
// No Mercy: ai_set_mode_if_new (0x800FCF74). The setting is inlined (as Revenge's ai_set_mode does it);
// the mode compared as s16.
void ai_set_mode_if_new(s16 mode) {
    AiBlock *block = g_ai_cur_block;
    if (block->mode == mode)
        return;
    block->mode = mode;
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800AE1D4: AI mode 1, a grapple attempt: A, then a follow-up mode by the CPU's state.
// No Mercy: ai_mode_1_engage (0x800FD98C). Same shape; tests its own state (1 / 43 go on, 68 waits) instead of
// its situation class (1 / 11); the opponent classes 6 / 10 (not 8 / 11) and modes 31, 11 / 29 (not 46,
// 21 / 43); the modes set inline.
// - Step 0: A; step 1.
// - Step 1, standing (1) or in state 43 (0x2B): within 160 on a skill roll, against an opponent of class 6
//   mode 31 (block), of class 10 75% mode 11 else 29; otherwise mode 0.
// - Step 1, while its own grapple attempt (68, 0x44) runs: waits.
// - Step 1, anything else: mode 0.
void ai_mode_1_engage() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::A;  // A
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    s16 own_state = g_ai_self->state;
    s16 next = ai_mode::Think;  // think
    if (own_state == state::SettleAfterAnimation || own_state == state::Standing) {
        block = g_ai_cur_block;
        if ((f64)block->dist_p < 160.0 && chance_check(block->skill)) {
            block = g_ai_cur_block;
            if (block->opp_class == 6) {
                next = ai_mode::HoldBlock;  // block
            } else if (block->opp_class == 10) {
                // ai_stick_taunt : counter_grapple
                next = chance_check(750) ? ai_mode::PressLButton : ai_mode::WaitThenGrapple;
            }
        }
    } else if (own_state == state::GrappleAttempt) {  // 0x44 grapple attempt: wait
        return;
    }
    block = g_ai_cur_block;  // the mode set inline
    block->mode = next;
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AE46C: AI mode 3: a strike (B, half the time with the whole d-pad) and, once standing again, a repeat or
// a reaction to the opponent.
// - Step 0: held 0x4000; 50% held 0x4F00 instead; step 1.
// - Step 1: in state 30 (0x1E) step 2, else mode 0.
// - Step 2: once standing (state 1; states 30 and above 30 wait, others too): within 160, a skill roll and
//   25% back to step 0; else on a skill roll: an opponent standing or in state 64 mode 1; class 6 holds 0x10,
//   class 10 50% A else 0x20; then mode 0 (also without the roll or out of reach).
// No Mercy: ai_mode_6_strike (0x800FE508), not its mode 3 (a run). Against that: B, half the time with the d-pad,
// instead of a move-list pick; no weapon case; no running attack at an opponent knocked back or off balance; the
// steps test the CPU's own state (30, 1) instead of its situation class.
void ai_mode_3_strike() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::B;
        if (chance_check(500))
            g_ai_cur_block->held = (btn::B | btn::DPad);
        block = g_ai_cur_block;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step == 1) {
        if (g_ai_self->state == state::Strike) {  // 0x1E
            block->step = (s16)(step + 1);
            return;
        }
        block->mode = ai_mode::Think;  // think
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (step != 2)
        return;
    s16 own_state = g_ai_self->state;
    if (own_state != state::Standing)  // the original tests 30, then 31 and above, then 1: it waits until standing
        return;
    s16 next = ai_mode::Think;  // think
    if ((f64)block->dist_p < 160.0) {
        if (chance_check(block->skill) && chance_check(250)) {
            g_ai_cur_block->step = 0;
            return;
        }
        if (chance_check(g_ai_cur_block->skill)) {
            Wrestler *o = g_ai_opp;
            if (o->state == state::Standing || o->state == state::Blocking) {
                next = ai_mode::EngageNearbyOpponent;  // engage
            } else {
                block = g_ai_cur_block;
                if (block->opp_class == 6) {
                    block->held = btn::R;
                } else if (block->opp_class == 10) {
                    if (chance_check(500))
                        g_ai_cur_block->held = btn::A;  // A
                    else
                        g_ai_cur_block->held = btn::L;
                }
            }
        }
    }
    block = g_ai_cur_block;  // the mode set inline
    block->mode = next;
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AE6B4: AI mode 4: holds R (0x10) for a short random time (2-14 frames in all).
// No Mercy: ai_mode_7_hold_r (0x800FEA94). No difference found beyond the block layout (the timer is
// the block's u16 +0x0E, the step an s16).
// - Step 0: holds R and sets the timer (block u16 +0x0E) to rand_pool_next & 0xC; step 1.
// - Step 1: holds R and counts the timer down; mode 0 once it goes below 0.
void ai_mode_4_hold_r() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::R;  // R
        s16 roll = rand_pool_next();
        block = g_ai_cur_block;
        block->mode_timer = (u16)(roll & 0xC);
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    block->held = btn::R;  // R
    block->mode_timer = (u16)(block->mode_timer - 1);
    if ((s16)block->mode_timer >= 0)
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AE8E8: AI mode 7: a run with an attack at its end.
// No Mercy: ai_mode_10_run_and_strike (0x800FEE64). Much simpler: no planned move (no pending buttons, no move
// lists, no weapon or raised-place cases); the steps test the CPU's own state (3 run, 4 rebound) instead
// of its situation class; three steps instead of two.
// - Step 0: C-down (0x04), and the d-pad of the run direction (ai_run_strike_dir, dir8 table 0x800E3CF0)
//   added: with AI flag 0x02 when the per-slot s16 at 0x800FAC04 is below the one at 0x800FABFC (64 bytes
//   per slot), else on a 50% roll; nothing for direction -1. Step 1.
// - Step 1: running (3), at the run's state_step 2: within 170 (perceived) a skill roll against an
//   opponent of class 6 or 10 holds R or L 50 / 50 and goes to step 2; otherwise within a per-slot reach
//   (f32 at 0x800FAC00 with run_flags 0x01, else 0x800FABF8) holds B and goes to step 2. Rebounding (4):
//   step 2. Anything else: mode 0.
// - Step 2: running: presses the whole d-pad (0x0F00); rebounding waits; anything else mode 0.
void ai_mode_7_run_and_strike() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::CDown;  // C-down
        s16 dir = ai_run_strike_dir();
        block = g_ai_cur_block;
        if (block->flags & ai_flags::UseLearntTiming) {
            if (dir != -1) {
                s8 slot = (s8)g_ai_self->slot;
                // A_AI_MOVE_REACH [slot][2] / [slot][3]: the learnt hit frames, s16 +0x14 and +0x1C.
                if (mem_s16(0x800FAC04u + (u32)(slot * 64)) < mem_s16(0x800FABFCu + (u32)(slot * 64)))
                    block->held = (u16)(block->held | mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)dir));  // d-pad per dir8
            }
        } else if (dir != -1) {
            if (chance_check(500)) {
                block = g_ai_cur_block;
                block->held = (u16)(block->held | mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)dir));  // d-pad per dir8
            }
        }
        block = g_ai_cur_block;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        s16 own_state = self->state;
        if (own_state == state::Running) {  // run
            if (self->state_step != 2)
                return;
            if ((f64)block->dist_p < 170.0 && chance_check(block->skill)) {
                s16 opp_class = g_ai_cur_block->opp_class;
                if (opp_class == 6 || opp_class == 10) {
                    if (chance_check(500))
                        g_ai_cur_block->held = btn::R;  // R
                    else
                        g_ai_cur_block->held = btn::L;  // L
                    block = g_ai_cur_block;
                    block->step = (s16)(block->step + 1);
                    return;
                }
            }
            self = g_ai_self;
            s8 slot = (s8)self->slot;
            f32 reach;
            // A_AI_MOVE_REACH [slot][3] / [slot][2]: the learnt reaches, f32 +0x18 / +0x10.
            if (self->run_flags & run_flags::Directed)
                reach = mem_f32(0x800FAC00u + (u32)(slot * 64));
            else
                reach = mem_f32(0x800FABF8u + (u32)(slot * 64));
            block = g_ai_cur_block;
            if (block->dist_p < reach) {
                block->held = btn::B;  // B
                block->step = (s16)(block->step + 1);
            }
            return;
        }
        if (own_state == state::RunningRopeRebound) {  // run_rebound
            block->step = (s16)(step + 1);
            return;
        }
        block = g_ai_cur_block;  // mode 0 (think)
        block->mode = ai_mode::Think;
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (step != 2)
        return;
    s16 own_state = g_ai_self->state;
    if (own_state == state::Running) {  // run
        block->pressed = btn::DPad;  // the whole d-pad
        return;
    }
    if (own_state == state::RunningRopeRebound)  // run_rebound
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AF3DC: AI mode 12: against a downed opponent, a pick-up (mode 10) or a strike (B).
// No Mercy: ai_mode_22_strike (0x80100624). Here step 0 has the skill roll and the escape test (mode 10) before B and
// no test that the opponent is down; step 1 tests the CPU's own state 0x55 (not its situation class), and the end is
// mode 0, not a saved mode.
// - Step 0: a skill roll; on it, when the opponent's perceived escape (+0x28) is above a per-slot u16
//   (0x800FAC1C with the opponent's flags_lo 0x200000, else 0x800FAC14) + 25: mode 10.
//   Otherwise B (0x4000) and step 1.
// - Step 1: waits while the CPU is in state 0x55, then mode 0.
void ai_mode_12_strike_downed() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        if (chance_check(block->skill)) {
            u16 threshold;
            // The original tests a 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
            s8 slot = (s8)g_ai_self->slot;
            // A_AI_MOVE_REACH [slot][6] / [slot][5]: the learnt hit frames, u16 +0x34 / +0x2C.
            if (g_ai_opp->flags_lo & flags_lo::FaceDown)
                threshold = mem_u16(0x800FAC1Cu + (u32)(slot * 64));
            else
                threshold = mem_u16(0x800FAC14u + (u32)(slot * 64));
            block = g_ai_cur_block;
            if ((s16)(threshold + 25) < block->opp_escape_p) {  // the opponent's perceived escape
                block->mode = ai_mode::PickUpDownedOpponent;  // mode 10 (pick_up)
                block->step = 0;
                block->opp_state_at_mode = g_ai_opp->state;
                block->flags &= ~(u32)ai_flags::ModeBits;
                return;
            }
        }
        block = g_ai_cur_block;
        block->held = btn::B;  // B
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state == state::BareHandedGroundAttack)  // 0x55 (state_24_weapon_ground_attack's handler)
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AF670: AI mode 14: the lock-up (state 0x45) choice.
// No Mercy: ai_mode_25_lockup_choose (0x801009B0). Much smaller: no finisher plan, rope / corner /
// backstage / cage cases or move-favourite tests; the cases go by grapple_flags bits 0x03 / 0x80 / 0x02 and
// header traits; the button picks add a weighted pick from the table at 0x800E3758 (inlined); the timer
// is the block's u16 +0x0E; step 2 is a strike-combo follow-up (state 0x4B) and step 3 waits for
// state_step 2 (behind the opponent now) to start over.
// - Step 0: the wait: base 15, spread 7 against an opponent with flags_lo 0x80000; else by the header byte
//   +0x18 / 3 from the s16 tables 0x800E3764 (base) / 0x800E3770 (spread), 10% 15 / 5; the timer
//   base + roll % (2 x spread) - spread. Step 1.
// - Step 1 (in 0x45, else mode 0): when the timer runs out:
//   - 10% L pressed and held (step 3) unless grapple_flags 0x3C0;
//   - grapple_flags 0x03 both set: with 0x80 the special (stick 80) by header +0x38 0x4000, else A / B 50 / 50;
//     without 0x80 B by header +0x3C 0x01, else A+B 50% at an opponent below 10 perceived spirit, else
//     the special;
//   - with 0x80: C-down (5% with 0x02, else 10%), step 2 at once;
//   - without 0xC0, 35%: a d-pad (one of four, 0x800E3CE0 or 0x800E3CD0 50 / 50) | C-down;
//   - with 0x02 and header +0x3C 0x01: B;
//   - else A or B 50 / 50 with the weighted pick added.
//   Each holds what it pressed and goes to step 2.
// - Step 2: waits in 0x45; in 0x4B 10%: A+B / the special (grapple_flags 0x01) or A, with the weighted pick
//   added; else B pressed and one of B / up / right / down / left held; anything else mode 0.
// - Step 3: in 0x45 back to step 0 at state_step 2; anything else mode 0.
void ai_mode_14_lockup_choose() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        s16 base, spread;
        // The original tests a 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
        if (g_ai_opp->flags_lo & flags_lo::FinisherMode) {
            base = 15;
            spread = 7;
        } else {
            s8 size = (s8)(mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);  // header byte +0x18, a size class
            base = (s16)mem_u16(0x800E3764u + 2u * (u32)(s32)size);
            spread = (s16)mem_u16(0x800E3770u + 2u * (u32)(s32)size);
            if (chance_check(100)) {
                base = 15;
                spread = 5;
            }
        }
        s16 roll = rand_pool_next();
        // A spread of 0 divides by zero: the original traps (break 7), as RV_REM does.
        s32 spread_roll = RV_REM((s32)roll, (s32)spread * 2);
        block = g_ai_cur_block;
        block->step = (s16)(block->step + 1);
        block->mode_timer = (u16)(base + spread_roll - spread);
        return;
    }
    if (step == 1) {
        if (g_ai_self->state != state::LockupAttacker) {  // 0x45 grapple
            block->mode = ai_mode::Think;  // mode 0 (think)
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
            return;
        }
        block->mode_timer = (u16)(block->mode_timer - 1);
        if ((s16)block->mode_timer >= 0)
            return;
        if (chance_check(100) && !(g_ai_self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))) {
            block = g_ai_cur_block;
            block->pressed = btn::L;  // L
            block->held = btn::L;
            block->step = 3;
            return;
        }
        Wrestler *self = g_ai_self;
        u32 flags = self->grapple_flags;
        if ((flags & (grapple_flags::FinisherMode | grapple_flags::Strong)) == (grapple_flags::FinisherMode | grapple_flags::Strong)) {
            if (flags & grapple_flags::CornerSlumped) {
                // 64-bit trait pair at header +0x38: the low word is masked with 0.
                if (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits_hi)) & 0x4000) {
                    g_ai_cur_block->stick[0] = 80;  // the special
                } else if (chance_check(500)) {
                    g_ai_cur_block->pressed = btn::A;  // A
                } else {
                    g_ai_cur_block->pressed = btn::B;  // B
                }
            } else {
                // 64-bit trait pair at header +0x38: the high word is masked with 0.
                if (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & 0x1) {
                    g_ai_cur_block->pressed = btn::B;  // B
                } else if (g_ai_cur_block->opp_spirit_p < 10 && chance_check(500)) {  // the opponent's perceived spirit
                    g_ai_cur_block->pressed = (btn::A | btn::B);  // A+B
                } else {
                    g_ai_cur_block->stick[0] = 80;  // the special
                }
            }
            block = g_ai_cur_block;
            block->held = block->pressed;
            block->step = (s16)(block->step + 1);
            return;
        }
        if (flags & grapple_flags::CornerSlumped) {
            if (chance_check((flags & grapple_flags::Strong) ? 50 : 100)) {
                block = g_ai_cur_block;
                block->pressed = btn::CDown;  // C-down
                block->held = btn::CDown;
                block->step = (s16)(block->step + 1);
                return;
            }
        }
        if (!(g_ai_self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped)) && chance_check(350)) {
            s16 roll = rand_pool_next();
            s16 dpad_index = (s16)(roll % 4);
            u16 dpad;
            if (chance_check(500))
                dpad = mem_u16(A_CORNER_DPAD + 2u * (u32)(s32)dpad_index);  // u16 d-pad table 0x800E3CE0
            else
                dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)dpad_index);  // u16 d-pad per ring zone
            block = g_ai_cur_block;
            block->pressed = (u16)(dpad | btn::CDown);  // | C-down
            block = g_ai_cur_block;
            block->held = block->pressed;
            block->step = (s16)(block->step + 1);
            return;
        }
        self = g_ai_self;
        // 64-bit trait pair at header +0x38: the high word is masked with 0.
        if ((self->grapple_flags & grapple_flags::Strong) && (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & 0x1)) {
            block = g_ai_cur_block;
            block->pressed = btn::B;  // B
            block->held = btn::B;
            block = g_ai_cur_block;
            block->step = (s16)(block->step + 1);
            return;
        }
        if (chance_check(500))
            g_ai_cur_block->pressed = btn::A;  // A
        else
            g_ai_cur_block->pressed = btn::B;  // B
        // The weighted pick (ai_weighted_pick's loop, inlined): (s16 threshold, u16 buttons) pairs ended by -1.
        s16 pick_roll = rand_pool_next();
        u32 entry = 0x800E3758u;
        u16 extra = 0;
        while (mem_s16(entry) != -1) {
            if (!(mem_s16(entry) < pick_roll)) {
                extra = mem_u16(entry + 2);
                break;
            }
            entry += 4;
        }
        block = g_ai_cur_block;
        block->held = (u16)(block->pressed | extra);
        block = g_ai_cur_block;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::LockupAttacker)  // 0x45 grapple: wait
            return;
        if (own_state != state::StrikeExchangeAttacker) {  // not 0x4B strike_combo
            block->mode = ai_mode::Think;  // mode 0 (think)
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
            return;
        }
        if (chance_check(100)) {
            if (g_ai_self->grapple_flags & grapple_flags::FinisherMode) {
                if (g_ai_cur_block->opp_spirit_p < 10 && chance_check(500))  // the opponent's perceived spirit
                    g_ai_cur_block->pressed = (btn::A | btn::B);  // A+B
                else
                    g_ai_cur_block->stick[0] = 80;  // the special
            } else {
                g_ai_cur_block->pressed = btn::A;  // A
            }
            // The weighted pick (inlined), as in step 1.
            s16 pick_roll = rand_pool_next();
            u32 entry = 0x800E3758u;
            u16 extra = 0;
            while (mem_s16(entry) != -1) {
                if (!(mem_s16(entry) < pick_roll)) {
                    extra = mem_u16(entry + 2);
                    break;
                }
                entry += 4;
            }
            block = g_ai_cur_block;
            block->held = (u16)(block->pressed | extra);
            return;
        }
        g_ai_cur_block->pressed = btn::B;  // B
        s16 roll = rand_pool_next();
        s16 held_pick = (s16)(roll % 5);
        switch (held_pick) {  // jump table 0x800E5208; a negative held_pick does nothing
        case 0:
            g_ai_cur_block->held = btn::B;  // B
            return;
        case 1:
            g_ai_cur_block->held = btn::DUp;  // up
            return;
        case 2:
            g_ai_cur_block->held = btn::DRight;  // right
            return;
        case 3:
            g_ai_cur_block->held = btn::DDown;  // down
            return;
        case 4:
            g_ai_cur_block->held = btn::DLeft;  // left
            return;
        default:
            return;
        }
    }
    if (step != 3)
        return;
    Wrestler *self = g_ai_self;
    if (self->state != state::LockupAttacker) {  // 0x45 grapple
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (self->state_step == 2)
        block->step = 0;  // the side switch is done: choose again
}

// N64 0x800AFEC8: AI mode 16: struggling while held in a lock-up (own class 3): a skill roll presses
// A+B+L+R (0xC030). The rate is 0.9 at 129+ perceived health, 1.0 at 65-128, 1.2 below 65, x 0.6, and
// x 1.2 again for a skill under 700; the chance is skill x rate. Mode 0 once the class is not 3.
// No Mercy: ai_mode_29_grappled_struggle (0x80102404). Different rate: no trait tables (+36 / +37), no CPU
// level or losing-CPU factors; the health bands give 0.9 / 1.0 / 1.2 times a fixed 0.6, then x 1.2 for a
// skill under 700. The class kept is 3 (No Mercy's situation 6).
void ai_mode_16_grappled_struggle() {
    s16 health = g_ai_cur_block->self_health_p;  // own perceived health
    f32 rate;
    if (health >= 129)
        rate = 0.9f;
    else if (health < 65)
        rate = 1.2f;
    else
        rate = 1.0f;
    rate = (f32)((f64)rate * 0.6);
    s16 skill = g_ai_cur_block->skill;
    if (skill < 700)
        rate = (f32)((f64)rate * 1.2);
    if (chance_check((s16)(s32)((f32)skill * rate)))
        g_ai_cur_block->pressed = (btn::A | btn::B | btn::L | btn::R);  // A+B+L+R
    AiBlock *block = g_ai_cur_block;
    if (block->self_class == 3)
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AFFE0: AI mode 17: being whipped (own class 5): a roll on skill x the reflex rate
// (ai_struggle_rate) presses B (0x4000). Mode 0 once the class is not 5.
// No Mercy: ai_mode_30_whip_reverse (0x8010257C). No second 90% roll and no A / B choice (always B);
// afterwards always mode 0 (no running follow-up modes).
void ai_mode_17_whip_reverse() {
    f32 rate = ai_struggle_rate(g_ai_cur_block);
    if (chance_check((s16)(s32)((f32)g_ai_cur_block->skill * rate)))
        g_ai_cur_block->pressed = btn::B;  // B
    AiBlock *block = g_ai_cur_block;
    if (block->self_class == 5)
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B015C: AI mode 19: waiting and watching.
// No Mercy: ai_mode_32_wait (0x801028F0). Step 1 tests the CPU's own state (1 stand) instead of its class;
// while the wait runs it ends (mode 0) within 130 or when the opponent's state changed; when it runs out
// (counted below 0, not to 0) a CPU that may act, the opponent's state unchanged and more than 170 away,
// goes to mode 7 on a 20% roll, else mode 0. No opponent-state cases, no tag-team assist, no where-class or
// weapon tests, no running-attack call.
// - Step 0: the wait (block u16 +0x0E) rand % 28 + 8; step 1.
void ai_mode_19_wait() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        s16 roll = rand_pool_next();
        block = g_ai_cur_block;
        block->step = (s16)(block->step + 1);
        block->mode_timer = (u16)(roll % 28 + 8);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state != state::Standing) {  // not standing
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    block->mode_timer = (u16)(block->mode_timer - 1);
    if ((s16)block->mode_timer >= 0) {
        if ((f64)block->dist_p < 130.0 || block->opp_state_at_mode != g_ai_opp->state) {
            block->mode = ai_mode::Think;  // mode 0 (think)
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
        }
        return;
    }
    if (wrestler_may_act(g_ai_self)) {
        block = g_ai_cur_block;
        if (block->opp_state_at_mode == g_ai_opp->state && 170.0 < (f64)block->dist_p && chance_check(200)) {
            block = g_ai_cur_block;
            block->mode = ai_mode::RunAndStrike;  // mode 7 (a running attack)
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
            return;
        }
    }
    block = g_ai_cur_block;  // mode 0 (think)
    block->mode = ai_mode::Think;
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B0518: AI mode 21: climbing in, from the floor or the apron, toward the ring's centre.
// No Mercy: ai_mode_33_apron (0x80102C4C). Two steps only: no weapon drop, no corner variant (No Mercy 34),
// no climbing defence steps; the exit tests are the CPU's own state (1 stand, 0x61) and flags_lo bits.
// - Step 0: C-up (0x08) pressed and the d-pad toward the ring centre (angle_dir8_back of its position,
//   dir8 table 0x800E3CF0) held. Standing: in a tag match (type 0x200, not rule 0x40) a non-legal wrestler
//   (flags_lo 0x200 clear) on the apron (flags_lo 0x80) goes to mode 0; in 0x61 (climbing in) step 1; anything
//   else mode 0. Then (whatever happened) flags_lo 0x8000 gives mode 0.
// - Step 1: 50% C-up held; waits in 0x61, else mode 0.
void ai_mode_21_apron() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->pressed = btn::CUp;  // C-up
        Wrestler *self = g_ai_self;
        s16 dir = angle_dir8_back(vec_xz_angle(self->pos.x, self->pos.z));
        block = g_ai_cur_block;
        block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)dir);  // d-pad per dir8
        self = g_ai_self;
        s16 own_state = self->state;
        if (own_state == state::Standing) {  // stand
            // lhu of the upper halves of g_match_type (0x8007E280) and g_match_rules (0x8007F0A0).
            // The 64-bit flag tests mask the flags_hi half with 0.
            if (((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) && !((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16)) &&
                !(self->flags_lo & flags_lo::Legal) && (self->flags_lo & flags_lo::OnApron)) {
                block->mode = ai_mode::Think;  // mode 0 (think)
                block->step = 0;
                block->opp_state_at_mode = g_ai_opp->state;
                block->flags &= ~(u32)ai_flags::ModeBits;
            }
        } else if (own_state == state::ClimbOnto) {  // 0x61, climbing in
            block->step = (s16)(block->step + 1);
        } else {
            block->mode = ai_mode::Think;  // mode 0 (think)
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
        }
        // The original tests a 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
        if (!(g_ai_self->flags_lo & flags_lo::Out))
            return;
    } else if (step == 1) {
        if (chance_check(500))
            g_ai_cur_block->held = btn::CUp;  // C-up
        if (g_ai_self->state == state::ClimbOnto)  // 0x61, climbing in
            return;
    } else {
        return;
    }
    block = g_ai_cur_block;  // mode 0 (think)
    block->mode = ai_mode::Think;
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B06F0: AI mode 22: out of the ring or off the apron: C-up (0x08) pressed, the d-pad toward the opponent
// (dir8_to of the two point_120s, dir8 table 0x800E3CF0) held.
// No Mercy: ai_mode_35_drop_off_apron (0x80103120). Different: no over-the-top / count-out / opponent-in-
// ring give-ups; the d-pad points at the opponent instead of the CPU's side; the steps follow the CPU's own
// state (1, 0x60) instead of its class; no defence steps (2 / 3).
// - Step 0: waits standing, goes to step 1 in state 0x60 (getting out), else mode 0.
// - Step 1: holds C-up on a 50% roll and waits in 0x60, else mode 0.
void ai_mode_22_leave_ring() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->pressed = btn::CUp;  // C-up
        s32 dir = dir8_to(&g_ai_self->point_120, &g_ai_opp->point_120);
        u16 dpad = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);  // d-pad per dir8
        block = g_ai_cur_block;
        block->held = dpad;
        s16 own_state = g_ai_self->state;
        if (own_state == state::Standing)  // stand: wait
            return;
        if (own_state == state::DropDown) {  // 0x60, getting out
            block->step = (s16)(block->step + 1);
            return;
        }
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (step != 1)
        return;
    if (chance_check(500))
        g_ai_cur_block->held = btn::CUp;  // C-up
    if (g_ai_self->state == state::DropDown)  // 0x60, getting out
        return;
    block = g_ai_cur_block;  // mode 0 (think)
    block->mode = ai_mode::Think;
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B0C90: AI mode 27: walking up to the opponent.
// No Mercy: ai_mode_41_approach (0x80104024). Step 0 is the same plan (the outward test inlined: more than
// 100 from the centre with the outward direction within 768 of the direction to the opponent, two steps
// aside 50 / 50 either way), but both paths give 5-36 frames (No Mercy 7-38 for the second). Step 1: while
// the wait runs it needs the CPU standing (1) and the opponent's state unchanged; when the wait is over
// (below 0) an unchanged opponent state other than 1 gives, 40%, mode 7 beyond 170, else 15% a new plan
// (step 0), else mode 0. No taunt / TKO states, no where-class test, no running-attack call.
// - Step 0: the d-pad (block u16 +0x0A) and the wait (u16 +0x0E); step 1.
// - Step 1: holds the d-pad.
void ai_mode_27_approach() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        Vec3 centre;
        centre.x = 0.0f;
        centre.y = 0.0f;  // ? the original leaves y unset (sp+0x14); the callees read only x and z
        centre.z = 0.0f;
        s32 to_opp = dir8_to(&g_ai_self->point_120, &g_ai_opp->point_120);
        f32 from_centre = vec_xz_dist_angle(&centre, &g_ai_self->point_120, nullptr);
        bool aside = false;
        if (100.0 < (f64)from_centre) {
            s32 outward = dir8_to(&centre, &g_ai_self->point_120);
            s16 dir = (s16)to_opp;
            // 0x800E3D00: s32 angle per dir8.
            s32 outward_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)outward);
            s32 dir_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)dir);
            if (abs_i(angle_diff(outward_angle, dir_angle)) < 768) {
                s32 side = chance_check(500) ? 2 : -2;
                block = g_ai_cur_block;
                block->mode_buttons = mem_u16(A_DIR8_BUTTONS + 2u * (u32)((dir + side) & 7));  // d-pad per dir8
                aside = true;
            }
        }
        if (!aside) {
            s16 offset = 0;
            if (!(rand_pool_next() < 400)) {
                s16 roll = rand_pool_next();
                offset = (s16)(roll % 5 + 2);
            }
            block = g_ai_cur_block;
            // d-pad per dir8
            block->mode_buttons = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(((s32)(s16)to_opp + (s32)offset) & 7));
        }
        s16 roll = rand_pool_next();
        block = g_ai_cur_block;
        block->mode_timer = (u16)((roll & 0x1F) + 5);
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    block->mode_timer = (u16)(block->mode_timer - 1);
    block->held = block->mode_buttons;
    if ((s16)block->mode_timer >= 0) {
        if (g_ai_self->state != state::Standing || block->opp_state_at_mode != g_ai_opp->state) {
            block->mode = ai_mode::Think;  // mode 0 (think)
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
        }
        return;
    }
    s16 noted = block->opp_state_at_mode;
    if (noted == g_ai_opp->state && noted != state::Standing) {
        if (chance_check(400)) {
            block = g_ai_cur_block;
            if (170.0 < (f64)block->dist_p) {
                block->mode = ai_mode::RunAndStrike;  // mode 7 (a running attack)
                block->step = 0;
                block->opp_state_at_mode = g_ai_opp->state;
                block->flags &= ~(u32)ai_flags::ModeBits;
                return;
            }
        }
        if (chance_check(150)) {
            block = g_ai_cur_block;
            block->step = (s16)(block->step - 1);  // a new plan
            return;
        }
    }
    block = g_ai_cur_block;  // mode 0 (think)
    block->mode = ai_mode::Think;
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B1240: AI mode 30, backing off: runs away from the opponent (the dir8 from it to the CPU, turned
// a quarter either way when that would lead out past 100 from the ring's centre), C-down held with the
// d-pad, for 8-15 frames; then the whole d-pad pressed while running, until the run ends.
// No Mercy: ai_mode_45_back_off (0x80104648). Same idea (the direction away from the opponent, turned when it
// points outward), but: the outward test is the dir8 from the ring's centre (past 100 from it) within 768 of
// the away dir8, turned by 2 either way on chance_check(500); the d-pad is held with C-down (a run) once, in
// step 0, not held each frame; the timer is the block's u16 +0x0E, (rand & 7) + 8; step 1 only counts down
// (no state test) and then presses the whole d-pad (0x0F00); a new step 2 presses the d-pad again while
// running (state 3), waits in a rebound (4), and ends the mode otherwise.
// - Step 0: the dir8 from the opponent to the CPU (dir8_to, body points +0x6C); past 100 from
//   the centre with the outward dir8 within 768 of it: 2 either way; held = its d-pad | C-down; timer
//   (rand & 7) + 8; step 1.
// - Step 1: timer down; below 0: press the whole d-pad, step 2.
// - Step 2: running (3): press the whole d-pad; rebound (4): wait; else mode 0.
void ai_mode_30_run_away() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 1) {
        block->mode_timer = (u16)(block->mode_timer - 1);
        if ((s16)block->mode_timer >= 0)
            return;
        block->pressed = btn::DPad;  // the whole d-pad
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {  // run
            block->pressed = btn::DPad;  // the whole d-pad
            return;
        }
        if (own_state == state::RunningRopeRebound)  // run_rebound: wait
            return;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (step != 0)
        return;

    Vec3 centre;  // sp+16: the ring's centre: x and z 0 (y is not set by the original)
    centre.x = 0.0f;
    centre.y = 0.0f;  // not written by the original (stale stack); vec_xz_dist_angle reads only +0 / +8
    centre.z = 0.0f;
    s32 dir = dir8_to(&g_ai_opp->point_120, &g_ai_self->point_120);
    f32 from_centre = vec_xz_dist_angle(&centre, &g_ai_self->point_120, nullptr);
    if (100.0 < (f64)from_centre) {
        s32 out_dir = dir8_to(&centre, &g_ai_self->point_120);
        // 0x800E3D00: s32 angle per dir8.
        s32 out_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)out_dir);
        s32 dir_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)dir);
        if (abs_i(angle_diff(out_angle, dir_angle)) < 768)
            dir = (dir + (chance_check(500) ? 2 : -2)) & 7;
    }
    // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
    g_ai_cur_block->held = (u16)(mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir) | btn::CDown);  // d-pad + C-down
    s16 roll = rand_pool_next();
    block = g_ai_cur_block;
    block->mode_timer = (u16)((roll & 7) + 8);
    block->step = (s16)(block->step + 1);
}

// N64 0x800B19AC: AI mode 35, a running corner strike: C-down to start a run, then, running, at the run's step 2:
// against an opponent not in class 14 and on a skill roll, past 160 either the whole d-pad pressed or R
// held (chance_check(500)); otherwise B when the true distance (+0x3C) is under the slot's reach
// (0x800FAC08). A rebound goes on to step 2, which waits out the rebound and the move.
// No Mercy: ai_mode_51_running_strike (0x80104E18). Different code: no make-room step and no move pick (no
// ai_pick_strike_move, no weapon / rules test); step 0 just holds C-down; step 1 tests the CPU's own state
// (3 run, 4 rebound, else mode 0) instead of its situation class; the far branch (opponent class not 14,
// skill roll, perceived distance over 160) is taken before the reach test and moves on a step either way
// (d-pad pressed or R held); the near branch holds B (not the picked move's button) when +0x3C is under a
// per-slot f32 at 0x800FAC08 (64 bytes a slot) and moves on a step; a new step 2 waits through rebound (4)
// and states 6 / 7, presses the d-pad while running (3), else mode 0.
// - Step 0: hold C-down, step 1.
// - Step 1: rebound (4): step 2; not running (3): mode 0; running, its step 2: the far branch or the near
//   branch above (nothing when neither applies).
// - Step 2: rebound (4), 6, 7: wait; running (3): press the whole d-pad; else mode 0.
void ai_mode_35_running_corner_strike() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::CDown;  // C-down
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        s16 own_state = self->state;
        if (own_state == state::RunningRopeRebound) {  // run_rebound
            block->step = (s16)(step + 1);
            return;
        }
        if (own_state != state::Running) {  // not running
            block = g_ai_cur_block;  // mode 0 (think)
            block->mode = ai_mode::Think;
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
            return;
        }
        if (self->state_step != 2)
            return;
        if (block->opp_class != 14 && chance_check(block->skill)) {
            block = g_ai_cur_block;
            if (160.0 < (f64)block->dist_p) {
                if (chance_check(500))
                    g_ai_cur_block->pressed = btn::DPad;  // the whole d-pad
                else
                    g_ai_cur_block->held = btn::R;  // R
                block = g_ai_cur_block;
                block->step = (s16)(block->step + 1);
                return;
            }
        }
        // 0x800FAC08: A_AI_MOVE_REACH [slot][4].reach, the learnt corner-strike reach (f32, 64 bytes a slot).
        Wrestler *cpu = g_ai_self;
        block = g_ai_cur_block;
        if (block->dist < mem_f32(0x800FAC08u + 64u * (u32)(s32)(s8)cpu->slot)) {
            block->held = btn::B;  // B
            block->step = (s16)(block->step + 1);
        }
        return;
    }
    if (step != 2)
        return;
    s16 own_state = g_ai_self->state;
    if (own_state == state::RunningRopeRebound)  // run_rebound: wait
        return;
    if (own_state < state::RunningRopeRebound + 1) {
        if (own_state == state::Running) {  // run
            block->pressed = btn::DPad;  // the whole d-pad
            return;
        }
    } else if (own_state < state::RunningShoulderBlock + 1 && own_state >= state::RunningRButtonMove) {  // 6 / 7: wait
        return;
    }
    block = g_ai_cur_block;  // mode 0 (think)
    block->mode = ai_mode::Think;
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B1C3C: AI mode 37, struggling while dazed: a roll on skill x the mash rate
// (ai_struggle_rate); passing it, a skill x 1.25 roll picks the button by the opponent's class (10: A or
// L 50 / 50; 6, 17, 23: R; else B), B when it fails; the button goes into +0x0A and is pressed and held.
// Failing the first roll only holds +0x0A again. The mode ends unless the CPU is in state 45-47.
// No Mercy: ai_mode_53_react_dazed (0x80105134). Same shape, but: the rate is ai_struggle_rate with no
// x 1.2 boost (no level / opponent / health test); the second roll is skill x 1.25 (not 1.15); the classes
// are 10 (grappling), 6 / 17 / 23 (R) instead of 11 and 8 / 25 / 26; failing the first roll still holds the
// last button (+0x0A); the end test is the CPU's own state 45-47 instead of its situation 16-18, and comes
// after the buttons; no outside-the-ring timing test.
// - Roll skill x rate (f32, truncated to s16): pass: the button pick above, +0x0A = it, pressed = held =
//   +0x0A; fail: held = +0x0A.
// - State outside 45..47: mode 0.
void ai_mode_37_react_dazed() {
    f32 rate = ai_struggle_rate(g_ai_cur_block);
    if (chance_check((s16)(s32)((f32)g_ai_cur_block->skill * rate))) {
        u16 button;
        if (chance_check((s16)(s32)((f64)g_ai_cur_block->skill * 1.25))) {
            s16 opp_class = g_ai_cur_block->opp_class;
            if (opp_class == 10) {
                if (chance_check(500))
                    button = btn::A;  // A
                else
                    button = btn::L;  // L
            } else if (opp_class == 6 || opp_class == 17 || opp_class == 23) {
                button = btn::R;  // R
            } else {
                button = btn::B;  // B
            }
        } else {
            button = btn::B;  // B
        }
        g_ai_cur_block->mode_buttons = button;
        AiBlock *block = g_ai_cur_block;
        block->pressed = block->mode_buttons;
        block->held = block->mode_buttons;
    } else {
        AiBlock *block = g_ai_cur_block;
        block->held = block->mode_buttons;  // keep holding the last button
    }
    s16 own_state = g_ai_self->state;
    if (own_state < state::KnockedBack + 1 && own_state >= state::Dazed)  // 45-47: still dazed
        return;
    AiBlock *block = g_ai_cur_block;  // mode 0 (think)
    block->mode = ai_mode::Think;
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B2934: AI mode 43, a strike at a runner coming toward the CPU.
// No Mercy: ai_mode_59_strike_facing (0x80105AD0). Same test, but:
// - No step switch (no step-1 wait for the strike: every call is the standing test, and anything but
//   standing (state 1) ends the mode).
// - The reach is a per-slot table at 0x800FAC20 / 0x800FAC24 (64 bytes a slot) instead of the list
//   block's +0x50 / +0x54.
// - B is held and the step counted up as there, but no step reads the count.
// - The end test is the opponent's class not 5 (not situations 2 / 3).
// The mode:
// - Not standing: ends the mode.
// - Standing, when the facings differ by more than 1024 and the perceived distance is under the slot's
//   reach (an f32 at 0x800FAC20 plus an s16 at 0x800FAC24 x 10, 64 bytes a slot): holds B and counts the
//   step on.
// - The opponent leaving class 5 ends it.
void ai_mode_43_strike_facing() {
    if (g_ai_self->state != state::Standing) {  // not standing
        AiBlock *b = g_ai_cur_block;  // mode 0 (think)
        b->mode = ai_mode::Think;
        b->step = 0;
        b->opp_state_at_mode = g_ai_opp->state;
        b->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (abs_i(angle_diff(g_ai_self->facing, g_ai_opp->facing)) >= 1025) {
        s32 slot = (s8)g_ai_self->slot;
        // 0x800FAC20 / 0x800FAC24: per-slot reach (f32) and an s16 added x 10, 64 bytes a slot.
        f64 extra_reach = (f64)mem_s16(0x800FAC24u + 64u * (u32)slot) * 10.0;
        f32 reach = (f32)((f64)mem_f32(0x800FAC20u + 64u * (u32)slot) + extra_reach);
        AiBlock *b = g_ai_cur_block;
        if (b->dist_p < reach) {
            b->held = btn::B;  // B
            b->step = (s16)(b->step + 1);
        }
    }
    AiBlock *b = g_ai_cur_block;
    if (b->opp_class == 5)
        return;
    b->mode = ai_mode::Think;  // mode 0 (think)
    b->step = 0;
    b->opp_state_at_mode = g_ai_opp->state;
    b->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800CE748: not an AI mode: the grapple contact test.
// No Mercy: grapple_attempt_target (0x80126384). Same window and grab test (90, 227), and the same floor (45) and
// apron (35) reaches; the plain reach differs, and No Mercy adds a running one. Called by
// state_44_grapple_attempt_body.
// - Inside the move's active window (anim_player +8 to +9), returns the first candidate of
//   hit_candidates(w, 0) the grappler reaches, as its slot, or -1.
// - grapple_flags 0x04: each candidate whose body point (+0x6C) is within 90 of the grappler's, at an angle
//   within 227 of the grappler's facing.
// - Otherwise, per candidate: grappler on the floor (flags_lo 0x100) at one in the ring (0x40): joints 17 /
//   19 (+0x16C / +0x18C) within 45 of its body point; else grapple_flags 0x10: joints 17 / 18 (+0x16C / +0x17C)
//   within 35; else grapple_hand_reach (the midpoint of joints 9 and 17 against its radii).
s8 grapple_attempt_target(Wrestler *w) {
    if (w->anim_frame < w->anim_player[8])  // +0x370
        return -1;
    if (w->anim_player[9] < w->anim_frame)  // +0x371
        return -1;
    s8 targets[4];  // sp+16: hit_candidates writes four entries (-1 when unused; at most three used)
    hit_candidates(w, 0, targets);
    s16 i = 0;
    if (w->grapple_flags & grapple_flags::Grab) {
        if (targets[0] == -1)
            return -1;
        do {
            s8 candidate = targets[i];
            // The original does not check the slot.
            if ((u32)candidate >= 4) RV_UNDECOMPILED("grapple contact: candidate slot out of range");
            struct {
                Vec3 offset;
                s32 angle;  // sp+68: the angle from the grappler to the candidate
            } toward;       // sp+56
            if (point_in_reach(&w->point_120, &g_wrestlers[candidate].point_120, 90.0f, &toward)) {
                if (abs_i(angle_diff(w->facing, toward.angle)) < 227)
                    return candidate;
            }
            i = (s16)(i + 1);
            // The original reads on until a -1 with no bound; unreachable: hit_candidates fills at most
            // three (never the grappler's own slot) and leaves the rest -1.
            if (i >= 4) RV_UNDECOMPILED("grapple contact: no -1 in the four candidates");
        } while (targets[i] != -1);
        return -1;
    }

    // The original first copies joints 9 and 17 (+0xEC / +0x16C) into the two points; every path that
    // uses the points copies them again first.
    Vec4 point_a = w->joints[7];   // sp+24
    Vec4 point_b = w->joints[15];  // sp+40
    if (targets[0] == -1)
        return -1;
    do {
        s8 candidate = targets[i];
        // The original does not check the slot.
        if ((u32)candidate >= 4) RV_UNDECOMPILED("grapple contact: candidate slot out of range");
        f32 reach;
        // flags_hi is tested with a mask of 0: only flags_lo counts.
        if ((w->flags_lo & flags_lo::OnFloor) && (g_wrestlers[candidate].flags_lo & flags_lo::InRing)) {
            // On the floor, at one in the ring: joints 17 and 19.
            point_a = w->joints[15];
            point_b = w->joints[17];
            reach = 45.0f;
        } else if (w->grapple_flags & grapple_flags::FromApron) {
            // Joints 17 and 18.
            point_a = w->joints[15];
            point_b = w->joints[16];
            reach = 35.0f;
        } else {
            if (grapple_hand_reach(w, &g_wrestlers[candidate]))
                return candidate;
            i = (s16)(i + 1);
            if (i >= 4) RV_UNDECOMPILED("grapple contact: no -1 in the four candidates");
            continue;
        }
        Vec3 *body = &g_wrestlers[candidate].point_120;
        if (point_in_reach((const Vec3 *)&point_a, body, reach, nullptr))
            return candidate;
        if (point_in_reach((const Vec3 *)&point_b, body, reach, nullptr))
            return candidate;
        i = (s16)(i + 1);
        // The original reads on until a -1 with no bound; unreachable (at most three candidates).
        if (i >= 4) RV_UNDECOMPILED("grapple contact: no -1 in the four candidates");
    } while (targets[i] != -1);
    return -1;
}

// N64 0x800AA290: the CPU's decision while standing (block flags 0x1110000 / 0x20000, ai_update): climb in,
// the special checks, the tag-match cases, then by the opponent's class and the distance.
// - ai_maybe_climb_in, ai_try_switch_target, ai_check_target_tag: done when one acts.
// - Self flags_lo 0x80 in a tag match (type 0x200, not rule 0x40) and not flags_lo 0x200: mode 44.
// - ai_wants_tag_out: mode 45.
// - Self flags_lo 0x80 and a 200 roll: mode 21 on an 800 roll, else 22.
// - Opponent class 17: ai_vs_turnbuckle; 14: ai_vs_cornered; 23 with a skill roll: mode 61.
// - Tag match, not flags_lo 0x200, partner_flags[0] 0x6000: with 0x2000, the opponent without flags_hi
//   0x4000 gives mode 7, else the CPU targets the opponent's partner (19 if that is the opponent, else 7);
//   with 0x4000 only, the opponent with flags_hi 0x2000 gives mode 3 within 90 (+0x3C) else 49, else the
//   CPU targets the opponent's partner (19 if that is the opponent, else 49).
// - ai_try_approach: done when it acts.
// - Within 170: by the opponent's class (6 .. 13) a decision function or a skill roll; else mode 19 /
//   the table 0x800E3378 / mode 27.
// - Farther: skill roll with the opponent in state 7: ai_vs_attacker (no return); then mode 19 / 25 with
//   the opponent flags_hi 0x10, else rolls by the CPU's build (header +0x18) for mode 30 or 7, else the
//   table 0x800E339C.
// No Mercy: ai_decide_in_ring (0x800F1740). Medium confidence.
void ai_decide_in_ring() {
    if (ai_maybe_climb_in())
        return;
    if (ai_try_switch_target())
        return;
    if (ai_check_target_tag())
        return;
    Wrestler *self = g_ai_self;
    // The 64-bit flag tests mask the high word with 0: only flags_lo counts.
    if (self->flags_lo & flags_lo::OnApron) {
        // g_match_type / g_match_rules are read as their upper halfwords (lhu)
        if (((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) && !((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16)) &&
            !(self->flags_lo & flags_lo::Legal)) {
            ai_set_mode(ai_mode::WalkRandomlyByZone);
            return;
        }
    }
    if ((u8)ai_wants_tag_out(g_ai_self)) {
        ai_set_mode(ai_mode::WalkToPartnerAndTag);
        return;
    }
    if ((g_ai_self->flags_lo & flags_lo::OnApron) && chance_check(200)) {
        if (chance_check(800))
            ai_set_mode(ai_mode::HeadForRing);
        else
            ai_set_mode(ai_mode::DropOffApron);
        return;
    }
    AiBlock *block = g_ai_cur_block;
    s16 opp_class = block->opp_class;
    if (opp_class == 17) {
        ai_vs_turnbuckle();
        return;
    }
    if (opp_class == 14) {
        ai_vs_cornered();
        return;
    }
    if (opp_class == 23 && chance_check(block->skill)) {
        ai_set_mode(ai_mode::CircleThenBlock);
        return;
    }
    if (((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) && !((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16))) {
        self = g_ai_self;
        if (!(self->flags_lo & flags_lo::Legal) && (self->partner_flags[0] & flags_hi::InHold)) {
            if (self->partner_flags[0] & flags_hi::Holding) {
                Wrestler *opp = g_ai_opp;
                if (!(opp->flags_hi & flags_hi::Held)) {
                    ai_set_mode(ai_mode::RunAndStrike);
                    return;
                }
                self->opponent = opp->partner;
                if (g_ai_self->opponent == (s8)g_ai_opp->slot) {
                    ai_set_mode(ai_mode::WaitAndWatch);
                    return;
                }
                ai_set_mode(ai_mode::RunAndStrike);
                return;
            }
            Wrestler *opp = g_ai_opp;
            if (opp->flags_hi & flags_hi::Holding) {
                if ((f64)g_ai_cur_block->dist < 90.0) {
                    ai_set_mode(ai_mode::StrikeThenReact);
                    return;
                }
                ai_set_mode(ai_mode::RunInDirection);
                return;
            }
            self->opponent = opp->partner;
            if (g_ai_self->opponent == (s8)g_ai_opp->slot) {
                ai_set_mode(ai_mode::WaitAndWatch);
                return;
            }
            ai_set_mode(ai_mode::RunInDirection);
            return;
        }
    }
    if (ai_try_approach())
        return;
    block = g_ai_cur_block;
    if ((f64)block->dist_p < 170.0) {
        switch ((s16)((u16)block->opp_class - 6)) {  // jump table 0x800E4D78 (unsigned index < 8)
            case 2:  // class 8
                ai_vs_downed();
                return;
            case 3:  // class 9
            case 7:  // class 13
                ai_vs_dazed();
                return;
            case 5:  // class 11
                ai_decide_mid();
                return;
            case 6:  // class 12
                ai_decide_close();
                return;
            case 0:  // class 6
            case 4: {  // class 10
                block = g_ai_cur_block;
                s16 chance = block->skill;  // lhu, used as s16
                if (block->opp_class == 10) {
                    if (g_ai_opp->grapple_flags & grapple_flags::Strong)
                        chance = (s16)(s32)(f64)(s32)chance;  // cvt.d.w then trunc.w.d
                    else
                        chance = (s16)(s32)((f64)(s32)chance * 0.5);
                }
                if (chance_check(chance)) {
                    if (g_ai_cur_block->opp_class == 10)
                        ai_vs_grappler();
                    else
                        ai_vs_attacker();
                    return;
                }
                if (chance_check(g_ai_cur_block->skill)) {
                    ai_pick_mode_weighted(0x800E3378);
                    return;
                }
                ai_set_mode(ai_mode::WalkTowardOpponent);
                return;
            }
            default:  // class 7, or outside 6 .. 13
                if (g_ai_opp->flags_hi & flags_hi::Busy) {
                    ai_set_mode(ai_mode::WaitAndWatch);
                    return;
                }
                if (chance_check((s16)(g_ai_cur_block->skill / 2))) {  // signed halving, toward zero
                    ai_pick_mode_weighted(0x800E3378);
                    return;
                }
                ai_set_mode(ai_mode::WalkTowardOpponent);
                return;
        }
    }
    if (chance_check(block->skill) && g_ai_opp->state == state::RunningShoulderBlock)
        ai_vs_attacker();  // the original goes on afterwards
    if (g_ai_opp->flags_hi & flags_hi::Busy) {
        if (chance_check(300))
            ai_set_mode(ai_mode::WaitAndWatch);
        else
            ai_set_mode(ai_mode::HeadForOpponent);
        return;
    }
    if (chance_check(100)) {
        s8 build = mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class));  // header byte +0x18, a size class
        s8 build_third = (s8)(build / 3);
        // 0x800E33CC: s16 chance per build third
        if (chance_check(mem_s16(0x800E33CC + 2 * (s32)build_third))) {
            ai_set_mode(ai_mode::RunAwayFromOpponent);
            return;
        }
    }
    if (chance_check(g_ai_cur_block->skill) && chance_check(250)) {
        s8 build = mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class));
        s8 build_third = (s8)(build / 3);
        // 0x800E33D4: s16 chance per build third
        if (chance_check(mem_s16(0x800E33D4 + 2 * (s32)build_third))) {
            ai_set_mode(ai_mode::RunAndStrike);
            return;
        }
    }
    ai_pick_mode_weighted(0x800E339C);
}

// N64 0x800AA9A0: CPU AI with the opponent on the floor: the early checks (ai_try_switch_target,
// ai_check_target_tag, ai_try_corner_climb), then mode 46 by the opponent's class, the perceived opponent escape
// and the distance, else a mode from a table.
// - Any early check that acts ends the decision.
// - Count-outs on (option byte 0x8007EF2C) with fewer than 4 counts left (0x800FACE8): table 0x800E3400.
// - With attrs +0x3C bits 0x1800: opponent class 9, perceived opponent escape 61 or more and a 400 chance:
//   mode 46 when the distance is over 280 (attrs +0x3C 0x800) or 490. Then opponent class 1 and a 200 chance:
//   the same distance test for mode 46.
// - Otherwise table 0x800E33DC.
// No Mercy: ai_decide_ring_vs_floor (0x800F2BBC). Medium confidence.
void ai_vs_floor() {
    if (ai_try_switch_target())
        return;
    if (ai_check_target_tag())
        return;
    if (ai_try_corner_climb())
        return;
    // Count-out option on and the count-out count (counts left) under 4.
    if (mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s8(A_COUNTOUT_LEFT) < 4) {
        ai_pick_mode_weighted(0x800E3400);
        return;
    }
    // The original tests the attrs 64-bit flags pair (+0x38 / +0x3C) with a high-word mask of 0.
    if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & 0x1800) {
        AiBlock *b = g_ai_cur_block;
        if (b->opp_class == 9 && b->opp_escape_p >= 61 && chance_check(400)) {
            f32 limit;
            if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & 0x800)
                limit = 280.0f;
            else
                limit = 490.0f;
            if (limit < g_ai_cur_block->dist_p) {
                ai_set_mode(ai_mode::GoOutsideToOpponent);
                return;
            }
        }
        if (g_ai_cur_block->opp_class == 1 && chance_check(200)) {
            f32 limit;
            if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & 0x800)
                limit = 280.0f;
            else
                limit = 490.0f;
            if (limit < g_ai_cur_block->dist_p) {
                ai_set_mode(ai_mode::GoOutsideToOpponent);
                return;
            }
        }
    }
    ai_pick_mode_weighted(0x800E33DC);
}

// N64 0x800AABA0: CPU AI on the apron with the opponent on the floor: the early checks (ai_try_switch_target,
// ai_check_target_tag, ai_try_corner_climb), else mode 21 (back into the ring).
// No Mercy: ai_decide_apron_vs_floor (0x800F312C). Medium confidence.
void ai_vs_apron_to_floor() {
    if (ai_try_switch_target())
        return;
    if (ai_check_target_tag())
        return;
    if (ai_try_corner_climb())
        return;
    ai_set_mode(ai_mode::HeadForRing);
}

// N64 0x800AABF8: the CPU's decision for block flag 0x80000 (ai_update): the special checks, a tag partner
// in trouble, then by the distance and the opponent's class.
// - ai_try_switch_target, ai_check_target_tag: done when one acts.
// - Tag match (type 0x200, not rule 0x40), not flags_lo 0x200, partner_flags[0] 0x6000: with the fourth
//   record's +0x02 at -1, partner_flags[0] 0x4000 and the partner (0x800FAF80) below 64 health: mode 21;
//   otherwise the partner or the partner's opponent (0x800FADDC) below 64: mode 21.
// - Within 160: by the opponent's class: 2 / 6 / 10 a skill roll for mode 4 else 19; 8 / 9 the tag table
//   0x800E3418 in a tag match, else ai_try_corner_climb, then mode 48 on a 500 roll with trait 0x2000000, else
//   21; others the table 0x800E3430.
// - Farther: the tag table in a tag match; else ai_try_corner_climb; without trait 0x2000000 or at 300 or more
//   mode 21; classes 6 and 8 .. 12 roll 500 for 48 else 21; others mode 21 with the opponent flags_hi
//   0x10, else the 500 roll.
// No Mercy: ai_decide_apron_vs_ring (0x800F356C). Medium confidence.
void ai_decide_apron_vs_ring() {
    if (ai_try_switch_target())
        return;
    if (ai_check_target_tag())
        return;
    if (((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) && !((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16))) {
        Wrestler *self = g_ai_self;
        if (!(self->flags_lo & flags_lo::Legal) && (self->partner_flags[0] & flags_hi::InHold)) {
            // 0x800FAF80: the partner's record, 0x800FADDC: the partner's opponent's (N64 pointers, ai_update)
            if (g_wrestlers[3].roster_id == -1) {  // 0x800FA822, lh
                if (self->partner_flags[0] & flags_hi::Held) {
                    if (wrestler_from_ptr(mem_u32(A_AI_PARTNER))->health < 64) {
                        ai_set_mode(ai_mode::HeadForRing);
                        return;
                    }
                }
            } else {
                if (wrestler_from_ptr(mem_u32(A_AI_PARTNER))->health < 64) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
                if (wrestler_from_ptr(mem_u32(A_AI_PARTNER_OPP))->health < 64) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
            }
        }
    }
    AiBlock *block = g_ai_cur_block;
    s16 mode;
    if ((f64)block->dist_p < 160.0) {
        switch ((s16)((u16)block->opp_class - 2)) {  // jump table 0x800E4DA8 (unsigned index < 9)
            case 0:  // class 2
            case 4:  // class 6
            case 8:  // class 10
                mode = chance_check(g_ai_cur_block->skill) ? ai_mode::ShortBlockHold : ai_mode::WaitAndWatch;
                break;
            case 6:  // class 8
            case 7:  // class 9
                if (((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) && !((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16)) &&
                    !(g_ai_self->flags_lo & flags_lo::Legal)) {
                    ai_pick_mode_weighted(0x800E3418);
                    return;
                }
                if (ai_try_corner_climb())
                    return;
                if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & 0x2000000)) {  // trait low word (high masked with 0)
                    mode = ai_mode::HeadForRing;
                    break;
                }
                mode = chance_check(500) ? ai_mode::WalkToEdgeAndDive : ai_mode::HeadForRing;
                break;
            default:
                ai_pick_mode_weighted(0x800E3430);
                return;
        }
        ai_set_mode(mode);
        return;
    }
    if (((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) && !((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16)) &&
        !(g_ai_self->flags_lo & flags_lo::Legal)) {
        ai_pick_mode_weighted(0x800E3418);
        return;
    }
    if (ai_try_corner_climb())
        return;
    if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & 0x2000000)) {  // trait low word (high masked with 0)
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    block = g_ai_cur_block;
    if (!((f64)block->dist_p < 300.0)) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    s16 opp_class = block->opp_class;
    if (opp_class == 6 || (opp_class >= 8 && opp_class < 13)) {
        mode = chance_check(500) ? ai_mode::WalkToEdgeAndDive : ai_mode::HeadForRing;
    } else if (g_ai_opp->flags_hi & flags_hi::Busy) {
        mode = ai_mode::HeadForRing;
    } else {
        mode = chance_check(500) ? ai_mode::WalkToEdgeAndDive : ai_mode::HeadForRing;
    }
    ai_set_mode(mode);
}

// N64 0x800AAFF4: the CPU's decision for block flags 0x400000 / 0x800000 (ai_update): climb in, the special
// checks, a skill roll for mode 61 against an opponent of class 17 / 23, then a mode table by whether
// both are in the same ring zone and the distance.
// - Different zones (+0x1E / +0x2C): table 0x800E3480.
// - Same zone: farther than 160 table 0x800E3448, else 0x800E3468.
// No Mercy: ai_decide_floor_vs_ring (0x800F4164). Medium confidence.
void ai_decide_floor_vs_ring() {
    if (ai_maybe_climb_in())
        return;
    if (ai_try_switch_target())
        return;
    if (ai_check_target_tag())
        return;
    AiBlock *block = g_ai_cur_block;
    s16 opp_class = block->opp_class;
    if (opp_class == 0x11 || opp_class == 0x17) {
        if (chance_check(block->skill)) {
            ai_set_mode(ai_mode::CircleThenBlock);
            return;
        }
        block = g_ai_cur_block;
    }
    if (block->self_zone != block->opp_zone) {
        ai_pick_mode_weighted(0x800E3480);
        return;
    }
    if (160.0 < (f64)block->dist_p)
        ai_pick_mode_weighted(0x800E3448);
    else
        ai_pick_mode_weighted(0x800E3468);
}

// N64 0x800AB0E8: CPU AI on the floor (flags_lo 0x100, not 0x8000): with a chance of 200 x (6 - counts
// left) when count-outs are on (none at 6 or more left), or 20 when they are off, switches to mode 21 and
// returns 1; else 0.
// No Mercy: ai_decide_floor_timeout (0x800F6154). Medium confidence.
u8 ai_maybe_climb_in() {
    Wrestler *self = g_ai_self;
    // The original tests the 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (!(self->flags_lo & flags_lo::OnFloor))  // not on the floor
        return 0;
    if (self->flags_lo & flags_lo::Out)
        return 0;
    s16 chance = 20;
    if (mem_s8(A_COUNTOUT_OPTION) != countout::Off) {  // count-out option on
        s32 left = mem_s8(A_COUNTOUT_LEFT);  // count-out counts left
        if (left >= 6)
            return 0;
        chance = (s16)((6 - left) * 200);
    }
    if (!chance_check(chance))
        return 0;
    ai_set_mode(ai_mode::HeadForRing);
    return 1;
}

// N64 0x800AB1B0: CPU AI: with a 200 chance, decides whether to press (block pressed = 1).
// - Singles (match type 0x100): press unless the opponent has flags_lo 0x200.
// - Other matches: press when either the CPU or its opponent has flags_lo 0x8000, or the opponent is
//   farther than 180.
// - Returns 1 when it pressed.
// No Mercy: ai_focus_switch_check (0x800F4BAC). Medium confidence.
u8 ai_try_switch_target() {
    if (!chance_check(200))
        return 0;
    if ((u16)(g_match_type >> 16) & (match_type::Singles >> 16)) {  // lhu of the high half: singles
        // flags_hi & 0 / flags_lo & 0x200: the 64-bit flag pair tested as two words.
        if (g_ai_opp->flags_lo & flags_lo::Legal)
            return 0;
    } else {
        // flags_hi & 0 / flags_lo & 0x8000, self then opponent.
        if (!(g_ai_self->flags_lo & flags_lo::Out) && !(g_ai_opp->flags_lo & flags_lo::Out)) {
            if (!(180.0 < (f64)g_ai_cur_block->dist_p))
                return 0;
        }
    }
    g_ai_cur_block->pressed = btn::CRight;
    return 1;
}

// N64 0x800AB2B4: CPU AI in a tag match (match type bit 0x02000000, not rule 0x00400000): presses
// C-right (block +0x08 = 1, switch the opponent) and returns 1 when its target (+0x353) is the wrong
// one by the 0x200 (legal), 0x80 (apron) and 0x40 (ring) bits, as below; else 0.
// - Self on the apron (0x80) without 0x200: target without 0x200 and on the apron -> act.
// - Then self in the ring (0x40) with 0x200: target without 0x200 and not in the ring -> act.
// No Mercy: ai_tag_help_check (0x800F51E4). Medium confidence.
u8 ai_check_target_tag() {
    // lhu of the upper halves of g_match_type (0x8007E280) and g_match_rules (0x8007F0A0).
    if (!((u16)(g_match_type >> 16) & (u16)(match_type::Tag >> 16)))
        return 0;
    if ((u16)(g_match_rules >> 16) & (u16)(match_rules::NoTag >> 16))
        return 0;
    Wrestler *self = g_ai_self;
    // The original tests each 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (self->flags_lo & flags_lo::OnApron) {
        if (!(self->flags_lo & flags_lo::Legal)) {
            s8 target_slot = self->opponent;  // +0x353, lb
            // the original does not check
            if ((u32)target_slot >= 4) RV_UNDECOMPILED("ai_check_target_tag: target slot out of range");
            Wrestler *target = &g_wrestlers[target_slot];
            if (!(target->flags_lo & flags_lo::Legal) && (target->flags_lo & flags_lo::OnApron)) {
                g_ai_cur_block->pressed = btn::CRight;  // switch the opponent
                return 1;
            }
        }
        self = g_ai_self;
    }
    if (!(self->flags_lo & flags_lo::InRing))
        return 0;
    if (!(self->flags_lo & flags_lo::Legal))
        return 0;
    s8 target_slot = self->opponent;  // +0x353, lb
    // the original does not check
    if ((u32)target_slot >= 4) RV_UNDECOMPILED("ai_check_target_tag: target slot out of range");
    Wrestler *target = &g_wrestlers[target_slot];
    if (target->flags_lo & flags_lo::Legal)
        return 0;
    if (target->flags_lo & flags_lo::InRing)
        return 0;
    g_ai_cur_block->pressed = btn::CRight;  // switch the opponent
    return 1;
}

// N64 0x800AB43C: CPU AI: may switch to mode 47.
// - Not with flags_lo 0x100.
// - A per-attribute-class pair of s16 tables (class = header byte +24 / 3) gives a threshold the block's
//   opp_escape_p must exceed (0x800E34A0) and a chance (0x800E3498).
// - Then flags_lo 0x80000 or header trait bit 0x20000 (+0x3C) sets the mode at once; otherwise it takes a
//   further 100 chance.
// - Returns 1 when it set the mode.
// No Mercy: ai_try_corner_climb (0x800F6524). Medium confidence.
u8 ai_try_corner_climb() {
    Wrestler *self = g_ai_self;
    // flags_hi & 0 / flags_lo & 0x100.
    if (self->flags_lo & flags_lo::OnFloor)
        return 0;
    // The class: the attrs header's byte +24 (s8), divided by 3 (signed, toward zero), as s8; the tables
    // are indexed by it unchecked (s16 each).
    s8 build_class = (s8)((s32)(s8)mem_u8(self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
    u32 offset = (u32)((s32)build_class * 2);
    if (!(mem_s16(0x800E34A0u + offset) < g_ai_cur_block->opp_escape_p))
        return 0;
    if (!chance_check(mem_s16(0x800E3498u + offset)))
        return 0;
    self = g_ai_self;
    // flags_hi & 0 / flags_lo & 0x80000; then the header's trait words (+0x38 masked with 0, +0x3C & 0x20000).
    if (!(self->flags_lo & flags_lo::FinisherMode) && !(mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & 0x20000)) {
        if (!chance_check(100))
            return 0;
    }
    ai_set_mode(ai_mode::RunToCornerAndClimb);  // ai_mode_47_run_to_corner_and_climb
    return 1;
}

// N64 0x800AB560: CPU AI against a grappling opponent: a mode from a table by the distance; close in,
// with a chance of skill x 1.3, table 0x800E351C when the opponent is in state 68 with grapple_flags 0x2.
// - Distance over 200: table 0x800E34A8; over 160: 0x800E34CC.
// - Else the chance (s16)(skill x 1.3, f64, truncated), then state 68 and grapple_flags 0x2: 0x800E351C;
//   otherwise 0x800E3504.
// No Mercy: ai_decide_close (0x800F6D30). Medium confidence.
void ai_vs_grappler() {
    AiBlock *b = g_ai_cur_block;
    f64 distance = (f64)b->dist_p;
    u32 table;
    if (200.0 < distance) {
        table = 0x800E34A8;
    } else if (160.0 < distance) {
        table = 0x800E34CC;
    } else {
        s16 chance = (s16)(s32)((f64)(s32)b->skill * 1.3);
        if (chance_check(chance) && g_ai_opp->state == state::GrappleAttempt && (g_ai_opp->grapple_flags & grapple_flags::Strong))
            table = 0x800E351C;
        else
            table = 0x800E3504;
    }
    ai_pick_mode_weighted(table);
}

// N64 0x800AB64C: CPU AI: reacts to an attacking opponent.
// - Farther than 200 from the opponent: picks a mode from the list at 0x800E3548.
// - Otherwise blocks: chance = skill * 0.3 + 3 * self_spirit_p, x1.15 when the opponent is in state 31, x1.2 in
//   state 7; on that chance mode 32 (timed block) if self_health_p < 210, else mode 31 (block).
// No Mercy: ai_decide_opponent_focused (0x800F6FA4). Medium confidence.
void ai_vs_attacker() {
    AiBlock *block = g_ai_cur_block;
    if (200.0 < (f64)block->dist_p) {
        ai_pick_mode_weighted(0x800E3548u);
        return;
    }
    s32 chance = (s32)((f64)block->skill * 0.3) + block->self_spirit_p * 3;  // trunc.w.d
    s16 opp_state = g_ai_opp->state;
    if (opp_state == state::StrongStrike)
        chance = (s32)((f64)(s16)chance * 1.15);
    if (opp_state == state::RunningShoulderBlock)
        chance = (s32)((f64)(s16)chance * 1.2);
    s16 mode = ai_mode::HoldBlock;  // block
    if (chance_check((s16)chance)) {
        if (g_ai_cur_block->self_health_p < 210)
            mode = ai_mode::BlockDive;  // timed block
    }
    ai_set_mode(mode);
}

// N64 0x800AB780: CPU AI against a downed opponent (class 8).
// - flags_lo 0x40000 (SPECIAL): mode 34 (taunt).
// - Perceived opponent escape 81 or more: chance 40 x (the opponent slot's s16 at 0x800FAF50 / 3 + 1);
//   on success mode 34.
// - ai_pick_favourite; then mode 33 when +0x58 (body distance + 90) is under +0x3C (true distance).
// - flags_lo 0x80000: mode 13 when the perceived opponent spirit is under 10 and a 500 chance hits, else 10.
// - ai_try_pin, ai_pick_favourite, ai_try_corner_climb; last a table by a skill chance (0x800E3574 on
//   success, 0x800E3594 otherwise).
// No Mercy: ai_decide_vs_opponent_down (0x800F89D0). Medium confidence.
void ai_vs_downed() {
    // The original tests each 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (g_ai_self->flags_lo & flags_lo::Special) {
        ai_set_mode(ai_mode::TauntAtOpponent);
        return;
    }
    if (g_ai_cur_block->opp_escape_p >= 81) {  // perceived opponent escape
        // s16 per slot at 0x800FAF50 (No Mercy's last_damage), read lhu, by the opponent's slot (lb).
        s16 heat = (s16)mem_u16(A_LAST_HEALTH_CHANGE + (u32)((s32)(s8)g_ai_opp->slot * 2));
        s16 third = (s16)(heat / 3);
        if (chance_check((s16)((third + 1) * 40))) {
            ai_set_mode(ai_mode::TauntAtOpponent);
            return;
        }
    }
    if (ai_pick_favourite())
        return;
    AiBlock *b = g_ai_cur_block;
    if (b->body_dist < b->dist) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if (g_ai_self->flags_lo & flags_lo::FinisherMode) {
        if (b->opp_spirit_p < 10 && chance_check(500))  // perceived opponent spirit
            ai_set_mode(ai_mode::Grapple);
        else
            ai_set_mode(ai_mode::PickUpDownedOpponent);
        return;
    }
    if (ai_try_pin())
        return;
    if (ai_pick_favourite())
        return;
    if (ai_try_corner_climb())
        return;
    u32 table;
    if (chance_check(g_ai_cur_block->skill))
        table = 0x800E3574;
    else
        table = 0x800E3594;
    ai_pick_mode_weighted(table);
}

// N64 0x800AB96C: CPU AI: chooses the next mode.
// - flags_lo 0x40000: mode 34 (taunt hold). Otherwise, without flags_lo 0x80000 and with opp_escape_p >= 121, mode
//   34 on a chance of 40 * (the opponent's per-slot s16 at 0x800FAF50 / 3 + 1).
// - ai_try_corner_climb may set mode 47 and end here.
// - Farther than 200: on a skill chance and the class chance (0x800E35D8), mode 7 (a running attack).
// - Opponent class 13: mode 39 (a long wait). dist > 130: mode 33.
// - flags_lo 0x80000: mode 2. Otherwise, failing a skill chance, a pick from the list at 0x800E35B4;
//   passing it, mode 2 on 750 (opp_health_p < 40) or 500, else mode 6 on 500, else mode 3 on 500, else mode 1.
// No Mercy: ai_decide_vs_lying (0x800F9E40). Medium confidence.
void ai_vs_dazed() {
    u32 self_flags = g_ai_self->flags_lo;  // flags_hi is read and masked with 0 for both tests
    bool taunt = false;
    if (self_flags & flags_lo::Special) {
        taunt = true;
    } else if (!(self_flags & flags_lo::FinisherMode) && !(g_ai_cur_block->opp_escape_p < 121)) {
        // s16 per slot at 0x800FAF50 (the last health change, by p2 decomps); the slot is not checked.
        s16 last_change = (s16)mem_u16(A_LAST_HEALTH_CHANGE + (u32)((s32)(s8)g_ai_opp->slot * 2));
        s16 third = (s16)(last_change / 3);
        s32 factor = (s32)third + 1;
        if (chance_check((s16)((factor * 5) << 3)))
            taunt = true;
    }
    if (taunt) {
        ai_set_mode(ai_mode::TauntAtOpponent);  // taunt hold
        return;
    }
    if (ai_try_corner_climb())
        return;
    AiBlock *block = g_ai_cur_block;
    if (200.0 < (f64)block->dist_p) {
        if (chance_check(block->skill)) {
            s8 build_class = (s8)((s32)(s8)mem_u8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
            if (chance_check(mem_s16(0x800E35D8u + (u32)((s32)build_class * 2)))) {
                ai_set_mode(ai_mode::RunAndStrike);  // a running attack
                return;
            }
        }
    }
    block = g_ai_cur_block;
    if (block->opp_class == 13) {
        ai_set_mode(ai_mode::LongWait);  // a long wait
        return;
    }
    if (130.0 < (f64)block->dist) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // ai_mode_33_approach_downed
        return;
    }
    // flags_hi & 0 / flags_lo & 0x80000.
    if (!(g_ai_self->flags_lo & flags_lo::FinisherMode)) {
        if (!chance_check(block->skill)) {
            ai_pick_mode_weighted(0x800E35B4u);
            return;
        }
        s32 chance = 500;
        if (g_ai_cur_block->opp_health_p < 40)
            chance = 750;
        if (!chance_check(chance)) {
            if (chance_check(500)) {
                ai_set_mode(ai_mode::Strike);  // strong strike
                return;
            }
            if (chance_check(500)) {
                ai_set_mode(ai_mode::StrikeThenReact);  // strike, then react
                return;
            }
            ai_set_mode(ai_mode::EngageNearbyOpponent);  // engage
            return;
        }
    }
    ai_set_mode(ai_mode::GrappleApproach);  // ai_mode_2_grapple_approach
}

// N64 0x800ABC40: CPU AI against an opponent of class 11: over 100 away, with a skill chance, mode 7; under 130
// away, a mode from table 0x800E35E0; else mode 33. ai_situation never gives class 11, so it is not reached.
// No Mercy: ai_decide_far (0x800F7318). Medium confidence.
void ai_decide_mid() {
    AiBlock *b = g_ai_cur_block;
    if (100.0 < (f64)b->dist_p) {
        if (chance_check(b->skill)) {
            ai_set_mode(ai_mode::RunAndStrike);
            return;
        }
    }
    if ((f64)g_ai_cur_block->dist_p < 130.0) {
        ai_pick_mode_weighted(0x800E35E0);
        return;
    }
    ai_set_mode(ai_mode::WalkToDownedOpponent);
}

// N64 0x800ABD50: CPU AI against a cornered opponent: mode 34 with perceived opponent escape 91 or more,
// perceived opponent health under 40 and a 50 chance; else a mode from a table.
// - Over 160 away: 0x800E3634 when a skill chance hits, else 0x800E3640.
// - Closer: 0x800E361C when the perceived opponent escape is under 31, else 0x800E3610.
// No Mercy: ai_decide_in_ring_main (0x800F75A8). Medium confidence.
void ai_vs_cornered() {
    AiBlock *b = g_ai_cur_block;
    if (b->opp_escape_p >= 91 && b->opp_health_p < 40 && chance_check(50)) {
        ai_set_mode(ai_mode::TauntAtOpponent);
        return;
    }
    b = g_ai_cur_block;
    u32 table;
    if (160.0 < (f64)b->dist_p) {
        if (chance_check(b->skill))
            table = 0x800E3634;
        else
            table = 0x800E3640;
    } else {
        if (b->opp_escape_p < 31)
            table = 0x800E361C;
        else
            table = 0x800E3610;
    }
    ai_pick_mode_weighted(table);
}

// N64 0x800ABE20: AI against an opponent on a turnbuckle: sets block +0x00 to 4, then picks AI mode 39, 40,
// 41 or 42 from the CPU's flags_lo (0x40 / 0x80 / 0x100), the corner distance on the opponent's side
// (block corners[opponent dir]), the opponent's state (10, steps 3/4/7) and skill chances. Without any of the
// three flags it sets no mode.
// - flags_lo 0x40:
//   - Corner distance over 380 -> 39.
//   - Else the opponent in state 10 at step 3, 4 or 7 and a skill chance: corner distance under 200 -> 41,
//     else step 3 -> 42, else 40.
//   - Otherwise a skill chance -> 40, else 39.
// - flags_lo 0x80: 40.
// - flags_lo 0x100: corner distance under 380 -> 40, else 39.
// No Mercy: ai_decide_wait_or_engage (0x800F7BFC).
void ai_vs_turnbuckle() {
    AiBlock *block = g_ai_cur_block;
    Wrestler *self = g_ai_self;
    s16 mode;
    block->a00 = 4;
    // 64-bit flag tests: the flags_hi half is masked with 0 (never set) throughout.
    if (self->flags_lo & flags_lo::InRing) {
        Wrestler *o = g_ai_opp;
        // the original does not check
        if ((u32)o->dir >= 4) RV_UNDECOMPILED("corner index (opponent dir) out of range");
        f32 corner;
        corner = block->corners[o->dir];  // +0x48, indexed by the opponent's dir
        if ((f64)corner > 380.0) {
            mode = ai_mode::LongWait;
        } else if (o->state == state::TurnbucklePerch && ((u32)((u16)o->state_step) - 3 < 2 || o->state_step == 7) &&
                   chance_check(block->skill) != 0) {
            o = g_ai_opp;
            // the original does not check
            if ((u32)o->dir >= 4) RV_UNDECOMPILED("corner index (opponent dir) out of range");
            corner = g_ai_cur_block->corners[o->dir];
            if ((f64)corner < 200.0)
                mode = ai_mode::WalkToPerchedOpponent;
            else if (o->state_step == 3)
                mode = ai_mode::RunToPerchedOpponent;
            else
                mode = ai_mode::DodgeDive;
        } else {
            if (chance_check(g_ai_cur_block->skill) != 0)
                mode = ai_mode::DodgeDive;
            else
                mode = ai_mode::LongWait;
        }
    } else if (self->flags_lo & flags_lo::OnApron) {
        mode = ai_mode::DodgeDive;
    } else if (self->flags_lo & flags_lo::OnFloor) {
        Wrestler *o = g_ai_opp;
        // the original does not check
        if ((u32)o->dir >= 4) RV_UNDECOMPILED("corner index (opponent dir) out of range");
        f32 corner;
        corner = block->corners[o->dir];
        if ((f64)corner < 380.0)
            mode = ai_mode::DodgeDive;
        else
            mode = ai_mode::LongWait;
    } else {
        return;
    }
    ai_set_mode(mode);
}

// N64 0x800ABFF8: CPU AI: farther than 200 from the opponent, sets mode 25, or beyond 250 mode 26 on the
// class chance (0x800E3658, header byte +24 / 3). Returns 1 when it set a mode, 0 when close.
// No Mercy: ai_decide_at_distance (0x800F7DB0). Medium confidence.
u8 ai_try_approach() {
    f64 distance = (f64)g_ai_cur_block->dist_p;
    if (!(200.0 < distance))
        return 0;
    s16 mode = ai_mode::HeadForOpponent;  // ai_mode_25_walk_to_opponent
    if (250.0 < distance) {
        // ? 0x800E3658 is 8 bytes before g_ai_modes (0x800E3660); a class above 3 reads into that table.
        s8 build_class = (s8)((s32)(s8)mem_u8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
        if (chance_check(mem_s16(0x800E3658u + (u32)((s32)build_class * 2))))
            mode = ai_mode::Run;  // ai_mode_26_run
    }
    ai_set_mode(mode);
    return 1;
}

// N64 0x800AC0B4: AI when the opponent's perceived health (block +0x24) is under 40: rolls for mode 5 (pin).
// Returns 1 when it set the mode, else 0.
// - With block +0x28 under 91: a chance of 100 x the match minutes; when it fails and the opponent's per-slot
//   s16 at 0x800FAF50 is under 15, returns 0.
// - The chance: 40 x that per-slot value + 20 x the match minutes, x 1.5 (f64, truncated) with flags_hi
//   0x40000000; passing it sets mode 5.
u8 ai_try_pin() {
    AiBlock *block = g_ai_cur_block;
    if (block->opp_health_p >= 40)
        return 0;
    if (block->opp_escape_p < 91) {
        s16 minutes = mem_s16(A_MATCH_MINUTES);  // lh of the match clock's minutes
        if (chance_check((s16)(minutes * 100)) == 0) {
            // s16 per slot at 0x800FAF50 (No Mercy's last_damage); the slot is read with lb and not checked.
            if (mem_s16(A_LAST_HEALTH_CHANGE + (u32)((s32)(s8)g_ai_opp->slot * 2)) < 15)
                return 0;
        }
    }
    s16 heat = mem_s16(A_LAST_HEALTH_CHANGE + (u32)((s32)(s8)g_ai_opp->slot * 2));
    s16 minutes = mem_s16(A_MATCH_MINUTES);
    s32 chance = heat * 40 + minutes * 20;
    // 64-bit flag test: the flags_lo half is masked with 0 (never set).
    if (g_ai_self->flags_hi & flags_hi::FavouriteMove)
        chance = (s32)((f64)(s16)chance * 1.5);  // f64 at 0x800E4E78, trunc.w.d
    if (chance_check((s16)chance) == 0)
        return 0;
    ai_set_mode(ai_mode::PinDownedOpponent);
    return 1;
}

// N64 0x800AC208: AI: with a skill chance, picks one of the wrestler's two favourite moves (header +0x24 with
// block +0x24 at 65 or more, else header +0x26, each at a 500 chance; the header word less 1) and, when that move
// is one it knows, sets its AI mode. Returns 1 when it set a mode, else 0.
// - Block +0x58 below +0x3C: move 213 -> mode 47, 177 -> 56, 227 -> 48.
// - Otherwise: 175 -> 54, 176 -> 55, 177 -> 56, 196 -> 57, 198 -> 58, 200 -> 59, 202 -> 60, 213 -> 47, 227 -> 48.
u8 ai_pick_favourite() {
    if (chance_check(g_ai_cur_block->skill) == 0)
        return 0;
    s32 favourite = -1;
    if (g_ai_cur_block->opp_health_p >= 65) {
        if (chance_check(500) != 0)
            favourite = mem_u16(g_ai_self->attrs + offsetof(WrestlerAttrs, favourite)) - 1;  // attrs holds an N64 address: header u16 +0x24
    } else {
        if (chance_check(500) != 0)
            favourite = mem_u16(g_ai_self->attrs + offsetof(WrestlerAttrs, favourite) + 2) - 1;  // header u16 +0x26
    }
    s16 mode;
    AiBlock *block = g_ai_cur_block;
    if (block->body_dist < block->dist) {
        s16 move = (s16)favourite;
        if (move == 213)
            mode = ai_mode::RunToCornerAndClimb;
        else if (move < 214) {
            if (move != 177)
                return 0;
            mode = ai_mode::BackOffAndRunAtDownedOpponent;
        } else {
            if (move != 227)
                return 0;
            mode = ai_mode::WalkToEdgeAndDive;
        }
    } else {
        s16 index = (s16)(favourite - 175);
        if ((u32)(s32)index >= 53)
            return 0;
        // jump table 0x800E4E80
        switch (index) {
        case 0: mode = ai_mode::CLeftAtDownedOpponentVariant1; break;   // move 175
        case 1: mode = ai_mode::CLeftAtDownedOpponentVariant2; break;   // 176
        case 2: mode = ai_mode::BackOffAndRunAtDownedOpponent; break;   // 177
        case 21: mode = ai_mode::GroundGrappleFaceUp; break;            // 196
        case 23: mode = ai_mode::GroundGrappleFaceDown; break;          // 198
        case 25: mode = ai_mode::GroundGrappleFaceUpAlternate; break;   // 200
        case 27: mode = ai_mode::GroundGrappleFaceDownAlternate; break; // 202
        case 38: mode = ai_mode::RunToCornerAndClimb; break;            // 213
        case 52: mode = ai_mode::WalkToEdgeAndDive; break;              // 227
        default: return 0;
        }
    }
    ai_set_mode(mode);
    return 1;
}

// N64 0x800AD98C: ai_set_mode, then the rerun bit (flags_lo 0x10000000) on the CPU's own wrestler: the mode,
// step 0, the opponent's state noted (+0x2E), AI flags 0x07 cleared.
// No Mercy: ai_set_mode_now (0x800FCF44).
void ai_set_mode_now(s16 mode) {
    AiBlock *b = g_ai_cur_block;
    b->mode = mode;
    b->step = 0;
    b->opp_state_at_mode = g_ai_opp->state;
    b->flags &= ~(u32)ai_flags::ModeBits;
    Wrestler *self = g_ai_self;
    // A 64-bit OR of (flags_hi, flags_lo) with (0, 0x10000000): flags_hi is written back unchanged.
    self->flags_hi = self->flags_hi | 0u;
    self->flags_lo = self->flags_lo | flags_lo::RunAgain;  // rerun the state this frame
}

// N64 0x800ADA38: a weighted pick of the CPU's next mode.
// - The table in RDRAM: 6-byte entries (s16 threshold, u16 mode, u16 AI flags), ended by threshold -1.
// - Walks to the first entry whose threshold is not below a rand_pool_next roll (or the -1 entry).
// - Sets that entry's mode (step 0, the opponent's state noted, flags 0x07 cleared) with the entry's flags ORed
//   into the AI flags.
// No Mercy: ai_pick_mode_weighted (0x800FCFA4).
void ai_pick_mode_weighted(u32 table) {
    s16 roll = rand_pool_next();
    u32 entry = table;
    if (mem_s16(entry) != -1) {
        while (mem_s16(entry) < roll) {
            entry += 6;
            if (mem_s16(entry) == -1)
                break;
        }
    }
    AiBlock *b = g_ai_cur_block;  // the mode set inline
    b->mode = (s16)mem_u16(entry + 2);
    b->step = 0;
    b->opp_state_at_mode = g_ai_opp->state;
    b->flags &= ~(u32)ai_flags::ModeBits;
    b->flags |= (u32)mem_u16(entry + 4);
}

// N64 0x800ADAE4: the ring quarter of a wrestler from the signs of its point_120 x and z: x > 0 and z > 0: 0;
// x > 0 only: 1; neither: 2; z > 0 only: 3 (the comparisons are 0 < value, so 0 and NaN count as not above).
// No Mercy: ring_quadrant (0x800FD128).
s32 ring_quadrant(const Wrestler *w) {
    if (0.0f < w->point_120.x) {
        if (0.0f < w->point_120.z)
            return ring_corner::FarRight;
        return ring_corner::NearRight;
    }
    if (0.0f < w->point_120.z)
        return ring_corner::FarLeft;
    return ring_corner::NearLeft;
}

// N64 0x800ADFB8: CPU AI, in state 1 only.
// - Far (dist > 200) from a target other than +0x355: retargets +0x353 to +0x355.
// - With flags_lo 0x01: the stick x goes to 80 when the partner's record (0x800FAF80) is in state 23, or
//   it or the partner's opponent's record (0x800FADDC) has flags_hi 0x10000000.
// - With flags_lo 0x100: point z >= 528 starts mode 52; otherwise mode 53 when slot 2 is in zone < 2 or
//   another slot in zone >= 2.
// - A mode set here is written straight into the block (mode, step 0, flags &= ~7, the opponent's
//   state), not through ai_set_mode.
// No Mercy: ai_decide_ring_simple (0x800FD828).
void ai_decide_ring_simple() {
    Wrestler *self = g_ai_self;
    if (self->state != state::Standing)
        return;
    s8 partner_slot = self->partner;
    if (self->opponent != partner_slot) {
        if (200.0 < (f64)g_ai_cur_block->dist)
            self->opponent = partner_slot;
    }
    self = g_ai_self;
    // flags_hi & 0 / flags_lo & 0x01.
    if (self->flags_lo & flags_lo::RingsideAlly) {
        // 0x800FAF80 / 0x800FADDC hold N64 pointers to records in A_WRESTLERS (No Mercy's A_AI_PARTNER /
        // A_AI_PARTNER_OPP); the host reads the matching g_wrestlers entry. The original does not check them.
        u32 partner_index = (mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 944u;
        if (partner_index >= 4) RV_UNDECOMPILED("A_AI_PARTNER is not a wrestler record");
        Wrestler *partner_rec = &g_wrestlers[partner_index];
        if (partner_rec->state == state::Taunt)
            g_ai_cur_block->stick[0] = 80;
        // flags_hi & 0x10000000 / flags_lo & 0, the partner then the partner's opponent.
        bool push = (partner_rec->flags_hi & flags_hi::HitFlash) != 0;
        if (!push) {
            u32 partner_opp_index = (mem_u32(A_AI_PARTNER_OPP) - A_WRESTLERS) / 944u;
            if (partner_opp_index >= 4) RV_UNDECOMPILED("A_AI_PARTNER_OPP is not a wrestler record");
            push = (g_wrestlers[partner_opp_index].flags_hi & flags_hi::HitFlash) != 0;
        }
        if (push)
            g_ai_cur_block->stick[0] = 80;
    }
    self = g_ai_self;
    // flags_hi & 0 / flags_lo & 0x100.
    if (!(self->flags_lo & flags_lo::OnFloor))
        return;
    AiBlock *block = g_ai_cur_block;
    if (528.0 <= (f64)self->point_120.z) {
        block->mode = ai_mode::WalkDownTheRing;  // ai_mode_52_walk_down
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;  // lhu / sh
        block->flags &= (u32)~ai_flags::ModeBits;
        return;
    }
    if ((s8)self->slot == 2) {
        if (!(block->self_zone < 2))
            return;
    } else {
        if (block->self_zone < 2)
            return;
    }
    block->mode = ai_mode::WalkToTeamCorner;  // ai_mode_53_walk_to_team_corner
    block->step = 0;
    block->flags &= (u32)~ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800AE1B8: AI mode 0, think: the CPU's mode-0 choice (ai_choose_mode).
void ai_mode_0_think() {
    ai_choose_mode();
}

// N64 0x800AE37C: AI mode 2: a grapple attempt by A that hands over to mode 1 (engage) at its step 1.
// - Step 0: holds A (0x8000), step 1.
// - Step 1: standing (1) or in state 43 (0x2B settle): mode 1 at step 1 (the mode set inline with step 0,
//   then the step written 1); in the grapple attempt (68, 0x44): holds A; anything else: mode 0.
// No Mercy: ai_mode_2_grapple_approach (0x800FDA7C).
void ai_mode_2_grapple_approach() {
    AiBlock *b = g_ai_cur_block;
    s16 step = b->step;
    if (step == 0) {
        b->held = btn::A;  // A
        b->step = (s16)(b->step + 1);
        return;
    }
    if (step != 1)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state == state::SettleAfterAnimation || self_state == state::Standing) {  // settle / standing
        b = g_ai_cur_block;  // mode 1 (engage) set inline, entered at its step 1
        b->mode = ai_mode::EngageNearbyOpponent;
        b->step = 0;
        s16 opp_state = g_ai_opp->state;
        b->step = 1;
        b->opp_state_at_mode = opp_state;
        b->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (self_state == state::GrappleAttempt) {  // 0x44 grapple attempt
        b->held = btn::A;  // A
        return;
    }
    b = g_ai_cur_block;  // mode 0 (think) set inline
    b->mode = ai_mode::Think;
    b->step = 0;
    b->opp_state_at_mode = g_ai_opp->state;
    b->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AE75C: AI mode 5: holds L (0x20) for one frame, then mode 0.
// No Mercy: ai_mode_8_go_pin (0x800FEB14). Medium confidence.
void ai_mode_5_pin() {
    AiBlock *b = g_ai_cur_block;
    s16 step = b->step;
    if (step == 0) {
        b->held = btn::L;  // L
        b->step = (s16)(b->step + 1);
        return;
    }
    if (step != 1)
        return;
    b->mode = ai_mode::Think;  // think, set inline
    b->step = 0;
    b->flags &= ~(u32)ai_flags::ModeBits;
    b->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800AE7C8: AI mode 6: holds B (0x4000) through a strike, with the d-pad (0x0F00) added on a roll.
// - Step 0: holds B, step 1.
// - Step 1, in the strike (30, 0x1E): holds B.
//   - With AI flag 0x02: when the per-slot s16 at 0x800FABF4 is below the one at 0x800FABEC (64 bytes per slot)
//     holds 0x4F00 instead; when they differ otherwise, nothing more.
//   - Without the flag or when they are equal: on a 50% roll the d-pad (0x0F00) is added.
// - Step 1, in the strong strike (31, 0x1F): waits.
// - Step 1, anything else: mode 0.
void ai_mode_6_strong_strike() {
    AiBlock *b = g_ai_cur_block;
    s16 step = b->step;
    if (step == 0) {
        b->held = btn::B;  // B
        b->step = (s16)(b->step + 1);
        return;
    }
    if (step != 1)
        return;
    Wrestler *self = g_ai_self;
    s16 self_state = self->state;
    if (self_state == state::Strike) {  // 0x1E strike
        u32 flags = b->flags;
        b->held = btn::B;  // B
        if (flags & ai_flags::UseLearntTiming) {
            s8 slot = (s8)self->slot;
            // A_AI_MOVE_REACH (0x800FABE8), the slot's learnt strikes: the hit frames of kinds 0 and 1 (+0x04, +0x0C).
            s16 first = mem_s16(0x800FABECu + (u32)(slot * 64));
            s16 second = mem_s16(0x800FABF4u + (u32)(slot * 64));
            if (second < first) {
                b->held = btn::B | btn::DPad;  // B and the whole d-pad
                return;
            }
            if (first != second)
                return;
        }
        if (chance_check(500)) {
            b = g_ai_cur_block;
            b->held = (u16)(b->held | btn::DPad);  // the whole d-pad
        }
        return;
    }
    if (self_state == state::StrongStrike)  // 0x1F strong strike: wait
        return;
    b = g_ai_cur_block;  // mode 0 (think) set inline
    b->mode = ai_mode::Think;
    b->step = 0;
    b->opp_state_at_mode = g_ai_opp->state;
    b->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AEBF0: the dir8 (0-7) the CPU runs toward its opponent.
// - An even dir 2i for the first ring side i (side angles, s32 table 0x800E3C90) whose angle is within 170 of
//   the angle to the opponent (block +0x44).
// - Else an odd dir 2i + 1 for the first corner i (f32 x / z pairs at 0x800E3C50) whose angle from the CPU's
//   point_120 is within 170 of it.
// - -1 when none is.
// No Mercy: ai_run_strike_dir (0x800FF1B4).
s16 ai_run_strike_dir() {
    for (s16 i = 0; i < 4; i++) {
        s32 to_opp = g_ai_cur_block->angle;  // +0x44: the angle to the opponent
        if (abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)i), to_opp)) < 170)
            return (s16)(i * 2);
    }
    for (s16 i = 0; i < 4; i++) {
        Vec3 corner;  // sp+16
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)i);  // the ring corners, (x, z) f32 pairs
        corner.y = 0.0f;  // ? the original leaves y (sp+20) unwritten; vec_xz_dist_angle reads only x and z
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)i);
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } toward;  // sp+32: vec_xz_dist_angle's out record
        vec_xz_dist_angle(&g_ai_self->point_120, &corner, &toward);
        s32 to_opp = g_ai_cur_block->angle;
        if (abs_i(angle_diff(toward.angle, to_opp)) < 170)
            return (s16)(i * 2 + 1);
    }
    return -1;
}

// N64 0x800AED24: AI mode 8, after a whip: waits while the CPU whips (11) or settles (43); standing, waits
// while the opponent runs from the whip (12), then on the opponent's class 5 goes on (else mode 0); at step 1,
// off the floor (flags_lo 0x100 clear) a 30% roll picks mode 43 (strike facing), else mode 9 (meet runner).
// - Step 0: own state 11 (0x0B whip attacker) or 43 (0x2B settle): wait. Standing (1): the opponent in 12
//   (0x0C whip runner) waits; the opponent's class 5: step 1; else mode 0. Any other own state: mode 0.
// - Step 1: on the floor (flags_lo 0x100; the flags_hi half of the 64-bit mask is 0): mode 0; else
//   chance_check(300): mode 43, else mode 9.
// No Mercy: ai_mode_15_after_whip (0x800FFB98). Medium confidence.
void ai_mode_8_whip_follow_up() {
    AiBlock *b = g_ai_cur_block;
    s16 step = b->step;
    if (step == 0) {
        s16 self_state = g_ai_self->state;
        // whip attacker / settle: wait
        if (self_state == state::IrishWhipAttacker || self_state == state::SettleAfterAnimation)
            return;
        if (self_state == state::Standing) {  // standing
            Wrestler *o = g_ai_opp;
            if (o->state == state::IrishWhipRunner)  // 0x0C whip runner: wait
                return;
            if (b->opp_class == 5) {
                b->step = (s16)(step + 1);
                return;
            }
            b->mode = ai_mode::Think;  // think, set inline
            b->step = 0;
            b->opp_state_at_mode = o->state;
            b->flags &= ~(u32)ai_flags::ModeBits;
            return;
        }
        b = g_ai_cur_block;  // mode 0 (think) set inline
        b->mode = ai_mode::Think;
        b->step = 0;
        b->opp_state_at_mode = g_ai_opp->state;
        b->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (step != 1)
        return;
    Wrestler *self = g_ai_self;
    if ((self->flags_hi & 0u) != 0 || (self->flags_lo & flags_lo::OnFloor) != 0) {  // on the floor
        b->mode = ai_mode::Think;  // think, set inline
        b->step = 0;
        b->flags &= ~(u32)ai_flags::ModeBits;
        b->opp_state_at_mode = g_ai_opp->state;
        return;
    }
    s16 next_mode;
    if (chance_check(300))
        next_mode = ai_mode::StrikeOncomingRunner;  // strike facing
    else
        next_mode = ai_mode::CatchRunner;  // meet runner
    b = g_ai_cur_block;  // the mode set inline
    b->mode = next_mode;
    b->step = 0;
    b->opp_state_at_mode = g_ai_opp->state;
    b->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AF1B8: AI mode 10: holds R (0x10) for one frame, then waits while the CPU picks up (50, 0x32
// pickup attacker), then mode 0.
// No Mercy: ai_mode_20_pickup (0x80100478).
void ai_mode_10_pickup() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::R;  // R
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state == state::PickUpDownedOpponentAttacker)  // 0x32 pickup attacker: wait
        return;
    block->mode = ai_mode::Think;  // think, set inline
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800AF23C: AI mode 11: L (counter), then a roll for another counter.
// - Step 0: holds L (0x20) and goes to step 1.
// - Step 1: waits while the CPU is in state 0x5F (95). In state 0x2B (43) or 1 (stand), within 130 of the
//   opponent, on a skill roll and with the opponent in class 10, a roll of 0..999 picks mode 11 again
//   (below 500), mode 28 (below 750) or mode 29. Any other state or a failed test: mode 0.
// No Mercy: ai_mode_21_counter_l (0x8010051C).
void ai_mode_11_counter_l() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::L;  // L
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state != state::SettleAfterAnimation && self_state != state::Standing) {  // neither 0x2B nor 1 (stand)
        if (self_state == state::GrappleEvade)  // 0x5F: wait
            return;
    } else if ((f64)g_ai_cur_block->dist_p < 130.0 &&  // f64 constant 0x800E5200
               chance_check(g_ai_cur_block->skill) && g_ai_cur_block->opp_class == 10) {
        s16 roll = rand_pool_next();
        s16 next_mode;
        if (roll < 500)
            next_mode = ai_mode::PressLButton;  // mode 11 (this mode, from step 0)
        else if (roll < 750)
            next_mode = ai_mode::GrappleEvade;  // mode 28 (counter_evade)
        else
            next_mode = ai_mode::WaitThenGrapple;  // mode 29
        block = g_ai_cur_block;
        block->mode = next_mode;
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AF52C: AI mode 13: presses A (or A+B), then R while in state 0x3A / 0x3C under the tests below.
// - Step 0: holds A+B (0xC000) when the opponent's perceived spirit (+0x26) is below 10 and the CPU has
//   flags_lo 0x80000, else A (0x8000); step 1.
// - Step 1, while the CPU is in state 0x3A (58) or 0x3C (60): with flags_lo 0x100, rule bit 0x01000000 clear,
//   count-outs on (option byte 0x8007EF2C) and the count-out count (s8 0x800FACE8) below 3, presses R (0x10).
// - Step 1 in any other state: mode 0.
// No Mercy: ai_mode_23_grapple (0x801006E0).
void ai_mode_13_grapple() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        // The original tests a 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
        if (block->opp_spirit_p < 10 && (g_ai_self->flags_lo & flags_lo::FinisherMode))
            block->held = btn::A | btn::B;  // A+B
        else
            g_ai_cur_block->held = btn::A;  // A
        block = g_ai_cur_block;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    Wrestler *self = g_ai_self;
    // neither 0x3A nor 0x3C
    if (self->state != state::GroundGrappleAttacker && self->state != state::GroundHoldAttacker) {
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    // The original tests a 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (!(self->flags_lo & flags_lo::OnFloor))
        return;
    // lhu of g_match_rules' top halfword: 0x01000000 of the word
    if ((u16)(g_match_rules >> 16) & (match_rules::FallsCountAnywhere >> 16))
        return;
    if (mem_s8(A_COUNTOUT_OPTION) == countout::Off)  // the count-out option (0: off)
        return;
    if (mem_s8(A_COUNTOUT_LEFT) >= 3)  // the count-out count left
        return;
    block->pressed = btn::R;  // R
}

// N64 0x800AFDAC: AI mode 15: C-down toward an opponent slumped in a corner (state 0x14), then mode 2.
// - Step 0: holds C-down (0x4) when the opponent is in state 0x14 (20), else mode 0 (and step 1: see below);
//   then step + 1.
// - Step 1: goes on to step 2 once the CPU's class is not 2.
// - Step 2: with the opponent still in 0x14 and the CPU's class 1, mode 2; the opponent out of 0x14: mode 0.
void ai_mode_15_run_at_cornered() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 1) {
        if (block->self_class == 2)
            return;
        block->step = (s16)(step + 1);
        return;
    }
    if (step == 0) {
        Wrestler *o = g_ai_opp;
        if (o->state == state::SlumpedInCorner) {  // 0x14
            block->held = btn::CDown;  // C-down
        } else {
            block->mode = ai_mode::Think;  // mode 0 (think)
            block->step = 0;
            block->opp_state_at_mode = o->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
        }
        // ? The mode-0 path falls through here too: the original leaves mode 0 with step 1.
        block = g_ai_cur_block;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 2)
        return;
    Wrestler *o = g_ai_opp;
    if (o->state != state::SlumpedInCorner) {  // 0x14
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = o->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (block->self_class != 1)
        return;
    block->mode = ai_mode::GrappleApproach;  // mode 2
    block->step = 0;
    block->opp_state_at_mode = o->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B0090: AI mode 18: while the CPU's class is 4, 8 or 14, a roll on skill x the reflex rate
// (ai_struggle_rate) presses A+B+L+R (0xC030); any other class: mode 0.
// No Mercy: ai_mode_31_ground_hold (0x80102660).
void ai_mode_18_ground_hold() {
    s16 self_class = g_ai_cur_block->self_class;
    if (self_class != 8 && self_class != 4 && self_class != 14) {
        AiBlock *block = g_ai_cur_block;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    f32 rate = ai_struggle_rate(g_ai_cur_block);
    if (chance_check((s16)(s32)((f32)g_ai_cur_block->skill * rate)))
        g_ai_cur_block->pressed = btn::A | btn::B | btn::L | btn::R;  // A+B+L+R
}

// N64 0x800B0360: AI mode 20: walking at the opponent for a short while.
// - Step 0 (standing, else mode 0): clears the held buttons, the timer (block u16 +0x0E) rand & 15; step 1.
// - Step 1 (standing, else mode 0): within 100 of the opponent (point_in_reach): mode 0, but the step goes on.
//   With flags_lo 0x100 and the CPU's ring zone not the opponent's: mode 21. Else holds the d-pad toward the
//   opponent (dir8 table 0x800E3CF0) and counts the timer down; below 0: mode 0.
void ai_mode_20_walk_to_opponent_timed() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        if (g_ai_self->state != state::Standing) {  // not standing
            block->mode = ai_mode::Think;  // mode 0 (think)
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
            return;
        }
        block->held = 0;
        s16 roll = rand_pool_next();
        block = g_ai_cur_block;
        block->mode_timer = (u16)(roll & 0xF);
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state != state::Standing) {  // not standing
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (point_in_reach(&g_ai_self->point_120, &g_ai_opp->point_120, 100.0f, nullptr)) {
        block = g_ai_cur_block;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        // ? No return here: the original goes on to the zone test and the walk below.
    }
    // The original tests a 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (g_ai_self->flags_lo & flags_lo::OnFloor) {
        block = g_ai_cur_block;
        if (block->self_zone != block->opp_zone) {
            block->mode = ai_mode::HeadForRing;  // mode 21 (apron)
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
            return;
        }
    }
    s32 dir = dir8_to(&g_ai_self->point_120, &g_ai_opp->point_120);
    block = g_ai_cur_block;
    // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
    block->held = mem_u16(A_DIR8_BUTTONS + (u32)((s32)(s16)dir * 2));
    block->mode_timer = (u16)(block->mode_timer - 1);
    if ((s16)block->mode_timer >= 0)
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B0830: AI mode 23: d-pad toward the opponent with A, until the CPU is in state 0x64.
// - Step 0: holds the d-pad toward the opponent (dir8 table 0x800E3CF0) and presses A (0x8000); once the CPU
//   is in state 0x64 (100), step 1. Until then it keeps on only with class 1, its own flags_lo 0x40 and the
//   opponent's flags_lo 0x100; otherwise mode 0.
// - Step 1: waits out state 0x64, then mode 0.
// No Mercy: ai_mode_37_walk (0x80103690). Medium confidence.
void ai_mode_23_dive_to_floor() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        s32 dir = dir8_to(&g_ai_self->point_120, &g_ai_opp->point_120);
        // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
        u16 dpad = mem_u16(A_DIR8_BUTTONS + (u32)((s32)(s16)dir * 2));
        block = g_ai_cur_block;
        Wrestler *self = g_ai_self;
        block->held = dpad;
        block->pressed = btn::A;  // A
        if (self->state == state::RopeTaunt) {  // 0x64
            block->step = (s16)(block->step + 1);
            return;
        }
        if (block->self_class == 1) {
            // The original tests 64-bit flags pairs with a high-word mask of 0: only flags_lo counts.
            if ((self->flags_lo & flags_lo::InRing) && (g_ai_opp->flags_lo & flags_lo::OnFloor))
                return;
            block = g_ai_cur_block;
        }
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state == state::RopeTaunt)  // 0x64: wait
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B09A4: AI mode 24: pushes the stick to 80 (the special / taunt input) for one frame, then mode 0.
// No Mercy: ai_mode_38_evade_unless_special (0x80103A5C).
void ai_mode_24_taunt() {
    g_ai_cur_block->stick[0] = 80;
    AiBlock *block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B09E8: AI mode 25: walking toward the opponent while standing (else mode 0).
// - With flags_lo 0x100 and the CPU's ring zone not the opponent's: mode 21.
// - Else holds the d-pad toward the opponent (dir8 table 0x800E3CF0); within 160: mode 0; and mode 0 again
//   when the opponent's state is not the one kept when the mode started.
// No Mercy: ai_mode_39_walk_to_opponent (0x80103AA8). Medium confidence.
void ai_mode_25_walk_to_opponent() {
    Wrestler *self = g_ai_self;
    if (self->state != state::Standing) {  // not standing
        AiBlock *block = g_ai_cur_block;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    // The original tests a 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (self->flags_lo & flags_lo::OnFloor) {
        AiBlock *block = g_ai_cur_block;
        if (block->self_zone != block->opp_zone) {
            block->mode = ai_mode::HeadForRing;  // mode 21 (apron)
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
            return;
        }
    }
    s32 dir = dir8_to(&g_ai_self->point_120, &g_ai_opp->point_120);
    AiBlock *block = g_ai_cur_block;
    // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
    block->held = mem_u16(A_DIR8_BUTTONS + (u32)((s32)(s16)dir * 2));
    if ((f64)block->dist_p < 160.0) {  // f64 constant 0x800E5240
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
    }
    block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    if (block->opp_state_at_mode == o->state)
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = o->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B0B74: AI mode 26: a run (C-down), pressing the whole d-pad once close.
// - Step 0: holds C-down (0x4); step 1.
// - Step 1: in state 3, within 130 of the opponent, presses the whole d-pad (0x0F00) and goes to step 2;
//   in state 4 goes to step 2 at once; any other state: mode 0.
// - Step 2: presses the whole d-pad while the CPU is in state 3 or 4, else mode 0.
// No Mercy: ai_mode_40_run (0x80103F4C).
void ai_mode_26_run() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {
            if (!((f64)block->dist_p < 130.0))  // f64 constant 0x800E5248
                return;
            block->pressed = btn::DPad;  // the whole d-pad
            block->step = (s16)(block->step + 1);
            return;
        }
        if (self_state == state::RunningRopeRebound) {
            block->step = (s16)(step + 1);
            return;
        }
    } else if (step == 0) {
        block->held = btn::CDown;  // C-down
        block->step = (s16)(block->step + 1);
        return;
    } else if (step == 2) {
        s16 self_state = g_ai_self->state;
        if (self_state < state::RunnerBump && self_state >= state::Running) {  // 3 or 4
            block->pressed = btn::DPad;  // the whole d-pad
            return;
        }
    } else {
        return;
    }
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B0FD4: AI mode 28: waits out a timer, then holds L (0x20).
// - Step 0: sets the timer (block u16 +0x0E) to ai_evade_timer's result; step 1.
// - Step 1: counts it down and, at 0 or below, holds L (0x20) and goes to step 2.
// - Step 2: waits while the CPU is in state 0x5F (95), then mode 0.
// No Mercy: ai_mode_42_evade_grapple (0x801042F4).
void ai_mode_28_evade_grapple() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 1) {
        block->mode_timer = (u16)(block->mode_timer - 1);
        if ((s16)block->mode_timer > 0)
            return;
        block->held = btn::L;  // L
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step == 0) {
        s16 wait = ai_evade_timer();
        block = g_ai_cur_block;
        block->mode_timer = (u16)wait;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state == state::GrappleEvade)  // 0x5F: wait
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B10B8: the counter wait for AI mode 28: when the opponent is in state 0x44 (grapple attempt) and a
// skill roll passes, the frames before the opponent's grab window (hit_start, anim player byte +0x370, minus
// anim_frame, minus 1), not below 0; otherwise 0.
// No Mercy: ai_evade_timer (0x801043B4).
s16 ai_evade_timer() {
    s32 wait = 0;
    if (g_ai_opp->state != state::GrappleAttempt)  // 0x44 grapple attempt
        return (s16)wait;
    if (!chance_check(g_ai_cur_block->skill))
        return (s16)wait;
    Wrestler *o = g_ai_opp;
    s32 frames_left = (s32)o->anim_player[8] - (s32)(u16)o->anim_frame - 1;  // +0x370 (u8) - anim_frame (read u16) - 1
    wait = ((s16)frames_left >= 0) ? frames_left : 0;  // the sign mask is taken from the low 16 bits
    return (s16)wait;
}

// N64 0x800B113C: AI mode 29: waits out the counter wait, then grapples (A) through mode 1.
// - Step 0: sets the timer (block u16 +0x0E) to the counter wait (the same test as ai_evade_timer, inlined).
// - Step 1: counts it down and, at 0 or below, holds A (0x8000) and goes to mode 1 (engage) at its step 1.
// No Mercy: ai_mode_43_wait_then_grapple (0x80104428).
void ai_mode_29_wait_then_grapple() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        s32 wait = 0;
        if (g_ai_opp->state == state::GrappleAttempt && chance_check(block->skill)) {  // 0x44 grapple attempt
            Wrestler *o = g_ai_opp;
            s32 frames_left = (s32)o->anim_player[8] - (s32)(u16)o->anim_frame - 1;  // +0x370 (u8) - anim_frame - 1
            wait = ((s16)frames_left >= 0) ? frames_left : 0;
        }
        block = g_ai_cur_block;
        block->mode_timer = (u16)wait;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    block->mode_timer = (u16)(block->mode_timer - 1);
    if ((s16)block->mode_timer > 0)
        return;
    block->held = btn::A;  // A
    block->mode = ai_mode::EngageNearbyOpponent;  // mode 1 (engage) set inline, entered at its step 1
    block->step = 0;
    s16 opp_state = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->step = 1;
    block->opp_state_at_mode = opp_state;
}

// N64 0x800B1440: AI mode 31: holds R (block) while the opponent's attack plays out.
// - Step 0: holds R (0x10).
// - Step 1: while the CPU is in state 0x40 or 0x41 (block / block hit), keeps holding R until the opponent
//   leaves the state it had when the mode started or its animation is within 3 frames of the anim player
//   byte +0x36C; then (or when the CPU is in any other state) mode 0.
// No Mercy: ai_mode_46_hold_block (0x801047C4).
void ai_mode_31_hold_block() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::R;  // R
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state < state::CrouchAfterGetUp && self_state >= state::Blocking) {  // 0x40 block, 0x41 block hit
        Wrestler *o = g_ai_opp;
        if (block->opp_state_at_mode == o->state) {
            if (!((s32)o->anim_player[4] - 3 < (s32)o->anim_frame)) {  // +0x36C (u8)
                block->held = btn::R;  // R
                return;
            }
        }
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = o->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B1530: AI mode 32: waits out a timer, then holds R (0x10) and waits out the block.
// - Step 0: sets the timer (block u16 +0x0E) to ai_block_timer's result; with no wait it goes straight to
//   mode 31 (block).
// - Step 1: counts the timer down and, at 0 or below, holds R (0x10) and goes to step 2.
// - Step 2: waits while the CPU is in state 0x40 (block), then mode 0.
// No Mercy: ai_mode_47_block_dive (0x80104860). Medium confidence.
void ai_mode_32_block_dive() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 1) {
        block->mode_timer = (u16)(block->mode_timer - 1);
        if ((s16)block->mode_timer > 0)
            return;
        block->held = btn::R;  // R
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step == 0) {
        s16 wait = ai_block_timer();
        block = g_ai_cur_block;
        block->mode_timer = (u16)wait;
        if (wait == 0) {
            block->mode = ai_mode::HoldBlock;  // mode 31 (block)
            block->step = 0;
            block->flags &= ~(u32)ai_flags::ModeBits;
            block->opp_state_at_mode = g_ai_opp->state;
            return;
        }
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state == state::Blocking)  // 0x40 block
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800B1634: the block wait for AI mode 32: when the opponent's situation class is 6, 23 or 17 and a
// skill roll passes, the frames before the opponent's hit window (hit_start, anim player byte +0x370, minus
// anim_frame, minus 1), not below 0; otherwise 0.
// No Mercy: ai_block_timer (0x80104B2C).
s16 ai_block_timer() {
    AiBlock *block = g_ai_cur_block;
    s16 opp_class = block->opp_class;
    s32 wait = 0;
    if (!(opp_class == 6 || opp_class == 23) && opp_class != 17)
        return (s16)wait;
    if (!chance_check(block->skill))
        return (s16)wait;
    Wrestler *o = g_ai_opp;
    s32 frames_left = (s32)o->anim_player[8] - (s32)(u16)o->anim_frame - 1;  // +0x370 (u8) - anim_frame (read u16) - 1
    wait = ((s16)frames_left >= 0) ? frames_left : 0;  // the sign mask is taken from the low 16 bits
    return (s16)wait;
}

// N64 0x800B16D0: AI mode 33: walk at the opponent until close.
// - Step 0: when the CPU has flags_lo 0x100 and its ring zone differs from the opponent's, mode 21 (apron);
//   otherwise keep the d-pad toward the opponent (dir8 table 0x800E3CF0) in the block's u16 +0x0A, step 1.
// - Step 1: hold that d-pad. The reach is the opponent's body_radius_toward + 85 when its situation class is 8,
//   else 125; under the reach (block f32 +0x3C), mode 0. Then, independently, mode 0 when the opponent's
//   state changed since the mode started, and mode 0 when the CPU is not standing.
// No Mercy: ai_mode_48_approach_downed (0x80104BB8).
void ai_mode_33_approach_downed() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        Wrestler *self = g_ai_self;
        u32 hi_bits = self->flags_hi & 0;  // ? the mask on flags_hi is 0: never set
        u32 lo_bits = self->flags_lo & flags_lo::OnFloor;
        if (hi_bits != 0 || lo_bits != 0) {
            if (block->self_zone != block->opp_zone) {
                block->mode = ai_mode::HeadForRing;  // mode 21 (apron)
                block->step = 0;
                block->flags &= ~(u32)ai_flags::ModeBits;
                block->opp_state_at_mode = g_ai_opp->state;
                return;
            }
        }
        s32 dir = dir8_to(&g_ai_self->point_120, &g_ai_opp->point_120);
        block = g_ai_cur_block;
        // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
        block->mode_buttons = mem_u16(A_DIR8_BUTTONS + (u32)((s32)(s16)dir * 2));
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    block->held = block->mode_buttons;
    f32 reach;
    if (block->opp_class == 8) {
        Wrestler *o = g_ai_opp;
        f32 body_dist = body_radius_toward(&o->pos, &g_ai_self->point_120, o->facing);
        reach = (f32)((f64)body_dist + 85.0);
    } else {
        reach = 125.0f;
    }
    block = g_ai_cur_block;
    if (block->dist < reach) {
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->flags &= ~(u32)ai_flags::ModeBits;
        block->opp_state_at_mode = g_ai_opp->state;
    }
    block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    if (block->opp_state_at_mode != o->state) {
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = o->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
    }
    if (g_ai_self->state == state::Standing)  // standing
        return;
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B18E0: AI mode 34: a taunt (stick to 80), held while the CPU stays in state 0x17.
// - Step 0: sets the far-stick value (block s8 +0x0C, not an axis) to 80: the taunt input.
// - Step 1: goes to mode 0 when the opponent's state changed since the mode started, and (independently)
//   when the CPU is not in state 0x17 (taunt).
// No Mercy: ai_mode_49_taunt (0x80104CDC).
void ai_mode_34_taunt_hold() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->stick[0] = 80;
        block = g_ai_cur_block;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    Wrestler *o = g_ai_opp;
    if (block->opp_state_at_mode != o->state) {
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = o->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
    }
    if (g_ai_self->state == state::Taunt)  // 0x17 taunt
        return;
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B1BB8: AI mode 36: step 0 holds C-left (0x02); step 1 goes to mode 0 once the CPU leaves state 0x30
// (FlipDownedOpponentAttacker: steps to the downed opponent's side and turns it over).
// No Mercy: ai_mode_52_c_left (0x801050D0).
void ai_mode_36_c_left() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::CLeft;  // C-left
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state == state::FlipDownedOpponentAttacker)  // 0x30: turning the downed opponent over
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800B2354: AI mode 39: a long wait, up to 150 frames.
// - Step 0: sets a 150-frame timer (block u16 +0x0E).
// - Step 1: goes to mode 0 when the CPU's situation class is not 1 or the opponent's state changed since the
//   mode started, then (independently) counts the timer down and goes to mode 0 when it drops below 0.
// No Mercy: ai_mode_55_wait_long (0x801057BC).
void ai_mode_39_wait_long() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->mode_timer = 150;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (block->self_class != 1 || block->opp_state_at_mode != g_ai_opp->state) {
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->flags &= ~(u32)ai_flags::ModeBits;
        block->opp_state_at_mode = g_ai_opp->state;
    }
    block = g_ai_cur_block;
    block->mode_timer = (u16)(block->mode_timer - 1);
    if ((s16)block->mode_timer >= 0)
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800B242C: AI mode 40: run away from the opponent.
// - Step 0: hold C-down (0x04) and the d-pad pointing from the opponent to the CPU (dir8 table 0x800E3CF0).
// - Step 1: only when the block's +0x00 is 4. Not running (state 3): step 2. Running: when the block's f32 at
//   +0x48 indexed by the opponent's dir is over 380, or the opponent's situation class is not 17, press the
//   whole d-pad (0x0F00) and go to step 2.
// - Step 2: running, press the whole d-pad; in state 4 (run rebound), wait; otherwise mode 0.
// No Mercy: ai_mode_56_dodge_dive (0x80105854). Medium confidence.
void ai_mode_40_dodge_dive() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 1) {
        if (block->a00 != 4)
            return;
        if (g_ai_self->state != state::Running) {  // not running
            block->step = (s16)(step + 1);
            return;
        }
        s16 dir = g_ai_opp->dir;
        // the original does not check
        if ((u32)dir >= 4) RV_UNDECOMPILED("ai_mode_40_dodge_dive: opponent dir indexes past the block's four f32 at +0x48");
        f32 corner_dist;
        corner_dist = block->corners[(s32)dir];  // +0x48
        if (!(380.0 < (f64)corner_dist)) {
            if (block->opp_class == 17)
                return;
        }
        block->pressed = btn::DPad;  // the whole d-pad
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step == 0) {
        s32 away_dir = dir8_to(&g_ai_opp->point_120, &g_ai_self->point_120);
        block = g_ai_cur_block;
        // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
        block->held = (u16)(mem_u16(A_DIR8_BUTTONS + (u32)((s32)(s16)away_dir * 2)) | btn::CDown);  // and C-down
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 2)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state == state::Running) {  // run
        block->pressed = btn::DPad;  // the whole d-pad
        return;
    }
    if (self_state == state::RunningRopeRebound)  // run rebound
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800B25B4: AI mode 41: at a turnbuckle (block +0x00 = 4), holds the d-pad toward the opponent's
// corner (u16 table 0x800E3CE0 by the opponent's dir) while standing, and with the opponent in state 10 at step
// 3, 4 or 7 and that corner within 160, goes to AI mode 1; otherwise back to mode 0.
// - Step 0: with block +0x00 = 4, block +0x0A = the d-pad for the opponent's dir; holds block +0x0A; step 1.
// - Step 1: holds block +0x0A. Not standing (state 1): mode 0. Block +0x00 not 4: nothing more. Opponent in
//   state 10, step 3 / 4 / 7: corner distance (block corners[opponent dir]) under 160 -> mode 1, else wait.
//   Opponent anywhere else: mode 0.
// No Mercy: ai_mode_57_move_to_corner (0x80105934).
void ai_mode_41_move_to_corner() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        if (block->a00 == 4) {
            // 0x800E3CE0: u16 diagonal d-pad per corner (4 entries), indexed by the opponent's dir.
            block->mode_buttons = mem_u16(A_CORNER_DPAD + (u32)((s32)g_ai_opp->dir * 2));
        }
        AiBlock *cur_block = g_ai_cur_block;
        u16 next_step = (u16)cur_block->step + 1;
        cur_block->held = cur_block->mode_buttons;
        cur_block->step = (s16)next_step;
        return;
    }
    if (step != 1)
        return;
    block->held = block->mode_buttons;
    if (g_ai_self->state != step) {  // not standing (state 1): mode 0
        Wrestler *o = g_ai_opp;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->flags &= ~(u32)ai_flags::ModeBits;
        block->opp_state_at_mode = o->state;
        return;
    }
    if (block->a00 != 4)
        return;
    Wrestler *o = g_ai_opp;
    if (o->state == state::TurnbucklePerch && ((u32)((u16)o->state_step) - 3 < 2 || o->state_step == 7)) {
        // the original does not check
        if ((u32)o->dir >= 4) RV_UNDECOMPILED("corner index (opponent dir) out of range");
        f32 corner_dist;
        corner_dist = block->corners[o->dir];  // +0x48, indexed by the opponent's dir
        if (!((f64)corner_dist < 160.0))
            return;
        block->mode = ai_mode::EngageNearbyOpponent;  // mode 1
        block->step = 0;
        block->opp_state_at_mode = o->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    AiBlock *cur_block = g_ai_cur_block;
    o = g_ai_opp;
    cur_block->mode = ai_mode::Think;  // mode 0 (think)
    cur_block->step = 0;
    cur_block->opp_state_at_mode = o->state;
    cur_block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B2740: AI mode 42: at a turnbuckle (block +0x00 = 4), holds the d-pad toward the opponent's corner with
// C-down (| 0x04) to run, then presses the four d-pad bits (0x0F00), which stops the run.
// - Step 0: with block +0x00 = 4, holds the d-pad for the opponent's dir (u16 table 0x800E3CE0) | 0x04; step 1.
// - Step 1: running (state 3): with block +0x00 = 4 and the opponent in state 10 at step 3 / 4 / 7, presses 0x0F00
//   and goes to step 2 only when its corner is within 160; with the opponent anywhere else, presses
//   0x0F00 and goes to step 2. Rebound (state 4): nothing. Any other state: mode 0. Then the step 2 tail runs.
// - Step 2 (and the tail of step 1): running: presses 0x0F00; rebound: nothing; else mode 0.
// No Mercy: ai_mode_57_move_to_corner (0x80105934). Medium confidence.
void ai_mode_42_move_to_corner_run() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        if (block->a00 == 4) {
            // 0x800E3CE0: u16 diagonal d-pad per corner, indexed by the opponent's dir; | 0x04 (C-down).
            block->held = mem_u16(A_CORNER_DPAD + (u32)((s32)g_ai_opp->dir * 2)) | btn::CDown;
        }
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (s16)((u16)cur_block->step + 1);
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {  // running
            if (block->a00 == 4) {
                Wrestler *o = g_ai_opp;
                if (o->state == state::TurnbucklePerch && ((u32)((u16)o->state_step) - 3 < 2 || o->state_step == 7)) {
                    // the original does not check
                    if ((u32)o->dir >= 4) RV_UNDECOMPILED("corner index (opponent dir) out of range");
                    f32 corner_dist;
                    corner_dist = block->corners[o->dir];  // +0x48, indexed by the opponent's dir
                    if ((f64)corner_dist < 160.0) {
                        block->pressed = btn::DPad;
                        block->step = (s16)((u16)block->step + 1);
                    }
                } else {
                    AiBlock *cur_block = g_ai_cur_block;
                    cur_block->pressed = btn::DPad;
                    cur_block->step = (s16)((u16)cur_block->step + 1);
                }
            }
        } else if (self_state != state::RunningRopeRebound) {  // neither running nor rebounding: mode 0, then the tail
            AiBlock *cur_block = g_ai_cur_block;
            Wrestler *o = g_ai_opp;
            cur_block->mode = ai_mode::Think;  // mode 0 (think)
            cur_block->step = 0;
            cur_block->opp_state_at_mode = o->state;
            cur_block->flags &= ~(u32)ai_flags::ModeBits;
        }
    } else if (step != 2) {
        return;
    }
    // Step 2, and the end of step 1.
    s16 self_state = g_ai_self->state;
    if (self_state == state::Running) {  // running
        g_ai_cur_block->pressed = btn::DPad;
        return;
    }
    if (self_state == state::RunningRopeRebound)  // rebounding
        return;
    AiBlock *cur_block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    cur_block->mode = ai_mode::Think;  // mode 0 (think)
    cur_block->step = 0;
    cur_block->opp_state_at_mode = o->state;
    cur_block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B2BDC: AI mode 45 (tag): walks toward the partner and tags in.
// - Holds the d-pad toward the partner (slot ^ 1; dir8 table 0x800E3CF0) while the partner's flags_lo 0x80
//   is set; otherwise mode 0.
// - With the partner in state 1 or 0x81 and within 80, presses 0x08 (C-up: the tag).
// - Stays while the CPU stands (state 1); otherwise mode 0.
// No Mercy: ai_mode_61_walk_to_partner (0x80105D14).
void ai_mode_45_tag() {
    Wrestler *self = g_ai_self;
    u8 partner_byte = (u8)(self->slot ^ 1);
    s32 partner_slot = (s8)partner_byte;
    if ((u32)partner_slot >= 4) RV_UNDECOMPILED("partner slot out of range");  // the original does not check
    s32 dir = dir8_to(&self->point_120, &g_wrestlers[partner_slot].point_120);
    AiBlock *block = g_ai_cur_block;
    // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
    block->held = mem_u16(A_DIR8_BUTTONS + (u32)((s32)(s16)dir * 2));
    // 64-bit flag test of the partner: the flags_hi half is masked with 0 (never set).
    if ((g_wrestlers[partner_slot].flags_hi & 0) == 0 && (g_wrestlers[partner_slot].flags_lo & flags_lo::OnApron) == 0) {
        Wrestler *o = g_ai_opp;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->flags &= ~(u32)ai_flags::ModeBits;
        block->opp_state_at_mode = o->state;
        return;
    }
    s16 partner_state = g_wrestlers[partner_slot].state;
    if (partner_state == state::Standing || partner_state == state::ApronPartnerWaiting) {
        f32 distance = vec_xz_dist_angle(&g_ai_self->point_120, &g_wrestlers[partner_slot].point_120, nullptr);
        if ((f64)distance < 80.0)
            g_ai_cur_block->pressed = btn::CUp;  // 0x08 (C-up)
        if (g_ai_self->state == state::Standing)
            return;
    }
    AiBlock *cur_block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    cur_block->mode = ai_mode::Think;  // mode 0 (think)
    cur_block->step = 0;
    cur_block->opp_state_at_mode = o->state;
    cur_block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B2D9C: AI mode 46: holds C-down (0x04) to start a run, then A while running, and ends on state 4 / 99.
// - Step 0: holds 0x04; step 1.
// - Step 1: state 3: holds A (0x8000). State 4: step 3. State 99: step 2. Anything else: mode 0.
// - Step 2: stays while in state 99, else mode 0.
// - Step 3 (by the CPU's state): 3: holds and presses R (0x10); 4 and 23 (0x17): nothing; 6 and 43 (0x2B): the
//   far-stick byte +0x0C = 80 (the taunt input); anything else: mode 0.
// No Mercy: ai_mode_62_go_outside (0x80105FC8). Medium confidence.
void ai_mode_46_go_outside() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::CDown;  // 0x04 (C-down)
        block->step = (s16)((u16)block->step + 1);
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {
            block->step = 3;
            return;
        }
        if (self_state == state::Running) {
            block->held = btn::A;  // A
            return;
        }
        if (self_state == state::RunningMoveOffTheSide) {
            block->step = (s16)(step + 1);
            return;
        }
    } else if (step == 2) {
        if (g_ai_self->state == state::RunningMoveOffTheSide)
            return;
        Wrestler *o = g_ai_opp;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->flags &= ~(u32)ai_flags::ModeBits;
        block->opp_state_at_mode = o->state;
        return;
    } else if (step == 3) {
        // Jump table 0x800E52B8 on (s16)(state - 3), 41 entries.
        u32 table_index = (u32)(s32)(s16)((u16)g_ai_self->state - 3);
        if (table_index < 41) {
            switch (table_index) {
            case 0:  // state 3
                g_ai_cur_block->held = btn::R;  // 0x10 (R)
                g_ai_cur_block->pressed = btn::R;
                return;
            case 1:   // state 4
            case 20:  // state 23
                return;
            case 3:   // state 6
            case 40:  // state 43
                g_ai_cur_block->stick[0] = 80;
                return;
            default:
                break;
            }
        }
    } else {
        return;
    }
    AiBlock *cur_block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    cur_block->mode = ai_mode::Think;  // mode 0 (think)
    cur_block->step = 0;
    cur_block->opp_state_at_mode = o->state;
    cur_block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B2F40: AI mode 47: with flags_lo 0x40 and a chance of 15 x block +0x28, runs (d-pad for the opponent's
// ring quarter, u16 table 0x800E3CE0, | C-down 0x04), climbs to the turnbuckle (state 10) holding C-down, and
// from the top acts on the opponent's state.
// - Step 0: the flag and the chance: block +0x0A = that d-pad | 0x04, held = it, step 1; else mode 0.
// - Step 1 (by the CPU's state): 10: step 2. 3, 137, 138: holds block +0x0A. 4: step 4. Else mode 0.
// - Step 2: in state 10 holds 0x04 and at state step 4 goes to step 3; else mode 0.
// - Step 3: in state 10: the opponent in state 44 / 45: with block +0x28 at 31 or more and chance_check(200),
//   holds 0x04 and the far-stick byte +0x0C = 80 (the taunt, move 193). Opponent elsewhere: when chance_check(500)
//   fails, holds 0x04 and presses R (0x10), which climbs down. In every other case nothing is held: the dive.
//   Not in state 10: mode 0.
// - Step 4: state 3: presses 0x0F00; state 4: nothing; else mode 0.
// No Mercy: ai_mode_65_run_to_corner_and_climb (0x801068AC).
void ai_mode_47_run_to_corner_and_climb() {
    s16 step = g_ai_cur_block->step;
    // Jump table 0x800E5360 on the step, 5 entries.
    switch ((u32)(s32)step) {
    case 0: {
        Wrestler *self = g_ai_self;
        // 64-bit flag test: the flags_hi half is masked with 0 (never set).
        if ((self->flags_hi & 0) != 0 || (self->flags_lo & flags_lo::InRing) != 0) {
            if (chance_check((s16)(g_ai_cur_block->opp_escape_p * 15))) {
                AiBlock *block = g_ai_cur_block;
                // 0x800E3CE0: u16 d-pad per quarter (4 entries), indexed by the opponent's ring quarter.
                u16 dpad = mem_u16(A_CORNER_DPAD + (u32)((s32)block->opp_quarter * 2));
                block->step = (s16)((u16)block->step + 1);
                dpad |= btn::CDown;  // | 0x04 (C-down)
                block->mode_buttons = dpad;
                block->held = dpad;
                return;
            }
        }
        break;
    }
    case 1: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::TurnbucklePerch) {
            AiBlock *block = g_ai_cur_block;
            block->step = (s16)((u16)block->step + 1);
            return;
        }
        if (self_state == state::RunningRopeRebound) {
            g_ai_cur_block->step = 4;
            return;
        }
        if (self_state == state::Running || self_state == state::LeapOverDownedOpponent || self_state == state::RunningLeapOverDownedOpponent) {
            AiBlock *block = g_ai_cur_block;
            block->held = block->mode_buttons;
            return;
        }
        break;
    }
    case 2: {
        Wrestler *self = g_ai_self;
        if (self->state != state::TurnbucklePerch)
            break;
        AiBlock *block = g_ai_cur_block;
        block->held = btn::CDown;  // 0x04 (C-down)
        if (self->state_step == 4)
            block->step = (s16)((u16)block->step + 1);
        return;
    }
    case 3: {
        if (g_ai_self->state != state::TurnbucklePerch)
            break;
        s16 opp_state = g_ai_opp->state;
        if (opp_state < state::OffBalance && opp_state >= state::LyingDown) {
            if (g_ai_cur_block->opp_escape_p < 31)
                return;
            if (chance_check(200)) {
                AiBlock *block = g_ai_cur_block;
                block->held = btn::CDown;  // 0x04 (C-down)
                block->stick[0] = 80;
            }
            return;
        }
        if (!chance_check(500)) {
            AiBlock *block = g_ai_cur_block;
            block->held = btn::CDown;  // 0x04 (C-down)
            block->pressed = btn::R;  // 0x10 (R)
        }
        return;
    }
    case 4: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {
            g_ai_cur_block->pressed = btn::DPad;
            return;
        }
        if (self_state == state::RunningRopeRebound)
            return;
        break;
    }
    default:
        return;
    }
    AiBlock *cur_block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    cur_block->mode = ai_mode::Think;  // mode 0 (think)
    cur_block->step = 0;
    cur_block->opp_state_at_mode = o->state;
    cur_block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B36A8: AI mode 49: holds C-down (0x04) to run, holds B (0x4000) once running at state step 2 within
// 150 of the opponent, then presses the four d-pad bits (0x0F00) while running.
// - Step 0: holds 0x04; step 1.
// - Step 1: state 3: at state step 2 and block distance under 150, holds 0x4000 and step 2. State 4: step 2.
//   Anything else: mode 0.
// - Step 2 (by the CPU's state): 3: presses 0x0F00; 4, 6, 7, 38 (0x26): nothing; anything else: mode 0.
// No Mercy: ai_mode_68_run (0x8010711C).
void ai_mode_49_running_strike() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        u16 next_step = (u16)block->step + 1;
        block->held = btn::CDown;  // 0x04 (C-down)
        block->step = (s16)next_step;
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        s16 self_state = self->state;
        if (self_state == state::Running) {
            if (self->state_step != 2)
                return;
            if ((f64)block->dist_p < 150.0) {
                u16 next_step = (u16)block->step + 1;
                block->held = btn::B;  // B
                block->step = (s16)next_step;
            }
            return;
        }
        if (self_state == state::RunningRopeRebound) {
            block->step = (s16)(step + 1);
            return;
        }
    } else if (step == 2) {
        // Jump table 0x800E53A0 on (s16)(state - 3), 36 entries.
        u32 table_index = (u32)(s32)(s16)((u16)g_ai_self->state - 3);
        if (table_index < 36) {
            switch (table_index) {
            case 0:  // state 3
                g_ai_cur_block->pressed = btn::DPad;
                return;
            case 1:   // state 4
            case 3:   // state 6
            case 4:   // state 7
            case 35:  // state 38
                return;
            default:
                break;
            }
        }
    } else {
        return;
    }
    AiBlock *cur_block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    cur_block->mode = ai_mode::Think;  // mode 0 (think)
    cur_block->step = 0;
    cur_block->opp_state_at_mode = o->state;
    cur_block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B37F8: AI mode 50: waits a delay, then presses A or B (500 chance) once; stays while in state 0x5D.
// - Step 0: the delay base / spread: 15 / 7 when the opponent has flags_lo 0x80000; else from the tables at
//   0x800E377C / 0x800E3788 (u16) by the CPU's header byte +0x18 / 3, replaced by 15 / 5 on chance_check(100).
//   Timer (block u16 +0x0E) = base + rand % (2 x spread) - spread; step 1.
// - Step 1: counts the timer down; below 0 presses A (0x8000) on chance_check(500), else B (0x4000); step 2.
// - Step 2: stays while in state 93 (0x5D), else mode 0.
// No Mercy: ai_mode_69_kick_catch (0x8010735C).
void ai_mode_50_kick_catch() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        u16 base = 15;
        u16 spread;
        Wrestler *o = g_ai_opp;
        // 64-bit flag test: the flags_hi half is masked with 0 (never set).
        if ((o->flags_hi & 0) != 0 || (o->flags_lo & flags_lo::FinisherMode) != 0) {
            spread = 7;
        } else {
            // The wrestler's 64-byte header (attrs holds its N64 address), byte +0x18 (s8), / 3 (truncated).
            s32 kind = (s8)(mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
            base = mem_u16(0x800E377Cu + (u32)(kind * 2));    // u16 delay base per kind
            spread = mem_u16(0x800E3788u + (u32)(kind * 2));  // u16 delay spread per kind
            if (chance_check(100)) {
                base = 15;
                spread = 5;
            }
        }
        s32 roll = (s16)rand_pool_next();
        s32 range = (s32)(s16)spread * 2;
        // The original's div traps (break 7) on a zero range, as RV_REM does. The spread table 0x800E3788 is
        // {10, 15, 15, 15, 15, 0}: zero only for kind 5 (header byte 15..17), or past the table. The -1 / INT_MIN
        // trap cannot fire (range is even, roll is an s16).
        s32 jitter = RV_REM(roll, range);
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (s16)((u16)cur_block->step + 1);
        cur_block->mode_timer = (u16)(base + jitter - spread);
        return;
    }
    if (step == 1) {
        block->mode_timer = (u16)(block->mode_timer - 1);
        if ((s16)block->mode_timer >= 0)
            return;
        if (chance_check(500))
            g_ai_cur_block->pressed = btn::A;  // A
        else
            g_ai_cur_block->pressed = btn::B;  // B
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (s16)((u16)cur_block->step + 1);
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state == state::CaughtLegHolder)  // 0x5D
        return;
    Wrestler *o = g_ai_opp;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = o->state;
}

// N64 0x800B3A08: AI mode 51: picks A (0x8000) or B (0x4000) on chance_check(500) into block +0x0A, then holds it
// while in state 94 (0x5E); any other state: mode 0.
// No Mercy: ai_mode_70_leg_caught (0x801074E4).
void ai_mode_51_leg_caught() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        if (chance_check(500))
            g_ai_cur_block->mode_buttons = btn::A;  // A
        else
            g_ai_cur_block->mode_buttons = btn::B;  // B
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (s16)((u16)cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state == state::CaughtLegHeld) {  // 0x5E
        block->held = block->mode_buttons;
        return;
    }
    Wrestler *o = g_ai_opp;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = o->state;
}

// N64 0x800B3AD8: the reflex press factor by the CPU's perceived own health (block +0x16): 0.45 at 129 or more,
// 0.55 from 65 to 128, 0.65 below 65.
// No Mercy: ai_struggle_rate (0x80107584).
f32 ai_struggle_rate(AiBlock *block) {
    s16 health = block->self_health_p;
    if (health >= 129)
        return 0.45f;  // 0x3EE66666
    if (health < 65)
        return 0.65f;  // 0x3F266666
    return 0.55f;      // 0x3F0CCCCD
}

// N64 0x800B3B24: AI mode 52: holds Down (0x0400) every frame; when the CPU's point_120 z (+0x74) is under 330,
// first drops to mode 0 (the hold is still written).
// No Mercy: ai_mode_71_walk_down (0x8010761C).
void ai_mode_52_walk_down() {
    if ((f64)g_ai_self->point_120.z < 330.0) {
        AiBlock *block = g_ai_cur_block;
        Wrestler *o = g_ai_opp;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = o->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
    }
    g_ai_cur_block->held = btn::DDown;  // Down
}

// N64 0x800B3B90: AI mode 53: walks along the floor (d-pad held) toward a corner by the CPU's own ring
// zone, comparing its point_120 x or z with +-330; slot 2 heads the other way from the others. Reaching
// quarter 2 (slot 2) or 0 (other slots) from the right zone ends the mode (mode 0).
// - Slot 2: zone 0 D-down (x < -330) or D-left; zone 1 D-left (z < -330) or D-down; zone 2 D-left and
//   zone 3 D-down, ending the mode in quarter 2.
// - Other slots: zone 0 D-right and zone 1 D-up, ending the mode in quarter 0; zone 2 D-up (x > 330) or
//   D-right; zone 3 D-right (z > 330) or D-up.
// No Mercy: ai_mode_72_walk_to_team_corner (0x80107668).
void ai_mode_53_walk_to_team_corner() {
    Wrestler *w = g_ai_self;
    AiBlock *block = g_ai_cur_block;
    u16 dpad;
    bool end_mode = false;
    s16 zone = block->self_zone;
    if ((s8)w->slot == 2) {  // lb
        if (zone == ring_side::Far) {
            dpad = ((f64)w->point_120.x < -330.0) ? btn::DDown : btn::DLeft;  // D-down : D-left
        } else if (zone == ring_side::Right) {
            dpad = ((f64)w->point_120.z < -330.0) ? btn::DLeft : btn::DDown;  // D-left : D-down
        } else if (zone == ring_side::Near) {
            dpad = btn::DLeft;  // D-left
            end_mode = (block->self_quarter == ring_corner::NearLeft);
        } else if (zone == ring_side::Left) {
            dpad = btn::DDown;  // D-down
            end_mode = (block->self_quarter == ring_corner::NearLeft);
        } else {
            // ? the original stores a2 as it came in from ai_update's call (never set here).
            RV_UNDECOMPILED("ai_mode_53_walk_to_team_corner: own zone outside 0-3 stores an unset register");
        }
    } else {
        if (zone == ring_side::Far) {
            dpad = btn::DRight;  // D-right
            end_mode = (block->self_quarter == ring_corner::FarRight);
        } else if (zone == ring_side::Right) {
            dpad = btn::DUp;  // D-up
            end_mode = (block->self_quarter == ring_corner::FarRight);
        } else if (zone == ring_side::Near) {
            dpad = (330.0 < (f64)w->point_120.x) ? btn::DUp : btn::DRight;  // D-up : D-right
        } else if (zone == ring_side::Left) {
            dpad = (330.0 < (f64)w->point_120.z) ? btn::DRight : btn::DUp;  // D-right : D-up
        } else {
            // ? the original stores a2 as it came in from ai_update's call (never set here).
            RV_UNDECOMPILED("ai_mode_53_walk_to_team_corner: own zone outside 0-3 stores an unset register");
        }
    }
    if (end_mode) {
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->flags &= ~(u32)ai_flags::ModeBits;
        block->opp_state_at_mode = g_ai_opp->state;
    }
    g_ai_cur_block->held = dpad;  // held even on the frame the mode ends
}

// N64 0x800B3D5C: AI modes 54 and 55: by the opponent's flags_lo 0x200000 (mode 54: set, mode 55: clear)
// holds C-left (0x0002) and waits for its own state 48, then presses B (0x4000) in state 1; otherwise skips
// to the wait. Leaves the mode (mode 0) when the state is not the one expected.
// - Step 0: mode 54 with the opponent's flags_lo 0x200000, or mode 55 without it: held 0x0002, step 1;
//   otherwise step 2.
// - Step 1: own state 48 → step 2; otherwise mode 0.
// - Step 2: own state 43 or 48 waits; state 1 holds 0x4000, step 3; any other mode 0.
// - Step 3: own state 85 waits; otherwise mode 0.
// No Mercy: ai_mode_73_c_left_at_downed_opponent (0x80107854).
void ai_mode_54_c_left_then_strike() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    switch (step) {
    case 0: {
        bool face_down = (g_ai_opp->flags_lo & flags_lo::FaceDown) != 0;
        bool hold_c_left = (block->mode == ai_mode::CLeftAtDownedOpponentVariant1) ? face_down : !face_down;
        if (!hold_c_left) {
            block->step = 2;
            return;
        }
        block->held = btn::CLeft;  // C-left
        block->step = (s16)(block->step + 1);
        return;
    }
    case 1:
        if (g_ai_self->state != state::FlipDownedOpponentAttacker)
            break;  // mode 0
        block->step = (s16)(step + 1);
        return;
    case 2: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::SettleAfterAnimation || own_state == state::FlipDownedOpponentAttacker)
            return;
        if (own_state == state::Standing) {
            block->held = btn::B;  // B
            block->step = (s16)(block->step + 1);
            return;
        }
        block = g_ai_cur_block;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    case 3:
        if (g_ai_self->state == state::BareHandedGroundAttack)
            return;
        break;  // mode 0
    default:
        return;
    }
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800B4264: AI modes 57 to 60: by the opponent's flags_lo 0x200000 (modes 57 / 59: clear, 58 / 60:
// set) hands over to mode 13; otherwise holds C-left (0x0002), waits for its own state 48, holds A (0x8000)
// through states 43 / 48 and waits out states 58 / 60. Leaves the mode (mode 0) when the state is not the
// one expected.
// - Step 0: modes 57 / 59 with the flag clear, or 58 / 60 with it set: mode 13, step 0. Otherwise (and in
//   any other mode) held 0x0002 (the other modes skip that) and the next step.
// - Step 1: own state 48 → step 2; otherwise mode 0.
// - Step 2: own state 43 or 48 holds 0x8000; 58 or 60 → step 3; any other mode 0.
// - Step 3: own state 58 or 60 waits; otherwise mode 0.
void ai_mode_57_c_left_or_ground_hold() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    switch (step) {
    case 0: {
        s16 mode = block->mode;
        if (mode == ai_mode::GroundGrappleFaceUp || mode == ai_mode::GroundGrappleFaceUpAlternate ||
            mode == ai_mode::GroundGrappleFaceDown || mode == ai_mode::GroundGrappleFaceDownAlternate) {
            bool face_down = (g_ai_opp->flags_lo & flags_lo::FaceDown) != 0;
            bool hand_over = (mode == ai_mode::GroundGrappleFaceUp || mode == ai_mode::GroundGrappleFaceUpAlternate)
                                 ? !face_down
                                 : face_down;
            if (hand_over) {
                block = g_ai_cur_block;
                block->mode = ai_mode::Grapple;  // mode 13
                block->step = 0;
                block->opp_state_at_mode = g_ai_opp->state;
                block->flags &= ~(u32)ai_flags::ModeBits;
                return;
            }
            g_ai_cur_block->held = btn::CLeft;  // C-left
        }
        block = g_ai_cur_block;
        block->step = (s16)(block->step + 1);
        return;
    }
    case 1:
        if (g_ai_self->state != state::FlipDownedOpponentAttacker)
            break;  // mode 0
        block->step = (s16)(step + 1);
        return;
    case 2: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::FlipDownedOpponentAttacker || own_state == state::SettleAfterAnimation) {
            g_ai_cur_block->held = btn::A;  // A
            return;
        }
        if (own_state == state::GroundGrappleAttacker || own_state == state::GroundHoldAttacker) {
            block = g_ai_cur_block;
            block->step = (s16)(block->step + 1);
            return;
        }
        block = g_ai_cur_block;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    case 3: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::GroundGrappleAttacker || own_state == state::GroundHoldAttacker)
            return;
        break;  // mode 0
    }
    default:
        return;
    }
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800C2B20: resets the slot's eight 8-byte strike reach records (64 bytes per slot from 0x800FABE8):
// f32 150.0 at +0, s16 15 at +4, s16 0 at +6.
void ai_strike_reach_reset(s8 slot) {
    u32 slot_offset = (u32)((s32)slot << 6);
    for (s16 i = 0; i < 8; i++) {
        u32 rec = A_AI_MOVE_REACH + slot_offset + (u32)((s32)i * 8);
        mem_wf32(rec, 150.0f);
        mem_w16(rec + 4, 15);
        mem_w16(rec + 6, 0);
    }
}

// N64 0x800C5FBC: the CPU learns a strike's reach: on the move's hit frame (anim_player[8], +0x370), the distance
// from the striker's position to its striking point (move_params byte 0x0B, +0x397: the point index; -1 the
// position) plus 15 goes into the slot's reach record for the strike kind, as does the frame; later strikes
// average with what is there, and the record counts them.
// - Kind by move: 5 / 157 -> 0, 6 / 159 -> 1, 161 -> 2, 163 -> 3, 165 -> 4, 175 -> 5, 176 -> 6, 4 / 172 -> 7;
//   any other move: nothing.
// - The records: 0x800FABE8 + slot * 64 + kind * 8: f32 reach, s16 frame (+4), u16 count (+6).
void ai_learn_strike_reach(Wrestler *w) {
    if (w->anim_frame != (s32)w->anim_player[8])  // lbu +0x370
        return;
    u8 slot = w->slot;
    s16 kind;
    switch (w->move_num) {
    case 5: case 157: kind = 0; break;
    case 6: case 159: kind = 1; break;
    case 161: kind = 2; break;
    case 163: kind = 3; break;
    case 165: kind = 4; break;
    case 175: kind = 5; break;
    case 176: kind = 6; break;
    case 4: case 172: kind = 7; break;
    default: return;
    }
    s32 joint = (s32)(s8)w->move_params[0x0B];  // +0x397, lb
    // The wrestler's points from +0x4C, 16 bytes apart (index 0 is +0x5C, -1 the position).
    // A signed offset (lb, sll, addiu, addu): not wf, whose u32 offset would wrap on a 64-bit host.
    f32 distance = vec_xz_dist_angle(&w->pos, (Vec3 *)((u8 *)w + (0x5C + 16 * joint)), nullptr);
    f32 reach = (f32)((f64)distance + 15.0);  // 0x800E60A8
    // 0x800FABE8: per-slot 64-byte records of eight 8-byte strike-reach entries (the CPU's learnt reach).
    u32 rec = A_AI_MOVE_REACH + (u32)((s32)(s8)slot * 64) + (u32)(kind * 8);
    if (mem_s16(rec + 6) == 0) {
        mem_wf32(rec, reach);
        mem_w16(rec + 4, (u16)w->anim_player[8]);
    } else {
        f32 sum = mem_f32(rec) + reach;
        mem_wf32(rec, (f32)((f64)sum * 0.5));  // 0x800E60B0
        s32 frame = (s32)mem_s16(rec + 4) + (s32)w->anim_player[8];
        mem_w16(rec + 4, (u16)(frame / 2));  // srl 31 / addu / sra 1: rounds toward zero
    }
    mem_w16(rec + 6, (u16)(mem_u16(rec + 6) + 1));
}

// N64 0x800D3650: the eight-way direction (0-7) from one point to another: vec_xz_dist_angle's angle (4096 a
// turn) plus 0x1100, divided by 512 (truncating), & 7.
// No Mercy: dir8_to (0x8012E1E4).
s32 dir8_to(Vec3 *from, Vec3 *to) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } toward;  // sp+16: vec_xz_dist_angle's out record
    vec_xz_dist_angle(from, to, &toward);
    return ((toward.angle + 4352) / 512) & 7;
}
}  // namespace revenge
