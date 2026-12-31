// wm_down.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_down.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x800F0E90: state 0x34, lying down after a knockdown: the time down, the roll to get up at once, the
// lying animation by the end pose, and getting up (0x52) or rolling out (0x9D) when the time runs out.
// No Mercy: state_31_down (0x800E7FC0). Differences:
// - The time down is escape_time(self, opponent, 0) with no 15 after a lost fall.
// - The get-up-at-once roll has no misc_flags Beaten test (four tests, not five) and is chance_roll kind 8.
// - Step 3 has no pause for the opponent's taunt (No Mercy's state Taunt with scratch_flags 0x10).
// - The long lying animations are 6555 / 6556, the get-up at once 5993 / 5994, the prone roll 5939-5941
//   (opponent's move record +0x1C bit 0x10).
// - Steps 7-8 end with move_event 0 (No Mercy 129).
// Steps:
// - Step 0: counts the knockdown, clears hits_taken / hop_overs, rebounds_left -1, the time down from
//   escape_time; misc_flags 0x200 turns into a stay-down (misc_flags 0x100, scratch_flags 0x02); resets the
//   mash counter; unless already staying (scratch_flags 0x02), interrupted (match_play_stopped), entrant_flags 0x01
//   or +0x40 0x400, with down_count_allowed and chance_roll kind 8 toggles misc_flags 0x100 (setting it also
//   sets scratch_flags 0x01).
// - Step 1: +0x40 0x201; the lying animation of the end pose (46 / 47 by pose_flags 0x01 when the pose is not
//   a lying one, 20-47) from the table at 0x8014ED18; end_flags 0x02 after 0x01.
// - Step 2: a get-up at once (scratch_flags 0x01) goes to step 4; else 6555 / 6556 for pose 46 / 47 and, under
//   rule 0x400 on the floor (+0x40 0x20) without end_flags 0x01, the elimination (+0x40 0x01, end_flags
//   0x10).
// - Step 3: bounds (4.0); at the match's end (0x8016ED2A 0x40): end_flags 0x04 gets up at once, 0x01
//   stays down, else the time counts down (recover_tick)
//   and gets up unless the stay-down input (stick_pushed) or wait_for_diver
//   resets it to 0. Otherwise a stay-down from step 0 (scratch_flags 0x02) waits until the opponent is not
//   running (+0x40 0x800), then clears 0x02; else recover_tick, the same resets (stick_pushed only without
//   entrant_flags 0x01), and the roll out (0x9D) after a lost fall (end_flags 0x01) in the ring, or the get-up.
// - Steps 4-6 (get-up at once): lying_anim_settle (No Mercy's lying_anim_settle), then 5993 / 5994 (by
//   pose_flags 0x01), bounds (2.0) and move_event 512.
// - Steps 7-8: the prone roll (5941 face down; else 5939 when the opponent's move record +0x1C has 0x10,
//   5940 when not), bounds (2.0) and move_event 0.
void state_34_lying_down() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        u16 downs = (u16)w->down_count;
        w->hits_taken = 0;
        w->hop_overs = 0;
        w->rebounds_left = -1;
        w->down_count = (s16)(downs + 1);
        w->escape = escape_time(w, g_cur_opponent, 0);  // the time down (No Mercy escape_time op 0)
        u16 down_flags = w->misc_flags;
        if (down_flags & misc_flags::ForcedStayDown) {  // a forced stay-down
            w->misc_flags = (u16)((down_flags & (u16)~misc_flags::ForcedStayDown) | misc_flags::StayDown);
            w->scratch_flags |= 0x2;
        }
        mash_count(w, 0, 0);
        if (!(w->scratch_flags & 0x2) && !(u8)match_play_stopped() &&  // No Mercy match_play_stopped
            !(w->entrant_flags & entrant_flags::NextEntrantPending) && !(w->place_action_flags & place_action_flags::Sitting) &&
            (u8)down_count_allowed(w) && (u8)chance_roll(w, nullptr, 8)) {
            u16 stay_flags = w->misc_flags;
            if (stay_flags & misc_flags::StayDown) {
                w->misc_flags = (u16)(stay_flags & (u16)~misc_flags::StayDown);
            } else {
                w->misc_flags = (u16)(stay_flags | misc_flags::StayDown);
                w->scratch_flags |= 0x1;
            }
        }
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    }
    case 1: {
        w->place_action_flags |= (place_action_flags::Busy | place_action_flags::Down);
        if (!((u32)(w->end_pose - 20) < 28))  // not a lying pose (20-47)
            w->end_pose = (w->pose_flags & pose_flags::FaceDown) ? 47 : 46;  // face down : face up
        // the lying animation of each end pose (s16 table at 0x8014ED18; the pose read signed, lb)
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2 * (s32)(s8)w->end_pose), 1);
        if (w->end_flags & end_flags::Out)
            w->end_flags |= end_flags::OutSettled;
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 2: {
        w->place_action_flags |= place_action_flags::Down;
        if (w->scratch_flags & 0x1) {  // up at once
            w->state_step = 4;
            return;
        }
        u8 pose = w->end_pose;
        if ((u32)(pose - 46) < 2) {
            s32 anim = ((s8)pose == 46) ? 6555 : 6556;  // the long lying animation, face up / face down
            wrestler_set_anim(w, (s16)anim, 6);
        }
        if ((g_match_rules & match_rules::OverTheTop) && (w->place_action_flags & place_action_flags::OnFloor) &&
            !(w->end_flags & end_flags::Out)) {  // on the floor
            w->place_action_flags |= place_action_flags::Busy;
            w->end_flags |= end_flags::OverTheTop;  // eliminated
            return;
        }
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 3: {
        w->place_action_flags |= place_action_flags::Down;
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver) {  // the match is over
            if (w->end_flags & end_flags::WonFall)
                wrestler_set_state_now(w, state::GetUp);
            if (w->end_flags & end_flags::Out)
                return;
            if (!(u8)recover_tick(w, g_cur_pressed))
                return;
            if ((s16)g_cur_stick_pushed != 0) {  // holding the stay-down input
                w->escape = 0;
                return;
            }
            if ((u8)wait_for_diver(w)) {
                w->escape = 0;
                return;
            }
            wrestler_set_state_now(w, state::GetUp);
            return;
        }
        u16 counter = w->scratch_flags;
        if (counter & 0x2) {
            if (!(g_cur_opponent->place_action_flags & place_action_flags::Running))
                w->scratch_flags = (u16)(counter & 0xFFFD);
            return;
        }
        if (!(u8)recover_tick(w, g_cur_pressed))
            return;
        if ((s16)g_cur_stick_pushed != 0 && !(w->entrant_flags & entrant_flags::NextEntrantPending)) {
            w->escape = 0;
            return;
        }
        if ((u8)wait_for_diver(w)) {
            w->escape = 0;
            return;
        }
        if ((w->end_flags & end_flags::Out) && (w->place_action_flags & place_action_flags::InRing)) {  // lost the fall, in the ring
            wrestler_set_state_now(w, state::RollToRingSide);
            return;
        }
        wrestler_set_state_now(w, state::GetUp);
        return;
    }
    case 4:
        lying_anim_settle(w);  // No Mercy lying_anim_settle
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 5: {
        s32 anim = (w->pose_flags & pose_flags::FaceDown) ? 5994 : 5993;  // the get-up at once, face down / face up
        wrestler_set_anim(w, (s16)anim, 6);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 6:
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        move_event(A_CUR_SLOT, 512);
        return;
    case 7: {
        s32 anim;
        if (w->pose_flags & pose_flags::FaceDown)
            anim = 5941;
        else
            anim = (mem_u32(g_cur_opponent->move + 0x1C) & 0x10) ? 5939 : 5940;  // the attacker's move record
        wrestler_set_anim(w, (s16)anim, 6);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    }
    case 8:
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        move_event(A_CUR_SLOT, 0);
        return;
    default:
        return;
    }
}

// N64 0x800F1368: state 0x35, dazed on its feet after a dazed get-up or an animation that ends in pose 4,
// walkable and timed-pressable.
// No Mercy: state_32_dazed (0x800E848C). Animations 6294-6297 (No Mercy's 12556-12559); walk_step gets
// flags 1 (No Mercy 4) and a fourth argument, the word at 0x80158920, which walk_step does not read.
// - Every frame: wrestler_slide (4.0), keep_in_bounds_self (2.0, 0, 2).
// - Step 0: +0x40 0x01; on the apron (+0x40 0x10) leaning on the ropes (6296, mode 0) facing in by the
//   table at 0x8014E600 (by ring_zone), else the dazed idle (6294, mode 1).
// - Step 1: off the apron walk_step and timed_press_check; at the match's end (0x8016ED2A 0x40) with
//   end_flags 0x04, or when the time runs out (recover_tick; the stay-down input holds it at 0), wakes:
//   6297 (mode 0) on the apron, else 6295 (mode 3).
// - Step 2: off the apron timed_press_check; move_event 0.
void state_35_dazed() {
    Wrestler *w = g_cur_wrestler;
    wrestler_slide(w, 4.0f);
    keep_in_bounds_self(w, 2.0f, 0, 2);
    switch (w->state_step) {
    case 0:
        w->place_action_flags |= place_action_flags::Busy;
        if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
            wrestler_set_anim(w, 6296, 0);
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone);  // facing in (No Mercy A_SIDE_IN_ANGLES)
        } else {
            wrestler_set_anim(w, 6294, 1);
        }
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 1: {
        if (!(w->place_action_flags & place_action_flags::OnApron)) {
            // ? the original also passes a3 = the word at 0x80158920 (after the context block's stick
            // words); walk_step never reads a3
            walk_step(A_CUR_SLOT, g_cur_buttons, 1);
            timed_press_check(w, g_cur_buttons, g_cur_pressed, 1);
        }
        if (!((mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver) &&
              (w->end_flags & end_flags::WonFall))) {  // not the match's end with WonFall
            if (!(u8)recover_tick(w, g_cur_pressed))
                return;
            if ((s16)g_cur_stick_pushed != 0) {
                w->escape = 0;
                return;
            }
        }
        if (w->place_action_flags & place_action_flags::OnApron)
            wrestler_set_anim(w, 6297, 0);  // getting up off the ropes
        else
            wrestler_set_anim(w, 6295, 3);  // shaking the daze off
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 2:
        if (!(w->place_action_flags & place_action_flags::OnApron))
            timed_press_check(w, g_cur_buttons, g_cur_pressed, 1);
        move_event(A_CUR_SLOT, 0);
        return;
    default:
        return;
    }
}

// N64 0x800F1664: state 0x37, held upside down in the corner: the handler only passes the context block
// (0x801588F0) to its worker (0x8011CBDC, named state_37_held_upside_down_body in the symbols).
// No Mercy: state_34_held_upside_down (0x8010ED30). The body is not here: it is the worker 0x8011CBDC.
void state_37_held_upside_down() {
    state_37_held_upside_down_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F18E4: state 0x39, stepping to the side of a downed opponent to flip it: the handler only
// passes the context block (0x801588F0) to its worker (0x8011FBD0, named state_39_flip_downed_opponent_attacker_body).
// No Mercy: state_36_flip_downed_opponent_attacker (0x80111AF0). The body is not here: it is the worker 0x8011FBD0.
void state_39_flip_downed_opponent_attacker() {
    state_39_flip_downed_opponent_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1924: state 0x3B, picking a downed opponent up: the handler only passes the context block
// (0x801588F0) to its worker (0x8013FDF0, named state_3B_pick_up_downed_opponent_attacker_body).
// No Mercy: state_38_pickup_attacker (0x80133CC0). The body is not here: it is the worker 0x8013FDF0.
void state_3B_pick_up_downed_opponent_attacker() {
    state_3B_pick_up_downed_opponent_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1944: state 0x3C, being picked up: the handler only passes the context block (0x801588F0) to
// its worker (0x8014025C, named state_3C_pick_up_downed_opponent_defender_body).
// No Mercy: state_39_pickup_defender (0x80134114). The body is not here: it is the worker 0x8014025C.
void state_3C_pick_up_downed_opponent_defender() {
    state_3C_pick_up_downed_opponent_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1984: state 0x3E, the receiver of a small paired move: the handler only passes the context
// block (0x801588F0) to the shared worker (0x8011C188, named state_3E_corner_pull_down_defender_body).
// No Mercy: state_3B_pair_receiver (0x8010E660). The body is not here: it is the worker 0x8011C188.
void state_3E_corner_pull_down_defender() {
    state_3E_corner_pull_down_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F19C4: state 0x40, the receiver of a small paired move: the handler only passes the context
// block (0x801588F0) to the shared worker (0x8011C188, named state_3E_corner_pull_down_defender_body).
// No Mercy: state_3B_pair_receiver (0x8010E660). The body is not here: it is the worker 0x8011C188.
void state_40_corner_turn_round_defender() {
    state_3E_corner_pull_down_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1A04: state 0x42, the opponent's side of the corner flip: the handler only passes the context
// block (0x801588F0) to its worker (0x8011C324, named state_42_lockup_corner_hang_flip_defender_body).
// No Mercy: state_3F_corner_reversal (0x8010E7F4). The body is not here: it is the worker 0x8011C324.
void state_42_lockup_corner_hang_flip_defender() {
    state_42_lockup_corner_hang_flip_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1A44: state 0x44, the receiver of a small paired move: the handler only passes the context
// block (0x801588F0) to the shared worker (0x8011C188, named state_3E_corner_pull_down_defender_body).
// No Mercy: state_3B_pair_receiver (0x8010E660). The body is not here: it is the worker 0x8011C188.
void state_44_yank_down_defender() {
    state_3E_corner_pull_down_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1A64: state 0x45, the cover from standing (L over a lying opponent): the handler only
// passes the context block (0x801588F0) to its worker state_45_cover_from_standing_body (0x801213E0).
// No Mercy: state_42_cover_from_standing (0x80112FE0). The body is not here: No Mercy's handler is the
// worker itself, here it is a separate function taking the context block's address.
void state_45_cover_from_standing() {
    state_45_cover_from_standing_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1A84: state 0x46, the start of a pin (the defender's side): the handler only passes the
// context block (0x801588F0) to its worker state_46_pin_start_defender_body (0x80121714).
// No Mercy: state_43_pin_start (0x80113308). The body is not here: it is in the worker, which takes the
// context block's address.
void state_46_pin_start_defender() {
    state_46_pin_start_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1AA4: state 0x47, the pinning wrestler: the handler only passes the context block
// (0x801588F0) to its worker state_47_pin_attacker_body (0x80121880), which state 0x4D shares.
// No Mercy: state_44_pin_attacker (0x80113474). The body is not here: it is in the worker, which takes
// the context block's address.
void state_47_pin_attacker() {
    state_47_pin_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1AC4: state 0x48, the pinned wrestler: the handler only passes the context block
// (0x801588F0) to its worker state_48_pin_defender_body (0x80121C28), which state 0x4E shares.
// No Mercy: state_45_pin_defender (0x80113860). The body is not here: it is in the worker, which takes
// the context block's address.
void state_48_pin_defender() {
    state_48_pin_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1AE4: state 0x49, the attacker going to a ground grapple: the handler only passes the
// context block (0x801588F0) to its worker state_49_ground_grapple_attacker_body (0x801418C0).
// No Mercy: state_46_ground_grapple_approach (0x80136240). The body is not here: it is in the worker,
// which takes the context block's address.
void state_49_ground_grapple_attacker() {
    state_49_ground_grapple_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1B04: state 0x4A, the lying wrestler in a ground grapple: the handler only passes the
// context block (0x801588F0) to its worker state_4A_ground_grapple_defender_body (0x80142088).
// No Mercy: state_47_ground_grappled (0x80136AA8). The body is not here: it is in the worker, which
// takes the context block's address.
void state_4A_ground_grapple_defender() {
    state_4A_ground_grapple_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1B64: state 0x4D, the pin after a move (the attacker): the same worker as state 0x47,
// state_47_pin_attacker_body (0x80121880), given the context block (0x801588F0).
// No Mercy: state_44_pin_attacker (0x80113474). No Mercy's 0x4A has the attacker handler itself in its
// table; here a separate wrapper calls the shared worker.
void state_4D_pin_from_move_attacker() {
    state_47_pin_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1B84: state 0x4E, the pin after a move (the defender): the same worker as state 0x48,
// state_48_pin_defender_body (0x80121C28), given the context block (0x801588F0).
// No Mercy: state_45_pin_defender (0x80113860). No Mercy's 0x4B has the defender handler itself in its
// table; here a separate wrapper calls the shared worker.
void state_4E_pin_from_move_defender() {
    state_48_pin_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1FB0: state 0x52, getting up: the handler only passes the context block (0x801588F0) to
// its worker state_52_get_up_body (0x8014ADD0).
// No Mercy: state_4F_get_up (0x8013FBB8). The body is not here: it is in the worker, which takes the
// context block's address.
void state_52_get_up() {
    state_52_get_up_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F286C: state 0x6E, hit while lying (a ground attack, a dive): +0x40 bits 0x201 (busy, down)
// every frame.
// No Mercy: state_63_hit_while_down (0x800E97B8). apply_damage takes rec_c twice and the victim; the
// lying-but-not-seated animation is one pair (6579 / 6580 by pose_flags 0x01), not one of three by last_damage;
// at the end the escape always loses 15 (no misc_flags / escape_time branch) and move_aftermath_check is
// called after that with its result ignored.
// - Step 0: the damage (apply_damage by rec_c) adds to down_damage (+0x66), down_hits + 1;
//   lying_anim_settle (No Mercy lying_anim_settle).
// - Step 1: seated (+0x40 0x400) under an attacker in state 0x6C (bare-handed ground attack) with fewer than
//   5 hits so far: the chance for the damage total's band (0x8014CFF4: s16 threshold, s16 chance) to stay
//   seated (scratch_flags 0x01). Unless staying the total and the number of hits are cleared. Seated: 6049 / 6074
//   (staying, pose_flags 0x01) or 6035 / 6060, +1 when |angle to the opponent| >= 1025; else 6579 / 6580.
// - Step 2: kept in bounds; when the animation ends, state 0x34 (down) at step 1, the escape loses 15
//   and move_aftermath_check runs (one that stayed too: the scratch_flags 0x01 test here never holds, as
//   wrestler_set_state_now has just cleared it).
void state_6E_hit_while_down() {
    Wrestler *w = g_cur_wrestler;
    w->place_action_flags |= (place_action_flags::Busy | place_action_flags::Down);
    w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 damage = apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        w = g_cur_wrestler;
        w->down_damage = (s16)((u16)w->down_damage + damage);  // the hits' damage (No Mercy down_damage)
        g_cur_wrestler->down_hits = (u8)(g_cur_wrestler->down_hits + 1);
        lying_anim_settle(g_cur_wrestler);  // No Mercy lying_anim_settle
        break;
    }
    case 1: {
        s32 anim;
        if ((w->place_action_flags & place_action_flags::Sitting) && g_cur_opponent->state == state::BareHandedGroundAttack  // seated; attacker in 0x6C
            && (s8)w->down_hits < 5) {
            s16 band = 0;
            s16 damage_total = w->down_damage;
            s32 entry_offset;
            // The first band whose threshold reaches the damage total (the table is not bounds-checked).
            do {
                entry_offset = 4 * (s32)band;
                band = (s16)(band + 1);
            } while (mem_s16(0x8014CFF4 + (u32)entry_offset) < damage_total);
            if ((u8)chance_check(mem_s16(0x8014CFF6 + (u32)entry_offset)) != 0)
                g_cur_wrestler->scratch_flags |= 0x1;  // stays seated
        }
        w = g_cur_wrestler;
        if (!(w->scratch_flags & 0x1)) {
            w->down_damage = 0;
            g_cur_wrestler->down_hits = 0;
            w = g_cur_wrestler;
        }
        if (w->place_action_flags & place_action_flags::Sitting) {  // seated
            if (w->scratch_flags & 0x1)
                anim = (w->pose_flags & pose_flags::FaceDown) ? 6074 : 6049;  // only rocked
            else
                anim = (w->pose_flags & pose_flags::FaceDown) ? 6060 : 6035;  // knocked flat
            // the context block's +0x38: the angle to the opponent (wrestler_update fills it)
            if (abs_i(angle_diff(g_cur_wrestler->facing, mem_s32(A_CUR_OPP_ANGLE))) >= 1025)
                anim++;  // from behind
        } else {
            anim = (w->pose_flags & pose_flags::FaceDown) ? 6580 : 6579;
        }
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 6);
        pose_lying_set_flags(g_cur_wrestler);
        break;
    }
    case 2:
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::LyingDown);
        g_cur_wrestler->state_step = 1;
        w = g_cur_wrestler;
        if (w->scratch_flags & 0x1)
            return;
        w->escape = (s16)(w->escape - 15);
        move_aftermath_check(g_cur_rec_c, g_cur_rec_c, g_cur_wrestler, 1);
        return;
    default:
        return;
    }
    // steps 0 and 1 end here
    w = g_cur_wrestler;
    w->state_step = (s16)(w->state_step + 1);
}

// N64 0x800F3A48: state 0x7B, knocked over the top rope: a wrapper that runs the body (0x8012BAD0) with
// the context block.
// No Mercy: state_70_over_ropes (0x8011E2F0). Only a wrapper here: the state's code is 0x8012BAD0
// (named state_7B_knocked_over_top_rope_body in from_nomercy.toml), called with the context block 0x801588F0.
void state_7B_knocked_over_top_rope() {
    state_7B_knocked_over_top_rope_body(A_CUR_SLOT);
}

// N64 0x800F4370: state 0x9B, spinning a dazed opponent: the opponent is given a facing to end on (the
// facing to it, or that turned half round when within 1024 of its own facing), the way round picks
// 6298 / 6299, and the attacker turns to face it over 6 frames, then the events.
// No Mercy: state_97_spin_dazed (0x800EAAE4). The facing to the opponent is the context block's +0x38
// (0x80158928), not a record field; animations 6298 / 6299 (No Mercy's 12560 / 12561).
// - Every frame: state_bounds(self, opponent, none, 0).
// - Step 0: the opponent's turn_step (its facing to end on); the animation by the way round; the
//   attacker's turn_step (a sixth of its turn), count_timer 0.
// - Step 1: count_timer + 1; for the first 6 frames the facing turns by turn_step; the events.
void state_9B_spin_dazed_opponent_attacker() {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    switch (g_cur_wrestler->state_step) {
    case 0: {
        s32 facing_to_opp = mem_s32(A_CUR_SLOT + 0x38);  // context block +0x38: the facing to the opponent
        if (abs_i(angle_diff(facing_to_opp, g_cur_opponent->facing)) < 1024)  // angle_diff
            g_cur_opponent->turn_step = angle_add(mem_s32(A_CUR_SLOT + 0x38), 2048);  // angle_add
        else
            g_cur_opponent->turn_step = mem_s32(A_CUR_SLOT + 0x38);
        s32 way_round = angle_diff(g_cur_opponent->turn_step, g_cur_opponent->facing);
        wrestler_set_anim(g_cur_wrestler, (((~way_round) >> 31) & 0x189B) | 0x189A, 3);  // 6299 if >= 0, else 6298
        g_cur_wrestler->turn_step = angle_diff(mem_s32(A_CUR_SLOT + 0x38), g_cur_wrestler->facing) / 6;
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step++;
    }
        [[fallthrough]];
    case 1:
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        if ((s16)g_cur_wrestler->count_timer < 7)
            g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
        move_event(A_CUR_SLOT, 0);
        return;
    default:
        return;
    }
}

// N64 0x800F4504: state 0x9C, the dazed one spun: 1/20 of the way to the facing 0x9B set each frame,
// for 21 frames, so it ends one step past it; if it was slapping the daze off (6295) to its end,
// anim_pick 1. After the 21 frames dazed (0x35) if it was
// stumbling (6294), else standing (0x01).
// No Mercy: state_98_spun (0x800EAC40). No difference found beyond the numbers (6294 / 6295, states
// 0x35 / 0x01).
// - Every frame: state_bounds(self, opponent, none, 0).
// - Step 0: count_timer 0, turn_step = (turn_step - facing) / 20.
// - Step 1: the facing turns; the anim_pick; count_timer + 1 and from 21 the next state.
void state_9C_spin_dazed_opponent_defender() {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    switch (g_cur_wrestler->state_step) {
    case 0:
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->turn_step = angle_diff(g_cur_wrestler->turn_step, g_cur_wrestler->facing) / 20;  // angle_diff
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);  // angle_add
        if (g_cur_wrestler->anim_id == 6295 && !(g_cur_wrestler->anim_frames_left > 0))
            wrestler_set_anim(g_cur_wrestler, anim_pick(A_CUR_SLOT, 1, 0), 2);
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        if ((s16)g_cur_wrestler->count_timer < 21)
            return;
        if (g_cur_wrestler->anim_id == 6294)
            wrestler_set_state_now(g_cur_wrestler, state::Dazed);
        else
            wrestler_set_state_now(g_cur_wrestler, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x800F57D0: which side of a lying wrestler `angle` (the approacher's facing to it) comes from:
// 0 from behind (within 512 of its facing), 2 from in front (1537 or more off), else 3 / 1 by the sign; the
// sides swap by two for a wrestler lying face down (pose_flags 0x01).
// No Mercy: cover_side_pick (0x800EBCA8). No difference found.
s32 cover_side_pick(const Wrestler *lying, s32 angle) {
    s32 angle_off = angle_diff(lying->facing, angle);  // angle_diff
    s32 side;
    if (abs_i(angle_off) < 1537) {
        if (abs_i(angle_off) < 512)
            side = 0;
        else
            side = (((~angle_off) >> 31) & 3) | 1;
    } else {
        side = 2;
    }
    if (lying->pose_flags & pose_flags::FaceDown)  // face down
        side = (side + 2) & 3;
    return side;
}

// N64 0x800F7B8C: whether a downed wrestler may roll to get up at once: 0 for a wrestler with
// role_flags 0x08 whose place_action_flags has 0x20 set, in a match with type 0x400 and rule 0x400; else 1.
// No Mercy: down_count_allowed (0x800ED954). There is no end_flags test (No Mercy's Out / Tko only once
// OutSettled); the type / rule / role_flags bits are 0x400 / 0x400 / 0x08 and the place_action_flags bit 0x20.
s32 down_count_allowed(Wrestler *w) {
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop) &&
        (w->role_flags & role_flags::Legal))
        return (w->place_action_flags & place_action_flags::OnFloor) == 0;
    return 1;
}

// N64 0x8011C188: the receiver of a small paired move: the attacker's animation + 1, then its events.
// No Mercy: state_3B_pair_receiver (0x8010E660). Takes the context block (it is called by a handler, not
// from the state table). No difference found.
void state_3E_corner_pull_down_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (w->state_step == 0) {
        wrestler_set_anim(w, (s16)(g_cur_opponent->anim_id + 1), 2);  // ctx +0x0C
        g_cur_wrestler->state_step++;
    } else if (w->state_step == 1) {
        move_event(ctx, 0x200);
    }
}

// N64 0x8011C324: the opponent's side of the corner hang flip.
// No Mercy: state_3F_corner_reversal (0x8010E7F4). Takes the context block. Animation 5909 (No Mercy's
// 12082), states 0x41 / 0x42 / 0x37, the end-of-events bit 0x200 (No Mercy's 0x25D).
// - Step 0: with its own reversal_flags 0x06 the reversal (5909): the pair swap roles, it takes 0x41 at step 1
//   and the attacker 0x42 at step 2; else the attacker's animation + 1 and its grapple_flags.
// - Step 1: on the animation's last frame (frames left 1) anim_end_apply and held upside down (0x37).
// - Step 2: at the end of the move's events (0x200) the escape time (op 2) and fall_chance 0.
void state_42_lockup_corner_hang_flip_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        if (w->reversal_flags & (reversal_flags::MoveReversal | reversal_flags::LockupReversal)) {
            wrestler_set_anim(w, 5909, 3);
            wrestler_pair_set_state_move(g_cur_wrestler, state::LockupCornerHangFlipAttacker, g_cur_opponent,
                                         state::LockupCornerHangFlipDefender);
            g_cur_wrestler->state_step = 1;
            g_cur_opponent->state_step = 2;
        } else {
            wrestler_set_anim(w, (s16)(g_cur_opponent->anim_id + 1), 3);  // ctx +0x0C
            g_cur_wrestler->grapple_flags = g_cur_opponent->grapple_flags;
            g_cur_wrestler->state_step++;
        }
        return;
    case 1:
        if (w->anim_frames_left == 1) {
            anim_end_apply(w);
            wrestler_set_state_now(g_cur_wrestler, state::HeldUpsideDown);
        }
        return;
    case 2:
        if ((u8)move_event(ctx, 0x200)) {
            g_cur_wrestler->escape = escape_time(g_cur_wrestler, nullptr, 2);  // No Mercy escape_time
            g_cur_wrestler->fall_chance = 0;
        }
        return;
    default:
        return;
    }
}

// N64 0x8011CBDC: hung upside down in the corner (5903, placed by dir, frame_flags 0x08 every frame)
// until recover_tick, or the match's end if it won the fall; then dropped off, landing awkwardly (5908).
// No Mercy: state_34_held_upside_down (0x8010ED30). Takes the context block. Only x and z of the
// position are set, from an 8-byte (x, z) table at 0x8014DF40 (No Mercy sets all three from a 12-byte
// table); animations 5903 / 5908 (No Mercy's 12076 / 12081).
// - Step 0: the escape time (op 7), fall_chance 0, the mash count reset.
// - Step 1: placed in the corner dir (x, z, the facing), 5903 (mode 0), fall_chance + 1.
// - Step 2: frame_flags 0x08; once the match is over (0x8016ED2A 0x40) with end_flags 0x04, or when
//   recover_tick passes without the input byte, 5908 and step 3; recover_tick with it zeroes escape.
// - Step 3: the events.
void state_37_held_upside_down_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        w->escape = escape_time(w, nullptr, 7);  // No Mercy escape_time
        g_cur_wrestler->fall_chance = 0;
        mash_count(g_cur_wrestler, 0, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        w = g_cur_wrestler;
        w->pos.x = mem_f32(0x8014DF40 + 8 * (s32)w->dir);  // corner spots (x, z); No Mercy's 0x801460D0
        w->pos.z = mem_f32(0x8014DF44 + 8 * (s32)w->dir);
        w->facing = mem_s32(A_CORNER_IN_ANGLES + 4 * (s32)w->dir);  // No Mercy's A_CORNER_IN_ANGLES
        wrestler_set_anim(g_cur_wrestler, 5903, 0);
        g_cur_wrestler->fall_chance++;
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 2:
        g_cur_wrestler->frame_flags |= frame_flags::HeldUpsideDown;
        if ((mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver) &&
            (g_cur_wrestler->end_flags & end_flags::WonFall)) {
            wrestler_set_anim(g_cur_wrestler, 5908, 2);
            g_cur_wrestler->state_step++;
        } else if ((u8)recover_tick(g_cur_wrestler, g_cur_pressed)) {  // ctx +0x1E
            if ((s16)g_cur_stick_pushed != 0) {  // ctx +0x24 (lh)
                g_cur_wrestler->escape = 0;
            } else {
                wrestler_set_anim(g_cur_wrestler, 5908, 2);
                g_cur_wrestler->state_step++;
            }
        }
        return;
    case 3:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011FBD0: stepping to the side of a downed opponent to flip it: the side by cover_side_pick
// (the 12-byte (x, z, facing) table at 0x8014DF90, mirrored if it lies face down), the walk there, the
// crouch (5999), then the flip (6189 / 6197 + 2 x side) and its events.
// No Mercy: state_36_flip_downed_opponent_attacker (0x80111AF0). Takes the context block. The target's y is not set to
// the wrestler's height before ground_approach_plan; step 3 does not pick the side again (it uses dir
// from step 1); the facing to the opponent is the context block's +0x38; animations 5999 / 6189 / 6197
// (No Mercy's 12168 / 12358 / 12366).
// - Step 0: place_action_flags 0x01, pose_flags 0x100, anim_pick 0.
// - Step 1: the side (dir), the spot beside the opponent and the facing to turn to, the walk planned.
// - Step 2: place_action_flags 0x01, pose_flags 0x100, bounds (keep_in_bounds_pair_c 2.0); walks and turns (113)
//   and when both are done 5999.
// - Step 3: at the animation's end the flip (6189 face down, else 6197, + 2 x dir), state_flags 0x01.
// - Step 4: state_bounds and the events.
void state_39_flip_downed_opponent_attacker_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0:
        g_cur_wrestler->place_action_flags |= place_action_flags::Busy;
        g_cur_wrestler->pose_flags |= pose_flags::HeadLook;
        wrestler_set_anim(g_cur_wrestler, anim_pick(ctx, 0, 0), 3);
        break;
    case 1: {
        s32 side = (s16)cover_side_pick(g_cur_opponent, mem_s32(ctx + 0x38));  // ctx +0x38: the facing to the opponent
        g_cur_wrestler->dir = (s16)side;
        u32 entry = 0x8014DF90 + 12 * side;  // per side: offset x, offset z, facing (No Mercy's 0x80146190)
        Vec3 offset, target;
        offset.x = mem_f32(entry);
        offset.y = 0.0f;  // the original never writes it (stack); point_at_offset reads only x / z
        offset.z = mem_f32(entry + 4);
        target.y = 0.0f;  // the original never writes it (stack); point_at_offset, ground_approach_plan and vec_xz_offset read only x / z
        g_cur_wrestler->lockup_facing = angle_add(mem_s32(entry + 8), g_cur_opponent->facing);  // angle_add
        if (g_cur_opponent->pose_flags & pose_flags::FaceDown) {  // face down
            offset.x = -offset.x;
            offset.z = -offset.z;
            g_cur_wrestler->lockup_facing = angle_add(g_cur_wrestler->lockup_facing, 2048);
        }
        point_at_offset(&g_cur_opponent->pos, &offset, g_cur_opponent->facing, &target);
        ground_approach_plan(ctx, &target, 0);
        g_cur_wrestler->state_step++;
    }
        [[fallthrough]];
    case 2: {
        g_cur_wrestler->place_action_flags |= place_action_flags::Busy;
        g_cur_wrestler->pose_flags |= pose_flags::HeadLook;
        keep_in_bounds_pair_c(g_cur_wrestler, g_cur_opponent, 2.0f, &g_cur_wrestler->approach_pts[0].x, 2);
        s32 planned = ground_approach_plan(ctx, nullptr, 1);
        s16 done = (s16)(planned + (s8)wrestler_turn_toward(g_cur_wrestler, g_cur_wrestler->lockup_facing, 113, 0));
        if (done != 2)
            return;
        wrestler_set_anim(g_cur_wrestler, 5999, 2);
        break;
    }
    case 3: {
        Wrestler *w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        s32 anim = 2 * (s32)w->dir + ((g_cur_opponent->pose_flags & pose_flags::FaceDown) ? 6189 : 6197);
        wrestler_set_anim(w, (s16)anim, 0);
        g_cur_wrestler->state_flags |= 0x1;
        break;
    }
    case 4:
        state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
    g_cur_wrestler->state_step++;
}

// N64 0x801213E0: the cover from standing (L over a lying opponent).
// No Mercy: state_42_cover_from_standing (0x80112FE0). Takes the context block. The target's y is not set
// to the wrestler's height; step 6 has no move_table_break; the facing to the opponent is the context
// block's +0x38; animations 6004 / 5999 / 6189 / 6087 (No Mercy's 12173 / 12168 / 12358 / 12256).
// - Step 0: 6004 under pose_flags 0x08, else place_action_flags 0x01, pose_flags 0x100 and anim_pick 0.
// - Step 1: the side (cover_side_pick -> dir), the spot beside the opponent ((x, z) at 0x8014E170 per
//   side, negated face down, turned by its facing), the facing to turn to (A_SIDE_ANGLES per side + the
//   opponent's facing, + 2048 face down), ground_approach_plan.
// - Step 2: place_action_flags 0x01 (pose_flags 0x100 unless 0x08), bounds (keep_in_bounds_pair_c 4.0); walks and
//   turns (113); both done -> 5999 (unless pose_flags 0x08) and step 3.
// - Step 3: at the animation's end (or at once under pose_flags 0x08) a face-down opponent gets 6189 +
//   2 * dir and state_flags 0x01, else wrestler_set_step 5.
// - Step 4: at the end, wrestler_set_step -1.
// - Step 5: state_flags 0x02 on the opponent, 6087 + 10 * dir.
// - Step 6: keep_in_bounds_pair 4.0; on the animation's last frame state_flags 0x04 on the opponent.
void state_45_cover_from_standing_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    switch (w->state_step) {
    case 0: {
        s32 anim;
        if (w->pose_flags & pose_flags::FromCrouch) {
            anim = 6004;
        } else {
            w->place_action_flags |= place_action_flags::Busy;
            w->pose_flags |= pose_flags::HeadLook;
            anim = anim_pick(ctx, 0, 0);
        }
        wrestler_set_anim(w, anim, 3);
        break;
    }
    case 1: {
        s32 side = cover_side_pick(o, mem_s32(ctx + 0x38));  // ctx +0x38: the facing to the opponent
        w->dir = (s16)side;
        Vec3 offset, target;
        offset.x = mem_f32(0x8014E170 + 8 * (s32)(s16)side);  // per side (x, z); No Mercy's 0x80146330
        offset.y = 0.0f;  // the original never writes it (stack); point_at_offset reads only x / z
        offset.z = mem_f32(0x8014E174 + 8 * (s32)w->dir);
        target.y = 0.0f;  // the original never writes it (stack); point_at_offset, ground_approach_plan and vec_xz_offset read only x / z
        w->lockup_facing = angle_add(mem_s32(A_SIDE_ANGLES + 4 * (s32)w->dir), o->facing);  // angle_add
        if (o->pose_flags & pose_flags::FaceDown) {  // face down
            offset.x = -offset.x;
            offset.z = -offset.z;
            w->lockup_facing = angle_add(w->lockup_facing, 2048);
        }
        point_at_offset(&o->pos, &offset, o->facing, &target);
        ground_approach_plan(ctx, &target, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 2: {
        u16 flags = w->pose_flags;
        w->place_action_flags |= place_action_flags::Busy;
        if (!(flags & pose_flags::FromCrouch))
            w->pose_flags = flags | pose_flags::HeadLook;
        keep_in_bounds_pair_c(w, o, 4.0f, &w->approach_pts[0].x, 0xFFFFE);
        s32 planned = ground_approach_plan(ctx, nullptr, 1);
        s16 done = (s16)(planned + (s8)wrestler_turn_toward(w, w->lockup_facing, 113, 0));
        if (done != 2)
            return;
        if (!(w->pose_flags & pose_flags::FromCrouch))
            wrestler_set_anim(w, 5999, 2);
        break;
    }
    case 3:
        if (w->anim_frames_left > 0 && !(w->pose_flags & pose_flags::FromCrouch))
            return;
        if (o->pose_flags & pose_flags::FaceDown) {  // face down
            wrestler_set_anim(w, (s16)(2 * (s32)w->dir + 6189), 0);
            o->state_flags |= 0x1;
            break;
        }
        wrestler_set_step(w, 5);
        return;
    case 4:
        if (w->anim_frames_left <= 0)
            wrestler_set_step(w, -1);
        return;
    case 5:
        o->state_flags |= 0x2;
        wrestler_set_anim(w, (s16)(10 * (s32)w->dir + 6087), 0);
        break;
    case 6:
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        if (w->anim_frames_left == 1)
            o->state_flags |= 0x4;
        return;
    default:
        return;
    }
    w->state_step++;
}

// N64 0x80121714: the lying wrestler being covered from standing (the body of state 0x46, which passes the
// context block 0x801588F0); place_action_flags 0x201 (busy, down) every frame.
// No Mercy: state_43_pin_start (0x80113308). No move_table_break in step 4; the pair goes into 0x47 / 0x48
// (wrestler_pair_set_state_move); action_flags 0x09 is place_action_flags 0x201 here.
// - Step 0: lying_anim_settle (No Mercy's lying_anim_settle), then step 1.
// - Step 1: state_flags 0x02 (the cover starts) -> step 3; 0x01 (being turned over) plays the attacker's
//   animation + 1 (mode 6).
// - Step 2: at its end pose_lying_set_flags, anim_end_apply and wrestler_set_step -1.
// - Step 3: once the cover starts (0x02) plays the attacker's animation + 1 (mode 1 when it was turned over
//   first, 0x01, else 6).
// - Step 4: keep_in_bounds_pair; state_flags 0x04 pairs the attacker into 0x47 and itself into 0x48.
void state_46_pin_start_defender_body(u32 ctx) {
    (void)ctx;  // the context block: self +0x08, opponent +0x0C
    g_cur_wrestler->place_action_flags |= (place_action_flags::Busy | place_action_flags::Down);
    switch (g_cur_wrestler->state_step) {
    case 0:
        lying_anim_settle(g_cur_wrestler);  // No Mercy's lying_anim_settle
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 1: {
        Wrestler *w = g_cur_wrestler;
        u16 flags = w->state_flags;
        if (flags & 0x2) {  // the cover starts
            wrestler_set_step(w, 3);
            return;
        }
        if (!(flags & 0x1))  // not being turned over either
            return;
        wrestler_set_anim(w, (s16)(g_cur_opponent->anim_id + 1), 6);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 2:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        pose_lying_set_flags(g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_step(g_cur_wrestler, -1);
        return;
    case 3: {
        Wrestler *w = g_cur_wrestler;
        u16 flags = w->state_flags;
        if (!(flags & 0x2))
            return;
        s32 mode = (flags & 0x1) ? 1 : 6;
        wrestler_set_anim(w, (s16)(g_cur_opponent->anim_id + 1), mode);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 4:
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0xFFFFE);
        if (g_cur_wrestler->state_flags & 0x4)
            wrestler_pair_set_state_move(g_cur_opponent, state::PinAttacker, g_cur_wrestler, state::PinDefender);
        return;
    default:
        return;
    }
}

// N64 0x80121880: holding a pin (the body of states 0x47 and 0x4D, passed the context block 0x801588F0).
// No Mercy: state_44_pin_attacker (0x80113474). Differences:
// - The hold bits are the byte +0x58 (0x05; No Mercy's action_flags 0x140).
// - Step 2 has no sound and no move_table_break and ends in wrestler_settle_pose when broken up (0x10),
//   else settle (0x33).
// - Step 3 does not zero the delta's y, has no move_table_break and no fall_move write, reads the move
//   record's flag at +0x1C, and plays 6099 / 6129 (No Mercy 12268 / 12298).
// Steps:
// - Step 0: in 0x47 the animation + 2 (mode 0); else wrestler_start_move (No Mercy's wrestler_start_move) with
//   the pin move 292 + the move's pin variant (A_MOVE_FOLLOWUP by slot and move) and its style animation
//   (mode 1). Then step 1.
// - Step 1: +0x58 |= 0x05; after the first frame (state_flags 0x80) a lost fall (the defender's end_flags
//   0x01 without 0x02) ends the count (state_flags = 0x08, the defender's 0); with no outcome yet (0x1F)
//   R pressed or match_play_stopped lets go (0x01; the defender gets 0x40). state_flags |= 0x80.
// - Step 1, when the animation ends or bits 0x13 are set and there is an outcome: state_flags 0x20 and the
//   end animation, + 6 broken up (0x10), + 4 counted (0x08), + 2 otherwise (the animation + n in 0x47,
//   else the style), mode 6, step 2.
// - Step 2: at its end anim_end_apply, unpair, then wrestler_settle_pose (broken up) or settle (0x33).
// - Step 3 (the diver; its dive ends in a pin): follows the defender's joint 0 (vec_sub, wrestler_translate_xz); at its
//   end anim_end_apply, faces back for a move with record flag 0x100000, picks the side (dir 3 / 1) and plays
//   6129 / 6099 into step 1.
void state_47_pin_attacker_body(u32 ctx) {
    (void)ctx;  // the context block: self +0x08, opponent +0x0C, pressed +0x1E
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 1)
        goto hold;
    if (step < 2) {
        if (step != 0)
            return;
        if (w->state == state::PinAttacker) {
            wrestler_set_anim(w, (s16)(w->anim_id + 2), 0);
        } else {
            s8 slot = (s8)w->move_slot;
            u8 variant = mem_u8(A_MOVE_FOLLOWUP + 548 * slot + w->move_num);  // the move's pin variant
            wrestler_start_move(w, slot, variant + 292);  // No Mercy's wrestler_start_move
            wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 1);
        }
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        goto hold;
    }
    if (step == 2) {
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_unpair(g_cur_wrestler);
        if (g_cur_wrestler->state_flags & state_flags::BrokenUp)  // broken up
            wrestler_settle_pose(g_cur_wrestler);       // No Mercy's wrestler_settle_pose
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    }
    if (step == 3) {
        Vec3 delta;
        vec_sub((Vec3 *)&w->joints[0], (Vec3 *)&g_cur_opponent->joints[0], &delta);  // delta = theirs - ours
        wrestler_translate_xz(g_cur_wrestler, &delta);                              // No Mercy's wrestler_translate
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        if (mem_u32(w->move + 0x1C) & 0x100000)  // the move record's flags
            g_cur_wrestler->facing = angle_add(w->facing, 2048);
        g_cur_wrestler->dir = (angle_diff(g_cur_opponent->facing, g_cur_wrestler->facing) >= 0) ? 3 : 1;
        // ? the original leaves the animation register unset for a dir other than 1 / 3 (never: just set)
        s32 anim = (g_cur_wrestler->dir == 1) ? 6099 : 6129;
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 1);
        wrestler_set_step(g_cur_wrestler, 1);
    }
    return;
hold:
    g_cur_wrestler->hold_flags |= (hold_flags::Holding | hold_flags::BreakUpTarget);
    w = g_cur_wrestler;
    if (w->state_flags & state_flags::PinStarted) {  // past the first frame
        u16 defender_end = g_cur_opponent->end_flags;
        if ((defender_end & end_flags::Out) && !(defender_end & end_flags::OutSettled)) {  // the defender lost the fall
            w->state_flags = state_flags::Defeated;
            g_cur_opponent->state_flags = 0;
        }
        if (!(g_cur_wrestler->state_flags & state_flags::Outcome) &&
            ((g_cur_pressed & btn::R) || (u8)match_play_stopped() != 0)) {  // No Mercy's match_play_stopped
            g_cur_wrestler->state_flags |= state_flags::LetGo;
            g_cur_opponent->state_flags |= state_flags::Released;
        }
    }
    g_cur_wrestler->state_flags |= state_flags::PinStarted;
    w = g_cur_wrestler;
    if (w->anim_frames_left > 0 &&
        !(w->state_flags & (state_flags::LetGo | state_flags::Escaped | state_flags::BrokenUp)))
        return;
    if (!(w->state_flags & state_flags::Outcome))
        return;
    w->state_flags |= state_flags::Ending;
    {
        u16 flags = g_cur_wrestler->state_flags;
        s32 end_offset;
        if (flags & state_flags::BrokenUp)       // broken up
            end_offset = 6;
        else if (flags & state_flags::Defeated)   // counted
            end_offset = 4;
        else
            end_offset = 2;
        s32 anim;
        if (g_cur_wrestler->state == state::PinAttacker)
            anim = end_offset + (u16)g_cur_wrestler->anim_id;
        else
            anim = move_anim_id(g_cur_wrestler, (s16)end_offset);
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 6);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
}

// N64 0x80121C28: being pinned (the body of states 0x48 and 0x4E, passed the context block 0x801588F0; 0x4E is
// the pin a move ends in).
// No Mercy: state_45_pin_defender (0x80113860). Differences:
// - The escape time: 5 without rule 0x20; under it escape_time (No Mercy's escape_time) only for a legal
//   pin in a counted place (in the ring, or on the floor with rule 0x100), else 30; the pin count (+0x1E)
//   counts the pins tried there.
// - The kick-out is wrestler_set_generic_move 19 + apply_damage(self, self, attacker).
// - The hold's damage every 31st frame is apply_damage(attacker, attacker, self) with an s16 tick
//   (0x801589C0).
// - The rope break has no guest-referee form.
// - A kick-out (attacker's 0x02 with the end bit) counts +0x20.
// - Step 2 has no rule-0x80000 branch and no move_table_break; step 3 plays 6579 with damage from rec_c
//   (no x1.25, no busy bits); step 4 does not set scratch_flags.
// Steps:
// - Step 0: +0x58 |= 0x06; in 0x48 the attacker's animation + 1 and +0x74 = -1, else the attacker's style
//   1 (mode 1); the hold tick 0; the escape time (at least 15 under rule 0x20); the mash count reset.
// - Step 1: +0x58 |= 0x06; mashing (1 / 3 / 4: one, two, three frames off) and the count down; past it,
//   held at 0 while stick_pushed is set, else the kick-out (the attacker's state_flags 0x02).
// - Step 1, in 0x4E: the hold damage.
// - Step 1, the rope break: bounds hit and no outcome, rule 0x02, not on the floor: the attacker's 0x04,
//   and hud_rope_break_message (the HUD message) for a legal pair.
// - Step 1, then: an outcome clears pose_flags 0x400. The attacker's end bit (0x20) starts the end animation
//   (+ 7 / + 5 / + 3 by 0x10 / 0x08; in 0x48 the attacker's + 1), mode 6, step 2.
// - Step 2: at its end anim_end_apply; wrestler_settle_pose when the fall was lost (end_flags 0x01), or in 0x4E
//   on the floor (0x20), after a move with record flag 0x04 or when let go (0x40); else pose_flags 0x10 and
//   settle (0x33).
// - Step 3 (landed on by a dive that ends in a pin): 6579 and the damage from the diver (rec_c), step 4.
// - Step 4: turns a quarter from the attacker's facing (22 a frame), then back to step 0 unless the
//   attacker is in its step 3.
void state_48_pin_defender_body(u32 ctx) {
    (void)ctx;  // the context block: slot +0x00, self +0x08, opponent +0x0C, rec_c +0x14, pressed +0x1E, stick_pushed +0x24
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    u32 bounds = state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0: {
        w->hold_flags |= (hold_flags::Held | hold_flags::BreakUpTarget);
        s32 anim;
        if (w->state == state::PinDefender) {
            w->fall_move = -1;  // No Mercy's fall_move
            anim = (u16)o->anim_id + 1;
        } else {
            anim = move_anim_id(o, 1);
        }
        wrestler_set_anim(w, (s16)anim, 1);
        u32 rules = g_match_rules;
        mem_w16(0x801589C0 + 2 * g_cur_slot, 0);  // the slot's hold-damage tick (No Mercy's A_PIN_HOLD_TICK)
        if (!(rules & match_rules::Pin)) {
            w->escape = 5;
        } else {
            bool legal = false;
            if (!(w->place_action_flags & place_action_flags::OnFloor) || (rules & match_rules::FallsCountAnywhere)) {  // in the ring, or falls count anywhere
                w->pin_count = (s16)((u16)w->pin_count + 1);  // pins tried (No Mercy's pin_count)
                w->escape = escape_time(w, o, 1);             // No Mercy's escape_time
                if (w->role_flags & o->role_flags & role_flags::Legal) {  // both legal
                    w->pose_flags |= pose_flags::PinCount;
                    legal = true;
                }
            }
            if (!legal)
                w->escape = 30;
            if (w->escape < 15)
                w->escape = 15;
        }
        mash_count(w, 0, 0);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    }
    case 1: {
        w->hold_flags |= (hold_flags::Held | hold_flags::BreakUpTarget);
        s16 mash = (s16)mash_count(w, g_cur_pressed, 1);
        if (mash != 0) {
            if (mash == 1)
                w->escape = (s16)(w->escape - 1);
            if (mash == 3)
                w->escape = (s16)(w->escape - 2);
            if (mash == 4)
                w->escape = (s16)(w->escape - 3);
        }
        w->escape = (s16)(w->escape - 1);
        if (w->escape < 0) {
            if ((s16)g_cur_stick_pushed != 0)  // ctx +0x24, read with lh: stay down
                w->escape = 0;
            if (w->escape < 0) {
                u16 attacker_flags = o->state_flags;
                if (!(attacker_flags & state_flags::Outcome)) {
                    o->state_flags = (u16)(attacker_flags | state_flags::Escaped);  // kicked out
                    wrestler_set_generic_move(w, 19);                   // No Mercy's wrestler_set_generic_move
                    apply_damage(w, w, o);
                }
            }
        }
        if (w->state == state::PinFromMoveDefender) {  // the pin a move ends in: damage every 31st frame
            u32 tick_addr = 0x801589C0 + 2 * g_cur_slot;
            mem_w16(tick_addr, (u16)(mem_u16(tick_addr) + 1));
            if (!(mem_s16(0x801589C0 + 2 * g_cur_slot) < 31)) {
                apply_damage(o, o, w);
                mem_w16(0x801589C0 + 2 * g_cur_slot, 0);
            }
        }
        if (bounds != 0) {
            u16 attacker_flags = o->state_flags;
            if (!(attacker_flags & state_flags::Outcome) && (g_match_rules & match_rules::RopeBreak) &&
                !(w->place_action_flags & place_action_flags::OnFloor)) {  // rope break, not on the floor
                o->state_flags = (u16)(attacker_flags | state_flags::RopeBreak);
                if (w->role_flags & o->role_flags & role_flags::Legal)
                    hud_rope_break_message();  // the HUD message (No Mercy's hud_rope_break_message)
            }
        }
        if (o->state_flags & state_flags::Outcome)
            w->pose_flags &= (u16)~pose_flags::PinCount;
        u16 attacker_flags = o->state_flags;
        if (!(attacker_flags & state_flags::Ending))
            return;
        u32 rules = g_match_rules;
        if ((rules & match_rules::Pin) && (attacker_flags & state_flags::Escaped)) {  // kicked out of a counted pin
            u16 place = w->place_action_flags;
            if ((place & place_action_flags::InRing) || ((place & place_action_flags::OnFloor) && (rules & match_rules::FallsCountAnywhere)))
                w->kickout_count = (s16)((u16)w->kickout_count + 1);  // kick-outs
        }
        s32 anim;
        if (w->state == state::PinDefender) {
            anim = (u16)o->anim_id + 1;
        } else {
            u16 end_bits = o->state_flags;
            s32 end_offset;
            if (end_bits & state_flags::BrokenUp)
                end_offset = 7;
            else if (end_bits & state_flags::Defeated)
                end_offset = 5;
            else
                end_offset = 3;
            anim = move_anim_id(o, (s16)end_offset);
        }
        wrestler_set_anim(w, (s16)anim, 6);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        bool settle_pose;
        if (w->state == state::PinDefender)
            settle_pose = (w->end_flags & end_flags::Out) != 0;
        else
            settle_pose = (w->place_action_flags & place_action_flags::OnFloor) || (mem_u32(o->move + 0x1C) & 0x4) ||
                          (w->state_flags & state_flags::Released) || (w->end_flags & end_flags::Out);
        if (settle_pose) {
            wrestler_settle_pose(w);  // No Mercy's wrestler_settle_pose
            return;
        }
        w->pose_flags |= pose_flags::SettleGetUp;
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    }
    case 3:
        wrestler_set_anim(w, 6579, 1);
        apply_damage(g_cur_rec_c, g_cur_rec_c, w);  // ctx +0x14: the diver
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 4: {
        s32 angle_off = angle_diff(w->facing, o->facing);
        s32 target_facing = angle_add(o->facing, angle_off < 0 ? -1024 : 1024);
        wrestler_turn_toward(w, target_facing, 22, 0);
        if (w->anim_frames_left > 0)
            return;
        if (o->state_step == 3)
            return;
        wrestler_set_step(w, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x8012BAD0: knocked over the top rope (the body of state 0x7B, passed the context block 0x801588F0).
// No Mercy: state_70_over_ropes (0x8011E2F0). Differences:
// - No cage-escape branch.
// - The place bits are place_action_flags 0x08 (in the ring) / 0x10 (apron) / 0x20 (floor), cleared one at a time.
// - The side's angle comes from 0x8014E600.
// - From the ring the 20% roll comes before pair_scripted_place.
// - Animations 6582-6585 (No Mercy 12908-12911), 5976 / 5978 / 5979 / 5980 (12143-12146) and
//   5993 / 5994 (12162 / 12163).
// - From the apron the generic move 18 goes with settle (0x33) and the escape time in count_timer; the
//   floor moves are 33 / 34 / 17.
// - The damage is apply_damage(self, opponent, self); the lying test has no place check.
// Steps:
// - Step 0, off the apron (0x10): onto the floor, facing the side's angle, on the apron line; 6585 with
//   hit_flags 0x1000, 6582 with 0x400 or on side 0 within 140 of the middle, else 6583.
// - Step 0, from the ring: out of it; 20% to the floor (5976 / 5978 by hit_flags 0x200000) else onto the
//   apron (5979 / 5980), then pair_scripted_place. Mode 2, step 1.
// - Step 1: the falls off the apron slide (8.0, pose_flags 0x6000) from frame 22; the falls over the ropes
//   pair_slide_step and bounds by the side (768 / 3072, place_action_flags 0x08 for that while). At the end: on the
//   apron generic move 18, the damage, settle (0x33), the escape time and the mash count reset; on the
//   floor generic move 33 / 34 / 17 (6582 / 6583 / else), the damage, then below 25 health, when
//   down_count_allowed, the get-up at once (5993, 5994 face down, step 2), else wrestler_settle_pose.
// - Step 2: the slide, bounds, and at the end of the events (0x200) the escape time and mash count.
void state_7B_knocked_over_top_rope_body(u32 ctx) {
    s16 step = g_cur_wrestler->state_step;
    if (step == 1)
        goto falling;
    if (step < 2) {
        if (step != 0)
            return;
        s32 anim;
        Wrestler *w = g_cur_wrestler;
        u16 place = w->place_action_flags;
        if (place & place_action_flags::OnApron) {  // on the apron: down to the floor
            w->place_action_flags = place & (u16)~place_action_flags::OnApron;
            g_cur_wrestler->place_action_flags |= place_action_flags::OnFloor;
            w = g_cur_wrestler;
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * w->ring_zone);  // the side's angle (into the ring)
            apron_line_pos(g_cur_wrestler, &g_cur_wrestler->pos);
            w = g_cur_wrestler;
            u32 hit_bits = w->hit_flags;
            if (hit_bits & hit_flags::OffApronByFloorStrike) {
                anim = 6585;
            } else if (hit_bits & hit_flags::OffApron) {
                anim = 6582;
            } else {
                anim = 6583;
                if (w->ring_zone == 0) {
                    f64 x = (f64)w->pos.x;
                    if (-140.0 < x && x < 140.0)
                        anim = 6582;
                }
            }
        } else {  // from the ring
            w->place_action_flags = place & (u16)~place_action_flags::InRing;
            if ((u8)chance_check(200)) {
                g_cur_wrestler->place_action_flags |= place_action_flags::OnFloor;  // out to the floor
                anim = (g_cur_wrestler->hit_flags & hit_flags::FromBehind) ? 0x1758 : 0x175A;  // 5976 / 5978
            } else {
                g_cur_wrestler->place_action_flags |= place_action_flags::OnApron;  // onto the apron
                anim = (g_cur_wrestler->hit_flags & hit_flags::FromBehind) ? 5979 : 5980;
            }
            pair_scripted_place(g_cur_wrestler, nullptr, 0);
        }
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 2);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    if (step == 2) {
        g_cur_wrestler->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        wrestler_slide(g_cur_wrestler, 8.0f);
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
        if (!(u8)move_event(ctx, 512))
            return;
        goto escape_time;
    }
    return;

falling: {
    Wrestler *w = g_cur_wrestler;
    s16 anim = w->anim_id;
    bool over_ropes = false, off_apron = false;
    if (anim < 5981) {
        if (anim >= 5978 || anim == 5976)
            over_ropes = true;
    } else if (anim >= 6582 && (anim < 6584 || anim == 6585)) {
        off_apron = true;
    }
    if (off_apron) {
        if (w->anim_frame >= 22) {
            w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
            wrestler_slide(g_cur_wrestler, 8.0f);
            keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
        }
    } else if (over_ropes) {
        pair_slide_step(w, nullptr);
        w = g_cur_wrestler;
        s32 bounds_sides = (w->dir & 0x1) ? 3072 : 768;
        w->place_action_flags |= place_action_flags::InRing;
        keep_in_bounds_self(g_cur_wrestler, 2.0f, bounds_sides, 0xFFFFE);
        g_cur_wrestler->place_action_flags &= (u16)~place_action_flags::InRing;
    }
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    anim_end_apply(g_cur_wrestler);
    w = g_cur_wrestler;
    if (w->place_action_flags & place_action_flags::OnApron) {  // landed on the apron
        wrestler_set_generic_move(w, 18);  // No Mercy's wrestler_set_generic_move
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        goto escape_time;
    }
    s32 generic_move;
    if (w->anim_id == 6582)
        generic_move = 33;
    else if (w->anim_id == 6583)
        generic_move = 34;
    else
        generic_move = 17;
    wrestler_set_generic_move(g_cur_wrestler, generic_move);
    apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
    if ((s16)wrestler_health_eff(g_cur_wrestler) < 25 &&(u8)down_count_allowed(g_cur_wrestler)) {
        pose_lying_set_flags(g_cur_wrestler);
        s32 lying_anim = (g_cur_wrestler->pose_flags & pose_flags::FaceDown) ? 5994 : 5993;  // face down / up
        wrestler_set_anim(g_cur_wrestler, (s16)lying_anim, 1);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    wrestler_settle_pose(g_cur_wrestler);  // No Mercy's wrestler_settle_pose
    return;
}

escape_time:
    g_cur_wrestler->count_timer = (u16)escape_time(g_cur_wrestler, g_cur_opponent, 0);  // No Mercy's escape_time
    mash_count(g_cur_wrestler, 0, 0);
}

// N64 0x8013934C: keep_in_bounds for a wrestler walking an approach curve: pts3 are its three control
// points (16 bytes apart; the callers pass the record's +0x3BC), moved with it. Returns keep_in_bounds'
// result.
// No Mercy: keep_in_bounds_pair_c (0x8012CA34). No difference found.
u32 keep_in_bounds_pair_c(Wrestler *w, Wrestler *other, f32 scale, f32 *pts3, u32 joints) {
    // The original passes pts3 straight on as keep_in_bounds' sixth argument (a host pointer here).
    return keep_in_bounds(w, other, nullptr, scale, nullptr, pts3, 0, 0, joints, 1);
}

// N64 0x8013E570: the walk to a spot beside a lying opponent as a quadratic curve through three control
// points in the record (+0x3BC, +0x3CC, +0x3DC: A, B, C), with the curve parameter t (+0x40C) and its step
// (+0x410). ctx is the context block (self +0x08, opponent +0x0C).
// No Mercy: ground_approach_plan (0x80132374). The control points are 16 bytes apart and their y is never
// written (No Mercy sets it to the walker's height); the turn-factor table is 0x8014EEA4.
// - Planning (`advance` 0): with the opponent at O, the walker at W and the spot at T, B lies at the mean
//   of |OW| and |OT| from O along the angle half-way between them; A at |BW| beyond W along B -> W, C at
//   |BT| beyond T along B -> T. The step per frame is 1 / ((|BW| + |BT|) * the factor by the turn (per
//   113) / 6); t = 0; returns the frame count.
// - Advancing (`advance` 1): the walker to (1-t)^2/2 A + ((1-t) t + 1/2) B + t^2/2 C (x and z), then t
//   steps; returns 1 once t has reached 1.
s32 ground_approach_plan(u32 ctx, const Vec3 *target, s32 advance) {
    (void)ctx;  // the context block: self +0x08, opponent +0x0C
    if ((s16)advance == 0) {
        f32 rec[4];  // vec_xz_offset's record: dx, xz distance, dz, angle (an s32 in the fourth word)
        s32 angle;
        vec_xz_offset(&g_cur_opponent->pos, &g_cur_wrestler->pos, rec);
        f32 walker_dist = rec[1];
        s32 walker_angle;
        std::memcpy(&walker_angle, &rec[3], 4);
        vec_xz_offset(&g_cur_opponent->pos, target, rec);
        Vec3 offset;  // only x and z are read by point_at_offset
        offset.y = rec[1];
        offset.z = (f32)((f64)(walker_dist + rec[1]) * 0.5);
        offset.x = 0.0f;
        s32 target_angle;
        std::memcpy(&target_angle, &rec[3], 4);
        s32 half_turn = angle_diff(walker_angle, target_angle) / 2;  // No Mercy's angle_diff
        point_at_offset(&g_cur_opponent->pos, &offset, angle_add(target_angle, half_turn),
                        (Vec3 *)&g_cur_wrestler->approach_pts[1]);  // B
        vec_xz_offset((Vec3 *)&g_cur_wrestler->approach_pts[1], &g_cur_wrestler->pos, rec);
        f32 path_length = rec[1];
        std::memcpy(&angle, &rec[3], 4);
        s32 back_angle = angle_add(angle, 2048);  // No Mercy's angle_add
        offset.x = 0.0f;
        offset.z = rec[1];
        point_at_offset(&g_cur_wrestler->pos, &offset, angle, (Vec3 *)&g_cur_wrestler->approach_pts[0]);  // A
        vec_xz_offset((Vec3 *)&g_cur_wrestler->approach_pts[1], target, rec);
        path_length = path_length + rec[1];
        std::memcpy(&angle, &rec[3], 4);
        s32 turn_band = abs_i(angle_diff(back_angle, angle)) / 113;
        offset.x = 0.0f;
        offset.z = rec[1];
        point_at_offset(target, &offset, angle, (Vec3 *)&g_cur_wrestler->approach_pts[2]);  // C
        f32 factor = mem_f32(0x8014EEA4 + 4 * (s16)turn_band);  // the turn factor table (0.95, ...)
        f32 duration = (f32)((f64)(path_length * factor) * 0.16666666666666666);
        f64 duration_d = (f64)duration;
        g_cur_wrestler->approach_dt = (f32)(1.0 / duration_d);  // the step of t (No Mercy's approach_dt)
        s32 frames = (s32)(duration_d + 1.0);
        g_cur_wrestler->approach_t = 0.0f;
        return (s16)frames;
    }
    Wrestler *w = g_cur_wrestler;
    if (1.0 <= (f64)w->approach_t)
        w->approach_t = 1.0f;
    f64 t = (f64)g_cur_wrestler->approach_t;
    f32 weight_a = (f32)((1.0 - t) * (1.0 - t) * 0.5);
    t = (f64)g_cur_wrestler->approach_t;
    f32 weight_b = (f32)((1.0 - t) * t + 0.5);
    f32 weight_c = (f32)((f64)(g_cur_wrestler->approach_t * g_cur_wrestler->approach_t) * 0.5);
    w = g_cur_wrestler;
    const Vec3 &pa = *(Vec3 *)&w->approach_pts[0];
    const Vec3 &pb = *(Vec3 *)&w->approach_pts[1];
    const Vec3 &pc = *(Vec3 *)&w->approach_pts[2];
    w->pos.x = weight_a * pa.x + weight_b * pb.x + weight_c * pc.x;
    w->pos.z = weight_a * pa.z + weight_b * pb.z + weight_c * pc.z;
    w = g_cur_wrestler;
    f32 t_now = w->approach_t;
    if (1.0 <= (f64)t_now)
        return 1;
    w->approach_t = t_now + w->approach_dt;
    return 0;
}

// N64 0x8013EE44: the mash counter, per slot (s16 arrays: presses 0x80166CE0, raw presses 0x80166CE8,
// the cooldown 0x80166CF0).
// No Mercy: mash_count (0x80132C30). Differences:
// - The arrays are s16 (No Mercy s32).
// - The referee count is read from the slot's 6-byte record at 0x8016F090 (+2 the count, +4 its clock).
// - In the pin a referee count outside 0-2 leaves the threshold unset (No Mercy: 4).
// Ops:
// - op 0: resets (cooldown 2).
// - op 1: below cooldown 2 counts the cooldown up; else a press of A / B / L / R resets the cooldown and
//   counts toward a threshold by state (8 in 0x4A; in the pin 0x48 / 0x4E by the referee's count: 2 at 0,
//   1 at 1, at 2 every press, -1 once its clock is 16 or more; else 4): 2 below it, else the count is reset
//   and 3 (threshold 0), 4 (-1) or 1.
// - op 2: counts a raw press (returns 2 on one); op 3: returns the raw count.
s32 mash_count(Wrestler *w, u16 pressed, s32 op) {
    s32 slot = (s8)w->slot;
    s16 request = (s16)op;
    if (request == 1) {
        u32 cooldown_at = 0x80166CF0 + 2 * slot;
        s16 cooldown = mem_s16(cooldown_at);
        if (cooldown < 2) {
            mem_w16(cooldown_at, (u16)(cooldown + 1));
            return 0;
        }
        if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))
            return 0;
        mem_w16(cooldown_at, 0);
        mem_w16(0x80166CE0 + 2 * slot, (u16)(mem_u16(0x80166CE0 + 2 * slot) + 1));
        s16 cur_state = w->state;
        s32 limit;
        if (cur_state == state::GroundGrappleDefender) {
            limit = 8;
        } else if (cur_state == state::PinDefender || cur_state == state::PinFromMoveDefender) {
            s16 ref_count = mem_s16((A_PIN_COUNTS + 0x2) + 6 * slot);  // the referee's count
            if (ref_count == 1)
                limit = 1;
            else if (ref_count == 0)
                limit = 2;
            else if (ref_count == 2)
                limit = (mem_s16((A_PIN_COUNTS + 0x4) + 6 * slot) < 16) ? 0 : -1;  // the count's clock
            else
                // ? the original leaves the threshold register (t0) unset here: whatever the caller left
                WM_UNDECOMPILED("mash_count: referee count outside 0-2 leaves the threshold unset");
        } else {
            limit = 4;
        }
        s16 threshold = (s16)limit;
        if (mem_s16(0x80166CE0 + 2 * slot) < threshold)
            return 2;
        mem_w16(0x80166CE0 + 2 * slot, 0);
        if (threshold == 0)
            return 3;
        if (threshold == -1)
            return 4;
        return 1;
    }
    if (request < 2) {
        if (request != 0)
            return 0;
        mem_w16(0x80166CE0 + 2 * slot, 0);
        mem_w16(0x80166CE8 + 2 * slot, 0);
        mem_w16(0x80166CF0 + 2 * slot, 2);
        return 0;
    }
    if (request == 2) {
        if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))
            return 0;
        mem_w16(0x80166CE8 + 2 * slot, (u16)(mem_u16(0x80166CE8 + 2 * slot) + 1));
        return 2;
    }
    if (request == 3)
        return mem_s16(0x80166CE8 + 2 * slot);
    return 0;
}

// N64 0x8013F15C: the escape count of one held down: a frame off (two with a mash step), 3 times in 4 the
// frame back. Returns 1 once it is out, unless `stay` (the stay-down input) holds it at 0.
// No Mercy: recover_tick_ground (0x80132E7C). recover_tick is inlined here (No Mercy calls it); in both only a
// mash result 1 takes the extra frame.
s32 recover_tick_ground(Wrestler *w, u16 pressed, s32 stay) {
    w->escape = (s16)(w->escape - 1);
    if ((s16)mash_count(w, pressed, 1) == 1)
        w->escape = (s16)(w->escape - 1);
    if ((u8)chance_check(750))
        w->escape = (s16)(w->escape + 1);
    if (w->escape > 0)
        return 0;
    if ((s8)stay != 0) {
        w->escape = 0;
        return 0;
    }
    return 1;
}

// N64 0x8013FDF0: picking a downed opponent up (the body of state 0x3B, passed the context block 0x801588F0;
// paired with 0x3C).
// No Mercy: state_38_pickup_attacker (0x80133CC0). Differences:
// - The approach spot's y is not set.
// - The rows are 0x8014EF10 (10 bytes) / 0x8014EF38 (6 bytes, one sitting: place_action_flags 0x400).
// - The rear grapple is 5775 (No Mercy 11909).
// - The reversal ends in wrestler_settle_pose, else settle (0x33).
// Steps:
// - Step 0: place_action_flags 0x01, pose_flags 0x100, anim_pick's walk over (mode 3).
// - Step 1, the plan: to the side of it the wrestler already is on (by the angle to it, ctx +0x38: 80 out;
//   z 9, 0 for one sitting, -9 face down and not sitting, 9 face down and sitting), facing a quarter turn in
//   from it; pickup_anims the row (row = side, + 2 face down).
// - Step 2: place_action_flags 0x01, pose_flags 0x100; walks there (keep_in_bounds_pair_c, ground_approach_plan, turn
//   56 a frame) and, both done, starts the first animation (mode 2; state_flags 0x01; one sitting skips to
//   step 4 with state_flags 0x08).
// - Step 3: at its end with R held goes on; otherwise step 7 (state_flags 0x04) with the row's let-go.
// - Step 4: at its end, with state_flags 0x02 (and face down 0x10) the one after the next, else the next.
// - Step 5: at its end anim_end_apply; 0x10 into the rear grapple (5775) and step 6; else wrestler_settle_pose
//   (0x02) or settle, and unpaired.
// - Step 6: the opponent's style 1. Step 7: bounds and the events.
void state_3B_pick_up_downed_opponent_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    s32 anim;
    s32 mode;
    switch (w->state_step) {
    case 0:
        w->place_action_flags |= place_action_flags::Busy;
        w->pose_flags |= pose_flags::HeadLook;
        anim = anim_pick(ctx, 0, 0);
        mode = 3;
        goto set_anim_next;
    case 1: {
        Vec3 offset;  // only x and z are read
        Vec3 target;  // ? y is not written by the original (nor read by ground_approach_plan)
        offset.y = 0.0f;
        target.y = 0.0f;
        s32 turn;
        s32 row;
        if (angle_diff(o->facing, mem_s32(ctx + 0x38)) >= 0) {  // ctx +0x38: the angle to the opponent
            offset.x = 80.0f;
            turn = -1024;
            row = 1;
        } else {
            offset.x = -80.0f;
            turn = 1024;
            row = 0;
        }
        if (o->pose_flags & pose_flags::FaceDown) {  // face down
            row += 2;
            offset.z = (o->place_action_flags & place_action_flags::Sitting) ? 9.0f : -9.0f;  // sitting
        } else {
            offset.z = (o->place_action_flags & place_action_flags::Sitting) ? 0.0f : 9.0f;
        }
        point_at_offset(&o->point_120, &offset, o->facing, &target);
        ground_approach_plan(ctx, &target, 0);
        w->lockup_facing = angle_add(o->facing, turn);
        if (o->place_action_flags & place_action_flags::Sitting)  // one sitting
            w->pickup_anims = 0x8014EF38 + 6 * (s16)row;
        else
            w->pickup_anims = 0x8014EF10 + 10 * (s16)row;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    }
    case 2: {
        w->place_action_flags |= place_action_flags::Busy;
        w->pose_flags |= pose_flags::HeadLook;
        keep_in_bounds_pair_c(w, o, 2.0f, &g_cur_wrestler->approach_pts[0].x, 2);
        s32 arrived = ground_approach_plan(ctx, nullptr, 1);
        s16 both_done = (s16)(arrived + (s8)wrestler_turn_toward(w, w->lockup_facing, 56, 0));
        if (both_done != 2)
            return;
        if (o->place_action_flags & place_action_flags::Sitting) {  // one sitting: straight to the lift
            w->state_step = 4;
            w->state_flags |= 0x8;
        } else {
            w->state_step = (s16)(w->state_step + 1);
        }
        u32 anim_entry = w->pickup_anims;
        w->pickup_anims = anim_entry + 2;
        wrestler_set_anim(w, mem_s16(anim_entry), 2);
        w->state_flags |= 0x1;
        return;
    }
    case 3:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        if (g_cur_buttons & btn::R) {  // ctx +0x1C
            w->state_step = (s16)(w->state_step + 1);
        } else {
            w->state_step = 7;
            w->pickup_anims += 6;  // the let-go
            w->state_flags |= 0x4;
        }
        {
            u32 anim_entry = w->pickup_anims;
            w->pickup_anims = anim_entry + 2;
            wrestler_set_anim(w, mem_s16(anim_entry), 0);
        }
        return;
    case 4: {
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        u16 flags = w->state_flags;
        if (flags & 0x2) {
            if (o->pose_flags & pose_flags::FaceDown)  // face down
                w->state_flags = (u16)(flags | 0x10);
            w->pickup_anims += 2;
        }
        u32 anim_entry = w->pickup_anims;
        w->pickup_anims = anim_entry + 2;
        anim = mem_s16(anim_entry);
        mode = 0;
        goto set_anim_next;
    }
    case 5: {
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        u16 flags = w->state_flags;
        if (flags & 0x10) {
            anim = 5775;  // the rear grapple
            mode = 1;
            goto set_anim_next;
        }
        if (flags & 0x2)
            wrestler_settle_pose(w);  // No Mercy's wrestler_settle_pose
        else
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        wrestler_unpair(w);
        return;
    }
    case 6:
        wrestler_set_anim(w, (s16)move_anim_id(o, 1), 1);
        return;
    case 7:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
set_anim_next:
    wrestler_set_anim(w, (s16)anim, mode);
    w->state_step = (s16)(w->state_step + 1);
}

// N64 0x8014025C: state 0x3C, being picked up off the mat (paired with 0x3B).
// No Mercy: state_39_pickup_defender (0x80134114). Differences:
// - No finisher-mode test before the reversal roll (only role_flags 0x01).
// - The reversal is chance_roll kind 12 (No Mercy 11); otherwise the same steps.
// Steps:
// - Step 0: lying_anim_settle (0x8013C1E4).
// - Step 1 (+0x40 0x01): waits for the attacker's state_flags 0x01, then plays the animation one on from
//   the attacker's. Unless role_flags 0x01, with effective health below 129, chance_roll kind 12 is the
//   reversal (state_flags 0x02 on the attacker). The attacker's 0x08 goes to step 3.
// - Step 2: at its end the attacker's animation + 1 (step 6 on its let-go, 0x04).
// - Step 3: at its end the same; on the attacker's 0x10 the move 0x54 or, 750 in 1000 not, 0x55.
// - Step 4, at its end: on 0x10 the rear grapple hold 5776 with the attacker's facing; reversed the settle
//   0x33; else wrestler_settle_pose (the settle pose).
// - Step 5: own style 0, the pair goes to 0x6A / 0x6B (grapple_flags 0x880, 0x884 for move 85).
// - Step 6: at its end back to lying (0x34 step 1).
void state_3C_pick_up_downed_opponent_defender_body(u32 ctx) {
    (void)ctx;
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);  // No Mercy's lying_anim_settle
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1:
        w->place_action_flags |= place_action_flags::Busy;
        if (!(o->state_flags & 1))
            return;
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 6);
        if (!(w->role_flags & role_flags::RingsideAlly) && (s16)wrestler_health_eff(w) < 129 && (u8)chance_roll(w, nullptr, 12))
            o->state_flags |= 2;  // reversed
        if (o->state_flags & 8)
            w->state_step = 3;
        else
            w->state_step = w->state_step + 1;
        return;
    case 2:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 0);
        if (o->state_flags & 4)
            w->state_step = 6;
        else
            w->state_step = w->state_step + 1;
        return;
    case 3:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 0);
        if (o->state_flags & 0x10) {
            s32 move_id = (u8)chance_check(750) ? 0x54 : 0x55;
            wrestler_start_move(w, g_cur_slot, move_id);  // No Mercy's wrestler_start_move (ctx +0x00: the slot)
        }
        w->state_step = w->state_step + 1;
        return;
    case 4:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (o->state_flags & 0x10) {
            wrestler_set_anim(w, 5776, 1);
            w->facing = o->facing;
            w->state_step = w->state_step + 1;
            return;
        }
        if (o->state_flags & 2) {
            wrestler_set_state_now(w, state::SettleAfterAnimation);
            return;
        }
        wrestler_settle_pose(w);  // No Mercy's wrestler_settle_pose
        return;
    case 5:
        wrestler_set_anim(w, (s16)move_anim_id(w, 0), 1);
        wrestler_pair_set_state_move(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);
        w->grapple_flags = (grapple_flags::Rear | grapple_flags::Lockup);
        if (w->move_num == 85)
            w->grapple_flags = (grapple_flags::Strong | grapple_flags::Rear | grapple_flags::Lockup);
        o->grapple_flags = w->grapple_flags;
        return;
    case 6:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::LyingDown);
        w->state_step = 1;
        return;
    default:
        return;
    }
}

// N64 0x801418C0: state 0x49, a ground grapple on a downed opponent (0x4A). With pose_flags 0x08 (FromCrouch) it
// is crouched already.
// No Mercy: state_46_ground_grapple_approach (0x80136240). Differences:
// - Step 3 has no C-left hold test and no flip-over pair: a drag (ground_side 0x20) stores vec_xz_offset's
//   record from the opponent to this wrestler in the slot's 16-byte entry at 0x80166D10 and goes to step 6,
//   else step -1.
// - Step 4 calls stats_count_landed after the move.
// - Step 5 has no move_table_break and its event mask is 9216 (No Mercy 9344).
// - Step 1 sets no target y (the body point's y is kept).
// - Step 7 places the wrestler straight at the kept distance and angle from the opponent (point_at_offset
//   into pos) instead of translating by the difference, and keeps the 32-bit keep_in_bounds_pair result
//   at +0x88.
// Steps:
// - Step 0: the walk (anim_pick, mode 3; 6004 with pose_flags 0x08).
// - Step 1, the place: ground_side 0x02 if it lies face down, 0x01 at its head; 80 or 130 from it at
//   the head, 110, 140 or 150 at the legs (+0x40 0x400 sitting; ground_side 0x20 a drag); ground_approach_plan there.
// - Step 2: walks there, turning to the opponent; there, crouches (5999) unless pose_flags 0x08.
// - Step 3: a drag to step 6, else step -1, the move.
// - Step 4: ground_grapple_start (0x80142390): the answer (state_flags 0x02) or the move (0x01).
// - Step 5: follow, events 9216.
// - Step 6, the lift by an arm: 6157 (ground_side 0x01) or 6165, + 16 face down (0x02); then + 2.
// - Step 7, the drag: the d-pad turns the pair 14 a frame; releasing C-left, or it escaping (0x10), ends it
//   (state_flags 0x20) with animation + 4.
// - Step 8: the events.
void state_49_ground_grapple_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08 (reloaded from the context throughout)
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    // The slot's drag record, 16 bytes a slot at 0x80166D10: vec_xz_offset's dx, distance, dz, angle.
    u32 drag_keep = 0x80166D10 + 16u * (u32)(s32)g_cur_slot;
    switch (w->state_step) {
    case 0: {
        s16 anim = 6004;
        if (!(w->pose_flags & pose_flags::FromCrouch)) {  // not from the crouch
            w->place_action_flags |= place_action_flags::Busy;
            w->pose_flags |= pose_flags::HeadLook;
            anim = anim_pick(ctx, 0, 0);
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step = w->state_step + 1;
        return;
    }
    case 1: {
        if (o->pose_flags & pose_flags::FaceDown)  // face down
            w->ground_side |= 2;
        Vec3 point;  // sp+40: the body point, then the place to go to
        if (o->place_action_flags & place_action_flags::Sitting) {
            Body body;  // sp+88
            lying_body_axis(o, &body, 0);  // the lying body (No Mercy's lying_body_axis)
            point = body.center;  // the original copies 4 words (center and center_w); the fourth is not read
        } else {
            point = o->point_120;  // also copies the word at +0xB8, not read
        }
        f32 toward[4];  // sp+56: dx, distance, dz, the angle (an s32)
        vec_xz_offset(&w->point_120, &point, toward);
        s32 angle;
        std::memcpy(&angle, &toward[3], 4);
        s32 angle_gap = abs_i(angle_diff(o->facing, angle));
        if (o->pose_flags & pose_flags::FaceDown) {
            if (!(angle_gap < 1025))
                w->ground_side |= 1;
        } else {
            if (angle_gap < 1024)
                w->ground_side |= 1;
        }
        Vec3 offset;  // sp+24
        offset.x = 0.0f;
        offset.y = 0.0f;  // ? never stored in the original; point_at_offset reads only x and z
        u8 side_bits = w->ground_side;
        if (side_bits & 1) {
            if ((side_bits & 0x20) || !(o->place_action_flags & place_action_flags::Sitting))
                offset.z = -130.0f;
            else if (o->pose_flags & pose_flags::FaceDown)
                offset.z = -130.0f;
            else
                offset.z = -80.0f;
        } else {
            if ((side_bits & 0x20) || !(o->place_action_flags & place_action_flags::Sitting))
                offset.z = 150.0f;
            else if (o->pose_flags & pose_flags::FaceDown)
                offset.z = 110.0f;
            else
                offset.z = 140.0f;
        }
        if (o->pose_flags & pose_flags::FaceDown)
            offset.z = -offset.z;
        point_at_offset(&o->pos, &offset, o->facing, &point);  // x / z only: y stays the body point's
        ground_approach_plan(ctx, &point, 0);
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    }
    case 2: {
        w->place_action_flags |= place_action_flags::Busy;
        if (!(w->pose_flags & pose_flags::FromCrouch))
            w->pose_flags |= pose_flags::HeadLook;
        keep_in_bounds_pair_c(w, o, 4.0f, &w->approach_pts[0].x, 0xFFFFE);
        s32 arrived = ground_approach_plan(ctx, nullptr, 1);
        s32 turned = (s8)wrestler_turn_toward(w, mem_s32(ctx + 0x38), 341, 0x200);  // ctx +0x38: the angle to the opponent
        if ((s16)(arrived + turned) != 2)
            return;
        if (!(w->pose_flags & pose_flags::FromCrouch))
            wrestler_set_anim(w, 5999, 2);  // crouch down
        w->state_step = w->state_step + 1;
        return;
    }
    case 3:
        if (w->anim_frames_left > 0 && !(w->pose_flags & pose_flags::FromCrouch))
            return;
        if (w->ground_side & 0x20) {  // a drag
            // vec_xz_offset writes its record straight into the slot's RDRAM entry; filled here through a
            // host temporary.
            f32 rec[4];
            vec_xz_offset(&o->pos, &w->pos, rec);
            for (s32 i = 0; i < 4; i++) {
                u32 word;
                std::memcpy(&word, &rec[i], 4);
                mem_w32(drag_keep + 4u * (u32)i, word);
            }
            wrestler_set_step(w, 6);
            return;
        }
        wrestler_set_step(w, -1);
        return;
    case 4:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if ((u8)ground_grapple_start(w, o)) {  // No Mercy's ground_grapple_start: the defender answers
            w->state_flags |= 2;
            wrestler_set_anim(w, (s16)move_anim_id(o, 1), 2);
            return;
        }
        w->state_flags |= 1;
        wrestler_set_anim(w, (s16)move_anim_id(w, 0), 2);
        stats_count_landed(w);
        w->state_step = w->state_step + 1;
        return;
    case 5:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 9216);
        return;
    case 6: {
        w->state_flags |= 4;
        s32 anim = (w->ground_side & 1) ? 6157 : 6165;
        if (w->ground_side & 2)
            anim += 16;
        wrestler_set_anim(w, (s16)anim, 0);
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (s16)(w->anim_id + 2), 0);
        w->state_step = w->state_step + 1;
        return;
    }
    case 7:
        if (!(o->state_flags & 0x10)) {  // not escaping
            s32 moved = 0;
            s32 dpad = (s16)dpad_dir8(g_cur_buttons);  // ctx +0x1C
            if (dpad != 0) {
                // 0x8014E64C: the d-pad direction angles (No Mercy's A_DPAD_ANGLES)
                s32 turn_gap = angle_diff(w->facing, mem_s32(A_DPAD_ANGLES + 4u * (u32)dpad));
                if (abs_i(turn_gap) < 1536) {
                    s32 turn = (turn_gap >= 0) ? 14 : -14;
                    w->facing = angle_add(w->facing, turn);
                    o->facing = angle_add(o->facing, turn);
                    mem_w32(drag_keep + 0xC, (u32)angle_add(mem_s32(drag_keep + 0xC), turn));
                    moved = 1;
                }
            }
            Vec3 offset;  // sp+24
            offset.x = 0.0f;
            offset.y = 0.0f;  // ? never stored in the original; point_at_offset reads only x and z
            offset.z = mem_f32(drag_keep + 4);  // the kept distance
            point_at_offset(&o->pos, &offset, mem_s32(drag_keep + 0xC), &w->pos);
            if ((s16)moved != 0) {
                Vec3 step;  // sp+72
                vec_from_angle(w->facing, 2.0f, &step);
                wrestler_translate_xz(w, &step);  // No Mercy's wrestler_translate
                wrestler_translate_xz(o, &step);
            }
        }
        if (!(w->anim_frames_left > 0)) {
            if (!(g_cur_buttons & btn::CLeft))
                o->state_flags |= 8;  // let go
            if (o->state_flags & 0x18) {
                w->state_flags |= 0x20;
                wrestler_set_anim(w, (s16)(w->anim_id + 4), 1);
                w->state_step = w->state_step + 1;
            } else {
                wrestler_restart_anim(w, w->anim_id, 1);  // No Mercy's wrestler_restart_anim
            }
        }
        w->wall_dirs = keep_in_bounds_pair(w, o, nullptr, 1.0f, 0xFFFFE);  // No Mercy's wall_dirs (u16 there)
        return;
    case 8:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80142088: state 0x4A, taken in a ground grapple (+0x40 0x201).
// No Mercy: state_47_ground_grappled (0x80136AA8). Differences:
// - On the reversal stats_slot_count takes (w, 0) and stats_count_landed(w) follows.
// - Step 2 has no move_table_break. Otherwise the same.
// Steps:
// - Step 0: lying_anim_settle (0x8013C1E4).
// - Step 1: the one try (ground_grapple_defend), then by the attacker's state_flags: 0x01 its style 1
//   animation, step 2; 0x02 reversed, the pair goes the other way (0x49 / 0x4A, step 5 / 2); 0x04 the drag,
//   step 3, the attacker's animation + 1.
// - Step 2: follows, events 6656.
// - Step 3: at its end the attacker's animation + 1.
// - Step 4, being dragged: recover_tick_ground gets it free (state_flags 0x10); at the end, on the
//   attacker's 0x20 its animation + 1, else the animation again.
// - Step 5, at the end: state_flags 0x08 lying (0x34 step 1), else (pose_flags 0x10) the settle 0x33.
void state_4A_ground_grapple_defender_body(u32 ctx) {
    (void)ctx;
    // The original reloads both pointers from the context (ctx +0x08 / +0x0C) at each use.
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    w->place_action_flags |= (place_action_flags::Busy | place_action_flags::Down);
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);  // No Mercy's lying_anim_settle
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1:
        ground_grapple_defend(w, o, g_cur_pressed);  // ctx +0x1E
        if (o->state_flags & 1) {
            wrestler_set_anim(w, (s16)move_anim_id(o, 1), 6);
            w->state_step = w->state_step + 1;
        } else if (o->state_flags & 2) {
            wrestler_set_anim(w, (s16)move_anim_id(w, 0), 6);
            wrestler_pair_set_state_move(w, state::GroundGrappleAttacker, o, state::GroundGrappleDefender);
            w->state_step = 5;
            o->state_step = 2;
            stats_slot_count(w, 0);
            stats_count_landed(w);
        } else if (o->state_flags & 4) {
            wrestler_set_anim(w, (s16)(o->anim_id + 1), 6);
            w->state_step = 3;
        }
        return;
    case 2:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 6656);
        return;
    case 3:
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 0);
        w->state_step = w->state_step + 1;
        return;
    case 4:
        if ((u8)recover_tick_ground(w, g_cur_pressed, (s8)g_cur_stick_pushed))  // ctx +0x25: lb of stick_pushed's low byte
            w->state_flags |= 0x10;
        if (!(w->anim_frames_left > 0)) {
            if (o->state_flags & 0x20) {
                wrestler_set_anim(w, (s16)(o->anim_id + 1), 1);
                w->state_step = w->state_step + 1;
            } else {
                wrestler_restart_anim(w, w->anim_id, 1);  // No Mercy's wrestler_restart_anim
            }
        }
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        return;
    case 5:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_flags & 8) {
            wrestler_set_state_now(w, state::LyingDown);
            w->state_step = 1;
        } else {
            w->pose_flags |= pose_flags::SettleGetUp;  // settle to the get-up
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        }
        return;
    default:
        return;
    }
}

// N64 0x80142468: a press of A, B, L or R by one being taken (not in finisher mode against an attacker in
// finisher mode, nor role_flags 0x01) gets one try, ground_side 0x04: chance_roll kind 0 is a reversal, 0x08.
// No Mercy: ground_grapple_defend (0x80136FBC). No difference found (it has its own address here, not static).
void ground_grapple_defend(Wrestler *w, Wrestler *o, u16 pressed) {
    if (!(w->meter_flags & meter_flags::FinisherMode) && (o->meter_flags & meter_flags::FinisherMode))  // finisher mode
        return;
    if (w->role_flags & role_flags::RingsideAlly)
        return;
    if ((o->ground_side & 4) || !(pressed & (btn::A | btn::B | btn::L | btn::R)))
        return;
    o->ground_side |= 4;
    if ((u8)chance_roll(w, nullptr, 0))
        o->ground_side |= 8;
}

// N64 0x80144560: 1 when another wrestler whose opponent this is is diving at it: a dive state 0x84-0x86 in
// its flight (step 2-3), a dive_flags 0x02 dive not cut short (0x01); that diver gets dive_flags 0x10.
// No Mercy: wait_for_diver (0x80138E90). No difference found.
s32 wait_for_diver(Wrestler *w) {
    for (s16 i = 0; i < 4; i = (s16)(i + 1)) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // No Mercy's roster_id: an empty slot
            continue;
        if (other->opponent != w->slot)
            continue;
        if (!(other->state < state::TurnbuckleDiveMove279) || other->state < state::TurnbuckleDiveMoves256And257)  // 0x84-0x86 dives
            continue;
        u8 dive_bits = other->dive_flags;
        if (!(dive_bits & dive_flags::DownedTargetDive))  // a dive at a lying opponent
            continue;
        if (!((u16)((u16)other->state_step - 2) < 2))  // lhu: the step read unsigned
            continue;
        if (dive_bits & dive_flags::ReachCut)  // cut short to the move's reach
            continue;
        other->dive_flags = dive_bits | dive_flags::TargetKeptDown;
        return 1;
    }
    return 0;
}

// N64 0x8014ADD0: getting up (state 0x52).
// No Mercy: state_4F_get_up (0x8013FBB8). Differences:
// - keep_in_bounds_self runs first, before the steps (No Mercy: last).
// - Going into the crouch (step 1) also needs wrestler_may_act or +0x40 0x20.
// - In the crouch A / B start only when wrestler_may_act or +0x40 0x08 clear (else step 3).
// - Steps 0-5 otherwise as No Mercy's.
// Steps:
// - Step 0: starts the get-up animation (mode 6) and a 60-frame crouch allowance.
// - Step 1: slides (8) with pose_flags 0x6000 until the animation ends, then R held (no interruption, and may
//   act or +0x40 0x20) goes into the ready crouch (6002, step 2), else step 3.
// - Step 2 (the crouch): the opponent switch, turning toward the opponent (113 a frame); stick_pushed goes to the
//   taunt 0x1B step 2, L (not role_flags 0x01) the backward roll 6003 (step 5); the allowance counts down;
//   R held within it: A the grapple attempt 0x53 at step 7, B the get-up strike 0x25; otherwise step 3.
// - Step 3: standing up from the crouch (5985), the turn to the opponent spread over the animation.
// - Step 4: turns by that.
// - Steps 4-5: slide (4) and at the end get_up_finish.
void state_52_get_up_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, (s16)get_up_anim(w), 6);
        w->count_timer = 60;
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1:
        wrestler_slide(w, 8.0f);
        w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (!(u8)match_play_stopped() && (g_cur_buttons & btn::R) &&  // No Mercy's match_play_stopped
            ((u8)wrestler_may_act(w) || (w->place_action_flags & place_action_flags::OnFloor))) {
            wrestler_set_anim(w, 6002, 1);  // the ready crouch
            w->state_step = w->state_step + 1;
            return;
        }
        wrestler_set_step(w, 3);
        return;
    case 2: {
        opponent_switch_nearest(w, g_cur_pressed);  // No Mercy's opponent_switch_nearest (ctx +0x1E)
        wrestler_turn_toward(w, mem_s32(ctx + 0x38), 113, 0x200);  // ctx +0x38: the angle to the opponent
        if ((s16)g_cur_stick_pushed != 0) {  // ctx +0x24, read with lh
            wrestler_set_state_now(w, state::Taunt);
            w->state_step = 2;
            return;
        }
        if ((g_cur_buttons & btn::L) && !(w->role_flags & role_flags::RingsideAlly)) {
            wrestler_set_anim(w, 6003, 1);  // backward roll out of the crouch
            w->state_step = 5;
            return;
        }
        s16 allowance_left = (s16)(w->count_timer - 1);
        w->count_timer = (u16)allowance_left;
        if ((g_cur_buttons & btn::R) && allowance_left >= 0 &&
            ((u8)wrestler_may_act(w) || !(w->place_action_flags & place_action_flags::InRing))) {
            if (g_cur_buttons & btn::A) {
                wrestler_set_state_now(w, state::GrappleAttempt);
                w->state_step = 7;
                return;
            }
            if (g_cur_buttons & btn::B)
                wrestler_set_state_now(w, state::GetUpAttack);
            return;
        }
        w->state_step = w->state_step + 1;
        return;
    }
    case 3: {
        wrestler_set_anim(w, 5985, 1);  // standing from the crouch
        s32 turn_gap = angle_diff(mem_s32(ctx + 0x38), w->facing);  // angle_diff
        s32 frames = w->anim_player[4];  // the anim player's frame count (No Mercy anim_player[AP_FRAMES])
        // ? the original traps (break) on a zero frame count
        s32 turn = WM_DIV(turn_gap, frames);
        w->state_step = w->state_step + 1;
        w->turn_step = turn;
        return;
    }
    case 4:
        w->facing = angle_add(w->facing, w->turn_step);  // angle_add
        [[fallthrough]];
    case 5:
        wrestler_slide(w, 4.0f);
        if (w->anim_frames_left > 0)
            return;
        get_up_finish(ctx);
        return;
    default:
        return;
    }
}

// N64 0x8014B0AC: the end of the get-up (the get-up attack when held).
// No Mercy: get_up_finish (0x8013FE48). The alternative to wrestler_may_act is +0x40 bit 0x20 (No Mercy
// location OnFloor); otherwise no difference found.
// - When the wrestler may act (or +0x40 0x20): B held becomes the strike 0x22 at step 1, A held the grapple
//   attempt 0x53 at step 1.
// - Else the settle 0x33.
void get_up_finish(u32 ctx) {
    (void)ctx;
    Wrestler *w = g_cur_wrestler;  // ctx +0x08 (reloaded at each use)
    w->pose_flags &= (u16)~pose_flags::FromTaunt;
    anim_end_apply(w);
    if ((u8)wrestler_may_act(w) || (w->place_action_flags & place_action_flags::OnFloor)) {
        u16 held = g_cur_buttons;  // ctx +0x1C
        if (held & btn::B) {
            wrestler_set_state_now(w, state::Strike);
            w->state_step = 1;
            return;
        }
        if (held & btn::A) {
            wrestler_set_state_now(w, state::GrappleAttempt);
            w->state_step = 1;
            return;
        }
    }
    wrestler_set_state_now(w, state::SettleAfterAnimation);
}

// N64 0x8014B15C: the get-up animation.
// No Mercy: get_up_anim (0x8013FEF4). The last hit's damage is a per-slot s16 array at 0x8016F080, not a record
// field; the finisher-mode pair is two ids, not base | face down; the sitting test is +0x40 0x400.
// - Base: 5981 face up / 5988 face down (pose_flags 0x01); sitting (+0x40 0x400) 6051 / 6076.
// - In finisher mode (meter_flags 0x04): 5997 / 5998 (not sitting).
// - Else from state 0x52 (82): a variant by the last hit's damage (0x8016F080) and health: 3 (not
//   sitting) or 2 at damage 30 or more, 2 at 22-29; below 22: 1 with damage 15 or more and health 64 or more,
//   else 0 at 128 health or more, 2 below 64, else 1.
s32 get_up_anim(Wrestler *w) {
    s32 variant = 0;
    s32 base;
    if (w->place_action_flags & place_action_flags::Sitting)
        base = (w->pose_flags & pose_flags::FaceDown) ? 6076 : 6051;
    else
        base = (w->pose_flags & pose_flags::FaceDown) ? 5988 : 5981;
    if (w->meter_flags & meter_flags::FinisherMode) {  // finisher mode
        if (!(w->place_action_flags & place_action_flags::Sitting))
            base = (w->pose_flags & pose_flags::FaceDown) ? 5998 : 5997;
    } else if (w->state == state::GetUp) {
        s32 heat = mem_s16(A_LAST_HIT_AMOUNT + 2u * (u32)(s32)w->slot);  // the last hit's damage
        s32 health = (s16)w->health;
        if (!(heat < 30)) {
            variant = ((w->place_action_flags & place_action_flags::Sitting) == 0 ? 3 : 0) | 2;
        } else if (!(heat < 22)) {
            variant = 2;
        } else if (!(heat < 15) && !(health < 64)) {
            variant = 1;
        } else if (!(health < 128)) {
            variant = 0;
        } else {
            variant = (health < 64) ? 2 : 1;
        }
    }
    return base + variant;
}

// N64 0x800F05DC: state 0x25, the get-up attack: the handler only passes the context block (0x801588F0)
// to its worker (0x801311E8, state_25_get_up_attack_body: move_anim_id, strike_land, the slide and
// bounds, move_event).
// No Mercy: state_25_get_up_attack (0x80123A78). The body is not here: it is the worker 0x801311E8.
void state_25_get_up_attack() {
    state_25_get_up_attack_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1904: state 0x3A, flipped over by the opponent while lying: the handler only passes the
// context block (0x801588F0) to its worker (0x8011FE78, state_3A_flip_downed_opponent_defender_body: the lying
// settle, the attacker's animation, state_bounds, back to lying 0x34).
// No Mercy: state_37_flipped (0x80111DA8). The body is not here: it is the worker 0x8011FE78.
void state_3A_flip_downed_opponent_defender() {
    state_3A_flip_downed_opponent_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1964: state 0x3D, pulling an opponent slumped in the corner out: the handler only passes the
// context block (0x801588F0) to its worker (0x8011C0F0, state_3D_corner_pull_down_attacker_body: 5893, or 5895
// with the opponent's pose_flags 0x01, pair_scripted_place, pair_slide_step, move_event).
// No Mercy: state_3A_pull_down (0x8010E5C8). The body is not here: it is the worker 0x8011C0F0, which
// does inline what No Mercy's small_pair_attacker does.
void state_3D_corner_pull_down_attacker() {
    state_3D_corner_pull_down_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F19A4: state 0x3F, turning an opponent slumped in the corner round there: the
// handler only passes the context block (0x801588F0) to its worker (0x8011C200, state_3F_corner_turn_round_attacker_body:
// 5897, or 5899 with the opponent's pose_flags 0x01, pair_scripted_place, pair_slide_step, move_event).
// No Mercy: state_3C_corner_turn_round (0x8010E6D0). The body is not here: it is the worker 0x8011C200, which does
// inline what No Mercy's small_pair_attacker does.
void state_3F_corner_turn_round_attacker() {
    state_3F_corner_turn_round_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F19E4: state 0x41, the flip from a front lock-up in the corner: the handler only passes the
// context block (0x801588F0) to its worker (0x8011C298, state_41_lockup_corner_hang_flip_attacker_body: 5901, or 5910
// replayed at step 0 while the opponent's reversal_flags has 0x06, then move_event).
// No Mercy: state_3E_corner_hang_flip (0x8010E768). The body is not here: it is the worker 0x8011C298.
void state_41_lockup_corner_hang_flip_attacker() {
    state_41_lockup_corner_hang_flip_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1A24: state 0x43, yanking down an opponent hung upside down: the handler only passes the
// context block (0x801588F0) to its worker (0x8011C460, state_43_yank_down_attacker_body: 5904,
// pair_scripted_place, pair_slide_step, move_event).
// No Mercy: state_40_yank_down (0x8010E928). The body is not here: it is the worker 0x8011C460, which
// does inline what No Mercy's small_pair_attacker does.
void state_43_yank_down_attacker() {
    state_43_yank_down_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F1F90: state 0x51, getting up after an animation that ended crouched or lying: the handler passes the
// context block (0x801588F0) to its worker state_51_crouch_after_get_up_body (0x8014AAE8).
// No Mercy: state_4E (0x8013F9DC). The body is not here: No Mercy's handler is the worker itself, here it
// is a separate function taking the context block's address.
void state_51_crouch_after_get_up() {
    state_51_crouch_after_get_up_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F380C: state 0x76, the L evade: a backward dodge (5745, mode 3), count_timer from 0 counting
// the frames, kept in bounds (1.0) every frame, move_event.
// No Mercy: state_6B_grapple_evade (0x800EA3CC). The bounds scale is 1.0 (No Mercy 2.0); one animation,
// with no choice by the trait bit attrs +0x34 0x01.
void state_76_grapple_evade() {
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    Wrestler *w = g_cur_wrestler;  // reloaded after the call
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, 5745, 3);  // the backward dodge
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
        return;
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        move_event(A_CUR_SLOT, 0);  // the context block at 0x801588F0
        return;
    default:
        return;
    }
}

// N64 0x8013F06C: one frame of the time down: escape -= 1, once more when the mash counter reaches its
// threshold (every 4 counted presses in the states that call this); returns 1 once escape is below 0.
// No Mercy: recover_tick (0x80132E24). No difference found (the mash counter's result is compared as an
// s16).
s32 recover_tick(Wrestler *w, u16 pressed) {
    w->escape = (s16)(w->escape - 1);
    if ((s16)mash_count(w, pressed, 1) == 1)
        w->escape = (s16)(w->escape - 1);
    return w->escape < 0 ? 1 : 0;  // the sign bit of escape (lh, srl 31)
}

// N64 0x8014AAE8: getting up after an animation that ended crouched (entered at step 2) or lying without
// pose_flags 0x10, such as an attacker's after a grapple move (the worker of state 0x51); takes the context block.
// No Mercy: state_4E (0x8013F9DC). What differs:
// - The slide (4.0) and bounds (2.0) come first, every frame, before the switch (No Mercy: after it, and
//   skipped when step 3 leaves early).
// - The stir check is inline here (the same steps as input_stir 0x8014A058).
// - The taunt is wrestler_set_state_now 27.
// - The window has no C-left test (No Mercy's input_c_left).
// The steps:
// - Every frame: wrestler_slide (4.0), keep_in_bounds_self (2.0, 0, 0xFFFFE).
// - Step 0: the get-up animation (get_up_anim, mode 6).
// - Step 1: one frame before its end, anim_end_apply, the ready crouch 6002 and step 3.
// - Step 2 goes on to 3.
// - Step 3, one frame: unless match_play_stopped (No Mercy's match_play_stopped): the stir of a downed
//   opponent (A, or C-left with a d-pad; pose_flags 0x08 set on success), the stick (stick_pushed) to the taunt
//   0x1B at step 2; otherwise standing up from the crouch (5985) with the turn toward the opponent spread
//   over the animation, step 4.
// - Step 4: turns by that, move_event 0.
void state_51_crouch_after_get_up_body(u32 ctx) {
    wrestler_slide(g_cur_wrestler, 4.0f);  // ctx +0x08
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, (s16)get_up_anim(g_cur_wrestler), 6);
        break;
    case 1:
        if (w->anim_frames_left != 1)
            return;
        anim_end_apply(w);
        wrestler_set_anim(g_cur_wrestler, 6002, 1);  // the ready crouch
        g_cur_wrestler->state_step = 3;
        return;
    case 2:
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 3:
        if (!(u8)match_play_stopped()) {  // No Mercy's match_play_stopped
            // The stir / ground grapple of a downed opponent: input_stir (0x8014A058) step for step, inline.
            u16 held = g_cur_buttons;    // ctx +0x1C
            Wrestler *self = g_cur_wrestler;  // ctx +0x08
            Wrestler *o = g_cur_opponent;     // ctx +0x0C
            s32 stirred = 0;
            if ((held & btn::A) || ((held & btn::CLeft) && (held & btn::DPad))) {
                u16 opp_loc = o->place_action_flags;
                if (!(opp_loc & place_action_flags::Busy) && (opp_loc & place_action_flags::Down) &&  // the opponent not busy, down
                    (self->place_action_flags & opp_loc & (place_action_flags::InRing | place_action_flags::OnFloor)) &&  // sharing ring / floor
                    (u8)body_in_reach(self, o, 100.0f, nullptr, 0)) {
                    u16 grab_buttons = held;
                    s32 allowed = 1;
                    if (self->role_flags & role_flags::RingsideAlly) {  // C-left only
                        grab_buttons = held & (u16)~btn::A;  // A dropped
                        if (!(grab_buttons & btn::CLeft))
                            allowed = 0;
                    }
                    if (allowed) {
                        self->pose_flags &= (u16)~pose_flags::FromCrouch;
                        wrestler_pair_set_state_move(self, state::GroundGrappleAttacker, o, state::GroundGrappleDefender);
                        self->ground_side = 0;
                        if (!(grab_buttons & btn::A))
                            self->ground_side = 32;
                        if ((grab_buttons & (btn::A | btn::B)) == (btn::A | btn::B) &&
                            (self->meter_flags & meter_flags::FinisherMode))  // A+B, finisher mode
                            self->ground_side |= 0x10;
                        stirred = 1;
                    }
                }
            }
            if (stirred) {
                g_cur_wrestler->pose_flags |= pose_flags::FromCrouch;
                return;
            }
            if ((s16)g_cur_stick_pushed != 0) {  // ctx +0x24, read with lh
                wrestler_set_state_now(g_cur_wrestler, state::Taunt);
                g_cur_wrestler->state_step = 2;
                return;
            }
        }
        {
            wrestler_set_anim(g_cur_wrestler, 5985, 1);  // standing from the crouch
            s32 turn_total = angle_diff(mem_s32(ctx + 0x38), g_cur_wrestler->facing);  // angle_diff; ctx +0x38: the angle to the opponent
            Wrestler *self = g_cur_wrestler;
            s32 frames = self->anim_player[4];  // the anim player's frame count (No Mercy anim_player[AP_FRAMES])
            // ? the original traps (break 0x8014AD58) on a zero frame count; the lbu value is never -1, so the
            // INT_MIN / -1 trap cannot fire. A zero here is a crash in the original; WM_DIV traps the same way.
            self->turn_step = WM_DIV(turn_total, frames);
        }
        break;
    case 4: {
        Wrestler *self = g_cur_wrestler;
        self->facing = angle_add(self->facing, self->turn_step);  // angle_add
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
    g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
}

// N64 0x8001424C: blood on the slot's model, unless the byte 0x8009E997 is set (blood off?): stamps the masks
// 0x800415B0 into part 20 (the face, 0x8009B0D0 + 1300 x slot + 1040) and 0x800416B0 into part 4 (+208), then
// 0x800418B0 (texture width byte 63) or 0x800417B0 into part 3 (+156), all in red 0xF801 (texture_mask_stamp).
// No Mercy: blood_stamp_apply (0x8001A6AC).
void blood_stamp_apply(s16 slot) {
    if (mem_u8(0x8009E997) != 0)  // ? an option byte: no blood when set
        return;
    const u32 off = 1300u * (u32)(s32)slot;  // s0
    texture_mask_stamp(0x8009B4E0 + off, 0x800415B0, 0xF801);  // part 20
    texture_mask_stamp(0x8009B1A0 + off, 0x800416B0, 0xF801);  // part 4
    if (mem_u8(mem_u32(0x8009B18C + off)) == 63)           // part 3's texture: width byte
        texture_mask_stamp(0x8009B16C + off, 0x800418B0, 0xF801);
    else
        texture_mask_stamp(0x8009B16C + off, 0x800417B0, 0xF801);
}

// N64 0x8011C0F0: the worker of state 0x3D (pulling an opponent slumped in the corner out); takes the context
// block (0x801588F0).
// No Mercy: state_3A_pull_down (0x8010E5C8).
// - Inline here what No Mercy's small_pair_attacker does.
// - pair_scripted_place takes a third argument (0).
// - Step 0: 5893, or 5895 with the opponent's pose_flags 0x01 (mode 2), the scripted placing against the
//   opponent, step 1; then on into step 1.
// - Step 1: pair_slide_step and the move's events (0).
void state_3D_corner_pull_down_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, (g_cur_opponent->pose_flags & pose_flags::FaceDown) ? 5895 : 5893, 2);  // ctx +0x0C
        pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(g_cur_wrestler, nullptr);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011C200: the worker of state 0x3F (turning an opponent slumped in the corner round there: its 5898 ends in pose 8 and 5900 in
// 7, the slump again with pose_flags 0x01 set or cleared);
// takes the context block.
// No Mercy: state_3C_corner_turn_round (0x8010E6D0).
// - Inline here what No Mercy's small_pair_attacker does.
// - pair_scripted_place takes a third argument (0).
// - Step 0: 5897, or 5899 with the opponent's pose_flags 0x01 (mode 2), the scripted placing, step 1; then on
//   into step 1.
// - Step 1: pair_slide_step and the move's events (0).
void state_3F_corner_turn_round_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, (g_cur_opponent->pose_flags & pose_flags::FaceDown) ? 5899 : 5897, 2);  // ctx +0x0C
        pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(g_cur_wrestler, nullptr);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011C298: the worker of state 0x41 (the flip from a front lock-up in the corner); takes the context
// block.
// No Mercy: state_3E_corner_hang_flip (0x8010E768). No difference found beyond the numbers.
// - Step 0: with the opponent's reversal_flags 0x06 the flipped-into-the-corner animation 5910 (mode 3), replayed
//   each frame while it lasts; else the flip 5901 (mode 3), step 1 and the move's events (0) at once.
// - Step 1: the events (0).
void state_41_lockup_corner_hang_flip_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        if (g_cur_opponent->reversal_flags & (reversal_flags::MoveReversal | reversal_flags::LockupReversal)) {  // ctx +0x0C
            wrestler_set_anim(w, 5910, 3);
            return;
        }
        wrestler_set_anim(w, 5901, 3);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011C460: the worker of state 0x43 (yanking down an opponent hung upside down); takes the context
// block.
// No Mercy: state_40_yank_down (0x8010E928).
// - Inline here what No Mercy's small_pair_attacker does.
// - pair_scripted_place takes a third argument (0).
// - Step 0: 5904 (mode 2), the scripted placing, step 1; then on into step 1.
// - Step 1: pair_slide_step and the move's events (0).
void state_43_yank_down_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 5904, 2);
        pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);  // ctx +0x0C
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(g_cur_wrestler, nullptr);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011FE78: a worker given the handler context block (0x801588F0): waits for the opponent's
// state_flags 0x01 and follows its animation.
// - Step 0: 0x8013C1E4, step 1, and on. Step 1: +0x40 0x201; when the opponent's state_flags has 0x01,
//   its anim_id + 1 (mode 6) and step 2.
// - Step 2: +0x40 0x01, state_bounds (opponent); with fewer than 3 frames left anim_end_apply, state 52,
//   step 1.
// No Mercy: state_37_flipped (0x80111DA8).
void state_3A_flip_downed_opponent_defender_body(u32 ctx) {
    (void)ctx;
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1: {
        g_cur_wrestler->place_action_flags |= (place_action_flags::Busy | place_action_flags::Down);
        Wrestler *o = g_cur_opponent;  // ctx +0x0C
        if (!(o->state_flags & 0x1))
            return;
        wrestler_set_anim(g_cur_wrestler, (s16)(o->anim_id + 1), 6);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        w->place_action_flags |= place_action_flags::Busy;
        state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // result unused
        if (g_cur_wrestler->anim_frames_left >= 3)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::LyingDown);
        g_cur_wrestler->state_step = 1;
        return;
    default:
        return;
    }
}

// N64 0x801200E8: sums w's damage history, 30 (hits, damage) byte pairs from +0x455: *hits gets the hit total
// and *ratio the damage per hit (s16 division; 0 with no hits).
// - No Mercy's damage_history_ratio does the same (not paired here).
// - escape_time (escape_time) kind 1 repeats this loop inline instead of calling it.
// - No jal to it was found in the overlay: the original leaves v0 as the quotient (or the damage total << 16
//   with no hits), which no known caller reads, so it is written as void.
// No Mercy: damage_history_ratio (0x80111FE0).
void damage_history_ratio(Wrestler *w, u16 *hits, s16 *ratio) {
    *hits = 0;
    s32 damage = 0;  // t1
    for (s16 i = 0; i < 30; i++) {
        *hits = (u16)(*hits + wf<u8>(w, 0x455 + 2 * i));  // the hit count of entry i
        damage += wf<u8>(w, 0x456 + 2 * i);               // the damage of entry i
    }
    if ((s16)*hits == 0) {
        *ratio = 0;
        return;
    }
    *ratio = (s16)WM_DIV((s16)damage, (s16)*hits);
}

// N64 0x8012062C: how long w stays down, pinned or held, by `kind` (No Mercy's escape_time); never below 0.
// - Kind 0 (down; 0 in finisher mode, meter_flags 0x04): 180 + 3 x the last hit's damage (s16 table 0x8016F080) -
//   (health + spirit) / 2 - 80 x down_count (down_count - 2 when other's misc_flags 0x04 is set); x 1.5 for
//   match type 0x200 with w at place_action_flags 0x20, then x 0.65 at place_action_flags 0x10.
// - Kind 1 (pin): 95 + the damage band's bonus (s16 pairs at 0x8014DFE4) + other.spirit / 5 + 2 x +0x1E -
//   (spirit / 3 + health / 2) + the damage history's damage per hit - 15 (not below 0); a time of 90 or more
//   with spirit 90 or more becomes 87.
// - Kind 2: 100 - (spirit / 2 + health / 4).
// - Kind 3: 60 in finisher mode, else kind 6.
// - Kind 4: 180 - (spirit / 2 + health / 4), 0 with count-outs on and fewer than 6 counts left (0x8016ECC0).
// - Kinds 5 / 6: (200 / 300 + other.spirit / 2 - (health + spirit / 4)) / 2.
// - Kind 7: 100 - (spirit / 2 + health / 4), x 8 with w's grapple_flags 0x04, else x 4.
// - Kind 8: (100 - (spirit / 2 + health / 4)) x 4.
// Kinds 2 and 4-8 give 0 in finisher mode. The arithmetic is kept to 16 bits as the asm keeps it (sh / lhu
// through the stack), and the result is the s16 of the time.
// No Mercy: escape_time (0x8011241C).
s16 escape_time(Wrestler *w, Wrestler *other, s32 kind) {
    s32 time = 0;  // v1
    switch ((s16)kind) {
    case 0: {
        if (w->meter_flags & meter_flags::FinisherMode)  // finisher mode
            return 0;
        s16 heat = mem_s16(A_LAST_HIT_AMOUNT + 2 * (s32)w->slot);  // the last hit's damage
        u16 base = (u16)(heat * 3 + 180);
        u16 condition = (u16)((w->health + w->spirit) / 2);
        s32 downs = (other->misc_flags & misc_flags::GrappleFinisher) ? w->down_count - 2 : w->down_count;
        u16 downs_part = (u16)(downs * 80);
        time = (s32)base - condition - downs_part;
        if ((g_match_type & match_type::Tag) && (w->place_action_flags & place_action_flags::OnFloor))
            time = (s32)((f64)(s16)time * 1.5);
        if (!(w->place_action_flags & place_action_flags::OnApron))
            break;
        time = (s32)((f64)(s16)time * 0.65);
        break;
    }
    case 1: {
        s16 heat = mem_s16(A_LAST_HIT_AMOUNT + 2 * (s32)w->slot);  // the last hit's damage
        s32 band = 0;  // a2
        // 0x8014DFE4: (limit, bonus) s16 pairs; the band is the first whose limit is not below the damage.
        if (mem_s16(0x8014DFE4) < heat) {
            do {
                band++;
            } while (mem_s16(0x8014DFE4 + 4 * (s16)band) < heat);
        }
        u16 pinner = (u16)(other->spirit / 5 + mem_u16(0x8014DFE6 + 4 * (s16)band) + 95);  // sp+0
        u16 pins = (u16)(w->pin_count * 2);                                             // sp+2 (No Mercy's pin_count)
        u16 resist = (u16)(w->spirit / 3 + w->health / 2);                                  // sp+4
        // The damage history (damage_history_ratio's loop, inline).
        u16 hits = 0;  // sp+8
        s32 damage = 0;  // t0
        for (s16 i = 0; i < 30; i++) {
            hits = (u16)(hits + wf<u8>(w, 0x455 + 2 * i));
            damage += wf<u8>(w, 0x456 + 2 * i);
        }
        u16 ratio;  // sp+10
        if ((s16)hits == 0)
            ratio = 0;
        else
            ratio = (u16)WM_DIV((s16)damage, (s16)hits);
        u16 history = (u16)(ratio - 15);  // sp+6
        if ((s16)history < 0)
            history = 0;
        time = (s32)history + ((s32)pinner + pins - resist);
        if ((s16)time < 90)
            break;
        if (w->spirit < 90)
            break;
        time = 87;
        break;
    }
    case 2:
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        time = 100 - (w->spirit / 2 + w->health / 4);
        break;
    case 3:
        // The ground hold: a fixed 60 in finisher mode, else kind 6's time.
        if (w->meter_flags & meter_flags::FinisherMode) {
            time = 60;
            break;
        }
        {
            s32 base = other->spirit / 2 + 300;  // sp+0
            s16 resist = (s16)(w->health + w->spirit / 4);
            time = ((s16)base - resist) / 2;
        }
        break;
    case 4:
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        time = 180 - (w->spirit / 2 + w->health / 4);
        // With count-outs on, only while 6 or more counts are left (0x8016ECC0, No Mercy's A_COUNTOUT_LEFT).
        if (mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s8(A_COUNTOUT_LEFT) < 6)
            time = 0;
        break;
    case 5:
    case 6:
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        {
            s32 base = other->spirit / 2 + ((s16)kind == 5 ? 200 : 300);  // sp+0
            s16 resist = (s16)(w->health + w->spirit / 4);                // sp+2
            time = ((s16)base - resist) / 2;  // ? srl, not sra: same low 16 bits
        }
        break;
    case 7:
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        time = 100 - (w->spirit / 2 + w->health / 4);
        time = (w->grapple_flags & grapple_flags::Strong) ? time * 8 : time * 4;  // (u16)time << 3 / << 2
        break;
    case 8:
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        time = (100 - (w->spirit / 2 + w->health / 4)) * 4;
        break;
    default:
        // Kinds 9 and up (and negative, sltiu): the original jumps straight to the exit and returns max(0, v1)
        // with v1 never written here, the caller's leftover. Every known call passes 0 to 8.
        WM_UNDECOMPILED("escape_time: kind above 8");
    }
    s16 result = (s16)time;
    if (result < 0)
        result = 0;
    return result;
}

// N64 0x801311E8: the get-up attack (state 0x25, the body of state_25_get_up_attack): move 217 and its strike.
// No Mercy: state_25_get_up_attack (0x80123A78). No turning toward the opponent before the hit window; step 0
// also counts the move (stats_slot_count); the bounds inlined.
// - Step 0: move 217, the style animation (mode 3), stats_slot_count, on into 1.
// - Step 1: clears its frame bit; a kind-1 hit lands with strike flags 0x100 (step 2).
// - Steps 1-2: the slide (2.0), the bounds by place and state, move_event(0).
void state_25_get_up_attack_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, g_cur_slot, 217);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));  // its frame bit off
        s8 hit_slot = (s8)strike_hit_test(w, 1);
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_25_get_up_attack_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 256);
        }
        [[fallthrough]];
    }
    case 2: {
        wrestler_slide(w, 2.0f);
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152600, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x8013C1E4: run once by states that begin lying (in step 0; state 0x34 in step 4, before the get-up at once):
// ends the current animation and starts the lying one of its end pose, unless a lying one already plays.
// No Mercy: lying_anim_settle (0x8013026C), not paired by the group file. lying_anim_check is inlined here
// as a plain list check; the end bookkeeping is the body of 0x8013BF8C inlined (No Mercy's anim_end_apply);
// the lying range is 18-47 here. pose_lying_set_flags is called and then inlined once more, and as in No Mercy
// its result decides whether the lying animation starts.
// - When the animation is in the zero-ended s16 list at 0x8014ED40: update_flags 0x01 (run it again) and nothing
//   else.
// - Otherwise the end bookkeeping: end_pose from the anim player's end pose +0x42F, facing turned by +0x428
//   (angle_add), pose_lying_set_flags, anim_end_height.
// - Then, for an end pose 18-47: pose_flags 0x01 for an odd pose (face down) else cleared, place_action_flags 0x400 for
//   poses 44 / 45 else cleared, then that pose's lying animation (s16 table at 0x8014ED18, pose read
//   unsigned) at mode 1.
void lying_anim_settle(Wrestler *w) {
    s32 in_lying_list;
    for (s16 i = 0;; i++) {
        s16 anim = mem_s16(A_LYING_ANIM_LIST + 2u * (u32)(s32)i);
        if (anim == 0) {
            in_lying_list = 0;
            break;
        }
        if (w->anim_id == anim) {
            in_lying_list = 1;
            break;
        }
    }
    if (in_lying_list != 0) {
        w->update_flags |= update_flags::RunAgain;
        return;
    }
    w->end_pose = w->anim_player[7];  // the anim player's end pose
    w->facing = angle_add(w->facing, wf<s32>(w, 0x428));  // turned by the anim player's turn
    pose_lying_set_flags(w);  // this call's result is not used; the same test follows inline
    anim_end_height(w);
    u8 pose = w->anim_player[7];
    s32 lying;
    if ((u32)(pose - 18) < 30) {  // poses 18-47
        if (pose & 0x1)
            w->pose_flags = (u16)(w->pose_flags | pose_flags::FaceDown);
        else
            w->pose_flags = (u16)(w->pose_flags & (u16)~pose_flags::FaceDown);
        if ((u32)(w->anim_player[7] - 44) < 2)  // poses 44 / 45
            w->place_action_flags = (u16)(w->place_action_flags | place_action_flags::Sitting);
        else
            w->place_action_flags = (u16)(w->place_action_flags & (u16)~place_action_flags::Sitting);
        lying = 1;
    } else {
        lying = 0;
    }
    if (lying != 0)
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)w->anim_player[7]), 1);
}

// N64 0x8013F0CC: the escape count of one held down: a frame off, a second with a mash step (mash_count
// result 1).
// - Returns 1 once the count is below 0, unless `stay` (low byte) holds it, which sets it to 0.
// - No caller found in the asm. Like recover_tick_ground (0x8013F15C) without its 3-in-4 frame back, and
//   out at < 0 rather than <= 0.
s32 recover_tick_stay(Wrestler *w, u16 pressed, s32 stay) {
    w->escape = (s16)(w->escape - 1);  // lhu / sh
    if ((s16)mash_count(w, pressed, 1) == 1)
        w->escape = (s16)(w->escape - 1);
    if (w->escape >= 0)
        return 0;
    if ((s8)stay != 0) {
        w->escape = 0;
        return 0;
    }
    return 1;
}

// N64 0x80142390: starts a ground grapple's move on both.
// (No Mercy's ground_grapple_start, a static there, without its finisher-mode moves; the answer is
// move_num + 1, not the table's move + 1.)
// - The move from the s16 table 0x8014EF50 by ground_side 0x01 (+8 bytes), the victim's place_action_flags 0x400 (+4)
//   and ground_side 0x02 (+2), from the victim's slot with ground_side 0x10 (started with A+B held in finisher mode,
//   input_stir: the attacker does the victim's own move), else its own; then stats_slot_count 0.
// - When it is reversed (ground_side 0x08) or the victim's state_flags 0x10, the victim takes the answer (the
//   attacker's move_num + 1) and it returns 1.
// No Mercy: ground_grapple_start (0x80136D90).
s32 ground_grapple_start(Wrestler *w, Wrestler *o) {
    u8 side = w->ground_side;
    u32 entry = 0x8014EF50;
    if (side & 0x01)
        entry = 0x8014EF58;
    if (o->place_action_flags & place_action_flags::Sitting)
        entry += 4;
    if (side & 0x02)
        entry += 2;
    s32 slot;
    if (side & 0x10)  // started with A+B in finisher mode: the victim's own move
        slot = (s8)o->slot;
    else
        slot = (s8)w->slot;
    wrestler_start_move(w, slot, mem_s16(entry));
    stats_slot_count(w, 0);
    if ((w->ground_side & 0x08) || (o->state_flags & 0x10)) {
        wrestler_start_move(o, (s8)o->slot, (s16)(w->move_num + 1));  // lhu move_num
        return 1;
    }
    return 0;
}

// N64 0x800F4B70: state 0xA8: the handler only passes the context block (0x801588F0) to its worker
// (0x8014B274, state_A8_side_roll_body; picks among animations 5968 .. 5971).
void state_A8_side_roll() {
    state_A8_side_roll_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x8014B274: state 0xA8's worker (takes the context block 0x801588F0): a sidestep / roll to one side.
// The side comes from the d-pad (DRight / DLeft held); without either, the angle to the opponent picks one
// and the bit is OR-ed into the held buttons. Animations 5968 .. 5971 (by pose_flags 0x01 and the side), then
// 5972 / 5973 moving 4.5 a frame at a quarter turn off the facing, and get-up (0x52) at the end.
// - Step 0: the side (DRight / DLeft); 0x1751 | (DLeft ? 0 : 0x1753) with pose_flags 0x01, else
//   0x1750 | (DLeft ? 0 : 0x1752), mode 6; step + 1.
// - Step 1: kept in bounds (2.0); at the animation's end, without pose_flags 0x01 the facing turns a half turn;
//   anim_end_apply; from 5968 / 5969 the roll 5972 at facing - 1024, from 5970 / 5971 5973 at facing + 1024
//   (mode 1), step_vec 4.5 along that angle; step + 1.
// - Step 2: moved by step_vec, kept in bounds (2.0); at the end pose_flags 0x01 is set and get_up (0x52).
void state_A8_side_roll_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    // ? s1 / s2 are only set on some paths: with an animation outside 5968 .. 5971 at step 1 the original
    // passes whatever the caller left in s1 / s2 (step 0 always sets one of 5968 .. 5971, so not reached)
    s32 anim = 0;
    s32 angle = 0;
    switch (w->state_step) {
    case 0: {
        if (!(g_cur_buttons & (btn::DLeft | btn::DRight))) {  // ctx +0x1C
            angle = angle_diff(w->facing, mem_s32(ctx + 0x38));  // angle_diff to the opponent (ctx +0x38)
            if (g_cur_wrestler->pose_flags & pose_flags::FaceDown) {
                if (angle >= 0)
                    g_cur_buttons = (u16)(g_cur_buttons | btn::DRight);
                else
                    g_cur_buttons = (u16)(g_cur_buttons | btn::DLeft);
            } else {
                if (angle < 0)
                    g_cur_buttons = (u16)(g_cur_buttons | btn::DRight);
                else
                    g_cur_buttons = (u16)(g_cur_buttons | btn::DLeft);
            }
        }
        if (g_cur_wrestler->pose_flags & pose_flags::FaceDown)
            anim = (((g_cur_buttons & btn::DLeft) == 0) ? 0x1753 : 0) | 0x1751;  // 5971 / 5969
        else
            anim = (((g_cur_buttons & btn::DLeft) == 0) ? 0x1752 : 0) | 0x1750;  // 5970 / 5968
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 6);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1: {
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        if (!(g_cur_wrestler->pose_flags & pose_flags::FaceDown))
            g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, 2048);  // angle_add: a half turn
        anim_end_apply(g_cur_wrestler);
        s16 side_anim = g_cur_wrestler->anim_id;
        if (side_anim >= 5968) {
            if (side_anim < 5970) {
                anim = 5972;
                angle = angle_add(g_cur_wrestler->facing, -1024);
            } else if (side_anim < 5972) {
                anim = 5973;
                angle = angle_add(g_cur_wrestler->facing, 1024);
            }
        }
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 1);
        vec_from_angle(angle, 4.5f, &g_cur_wrestler->step_vec);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        wrestler_translate_xz(w, &w->step_vec);  // move by step_vec
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left <= 0) {
            g_cur_wrestler->pose_flags |= pose_flags::FaceDown;
            wrestler_set_state_now(g_cur_wrestler, state::GetUp);  // get_up (0x52)
        }
        return;
    default:
        return;
    }
}
}  // namespace wm2000
