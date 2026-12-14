// rv_counter.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_counter.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800A4274: state 0x59, its strike countered: the counterer's side of a countered strike.
// No Mercy: state_65_strike_countered (0x800E9C44). Differences:
// - The move test reads the opponent's move flag word (+0x3AC 0x01000000) and goes to step 2 by setting the step and
//   the rerun bit (flags_lo 0x10000000) with no flag or slide.
// - Step 1 keeps to the opponent with pair_follow (4.0, joints 0xFFFFE) and, when the animation ends, applies its
//   last frame and calls wrestler_settle_pose, then move_aftermath_check(opponent, self, 2) while the move numbers
//   match (no move events).
// - Step 2 only keep_in_bounds_self (4.0) and the same end-of-animation calls (no slide).
// Steps:
// - Step 0: take the opponent's move number; flagged moves go to step 2 this frame; else the opponent's move
//   animation 1, placed against the opponent, and on into step 1.
// - Step 1: slide with the pair and follow the opponent; at the end of the animation, the aftermath.
// - Step 2: kept in bounds; at the end of the animation, the same end calls.
void state_59_strike_counter_defender() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    switch (w->state_step) {
    case 0:
        w->move_num = o->move_num;
        if (o->move & 0x01000000) {
            w->state_step = 2;
            w->flags_lo |= flags_lo::RunAgain;  // rerun the state this frame
            return;
        }
        wrestler_set_anim(w, (s16)anim_style(o, 1), 2);
        pair_scripted_place(w, o);
        w->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(w, nullptr);
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_settle_pose(w);
            if (w->move_num == o->move_num)
                move_aftermath_check(o, w, 2);
        }
        return;
    case 2:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_settle_pose(w);
        }
        return;
    default:
        return;
    }
}

// N64 0x800A4028: state 0x58, countering a strike with a timed R. The move by counter_bits; then the move's
// animation, sliding on the spot for moves with flag 0x01000000 or following the opponent otherwise, and at the end
// of the animation the hit and, unless the move goes on, the settle state.
// No Mercy: state_64_counter_strike (0x800E9A54). Differences:
// - The bits and moves differ: bits 0x1BE take the opponent's slot and moves 158/160/162/164/166/7/8 (bits
//   0x02..0x100, the highest set bit wins); else the own slot and move 153, or the move in move_params byte 0x17
//   (+0x3A3) for bit 0x01 (no random pick, no finisher roll).
// - Revenge sets the move with wrestler_start_move, then move_stat_count(w, 0) and move_use_count.
// - Step 1 follows the opponent with pair_follow (no state_move_step) and does the end of the move inline
//   (apply_damage, move_chain_check, settle 0x2B) where No Mercy calls move_event(ctx, 0x2480).
// Steps:
// - Step 0: pick slot and move by counter_bits, start the move, place on the pelvis, the move's animation 0; step 1.
// - Step 1: slide (flagged moves) or follow the opponent; at the end of the animation, apply the hit; if
//   move_chain_check says no follow-up, clear pair_slot and flags_lo 0x40000000 and settle.
void state_58_strike_counter_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        u16 counters = w->counter_bits;
        u8 slot;
        // unreachable default: 0x1BE is exactly the tested bits, so one always sets a2 (last set bit wins)
        s32 move = 0;
        if (counters & counter_bits::StrikeBack) {
            slot = g_cur_opp_slot;
            if (counters & counter_bits::StrongStrike157) move = 158;
            if (counters & counter_bits::StrongStrike159) move = 160;
            if (counters & counter_bits::RunningStrike161) move = 162;
            if (counters & counter_bits::RunningStrike163) move = 164;
            if (counters & counter_bits::RunningStrike165) move = 166;
            if (counters & counter_bits::StrongStrike5) move = 7;
            if (counters & counter_bits::StrongStrike6) move = 8;
        } else {
            slot = g_cur_slot;
            move = 153;
            if (counters & counter_bits::Kick)
                move = w->move_params[0x17];  // +0x3A3, read as an unsigned byte
        }
        wrestler_start_move(g_cur_wrestler, (s8)slot, (s16)move);
        move_stat_count(g_cur_wrestler, 0);
        move_use_count(g_cur_wrestler);
        wrestler_move_pos_to_pelvis(g_cur_wrestler);
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_wrestler, 0), 2);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        if (w->move & 0x01000000) {
            wrestler_slide(w, 4.0f);
            keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        } else {
            pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
        }
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, g_cur_opponent);
        if ((u8)move_chain_check(g_cur_wrestler, g_cur_opponent) != 0)
            return;
        w = g_cur_wrestler;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFF;  // ? a 64-bit mask's high word: a no-op load/and/store
        w->flags_lo &= ~flags_lo::PairLeader;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B
        return;
    default:
        return;
    }
}

// N64 0x800A47C4: state 0x5C, the roll dodging a dive (animation 3773), then back to recovering.
// No Mercy: state_68_dive_dodge (0x800E9F90). The busy bit is flags_hi 0x10 (with a no-op or of flags_lo); the
// animation is 3773; step 1 keeps in bounds and calls wrestler_to_recover every frame instead of move_event(ctx, 0).
void state_5C_dive_dodge() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;
    w->flags_lo |= 0;  // ? a 64-bit or's low word: a no-op load/or/store
    if (w->state_step == 0) {
        wrestler_set_anim(w, 3773, 3);
        g_cur_wrestler->state_step++;
    } else if (w->state_step == 1) {
        keep_in_bounds_self(w, 1.0f, 0, 0xFFFFE);
        wrestler_to_recover(g_cur_wrestler);
    }
}

// N64 0x800A4864: state 0x5D, holding a caught kick (animation 3774), the holder picking A or B in time.
// No Mercy: state_69_catch_holder (0x800EA01C). Differences:
// - Follows the opponent with pair_follow (4.0, joints 0xFFFFE) instead of state_bounds.
// - Step 0 sets the animation first, calls move_stat_count(w, 33) and move_use_count, then places.
// - No strong roll (no state_flags 0x10, no move 185): the timer is 30 when the opponent has flags_lo 0x80000 (No
//   Mercy's finisher mode), else 90.
// - A (0x8000) is move 155, B (0x4000) move 156.
// - Step 4 does the move end inline (as state_58_strike_counter_attacker) where No Mercy calls move_event(ctx, 0x2480).
// Steps:
// - Step 0: animation, start the hold, place against the opponent; on into step 1.
// - Step 1: once in place, the timer: 30 or 90 frames; step 2.
// - Step 2: A or B pressed: state_flags 0x02 and move 155 / 156, step 3; else count down, out of time:
//   state_flags 0x04.
// - Step 3: the move's animation 0.
// - Step 4: at the end of the animation, the hit; if move_chain_check says no follow-up, clear pair_slot and
//   flags_lo 0x40000000 and settle.
void state_5D_caught_leg_holder() {
    pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    Wrestler *w = g_cur_wrestler;
    switch ((u32)(s32)w->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, 3774, 2);
        move_stat_count(g_cur_wrestler, 33);
        move_use_count(g_cur_wrestler);
        pair_scripted_place(g_cur_wrestler, g_cur_opponent);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1: {
        if ((u8)pair_slide_step(g_cur_wrestler, nullptr) == 0)
            return;
        Wrestler *o = g_cur_opponent;
        // ? the high word is tested against 0 (always false): a 64-bit flag test
        if ((o->flags_hi & 0) != 0 || (o->flags_lo & flags_lo::FinisherMode) != 0)
            g_cur_wrestler->count_timer = 30;
        else
            g_cur_wrestler->count_timer = 90;
        g_cur_wrestler->state_step++;
        return;
    }
    case 2: {
        u16 pressed = g_cur_pressed;
        if (pressed & (btn::A | btn::B)) {
            w = g_cur_wrestler;
            w->state_flags |= 0x02;
            wrestler_start_move(w, (s8)w->slot, (pressed & btn::A) ? 155 : 156);
            g_cur_wrestler->state_step++;
            return;
        }
        w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer < 0)
            w->state_flags |= 0x04;
        return;
    }
    case 3:
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_wrestler, 0), 2);
        g_cur_wrestler->state_step++;
        return;
    case 4:
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, g_cur_opponent);
        if ((u8)move_chain_check(g_cur_wrestler, g_cur_opponent) != 0)
            return;
        w = g_cur_wrestler;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFF;  // ? a 64-bit mask's high word: a no-op load/and/store
        w->flags_lo &= ~flags_lo::PairLeader;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B
        return;
    default:
        return;
    }
}

// N64 0x800A4AD8: state 0x5E, its kick caught (animation 3775). When the holder picks a move, the matching held
// button breaks out; a break-out or the holder's time running out reverses the pair (move 154, 0x5D / 0x5E swapped).
// No Mercy: state_6A_catch_held (0x800EA1E4). Differences:
// - Follows the opponent with pair_follow (4.0, joints 0xFFFFE) instead of state_bounds.
// - Step 0 sets the animation before placing.
// - No strong-roll test (holder state_flags 0x10).
// - A (0x8000) matches the holder's move 155 and B (0x4000) move 156.
// - The reversal is move 154 then move_stat_count(w, 0) and move_use_count.
// - Step 4 does apply_anim_frame, wrestler_settle_pose and move_aftermath_check(opponent, self, 2) inline where No
//   Mercy calls move_event(ctx, 0x1A00).
// Steps:
// - Step 0: animation, place against the holder; on into step 1.
// - Step 1: once in place, step 2.
// - Step 2: holder chose (state_flags 0x02): the held A or B alone matching its move sets state_flags 0x08; else
//   step 3. Holder out of time (0x04) or broken out (0x08): move 154, the pair to 0x5D (self) / 0x5E (holder),
//   both at step 3.
// - Step 3: the holder's move animation 1.
// - Step 4: at the end of the animation, the move's end.
void state_5E_caught_leg_held() {
    pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    Wrestler *w = g_cur_wrestler;
    switch ((u32)(s32)w->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, 3775, 2);
        pair_scripted_place(g_cur_wrestler, g_cur_opponent);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if ((u8)pair_slide_step(g_cur_wrestler, nullptr) == 0)
            return;
        g_cur_wrestler->state_step++;
        return;
    case 2: {
        Wrestler *o = g_cur_opponent;
        if (o->state_flags & 0x02) {
            u16 buttons = g_cur_buttons;
            u16 held_ab = buttons & (btn::A | btn::B);
            if (held_ab != 0 && held_ab != (btn::A | btn::B)) {
                if ((buttons & btn::A) && o->move_num == 155)
                    g_cur_wrestler->state_flags |= 0x08;
                if ((g_cur_buttons & btn::B) && g_cur_opponent->move_num == 156)
                    g_cur_wrestler->state_flags |= 0x08;
            }
            if (!(g_cur_wrestler->state_flags & 0x08)) {
                g_cur_wrestler->state_step++;
                return;
            }
        }
        if (!(g_cur_opponent->state_flags & 0x04) && !(g_cur_wrestler->state_flags & 0x08))
            return;
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_wrestler->slot, 154);
        move_stat_count(g_cur_wrestler, 0);
        move_use_count(g_cur_wrestler);
        wrestler_pair_set_state_move(g_cur_wrestler, state::CaughtLegHolder, g_cur_opponent,
                                     state::CaughtLegHeld);  // 0x5D / 0x5E
        g_cur_wrestler->state_step = 3;
        g_cur_opponent->state_step = 3;
        return;
    }
    case 3:
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_opponent, 1), 2);
        g_cur_wrestler->state_step++;
        return;
    case 4:
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(g_cur_wrestler);
        move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
        return;
    default:
        return;
    }
}

// N64 0x800A5D64: state 0x7C, caught flying: the catcher's move animation 1, sliding in unless the opponent's
// flags78 0x04000000 (a catch in place); at the end of the animation, the move's end.
// No Mercy: state_89_caught_flying (0x800EAA08). Differences:
// - The in-place bit is flags78 0x04000000.
// - Step 1 does apply_anim_frame, wrestler_settle_pose and move_aftermath_check(opponent, self, 2) at the end of the
//   animation inline where No Mercy calls move_event(ctx, 0x1A00).
void state_7C_catch_flyer_defender() {
    Wrestler *w = g_cur_wrestler;
    if (w->state_step == 0) {
        Wrestler *o = g_cur_opponent;
        if (o->flags78 & flags78::CatchInPlace) {
            wrestler_set_anim(g_cur_wrestler, (s16)anim_style(o, 1), 3);
        } else {
            wrestler_set_anim(g_cur_wrestler, (s16)anim_style(o, 1), 2);
            pair_scripted_place(g_cur_wrestler, g_cur_opponent);
        }
        g_cur_wrestler->state_step++;
    } else if (w->state_step == 1) {
        if (!(g_cur_opponent->flags78 & flags78::CatchInPlace))
            pair_slide_step(w, nullptr);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(g_cur_wrestler);
        move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
    }
}

}  // namespace revenge
