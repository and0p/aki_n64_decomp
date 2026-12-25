// rv_wrestler.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_wrestler.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// Not in the original (no N64 address of its own): reads a word / byte of wrestler record `slot` the
// way the original's unchecked index does. Slots 0-3 are the host records; any other slot (-1 is
// "none" in pair_slot / partner) reads the RDRAM image at 0x800F9D10 + 944 * slot, which is what the
// N64 reads there (for -1, the globals just before the wrestler array). Used by wrestler_update and
// wrestlers_update_all, both in rv_wrestler.cpp.
static u32 wrestler_rec_u32(s32 slot, u32 off) {
    if ((u32)slot < 4)
        return wf<u32>(&g_wrestlers[slot], off);
    return mem_u32(A_WRESTLERS + (u32)(944 * slot) + off);
}

static u8 wrestler_rec_u8(s32 slot, u32 off) {
    if ((u32)slot < 4)
        return wf<u8>(&g_wrestlers[slot], off);
    return mem_u8(A_WRESTLERS + (u32)(944 * slot) + off);
}

// N64 0x8009D8D0: one wrestler's state frame. Sets the handler context (g_cur_wrestler and the
// other records from g_cur_slot / g_cur_opp_slot and the record's slot bytes), clears the per-frame
// flag bits, then runs the per-frame timers and the state handler.
// No Mercy: wrestler_update (0x800E5890). Differences:
// - Takes no slot (reads g_cur_slot, set by the caller) and fills the g_cur_* globals instead of a
//   context record.
// - No state timer, airborne step, joint zone or state_move_step_auto.
// - The opponent distance and angle go to the globals 0x800F9B0C / 0x800F9B14 through
//   wrestler_dist_angle.
// - The Z button sets flags_hi 0x20000000; stopped play (match_play_stopped) sets flags_hi 0x10 and zeroes the input.
// - The callees after hits_taken_decay are spirit_update, out_of_place_timer, tag_rules_check,
//   hit_flash_tick and run_in_fresh_clear (no op argument).
// Steps:
// - The context: self, opponent, partner (+0x355), rec_c (+0x351), rec_d (+0x352).
// - frame_flags 0x01 cleared; the partner's flag words copied to partner_flags; flags_hi &=
//   0xD3BF838E, flags_lo &= 0xEFAFFFFF; frame_flags2 0x03 cleared; the slot's frame bit into
//   0x800FABD8.
// - Z held: flags_hi 0x20000000. Play stopped: no input, flags_hi 0x10. flags_lo 0x10: flags_hi 0x10.
// - Distance / angle to the opponent, ring zone, the per-frame timers, then g_state_handlers[state].
void wrestler_update() {
    s8 slot = (s8)g_cur_slot;
    s8 opp_slot = (s8)g_cur_opp_slot;
    // The original does not check the slot (lb g_cur_slot, then * 944).
    if ((u32)(s32)slot >= 4)
        RV_UNDECOMPILED("g_cur_slot outside 0-3");
    Wrestler *w = &g_wrestlers[0] + slot;
    g_cur_wrestler = w;
    g_cur_opponent = &g_wrestlers[0] + opp_slot;
    g_cur_partner = &g_wrestlers[0] + w->partner;
    g_cur_rec_c = &g_wrestlers[0] + w->pair_other;
    g_cur_rec_d = &g_wrestlers[0] + w->third_slot;
    // The partner's flag words, read through its unchecked slot (+0x355, lb).
    u32 partner_hi = wrestler_rec_u32(w->partner, 0x20);
    u32 partner_lo = wrestler_rec_u32(w->partner, 0x24);
    w->frame_flags &= (u8)~frame_flags::CornerSlumped;
    w->partner_flags[0] = partner_hi;
    w->partner_flags[1] = partner_lo;
    w->flags_hi &= 0xD3BF838E;
    w->flags_lo &= ~(flags_lo::RunAgain | flags_lo::Down | flags_lo::Running);
    g_cur_wrestler->frame_flags2 &= (u8)~(frame_flags2::TagReachSide | frame_flags2::TagReachCorner);
    // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit
    // (No Mercy's A_SLOT_BITS).
    mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
    if (g_cur_buttons & btn::Z)
        g_cur_wrestler->flags_hi |= flags_hi::ZHeld;  // Z held
    if (match_play_stopped()) {
        g_cur_buttons = 0;
        g_cur_pressed = 0;
        mem_w8(A_CUR_STICK_PUSHED, 0);  // the s8 input byte (No Mercy's ctx->stick_pushed)
        g_cur_wrestler->flags_hi |= flags_hi::Busy;
    }
    if (g_cur_wrestler->flags_lo & flags_lo::NextEntrantPending)
        g_cur_wrestler->flags_hi |= flags_hi::Busy;
    // The opponent's distance (0x800F9B0C, f32) and angle (0x800F9B14, s32), read by the handlers.
    // wrestler_dist_angle reads the opponent's point_120: the original does not check its slot.
    if ((u32)(s32)(s8)g_cur_opp_slot >= 4)
        RV_UNDECOMPILED("g_cur_opp_slot outside 0-3");
    s32 angle;
    f32 distance;
    wrestler_dist_angle(g_cur_wrestler, g_cur_opponent, &angle, &distance);
    mem_w32(A_FACING_TO_OPPONENT, (u32)angle);
    mem_wf32(A_OPP_DISTANCE, distance);
    g_cur_wrestler->ring_zone = (s16)ring_zone_of(&g_cur_wrestler->pos);
    hits_taken_decay(g_cur_wrestler, 1);
    spirit_update(g_cur_wrestler, nullptr, 2);
    out_of_place_timer(g_cur_wrestler);
    tag_rules_check(g_cur_wrestler);
    hit_flash_tick(g_cur_wrestler);
    run_in_fresh_clear(g_cur_wrestler);
    timed_press_check(g_cur_wrestler, g_cur_buttons, g_cur_pressed, 0);
    state_handler(g_cur_wrestler->state)();  // g_state_handlers (0x800E2FF0)
}

// N64 0x800A7240: turns the facing toward `angle` by at most `step`; on arrival sets the flag bits
// `flags_on_arrive` (high word into flags_hi, low word into flags_lo) and returns 1.
// No Mercy: wrestler_turn_toward (0x800EBA84). The arrival flags are a 64-bit pair over flags_hi /
// flags_lo (No Mercy: a u16 into pose_flags); otherwise no difference found.
u8 wrestler_turn_toward(Wrestler *w, s32 angle, s32 step, u64 flags_on_arrive) {
    s32 diff = angle_diff(angle, w->facing);
    if (abs_i(diff) < step) {
        w->facing = angle;
        w->flags_hi |= (u32)(flags_on_arrive >> 32);
        w->flags_lo |= (u32)flags_on_arrive;
        return 1;
    }
    w->facing = angle_add(w->facing, diff >= 0 ? step : -step);
    return 0;
}

// N64 0x800BBA00: the frame's wrestler passes. Ticks the wrestlers in an order that starts at the
// rotating slot 0x800EB466: paired-move leaders with their partners first, then everyone not done,
// then those whose state asked to run again; then the face-opponent turns, the start slot moves on,
// the per-frame object / CPU / animation / replay steps.
// No Mercy: wrestlers_update_all (0x80117F28). Differences:
// - No op argument and no reset branch (no state history); a dead loop first.
// - The "done" bit is flags_lo 0x20000000, the leader bit flags_lo 0x40000000, run-again flags_lo
//   0x10000000, face-opponent flags_hi 0x01.
// - Each tick is given its slot in g_cur_slot / g_cur_opp_slot; a partner's flags are tested (and
//   g_cur_slot set) before its -1 check.
// - One run-again pass (no objects_update, no second pass); the start slot is the old start + 1.
// - The face turn takes its angle from wrestler_dist_angle.
// - objects_update runs after the face turns, just before objects_cleanup (No Mercy: between its two
//   run-again passes); no objects_wrestler_contact; no state history.
// Steps:
// - A loop over the four that does nothing (see below).
// - wrestler_joints_update; clear flags_lo 0x20000000 on all four.
// - Pass 1 (leaders, flags_lo 0x40000000) with their pair_slot / pair_slot2; pass 2 (the rest);
//   pass 3 (flags_lo 0x10000000, run again).
// - Face-opponent turns (flags_hi 0x01, 341 a frame); 0x800EB466 + 1; objects_update,
//   objects_cleanup; the player-control bytes 0x8006A2A0; wrestlers_animate; replay_record.
void wrestlers_update_all() {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if ((w->flags_lo & flags_lo::PairLeader) && w->pair_slot != -1) {
            // ? The original counts a register from 1 to 4 here and does nothing with it (an empty
            // loop the compiler kept, 0x800BBA8C-0x800BBAA8).
            for (s16 k = 0; k < 4; k++) {
            }
        }
    }
    wrestler_joints_update();
    // 0x800EB466: s8 the slot the passes start at (rotates each frame; No Mercy's g_update_first_slot).
    s32 slot = (s8)mem_u8(A_UPDATE_FIRST_SLOT);
    for (s16 i = 0; i < 4; i++)
        g_wrestlers[i].flags_lo &= ~flags_lo::Updated;  // not done yet
    // The original does not check the start slot.
    if ((u32)slot >= 4)
        RV_UNDECOMPILED("start slot A_UPDATE_FIRST_SLOT outside 0-3");
    // Pass 1: wrestlers leading a paired move (flags_lo 0x40000000), each followed by its partners.
    do {
        Wrestler *w = &g_wrestlers[(s16)slot];
        if ((w->flags_lo & flags_lo::PairLeader) && !(w->flags_lo & flags_lo::Updated)) {
            g_cur_slot = (u8)slot;
            g_cur_opp_slot = (u8)w->opponent;
            wrestler_tick();
            for (s16 k = 0; k < 2; k++) {
                s8 linked_slot = (&w->pair_slot)[k];
                // The partner's done bit is read (and g_cur_slot set) before the -1 test.
                if (!(wrestler_rec_u32(linked_slot, 0x24) & flags_lo::Updated)) {
                    g_cur_slot = (u8)linked_slot;
                    g_cur_opp_slot = wrestler_rec_u8((&w->pair_slot)[k], 0x353);
                    if (linked_slot != -1)
                        wrestler_tick();
                }
            }
        }
        slot = (slot + 1) & 3;
    } while (slot != (s8)mem_u8(A_UPDATE_FIRST_SLOT));
    // Pass 2: everyone not done yet.
    slot = (s8)mem_u8(A_UPDATE_FIRST_SLOT);
    do {
        Wrestler *w = &g_wrestlers[(s16)slot];
        if (!(w->flags_lo & flags_lo::Updated)) {
            g_cur_slot = (u8)slot;
            g_cur_opp_slot = (u8)w->opponent;
            wrestler_tick();
        }
        slot = (slot + 1) & 3;
    } while (slot != (s8)mem_u8(A_UPDATE_FIRST_SLOT));
    // Pass 3: wrestlers whose state asked to run again (flags_lo 0x10000000).
    slot = (s8)mem_u8(A_UPDATE_FIRST_SLOT);
    do {
        Wrestler *w = &g_wrestlers[(s16)slot];
        if (w->flags_lo & flags_lo::RunAgain) {
            g_cur_slot = (u8)slot;
            g_cur_opp_slot = (u8)w->opponent;
            wrestler_tick();
        }
        slot = (slot + 1) & 3;
    } while (slot != (s8)mem_u8(A_UPDATE_FIRST_SLOT));
    // Face the opponent (flags_hi 0x01): turn toward it by 341 a frame.
    for (s16 i = 0; i < 4; i++) {
        if (g_wrestlers[i].flags_hi & flags_hi::FaceOpponent) {
            Wrestler *w = &g_wrestlers[i];
            s8 opp_slot = w->opponent;
            // The original does not check the opponent's slot (wrestler_dist_angle reads its record).
            if ((u32)(s32)opp_slot >= 4)
                RV_UNDECOMPILED("opponent slot outside 0-3");
            s32 angle;
            wrestler_dist_angle(w, &g_wrestlers[0] + opp_slot, &angle, nullptr);
            wrestler_turn_toward(w, angle, 341, 0);
        }
    }
    mem_w8(A_UPDATE_FIRST_SLOT, (u8)((mem_u8(A_UPDATE_FIRST_SLOT) + 1) & 3));
    objects_update();
    objects_cleanup();
    // 0x8006A2A0: u8 per slot, 1 while the slot is player-controlled (No Mercy's g_human_flags);
    // flags_lo 0x04 is CPU control.
    for (s16 i = 0; i < 4; i++)
        mem_w8(0x8006A2A0 + i, (g_wrestlers[i].flags_lo & flags_lo::CpuControlled) ? 0 : 1);
    wrestlers_animate();
    replay_record();
}

// N64 0x800BBFD8: one slot's frame (g_cur_slot): the pad's input remapped, the stick, the Z-button
// switch between player and CPU, the CPU's decision (run again while flags_lo 0x10000000), the state
// frame (again while flags_lo 0x10000000), then the animation-end bookkeeping.
// No Mercy: wrestler_tick (0x80118368). Differences:
// - Takes no slot (g_cur_slot); the input goes to g_cur_buttons / g_cur_pressed and the stick to the
//   globals 0x800FABD4 / 0x800FAF9E / 0x800FAF78 (no input record); no demo test.
// - The slot's pad is an s16 at 0x800FAF96; the stick byte is computed before the switch.
// - The switch needs only Z pressed (no C button) and is gated by the match type: singles needs
//   flags_lo 0x03, teams never, battle royal (0x400) always; switching to the CPU clears the AI
//   block's +0x00 / mode; the battle-royal tally bytes are 24 apart from 0x8007E850.
// - The CPU has no run-in exception and its stick byte goes to 0x800FAF78.
// - The animation-end test has one anim id (0x10FF) and calls anim_end_location only when not busy
//   (flags_hi 0x10), with no pose_lying_set_flags; the end sets flags_lo 0x400000 (No Mercy action_flags
//   Down) and the active window sets flags_hi 0x10 (Busy).
// Steps:
// - Record +0x02 == -1 (no wrestler): nothing.
// - Pad: held / pressed (remapped), stick x / y, the stick byte (either over 40).
// - Z pressed: maybe switch player / CPU.
// - CPU: ai_update until flags_lo 0x10000000 clears, then its buttons and stick byte.
// - wrestler_update until flags_lo 0x10000000 clears.
// - Animation end / active window, then flags_lo 0x20000000 (done).
void wrestler_tick() {
    s8 slot = (s8)g_cur_slot;
    // The original does not check the slot.
    if ((u32)(s32)slot >= 4)
        RV_UNDECOMPILED("g_cur_slot outside 0-3");
    if (g_wrestlers[slot].roster_id == -1)  // +0x02: No Mercy's roster_id
        return;
    // 0x800FAF96: s16 per slot, the slot's pad (No Mercy's A_SLOT_PAD, s32 there); pads are 12 bytes
    // from 0x8006E178: held +4, pressed +6, stick x +0xA, stick y +0xB.
    s16 pad = mem_s16(A_SLOT_PAD + 2 * (s32)slot);
    u32 pad_rec = A_PADS + (u32)(12 * (s32)pad);
    g_cur_buttons = mem_u16(pad_rec + 4);
    g_cur_pressed = mem_u16(pad_rec + 6);
    // a2 (the button register) is not touched between the two calls: the second starts with the
    // first call's last button. The first starts with wrestler_tick's entry a2, taken as 0 here.
    u32 last_button = input_remap(pad, &g_cur_buttons, 0);
    input_remap(pad, &g_cur_pressed, last_button);
    // 0x800FABD4 / 0x800FAF9E: s16 stick x / y (No Mercy's ctx->stick_x / stick_y).
    s16 stick_x = (s8)mem_u8(pad_rec + 0xA);
    mem_w16(A_CUR_STICK_X, (u16)stick_x);
    mem_w16(A_CUR_STICK_Y, (u16)(s16)(s8)mem_u8(pad_rec + 0xB));
    // 0x800FAF78: the s8 stick byte (No Mercy's ctx->stick_pushed): 1 when either axis is past 40.
    if (abs_i(stick_x) < 41 && abs_i(mem_s16(A_CUR_STICK_Y)) < 41)
        mem_w8(A_CUR_STICK_PUSHED, 0);
    else
        mem_w8(A_CUR_STICK_PUSHED, 1);
    // Z pressed (the pad's raw pressed word): switch the slot between player and CPU.
    s32 z_pressed = (mem_u16(A_PADS + (u32)(12 * (s32)pad) + 6) & btn::Z) != 0;
    if (z_pressed) {
        s32 toggle = z_pressed;
        u16 type_hi = (u16)(g_match_type >> 16);  // lhu of g_match_type's upper half
        if (type_hi & (match_type::Singles >> 16)) {  // singles: only with flags_lo 0x03
            Wrestler *w = &g_wrestlers[(s8)g_cur_slot];
            toggle = z_pressed & -(s32)((w->flags_lo & flags_lo::Spare) != 0);
        }
        type_hi = (u16)(g_match_type >> 16);
        toggle &= -(s32)((type_hi & (match_type::Tag >> 16)) == 0);  // teams: never
        if (type_hi & (match_type::Elimination >> 16))              // battle royal: always (1 or 2)
            toggle += 1;
        if ((s16)toggle != 0) {
            s8 cur_slot = (s8)g_cur_slot;
            Wrestler *w = &g_wrestlers[cur_slot];
            if (w->flags_lo & flags_lo::CpuControlled) {
                w->flags_lo &= ~flags_lo::CpuControlled;  // back to the player
            } else {
                w->flags_lo |= flags_lo::CpuControlled;    // to the CPU, its AI block restarted
                g_ai_blocks[cur_slot].a00 = 0;
                g_ai_blocks[cur_slot].mode = ai_mode::Think;
            }
            if ((u16)(g_match_type >> 16) & (match_type::Elimination >> 16)) {
                s8 tally_slot = (s8)g_cur_slot;
                // 0x8007E850: 24 bytes per slot (No Mercy's A_FALL_TALLIES, 28 there): +1 CPU, +0 player.
                if (g_wrestlers[tally_slot].flags_lo & flags_lo::CpuControlled)
                    mem_w8(0x8007E851 + (u32)(24 * (s32)tally_slot), 1);
                else
                    mem_w8(A_FALL_TALLIES + (u32)(24 * (s32)tally_slot), 1);
            }
        }
    }
    // CPU control (flags_lo 0x04): decide, again while the state asks (flags_lo 0x10000000).
    if (g_wrestlers[(s8)g_cur_slot].flags_lo & flags_lo::CpuControlled) {
        s8 cpu_slot;
        do {
            ai_update();
            cpu_slot = (s8)g_cur_slot;
        } while (g_wrestlers[cpu_slot].flags_lo & flags_lo::RunAgain);
        g_cur_buttons = g_ai_blocks[cpu_slot].held;
        g_cur_pressed = g_ai_blocks[cpu_slot].pressed;
        mem_w16(A_CUR_STICK_X, 0);
        mem_w16(A_CUR_STICK_Y, 0);
        mem_w8(A_CUR_STICK_PUSHED, (u8)g_ai_blocks[cpu_slot].stick[0]);
    }
    Wrestler *w;
    do {
        wrestler_update();
        w = &g_wrestlers[(s8)g_cur_slot];
    } while (w->flags_lo & flags_lo::RunAgain);
    s16 frame = w->anim_frame;
    if (w->anim_frame == 0)
        frame = 1;
    if (w->flags_hi & flags_hi::Busy) {
        // Busy: the animation's end (frame reaches anim player +0x14) sets flags_lo 0x400000.
        if (!(frame < w->anim_player[0x14]) && w->anim_id != 0x10FF)
            w->flags_lo |= flags_lo::Down;
    } else {
        if (!(frame < w->anim_player[0x14]) && w->anim_id != 0x10FF) {
            w->flags_lo |= flags_lo::Down;
            anim_end_location(w);
        }
        // Inside the animation's active window (anim player +0x0E .. +0x0F): busy.
        Wrestler *cur = &g_wrestlers[(s8)g_cur_slot];
        if (!(cur->flags_lo & flags_lo::Down) && !(frame < cur->anim_player[0xE]) && !(cur->anim_player[0xF] < frame))
            cur->flags_hi |= flags_hi::Busy;
    }
    g_wrestlers[(s8)g_cur_slot].flags_lo |= flags_lo::Updated;  // done this frame
}

// N64 0x800BC69C: applies the pad's button configuration (9 bytes at 0x8007E908 + 9 * pad) to one
// input word: each configured button found is replaced by the action bits it is set to.
// No Mercy: input_remap (0x80132940). The pad is an s16; the configuration table is 0x8007E908 and
// the action tables 0x800E3A70 / 0x800E3A80; the button bit is not cleared before the loop.
// The original leaves the button register (a2) unset before the loop: a configuration byte over 8 on
// the first button uses the caller's a2. The decomp passes it in as `button` and returns the last button
// (a2 on return) so the caller can carry it into the next call.
u32 input_remap(s16 pad, u16 *word, u32 button) {
    u32 config = 0x8007E908 + (u32)(9 * (s32)pad);
    u16 remapped = *word & 0x1FC0;
    u32 configured = 0;
    for (s16 i = 0; i < 8; i++) {
        // Jump table 0x800E56A0 (read from the image: 0x800BC704 .. 0x800BC744).
        switch (mem_u8(config + i)) {
        case 0: button = btn::A; break;
        case 1: button = btn::B; break;
        case 2: button = btn::L; break;
        case 3: button = btn::R; break;
        case 4: button = btn::CUp; break;
        case 5: button = btn::CDown; break;
        case 6: button = btn::CLeft; break;
        case 7: button = btn::CRight; break;
        case 8: button = btn::Z; break;
        default: break;  // keeps the previous button, as the original does
        }
        configured |= button;
        if (*word & button) {
            *word = (u16)(*word & ~button);
            remapped |= mem_u16(0x800E3A70 + 2 * (u32)i);  // the action for configuration button i
        }
    }
    if (*word & ~configured & 0xFFFFE03F)
        remapped |= mem_u16(0x800E3A80);  // an unconfigured button pressed
    *word = remapped;
    return button;
}

// N64 0x800C02E4: clears flags_lo 0x20 when flags_lo 0x02 and 0x20 are set and health_max (+0x12)
// is below 248.
// No Mercy: run_in_fresh_clear (0x8011D7EC). There the limit is 249, and in a championship match the
// mark is kept for a human (the earlier name here, hit_flash, was wrong).
void run_in_fresh_clear(Wrestler *w) {
    if ((w->flags_lo & flags_lo::RunIn) && (w->flags_lo & flags_lo::FreshRunIn) && w->health_max < 248)
        w->flags_lo &= ~flags_lo::FreshRunIn;
}

// N64 0x800C49B4: op 0 holds the hit count for 60 frames; op 1 counts down, then clears it.
// No Mercy: hits_taken_decay (0x80122AB0). The timer is an s16 per slot at 0x800EB4D0 (No Mercy an
// s32); the slot is read as a signed byte; otherwise no difference found.
void hits_taken_decay(Wrestler *w, s16 op) {
    if (op == 0) {
        mem_w16(0x800EB4D0 + 2 * (s32)(s8)w->slot, 60);
        return;
    }
    if (op != 1)
        return;
    u32 timer_addr = 0x800EB4D0 + 2 * (s32)(s8)w->slot;  // the slot's hit-count timer
    s16 timer = mem_s16(timer_addr);
    if (timer > 0)
        mem_w16(timer_addr, (u16)(timer - 1));
    else
        w->hits_taken = 0;
}

// N64 0x800D49A0: for each of the four wrestlers, copies joints 1-19 of its model block (two points
// each) into the record: the first point to +0x5C + 16 * joint (joint 1 lands on point_120), the
// second to +0x1CC + 16 * joint.
// No Mercy: wrestler_joints_update (0x8012FEDC). Copies two points per joint (No Mercy one), with
// 16-byte strides; no point_120 midpoint afterwards (point_120 is joint 1's first point as copied).
void wrestler_joints_update() {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        // A_MODELS: 2852-byte model blocks, joints 124 bytes apart.
        u32 model = A_MODELS + 2852 * (u32)i;
        for (s16 j = 1; j < 20; j++) {
            u32 joint = model + 124 * (u32)j;
            wf<f32>(w, 0x5C + 16 * j) = mem_f32(joint + 0x54);   // x
            wf<f32>(w, 0x64 + 16 * j) = mem_f32(joint + 0x5C);   // z
            wf<f32>(w, 0x60 + 16 * j) = mem_f32(joint + 0x58);   // y
            wf<f32>(w, 0x1CC + 16 * j) = mem_f32(joint + 0x6C);  // x
            wf<f32>(w, 0x1D4 + 16 * j) = mem_f32(joint + 0x74);  // z
            wf<f32>(w, 0x1D0 + 16 * j) = mem_f32(joint + 0x70);  // y
        }
    }
}

// N64 0x800D91C0: in tag matches (g_match_type 0x200 in the upper half) without rule 0x40, a legal
// man (flags_lo 0x200) counts his u16 at 0x800F9850 + 2 * slot up every frame (the tag timer).
// No Mercy: tag_rules_check (0x80137F84). The counter is a u16 global per slot (No Mercy the record's
// tag_state); otherwise no difference found.
void tag_rules_check(Wrestler *w) {
    if (!((u16)(g_match_type >> 16) & (match_type::Tag >> 16)))
        return;
    if ((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16))
        return;
    if (!(w->flags_lo & flags_lo::Legal))
        return;
    u32 timer_addr = A_TAG_TIMER + 2 * (s32)(s8)w->slot;  // the slot's tag timer
    mem_w16(timer_addr, (u16)(mem_u16(timer_addr) + 1));
}

// N64 0x800A6BE0: puts the wrestler into a new state.
// - state = new_state; state_step / scratch_flags / state_flags zeroed.
// - flags_hi 0x108 cleared and 0x10 set; flags_lo 0x10000000 (rerun now) cleared.
// - Then resets the slot's apron-walk hold counter (input_apron_dpad with mode 0).
// No Mercy: wrestler_set_state (0x800EB5E0). Differences:
// - No prev_state / prev_step save, no state_timer / call_flags / stay_flags / bounds_override, no
//   state-dependent foul / beaten clears.
// - The flag changes are flags_hi &= ~0x108, |= 0x10 and flags_lo &= ~0x10000000.
// - Adds the input_apron_dpad(w, 0, 0, 0) call (zeroes the slot's counter at 0x800F98D0).
void wrestler_set_state(Wrestler *w, s32 new_state) {
    // The asm handles flags_hi / flags_lo as one 64-bit pair; the ops on each word are these.
    w->state = (s16)new_state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->flags_hi = (w->flags_hi & ~(flags_hi::PushingDazed | flags_hi::RunStrikeCamera)) | flags_hi::Busy;
    w->flags_lo &= ~flags_lo::RunAgain;  // rerun the new state now: off
    input_apron_dpad(w, 0, 0, 0);  // mode 0: zeroes this slot's apron-walk hold counter (0x800F98D0); result unused
}

// N64 0x800A6C48: wrestler_set_state, inlined, then flags_lo 0x10000000 so the new state runs again
// this frame.
// No Mercy: wrestler_set_state_now (0x800EB6D4). The set-state body is inlined (same as
// wrestler_set_state above); the rerun bit is flags_lo 0x10000000 (No Mercy: update_flags RunAgain).
void wrestler_set_state_now(Wrestler *w, s32 new_state) {
    w->state = (s16)new_state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->flags_hi = (w->flags_hi & ~(flags_hi::PushingDazed | flags_hi::RunStrikeCamera)) | flags_hi::Busy;
    w->flags_lo &= ~flags_lo::RunAgain;
    input_apron_dpad(w, 0, 0, 0);  // mode 0: zeroes this slot's apron-walk hold counter; result unused
    w->flags_lo |= flags_lo::RunAgain;  // rerun the new state this frame
}

// N64 0x800A6CDC: wrestler_set_state, inlined, then unlinks the wrestler: pair_slot / pair_slot2 = -1
// and flags_lo 0x40000000 (grapple lead) cleared.
// No Mercy: wrestler_set_state_free (0x800EB704). The set-state body is inlined and the unlink is
// done in place (No Mercy calls wrestler_unpair): link bytes +0x362 / +0x363 set to -1, flags_lo
// 0x40000000 cleared.
void wrestler_set_state_free(Wrestler *w, s32 new_state) {
    w->state = (s16)new_state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->flags_hi = (w->flags_hi & ~(flags_hi::PushingDazed | flags_hi::RunStrikeCamera)) | flags_hi::Busy;
    w->flags_lo &= ~flags_lo::RunAgain;
    input_apron_dpad(w, 0, 0, 0);  // mode 0: zeroes this slot's apron-walk hold counter; result unused
    w->pair_slot = -1;
    w->pair_slot2 = -1;
    w->flags_lo &= ~flags_lo::PairLeader;  // grapple lead off
}

// N64 0x800A6D80: wrestler_set_state_free, inlined, then flags_lo 0x10000000 so the new state runs
// again this frame.
// No Mercy: wrestler_set_state_free_now (0x800EB730). Everything inlined; grapple lead (flags_lo
// 0x40000000) is cleared before the link bytes are written (order has no effect); rerun bit is
// flags_lo 0x10000000.
void wrestler_set_state_free_now(Wrestler *w, s32 new_state) {
    w->state = (s16)new_state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->flags_hi = (w->flags_hi & ~(flags_hi::PushingDazed | flags_hi::RunStrikeCamera)) | flags_hi::Busy;
    w->flags_lo &= ~flags_lo::RunAgain;
    input_apron_dpad(w, 0, 0, 0);  // mode 0: zeroes this slot's apron-walk hold counter; result unused
    w->flags_lo &= ~flags_lo::PairLeader;  // grapple lead off
    w->pair_slot = -1;
    w->pair_slot2 = -1;
    w->flags_lo |= flags_lo::RunAgain;  // rerun the new state this frame
}

// N64 0x800D4CC4: for an end pose (+0x36F) in 7-32, sets face down (flags_lo 0x200000) on even poses and
// clears it on odd ones; returns 1 when the end pose is 7 or more (lying), else 0.
// No Mercy: pose_lying_set_flags (0x80130180). Range 7-32 (No Mercy 20-47) with face down on even
// poses; no sitting flag; the return is pose >= 7 for any pose, also above the range where the flag is
// left alone (No Mercy returns 0 outside its range).
u8 pose_lying_set_flags(Wrestler *w) {
    u8 pose = w->anim_player[7];  // +0x36F: the end pose
    if ((u32)(pose - 7) < 26) {
        // jump table 0x800E6C60: even (pose - 7) -> clear, odd -> set
        if (((pose - 7) & 1) == 0)
            w->flags_lo &= ~flags_lo::FaceDown;  // face up
        else
            w->flags_lo |= flags_lo::FaceDown;  // face down
    }
    return (u8)(w->anim_player[7] >= 7);
}

// N64 0x800A93C0: true while play is stopped: the match is over (byte 0x800FADCF bit 0x40), or any wrestler
// present (s16 +0x02 not -1) is in state 143 (run-in) or has flags_lo 0x10 (next entrant pending).
// - The four records are walked in slot order; the first that matches returns 1.
// No Mercy: match_play_stopped (0x800ED9C4).
u8 match_play_stopped() {
    if (mem_u8(0x800FADCF) & match_flags1::MatchOver)  // ? match-end bit (the byte before A_RUNIN_FLAGS)
        return 1;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // slot not in the match
            continue;
        if (w->state == state::RunIn)
            return 1;
        // The original tests the 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
        if (w->flags_lo & flags_lo::NextEntrantPending)
            return 1;
    }
    return 0;
}

// N64 0x800BF700: the spirit meter's timers, by op `op`, with four s16 per-slot timers: 0x800EB498 (the spirit
// drift, 120 frames), 0x800EB4A0 (flags_lo 0x20000, 300), 0x800EB4A8 (flags_lo 0x40000, 600) and 0x800EB4B0
// (flags_lo 0x80000, 600). Returns 0, or for op 4 the 0x800EB4B0 timer.
// - 0: all four reset.
// - 1 (not with flags_lo 0xE0000): the other three reset; every 120 frames the spirit moves: with flags_lo 0x100
//   against an opponent without it, down 8 (to 1 at least); otherwise toward 50: down 1 from above 50, up 3 below
//   31, up 2 from 31 to 49.
// - 2: each of flags_lo 0x40000 / 0x80000 / 0x20000 resets the other two timers and counts its own down; at 0
//   the spirit is set to 70 / 50 / 50 and the bit cleared.
// - 3: flags_lo 0x40000 / 0x80000 take 60 off their own timer.
// No Mercy: spirit_update (0x8011D100).
s16 spirit_update(Wrestler *w, Wrestler *o, s16 op) {
    u32 slot_offset = 2u * (u32)(s32)(s8)w->slot;  // the timers are s16 per slot
    u32 drift_timer = 0x800EB498u + slot_offset;
    u32 empty_timer = 0x800EB4A0u + slot_offset;
    u32 special_timer = 0x800EB4A8u + slot_offset;
    u32 finisher_timer = 0x800EB4B0u + slot_offset;
    switch (op) {
    case 0:
        mem_w16(drift_timer, 120);
        mem_w16(empty_timer, 300);
        mem_w16(special_timer, 600);
        mem_w16(finisher_timer, 600);
        return 0;
    case 1: {
        if (w->flags_lo & flags_lo::SpiritMode)
            return 0;
        mem_w16(empty_timer, 300);
        mem_w16(special_timer, 600);
        mem_w16(finisher_timer, 600);
        u16 left = (u16)(mem_u16(drift_timer) - 1);
        mem_w16(drift_timer, left);
        if ((s16)left > 0)
            return 0;
        mem_w16(drift_timer, 120);
        if ((w->flags_lo & flags_lo::OnFloor) && !(o->flags_lo & flags_lo::OnFloor)) {
            w->spirit = (s16)(w->spirit - 8);
            if (w->spirit > 0)
                return 0;
            w->spirit = 1;
            return 0;
        }
        s16 spirit = w->spirit;
        if (spirit >= 51)
            w->spirit = (s16)(spirit - 1);
        else if (spirit == 50)
            return 0;
        else if (spirit < 31)
            w->spirit = (s16)(spirit + 3);
        else
            w->spirit = (s16)(spirit + 2);  // ? 49 + 2 overshoots 50 (then drifts back down)
        return 0;
    }
    case 2: {
        if (w->flags_lo & flags_lo::Special) {
            mem_w16(empty_timer, 300);
            mem_w16(finisher_timer, 600);
            u16 left = (u16)(mem_u16(special_timer) - 1);
            mem_w16(special_timer, left);
            if ((s16)left <= 0) {
                w->spirit = 70;
                w->flags_lo &= ~(u32)flags_lo::Special;
            }
        }
        if (w->flags_lo & flags_lo::FinisherMode) {
            mem_w16(empty_timer, 300);
            mem_w16(special_timer, 600);
            u16 left = (u16)(mem_u16(finisher_timer) - 1);
            mem_w16(finisher_timer, left);
            if ((s16)left <= 0) {
                w->spirit = 50;
                w->flags_lo &= ~(u32)flags_lo::FinisherMode;
            }
        }
        if (w->flags_lo & flags_lo::SpiritEmpty) {
            mem_w16(special_timer, 600);
            mem_w16(finisher_timer, 600);
            u16 left = (u16)(mem_u16(empty_timer) - 1);
            mem_w16(empty_timer, left);
            if ((s16)left <= 0) {
                w->spirit = 50;
                w->flags_lo &= ~(u32)flags_lo::SpiritEmpty;
            }
        }
        return 0;
    }
    case 3:
        if (w->flags_lo & flags_lo::Special)
            mem_w16(special_timer, (u16)(mem_u16(special_timer) - 60));
        if (w->flags_lo & flags_lo::FinisherMode)
            mem_w16(finisher_timer, (u16)(mem_u16(finisher_timer) - 60));
        return 0;
    case 4:
        return mem_s16(finisher_timer);
    default:
        return 0;
    }
}

// N64 0x800D4BFC: sets the location bits of flags_lo (mask 0x1C0) from the byte at +0x36E: 1 gives
// 0x40, 2 gives 0x100, 3 gives 0x80; any other value leaves the flags alone.
// No Mercy: anim_end_location (0x801300F0).
void anim_end_location(Wrestler *w) {
    switch (w->anim_player[6]) {  // ? byte +0x36E (inside anim_player), read as a u8
    case 1:
        w->flags_lo = (w->flags_lo & ~(u32)flags_lo::AnyPlace) | flags_lo::InRing;
        break;
    case 2:
        w->flags_lo = (w->flags_lo & ~(u32)flags_lo::AnyPlace) | flags_lo::OnFloor;
        break;
    case 3:
        w->flags_lo = (w->flags_lo & ~(u32)flags_lo::AnyPlace) | flags_lo::OnApron;
        break;
    default:
        break;
    }
    // The asm also rewrites flags_hi unchanged (the high half of the 64-bit and / or).
}

// N64 0x800D90E8: while flags_hi 0x80000 is set, counts the slot's frames (u16 at 0x800F9840 + 2 x
// slot) and sets flags_hi 0x100000 once the count passes the limit for the mode byte 0x8007FC2C (s16
// table 0x800E3FA8); otherwise clears flags_hi 0x100000 and the count.
// No Mercy: out_of_place_timer (0x80137F24).
void out_of_place_timer(Wrestler *w) {
    const u32 kCount = 0x800F9840;  // s16[4]: frames counted per slot
    if (w->flags_hi & flags_hi::OutOfPlace) {
        u32 count_addr = kCount + 2 * (s32)(s8)w->slot;
        mem_w16(count_addr, (u16)(mem_u16(count_addr) + 1));
        s8 mode = mem_s8(0x8007FC2C);  // ? the byte that picks the limit
        if (mem_s16(0x800E3FA8 + 2 * (s32)mode) < mem_s16(kCount + 2 * (s32)(s8)w->slot))
            w->flags_hi |= flags_hi::OutOfPlaceTooLong;
    } else {
        w->flags_hi &= (u32)~flags_hi::OutOfPlaceTooLong;
        mem_w16(kCount + 2 * (s32)(s8)w->slot, 0);
    }
}

// N64 0x800A712C: the xz distance and angle from a's point_120 to b's point_120; stores the angle in *angle and
// the distance in *distance, each only when its pointer is non-null.
void wrestler_dist_angle(Wrestler *a, Wrestler *b, s32 *angle, f32 *distance) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } offset;  // sp+16: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&a->point_120, &b->point_120, &offset);
    if (angle != nullptr)
        *angle = offset.angle;  // sp+28
    if (distance != nullptr)
        *distance = offset.distance;  // sp+20
}

// N64 0x800A7188: on the last frame of the animation (anim_frames_left == 1), applies that frame and puts the
// wrestler into state 0x2B (recover) directly; returns 1 then, 0 otherwise.
// - state 0x2B, state_step / scratch_flags / state_flags cleared.
// - flags_hi: 0x108 cleared, 0x10 set; flags_lo: 0x10000000 cleared.
// - input_apron_dpad(w, 0, 0, 0), then flags_lo 0x10000000 set again.
s32 wrestler_to_recover(Wrestler *w) {
    if (w->anim_frames_left != 1)
        return 0;
    anim_end_apply(w);
    w->state = state::SettleAfterAnimation;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;  // +0x360 (sh)
    w->flags_hi = (w->flags_hi & (u32)~(flags_hi::PushingDazed | flags_hi::RunStrikeCamera)) | flags_hi::Busy;
    w->flags_lo = (w->flags_lo & (u32)~flags_lo::RunAgain) | 0u;
    input_apron_dpad(w, 0, 0, 0);  // return value not used
    w->flags_hi = w->flags_hi | 0u;
    w->flags_lo = w->flags_lo | flags_lo::RunAgain;
    return 1;
}

// N64 0x800E0780: with button bit 0x2000 in `buttons` and finisher mode on (flags_lo 0x80000), ends
// finisher mode and sets the spirit back to 50. No Mercy: finisher_mode_end (0x8013F7F0).
// No Mercy: finisher_mode_end (0x8013F7F0).
void finisher_mode_end(Wrestler *w, u16 buttons) {
    if (!(buttons & btn::Z))
        return;
    if (!(w->flags_lo & flags_lo::FinisherMode))  // (the flags_hi half is 0)
        return;
    w->flags_lo &= (u32)~flags_lo::FinisherMode;
    w->spirit = 50;
}
}  // namespace revenge
