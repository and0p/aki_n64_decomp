// wm_strike_exchange.cpp: the standing strike exchange out of a grapple (states 0x5A / 0x5B), the tackle and its exchange
// (0x5C to 0x5F) and the strikes on a downed opponent from the mount (0x60 to 0x63): the thin handlers, their bodies and
// helpers. WrestleMania 2000 has these; No Mercy does not.
// See README.md. Checked against the machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x800F230C: state 0x5A: the handler only passes the context block (0x801588F0) to its worker
// (0x80107950, still state_5A_strike_exchange_attacker_body in the symbols: by its pseudocode a long paired
// state that sets flags8a 0x2000 and calls state_bounds first).
void state_5A_strike_exchange_attacker() {
    state_5A_strike_exchange_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F232C: state 0x5B: the handler only passes the context block (0x801588F0) to its worker
// (0x80107F1C, still state_5B_strike_exchange_defender_body in the symbols: by its pseudocode a stepped
// move that sets flags44 0x2000, keeps in bounds against rec_a and plays anims from the tables at
// 0x80158938 / 0x80158948 by slot_a).
void state_5B_strike_exchange_defender() {
    state_5B_strike_exchange_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F234C: state 0x5C: the handler only passes the context block (0x801588F0) to its worker
// (0x80108404, still state_5C_mount_tackle_attacker_body in the symbols: by its pseudocode it moves the
// wrestler to his pelvis, sets anim 6384 / 6419 / 6607 by the +0x34 flag bits 0x4 / 0x80, then after 6
// frames hands off with wrestler_pair_set_state_move(w, 94, rec_a, 95); meanwhile keep_in_bounds_pair and
// move_event(ctx, 1024)).
void state_5C_mount_tackle_attacker() {
    state_5C_mount_tackle_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F236C: state 0x5D: the handler only passes the context block (0x801588F0) to its worker
// (0x80108508, still state_5D_mount_tackle_defender_body in the symbols: by its pseudocode it lines the
// wrestler up on a point off rec_a, moves him to his pelvis and plays rec_a's anim + 1).
void state_5D_mount_tackle_defender() {
    state_5D_mount_tackle_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F238C: state 0x5E: the handler only passes the context block (0x801588F0) to its worker
// (0x801086BC, still state_5E_tackle_strike_exchange_attacker_body in the symbols: by its pseudocode a
// paired move that sets flags44 0x2000, keeps in bounds against rec_a, and by +0x34 bit 0x80 either starts
// a paired anim (anim_style) with stats_slot_count 0 or sets a 6 / 10 count).
void state_5E_tackle_strike_exchange_attacker() {
    state_5E_tackle_strike_exchange_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F23AC: state 0x5F: the handler only passes the context block (0x801588F0) to its worker
// (0x80108B6C, still state_5F_tackle_strike_exchange_defender_body in the symbols: by its pseudocode a held
// move, anim 6608 / 6610 with struggle_reversal_press, stepped by rec_a's +0x420 bits 0x1 / 0x2 / 0x10).
void state_5F_tackle_strike_exchange_defender() {
    state_5F_tackle_strike_exchange_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F23CC: state 0x60: the handler only passes the context block (0x801588F0) to its worker
// (0x80108F08, still state_60_mount_from_side_attacker_body in the symbols: by its pseudocode a ground
// approach to a point beside rec_a, picking the side by angle, ground_approach_plan).
void state_60_mount_from_side_attacker() {
    state_60_mount_from_side_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F23EC: state 0x61: the handler only passes the context block (0x801588F0) to its worker
// (0x80109178, still state_61_mount_from_side_defender_body in the symbols: by its pseudocode it sets
// flags40 0x201, waits for rec_a's +0x420 bit 0x1, then plays rec_a's anim + 1 and keeps in bounds against
// rec_a).
void state_61_mount_from_side_defender() {
    state_61_mount_from_side_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F240C: state 0x62: the handler only passes the context block (0x801588F0) to its worker
// (0x80109254, still state_62_mount_attacker_body in the symbols: a long stepped move under state_bounds
// against rec_a).
void state_62_mount_attacker() {
    state_62_mount_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F242C: state 0x63: the handler only passes the context block (0x801588F0) to its worker
// (0x80109948, still state_63_mount_defender_body in the symbols: by its pseudocode a paired move driven by
// rec_a's +0x420 bits, that ORs state_bounds' result into +0x88).
void state_63_mount_defender() {
    state_63_mount_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x80107950: the body of state 0x5A (state_5A_strike_exchange_attacker passes the context block
// 0x801588F0): the attacker's side of a paired move that chains three moves (284, 285, 286).
// - It keeps each move's two styles per slot in the s16 table at 0x80158930 (6 rows of 4 slots: rows 0/1
//   move 284 styles 0/1, rows 2/3 move 285, rows 4/5 move 286) for the defender's side
//   (state_5B_strike_exchange_defender_body) to read.
// - Step 0: sets the three moves in turn and stores their styles; plays row 0 (mode 3); aux_timer 10 with
//   flags78 0x01, else 6.
// - Step 1: on the animation's last frame (frames left 1) goes on.
// - Step 2: plays row 2 (mode 3) and goes on into step 3.
// - Step 3: state_flags 0x01 (cleared) goes on; else grapple_strikes_attacker_next_blow goes on too, and the
//   move's events (0) send the opponent to its step 3.
// - Step 4: grapple_strikes_move_pick; with flags78 0x100000 the scripted place, row 4 (mode 2), step 6 and
//   the opponent to step 7; else the pelvis move, style 0 (wrestler_restart_anim mode 2), next step and the
//   opponent to step 4 with its state_flags 0x02 cleared. aux_timer counts down either way.
// - Step 5: up to the frame at +0x431 slides to 130 in front of the opponent and turns to face it; at that
//   frame the opponent's state_flags 0x04, then the opponent's style 1 (or stats_count_landed); from 4
//   frames before +0x42C grapple_strikes_attacker_next_blow sets state_flags 0x01; at the end either step 2
//   again (aux_timer left, the opponent in 0x5B, no flags78 0x800000) or anim_end_apply, unpaired,
//   wrestler_set_state_now (0x33).
// - Step 6: the slide; at the end the pair's ending (0x64 / 0x65 with the move's 0x1800 bits) or 0x68.
void state_5A_strike_exchange_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    s32 slot = g_cur_slot;         // ctx +0x00 (s8)
    w->flags8a |= flags8a::InMove;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        // 0x80158930: s16 [6][4] the three moves' styles per slot
        wrestler_start_move(w, slot, 284);
        mem_w16(0x80158930 + slot * 2, (u16)anim_style(w, 0));
        mem_w16(A_STRIKE_EXCHANGE_STYLES_0 + slot * 2, (u16)anim_style(w, 1));
        wrestler_start_move(w, slot, 285);
        mem_w16(0x80158940 + slot * 2, (u16)anim_style(w, 0));
        mem_w16(A_STRIKE_EXCHANGE_STYLES_1 + slot * 2, (u16)anim_style(w, 1));
        wrestler_start_move(w, slot, 286);
        mem_w16(0x80158950 + slot * 2, (u16)anim_style(w, 0));
        mem_w16(A_STRIKE_EXCHANGE_STYLES_2 + slot * 2, (u16)anim_style(w, 1));
        wrestler_set_anim(w, mem_s16(0x80158930 + slot * 2), 3);
        w->aux_timer = (w->flags78 & flags78::FinisherMode) ? 10 : 6;
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 1:
        if (w->anim_frames_left == 1)
            w->state_step = (s16)(w->state_step + 1);
        break;
    case 2:
        wrestler_set_anim(w, mem_s16(0x80158940 + slot * 2), 3);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 3:
        if (w->state_flags & 0x1) {
            w->state_flags &= 0xFFFE;
            w->state_step = (s16)(w->state_step + 1);
            break;
        }
        if (grapple_strikes_attacker_next_blow(ctx))
            w->state_step = (s16)(w->state_step + 1);
        if ((u8)move_event(ctx, 0))
            o->state_step = 3;
        break;
    case 4:
        grapple_strikes_move_pick(ctx);
        if (w->flags78 & flags78::ExchangeFinish) {
            pair_scripted_place(w, o, 0);
            wrestler_set_anim(w, mem_s16(0x80158950 + slot * 2), 2);
            w->state_step = 6;
            w->aux_timer = (s16)(w->aux_timer - 1);
            o->state_step = 7;
        } else {
            wrestler_move_pos_to_pelvis(w);
            wrestler_restart_anim(w, anim_style(w, 0), 2);
            w->aux_timer = (s16)(w->aux_timer - 1);
            w->state_step = (s16)(w->state_step + 1);
            o->state_step = 4;
            o->state_flags &= 0xFFFD;
        }
        break;
    case 5: {
        s32 contact_frame = w->anim_player[9];  // ? the move's contact frame
        if (contact_frame >= w->anim_frame) {
            Vec3 offset;  // ? y is not written by the original
            Vec3 target;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = 130.0f;
            s16 frames = (s16)(contact_frame - w->anim_frame + 1);
            point_at_offset(&o->point_120, &offset, o->facing, &target);
            vec_xz_step(&w->pos, &target, frames, &w->step_vec);
            wrestler_translate_xz(w, &w->step_vec);
            s32 behind = angle_add(o->facing, 2048);
            s32 diff = angle_diff(behind, w->facing);
            w->facing = angle_add(w->facing, WM_DIV(diff, frames));  // frames >= 1 here (the original traps on 0)
        }
        if (w->anim_frame == w->anim_player[9]) {
            o->state_flags |= 0x4;
            if (o->state_flags & 0x2) {
                if ((w->aux_timer == 0 || (o->state_flags & 0x8)) && !(w->flags78 & flags78::ExchangeLastBlow)) {
                    if (mem_s16(o->move + 4) != 0) {
                        wrestler_move_pos_to_pelvis(w);
                        wrestler_set_anim(w, anim_style(o, 1), 2);
                    } else {
                        wrestler_set_anim(w, anim_style(o, 1), 1);
                    }
                }
            } else {
                stats_count_landed(w);
            }
        }
        if (w->anim_frame >= (s32)w->anim_player[4] - 4) {
            if (grapple_strikes_attacker_next_blow(ctx))
                w->state_flags |= 0x1;
        }
        if (w->anim_frames_left > 0)
            break;
        if (w->aux_timer != 0 && o->state == state::StrikeExchangeDefender && !(w->flags78 & flags78::ExchangeLastBlow)) {
            wrestler_set_step(w, 2);
        } else {
            anim_end_apply(w);
            wrestler_unpair(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        }
        break;
    }
    case 6:
        pair_slide_step(w, nullptr);
        if (w->anim_frames_left > 0)
            break;
        if (mem_u32(w->move + 28) & 0x1800) {
            wrestler_set_anim(w, anim_style(w, 0), 1);
            wrestler_set_anim(o, anim_style(w, 1), 1);
            wrestler_pair_set_state_move(w, state::MoveFollowUpWalkAttacker, o, state::MoveFollowUpDefender);
        } else {
            wrestler_set_anim(w, anim_style(w, 0), 1);
            wrestler_set_state(w, state::ChainMoveAttacker);
        }
        break;
    }
}

// N64 0x80107F1C: the body of state 0x5B (state_5B_strike_exchange_defender passes the context block
// 0x801588F0): the defender's side of state_5A_strike_exchange_attacker_body's chained move, playing the
// styles the attacker stored at 0x80158930 for its slot.
// - Step 0: row 1 (mode 3), slide_frames 0, next.
// - Step 1: at its end row 3 (mode 3), next.
// - Step 2: at its end row 3 again through wrestler_restart_anim (mode 3).
// - Step 3: anim_end_apply and wrestler_settle_pose.
// - Step 4: row 3 at its end (wrestler_restart_anim); grapple_strikes_defender_block's result 1 / 2 sets
//   state_flags 0x02 / 0x0A; on state_flags 0x04 (cleared):
//   - with 0x02 either the chain check (move +4 in 180..203), the attacker's own style 0 (placed, or not)
//     and step 6, or damage to itself and the next step, then stats 43 and stats_count_landed;
//   - without 0x02 the opponent's damage and the aftermath check (flags8a 0x02 cleared and out), else the
//     opponent's style 1 and the next step.
//   Then state_flags 0x02 cleared and flags88 0x01.
// - Step 5: at its end, while the attacker has aux_timer left, is in 0x5A and has no flags78 0x800000,
//   row 3 and step 2 (flags88 0x01); otherwise as step 3.
// - Step 6: with move +4 set, waits for the slide; then 0x6A / 0x6B, the opponent unpaired, flags88 0x04
//   and the two slots swapped into pair_slot / pair_other.
// - Step 7: flags_f0 low bits cleared, row 5 (mode 3), next.
// - Step 8: grapple_strikes_defender_reverse; at its end the opponent's style 1 and 0x69.
void state_5B_strike_exchange_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    w->flags8a |= flags8a::InMove;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        // the attacker's style table at 0x80158930, indexed by the opponent's slot (ctx +0x01)
        wrestler_set_anim(w, mem_s16(A_STRIKE_EXCHANGE_STYLES_0 + g_cur_opp_slot * 2), 3);
        w->slide_frames = 0;
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 1:
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, mem_s16(A_STRIKE_EXCHANGE_STYLES_1 + g_cur_opp_slot * 2), 3);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 2:
        if (w->anim_frames_left > 0)
            break;
        wrestler_restart_anim(w, mem_s16(A_STRIKE_EXCHANGE_STYLES_1 + g_cur_opp_slot * 2), 3);
        break;
    case 3:
        anim_end_apply(w);
        wrestler_settle_pose(w);
        break;
    case 4: {
        if (w->anim_frames_left <= 0)
            wrestler_restart_anim(w, mem_s16(A_STRIKE_EXCHANGE_STYLES_1 + g_cur_opp_slot * 2), 3);
        s16 result = grapple_strikes_defender_block(ctx);
        if (result == 1)
            w->state_flags |= 0x2;
        else if (result == 2)
            w->state_flags |= 0xA;
        if (!(w->state_flags & 0x4))
            break;
        w->state_flags &= 0xFFFB;
        if (w->state_flags & 0x2) {
            if ((o->aux_timer == 0 || (w->state_flags & 0x8)) && !(o->flags78 & flags78::ExchangeLastBlow)) {
                s16 move_id = mem_s16(w->move + 4);
                if (move_id != 0) {
                    if ((u16)(move_id - 180) < 24) {
                        move_chain_check(ctx);
                        break;
                    }
                    wrestler_restart_anim(w, anim_style(w, 0), 2);
                    pair_scripted_place(w, o, 0);
                } else {
                    wrestler_restart_anim(w, anim_style(w, 0), 1);
                }
                w->state_step = 6;
            } else {
                wrestler_restart_anim(w, anim_style(w, 0), 1);
                apply_damage(w, w, o);
                w->state_step = (s16)(w->state_step + 1);
            }
            stats_slot_count(w, 43);
            stats_count_landed(w);
        } else {
            apply_damage(o, o, w);
            if ((u8)move_aftermath_check(o, o, w, 0)) {
                w->flags8a &= (u16)~flags8a::FromBehind;
                break;
            }
            wrestler_restart_anim(w, anim_style(o, 1), 1);
            w->state_step = (s16)(w->state_step + 1);
        }
        w->state_flags &= 0xFFFD;
        w->flags88 |= flags88::RunAgain;
        break;
    }
    case 5:
        if (w->anim_frames_left > 0)
            break;
        if (o->aux_timer == 0 || o->state != state::StrikeExchangeAttacker || (o->flags78 & flags78::ExchangeLastBlow)) {
            anim_end_apply(w);
            wrestler_settle_pose(w);
            break;
        }
        wrestler_set_anim(w, mem_s16(A_STRIKE_EXCHANGE_STYLES_1 + g_cur_opp_slot * 2), 3);
        w->state_step = 2;
        w->flags88 |= flags88::RunAgain;
        break;
    case 6:
        if (mem_s16(w->move + 4) != 0) {
            if (!(u8)pair_slide_step(w, nullptr))
                break;
        }
        wrestler_set_state(w, state::CarryMoveAttacker);
        wrestler_set_state(o, state::CarryMoveDefender);
        wrestler_unpair(o);
        w->flags88 |= flags88::PairLeader;
        w->pair_slot = (s8)g_cur_opp_slot;  // ctx +0x01
        o->pair_other = g_cur_slot;         // ctx +0x00
        break;
    case 7:
        w->flags_f0 &= (u8)~(flags_f0::ReversalPlayed | flags_f0::MoveReversal | flags_f0::LockupReversal | flags_f0::ReversalTried);
        wrestler_set_anim(w, mem_s16(A_STRIKE_EXCHANGE_STYLES_2 + g_cur_opp_slot * 2), 3);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 8:
        grapple_strikes_defender_reverse(ctx);
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, anim_style(o, 1), 1);
        wrestler_set_state(w, state::ChainMoveDefender);
        break;
    }
}

// N64 0x80108404: the body of state 0x5C (state_5C_mount_tackle_attacker passes the context block
// 0x801588F0): a short approach into a pair.
// - Step 0: the pelvis move, animation 6607 (6384 with flags78 0x04, 6419 with 0x04 and 0x80).
// - Step 1: after 7 frames (count_timer) without flags78 0x04 the pair goes to 0x5E / 0x5F; until then it
//   keeps in bounds with the opponent and runs the move's events (0x400).
void state_5C_mount_tackle_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        wrestler_move_pos_to_pelvis(w);
        s32 anim;
        if (w->flags78 & flags78::Strong)
            anim = (w->flags78 & flags78::Rear) ? 6419 : 6384;
        else
            anim = 6607;
        wrestler_set_anim(w, anim, 2);
        w->count_timer = 0;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    }
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer >= 7 && !(w->flags78 & flags78::Strong)) {
            wrestler_pair_set_state_move(w, state::TackleStrikeExchangeAttacker, g_cur_opponent,
                                         state::TackleStrikeExchangeDefender);
            break;
        }
        keep_in_bounds_pair(w, g_cur_opponent, nullptr, 6.0f, 0x8F1FE);
        move_event(ctx, 1024);
        break;
    }
}

// N64 0x80108508: the body of state 0x5D (state_5D_mount_tackle_defender passes the context block
// 0x801588F0): lines up with the opponent over 6 frames.
// - Step 0: the spot 73.5 in front of the opponent's pos (x 0; with its flags78 0x04 x -5, or x 5 and its
//   own facing kept with 0x80), facing turned a half turn (slide_vector_from_point 6 frames, the turn a
//   sixth a frame in turn_step), the pelvis move and the opponent's animation + 1 (mode 2).
// - Step 1: for 6 frames (count_timer) the step and the turn; keeps in bounds with the opponent each frame.
void state_5D_mount_tackle_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    switch (w->state_step) {
    case 0: {
        s32 goal_facing = angle_add(o->facing, 2048);
        Vec3 offset;  // ? y is not written by the original
        Vec3 target;
        offset.y = 0.0f;
        if (o->flags78 & flags78::Strong) {
            offset.x = -5.0f;
            offset.z = 73.5f;
            if (o->flags78 & flags78::Rear) {
                offset.x = 5.0f;
                goal_facing = o->facing;
            }
        } else {
            offset.x = 0.0f;
            offset.z = 73.5f;
        }
        point_at_offset(&o->pos, &offset, o->facing, &target);
        slide_vector_from_point(w, &target, 6);
        w->turn_step = angle_diff(goal_facing, w->facing) / 6;
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 2);
        w->count_timer = 0;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    }
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 7) {
            wrestler_translate_xz(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);
        }
        keep_in_bounds_pair(w, g_cur_opponent, nullptr, 6.0f, 0x8F1FE);
        break;
    }
}

// N64 0x801086BC: the body of state 0x5E (state_5E_tackle_strike_exchange_attacker passes the context block
// 0x801588F0): one side of a held struggle (animation 6607) the wrestler breaks with button presses.
// - Step 0: with flags78 0x80 move 73 (stats 0) and the pair's ending: grapple_strikes_check_reversal
//   decides who gets 0x6A and who 0x6B (with each one's style). Else aux_timer 10 with flags78 0x01
//   (else 6), the opponent's slide_frames 0, next.
// - Step 1: 6607 (mode 2), count_timer 90 (the opponent's flags_ee 0x0C) or 150, next.
// - Step 2: count_timer counts down; out of time or pressed 0x10 sets state_flags 0x01; pressed 0x20 sets
//   0x10 (not after 0x01); grapple_strikes_attacker_next_blow sets 0x02 (not after 0x01 / 0x10).
//   0x01: 6609, next; 0x02: step 4; 0x10: step 6.
// - Step 3: the move's events (0x200).
// - Step 4: grapple_strikes_move_pick; with flags78 0x100000 style 0 (mode 3); else style 0 (mode 2),
//   aux_timer down, next and the opponent's state_flags 0x0C cleared.
// - Step 5: at the frame at +0x430 the opponent's state_flags 0x08 and its style 0 (mode 0) with its 0x04,
//   else stats_count_landed; at the end step 1 again with aux_timer left and the opponent in 0x5F, else
//   anim_end_apply, unpaired, wrestler_set_state_now (0x33).
// - Step 6: 5795 (mode 3), state_flags 0x10 cleared, next.
// - Step 7: at its end anim_end_apply, flags78 0x80, 5775 (mode 1) and back to step 0.
void state_5E_tackle_strike_exchange_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    w->flags8a |= flags8a::InMove;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        if (w->flags78 & flags78::Rear) {
            wrestler_start_move(w, g_cur_slot, 73);
            stats_slot_count(w, 0);
            if (grapple_strikes_check_reversal(ctx)) {
                wrestler_set_anim(w, anim_style(o, 1), 1);
                wrestler_set_anim(o, anim_style(o, 0), 1);
                wrestler_pair_set_state_move(o, state::CarryMoveAttacker, w, state::CarryMoveDefender);
            } else {
                wrestler_set_anim(w, anim_style(w, 0), 1);
                wrestler_set_anim(o, anim_style(w, 1), 1);
                wrestler_pair_set_state_move(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);
            }
            break;
        }
        w->aux_timer = (w->flags78 & flags78::FinisherMode) ? 10 : 6;
        o->slide_frames = 0;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        wrestler_set_anim(w, 6607, 2);
        w->count_timer = (o->flags_ee & (flags_ee::FinisherMode | flags_ee::FinisherTauntBoost)) ? 90 : 150;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 2:
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer < 0)
            w->state_flags |= 0x1;
        if (g_cur_pressed & btn::R)  // ctx +0x1E
            w->state_flags |= 0x1;
        if ((g_cur_pressed & btn::L) && !(w->state_flags & 0x1))
            w->state_flags |= 0x10;
        if (grapple_strikes_attacker_next_blow(ctx) && !(w->state_flags & 0x11))
            w->state_flags |= 0x2;
        if (w->state_flags & 0x1) {
            wrestler_set_anim(w, 6609, 2);
            w->state_step = (s16)(w->state_step + 1);
        }
        if (w->state_flags & 0x2)
            w->state_step = 4;
        if (w->state_flags & 0x10)
            w->state_step = 6;
        break;
    case 3:
        move_event(ctx, 512);
        break;
    case 4:
        grapple_strikes_move_pick(ctx);
        if (w->flags78 & flags78::ExchangeFinish) {
            wrestler_set_anim(w, anim_style(w, 0), 3);
            break;
        }
        wrestler_set_anim(w, anim_style(w, 0), 2);
        w->aux_timer = (s16)(w->aux_timer - 1);
        w->state_step = (s16)(w->state_step + 1);
        o->state_flags &= 0xFFF3;
        break;
    case 5:
        if (w->anim_frame == w->anim_player[8]) {  // ? the move's contact frame
            o->state_flags |= 0x8;
            if (o->state_flags & 0x4)
                wrestler_set_anim(w, anim_style(o, 0), 0);
            else
                stats_count_landed(w);
        }
        if (w->anim_frames_left > 0)
            break;
        if (w->aux_timer != 0 && o->state == state::TackleStrikeExchangeDefender) {
            wrestler_set_step(w, 1);
        } else {
            anim_end_apply(w);
            wrestler_unpair(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        }
        break;
    case 6:
        wrestler_set_anim(w, 5795, 3);
        w->state_flags &= 0xFFEF;
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 7:
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        w->flags78 |= flags78::Rear;
        wrestler_set_anim(w, 5775, 1);
        w->state_step = 0;
        break;
    }
}

// N64 0x80108B6C: the body of state 0x5F (state_5F_tackle_strike_exchange_defender passes the context block
// 0x801588F0): the other side of state_5E_tackle_strike_exchange_attacker_body's struggle, following the
// opponent's state_flags.
// - Step 0: flags_f0 low bits cleared, next.
// - Step 1: 6608 (mode 2) and struggle_reversal_press; the opponent's 0x01: 6610, next; its 0x02
//   (cleared): step 3; its 0x10: step 6.
// - Step 2: the move's events (0).
// - Step 3: with the opponent's flags78 0x100000 its style 1 (mode 3), grapple_strikes_defender_reverse and
//   0x68 / 0x69 for the pair; else its style 1 (mode 2), next.
// - Step 4: grapple_strikes_defender_block's 1 / 2 set state_flags 0x04 / 0x24; on 0x08:
//   - with 0x04 its own style 1 (mode 0) and 0x6A / 0x6B (opponent out of aux_timer, or 0x20) or damage to
//     itself, stats 43, stats_count_landed and the next step;
//   - without 0x04 the opponent's damage and the aftermath check (flags8a 0x02 cleared and out), else the
//     next step.
// - Step 5: at its end step 0 again (wrestler_set_step) with the opponent's aux_timer left and it in 0x5E,
//   else anim_end_apply and wrestler_settle_pose.
// - Step 6: 5796 (mode 3), next.
// - Step 7: struggle_reversal_press; at its end anim_end_apply, 5776 (mode 1), step 1.
void state_5F_tackle_strike_exchange_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    w->flags8a |= flags8a::InMove;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        w->flags_f0 &= (u8)~(flags_f0::ReversalPlayed | flags_f0::MoveReversal | flags_f0::LockupReversal | flags_f0::ReversalTried);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        wrestler_set_anim(w, 6608, 2);
        struggle_reversal_press(ctx);
        if (o->state_flags & 0x1) {
            wrestler_set_anim(w, 6610, 2);
            w->state_step = (s16)(w->state_step + 1);
        }
        if (o->state_flags & 0x2) {
            o->state_flags &= 0xFFFD;
            w->state_step = 3;
        }
        if (o->state_flags & 0x10)
            w->state_step = 6;
        break;
    case 2:
        move_event(ctx, 0);
        break;
    case 3:
        if (o->flags78 & flags78::ExchangeFinish) {
            wrestler_set_anim(w, anim_style(o, 1), 3);
            grapple_strikes_defender_reverse(ctx);
            wrestler_pair_set_state_move(o, state::ChainMoveAttacker, w, state::ChainMoveDefender);
            break;
        }
        wrestler_set_anim(w, anim_style(o, 1), 2);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 4: {
        s16 result = grapple_strikes_defender_block(ctx);
        if (result == 1)
            w->state_flags |= 0x4;
        else if (result == 2)
            w->state_flags |= 0x24;
        if (!(w->state_flags & 0x8))
            break;
        if (w->state_flags & 0x4) {
            wrestler_set_anim(w, anim_style(w, 1), 0);
            if (o->aux_timer == 0 || (w->state_flags & 0x20)) {
                wrestler_pair_set_state_move(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);
                break;
            }
            apply_damage(w, w, o);
            stats_slot_count(w, 43);
            stats_count_landed(w);
        } else {
            apply_damage(o, o, w);
            if ((u8)move_aftermath_check(o, o, w, 0)) {
                w->flags8a &= (u16)~flags8a::FromBehind;
                break;
            }
        }
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 5:
        if (w->anim_frames_left > 0)
            break;
        if (o->aux_timer == 0 || o->state != state::TackleStrikeExchangeAttacker) {
            anim_end_apply(w);
            wrestler_settle_pose(w);
        } else {
            wrestler_set_step(w, 0);
        }
        break;
    case 6:
        wrestler_set_anim(w, 5796, 3);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 7:
        struggle_reversal_press(ctx);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_anim(w, 5776, 1);
        w->state_step = 1;
        break;
    }
}

// N64 0x80108F08: the body of state 0x60 (state_60_mount_from_side_attacker passes the context block
// 0x801588F0): walks to a downed opponent's side and starts a ground move on it, the way
// state_3B_pick_up_downed_opponent_attacker_body approaches.
// - Step 0: flags40 0x01, flags8a 0x100, anim_pick's walk over (mode 3), next.
// - Step 1, the plan: to the side it already is on (by the angle to the opponent, ctx +0x38: x 90 out,
//   z 5 with the opponent's flags8a 0x01 face down, else -5), facing a quarter turn in from it
//   (lockup_facing); aux_timer the row (side, + 2 face down).
// - Step 2: flags40 0x01, flags8a 0x100; walks there (keep_in_bounds_pair_c, ground_approach_plan, turn 56
//   a frame) and, both done, the row's animation from the s16 table at 0x8014D93C (mode 2), state_flags
//   0x01, next.
// - Step 3: keeps in bounds with the opponent and runs the move's events (0x400).
void state_60_mount_from_side_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    switch (w->state_step) {
    case 0:
        w->flags40 |= flags40::Busy;
        w->flags8a |= flags8a::HeadLook;
        wrestler_set_anim(w, anim_pick(ctx, 0, 0), 3);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 1: {
        Vec3 offset;  // ? y is not written by the original
        Vec3 target;
        offset.y = 0.0f;
        s32 turn;
        if (angle_diff(o->facing, mem_s32(ctx + 0x38)) < 0) {  // ctx +0x38: the angle to the opponent
            offset.x = -90.0f;
            turn = 1024;
            w->aux_timer = 0;
        } else {
            offset.x = 90.0f;
            turn = -1024;
            w->aux_timer = 1;
        }
        if (o->flags8a & flags8a::FaceDown) {  // face down
            offset.z = 5.0f;
            w->aux_timer = (s16)(w->aux_timer + 2);
        } else {
            offset.z = -5.0f;
        }
        point_at_offset(&o->point_120, &offset, o->facing, &target);
        ground_approach_plan(ctx, &target, 0);
        w->lockup_facing = angle_add(o->facing, turn);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    }
    case 2: {
        w->flags40 |= flags40::Busy;
        w->flags8a |= flags8a::HeadLook;
        keep_in_bounds_pair_c(w, o, 2.0f, &g_cur_wrestler->approach_pts[0].x, 2);
        s32 arrived = ground_approach_plan(ctx, nullptr, 1);
        s16 done_count = (s16)(arrived + (s8)wrestler_turn_toward(w, w->lockup_facing, 56, 0));
        if (done_count != 2)
            break;
        // 0x8014D93C: s16 animation per row (side, + 2 face down)
        wrestler_set_anim(w, mem_s16(0x8014D93C + w->aux_timer * 2), 2);
        w->state_flags |= 0x1;
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 3:
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        move_event(ctx, 1024);
        break;
    }
}

// N64 0x80109178: the body of state 0x61 (state_61_mount_from_side_defender passes the context block
// 0x801588F0): the downed opponent's side of state_60_mount_from_side_attacker_body's ground move.
// - flags40 0x201 each frame.
// - Step 0: lying_anim_settle.
// - Step 1: waits for the attacker's state_flags 0x01 and plays its animation + 1 (mode 6).
// - Step 2: keeps in bounds with it.
void state_61_mount_from_side_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    w->flags40 |= (flags40::Busy | flags40::Down);
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        if (g_cur_opponent->state_flags & 0x1) {
            wrestler_set_anim(w, (s16)(g_cur_opponent->anim_id + 1), 6);
            w->state_step = (s16)(w->state_step + 1);
        }
        break;
    case 2:
        keep_in_bounds_pair(w, g_cur_opponent, nullptr, 4.0f, 0xFFFFE);
        break;
    }
}

// N64 0x80109254: state 0x62's worker (state_62_mount_attacker passes it the context block 0x801588F0): one
// side of a paired exchange against rec_a, under state_bounds each frame. The animations depend on whether
// the opponent lies face down (its flags8a 0x01): 6386.. here, 6421.. then.
// - Step 0: aux_timer, +0x72, +0x48 cleared; the opponent's slide_frames and +0x88 cleared.
// - Step 1: +0x58 |= 0x01; the ready animation (6421 / 6386; mode 6 with state_flags 0x01 set, else 1);
//   count_timer 90 (flags_ee 0x0C) or 60.
// - Step 2: state_flags 0x01; the break test (ground_strikes_check_push_off); count_timer runs out ->
//   step 7 with state_flags 0x2C.
//   - With the opponent's +0x88 set (its state_bounds results; ? perhaps a rope break), rule 0x02 and the
//     opponent in the ring: state_flags 0x02, stats 86 for the opponent, stats_count_landed (and
//     hud_submission_message when both have flags_e9 0x08).
//   - R or state_flags 0x02: 6423 / 6388 and step 3.
//   - Else the A/B press (ground_strikes_attacker_buttons): A -> step 7; B -> 6425 / 6390 + 2 x side,
//     generic move 54 / 45 + side, step 4; with the input byte the side from the stick: 6439 / 6410 + side,
//     side + 1, generic move 53, step 4.
// - Step 4: the break test; state_flags 0x100 on the hit window's first frame; after the window, the press
//   test again. At the animation's end apply_damage (w, w, opponent), then:
//   - state_flags 0x60 -> the follow-up (6433 / 6400, + 2 and opponent state_flags 0x40 with 0x40),
//     generic move 59 / 50 (+ 1), step 5;
//   - state_flags 0x200 -> back to step 1;
//   - else the direction bit into +0x48: four directions, opponent +0x414 below 6, a 50% chance, rule 0x10,
//     both flags_e9 0x08 and (rule 0x100 or in the ring) -> state_flags 0x400, 6437 / 6406, step 9;
//     otherwise +0x72 counts, and from the tenth with the opponent not face down state_flags 0x80, 6404,
//     +0x48 cleared, step 6; else step 1.
// - Step 5: unless state_flags 0x40, the break test; at the animation's end apply_damage (w, opponent, w);
//   with 0x40 the events (512); else state_flags &= ~0x60 and step 1.
// - Step 6: +0x58 |= 0x01; at the animation's end state_flags &= ~0x80, anim_end_apply, 6421 (mode 1),
//   generic move 52, apply_damage (w, w, opponent), step 1.
// - Step 7: state_flags 0x20 -> anim_style (opponent, 1); else the move 254 / 252 and anim_style (w, 0);
//   that animation (mode 6), step 8.
// - Step 8: the events (512 with state_flags 0x20, else 9216). Steps 3 and 9: the events (0).
void state_62_mount_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    state_bounds(w, o, nullptr, 0);  // result unused
    s32 anim;
    s32 move;
    switch (w->state_step) {
    case 0:
        w->aux_timer = 0;
        w->mount_strike_count = 0;
        w->mount_input = 0;
        o->slide_frames = 0;
        o->dpad_held = 0;
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->flags_58 |= flags_58::Holding;
        anim = (o->flags8a & flags8a::FaceDown) ? 6421 : 6386;
        wrestler_set_anim(w, (s16)anim, (w->state_flags & 0x1) ? 6 : 1);
        w->count_timer = (w->flags_ee & (flags_ee::FinisherMode | flags_ee::FinisherTauntBoost)) ? 90 : 60;
        w->state_step++;
        return;
    case 2: {
        w->state_flags |= 0x1;
        if ((u8)ground_strikes_check_push_off(ctx))
            return;
        w->count_timer--;
        if ((s16)w->count_timer < 0) {  // ? count_timer (u16) is tested as s16 here
            w->state_step = 7;
            w->state_flags |= 0x2C;
            return;
        }
        if (o->dpad_held != 0 && (g_match_rules & match_rules::RopeBreak) && (o->flags40 & flags40::InRing)) {  // in the ring
            w->state_flags |= 0x2;
            stats_slot_count(o, 86);
            stats_count_landed(o);
            if (w->flags_e9 & o->flags_e9 & flags_e9::Legal)
                hud_submission_message();
        }
        if ((g_cur_pressed & btn::R) || (w->state_flags & 0x2)) {  // ctx +0x1E
            w->state_flags |= 0x2;
            anim = (o->flags8a & flags8a::FaceDown) ? 6423 : 6388;
            wrestler_set_anim(w, (s16)anim, 6);
            w->state_step++;
            return;
        }
        ground_strikes_attacker_buttons(ctx);
        u16 flags = w->state_flags;
        if (flags & 0x4) {
            if (flags & 0x8) {
                w->state_step = 7;
                return;
            }
            if (o->flags8a & flags8a::FaceDown) {
                anim = 6425;
                move = 54;
            } else {
                anim = 6390;
                move = 45;
            }
            wrestler_set_anim(w, (s16)(anim + 2 * (s32)w->strike_side), 6);
            wrestler_set_generic_move(w, (s16)(move + (s32)w->strike_side));
            w->state_step = 4;
            return;
        }
        if ((s16)g_cur_in_byte == 0)  // ctx +0x24 (lh)
            return;
        w->state_flags = flags | 0x200;
        s8 side = (s8)angle_to_side(vec_xz_angle((f32)g_cur_stick_x, (f32)g_cur_stick_y));  // ctx +0x26 / +0x28
        w->strike_side = side;
        anim = (o->flags8a & flags8a::FaceDown) ? 6439 : 6410;
        wrestler_set_anim(w, (s16)(anim + side), 6);
        w->strike_side = (s8)((u8)w->strike_side + 1);
        wrestler_set_generic_move(w, 53);
        w->state_step = 4;
        return;
    }
    case 4: {
        if ((u8)ground_strikes_check_push_off(ctx))
            return;
        if (w->anim_frame == w->anim_player[8])  // the hit window's first frame
            w->state_flags |= 0x100;
        else
            w->state_flags &= 0xFEFF;
        if (w->anim_player[9] < w->anim_frame)  // past the hit window
            ground_strikes_attacker_buttons(ctx);
        s16 frames_left = w->anim_frames_left;
        if (frames_left != 1)
            return;
        apply_damage(w, w, o);
        u16 flags = w->state_flags;
        if (flags & 0x60) {
            w->state_flags = flags & 0xFDFF;
            if (o->flags8a & flags8a::FaceDown) {
                anim = 6433;
                move = 59;
            } else {
                anim = 6400;
                move = 50;
            }
            if (w->state_flags & 0x40) {
                o->state_flags |= 0x40;
                anim += 2;
                move += 1;
            }
            wrestler_set_anim(w, (s16)anim, 6);
            wrestler_set_generic_move(w, (s16)move);
            w->mount_strike_count = 0;
            w->mount_input = 0;
            w->state_step++;
            return;
        }
        if (flags & 0x200) {
            w->state_flags = flags & 0xFDFF;
            w->state_step = 1;
            return;
        }
        w->aux_timer++;
        // the direction bit: the asm shifts the anim_frames_left it read (1 here) by the side
        u16 direction_bits = (u16)(w->mount_input | (frames_left << (w->strike_side & 31)));
        w->mount_input = direction_bits;
        s16 count = 0;
        for (u32 rest = direction_bits; rest != 0; rest = (rest & 0xFFFF) >> 1)
            if (rest & 0x1)
                count++;
        if (count >= 4 && o->region[0] < 6 && (u8)chance_check(500)) {
            u32 rules = g_match_rules;
            if ((rules & match_rules::Submission) && (w->flags_e9 & o->flags_e9 & flags_e9::Legal) &&
                ((rules & match_rules::FallsCountAnywhere) || (w->flags40 & flags40::InRing))) {  // in the ring
                w->state_flags |= 0x400;
                anim = (o->flags8a & flags8a::FaceDown) ? 6437 : 6406;
                wrestler_set_anim(w, (s16)anim, 6);
                w->state_step = 9;
                return;
            }
        }
        w->mount_strike_count++;
        if (w->mount_strike_count < 10 || (o->flags8a & flags8a::FaceDown)) {
            w->state_step = 1;
            return;
        }
        w->state_flags |= 0x80;
        wrestler_set_anim(w, 6404, 6);
        w->mount_input = 0;
        w->state_step = 6;
        return;
    }
    case 5:
        if (!(w->state_flags & 0x40)) {
            if ((u8)ground_strikes_check_push_off(ctx))
                return;
        }
        if (w->anim_frames_left != 1)
            return;
        apply_damage(w, o, w);
        if (w->state_flags & 0x40) {
            move_event(ctx, 512);
            return;
        }
        w->state_flags &= 0xFF9F;
        w->state_step = 1;
        return;
    case 6:
        w->flags_58 |= flags_58::Holding;
        if (w->anim_frames_left > 0)
            return;
        w->state_flags &= 0xFF7F;
        anim_end_apply(w);
        wrestler_set_anim(w, 6421, 1);
        wrestler_set_generic_move(w, 52);
        apply_damage(w, w, o);
        w->state_step = 1;
        return;
    case 7: {
        s16 style;
        if (w->state_flags & 0x20) {
            style = anim_style(o, 1);
        } else {
            wrestler_start_move(w, g_cur_slot, (o->flags8a & flags8a::FaceDown) ? 254 : 252);  // ctx +0x00
            style = anim_style(w, 0);
        }
        wrestler_set_anim(w, style, 6);
        w->state_step++;
        return;
    }
    case 8:
        move_event(ctx, (w->state_flags & 0x20) ? 512 : 9216);
        return;
    case 3:
    case 9:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80109948: state 0x63's worker (state_63_mount_defender passes it the context block 0x801588F0): the
// receiving side of the paired exchange state_62_mount_attacker_body drives, following the opponent's
// state_flags and playing the opponent's animation + 1. state_bounds' result is ORed into +0x88 each frame.
// - Step 0: +0x58 |= 0x02; the opponent's animation + 1 (mode 6 with its state_flags 0x01, else 1); step 1.
// - Step 1: the break test, then by the opponent's state_flags:
//   - 0x02 -> its animation + 1, step 2;
//   - 0x04 (cleared here): with 0x08 the answer (ground_strikes_defender_guard) or opponent 0x20 sets its
//     0x20 and the move 255 / 253, then step 6; without 0x08 its animation + 1 and step 3;
//   - 0x200 -> 6443 / 6414, its 0x800 cleared, +0x48 = the input byte, step 3.
// - Step 3: the break test; a change of the input byte sets the opponent's 0x800; in the opponent's hit
//   window (0x100): with 0x200 and 0x800 it gets 0x60, without 0x200 an answer sets its 0x20 and counts
//   slide_frames. At the animation's end: none of 0x4E0 -> step 0; else its animation + 1 and step 5
//   (0x80), 8 (0x400) or 4.
// - Step 4: with own state_flags 0x40 the events (0); else the break test and step 0 at the end.
// - Step 5: +0x58 |= 0x02; at the end anim_end_apply, the opponent's animation + 1 (mode 1), step 0.
// - Step 6: the opponent's animation + 1, step 7.
// - Step 7: the events (9216 with opponent 0x20, else 512).
// - Step 2: the events (512).
// - Step 8: end_flags 0x20 when a (frame, 2) entry of the opponent animation's 8-entry table
//   (anim_record_events) matches the frame; the events (512), end_flags 0x20 when they return non-zero.
void state_63_mount_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    u32 bounds = state_bounds(w, o, nullptr, 0);
    w->dpad_held |= bounds;
    switch (w->state_step) {
    case 0:
        w->flags_58 |= flags_58::Held;
        wrestler_set_anim(w, (s16)(o->anim_id + 1), (o->state_flags & 0x1) ? 6 : 1);
        w->state_step++;
        return;
    case 1: {
        if ((u8)ground_strikes_check_push_off(ctx))
            return;
        u16 opp_flags = o->state_flags;
        if (opp_flags & 0x2) {
            wrestler_set_anim(w, (s16)(o->anim_id + 1), 6);
            w->state_step++;
            return;
        }
        if (opp_flags & 0x4) {
            o->state_flags = opp_flags & 0xFFFB;
            if (opp_flags & 0x8) {
                if ((u8)ground_strikes_defender_guard(ctx) || (o->state_flags & 0x20)) {
                    o->state_flags |= 0x20;
                    wrestler_start_move(w, g_cur_slot, (w->flags8a & flags8a::FaceDown) ? 255 : 253);  // ctx +0x00
                }
                w->state_step = 6;
                return;
            }
            wrestler_set_anim(w, (s16)(o->anim_id + 1), 6);
            w->state_step = 3;
            return;
        }
        if (!(opp_flags & 0x200))
            return;
        wrestler_set_anim(w, (w->flags8a & flags8a::FaceDown) ? 6443 : 6414, 6);
        o->state_flags &= 0xF7FF;
        w->state_step = 3;
        w->mount_input = g_cur_in_byte;  // ctx +0x24
        return;
    }
    case 3: {
        if ((u8)ground_strikes_check_push_off(ctx))
            return;
        if (w->mount_input != g_cur_in_byte)  // ctx +0x24
            o->state_flags |= 0x800;
        w->mount_input = g_cur_in_byte;
        u16 opp_flags = o->state_flags;
        if (opp_flags & 0x100) {
            if (opp_flags & 0x200) {
                if (opp_flags & 0x800)
                    o->state_flags = opp_flags | 0x60;
            } else if ((u8)ground_strikes_defender_guard(ctx)) {
                o->state_flags |= 0x20;
                w->slide_frames++;
            }
        }
        if (w->anim_frames_left != 1)
            return;
        if (!(o->state_flags & 0x4E0)) {
            w->state_step = 0;
            return;
        }
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 6);
        opp_flags = o->state_flags;
        if (opp_flags & 0x80) {
            w->state_step = 5;
            return;
        }
        if (opp_flags & 0x400) {
            w->state_step = 8;
            return;
        }
        w->state_step++;
        return;
    }
    case 4:
        if (w->state_flags & 0x40) {
            move_event(ctx, 0);
            return;
        }
        if ((u8)ground_strikes_check_push_off(ctx))
            return;
        if (w->anim_frames_left != 1)
            return;
        w->state_step = 0;
        return;
    case 5:
        w->flags_58 |= flags_58::Held;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 1);
        w->state_step = 0;
        return;
    case 6:
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 6);
        w->state_step++;
        return;
    case 7:
        if (o->state_flags & 0x20) {
            move_event(ctx, 9216);
            return;
        }
        move_event(ctx, 512);
        return;
    case 2:
        move_event(ctx, 512);
        return;
    case 8: {
        u32 entry = anim_record_events(o->anim_id);  // 8 (frame, kind) byte pairs for the opponent's animation
        for (s16 i = 0; i < 8; i++, entry += 2) {
            u8 frame = mem_u8(entry);
            if (frame != 0 && (s32)frame == (s32)w->anim_frame && mem_u8(entry + 1) == 2)
                w->end_flags |= end_flags::Submitted;
        }
        if ((u8)move_event(ctx, 512))
            w->end_flags |= end_flags::Submitted;
        return;
    }
    default:
        return;
    }
}

// N64 0x80109D54: once per exchange, when A or B is pressed (pressed 0xC000) and state_flags 0x04 is not
// yet set:
// - Sets state_flags 0x04 and takes the side from the held d-pad (dpad_to_side) + 1 into +0x61.
// - With A (pressed 0x8000) also sets state_flags 0x08.
// Takes the context block (0x801588F0).
void ground_strikes_attacker_buttons(u32 ctx) {
    (void)ctx;  // ctx +0x08 / +0x1C / +0x1E are g_cur_wrestler / g_cur_buttons / g_cur_pressed
    u16 flags = g_cur_wrestler->state_flags;
    if (flags & 0x4)
        return;
    if (!(g_cur_pressed & (btn::A | btn::B)))
        return;
    g_cur_wrestler->state_flags = flags | 0x4;
    s32 side = dpad_to_side(g_cur_buttons);
    g_cur_wrestler->strike_side = (s8)(side + 1);
    if (g_cur_pressed & btn::A)
        g_cur_wrestler->state_flags |= 0x8;
}

// N64 0x80109DD0: the exchange's break test, shared by both sides.
// - In state 98 (0x62, the side run by state_62_mount_attacker_body): +0x58 |= 0x05, and when its own
//   state_flags 0x10 is set, 6423 (opponent flags8a 0x01) or 6408 and step 3.
// - Else (the other side, state_63_mount_defender_body): +0x58 |= 0x06, and when the opponent's
//   state_flags 0x10 is set, the opponent's animation + 1 and step 2.
// - Returns 1 when it broke off, else 0.
// Takes the context block.
s32 ground_strikes_check_push_off(u32 ctx) {
    (void)ctx;  // ctx +0x08 / +0x0C are g_cur_wrestler / g_cur_opponent
    Wrestler *w = g_cur_wrestler;
    if (w->state == state::MountAttacker) {
        w->flags_58 |= (flags_58::Holding | flags_58::BreakUpTarget);
        if (!(g_cur_wrestler->state_flags & 0x10))
            return 0;
        wrestler_set_anim(g_cur_wrestler, (g_cur_opponent->flags8a & flags8a::FaceDown) ? 6423 : 6408, 6);
        g_cur_wrestler->state_step = 3;
        return 1;
    }
    w->flags_58 |= (flags_58::Held | flags_58::BreakUpTarget);
    Wrestler *o = g_cur_opponent;
    if (!(o->state_flags & 0x10))
        return 0;
    wrestler_set_anim(g_cur_wrestler, (s16)(o->anim_id + 1), 6);
    g_cur_wrestler->state_step = 2;
    return 1;
}

// N64 0x80109EA8: the receiving side's (state 0x63) answer to the other side's input.
// - When the opponent pressed A (its state_flags 0x08): a chance of
//   1000 / max(1, opponent aux_timer + 8 - own slide_frames) per mille, returned as is.
// - Otherwise, only when the held d-pad matches the opponent's side (+0x61, the d-pad masks at 0x8014D930):
//   face down (own flags8a 0x01) sets the opponent's state_flags 0x40 outright; then a chance of the table at
//   0x8014D944 [min(slide_frames, 4)] scaled by own spirit / 40 over the opponent's (each at least 1) also
//   sets it; returns 1 either way.
// - Returns 0 on a d-pad mismatch.
// Takes the context block.
s32 ground_strikes_defender_guard(u32 ctx) {
    (void)ctx;  // ctx +0x08 / +0x0C / +0x1C are g_cur_wrestler / g_cur_opponent / g_cur_buttons
    Wrestler *o = g_cur_opponent;
    u16 opp_flags = o->state_flags;
    if (opp_flags & 0x8) {
        s16 gap = (s16)(o->aux_timer + 8 - g_cur_wrestler->slide_frames);
        if (gap <= 0)
            gap = 1;
        f64 per_mille = 1.0 / (f64)gap * 1000.0;  // 0x80150988 1.0, 0x80150990 1000.0
        return (s8)chance_check((s16)(s32)per_mille);
    }
    // the d-pad direction table at 0x8014D930 (u16 per side)
    if ((g_cur_buttons & btn::DPad) != mem_u16(A_EXCHANGE_GUARD_DPAD + 2 * (s32)o->strike_side))
        return 0;
    if (g_cur_wrestler->flags8a & flags8a::FaceDown)
        o->state_flags = opp_flags | 0x40;
    Wrestler *w = g_cur_wrestler;
    s16 row = w->slide_frames;  // lhu, kept when the s16 is below 5
    if (!(w->slide_frames < 5))
        row = 4;
    s16 own = (s16)(w->spirit / 40);
    if (own <= 0)
        own = 1;
    s16 other = (s16)(g_cur_opponent->spirit / 40);
    if (other <= 0)
        other = 1;
    f32 ratio = (f32)own / (f32)other;
    f32 chance = (f32)mem_s16(0x8014D944 + 2 * (s32)row) * ratio;  // s16 chance table at 0x8014D944
    if (!(u8)chance_check((s16)(s32)chance))
        return 1;
    g_cur_opponent->state_flags |= 0x40;
    return 1;
}

// N64 0x8010A81C: in states 0x5B / 0x5F / 0x63, the wrestler in `slot`'s slide_frames; otherwise 0.
s16 strikes_defender_guard_count(s16 slot) {
    // the original does not check the slot
    if ((u32)(s32)slot >= 4) WM_UNDECOMPILED("slot out of range");
    Wrestler *w = &g_wrestlers[slot];
    s16 state_id = w->state;
    if (state_id == state::StrikeExchangeDefender || state_id == state::TackleStrikeExchangeDefender ||
        state_id == state::MountDefender)
        return w->slide_frames;
    return 0;
}

// N64 0x8010A098: whether the wrestler answers now.
// - 0 while match_play_stopped (No Mercy match_play_stopped) says so.
// - With flags78 0x01 and its attrs record's +0x38 bit 0x01, or flags78 0x02 and bit 0x04, the input byte
//   sets flags78 0x400000 and returns 1.
// - Otherwise 1 when A or B was pressed, else 0.
// Takes the context block.
s32 grapple_strikes_attacker_next_blow(u32 ctx) {
    (void)ctx;  // ctx +0x08 / +0x1E / +0x24 are g_cur_wrestler / g_cur_pressed / g_cur_in_byte
    if ((u8)match_play_stopped())
        return 0;
    Wrestler *w = g_cur_wrestler;
    u32 flags = w->flags78;
    if (((flags & flags78::FinisherMode) && (mem_u32(w->attrs + 0x38) & 0x1)) ||
        ((flags & flags78::FinisherTauntBoost) && (mem_u32(w->attrs + 0x38) & 0x4))) {  // attrs: an N64 pointer to a record
        if ((s16)g_cur_in_byte != 0) {
            g_cur_wrestler->flags78 |= flags78::FinisherCalled;
            return 1;
        }
    }
    if (g_cur_pressed & (btn::A | btn::B))
        return 1;
    return 0;
}

// N64 0x8010A144: picks the move for the answer grapple_strikes_attacker_next_blow allowed, sets flags78
// 0x100000 and counts stats 0.
// - flags78 0x400000 (the input byte): move 71 (flags78 0x02) or 70.
// - flags78 0x01 with A+B held (input word +0x0C 0xC000): move 72 against the opponent's slot.
// - A held: 35 / 40 / 30 / 25 by the d-pad (up / down / left-right / none, side 1 / 3 / 2 / 0 into +0x61),
//   then 287 when the move record's +0x1C has 0x1800 and the wrestler is outside the ring.
// - Otherwise 45 + the d-pad (up 50, right 65, down 55, left 60, the last held winning; side 0-4): with the
//   move record's +0x1C 0x80000 flags78 0x800000, else the move again, + 2 when aux_timer is 1.
// Takes the context block.
void grapple_strikes_move_pick(u32 ctx) {
    (void)ctx;  // ctx +0x00 / +0x01 / +0x08 / +0x1C / +0x22 are g_cur_slot / g_cur_opp_slot /
                // g_cur_wrestler / g_cur_buttons / g_cur_in_0c
    Wrestler *w = g_cur_wrestler;
    u32 flags = w->flags78;
    if (flags & flags78::FinisherCalled) {
        w->flags78 = flags | flags78::ExchangeFinish;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, (flags & flags78::FinisherTauntBoost) ? 71 : 70);
    } else if ((flags & flags78::FinisherMode) && (g_cur_in_0c & (btn::A | btn::B)) == (btn::A | btn::B)) {
        w->flags78 = flags | flags78::ExchangeFinish;
        wrestler_start_move(g_cur_wrestler, g_cur_opp_slot, 72);
    } else if (g_cur_in_0c & btn::A) {
        g_cur_wrestler->flags78 |= flags78::ExchangeFinish;
        u16 held = g_cur_buttons;
        s16 move;
        s8 side;
        if (held & btn::DUp) {
            move = 35;
            side = 1;
        } else if (held & btn::DDown) {
            move = 40;
            side = 3;
        } else if (held & (btn::DLeft | btn::DRight)) {
            move = 30;
            side = 2;
        } else {
            move = 25;
            side = 0;
        }
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move);
        g_cur_wrestler->strike_side = side;
        Wrestler *self = g_cur_wrestler;
        if ((mem_u32(self->move + 0x1C) & 0x1800) && !(self->flags40 & flags40::InRing))  // outside the ring
            wrestler_start_move(self, g_cur_slot, 287);
    } else {
        u16 held = g_cur_buttons;
        s16 move = 45;
        s8 side = 0;
        if (held & btn::DUp) {
            move = 50;
            side = 1;
        }
        if (held & btn::DRight) {
            move = 65;
            side = 2;
        }
        if (held & btn::DDown) {
            move = 55;
            side = 3;
        }
        if (held & btn::DLeft) {
            move = 60;
            side = 4;
        }
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move);
        g_cur_wrestler->strike_side = side;
        Wrestler *self = g_cur_wrestler;
        if (mem_u32(self->move + 0x1C) & 0x80000) {
            self->flags78 |= flags78::ExchangeLastBlow;
        } else {
            if (self->aux_timer == 1)  // lh: aux_timer read signed
                move += 2;
            wrestler_start_move(self, g_cur_slot, move);
        }
    }
    stats_slot_count(g_cur_wrestler, 0);
}

// N64 0x8010A368: the counter to the opponent's move.
// - Only on the frame before the opponent's hit window (its +0x430 - 1), with its move record's +0x1C bit
//   0x01, the wrestler's flags_e9 0x01 clear and the held d-pad matching the opponent's side (+0x61).
// - Counts slide_frames.
// - With the opponent's aux_timer set, flags78 0x800000 clear and (flags78 0x01 clear or own flags_ee 0x0C):
//   a chance from the table at 0x8014D950 [min(slide_frames, 5)] starts move_anim_offset (opponent, w, its
//   move_num) and returns 2.
// - Then: aux_timer set or flags78 0x800000 -> the opponent's move_num + 1, returns 1; else
//   move_anim_offset (opponent, w, move_num - 2), returns 2.
// - Returns 0 when it does not apply.
// Takes the context block.
s32 grapple_strikes_defender_block(u32 ctx) {
    (void)ctx;  // ctx +0x08 / +0x0C / +0x1C are g_cur_wrestler / g_cur_opponent / g_cur_buttons
    Wrestler *o = g_cur_opponent;
    s32 hit_from = o->anim_player[8];  // the hit window's first frame
    s16 frame = o->anim_frame;
    if (frame < hit_from - 1)
        return 0;
    if (!(frame < hit_from))
        return 0;
    if (!(mem_u32(o->move + 0x1C) & 0x1))
        return 0;
    Wrestler *w = g_cur_wrestler;
    if (w->flags_e9 & flags_e9::RingsideAlly)
        return 0;
    if ((g_cur_buttons & btn::DPad) != mem_u16(A_EXCHANGE_GUARD_DPAD + 2 * (s32)o->strike_side))  // d-pad per side
        return 0;
    w->slide_frames++;
    bool plus_one = false;
    if (g_cur_opponent->aux_timer != 0) {  // lh: aux_timer read signed
        u32 opp_flags = g_cur_opponent->flags78;
        if (!(opp_flags & flags78::ExchangeLastBlow) && (!(opp_flags & flags78::FinisherMode) ||
                                                          (g_cur_wrestler->flags_ee & (flags_ee::FinisherMode | flags_ee::FinisherTauntBoost)))) {
            Wrestler *self = g_cur_wrestler;
            s16 row = self->slide_frames;
            if (!(self->slide_frames < 5))
                row = 5;
            if ((u8)chance_check(mem_s16(0x8014D950 + 2 * (s32)row))) {  // s16 chance table at 0x8014D950
                s32 move = move_anim_offset(g_cur_opponent, g_cur_wrestler, g_cur_opponent->move_num);
                wrestler_start_move(g_cur_wrestler, g_cur_opponent->slot, (s16)move);
                return 2;
            }
        }
        if (g_cur_opponent->aux_timer != 0)
            plus_one = true;
    }
    if (!plus_one && (g_cur_opponent->flags78 & flags78::ExchangeLastBlow))
        plus_one = true;
    if (plus_one) {
        Wrestler *other = g_cur_opponent;
        wrestler_start_move(g_cur_wrestler, other->slot, (s16)(other->move_num + 1));
        return 1;
    }
    s32 move = move_anim_offset(g_cur_opponent, g_cur_wrestler, (s16)(g_cur_opponent->move_num - 2));
    wrestler_start_move(g_cur_wrestler, g_cur_opponent->slot, (s16)move);
    return 2;
}

// N64 0x8010A518: the defender's reversal try in a grapple strike exchange.
// - Clears the low four bits of flags_f0.
// - Then, against an opponent move other than 70 / 72 with its move record's +0x1C bit 0x01, the wrestler's
//   flags_e9 0x01 clear, and (the opponent's flags_ee 0x04 clear or the wrestler's set): when the held d-pad
//   (left read as right) matches the opponent's side (+0x61) and a 50% chance passes, flags_f0 0x02 and the
//   move move_anim_offset (opponent, w, 0) gives, against the opponent's slot.
// Takes the context block.
void grapple_strikes_defender_reverse(u32 ctx) {
    (void)ctx;  // ctx +0x01 / +0x08 / +0x0C / +0x1C are g_cur_opp_slot / g_cur_wrestler / g_cur_opponent /
                // g_cur_buttons
    g_cur_wrestler->flags_f0 &= (u8)~(flags_f0::ReversalPlayed | flags_f0::MoveReversal | flags_f0::LockupReversal | flags_f0::ReversalTried);
    Wrestler *o = g_cur_opponent;
    s16 move_num = o->move_num;
    if (!(move_num != 0x46 && move_num != 0x48))
        return;
    if (!(mem_u32(o->move + 0x1C) & 0x1))
        return;
    Wrestler *w = g_cur_wrestler;
    if (w->flags_e9 & flags_e9::RingsideAlly)
        return;
    if ((o->flags_ee & flags_ee::FinisherMode) && !(w->flags_ee & flags_ee::FinisherMode))
        return;
    u16 held = g_cur_buttons;
    u16 dpad = held & btn::DPad;
    if (held & btn::DLeft)
        dpad = (u16)((held & (btn::DUp | btn::DDown | btn::DRight)) | btn::DRight);
    if (dpad != mem_u16(A_EXCHANGE_GUARD_DPAD + 2 * (s32)o->strike_side))  // d-pad per side
        return;
    if (!(u8)chance_check(500))
        return;
    g_cur_wrestler->flags_f0 |= flags_f0::MoveReversal;
    s32 move = move_anim_offset(g_cur_opponent, g_cur_wrestler, 0);
    wrestler_start_move(g_cur_wrestler, g_cur_opp_slot, (s16)move);
}

// N64 0x8010A6BC: the wrestler's side of grapple_strikes_defender_reverse's answer.
// - For its own move other than 70 / 72 with the move record's +0x1C bit 0x01, (flags78 0x01 clear or the
//   opponent's flags_ee 0x04) and the opponent's flags_f0 0x06:
//   - with flags78 0x80 the opponent gets move 85 (flags78 0x04) or 84 against the opponent's slot and
//     counts stats 0;
//   - else it gets the move move_anim_offset (w, opponent, 0) against the wrestler's slot;
//   - returns 1.
// - Otherwise clears the low four bits of the opponent's flags_f0 and returns 0.
// Takes the context block.
s32 grapple_strikes_check_reversal(u32 ctx) {
    (void)ctx;  // ctx +0x00 / +0x01 / +0x08 / +0x0C are g_cur_slot / g_cur_opp_slot / g_cur_wrestler /
                // g_cur_opponent
    Wrestler *w = g_cur_wrestler;
    s16 move_num = w->move_num;
    if (move_num != 0x46 && move_num != 0x48 && (mem_u32(w->move + 0x1C) & 0x1)) {
        u32 flags = w->flags78;
        if (!(flags & flags78::FinisherMode) || (g_cur_opponent->flags_ee & flags_ee::FinisherMode)) {
            Wrestler *o = g_cur_opponent;
            if (o->flags_f0 & (flags_f0::MoveReversal | flags_f0::LockupReversal)) {
                if (flags & flags78::Rear) {
                    wrestler_start_move(o, g_cur_opp_slot, (flags & flags78::Strong) ? 85 : 84);
                    stats_slot_count(g_cur_opponent, 0);
                    return 1;
                }
                s32 move = move_anim_offset(w, o, 0);
                wrestler_start_move(g_cur_opponent, g_cur_slot, (s16)move);
                return 1;
            }
        }
    }
    g_cur_opponent->flags_f0 &= (u8)~(flags_f0::ReversalPlayed | flags_f0::MoveReversal | flags_f0::LockupReversal | flags_f0::ReversalTried);
    return 0;
}

// N64 0x8010A7BC: in states 0x5A / 0x5E, the wrestler in `slot`'s aux_timer (read as an s16); otherwise -1.
s16 grapple_strikes_blows_left(s16 slot) {
    // the original does not check the slot
    if ((u32)(s32)slot >= 4) WM_UNDECOMPILED("slot out of range");
    Wrestler *w = &g_wrestlers[slot];
    s16 state_id = w->state;
    if (state_id == state::StrikeExchangeAttacker || state_id == state::TackleStrikeExchangeAttacker)
        return w->aux_timer;  // lh: read signed
    return -1;
}

}  // namespace wm2000
