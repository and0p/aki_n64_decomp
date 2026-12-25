// wm_walk.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_walk.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800F4BF0: state 0xAC, hanging off the cage wall: the handler only passes the context block
// (0x801588F0) to the worker state_AC_cage_hang_body (0x800F8674).
// No Mercy: state_C6_cage_hang (0x800EF66C). The body is not here: No Mercy's handler is the worker
// itself, here it is a separate function taking the context block's address.
void state_AC_cage_hang() {
    state_AC_cage_hang_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4C10: state 0xAD, falling off the cage wall: the handler only passes the context block
// (0x801588F0) to its worker (0x800F87E0, below in this file).
// No Mercy: state_C7_drop_down (0x800EF7D4). The body is not here: it is in the worker
// state_AD_cage_fall_off_body.
void state_AD_cage_fall_off() {
    state_AD_cage_fall_off_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F6204: from the taunt (state_1B_taunt): in finisher mode (meter_flags 0x04) not yet marked
// (meter_flags 0x08 clear, +0x5B 0x04 clear), with the attribute record's +0x38 bits 0x0C and location
// 0x28, sets meter_flags 0x08 and +0x5B 0x04. Takes the context block's address; returns nothing.
// No Mercy: weapon_anim_family (0x80142E24). Not the same function: nothing here reads weapon_flags or
// returns an animation family (the pairing is wrong).
void taunt_finisher_upgrade(u32 ctx) {
    (void)ctx;  // reads only self (ctx +0x08)
    Wrestler *w = g_cur_wrestler;
    u8 flags = w->meter_flags;
    if (flags & meter_flags::FinisherTauntBoost)
        return;
    if (!(flags & meter_flags::FinisherMode))  // finisher mode
        return;
    if (w->bonus_flags & bonus_flags::FinisherTauntUsed)  // ? No Mercy's bonus_flags (+0xF3) by 4 of 6 votes
        return;
    if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0xC))  // the attribute record's +0x38 word (No Mercy: has-move bits)
        return;
    if (!(w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)))
        return;
    w->meter_flags = flags | meter_flags::FinisherTauntBoost;
    g_cur_wrestler->bonus_flags |= bonus_flags::FinisherTauntUsed;  // +0x5B (self reloaded from ctx +0x08)
}

// N64 0x800F8000: moving on the cage wall with the d-pad (`dpad`: g_cur_buttons). Direction 0 up
// (d-up), 1 down (d-down), 2 / 3 along (d-right / d-left), the last of d-up, d-down, d-right, d-left
// held winning; 2 and 3 swapped on side 2.
// No Mercy: walk_move (0x800EE768). Takes the context block's address. The order the d-pad bits are
// read in differs (d-left wins here, d-down in No Mercy). The translate is wrestler_translate. Without the
// d-pad the idle animation's spirit cost and fall are as there, but the opponent checks differ: with
// the opponent in state 0x79 and its +0x88 word set, or in state 0x02 at the same ring_zone, the
// push-out wrestler_move_step_b(w, 768, 8.0) (No Mercy: state DropDown at the same joint zone,
// wrestler_slide 6.0). Spirit empty goes to 0xAC by wrestler_set_state_now.
// - With the d-pad: base 6485 (6492 in finisher mode, meter_flags 0x04). During a climb animation
//   (6486-6488, 6492-6500): the step (wrestler_translate) and slide 4.0, turnbuckle_check(ctx, 1); while it
//   runs, bounds; at its end climb_counter reset when the animation changes, wrestler_restart_anim(base + dir).
//   Then the new step: walk_vector's animation, the step and slide, climb_counter 0, the spirit cost
//   (5 for 6485 and 6496-6500, 3 for 6487 / 6488); spirit empty: 6539 and state 0xAC.
// - Without it: climb_counter 0. Not in 6482: the step and slide, 6482 when the animation ended,
//   turnbuckle_check(ctx, 1). In 6482: 2 spirit at its last frame; spirit empty: 6539, state 0xAC;
//   else the opponent checks and turnbuckle_check(ctx, 0).
// - Always kept in bounds (1.0, 0, 2); returns keep_in_bounds_self's value.
u32 walk_move(u32 ctx, u16 dpad) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (dpad & btn::DPad) {
        s32 base = (w->meter_flags & meter_flags::FinisherMode) ? 6492 : 6485;  // finisher mode
        // ? the original keeps dir in s1 without setting it first: d-up clears it, and with any other
        // d-pad bit one of the later lines sets it, so the caller's s1 never survives.
        s32 dir = 0;
        if (dpad & btn::DUp) dir = 0;  // d-up
        if (dpad & btn::DDown) dir = 1;  // d-down
        if (dpad & btn::DRight) dir = 2;  // d-right
        if (dpad & btn::DLeft) dir = 3;  // d-left
        if (w->ring_zone == ring_side::Near && !((s16)dir < 2))
            dir ^= 1;
        s32 anim = w->anim_id;
        bool climbing = (anim >= 6486 && anim < 6489) || (anim >= 6492 && anim < 6501);
        if (climbing) {
            wrestler_translate(w, &w->step_vec);  // the step (No Mercy's wrestler_translate)
            wrestler_slide(w, 4.0f);
            turnbuckle_check(ctx, 1);
            if (w->anim_frames_left > 0)
                return keep_in_bounds_self(w, 1.0f, 0, 2);
            if (w->anim_id != (s16)base + (s16)dir)
                w->climb_counter = 0;
            wrestler_restart_anim(w, (s16)(base + dir), 14);  // No Mercy's wrestler_restart_anim
        }
        wrestler_set_anim(w, walk_vector(w, (s16)dir), 14);
        wrestler_translate(w, &w->step_vec);
        wrestler_slide(w, 4.0f);
        w->climb_counter = 0;
        s32 anim_offset = (s16)(u16)(w->anim_id - 6485);
        switch ((u32)anim_offset < 16 ? anim_offset : -1) {
        case 0: case 11: case 12: case 13: case 14: case 15:
            wrestler_add_spirit(w, -5);
            break;
        case 2: case 3:
            wrestler_add_spirit(w, -3);
            break;
        default:
            break;
        }
        if (w->meter_flags & meter_flags::SpiritEmpty) {  // spirit empty
            wrestler_set_anim(w, 6539, 14);
            wrestler_set_state_now(w, state::CageHang);
        }
        return keep_in_bounds_self(w, 1.0f, 0, 2);
    }
    w->climb_counter = 0;
    if (w->anim_id != 6482) {
        wrestler_translate(w, &w->step_vec);
        wrestler_slide(w, 4.0f);
        if (!(w->anim_frames_left > 0))
            wrestler_set_anim(w, 6482, 14);
        turnbuckle_check(ctx, 1);
        return keep_in_bounds_self(w, 1.0f, 0, 2);
    }
    if (w->anim_frames_left == 1)
        wrestler_add_spirit(w, -2);
    if (w->meter_flags & meter_flags::SpiritEmpty) {  // spirit empty
        wrestler_set_anim(w, 6539, 14);
        wrestler_set_state_now(w, state::CageHang);
        return keep_in_bounds_self(w, 1.0f, 0, 2);
    }
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    if (o->state == state::DropDown && o->wall_dirs != 0)
        wrestler_move_step_b(w, 768, 8.0f);
    o = g_cur_opponent;
    if (o->state == state::ApronCornerWalk && o->ring_zone == g_cur_wrestler->ring_zone)
        wrestler_move_step_b(g_cur_wrestler, 768, 8.0f);
    turnbuckle_check(ctx, 0);
    return keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
}

// N64 0x800F8674: the worker of state 0xAC (state_AC_cage_hang passes the context block), hanging off
// the cage wall.
// No Mercy: state_C6_cage_hang (0x800EF66C). Takes the context block's address (No Mercy's handler
// itself). The escape time is escape_time kind 8 (No Mercy escape_time kind 10); the hang bit is
// cage_flags 0x08; the fall is state 0xAD by wrestler_set_state_now; animations 6540 / 6541.
// - Step 0, when the slip ends: the mash count reset, the escape time (kind 8), dangling (6540).
// - Step 1 (cage_flags 0x08, 2 spirit at the end of each loop):
//   - With spirit empty (meter_flags 0x01), or once the match has ended (0x8016ED2A 0x40): the fall (0xAD).
//   - Otherwise the recovery by the presses pulls back up (6541, step 2), or with ctx +0x24 set zeroes
//     the escape time; the opponent's attacks from below (turnbuckle_check).
// - Step 2: the events.
void state_AC_cage_hang_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        if (w->anim_frames_left > 0)
            return;
        mash_count(w, 0, 0);
        g_cur_wrestler->escape = (s16)escape_time(g_cur_wrestler, nullptr, 8);  // escape time, kind 8
        wrestler_set_anim(g_cur_wrestler, 6540, 9);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        w->cage_flags |= cage_flags::HangingOffCage;
        if (g_cur_wrestler->anim_frames_left == 1)
            wrestler_add_spirit(g_cur_wrestler, -2);
        if (!(g_cur_wrestler->meter_flags & meter_flags::SpiritEmpty)) {  // not spirit empty
            if ((u8)recover_tick(g_cur_wrestler, g_cur_pressed)) {
                if ((s16)g_cur_stick_pushed != 0) {  // ctx +0x24, read with lh
                    g_cur_wrestler->escape = 0;
                } else {
                    wrestler_set_anim(g_cur_wrestler, 6541, 14);
                    g_cur_wrestler->state_step++;
                }
            }
            if (!(mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver)) {  // ? No Mercy's g_match_flags[1] MatchOver
                turnbuckle_check(ctx, 0);
                return;
            }
        }
        wrestler_set_state_now(g_cur_wrestler, state::CageFallOff);
        return;
    case 2:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800F896C: yanking the opponent off the cage (takes the context block's address).
// No Mercy: state_CD_cage_yank (0x800EFDB4). Takes the context block's address; animation 6528. No other
// difference found.
// - Step 0: the slide behind it (pair_scripted_place) with 6528.
// - Step 1: the slide.
// - Step 2: following it (pair_follow 4.0), the events.
void state_AE_cage_yank_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        pair_scripted_place(w, g_cur_opponent, 0);
        wrestler_set_anim(g_cur_wrestler, 6528, 2);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if ((u8)pair_slide_step(g_cur_wrestler, nullptr))
            g_cur_wrestler->state_step++;
        return;
    case 2:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800F8E94: on top of the cage, trying to get over (takes the context block's address; a second
// go with scratch_flags 0x01, each set of animations 4 on).
// No Mercy: state_C4_cage_climb (0x800EF258). Takes the context block's address. The atop
// bit is cage_flags 0x10; without spirit empty the opponent's attacks from below
// (turnbuckle_check(ctx, 0)) run each frame (not in No Mercy). States 0xB4 / 0xB5, animations 6547-6554.
// - Step 0: the climb (6547).
// - Step 1, at its last frame: the straddle (6548) and the mash timer: 25-34 presses, 15-24 in finisher
//   mode (meter_flags 0x04); climb_counter 0.
// - Step 2 (cage_flags 0x10): once the match has ended the fall 0xAD; else below 0 (no end_flags 0x101,
//   the opponent not in 0xB4) over to the next state: 0xB4 from the second go, else 0xB5 with
//   scratch_flags 0x01; else each press of A, B, L or R takes one off. Then: holding d-down with a
//   press of C-up, or for 21 frames (climb_counter), climbs back down (6549, step 3); 5 spirit a loop;
//   spirit empty (meter_flags 0x01) off the wall (turnbuckle_anim, 0xAC); else turnbuckle_check(ctx, 0).
// - Step 3: the events.
void state_B5_cage_top_climb_over_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    s32 anim_offset = (w->scratch_flags & 1) << 2;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, anim_offset | 6547, 14);
        g_cur_wrestler->state_step++;
        return;
    case 1: {
        if (w->anim_frames_left != 1)
            return;
        wrestler_set_anim(w, anim_offset + 6548, 9);
        s32 presses = (g_cur_wrestler->meter_flags & meter_flags::FinisherMode) ? 20 : 30;  // finisher mode
        s32 roll = (s16)rand_pool_next();
        g_cur_wrestler->aux_timer = (s16)(presses - 5 + roll % 10);
        g_cur_wrestler->climb_counter = 0;
        g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        w->cage_flags |= cage_flags::AtopCage;
        if (mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver) {  // ? No Mercy's g_match_flags[1] MatchOver
            wrestler_set_state_now(g_cur_wrestler, state::CageFallOff);
            // no return: goes on to the checks below, as No Mercy does
        } else {
            w = g_cur_wrestler;
            s16 presses_left = w->aux_timer;
            if (presses_left < 0) {
                if (w->end_flags & (end_flags::Out | end_flags::CageEscaped))
                    return;
                if (g_cur_opponent->state == state::CageEscape)
                    return;
                if (w->scratch_flags & 1) {
                    wrestler_set_state(w, state::CageEscape);
                    return;
                }
                wrestler_set_state(w, state::CageTopClimbOver);
                g_cur_wrestler->scratch_flags |= 1;
                return;
            }
            if (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R))
                w->aux_timer = (s16)(presses_left - 1);
        }
        // the original reads buttons and pressed as one word (ctx +0x1C) against 0x04000008
        if ((g_cur_buttons & btn::DDown) && (g_cur_pressed & btn::CUp)) {
            wrestler_set_anim(g_cur_wrestler, anim_offset + 6549, 14);
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_buttons & btn::DDown) {
            g_cur_wrestler->climb_counter = (s16)(g_cur_wrestler->climb_counter + 1);
            if (!((s16)g_cur_wrestler->climb_counter < 21)) {
                wrestler_set_anim(g_cur_wrestler, anim_offset + 6549, 14);
                g_cur_wrestler->state_step++;
                return;
            }
        } else {
            g_cur_wrestler->climb_counter = 0;
        }
        if (g_cur_wrestler->anim_frames_left == 1)
            wrestler_add_spirit(g_cur_wrestler, -5);
        if (g_cur_wrestler->meter_flags & meter_flags::SpiritEmpty) {  // spirit empty
            wrestler_set_anim(g_cur_wrestler, (s16)turnbuckle_anim(g_cur_wrestler), 14);
            wrestler_set_state_now(g_cur_wrestler, state::CageHang);
            return;
        }
        turnbuckle_check(ctx, 0);
        return;
    case 3:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800F9D48: the climb's step on the cage wall for direction `dir` (0 up, 1 down, 2 / 3 along by
// the ring side), in step_vec, and its animation.
// No Mercy: walk_vector (0x800EEA14). The tables are at 0x8014D220 (up), 0x8014D228 (along A),
// 0x8014D230 (down, stored positive and negated here), 0x8014D238 (along B); region[2] / [3]
// are the bytes +0x416 / +0x417 (s8; No Mercy's f32 region[2] / [3]); animations 6485 + dir, 6496 +
// the spirit step going up, 6492 + dir in finisher mode.
// - Up: the table (finisher mode the second entry); outside finisher mode less 0.37 a step below 80
//   spirit (in 20s).
// - Outside finisher mode the step is scaled by (+0x416 + +0x417) * 0.5 + 50, in hundredths.
s16 walk_vector(Wrestler *w, s16 dir) {
    u32 finisher = (w->meter_flags & meter_flags::FinisherMode) ? 1u : 0u;  // finisher mode
    w->step_vec.x = 0.0f;
    w->step_vec.z = 0.0f;
    w->step_vec.y = 0.0f;
    s32 spirit_step = 0;  // ? only set going up; read only for dir 0
    switch (dir) {
    case 0: {
        f32 up_step = mem_f32(0x8014D220 + 4u * finisher);  // 2.58, then the finisher value
        w->step_vec.y = up_step;
        if (w->meter_flags & meter_flags::FinisherMode)
            return (s16)(dir + 6492);
        spirit_step = (s16)w->spirit / 20;
        if ((s16)spirit_step >= 5)
            spirit_step = 4;
        w->step_vec.y = (f32)((f64)up_step - (4.0 - (f64)(s16)spirit_step) * 0.37);
        break;
    }
    case 1:
        w->step_vec.y = -mem_f32(0x8014D230 + 4u * finisher);  // 2.05, then the finisher value
        break;
    case 2:
        switch (w->ring_zone) {
        case ring_side::Far: w->step_vec.x = mem_f32(0x8014D228 + 4u * finisher); break;
        case ring_side::Right: w->step_vec.z = -mem_f32(0x8014D228 + 4u * finisher); break;
        case ring_side::Near: w->step_vec.x = -mem_f32(0x8014D238 + 4u * finisher); break;
        case ring_side::Left: w->step_vec.z = mem_f32(0x8014D228 + 4u * finisher); break;
        default: break;
        }
        break;
    case 3:
        switch (w->ring_zone) {
        case ring_side::Far: w->step_vec.x = -mem_f32(0x8014D238 + 4u * finisher); break;
        case ring_side::Right: w->step_vec.z = mem_f32(0x8014D238 + 4u * finisher); break;
        case ring_side::Near: w->step_vec.x = mem_f32(0x8014D228 + 4u * finisher); break;
        case ring_side::Left: w->step_vec.z = -mem_f32(0x8014D238 + 4u * finisher); break;
        default: break;
        }
        break;
    default:
        break;
    }
    if (w->meter_flags & meter_flags::FinisherMode)
        return (s16)(dir + 6492);
    // the conditions of body regions 2 and 3 (s8 bytes +0x416 / +0x417), raw: no wrestler_region_condition
    s32 climb_sum = (s32)w->region[2] + (s32)w->region[3];
    f32 scale = (f32)(((f64)climb_sum * 0.5 + 50.0) * 0.01);
    w->step_vec.x = w->step_vec.x * scale;
    w->step_vec.z = w->step_vec.z * scale;
    w->step_vec.y = w->step_vec.y * scale;
    if (dir != 0)
        return (s16)(dir + 6485);
    return (s16)(spirit_step + 6496);
}

// N64 0x800FA324: the fall off the cage wall into the hang: 6539, or with cage_flags 0x10 (atop the cage)
// 6550 (6554 with scratch_flags 0x01).
// No Mercy: turnbuckle_anim (0x800F01B4). The atop bit is cage_flags 0x10; animations 6539 / 6550 / 6554.
s32 turnbuckle_anim(Wrestler *w) {
    if (!(w->cage_flags & cage_flags::AtopCage))
        return 6539;
    return (w->scratch_flags & 1) ? 6554 : 6550;
}

// N64 0x8012A650: a body region's condition (s8 byte at +0x414 + region), or 50 with meter_flags 0x04 or
// 0x08.
// No Mercy: wrestler_region_condition (0x8011CC80). The conditions are s8 bytes at +0x414 (No Mercy's
// f32 region[] at +0x2C4) and the value comes back as an integer; the test is meter_flags & 0x0C (No Mercy
// tests FinisherMode 0x04 only).
s32 wrestler_region_condition(Wrestler *w, s16 region) {
    if (w->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost))
        return 50;
    return wf<s8>(w, 0x414 + region);  // ? region is not range-checked by the original
}

// N64 0x8013C308: 1 while a walk animation is at or before the frame its table lists for it (the walk-stop
// code then does not start the idle over it), else 0.
// No Mercy: walk_anim_starting (0x801302E0).
// - The animation ranges come from a two-entry table at 0x80153450 ({s16 first, s16 last, u32 frame-table
//   address}, copied to the stack) instead of two fixed ranges.
// - The range checks are signed (lh) and inclusive.
// - The frame table is s16 per animation, indexed by anim - first, instead of s8 by (anim - base) % 6.
s32 walk_anim_starting(Wrestler *w) {
    s32 anim = w->anim_id;
    for (s16 i = 0; i < 2; i++) {
        u32 entry = 0x80153450 + 8 * i;  // {s16 first, s16 last, u32 frames}
        s32 first = mem_s16(entry);
        if (anim < first)
            continue;
        if (mem_s16(entry + 2) < anim)
            continue;
        u32 frame_table = mem_u32(entry + 4);
        return !(mem_s16(frame_table + (u32)(2 * anim) - (u32)(2 * first)) < w->anim_frame);
    }
    return 0;
}

// N64 0x8013C3C0: picks one of the generic animations by kind: 0 walking (at `angle`), 1 / 7 standing
// (0x8013C8E0), 2 / 3 the block and the hit on it, 4 / 5 / 6 the run's start, run and stop.
// No Mercy: anim_pick (0x80130364).
// - The context is the N64 block address (self +0x08, opponent +0x0C).
// - Kinds 2 / 3 compare the weakest region's condition (an integer) with 25 instead of 15.0.
// - Kinds 4-6 test the apron (+0x40 0x10) and its side (pose_flags 0x04), then the weapon (weapon_flags 0x01,
//   its kind by weapon_flags 0x02: fixed animations, no weapon_anim_family), then traits (attrs +0x30)
//   0x200 / 0x400.
// - The style tables are 0x8014EE18 / 0x8014EE28 / 0x8014EE08 and every animation number differs.
s16 anim_pick(u32 ctx, s32 kind, s32 angle) {
    (void)ctx;  // ctx +0x08: g_cur_wrestler, ctx +0x0C: g_cur_opponent
    s16 style = anim_style_variant(g_cur_wrestler, kind);  // a1 still holds kind: the fallback
    switch ((s16)kind) {  // sltiu 8: negative kinds take the default
    case 0:
        return walk_anim_pick(g_cur_wrestler, g_cur_opponent, angle);
    case 1:
    case 7:
        return (s16)idle_anim_pick(g_cur_wrestler, g_cur_opponent, (s16)kind);
    case 2:
        if ((s16)wrestler_region_condition(g_cur_wrestler, (s8)g_cur_wrestler->weakest_region) < 25)
            return (s16)((s8)g_cur_wrestler->weakest_region + 5732);  // +0x62: the weakest region
        return mem_s16(0x8014EE18 + 2 * style);
    case 3:
        if ((s16)wrestler_region_condition(g_cur_wrestler, (s8)g_cur_wrestler->weakest_region) < 25)
            return (s16)((s8)g_cur_wrestler->weakest_region + 5738);
        return mem_s16(0x8014EE28 + 2 * style);
    case 4: {
        Wrestler *w = g_cur_wrestler;
        if (w->place_action_flags & place_action_flags::OnApron)  // on the apron (No Mercy OnApron)
            return (w->pose_flags & pose_flags::CounterClockwise) ? 5708 : 5709;
        if (w->weapon_flags & weapon_flags::HoldingWeapon)  // holding a weapon
            return (w->weapon_flags & weapon_flags::WeaponKindBelow17) ? 6246 : 6243;
        return (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StanceWomen) ? 5707 : 5706;
    }
    case 5: {
        Wrestler *w = g_cur_wrestler;
        if (w->place_action_flags & place_action_flags::OnApron)
            return (w->pose_flags & pose_flags::CounterClockwise) ? 5714 : 5715;
        if (w->weapon_flags & weapon_flags::HoldingWeapon)
            return (w->weapon_flags & weapon_flags::WeaponKindBelow17) ? 6247 : 6244;
        if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StanceWomen) && (w->run_flags & run_flags::Whipped))  // run_flags 0x20: whipped
            return 5710;
        return mem_s16(0x8014EE08 + 2 * style);
    }
    case 6: {
        Wrestler *w = g_cur_wrestler;
        if (w->place_action_flags & place_action_flags::OnApron)
            return (w->pose_flags & pose_flags::CounterClockwise) ? 5719 : 5720;
        if (w->weapon_flags & weapon_flags::HoldingWeapon)
            return (w->weapon_flags & weapon_flags::WeaponKindBelow17) ? 6248 : 6245;
        u32 traits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
        if (traits & trait::StanceWomen)
            return 5718;
        return (traits & trait::WeightLight) ? 5716 : 5717;
    }
    default:
        return 0;
    }
}

// N64 0x8013C714: the walk animation for moving at `angle`.
// No Mercy: walk_anim_pick (0x80130690). Four animations a set, not six, and the set is chosen differently:
// - The style (anim_style_variant's bit chain, inlined) gives 5656 + 4 x style.
// - Holding a weapon (weapon_flags 0x01): 6218 / 6213 by weapon_flags 0x02.
// - Else the weakest region's set 5687 + 4 x region when its condition is under 25 (an integer).
// - Else by the distance to the opponent: under 340 the style's set, over 360 set 5676, between them 5676
//   only while already in 5676-5679 (hysteresis).
// - The direction: +0 within 341 of the facing, +2 at 1707 or more, else +3 (delta > 0) or +1.
s16 walk_anim_pick(Wrestler *w, const Wrestler *o, s32 angle) {
    // The style, inlined: the highest of traits 0x10 .. 0x200 gives 1 .. 6, else 0. (The asm starts from
    // the caller's a3 when 0x08 is clear, but then one of 0x10 .. 0x200 is always set and replaces it.)
    u32 traits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
    s32 style = 0;
    if (traits & 0x3F8) {
        if (traits & trait::StanceShoot) style = 1;
        if (traits & trait::StanceMartialArts) style = 2;
        if (traits & 0x40) style = 3;
        if (traits & trait::StanceNormal) style = 4;
        if (traits & 0x100) style = 5;
        if (traits & trait::StanceWomen) style = 6;
    }
    s32 anim_base = (s16)style;
    if (w->weapon_flags & weapon_flags::HoldingWeapon) {  // holding a weapon
        anim_base = (w->weapon_flags & weapon_flags::WeaponKindBelow17) ? 6218 : 6213;
    } else if ((s16)wrestler_region_condition(w, (s8)w->weakest_region) < 25) {
        anim_base = 4 * (s8)w->weakest_region + 5687;  // the weakest region's hurt walk
    } else {
        f64 dist = (f64)vec_xz_offset(&w->point_120, &o->point_120, nullptr);
        if (dist < 340.0)
            anim_base = 4 * anim_base + 5656;
        else if (360.0 < dist)
            anim_base = 5676;
        else if ((u32)((u16)w->anim_id - 5676) < 4)  // already in 5676-5679: keep it
            anim_base = 5676;
        else
            anim_base = 4 * anim_base + 5656;
    }
    s32 delta = angle_diff(w->facing, angle);
    s32 sector = 0;
    if (!(abs_i(delta) < 341)) {
        if (!(abs_i(delta) < 1707))
            sector = 2;
        else
            sector = 0 < delta ? 3 : 1;
    }
    return (s16)(anim_base + sector);
}

// N64 0x8013DB00: the walk speed. Writes {fast, -, normal} to `speeds` (x / z; y untouched) when given and
// returns the fast speed after the overrides.
// No Mercy: walk_speed (0x80131C40). A mode number (s16 a2) instead of flag bits, and an output vector
// (a1) for both speeds; the return is always the fast speed. The thresholds are s16 against the integer
// condition (0x8014EE60 / 0x8014EE64 / 0x8014EE6C), the speeds 0x8014EE74 + 8 x class.
// - The speed class (attrs +0) drops one step for each s16 threshold the legs' condition (region 3) is under.
// - Mode 2: both doubled. Modes 3 / 4: fast 1.5. (`speeds` is written here.)
// - On the apron: mode 0 fast 3.0, mode 2 fast 12.0. Mode 5: 8.0.
f32 walk_speed(Wrestler *w, Vec3 *speeds, s32 mode) {
    u32 thresholds;  // s16 list, walked down from the class
    switch (mem_s8(w->attrs)) {
    case 1: thresholds = 0x8014EE60; break;
    case 2: thresholds = 0x8014EE64; break;
    case 3: thresholds = 0x8014EE6C; break;
    default:
        // ? Any other class leaves s2 as the caller left it (walk_step: its buttons) and reads the
        // thresholds from there, as in No Mercy. Not reached by a class of 1-3.
        WM_UNDECOMPILED("walk_speed: speed class not 1-3");
    }
    s32 speed_class = mem_s8(w->attrs);
    for (s16 i = 0; (s16)wrestler_region_condition(w, 3) < mem_s16(thresholds + 2 * i); i++)
        speed_class--;
    f32 fast = mem_f32(0x8014EE74 + 8 * (s16)speed_class);    // class 0: 3.75
    f32 normal = mem_f32(0x8014EE78 + 8 * (s16)speed_class);  // class 0: 3.1
    s32 walk_mode = (s16)mode;
    if (walk_mode == 2) {
        fast = (f32)((f64)fast + (f64)fast);
        normal = (f32)((f64)normal + (f64)normal);
    }
    if (walk_mode == 3)
        fast = 1.5f;
    if (walk_mode == 4)
        fast = 1.5f;
    if (speeds) {
        speeds->x = fast;
        speeds->z = normal;
    }
    if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
        if (walk_mode == 0)
            fast = 3.0f;
        if (walk_mode == 2)
            fast = 12.0f;
    }
    if (walk_mode == 5)
        fast = 8.0f;
    return fast;
}

// N64 0x8013DD54: moves the wrestler with the d-pad and returns keep_in_bounds_self's wall bits.
// No Mercy: walk_step (0x80131E08).
// - No cage-wall walk_move branch; one walk_speed call (mode 0) gives both speeds; the translate is
//   wrestler_translate_xz's body inlined.
// - `step_mode` (No Mercy's flags) is a value: 1 slows the step by 0.125 and any nonzero value skips the
//   slide check and the animation.
// - The apron walk takes its side from the tables 0x8014EE94 / 0x8014EE9C by ring_zone (5684 / 5649, anim
//   mode 0) and returns without the stored slide; the walking slide's result is not stored; no
//   object_underfoot.
// - Standing first calls input_apron_dpad(self, 0, 0, 0, 0) and slides unless in +0x40 0x08 with the
//   opponent in +0x40 0x80.
// This game's steps:
// - With a direction: on the apron step by the apron speed (3.0) and pick the side animation.
// - Else toward the opponent fast and away normal, in world axes; diagonals by 0.7071, step_mode 1 by 0.125.
// - Pushing a dazed opponent (pose_flags 0x20): within 257 of the d-pad's angle both move half a step, else
//   the push ends.
// - Else move, and (step_mode 0) start the push when the slide meets the dazed opponent ahead, then the
//   pushing (5703) or walking animation.
// - No direction: stand (5649 on the apron, else anim_pick 1 unless walk_anim_starting).
u32 walk_step(u32 ctx, u16 buttons, s32 step_mode) {
    if (buttons & btn::DPad) {
        Vec3 step;
        step.x = 0.0f;
        step.z = 0.0f;
        step.y = 0.0f;
        Vec3 speeds = {0.0f, 0.0f, 0.0f};  // {fast, (not written), normal}
        f32 speed = walk_speed(g_cur_wrestler, &speeds, 0);
        if (g_cur_wrestler->place_action_flags & place_action_flags::OnApron) {
            // On the apron, at the apron speed.
            if (buttons & btn::DUp) step.z = speed;
            if (buttons & btn::DRight) step.x = speed;
            if (buttons & btn::DDown) step.z = -speed;
            if (buttons & btn::DLeft) step.x = -speed;
            wrestler_translate_xz(g_cur_wrestler, &step);  // inlined in the original
            s32 zone = g_cur_wrestler->ring_zone;
            s32 along;
            if (mem_u16(A_SIDE_LEFT_DPAD + 2 * zone) & buttons)
                along = 1;
            else if (mem_u16(A_SIDE_RIGHT_DPAD + 2 * zone) & buttons)
                along = 2;
            else
                along = 0;
            wrestler_set_anim(g_cur_wrestler, along ? 5684 : 5649, 0);
            wrestler_slide(g_cur_wrestler, 4.0f);
            return keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
        }
        if (buttons & btn::DUp)
            step.z = g_cur_wrestler->point_120.z < g_cur_opponent->point_120.z ? speeds.x : speeds.z;
        if (buttons & btn::DRight)
            step.x = g_cur_wrestler->point_120.x < g_cur_opponent->point_120.x ? speeds.x : speeds.z;
        if (buttons & btn::DDown)
            step.z = g_cur_opponent->point_120.z < g_cur_wrestler->point_120.z ? -speeds.x : -speeds.z;
        if (buttons & btn::DLeft)
            step.x = g_cur_opponent->point_120.x < g_cur_wrestler->point_120.x ? -speeds.x : -speeds.z;
        s32 dir = dpad_dir8(buttons);
        if (!(dir & 1)) {
            step.x = (f32)((f64)step.x * 0.707106781);
            step.z = (f32)((f64)step.z * 0.707106781);
        }
        if ((s16)step_mode == 1) {
            step.x = (f32)((f64)step.x * 0.125);
            step.z = (f32)((f64)step.z * 0.125);
        }
        if (g_cur_wrestler->pose_flags & pose_flags::PushingDazed) {
            // Pushing the dazed opponent: 0x8014E64C is the d-pad angle table (No Mercy A_DPAD_ANGLES).
            if (abs_i(angle_diff(g_cur_wrestler->facing, mem_s32(A_DPAD_ANGLES + 4 * (s16)dir))) < 257 &&
                g_cur_opponent->state == state::Dazed) {
                step.x = (f32)((f64)step.x * 0.5);
                step.z = (f32)((f64)step.z * 0.5);
                wrestler_translate_xz(g_cur_wrestler, &step);  // inlined in the original
                wrestler_translate_xz(g_cur_opponent, &step);  // inlined in the original
                return keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
            }
            g_cur_wrestler->pose_flags &= (u16)~pose_flags::PushingDazed;
            wrestler_translate_xz(g_cur_wrestler, &step);  // inlined in the original
            wrestler_set_anim(g_cur_wrestler, anim_pick(ctx, 0, 0), 1);
            return keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
        }
        s32 angle = vec_xz_angle(step.x, step.z);
        wrestler_translate_xz(g_cur_wrestler, &step);  // inlined in the original
        if ((s16)step_mode != 0)
            return keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
        Wrestler *w = g_cur_wrestler;
        s8 touched_slot = (s8)wrestler_slide(w, 4.0f);
        if (w->opponent == touched_slot && g_cur_opponent->state == state::Dazed && !(g_cur_wrestler->weapon_flags & weapon_flags::HoldingWeapon)) {
            // Walking into the dazed opponent, unarmed: facing it (within 23) and walking ahead (within
            // 257 of the d-pad's angle) starts the push.
            f32 to_opponent[4];  // {dx, distance, dz, angle (s32)}
            vec_xz_offset(&g_cur_wrestler->point_120, &g_cur_opponent->point_120, to_opponent);
            s32 opponent_angle;
            std::memcpy(&opponent_angle, &to_opponent[3], 4);
            if (abs_i(angle_diff(g_cur_wrestler->facing, opponent_angle)) < 23 &&
                abs_i(angle_diff(g_cur_wrestler->facing, mem_s32(A_DPAD_ANGLES + 4 * (s16)dir))) < 257)
                g_cur_wrestler->pose_flags |= pose_flags::PushingDazed;
        }
        if (g_cur_wrestler->pose_flags & pose_flags::PushingDazed)
            wrestler_set_anim(g_cur_wrestler, 5703, 3);  // pushing
        else
            wrestler_set_anim(g_cur_wrestler, anim_pick(ctx, 0, angle), 3);
        return keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    }

    // No direction: stand.
    g_cur_wrestler->pose_flags &= (u16)~pose_flags::PushingDazed;
    input_apron_dpad(g_cur_wrestler, 0, 0, 0, 0);
    Wrestler *w = g_cur_wrestler;
    if (!((w->place_action_flags & place_action_flags::InRing) && (g_cur_opponent->place_action_flags & place_action_flags::CageWall)))  // ? No Mercy: in the ring / opponent on the cage wall
        wrestler_slide(w, 4.0f);
    if ((s16)step_mode == 0) {
        w = g_cur_wrestler;
        if (w->place_action_flags & place_action_flags::OnApron)
            wrestler_set_anim(w, 5649, 2);  // on the apron: standing at the ropes
        else if (!(s8)walk_anim_starting(w))
            wrestler_set_anim(g_cur_wrestler, anim_pick(ctx, 1, 0), 3);
    }
    return keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
}

// N64 0x8013F240: the d-pad as one of 8 directions (1 up, then clockwise to 8 up-left; 0 none).
// No Mercy: dpad_dir8 (0x80132F28). No difference found.
s32 dpad_dir8(u16 buttons) {
    u16 dpad = buttons & btn::DPad;
    if (dpad == btn::DUp) return 1;
    if (dpad == (btn::DUp | btn::DRight)) return 2;
    if (dpad == btn::DRight) return 3;
    if (dpad == (btn::DDown | btn::DRight)) return 4;
    if (dpad == btn::DDown) return 5;
    if (dpad == (btn::DDown | btn::DLeft)) return 6;
    if (dpad == btn::DLeft) return 7;
    return dpad == (btn::DUp | btn::DLeft) ? 8 : 0;
}

// N64 0x800FA000: on the cage wall (place_action_flags 0x80), the opponent's attacks (its cage_flags): from below, and
// with 0x04 the strike 0xB2 of an opponent also on the wall.
// No Mercy: turnbuckle_check (0x800EFFB8).
// - The flags have moved (hanging is 0x08 here, No Mercy's 0x04).
// - The states are this game's (0xAC hang, 0xAD fall off, 0xB1 hit while hanging).
// - The chance tables are 0x8014D240 .. 0x8014D262.
// - There is a third kind of hit (the opponent's cage_flags 0x04) No Mercy does not have.
// This game's checks, by the opponent's cage_flags:
// - 0x01 at w's ring zone (the opponent's dir) shakes w: hanging (w's cage_flags 0x08), the 0x8014D258 chance
//   by the opponent's meter_flags 0x04 to drop down 0xAD; else the 0x8014D240 chance by moving / meter_flags to
//   the hang 0xAC. When the chance fails, the hit checks below still run.
// - 0x02 hits w (the damage): hanging, 0x8014D25C to drop down, else 0xB1 at step 2; climbing, 0x8014D248
//   to the hang, else 0xB1.
// - 0x04 (only without 0x02) hits w (the damage): with w's cage_flags 0x10 straight to the hang 0xAC;
//   hanging, 0x8014D260 to drop down, else 0xB1 at step 2; climbing, 0x8014D250 to the hang, else 0xB1.
void turnbuckle_check(u32 ctx, s32 moving) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (!(w->place_action_flags & place_action_flags::CageWall))
        return;
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    u16 opponent_flags = o->cage_flags;
    if ((opponent_flags & cage_flags::ShakingClimber) && w->ring_zone == o->dir) {
        o->cage_flags = opponent_flags & (u16)~cage_flags::ShakingClimber;
        if (w->cage_flags & cage_flags::HangingOffCage) {
            if ((s8)chance_check(mem_s16(0x8014D258 + tbc_fall_offset(o))) != 0) {
                wrestler_set_state_now(w, state::CageFallOff);
                return;
            }
        } else if ((s8)chance_check(mem_s16(0x8014D240 + 2u * tbc_chance_row(o, moving))) != 0) {
            wrestler_set_anim(w, (s16)turnbuckle_anim(w), 14);
            wrestler_set_state_now(w, state::CageHang);
            return;
        }
    }
    opponent_flags = o->cage_flags;
    if (opponent_flags & cage_flags::HitClimber) {
        o->cage_flags = opponent_flags & (u16)~cage_flags::HitClimber;
        apply_damage(o, o, w);
        if (w->cage_flags & cage_flags::HangingOffCage) {
            if ((s8)chance_check(mem_s16(0x8014D25C + tbc_fall_offset(o))) != 0) {
                wrestler_set_state_now(w, state::CageFallOff);
                return;
            }
            wrestler_set_state_now(w, state::CageHangHit);
            w->state_step = 2;
            return;
        }
        if ((s8)chance_check(mem_s16(0x8014D248 + 2u * tbc_chance_row(o, moving))) != 0) {
            wrestler_set_anim(w, (s16)turnbuckle_anim(w), 14);
            wrestler_set_state_now(w, state::CageHang);
            return;
        }
        wrestler_set_state_now(w, state::CageHangHit);
        return;
    }
    if (!(opponent_flags & cage_flags::WallStrikeHitClimber))
        return;
    o->cage_flags = opponent_flags & (u16)~cage_flags::WallStrikeHitClimber;
    apply_damage(o, o, w);
    u16 own_flags = w->cage_flags;
    if (own_flags & cage_flags::AtopCage) {
        wrestler_set_anim(w, (s16)turnbuckle_anim(w), 14);
        wrestler_set_state_now(w, state::CageHang);
        return;
    }
    if (own_flags & cage_flags::HangingOffCage) {
        if ((s8)chance_check(mem_s16(0x8014D260 + tbc_fall_offset(o))) != 0) {
            wrestler_set_state_now(w, state::CageFallOff);
            return;
        }
        wrestler_set_state_now(w, state::CageHangHit);
        w->state_step = 2;
        return;
    }
    if ((s8)chance_check(mem_s16(0x8014D250 + 2u * tbc_chance_row(o, moving))) != 0) {
        wrestler_set_anim(w, (s16)turnbuckle_anim(w), 14);
        wrestler_set_state_now(w, state::CageHang);
        return;
    }
    wrestler_set_state_now(w, state::CageHangHit);
}

// N64 0x8013C694: the wrestler's animation style from trait bits attrs +0x30: 0x10-0x200 give 1-6 (the highest
// wins); 0 with only 0x08 or without any of 0x3F8.
// No Mercy: anim_style_variant (0x8013061C). Traits at attrs +0x30 (+0x34 there); starts from the caller's
// a1 unless bit 0x08 is set, but then one of 0x10-0x200 always overwrites it; returns an s16.
s16 anim_style_variant(Wrestler *w, s32 fallback) {
    u32 traits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
    if (!(traits & 0x3F8))
        return 0;
    s32 style = fallback & -(s32)((traits & trait::StanceWrestling) == 0);
    if (traits & trait::StanceShoot) style = 1;
    if (traits & trait::StanceMartialArts) style = 2;
    if (traits & 0x40) style = 3;
    if (traits & trait::StanceNormal) style = 4;
    if (traits & 0x100) style = 5;
    if (traits & trait::StanceWomen) style = 6;
    return (s16)style;
}

// N64 0x800F4C30: state 0xAE, yanking the opponent off the cage: the handler only passes the context block
// (0x801588F0) to its worker (state_AE_cage_yank_attacker_body, 0x800F896C, in wm_walk.cpp). The body is in
// the worker, which takes the context block's address.
void state_AE_cage_yank_attacker() {
    state_AE_cage_yank_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4D10: state 0xB5, climbing the cage: the handler only passes the context block (0x801588F0) to
// its worker, state_B5_cage_top_climb_over_body (0x800F8E94).
void state_B5_cage_top_climb_over() {
    state_B5_cage_top_climb_over_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F87E0: the worker of state 0xAD, falling off the cage wall into the ring (state_step 0-3).
// No Mercy: state_C7_drop_down (0x800EF7D4), the same steps.
// - 0: anim 6542 (mode 9), step 1.
// - 1: on the last animation frame: step_vec (0, -20, 0), anim 6543 (mode 9), place_action_flags 0xB8 cleared and 0x08
//   set (in the ring), wrestler_set_step(-1).
// - 2: keep in bounds, translate by step_vec, step_vec.y -= 3 (f64); once point_120.y <= 100, pos.y = 90,
//   anim 6544 (mode 1), step 3.
// - 3: keep in bounds, move_event(ctx, 598).
void state_AD_cage_fall_off_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 6542, 9);
        g_cur_wrestler->state_step++;
        break;
    case 1:
        if (w->anim_frames_left != 1)
            break;
        w->step_vec.x = 0.0f;
        g_cur_wrestler->step_vec.z = 0.0f;
        g_cur_wrestler->step_vec.y = -20.0f;
        wrestler_set_anim(g_cur_wrestler, 6543, 9);
        g_cur_wrestler->place_action_flags &= (u16)~place_action_flags::AnyPlace;
        g_cur_wrestler->place_action_flags |= place_action_flags::InRing;
        wrestler_set_step(g_cur_wrestler, -1);
        break;
    case 2:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);  // translate (No Mercy wrestler_translate)
        w = g_cur_wrestler;
        w->step_vec.y = (f32)((f64)w->step_vec.y + -3.0);
        if (!((f64)w->point_120.y <= 100.0))
            break;
        w->pos.y = 90.0f;
        wrestler_set_anim(g_cur_wrestler, 6544, 1);
        g_cur_wrestler->state_step++;
        break;
    case 3:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 598);
        break;
    }
}

// N64 0x8013C8E0: anim_pick's kinds 1 and 7: an animation id from the wrestler's style.
// - The style variant: the attribute word at attrs +0x30, bits 0x10 / 0x20 / 0x40 / 0x80 / 0x100 / 0x200 ->
//   1 .. 6 (the highest set wins); none of 0x3F8 (or only 0x08) -> 0.
// - Kind 7: 5641 + variant.
// - Kind 1: weapon_flags 0x01: 6217 with weapon_flags 0x02, else 6212. Otherwise, a region condition (byte +0x62)
//   under 25: 5650 + that region (s8). Otherwise by the x-z distance to o (point_120): under 340
//   5641 + variant; over 360 5648; between, 5648 when already playing 5648, else 5641 + variant.
// No Mercy: idle_anim_pick (0x801307B8).
s32 idle_anim_pick(Wrestler *w, const Wrestler *o, s32 kind) {
    u32 style = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
    s32 variant;
    if (style & 0x3F8) {
        // ? the original masks its fourth argument (a3) with "bit 0x08 clear": the caller (anim_pick) does not
        // set a3, but whenever bit 0x08 is clear one of 0x10 .. 0x200 is set and overwrites it, so a3 never
        // reaches the result; written as 0 here.
        variant = 0;
        if (style & trait::StanceShoot)
            variant = 1;
        if (style & trait::StanceMartialArts)
            variant = 2;
        if (style & 0x40)
            variant = 3;
        if (style & trait::StanceNormal)
            variant = 4;
        if (style & 0x100)
            variant = 5;
        if (style & trait::StanceWomen)
            variant = 6;
    } else {
        variant = 0;
    }
    s32 anim;
    s16 pick_kind = (s16)kind;
    if (pick_kind == 1) {
        u8 flags = w->weapon_flags;
        if (flags & weapon_flags::HoldingWeapon) {
            if (flags & weapon_flags::WeaponKindBelow17)
                anim = 6217;
            else
                anim = 6212;
        } else if ((s16)wrestler_region_condition(w, (s8)w->weakest_region) < 25) {
            anim = (s32)(s8)w->weakest_region + 5650;
        } else {
            f64 distance = (f64)vec_xz_offset(&w->point_120, &o->point_120, nullptr);
            if (distance < 340.0) {
                anim = variant + 5641;
            } else if (360.0 < distance) {
                anim = 5648;
            } else if (w->anim_id != 5648) {
                anim = variant + 5641;
            } else {
                anim = 5648;
            }
        }
    } else if (pick_kind == 7) {
        anim = variant + 5641;
    } else {
        // ? any other kind returns the caller's t0 (never set here); anim_pick passes only 1 and 7.
        WM_UNDECOMPILED("kind other than 1 / 7: the original returns an unset register (t0)");
    }
    return (s16)anim;
}

// N64 0x8013DCCC: which way along the ring side the held d-pad / stick bits point, by the wrestler's
// ring_zone: 1 when they meet the zone's first mask (u16 table 0x8014EE94), else 2 when they meet its
// second (0x8014EE9C), else 0. (No Mercy's side_input_check, per its callers' notes.)
// No Mercy: side_input_check (0x80131DC8).
s32 side_input_check(Wrestler *w, u16 held) {
    s32 zone_offset = (s32)w->ring_zone * 2;
    if (mem_u16((u32)(A_SIDE_LEFT_DPAD + zone_offset)) & held)
        return 1;
    return (mem_u16((u32)(A_SIDE_RIGHT_DPAD + zone_offset)) & held) ? 2 : 0;
}

// N64 0x8013DD0C: the angle from the wrestler's point_120 to a ring corner (the (x, z) f32 pairs at
// 0x8014E5B0), by vec_xz_angle.
s32 angle_to_corner(Wrestler *w, s32 corner) {
    u32 row = (u32)((s32)(s16)corner * 8);
    f32 x = mem_f32(A_RING_CORNERS + row) - w->point_120.x;  // the ring corners, (x, z) f32 pairs
    f32 z = mem_f32(A_RING_CORNERS_Z + row) - w->point_120.z;
    return vec_xz_angle(x, z);
}
}  // namespace wm2000
