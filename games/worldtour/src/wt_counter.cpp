// wt_counter.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_counter.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800AE7E8: state 0x51, countering a caught strike: picks the counter move by counter_bits, plays its
// animation 0 and follows the opponent; at the end of the animation, the hit and, unless the move goes on,
// the settle state.
// Revenge: state_58_strike_counter_attacker (0x800A4028). Differences:
// - Bits 0x17C take the opponent's slot and moves 140-144 / 7 / 8 (bits 0x04..0x200, the last set bit wins;
//   0x200 is tested only when one of 0x17C is set); else the own slot and move 136, +2 for bit 0x01, +1 for
//   bit 0x02 (Revenge: 153 or the move's next_slot).
// - The move is set with wrestler_start_move and its animation is move_anim_id(w, 0); no stat count, no
//   use count. After placing on the pelvis, facing = the s32 at 0x800F072C (the angle toward the opponent).
// - Step 1 always follows the opponent (no slide branch); at the end, after move_chain_check says no, the anim
//   frame is applied and 0x27 set before flags_lo 0x4000000 is cleared and pair_slot set to -1.
void state_51_strike_counter_attacker() {
    switch (g_cur_wrestler->state_step) {
    case 0: {
        u16 counters = g_cur_wrestler->counter_bits;  // lhu +0x30
        s8 slot;
        s16 move = 0;  // sp+52, not initialised by the original: 0x17C always has one of the tested bits set
        if (counters & counter_bits::StrikeBack) {
            slot = g_cur_opp_slot;
            if (counters & counter_bits::StrongStrike123) move = 140;
            if (counters & counter_bits::StrongStrike124) move = 141;
            if (counters & counter_bits::RunningStrike125) move = 142;
            if (counters & counter_bits::RunningStrike126) move = 143;
            if (counters & counter_bits::RunningStrike128) move = 144;
            if (counters & counter_bits::StrongStrike5) move = 7;
            if (counters & counter_bits::StrongStrike6) move = 8;
        } else {
            slot = g_cur_slot;
            move = 136;
            if (counters & counter_bits::Kick) move = (s16)(move + 2);
            if (counters & counter_bits::CounterRollWon) move = (s16)(move + 1);
        }
        wrestler_start_move(g_cur_wrestler, slot, move);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        wrestler_move_pos_to_pelvis(g_cur_wrestler);
        // 0x800F072C: s32, the angle toward the opponent (Revenge's A_FACING_TO_OPPONENT).
        g_cur_wrestler->facing = mem_s32(A_FACING_TO_OPPONENT);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        if (move_chain_check(g_cur_wrestler, g_cur_opponent) != 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        g_cur_wrestler->flags_lo &= ~flags_lo::PairLeader;  // pair leader off (64-bit and: hi -1)
        g_cur_wrestler->pair_slot = -1;
        return;
    default:
        return;
    }
}

// N64 0x800AFEFC: state 0x6D, pulling down an opponent on the turnbuckle, an apron partner at its corner (0x73
// step 3) or a diver (0x5D-0x61): move 103 when the opponent faces within 1024 of its corner's angle, else 104;
// plays the move's animation 0 while sliding into place; the hit lands on the last frame (anim_frames_left 1),
// and at the end, unless move_chain_check carries on, it settles and unlinks.
// Revenge: the group's counterpart state_7C_catch_flyer_defender (0x800A5D64) is not this function (pairing
// wrong); it is Revenge's state_7B_catch_flyer_attacker (0x800A5BA4). Against that:
// - The corner angle is taken by the opponent's dir (copied to the own dir only after the move is set).
// - No rear flag for move 104.
// - The move is set with wrestler_start_move and move_stat_count(w, null, 0) follows the animation (no use
//   count); move_use_count runs before move_chain_check.
// - The end sets 0x27 before clearing flags_lo 0x4000000 and pair_slot.
// Steps:
// - Step 0: angle_diff(opponent facing, s32 at 0x800E7060 + 4 x opponent dir); move by its size; set the move,
//   its animation 0 (mode 2), the stat count, dir = opponent's dir, pair_scripted_place(self, null); step 1, and
//   on into step 1.
// - Step 1: pair_slide_step(self, null); at anim_frames_left 1 apply_damage(self, self, opponent); at the end
//   move_use_count, move_chain_check(self, opponent); if 0: anim_end_apply, 0x27, flags_lo 0x4000000
//   cleared, pair_slot -1.
// Revenge: state_7B_catch_flyer_attacker (0x800A5BA4).
void state_6D_catch_flyer_attacker() {
    switch (g_cur_wrestler->state_step) {
    case 0: {
        // s32 per dir at 0x800E7060: the corner's angle (Revenge's A_CORNER_IN_ANGLES); dir not checked.
        s32 diff = angle_diff(g_cur_opponent->facing,
                              mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)g_cur_opponent->dir));
        s32 gap = abs_i(diff);
        s16 move;
        if (gap < 1024)
            move = 103;
        else
            move = 104;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        move_stat_count(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->dir = g_cur_opponent->dir;
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    }
    case 1:
        pair_slide_step(g_cur_wrestler, nullptr);
        if (g_cur_wrestler->anim_frames_left == 1)
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        move_use_count(g_cur_wrestler);
        if (move_chain_check(g_cur_wrestler, g_cur_opponent) != 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        g_cur_wrestler->flags_lo &= ~flags_lo::PairLeader;  // pair leader off (64-bit and: hi -1)
        g_cur_wrestler->pair_slot = -1;
        return;
    default:
        return;
    }
}

// N64 0x800AEB30: state 0x52, the striker whose strike was caught: plays the receiving part (animation 1)
// of the blocker's counter move, placed against the blocker, following it; at the end of the animation the
// neutral state by pose and the move's aftermath.
// Revenge: state_5B_weapon_take_away_defender (0x800A4660) is not the same function (it hard-codes the
// weapon take-away animations by counter_bits); this is Revenge's state_59_strike_counter_defender
// (0x800A4274), from which it differs:
// - no move number copied from the opponent and no flagged-move path (Revenge's step 2), so the aftermath
//   is not gated on the move numbers matching;
// - step 0 ends the frame (Revenge falls through into step 1).
// - Step 0: the opponent's move animation 1 in mode 2, pair_scripted_place against the opponent, step 1.
// - Step 1: pair_slide_step, pair_follow (4.0, 0, 0xFFFFE); at the end of the animation its last frame,
//   the neutral state by pose and move_aftermath_check(opponent, self, 2).
// Revenge: state_59_strike_counter_defender (0x800A4274).
void state_52_strike_counter_defender() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 anim = move_anim_id(g_cur_opponent, 1);
        wrestler_set_anim(w, anim, 2);
        pair_scripted_place(w, g_cur_opponent);
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 1:
        pair_slide_step(w, nullptr);
        pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        move_aftermath_check(g_cur_opponent, w, 2);
        break;
    }
}

// N64 0x800B0168: state 0x6E, pulled down off the turnbuckle or the apron corner, or out of a dive (the pair of
// 0x6D): plays animation 1 of the puller's move (mode 3); at the end of it the pose settles, the wrestler goes
// neutral by its pose and move_aftermath_check(puller, self, 2) runs.
// Revenge: state_7C_catch_flyer_defender (0x800A5D64).
void state_6E_catch_flyer_defender() {
    s16 anim = move_anim_id(g_cur_opponent, 1);
    wrestler_set_anim(g_cur_wrestler, anim, 3);
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    anim_end_apply(g_cur_wrestler);
    wrestler_settle_pose(g_cur_wrestler);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);  // result not used
}
}  // namespace wt
