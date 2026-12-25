// wm_grapple.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_grapple.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800EF5A4: state 0x13, the attacker's side of the rope lock-up push from the apron: the handler only
// passes the context block (0x801588F0) to its worker (0x80129A30, shared with state 0x11).
// No Mercy: state_11_apron_lockup_c_down (0x8011BAC4). The body is not here: it is the worker 0x80129A30,
// state_11_ropes_lockup_push_from_ring_attacker_body.
void state_13_ropes_lockup_push_from_apron_attacker() {
    state_11_ropes_lockup_push_from_ring_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF5C4: state 0x14, the defender pushed in the rope lock-up from the apron: the handler only passes
// the context block (0x801588F0) to its worker (0x80129D9C, shared with state 0x12).
// No Mercy: state_12_apron_lockup_pushed (0x8011BDD8). The body is not here: it is the worker 0x80129D9C,
// state_12_ropes_lockup_push_from_ring_defender_body.
void state_14_ropes_lockup_push_from_apron_defender() {
    state_12_ropes_lockup_push_from_ring_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1FD0: state 0x53, the grapple attempt: the handler only passes the context block (0x801588F0)
// to its worker (0x801337D0, named state_53_grapple_attempt_body in the symbols).
// No Mercy: state_50_grapple_attempt (0x80125900). The body is not here: it is the worker 0x801337D0.
void state_53_grapple_attempt() {
    state_53_grapple_attempt_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1FF0: state 0x54, the wrestler who won the lock-up: the handler only passes the context block
// (0x801588F0) to its worker (0x801350A0, named state_54_lockup_attacker_body in the symbols).
// No Mercy: state_51_grapple_attacker (0x80127390). The body is not here: it is the worker 0x801350A0.
void state_54_lockup_attacker() {
    state_54_lockup_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F2010: state 0x55, the wrestler held in the lock-up: the handler only passes the context block
// (0x801588F0) to its worker (0x801355D0, named state_55_lockup_defender_body in the symbols).
// No Mercy: state_52_grapple_defender (0x801278C4). The body is not here: it is the worker 0x801355D0.
void state_55_lockup_defender() {
    state_55_lockup_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F244C: state 0x64, a move's follow-up with a walk, attacker: the handler only passes the context
// block (0x801588F0) to its worker (0x801373BC, named state_64_move_follow_up_walk_attacker_body in the
// symbols).
// No Mercy: state_59_move_walk_attacker (0x80129128). The body is not here: it is the worker 0x801373BC.
void state_64_move_follow_up_walk_attacker() {
    state_64_move_follow_up_walk_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F246C: state 0x65, the receiver of a move's follow-up: the handler only passes the context block
// (0x801588F0) to its worker (0x801379D4, named state_65_move_follow_up_defender_body in the symbols).
// No Mercy: state_5A_move_follow_up_defender (0x801297E0). The body is not here: it is the worker 0x801379D4.
void state_65_move_follow_up_defender() {
    state_65_move_follow_up_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F2568: state 0x67, the runner caught.
// No Mercy: state_5C_runner_countered (0x800E9480). The bounds come first here (No Mercy: last), there is
// no move_table_break call, and pair_scripted_place takes a third argument (0).
// - Every frame first: the pair's bounds.
// - Step 0: takes the catcher's move as the defender (move_anim_id 1, mode 2) and the slide to it
//   (pair_scripted_place).
// - Then every frame: the slide and the move events (0x1A00).
void state_67_catch_whipped_runner_defender() {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    switch (g_cur_wrestler->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_opponent, 1), 2);
        pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(g_cur_wrestler, nullptr);
        move_event(A_CUR_SLOT, 6656);  // 0x1A00
        break;
    default:
        break;
    }
}

// N64 0x800F3B68: state 0x8B, held from behind: the handler only passes the context block (0x801588F0)
// to its worker (0x8012779C, named state_8B_rear_hold_defender_body in the symbols).
// No Mercy: state_80_rear_held (0x8011A06C). The body is not here: it is the worker 0x8012779C.
void state_8B_rear_hold_defender() {
    state_8B_rear_hold_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3B88: state 0x8C, carrying the opponent: the handler only passes the context block (0x801588F0)
// to its worker (0x80133020, named state_8C_carry_attacker_body in the symbols).
// No Mercy: state_81_carry (0x80125190). The body is not here: it is the worker 0x80133020.
void state_8C_carry_attacker() {
    state_8C_carry_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3BC8: state 0x8E, the double-team's lead attacker: its place, the move (163 / 164 / 165 by the
// grapple_flags kind bits), its animation, the slide into place, then the bounds and the move's events.
// No Mercy: state_83_double_team_a (0x800EA574). What differs:
// - No grapple_flags 0x08 catch branch (the move is always 163 / 164 / 165, and when none of 0x1000 / 0x2000 /
//   0x4000 is set the move register is not set at all).
// - The animation part is set by two plain ifs (0x3000: bit 15, then 0x4000: bit 7, the second winning).
// - Step 0 also calls 0x800F6964 after stats_slot_count (kind 65, no opponent).
// - Step 2 has no move_table_break.
// - Step 0: pose_flags 0x2000, the place, the move, the animation (move_anim_id, mode 2), statistic 65, then
//   on into step 1.
// - Step 1: the slide into place; when it ends, the next step.
// - Step 2: state_bounds with the opponent and rec_d, the events (0).
void state_8E_double_team_first_attacker() {
    g_cur_wrestler->pose_flags |= pose_flags::InMove;  // in a move
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        double_team_place(A_CUR_SLOT);  // the context block at 0x801588F0
        u32 flags = g_cur_wrestler->grapple_flags;
        // ? the original leaves the move (s0) unset when none of 0x1000 / 0x2000 / 0x4000 is set: it then
        // passes whatever the caller left in s0. 0 here.
        s16 move = 0;
        if (flags & grapple_flags::DoubleTeamFront)
            move = 163;
        if (flags & grapple_flags::DoubleTeamBothRear)
            move = 164;
        if (flags & grapple_flags::DoubleTeamOneRear)
            move = 165;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move);  // start the move (No Mercy wrestler_start_move)
        flags = g_cur_wrestler->grapple_flags;
        // ? the part (s2) is likewise unset when neither 0x3000 nor 0x4000 is set (the caller's s2). 0 here.
        s16 part = 0;
        if (flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear))
            part = (s16)((flags >> 15) & 1);
        if (flags & grapple_flags::DoubleTeamOneRear)
            part = (s16)((flags >> 7) & 1);
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, part), 2);
        stats_slot_count(g_cur_wrestler, 65);
        stats_count_landed(g_cur_wrestler);
        g_cur_wrestler->state_step++;
    } else if (step != 1) {
        if (step == 2) {
            state_bounds(g_cur_wrestler, g_cur_opponent, g_cur_rec_d, 0);
            move_event(A_CUR_SLOT, 0);
        }
        return;
    }
    // Step 1 (and step 0 straight on): the slide into place.
    if ((s8)double_team_slide(A_CUR_SLOT))
        g_cur_wrestler->state_step++;
}

// N64 0x800F3D78: state 0x8F, the double-team's partner: placed as the lead, playing the animation of rec_d's
// move, the slide, then the bounds and the events; spirit by rec_d's move +7 when they end.
// No Mercy: state_84_double_team_b (0x800EA6E4). What differs:
// - The animation part is set by two plain ifs (0x3000: bit 15, then 0x4000: bit 7) and is left unset when
//   neither is set.
// - Step 0 counts statistic 65 (no opponent) and calls 0x800F6964.
// - Step 2 has no move_table_break (the spirit from rec_d's move is the same).
// - Step 0: pose_flags 0x2000, the place, the animation (move_anim_id of rec_d, mode 2), statistic 65, then on.
// - Step 1: the slide into place; when it ends, the next step.
// - Step 2: state_bounds with the opponent and rec_d; when the events end the move, the spirit.
void state_8F_double_team_partner() {
    g_cur_wrestler->pose_flags |= pose_flags::InMove;  // in a move
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        double_team_place(A_CUR_SLOT);  // the context block at 0x801588F0
        u32 flags = g_cur_wrestler->grapple_flags;
        // ? the part (s0) is unset when neither 0x3000 nor 0x4000 is set (the caller's s0). 0 here.
        s16 part = 0;
        if (flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear))
            part = (s16)((flags >> 15) & 1);
        if (flags & grapple_flags::DoubleTeamOneRear)
            part = (s16)((flags >> 7) & 1);
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_rec_d, part), 2);
        stats_slot_count(g_cur_wrestler, 65);
        stats_count_landed(g_cur_wrestler);
        g_cur_wrestler->state_step++;
    } else if (step != 1) {
        if (step == 2) {
            state_bounds(g_cur_wrestler, g_cur_opponent, g_cur_rec_d, 0);
            if ((s8)move_event(A_CUR_SLOT, 0))
                wrestler_add_spirit(g_cur_wrestler, mem_s8(g_cur_rec_d->move + 7));  // the move's spirit
        }
        return;
    }
    // Step 1 (and step 0 straight on): the slide into place.
    if ((s8)double_team_slide(A_CUR_SLOT))
        g_cur_wrestler->state_step++;
}

// N64 0x800F4034: state 0x92, pulled down from above: the handler only passes the context block
// (0x801588F0) to its worker (0x8013F6EC, named state_92_grapple_from_floor_defender_body in the symbols).
// No Mercy: state_87_pulled_from_above (0x801333E4). The body is not here: it is the worker 0x8013F6EC.
void state_92_grapple_from_floor_defender() {
    state_92_grapple_from_floor_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F46D8: state 0xA1, grappled from the floor onto the apron: the handler only passes the context
// block (0x801588F0) to its worker (0x8013F8E4, named state_A1_grapple_from_floor_to_apron_defender_body in
// the symbols).
// No Mercy: state_9D_floor_to_apron_grappled (0x80133624). The body is not here: it is the worker 0x8013F8E4.
void state_A1_grapple_from_floor_to_apron_defender() {
    state_A1_grapple_from_floor_to_apron_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F6FC0: what a grapple move chains into when it ends (ctx: the context block; self at +0x08, the
// opponent at +0x0C). Returns 1 when it set new states, 0 for a move without a follow-up.
// No Mercy: move_chain_check (0x800ECEEC). Much differs:
// - An end pose 16 / 17 pairs the two into states 0x62 / 0x63 before anything else (reversal_flags untouched).
// - With end pose 6 and no follow-up, trait StyleShoot pairs them into 0x5E / 0x5F instead of the
//   lock-up, and the lock-up uses 5775 / 5776.
// - The move flag word is at move +0x1C.
// - The pin / hold pairs (0x4D / 0x4E, 0x4B / 0x4C) count no statistic and set update_flags 0x01 on both.
// - The follow-up counter table leaves the bits unset for 181 / 182 / 185 / 200 / 202.
// - 108-123 run with no reversal check (grapple_flags 0x100).
// - After the random sets (as No Mercy) there is no reversal at all: move flags 0x1800 with
//   place_action_flags 0x08 pair into 0x64 / 0x65 (anim mode 3), with 0x1800 and not 0x08 the move becomes 287, and
//   the rest pair into 0x6A / 0x6B.
// - The paired endings set place_action_flags 0x01 and update_flags 0x02 on both.
// - End pose 16 / 17: both apply the end, states 0x62 / 0x63, update_flags 0x01 on both.
// - Both reversal_flags & 0xF8. End pose 6 and no follow-up (move +4): with trait StyleShoot states 0x5E / 0x5F
//   (grapple_flags 0x880 plus the opponent's 0x04); else the lock-up 0x54 / 0x55 at step 2 (11909 / 11910 in No
//   Mercy; 5775 / 5776 here), count_timer 210 / 150 by the strong bit.
// - Move flags 0x1E00: the ending heights, the opponent's +0x74 from g_move_anims, pin (0x200) or hold.
// - Follow-ups 186 / 188 / 190: strong strike (0x23) at step 1; 192-198: running shoulder block (0x07).
// - 180-203: the counter bits, states 0x6F / 0x70. 108-123: the move, 0x58 / 0x59.
// - 73-76 / 77-80 picked at random; the move; then 0x64 / 0x65, or 0x6A / 0x6B.
s32 move_chain_check(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    if ((u32)(w->anim_player[7] - 16) < 2) {  // the anim player's end pose (No Mercy anim_player[AP_END_POSE])
        anim_end_apply(w);
        anim_end_apply(o);
        wrestler_pair_set_state(w, state::MountAttacker, o, state::MountDefender);  // pair states 0x62 / 0x63 (No Mercy wrestler_pair_set_state_now)
        w->update_flags |= update_flags::RunAgain;
        o->update_flags |= update_flags::RunAgain;
        return 1;
    }
    w->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal);
    o->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal);
    s16 follow = mem_s16(w->move + 4);  // the move's follow-up
    s32 move_id = follow;
    if (w->anim_player[7] == 6 && follow == 0) {
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) {
            w->grapple_flags = (o->grapple_flags & grapple_flags::Strong) | (grapple_flags::Rear | grapple_flags::Lockup);
            wrestler_pair_set_state(w, state::TackleStrikeExchangeAttacker, o, state::TackleStrikeExchangeDefender);  // pair states 0x5E / 0x5F
        } else {
            // Back into the lock-up.
            anim_end_apply(w);
            anim_end_apply(o);
            // ? inlined in the original: state 84, step / scratch_flags / +0x420 / +0x0E 0,
            // input_apron_dpad(w, 0, 0, 0, 0), update_flags &= ~1 then | 0x10, pose_flags &= ~0x20, misc_flags &=
            // ~0x10, +0x4C &= ~1, place_action_flags |= 1 (step 2 stored after input_apron_dpad): what
            // wrestler_set_state does.
            wrestler_set_state(w, state::LockupAttacker);  // state_54_lockup_attacker
            w->state_step = 2;
            w->grapple_flags = (o->grapple_flags & grapple_flags::Strong) | (grapple_flags::Rear | grapple_flags::Lockup);
            w->count_timer = (w->grapple_flags & grapple_flags::Strong) ? 210 : 150;
            wrestler_set_anim(w, 5775, 1);
            // ? inlined in the original as above, for state 85 (count_timer and grapple_flags cleared after
            // input_apron_dpad, before the flag words): what wrestler_set_state does.
            wrestler_set_state(o, state::LockupDefender);  // state_55_lockup_defender
            o->count_timer = 0;
            o->grapple_flags = 0;
            o->state_step = 2;
            wrestler_set_anim(o, 5776, 1);
            return 1;
        }
    } else if (mem_u32(w->move + 0x1C) & 0x1E00) {
        // The move ends in a pin (record flag 0x200) or a hold.
        anim_end_height(w);
        anim_end_height(o);
        o->fall_move = (s16)(mem_u16(A_MOVE_ANIMS + 1096u * (u32)(s32)(s8)w->move_slot + 2u * (u32)(s32)w->move_num));  // No Mercy's fall_move
        if (mem_u32(w->move + 0x1C) & 0x200)
            wrestler_pair_set_state(w, state::PinFromMoveAttacker, o, state::PinFromMoveDefender);  // state_4D_pin_from_move_attacker / state_4E_pin_from_move_defender
        else
            wrestler_pair_set_state(w, state::GroundHoldAttacker, o, state::GroundHoldDefender);  // state_4B_ground_hold_attacker / state_4C_ground_hold_defender
        w->update_flags |= update_flags::RunAgain;
        o->update_flags |= update_flags::RunAgain;
        return 1;
    } else {
        if (follow == 0)
            return 0;
        if (follow == 186 || follow == 188 || follow == 190) {
            w->pair_slot = -1;
            w->update_flags &= (u16)~update_flags::PairLeader;
            anim_end_apply(w);
            // ? inlined in the original: state 35, the resets, input_apron_dpad, the flag words with
            // update_flags | 0x11: what wrestler_set_state_now does; step 1 stored after.
            wrestler_set_state_now(w, state::StrongStrike);  // state_23_strong_strike
            w->state_step = 1;
            return 1;
        }
        if (follow == 192 || follow == 194 || follow == 196 || follow == 198) {
            w->pair_slot = -1;
            w->update_flags &= (u16)~update_flags::PairLeader;
            anim_end_apply(w);
            // ? inlined in the original, as above: what wrestler_set_state_now does; step 1 stored after.
            wrestler_set_state_now(w, state::RunningShoulderBlock);  // state_07_running_shoulder_block
            w->state_step = 1;
            return 1;
        }
        anim_end_apply(w);
        anim_end_apply(o);
        if ((u16)(move_id - 180) < 24) {
            // A counter: the bits by the follow-up (jump table 0x8014F930).
            // ? the original leaves the bits (s4) unset for the table's cases 1, 2, 5, 6, 8, 10 ... 22: the
            // caller's s4. Of those only 181 / 182 / 185 / 200 / 202 get here (the even 186-198 returned
            // above). 0 here.
            u32 bits = 0;
            switch ((s16)(move_id - 180)) {
            case 0: bits = 0; break;
            case 3: case 4: bits = counter_bits::Kick; break;
            case 7: bits = counter_bits::StrongStrike186; break;
            case 9: bits = counter_bits::StrongStrike188; break;
            case 11: bits = counter_bits::Lunge190; break;
            case 13: bits = counter_bits::Move192; break;
            case 15: bits = counter_bits::Move194; break;
            case 17: bits = counter_bits::Move196; break;
            case 19: bits = counter_bits::Move198; break;
            case 21: bits = counter_bits::Move200; break;
            case 23: bits = counter_bits::Move202; break;
            default: break;
            }
            w->counter_bits = bits;
            wrestler_pair_set_state(w, state::StrikeCounterAttacker, o, state::StrikeCounterDefender);  // state_6F_strike_counter_attacker / state_70_strike_counter_defender
        } else if ((u16)(move_id - 108) < 16) {
            wrestler_start_move(w, w->slot, follow);  // start the move (No Mercy wrestler_start_move)
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            wrestler_set_anim(o, move_anim_id(w, 1), 1);
            w->grapple_flags |= grapple_flags::CornerSlumped;
            wrestler_pair_set_state(w, state::MoveAttacker, o, state::MoveDefender);  // state_58_move_attacker / state_59_move_defender
        } else {
            // 73-76 and 77-80 are sets to pick from at random.
            if ((u16)(move_id - 73) < 4)
                move_id = (s16)rand_pool_next() % 4 + 73;
            if ((u16)(move_id - 77) < 4)
                move_id = (s16)rand_pool_next() % 4 + 77;
            wrestler_start_move(w, w->slot, (s16)move_id);
            if ((mem_u32(w->move + 0x1C) & 0x1800) && (w->place_action_flags & place_action_flags::InRing)) {
                wrestler_set_anim(w, move_anim_id(w, 0), 3);
                wrestler_set_anim(o, move_anim_id(w, 1), 3);
                wrestler_pair_set_state(w, state::MoveFollowUpWalkAttacker, o, state::MoveFollowUpDefender);  // state_64_move_follow_up_walk_attacker / state_65_move_follow_up_defender
            } else {
                if (mem_u32(w->move + 0x1C) & 0x1800)
                    wrestler_start_move(w, w->slot, 287);
                wrestler_set_anim(w, move_anim_id(w, 0), 1);
                wrestler_set_anim(o, move_anim_id(w, 1), 1);
                wrestler_pair_set_state(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);  // state_6A_carry_move_attacker / state_6B_carry_move_defender
            }
        }
    }
    // The paired endings (0x5E, 0x6F, 0x58, 0x64, 0x6A).
    w->place_action_flags |= place_action_flags::Busy;
    o->place_action_flags |= place_action_flags::Busy;
    w->update_flags |= update_flags::Updated;
    o->update_flags |= update_flags::Updated;
    return 1;
}

// N64 0x8010A630: the reversal try of the state 0x5F side in the 0x5E / 0x5F struggle (ctx: the context block,
// self at +0x08, the opponent at +0x0C, the pressed buttons at +0x1E). Called by the 0x5F body, steps 1 and 7.
// Close to grapple_defender_input (0x80136D5C), which sets reversal_flags 0x04 instead. Not No Mercy's reversal_check
// (0x800ED518), which takes the two records, clears both reversal_flags and rolls kind 8 with no press.
// - Nothing with role_flags 0x01, or once tried (reversal_flags 0x08 marks it; step 0 of the 0x5F body clears it).
// - A / B / L / R pressed rolls chance_roll kind 1, which sets reversal_flags 0x02; then it is marked tried.
void struggle_reversal_press(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (w->role_flags & role_flags::RingsideAlly)
        return;
    if (w->reversal_flags & reversal_flags::ReversalTried)
        return;
    if (!(g_cur_pressed & (btn::A | btn::B | btn::L | btn::R)))  // ctx +0x1E: A, B, L or R pressed
        return;
    if ((s8)chance_roll(w, g_cur_opponent, 1))  // ctx +0x0C
        g_cur_wrestler->reversal_flags |= reversal_flags::MoveReversal;  // reversed
    g_cur_wrestler->reversal_flags |= reversal_flags::ReversalTried;  // tried
}

// N64 0x8012779C: the worker of state 0x8B (state_8B_rear_hold_defender passes the context block): held from
// behind by the opponent in state 0x8A.
// No Mercy: state_80_rear_held (0x8011A06C). What differs:
// - Fixed animations here (6353 / 6359 / 6355 / 6361 / 6357 / 6363 / 6365), not the holder's + 1.
// - Step 0 without the apron plays 6359 in mode 0 (No Mercy 12642, mode 6).
// - Step 3 sets +0x58 0x12 (No Mercy action_flags 0x280); step 5 sets place_action_flags 0x01 (No Mercy action_flags
//   Busy).
// - Step 0: from the apron (the holder's grapple_flags 0x20) placed against it with 6353 (mode 2) and on into the
//   slide (step 1); else 6359 and step 2.
// - Step 2: when the animation ends 6355 (apron) / 6361, the escape time (escape_time kind 5, 1.5 times
//   against a strong hold, grapple_flags 0x04) and the mash count reset.
// - Step 3: off the apron +0x58 0x12; when the holder is no longer in 0x8A, on. While it holds: its
//   state_flags 0x04 takes the next step, else the escape time runs out (recover_tick, faster with mashing) and
//   it breaks out (the holder's state_flags 0x02), or with the input byte set the time is put back to 0 and it
//   stays held; kept in bounds off the apron.
// - Step 4: the end animation: 6357 from the apron; 6363 when the holder is still 0x8A with state_flags
//   0x01, else 6365.
// - Step 5: place_action_flags 0x01, bounds 2.0, the events.
void state_8B_rear_hold_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    switch (w->state_step) {
    case 0:
        if (!(o->grapple_flags & grapple_flags::FromApron)) {
            wrestler_set_anim(w, 6359, 0);
            w->state_step = 2;
            return;
        }
        pair_scripted_place(w, o, 0);
        wrestler_set_anim(w, 6353, 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if ((s8)pair_slide_step(w, nullptr))
            w->state_step++;
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (o->grapple_flags & grapple_flags::FromApron) ? 6355 : 6361, 0);
        s16 escape_frames = escape_time(w, o, 5);  // escape time, op 5 (No Mercy escape_time)
        w->escape = escape_frames;
        if (o->grapple_flags & grapple_flags::Strong)  // a strong hold
            w->escape = (s16)(escape_frames + escape_frames / 2);
        mash_count(w, 0, 0);
        w->state_step++;
        return;
    }
    case 3:
        if (!(o->grapple_flags & grapple_flags::FromApron))
            w->hold_flags |= (hold_flags::Held | hold_flags::RearHold);  // ? No Mercy action_flags Held | RearHold
        if (o->state != state::RearHoldAttacker) {  // state_8A_rear_hold_attacker
            w->state_step++;
            return;
        }
        if (o->state_flags & 0x4) {
            wrestler_set_step(w, -1);  // -1: the next step
        } else if ((s8)recover_tick(w, g_cur_pressed)) {  // ctx +0x1E
            if ((s16)g_cur_stick_pushed != 0)  // ctx +0x24, read with lh
                w->escape = 0;
            else
                o->state_flags |= 0x2;
        }
        if (!(o->grapple_flags & grapple_flags::FromApron))
            keep_in_bounds_pair(w, o, nullptr, 2.0f, 2);
        return;
    case 4: {
        s32 anim = 6357;
        if (!(o->grapple_flags & grapple_flags::FromApron)) {
            anim = 6365;
            if (o->state == state::RearHoldAttacker && (o->state_flags & 0x1))  // state_8A_rear_hold_attacker
                anim = 6363;
        }
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
        [[fallthrough]];
    }
    case 5:
        w->place_action_flags |= place_action_flags::Busy;
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80127A28: one frame of walking while holding the opponent (`held`, kept `dist` in front).
// No Mercy: hold_for_partner_walk (0x8011A2E4). What differs:
// - walk_speed takes (w, null, 4); the apron side masks are at 0x8014E2C0 / 0x8014E2C2.
// - At the end the holder's pos x / z is set straight to the held one's pos plus (0, dist) turned by its
//   facing + 2048 (No Mercy works out the difference and translates the holder by it, joints included).
// - The d-pad moves the holder at walk speed: on the apron (grapple_flags 0x20) only along its side (ring_zone & 1:
//   x for even sides, z for odd), else in the eight directions (diagonals x 0.707106781 in f64).
// - The 4.0 slide ignoring the held one, which follows by the same x / z; the pair kept in bounds (2.0).
// - Off the apron A / B turn the pair by +-34 (both facing the same way) and the holder is put `dist`
//   behind the held one.
void hold_for_partner_walk(Wrestler *w, Wrestler *held, u16 buttons, f32 dist) {
    Vec3 start = w->pos;  // the original copies pos and facing (4 words); x and z are used
    // ? the original sets only x and z of the step (y is an unset stack word); wrestler_translate_xz reads only x
    // and z, so 0 here.
    Vec3 step;
    step.x = 0.0f;
    step.y = 0.0f;
    step.z = 0.0f;
    if (w->grapple_flags & grapple_flags::FromApron) {
        u32 odd_side = w->ring_zone & 1;
        // the side's d-pad bits
        u16 side_mask = mem_u16(0x8014E2C0 + 4u * odd_side) | mem_u16(0x8014E2C2 + 4u * odd_side);
        if (buttons & side_mask) {
            f32 speed = walk_speed(w, nullptr, 4);
            if (odd_side != 0) {
                step.x = 0.0f;
                step.z = (buttons & btn::DUp) ? speed : -speed;
            } else {
                step.z = 0.0f;
                step.x = (buttons & btn::DRight) ? speed : -speed;
            }
        }
    } else if (buttons & btn::DPad) {
        f32 speed = walk_speed(w, nullptr, 4);
        if (buttons & btn::DUp)
            step.z = speed;
        if (buttons & btn::DRight)
            step.x = speed;
        if (buttons & btn::DDown)
            step.z = -speed;
        if (buttons & btn::DLeft)
            step.x = -speed;
        if (!(dpad_dir8(buttons) & 1)) {
            step.x = (f32)((f64)step.x * 0.707106781);
            step.z = (f32)((f64)step.z * 0.707106781);
        }
    }
    wrestler_translate_xz(w, &step);  // translate by x / z (No Mercy wrestler_translate)
    wrestler_slide_with(w, held->slot, 4.0f);
    step.x = w->pos.x - start.x;
    step.z = w->pos.z - start.z;
    wrestler_translate_xz(held, &step);
    keep_in_bounds_pair(w, held, nullptr, 2.0f, 2);
    if (w->grapple_flags & grapple_flags::FromApron)
        return;
    s32 turn = (buttons & btn::A) ? 34 : 0;
    if (buttons & btn::B)
        turn = -34;
    s32 facing = angle_add(w->facing, turn);  // angle add, wrapped (No Mercy angle_add)
    w->facing = facing;
    held->facing = facing;
    // ? the offset's y is an unset stack word in the original; point_at_offset does not read it.
    Vec3 offset;
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = dist;
    point_at_offset(&held->pos, &offset, angle_add(held->facing, 2048), &w->pos);
}

// N64 0x80129720: puts the runner (o) at its point_120 moved (1.43, 0, 27.77) along its facing, and the
// whipper (w) 73.5 in front of it.
// No Mercy: whip_place_runner (0x8011B524). Takes the two records (No Mercy the context); no other difference
// found.
void whip_place_runner(Wrestler *w, Wrestler *o) {
    // ? the offsets' y is an unset stack word in the original; point_at_offset does not read it.
    Vec3 offset;
    offset.x = 1.43f;   // 0x3FB70A3D
    offset.y = 0.0f;
    offset.z = 27.77f;  // 0x41DE28F6
    point_at_offset(&o->point_120, &offset, o->facing, &o->pos);
    offset.x = 0.0f;
    offset.z = 73.5f;
    point_at_offset(&o->pos, &offset, o->facing, &w->pos);
}

// N64 0x80129F40: steers the d-pad word at `at` (RDRAM; the caller passes 0x80158A20 + 2 x slot) along the
// ropes of side w->dir.
// No Mercy: rope_push_steer (0x8011BF68). The tables are 0x8014E2D0 / 0x8014E2D8 and the state tested is 17
// (state_11_ropes_lockup_push_from_ring_attacker); o is only passed through to rope_push_targets (the
// caller's a1). No other difference found.
// - The word is limited to the side's two ways (tables 0x8014E2D0 / 0x8014E2D8 by dir).
// - None held: away from anyone there (rope_push_targets), else toward the nearer end of the ropes.
// - It ends as the side's way for the state: returns 1 when that is the second way.
s32 rope_push_steer(Wrestler *w, Wrestler *o, u32 at) {
    u32 table_offset = 2u * (u32)(s32)w->dir;
    u16 a = mem_u16(0x8014E2D0 + table_offset), b = mem_u16(0x8014E2D8 + table_offset);
    u16 side_mask = b | a;
    mem_w16(at, mem_u16(at) & side_mask);
    if (!(mem_u16(at) & btn::DPad)) {
        u16 targets = rope_push_targets(w, o);
        if (targets == 0 || targets == side_mask) {
            switch (w->dir) {
            case 0: mem_w16(at, w->pos.x < 0.0f ? btn::DLeft : btn::DRight); break;
            case 1: mem_w16(at, 0.0f < w->pos.z ? btn::DUp : btn::DDown); break;
            case 2: mem_w16(at, 0.0f < w->pos.x ? btn::DRight : btn::DLeft); break;
            case 3: mem_w16(at, w->pos.z < 0.0f ? btn::DDown : btn::DUp); break;
            default: break;
            }
        } else {
            mem_w16(at, (a & targets) ? b : a);
        }
    }
    u16 first = w->state == state::RopesLockupPushFromRingAttacker ? a : b;   // state_11_ropes_lockup_push_from_ring_attacker
    u16 second = w->state == state::RopesLockupPushFromRingAttacker ? b : a;
    if (first & mem_u16(at)) {
        mem_w16(at, first);
        return 0;
    }
    mem_w16(at, second);
    return 1;
}

// N64 0x8012A1A0: the d-pad bits along the ropes of side w->dir toward any other wrestler (not w, not o, in
// play: +0x02 not -1, place_action_flags 0x18) past 190 on that side.
// No Mercy: rope_push_targets (0x8011C1C8). The in-play test is place_action_flags 0x18 and the s16 at +0x02 (No
// Mercy's roster_id); otherwise no difference found.
u16 rope_push_targets(Wrestler *w, Wrestler *o) {
    u16 bits = 0;
    for (s16 i = 0; i < 4; i++) {
        if (i == (s8)w->slot || i == o->slot)
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // No Mercy's roster_id: -1 for an empty slot
            continue;
        if (!(other->place_action_flags & (place_action_flags::InRing | place_action_flags::OnApron)))  // in the ring / on the apron
            continue;
        s32 past = 0;
        switch (w->dir) {
        case 0: past = 190.0 < (f64)other->point_120.z; break;
        case 1: past = 190.0 < (f64)other->point_120.x; break;
        case 2: past = (f64)other->point_120.z < -190.0; break;
        case 3: past = (f64)other->point_120.x < -190.0; break;
        default: break;
        }
        if (!past)
            continue;
        switch (w->dir) {
        case 0: bits |= (other->point_120.x < w->point_120.x) ? btn::DLeft : btn::DRight; break;
        case 1: bits |= (w->point_120.z < other->point_120.z) ? btn::DUp : btn::DDown; break;
        case 2: bits |= (w->point_120.x < other->point_120.x) ? btn::DRight : btn::DLeft; break;
        case 3: bits |= (other->point_120.z < w->point_120.z) ? btn::DDown : btn::DUp; break;
        default: break;
        }
    }
    return bits;
}

// N64 0x8012A480: pushing the d-pad along the ropes past 125 from the middle: 0 not pushing out, 1 past the
// end, 2 with someone there (rope_push_targets).
// No Mercy: rope_push_end (0x8011C3E4). No difference found.
s32 rope_push_end(Wrestler *w, Wrestler *o, u16 dpad) {
    s32 pushing_out = 0;
    switch (w->dir) {
    case 0:
    case 2:
        if ((dpad & btn::DLeft) && (f64)w->point_120.x < -125.0)
            pushing_out = 1;
        else if ((dpad & btn::DRight) && 125.0 < (f64)w->point_120.x)
            pushing_out = 1;
        break;
    case 1:
    case 3:
        if ((dpad & btn::DDown) && (f64)w->point_120.z < -125.0)
            pushing_out = 1;
        else if ((dpad & btn::DUp) && 125.0 < (f64)w->point_120.z)
            pushing_out = 1;
        break;
    default:
        break;
    }
    if (!pushing_out)
        return 0;
    return ((u16)(dpad & rope_push_targets(w, o)) != 0) ? 2 : 1;
}

// N64 0x8012A5B8: 1 when w, pushed, runs into a wrestler other than `o` within 1024 of straight ahead.
// No Mercy: rope_push_blocked (0x8011C510). No `contact >= 4 -> 1` case: any contact other than -1 is taken as
// a wrestler slot and its point_120 compared; the angle comes from vec_xz_offset's record (word 3).
s32 rope_push_blocked(Wrestler *w, Wrestler *o) {
    s8 contact = (s8)wrestler_probe_contact(w, nullptr, o->slot);
    if (contact == -1)
        return 0;
    // The original does not check the slot.
    if ((u32)contact >= 4) WM_UNDECOMPILED("rope_push_blocked: contact slot out of range");
    f32 offset_rec[4];  // vec_xz_offset's record: dx, xz distance, dz, angle (an s32 in the fourth word)
    vec_xz_offset(&w->point_120, &g_wrestlers[contact].point_120, offset_rec);
    s32 angle;
    std::memcpy(&angle, &offset_rec[3], 4);
    return (abs_i(angle_diff(w->facing, angle)) < 1024) ? 1 : 0;  // angle_diff
}

// N64 0x80133020: carrying the opponent on the shoulders (this game's state 0x8C; takes the context block).
// No Mercy: state_81_carry (0x80125190). What differs (otherwise no difference found):
// - The carried slot is a byte per slot at 0x80158A90 (No Mercy a word per slot); chance_roll kind 11.
// - This game's animations (6368 lift, 6382 too heavy, 6370 carrying, 6372 let go, 6378 / 6380 knocked
//   off, 6374 the carrier hit).
// - Step 6 ends with move_event 597; the holding bits are +0x58 0x05.
// - Step 0: the carried slot kept, the lift (6368) or on a failed roll too heavy (6382, state_flags 0x08,
//   step 6).
// - Step 1: following until the lift ends, then carrying (6370).
// - Step 2: R, state_flags 0x01 or match_play_stopped let go (6372); state_flags 0x10 knocked off (6380 from
//   behind, else 6378), 0x04 a third wrestler hit the carrier (6374), 0x02 the reversal; else carry_walk.
// - Steps 3-6: bounds and move_event (step 5: apply_damage from rec_c at anim_frames_left 1).
void state_8C_carry_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    u32 carried_at = 0x80158A90 + (u32)(s32)g_cur_slot;  // s8 per slot: the carried wrestler (No Mercy's 0x80159280)
    switch ((u16)w->state_step) {
    case 0:
        mem_w8(carried_at, (u8)g_cur_opp_slot);
        if ((s8)chance_roll(w, o, 11)) {
            w->state_step = w->state_step + 1;
            wrestler_set_anim(w, 6368, 3);
        } else {
            w->state_step = 6;
            w->state_flags |= 0x8;
            wrestler_set_anim(w, 6382, 3);
        }
        return;
    case 1:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left <= 0) {
            wrestler_set_anim(w, 6370, 1);
            w->state_flags &= 0xFFEB;
            w->state_step = w->state_step + 1;
        }
        return;
    case 2: {
        w->hold_flags |= (hold_flags::Holding | hold_flags::BreakUpTarget);  // No Mercy's action_flags Holding | BreakUpTarget
        if ((w->state_flags & 0x1) || (g_cur_pressed & btn::R) || (s8)match_play_stopped()) {  // No Mercy match_play_stopped
            w->state_flags |= 0x1;
            wrestler_set_anim(w, 6372, 1);
            w->state_step = w->state_step + 1;
        } else if (w->state_flags & 0x10) {
            wrestler_set_anim(w, (w->pose_flags & pose_flags::FromBehind) ? 6380 : 6378, 1);
            w->state_step = 4;
        } else if (w->state_flags & 0x4) {
            wrestler_set_anim(w, 6374, 1);
            w->state_step = 5;
        } else if (w->state_flags & 0x2) {
            wrestler_set_anim(w, (s16)move_anim_id(o, 1), 1);
        } else {
            s8 carried = mem_s8(carried_at);
            // The original does not check the slot.
            if ((u32)carried >= 4) WM_UNDECOMPILED("state_8C_carry_attacker_body: carried slot out of range");
            carry_walk(w, &g_wrestlers[carried], g_cur_buttons);  // ctx +0x1C
        }
        return;
    }
    case 3:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    case 4:
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    case 5: {
        s8 carried = mem_s8(carried_at);
        // The original does not check the slot.
        if ((u32)carried >= 4) WM_UNDECOMPILED("state_8C_carry_attacker_body: carried slot out of range");
        state_bounds(w, &g_wrestlers[carried], nullptr, 0);
        if (w->anim_frames_left == 1)
            apply_damage(g_cur_rec_c, g_cur_rec_c, w);  // ctx +0x14
        move_event(ctx, 512);
        return;
    }
    case 6:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 597);
        return;
    default:
        return;
    }
}

// N64 0x801335F8: carrying: w walks by the d-pad (diagonals x 0.707), the carried wrestler moves with it,
// A / B turn both.
// No Mercy: carry_walk (0x80125748). walk_speed is called (w, none, mode 3); the slide is
// wrestler_slide_with (excluding the carried slot, 4.0); the move is applied with wrestler_translate_xz.
// Otherwise no difference found.
void carry_walk(Wrestler *w, Wrestler *carried, u16 buttons) {
    // The original copies pos and the facing word (16 bytes); only x and z are read back.
    Vec3 start = w->pos;
    Vec3 delta;
    delta.x = 0.0f;
    delta.y = 0.0f;  // the original never writes it (stack); wrestler_translate_xz moves x / z only
    delta.z = 0.0f;
    if (buttons & btn::DPad) {
        f32 speed = walk_speed(w, nullptr, 3);
        if (buttons & btn::DUp)
            delta.z = speed;
        if (buttons & btn::DRight)
            delta.x = speed;
        if (buttons & btn::DDown)
            delta.z = -speed;
        if (buttons & btn::DLeft)
            delta.x = -speed;
        if (!(dpad_dir8(buttons) & 1)) {  // a diagonal
            delta.x = (f32)((f64)delta.x * 0.707106781);
            delta.z = (f32)((f64)delta.z * 0.707106781);
        }
        wrestler_translate_xz(w, &delta);  // translate x / z
    }
    wrestler_slide_with(w, carried->slot, 4.0f);
    keep_in_bounds_self(w, 1.0f, 0, 2);
    delta.x = w->pos.x - start.x;
    delta.z = w->pos.z - start.z;
    wrestler_translate_xz(carried, &delta);
    keep_in_bounds_pair(carried, w, nullptr, 1.0f, 2);
    s32 turn = (buttons & btn::A) ? 0x22 : 0;
    if (buttons & btn::B)
        turn -= 34;
    w->facing = angle_add(w->facing, turn);  // angle_add
    carried->facing = angle_add(carried->facing, turn);
}

// N64 0x801337D0: the grapple attempt (this game's state 0x53; takes the context block).
// No Mercy: state_50_grapple_attempt (0x80125900). What differs:
// - Step 1 sets grapple_flags 0x01 / 0x02 from meter_flags 0x04 / 0x08 and 0x10000000 from the attrs word +0x30 bit
//   0x04; no aux_timer.
// - Step 2: animation 5684 for the apron line; walk_step with flags 0; no grapple_attempt_double test;
//   the B press goes to state 34 by wrestler_set_state_now and the hold to wrestler_set_step(-1).
// - Step 4: turns only before the hold frame (+0x431), without a running test; no bounds during 5768; no
//   running move to step 5. Step 5 does nothing.
// - Step 7: grapple_flags 0x810, + 0x05 / 0x06 by meter_flags 0x04 / 0x08, and by the attrs bit 0x10000000 with 5764
//   (else 5758). Step 8: just 5759 and grapple_flags 0x840, no move or style.
void state_53_grapple_attempt_body(u32 ctx) {
    Wrestler *w;
    switch ((u16)g_cur_wrestler->state_step) {  // ctx +0x08
    case 0:
        input_history_clear(g_cur_slot);
        g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
        [[fallthrough]];
    case 1:
        g_cur_wrestler->grapple_flags = 0;
        w = g_cur_wrestler;
        if (w->meter_flags & meter_flags::FinisherMode)
            w->grapple_flags |= grapple_flags::FinisherMode;
        if (w->meter_flags & meter_flags::FinisherTauntBoost)
            w->grapple_flags |= grapple_flags::FinisherTauntBoost;
        w = g_cur_wrestler;
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)  // ? a trait word of the attrs record
            w->grapple_flags |= grapple_flags::StrongTrait;
        g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
        [[fallthrough]];
    case 2:
        w = g_cur_wrestler;
        if (w->pose_flags & pose_flags::FromTaunt) {  // from the taunt (No Mercy's FromTaunt)
            if (w->place_action_flags & place_action_flags::OnApron)  // on the apron
                w->pose_flags |= pose_flags::ApronLine;
            wrestler_slide(g_cur_wrestler, 4.0f);
            keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
            w = g_cur_wrestler;
            if (w->anim_frames_left <= 0) {
                w->pose_flags &= (u16)~pose_flags::FromTaunt;
                if (g_cur_wrestler->pose_flags & pose_flags::ApronLine) {
                    apron_line_pos(g_cur_wrestler, &g_cur_wrestler->pos);
                    wrestler_set_anim(g_cur_wrestler, 5684, 2);  // along the apron holding the ropes
                    return;
                }
            }
        }
        if (!(g_cur_wrestler->pose_flags & pose_flags::FromTaunt)) {
            // ? The original also passes a3 = the ctx +0x30 word (an f32 there, read by grapple_attempt_plain_reach as a
            // distance); walk_step's decomp takes three arguments.
            walk_step(ctx, g_cur_buttons, 0);  // ctx +0x1C
            if (!(g_cur_wrestler->place_action_flags & place_action_flags::OnApron))
                wrestler_turn_toward(g_cur_wrestler, mem_s32(ctx + 0x38), 341, 512);  // ctx +0x38: the facing to the opponent
        }
        input_press_kind(g_cur_slot, &g_cur_wrestler->press_kind);  // a2 = 0 passed, not read
        w = g_cur_wrestler;
        if (w->press_kind & 0x3) {
            if (w->press_kind & 0x8) {  // B: a strike
                wrestler_set_state_now(w, state::Strike);  // strike (No Mercy wrestler_set_state_now)
                g_cur_wrestler->state_step = 1;
                return;
            }
            if (w->press_kind & 0x1)  // a hold: strong
                w->grapple_flags |= grapple_flags::Strong;
            wrestler_set_step(g_cur_wrestler, -1);
        }
        return;
    case 3:
        weapon_release(g_cur_wrestler);  // drop the weapon (No Mercy weapon_release)
        grapple_attempt_start_anim(ctx);
        g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
        return;
    case 4: {
        w = g_cur_wrestler;
        if (!(w->grapple_flags & (grapple_flags::Grab | grapple_flags::FromApron)) && !((s32)w->anim_player[9] < (s32)w->anim_frame)) {  // +0x431: the hold frame
            wrestler_turn_toward(w, mem_s32(ctx + 0x38), 34, 0);
            w = g_cur_wrestler;
        }
        s8 target = (s8)grapple_attempt_target(w);
        if (target != -1) {
            // The original does not check the slot (grapple_attempt_target returns a wrestler slot).
            if ((u32)target >= 4) WM_UNDECOMPILED("state_53_grapple_attempt_body: target slot out of range");
            if ((s8)grapple_attempt_resolve(g_cur_wrestler, &g_wrestlers[target]))
                return;
        }
        w = g_cur_wrestler;
        if (!(w->place_action_flags & place_action_flags::OnApron)) {
            wrestler_slide(w, 2.0f);
            if (g_cur_wrestler->anim_id != 5768)  // the reach of grapple_attempt_from_floor (No Mercy's 11901)
                keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
        }
        move_event(ctx, 0);
        return;
    }
    case 7: {
        g_cur_wrestler->grapple_flags = (grapple_flags::FromCrouch | grapple_flags::Lockup);
        w = g_cur_wrestler;
        if (w->meter_flags & meter_flags::FinisherMode)
            w->grapple_flags |= (grapple_flags::FinisherMode | grapple_flags::Strong);
        if (w->meter_flags & meter_flags::FinisherTauntBoost)
            w->grapple_flags |= (grapple_flags::FinisherTauntBoost | grapple_flags::Strong);
        w = g_cur_wrestler;
        s32 anim;
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) {
            w->grapple_flags |= grapple_flags::StrongTrait;
            anim = 5764;
        } else {
            anim = 5758;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = 4;
        return;
    }
    case 8:
        wrestler_set_anim(g_cur_wrestler, 5759, 1);
        g_cur_wrestler->grapple_flags = (grapple_flags::Running | grapple_flags::Lockup);
        g_cur_wrestler->state_step = 4;
        return;
    default:
        return;
    }
}

// N64 0x80133BD0: what the attacker plays when a grapple attempt starts (takes the context block).
// No Mercy: grapple_attempt_start_anim (0x80125D44). What differs:
// - Apron: 5769 / 5770 (strong).
// - The grab section is skipped for an attacker with the attrs word +0x30 bit 0x04; the opponent's running
//   bit is place_action_flags 0x800 and the places 0x28.
// - A whipped runner (run_flags 0x220): 102 under grapple_flags 0x400000, strong 90 / 98, weak 86 / 94 (by run_flags
//   0x40); one coming head-on (facings >= 1821 apart, weapon_flags 0x01 clear) 86 / 90 (strong). The move by
//   wrestler_start_move, then the style animation and stats_slot_count(w, 0).
// - Then grapple_attempt_from_floor (5768), then grapple_attempt_plain_reach (which plays its own animation
//   when it returns nonzero), then the reach: 5756 (5762 with the attrs bit), + 4 with grapple_flags 0x03, + 1
//   strong.
void grapple_attempt_start_anim(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    u16 location = w->place_action_flags;
    if (location & place_action_flags::OnApron) {  // on the apron
        w->grapple_flags |= grapple_flags::FromApron;
        apron_line_pos(g_cur_wrestler, &g_cur_wrestler->pos);
        wrestler_set_anim(g_cur_wrestler, (g_cur_wrestler->grapple_flags & grapple_flags::Strong) ? 5770 : 5769, 2);
        return;
    }
    if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)) {
        Wrestler *o = g_cur_opponent;  // ctx +0x0C
        if ((o->place_action_flags & place_action_flags::Running) && (location & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor))) {
            s32 move = -1;
            if (o->run_flags & (run_flags::Whipped | run_flags::RopeReversal)) {  // whipped, or reversed at the ropes
                w->grapple_flags |= grapple_flags::Grab;
                w = g_cur_wrestler;
                u32 flags = w->grapple_flags;
                if (flags & grapple_flags::FinisherCalled)
                    move = 102;
                else if (flags & grapple_flags::Strong)
                    move = (g_cur_opponent->run_flags & run_flags::StrongWhip) ? 98 : 90;
                else
                    move = (g_cur_opponent->run_flags & run_flags::StrongWhip) ? 94 : 86;  // ((0x40 ? 0x5E : 0) | 0x56)
            } else if (!(o->weapon_flags & weapon_flags::HoldingWeapon) && abs_i(angle_diff(w->facing, o->facing)) >= 1821) {
                g_cur_wrestler->grapple_flags |= grapple_flags::Grab;
                w = g_cur_wrestler;
                move = (w->grapple_flags & grapple_flags::Strong) ? 90 : 86;
            }
            if (move != -1) {
                wrestler_start_move(w, w->slot, move);  // No Mercy wrestler_start_move
                wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 3);
                stats_slot_count(g_cur_wrestler, 0);
                return;
            }
        }
    }
    if ((s8)grapple_attempt_from_floor(ctx)) {
        wrestler_set_anim(g_cur_wrestler, 5768, 3);
        return;
    }
    if ((s8)grapple_attempt_plain_reach(ctx))
        return;
    w = g_cur_wrestler;
    s32 anim = (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) ? 5762 : 5756;
    u32 flags = w->grapple_flags;
    if (flags & (grapple_flags::FinisherMode | grapple_flags::FinisherTauntBoost))
        anim += 4;
    if (flags & grapple_flags::Strong)
        anim += 1;
    wrestler_set_anim(w, (s16)anim, 3);
}

// N64 0x8013401C: the wrestler a grapple attempt reaches this frame (-1 none), inside the hit window
// (+0x430 .. +0x431).
// No Mercy: grapple_attempt_target (0x80126384). What differs:
// - The candidates are an s8 list from hit_candidates(w, 0, list), -1 ended; no >= 100 skip.
// - The grab (grapple_flags 0x08): vec_xz_within within 90 and the angle within 227; no running (0x40) branch.
// - Two-point reach: attacker place_action_flags 0x20 at a target with place_action_flags 0x08 (the +0x1AC and +0x1CC
//   points, 45), or grapple_flags 0x20 (+0x1AC and +0x1BC, 35); no ladder tests.
// - Else the reach point: half the +0x1AC..+0x12C distance, ahead by the +0x12C..point_120 distance less
//   half; y is not set. First against the target's +0xCC point by the table 0x8016EEFC (stride 100) +
//   half, then point_120 by 0x8016EEF4 x 0.8 + half; a target with place_action_flags 0x80 above 320 (c.le) seen
//   from in the ring (place_action_flags 0x08) is refused on each test.
s32 grapple_attempt_target(Wrestler *w) {
    if (w->anim_frame < (s32)w->anim_player[8])  // the hit window's first frame
        return -1;
    if ((s32)w->anim_player[9] < w->anim_frame)  // the hold frame
        return -1;
    s8 list[8];  // sp+16: hit_candidates writes up to four entries, -1 ended
    hit_candidates(w, 0, list);
    s16 i = 0;
    if (w->grapple_flags & grapple_flags::Grab) {  // a grab
        if (list[0] == -1)
            return -1;
        do {
            s8 target = list[i];
            // The original does not check the slot.
            if ((u32)target >= 4) WM_UNDECOMPILED("grapple_attempt_target: candidate slot out of range");
            f32 offset_rec[4];  // sp+56: vec_xz_within's record, the angle in word 3
            if ((s8)vec_xz_within(&w->point_120, &g_wrestlers[target].point_120, 90.0f, offset_rec)) {
                s32 angle;
                std::memcpy(&angle, &offset_rec[3], 4);
                if (abs_i(angle_diff(w->facing, angle)) < 227)
                    return target;
            }
            i++;
        } while (list[i] != -1);
        return -1;
    }
    // The original copies these two points (16 bytes each, with the word after) before the loop; the
    // reach-point path below never reads them.
    Vec3 point_a = *(Vec3 *)&w->joints[7];  // sp+24
    Vec3 point_b = *(Vec3 *)&w->joints[15];  // sp+40
    if (list[0] == -1)
        return -1;
    do {
        s8 target = (s8)(u8)list[i];
        // The original does not check the slot.
        if ((u32)target >= 4) WM_UNDECOMPILED("grapple_attempt_target: candidate slot out of range");
        Wrestler *o = &g_wrestlers[target];
        f32 reach;
        s32 two_points = 0;
        if ((w->place_action_flags & place_action_flags::OnFloor) && (o->place_action_flags & place_action_flags::InRing)) {
            point_a = *(Vec3 *)&w->joints[15];
            point_b = *(Vec3 *)&w->joints[17];
            reach = 45.0f;
            two_points = 1;
        } else if (w->grapple_flags & grapple_flags::FromApron) {  // from the apron
            point_a = *(Vec3 *)&w->joints[15];
            point_b = *(Vec3 *)&w->joints[16];
            reach = 35.0f;
            two_points = 1;
        }
        if (two_points) {
            if ((s8)vec_xz_within(&point_a, &o->point_120, reach, nullptr))
                return target;
            if ((s8)vec_xz_within(&point_b, &o->point_120, reach, nullptr))
                return target;
        } else {
            f32 half = (f32)((f64)vec_xz_offset((Vec3 *)&w->joints[15], (Vec3 *)&w->joints[7], nullptr) * 0.5);
            f32 ahead = vec_xz_offset((Vec3 *)&w->joints[7], &w->point_120, nullptr) - half;
            Vec3 offset;  // sp+72
            offset.x = 0.0f;
            offset.y = 0.0f;  // the original never writes it (stack); point_at_offset reads x / z
            offset.z = ahead;
            Vec3 reach_point;  // sp+88
            point_at_offset(&w->point_120, &offset, w->facing, &reach_point);
            f32 limit = mem_f32(0x8016EEFC + 100u * (u32)(s32)target) + half;  // No Mercy's 0x8016B734 table
            if ((s8)vec_xz_within(&reach_point, (Vec3 *)&o->joints[1], limit, nullptr)) {
                if (!(w->place_action_flags & place_action_flags::InRing) || !(o->place_action_flags & place_action_flags::CageWall) || (f64)o->pos.y <= 320.0)
                    return target;
            }
            // No Mercy's A_JOINT_RADIUS table
            limit = (f32)((f64)mem_f32(0x8016EEF4 + 100u * (u32)(s32)target) * 0.8 + (f64)half);
            if ((s8)vec_xz_within(&reach_point, &o->point_120, limit, nullptr)) {
                if (!(w->place_action_flags & place_action_flags::InRing) || !(o->place_action_flags & place_action_flags::CageWall) || (f64)o->pos.y <= 320.0)
                    return target;
            }
        }
        i++;
    } while (list[i] != -1);
    return -1;
}

// N64 0x8013457C: what a grapple attempt that reached `def` does. Returns 1 when it started the
// grapple or a catch; 0 when nothing came of it, but also after the deflections, the yank down and the 123 case.
// No Mercy: grapple_attempt_resolve (0x801269DC). What differs:
// - The hold test is the byte +0x58 (0x03 without 0x10); no stay test.
// - The flyer catch (147 / 148, grapple_flags 0x8000000 by act_flags 0x02) is refused for an attacker with the
//   attrs word +0x30 bit 0x04 instead of a running one; the states are 153 step 3 and 132-136 (place_action_flags
//   0x01, Busy, clear).
// - The grab (0x08, without the attrs bit): 102 / 103 or nothing from behind; no three-way.
// - The L evade (118) deflects within count_timer < 3, both ways 119 / 120; no running counter.
// - The clash (83 step 4 before frame 3) and timed press kind 4 need a defender without role_flags 0x01 and
//   neither side with the attrs bit.
// - New: ring to place_action_flags 0x80 (the cage wall) starts the pair at once; a
//   mutual-clash test (attrs +0x34 0x10 on both, health 151+, +0x5B 0x08, def in 83 step 4 within its window)
//   sets grapple_flags 0x80000; with the attrs bit, an attacker in the ring knocks a
//   defender on the apron off to the floor (123).
s32 grapple_attempt_resolve(Wrestler *att, Wrestler *def) {
    if (relative_position(att, def) & 0x8)  // No Mercy relative_position: from behind
        att->grapple_flags |= grapple_flags::Rear;
    if (def->state == state::Taunt)  // taunt
        wrestler_add_spirit(def, -10);
    if (def->place_action_flags & place_action_flags::Down)  // down
        return 0;
    u8 hold_flags = def->hold_flags;  // No Mercy's action_flags (low byte)
    if ((hold_flags & hold_flags::InHold) && !(hold_flags & hold_flags::RearHold))
        return 0;
    weapon_release(def);  // drop the weapon (No Mercy weapon_release)
    // A defender in the air: caught.
    if ((def->act_flags & (act_flags::Climbing | act_flags::Perched | act_flags::ClimbingDown | act_flags::Taunting)) || (def->state == state::ApronPartnerWaiting && def->state_step == 3) ||
        (!(def->place_action_flags & place_action_flags::Busy) && (u16)(def->state - state::TurnbuckleDiveMoves256And257) < 5)) {  // apron partner / dives 0x84-0x88
        if (!(att->place_action_flags & place_action_flags::InRing))
            return 0;
        if (mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)
            return 0;
        att->grapple_flags = (def->act_flags & act_flags::Perched) ? (u32)grapple_flags::CatchInPlace : 0u;
        wrestler_pair_set_state_move(att, state::CatchFlyerAttacker, def, state::CatchFlyerDefender);  // catch flyer (No Mercy wrestler_pair_set_state_move)
        return 1;
    }
    if (!(mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (att->grapple_flags & grapple_flags::Grab)) {  // a grab
        if (att->grapple_flags & grapple_flags::Rear)
            return 0;
        wrestler_pair_set_state_move(att, state::CatchWhippedRunnerAttacker, def, state::CatchWhippedRunnerDefender);  // counter runner / runner countered
        return 1;
    }
    if (!(def->role_flags & role_flags::RingsideAlly)) {
        if (!(att->grapple_flags & grapple_flags::Rear) && (att->place_action_flags & def->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor))) {
            if (def->state == state::GrappleEvade) {  // grapple evade
                if (!((s16)def->count_timer < 3))
                    return 0;
                wrestler_pair_set_state_move(def, state::GrappleDeflectAttacker, att, state::GrappleDeflectDefender);  // grapple deflect
                return 0;
            }
            if (def->state != state::LockupDefender && (s8)timed_press_check(def, 0, 0, 3)) {
                wrestler_pair_set_state_move(def, state::GrappleDeflectAttacker, att, state::GrappleDeflectDefender);
                return 0;
            }
        }
        if (!(def->role_flags & role_flags::RingsideAlly) && !(mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) &&
            !(mem_u32(def->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)) {
            u32 flags = att->grapple_flags;
            if (!(flags & grapple_flags::Rear) && (att->place_action_flags & def->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor))) {
                if (def->state == state::GrappleAttempt && def->state_step == 4) {  // both attempting
                    if (def->anim_frame < 3) {
                        att->grapple_flags = flags | grapple_flags::Clash;
                        grapple_start_pair(att, def);
                        return 1;
                    }
                }
                if ((s8)timed_press_check(def, 0, 0, 4)) {
                    if (def->state == state::LockupDefender) {  // grapple defender
                        if (def->grapple_flags & grapple_flags::Clash)
                            return 0;
                        goto places;
                    }
                    att->grapple_flags |= grapple_flags::Clash;
                    grapple_start_pair(att, def);
                    return 1;
                }
            }
        }
    }
    {
        s16 def_state = def->state;
        if (def_state != state::LockupDefender) {
            if (def->place_action_flags & place_action_flags::Busy)  // busy
                return 0;
            def_state = def->state;
        }
        if (def_state == state::CarryAttacker)  // carry
            return 0;
        if (def_state == state::HeldUpsideDown) {  // held upside down
            if (!(att->place_action_flags & def->place_action_flags & place_action_flags::InRing))
                return 0;
            if (!(def->frame_flags & frame_flags::HeldUpsideDown))
                return 0;
            wrestler_pair_set_state_move(att, state::YankDownAttacker, def, state::YankDownDefender);  // yank down
            return 0;
        }
        if (def_state == state::LockupDefender && (def->grapple_flags & grapple_flags::Clash))
            return 0;
    }
places:
    if ((att->place_action_flags & place_action_flags::OnFloor) && (def->place_action_flags & place_action_flags::OnApron) && def->state != state::LockupDefender) {  // floor to apron
        grapple_start_pair(att, def);
        return 1;
    }
    if ((att->place_action_flags & place_action_flags::InRing) && (def->place_action_flags & place_action_flags::CageWall)) {
        grapple_start_pair(att, def);
        return 1;
    }
    if (!((att->role_flags | def->role_flags) & role_flags::RingsideAlly) &&
        !((mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) | mem_u32(def->attrs + offsetof(WrestlerAttrs, traits))) & trait::StyleShoot) &&
        (mem_u32(att->attrs + offsetof(WrestlerAttrs, has_move_a)) & mem_u32(def->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x10) &&
        !((att->bonus_flags | def->bonus_flags) & bonus_flags::LockupStruggleUsed) &&
        att->health >= 151 && def->health >= 151 &&
        def->state == state::GrappleAttempt && def->state_step == 4 &&
        (att->place_action_flags & def->place_action_flags & place_action_flags::InRing) &&
        !(att->grapple_flags & (grapple_flags::Grab | grapple_flags::Rear)) && !(def->grapple_flags & grapple_flags::Grab) &&
        !(def->anim_frame < (s32)def->anim_player[8] - 2) &&
        !((s32)def->anim_player[9] < def->anim_frame)) {
        att->grapple_flags = att->grapple_flags | grapple_flags::LockupStruggle;
        att->bonus_flags |= bonus_flags::LockupStruggleUsed;
        grapple_start_pair(att, def);
        return 1;
    }
    if (!(att->role_flags & role_flags::RingsideAlly) && !(mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) &&
        (s16)grapple_double_team_check(att, def))
        return 1;
    if ((mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (att->place_action_flags & place_action_flags::InRing) && (def->place_action_flags & place_action_flags::OnApron)) {
        wrestler_set_state_free(def, state::KnockedOverTopRope);  // off the apron to the floor
        def->hit_flags = (att->grapple_flags & grapple_flags::Strong) ? (u32)(hit_flags::NoDamage | hit_flags::OffApronByRunner) : (u32)(hit_flags::NoDamage | hit_flags::OffApron);
        def->pair_other = (s8)att->slot;
        return 0;
    }
    if (def->state == state::LockupDefender)
        return 0;
    grapple_start_pair(att, def);
    return 1;
}

// N64 0x80134B34: what the grapple attempt that caught `def` becomes, by where both stand, and sets both
// states (wrestler_pair_set_state_move, No Mercy's wrestler_pair_set_state_move).
// No Mercy: grapple_start_pair (0x80126EEC).
// - No ladder case. The hold from behind on the apron is gated on the attacker's trait StyleShoot being clear;
//   floor-to-ring checks only place_action_flags 0x08.
// - New here: with role_flags 0x01 clear and trait StyleShoot clear, grapple_flags 0x80000 starts 0x56 / 0x57;
//   trait StyleShoot skips the apron / corner marks; grapple_flags 0x100 + 0x40 starts 0xA6 / 0xA7; attrs +0x30
//   0x04 without (grapple_flags & 0x84) == 0x80 starts 0x5C / 0x5D.
// - The lock-up does not clear the defender's action_flags Running.
// Cases, in order:
// - Attacker on the apron (trait StyleShoot clear): a defender slumped in the corner (frame_flags 0x06)
//   not face down, or one not slumped with grapple_flags 0x80 (from behind): the hold from behind 0x8A / 0x8B.
// - Attacker on the floor: defender on the apron 0xA0 / 0xA1 (grapple_flags 0x20000); in the ring 0x91 / 0x92
//   (0x40000). The defender takes the attacker's grapple_flags.
// - Attacker in the ring, defender at place_action_flags 0x80: 0xAE / 0xAF.
// - role_flags 0x01 clear, trait StyleShoot clear, grapple_flags 0x80000: 0x56 / 0x57.
// - Unless trait StyleShoot: the apron sides (grapple_flags 0x400 / 0x200) and a corner-slumped defender
//   (0x100, its dir copied).
// - grapple_flags 0x800 cleared, set again unless 0x80708 is set; then with 0x40 the running grapple 0xA4 /
//   0xA5; grapple_flags 0x100 + 0x40: 0xA6 / 0xA7; trait StyleShoot (unless (grapple_flags & 0x84) == 0x80):
//   0x5C / 0x5D; else the lock-up 0x54 / 0x55 (the defender takes grapple_flags without 0x04).
// VPW2: grapple_start_pair (0x8013A198).
void grapple_start_pair(Wrestler *att, Wrestler *def) {
    if (!(mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (att->place_action_flags & place_action_flags::OnApron)) {  // attacker on the apron
        s32 rear_lift = 0;
        if (def->frame_flags & (frame_flags::CornerSlumpRising | frame_flags::CornerSlumpWaiting))  // slumped in the corner (No Mercy's CornerSlumpRising | Waiting)
            rear_lift = !(def->pose_flags & pose_flags::FaceDown);  // not face down
        else if (att->grapple_flags & grapple_flags::Rear)  // from behind
            rear_lift = 1;
        if (rear_lift) {
            // 0x8A / 0x8B hold
            wrestler_pair_set_state_move(att, state::RearHoldAttacker, def, state::RearHoldDefender);
            def->grapple_flags = att->grapple_flags & ~(u32)grapple_flags::Strong;  // without Strong
            return;
        }
    }
    if (att->place_action_flags & place_action_flags::OnFloor) {  // attacker on the floor
        u16 def_location = def->place_action_flags;
        if (def_location & place_action_flags::OnApron) {  // defender on the apron
            att->grapple_flags |= grapple_flags::FloorToApron;  // FloorToApron
            wrestler_pair_set_state_move(att, state::GrappleFromFloorToApronAttacker, def, state::GrappleFromFloorToApronDefender);  // 0xA0 floor_to_apron_grapple / 0xA1
            def->grapple_flags = att->grapple_flags;
            return;
        }
        if (def_location & place_action_flags::InRing) {  // defender in the ring
            att->grapple_flags |= grapple_flags::FloorToRing;  // FloorToRing
            wrestler_pair_set_state_move(att, state::GrappleFromFloorAttacker, def, state::GrappleFromFloorDefender);  // 0x91 floor_grapple_attacker / 0x92 pulled_from_above
            def->grapple_flags = att->grapple_flags;
            return;
        }
    }
    if ((att->place_action_flags & place_action_flags::InRing) && (def->place_action_flags & place_action_flags::CageWall)) {  // ? place_action_flags 0x80: No Mercy's CageWall test
        wrestler_pair_set_state_move(att, state::CageYankAttacker, def, state::CageYankDefender);  // 0xAE cage_yank / 0xAF
        return;
    }
    if (!(att->role_flags & role_flags::RingsideAlly)) {
        if (!(mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (att->grapple_flags & grapple_flags::LockupStruggle)) {  // ? grapple_flags 0x80000: no No Mercy counterpart here
            wrestler_pair_set_state_move(att, state::LockupStruggleAttacker, def, state::LockupStruggleDefender);  // 0x56 / 0x57 (no No Mercy partner)
            return;
        }
    }
    if (!(mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)) {
        if (att->place_action_flags & place_action_flags::OnApron)
            att->grapple_flags |= grapple_flags::AttackerOnApron;  // AttackerOnApron
        if (def->place_action_flags & place_action_flags::OnApron)
            att->grapple_flags |= grapple_flags::DefenderOnApron;  // DefenderOnApron
        u32 flags = att->grapple_flags;
        if (!(flags & grapple_flags::AttackerOnApron) && (def->frame_flags & (frame_flags::CornerSlumpRising | frame_flags::CornerSlumpWaiting))) {  // a defender slumped in the corner
            att->grapple_flags = flags | grapple_flags::CornerSlumped;  // CornerSlumped
            att->dir = def->dir;
        }
    }
    u32 flags = att->grapple_flags & ~(u32)grapple_flags::Lockup;  // Lockup cleared
    att->grapple_flags = flags;
    if (!(flags & (grapple_flags::Grab | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes | grapple_flags::LockupStruggle))) {
        flags |= grapple_flags::Lockup;
        att->grapple_flags = flags;
        // (the original tests flags & 0x80708 again here; it cannot be set)
        if (flags & grapple_flags::Running) {  // running
            wrestler_pair_set_state_move(att, state::RunningGrappleAttacker, def, state::RunningGrappleDefender);  // 0xA4 / 0xA5 running_grapple_attacker
            return;
        }
    }
    flags = att->grapple_flags;
    if ((flags & grapple_flags::CornerSlumped) && (flags & grapple_flags::Running)) {  // running at a corner-slumped opponent
        wrestler_pair_set_state_move(att, state::RunningCornerGrappleAttacker, def, state::RunningCornerGrappleDefender);  // 0xA6 / 0xA7
        return;
    }
    if ((mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (att->grapple_flags & (grapple_flags::Strong | grapple_flags::Rear)) != grapple_flags::Rear) {
        wrestler_pair_set_state_move(att, state::MountTackleAttacker, def, state::MountTackleDefender);  // 0x5C / 0x5D (no No Mercy partner)
        return;
    }
    wrestler_pair_set_state_move(att, state::LockupAttacker, def, state::LockupDefender);  // 0x54 grapple_attacker / 0x55 grapple_defender
    def->grapple_flags = att->grapple_flags & ~(u32)grapple_flags::Strong;  // without Strong
}

// N64 0x80134E34: a double-team grapple: the defender's opponent starts it with `att`.
// No Mercy: grapple_double_team_check (0x8012712C). Also refused when the joining attacker is on the
// apron (place_action_flags 0x10).
// - Needs the defender locked up (state 0x55, its grapple_flags 0x800, count_timer under 11) in the same place
//   as both (place_action_flags 0x28).
// - The kind by which of the two hold from behind (grapple_flags 0x80): 0x1000 neither, 0x4000 one, 0x2000
//   both.
// - Returns 1 when started.
s32 grapple_double_team_check(Wrestler *att, Wrestler *def) {
    s32 lead_slot = def->opponent;
    if ((u32)lead_slot >= 4) WM_UNDECOMPILED("grapple_double_team_check: defender's opponent slot out of range");  // the original does not check
    Wrestler *lead = &g_wrestlers[lead_slot];
    if (!(lead->place_action_flags & att->place_action_flags & def->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)))  // in the ring or on the floor, all three
        return 0;
    if (def->state != state::LockupDefender)  // 0x55 grapple_defender
        return 0;
    if (!(def->grapple_flags & grapple_flags::Lockup))  // Lockup
        return 0;
    if (att->place_action_flags & place_action_flags::OnApron)  // the joining attacker on the apron
        return 0;
    if (!((s16)def->count_timer < 11))
        return 0;
    u16 kind;
    if (lead->grapple_flags & grapple_flags::Rear)
        kind = (att->grapple_flags & grapple_flags::Rear) ? grapple_flags::DoubleTeamBothRear : grapple_flags::DoubleTeamOneRear;  // both behind / one behind
    else
        kind = (att->grapple_flags & grapple_flags::Rear) ? grapple_flags::DoubleTeamOneRear : grapple_flags::DoubleTeamFront;  // one behind / neither
    double_team_grapple_start(lead, att, def, kind);
    return 1;
}

// N64 0x80134F24: sets three wrestlers on a double-team: a leads (0x8E), b joins (0x8F), `victim` takes
// it (0x90).
// No Mercy: double_team_grapple_start (0x80127214). No difference found.
// - Each attacker's side (grapple_flags 0x10000 / 0x8000) by which way it faces of the other.
// - `kind` the move's grapple_flags bit.
// - Links the slots: a's pair_slot / pair_slot2 / third_slot / opponent, b's opponent / third_slot, the victim's
//   opponent / pair_other / third_slot.
void double_team_grapple_start(Wrestler *a, Wrestler *b, Wrestler *victim, u16 kind) {
    if (angle_diff(a->facing, b->facing) >= 0) {  // angle_diff
        a->grapple_flags |= grapple_flags::DoubleTeamSide0;
        b->grapple_flags |= grapple_flags::DoubleTeamSide1;
    } else {
        a->grapple_flags |= grapple_flags::DoubleTeamSide1;
        b->grapple_flags |= grapple_flags::DoubleTeamSide0;
    }
    wrestler_set_state_free(a, state::DoubleTeamFirstAttacker);  // 0x8E double_team_a (No Mercy's wrestler_set_state_free)
    wrestler_set_state_free(b, state::DoubleTeamPartner);        // 0x8F double_team_b
    wrestler_set_state_free(victim, state::DoubleTeamVictim);    // 0x90 double_team_victim
    a->place_action_flags |= place_action_flags::Busy;  // busy
    a->update_flags |= (update_flags::Updated | update_flags::PairLeader);
    b->place_action_flags |= place_action_flags::Busy;
    b->update_flags |= update_flags::Updated;
    victim->place_action_flags |= place_action_flags::Busy;
    victim->update_flags |= update_flags::Updated;
    a->grapple_flags |= (b->grapple_flags & grapple_flags::Strong) | kind;  // b's Strong, the kind
    a->pair_slot = (s8)b->slot;
    a->pair_slot2 = (s8)victim->slot;
    a->opponent = victim->slot;
    a->third_slot = b->slot;
    b->opponent = victim->slot;
    b->grapple_flags &= (grapple_flags::Rear | grapple_flags::DoubleTeamSide1 | grapple_flags::DoubleTeamSide0);  // keeps Rear and the two sides
    b->third_slot = a->slot;
    b->grapple_flags |= a->grapple_flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear | grapple_flags::DoubleTeamOneRear);  // the double-team kind
    victim->opponent = a->slot;
    victim->pair_other = a->slot;
    victim->third_slot = b->slot;
}

// N64 0x801350A0: the lock-up's attacker (state 0x54; called by state_54_lockup_attacker at 0x800F1FF0
// with the context block 0x801588F0).
// No Mercy: state_51_grapple_attacker (0x80127390). Step 1 starts the 0x5E / 0x5F pair for grapple_flags
// 0x10000000 (No Mercy: step 8 for the clash) and goes to step 8 for 0x200000; no step-4 shortcut for the
// running kinds. The pair record (0x80158AA0, 16 bytes a slot) keeps only the distance (+4) and angle
// (+12). The clash's damage is one apply_damage(w, opponent, w) call; it ends on 5776 with no step change.
// The walk round (step 10) is one animation (5795) and does not swap the scratch_flags sides; step 11
// always sets grapple_flags 0x80 and 5775. The pull-up animations are 5932 / 5934 and the move record's bit is
// at +0x1C.
// - Step 0: clears reversal_flags's low four bits, the pose (grapple_anim_attacker), step 1.
// - Step 1: the slide in (lockup_slide_in); then grapple_flags 0x10000000 the pair 0x5E / 0x5F, 0x200000 step
//   8, else step 2.
// - Step 2: the pair record once (scratch_flags 0x01): 53.5 from behind / 73.5, the facing + 2048;
//   grapple_walk and grapple_timer: 1 step 3; 2 the time-out, step 7 with state_flags 0x01.
// - Steps 3-4: lockup_input: 2 back two steps; 3 the reversal (state_flags 0x04, the opponent's style
//   animation); 4 the walk round (step 10, state_flags 0x08); none: a corner-slumped opponent with the
//   move's +0x1C 0x100000 the pull-up (5932, 5934 from behind) and step 5, else step 6.
// - Step 5 waits for the animation's last frame; step 6 the move's animation and state 0x58.
// - Step 7 follows the pair (not across the ropes / in the corner) until the break animation ends, then
//   unpairs: 6269 and step 9 with the defender on the apron (0x200), else wrestler_settle_pose.
// - Step 8 the clash: the generic move 0, the damage, 5776.
// - Step 9 move_event 0x200. Steps 10-11 the walk round, back to step 2 with a fresh time limit.
void state_54_lockup_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    w->pose_flags |= pose_flags::InMove;  // in a move
    switch (w->state_step) {
    case 0:
        w->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal | reversal_flags::ReversalTried);
        grapple_anim_attacker(w, g_cur_opponent);  // ctx +0x0C
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1: {
        if (lockup_slide_in(ctx) == 0)
            return;
        u32 flags = w->grapple_flags;
        if (flags & grapple_flags::StrongTrait) {  // trait StyleShoot trait
            wrestler_pair_set_state_move(w, state::TackleStrikeExchangeAttacker, g_cur_opponent, state::TackleStrikeExchangeDefender);  // 0x5E / 0x5F (no No Mercy partner)
            return;
        }
        if (flags & grapple_flags::Clash) {  // Clash
            w->state_step = 8;
            return;
        }
        w->state_step = w->state_step + 1;
        return;
    }
    case 2: {
        u32 pair = 0x80158AA0 + 16 * (s32)g_cur_slot;  // the pair record (No Mercy's g_grapple_pairs)
        if (!(w->scratch_flags & 0x1)) {
            w->scratch_flags |= 0x1;
            mem_wf32(pair + 4, (w->grapple_flags & grapple_flags::Rear) ? 53.5f : 73.5f);  // from behind / in front
            mem_w32(pair + 12, (u32)angle_add(w->facing, 2048));  // angle_add
            w->aux_timer = 0;
        }
        grapple_walk(ctx, pair);
        s16 timer_result = grapple_timer(ctx);
        if (timer_result == 0)
            return;
        if (timer_result == 1) {
            w->state_step = w->state_step + 1;
        } else if (timer_result == 2) {  // the time-out
            w->state_flags |= 0x1;
            w->state_step = 7;
        }
        return;
    }
    case 3:
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 4: {
        w->state_flags |= 0x2;
        s16 input_result = lockup_input(ctx);
        if (input_result != 0) {
            if (input_result == 2) {
                w->state_flags &= 0xFFFD;
                w->state_step = w->state_step - 2;
            }
            if (input_result == 3) {  // the reversal
                w->state_flags |= 0x4;
                wrestler_set_anim(w, move_anim_id(g_cur_opponent, 1), 1);
            }
            if (input_result == 4) {  // the walk round
                w->state_flags |= 0x8;
                w->state_step = 10;
            }
            return;
        }
        u32 flags = w->grapple_flags;
        if ((flags & grapple_flags::CornerSlumped) && (mem_u32(w->move + 0x1C) & 0x100000)) {  // corner-slumped, the move's pull-up bit
            wrestler_set_anim(w, (flags & grapple_flags::Rear) ? 5934 : 5932, 1);
            w->state_step = w->state_step + 1;
        } else {
            w->state_step = 6;
        }
        return;
    }
    case 5:
        if (w->anim_frames_left == 1)
            w->state_step = w->state_step + 1;
        return;
    case 6:
        if (w->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped))  // Rear | CornerSlumped
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
        else
            wrestler_set_anim(w, move_anim_id(w, 0), 3);
        wrestler_set_state(w, state::MoveAttacker);  // 0x58 move_attacker (No Mercy's wrestler_set_state)
        return;
    case 7:
        if (!(w->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)))  // not in the corner / across the ropes
            pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_unpair(w);
        if (w->grapple_flags & grapple_flags::DefenderOnApron) {  // DefenderOnApron
            wrestler_set_anim(w, 6269, 3);
            w->state_step = 9;
        } else {
            wrestler_settle_pose(w);  // No Mercy's wrestler_settle_pose
        }
        return;
    case 8:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 0);  // the generic move 0 (No Mercy's wrestler_set_generic_move)
        apply_damage(w, g_cur_opponent, w);
        anim_end_apply(w);
        wrestler_set_anim(w, 5776, 1);
        return;
    case 9:
        move_event(ctx, 512);
        return;
    case 10:
        wrestler_set_anim(w, 5795, 2);
        w->state_flags &= 0xFFF5;
        w->scratch_flags &= 0xFFFE;
        w->state_step = w->state_step + 1;
        return;
    case 11:
        pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w->grapple_flags |= grapple_flags::Rear;  // Rear
        w->count_timer = (u16)lockup_time_limit(w, g_cur_opponent);
        wrestler_set_anim(w, 5775, 1);
        w->state_step = 2;
        return;
    default:
        return;
    }
}

// N64 0x801355D0: the lock-up's defender (state 0x55; called by state_55_lockup_defender at 0x800F2010
// with the context block 0x801588F0), following the attacker's steps.
// No Mercy: state_52_grapple_defender (0x801278C4). The pull-in animations are 5933 / 5935 and the move
// record's bit is at +0x1C; the clash's end plays 5775 and the defender keeps the opponent's grapple_flags (&
// 0x804) plus 0x80; the walk round is 5796, then 5776 (No Mercy: the attacker's animation + 1 both
// times).
// - Step 0: clears reversal_flags's low four bits, the pose (grapple_defender_anim), count_timer 0.
// - Step 1: grapple_defender_input, count_timer + 1, the slide in; then 8 for a clash, else step 2.
// - Step 2: in a lock-up the pair bounds (the result to +0x88); grapple_defender_input, count_timer + 1;
//   the attacker's state_flags: 0x01 its animation + 1 (step 7), then 0x08 step 9, else 0x02 step 4.
// - Step 4: back two steps while the attacker is in 0x54 without state_flags 0x02; its reversal (0x04)
//   swaps the pair into 0x58 / 0x59 with the defender leading; else the pull-in (step 5) or step 6.
// - Step 5 waits; step 6 the attacker's style + 1 animation and state 0x59.
// - Step 7 follows the pair through the break and move_event 0.
// - Step 8 the clash's end: the defender takes over as attacker (0x54 / 0x55), from behind.
// - Steps 9-10 the walk round.
void state_55_lockup_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    w->pose_flags |= pose_flags::InMove;  // in a move
    switch (w->state_step) {
    case 0:
        w->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal | reversal_flags::ReversalTried);
        grapple_defender_anim(w, g_cur_opponent);  // ctx +0x0C
        w->count_timer = 0;
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1:
        grapple_defender_input(w, g_cur_opponent, g_cur_pressed);  // ctx +0x1E
        w->count_timer = (u16)(w->count_timer + 1);
        if (lockup_slide_in_defender(w, g_cur_opponent) == 0)
            return;
        if (g_cur_opponent->grapple_flags & grapple_flags::Clash)  // Clash
            w->state_step = 8;
        else
            w->state_step = w->state_step + 1;
        return;
    case 2: {
        if (g_cur_opponent->grapple_flags & grapple_flags::Lockup)  // Lockup
            w->wall_dirs = keep_in_bounds_pair(w, g_cur_opponent, nullptr, 4.0f, 0xFFFFE);  // No Mercy's wall_dirs
        grapple_defender_input(w, g_cur_opponent, g_cur_pressed);
        w->count_timer = (u16)(w->count_timer + 1);
        Wrestler *att = g_cur_opponent;
        if (att->state_flags & 0x1) {  // the attacker's time-out
            wrestler_set_anim(w, (s16)(att->anim_id + 1), 1);
            w->state_step = 7;
        }
        u16 attacker_flags = g_cur_opponent->state_flags;
        if (attacker_flags & 0x8) {
            w->state_step = 9;
            return;
        }
        if (attacker_flags & 0x2)
            wrestler_set_step(w, 4);
        return;
    }
    case 3:
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 4: {
        Wrestler *att = g_cur_opponent;
        if (att->state == state::LockupAttacker &&!(att->state_flags & 0x2)) {  // 0x54 grapple_attacker, no move yet
            w->state_step = w->state_step - 2;
            return;
        }
        if (g_cur_opponent->state_flags & 0x4) {  // the reversal
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            wrestler_set_state(w, state::MoveAttacker);  // 0x58 move_attacker
            wrestler_set_state(g_cur_opponent, state::MoveDefender);  // 0x59 move_defender
            wrestler_unpair(g_cur_opponent);
            w->update_flags |= update_flags::PairLeader;  // pair leader
            w->pair_slot = (s8)g_cur_opp_slot;  // ctx +0x01
            g_cur_opponent->pair_other = g_cur_slot;  // ctx +0x00
            w->grapple_flags = g_cur_opponent->grapple_flags;
            return;
        }
        att = g_cur_opponent;
        u32 flags = att->grapple_flags;
        if ((flags & grapple_flags::CornerSlumped) && (mem_u32(att->move + 0x1C) & 0x100000)) {  // corner-slumped, the move's pull-up bit
            wrestler_set_anim(w, (flags & grapple_flags::Rear) ? 5935 : 5933, 1);
            w->state_step = w->state_step + 1;
        } else {
            w->state_step = 6;
        }
        return;
    }
    case 5:
        if (w->anim_frames_left == 1)
            w->state_step = w->state_step + 1;
        return;
    case 6: {
        Wrestler *att = g_cur_opponent;
        if (att->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped))  // Rear | CornerSlumped
            wrestler_set_anim(w, move_anim_id(att, 1), 1);
        else
            wrestler_set_anim(w, move_anim_id(att, 1), 3);
        wrestler_set_state(w, state::MoveDefender);  // 0x59 move_defender
        return;
    }
    case 7:
        if (!(g_cur_opponent->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)))  // not in the corner / across the ropes
            pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        move_event(ctx, 0);
        return;
    case 8:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_anim(w, 5775, 1);
        w->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal | reversal_flags::ReversalTried);
        g_cur_opponent->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal | reversal_flags::ReversalTried);
        wrestler_pair_set_state_move(w, state::LockupAttacker, g_cur_opponent, state::LockupDefender);  // 0x54 grapple_attacker / 0x55 grapple_defender
        w->state_step = 2;
        g_cur_opponent->state_step = 2;
        g_cur_opponent->count_timer = 0;
        g_cur_opponent->grapple_flags &= (grapple_flags::Strong | grapple_flags::Lockup);  // Lockup | Strong
        w->grapple_flags = g_cur_opponent->grapple_flags | grapple_flags::Rear;  // from behind
        w->count_timer = (w->grapple_flags & grapple_flags::Strong) ? 210 : 150;
        return;
    case 9:
        wrestler_set_anim(w, 5796, 2);
        w->state_step = w->state_step + 1;
        return;
    case 10:
        pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w->count_timer = 0;
        w->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal | reversal_flags::ReversalTried);
        wrestler_set_anim(w, 5776, 1);
        w->state_step = 2;
        return;
    default:
        return;
    }
}

// N64 0x80135AEC: the attacker's lock-up pose and place, by its grapple_flags:
// - 0x800 the lock-up: 5775 from behind at 53.5; else 5771 (6607 with 0x10000000) at 73.5.
// - 0x100 a corner-slumped opponent: 5783 from behind (its facing, 30); else 5779 (its facing + 2048, 72.1).
// - 0x200 across the ropes: 5787, facing the defender's side (A_SIDE_ANGLES by its ring_zone), 76.
// - 0x400 from the apron: 5791, keeping the facing. 0x80000: 5801 at 80 over 10 frames. 0x200000: 5797.
// - Then the slide into place (slide_vector_from_point toward the point that far from the opponent, or its
//   apron line point; the position snapped to the body), unless from the apron (step_vec x / z cleared).
// - Last the turn per frame; the animation (mode 2); count_timer 0.
// No Mercy: grapple_anim_attacker (0x80127DCC). New: 6607 (grapple_flags 0x10000000) and the 0x80000 kind; no
// dir writes across the ropes; the facing comes from vec_xz_offset's record, and the offset's x is 0 but
// its z is that record's dz unless a kind sets it; no target.y; slide_vector_from_point slides from point_120 and
// wrestler_move_pos_to_pelvis snaps the position; from the apron only step_vec x / z are cleared.
void grapple_anim_attacker(Wrestler *w, Wrestler *def) {
    f32 rel[4];  // sp+16: dx, xz distance, dz, the angle (an s32)
    vec_xz_offset(&w->point_120, &def->point_120, rel);
    std::memcpy(&w->lockup_facing, &rel[3], 4);  // lw of the angle word
    // The offset reuses rel's first three words: x is cleared, y keeps the distance (point_at_offset
    // reads only x / z), z keeps dz unless a kind below sets it.
    Vec3 offset;
    offset.x = 0.0f;
    offset.y = rel[1];
    offset.z = rel[2];
    w->slide_frames = 6;
    s32 anim = 0;  // ? the original leaves s2 (the caller's) when no kind below picks one
    u32 flags = w->grapple_flags;
    if (flags & grapple_flags::Lockup) {  // Lockup
        if (flags & grapple_flags::Rear) {  // from behind
            anim = 5775;
            offset.z = 53.5f;
        } else {
            anim = (flags & grapple_flags::StrongTrait) ? 6607 : 5771;
            offset.z = 73.5f;
        }
    }
    flags = w->grapple_flags;
    if (flags & grapple_flags::CornerSlumped) {  // CornerSlumped
        if (flags & grapple_flags::Rear) {
            anim = 5783;
            w->lockup_facing = def->facing;
            offset.z = 30.0f;
        } else {
            w->lockup_facing = angle_add(def->facing, 2048);  // angle_add
            offset.z = 72.1f;  // 0x42903333
            anim = 5779;
        }
    }
    if (w->grapple_flags & grapple_flags::DefenderOnApron) {  // DefenderOnApron
        w->lockup_facing = mem_s32(A_SIDE_ANGLES + 4 * (s32)def->ring_zone);
        anim = 5787;
        offset.z = 76.0f;
    }
    if (w->grapple_flags & grapple_flags::AttackerOnApron) {  // AttackerOnApron
        w->lockup_facing = w->facing;
        anim = 5791;
    }
    if (w->grapple_flags & grapple_flags::LockupStruggle) {  // ? no No Mercy counterpart
        offset.z = 80.0f;
        anim = 5801;
        w->slide_frames = 10;
    }
    flags = w->grapple_flags;
    if (flags & grapple_flags::Clash)  // Clash
        anim = 5797;
    if (flags & grapple_flags::AttackerOnApron) {
        w->step_vec.x = 0.0f;
        w->step_vec.z = 0.0f;
    } else {
        Vec3 target;  // sp+32
        if (flags & grapple_flags::DefenderOnApron) {
            Vec3 apron_point;  // sp+48
            apron_line_pos(def, &apron_point);
            point_at_offset(&apron_point, &offset, angle_add(w->lockup_facing, 2048), &target);
        } else {
            point_at_offset(&def->point_120, &offset, angle_add(w->lockup_facing, 2048), &target);
        }
        slide_vector_from_point(w, &target, w->slide_frames);  // No Mercy's slide_vector from point_120 into step_vec
        wrestler_move_pos_to_pelvis(w);
    }
    // ? the original traps (break) on slide_frames 0; it is 6 or 10 here
    w->turn_step = WM_DIV(angle_diff(w->lockup_facing, w->facing), (s32)w->slide_frames);  // angle_diff
    wrestler_set_anim(w, (s16)anim, 2);
    w->count_timer = 0;
}

// N64 0x80135D48: the defender's lock-up pose from the attacker's grapple_flags:
// - 0x800: 5776 from behind (the attacker's lockup_facing); else 5772 (6608 with 0x10000000), facing it.
// - 0x100: 5784 from behind / 5780. 0x200: 5788, placed on the apron line. 0x400: 5792, sliding to 82.5
//   from the attacker. 0x80000: 5802 over 10 frames. 0x200000: 5798.
// - With 0x80C80 the position snaps to the body; then the turn per frame and the animation (mode 2).
// No Mercy: grapple_defender_anim (0x80128014). New: 6608 (grapple_flags 0x10000000) and the 0x80000 kind; the
// clash plays 5798 (No Mercy: the attacker's animation + 1); the slide is slide_vector_from_point with no target.y;
// the snap is wrestler_move_pos_to_pelvis for 0x80C80 (No Mercy 0xC80, x / z only).
void grapple_defender_anim(Wrestler *w, Wrestler *att) {
    w->slide_frames = 6;
    s32 anim = 0;  // ? the original leaves s3 (the caller's) when no kind below picks one
    u32 flags = att->grapple_flags;
    if (flags & grapple_flags::Lockup) {  // Lockup
        if (flags & grapple_flags::Rear) {
            anim = 5776;
            w->lockup_facing = att->lockup_facing;
        } else {
            anim = (flags & grapple_flags::StrongTrait) ? 6608 : 5772;
            w->lockup_facing = angle_add(att->lockup_facing, 2048);  // angle_add
        }
        flags = att->grapple_flags;
    }
    if (flags & grapple_flags::CornerSlumped) {  // CornerSlumped
        if (flags & grapple_flags::Rear) {
            anim = 5784;
            w->lockup_facing = att->lockup_facing;
        } else {
            anim = 5780;
            w->lockup_facing = angle_add(att->lockup_facing, 2048);
        }
    }
    if (att->grapple_flags & grapple_flags::DefenderOnApron) {  // DefenderOnApron
        anim = 5788;
        w->lockup_facing = angle_add(att->lockup_facing, 2048);
        apron_line_pos(w, &w->pos);
    }
    if (att->grapple_flags & grapple_flags::AttackerOnApron) {  // AttackerOnApron
        w->lockup_facing = angle_add(att->lockup_facing, 2048);
        Vec3 offset;  // sp+16
        offset.x = 0.0f;
        offset.y = 0.0f;  // the original never writes it (stack); point_at_offset reads only x / z
        offset.z = 82.5f;
        anim = 5792;
        Vec3 target;  // sp+32
        point_at_offset(&att->pos, &offset, angle_add(w->lockup_facing, 2048), &target);
        slide_vector_from_point(w, &target, w->slide_frames);  // No Mercy's slide_vector from point_120
    }
    if (att->grapple_flags & grapple_flags::LockupStruggle) {  // ? no No Mercy counterpart
        anim = 5802;
        w->lockup_facing = angle_add(att->lockup_facing, 2048);
        w->slide_frames = 10;
    }
    if (att->grapple_flags & (grapple_flags::Rear | grapple_flags::AttackerOnApron | grapple_flags::Lockup | grapple_flags::LockupStruggle))
        wrestler_move_pos_to_pelvis(w);
    if (att->grapple_flags & grapple_flags::Clash)  // Clash
        anim = 5798;
    // ? the original traps (break) on slide_frames 0; it is 6 or 10 here
    w->turn_step = WM_DIV(angle_diff(w->lockup_facing, w->facing), (s32)w->slide_frames);  // angle_diff
    wrestler_set_anim(w, (s16)anim, 2);
}

// N64 0x80135F58: the attacker's slide into the lock-up.
// - While count_timer is below the slide frames: moves by step_vec, turns by turn_step and (in a
//   lock-up, grapple_flags 0x800) is kept in bounds with the pair at scale 16; count_timer + 1.
// - Done: faces lockup_facing and count_timer becomes the time limit. Returns 1 when done.
// No Mercy: lockup_slide_in (0x801281FC). No difference found.
s8 lockup_slide_in(u32 ctx) {
    (void)ctx;  // the context block: self +0x08, opponent +0x0C
    Wrestler *w = g_cur_wrestler;
    if (!((s16)w->count_timer < w->slide_frames)) {
        w->facing = w->lockup_facing;
        g_cur_wrestler->count_timer = (u16)lockup_time_limit(g_cur_wrestler, g_cur_opponent);
        return 1;
    }
    wrestler_translate_xz(w, &w->step_vec);  // translate
    g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);  // angle_add
    if (g_cur_wrestler->grapple_flags & grapple_flags::Lockup)
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 16.0f, 0xFFFFE);
    g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
    return 0;
}

// N64 0x8013604C: moving while locked up (state 0x54 step 2).
// - The d-pad held 7 frames (aux_timer) switches walking on (scratch_flags 0x02).
// - In a lock-up (grapple_flags 0x800): a direction within 228 units of the facing (or 1821 or more from it)
//   walks both 2 units along the facing (forward under 1024, else back); another direction turns both 45
//   units a frame and the pair angle with them. The attacker is first placed at the pair distance from the
//   opponent at the pair angle; the bounds result goes to +0x88.
// - Across the ropes (0x600): the side's two buttons move both 2 units along the rope, one way or the other,
//   kept in bounds at scale 4.
// No Mercy: grapple_walk (0x8012835C). The pair record is 16 bytes: the offset is (0, -, +4) at the angle
// +12 (No Mercy: +0 / +4 / +8 and +16), and point_at_offset writes the attacker's pos x / z directly (No
// Mercy: a step to the point, translated).
void grapple_walk(u32 ctx, u32 pair) {
    (void)ctx;  // the context block: self +0x08, opponent +0x0C, buttons +0x1C
    Wrestler *w = g_cur_wrestler;
    if (!(w->scratch_flags & 0x2)) {
        if (g_cur_buttons & btn::DPad) {
            w->aux_timer = (s16)(w->aux_timer + 1);
            if (!(w->aux_timer < 7))
                g_cur_wrestler->scratch_flags |= 0x2;
        } else {
            w->aux_timer = 0;
        }
        if (!(g_cur_wrestler->scratch_flags & 0x2))
            return;
    }
    w = g_cur_wrestler;
    u32 flags = w->grapple_flags;
    if (flags & grapple_flags::Lockup) {  // Lockup
        f32 along;
        s16 dir = (s16)dpad_dir8(g_cur_buttons);
        if (dir != 0) {
            s32 dpad_diff = angle_diff(g_cur_wrestler->facing, mem_s32(A_DPAD_ANGLES + 4 * (s32)dir));  // angle_diff to the d-pad angle (No Mercy's A_DPAD_ANGLES)
            if (abs_i(dpad_diff) < 228 || !(abs_i(dpad_diff) < 1821)) {
                along = (abs_i(dpad_diff) < 1024) ? 2.0f : -2.0f;
            } else {
                s32 turn = (dpad_diff >= 0) ? 45 : -45;
                g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, turn);  // angle_add
                g_cur_opponent->facing = angle_add(g_cur_opponent->facing, turn);
                along = 0.0f;
                mem_w32(pair + 12, (u32)angle_add(mem_s32(pair + 12), turn));
            }
        } else {
            along = 0.0f;
        }
        Vec3 offset;  // sp+24
        offset.x = 0.0f;
        offset.y = 0.0f;  // the original never writes it (stack); point_at_offset reads only x / z
        offset.z = mem_f32(pair + 4);  // the pair distance
        point_at_offset(&g_cur_opponent->pos, &offset, mem_s32(pair + 12), &g_cur_wrestler->pos);
        Vec3 step;  // sp+40
        vec_from_angle(g_cur_wrestler->facing, along, &step);
        wrestler_translate_xz(g_cur_wrestler, &step);  // translate
        wrestler_translate_xz(g_cur_opponent, &step);
        // No Mercy's wall_dirs
        g_cur_wrestler->wall_dirs = keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0xFFFFE);
        return;
    }
    if (!(flags & grapple_flags::AcrossRopes))  // not across the ropes
        return;
    s16 zone = (flags & grapple_flags::DefenderOnApron) ? (s16)g_cur_opponent->ring_zone : (s16)w->ring_zone;  // the side the defender / attacker is on
    Vec3 step;  // sp+40
    step.x = 0.0f;
    step.y = 0.0f;  // the original never writes it (stack); wrestler_translate_xz reads only x / z
    step.z = 0.0f;
    if (mem_u16(0x8014E560 + 2 * (s32)zone) & g_cur_buttons) {  // along the rope (No Mercy's A_ROPE_ALONG_CW)
        switch (zone) {
        case 0: step.x = 2.0f; break;
        case 1: step.z = -2.0f; break;
        case 2: step.x = -2.0f; break;
        case 3: step.z = 2.0f; break;
        default: break;
        }
    }
    if (mem_u16(0x8014E568 + 2 * (s32)zone) & g_cur_buttons) {  // along it the other way (No Mercy's A_ROPE_ALONG_CCW)
        switch (zone) {
        case 0: step.x = -2.0f; break;
        case 1: step.z = 2.0f; break;
        case 2: step.x = 2.0f; break;
        case 3: step.z = -2.0f; break;
        default: break;
        }
    }
    wrestler_translate_xz(g_cur_wrestler, &step);
    wrestler_translate_xz(g_cur_opponent, &step);
    if (g_cur_wrestler->grapple_flags & grapple_flags::DefenderOnApron)
        keep_in_bounds_pair(g_cur_opponent, g_cur_wrestler, nullptr, 4.0f, 0xFFFFE);
    else
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0xFFFFE);
}

// N64 0x80136454: the defender's slide: past the slide frames it faces lockup_facing (1); else it moves
// by step_vec only from the apron (the attacker's grapple_flags 0x400) and turns by turn_step (0).
// No Mercy: lockup_slide_in_defender (0x801282BC). No difference found.
s8 lockup_slide_in_defender(Wrestler *w, Wrestler *att) {
    if (w->slide_frames < (s16)w->count_timer) {
        w->facing = w->lockup_facing;
        return 1;
    }
    if (att->grapple_flags & grapple_flags::AttackerOnApron)  // AttackerOnApron
        wrestler_translate_xz(w, &w->step_vec);  // translate
    w->facing = angle_add(w->facing, w->turn_step);  // angle_add
    return 0;
}

// N64 0x801364C0: the lock-up's clock. ctx is the handler context block (0x801588F0).
// No Mercy: grapple_timer (0x80128770). R pressed (g_cur_pressed 0x10, ctx +0x1E) ends it whatever else is
// pressed (No Mercy: pressed2 R without A / B / L); the release animations are 5773-5793; the stick call
// tests grapple_flags 0x03 (No Mercy 0x01 only).
// - A pause (match_play_stopped, No Mercy's match_play_stopped) or R pressed sets count_timer to 0.
// - count_timer counts down; below 0 the lock-up breaks: the release animation by the kind (mode 1) and 2.
//   Lock-up 0x800: 5773 front / 5777 rear (0x80); corner 0x100: 5781 / 5785; 0x200: 5789; 0x400: 5793
//   (the later test wins).
// - Else stick_pushed (ctx +0x24) with grapple_flags 0x03 sets grapple_flags 0x400000 (the finisher called) and returns
//   1.
// - Else 1 when A, B, L, C-up, C-down or C-right was pressed.
s32 grapple_timer(u32 ctx) {
    (void)ctx;  // self +0x08, pressed +0x1E, stick_pushed +0x24
    if ((u8)match_play_stopped())  // No Mercy match_play_stopped
        g_cur_wrestler->count_timer = 0;
    if (g_cur_pressed & btn::R)
        g_cur_wrestler->count_timer = 0;
    Wrestler *w = g_cur_wrestler;
    w->count_timer = (u16)(w->count_timer - 1);
    if ((s16)w->count_timer < 0) {
        s32 anim = 0;
        bool anim_set = false;  // ? s1 is not set when none of 0x800 / 0x100 / 0x200 / 0x400 is
        u32 flags = g_cur_wrestler->grapple_flags;
        if (flags & grapple_flags::Lockup) {  // the standing lock-up
            anim = (flags & grapple_flags::Rear) ? 5777 : 5773;  // rear / front
            anim_set = true;
        }
        flags = g_cur_wrestler->grapple_flags;
        if (flags & grapple_flags::CornerSlumped) {  // at an opponent slumped in the corner
            anim = (flags & grapple_flags::Rear) ? 5785 : 5781;
            anim_set = true;
        }
        flags = g_cur_wrestler->grapple_flags;
        if (flags & grapple_flags::DefenderOnApron) {  // across the ropes, the defender on the apron
            anim = 5789;
            anim_set = true;
        }
        if (flags & grapple_flags::AttackerOnApron) {  // across the ropes, the attacker on the apron
            anim = 5793;
            anim_set = true;
        }
        if (!anim_set)
            WM_UNDECOMPILED("grapple_timer: no lock-up kind bit, the animation is the caller's s1");
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 1);
        return 2;
    }
    if ((s16)g_cur_stick_pushed != 0) {
        Wrestler *self = g_cur_wrestler;
        u32 flags = self->grapple_flags;
        if (flags & (grapple_flags::FinisherMode | grapple_flags::FinisherTauntBoost)) {  // finisher mode
            self->grapple_flags = flags | grapple_flags::FinisherCalled;  // the finisher called
            return 1;
        }
    }
    return (g_cur_pressed & (btn::A | btn::B | btn::L | btn::CUp | btn::CDown | btn::CRight)) != 0;  // A, B, L, C-up, C-down, C-right
}

// N64 0x801365E8: the lock-up's move input: returns 0 with a move started, 1 with both states set here, 2 for
// nothing, 3 for a reversal (grapple_reversal_start), 4 for L (switch sides). ctx is the handler context
// block (0x801588F0): slot +0x00, opponent's slot +0x01, self +0x08, opponent +0x0C, buttons +0x1C, pressed2
// +0x22.
// No Mercy: lockup_input (0x8012888C). Laid out differently: the rear C-up / L pairs come first (No Mercy:
// last, C-up / C-down); no running (0x240 / 0x140) paths; across the ropes A / B also count
// a statistic; the 0x1800 follow-up from the ropes
// tests place_action_flags 0x10 and, in the lock-up, place_action_flags 0x08 (otherwise move 287 is started over the
// first); at the corner the double-team finisher (A+B+L+R, tag) is gone and the A+B finisher on the opponent's
// slot is 129 / 139; no C-up place move or C-down drag (lockup_place_move is not called); the lock-up
// finisher needs grapple_flags 0x02 for 71 / 82 before 70 / 81, and the A+B special on the opponent's slot is
// 72 / 83; a new B path (trait StyleHybrid, strong front) pairs 0x5A / 0x5B; L returns 4 without the
// scratch_flags 0x08 test; no trait-0x1000 159 / 161 moves.
// - From behind (0x80): C-up pairs 0x8C / 0x8D (carry), L pairs 0x8A / 0x8B (hold from behind).
// - Across the ropes (0x600): the finisher called (0x400000): 147 (0x200) / 151 when allowed; A / B: 145 /
//   146 (0x200) or 149 / 150 by strong (0x04), a reversal, then a 0x1800 move from place_action_flags 0x10 pairs 0x64
//   / 0x65; C-down: 0x11 / 0x12 (0x200) or 0x13 / 0x14.
// - At the corner (0x100): the finisher called: 128 / 138 (rear) when allowed; finisher mode (0x03) strong
//   with A+B at an opponent without role_flags 0x01: 129 / 139 on the opponent's slot; L: 0x41 / 0x42; A / B:
//   the table 0x8014E5A0 [rear][strong][B], then the reversal.
// - C-down (not 0x600, not rear): the whip 0x0B / 0x0C.
// - C-right in a cage match (g_match_type 0x20000), not 0x180: grapple_flags 0x20000000 and the whip.
// - The standing lock-up (0x800) only from here: the finisher called: 71 / 82 (with 0x02), else 70 / 81,
//   when allowed; finisher mode strong A+B at an opponent without role_flags 0x01: 72 / 83 on its slot; B
//   with trait StyleHybrid strong from the front: 0x5A / 0x5B; L from the front: 4; A / B: front table
//   0x8014E570 [strong][B][dir], rear 0x8014E590 [strong][B][any dir]; a 0x1800 move in the ring (place_action_flags
//   0x08) goes to 0x64 / 0x65 after the reversal check, otherwise 0x1800 starts move 287.
s32 lockup_input(u32 ctx) {
    (void)ctx;
    Wrestler *w = g_cur_wrestler;
    if (w->grapple_flags & grapple_flags::Rear) {  // from behind
        u16 input = g_cur_pressed2;
        if (input & btn::CUp) {
            wrestler_pair_set_state_move(w, state::CarryAttacker, g_cur_opponent, state::CarryDefender);  // 0x8C carry / 0x8D carried
            return 1;
        }
        if (input & btn::L) {
            // 0x8A / 0x8B rear hold
            wrestler_pair_set_state_move(w, state::RearHoldAttacker, g_cur_opponent, state::RearHoldDefender);
            return 1;
        }
        w = g_cur_wrestler;
    }
    u32 flags = w->grapple_flags;
    if (flags & grapple_flags::AcrossRopes) {  // across the ropes
        if (flags & grapple_flags::FinisherCalled) {  // the finisher called
            s32 special = (flags & grapple_flags::DefenderOnApron) ? 0x93 : 0x97;
            if ((u8)move_allowed(w, nullptr, special)) {  // No Mercy move_allowed
                wrestler_start_move(g_cur_wrestler, g_cur_slot, special);  // No Mercy wrestler_start_move
                return 0;
            }
        }
        u16 input = g_cur_pressed2;
        if (input & (btn::A | btn::B)) {
            u32 current = g_cur_wrestler->grapple_flags;
            s32 move;
            if (current & grapple_flags::DefenderOnApron)
                move = (current & grapple_flags::Strong) ? 146 : 145;
            else
                move = (current & grapple_flags::Strong) ? 150 : 149;
            wrestler_start_move(g_cur_wrestler, g_cur_slot, (s16)move);
            stats_slot_count(g_cur_wrestler, 0);
            if ((u8)grapple_reversal_start(g_cur_wrestler, g_cur_opponent))
                return 3;
            Wrestler *self = g_cur_wrestler;
            if (!(mem_u32(self->move + 0x1C) & 0x1800))
                return 0;
            if (!(self->place_action_flags & place_action_flags::OnApron))
                return 0;
            wrestler_pair_set_state_move(self, state::MoveFollowUpWalkAttacker, g_cur_opponent, state::MoveFollowUpDefender);  // 0x64 move walk attacker / 0x65 its defender
            return 1;
        }
        if (input & btn::CDown) {
            if (g_cur_wrestler->grapple_flags & grapple_flags::DefenderOnApron)
                wrestler_pair_set_state_move(g_cur_wrestler, state::RopesLockupPushFromRingAttacker, g_cur_opponent, state::RopesLockupPushFromRingDefender);  // 0x11 / 0x12 apron lock-up C-down
            else
                wrestler_pair_set_state_move(g_cur_wrestler, state::RopesLockupPushFromApronAttacker, g_cur_opponent, state::RopesLockupPushFromApronDefender);  // 0x13 / 0x14 apron lock-up C-down
            return 1;
        }
    }
    w = g_cur_wrestler;
    flags = w->grapple_flags;
    if (flags & grapple_flags::CornerSlumped) {  // at an opponent slumped in the corner
        if (flags & grapple_flags::FinisherCalled) {  // the finisher called
            s32 special = (flags & grapple_flags::Rear) ? 0x8A : 0x80;  // 138 rear / 128
            if ((u8)move_allowed(w, g_cur_opponent, special)) {
                wrestler_start_move(g_cur_wrestler, g_cur_slot, special);
                stats_slot_count(g_cur_wrestler, 0);
                return 0;
            }
            w = g_cur_wrestler;
        }
        u32 current = w->grapple_flags;
        if ((current & grapple_flags::Strong) && (current & (grapple_flags::FinisherMode | grapple_flags::FinisherTauntBoost)) && (g_cur_pressed2 & (btn::A | btn::B)) == (btn::A | btn::B) &&
            !(g_cur_opponent->role_flags & role_flags::RingsideAlly)) {
            // strong, finisher mode, A+B: on the opponent's slot
            wrestler_start_move(w, g_cur_opp_slot, (current & grapple_flags::Rear) ? 0x8B : 0x81);  // 139 rear / 129
            stats_slot_count(g_cur_wrestler, 0);
            return 0;
        }
        u16 input = g_cur_pressed2;
        if (input & btn::L) {
            wrestler_pair_set_state_move(g_cur_wrestler, state::LockupCornerHangFlipAttacker, g_cur_opponent, state::LockupCornerHangFlipDefender);  // 0x41 corner hang flip / 0x42
            return 1;
        }
        if (input & (btn::A | btn::B)) {
            u32 kind = g_cur_wrestler->grapple_flags;
            u32 is_b = (input & btn::A) ? 0 : 1;
            // the corner moves 0x8014E5A0 [rear][strong][B] (s16)
            s32 move = mem_s16(0x8014E5A0 + ((kind >> 4) & 8) + (kind & 4) + 2 * is_b);
            wrestler_start_move(g_cur_wrestler, g_cur_slot, move);
            stats_slot_count(g_cur_wrestler, 0);
            return (u8)grapple_reversal_start(g_cur_wrestler, g_cur_opponent) ? 3 : 0;
        }
    }
    if (g_cur_pressed2 & btn::CDown) {
        u32 current = g_cur_wrestler->grapple_flags;
        if (!(current & grapple_flags::AcrossRopes) && !(current & grapple_flags::Rear)) {
            wrestler_pair_set_state_move(g_cur_wrestler, state::IrishWhipAttacker, g_cur_opponent, state::IrishWhipRunner);  // 0x0B whip attacker / 0x0C whip runner
            return 1;
        }
    }
    if ((g_cur_pressed2 & btn::CRight) && (g_match_type & match_type::Cage)) {  // a cage match
        w = g_cur_wrestler;
        u32 current = w->grapple_flags;
        if (!(current & (grapple_flags::Rear | grapple_flags::CornerSlumped))) {
            w->grapple_flags = current | grapple_flags::CageWhip;  // the cage whip
            wrestler_pair_set_state_move(g_cur_wrestler, state::IrishWhipAttacker, g_cur_opponent, state::IrishWhipRunner);  // 0x0B / 0x0C
            return 1;
        }
    }
    w = g_cur_wrestler;
    flags = w->grapple_flags;
    if (!(flags & grapple_flags::Lockup))  // not the standing lock-up
        return 2;
    if (flags & grapple_flags::FinisherCalled) {  // the finisher called
        if (flags & grapple_flags::FinisherTauntBoost) {
            s32 special = (s16)((flags & grapple_flags::Rear) ? 82 : 71);
            if ((u8)move_allowed(w, g_cur_opponent, special)) {
                wrestler_start_move(g_cur_wrestler, g_cur_slot, special);
                stats_slot_count(g_cur_wrestler, 0);
                return 0;
            }
        }
        s32 special = (s16)((g_cur_wrestler->grapple_flags & grapple_flags::Rear) ? 81 : 70);
        if ((u8)move_allowed(g_cur_wrestler, g_cur_opponent, special)) {
            wrestler_start_move(g_cur_wrestler, g_cur_slot, special);
            stats_slot_count(g_cur_wrestler, 0);
            return 0;
        }
    }
    w = g_cur_wrestler;
    flags = w->grapple_flags;
    if ((flags & (grapple_flags::FinisherMode | grapple_flags::FinisherTauntBoost)) && (g_cur_pressed2 & (btn::A | btn::B)) == (btn::A | btn::B) && (flags & grapple_flags::Strong) && !(g_cur_opponent->role_flags & role_flags::RingsideAlly)) {
        // finisher mode, A+B, strong: on the opponent's slot
        wrestler_start_move(w, g_cur_opp_slot, (s16)((flags & grapple_flags::Rear) ? 83 : 72));
        stats_slot_count(g_cur_wrestler, 0);
        return 0;
    }
    if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleHybrid) && (g_cur_pressed2 & btn::B) && (w->grapple_flags & (grapple_flags::Strong | grapple_flags::Rear)) == grapple_flags::Strong) {
        // B, strong, from the front, with the attribute +0x30 bit 0x02
        wrestler_pair_set_state_move(w, state::StrikeExchangeAttacker, g_cur_opponent, state::StrikeExchangeDefender);  // 0x5A / 0x5B
        return 1;
    }
    if (!(g_cur_wrestler->grapple_flags & grapple_flags::Rear) && (g_cur_pressed2 & btn::L))
        return 4;  // L from the front: switch sides
    u16 input = g_cur_pressed2;
    if (!(input & (btn::A | btn::B)))
        return 2;
    u32 kind = g_cur_wrestler->grapple_flags;
    u32 is_b = (input & btn::A) ? 0 : 1;
    u32 entry;
    if (kind & grapple_flags::Rear) {
        // rear: 0x8014E590 [strong][B][any d-pad]
        u32 any_dir = (g_cur_buttons & btn::DPad) ? 1 : 0;
        entry = 0x8014E590 + ((kind << 1) & 8) + 4 * is_b + 2 * any_dir;
    } else {
        // front: 0x8014E570 [strong][B][dir]: 0 none, 1 left / right, 2 up, 3 down
        u32 strong = (kind >> 2) & 1;
        u16 held = g_cur_buttons;
        u32 dir;
        if (held & btn::DUp)
            dir = 2;
        else if (held & btn::DDown)
            dir = 3;
        else
            dir = (held & (btn::DLeft | btn::DRight)) ? 1 : 0;
        entry = 0x8014E570 + 16 * strong + 8 * is_b + 2 * dir;
    }
    wrestler_start_move(g_cur_wrestler, g_cur_slot, (s16)mem_u16(entry));
    w = g_cur_wrestler;
    if (mem_u32(w->move + 0x1C) & 0x1800) {
        if (w->place_action_flags & place_action_flags::InRing) {
            stats_slot_count(w, 0);
            if ((u8)grapple_reversal_start(g_cur_wrestler, g_cur_opponent))
                return 3;
            wrestler_pair_set_state_move(g_cur_wrestler, state::MoveFollowUpWalkAttacker, g_cur_opponent, state::MoveFollowUpDefender);  // 0x64 / 0x65
            return 1;
        }
        wrestler_start_move(w, g_cur_slot, 287);
        w = g_cur_wrestler;
    }
    stats_slot_count(w, 0);
    return (u8)grapple_reversal_start(g_cur_wrestler, g_cur_opponent) ? 3 : 0;
}

// N64 0x80136D5C: the held wrestler's one reversal try per lock-up (reversal_flags 0x08 marks it used): with A /
// B / L / R pressed, chance_roll kind 1 sets reversal_flags 0x04, which grapple_reversal_start turns into the
// reversal.
// No Mercy: grapple_defender_input (0x8012906C). The finisher-mode test uses meter_flags 0x0C on both sides (No
// Mercy 0x04); a defender with role_flags 0x01 never tries (No Mercy: it rolls and only the trait lets it
// succeed); no attrs +0x34 0x1000 trait (always pressing).
// - Not against an attacker with meter_flags 0x0C unless the defender has it too; not with role_flags 0x01; once.
void grapple_defender_input(Wrestler *d, Wrestler *att, u16 pressed) {
    if (!(d->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost)) && (att->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost)))
        return;
    if (d->role_flags & role_flags::RingsideAlly)
        return;
    if (d->reversal_flags & reversal_flags::ReversalTried)  // already tried
        return;
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))  // A, B, L, R
        return;
    if ((u8)chance_roll(d, att, 1))
        d->reversal_flags |= reversal_flags::LockupReversal;  // the reversal
    d->reversal_flags |= reversal_flags::ReversalTried;
}

// N64 0x801373BC: a move's follow-up with a walk, attacker (state 0x64, called with the context block
// 0x801588F0 by state_64_move_follow_up_walk_attacker at 0x800F244C). The per-slot block at 0x80158AE0 (16 bytes a
// slot: the held one's offset x, y, z; then the walk's angle, from step 2 on the held one's direction
// relative to w's facing) keeps the other in front.
// No Mercy: state_59_move_walk_attacker (0x80129128). Takes the context block; the hold block is 16 bytes a
// slot at 0x80158AE0 (No Mercy 24 at 0x801592F0) and step 0 clears only its +0; the held one is placed at y
// 0 before the x / z translate (No Mercy: its own y); the reversal goes to state 89 (0x59; No Mercy
// 0x56); at the anim's end there is no hit_move_copy / apply_damage before the follow-up move; the
// corner angle is angle_to_corner(w, dir) (No Mercy: angle_to the corner); the corner check is
// nearest_corner(w, none, 1); the end anim also calls stats_count_landed; step 4 does not test state_flags 0x40.
// - Step 0: the walk anim (mode 2); the hold: the distance, the target (move_walk_target), the turn a frame.
// - Step 1: turning with the other in front, until a reversal at the player's frame +0x438 or the anim's
//   end: the follow-up move (A_MOVE_FOLLOWUP + 292), the walk anim (mode 3).
// - Step 2: the hold from the two positions; one walk step.
// - Step 3: walking until the corner or a side (state_flags 0x01), then the end anim.
// - Step 4: kept in bounds, then the move's events.
void state_64_move_follow_up_walk_attacker_body(u32 ctx) {
    u32 hold = 0x80158AE0 + 16u * (u32)(s32)g_cur_slot;  // the hold block (No Mercy 0x801592F0)
    g_cur_wrestler->place_action_flags |= place_action_flags::Busy;  // ? No Mercy sets action_flags Busy here (place_action_flags)
    g_cur_wrestler->pose_flags |= pose_flags::InMove;  // in a move
    switch (g_cur_wrestler->state_step) {
    case 0: {
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 2);
        mem_w32(hold, 0);
        mem_wf32(hold + 8, vec_xz_offset(&g_cur_wrestler->pos, &g_cur_opponent->pos, nullptr));  // the distance
        mem_w32(hold + 0xC, (u32)move_walk_target(g_cur_wrestler, g_cur_opponent));
        s32 turn = angle_diff(mem_s32(hold + 0xC), g_cur_wrestler->facing);  // angle_diff
        Wrestler *w = g_cur_wrestler;
        w->turn_step = WM_DIV(turn, (s32)w->anim_frames_left);  // the original traps on 0 frames left
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 1:
        if (!(g_cur_wrestler->state_flags & 0x40)) {
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 1.0f, 2);
            g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);  // angle_add
            g_cur_opponent->facing = angle_add(g_cur_wrestler->facing, 2048);
            Vec3 offset = {mem_f32(hold), mem_f32(hold + 4), mem_f32(hold + 8)};  // host copy of the hold
            Vec3 at;  // sp+0x28
            point_at_offset(&g_cur_wrestler->pos, &offset, g_cur_wrestler->facing, &at);
            at.y = 0.0f;  // sw zero
            Vec3 delta;  // sp+0x18
            vec_sub(&g_cur_opponent->pos, &at, &delta);  // delta = at - pos
            wrestler_translate_xz(g_cur_opponent, &delta);  // translate x / z
        }
        if (g_cur_wrestler->anim_frame == (s16)g_cur_wrestler->anim_player[16] && (g_cur_opponent->reversal_flags & reversal_flags::MoveReversal)) {
            // the defender's reversal
            wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_opponent, 1), 1);
            wrestler_set_state(g_cur_wrestler, state::MoveDefender);  // 0x59 move defender (No Mercy wrestler_set_state)
            g_cur_wrestler->state_flags |= 0x8;
            g_cur_wrestler->pair_other = (s8)g_cur_opp_slot;
            return;
        }
        {
            Wrestler *w = g_cur_wrestler;
            if (w->anim_frames_left > 0)
                return;
            s32 move_slot = (s8)w->move_slot;
            wrestler_start_move(w, move_slot, (s32)mem_u8(A_MOVE_FOLLOWUP + 548u * (u32)move_slot + (u32)(s32)w->move_num) + 292);
            wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 3);
        }
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 2: {
        f32 rel[4];  // sp+0x18: dx, xz distance, dz, then the angle as an s32
        vec_xz_offset(&g_cur_wrestler->pos, &g_cur_opponent->pos, rel);
        mem_wf32(hold + 8, rel[1]);
        mem_w32(hold, 0);
        mem_w32(hold + 4, 0);
        s32 angle;
        std::memcpy(&angle, &rel[3], 4);  // lw of the angle word
        mem_w32(hold + 0xC, (u32)angle_diff(angle, g_cur_wrestler->facing));
        move_walk_step(g_cur_wrestler, g_cur_opponent);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 3: {
        Wrestler *w = g_cur_wrestler;
        if (w->anim_frames_left <= 0) {
            wrestler_restart_anim(w, move_anim_id(w, 0), 0);  // No Mercy wrestler_restart_anim
            w = g_cur_wrestler;
        }
        if ((mem_u32(w->move + 0x1C) & 0x1000) && !(w->state_flags & 0x40)) {
            s32 angle = angle_to_corner(w, w->dir);  // the corner's angle
            if (mem_u32(g_cur_wrestler->move + 0x1C) & 0x20000)
                angle = angle_add(angle, 2048);
            wrestler_turn_toward(g_cur_wrestler, angle, 22, 0);
            g_cur_opponent->facing = angle_add(g_cur_wrestler->facing, 2048);
            s32 offset_angle = angle_add(g_cur_wrestler->facing, mem_s32(hold + 0xC));
            Vec3 offset = {mem_f32(hold), mem_f32(hold + 4), mem_f32(hold + 8)};  // host copy of the hold
            Vec3 at;  // sp+0x28
            point_at_offset(&g_cur_wrestler->pos, &offset, offset_angle, &at);
            at.y = 0.0f;  // sw zero
            Vec3 delta;  // sp+0x18
            vec_sub(&g_cur_opponent->pos, &at, &delta);
            wrestler_translate_xz(g_cur_opponent, &delta);
        }
        move_walk_step(g_cur_wrestler, g_cur_opponent);
        w = g_cur_wrestler;
        u32 move_flags = mem_u32(w->move + 0x1C);
        if (move_flags & 0x1000) {
            if (!(move_flags & 0x40000)) {
                s32 corner = (s16)nearest_corner(w, nullptr, 1);  // the corner it is at (-1: none)
                if (corner != -1 && corner == g_cur_wrestler->dir)
                    g_cur_wrestler->state_flags |= 0x1;
            }
            if (!(g_cur_wrestler->state_flags & 0x40))
                keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 1.0f, 2);
        } else {
            u32 blocked = keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 1.0f, 2);
            if ((blocked & 0xFFFF) != 0) {
                Wrestler *self = g_cur_wrestler;
                // the side's d-pad bits (No Mercy A_SIDE_DPAD)
                if (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)self->dir) & blocked)
                    self->state_flags |= 0x1;
            }
        }
        w = g_cur_wrestler;
        u16 sflags = w->state_flags;
        if (!(sflags & 0x1))
            return;
        w->state_flags = (u16)(sflags | 0x2);
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 2), 3);
        stats_count_landed(g_cur_wrestler);  // not in No Mercy
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 4:
        if (g_cur_wrestler->anim_player[12] != 1)  // No Mercy anim_player[12]
            state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x801379D4: the receiver of a move follow-up (state 0x65, called with the context block 0x801588F0 by
// state_65_move_follow_up_defender at 0x800F246C).
// No Mercy: state_5A_move_follow_up_defender (0x801297E0). Takes the context block; the corner point is
// joints at +0x9C, 16 bytes apart, through nearest_corner(w, point, 1); the side test's joints argument is
// state_step (2 there); step 3 does not test the attacker's state_flags 0x40.
// - Plays the attacker's animations.
// - state_flags 0x08 from the attacker hands over as a move of its own (0x58).
// - The end comes by the attacker's 0x02.
void state_65_move_follow_up_defender_body(u32 ctx) {
    g_cur_wrestler->place_action_flags |= place_action_flags::Busy;  // ? No Mercy sets action_flags Busy here (place_action_flags)
    g_cur_wrestler->pose_flags |= pose_flags::InMove;  // in a move
    Wrestler *w = g_cur_wrestler;
    s32 step = w->state_step;
    switch (step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_opponent, 1), 2);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 1:
        if (!(g_cur_opponent->state_flags & 0x40))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 1.0f, 2);
        if (g_cur_opponent->state_flags & 0x8) {  // the attacker handed over
            wrestler_unpair(g_cur_opponent);
            g_cur_wrestler->update_flags |= update_flags::PairLeader;  // No Mercy PairLeader
            g_cur_wrestler->pair_slot = (s8)g_cur_opp_slot;
            wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 1);
            wrestler_set_state(g_cur_wrestler, state::MoveAttacker);  // 0x58 move attacker
            return;
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_restart_anim(g_cur_wrestler, move_anim_id(g_cur_opponent, 1), 3);  // No Mercy wrestler_restart_anim
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 2: {
        if (w->anim_frames_left <= 0)
            wrestler_restart_anim(g_cur_wrestler, move_anim_id(g_cur_opponent, 1), 0);
        Wrestler *o = g_cur_opponent;
        u32 flags = mem_u32(o->move + 0x1C);
        if (flags & 0x1000) {
            if (flags & 0x40000) {
                // the joint the move names (move +0x10), in w's joint table at +0x9C
                Vec3 *point = (Vec3 *)((u8 *)g_cur_wrestler + 0x9C + 16 * mem_s8(o->move + 0x10));
                s32 corner = (s16)nearest_corner(g_cur_wrestler, point, 1);
                if (corner != -1 && corner == g_cur_wrestler->dir)
                    g_cur_opponent->state_flags |= 0x1;
            }
            if (!(g_cur_opponent->state_flags & 0x40))
                keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 1.0f, 2);
        } else {
            // joints: the state_step value loaded on entry (2 here)
            u32 blocked = keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 1.0f, (u32)step);
            if ((blocked & 0xFFFF) != 0) {
                Wrestler *att = g_cur_opponent;
                if ((mem_u32(att->move + 0x1C) & 0x40000) &&
                    (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)att->dir) & blocked))  // No Mercy A_SIDE_DPAD
                    att->state_flags |= 0x1;
            }
        }
        if (!(g_cur_opponent->state_flags & 0x2))
            return;
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_opponent, 3), 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        if (w->anim_player[12] != 1)  // No Mercy anim_player[12]
            state_bounds(w, g_cur_opponent, nullptr, 0);
        move_event(ctx, 31232);  // 0x7A00
        return;
    default:
        return;
    }
}

// N64 0x80137D00: where a carrying walk heads, and its angle.
// No Mercy: move_walk_target (0x80129B10). Move flags at move +0x1C; no special case for anim 16847; the
// running test is place_action_flags 0x800 with run_flags 0x20 (No Mercy action_flags Running, run_flags Whipped); the
// corner's angle comes from angle_to_corner(a, corner) (No Mercy angle_to the corner from point_120); side_point gets
// an out point.
// - Moves without 0x1000: the side ahead (side_point), turned by 0x20000 for dir only; its angle.
// - Moves with 0x1000 walk to a corner: the one nearest the facing (0x8014E610), turned by 0x20000, past
//   corners another wrestler blocks (state 24 there, a whip runner (12) or a running wrestler (place_action_flags
//   0x800, run_flags 0x20) headed to it, run_flags 0x08); both dir set; the angle, turned by 0x20000.
s32 move_walk_target(Wrestler *a, Wrestler *b) {
    if (!(mem_u32(a->move + 0x1C) & 0x1000)) {
        Vec3 point;  // sp+0x10: side_point's out
        s32 side = side_point(&a->pos, a->facing, &point);
        if (mem_u32(a->move + 0x1C) & 0x20000)
            a->dir = (s16)((side + 2) & 3);
        else
            a->dir = (s16)side;
        return mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)(s16)side);
    }
    u32 blocked = 0;
    for (s16 i = 0; i < 4; i++) {
        if (i == (s8)a->slot)
            continue;
        if (i == b->slot)
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in the slot (No Mercy roster_id)
            continue;
        s16 other_state = other->state;
        if (other_state == state::SlumpedInCorner)  // 0x18: slumped in the corner
            blocked |= 1u << (other->dir & 31);  // sllv
        if (!(other->place_action_flags & place_action_flags::InRing))  // in the ring
            continue;
        if (other_state == state::IrishWhipRunner &&(other->run_flags & run_flags::ToCorner))  // 0x0C whip runner, to a corner
            blocked |= 1u << (other->dir & 31);  // sllv
        if ((other->place_action_flags & place_action_flags::Running) && (other->run_flags & run_flags::Whipped) && (other->run_flags & run_flags::ToCorner))
            blocked |= 1u << (other->dir & 31);  // sllv
    }
    s32 best_diff = 2048;
    s32 corner = 0;  // ? s1 is not set before the loop; the first corner always passes (|diff| <= 2048)
    for (s16 i = 0; i < 4; i++) {
        // the corners' outward angles (No Mercy A_CORNER_OUT_ANGLES)
        s32 diff = abs_i(angle_diff(mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)i), a->facing));
        if (!(best_diff < diff)) {
            best_diff = diff;
            corner = i;
        }
    }
    if (mem_u32(a->move + 0x1C) & 0x20000)
        corner = (corner + 2) & 3;
    u32 blocked_corners = blocked & 0xFF;
    if ((blocked_corners >> corner) & 1) {
        corner = (corner + 1) & 3;
        if ((blocked_corners >> corner) & 1) {
            corner = (corner - 2) & 3;
            if ((blocked_corners >> corner) & 1)
                corner = (corner - 1) & 3;
        }
    }
    a->dir = (s16)corner;
    b->dir = (s16)corner;
    s32 angle = angle_to_corner(a, (s16)corner);  // the corner's angle
    if (mem_u32(a->move + 0x1C) & 0x20000)
        angle = angle_add(angle, 2048);
    return angle;
}

// N64 0x8013867C: a double-team attacker's place beside the victim (dive_target, around the victim's
// point_120 along its facing) by the kind and side, and the 10-frame slide and turn there. ctx is the
// handler context block (0x801588F0).
// No Mercy: double_team_place (0x8012A114). dive_target is not cleared first (only the kind's fields are
// set) and the front place is always 80 ahead (No Mercy 100 for a grab, grapple_flags 0x08); the slide is
// slide_vector_from_point(w, &at, 10) from point_120 (the y not replaced).
// - Front (0x1000): z 80; side 0x8000: x -50, face 1707, else x 50, face 2389.
// - Both behind (0x2000): z -80; side 0x8000: x 50, face -341, else x -50, face 341.
// - One behind (0x4000): x 0; rear (0x80): z -80, face 0, else z 80, face 2048.
// - saved_facing = victim's facing + face; the slide to the place; pos moved to point_120; turn_step a tenth
//   of the turn to saved_facing; aux_timer 0.
void double_team_place(u32 ctx) {
    (void)ctx;
    s32 face_offset = 0;
    bool face_set = false;  // ? a1 is the caller's when none of 0x1000 / 0x2000 / 0x4000 is set
    Wrestler *w = g_cur_wrestler;
    if (w->grapple_flags & grapple_flags::DoubleTeamFront) {  // front
        w->dive_target.z = 80.0f;
        if (g_cur_wrestler->grapple_flags & grapple_flags::DoubleTeamSide1) {
            face_offset = 1707;
            g_cur_wrestler->dive_target.x = -50.0f;
        } else {
            face_offset = 2389;
            g_cur_wrestler->dive_target.x = 50.0f;
        }
        face_set = true;
        w = g_cur_wrestler;
    }
    if (w->grapple_flags & grapple_flags::DoubleTeamBothRear) {  // both behind
        w->dive_target.z = -80.0f;
        if (g_cur_wrestler->grapple_flags & grapple_flags::DoubleTeamSide1) {
            face_offset = -341;
            g_cur_wrestler->dive_target.x = 50.0f;
        } else {
            face_offset = 341;
            g_cur_wrestler->dive_target.x = -50.0f;
        }
        face_set = true;
    }
    w = g_cur_wrestler;
    if (w->grapple_flags & grapple_flags::DoubleTeamOneRear) {  // one behind
        w->dive_target.x = 0.0f;  // sw zero
        if (g_cur_wrestler->grapple_flags & grapple_flags::Rear) {
            face_offset = 0;
            g_cur_wrestler->dive_target.z = -80.0f;
        } else {
            face_offset = 2048;
            g_cur_wrestler->dive_target.z = 80.0f;
        }
        face_set = true;
    }
    if (!face_set)
        WM_UNDECOMPILED("double_team_place: no kind bit, the facing offset is the caller's a1");
    g_cur_wrestler->saved_facing = angle_add(g_cur_opponent->facing, face_offset);  // angle_add
    Vec3 at;  // sp+0x10
    point_at_offset(&g_cur_opponent->point_120, &g_cur_wrestler->dive_target, g_cur_opponent->facing, &at);
    slide_vector_from_point(g_cur_wrestler, &at, 10);  // the 10-frame slide from point_120 (step_vec)
    vec_sub(&g_cur_wrestler->pos, &g_cur_wrestler->point_120, &at);  // at = point_120 - pos
    wrestler_translate_xz(g_cur_wrestler, &at);  // translate x / z: pos to point_120
    s32 turn = angle_diff(g_cur_wrestler->saved_facing, g_cur_wrestler->facing);  // angle_diff
    g_cur_wrestler->turn_step = turn / 10;
    g_cur_wrestler->aux_timer = 0;
}

// N64 0x801389E8: wrestler_push_apart(w, scale, 0, slot, 1): a slide that ignores the wrestler in `slot`
// (the one being carried or held).
// No Mercy: wrestler_slide_with (0x8012C044). No difference found (the scale comes after the slot in both).
s8 wrestler_slide_with(Wrestler *w, s8 slot, f32 scale) {
    return wrestler_push_apart(w, scale, 0, slot, 1);
}

// N64 0x80139298: keep_in_bounds for a pair: w is kept in bounds and `other` (and `other2`) get the same
// push; scale, joints; no animation window, points or mask; applied.
// No Mercy: keep_in_bounds_pair (0x8012C974). No difference found.
u32 keep_in_bounds_pair(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, nullptr, nullptr, 0, 0, joints, 1);
}

// N64 0x801392D0: keep_in_bounds for w with its pair, which gets the same push:
// `until` is w's animation player (+0x428), with the mask (the low half of the fifth argument) and joints; applied.
// No Mercy: pair_follow (0x8012C9B0). No difference found.
u32 pair_follow(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, s32 mask, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, (const u8 *)w + 0x428, nullptr, 0, (u16)mask, joints, 1);
}

// N64 0x80139310: keep_in_bounds with a point carried along: (w, other, other2, scale, no until, no pts3,
// point, mask 0, joints, apply 1); returns keep_in_bounds' result. Its one caller is double_team_slide
// (0x80138840), which passes the victim's dive_target (+0x3FC).
// No Mercy: keep_in_bounds_with_point (0x8012C9F4). No difference found (the result is keep_in_bounds'
// 32 bits here).
u32 keep_in_bounds_with_point(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 point, u32 joints) {
    // ? point is keep_in_bounds' u32 (N64 address) form; the one caller passes a field of a host Wrestler record.
    return keep_in_bounds(w, other, other2, scale, nullptr, nullptr, point, 0, joints, 1);
}

// N64 0x80139390: keeps a wrestler in bounds the way its state's row of the 20-byte table 0x8014E824 says.
// No Mercy: state_bounds (0x8012CA7C). pair_follow and keep_in_bounds_self are inlined (keep_in_bounds is
// called directly, with the same arguments they pass); the table is at 0x8014E824 (No Mercy 0x8014D70C);
// the result is 32 bits.
// - A row: s16 state, s16 partner's state, s16 third's state, f32 pair scale, u32 joints, f32 own scale; a
//   state of -1 ends the table.
// - With the partner (or the third) in the row's state: keep_in_bounds with them at the pair scale and the
//   record's animation-player bytes (+0x428) as `until`.
// - Otherwise: keep_in_bounds alone at the own scale.
// - Returns keep_in_bounds' result, 0 for no row.
u32 state_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, u16 mask) {
    for (s16 i = 0; mem_s16(0x8014E824 + 20 * (s32)i) != -1; i++) {
        u32 row = 0x8014E824 + 20 * (s32)i;
        if (w->state != mem_s16(row))
            continue;
        if (other2 && other2->state != mem_s16(row + 4))
            other2 = nullptr;
        if (other->state != mem_s16(row + 2))
            other = nullptr;
        if (!other && !other2)
            return keep_in_bounds(w, nullptr, nullptr, mem_f32(row + 16), nullptr, nullptr, 0, mask,
                                  mem_u32(row + 12), 1);
        return keep_in_bounds(w, other, other2, mem_f32(row + 8), (const u8 *)w + 0x428, nullptr, 0, mask,
                              mem_u32(row + 12), 1);
    }
    return 0;
}

// N64 0x8013F6EC: the defender of the grapple from the floor (WrestleMania 2000's state 0x92), pulled down
// from above: the animation and slide, then kept in bounds with the opponent and ended by the animation's
// move_event bits.
// No Mercy: state_87_pulled_from_above (0x801333E4). Step 0 does not test scratch_flags 0x06 or set the
// location; step 2 always runs state_bounds (no scratch_flags 0x06 gate) and its mask skips the raised-place
// test (0 with scratch_flags 0x01, else 3072 / 768 by the opponent's ring_zone bit 0); three animations
// (6587, 5755, 6589) pick the event bits instead of six.
// - Every frame: place_action_flags 0x100.
// - Step 0: floor_grapple_anim, then on to step 1 at once.
// - Step 1: floor_grapple_slide; when it is done, step 2.
// - Step 2: state_bounds(self, opponent, none, mask), move_event by the animation (512 by default).
void state_92_grapple_from_floor_defender_body(u32 ctx) {
    g_cur_wrestler->place_action_flags |= place_action_flags::BetweenPlaces;  // ctx +0x08
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        floor_grapple_anim(ctx);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if (floor_grapple_slide(ctx))
            g_cur_wrestler->state_step++;
        break;
    case 2: {
        u16 mask;
        if (w->scratch_flags & 1)
            mask = 0;
        else if (g_cur_opponent->ring_zone & 1)  // ctx +0x0C; read lhu
            mask = 3072;
        else
            mask = 768;
        state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, mask);
        s32 bits = 512;
        switch (g_cur_wrestler->anim_id) {
        case 6587: bits = 589; break;
        case 5755: bits = 588; break;
        case 6589: bits = 590; break;
        default: break;
        }
        move_event(ctx, bits);
        break;
    }
    default:
        break;
    }
}

// N64 0x8013F8E4: the defender of the grapple from the floor to the apron (WrestleMania 2000's state 0xA1),
// on the apron: the animation and slide, then the end of the move's events.
// No Mercy: state_9D_floor_to_apron_grappled (0x80133624). No difference found.
// - Every frame: place_action_flags 0x100.
// - Step 0: floor_grapple_anim, then on to step 1 at once.
// - Step 1: floor_grapple_slide; when it is done, step 2.
// - Step 2: move_event 512.
void state_A1_grapple_from_floor_to_apron_defender_body(u32 ctx) {
    g_cur_wrestler->place_action_flags |= place_action_flags::BetweenPlaces;  // ctx +0x08
    switch (g_cur_wrestler->state_step) {
    case 0:
        floor_grapple_anim(ctx);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if (floor_grapple_slide(ctx))
            g_cur_wrestler->state_step++;
        break;
    case 2:
        move_event(ctx, 512);
        break;
    default:
        break;
    }
}

// N64 0x8013F998: the animation and placement for the grapples from the floor (attacker states 0x91 / 0xA0
// and their defenders): sets lockup_facing, the 6-frame slide to the target (slide_vector_from_point) and the
// animation, then turn_step = the turn still to make / 6 and aux_timer 0.
// No Mercy: floor_grapple_anim (0x801336D4). No raised-place branches (No Mercy location 0x3C0) on either side:
// an attacker not at the apron always goes to the ring's edge (345) and a defender not at the
// apron to 190; the apron no-move variant (grapple_flags 0x4000000) plays 5754 / 5755 (No Mercy 11890 / 11891); the
// target's y is never written (the slide reads x / z only); the defender's apron path zeroes step_vec x / z
// only; the slide is slide_vector_from_point(w, target, 6) (point_120 to target into step_vec).
// - Attacker (state 0x91 or 0xA0), at the apron (grapple_flags 0x20000): 5754 with offset z -50 (with 0x4000000),
//   else move 154 (wrestler_start_move) and move_anim_id(w, 0) with offset z -77; lockup_facing from the opponent's
//   ring_zone (0x8014E600); the target is the offset from the opponent's point_120 turned by it.
// - Attacker, otherwise: the opponent's point_120 x / z, x or z set to +-345 by its own ring_zone; lockup
//   facing from its own ring_zone; 6588 from behind (grapple_flags 0x80), else 6586.
// - Defender, the opponent at the apron: step_vec x / z 0, lockup_facing from its ring_zone; 5755 (mode 6)
//   with 0x4000000, else wrestler_move_pos_to_pelvis and move_anim_id(opponent, 1) (mode 2); no slide.
// - Defender, otherwise: its own point_120 x / z, x or z set to +-190 by the opponent's ring_zone; from
//   behind 6589, scratch_flags 0x01 and the side's angle; else 6587 and the side's angle turned half round.
void floor_grapple_anim(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Vec3 offset;                   // sp+16 (y never written: point_at_offset reads x / z)
    Vec3 target;                   // sp+32 (y never written: slide_vector_from_point reads x / z)
    s32 anim;
    if (w->state == state::GrappleFromFloorAttacker || w->state == state::GrappleFromFloorToApronAttacker) {  // floor_grapple_attacker / floor_to_apron_grapple
        if (w->grapple_flags & grapple_flags::FloorToApron) {  // at the apron
            if (w->grapple_flags & grapple_flags::CounterGrab) {
                anim = 5754;
                offset.x = 0.0f;
                offset.z = -50.0f;
            } else {
                offset.x = 0.0f;
                offset.z = -77.0f;
                wrestler_start_move(g_cur_wrestler, g_cur_wrestler->slot, 154);  // No Mercy's wrestler_start_move
                anim = move_anim_id(g_cur_wrestler, 0);
            }
            // the side's facing into the ring (No Mercy's A_SIDE_IN_ANGLES), by the opponent's ring_zone
            g_cur_wrestler->lockup_facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)g_cur_opponent->ring_zone);
            point_at_offset(&g_cur_opponent->point_120, &offset, g_cur_wrestler->lockup_facing, &target);
        } else {
            target.x = g_cur_opponent->point_120.x;
            target.z = g_cur_opponent->point_120.z;
            switch (g_cur_wrestler->ring_zone) {
            case 0: target.z = 345.0f; break;
            case 1: target.x = 345.0f; break;
            case 2: target.z = -345.0f; break;
            case 3: target.x = -345.0f; break;
            default: break;
            }
            w = g_cur_wrestler;
            w->lockup_facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone);
            anim = (g_cur_wrestler->grapple_flags & grapple_flags::Rear) ? 6588 : 6586;  // from behind
        }
    } else if (g_cur_opponent->grapple_flags & grapple_flags::FloorToApron) {  // the opponent at the apron
        w->step_vec.x = 0.0f;
        g_cur_wrestler->step_vec.z = 0.0f;
        w = g_cur_wrestler;
        w->lockup_facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone);
        if (g_cur_opponent->grapple_flags & grapple_flags::CounterGrab) {
            wrestler_set_anim(g_cur_wrestler, 5755, 6);
        } else {
            wrestler_move_pos_to_pelvis(g_cur_wrestler);
            s16 style = move_anim_id(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, style, 2);
        }
        w = g_cur_wrestler;
        w->turn_step = angle_diff(w->lockup_facing, w->facing) / 6;  // No Mercy's angle_diff
        g_cur_wrestler->aux_timer = 0;
        return;
    } else {
        target.x = w->point_120.x;
        target.z = g_cur_wrestler->point_120.z;
        switch (g_cur_opponent->ring_zone) {
        case 0: target.z = 190.0f; break;
        case 1: target.x = 190.0f; break;
        case 2: target.z = -190.0f; break;
        case 3: target.x = -190.0f; break;
        default: break;
        }
        Wrestler *o = g_cur_opponent;
        if (o->grapple_flags & grapple_flags::Rear) {  // from behind
            anim = 6589;
            g_cur_wrestler->scratch_flags |= 1;
            g_cur_wrestler->lockup_facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)g_cur_opponent->ring_zone);
        } else {
            g_cur_wrestler->lockup_facing =
                angle_add(mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)o->ring_zone), 2048);  // No Mercy's angle_add
            anim = 6587;
        }
    }
    slide_vector_from_point(g_cur_wrestler, &target, 6);  // No Mercy's slide_vector: step_vec x / z over 6 frames
    wrestler_set_anim(g_cur_wrestler, (s16)anim, 3);
    w = g_cur_wrestler;
    w->turn_step = angle_diff(w->lockup_facing, w->facing) / 6;  // No Mercy's angle_diff
    g_cur_wrestler->aux_timer = 0;
}

// N64 0x8014C0B8: a move that throws an object (the animation player's byte +0x434: 1 or other) spawns it
// at the animation frame in byte +0x435.
// No Mercy: object_spawn_for_move (0x8014291C). A different object record: 48 bytes at 0x80166D90 with byte
// fields (kind 22 / 21 at +0 and +1, -1 at +2, 2 / 4 at +3; No Mercy's 180-byte record with words 32 / 31
// and flags 1 / 2), the slot kept in a per-slot byte array (No Mercy's held_obj field), the model array is
// 92 bytes apart; the angle word is copied as it is (lw / sw); returns 1 / 0.
// - Takes a free object slot, kept per wrestler slot at 0x80166E50.
// - The 48-byte object at 0x80166D90 gets kind 22 / 21 (and 2 / 4 at +3), placed 20 ahead of joint entry 4
//   (+0xDC) along the facing at the two wrestlers' mean joint-5 height, flying at the other (vec_xz_offset's
//   distance and angle between the joint-5 entries, +0xEC).
// - Its model's byte at 0x8009F128 is cleared.
// - Returns 1 when it spawned one, else 0.
s32 object_spawn_for_move(Wrestler *w, Wrestler *other, s16 mode) {
    if (mode != 0)
        return 0;
    if (w->anim_player[12] == 0)  // the animation player's object kind (No Mercy's anim_player[12])
        return 0;
    if (w->anim_frame != w->anim_player[13])  // its spawn frame (anim_player[13])
        return 0;
    s8 slot = object_free_slot();
    if (slot == -1)
        return 0;
    mem_w8(A_HELD_OBJECT + (s32)w->slot, (u8)slot);  // the wrestler's held object (No Mercy's held_obj)
    u32 obj = A_OBJECTS + 48 * (s32)slot;        // the object records (No Mercy's A_OBJECTS)
    if (w->anim_player[12] == 1) {
        mem_w8(obj + 0, 22);
        mem_w8(obj + 3, 2);
    } else {
        mem_w8(obj + 0, 21);
        mem_w8(obj + 3, 4);
    }
    mem_w8(obj + 2, 0xFF);
    mem_w8(obj + 1, mem_u8(obj + 0));
    Vec3 offset;  // sp+16 (y never written: point_at_offset reads x / z)
    Vec3 at;      // sp+32
    offset.x = 0.0f;
    offset.z = 20.0f;
    point_at_offset((Vec3 *)&w->joints[2], &offset, w->facing, &at);  // joint entry 4
    mem_wf32(obj + 4, at.x);
    mem_wf32(obj + 12, at.z);
    mem_wf32(obj + 8, (f32)((f64)(w->joints[3].y + other->joints[3].y) * 0.5));  // joint entry 5's y
    f32 to_other[4];  // dx, xz distance, dz, then the angle as an s32
    vec_xz_offset((Vec3 *)&w->joints[3], (Vec3 *)&other->joints[3], to_other);
    u32 angle_word;
    std::memcpy(&angle_word, &to_other[3], 4);  // lw / sw of the angle word
    mem_w32(obj + 0x1C, angle_word);
    mem_wf32(obj + 0x20, (f32)((f64)to_other[1] * 0.12121212121212122));
    mem_wf32(obj + 0x24, (f32)-((f64)to_other[1] * 0.01));
    mem_w32(obj + 0x2C, 0);
    mem_wf32(obj + 0x28, (f32)((f64)(other->joints[3].y - w->joints[3].y) * 0.03333333333333333));
    mem_w8(A_OBJ_MODELS + 92 * (s32)slot, 0);  // the object's model (No Mercy's A_OBJ_MODELS)
    return 1;
}

// N64 0x800EF4E4: state 0x0B, the Irish whip (the whipper; the opponent runs in 0x0C): the handler only passes
// the context block (0x801588F0) to its worker (0x80127CA0,
// state_0B_irish_whip_attacker_body).
// No Mercy: state_0B_irish_whip_attacker (0x8011A580). The body is not here: it is the worker 0x80127CA0 (an 8-step
// switch on the self record's state_step, through the context block's +0x08 pointer).
void state_0B_irish_whip_attacker() {
    state_0B_irish_whip_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF504: state 0x0C, the whipped wrestler (the whipper is in 0x0B): the handler only passes the context
// block (0x801588F0) to its worker (0x801286FC,
// state_0C_irish_whip_runner_body).
// No Mercy: state_0C_irish_whip_runner (0x8011AC94). The body is not here: it is the worker 0x801286FC (a 7-step switch
// that starts on state_flags 0x1C, as No Mercy's step 0).
void state_0C_irish_whip_runner() {
    state_0C_irish_whip_runner_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF564: state 0x11, the attacker's side of the rope lock-up (C-down across the ropes): the handler only
// passes the context block (0x801588F0) to its worker (0x80129A30,
// state_11_ropes_lockup_push_from_ring_attacker_body), the same
// worker state 0x13's handler (0x800EF5A4) calls.
// No Mercy: state_11_apron_lockup_c_down (0x8011BAC4). The body is not here: it is the worker 0x80129A30.
void state_11_ropes_lockup_push_from_ring_attacker() {
    state_11_ropes_lockup_push_from_ring_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF584: state 0x12, the defender walked along the ropes in the rope lock-up: the handler only passes
// the context block (0x801588F0) to its worker (0x80129D9C,
// state_12_ropes_lockup_push_from_ring_defender_body), the same worker
// state 0x14's handler (0x800EF5C4) calls.
// No Mercy: state_12_apron_lockup_pushed (0x8011BDD8). The body is not here: it is the worker 0x80129D9C.
void state_12_ropes_lockup_push_from_ring_defender() {
    state_12_ropes_lockup_push_from_ring_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F2070: state 0x58, a grapple move's attacker (paired with 0x59).
// No Mercy: state_55_move_attacker (0x800E8F1C). No follow-up check (move_follow_up) and no across-the-ropes
// branch: any of grapple_flags 0x700 just skips the bounds. On the last frame (anim_frames_left 1) the move-record
// test is +0x1C 0x80000 (opponent's misc_flags 0x400) and stats_count_landed follows; there is no move_table_break.
// The event mask is 0x2400 (No Mercy 0x2480).
// - The bounds against the opponent unless grapple_flags 0x700.
// - The defender's reversal (its reversal_flags 0x02 at the frame in +0x438) switches to the opponent's style
//   animation (reversal_flags 0x01) and ends the frame.
// - On the last frame: misc_flags 0x400 on the opponent for a move with record flag 0x80000, then 0x800F6964.
// - The thrown object, 0x8014C320 (No Mercy's move_texture_stamp), move_event 0x2400.
void state_58_move_attacker() {
    if (!(g_cur_wrestler->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)))
        state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    u8 opp_flags = g_cur_opponent->reversal_flags;
    if (!(opp_flags & reversal_flags::ReversalPlayed)) {
        Wrestler *w = g_cur_wrestler;
        if (w->anim_frame == w->anim_player[16] && (opp_flags & reversal_flags::MoveReversal)) {
            w->reversal_flags |= reversal_flags::ReversalPlayed;
            wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_opponent, 1), 1);
            return;
        }
    }
    if (g_cur_wrestler->anim_frames_left == 1) {
        if (mem_u32(g_cur_wrestler->move + 0x1C) & 0x80000)
            g_cur_opponent->misc_flags |= misc_flags::NoAftermath;  // no aftermath for this move
        stats_count_landed(g_cur_wrestler);
    }
    object_spawn_for_move(g_cur_wrestler, g_cur_opponent, 0);
    move_texture_stamp(g_cur_wrestler, g_cur_opponent);
    move_event(A_CUR_SLOT, 9216);
}

// N64 0x800F21B4: state 0x59, a grapple move's defender (paired with 0x58).
// No Mercy: state_56_move_defender (0x800E9174). No across-the-ropes branch: the attacker's grapple_flags 0x700 just
// skips the bounds. On the reversal the statistic is stats_slot_count(self, 0) and the pair is 0x58 / 0x59 through
// wrestler_pair_set_state_move; there is no move_table_break; after the end pose comes wrestler_settle_pose (No Mercy's
// wrestler_settle_pose).
// - The bounds against the attacker unless its grapple_flags 0x700.
// - When the attacker took the reversal (its reversal_flags 0x01): this wrestler's style animation, the attacker's
//   grapple_flags, a statistic, and the pair 0x58 / 0x59 the other way round.
// - Else when the animation ends: the time down (escape_time op 2), fall_chance 0, the end pose, 0x800F76E8,
//   and the aftermath unless misc_flags 0x400, which is then cleared.
void state_59_move_defender() {
    if (!(g_cur_opponent->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)))
        state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    if (g_cur_opponent->reversal_flags & reversal_flags::ReversalPlayed) {
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 1);
        g_cur_wrestler->grapple_flags = g_cur_opponent->grapple_flags;
        stats_slot_count(g_cur_wrestler, 0);
        wrestler_pair_set_state_move(g_cur_wrestler, state::MoveAttacker, g_cur_opponent, state::MoveDefender);  // state_58_move_attacker / state_59_move_defender
        return;
    }
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    g_cur_wrestler->escape = escape_time(g_cur_wrestler, nullptr, 2);  // No Mercy escape_time op 2
    g_cur_wrestler->fall_chance = 0;
    anim_end_apply(g_cur_wrestler);
    wrestler_settle_pose(g_cur_wrestler);
    if (!(g_cur_wrestler->misc_flags & misc_flags::NoAftermath))
        move_aftermath_check(g_cur_opponent, g_cur_opponent, g_cur_wrestler, 2);
    g_cur_wrestler->misc_flags &= (u16)~misc_flags::NoAftermath;
}

// N64 0x800F248C: state 0x66, catching a whipped runner.
// No Mercy: state_5B_counter_runner (0x800E93D8). The bounds come first, not last; the move is started by
// wrestler_start_move (No Mercy's wrestler_start_move); step 1 calls stats_count_landed on the last frame
// (anim_frames_left 1) instead of move_table_break, and the event mask is 0x2400 (No Mercy 0x2480).
// - The pair's bounds every frame.
// - Step 0: the catch: the move after move_num, its style animation (mode 3), step 1.
// - Step 1: 0x800F6964 on the last frame, then the events.
void state_66_catch_whipped_runner_attacker() {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(g_cur_wrestler, g_cur_slot, (s16)(w->move_num + 1));
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 3);
        g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
        break;
    case 1:
        if (w->anim_frames_left == 1)
            stats_count_landed(g_cur_wrestler);
        move_event(A_CUR_SLOT, 9216);
        break;
    default:
        break;
    }
}

// N64 0x800F2628: state 0x68, a grapple move that chains into another, the attacker (paired with 0x69).
// No Mercy: state_5D_chain_move (0x800E9534). No follow-up check (move_follow_up); the reversal frame is the byte
// at +0x438; stats_count_landed on the last frame (anim_frames_left 1) instead of move_table_break; event mask 0x2400
// (No Mercy 0x2480).
// - The bounds against the opponent.
// - The defender's reversal (its reversal_flags 0x02 at the frame in +0x438) switches to the opponent's style
//   animation (reversal_flags 0x01); the frame goes on.
// - 0x800F6964 on the last frame, then the events.
void state_68_chain_move_attacker() {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    u8 opp_flags = g_cur_opponent->reversal_flags;
    if (!(opp_flags & reversal_flags::ReversalPlayed)) {
        Wrestler *w = g_cur_wrestler;
        if (w->anim_frame == w->anim_player[16] && (opp_flags & reversal_flags::MoveReversal)) {
            w->reversal_flags |= reversal_flags::ReversalPlayed;
            wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_opponent, 1), 1);
        }
    }
    if (g_cur_wrestler->anim_frames_left == 1)
        stats_count_landed(g_cur_wrestler);
    move_event(A_CUR_SLOT, 9216);
}

// N64 0x800F2700: state 0x69, the receiver of a chained grapple move; when the attacker took the reversal it
// re-pairs the other way round.
// No Mercy: state_5E_chain_move_defender (0x800E95E0). No statistic on the reversal and no move_table_break; the
// pair is 0x68 / 0x69 through wrestler_pair_set_state_move.
void state_69_chain_move_defender() {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    if (g_cur_opponent->reversal_flags & reversal_flags::ReversalPlayed) {
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 1);
        wrestler_pair_set_state_move(g_cur_wrestler, state::ChainMoveAttacker, g_cur_opponent, state::ChainMoveDefender);  // state_68_chain_move_attacker / state_69_chain_move_defender
    }
    move_event(A_CUR_SLOT, 6656);
}

// N64 0x800F2798: state 0x6A, a move from a carry or pick-up, the attacker (paired with 0x6B): kept in bounds
// against the opponent, the move's objects, 0x8014C320 (No Mercy's move_texture_stamp), and the events.
// No Mercy: state_5F_carry_move (0x800E9680). No follow-up check (move_follow_up), no last-frame misc_flags 0x400
// for record flag 0x80000, no move_table_break; event mask 0x2400 (No Mercy 0x2480).
void state_6A_carry_move_attacker() {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    object_spawn_for_move(g_cur_wrestler, g_cur_opponent, 0);
    move_texture_stamp(g_cur_wrestler, g_cur_opponent);
    move_event(A_CUR_SLOT, 9216);
}

// N64 0x800F3B48: state 0x8A, the hold from behind, attacker: the handler only passes the context block
// (0x801588F0) to its worker (0x80127580,
// state_8A_rear_hold_attacker_body).
// No Mercy: state_7F_rear_hold (0x80119E00). The body is not here: it is the worker 0x80127580 (its calls
// and constants line up with No Mercy's: hold_for_partner_walk, wrestler_unpair, state 139 for the one held).
void state_8A_rear_hold_attacker() {
    state_8A_rear_hold_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3BA8: state 0x8D, carried on the shoulders: the handler only passes the context block (0x801588F0)
// to its worker (0x80133358, named state_8D_carry_defender_body in the symbols).
// No Mercy: state_82_carried (0x801254C4). The body is not here: it is the worker 0x80133358.
void state_8D_carry_defender() {
    state_8D_carry_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3F00: state 0x90, the double-team's victim.
// No Mercy: state_85_double_team_victim (0x800EA814). The move to the pelvis is open-coded (point_120 - pos,
// then the translate) where No Mercy calls wrestler_move_pos_to_pelvis; only position and facing are saved
// (No Mercy also saves tilt_x / tilt_z); no move_table_break call.
// - Every frame: pose_flags 0x2000.
// - Step 0: takes the lead's victim animation (move_anim_id 2 of rec_c), moves the record to its pelvis point and
//   saves the pose (position and facing) for the attackers to place from.
// - Step 1: the shared bounds and the move's events (0x7A00).
void state_90_double_team_victim() {
    Wrestler *w = g_cur_wrestler;
    w->pose_flags |= pose_flags::InMove;  // in a move
    if (w->state_step == 0) {
        wrestler_set_anim(w, (s16)move_anim_id(g_cur_rec_c, 2), 0);
        Vec3 offset;  // sp+0x10
        vec_sub(&w->pos, &w->point_120, &offset);  // offset = point_120 - pos
        wrestler_translate_xz(w, &offset);                       // No Mercy's wrestler_translate
        w->dive_target = w->pos;      // four words copied: +0x8C..+0x98 to +0x3FC..+0x408
        w->saved_facing = w->facing;
        w->state_step = w->state_step + 1;
    } else if (w->state_step == 1) {
        state_bounds(w, g_cur_rec_c, g_cur_rec_d, 0);
        move_event(A_CUR_SLOT, 0x7A00);
    }
}

// N64 0x800F4014: state 0x91, a grapple from the floor, attacker: the handler only passes the context block
// (0x801588F0) to its worker (0x8013F620,
// state_91_grapple_from_floor_attacker_body).
// No Mercy: state_86_floor_grapple_attacker (0x801332F0). The body is not here: it is the worker 0x8013F620
// (floor_grapple_anim, floor_grapple_slide, then the bounds and move_event, as No Mercy's).
void state_91_grapple_from_floor_attacker() {
    state_91_grapple_from_floor_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F46B8: state 0xA0, a grapple from the floor at an opponent on the apron, attacker: the handler only
// passes the context block (0x801588F0) to its worker (0x8013F828,
// state_A0_grapple_from_floor_to_apron_attacker_body).
// No Mercy: state_9C_floor_to_apron_grapple (0x80133584). The body is not here: it is the worker 0x8013F828
// (floor_grapple_anim, floor_grapple_slide, then move_event 0x2000).
void state_A0_grapple_from_floor_to_apron_attacker() {
    state_A0_grapple_from_floor_to_apron_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4DD0: state 0xBB: the handler only passes the context block (0x801588F0) to its worker
// (0x800F9B0C, state_BB_cage_wall_taunt_body): the taunt on the cage wall (animation 6526 mode 14, meter_flags
// 0x02 -> 0x04, then turnbuckle_check and move_event 92).
// Not in No Mercy (its state_D1_dragged, once paired with this, is another state).
void state_BB_cage_wall_taunt() {
    state_BB_cage_wall_taunt_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x80133358: being carried on the shoulders, the worker of state 0x8D (the carrier is in 0x8C).
// No Mercy: state_82_carried (0x801254C4). Same steps; WrestleMania 2000's animations (6369 .. 6383); the
// action_flags-like byte +0x58 gets 0x06; and the carrier's 0x02 ending sets both states (106 / 107) with
// wrestler_pair_set_state_move, then counts the stat (stats_slot_count kind 0) and calls stats_count_landed.
// - Step 0: 6383 and step 6 when the carrier failed (their state_flags 0x08), else 6369 and step 1.
// - Step 1: when the lift ends, the carried idle 6371, the escape time (kind 6), mash_count reset.
// - Step 2: +0x58 |= 0x06, follow the carrier; their state_flags decide: 0x01 dropped off (6373), 0x10 knocked
//   off (6381 from behind, else 6379; opponent = third_slot), 0x04 the carrier hit (6375), 0x02 the reversal pair
//   (states 106 / 107); otherwise the escape by recover_tick: stick_pushed clears the escape, role_flags 0x01 asks
//   the carrier to let go (0x01), else the carrier gets 0x02 and this wrestler starts move 168.
// - Steps 3 / 5 / 6: the bounds and the move's events; step 4: kept in bounds, events 0x7A00.
void state_8D_carry_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    switch ((u16)w->state_step) {  // jump table 0x801531A0, 7 entries
    case 0:
        if (o->state_flags & 0x8) {  // the lift failed
            w->state_step = 6;
            wrestler_set_anim(w, 6383, 3);
        } else {
            w->state_step = w->state_step + 1;
            wrestler_set_anim(w, 6369, 3);
        }
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 6371, 1);
        w->escape = escape_time(w, o, 6);  // No Mercy's escape_time
        mash_count(w, 0, 0);
        w->state_step = w->state_step + 1;
        return;
    case 2:
        w->hold_flags |= (hold_flags::Held | hold_flags::BreakUpTarget);  // No Mercy's action_flags Held | BreakUpTarget
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (o->state_flags & 0x1) {
            wrestler_set_anim(w, 6373, 1);
            w->state_step = w->state_step + 1;
        } else if (o->state_flags & 0x10) {
            wrestler_set_anim(w, (w->pose_flags & pose_flags::FromBehind) ? 6381 : 6379, 1);
            w->state_step = 4;
            w->opponent = w->third_slot;
        } else if (o->state_flags & 0x4) {
            wrestler_set_anim(w, 6375, 1);
            w->state_step = 5;
        } else if (o->state_flags & 0x2) {
            wrestler_set_anim(w, (s16)move_anim_id(w, 0), 1);
            wrestler_pair_set_state_move(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);  // No Mercy's wrestler_pair_set_state_move
            stats_slot_count(w, 0);
            stats_count_landed(w);
        } else if ((s8)recover_tick(w, g_cur_pressed)) {  // ctx +0x1E
            if ((s16)g_cur_stick_pushed != 0) {  // ctx +0x24, read with lh
                w->escape = 0;
            } else if (w->role_flags & role_flags::RingsideAlly) {
                o->state_flags |= 0x1;  // ask the carrier to let go
            } else {
                o->state_flags |= 0x2;
                wrestler_start_move(w, g_cur_slot, 168);  // No Mercy's wrestler_start_move
            }
        }
        return;
    case 3:
    case 5:
    case 6:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    case 4:
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 31232);
        return;
    default:
        return;
    }
}

// N64 0x80136018: the lock-up's time limit: 90 frames when the opponent has meter_flags 0x04 or 0x08, 210 for a
// strong (grapple_flags 0x04) lock-up, else 150.
// No Mercy: lockup_time_limit (0x80128328). The opponent's test is meter_flags & 0x0C (two bits).
s32 lockup_time_limit(Wrestler *w, const Wrestler *o) {
    if (o->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost))
        return 90;
    return (w->grapple_flags & grapple_flags::Strong) ? 210 : 150;
}

// N64 0x80136C58: the defender's reversal of the move just started. Needs the defender's reversal_flags 0x04 and the
// move reversible (record word +0x1C bit 0x01).
// - In the lock-up (grapple_flags 0x800) from behind (0x80): 85 when strong (0x04; the defender's grapple_flags = 4),
//   else 84.
// - The lock-up from the front, or grapple_flags 0x100: the defender gets reversal_flags 0x02 and the move's own
//   reversal (move_anim_offset), and no reversal is counted.
// - Otherwise 148 (grapple_flags 0x200) / 152 (0x400).
// - The reversal: the defender starts the move, stats_slot_count kind 0, returns 1.
// No Mercy: grapple_reversal_start (0x80128F5C). No trait 0x1000 branch (move 162); the move record flag is at
// +0x1C (No Mercy +0x20); stats_slot_count takes only the defender and kind 0.
s32 grapple_reversal_start(Wrestler *att, Wrestler *def) {
    u8 def_reversal_flags = def->reversal_flags;
    if (!(def_reversal_flags & reversal_flags::LockupReversal))
        return 0;
    if (!(mem_u32(att->move + 0x1C) & 0x1))
        return 0;
    u32 flags = att->grapple_flags;
    s32 move;
    if (flags & grapple_flags::Lockup) {
        if (!(flags & grapple_flags::Rear)) {
            def->reversal_flags = def_reversal_flags | reversal_flags::MoveReversal;
            wrestler_start_move(def, att->slot, (s16)move_anim_offset(att, def, 0));  // No Mercy's move_anim_offset
            return 0;
        }
        if (flags & grapple_flags::Strong) {
            def->grapple_flags = grapple_flags::Strong;
            move = 85;
        } else {
            move = 84;
        }
    } else if (flags & grapple_flags::CornerSlumped) {
        def->reversal_flags = def_reversal_flags | reversal_flags::MoveReversal;
        wrestler_start_move(def, att->slot, (s16)move_anim_offset(att, def, 0));
        return 0;
    } else {
        // With neither 0x200 nor 0x400 the original never sets a2: the move is what the caller left in a2.
        // Every caller (lockup_input's four sites) calls stats_slot_count(att, 0) just before, whose kind-0 path
        // returns with a2 = att->move_num (lh +0x448 at 0x800F67EC / 0x800F67FC).
        move = att->move_num;
        if (flags & grapple_flags::DefenderOnApron)
            move = 148;
        if (flags & grapple_flags::AttackerOnApron)
            move = 152;
    }
    wrestler_start_move(def, def->slot, (s16)move);  // No Mercy's wrestler_start_move
    stats_slot_count(def, 0);
    return 1;
}

// N64 0x80138034: one step of the carrying walk, both moved: towards the corner (record flag 0x1000) or
// straight at the ring side dir; the speed class from the record's flag 0x10000 (2, else 0).
// No Mercy: move_walk_step (0x80129E30). The speed classes are 2 / 0 (No Mercy 8 / 2), walk_speed takes a
// scratch Vec3; the corner angle comes from angle_to_corner(a, dir) instead of dir8_to the corner table; the
// record flags are at +0x1C (No Mercy +0x20).
void move_walk_step(Wrestler *a, Wrestler *b) {
    Vec3 step;  // sp+0x10: walk_speed's scratch, then the step
    f32 speed = walk_speed(a, &step, (mem_u16(a->move + 0x1C) & 1) << 1);  // lhu: word +0x1C bit 0x10000
    s32 angle;
    if (mem_u32(a->move + 0x1C) & 0x1000)
        angle = angle_to_corner(a, a->dir);
    else
        angle = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)a->dir);
    vec_from_angle(angle, speed, &step);
    wrestler_translate_xz(a, &step);  // No Mercy's wrestler_translate
    wrestler_translate_xz(b, &step);
}

// N64 0x80138840: one frame of the double-team slide into place (the context block 0x801588F0 is the
// argument): for the first 10 frames moves by step_vec, turns by turn_step, keeps in bounds against itself
// and rec_d carrying the victim's dive_target along, and returns 0; after that faces saved_facing, is put
// exactly on the place (the victim's dive_target plus its own, turned by the victim's facing) and returns 1.
// No Mercy: double_team_slide (0x8012A308). The final placement writes point_at_offset's result straight
// into pos (x and z only, y is kept); No Mercy builds a temporary with pos.y and translates by the
// difference.
// - aux_timer < 10: translate by step_vec; facing += turn_step; keep_in_bounds_with_point(w, w, rec_d, 4.0,
//   &victim->dive_target, 0xFFFFE); aux_timer + 1; 0.
// - Otherwise: facing = saved_facing; pos = point_at_offset(&victim->dive_target, &w->dive_target,
//   victim->facing); 1.
s32 double_team_slide(u32 ctx) {
    (void)ctx;  // the asm reads self (+8), rec_a (+12) and rec_d (+24) of the block: the g_cur_* globals
    Wrestler *w = g_cur_wrestler;
    if (w->aux_timer < 10) {
        wrestler_translate_xz(w, &w->step_vec);  // translate x / z
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);  // angle_add
        Wrestler *o = g_cur_opponent;
        // ? keep_in_bounds_with_point takes the carried point as an N64 address (mem_* inside); the asm passes
        // the victim's dive_target (+0x3FC) in its record. The host record is mirrored into the image at the
        // record's N64 address around the call so the push lands on the host field (x and z only).
        s32 victim_slot = (s32)(o - g_wrestlers);
        u32 point = A_WRESTLERS + 1172u * (u32)victim_slot + 0x3FC;
        mem_wf32(point + 0, o->dive_target.x);
        mem_wf32(point + 4, o->dive_target.y);
        mem_wf32(point + 8, o->dive_target.z);
        keep_in_bounds_with_point(g_cur_wrestler, g_cur_wrestler, g_cur_rec_d, 4.0f, point, 0xFFFFE);
        o->dive_target.x = mem_f32(point + 0);
        o->dive_target.z = mem_f32(point + 8);
        g_cur_wrestler->aux_timer = (s16)(g_cur_wrestler->aux_timer + 1);
        return 0;
    }
    w->facing = w->saved_facing;
    // The place: the victim's dive_target plus this wrestler's dive_target turned by the victim's facing,
    // written straight into pos.
    point_at_offset(&g_cur_opponent->dive_target, &g_cur_wrestler->dive_target, g_cur_opponent->facing,
                    &g_cur_wrestler->pos);
    return 1;
}

// N64 0x8013FD7C: the floor grapple states' slide (the context block 0x801588F0 is the argument): for the
// first 6 frames moves by step_vec, turns by turn_step, counts aux_timer up and returns 0; after that sets
// facing to lockup_facing (+0x84) and returns 1.
// No Mercy: floor_grapple_slide (0x80133C58). Once the 6 frames are done the facing is set to lockup_facing
// (+0x84) every call; No Mercy only returns 1.
s8 floor_grapple_slide(u32 ctx) {
    (void)ctx;  // the asm reads self (+8) of the block: g_cur_wrestler
    Wrestler *w = g_cur_wrestler;
    if (w->aux_timer >= 6) {
        w->facing = w->lockup_facing;
        return 1;
    }
    wrestler_translate_xz(w, &w->step_vec);  // translate x / z
    g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);  // angle_add
    g_cur_wrestler->aux_timer = (s16)(g_cur_wrestler->aux_timer + 1);
    return 0;
}

// N64 0x800F067C: states 0x2D, 0x2E and 0x2F: the handler only passes the context block (0x801588F0) to its
// worker (0x80132340, state_2D_floor_strike_at_apron_opponent_body).
void state_2D_floor_strike_at_apron_opponent() {
    state_2D_floor_strike_at_apron_opponent_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F2030: state 0x56: the handler only passes the context block (0x801588F0) to its worker
// (0x80136DF0, state_56_lockup_struggle_attacker_body): the attacker's side of the lock-up mashing contest.
void state_56_lockup_struggle_attacker() {
    state_56_lockup_struggle_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F2050: state 0x57: the handler only passes the context block (0x801588F0) to its worker
// (0x80137190, state_57_lockup_struggle_defender_body): the defender's side of the lock-up mashing contest.
void state_57_lockup_struggle_defender() {
    state_57_lockup_struggle_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F2804: state 0x6B: keeps the wrestler in bounds against the opponent and runs the move's events
// with event mask 6656 (0x1A00). No step switch.
// No Mercy: state_60_carry_move_defender (0x800E9724).
void state_6B_carry_move_defender() {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // result unused
    move_event(A_CUR_SLOT, 6656);
}

// N64 0x800F6684: the variant of a move for the defender: move + 1-4, from the 2-bit entry for the move's
// record index in the table of the defender's build (0x80087330, 720 bytes per build, attrs +1).
// - kind 0: the attacker's current move (+0x448) with its record index +0x44C.
// - Else move `kind` with its word from 0x80096370 by the attacker's slot.
// - Returns the sum cut to an s16.
// No Mercy: move_anim_offset (0x800EC7D8), not paired by the group. No difference found beyond the
// addresses and offsets.
s32 move_anim_offset(Wrestler *attacker, Wrestler *defender, s32 kind) {
    s32 move = kind;  // t0
    u16 anim;         // a3
    if ((s16)kind == 0) {
        anim = attacker->move_record_id;
        move = (u16)attacker->move_num;  // lhu
    } else {
        // the move-record indices (No Mercy A_MOVE_RECORD_IDS)
        anim = mem_u16(A_MOVE_RECORD_IDS + (u32)((s32)attacker->slot * 1096) + (u32)(2 * (s32)(s16)kind));
    }
    s32 build = mem_s8(defender->attrs + offsetof(WrestlerAttrs, move_variant));
    s32 anim_num = (s16)anim;
    // the variant table by build (No Mercy A_BUILD_MOVE_VARIANTS)
    u8 variants = mem_u8(A_BUILD_MOVE_VARIANTS + (u32)(build * 720) + (u32)(anim_num / 4));
    s32 shift = 6 - 2 * (s32)(anim & 3);
    return (s16)(move + ((variants >> shift) & 3) + 1);
}

// N64 0x800F7C9C: whether wrestler w may do the move command `command` against o, by w's grapple_flags position
// bits, w's attribute word (+0x38 of the attrs record) and, for some commands, meter_flags 0x04 and o's location.
// - 70 / 81 / 71 / 82: grapple_flags 0x800 and 0x04, with 0x01 (70, 81) or 0x02 (71, 82); 0x80 clear (70, 71) or set
//   (81, 82); attribute bit 0x01 / 0x02 / 0x04 / 0x08.
// - 147 / 151 / 128 / 138: grapple_flags 0x200 / 0x400 / 0x100 / 0x100 and 0x80; attribute bit 0x800 / 0x1000 /
//   0x200 / 0x400; then grapple_flags & 0x05 must be 0x05.
// - 102, 103: attribute 0x10, meter_flags 0x04, o in place_action_flags 0x800 with o->run_flags & 0x220, and w and o
//   sharing place_action_flags 0x28.
// - 257 / 275: attribute 0x2000 / 0x8000, meter_flags 0x04, o not in place_action_flags 0x200.
// - 262: attribute 0x4000, meter_flags 0x04, o IN place_action_flags 0x200 (the opposite test of 257 / 275).
// - Anything else (104, 105, 106 included): 0.
// No Mercy: move_allowed (0x800EDACC).
s32 move_allowed(Wrestler *w, Wrestler *o, s32 command) {
    u32 position;        // w's grapple_flags position bits
    u32 attribute_bit;   // the attribute bit tested
    switch ((s16)command) {
    case 70:
        position = w->grapple_flags;
        if (!(position & grapple_flags::Lockup) || !(position & grapple_flags::FinisherMode) || !(position & grapple_flags::Strong) ||
            (position & grapple_flags::Rear))
            return 0;
        return (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1) != 0;
    case 81:
        position = w->grapple_flags;
        if (!(position & grapple_flags::Lockup) || !(position & grapple_flags::FinisherMode) || !(position & grapple_flags::Strong) ||
            !(position & grapple_flags::Rear))
            return 0;
        return (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x2) != 0;
    case 71:
        position = w->grapple_flags;
        if (!(position & grapple_flags::Lockup) || !(position & grapple_flags::FinisherTauntBoost) ||
            !(position & grapple_flags::Strong) || (position & grapple_flags::Rear))
            return 0;
        return (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x4) != 0;
    case 82:
        position = w->grapple_flags;
        if (!(position & grapple_flags::Lockup) || !(position & grapple_flags::FinisherTauntBoost) ||
            !(position & grapple_flags::Strong) || !(position & grapple_flags::Rear))
            return 0;
        return (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x8) != 0;
    case 147:
        position = w->grapple_flags;
        if (!(position & grapple_flags::DefenderOnApron))
            return 0;
        attribute_bit = mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x800;
        break;
    case 151:
        position = w->grapple_flags;
        if (!(position & grapple_flags::AttackerOnApron))
            return 0;
        attribute_bit = mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1000;
        break;
    case 128:
        position = w->grapple_flags;
        if (!(position & grapple_flags::CornerSlumped))
            return 0;
        attribute_bit = mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x200;
        break;
    case 138:
        position = w->grapple_flags;
        if (!(position & grapple_flags::CornerSlumped) || !(position & grapple_flags::Rear))
            return 0;
        attribute_bit = mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x400;
        break;
    case 102:
    case 103: {
        if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x10))
            return 0;
        if (!(w->meter_flags & meter_flags::FinisherMode))
            return 0;
        u16 opponent_place = o->place_action_flags;
        if (!(opponent_place & place_action_flags::Running))
            return 0;
        if (!(o->run_flags & (run_flags::Whipped | run_flags::RopeReversal)))
            return 0;
        return ((w->place_action_flags & opponent_place) & (place_action_flags::InRing | place_action_flags::OnFloor)) != 0;
    }
    case 275:
    case 257:
        if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & ((s16)command == 275 ? 0x8000 : 0x2000)))
            return 0;
        if (!(w->meter_flags & meter_flags::FinisherMode))
            return 0;
        if (o->place_action_flags & place_action_flags::Down)
            return 0;
        return 1;
    case 262:
        if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x4000))
            return 0;
        if (!(w->meter_flags & meter_flags::FinisherMode))
            return 0;
        // the asm returns 1 here when o IS in place_action_flags 0x200 (257 / 275 return 0 for it)
        return (o->place_action_flags & place_action_flags::Down) != 0;
    default:
        return 0;
    }
    // 147, 151, 128, 138: the attribute bit, then grapple_flags 0x01 and 0x04 both set
    if (attribute_bit == 0)
        return 0;
    return (position & (grapple_flags::FinisherMode | grapple_flags::Strong)) == (grapple_flags::FinisherMode | grapple_flags::Strong) ? 1 : 0;
}

// N64 0x800F9B0C: the taunt on the cage wall (state 0xBB): anim 6526 (mode 14), meter_flags 0x02 moved to 0x04;
// then turnbuckle_check(ctx, 1) and move_event(ctx, 92) each frame.
void state_BB_cage_wall_taunt_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 6526, 14);
        w = g_cur_wrestler;
        u8 flags = w->meter_flags;
        if (flags & meter_flags::Special) {
            w->meter_flags = flags & (u8)~meter_flags::Special;
            g_cur_wrestler->meter_flags |= meter_flags::FinisherMode;
        }
        g_cur_wrestler->state_step++;
        break;
    }
    case 1:
        turnbuckle_check(ctx, 1);
        move_event(ctx, 92);
        break;
    }
}

// N64 0x80127580: the hold from behind, the holder (state 0x8A's worker; the one held is in 0x8B). Takes the
// context block (0x801588F0): +0x08 / +0x0C are g_cur_wrestler / g_cur_opponent, +0x00 the slot, +0x1C / +0x1E
// the buttons held / pressed.
// - Step 0: place_action_flags 0x01 (busy), the grab 6358 (6352 from the apron, grapple_flags 0x20), mode 2.
// - Step 1: when it ends, the hold distance (0x801589F0 by slot) and the hold idle 6360 (6354 from the apron).
// - Step 2: off the apron the byte +0x58 gets 0x11; when the opponent is no longer held (0x8B), unpaired and
//   on. While it is, the walk (hold_for_partner_walk); R or match_play_stopped lets go (state_flags 0x01); with
//   0x01 or 0x02, 0x04 and the next step at once (wrestler_set_step -1).
// - Step 3: the end: 6356 from the apron; else 6362 with the opponent still held and state_flags 0x01, 6364
//   otherwise; then step 4.
// - Step 4: place_action_flags 0x01, kept in bounds (2.0), the events.
// No Mercy: state_7F_rear_hold (0x80119E00), not paired by the group file (the handler state_8A_rear_hold_attacker
// names it). No slide into place (grapple_flags 0x180) at steps 0 / 1; the action_flags bits are place_action_flags
// 0x01 and the byte +0x58 0x11 (No Mercy action_flags 0x240); the interruption test is match_play_stopped.
void state_8A_rear_hold_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08, read once
    switch (w->state_step) {
    case 0:
        w->place_action_flags |= place_action_flags::Busy;  // busy (No Mercy action_flags 0x01)
        wrestler_set_anim(w, (w->grapple_flags & grapple_flags::FromApron) ? 6352 : 6358, 2);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        // the hold distance, by slot (No Mercy 0x80159240)
        mem_wf32(0x801589F0 + 4u * (u32)(s32)g_cur_slot, vec_xz_offset(&w->pos, &g_cur_opponent->pos, nullptr));
        wrestler_set_anim(w, (w->grapple_flags & grapple_flags::FromApron) ? 6354 : 6360, 0);
        w->state_step++;
        return;
    case 2:
        if (!(w->grapple_flags & grapple_flags::FromApron))
            w->hold_flags |= (hold_flags::Holding | hold_flags::RearHold);  // No Mercy action_flags 0x240 (holding, from behind)
        if (g_cur_opponent->state != state::RearHoldDefender) {  // the one held
            wrestler_unpair(w);
            w->state_step++;
            return;
        }
        hold_for_partner_walk(w, g_cur_opponent, g_cur_buttons, mem_f32(0x801589F0 + 4u * (u32)(s32)g_cur_slot));
        if ((g_cur_pressed & btn::R) || (s8)match_play_stopped())
            w->state_flags |= 0x1;
        if (w->state_flags & 0x3) {
            w->state_flags |= 0x4;
            wrestler_set_step(w, -1);
        }
        return;
    case 3: {
        s32 anim = 6356;
        if (!(w->grapple_flags & grapple_flags::FromApron)) {
            anim = 6364;
            if (g_cur_opponent->state == state::RearHoldDefender && (w->state_flags & 0x1))  // still held
                anim = 6362;
        }
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 4:
        w->place_action_flags |= place_action_flags::Busy;  // busy
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80127CA0: the Irish whip, the whipper (state 0x0B's worker; the opponent runs in 0x0C). Takes the
// context block (0x801588F0): +0x08 / +0x0C are g_cur_wrestler / g_cur_opponent (re-read at every use in the
// original; nothing here changes them), +0x00 the slot, +0x20 the input word g_cur_held2.
// - Step 0: the set-up: reversal_flags 0x04 off, pose_flags 0x02 off on both; grapple_flags 0x1000000 / 0x2000000 when
//   the whipper / the whipped lacks trait IrishWhip, both dropped for grapple_flags 0x01 on an opponent without
//   meter_flags 0x04; the opponent's run_flags 0x22, 0x40 with grapple_flags 0x04; the distance kept (0x80158A00 by
//   slot); 5819 (5829 on an opponent in the corner, grapple_flags 0x100). The direction: from the corner, the
//   opponent's dir + 2 as a corner (odd); else the side nearest behind the whipper (s4) and the corner
//   nearest (s5), then the d-pad (g_cur_held2: with grapple_flags 0x20000000 d-pad 8 gives 0 and the rest their
//   even direction; else the d-pad - 1), none the nearest side; within 768 of the facing the nearest side
//   / corner of the same kind.
//   - whip_target (No Mercy whip_target) taking it: with the opponent's state_flags 0x01, stats_slot_count 80,
//     the use count and the pair 0x0D / 0x0E; with 0x02 the pair 0x0F / 0x10; else step 4.
//   - Else stats_slot_count 75; with 0x2000000 the resisted whip 5827 (5831 in the corner), step 7.
//   - A corner from inside the ring (place_action_flags 0x08): the opponent's run_flags 0x02 off, 0x08 on. Else with
//     grapple_flags 0x20000000 and no run_flags 0x08 the cage whip (dir, the pair 0xB6 / 0xB7). Else the turn
//     toward the direction over the animation (frame count +0x42C).
//   - The opponent's dir the direction / 2, step 1.
// - Step 1: unless 0x1000000, turning together (toward the corner over the frames left, for run_flags 0x08)
//   and the whipper put back at the kept distance in front of the opponent. When the animation ends: from the
//   corner whip_place_runner; the runner reversing (reversal_flags 0x04) 5824 (step kept); else 5821 (5825 for
//   0x1000000), the use count, step 2. Kept in bounds unless 0x100.
// - Step 2: kept in bounds unless 0x100, the events.
// - Step 3: the reversed whip: when the animation ends move 4, apply_damage, both turned round,
//   whip_place_runner, 5821 (move 5 and 5825 for the opponent's 0x1000000), back to step 2; kept in bounds.
// - Steps 4-5: the distance kept; while count_timer runs the slide (wrestler_translate_xz by step_vec, the turn) with
//   the runner placed the kept distance in front; the follow while the opponent has state_flags 0x18; at
//   +0x438's frame with 0x10 and the opponent's reversal_flags 0x04 the reversal (the opponent's state_flags
//   0x20, anim + 2, step 6); the events.
// - Step 6: the follow, event 2649. Step 7: the follow, event 70.
// No Mercy: state_0B_whip_attacker (0x8011A580). The
// direction search and the d-pad are inline here (No Mercy whip_direction); step 0 tallies stats; the
// targets' outcomes pick the pairs 0x0D / 0x0E and 0x0F / 0x10 here; the reversed whip uses apply_damage (No
// Mercy hit_move_copy + spirit_exchange); steps 4-5 are a timed slide (count_timer, step_vec) instead of
// pair_scripted_place / pair_slide_step, the follow mask 768 / 3072 by dir and the reversal at the
// whipper's reversal frame (No Mercy: the runner's); step 6 is the follow after it.
void state_0B_irish_whip_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    u32 hold_at = 0x80158A00 + 4u * (u32)(s32)g_cur_slot;  // the kept distance, by slot (No Mercy hold_dist)
    switch (w->state_step) {
    case 0: {
        w->reversal_flags &= (u8)~reversal_flags::LockupReversal;
        w->pose_flags &= (u16)~pose_flags::FromBehind;
        o->pose_flags &= (u16)~pose_flags::FromBehind;
        if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip))
            w->grapple_flags |= grapple_flags::WhipTrip;  // the whipper trips the runner (No Mercy WhipTrip)
        if (!(mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip))
            w->grapple_flags |= grapple_flags::WhipResisted;  // the opponent resists (No Mercy WhipResisted)
        if ((w->grapple_flags & grapple_flags::FinisherMode) && !(o->meter_flags & meter_flags::FinisherMode)) {
            w->grapple_flags &= (u32)~grapple_flags::WhipTrip;
            w->grapple_flags &= (u32)~grapple_flags::WhipResisted;
        }
        o->run_flags = (run_flags::ToSide | run_flags::Whipped);  // 0x22
        if (w->grapple_flags & grapple_flags::Strong)
            o->run_flags |= run_flags::StrongWhip;
        mem_wf32(hold_at, vec_xz_offset(&w->pos, &o->pos, nullptr));
        wrestler_set_anim(w, (w->grapple_flags & grapple_flags::CornerSlumped) ? 5829 : 5819, 2);
        s32 whip_dir;      // s1
        s32 best_diff = 2048;   // s3
        s32 side = 0;      // s4: ? left as the caller's register in the original when the corner path skips the search
        s32 corner = 0;    // s5: ? likewise
        if (w->grapple_flags & grapple_flags::CornerSlumped) {  // in the corner: the opponent's dir + 2, as a corner
            whip_dir = ((o->dir + 2) & 0x3) << 1 | 1;
        } else {
            // the side (even direction) nearest behind the whipper
            for (s16 i = 0; i < 8; i += 2) {
                s32 behind = angle_add(w->facing, 2048);  // angle_add
                s32 diff = abs_i(angle_diff(behind, mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)i)));  // the dir8 angles
                if (diff < best_diff) {
                    best_diff = diff;
                    side = i;
                }
            }
            // the corner (odd direction) nearest behind the whipper
            best_diff = 2048;
            for (s16 i = 1; i < 8; i += 2) {
                s32 behind = angle_add(w->facing, 2048);
                s32 diff = abs_i(angle_diff(behind, angle_to_corner(w, i / 2)));  // the corner's angle
                if (diff < best_diff) {
                    best_diff = diff;
                    corner = i;
                }
            }
            if (w->grapple_flags & grapple_flags::CageWhip) {
                whip_dir = dpad_dir8(g_cur_held2);
                if ((s16)whip_dir == 0) {
                    whip_dir = side;
                } else {
                    if (!(whip_dir & 1)) {
                        whip_dir++;
                        if ((s16)whip_dir >= 9)
                            whip_dir = 1;
                    }
                    if ((s16)whip_dir != 0)
                        whip_dir--;
                    else
                        whip_dir = side;
                }
            } else {
                whip_dir = dpad_dir8(g_cur_held2);
                if ((s16)whip_dir != 0)
                    whip_dir--;
                else
                    whip_dir = side;
            }
        }
        if (abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)whip_dir), w->facing)) < 768)
            whip_dir = (whip_dir & 1) ? corner : side;
        if ((s8)whip_target(ctx, (s16)whip_dir)) {  // No Mercy whip_target
            u16 flags = o->state_flags;
            if (flags & 0x1) {
                stats_slot_count(w, 80);
                stats_count_landed(w);  // the move's use count
                wrestler_pair_set_state_move(w, state::ShoveAtWallAttacker, o, state::ShoveAtWallDefender);
                return;
            }
            if (flags & 0x2) {
                wrestler_pair_set_state_move(w, state::PutIntoRingAttacker, o, state::PutIntoRingDefender);
                return;
            }
            w->state_step = 4;
            return;
        }
        stats_slot_count(w, 75);
        if (w->grapple_flags & grapple_flags::WhipResisted) {  // resisted
            wrestler_set_anim(w, (w->grapple_flags & grapple_flags::CornerSlumped) ? 5831 : 5827, 2);
            w->state_step = 7;
            return;
        }
        if ((whip_dir & 1) && (w->place_action_flags & place_action_flags::InRing)) {  // a corner, from inside the ring
            o->run_flags &= (u16)~run_flags::ToSide;
            o->run_flags |= run_flags::ToCorner;  // to the corner
        } else if ((w->grapple_flags & grapple_flags::CageWhip) && !(o->run_flags & run_flags::ToCorner)) {
            w->dir = (s16)((s16)whip_dir / 2);
            wrestler_pair_set_state_move(w, state::CageWhipAttacker, o, state::CageWhipDefender);
            return;
        } else {
            s32 target_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)whip_dir);
            s32 turn = angle_diff(target_angle, angle_add(w->facing, 2048));
            // ? the original divides by the anim player's frame count (+0x42C) and traps (break) when it is 0
            w->turn_step = WM_DIV(turn, (s32)w->anim_player[4]);
        }
        o->dir = (s16)((s16)whip_dir / 2);
        w->state_step++;
        return;
    }
    case 1:
        if (!(w->grapple_flags & grapple_flags::WhipTrip)) {
            if (o->run_flags & run_flags::ToCorner) {  // to the corner
                s32 turn = angle_diff(angle_to_corner(o, o->dir), o->facing);
                s16 frames = w->anim_frames_left;
                if (frames == 0)
                    frames = 1;
                w->turn_step = WM_DIV(turn, (s32)frames);
            }
            w->facing = angle_add(w->facing, w->turn_step);
            o->facing = angle_add(o->facing, w->turn_step);
            // ? the offset's y is an unset stack word in the original; point_at_offset does not read it
            Vec3 offset;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = mem_f32(hold_at);
            point_at_offset(&o->pos, &offset, o->facing, &w->pos);
        }
        if (w->anim_frames_left <= 0) {
            if (w->grapple_flags & grapple_flags::CornerSlumped)
                whip_place_runner(w, o);
            if (o->reversal_flags & reversal_flags::LockupReversal) {  // the runner reverses
                wrestler_set_anim(w, 5824, 0);
                return;
            }
            wrestler_set_anim(w, (w->grapple_flags & grapple_flags::WhipTrip) ? 5825 : 5821, 0);
            stats_count_landed(w);
            w->state_step++;
        }
        if (!(w->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        return;
    case 2:
        if (!(w->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        move_event(ctx, 0);
        return;
    case 3:
        if (w->anim_frames_left <= 0) {
            wrestler_set_generic_move(w, 4);  // the reversal's move
            apply_damage(w, w, o);
            w->facing = angle_add(w->facing, 2048);
            o->facing = angle_add(o->facing, 2048);
            whip_place_runner(w, o);
            s32 anim = 5825;
            if (o->grapple_flags & grapple_flags::WhipTrip)
                wrestler_set_generic_move(w, 5);
            else
                anim = 5821;
            wrestler_set_anim(w, anim, 0);
            w->state_step--;
        }
        if (!(w->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        return;
    case 4:
        mem_wf32(hold_at, vec_xz_offset(&w->pos, &o->pos, nullptr));
        w->state_step++;
        [[fallthrough]];
    case 5: {
        w->count_timer--;
        if ((s16)w->count_timer >= 0) {  // ? lhu / addiu / sh then lh: the field read signed
            wrestler_translate_xz(w, &w->step_vec);  // No Mercy's wrestler_translate
            w->facing = angle_add(w->facing, w->turn_step);
            o->facing = angle_add(w->facing, 2048);
            // ? the offset's y is an unset stack word in the original; point_at_offset does not read it
            Vec3 offset;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = mem_f32(hold_at);
            point_at_offset(&w->pos, &offset, w->facing, &o->pos);
        }
        if (o->state_flags & 0x18)
            pair_follow(w, o, nullptr, 2.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        u16 flags = o->state_flags;
        if ((flags & 0x10) && w->anim_frame == (s16)w->anim_player[16] && (o->reversal_flags & reversal_flags::LockupReversal)) {
            o->state_flags = flags | 0x20;
            wrestler_set_anim(w, (s16)(w->anim_id + 2), 0);
            w->state_step++;
        }
        move_event(ctx, 0);
        return;
    }
    case 6:
        pair_follow(w, o, nullptr, 2.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        move_event(ctx, 2649);
        return;
    case 7:
        pair_follow(w, o, nullptr, 1.0f, 0, 0xFFFFE);
        move_event(ctx, 70);
        return;
    default:
        return;
    }
}

// N64 0x801286FC: the Irish whip, the one whipped (state 0x0C's worker; the whipper is in 0x0B). Takes the
// context block (0x801588F0): +0x08 / +0x0C are g_cur_wrestler / g_cur_opponent.
// - Step 0: into a corner, the barrier or the cage wall (state_flags 0x1C) the whipper's animation + 1 and step 4;
//   a resisted whip (the whipper's grapple_flags 0x2000000) 5828 (5832 from the corner) and step 6; else 5820
//   (5830 from the corner), step 1.
// - Step 1: kept in bounds unless the whipper's 0x100; when it ends, the reversed whip (reversal_flags 0x04: 5823,
//   the pair 0x0B / 0x0C, both at step 3, grapple_flags the old whipper's 0x100, run_flags and dir to the new runner)
//   or 5822 (5826 for the whipper's 0x1000000), step 2.
// - Step 2: kept in bounds; tripped (5826) the events 591; else when it ends the run: +0x1A 0, step_vec at
//   walk speed along the facing, state 0x03 at step 2.
// - Step 3: the reversed whip's wait: kept in bounds unless its own 0x100; then 5822 (5826 for its own
//   0x1000000), back to step 2.
// - Step 4: the follow while state_flags 0x18 (mask 768 / 3072 by dir); with 0x20 anim + 2 and step 5; the
//   events 0xA52 (0xA58 with 0x10).
// - Step 5: the follow, the events. Step 6: the follow (1.0), the events.
// No Mercy: state_0C_whip_runner (0x8011AC94). Steps 0 / 1
// pick this game's own animations by the whipper's 0x100 and 0x1000000; the trip's event is 591 with no
// 4.0 follow; the run keeps the walk_speed mode 2 and sets +0x1A before; the impact step 4 leaves
// the reversal to the whipper (0x20, no role swap) and plays no
// sound; events 0xA52 / 0xA58; steps 5 and 6 are plain follows.
void state_0C_irish_whip_runner_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    switch (w->state_step) {
    case 0:
        if (w->state_flags & 0x1C) {  // into a corner, the barrier or the cage wall
            s16 anim = (s16)(o->anim_id + 1);
            w->state_step = 4;
            wrestler_set_anim(w, anim, 2);
            return;
        }
        if (o->grapple_flags & grapple_flags::WhipResisted) {  // resisted
            wrestler_set_anim(w, (o->grapple_flags & grapple_flags::CornerSlumped) ? 5832 : 5828, 2);
            w->state_step = 6;
            return;
        }
        {
            s32 anim = (o->grapple_flags & grapple_flags::CornerSlumped) ? 5830 : 5820;
            w->state_step++;
            wrestler_set_anim(w, anim, 2);
        }
        return;
    case 1:
        if (!(o->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        if (w->anim_frames_left > 0)
            return;
        if (w->reversal_flags & reversal_flags::LockupReversal) {  // the reversed whip
            wrestler_set_anim(w, 5823, 0);
            wrestler_pair_set_state_move(w, state::IrishWhipAttacker, o, state::IrishWhipRunner);
            w->state_step = 3;
            o->state_step = 3;
            w->grapple_flags = o->grapple_flags & grapple_flags::CornerSlumped;
            o->run_flags = w->run_flags;
            o->dir = w->dir;
            return;
        }
        wrestler_set_anim(w, (o->grapple_flags & grapple_flags::WhipTrip) ? 5826 : 5822, 0);
        w->state_step++;
        return;
    case 2:
        if (!(o->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        if (w->anim_id == 5826) {  // tripped
            move_event(ctx, 591);
            return;
        }
        if (w->anim_frames_left > 0)
            return;
        w->rebound_count = 0;  // ? No Mercy's rebound_count
        vec_from_angle(w->facing, walk_speed(w, nullptr, 2), &w->step_vec);
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        return;
    case 3:
        if (!(w->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (w->grapple_flags & grapple_flags::WhipTrip) ? 5826 : 5822, 0);
        w->state_step--;
        return;
    case 4:
        if (w->state_flags & 0x18)
            pair_follow(w, o, nullptr, 2.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        if (w->state_flags & 0x20) {
            wrestler_set_anim(w, (s16)(w->anim_id + 2), 0);
            w->state_step++;
        }
        move_event(ctx, ((w->state_flags & 0x10) ? 88 : 82) | 0xA00);
        return;
    case 5:
        pair_follow(w, o, nullptr, 2.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        move_event(ctx, 0);
        return;
    case 6:
        pair_follow(w, o, nullptr, 1.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80128AFC: the whip's throw check for one side (side2: rope side x 2, + 1 for that side's corner): when the
// attacker (ctx +0x08) stands where the throw fits with its back that way, marks the opponent's state_flags with the
// kind of throw, aims the attacker's 15-frame step (step_vec, turn_step, count_timer) at the spot and returns 1;
// else 0. Called by the whip attacker worker 0x80127CA0 with the context block (0x801588F0).
// - Nothing unless grapple_flags & 0x20000004.
// - In the ring (place_action_flags 0x08), a corner (side2 odd, grapple_flags 0x04 needed): facing within 768 of the
//   corner's inward angle (table 0x8014E620) and point_120 past 150 on both axes toward the corner: spot (+-190,
//   +-190), opponent state_flags 0x04, stats_slot_count(83), animation 5837, stats_count_landed.
// - In the ring, a rope side (side2 even; not under g_match_rules 0x400): facing within 1536 of the side's
//   inward angle (s32 table 0x8014E600) and point_120 past 130 toward it: spot 190 out on that axis. Then with
//   grapple_flags 0x20000000: opponent 0x10, spot 180 out, animation 6501; else none under g_match_type 0x20000;
//   else opponent 0x01.
// - On the floor (place_action_flags 0x20, side2 even): facing within 1536 of the side's inward angle and point_120
//   280-380 out on the side opposite side2 (the ring behind it), within 230 along it: spot 320 out there, opponent 0x02
//   (into the ring). Otherwise far out, at the barrier (z past 528:
//   sides 1 / 3 with x past +-40, spot x +-100; else past 428, spot 488 out; side 0 needs |x| past 140, side 3
//   tests x < -380): opponent 0x08, stats_slot_count(81), animation 5837, stats_count_landed.
// - On a throw: vec_xz_step(pos -> spot, 15, step_vec), dir of both = side, turn_step = the angle to the
//   side's facing / 15, count_timer 15, and the animation when the opponent's state_flags has any of 0x1C.
// No Mercy: whip_target (0x8011B320).
s32 whip_target(u32 ctx, s16 side2) {
    (void)ctx;  // read through g_cur_wrestler (+0x08) / g_cur_opponent (+0x0C)
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    // ? The spot is a 16-byte stack record (x, y, z, facing). The corner path writes only x and z (y and the
    // fourth word stay uninitialised); vec_xz_step reads only x and z, so zero here is not observable.
    Vec3 target = {0.0f, 0.0f, 0.0f};
    s32 target_facing = 0;  // s4: always set when a throw is found
    // ? s6: the animation is set only on the 0x04 / 0x08 / 0x10 paths. On the 0x01 / 0x02 paths the original passes
    // the caller's s6 to wrestler_set_anim if the opponent's state_flags already had 0x04 / 0x08 / 0x10 set.
    s16 anim = 0;
    s16 frames = 0;  // s3: 15 on every throw path
    s32 found = 0;   // s2
    s32 side = side2 / 2;  // (s16)side2 + sign bit, >> 1 (arithmetic)
    u32 flags = w->grapple_flags;
    if (!(flags & (grapple_flags::Strong | grapple_flags::CageWhip)))
        return 0;
    if (w->place_action_flags & place_action_flags::InRing) {
        if (side2 & 1) {
            // A corner.
            if (!(flags & grapple_flags::Strong))
                return 0;
            // s32[4] corner facings at 0x8014E620 (0x8014E600 + 8 words)
            if (abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)side), w->facing)) >= 768)
                return 0;
            if (side == 1) {
                if (!(150.0 < (f64)w->point_120.x))
                    return 0;
                if (!((f64)w->point_120.z < -150.0))
                    return 0;
                found = 1;
                target.x = 190.0f;
                target.z = -190.0f;
            } else if (side == 0) {
                if (!(150.0 < (f64)w->point_120.x))
                    return 0;
                if (!(150.0 < (f64)w->point_120.z))
                    return 0;
                found = 1;
                target.x = 190.0f;
                target.z = 190.0f;
            } else if (side == 2) {
                if (!((f64)w->point_120.x < -150.0))
                    return 0;
                if (!((f64)w->point_120.z < -150.0))
                    return 0;
                found = 1;
                target.x = -190.0f;
                target.z = -190.0f;
            } else if (side == 3) {
                if (!((f64)w->point_120.x < -150.0))
                    return 0;
                if (!(150.0 < (f64)w->point_120.z))
                    return 0;
                found = 1;
                target.x = -190.0f;
                target.z = 190.0f;
            }
            if (!found)
                return 0;
            o->state_flags |= 0x4;
            target_facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)(side2 / 2));
            stats_slot_count(w, 83);
            frames = 15;
            anim = 5837;
            stats_count_landed(w);
        } else {
            // A rope side.
            if (g_match_rules & match_rules::OverTheTop)
                return 0;
            // s32[4] rope-side facings at 0x8014E600
            if (abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side), w->facing)) >= 1536)
                return 0;
            target = w->pos;  // the record's fourth word is the facing (+0x98), not used
            if (side == 1) {
                if (130.0 < (f64)w->point_120.x) {
                    found = 1;
                    target.x = 190.0f;
                }
            } else if (side == 0) {
                if (130.0 < (f64)w->point_120.z) {
                    found = 1;
                    target.z = 190.0f;
                }
            } else if (side == 2) {
                if ((f64)w->point_120.z < -130.0) {
                    found = 1;
                    target.z = -190.0f;
                }
            } else if (side == 3) {
                if ((f64)w->point_120.x < -130.0) {
                    found = 1;
                    target.x = -190.0f;
                }
            }
            if (!found)
                return 0;
            if (w->grapple_flags & grapple_flags::CageWhip) {
                o->state_flags |= 0x10;
                s32 throw_side = side2 / 2;
                if (throw_side == 1)
                    target.x = 180.0f;
                else if (throw_side == 0)
                    target.z = 180.0f;
                else if (throw_side == 2)
                    target.z = -180.0f;
                else if (throw_side == 3)
                    target.x = -180.0f;
                frames = 15;
                target_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(side2 / 2));
                anim = 6501;
            } else if (g_match_type & match_type::Cage) {
                return 0;
            } else {
                frames = 15;
                o->state_flags |= 0x1;
                target_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(side2 / 2));
            }
        }
    } else if (w->place_action_flags & place_action_flags::OnFloor) {
        // On the floor.
        if (side2 & 1)
            return 0;
        if (abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side), w->facing)) >= 1536)
            return 0;
        target = w->pos;
        if (side == 1) {
            f64 x = (f64)w->point_120.x;
            if (-380.0 < x && x < -280.0) {
                f64 z = (f64)w->point_120.z;
                if (-230.0 < z && z < 230.0) {
                    found = 1;
                    target.x = -320.0f;
                }
            }
        } else if (side == 0) {
            f64 z = (f64)w->point_120.z;
            if (-380.0 < z && z < -280.0) {
                f64 x = (f64)w->point_120.x;
                if (-230.0 < x && x < 230.0) {
                    found = 1;
                    target.z = -320.0f;
                }
            }
        } else if (side == 2) {
            f64 z = (f64)w->point_120.z;
            if (z < 380.0 && 280.0 < z) {
                f64 x = (f64)w->point_120.x;
                if (-230.0 < x && x < 230.0) {
                    found = 1;
                    target.z = 320.0f;
                }
            }
        } else if (side == 3) {
            f64 x = (f64)w->point_120.x;
            if (x < 380.0 && 280.0 < x) {
                f64 z = (f64)w->point_120.z;
                if (-230.0 < z && z < 230.0) {
                    found = 1;
                    target.x = 320.0f;
                }
            }
        }
        frames = 15;
        if (found) {
            o->state_flags |= 0x2;
            target_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(side2 / 2));
        } else {
            // Further out on the floor, at the barrier.
            f64 z = (f64)w->point_120.z;
            s32 throw_side = side2 / 2;
            if (528.0 < z) {
                if (throw_side == 1) {
                    if (40.0 < (f64)w->point_120.x) {
                        found = 1;
                        target.x = 100.0f;
                    }
                } else if (throw_side == 3) {
                    if ((f64)w->point_120.x < -40.0) {
                        found = 1;
                        target.x = -100.0f;
                    }
                }
            } else if (throw_side == 1) {
                if (428.0 < (f64)w->point_120.x) {
                    found = 1;
                    target.x = 488.0f;
                }
            } else if (throw_side == 0) {
                if (428.0 < z) {
                    f64 x = (f64)w->point_120.x;
                    if (x < -140.0 || 140.0 < x) {
                        found = 1;
                        target.z = 488.0f;
                    }
                }
            } else if (throw_side == 2) {
                if (z < -428.0) {
                    found = 1;
                    target.z = -488.0f;
                }
            } else if (throw_side == 3) {
                if ((f64)w->point_120.x < -380.0) {  // -380 here, not -428 (0x80151B20)
                    found = 1;
                    target.x = -488.0f;
                }
            }
            if (!found)
                return 0;
            o->state_flags |= 0x8;
            target_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(side2 / 2));
            stats_slot_count(w, 81);
            anim = 5837;
            frames = 15;
            stats_count_landed(w);
        }
    } else {
        return 0;
    }
    // The throw: a straight 15-frame step to the spot, turning to the side's facing on the way.
    vec_xz_step(&w->pos, &target, frames, &w->step_vec);
    // (s16)side2 + sign bit, then a logical >> 1 of the 32-bit value; the low half is stored
    u16 dir = (u16)((u32)((s32)side2 + (side2 < 0 ? 1 : 0)) >> 1);
    o->dir = (s16)dir;
    w->dir = (s16)dir;
    w->turn_step = WM_DIV(angle_diff(target_facing, w->facing), (s32)frames);
    w->count_timer = (u16)frames;
    if (o->state_flags & 0x1C)
        wrestler_set_anim(w, anim, 2);
    return 1;
}

// N64 0x80129A30: the body of states 0x11 / 0x13's handlers (0x800EF564 / 0x800EF5A4), which pass the context
// block: C-down in a lock-up across the ropes, the grab and the walk along them.
// No Mercy: state_11_apron_lockup_c_down (0x8011BAC4).
// Differences from it:
// - the d-pad word is at 0x80158A20 (No Mercy 0x80159250);
// - walk_speed(w, 0, 5);
// - animations 5844 / 5860;
// - step 3 calls move_event(ctx, 0) and on a nonzero result stats_slot_count(83) and stats_count_landed (No Mercy:
//   move_event 128).
// The steps:
// - Step 0: dir = the opponent's ring_zone in state 0x11, else its own; the slot's d-pad word = g_cur_held2;
//   rope_push_steer sets state_flags 0x01 (the other way); animation 5844 (0x11) or 5860, + 8 the other way;
//   pair_scripted_place with the d-pad word.
// - Step 1: pair_slide_step; once the animation ends, a quarter turn (1024 with 0x01, else -1024), animation + 2,
//   step_vec = walk_speed along the d-pad's side angle.
// - Step 2: both step; rope_push_end 1 -> 0x02, other nonzero -> 0x04; rope_push_blocked -> 0x04. 0x02: with the
//   opponent's reversal_flags 0x04 it becomes 0x04, else animation + 2 and step 3; 0x04: animation + 4 and step 4.
// - Step 3: move_event 0 (see above). Step 4: move_event 512.
void state_11_ropes_lockup_push_from_ring_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    u32 dpad_at = 0x80158A20 + 2u * (u32)(s32)g_cur_slot;  // u16[4] per slot: the d-pad word (ctx +0x00 slot)
    switch (w->state_step) {
    case 0: {
        if (w->state == state::RopesLockupPushFromRingAttacker)
            w->dir = (s16)(u16)o->ring_zone;
        else
            w->dir = (s16)(u16)w->ring_zone;
        mem_w16(dpad_at, g_cur_held2);  // ctx +0x20
        if ((u8)rope_push_steer(w, o, dpad_at))
            w->state_flags |= 0x1;
        s32 anim = w->state == state::RopesLockupPushFromRingAttacker ? 5844 : 5860;
        if (w->state_flags & 0x1)
            anim += 8;
        wrestler_set_anim(w, (s16)anim, 2);
        pair_scripted_place(w, nullptr, mem_u16(dpad_at));
        w->state_step++;
        return;
    }
    case 1:
        pair_slide_step(w, o);
        if (w->anim_frames_left > 0)
            return;
        w->facing = angle_add(w->facing, (w->state_flags & 0x1) ? 1024 : -1024);  // angle_add
        wrestler_set_anim(w, (s16)(w->anim_id + 2), 1);
        {
            s32 side = (s16)dpad_to_side(mem_u16(dpad_at));
            u32 angle_at = A_SIDE_ANGLES + 4u * (u32)side;
            f32 speed = walk_speed(w, nullptr, 5);
            vec_from_angle(mem_s32(angle_at), speed, &w->step_vec);
        }
        w->state_step++;
        return;
    case 2: {
        wrestler_translate_xz(w, &w->step_vec);  // wrestler_translate
        wrestler_translate_xz(o, &w->step_vec);
        s16 push_end = (s16)rope_push_end(w, o, mem_u16(dpad_at));
        if (push_end != 0) {
            if (push_end == 1)
                w->state_flags |= 0x2;
            else
                w->state_flags |= 0x4;
        }
        if ((u8)rope_push_blocked(w, o))
            w->state_flags |= 0x4;
        if (w->state_flags & 0x2) {
            if (!(o->reversal_flags & reversal_flags::LockupReversal)) {
                wrestler_set_anim(w, (s16)(w->anim_id + 2), 3);
                w->state_step++;
                return;
            }
            w->state_flags &= 0xFFFD;
            w->state_flags |= 0x4;
        }
        if (w->state_flags & 0x4) {
            wrestler_set_anim(w, (s16)(w->anim_id + 4), 3);
            w->state_step += 2;
        }
        return;
    }
    case 3:
        if ((u8)move_event(ctx, 0)) {
            stats_slot_count(w, 83);
            stats_count_landed(w);
        }
        return;
    case 4:
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x80129D9C: the body of states 0x12 / 0x14's handlers (0x800EF584 / 0x800EF5C4), which pass the context
// block: the defender walked along the ropes in the lock-up, playing the attacker's animation + 1 each step.
// No Mercy: state_12_apron_lockup_pushed (0x8011BDD8).
// Differences from it: state 0x12 (No Mercy's RopesLockupPushFromRingDefender test) sets place_action_flags 0x100 and
// pose_flags 0x2000 with move_event 2643, else 2644 (No Mercy 2647 / 2648).
// - Step 0: opponent's animation + 1, mode 3.
// - Step 1: once it ends, a quarter turn (-1024 with the opponent's state_flags 0x01, else 1024), animation + 1,
//   mode 1.
// - Step 2: the opponent's 0x02: animation + 1, step 3; 0x04: animation + 1, step 4; else rope_push_blocked marks
//   the opponent's 0x04.
// - Step 3: the end event (above). Step 4: move_event 0.
void state_12_ropes_lockup_push_from_ring_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 3);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        w->facing = angle_add(w->facing, (o->state_flags & 0x1) ? -1024 : 1024);  // angle_add
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 1);
        w->state_step++;
        return;
    case 2:
        if (o->state_flags & 0x2) {
            wrestler_set_anim(w, (s16)(o->anim_id + 1), 3);
            w->state_step++;
        } else if (o->state_flags & 0x4) {
            wrestler_set_anim(w, (s16)(o->anim_id + 1), 3);
            w->state_step += 2;
        } else if ((u8)rope_push_blocked(w, o)) {  // a1 is still the opponent from the step's first load
            o->state_flags |= 0x4;
        }
        return;
    case 3:
        if (w->state == state::RopesLockupPushFromRingDefender) {
            w->place_action_flags |= place_action_flags::BetweenPlaces;
            w->pose_flags |= pose_flags::InMove;
        }
        move_event(ctx, w->state == state::RopesLockupPushFromRingDefender ? 2643 : 2644);
        return;
    case 4:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80132340: the worker of states 0x2D-0x2F (state_2D_floor_strike_at_apron_opponent passes the context
// block 0x801588F0; the three states share the handler): a strike by the state.
// - Step 0: the slot's frame bit off; state 45: animation 6590 and generic move 82; 46: 6591 / 83; 47:
//   6592 / 84 (animation mode 3); step 1.
// - Step 1: the hit test (kind 27): a hit moves on and lands the strike with flags 0x400000 (45), 0x800000
//   (46), 0x1000000 (47).
// - Steps 1-2: the slide (2.0), bounds 2.0 / joints 2, move_event 0.
void state_2D_floor_strike_at_apron_opponent_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s16 cur_state = w->state;
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        s32 anim = 0;  // 0 only so the unreachable path below is defined (the original leaves a1 / s1)
        s32 generic_move = 0;
        if (cur_state == state::FloorStrongStrikeAtApronOpponent) {
            anim = 6591;
            generic_move = 83;
        } else if (cur_state == state::FloorStrikeAtApronOpponent) {
            anim = 6590;
            generic_move = 82;
        } else if (cur_state == state::RunningFloorStrikeAtApronOpponent) {
            anim = 6592;
            generic_move = 84;
        } else {
            // ? the original leaves a1 / s1 as they were (the handler table only sends 45-47 here)
            WM_UNDECOMPILED("state_2D_floor_strike_at_apron_opponent_body: state not 45-47, animation and move unset");
        }
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 3);
        wrestler_set_generic_move(g_cur_wrestler, (s16)generic_move);  // generic move (No Mercy wrestler_set_generic_move)
        g_cur_wrestler->state_step++;
        return;
    }
    case 1: {
        s8 hit_slot = (s8)strike_hit_test(w, 27);  // hit test, kind 27
        if (hit_slot != -1) {
            g_cur_wrestler->state_step++;
            s16 cur_state = g_cur_wrestler->state;
            u32 flags = 0;  // 0 only so the unreachable path below is defined (the original leaves s2)
            if (cur_state == state::FloorStrongStrikeAtApronOpponent) {
                flags = strike_flags::FloorStrongAtApron;
            } else if (cur_state == state::FloorStrikeAtApronOpponent) {
                flags = strike_flags::FloorAtApron;
            } else if (cur_state == state::RunningFloorStrikeAtApronOpponent) {
                flags = strike_flags::RunningFloorAtApron;
            } else {
                // ? the original passes s2 as it was (the handler table only sends 45-47 here)
                WM_UNDECOMPILED("state_2D_floor_strike_at_apron_opponent_body: state not 45-47, strike flags unset");
            }
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_2D_floor_strike_at_apron_opponent_body: hit slot out of range");  // the original does not check
            strike_land(g_cur_wrestler, &g_wrestlers[hit_slot], flags);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_slide(g_cur_wrestler, 2.0f);
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80133E1C: whether a grapple attempt from the floor reaches an opponent in the ring (1, else 0).
// - Needs w on the floor (place_action_flags 0x20) and the opponent in the ring (0x08).
// - Needs the angle to the opponent (ctx +0x38) under 512 from w's facing.
// - Needs w's point_120 inside (-340, 340) in x and z.
// - grapple_attempt_start_anim then plays 5768.
// No Mercy: grapple_attempt_from_floor (0x80125F5C). Medium confidence.
s8 grapple_attempt_from_floor(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (!(w->place_action_flags & place_action_flags::OnFloor))
        return 0;
    if (!(g_cur_opponent->place_action_flags & place_action_flags::InRing))  // ctx +0x0C
        return 0;
    if (!(abs_i(angle_diff(mem_s32(ctx + 0x38), w->facing)) < 512))  // ctx +0x38: the angle to the opponent
        return 0;
    w = g_cur_wrestler;
    f64 x = (f64)w->point_120.x;
    if (!(-340.0 < x))  // 0x801531F8
        return 0;
    if (!(x < 340.0))  // 0x80153200
        return 0;
    f64 z = (f64)w->point_120.z;
    if (!(-340.0 < z))
        return 0;
    if (z < 340.0)
        return 1;
    return 0;
}

// N64 0x80133EFC: for a wrestler with the attrs word +0x30 bit 0x04: plays 5756 (mode 3) and returns 1 when
// the opponent is within 190 (ctx +0x30) and the angle to it (ctx +0x38) is under 512 from w's facing, and
// either:
// - w is on the floor (0x20) and the opponent on the apron (0x10) in the same ring_zone, or
// - the opponent has frame_flags 0x08 and both are in the ring (place_action_flags 0x08).
// Else 0.
s8 grapple_attempt_plain_reach(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot))
        return 0;
    s32 facing_diff = abs_i(angle_diff(mem_s32(ctx + 0x38), w->facing));  // ctx +0x38: the angle to the opponent
    w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    if ((w->place_action_flags & place_action_flags::OnFloor) && (o->place_action_flags & place_action_flags::OnApron) && w->ring_zone == o->ring_zone &&
        (f64)mem_f32(ctx + 0x30) < 190.0 && facing_diff < 512) {  // ctx +0x30: the distance; 0x80153208
        wrestler_set_anim(w, 5756, 3);
        return 1;
    }
    o = g_cur_opponent;
    if (!(o->frame_flags & frame_flags::HeldUpsideDown))
        return 0;
    w = g_cur_wrestler;
    if (!(w->place_action_flags & o->place_action_flags & place_action_flags::InRing))
        return 0;
    if (!((f64)mem_f32(ctx + 0x30) < 190.0))  // 0x80153210
        return 0;
    if (!(facing_diff < 512))
        return 0;
    wrestler_set_anim(w, 5756, 3);
    return 1;
}

// N64 0x80136DF0: the worker of state 0x56 (state_56_lockup_struggle_attacker passes the context block
// 0x801588F0): a lock-up contest by mashing, the attacker's side (state_57_lockup_struggle_defender's worker
// is the defender's).
// - Every frame first state_bounds(w, opponent).
// - Step 0: the pose (grapple_anim_attacker), stats_slot_count kind 61; on to step 1.
// - Step 1: the slide in (lockup_slide_in's body, inline): done, facing lockup_facing, count_timer the time
//   limit, step 2.
// - Step 2: at the animation's end 5803 (mode 1), mash_count reset, count_timer 30, step 3.
// - Step 3: mash (g_cur_pressed); count_timer - 1, below 0 state_flags 0x01; at the animation's end: with
//   0x01 set, state_flags 0x02, and the one with less spirit (the opponent on a tie) unless its attrs +0x30
//   has 0x02 gives w state_flags 0x04 (and itself 0x08 when it is w); then 0x04: 5806 with 0x08 / 5805,
//   step 4; else step 5. Without 0x01 the animation restarts (wrestler_restart_anim, mode 1).
// - Step 4: mash; at the animation's end step 5.
// - Step 5: the totals (mash_count op 3) decide: w's below the opponent's: the opponent starts move 153
//   and w plays the opponent's style 1 animation; else w starts move 153, plays its style, the opponent
//   w's style 1, and the pair goes to states 106 / 107.
void state_56_lockup_struggle_attacker_body(u32 ctx) {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // ctx +0x08, +0x0C
    Wrestler *w = g_cur_wrestler;
    switch ((u16)w->state_step) {  // jump table 0x80153298, 6 entries
    case 0:
        grapple_anim_attacker(w, g_cur_opponent);
        stats_slot_count(g_cur_wrestler, 61);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        // lockup_slide_in (0x80135F58), inline
        w = g_cur_wrestler;
        if (!((s16)w->count_timer < w->slide_frames)) {  // lh
            w->facing = w->lockup_facing;
            g_cur_wrestler->count_timer = (u16)lockup_time_limit(g_cur_wrestler, g_cur_opponent);
            g_cur_wrestler->state_step++;
            return;
        }
        wrestler_translate_xz(w, &w->step_vec);  // translate
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);  // angle_add
        if (g_cur_wrestler->grapple_flags & grapple_flags::Lockup)  // lock-up
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 16.0f, 0xFFFFE);
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 5803, 1);
        mash_count(g_cur_wrestler, 0, 0);
        g_cur_wrestler->count_timer = 30;
        g_cur_wrestler->state_step++;
        return;
    case 3: {
        mash_count(w, g_cur_pressed, 2);  // ctx +0x1E
        w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer < 0)
            g_cur_wrestler->state_flags |= 0x1;
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        if (!(w->state_flags & 0x1)) {
            wrestler_restart_anim(w, w->anim_id, 1);  // the animation again
            return;
        }
        w->state_flags |= 0x2;
        w = g_cur_wrestler;
        Wrestler *weaker = g_cur_opponent;
        if (w->spirit < weaker->spirit)
            weaker = w;  // the one with less spirit (the opponent on a tie)
        if (!(mem_u32(weaker->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleHybrid)) {
            w->state_flags |= 0x4;
            if (weaker == g_cur_wrestler)
                weaker->state_flags |= 0x8;
        }
        w = g_cur_wrestler;
        u16 flags = w->state_flags;
        if (flags & 0x4) {
            wrestler_set_anim(w, (flags & 0x8) ? 5806 : 5805, 1);
            g_cur_wrestler->state_step++;
        } else {
            w->state_step = 5;
        }
        return;
    }
    case 4:
        mash_count(w, g_cur_pressed, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        w->state_step++;
        return;
    case 5: {
        s32 own_total = mash_count(w, 0, 3);
        s32 opponent_total = mash_count(g_cur_opponent, 0, 3);
        if (!((s16)own_total < (s16)opponent_total)) {
            stats_count_landed(g_cur_wrestler);
            wrestler_start_move(g_cur_wrestler, g_cur_slot, 153);  // ctx +0x00
            wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 1);
            wrestler_set_anim(g_cur_opponent, (s16)move_anim_id(g_cur_wrestler, 1), 1);
            wrestler_pair_set_state_move(g_cur_wrestler, state::CarryMoveAttacker, g_cur_opponent, state::CarryMoveDefender);  // the pair's states
        } else {
            stats_count_landed(g_cur_opponent);
            wrestler_start_move(g_cur_opponent, g_cur_opp_slot, 153);  // ctx +0x01
            // ? w (not the opponent) plays the opponent's style 1 animation
            wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_opponent, 1), 1);
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80137190: the worker of state 0x57 (state_57_lockup_struggle_defender passes the context block
// 0x801588F0): the lock-up mashing contest, the defender's side (state_56_lockup_struggle_attacker's worker is
// the attacker's).
// - Every frame first state_bounds(w, opponent).
// - Step 0: the pose (grapple_defender_anim), stats_slot_count kind 61, count_timer 0; on to step 1.
// - Step 1: count_timer + 1, then the defender's slide (lockup_slide_in_defender's body, inline): past the
//   slide frames facing lockup_facing and step 2.
// - Step 2: at the animation's end 5804 (mode 1), mash_count reset, step 3.
// - Step 3: mash (g_cur_pressed); the attacker's state_flags 0x02 settles it: with 0x04 5805 (0x08) / 5806
//   and step 4, else step 5; without 0x02 the animation restarts at its end (wrestler_restart_anim, mode 1).
// - Step 4: mash; at the animation's end step 5.
// - Step 5: the style animation (mode 1) and the pair's states 106 / 107.
void state_57_lockup_struggle_defender_body(u32 ctx) {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // ctx +0x08, +0x0C
    Wrestler *w = g_cur_wrestler;
    switch ((u16)w->state_step) {  // jump table 0x801532B0, 6 entries
    case 0:
        grapple_defender_anim(w, g_cur_opponent);
        stats_slot_count(g_cur_wrestler, 61);
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        // lockup_slide_in_defender (0x80136454), inline
        w = g_cur_wrestler;
        if (w->slide_frames < (s16)w->count_timer) {  // lh
            w->facing = w->lockup_facing;
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_opponent->grapple_flags & grapple_flags::AttackerOnApron)  // the attacker on the apron
            wrestler_translate_xz(w, &w->step_vec);  // translate
        w->facing = angle_add(w->facing, w->turn_step);  // angle_add
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 5804, 1);
        mash_count(g_cur_wrestler, 0, 0);
        g_cur_wrestler->state_step++;
        return;
    case 3: {
        mash_count(w, g_cur_pressed, 2);  // ctx +0x1E
        u16 flags = g_cur_opponent->state_flags;
        if (flags & 0x2) {
            if (flags & 0x4) {
                wrestler_set_anim(g_cur_wrestler, (flags & 0x8) ? 5805 : 5806, 1);
                g_cur_wrestler->state_step++;
            } else {
                g_cur_wrestler->state_step = 5;
            }
            return;
        }
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        wrestler_restart_anim(w, w->anim_id, 1);  // the animation again
        return;
    }
    case 4:
        mash_count(w, g_cur_pressed, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        w->state_step++;
        return;
    case 5:
        wrestler_set_anim(w, (s16)move_anim_id(w, 0), 1);
        wrestler_pair_set_state_move(g_cur_wrestler, state::CarryMoveAttacker, g_cur_opponent, state::CarryMoveDefender);  // the pair's states
        return;
    default:
        return;
    }
}

// N64 0x8013F620: the body of state 0x91 (grapple from the floor, attacker), passed the context block
// 0x801588F0: the animation and slide, then kept in bounds with the opponent and the move's events.
// (No Mercy's state_86_floor_grapple_attacker, per state_91_grapple_from_floor_attacker's notes.)
// - Step 0: floor_grapple_anim, stats_slot_count 84, stats_count_landed, then on to step 1 at once.
// - Step 1: floor_grapple_slide; when it is done, step 2.
// - Step 2: state_bounds(self, opponent, none, 0), move_event 0.
// No Mercy: state_86_floor_grapple_attacker (0x801332F0).
void state_91_grapple_from_floor_attacker_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0:
        floor_grapple_anim(ctx);
        stats_slot_count(g_cur_wrestler, 84);
        stats_count_landed(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if (floor_grapple_slide(ctx))
            g_cur_wrestler->state_step++;
        break;
    case 2:
        state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // ctx +0x0C
        move_event(ctx, 0);
        break;
    default:
        break;
    }
}

// N64 0x8013F828: the body of state 0xA0 (grapple from the floor at one on the apron, attacker), passed the
// context block 0x801588F0: the animation and slide, then the move's events.
// (No Mercy's state_9C_floor_to_apron_grapple, per state_A0_grapple_from_floor_to_apron_attacker's notes.)
// - Step 0: floor_grapple_anim, stats_slot_count 84, stats_count_landed, then on to step 1 at once.
// - Step 1: floor_grapple_slide; when it is done, step 2.
// - Step 2: move_event 8192.
// No Mercy: state_9C_floor_to_apron_grapple (0x80133584).
void state_A0_grapple_from_floor_to_apron_attacker_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0:
        floor_grapple_anim(ctx);
        stats_slot_count(g_cur_wrestler, 84);
        stats_count_landed(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if (floor_grapple_slide(ctx))
            g_cur_wrestler->state_step++;
        break;
    case 2:
        move_event(ctx, 8192);
        break;
    default:
        break;
    }
}

// N64 0x8014C320: a move that throws an object (the animation player's byte +0x434 set) stamps the object's
// texture on the other wrestler (texture_stamp_by_class with o's slot and w's held object) at 7 frames past the spawn
// frame (+0x435).
// No Mercy: move_texture_stamp (0x80142AE4).
void move_texture_stamp(Wrestler *w, Wrestler *o) {
    if (w->anim_player[12] == 0)  // the animation player's object kind (No Mercy's anim_player[12])
        return;
    if (w->anim_frame != w->anim_player[13] + 7)  // its spawn frame (anim_player[13])
        return;
    texture_stamp_by_class(o->slot, mem_s8(A_HELD_OBJECT + (u32)(s32)w->slot));  // the slot's held object
}

// N64 0x800F56B4: sets w's per-frame step (step_vec, +0x3EC) to reach `target` from point_120 in `frames`
// frames (vec_xz_step).
// No Mercy: slide_vector (0x800EBB28). Medium confidence.
void slide_vector_from_point(Wrestler *w, const Vec3 *target, s16 frames) {
    vec_xz_step(&w->point_120, target, (s16)frames, &w->step_vec);
}

}  // namespace wm2000
