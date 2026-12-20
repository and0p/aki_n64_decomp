// wm_new.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_new.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800EF3F8: state 0x08: the handler only passes the context block (0x801588F0) to its worker
// (0x80131A54, still state_08_running_weapon_strike_body in the symbols: by its pseudocode a stepped move
// that sets anim 6252 / 6256 by flags_ee 0x2, a generic move 41 / 42 and stats_slot_count 74).
void state_08_running_weapon_strike() {
    state_08_running_weapon_strike_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF524: states 0x0D and 0x0F: the handler only passes the context block (0x801588F0) to its worker
// (0x801297B0, still state_0D_shove_at_wall_attacker_body in the symbols: by its pseudocode a paired move
// that turns toward the opponent while count_timer runs down, anim 0x16C9 / 0x16CB by state 0x0D).
void state_0D_shove_at_wall_attacker() {
    state_0D_shove_at_wall_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F0268: state 0x1D: a move with a contact window. Step 0 sets anim 5813 (5814 with a C button
// held, buttons 0x0F00), counts stat 76 and steps on. Step 1, while the animation frame is inside the window
// the record gives at +0x430 / +0x431, marks state_counter bit 0 and probes for contact; an opponent caught in
// state 3 step 2 is made to face this wrestler, put in state 30 (0x1E), and the move is copied onto him. Past
// the window the wrestler slides on at x4. Steps 1 and 2 keep in bounds and run the move's events.
// - state_counter bit 0 cleared every frame, before the step switch
// - step 0: anim, stats_slot_count(76), step 1, return
// - step 1: inside the window: bit 0 set, contact probe, catch -> step 2
// - steps 1 / 2: slide x4 past the window, keep_in_bounds_self(2.0), move_event(ctx, 0)
// - any other step: nothing more
void state_1D_ducking_runner() {
    Wrestler *w = g_cur_wrestler;
    u16 counter = w->state_counter & 0xFFFE;  // ? state_counter used as a bit word here (lhu / andi / sh)
    w->state_counter = counter;
    s16 step = w->state_step;
    if (step == 0) {
        s32 anim = 5813;
        if (g_cur_buttons & btn::DPad)
            anim = 5814;
        wrestler_set_anim(w, anim, 3);
        stats_slot_count(w, 76);
        w->state_step++;
        return;
    }
    if (step == 1) {
        s16 frame = w->anim_frame;
        // The asm jumps straight to the shared tail when the frame is before the window, and straight to the
        // slide when it is past it; the tail re-reads anim_frame unchanged, so this is the same.
        if (!(frame < (s16)w->anim_player[8]) && !((s16)w->anim_player[9] < frame)) {
            w->state_counter = counter | 0x1;
            s8 contact_slot = (s8)wrestler_probe_contact(w, nullptr, -1);
            if (contact_slot != -1) {
                if ((u32)contact_slot >= 4) WM_UNDECOMPILED("state_1D_ducking_runner: contact slot out of range");  // the original does not check
                Wrestler *o = &g_wrestlers[contact_slot];
                // ? the state 4 test is redundant with the state 3 test after it; kept as the asm has it
                if (o->state != state::RunningRopeRebound && o->state == state::Running && o->state_step == 2) {
                    o->opponent = w->slot;
                    o->pair_other = w->slot;  // +0x419
                    wrestler_set_state_now(o, state::RunnerHopOver);     // state 0x1E (No Mercy wrestler_set_state_now)
                    stats_count_landed(w);         // the move onto the caught wrestler (No Mercy hit_move_copy)
                    w->state_step++;
                }
            }
        }
    } else if (step != 2) {
        return;
    }
    if ((s16)w->anim_player[9] < w->anim_frame)
        wrestler_slide(w, 4.0f);
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    move_event(A_CUR_SLOT, 0);
}

// N64 0x800F0414: state 0x1E: being caught by state 0x1D's move.
// - Step 0: drops the weapon, sets anim 5816, sets flags86 0x1A0, starts generic move 43 and takes the damage
//   (the opponent as attacker), then falls into step 1.
// - Step 1: runs the animation; when it ends it clears flags86 0x100, then either zeroes +0x1A
//   (run_timer <= 0) or clears flags86 0x80, counts run_timer up, goes to state 3, sets step 2 and clears
//   flags_f0 0x02.
void state_1E_runner_hop_over() {
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        weapon_release(g_cur_wrestler);  // drop the weapon (No Mercy weapon_release)
        wrestler_set_anim(g_cur_wrestler, 5816, 2);
        g_cur_wrestler->flags86 |= (flags86::Whipped | flags86::AfterHop | flags86::Hopping);
        wrestler_set_generic_move(g_cur_wrestler, 43);  // generic move 43 (No Mercy wrestler_set_generic_move)
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        g_cur_wrestler->state_step++;
    } else if (step != 1) {
        return;
    }
    run_step(A_CUR_SLOT, 1);
    Wrestler *w = g_cur_wrestler;
    if (w->anim_frames_left > 0)
        return;
    w->flags86 &= (u16)~flags86::Hopping;
    if (w->run_timer <= 0)
        w->rebound_count = 0;  // ? No Mercy's rebound_count (as wm_frame.cpp)
    else
        w->flags86 &= (u16)~flags86::AfterHop;
    w->run_timer++;
    wrestler_set_state_now(w, state::Running);  // state 3 (No Mercy wrestler_set_state_now)
    w->state_step = 2;
    w->flags_f0 &= (u8)~flags_f0::MoveReversal;
}

// N64 0x800F05FC: states 0x26 and 0x27: the handler only passes the context block (0x801588F0) to its worker
// (0x801317EC, still state_26_weapon_swing_light_body in the symbols: by its pseudocode a strike, anim
// 0x1869 + 4 by flags_ee 0x2 (+1 in state 0x27), landing with strike_land(.., 512) on contact).
void state_26_weapon_swing_light() {
    state_26_weapon_swing_light_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F067C: states 0x2D, 0x2E and 0x2F: the handler only passes the context block (0x801588F0) to its
// worker (0x80132340, still state_2D_floor_strike_at_apron_opponent_body in the symbols: by its pseudocode
// a strike whose strike_land bits are 0x400000 / 0x800000 / 0x1000000 by state 0x2D / 0x2E / 0x2F).
void state_2D_floor_strike_at_apron_opponent() {
    state_2D_floor_strike_at_apron_opponent_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F0A28: state 0x32: keeps the wrestler in bounds every frame.
// - Step 0: sets flags40 bit 0x1 and +0x5B bit 0x2, calls 0x8001424C on the slot, then picks the animation
//   by +0x4A:
//   - bit 0x4: anim 6341 (mode 3, to step 2);
//   - bit 0x8: the anim from the table at 0x8014ED18 by end_pose (mode 1, to step 1);
//   - otherwise: 6340 / 6341 by flags8a 0x2 (mode 3, to step 2).
// - Step 1: sets 6342 / 6343 by flags8a 0x1 (mode 6) and steps on.
// - Step 2: with +0x4A bit 0x100, plays sound 2 at 20 frames left and sets end_flags 0xC0 at 1 frame left;
//   then runs the move's events (512).
void state_32_bleeding_stagger() {
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        w->flags40 |= flags40::Busy;
        g_cur_wrestler->bonus_flags |= bonus_flags::Bled;  // has bled
        blood_stamp_apply(g_cur_slot);
        w = g_cur_wrestler;
        u16 bits = w->tko_flags;
        s32 anim;
        if (bits & tko_flags::FromSlump) {
            anim = 6341;
        } else if (bits & tko_flags::FromLyingPose) {
            // anim table at 0x8014ED18 (s16 per entry), indexed by end_pose read signed (lb)
            anim = mem_s16(A_LYING_ANIMS + (s32)(s8)w->end_pose * 2);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            g_cur_wrestler->state_step++;  // to step 1 (the asm shares step 1's tail)
            return;
        } else {
            anim = (w->flags8a & flags8a::FromBehind) ? 0x18C5 : 0x18C4;  // 6341 / 6340
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = 2;
        return;
    }
    if (step == 1) {
        s32 anim = (w->flags8a & flags8a::FaceDown) ? 0x18C7 : 0x18C6;  // 6343 / 6342
        wrestler_set_anim(g_cur_wrestler, anim, 6);
        g_cur_wrestler->state_step++;
        return;
    }
    if (step != 2)
        return;
    if (w->tko_flags & tko_flags::FirstBlood) {
        if (w->anim_frames_left == 20)
            host_sfx_slot(w->slot, 2);  // sfx_play_slot(slot, 2)
        w = g_cur_wrestler;
        if (w->anim_frames_left == 1)
            w->end_flags |= (end_flags::Tko | end_flags::FirstBlood);
    }
    move_event(A_CUR_SLOT, 512);
}

// N64 0x800F2030: state 0x56: the handler only passes the context block (0x801588F0) to its worker
// (0x80136DF0, still state_56_lockup_struggle_attacker_body in the symbols: by its pseudocode a grapple
// defender's state, stats_slot_count 61, turning while count_timer is under slide_frames).
void state_56_lockup_struggle_attacker() {
    state_56_lockup_struggle_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F2050: state 0x57: the handler only passes the context block (0x801588F0) to its worker
// (0x80137190, still state_57_lockup_struggle_defender_body in the symbols: by its pseudocode another
// grapple defender's state, stats_slot_count 61, count_timer counted up against slide_frames).
void state_57_lockup_struggle_defender() {
    state_57_lockup_struggle_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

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

// N64 0x800F2804: state 0x6B: keeps the wrestler in bounds against the opponent and runs the move's events
// with event mask 6656 (0x1A00). No step switch.
void state_6B_carry_move_defender() {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // result unused
    move_event(A_CUR_SLOT, 6656);
}

// N64 0x800F4698: states 0x9E and 0x9F (both table entries point here): the handler only passes the
// context block (0x801588F0) to its worker (0x8012D0D0, still state_9E_through_ropes_out_of_ring_body in
// the symbols; a step machine that places the pair and starts animation 5725).
void state_9E_through_ropes_out_of_ring() {
    state_9E_through_ropes_out_of_ring_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4AEC: state 0xA4: the handler only passes the context block (0x801588F0) to its worker
// (0x801380E4, still state_A4_running_grapple_attacker_body in the symbols; a grapple-defender step machine
// with state_bounds and lockup_time_limit).
void state_A4_running_grapple_attacker() {
    // ? the original also sets a1 = 0 in the call's delay slot; the worker overwrites a1 (lw a1, 12(s0))
    // before ever reading it, so the 0 is dead and is not passed here.
    state_A4_running_grapple_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4B30: state 0xA6: the handler only passes the context block (0x801588F0) to its worker
// (0x801383C4, still state_A6_running_corner_grapple_attacker_body in the symbols; 0x801380E4's step
// machine without the state_bounds call).
void state_A6_running_corner_grapple_attacker() {
    state_A6_running_corner_grapple_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4B50: state 0xA7: the handler only passes the context block (0x801588F0) to its worker
// (0x8013854C, still state_A7_running_corner_grapple_defender_body in the symbols; a grapple-defender step machine).
void state_A7_running_corner_grapple_defender() {
    state_A7_running_corner_grapple_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4B70: state 0xA8: the handler only passes the context block (0x801588F0) to its worker
// (0x8014B274, still state_A8_side_roll_body in the symbols; picks among animations 5968 .. 5970).
void state_A8_side_roll() {
    state_A8_side_roll_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4C30: state 0xAE, yanking the opponent off the cage: the handler only passes the context block
// (0x801588F0) to its worker (state_AE_cage_yank_attacker_body, 0x800F896C, in wm_walk.cpp). The body is in
// the worker, which takes the context block's address.
void state_AE_cage_yank_attacker() {
    state_AE_cage_yank_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4C50: state 0xAF: the handler only passes the context block (0x801588F0) to its worker
// (0x800F8A4C, still state_AF_cage_yank_defender_body in the symbols; animation 6529, next to the cage
// yank's 6528, likely the side being yanked).
void state_AF_cage_yank_defender() {
    state_AF_cage_yank_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4CB0: state 0xB2: the handler only passes the context block (0x801588F0) to its worker
// (0x801326A4, still state_B2_cage_wall_strike_body in the symbols; a strike that lands through strike_land).
void state_B2_cage_wall_strike() {
    state_B2_cage_wall_strike_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4CD0: state 0xB3: the handler only passes the context block (0x801588F0) to its worker
// (0x800F8C58, still state_B3_cage_wall_turn_to_opponent_body in the symbols; animations 6524 / 6525, then 6482).
void state_B3_cage_wall_turn_to_opponent() {
    state_B3_cage_wall_turn_to_opponent_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4CF0: state 0xB4: the handler only passes the context block (0x801588F0) to its worker
// (0x800F8D00, still state_B4_cage_escape_body in the symbols; animations 6489 / 6493, marks the opponent).
void state_B4_cage_escape() {
    state_B4_cage_escape_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4D10: state 0xB5, climbing the cage: the handler only passes the context block (0x801588F0) to
// its worker, state_B5_cage_top_climb_over_body (0x800F8E94).
void state_B5_cage_top_climb_over() {
    state_B5_cage_top_climb_over_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4D30: state 0xB6, the whip into the cage: the handler only passes the context block
// (0x801588F0) to its worker, state_B6_cage_whip_attacker_body (0x800F9138).
void state_B6_cage_whip_attacker() {
    state_B6_cage_whip_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4D50: state 0xB7, whipped into the cage: the handler only passes the context block (0x801588F0)
// to its worker, state_B7_cage_whip_defender_body (0x800F94DC).
void state_B7_cage_whip_defender() {
    state_B7_cage_whip_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4DB0: state 0xBA, running to the side: the handler only passes the context block (0x801588F0) to
// its worker, state_BA_run_to_side_point_body (0x8011DA18).
void state_BA_run_to_side_point() {
    state_BA_run_to_side_point_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x8010B610: AI mode 2, a grapple attempt: first a check for something better to do against a dazed or
// cornered opponent (modes 94 / 88, which return to this mode through the return mode at +0x68), then A,
// then once its own state shows the grapple went in, mode 1 (at its step 1).
// - Step 0, opponent situation 9 (dazed):
//   - with where-class 0x1010 and finisher mode (flags_ee 0x04), facing the opponent's back (within 1024 of
//     its facing) and the move set's bits at attrs +0x38 (0x0C == 4 with flags_ee 0x08, else 0x03 == 1):
//     mode 94; facing its front: step 1;
//   - else with where-class 0x80: facing its back mode 0, else step 1.
// - Step 0, opponent situation 14 (corner slump / held upside down):
//   - in finisher mode: attrs +0x38 & 0x600 == 0x200 (opponent flags8a 0x01) or 0x400: mode 88;
//   - out of it: without the slot's weak-opponent byte (0x8016EEE8) and a 15% roll: mode 88.
// - Step 0, anything else: step 1.
// - Step 1: the return mode (+0x68) cleared, hold A, step 2.
// - Step 2: its own state 0x33 or 1: mode 1, step 1; 0x53 (the grapple attempt): hold A; else mode 0.
void ai_mode_2_grapple_approach() {
    // Entering a mode, as the original writes it each time: mode, step 0, timer 0, the opponent's state,
    // where-class bits 0x03 cleared.
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->timer = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    // Entering a mode that returns here: as set_mode, with this mode kept at +0x68 (the return mode).
    auto push_mode = [](s16 mode) {
        AiBlock *block = g_ai_cur_block;
        u16 prev_mode = (u16)block->mode;
        block->mode = mode;
        block->step = 0;
        block->timer = 0;
        *(u16 *)&block->return_mode = prev_mode;  // +0x68: the return mode
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    };
    // Whether the CPU is behind the opponent: its angle to the opponent within 1024 of the opponent's facing.
    auto behind_opponent = []() -> bool {
        Wrestler *o = g_ai_opp;
        f32 rel[4];  // sp+16: dx, distance, dz, then the angle as an s32
        vec_xz_offset(&g_ai_self->point_120, &o->point_120, rel);
        s32 angle;
        std::memcpy(&angle, &rel[3], 4);  // lw sp+28
        return abs_i(angle_diff(angle, o->facing)) < 1024;  // angle_diff
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 1) {
        *(u16 *)&block->return_mode = 0;  // +0x68: the return mode
        block->held = btn::A;  // 0x8000
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::SettleAfterAnimation || own_state == state::Standing) {  // 0x33, 1 stand
            set_mode(ai_mode::EngageNearbyOpponent);  // run_in_and_counter
            g_ai_cur_block->step = 1;  // stored between timer and opp_state in the original
            return;
        }
        if (own_state == state::GrappleAttempt) {  // 0x53 grapple attempt
            block->held = btn::A;  // 0x8000
            return;
        }
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (step != 0)
        return;
    if (block->sit_opp == 9) {  // dazed
        if ((block->flags & (ai_flags::BothInRing | ai_flags::BothOnFloor)) && (g_ai_self->flags_ee & flags_ee::FinisherMode)) {  // finisher mode
            if (!behind_opponent()) {
                g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
                return;
            }
            Wrestler *self = g_ai_self;
            if (self->flags_ee & flags_ee::FinisherTauntBoost) {
                if ((mem_u32(self->attrs + 0x38) & 0xC) == 4) {
                    push_mode(ai_mode::RopesLButtonMove);  // ai_mode_94_ropes_l_move
                    return;
                }
            } else if ((mem_u32(self->attrs + 0x38) & 0x3) == 1) {
                push_mode(ai_mode::RopesLButtonMove);  // ai_mode_94_ropes_l_move
                return;
            }
        }
        if (g_ai_cur_block->flags & ai_flags::ApronVsRing) {
            if (behind_opponent())
                set_mode(ai_mode::Think);  // think
            else
                g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
    }
    block = g_ai_cur_block;
    if (block->sit_opp != 14) {  // not corner slump / held upside down
        block->step = (u16)(block->step + 1);
        return;
    }
    Wrestler *self = g_ai_self;
    if (self->flags_ee & flags_ee::FinisherMode) {  // finisher mode
        u32 wanted_bits = (g_ai_opp->flags8a & flags8a::FaceDown) ? 512 : 1024;
        if ((mem_u32(self->attrs + 0x38) & 0x600) != wanted_bits) {
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        push_mode(ai_mode::CornerSetUp);  // ai_mode_88_corner_set_up
        return;
    }
    // the slot's weak-opponent byte (No Mercy 0x8016B718); slot not checked by the original
    if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) != 0 || !(u8)chance_check(150)) {
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    push_mode(ai_mode::CornerSetUp);  // ai_mode_88_corner_set_up
}

// N64 0x8010C190: AI modes 5 and 6, against a lying opponent (situation 8): walk toward it while the
// distance (+0x44) is above body_dist (+0x60), then press L once and go back to mode 0.
// - Step 0: the return mode (+0x68) cleared; opponent not lying: mode 0. Farther than body_dist: hold the
//   d-pad toward the opponent (dir8_to's dir8 through the table at 0x8014E670); else step 1.
// - Step 1: hold L, step 2.
// - Step 2: mode 0.
void ai_mode_5_go_pin() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->timer = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 1) {
        block->held = btn::L;  // 32
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 2) {
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (step != 0)
        return;
    *(u16 *)&block->return_mode = 0;  // +0x68: the return mode
    if (block->sit_opp != 8) {  // lying
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (block->body_dist < block->dist) {
        // dir8_to on host copies of the RDRAM points (A_AI_SELF_POINT, A_AI_OPP_POINT)
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        s32 dir = (s16)dir8_to(&self_point, &opp_point);
        g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir);  // d-pad bits by dir8
        return;
    }
    block->step = (u16)(block->step + 1);
}

// N64 0x8010D3C8: AI mode 13, against a lying opponent (situation 8): walk toward it while farther than
// body_dist, then press R and keep holding it through the first steps of its own state 0x3B.
// - Step 0: opponent not lying: mode 0. Farther than body_dist: hold the d-pad toward the opponent
//   (0x8014E670 by dir8_to's dir8); else step 1.
// - Step 1: hold R, step 2.
// - Step 2: in state 0x3B hold R while its step is below 4; any other state mode 0.
void ai_mode_13_pick_up() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->timer = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 1) {
        block->held = btn::R;  // 16
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 2) {
        Wrestler *self = g_ai_self;
        if (self->state != state::PickUpDownedOpponentAttacker) {  // 0x3B
            set_mode(ai_mode::Think);  // think
            return;
        }
        if (self->state_step < 4)
            block->held = btn::R;  // 16
        return;
    }
    if (step != 0)
        return;
    if (block->sit_opp != 8) {  // lying
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (block->body_dist < block->dist) {
        // dir8_to on host copies of the RDRAM points (A_AI_SELF_POINT, A_AI_OPP_POINT)
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        s32 dir = (s16)dir8_to(&self_point, &opp_point);
        g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir);  // d-pad bits by dir8
        return;
    }
    block->step = (u16)(step + 1);
}

// N64 0x8010D4F4: AI mode 86: press R, wait while its own state is 0x3B, then back to the return mode (+0x68).
// - Step 0: hold R, step 1.
// - Step 1: in state 0x3B step 2; else the return mode cleared and mode 0.
// - Step 2: while in state 0x3B nothing; then the return mode (+0x68) entered.
void ai_mode_86_pickup() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 1) {
        if (g_ai_self->state == state::PickUpDownedOpponentAttacker) {  // 0x3B
            block->step = (u16)(step + 1);
            return;
        }
        *(u16 *)&block->return_mode = 0;  // +0x68: the return mode
        block->mode = ai_mode::Think;  // think
        block->step = 0;
        block->timer = 0;
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
        return;
    }
    if (step == 2) {
        if (g_ai_self->state == state::PickUpDownedOpponentAttacker)  // 0x3B
            return;
        block->step = 0;
        block->timer = 0;
        block->mode = (s16)*(u16 *)&block->return_mode;  // +0x68: the return mode
        block->flags = (u16)(block->flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
        return;
    }
    if (step != 0)
        return;
    block->held = btn::R;  // 16
    block->step = (u16)(block->step + 1);
}

// N64 0x8010D7B0: AI mode 15, against a lying opponent (situation 8): press B, wait while its own state is
// 0x28 or 0x6C, then back to the return mode (+0x68).
// - Step 0: opponent lying: hold B, step 1; else the return mode cleared and mode 0.
// - Step 1: in state 0x28 / 0x6C step 2; else the return mode cleared and mode 0.
// - Step 2: while in state 0x28 / 0x6C nothing; then the return mode (+0x68) entered.
void ai_mode_15_strike() {
    // Mode 0 with the return mode (+0x68) cleared.
    auto to_think = []() {
        AiBlock *block = g_ai_cur_block;
        *(u16 *)&block->return_mode = 0;  // +0x68: the return mode
        block->mode = ai_mode::Think;  // think
        block->step = 0;
        block->timer = 0;
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::WeaponGroundAttack || own_state == state::BareHandedGroundAttack) {  // 0x28, 0x6C
            block->step = (u16)(step + 1);
            return;
        }
        to_think();
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::WeaponGroundAttack || own_state == state::BareHandedGroundAttack)  // 0x28, 0x6C
            return;
        block->step = 0;
        block->timer = 0;
        block->mode = (s16)*(u16 *)&block->return_mode;  // +0x68: the return mode
        block->flags = (u16)(block->flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
        return;
    }
    if (step != 0)
        return;
    if (block->sit_opp != 8) {  // lying
        to_think();
        return;
    }
    block->held = btn::B;  // 0x4000
    block->step = (u16)(block->step + 1);
}

// N64 0x8010D8C8: AI mode 16, a ground grapple: step 0 hands over to mode 13 when ai_ground_move_needs_pickup
// says so, else step 1 holds A while standing (A+B against an opponent under 10 spirit with flags_ee 0x04)
// until the CPU is in state 0x49 / 0x4B; step 2 presses R in those states when out of the ring (flags40
// 0x20) with count-outs on (no rule 0x100) and under 3 counts left. Any other state: mode 0.
// - Step 0: ai_ground_move_needs_pickup: mode 13, else step 1.
// - Step 1: state 0x49 / 0x4B: step 2; standing (1): held A or A+B; anything else: mode 0.
// - Step 2: state 0x49 / 0x4B: R when outside with count-outs; anything else: mode 0.
void ai_mode_16_grapple() {
    // Entering a mode, as the original writes it each time: mode, step 0, timer 0, the opponent's state,
    // where-class bits 0x03 cleared.
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->timer = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::GroundGrappleAttacker || own_state == state::GroundHoldAttacker) {  // 0x49 ground grapple approach, 0x4B hold
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        if (own_state == state::Standing) {  // stand
            if (block->opp_spirit < 10 && (g_ai_self->flags_ee & flags_ee::FinisherMode))
                block->held = btn::A | btn::B;  // 0xC000
            else
                g_ai_cur_block->held = btn::A;  // 0x8000
            return;
        }
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (step == 0) {
        if ((u8)ai_ground_move_needs_pickup()) {
            set_mode(ai_mode::WalkToDownedOpponentAndPickUp);  // ai_mode_13_pick_up
            return;
        }
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::GroundGrappleAttacker || own_state == state::GroundHoldAttacker) {  // 0x49 ground grapple approach, 0x4B hold
            // Outside the ring, count-outs on: 0x8016ECC0 is the count-out counts left (s8).
            if ((g_ai_self->flags40 & flags40::OnFloor) && !(g_match_rules & match_rules::FallsCountAnywhere) &&
                mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s8(A_COUNTOUT_LEFT) < 3)
                block->pressed = btn::R;  // 16
        } else {
            set_mode(ai_mode::Think);  // think
        }
    }
}

// N64 0x8010F9B4: AI mode 19, a reply inside a grapple (the CPU in state 0x5A / 0x5E; 0x5C waits): after a
// 3-6 frame wait, either a struggle choice (with flags78 0x01: a roll against a table by the opponent's
// timer, grapple_strikes_blows_left) or a skill chance by the opponent's kind
// (strikes_defender_guard_count) for mode 18; failing those, B pressed and held a d-pad direction from the
// five-entry table 0x8014DD04 (the planned move's, a move with record flag 0x8000, or a random one). Any
// other state: mode 0.
// - Step 0: mode_timer = 3 + (rand & 3); step 1.
// - Step 1, states 0x5A / 0x5E, after the timer runs out:
//   - flags78 0x01: a roll under 0x8014DD18[10 - grapple_strikes_blows_left(self)]:
//     - with the weak-opponent plan (0x8016EEE8[slot]): plan 72: A+B; 70: stick y 80; else mode 18;
//     - without: opponent spirit under 10 and a 10% chance: A+B; attrs +56 bit 0x01: stick y 80; else
//       mode 18;
//     - a failed roll: B (below).
//   - else: strikes_defender_guard_count(opponent) 2: half skill, 3+: skill, else 0 as a chance for mode 18, else B.
//   - B: pressed B; held: with the plan and a 30% chance the entry whose move is the plan; else a 30%
//     chance the first entry whose move record has flag 0x8000; else a random entry.
void ai_mode_19_chain_lockup_reply() {
    // Entering a mode, inlined as in the original.
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->timer = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    if (step == 0) {
        s32 roll = rand_pool_next();
        block = g_ai_cur_block;
        block->mode_timer = (u16)((roll & 3) + 3);
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    s16 own_state = g_ai_self->state;
    if (own_state == state::MountTackleAttacker)  // 0x5C: wait
        return;
    if (own_state != state::StrikeExchangeAttacker && own_state != state::TackleStrikeExchangeAttacker) {  // not 0x5A / 0x5E
        set_mode(ai_mode::Think);  // think
        return;
    }
    block->mode_timer = (u16)(block->mode_timer - 1);
    if ((s16)block->mode_timer >= 0)
        return;
    if (g_ai_self->flags78 & flags78::FinisherMode) {
        s32 roll = rand_pool_next();
        s16 blows_left = (s16)grapple_strikes_blows_left(g_ai_self->slot);
        // 0x8014DD18: s16 chances, indexed 10 - blows_left (unchecked; blows_left is -1 outside 0x5A / 0x5E)
        if ((s16)roll < mem_s16(0x8014DD18 + 2u * (u32)(10 - (s32)blows_left))) {
            s8 slot = g_ai_self->slot;
            // the weak-opponent plan flag (No Mercy 0x8016B718)
            if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)slot) != 0) {
                s16 plan = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)slot);  // the planned move
                if (plan == 72) {
                    g_ai_cur_block->pressed = btn::A | btn::B;  // 0xC000
                    return;
                }
                if (plan == 70) {
                    g_ai_cur_block->stick_y = 80;
                    return;
                }
                set_mode(ai_mode::LockupPressMove);  // ai_mode_18_lockup_press_move
                return;
            }
            if (g_ai_cur_block->opp_spirit < 10 && (u8)chance_check(100)) {
                g_ai_cur_block->pressed = btn::A | btn::B;  // 0xC000
                return;
            }
            if (mem_u32(g_ai_self->attrs + 56) & 0x1) {  // attribute record word +0x38, bit 0x01
                g_ai_cur_block->stick_y = 80;
                return;
            }
            set_mode(ai_mode::LockupPressMove);  // ai_mode_18_lockup_press_move
            return;
        }
    } else {
        s16 chance = 0;
        s16 guard_count = (s16)strikes_defender_guard_count(g_ai_opp->slot);
        if (guard_count == 2)
            chance = (s16)((s16)g_ai_cur_block->skill / 2);  // read lhu, divided as s16
        if (guard_count >= 3)
            chance = (s16)g_ai_cur_block->skill;
        if ((u8)chance_check(chance)) {
            set_mode(ai_mode::LockupPressMove);  // ai_mode_18_lockup_press_move
            return;
        }
    }
    // B pressed and a d-pad direction held from the table 0x8014DD04 (5 entries: s16 move, u16 buttons).
    g_ai_cur_block->pressed = btn::B;  // 0x4000
    if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot) != 0 && (u8)chance_check(300)) {
        s16 plan = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)g_ai_self->slot);
        for (s8 i = 0; i < 5; i++) {
            if (plan == mem_s16(0x8014DD04 + 4u * (u32)(s32)i)) {
                g_ai_cur_block->held = mem_u16(0x8014DD06 + 4u * (u32)(s32)i);
                return;
            }
        }
    }
    if ((u8)chance_check(300)) {
        // the slot's move records (0x4480 bytes a slot, 32 bytes a move), flag 0x8000
        u32 slot_moves = 0x4480u * (u32)(s32)g_ai_self->slot;
        for (s8 i = 0; i < 5; i++) {
            s16 move = mem_s16(0x8014DD04 + 4u * (u32)(s32)i);
            if (mem_u32(A_MOVESET_FLAGS + 32u * (u32)(s32)move + slot_moves) & 0x8000) {
                g_ai_cur_block->held = mem_u16(0x8014DD06 + 4u * (u32)(s32)i);
                return;
            }
        }
    }
    s16 roll = (s16)rand_pool_next();
    s8 i = (s8)(roll % 5);
    g_ai_cur_block->held = mem_u16(0x8014DD06 + 4u * (u32)(s32)i);
}

// N64 0x801100C4: AI mode 20, against an opponent slumped in the corner (state 0x18): step 0 holds C-down
// (else mode 0) and goes to step 1; step 1 waits for its own situation (+0x16) to leave 2; step 2 sets mode
// 2 when the situation is 1, while the opponent stays in 0x18; otherwise mode 0.
// - Step 0: opponent in 0x18: held C-down; else mode 0. Then step + 1 either way.
// - Step 1: own situation not 2: step 2.
// - Step 2: opponent in 0x18: own situation 1: mode 2; else mode 0.
void ai_mode_20_run_at_corner_slump() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->timer = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    // +0x16: its own situation (No Mercy AI_SIT_SELF), s16
    if (step == 1) {
        if (*(s16 *)((u8 *)block + 0x16) != 2)
            block->step = (u16)(step + 1);
        return;
    }
    if (step == 0) {
        if (g_ai_opp->state == state::SlumpedInCorner)  // 0x18 corner slump
            block->held = btn::CDown;  // 4
        else
            set_mode(ai_mode::Think);  // think
        // ? the step goes up after set_mode too: mode 0 starts at step 1
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 2) {
        if (g_ai_opp->state == state::SlumpedInCorner) {  // 0x18 corner slump
            if (*(s16 *)((u8 *)block + 0x16) == 1)
                set_mode(ai_mode::GrappleApproach);  // ai_mode_2_grapple_approach
        } else {
            set_mode(ai_mode::Think);  // think
        }
    }
}

// N64 0x80110ABC: AI modes 25 and 26, back into the ring from outside: step 0 (standing) clears the timer,
// may turn 26 into 25 (cage match type 0x200 without rule 0x40, no flags_e9 0x08, wrestler_may_act false),
// then holds R when armed (flags_ef 0x01) unless trait +38 is 3, else goes to step 1; step 1 holds the
// d-pad toward the ring centre (every 32 frames from its position's angle, turned round), with C-up pressed
// (25) or C-down held (26), until state 0x7A / 0x9F (step 2). Mode 0 on end_flags 0x01 or an unexpected
// state.
// - Step 0: block (0x4F): wait; not standing: mode 0. Standing: timer 0; end_flags 0x01: mode 0; the 26 to
//   25 switch (no return); armed with trait +38 not 3: held R; else step 1.
// - Step 1:
//   - the direction every 32 frames into pending; 25: pressed C-up, held pending; 26: held pending | C-down;
//   - running (3): nothing; standing (1): in the cage match on the floor (flags40 0x10), mode 0;
//     0x7A / 0x9F: step 2; else mode 0;
//   - then end_flags 0x01: mode 0.
// - Step 2: mode 0 (the test is always true).
void ai_mode_25_apron() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->timer = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    if (step == 0) {
        Wrestler *self = g_ai_self;
        s16 own_state = self->state;
        if (own_state == state::Blocking)  // 0x4F block: wait
            return;
        if (own_state != state::Standing) {  // not standing
            set_mode(ai_mode::Think);  // think
            return;
        }
        block->mode_timer = 0;
        if (self->end_flags & end_flags::Out) {
            set_mode(ai_mode::Think);  // think
            return;
        }
        if (block->mode == ai_mode::HeadForRingAlternate && (g_match_type & match_type::Tag) &&
            !(g_match_rules & match_rules::NoTag) && !(self->flags_e9 & flags_e9::Legal) &&
            !(u8)wrestler_may_act(self))
            set_mode(ai_mode::HeadForRing);  // and go on
        if ((g_ai_self->flags_ef & flags_ef::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) != 3) {
            g_ai_cur_block->held = btn::R;  // 16
            return;
        }
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        block->mode_timer = (u16)(block->mode_timer - 1);
        if ((s16)block->mode_timer <= 0) {
            // The d-pad toward the ring centre: the angle of its position, turned round, as a direction.
            s32 angle = vec_xz_angle(g_ai_self->pos.x, g_ai_self->pos.z);
            s32 dir = angle_dir8_back(angle);
            block = g_ai_cur_block;
            block->pending = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);  // the d-pad by dir8
            block->mode_timer = 32;
        }
        block = g_ai_cur_block;
        if (block->mode == ai_mode::HeadForRing) {
            u16 pending = block->pending;
            block->pressed = btn::CUp;  // 8
            block->held = pending;
            block = g_ai_cur_block;
        }
        if (block->mode == ai_mode::HeadForRingAlternate)
            block->held = (u16)(block->pending | btn::CDown);
        Wrestler *self = g_ai_self;
        s16 own_state = self->state;
        if (own_state == state::Running) {
            // run: go on
        } else if (own_state == state::Standing) {  // stand
            if ((g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) &&
                !(self->flags_e9 & flags_e9::Legal) && (self->flags40 & flags40::OnApron))
                set_mode(ai_mode::Think);  // think
        } else if (own_state == state::ClimbOnto || own_state == state::ThroughRopesIntoRing) {  // 0x7A climb onto, 0x9F
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        } else {
            set_mode(ai_mode::Think);  // think
        }
        if (g_ai_self->end_flags & end_flags::Out)
            set_mode(ai_mode::Think);  // think
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        // ? the original tests (state != 0x7A) | (state != 0x9F), true for every state: mode 0 every time
        if ((own_state != state::ClimbOnto) | (own_state != state::ThroughRopesIntoRing))
            set_mode(ai_mode::Think);  // think
    }
}

// N64 0x80110E3C: AI mode 27, off the apron: mode 0 in match type 0x400 with rule 0x400, with count-outs on
// and under 4 counts left, or with the opponent at flags40 0x08; else C-up pressed and the d-pad of its
// own ring zone held (0x8014E630), and mode 0 unless standing (1) or in 0x79 (drop down).
void ai_mode_27_drop_off_apron() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->timer = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    // 0x8016ECC0: the count-out counts left (s8).
    if (((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop)) ||
        (mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s8(A_COUNTOUT_LEFT) < 4)) {
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (g_ai_opp->flags40 & flags40::InRing) {
        set_mode(ai_mode::Think);  // think
        return;
    }
    AiBlock *block = g_ai_cur_block;
    s16 zone = block->zone_self;
    block->pressed = btn::CUp;  // 8
    block->held = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)zone);  // the side d-pad bits by ring zone
    s16 own_state = g_ai_self->state;
    if (own_state == state::Standing || own_state == state::DropDown)  // stand, 0x79 drop down
        return;
    set_mode(ai_mode::Think);  // think
}

// N64 0x8011179C: AI mode 30: ai_stick_taunt unless it has flags_ee 0x02 (special) or trait +39 is 2, then
// mode 0.
void ai_mode_30_taunt() {
    if (!(g_ai_self->flags_ee & flags_ee::Special) && mem_s8(A_AI_TRAIT_39) != 2)
        ai_stick_taunt();
    AiBlock *block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // think
    block->step = 0;
    block->timer = 0;
    block->opp_state = (s16)(u16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x80111810: AI mode 31, walk at the opponent for up to 15 frames: step 0 (standing) clears held and
// draws the timer (rand & 15); step 1, standing, holds the d-pad toward the opponent (or, with where-class
// 0x1000 and different zones, the opponent's zone's side), and ends (mode 0) when the timer runs out. Mode
// 0 also once within 180 (perceived), when the opponent's state changes, outside with +0x88 set, or when
// it stops standing.
// - Step 0: not standing: mode 0. Held 0; mode_timer = rand & 15; step 1.
// - Step 1:
//   - not standing: mode 0;
//   - within 180: mode 0 (no return); the opponent's state not the noted one: mode 0 (no return);
//   - location 0x20 with +0x88 set: mode 0;
//   - held the d-pad by dir8 to the opponent (A_AI_SELF_POINT to A_AI_OPP_POINT); where-class 0x1000 with
//     zone_self != zone_opp: the opponent zone's side bits instead;
//   - the timer counts down: below 0, mode 0.
void ai_mode_31_walk_to_opponent() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->timer = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    if (step == 0) {
        if (g_ai_self->state != state::Standing) {  // not standing
            set_mode(ai_mode::Think);  // think
            return;
        }
        block->held = 0;
        s32 roll = rand_pool_next();
        block = g_ai_cur_block;
        block->mode_timer = (u16)(roll & 0xF);
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state != state::Standing) {  // not standing
        set_mode(ai_mode::Think);  // think
        return;
    }
    if ((f64)block->dist_p < 180.0)  // f64 at 0x801510C8
        set_mode(ai_mode::Think);  // think, and go on
    block = g_ai_cur_block;
    if (block->opp_state != g_ai_opp->state)
        set_mode(ai_mode::Think);  // think, and go on
    if ((g_ai_self->flags40 & flags40::OnFloor) && g_ai_self->dpad_held != 0) {  // No Mercy's dpad_held
        set_mode(ai_mode::Think);  // think
        return;
    }
    // A_AI_SELF_POINT / A_AI_OPP_POINT live in RDRAM: copied into host temporaries.
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
    s32 dir = dir8_to(&self_point, &opp_point);
    block = g_ai_cur_block;
    block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);  // the d-pad by dir8
    if ((block->flags & ai_flags::BothOnFloor) && block->zone_self != block->zone_opp)
        block->held = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)block->zone_opp);  // the side d-pad bits by ring zone
    block = g_ai_cur_block;
    block->mode_timer = (u16)(block->mode_timer - 1);
    if ((s16)block->mode_timer >= 0)
        return;
    set_mode(ai_mode::Think);  // think
}

// N64 0x80111A24: AI mode 32, run at the opponent: step 0 holds C-down (with where-class 0x1000 and
// different zones the opponent zone's side bits | C-down); step 1 waits while running (3) for 180 (perceived)
// then presses the whole d-pad (0xF00), or goes on at the rebound (4); step 2 presses the d-pad while
// running and waits at the rebound. Any other state: mode 0.
// - Step 0: held C-down (or side bits | C-down); step 1.
// - Step 1: run (3) within 180: pressed 0xF00, step 2; rebound (4): step 2; else mode 0.
// - Step 2: run: pressed 0xF00; rebound: wait; else mode 0.
void ai_mode_32_run() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->timer = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {  // run
            if ((f64)block->dist_p < 180.0) {  // f64 at 0x801510D0
                block->pressed = btn::DPad;  // 0xF00
                block->step = (u16)(block->step + 1);
            }
            return;
        }
        if (own_state == state::RunningRopeRebound) {  // run rebound
            block->step = (u16)(step + 1);
            return;
        }
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (step == 0) {
        block->held = btn::CDown;  // 4
        if ((block->flags & ai_flags::BothOnFloor) && block->zone_self != block->zone_opp)
            block->held = (u16)(mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)block->zone_opp) | btn::CDown);  // side bits by zone
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {  // run
            block->pressed = btn::DPad;  // 0xF00
            return;
        }
        if (own_state == state::RunningRopeRebound)  // run rebound: wait
            return;
        set_mode(ai_mode::Think);  // think
    }
}

// N64 0x80111F94: AI mode 34, a late L: step 0 sets the wait from ai_evade_timer (the frames left of an
// opponent's grapple attempt, after a skill roll); step 1 counts it down and holds L; step 2 waits out the
// grapple evade (0x76), then mode 0.
// - Step 0: mode_timer = ai_evade_timer(); step 1.
// - Step 1: the timer down to 0 or below: held L, step 2.
// - Step 2: state 0x76: wait; else mode 0.
void ai_mode_34_evade_grapple() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    if (step == 1) {
        block->mode_timer = (u16)(block->mode_timer - 1);
        if ((s16)block->mode_timer > 0)
            return;
        block->held = btn::L;  // 32
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 0) {
        s16 wait_frames = ai_evade_timer();
        block = g_ai_cur_block;
        block->mode_timer = (u16)wait_frames;
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 2) {
        if (g_ai_self->state == state::GrappleEvade)  // 0x76 grapple evade: wait
            return;
        block->mode = ai_mode::Think;  // think
        block->step = 0;
        block->timer = 0;
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    }
}

// N64 0x801120FC: AI mode 35, a late A: step 0 sets the wait (ai_evade_timer's body, inlined: against an
// opponent in its grapple attempt (0x53) that passes a skill roll, its +0x430 frame less the animation frame
// less 1, not below 0; else 0); step 1 counts it down, then holds A and enters mode 1 at step 1.
// - Step 0: mode_timer = the wait; step 1.
// - Step 1: the timer down to 0 or below: held A; mode 1 (step 0, timer 0, opponent's state noted,
//   where-class bits 0x03 cleared), then step 1.
void ai_mode_35_wait_then_grapple() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;  // read lh
    if (step == 0) {
        s16 wait = 0;
        if (g_ai_opp->state == state::GrappleAttempt && (u8)chance_check(b->skill)) {  // 0x53 grapple attempt
            Wrestler *o = g_ai_opp;
            // +0x430: a frame of the opponent's animation (No Mercy anim_player[AP_HIT_FROM]), read lbu
            s32 frames_left = (s32)o->anim_player[8] - (s32)(u16)o->anim_frame - 1;
            wait = (s16)frames_left < 0 ? (s16)0 : (s16)frames_left;
        }
        b = g_ai_cur_block;
        b->mode_timer = (u16)wait;
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step != 1)
        return;
    b->mode_timer = (u16)(b->mode_timer - 1);
    if ((s16)b->mode_timer > 0)
        return;
    b->held = btn::A;  // 0x8000
    b->mode = ai_mode::EngageNearbyOpponent;  // ai_mode_1_engage
    b->step = 0;
    b->timer = 0;
    b->flags = (u16)(b->flags & 0xFFFC);
    b->step = 1;
    b->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x8011260C: AI mode 38: hold R while the CPU is blocking.
// - Step 0: holds R (16) and steps on.
// - Step 1: while the CPU is in state 79 / 80 (block / block_hit), keeps holding R as long as the opponent is
//   still in the state the mode was set in and his anim_frame has not passed his +0x42C byte less 3.
// - Otherwise (or out of those states) the mode ends: mode 0, step 0, timer 0, opp_state from the opponent,
//   where bits 0x03 cleared.
void ai_mode_38_hold_block() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->held = btn::R;
        b->step++;
        return;
    }
    if (step != 1)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state < state::CrouchAfterGetUp && !(self_state < state::Blocking)) {  // 79 block, 80 block_hit
        Wrestler *o = g_ai_opp;
        if (b->opp_state == o->state) {
            // +0x42C: a frame byte of the opponent's move (unnamed); keep blocking until his frame passes it - 3.
            if (!((s32)o->anim_player[4] - 3 < (s32)o->anim_frame)) {
                b->held = btn::R;
                return;
            }
        }
        u16 where = b->flags;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->timer = 0;
        b->opp_state = (s16)o->state;
        b->flags = (u16)(where & 0xFFFC);
        return;
    }
    b = g_ai_cur_block;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->timer = 0;
    b->opp_state = (s16)g_ai_opp->state;
    b->flags = (u16)(b->flags & 0xFFFC);
}

// N64 0x801126FC: AI mode 39: wait, then block.
// - Step 0: asks ai_block_timer for a wait (0 unless the opponent's situation is 6 / 0x16 / 0xB2 / 0x11 and a
//   skill roll passes) and keeps it in mode_timer; no wait switches to mode 38 (block) at once, else steps on.
// - Step 1: counts mode_timer down; at 0 it holds R (16) and steps on.
// - Step 2: ends the mode (mode 0) once the CPU is out of state 79 (block).
void ai_mode_39_block_dive() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 1) {
        u16 timer = (u16)(b->mode_timer - 1);
        b->mode_timer = timer;
        if ((s16)timer > 0)
            return;
        b->held = btn::R;
        b->step++;
        return;
    }
    if (step == 0) {
        s16 wait = ai_block_timer();
        b = g_ai_cur_block;
        b->mode_timer = (u16)wait;
        if (wait == 0) {
            u16 where = b->flags;
            b->mode = ai_mode::HoldBlock;  // block (ai_mode_38_hold_block)
            b->step = 0;
            b->timer = 0;
            b->flags = (u16)(where & 0xFFFC);
            b->opp_state = (s16)g_ai_opp->state;
            return;
        }
        b->step++;
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state == state::Blocking)  // block
        return;
    u16 where = b->flags;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->timer = 0;
    b->flags = (u16)(where & 0xFFFC);
    b->opp_state = (s16)g_ai_opp->state;
}

// N64 0x80112A64: AI modes 41 and 42.
// - Step 0: clears mode_timer. Mode 41 ends at once (mode 0) when the CPU's flags_ee has 0x02 or trait 39 is
//   2; mode 42 ends at once when flags_ee lacks 0x02. Otherwise mode 42 sets stick_y to 80 and any other mode
//   calls ai_stick_taunt, and the step goes on (step++).
// - Step 1: in mode 42, unless the CPU's +0x02 is 514, mode_timer counts up and the mode ends past 60 frames.
// - Step 1, either mode: the mode ends when the opponent has left the state the mode was set in (opp_state
//   check), or when the CPU is not in state 27 (taunt).
void ai_mode_41_apron_wait_taunt() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->mode_timer = 0;
        bool end = false;
        if (b->mode == ai_mode::ApronWait && ((g_ai_self->flags_ee & flags_ee::Special) || mem_s8(A_AI_TRAIT_39) == 2)) {
            end = true;
        } else {
            b = g_ai_cur_block;
            if (b->mode == ai_mode::ApronWaitAndTaunt) {
                if (!(g_ai_self->flags_ee & flags_ee::Special)) {
                    end = true;
                } else {
                    b->stick_y = 80;
                }
            } else {
                ai_stick_taunt();
            }
        }
        if (end) {
            u16 where = b->flags;
            b->mode = ai_mode::Think;
            b->step = 0;
            b->timer = 0;
            b->flags = (u16)(where & 0xFFFC);
            b->opp_state = (s16)g_ai_opp->state;
            return;
        }
        g_ai_cur_block->step++;
        return;
    }
    if (step != 1)
        return;
    // +0x02: an s16 of the CPU's record (unnamed; 514 = 0x202).
    if (b->mode == ai_mode::ApronWaitAndTaunt && g_ai_self->roster_id != 514) {
        u16 timer = (u16)(b->mode_timer + 1);
        b->mode_timer = timer;
        if (!((s16)timer < 61)) {
            u16 where = b->flags;
            b->mode = ai_mode::Think;
            b->step = 0;
            b->timer = 0;
            b->flags = (u16)(where & 0xFFFC);
            b->opp_state = (s16)g_ai_opp->state;
        }
    }
    b = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    if (b->opp_state != o->state) {
        u16 where = b->flags;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->timer = 0;
        b->opp_state = (s16)o->state;
        b->flags = (u16)(where & 0xFFFC);
    }
    if (g_ai_self->state == state::Taunt)  // taunt
        return;
    b = g_ai_cur_block;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->timer = 0;
    b->opp_state = (s16)g_ai_opp->state;
    b->flags = (u16)(b->flags & 0xFFFC);
}

// N64 0x80112FAC: AI mode 44: step 0 holds C-left (2) and steps on; step 1 ends the mode (mode 0) once the CPU
// is out of state 57 (0x39 FlipDownedOpponentAttacker: turning a downed opponent over).
void ai_mode_44_c_left() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->held = btn::CLeft;
        b->step++;
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state == state::FlipDownedOpponentAttacker)  // turning the downed opponent over
        return;
    u16 where = b->flags;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->timer = 0;
    b->flags = (u16)(where & 0xFFFC);
    b->opp_state = (s16)g_ai_opp->state;
}

// N64 0x8011385C: AI mode 47: wait up to 150 frames.
// - Step 0: sets mode_timer 150 and steps on.
// - Step 1: ends the mode (mode 0) when the opponent's situation becomes 9, the block's +0x16 is not 1, or the
//   opponent has left the state the mode was set in.
// - Otherwise it counts mode_timer down and ends the mode once it goes negative.
void ai_mode_47_wait_long() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->mode_timer = 150;
        b->step++;
        return;
    }
    if (step != 1)
        return;
    // +0x16: an s16 of the AI block (unnamed); compared with 1 (the step's value in the asm's register).
    if (b->sit_opp != 9 && b->sit_self == step) {
        Wrestler *o = g_ai_opp;
        if (b->opp_state == o->state) {
            u16 timer = (u16)(b->mode_timer - 1);
            b->mode_timer = timer;
            if ((s16)timer >= 0)
                return;
            u16 where = b->flags;
            b->mode = ai_mode::Think;
            b->step = 0;
            b->timer = 0;
            b->opp_state = (s16)o->state;
            b->flags = (u16)(where & 0xFFFC);
            return;
        }
    }
    u16 where = b->flags;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->timer = 0;
    b->flags = (u16)(where & 0xFFFC);
    b->opp_state = (s16)g_ai_opp->state;
}

// N64 0x80113934: AI mode 48: walk away from the opponent.
// - Step 0: takes the direction from the opponent's point to the CPU's (dir8_to), looks up its d-pad bits
//   (0x8014E670) and holds them (held and pending), then steps on.
// - Step 1: ends the mode (mode 0) unless the CPU is in state 1 (stand), the block's +0x50 distance for the
//   opponent's dir is at most 380 and the opponent's situation is 17; then it holds the pending d-pad again.
void ai_mode_48_dodge_dive() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        // A_AI_OPP_POINT / A_AI_SELF_POINT (RDRAM), copied to host temporaries for dir8_to.
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        s32 direction = dir8_to(&opp_point, &self_point);
        b = g_ai_cur_block;
        // 0x8014E670: the d-pad bits of the eight directions (u16), indexed by the s16 of the direction unchecked.
        u16 dpad = mem_u16((u32)(A_DIR8_BUTTONS + 2 * (s32)(s16)direction));
        b->pending = dpad;
        b->held = dpad;
        b->step++;
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state != step) {  // 1: stand
        u16 where = b->flags;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->timer = 0;
        b->flags = (u16)(where & 0xFFFC);
        b->opp_state = (s16)g_ai_opp->state;
        return;
    }
    Wrestler *o = g_ai_opp;
    // AiBlock +0x50: four f32 distances (the ring corners, No Mercy's AI_CORNERS), by the opponent's dir.
    // The original does not check the index.
    s16 dir = o->dir;
    if ((u32)dir >= 4) WM_UNDECOMPILED("ai_mode_48_dodge_dive: corner index out of range");
    f32 corner_dist;
    std::memcpy(&corner_dist, &b->corners[dir], 4);
    if (!(380.0 < (f64)corner_dist) && b->sit_opp == 17) {
        b->held = b->pending;
        return;
    }
    u16 where = b->flags;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->timer = 0;
    b->opp_state = (s16)o->state;
    b->flags = (u16)(where & 0xFFFC);
}

// N64 0x80113A64: AI modes 49 and 50: go for the opponent on the turnbuckle.
// - Step 0: looks up the d-pad bits for the opponent's dir (0x8014E640); mode 49 holds them (held and
//   pending), mode 50 holds them with C-down and clears pending.
// - Step 1 (CPU in state 3 run, or state 1 stand in mode 49, which re-holds pending): with the opponent in
//   state 10 (turnbuckle_perch) with act_flags 1 / 2 / 8, waits until the corner distance for his dir is
//   under 160, then from a stand switches to mode 1, else presses the d-pad (0x0F00) and steps on.
// - Step 1, opponent elsewhere: a running CPU presses the d-pad and steps on.
// - Step 2: presses the d-pad while running, waits in state 4 (run_rebound).
// - Other CPU states end the mode (mode 0).
void ai_mode_49_move_from_corner() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        // 0x8014E640: d-pad bits by the opponent's dir (u16), the index unchecked.
        if (b->mode == ai_mode::WalkOutOfCorner) {
            u16 dpad = mem_u16((u32)(A_CORNER_DPAD + 2 * (s32)g_ai_opp->dir));
            b->pending = dpad;
            b->held = dpad;
        } else {
            u16 dpad = mem_u16((u32)(A_CORNER_DPAD + 2 * (s32)g_ai_opp->dir));
            b->pending = 0;
            b->held = (u16)(dpad | btn::CDown);
        }
        g_ai_cur_block->step++;
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state != state::Running) {  // run
            if (self_state == state::RunningRopeRebound)  // run_rebound
                return;
            if (self_state != step) {  // not 1 (stand)
                b = g_ai_cur_block;
                b->mode = ai_mode::Think;
                b->step = 0;
                b->timer = 0;
                b->opp_state = (s16)g_ai_opp->state;
                b->flags = (u16)(b->flags & 0xFFFC);
                return;
            }
            if (b->mode == ai_mode::WalkOutOfCornerAlternate) {
                u16 where = b->flags;
                b->mode = ai_mode::Think;
                b->step = 0;
                b->timer = 0;
                b->flags = (u16)(where & 0xFFFC);
                b->opp_state = (s16)g_ai_opp->state;
                return;
            }
            b->held = b->pending;
        }
        Wrestler *o = g_ai_opp;
        if (o->state == state::TurnbucklePerch) {  // turnbuckle_perch
            u8 opp_act = o->act_flags;
            if ((u32)(opp_act - 1) < 2u || opp_act == 8) {
                b = g_ai_cur_block;
                // AiBlock +0x50: the corner distances by the opponent's dir. The original does not check the index.
                s16 dir = o->dir;
                if ((u32)dir >= 4) WM_UNDECOMPILED("ai_mode_49_move_from_corner: corner index out of range");
                f32 corner_dist;
                std::memcpy(&corner_dist, &b->corners[dir], 4);
                if (!((f64)corner_dist < 160.0))
                    return;
                if (g_ai_self->state == state::Standing) {  // stand
                    u16 where = b->flags;
                    b->mode = ai_mode::EngageNearbyOpponent;
                    b->step = 0;
                    b->timer = 0;
                    b->opp_state = (s16)o->state;
                    b->flags = (u16)(where & 0xFFFC);
                    return;
                }
                b->pressed = btn::DPad;
                b->step++;
                return;
            }
        }
        if (g_ai_self->state != state::Standing) {  // not stand
            b = g_ai_cur_block;
            b->pressed = btn::DPad;
            b->step++;
            return;
        }
        b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->timer = 0;
        b->opp_state = (s16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
        return;
    }
    if (step != 2)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state == state::Running) {  // run
        b->pressed = btn::DPad;
        return;
    }
    if (self_state == state::RunningRopeRebound)  // run_rebound
        return;
    u16 where = b->flags;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->timer = 0;
    b->flags = (u16)(where & 0xFFFC);
    b->opp_state = (s16)g_ai_opp->state;
}

// N64 0x80113FB8: AI mode 53: walk to the tag partner on the apron.
// - First: the mode ends (mode 0) when apron_walk_dpad says so for the partner's slot or the partner is not
//   on the apron (flags40 0x10).
// - Step 0: sets mode_timer 48 and keeps the d-pad bits (0x8014E670) for the direction from the CPU's point to
//   the partner's in pending.
// - Step 1: holds them while mode_timer counts down (at 0, back to step 0); within 80 of the partner it
//   presses C-up (8) if the partner is in state 1 (stand) or 153 (apron_partner), else ends the mode.
// - Whenever the CPU is not in state 1 afterwards, the mode ends.
void ai_mode_53_apron_walk() {
    // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
    u32 partner_index = (mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u;
    if (partner_index >= 4) WM_UNDECOMPILED("ai_mode_53_apron_walk: A_AI_PARTNER is not a wrestler record");
    Wrestler *partner = &g_wrestlers[partner_index];
    bool end = false;
    if ((u8)apron_walk_dpad(partner->slot) != 0 || !(partner->flags40 & flags40::OnApron)) {
        end = true;
    } else {
        AiBlock *b = g_ai_cur_block;
        s16 step = (s16)b->step;
        if (step == 0) {
            b->mode_timer = 48;
            // A_AI_SELF_POINT (RDRAM), copied to a host temporary.
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            s32 direction = dir8_to(&self_point, &partner->point_120);
            b = g_ai_cur_block;
            // 0x8014E670: the d-pad bits of the eight directions, indexed by the s16 of the direction unchecked.
            b->pending = mem_u16((u32)(A_DIR8_BUTTONS + 2 * (s32)(s16)direction));
            b->step++;
            return;
        }
        if (step != 1)
            return;
        u16 timer = (u16)(b->mode_timer - 1);
        u16 dpad = b->pending;
        b->mode_timer = timer;
        b->held = dpad;
        if ((s16)timer <= 0) {
            b->step = 0;
        } else {
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            f32 distance = vec_xz_offset(&self_point, &partner->point_120, nullptr);
            if ((f64)distance < 80.0) {
                s16 partner_state = partner->state;
                if (!(partner_state == state::Standing || partner_state == state::ApronPartnerWaiting)) {  // stand / apron_partner
                    end = true;
                } else {
                    g_ai_cur_block->pressed = btn::CUp;
                }
            }
        }
        if (!end && g_ai_self->state == state::Standing)  // stand
            return;
        end = true;
    }
    if (end) {
        AiBlock *b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->timer = 0;
        b->opp_state = (s16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
    }
}

// N64 0x8011413C: AI mode 54: get to the opponent outside the ring. A six-step switch on the step.
// - step 0: ends the mode (mode 0) unless the opponent is outside (flags40 0x20) and not in state 122
//   (climb_onto) / 159. With the CPU's attrs record +0x34 bit 0x04, hands over to ai_go_outside_steps (mode ends
//   when it returns 0). Else measures the room past the opponent's zone side (230 -/+ the CPU's x or z by
//   zone_opp 0..3): more than 260 steps on, else holds the zone's d-pad bits (0x8014E638).
// - step 1: holds C-down (4) and steps on.
// - step 2: state 3 (run) holds A; state 4 (run_rebound) jumps to step 4; state 124 (running_target_move)
//   steps on; else the mode ends.
// - step 3: waits in state 124, else the mode ends.
// - step 4: by the CPU's state: 3 holds and presses R (16); 4 waits; 6 / 51 call ai_stick_taunt unless trait 39
//   is 2 or flags_ee has 0x02; 27 steps on; else the mode ends.
// - step 5: waits in state 27 (taunt), else the mode ends.
void ai_mode_54_go_outside() {
    s16 step = (s16)g_ai_cur_block->step;
    bool end = false;
    switch (step) {
    case 0: {
        Wrestler *o = g_ai_opp;
        if (!(o->flags40 & flags40::OnFloor) || o->state == state::ClimbOnto || o->state == state::ThroughRopesIntoRing) {  // 122 climb_onto
            AiBlock *b = g_ai_cur_block;
            u16 where = b->flags;
            b->mode = ai_mode::Think;
            b->step = 0;
            b->timer = 0;
            b->opp_state = (s16)o->state;
            b->flags = (u16)(where & 0xFFFC);
            return;
        }
        // attrs: an N64 pointer to the CPU's attribute record; +0x34 a flag word there.
        if (mem_u32(g_ai_self->attrs + 0x34) & 0x4) {
            if ((u8)ai_go_outside_steps() == 0)
                end = true;
            else
                return;
            break;
        }
        f32 room;
        switch (g_ai_cur_block->zone_opp) {
        case 0:
            room = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT + 8));
            break;
        case 1:
            room = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT));
            break;
        case 2:
            room = (f32)((f64)mem_f32(A_AI_SELF_POINT + 8) + 230.0);
            break;
        case 3:
            room = (f32)((f64)mem_f32(A_AI_SELF_POINT) + 230.0);
            break;
        default:
            // ? Any other zone_opp compares whatever f0 held on entry; not expressible.
            WM_UNDECOMPILED("ai_mode_54_go_outside: zone_opp outside 0..3 compares a stale f0");
        }
        if (260.0 < (f64)room) {
            g_ai_cur_block->step++;
            return;
        }
        AiBlock *b = g_ai_cur_block;
        // 0x8014E638: d-pad bits by zone_opp (u16), the index unchecked.
        b->held = mem_u16((u32)(A_SIDE_IN_DPAD + 2 * (s32)b->zone_opp));
        return;
    }
    case 1: {
        AiBlock *b = g_ai_cur_block;
        b->held = btn::CDown;
        b->step++;
        return;
    }
    case 2: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run_rebound
            g_ai_cur_block->step = 4;
            return;
        }
        if (self_state < state::HitByRunner) {
            if (self_state == state::Running) {  // run
                g_ai_cur_block->held = btn::A;
                return;
            }
            end = true;
        } else {
            if (self_state == state::RunningMoveOffTheSide) {  // running_target_move
                g_ai_cur_block->step++;
                return;
            }
            end = true;
        }
        break;
    }
    case 3:
        if (g_ai_self->state == state::RunningMoveOffTheSide)  // running_target_move
            return;
        end = true;
        break;
    case 4: {
        s16 state_index = (s16)(u16)(g_ai_self->state - state::Running);
        if ((u32)(s32)state_index >= 49u) {
            end = true;
            break;
        }
        // Jump table 0x801511E0, by state - 3.
        switch (state_index) {
        case 0: {  // state 3 run
            AiBlock *b = g_ai_cur_block;
            b->held = btn::R;
            b->pressed = btn::R;
            return;
        }
        case 1:  // state 4 run_rebound
            return;
        case 3:   // state 6 run_r_move
        case 48:  // state 51 settle
            if (mem_s8(A_AI_TRAIT_39) == 2)
                return;
            if (g_ai_self->flags_ee & flags_ee::Special)
                return;
            ai_stick_taunt();
            return;
        case 24:  // state 27 taunt
            g_ai_cur_block->step++;
            return;
        default:
            end = true;
            break;
        }
        break;
    }
    case 5:
        if (g_ai_self->state == state::Taunt)  // taunt
            return;
        end = true;
        break;
    default:
        return;
    }
    if (end) {
        AiBlock *b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->timer = 0;
        b->opp_state = (s16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
    }
}

// N64 0x80115C2C: AI mode 63: ends the mode (mode 0) once the CPU's point z (A_AI_SELF_POINT + 8) is under
// 330, then holds d-pad down (1024) either way.
void ai_mode_63_walk_down() {
    if ((f64)mem_f32(A_AI_SELF_POINT + 8) < 330.0) {
        AiBlock *b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->timer = 0;
        b->opp_state = (s16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
    }
    g_ai_cur_block->held = btn::DDown;
}

// N64 0x80115E70: AI modes 65-68, a strike plan on a downed opponent (ai_decide_finisher sets them for
// plans 209 / 210 / 213 / 214). Step 0 clears the block's +0x68 and presses C-left (the turn-over) when the
// opponent's flags8a bit 0x01 is set (modes 65 / 67) or clear (66 / 68), else skips to step 3; step 1 waits
// for its own state 0x39; step 2 for standing again; step 3, with the opponent's flags40 bit 0x200, goes on
// (modes 67 / 68 without flags40 0x400 go to mode 86 returning to this mode); step 4 presses B with
// flags40 0x200; step 5 waits out state 0x6C. Any other turn of events goes back to mode 0.
// - Step 0: +0x68 = 0; 65 / 67: flags8a 0x01 C-left and step 1, else step 3; 66 / 68 the other way round.
// - Step 1: state 0x39 step 2, else mode 0.
// - Step 2: state 1 step 3; states 0x33 / 0x39 / 0x51 wait; else mode 0.
// - Step 3: opponent without flags40 0x200 mode 0; 65 / 66 step 4; 67 / 68: flags40 0x400 step 4, else
//   mode 86 with +0x68 = this mode.
// - Step 4: opponent flags40 0x200: B and step 5; else mode 0.
// - Step 5: state 0x6C waits; else mode 0.
void ai_mode_65_c_left_at_downed_opponent() {
    // Entering mode 0, as the original writes it inline: mode, step and timer 0, the opponent's state,
    // +0x64 bits 0x03 cleared.
    auto set_mode_0 = [] {
        AiBlock *b = g_ai_cur_block;
        u16 where = b->flags;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->timer = 0;
        b->opp_state = (s16)(u16)g_ai_opp->state;
        b->flags = (u16)(where & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    switch ((s16)b->step) {
    case 0: {
        s16 mode = b->mode;
        b->return_mode = 0;  // +0x68: the mode's argument (the return mode)
        bool flip_when_set;
        if (mode == ai_mode::CLeftAtDownedOpponentVariant1 || mode == ai_mode::CLeftAtDownedOpponentVariant3)
            flip_when_set = true;
        else if (mode == ai_mode::CLeftAtDownedOpponentVariant2 || mode == ai_mode::CLeftAtDownedOpponentVariant4)
            flip_when_set = false;
        else
            return;
        bool face_down = (g_ai_opp->flags8a & flags8a::FaceDown) != 0;
        if (face_down == flip_when_set) {
            b = g_ai_cur_block;
            b->held = btn::CLeft;  // 2
            b->step = (u16)(b->step + 1);
        } else {
            g_ai_cur_block->step = 3;
        }
        return;
    }
    case 1:
        if (g_ai_self->state == state::FlipDownedOpponentAttacker) {  // 0x39 cover_approach (No Mercy's flip of a downed opponent)
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        set_mode_0();
        return;
    case 2: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::SettleAfterAnimation || self_state == state::FlipDownedOpponentAttacker || self_state == state::CrouchAfterGetUp)  // 0x33 settle, 0x39, 0x51: wait
            return;
        if (self_state == state::Standing) {  // stand
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        set_mode_0();
        return;
    }
    case 3: {
        Wrestler *o = g_ai_opp;
        u16 opp_location = o->flags40;
        if (!(opp_location & flags40::Down)) {
            set_mode_0();
            return;
        }
        b = g_ai_cur_block;
        s16 mode = b->mode;
        if (mode < ai_mode::CLeftAtDownedOpponentVariant1)
            return;
        if (mode < ai_mode::CLeftAtDownedOpponentVariant3) {  // 65 / 66
            b->step = (u16)(b->step + 1);
            return;
        }
        if (mode >= ai_mode::CLeftOrStrikeAtDownedOpponentVariant1)
            return;
        // 67 / 68
        if (opp_location & flags40::Sitting) {
            b->step = (u16)(b->step + 1);
            return;
        }
        u16 where = b->flags;
        b->mode = ai_mode::PickUpDownedOpponent;                       // ai_mode_86_pickup
        b->return_mode = mode;       // +0x68: return to this mode
        b->step = 0;
        b->timer = 0;
        b->opp_state = (s16)(u16)o->state;
        b->flags = (u16)(where & 0xFFFC);
        return;
    }
    case 4:
        if (g_ai_opp->flags40 & flags40::Down) {
            b = g_ai_cur_block;
            b->held = btn::B;  // 0x4000
            b->step = (u16)(b->step + 1);
            return;
        }
        set_mode_0();
        return;
    case 5:
        if (g_ai_self->state == state::BareHandedGroundAttack)  // 0x6C state_28_weapon_ground_attack: wait
            return;
        set_mode_0();
        return;
    default:
        return;
    }
}

// N64 0x80116F8C: AI mode 80: C-down, then while running (state 3) within the CPU's reach (the CPU list
// block's f32 at 0x8016EB40 + 120 x slot) either the d-pad (opponent in state 0x7A / 0x9F) or A pressed and
// held; then waits out state 0x81. Leaving state 3 (step 1) or 0x81 (step 2) goes to mode 0.
// - Step 0: C-down, step 1.
// - Step 1: not running mode 0; within reach: opponent state 0x7A / 0x9F pressed d-pad, else A pressed
//   and held and step 2.
// - Step 2: state 0x81 waits, else mode 0.
void ai_mode_80_run_attack() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->held = btn::CDown;  // 4
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        if (self->state == state::Running) {  // run
            // the CPU list block (0x8016EAE0, 120 bytes a slot) +0x60: a reach
            if (!(b->dist_p < mem_f32(A_AI_RUN_ATTACK_REACH + 120u * (u32)(s32)self->slot)))
                return;
            s16 opp_state = g_ai_opp->state;
            if (opp_state == state::ClimbOnto || opp_state == state::ThroughRopesIntoRing) {  // 0x7A climb_onto, 0x9F
                b->pressed = btn::DPad;  // 0xF00
                return;
            }
            b->pressed = btn::A;  // 0x8000
            b->held = btn::A;
            b->step = (u16)(b->step + 1);
            return;
        }
    } else if (step == 2) {
        if (g_ai_self->state == state::ApronDiveMove272)  // 0x81 state_80_apron_dive_move271: wait
            return;
    } else {
        return;
    }
    // mode 0, written inline
    u16 where = b->flags;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->timer = 0;
    b->flags = (u16)(where & 0xFFFC);
    b->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x801173C8: AI mode 82: when ai_side_target finds a side in reach (its record at 0x80158970: side
// s16 at +0, frames s8 at +2), waits ai_counter_run_wait_frames's frame count while the opponent's situation is
// 5, then holds that side's d-pad bits (0x8014E630) with C-down; then presses A (situation 5) or the d-pad in
// state 3, and waits out states 4 / 0x83.
// - Step 0: ai_side_target(0x80158970) fails: mode 0; else mode_timer = ai_counter_run_wait_frames(frames), step 1.
// - Step 1: situation not 5: mode 0; timer above 0 counts down; else the side's d-pad | C-down held, step 2.
// - Step 2: states 4 / 0x83 step 3; state 3: A pressed (situation 5) else d-pad pressed; else mode 0.
// - Step 3: states 4 / 0x83 wait; state 3 d-pad pressed; else mode 0.
void ai_mode_82_run_to() {
    auto set_mode_0 = [] {
        AiBlock *b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->timer = 0;
        b->opp_state = (s16)(u16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        // 0x80158970: ai_side_target's out record (side s16 at +0, frames s8 at +2)
        if (!(u8)ai_side_target(0x80158970)) {
            set_mode_0();
            return;
        }
        s16 frames = ai_counter_run_wait_frames(mem_s8(0x80158972));
        b = g_ai_cur_block;
        b->mode_timer = (u16)frames;
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step == 1) {
        if (b->sit_opp != 5) {
            set_mode_0();
            return;
        }
        s16 timer = (s16)b->mode_timer;
        if (timer > 0) {
            b->mode_timer = (u16)(timer - 1);
            return;
        }
        // 0x8014E630: the d-pad bits by side (u16)
        u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(0x80158970));
        b->step = (u16)(b->step + 1);
        b->held = (u16)(dpad | btn::CDown);
        return;
    }
    if (step == 2) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound || self_state == state::RunningFlyingMove) {  // 4 run_rebound, 0x83 running_move
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        if (self_state == state::Running) {  // run
            if (b->sit_opp == 5)
                b->pressed = btn::A;  // 0x8000
            else
                b->pressed = btn::DPad;  // 0xF00
            return;
        }
        set_mode_0();
        return;
    }
    if (step == 3) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound || self_state == state::RunningFlyingMove)  // wait
            return;
        if (self_state == state::Running) {  // the asm compares the state with the step (3)
            b->pressed = btn::DPad;  // 0xF00
            return;
        }
        set_mode_0();
        return;
    }
}

// N64 0x80117B44: AI mode 84: heads for the corner the opponent is in (quad_opp): holds that corner's d-pad
// bits (0x8014E640) with C-down (also kept as pending), and while the opponent's situation stays 8 and it
// stands, goes on once within 60 of the corner (0x8014E5B0); then presses A when its own +0x88 d-pad word
// has the corner's bits, and after state 0x7F waits for state 3 to press the d-pad.
// - Step 0: held = pending = corner d-pad | C-down, step 1.
// - Step 1: situation not 8: mode 0; state 4 step 3; state 1: within 60 of the corner step 2, else held =
//   pending; states 3 / 0x33 wait; states 0xA2 / 0xA3 held = pending; else mode 0.
// - Step 2: state 1: situation not 8 mode 0, else held = corner d-pad and A pressed when +0x88 has it;
//   state 0x7F step 3; else mode 0.
// - Step 3: states 4 / 0x7F wait; state 3 d-pad pressed; else mode 0.
void ai_mode_84_go_to_corner() {
    auto set_mode_0 = [] {
        AiBlock *b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->timer = 0;
        b->opp_state = (s16)(u16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    s16 corner = b->quad_opp;  // lhu, used as s16
    // 0x8014E640: the d-pad bits by ring corner (u16)
    u32 corner_dpad_addr = A_CORNER_DPAD + 2u * (u32)(s32)corner;
    if (step == 0) {
        u16 buttons = (u16)(mem_u16(corner_dpad_addr) | btn::CDown);
        b->pending = buttons;
        b->held = buttons;
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step == 1) {
        if (b->sit_opp != 8) {
            set_mode_0();
            return;
        }
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run_rebound
            b->step = 3;
            return;
        }
        if (self_state < state::HitByRunner) {
            if (self_state == state::Standing) {  // stand (the asm compares the state with the step, 1)
                Vec3 corner_point;  // sp+16: y is not written by the original (vec_xz_offset reads x / z)
                corner_point.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)corner);  // the ring corners, (x, z) f32 pairs
                corner_point.y = 0.0f;
                corner_point.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)corner);
                // A_AI_SELF_POINT: the CPU's perceived point (RDRAM), copied to a host temporary.
                Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
                f32 dist = vec_xz_offset(&corner_point, &self_point, nullptr);
                if ((f64)dist < 60.0) {  // 0x801514F8
                    g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
                    return;
                }
                g_ai_cur_block->held = g_ai_cur_block->pending;
                return;
            }
            if (self_state == state::Running)  // run: wait
                return;
            set_mode_0();
            return;
        }
        if (self_state == state::SettleAfterAnimation)  // 0x33 settle: wait
            return;
        if (self_state < state::LeapOverDownedOpponent || self_state >= state::RunningGrappleAttacker) {  // the asm tests < 51, >= 164, < 162 in turn
            set_mode_0();
            return;
        }
        // 0xA2 leapfrog / 0xA3 run_dodge
        g_ai_cur_block->held = g_ai_cur_block->pending;
        return;
    }
    if (step == 2) {
        Wrestler *self = g_ai_self;
        s16 self_state = self->state;
        if (self_state == state::Standing) {  // stand
            if (b->sit_opp != 8) {
                set_mode_0();
                return;
            }
            b->held = mem_u16(corner_dpad_addr);
            u16 dpad = mem_u16(corner_dpad_addr);
            if (self->dpad_held & dpad)  // +0x88: No Mercy's dpad_held
                b->pressed = btn::A;  // 0x8000
            return;
        }
        if (self_state == state::AerialAttackAtDownedOpponent) {  // 0x7F state_7E_apron_move
            b->step = (u16)(step + 1);
            return;
        }
        set_mode_0();
        return;
    }
    if (step == 3) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound || self_state == state::AerialAttackAtDownedOpponent)  // wait
            return;
        if (self_state == state::Running) {  // the asm compares the state with the step (3)
            b->pressed = btn::DPad;  // 0xF00
            return;
        }
        set_mode_0();
        return;
    }
}

// N64 0x80117DE8: AI mode 85: with flags_ee 0x04 pushes the stick up (stick_y 80) into state 0x1B (taunt);
// once flags_ee 0x08 is set there, within 130 goes to mode 2, else mode 0.
// - Step 0: flags_ee 0x04: stick_y 80, step 1; else mode 0.
// - Step 1: stick_y 80; not in state 0x1B mode 0; flags_ee 0x08: within 130 mode 2, else mode 0.
void ai_mode_85_finisher_taunt() {
    auto set_mode = [](s16 mode) {
        AiBlock *b = g_ai_cur_block;
        b->mode = mode;
        b->step = 0;
        b->timer = 0;
        b->opp_state = (s16)(u16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        if (!(g_ai_self->flags_ee & flags_ee::FinisherMode)) {
            set_mode(ai_mode::Think);
            return;
        }
        b->stick_y = 80;
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    b->stick_y = 80;
    Wrestler *self = g_ai_self;
    if (self->state != state::Taunt) {  // 0x1B taunt
        set_mode(ai_mode::Think);
        return;
    }
    if (!(self->flags_ee & flags_ee::FinisherTauntBoost))
        return;
    if ((f64)g_ai_cur_block->dist_p < 130.0) {  // 0x80151500
        set_mode(ai_mode::GrappleApproach);  // ai_mode_2_grapple_approach
        return;
    }
    set_mode(ai_mode::Think);
}

// N64 0x80117F28: AI mode 87: in states 0x5B / 0x5F holds the buttons of the first entry of the table at
// 0x8014DB54 ({s16 threshold, u16 buttons}, ended by -1) whose threshold the random roll does not pass (0
// when none); state 0x5D waits; any other state goes to mode 0.
void ai_mode_87_held_random_buttons() {
    s16 self_state = g_ai_self->state;
    if (self_state == state::MountTackleDefender)  // 0x5D: wait
        return;
    if (self_state != state::StrikeExchangeDefender && self_state != state::TackleStrikeExchangeDefender) {  // 0x5B, 0x5F
        AiBlock *b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->timer = 0;
        b->opp_state = (s16)(u16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
        return;
    }
    u32 entry = A_AI_RANDOM_DPAD;  // {s16 threshold, u16 buttons}, -1 ends it
    s32 roll = rand_pool_next();
    u16 buttons = 0;
    if (mem_s16(entry) != -1) {
        s16 low_roll = (s16)roll;
        for (;;) {
            if (!(mem_s16(entry) < low_roll)) {
                buttons = mem_u16(entry + 2);
                break;
            }
            entry += 4;
            if (mem_s16(entry) == -1)
                break;
        }
    }
    g_ai_cur_block->held = buttons;
}

// N64 0x80118020: AI mode 88: presses L, then waits out state 0x3F (place_up); then returns to the mode
// kept in +0x68 (step 1 when that is mode 2). Not reaching state 0x3F goes to mode 0 with +0x68 cleared.
// - Step 0: L, step 1.
// - Step 1: state 0x3F step 2; else +0x68 = 0 and mode 0.
// - Step 2: state 0x3F waits; else the +0x68 mode (step 1 if it is 2).
void ai_mode_88_corner_set_up() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->held = btn::L;  // 32
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step == 1) {
        if (g_ai_self->state == state::CornerPlaceOnTopAttacker) {  // 0x3F place_up
            b->step = (u16)(step + 1);
            return;
        }
        u16 where = b->flags;
        b->return_mode = 0;  // +0x68: the return mode
        b->mode = ai_mode::Think;
        b->step = 0;
        b->timer = 0;
        b->flags = (u16)(where & 0xFFFC);
        b->opp_state = (s16)(u16)g_ai_opp->state;
        return;
    }
    if (step == 2) {
        if (g_ai_self->state == state::CornerPlaceOnTopAttacker)  // wait
            return;
        u16 next_mode = *(u16 *)&b->return_mode;  // +0x68: the return mode
        b->step = 0;
        b->timer = 0;
        b->mode = (s16)next_mode;
        b->flags = (u16)(b->flags & 0xFFFC);
        b->opp_state = (s16)(u16)g_ai_opp->state;
        if (b->return_mode == step)  // the asm compares with the step (2): returning to mode 2
            b->step = 1;
    }
}

// N64 0x8011884C: AI mode 94: walks at the opponent (the d-pad toward it, 0x8014E670 by direction) until
// within 90 (step 1; a change in the opponent's state resets the mode to 0 but the d-pad is still set), then
// presses L and waits out state 0x9B (spin_dazed); then returns to the mode kept in +0x68 (step 1 when that
// is mode 2). Not reaching state 0x9B goes to mode 0 with +0x68 cleared.
// - Step 0: within 90 step 1; the opponent's state changed: mode 0; held = the d-pad toward the opponent.
// - Step 1: L, step 2.
// - Step 2: state 0x9B step 3; else +0x68 = 0 and mode 0.
// - Step 3: state 0x9B waits; else the +0x68 mode (step 1 if it is 2).
void ai_mode_94_ropes_l_move() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        if ((f64)b->dist < 90.0)  // 0x80151530
            b->step = (u16)(step + 1);
        b = g_ai_cur_block;
        Wrestler *o = g_ai_opp;
        if (b->opp_state != o->state) {
            u16 where = b->flags;
            b->mode = ai_mode::Think;
            b->step = 0;
            b->timer = 0;
            b->opp_state = (s16)(u16)o->state;
            b->flags = (u16)(where & 0xFFFC);
        }
        // A_AI_SELF_POINT / A_AI_OPP_POINT: the perceived points (RDRAM), copied to host temporaries.
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        s32 direction = dir8_to(&self_point, &opp_point);
        // 0x8014E670: the d-pad bits by direction (u16)
        g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)direction);
        return;
    }
    if (step == 1) {
        b->held = btn::L;  // 32
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step == 2) {
        if (g_ai_self->state == state::SpinDazedOpponentAttacker) {  // 0x9B spin_dazed
            b->step = (u16)(step + 1);
            return;
        }
        u16 where = b->flags;
        b->return_mode = 0;  // +0x68: the return mode
        b->mode = ai_mode::Think;
        b->step = 0;
        b->timer = 0;
        b->flags = (u16)(where & 0xFFFC);
        b->opp_state = (s16)(u16)g_ai_opp->state;
        return;
    }
    if (step == 3) {
        if (g_ai_self->state == state::SpinDazedOpponentAttacker)  // wait
            return;
        u16 next_mode = *(u16 *)&b->return_mode;  // +0x68: the return mode
        b->step = 0;
        b->timer = 0;
        b->mode = (s16)next_mode;
        b->flags = (u16)(b->flags & 0xFFFC);
        b->opp_state = (s16)(u16)g_ai_opp->state;
        if (b->return_mode == ai_mode::GrappleApproach)  // returning to mode 2
            b->step = 1;
    }
}

// N64 0x80119AA8: AI modes 101-104: a run-in move.
// - Step 0 looks the mode up in the table at 0x8014DDA4 ({s16 mode, s16 list entry, u16 buttons},
//   4 entries): the buttons go to pending and the CPU list block's f32 for that entry
//   (0x8016EAE0 + 120 x slot + 8 x entry) to 0x80158978 (a reach). Modes 101 / 102 then hold C-down and go
//   to step 3; 103 / 104 go to step 3 when already running, else hold the d-pad toward the opponent's side
//   (0x8014E638) with C-down (side d-pad | C-down) and go to step 1.
// - Steps 1 / 2 follow the run (states 3 / 4). Step 1: state 3 waits, 4 step 2, else mode 0. Step 2:
//   state 3 step 3, 4 waits, else mode 0.
// - Step 3: state 4 step 4. Running (state 3) in state step 2, it either answers a striker / grappler
//   (situation 6 / 10) within 170 after a skill roll with R or L (50%) and step 4, or within the reach + 100
//   holds pending (held = pending), step 4. Other states mode 0.
// - Step 4: states 4 / 7 wait; state 3 presses the d-pad; else mode 0.
// - Any other state goes to mode 0.
void ai_mode_101_running() {
    auto set_mode_0 = [] {
        AiBlock *block = g_ai_cur_block;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->timer = 0;
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    switch ((s16)block->step) {
    case 0: {
        s16 mode = block->mode;
        for (s8 i = 0; i < 4; i++) {
            u32 entry = 0x8014DDA4 + 6u * (u32)(s32)i;  // {s16 mode, s16 list entry, u16 buttons}
            if (mem_s16(entry) != mode)
                continue;
            s32 slot = g_ai_self->slot;
            s16 list_entry = mem_s16(entry + 2);
            // the CPU list block (0x8016EAE0, 120 bytes a slot), 8 bytes an entry: its f32
            u32 reach = mem_u32(A_AI_MOVE_REACH + 8u * (u32)(15 * slot + list_entry));
            block->pending = mem_u16(entry + 4);
            mem_w32(0x80158978, reach);  // ? an f32 global (the reach for step 3), copied with lwc1 / swc1
            break;
        }
        block = g_ai_cur_block;
        mode = block->mode;
        if (mode < ai_mode::RunWithMoveVariant1)
            return;
        if (mode < ai_mode::RunWithMoveVariant3) {  // 101 / 102
            block->held = btn::CDown;  // 4
            block->step = 3;
            return;
        }
        if (mode >= ai_mode::CLeftTurningAway)
            return;
        // 103 / 104
        if (g_ai_self->state == state::Running) {  // run
            block->step = 3;
            return;
        }
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        s32 side = (s16)dir8_to(&self_point, &opp_point) / 2;
        // ? 0x8014E638: d-pad bits by side (u16), the table after 0x8014E630's
        u16 dpad = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)side);
        block = g_ai_cur_block;
        block->held = (u16)(dpad | btn::CDown);
        block->step = 1;
        return;
    }
    case 1: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running)  // run: wait
            return;
        if (self_state == state::RunningRopeRebound) {  // run_rebound
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        set_mode_0();
        return;
    }
    case 2: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        if (self_state == state::RunningRopeRebound)  // wait
            return;
        set_mode_0();
        return;
    }
    case 3: {
        Wrestler *self = g_ai_self;
        s16 self_state = self->state;
        if (self_state == state::RunningRopeRebound) {
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        if (self_state != state::Running) {
            set_mode_0();
            return;
        }
        if (self->state_step != 2)
            return;
        block = g_ai_cur_block;
        if ((f64)block->dist_p < 170.0 && (u8)chance_check(block->skill)) {  // 0x80151580
            s16 opp_situation = g_ai_cur_block->sit_opp;
            if (opp_situation == 6 || opp_situation == 10) {
                if ((u8)chance_check(500))
                    g_ai_cur_block->held = btn::R;  // 16
                else
                    g_ai_cur_block->held = btn::L;  // 32
                g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
                return;
            }
        }
        block = g_ai_cur_block;
        // dist < reach + 100.0 (0x80151588), the reach from 0x80158978
        if ((f64)block->dist < (f64)mem_f32(0x80158978) + 100.0) {
            u16 step_next = (u16)(block->step + 1);
            block->held = block->pending;
            block->step = step_next;
        }
        return;
    }
    case 4: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound || self_state == state::RunningShoulderBlock)  // run_rebound, running_shoulder_block: wait
            return;
        if (self_state == state::Running) {
            g_ai_cur_block->pressed = btn::DPad;  // 0xF00
            return;
        }
        set_mode_0();
        return;
    }
    default:
        return;
    }
}

// N64 0x80119E3C: AI mode 105, a ground grapple from ai_decide_finisher, returning to the mode kept in +0x68
// (74-77 / 90-93, looked up in the table at 0x8014DDBC: {s16 move, s16 mode}, 8 entries).
// - Step 0 measures itself and the opponent against the ring centre (0x80158980, a point the mode keeps,
//   set to (0, 0)). Return mode 5 and ai_tag_corner_check: step 4.
// - Step 0, the move table pass: a move whose record has bit 0x200 tries ai_tag_corner_check (step 4) or,
//   with the opponent beyond 75 of the centre, step 1.
// - Step 0, then: the opponent within 75 returns at once; return mode 74 with anim table value 2507 goes on
//   (step 1); with +0x64 bit 0x10, rule 0x02 and +0x12 set, the opponent closer to the centre than itself
//   returns, else a roll (0 / 50 / 150 / 200 / 300 / 1000 by the weak-opponent byte, the traits and the
//   slot's plan) goes on.
// - Step 1, standing (else return), sets the centre (0, 0) and holds C-left and the d-pad from the opponent
//   to the centre (C-left | d-pad opponent->centre); step 2.
// - Step 2 (states 0x49 / 0x4B, else return) keeps C-left | d-pad up until the opponent is within 75 of the
//   point (step 3).
// - Step 3 waits out the hold: states 0x49 / 0x4B / 0x33 / 0x51 wait; else return.
// - Step 4, standing (else return), aims at the partner's zone point (0x8014DDDC): step 1 when the partner's
//   ring_zone bit 0x2 matches the slot's bit 0x2; the point from the partner's zone; C-left | d-pad
//   self->point; step + 1.
// - Step 5 (states 0x49 / 0x4B, else return) keeps C-left and the d-pad toward it (self->point) until within
//   60 or +0x88 holds the side d-pad of the partner's opposite side (zone ^ 1) (step 3).
// - Anything else returns.
void ai_mode_105_c_left_turn() {
    // Returning to the mode kept in +0x68, as the original writes it inline.
    auto set_return_mode = [] {
        AiBlock *block = g_ai_cur_block;
        u16 back_mode = *(u16 *)&block->return_mode;  // +0x68: the return mode
        block->step = 0;
        block->timer = 0;
        block->mode = (s16)back_mode;
        block->flags = (u16)(block->flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
    };
    // 0x80158980: the mode's target point (x at +0, z at +8; y is not written here), in RDRAM.
    auto target_point = [] {
        Vec3 point = {mem_f32(0x80158980), mem_f32(0x80158984), mem_f32(0x80158988)};
        return point;
    };
    auto self_point_now = [] {
        Vec3 point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        return point;
    };
    auto opp_point_now = [] {
        Vec3 point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        return point;
    };
    // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
    auto partner_rec = [] { return &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u]; };
    // 0x8014E670: the d-pad bits by direction (u16)
    auto dir_dpad = [](s32 dir) { return mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir); };

    AiBlock *block = g_ai_cur_block;
    switch ((s16)block->step) {
    case 0: {
        mem_w32(0x80158980, 0);  // the ring centre: x 0
        mem_w32(0x80158988, 0);  // z 0
        Vec3 self_point = self_point_now();
        Vec3 target = target_point();
        f32 self_dist = vec_xz_offset(&self_point, &target, nullptr);
        Vec3 opp_point = opp_point_now();
        target = target_point();
        f32 opp_dist = vec_xz_offset(&opp_point, &target, nullptr);
        if (g_ai_cur_block->return_mode == ai_mode::GoPinDownedOpponent && (u8)ai_tag_corner_check()) {
            g_ai_cur_block->step = 4;
            return;
        }
        for (s8 i = 0; i < 8; i++) {
            u32 entry = 0x8014DDBC + 4u * (u32)(s32)i;  // {s16 move, s16 return mode}
            if (g_ai_cur_block->return_mode != mem_s16(entry + 2))
                continue;
            s16 move = mem_s16(entry);
            // the move's record flags (moveset records, 32 bytes, 0x4480 bytes a slot)
            if (!(mem_u32(A_MOVESET_FLAGS + 0x4480u * (u32)(s32)g_ai_self->slot + 32u * (u32)(s32)move) & 0x200))
                continue;
            if ((u8)ai_tag_corner_check()) {
                g_ai_cur_block->step = 4;
                return;
            }
            if (75.0 < (f64)opp_dist) {  // 0x801515A8
                g_ai_cur_block->step = 1;
                return;
            }
            break;
        }
        if ((f64)opp_dist < 75.0) {  // 0x801515B0
            set_return_mode();
            return;
        }
        block = g_ai_cur_block;
        if (block->return_mode == ai_mode::ApproachDownedOpponentAndActVariant1) {
            s32 slot = g_ai_self->slot;
            s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)slot + 2u * 236u);  // move 236's animation
            // ? an s16 table at 0x80168440 by animation (No Mercy A_STYLE_ANIMS): +6619 == 9126, i.e. 2507
            if (mem_s16(A_STYLE_ANIMS + 2u * (u32)(s32)anim) + 6619 == 9126) {
                block->step = (u16)(block->step + 1);
                return;
            }
        }
        if (!(block->flags & ai_flags::BothInRing) || !(g_match_rules & match_rules::RopeBreak) ||
            *(s16 *)((u8 *)block + 0x12) == cpu_level::Easy) {  // +0x12: the CPU level
            set_return_mode();
            return;
        }
        if (opp_dist < self_dist) {  // the opponent nearer the centre (c.lt.s)
            set_return_mode();
            return;
        }
        s32 chance = 0;
        if (!(block->opp_down < 31)) {
            Wrestler *self = g_ai_self;
            s16 back_mode = block->return_mode;
            // the weak-opponent byte by slot (No Mercy 0x8016B718)
            if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) != 0) {
                if (back_mode == ai_mode::GoPinDownedOpponent) {
                    chance = 300;
                } else {
                    for (s8 i = 0; i < 8; i++) {
                        u32 entry = 0x8014DDBC + 4u * (u32)(s32)i;
                        if (back_mode != mem_s16(entry + 2))
                            continue;
                        s16 move = mem_s16(entry);
                        if (!(mem_u32(A_MOVESET_FLAGS + 0x4480u * (u32)(s32)self->slot + 32u * (u32)(s32)move) & 0x1E00))
                            continue;
                        // the slot's finish plan (0x8016EA72, s16 by slot) being this move
                        chance = (mem_s16(A_AI_FINISHER + 2u * (u32)(s32)self->slot) == move) ? 1000 : 150;
                        break;
                    }
                }
            } else {
                if (back_mode == ai_mode::GoPinDownedOpponent) {
                    chance = 150;
                } else {
                    s8 trait_30 = mem_s8(A_AI_TRAIT_30);
                    s8 trait_31 = mem_s8(A_AI_TRAIT_31);
                    for (s8 i = 0; i < 8; i++) {
                        u32 entry = 0x8014DDBC + 4u * (u32)(s32)i;
                        if (back_mode != mem_s16(entry + 2))
                            continue;
                        s16 move = mem_s16(entry);
                        if (!(mem_u32(A_MOVESET_FLAGS + 0x4480u * (u32)(s32)self->slot + 32u * (u32)(s32)move) & 0x1E00))
                            continue;
                        if (trait_30 == 1)
                            chance = 200;
                        else if (trait_31 != 1)
                            chance = 50;
                        else
                            chance = 200;
                        break;
                    }
                }
            }
        }
        if (!(u8)chance_check(chance)) {
            set_return_mode();
            return;
        }
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    case 1: {
        if (g_ai_self->state != state::Standing) {  // stand
            set_return_mode();
            return;
        }
        block = g_ai_cur_block;
        mem_w32(0x80158980, 0);  // the ring centre
        mem_w32(0x80158988, 0);
        block->held = btn::CLeft;  // 2
        Vec3 opp_point = opp_point_now();
        Vec3 target = target_point();
        s32 dir = dir8_to(&opp_point, &target);
        block = g_ai_cur_block;
        u16 step_next = (u16)(block->step + 1);
        block->held = (u16)(block->held | dir_dpad(dir));
        block->step = step_next;
        return;
    }
    case 2: {
        s16 self_state = g_ai_self->state;
        if (self_state != state::GroundGrappleAttacker && self_state != state::GroundHoldAttacker) {  // 0x49 ground_grapple_approach, 0x4B hold
            set_return_mode();
            return;
        }
        Vec3 opp_point = opp_point_now();
        Vec3 target = target_point();
        f32 dist = vec_xz_offset(&opp_point, &target, nullptr);
        if ((f64)dist < 75.0) {  // 0x801515B8
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        g_ai_cur_block->held = btn::CLeft;  // 2
        opp_point = opp_point_now();
        target = target_point();
        s32 dir = dir8_to(&opp_point, &target);
        block = g_ai_cur_block;
        block->held = (u16)(block->held | dir_dpad(dir));
        return;
    }
    case 3: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::GroundGrappleAttacker || self_state == state::GroundHoldAttacker || self_state == state::SettleAfterAnimation || self_state == state::CrouchAfterGetUp)  // 0x49, 0x4B, 0x33 settle, 0x51: wait
            return;
        set_return_mode();
        return;
    }
    case 4: {
        Wrestler *self = g_ai_self;
        if (self->state != state::Standing) {  // stand
            set_return_mode();
            return;
        }
        // ? +0x68 of the partner's record is ring_zone (s16), tested here as a bit word (lhu, 0x2)
        if ((u8)self->slot & 0x2) {
            if (partner_rec()->ring_zone & 0x2)
                g_ai_cur_block->step = 1;
        } else {
            if (!(partner_rec()->ring_zone & 0x2))
                g_ai_cur_block->step = 1;
        }
        Wrestler *partner = partner_rec();
        // 0x8014DDDC: a point by zone ((x, z) f32 pairs), copied with lwc1 / swc1
        mem_w32(0x80158980, mem_u32(0x8014DDDC + 8u * (u32)(s32)partner->ring_zone));
        block = g_ai_cur_block;
        mem_w32(0x80158988, mem_u32(0x8014DDE0 + 8u * (u32)(s32)partner->ring_zone));
        block->held = btn::CLeft;  // 2
        Vec3 self_point = self_point_now();
        Vec3 target = target_point();
        s32 dir = dir8_to(&self_point, &target);
        block = g_ai_cur_block;
        u16 step_next = (u16)(block->step + 1);  // after a step = 1 above this is 2
        block->held = (u16)(block->held | dir_dpad(dir));
        block->step = step_next;
        return;
    }
    case 5: {
        s16 self_state = g_ai_self->state;
        if (self_state != state::GroundGrappleAttacker && self_state != state::GroundHoldAttacker) {  // 0x49, 0x4B
            set_return_mode();
            return;
        }
        Vec3 self_point = self_point_now();
        Vec3 target = target_point();
        f32 dist = vec_xz_offset(&self_point, &target, nullptr);
        bool arrived = (f64)dist < 60.0;  // 0x801515C0
        if (!arrived) {
            // 0x8014E630: the d-pad bits by side (u16), for the partner's ring_zone ^ 1
            s16 side = (s16)((u16)partner_rec()->ring_zone ^ 0x1);
            u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)side);
            if (g_ai_self->dpad_held & dpad)  // +0x88: No Mercy's dpad_held
                arrived = true;
        }
        if (arrived) {
            g_ai_cur_block->step = 3;
            return;
        }
        g_ai_cur_block->held = btn::CLeft;  // 2
        self_point = self_point_now();
        target = target_point();
        s32 dir = dir8_to(&self_point, &target);
        block = g_ai_cur_block;
        block->held = (u16)(block->held | dir_dpad(dir));
        return;
    }
    default:
        return;
    }
}

// N64 0x8011A6C8: AI mode 106: while the CPU is the grapple attacker (state 0x54) with flags78 0x80 set, it
// holds and presses L; otherwise it goes back to mode 0 (think).
void ai_mode_106_rear_lockup_l() {
    Wrestler *self = g_ai_self;
    if (self->state == state::LockupAttacker && (self->flags78 & flags78::Rear)) {  // state 0x54: grapple attacker
        AiBlock *block = g_ai_cur_block;
        block->pressed = btn::L;  // 32
        block->held = btn::L;
        return;
    }
    // Back to mode 0 (think): step 0, timer 0, the opponent's state, where-class bits 0x03 cleared.
    AiBlock *block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->timer = 0;
    block->opp_state = (s16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x8011A73C: AI mode 107: as mode 106 with C-up in place of L: while the CPU is the grapple attacker
// (state 0x54) with flags78 0x80 set, it holds and presses C-up; otherwise back to mode 0 (think).
void ai_mode_107_rear_lockup_c_up() {
    Wrestler *self = g_ai_self;
    if (self->state == state::LockupAttacker && (self->flags78 & flags78::Rear)) {  // state 0x54: grapple attacker
        AiBlock *block = g_ai_cur_block;
        block->pressed = btn::CUp;  // 8
        block->held = btn::CUp;
        return;
    }
    // Back to mode 0 (think).
    AiBlock *block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->timer = 0;
    block->opp_state = (s16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x8011A7B0: AI mode 108: run at a corner.
// - Step 0: flags_ee 0x02 or trait 39 (A_AI_TRAIT_39) == 2 end the mode (mode 0). Otherwise it presses
//   C-down and holds C-down with the corner d-pad (0x8014E648) for the opponent's quarter, or the next
//   quarter (quarter ^ 1) when the corner across from it (block +0x50, quarter ^ 2) is not beyond 100
//   (corner d-pad | C-down held); step 1.
// - Step 1 waits for the run: on the rebound (state 4) step 2; running (3) sets stick_y 80; states
//   0x1C / 0x33 (28 / 51) do nothing; anything else ends the mode (mode 0).
// - Step 2: running (state 3) presses the d-pad (0xF00); the rebound (state 4) waits; else the mode ends
//   (mode 0).
void ai_mode_108_special_move() {
    AiBlock *block = g_ai_cur_block;
    auto to_think = [&]() {
        block->mode = ai_mode::Think;
        block->step = 0;
        block->timer = 0;
        block->opp_state = (s16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    };
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        if ((g_ai_self->flags_ee & flags_ee::Special) || mem_s8(A_AI_TRAIT_39) == 2) {
            to_think();
            return;
        }
        u16 opp_quarter = (u16)block->quad_opp;  // lhu
        block->pressed = btn::CDown;             // 4
// +0x50: the distances to the four ring corners (f32[4], No Mercy's AI_CORNERS); the corner across
        // from the opponent's quarter. ? The index is not range-checked by the original.
        s16 across_quarter = (s16)(opp_quarter ^ 2);
        f32 across_dist;
        std::memcpy(&across_dist, (u8 *)block + 0x50 + 4 * across_quarter, 4);
        s16 run_quarter = (s16)(opp_quarter ^ 1);
        if (100.0 < (f64)across_dist)  // 0x801515C8
            run_quarter = (s16)opp_quarter;
        // 0x8014E648: the corner d-pad by quarter (u16; No Mercy A_CORNER_DPAD + 2 x (zone + 4))
        block->held = (u16)(mem_u16(A_CORNER_IN_DPAD + 2u * (u32)(s32)run_quarter) | btn::CDown);
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run rebound
            block->step = (u16)(step + 1);
            return;
        }
        if (self_state < state::HitByRunner) {
            if (self_state == state::Running) {  // run
                block->stick_y = 80;
                return;
            }
        } else if (self_state == state::CornerTaunt || self_state == state::SettleAfterAnimation) {  // states 0x1C (corner taunt), 0x33 (settle)
            return;
        }
        to_think();
        return;
    }
    if (step == 2) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {  // run
            block->pressed = btn::DPad;  // 0xF00
            return;
        }
        if (self_state == state::RunningRopeRebound)  // run rebound
            return;
        to_think();
    }
}

// N64 0x8011A984: AI mode 109: turn toward the opponent and walk, with a chance of a d-pad press.
// - Step 0 takes the CPU's side toward the opponent (dir8_to / 2, ^ 2), its distance from that side's edge
//   (230 less the point's x or z, or the point's x or z plus 230), and stores that side's d-pad (0x8014E630)
//   in a scratch halfword (0x80158990). In a match type with bits 0x20400, under 200 from the edge and on a
//   70% roll the d-pad is kept pending (pending = it), else pending is cleared (0); step 1.
// - Step 1: not standing (state 1): mode 0. Facing away (facing difference over 1024) and under 260
//   (perceived) holds L, L | the d-pad by attrs word +48 bit 0x80000, and ORs in the d-pad by bit 0x200000
//   on a 50% roll; step 2. Otherwise (facing, or not that near) ends the mode unless the opponent's
//   situation is 5 or 2 (which keep the mode), and holds pending (held = pending) unless the CPU's +0x88 word
//   has its bits (pending & self +0x88 is 0).
// - Step 2 waits for state 0x1D (29): step 3; else mode 0.
// - Step 3 waits for it to end: states 51 / 29 / 81 wait; else mode 9.
void ai_mode_109_l_vs_runner() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        // A_AI_SELF_POINT / A_AI_OPP_POINT: the perceived points (RDRAM), copied to host temporaries.
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        s32 side = ((s16)dir8_to(&self_point, &opp_point) / 2) ^ 2;
        // ? For a side outside 0-3 (dir8_to's 0-7 cannot give one) the original leaves f20 as its caller
        // had it; the decomp starts it at 0.
        f32 edge_dist = 0.0f;
        switch (side) {
        case ring_side::Far:
            edge_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT + 8));  // 0x801515D0
            break;
        case ring_side::Right:
            edge_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT));
            break;
        case ring_side::Near:
            edge_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT + 8) + 230.0);  // 0x801515D8
            break;
        case ring_side::Left:
            edge_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT) + 230.0);
            break;
        default:
            break;
        }
        // 0x8014E630: the side d-pad bits by ring zone (u16); 0x80158990: a scratch halfword holding it
        mem_w16(0x80158990, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)(s16)side));
        if ((g_match_type & (match_type::Cage | match_type::Elimination)) && (f64)edge_dist < 200.0 && (s8)chance_check(700)) {  // 0x801515E0
            AiBlock *cur = g_ai_cur_block;
            cur->pending = mem_u16(0x80158990);
            cur->step = (u16)(cur->step + 1);
            return;
        }
        AiBlock *cur = g_ai_cur_block;
        cur->pending = 0;
        cur->step = (u16)(cur->step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        if (self->state != state::Standing) {  // not standing
            block->mode = ai_mode::Think;
            block->step = 0;
            block->timer = 0;
            block->opp_state = (s16)g_ai_opp->state;
            block->flags = (u16)(block->flags & 0xFFFC);
            return;
        }
        s32 facing_diff = angle_diff(self->facing, g_ai_opp->facing);
        if (!(abs_i(facing_diff) < 1025)) {
            AiBlock *cur = g_ai_cur_block;
            if ((f64)cur->dist_p < 260.0) {  // 0x801515E8
                cur->held = btn::L;  // 32
                // the attrs record's word at +48 (RDRAM)
                if (mem_u32(g_ai_self->attrs + 48) & 0x80000)
                    cur->held = (u16)(mem_u16(0x80158990) | btn::L);
                if ((mem_u32(g_ai_self->attrs + 48) & 0x200000) && (s8)chance_check(500)) {
                    AiBlock *again = g_ai_cur_block;
                    again->held = (u16)(again->held | mem_u16(0x80158990));
                }
                AiBlock *again = g_ai_cur_block;
                again->step = (u16)(again->step + 1);
                return;
            }
        }
        AiBlock *cur = g_ai_cur_block;
        s16 opp_situation = cur->sit_opp;
        if (opp_situation != 5 && opp_situation != 2) {
            cur->mode = ai_mode::Think;
            cur->step = 0;
            cur->timer = 0;
            cur->opp_state = (s16)g_ai_opp->state;
            cur->flags = (u16)(cur->flags & 0xFFFC);
            cur = g_ai_cur_block;
        }
        u16 pending = cur->pending;
        // ? self +0x88 (u32, No Mercy's dpad_held by an earlier decomp's note) masks the pending d-pad
        if ((pending & g_ai_self->dpad_held) == 0)
            cur->held = pending;
        return;
    }
    if (step == 2) {
        if (g_ai_self->state == state::DuckingRunner) {  // state 0x1D
            block->step = (u16)(step + 1);
            return;
        }
        block->mode = ai_mode::Think;
        block->step = 0;
        block->timer = 0;
        block->opp_state = (s16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
        return;
    }
    if (step == 3) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::SettleAfterAnimation)  // state 0x33 (settle)
            return;
        if (self_state < state::LyingDown) {
            if (self_state == state::DuckingRunner)  // state 0x1D
                return;
        } else if (self_state == state::CrouchAfterGetUp) {  // state 0x51
            return;
        }
        AiBlock *cur = g_ai_cur_block;
        cur->mode = ai_mode::PartnerDecision;  // line up and run in with a strike
        cur->step = 0;
        cur->timer = 0;
        cur->opp_state = (s16)g_ai_opp->state;
        cur->flags = (u16)(cur->flags & 0xFFFC);
    }
}

// N64 0x8011AD74: AI modes 110 and 111: run toward the opponent's side.
// - Step 0 presses C-down and holds C-down with the side d-pad for the opponent's ring zone (0x8014E630);
//   step 1.
// - Step 1: on the rebound (state 4) step on; running (3) holds and presses C-up in mode 110, C-right in
//   mode 111; state 0x79 waits; else the mode ends.
// - Step 2: running presses the d-pad; the rebound waits; else the mode ends.
void ai_mode_110_cage_climb() {
    AiBlock *block = g_ai_cur_block;
    auto to_think = [](AiBlock *cur) {
        cur->mode = ai_mode::Think;
        cur->step = 0;
        cur->timer = 0;
        cur->opp_state = (s16)g_ai_opp->state;
        cur->flags = (u16)(cur->flags & 0xFFFC);
    };
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        Wrestler *o = g_ai_opp;
        block->pressed = btn::CDown;  // 4
        u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)o->ring_zone);  // the side d-pad by ring zone
        block->step = (u16)(block->step + 1);
        block->held = (u16)(dpad | btn::CDown);
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run rebound
            block->step = (u16)(step + 1);
            return;
        }
        if (self_state < state::HitByRunner) {
            if (self_state == state::Running) {  // run
                if (block->mode == ai_mode::CageClimbFromRun) {
                    block->pressed = btn::CUp;  // 8
                    block->held = btn::CUp;
                }
                AiBlock *cur = g_ai_cur_block;
                if (cur->mode == ai_mode::CageClimbFromRunAlternate) {
                    cur->pressed = btn::CRight;  // 1
                    cur->held = btn::CRight;
                }
                return;
            }
        } else if (self_state == state::DropDown) {  // state 0x79
            return;
        }
        to_think(g_ai_cur_block);
        return;
    }
    if (step == 2) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {  // run
            block->pressed = btn::DPad;  // 0xF00
            return;
        }
        if (self_state == state::RunningRopeRebound)  // run rebound
            return;
        to_think(block);
    }
}

// N64 0x8011AF0C: AI mode 112: from standing, walk off the rope the opponent's zone faces.
// - Step 0, standing (state 1): for the opponent in ring zone 0 / 2 holds d-pad left beyond x 180, right
//   below x -180; in zone 1 / 3 d-pad down beyond z 180, up below z -180; within those limits steps on
//   (another zone: nothing).
// - Step 1, standing: presses C-right and holds C-right with the side d-pad for the opponent's zone
//   (0x8014E630); state 0xAB waits; else the mode ends.
void ai_mode_112_walk_to_edge_then_c_right() {
    AiBlock *block = g_ai_cur_block;
    auto to_think = [&]() {
        block->mode = ai_mode::Think;
        block->step = 0;
        block->timer = 0;
        block->opp_state = (s16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    };
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        if (g_ai_self->state != state::Standing) {  // not standing
            to_think();
            return;
        }
        s16 zone = g_ai_opp->ring_zone;
        if (zone == ring_side::Right || zone == ring_side::Left) {
            f32 z = mem_f32(A_AI_SELF_POINT + 8);
            if (180.0 < (f64)z) {  // 0x80151600
                g_ai_cur_block->held = btn::DDown;  // 1024
                return;
            }
            if ((f64)z < -180.0) {  // 0x80151608
                g_ai_cur_block->held = btn::DUp;  // 2048
                return;
            }
        } else if (zone == ring_side::Far || zone == ring_side::Near) {
            f32 x = mem_f32(A_AI_SELF_POINT);
            if (180.0 < (f64)x) {  // 0x801515F0
                g_ai_cur_block->held = btn::DLeft;  // 512
                return;
            }
            if ((f64)x < -180.0) {  // 0x801515F8
                g_ai_cur_block->held = btn::DRight;  // 256
                return;
            }
        } else {
            return;
        }
        AiBlock *cur = g_ai_cur_block;
        cur->step = (u16)(cur->step + 1);
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Standing) {  // standing
            block->pressed = btn::CRight;  // 1
            block->held = (u16)(mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)g_ai_opp->ring_zone) | btn::CRight);
            return;
        }
        if (self_state == state::CageClimbStart)  // state 0xAB
            return;
        to_think();
    }
}

// N64 0x8011B6B8: AI mode 119: standing (state 1), presses C-up and holds d-pad down; in state 0x7A it waits;
// otherwise back to mode 0 (think).
void ai_mode_119_c_up_down() {
    s16 self_state = g_ai_self->state;
    if (self_state == state::Standing) {  // standing
        AiBlock *block = g_ai_cur_block;
        block->pressed = btn::CUp;  // 8
        block->held = btn::DDown;   // 1024
        return;
    }
    if (self_state == state::ClimbOnto)  // state 0x7A
        return;
    AiBlock *block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->timer = 0;
    block->opp_state = (s16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x8011B72C: AI mode 120: step 0 waits until the height difference to the opponent (block +0x3C) is
// under 40, then holds R and steps on; step 1 ends the mode unless the CPU is in state 0x4F.
void ai_mode_120_block_when_level() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        if ((f64)block->height_diff < 40.0) {  // 0x80151638
            block->held = btn::R;  // 16
            block->step = (u16)(block->step + 1);
        }
        return;
    }
    if (step == 1) {
        if (g_ai_self->state == state::Blocking)  // state 0x4F
            return;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->timer = 0;
        block->opp_state = (s16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    }
}

// N64 0x8011B7D0: AI mode 121: step 0 holds B and steps on; step 1 ends the mode unless the CPU is in state
// 0xB2.
void ai_mode_121_strike_from_cage_wall() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        block->held = btn::B;  // 0x4000
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 1) {
        if (g_ai_self->state == state::CageWallStrike)  // state 0xB2
            return;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->timer = 0;
        block->opp_state = (s16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    }
}

// N64 0x8011B854: AI mode 122: answer the opponent going over the ropes (state 0x7B).
// - Step 0: with the opponent in state 0x7B, the mode timer is set to the frames left in his animation less 6
//   less the CPU's count at 0x8016EAE4 (120 bytes a slot), step 1; otherwise the mode ends.
// - Step 1 counts the timer down; when it goes negative it holds B and steps on; until then, beyond 130
//   (block +0x44) it holds the d-pad toward the opponent (0x8014E670 by dir8_to's direction).
// - Step 2: state 0x22 holds B; state 0x23 / 0x27 wait; else the mode ends.
void ai_mode_122_timed_follow_up_strike() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        Wrestler *o = g_ai_opp;
        if (o->state == state::KnockedOverTopRope) {  // state 0x7B: over the ropes
            u16 frames = (u16)o->anim_frames_left;  // lhu
            block->mode_timer = frames;  // ? stored here and again below, as the asm does
            Wrestler *self = g_ai_self;
            // 0x8016EAE4: the CPU list block (0x8016EAE0, 120 bytes a slot) +4, u16
            u16 reach_frames = mem_u16(A_AI_MOVE_REACH_FRAMES + 120u * (u32)(s32)self->slot);
            block->step = (u16)(block->step + 1);
            block->mode_timer = (u16)(frames - 6 - reach_frames);
            return;
        }
        block->mode = ai_mode::Think;
        block->step = 0;
        block->timer = 0;
        block->opp_state = (s16)o->state;
        block->flags = (u16)(block->flags & 0xFFFC);
        return;
    }
    if (step == 1) {
        u16 timer = (u16)(block->mode_timer - 1);
        block->mode_timer = timer;
        if ((s16)timer < 0) {
            block->held = btn::B;  // 0x4000
            block->step = (u16)(block->step + 1);
            return;
        }
        if (130.0 < (f64)block->dist) {  // 0x80151640
            // A_AI_SELF_POINT / A_AI_OPP_POINT: the perceived points (RDRAM), copied to host temporaries.
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
            s16 dir = (s16)dir8_to(&self_point, &opp_point);
            // 0x8014E670: the d-pad by direction (u16 per dir8_to's 0-7)
            g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)dir);
        }
        return;
    }
    if (step == 2) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::StrongStrike)  // state 0x23
            return;
        if (self_state < state::StrikeAtRunner) {
            if (self_state == state::Strike) {  // state 0x22
                block->held = btn::B;  // 0x4000
                return;
            }
        } else if (self_state == state::WeaponSwingHard) {  // state 0x27
            return;
        }
        AiBlock *cur = g_ai_cur_block;
        cur->mode = ai_mode::Think;
        cur->step = 0;
        cur->timer = 0;
        cur->opp_state = (s16)g_ai_opp->state;
        cur->flags = (u16)(cur->flags & 0xFFFC);
    }
}

// N64 0x8011BA28: AI mode 123: a run off the ropes into a running B attack. The CPU holds C-down while
// running (state 3) and counts its rope rebounds (state 4) through the steps; on the third run, with the
// opponent within body distance, it presses and holds B, and waits out the attack (state 0x6D) and what
// follows it. Any state it does not expect drops it back to mode 0.
// - Step 0: rebound -> step 1; running or state 0xBA (run to side) -> hold C-down.
// - Steps 1 / 3: running -> hold C-down, next step; rebound -> wait.
// - Step 2: rebound -> step 3; running or states 0xA2 / 0xA3 (leapfrog, run dodge) -> hold C-down.
// - Step 4: rebound -> step 5; running with dist < body_dist -> B pressed and held; state 0x6D -> step 6.
// - Step 5: running -> press the whole d-pad (0xF00); rebound -> wait.
// - Step 6: states 0x33 / 0x51 / 0x6D wait; standing (1) waits while ai_finisher_check says so.
void ai_mode_123_run_ropes() {
    // Back to mode 0, as the original writes it: mode, step 0, timer 0, the opponent's state, where bits
    // 0x03 cleared.
    auto reset_mode = []() {
        g_ai_cur_block->mode = ai_mode::Think;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->timer = 0;
        g_ai_cur_block->opp_state = (s16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    s16 self_state;
    // The step is read signed (lh) and range-checked unsigned against 7: only 0..6 dispatch.
    switch ((s16)g_ai_cur_block->step) {
    case 0:
        self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run rebound
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        } else if (self_state == state::Running || self_state == state::RunToSidePoint) {  // run / run to side
            g_ai_cur_block->held = btn::CDown;
        } else {
            reset_mode();
        }
        return;
    case 1:
    case 3:
        self_state = g_ai_self->state;
        if (self_state == state::Running) {  // run
            g_ai_cur_block->held = btn::CDown;
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        } else if (self_state != state::RunningRopeRebound) {  // not a run rebound
            reset_mode();
        }
        return;
    case 2:
        self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run rebound
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        } else if (self_state == state::Running || (self_state >= state::LeapOverDownedOpponent && self_state < state::RunningGrappleAttacker)) {  // run / leapfrog / run dodge
            g_ai_cur_block->held = btn::CDown;
        } else {
            reset_mode();
        }
        return;
    case 4:
        self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run rebound
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        } else if (self_state < state::HitByRunner) {
            if (self_state != state::Running) {  // not running
                reset_mode();
                return;
            }
            // Running and the opponent within body distance (f32 compare): B, pressed and held.
            if (g_ai_cur_block->dist < g_ai_cur_block->body_dist) {
                g_ai_cur_block->pressed = btn::B;
                g_ai_cur_block->held = btn::B;
            }
        } else if (self_state == state::RunningGroundAttack) {  // 0x6D: the running ground attack
            g_ai_cur_block->step = 6;
        } else {
            reset_mode();
        }
        return;
    case 5:
        self_state = g_ai_self->state;
        if (self_state == state::Running) {  // run
            g_ai_cur_block->pressed = btn::DPad;  // ? all four d-pad bits at once (0xF00), as the original writes
        } else if (self_state != state::RunningRopeRebound) {  // not a run rebound
            reset_mode();
        }
        return;
    case 6:
        self_state = g_ai_self->state;
        if (self_state == state::SettleAfterAnimation || self_state == state::CrouchAfterGetUp || self_state == state::RunningGroundAttack)  // 0x33 settle, 0x51 crouch after get-up, 0x6D attack
            return;
        if (self_state == state::Standing && (s8)ai_finisher_check() != 0)  // standing: the finisher check took over
            return;
        reset_mode();
        return;
    default:
        return;
    }
}

// N64 0x8011BC94: AI mode 124: run to a point beside the ring side the CPU stands in, then climb onto
// the apron (state 0x7A) with the d-pad and C-up. The target point is written to 0x80158998 (x) /
// 0x801589A0 (z): 150 in from A_AI_REC_4's position along the side, 265 out on the other axis.
// - Step 0: pending = 0x8014E638[ring_zone], held = 0x8014DE0C[ring_zone] | C-down (run); the target
//   point by ring_zone 0..3; next step.
// - Step 1: running: within 50 of the point, press the d-pad; mode_timer = 100; next step. Else mode 0.
// - Step 2: running: the same d-pad press within 50. Standing: count mode_timer down (below 0: mode 0);
//   while apron_walk_dpad says so, press C-up and hold 0x8014E638[ring_zone]. State 0x33 waits, 0x7A ->
//   step 3; anything else mode 0.
// - Step 3: states 0x33 / 0x7A wait. Standing: with the opponent's flags_e9 0x08, ai_press_focus_switch;
//   else mode 60 (run) when dist_p > 170, otherwise mode 0. Anything else mode 0.
void ai_mode_124_apron_walk_to_tag() {
    auto reset_mode = []() {
        g_ai_cur_block->mode = ai_mode::Think;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->timer = 0;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
        g_ai_cur_block->opp_state = (s16)g_ai_opp->state;
    };
    // 0x80158998 / 0x801589A0: the target point's x and z (a Vec3 at 0x80158998, y not written here).
    const u32 kTargetX = 0x80158998;
    const u32 kTargetZ = 0x801589A0;
    s16 step = (s16)g_ai_cur_block->step;  // read signed (lh)
    s16 self_state;
    if (step == 0) {
        Wrestler *self = g_ai_self;
        // Per ring_zone u16 tables (RDRAM): the pending and held buttons.
        g_ai_cur_block->pending = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)self->ring_zone);
        g_ai_cur_block->held = (u16)(mem_u16(0x8014DE0C + 2u * (u32)(s32)self->ring_zone) | btn::CDown);
        // A_AI_REC_4: an N64 pointer into the wrestler records.
        u32 partner_opp_index = (mem_u32(A_AI_PARTNER_OPP) - A_WRESTLERS) / 1172u;
        switch (self->ring_zone) {
        case ring_side::Far: {
            if (partner_opp_index >= 4) WM_UNDECOMPILED("A_AI_PARTNER_OPP outside g_wrestlers");  // the original does not check
            Wrestler *partner_opp = &g_wrestlers[partner_opp_index];
            f64 x = (f64)partner_opp->point_120.x - 150.0;
            mem_wf32(kTargetZ, 265.0f);
            mem_wf32(kTargetX, (f32)x);
            break;
        }
        case ring_side::Right: {
            if (partner_opp_index >= 4) WM_UNDECOMPILED("A_AI_PARTNER_OPP outside g_wrestlers");  // the original does not check
            Wrestler *partner_opp = &g_wrestlers[partner_opp_index];
            mem_wf32(kTargetX, 265.0f);
            f64 z = (f64)partner_opp->point_120.z - 150.0;
            mem_wf32(kTargetZ, (f32)z);
            break;
        }
        case ring_side::Near: {
            if (partner_opp_index >= 4) WM_UNDECOMPILED("A_AI_PARTNER_OPP outside g_wrestlers");  // the original does not check
            Wrestler *partner_opp = &g_wrestlers[partner_opp_index];
            f64 x = (f64)partner_opp->point_120.x + 150.0;
            mem_wf32(kTargetZ, -265.0f);
            mem_wf32(kTargetX, (f32)x);
            break;
        }
        case ring_side::Left: {
            if (partner_opp_index >= 4) WM_UNDECOMPILED("A_AI_PARTNER_OPP outside g_wrestlers");  // the original does not check
            Wrestler *partner_opp = &g_wrestlers[partner_opp_index];
            mem_wf32(kTargetX, -265.0f);
            f64 z = (f64)partner_opp->point_120.z + 150.0;
            mem_wf32(kTargetZ, (f32)z);
            break;
        }
        default:
            break;
        }
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        if (g_ai_self->state != state::Running) {  // not running
            reset_mode();
            return;
        }
        // A_AI_SELF_POINT and the target point (RDRAM), copied to host temporaries.
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 target = {mem_f32(kTargetX), mem_f32(kTargetX + 4), mem_f32(kTargetZ)};
        f32 distance = vec_xz_offset(&self_point, &target, nullptr);
        if ((f64)distance < 50.0)
            g_ai_cur_block->pressed = btn::DPad;  // ? all four d-pad bits (0xF00), as the original writes
        g_ai_cur_block->mode_timer = 100;
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 2) {
        Wrestler *self = g_ai_self;
        self_state = self->state;
        if (self_state == state::Running) {  // run
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            Vec3 target = {mem_f32(kTargetX), mem_f32(kTargetX + 4), mem_f32(kTargetZ)};
            f32 distance = vec_xz_offset(&self_point, &target, nullptr);
            if ((f64)distance < 50.0)
                g_ai_cur_block->pressed = btn::DPad;  // ? 0xF00, as above
            return;
        }
        if (self_state < state::RunningRopeRebound) {
            if (self_state != state::Standing) {  // not standing
                reset_mode();
                return;
            }
            // Standing: give up when mode_timer runs out (the decremented value, signed, below 0).
            g_ai_cur_block->mode_timer = (u16)(g_ai_cur_block->mode_timer - 1);
            if ((s16)g_ai_cur_block->mode_timer < 0) {
                reset_mode();
                return;
            }
            if ((s8)apron_walk_dpad(self->slot) == 0)
                return;
            g_ai_cur_block->pressed = btn::CUp;
            g_ai_cur_block->held = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)g_ai_self->ring_zone);
            return;
        }
        if (self_state == state::SettleAfterAnimation)  // 0x33 settle
            return;
        if (self_state == state::ClimbOnto) {  // 0x7A climb onto
            g_ai_cur_block->step = (u16)(step + 1);
            return;
        }
        reset_mode();
        return;
    }
    if (step == 3) {
        self_state = g_ai_self->state;
        if (self_state == state::SettleAfterAnimation || self_state == state::ClimbOnto)  // 0x33 settle / 0x7A climb onto
            return;
        if (self_state != state::Standing) {  // not standing
            reset_mode();
            return;
        }
        Wrestler *o = g_ai_opp;
        if (o->flags_e9 & flags_e9::Legal) {
            ai_press_focus_switch();
            return;
        }
        // Far from the opponent: run (mode 60); else mode 0.
        if (170.0 < (f64)g_ai_cur_block->dist_p)
            g_ai_cur_block->mode = ai_mode::RunInDirection;  // ai_mode_60_run
        else
            g_ai_cur_block->mode = ai_mode::Think;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->timer = 0;
        g_ai_cur_block->opp_state = (s16)o->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
        return;
    }
}

}  // namespace wm2000
