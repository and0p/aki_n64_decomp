// wt_wrestler.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_wrestler.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800A1E30: sets the face-down flag from the current animation's pose class (anim player +7, +0x35F).
// - Poses 7-28 (0x1C): sets face down (flags_lo 0x8000) on even poses and clears it on odd ones.
// - Returns 1 when the pose class is 7 or more (lying), else 0.
// Revenge: pose_lying_set_flags (0x800D4CC4). The range is 7-28 (Revenge 7-32) and the face-down bit is
// flags_lo 0x8000; the return is likewise pose >= 7 for any pose, also above the range where the flag is
// left alone.
s32 pose_lying_set_flags(Wrestler *w) {
    u8 pose = w->anim_player[7];  // +0x35F: AnimPlayer.pose_class
    if ((u32)(pose - 7) < 22) {
        // jump table 0x800E7EC0: even (pose - 7) -> clear, odd -> set
        if (((pose - 7) & 1) == 0)
            w->flags_lo &= ~(u32)flags_lo::FaceDown;  // face up (FACE_DOWN off); the original also ANDs flags_hi with -1
        else
            w->flags_lo |= flags_lo::FaceDown;        // face down (FACE_DOWN)
    }
    if (w->anim_player[7] < 7)
        return 0;
    return 1;
}

// N64 0x800A54B0: puts the wrestler into a new state.
// Revenge: wrestler_set_state (0x800A6BE0). No state_counter (World Tour has none); the flag changes are
// flags_hi &= ~0x42 and flags_lo &= ~0x1000000 (rerun now), with no bit set (Revenge also sets flags_hi
// 0x10, busy); the call is input_apron_dpad(w, 0, 0, 0) as Revenge's input_apron_dpad.
// - state = new_state; state_step and state_flags (+0x350) zeroed.
// - flags_hi 0x42 cleared, flags_lo 0x1000000 (rerun the new state now) cleared.
// - input_apron_dpad with mode 0.
void wrestler_set_state(Wrestler *w, s32 new_state) {
    w->state = (s16)new_state;  // the original reads the argument's low half (lh): declared s16
    w->state_step = 0;
    w->state_flags = 0;
    // The asm handles flags_hi / flags_lo as one 64-bit pair; the ops on each word are these.
    w->flags_hi &= ~(u32)(flags_hi::PushingDazed | flags_hi::RunStrikeCamera);  // (Revenge clears its 0x108 here)
    w->flags_lo &= ~(u32)flags_lo::RunAgain;  // rerun the new state now: off
    input_apron_dpad(w, 0, 0, 0);     // mode 0 (Revenge's input_apron_dpad: resets the slot's apron-walk counter)
}

// N64 0x800A56E0: turns the facing toward `angle` by at most `step`; on arrival snaps to it, ORs the flag
// pair `flags_on_arrive` (high word into flags_hi, low word into flags_lo) and returns 1; otherwise
// returns 0.
// Revenge: wrestler_turn_toward (0x800A7240). No difference found.
s32 wrestler_turn_toward(Wrestler *w, s32 angle, s32 step, u64 flags_on_arrive) {
    s32 diff = angle_diff(angle, w->facing);
    if (abs_i(diff) < step) {
        w->facing = angle;
        w->flags_hi |= (u32)(flags_on_arrive >> 32);
        w->flags_lo |= (u32)flags_on_arrive;
        return 1;
    }
    // The original reuses the diff's stack slot for the step taken.
    if (diff < 0)
        diff = -step;
    else
        diff = step;
    w->facing = angle_add(w->facing, diff);
    return 0;
}

// Host helpers (no N64 address): a field of the wrestler record `slot`, where the slot may be outside 0-3
// (-1 = "none" in pair_slot / pair_slot2). For such a slot the original reads 0x800F07F0 + 928 * slot,
// i.e. the globals just before the wrestler array; that is read from the RDRAM image here. Kept static
// in wt_wrestler.cpp as in Revenge's rv_wrestler.cpp.
static u32 wrestler_rec_u32(s32 slot, u32 off) {
    if ((u32)slot < 4)
        return wf<u32>(&g_wrestlers[slot], off);
    return mem_u32(A_WRESTLERS + (u32)(928 * slot) + off);
}

static s8 wrestler_rec_s8(s32 slot, u32 off) {
    if ((u32)slot < 4)
        return wf<s8>(&g_wrestlers[slot], off);
    return mem_s8(A_WRESTLERS + (u32)(928 * slot) + off);
}

// N64 0x800B4178: the frame's wrestler passes.
// - Ticks the wrestlers in an order that starts at the rotating slot g_update_first:
//   - Pass 1: grapple leaders with their pair_slot / pair_slot2 partners.
//   - Pass 2: everyone not done.
//   - Pass 3: those whose state asked to run again.
// - Then the face-opponent turns, the start slot moves on, the weapons, the player-control bytes and the
//   ground contact.
// Revenge: wrestlers_update_all (0x800BBA00). Differences:
// - No dead loop first; wrestler_joints_update (Revenge's wrestler_joints_update) is called before the done
//   bits are cleared, and they are cleared by four unrolled statements.
// - Done is flags_lo 0x2000000, leader flags_lo 0x4000000, run-again flags_lo 0x1000000, face-opponent
//   flags_lo 0x10000000 (Revenge flags_hi 0x01).
// - After the turns: weapons_tick / weapons_update_models instead of objects_update / objects_cleanup;
//   the player-control bytes are at 0x80057668; then wrestlers_animate instead of
//   wrestlers_animate / replay_record.
// - Partners: as in Revenge, a partner's done bit is read (and g_cur_slot set) before its -1 test.
void wrestlers_update_all() {
    wrestler_joints_update();
    for (s16 i = 0; i < 4; i++)
        g_wrestlers[i].flags_lo &= ~(u32)flags_lo::Updated;  // not done yet (the original also ANDs flags_hi with -1)
    s16 slot = mem_s8(A_UPDATE_FIRST_SLOT);
    // The original does not check the start slot (out of 0-3 it would never return to it).
    if ((u32)(s32)slot >= 4)
        WT_UNDECOMPILED("g_update_first outside 0-3");
    // Pass 1: grapple leaders (flags_lo 0x4000000), each followed by its two pair slots.
    do {
        if ((g_wrestlers[slot].flags_lo & flags_lo::PairLeader) && !(g_wrestlers[slot].flags_lo & flags_lo::Updated)) {
            g_cur_slot = (s8)slot;
            g_cur_opp_slot = g_wrestlers[slot].opponent;
            wrestler_tick();
            for (s16 k = 0; k < 2; k++) {
                s8 linked = (&g_wrestlers[slot].pair_slot)[k];  // +0x352 / +0x353
                // The partner's done bit is read (and g_cur_slot set) before the -1 test.
                if (!(wrestler_rec_u32(linked, 0x1C) & flags_lo::Updated)) {
                    g_cur_slot = (&g_wrestlers[slot].pair_slot)[k];
                    g_cur_opp_slot = wrestler_rec_s8((&g_wrestlers[slot].pair_slot)[k], 0x343);  // its opponent
                    if (g_cur_slot != -1)
                        wrestler_tick();
                }
            }
        }
        slot = (s16)((slot + 1) & 3);
    } while (slot != mem_s8(A_UPDATE_FIRST_SLOT));
    // Pass 2: everyone not done yet.
    slot = mem_s8(A_UPDATE_FIRST_SLOT);
    do {
        if (!(g_wrestlers[slot].flags_lo & flags_lo::Updated)) {
            g_cur_slot = (s8)slot;
            g_cur_opp_slot = g_wrestlers[slot].opponent;
            wrestler_tick();
        }
        slot = (s16)((slot + 1) & 3);
    } while (slot != mem_s8(A_UPDATE_FIRST_SLOT));
    // Pass 3: wrestlers whose state asked to run again (flags_lo 0x1000000).
    slot = mem_s8(A_UPDATE_FIRST_SLOT);
    do {
        if (g_wrestlers[slot].flags_lo & flags_lo::RunAgain) {
            g_cur_slot = (s8)slot;
            g_cur_opp_slot = g_wrestlers[slot].opponent;
            wrestler_tick();
        }
        slot = (s16)((slot + 1) & 3);
    } while (slot != mem_s8(A_UPDATE_FIRST_SLOT));
    // Face the opponent (flags_lo 0x10000000): turn toward it by 341 a frame.
    for (slot = 0; slot < 4; slot++) {
        if (g_wrestlers[slot].flags_lo & flags_lo::FaceOpponent) {
            Wrestler *w = &g_wrestlers[slot];
            s8 opp_slot = w->opponent;
            // The original does not check the opponent's slot (wrestler_dist_angle reads its record).
            if ((u32)(s32)opp_slot >= 4)
                WT_UNDECOMPILED("opponent slot outside 0-3");
            s32 angle;  // sp+32
            wrestler_dist_angle(w, &g_wrestlers[opp_slot], &angle, nullptr);
            wrestler_turn_toward(&g_wrestlers[slot], angle, 341, 0);
        }
    }
    mem_w8(A_UPDATE_FIRST_SLOT, (u8)((mem_s8(A_UPDATE_FIRST_SLOT) + 1) & 3));
    weapons_tick();
    weapons_update_models();
    // 0x80057668: u8 per slot, 1 while the slot is player-controlled (Revenge's 0x8006A2A0);
    // flags_lo 0x01 is CPU control.
    for (s16 i = 0; i < 4; i++) {
        if (g_wrestlers[i].flags_lo & flags_lo::CpuControlled)
            mem_w8(0x80057668 + i, 0);
        else
            mem_w8(0x80057668 + i, 1);
    }
    wrestlers_animate();
}

// N64 0x800B47D4: one slot's frame (g_cur_slot).
// - A human's pad into g_cur_buttons / g_cur_pressed / g_cur_far (remapped), or the CPU's decision.
// - Then the state frame (again while flags_lo 0x1000000).
// - Then the animation's window flag and the done bit.
// Revenge: wrestler_tick (0x800BBFD8). Differences:
// - The pad is read only when the slot has one (g_slot_pad s32, pad + 1, 0 = none) and the slot is not
//   CPU-controlled (flags_lo 0x01); the stick goes only into g_cur_far (no stick x / y globals), from the
//   raw pad bytes, before the remap; input_remap takes (pad, word) with no carried button.
// - No Z-button switch between player and CPU.
// - The CPU runs ai_update (Revenge ai_update) while flags_lo 0x1000000.
// - No animation-end test (no flags_lo Down, no anim_end_location): only the active window (anim player
//   +0xC .. +0xD) sets flags_hi 0x04, whatever the busy state.
// - Done is flags_lo 0x2000000.
void wrestler_tick() {
    // The original does not check the slot.
    if ((u32)(s32)g_cur_slot >= 4)
        WT_UNDECOMPILED("g_cur_slot outside 0-3");
    if (g_wrestlers[g_cur_slot].roster_id == -1)  // +0x02: empty slot
        return;
    if (mem_s32(A_SLOT_PAD + 4 * (s32)g_cur_slot) != 0) {
        s16 pad = (s16)(mem_s32(A_SLOT_PAD + 4 * (s32)g_cur_slot) - 1);  // sp+28
        if (!(g_wrestlers[g_cur_slot].flags_lo & flags_lo::CpuControlled)) {  // not CPU-controlled
            g_cur_buttons = mem_u16(A_PADS + (u32)(12 * (s32)pad) + 4);  // held
            g_cur_pressed = mem_u16(A_PADS + (u32)(12 * (s32)pad) + 6);  // pressed
            // The stick pushed past 40 on either axis.
            if (abs_i(mem_s8(A_PADS + (u32)(12 * (s32)pad) + 0xA)) < 41 &&
                abs_i(mem_s8(A_PADS + (u32)(12 * (s32)pad) + 0xB)) < 41)
                g_cur_far = 0;
            else
                g_cur_far = 1;
            input_remap(pad, &g_cur_buttons);
            input_remap(pad, &g_cur_pressed);
        }
    }
    // CPU control (flags_lo 0x01): decide, again while the state asks (flags_lo 0x1000000).
    if (g_wrestlers[g_cur_slot].flags_lo & flags_lo::CpuControlled) {
        do {
            ai_update();
        } while (g_wrestlers[g_cur_slot].flags_lo & flags_lo::RunAgain);
        g_cur_buttons = g_ai_blocks[g_cur_slot].held;
        g_cur_pressed = g_ai_blocks[g_cur_slot].pressed;
        g_cur_far = g_ai_blocks[g_cur_slot].stick[0];
    }
    do {
        wrestler_update();
    } while (g_wrestlers[g_cur_slot].flags_lo & flags_lo::RunAgain);
    s16 frame = g_wrestlers[g_cur_slot].anim_frame;  // sp+30
    if (frame == 0)
        frame = 1;
    Wrestler *w = &g_wrestlers[g_cur_slot];
    // Inside the animation's busy window (AnimPlayer +0xC busy_start .. +0xD busy_end): flags_hi 0x04 (busy).
    if (!(frame < w->anim_player[ap::BusyStart]) && !(w->anim_player[ap::BusyEnd] < frame))
        g_wrestlers[g_cur_slot].flags_hi |= flags_hi::Busy;  // (the original also ORs flags_lo with 0)
    g_wrestlers[g_cur_slot].flags_lo |= flags_lo::Updated;  // done this frame
}

// N64 0x800CC14C: the hits-in-a-row timer (the slot's s16 timer at 0x800F1B90).
// - Mode 0: restarts the timer at 60 frames.
// - Mode 1: counts it down and, once it has run out, clears hits_taken.
// - Other modes do nothing.
// Revenge: hits_taken_decay (0x800C49B4). The timer is at 0x800F1B90; no other difference found.
void hits_taken_decay(Wrestler *w, s16 mode) {
    switch (mode) {
    case 0:
        mem_w16(0x800F1B90 + 2 * (s32)w->slot, 60);  // the slot's hit-count timer
        break;
    case 1:
        if (mem_s16(0x800F1B90 + 2 * (s32)w->slot) <= 0) {
            w->hits_taken = 0;
        } else {
            mem_w16(0x800F1B90 + 2 * (s32)w->slot, (u16)(mem_s16(0x800F1B90 + 2 * (s32)w->slot) - 1));
        }
        break;
    }
}

// N64 0x800D7EEC: per frame, for weapon objects 0-3 (32 bytes each at g_weapons): one whose byte +3 is
// nonzero with bit 0 set (falling) drops 10 a frame in +8 (y); once y is below 0 its slot is freed (+0,
// +1, +2 set to -1, +3 to 0).
// Revenge: wrestler_joints_update (0x800D49A0), but this is not that function: Revenge's copies the joint
// positions from the model blocks, which World Tour does in wrestler_joints_update (0x800A1998, called first
// by wrestlers_update_all). This is a weapon-object step (Revenge's objects_update side).
void weapons_tick() {
    for (s16 i = 0; i < 4; i++) {
        u32 weapon = A_OBJECTS + 32 * (s32)i;
        if (mem_u8(weapon + 3) != 0 && (mem_u8(weapon + 3) & object_flags::Falling)) {
            // (f64) 10.0: the asm notes call the 0x4024 upper half "f32 2.5625", but it is the high word
            // of the double 10.0 (low word 0).
            mem_wf32(weapon + 8, (f32)((f64)mem_f32(weapon + 8) - 10.0));
            if ((f64)mem_f32(weapon + 8) < 0.0) {
                mem_w8(weapon + 0, 0xFF);  // type: none
                mem_w8(weapon + 1, 0xFF);
                mem_w8(weapon + 2, 0xFF);  // holder: none
                mem_w8(weapon + 3, 0);
            }
        }
    }
}

// N64 0x800DD6C4: in team matches (g_match_type 0x200) without match rule 0x40, a wrestler with
// flags_lo 0x02 (the legal man) counts his s16 in g_tag_time_in[slot] up by one.
// Revenge: tag_rules_check (0x800D91C0). The counter is g_tag_time_in (s16, Revenge's u16 timer); the
// match type / rules are read as u16 halves at their own addresses; the legal bit is flags_lo 0x02. No
// other difference found.
void tag_rules_check(Wrestler *w) {
    if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag))  // two teams
        return;
    if (mem_u16(A_MATCH_RULES) & match_rules::NoTag)  // rule 0x40 (no tag rules)
        return;
    if (!(w->flags_lo & flags_lo::Legal))             // the legal man (the original also tests flags_hi & 0: never)
        return;
    mem_w16(A_TAG_TIMER + 2 * (s32)w->slot, (u16)(mem_s16(A_TAG_TIMER + 2 * (s32)w->slot) + 1));
}

// N64 0x800A553C: puts the wrestler into a new state (wrestler_set_state) and sets flags_lo 0x1000000 so
// the new state runs again this frame.
// Revenge: wrestler_set_state_now (0x800A6C48). Calls wrestler_set_state instead of inlining it; the rerun
// bit is flags_lo 0x1000000 (Revenge 0x10000000). No other difference found.
void wrestler_set_state_now(Wrestler *w, s16 new_state) {
    wrestler_set_state(w, new_state);  // the original reads the argument's low half (lh): declared s16
    w->flags_lo |= flags_lo::RunAgain;  // rerun the new state now (the original also copies flags_hi unchanged)
}

// N64 0x800A5594: puts the wrestler into a new state (wrestler_set_state) and unlinks it: flags_lo
// 0x4000000 (grapple leader) cleared and pair_slot set to -1.
// Revenge: wrestler_set_state_free (0x800A6CDC). Calls wrestler_set_state instead of inlining it; the
// leader bit is flags_lo 0x4000000; only pair_slot (+0x352) is set to -1, pair_slot2 (+0x353) is left
// alone (Revenge sets both).
void wrestler_set_state_free(Wrestler *w, s16 new_state) {
    wrestler_set_state(w, new_state);
    w->flags_lo &= ~(u32)flags_lo::PairLeader;  // grapple leader off (the original also ANDs flags_hi with -1)
    w->pair_slot = -1;           // +0x352: no wrestler updated after this one
}

// N64 0x800A5600: wrestler_set_state_free, then flags_lo 0x1000000 so the new state runs again this frame.
// Revenge: wrestler_set_state_free_now (0x800A6D80). Calls wrestler_set_state_free instead of inlining it,
// so (as there) only pair_slot is set to -1, not pair_slot2; the rerun bit is flags_lo 0x1000000.
void wrestler_set_state_free_now(Wrestler *w, s16 new_state) {
    wrestler_set_state_free(w, new_state);
    w->flags_lo |= flags_lo::RunAgain;  // rerun the new state now (the original also copies flags_hi unchanged)
}

// N64 0x800A7C80: one wrestler's state frame (slot g_cur_slot, opponent g_cur_opp_slot): sets the handler
// context, clears the per-frame flag bits, stores the distance and angle to the opponent and the ring
// zone, runs the per-frame timers, then the state's handler.
// Revenge: wrestler_update (0x8009D8D0). Differences:
// - No pointer to the tag partner's record: only its flag words are copied into partner_flags.
// - No frame_flags / frame_flags2 / frame bits, no Z-held bit, no match_play_stopped / input clearing
//   and no NextEntrantPending test: instead g_match_flags 0x40 (winner decided) sets flags_hi 0x04.
// - Flag masks: flags_hi &= 0xFFBBF0E3, flags_lo &= 0xEEFCBFFF.
// - The angle goes to 0x800F072C and the distance to 0x800F0724 (A_OPP_DIST).
// - The timers are hits_taken_decay(w, 1), spirit_update(w, 2), out_of_place_timer,
//   tag_rules_check; no hit_flash_tick, run_in_fresh_clear or timed_press_check.
// Steps:
// - The context: self (g_cur_slot), opponent (g_cur_opp_slot), rec_c (+0x341), rec_d (+0x342).
// - partner_flags = the tag partner's (+0x344) flags_hi / flags_lo.
// - flags_hi &= 0xFFBBF0E3, flags_lo &= 0xEEFCBFFF; winner decided: flags_hi |= 0x04.
// - Distance / angle to the opponent, ring zone, the per-frame timers, then g_state_handlers[state].
void wrestler_update() {
    // The original does not check the slot (lb g_cur_index, then * 928).
    if ((u32)(s32)g_cur_slot >= 4)
        WT_UNDECOMPILED("g_cur_slot outside 0-3");
    g_cur_wrestler = &g_wrestlers[0] + g_cur_slot;      // N64 0x800F1680 and 0x800F1670
    g_cur_opponent = &g_wrestlers[0] + g_cur_opp_slot;  // N64 0x800F1684 and 0x800F1674 (not checked)
    g_cur_rec_c = &g_wrestlers[0] + g_cur_wrestler->pair_other;  // N64 0x800F1688 / 0x800F1678 (g_cur_partner)
    g_cur_rec_d = &g_wrestlers[0] + g_cur_wrestler->slot_d;      // N64 0x800F168C / 0x800F167C (g_cur_other)
    // The tag partner's flag words (+0x344, lb): the original does not check the slot (0 in singles).
    s8 partner = g_cur_wrestler->partner;
    if ((u32)(s32)partner >= 4)
        WT_UNDECOMPILED("partner slot outside 0-3");
    u32 partner_lo = g_wrestlers[partner].flags_lo;
    u32 partner_hi = g_wrestlers[partner].flags_hi;
    g_cur_wrestler->partner_flags[1] = partner_lo;
    g_cur_wrestler->partner_flags[0] = partner_hi;
    // Per-frame bits off: flags_hi 0x00440F1C; flags_lo 0x10000000 (face the opponent), 0x1000000 (rerun
    // now), 0x20000, 0x10000, 0x4000.
    g_cur_wrestler->flags_lo &= 0xEEFCBFFFu;
    g_cur_wrestler->flags_hi &= 0xFFBBF0E3u;
    if (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)  // winner decided
        g_cur_wrestler->flags_hi |= flags_hi::Busy;  // (the original also ORs flags_lo with 0)
    // The angle (s32 at 0x800F072C, symbol "b"; Revenge's A_FACING_TO_OPPONENT) and the distance (f32 at
    // A_OPP_DIST) to the opponent, read by the handlers. wrestler_dist_angle reads the opponent's
    // point_120: the original does not check its slot.
    if ((u32)(s32)g_cur_opp_slot >= 4)
        WT_UNDECOMPILED("g_cur_opp_slot outside 0-3");
    s32 angle;      // written by wrestler_dist_angle straight to 0x800F072C in the original
    f32 distance;   // written straight to 0x800F0724 in the original
    wrestler_dist_angle(g_cur_wrestler, g_cur_opponent, &angle, &distance);
    mem_w32(A_FACING_TO_OPPONENT, (u32)angle);
    mem_wf32(A_OPP_DISTANCE, distance);
    g_cur_wrestler->ring_zone = ring_zone_of(&g_cur_wrestler->pos);
    hits_taken_decay(g_cur_wrestler, 1);
    spirit_update(g_cur_wrestler, 2);  // result unused
    out_of_place_timer(g_cur_wrestler);
    tag_rules_check(g_cur_wrestler);
    // g_state_handlers (0x800E723C), indexed by state (lh) without a check.
    state_handler(g_cur_wrestler->state)();
}

// N64 0x800B4C38: applies the pad's button configuration (8 bytes at 0x80061FF8 + 8 * pad, 7 used) to one
// input word.
// - Start, the d-pad and bits 0xC0 are kept.
// - Each of the 7 game actions whose configured button is held is replaced by the action's bits (u16[7] at
//   0x800E7550).
// - All other buttons are dropped.
// Revenge: input_remap (0x800BC69C). Differences:
// - Takes no carried button and returns nothing (the caller passes pad and word only).
// - 8 bytes per pad (Revenge 9) and 7 actions (Revenge 8); the configuration values are 1 A, 2 B, 3 L,
//   4 R, 5 Z, 7 C-up, 8 C-down, 9 C-left, 10 C-right (Revenge 0-8: A, B, L, R, C-up, C-down, C-left,
//   C-right, Z); 6 and anything else keep the previous button.
// - No "unconfigured button pressed" action at the end.
void input_remap(s16 pad, u16 *word) {
    u16 remapped = (u16)(*word & 0x1FC0);  // sp+4: Start, d-pad and bits 0xC0 kept
    u16 button = 0;                        // sp+2 (never read before set here: see the default case)
    bool button_set = false;               // host only: whether sp+2 has been written yet
    for (s16 i = 0; i < 7; i++) {          // sp+6
        // Jump table 0x800E84B8 on (byte - 1), 10 entries.
        switch (mem_u8(0x80061FF8u + (u32)(8 * (s32)pad + i))) {  // the pad's configuration
        case 1: button = btn::A; button_set = true; break;
        case 2: button = btn::B; button_set = true; break;
        case 3: button = btn::L; button_set = true; break;
        case 4: button = btn::R; button_set = true; break;
        case 5: button = btn::Z; button_set = true; break;
        case 7: button = btn::CUp; button_set = true; break;
        case 8: button = btn::CDown; button_set = true; break;
        case 9: button = btn::CLeft; button_set = true; break;
        case 10: button = btn::CRight; button_set = true; break;
        default:
            // ? keeps the previous button; before any is set the original reads the stack slot sp+2,
            // never written in this call (whatever an earlier call left there).
            if (!button_set)
                WT_UNDECOMPILED("configuration byte 0, 6 or above 10 before any button: uninitialised button");
            break;
        }
        if (*word & button) {
            remapped |= mem_u16(0x800E7550u + 2 * (u32)(s32)i);  // the action's bits for configuration i
            *word = (u16)(*word & ~button);
        }
    }
    *word = remapped;
}

// N64 0x800A08D4: the spirit meter's timers, by op `op`, with three s16 per-slot timers: g_spirit_drift_timer
// (the drift toward 50, 120 frames), g_special_timer (flags_lo 0x1000, SPECIAL, 900) and
// g_spirit_empty_timer (flags_lo 0x800, SPIRIT_EMPTY, 300). Returns 0, or for op 4 the SPECIAL timer.
// Revenge: spirit_update (0x800BF700).
// - Three timers here (Revenge has four: its finisher mode has no match here) and no opponent argument.
// - Op 0 sets the timers in another order (drift, special, empty).
// - Op 1 sets SPECIAL at spirit 100 and SPIRIT_EMPTY at spirit 0 (Revenge does neither here), does not reset
//   the other timers and has no "on the floor against a standing opponent" drain.
// - Op 2: a timer running out sets spirit to 50 for both modes, reloads its own timer and the drift timer
//   (Revenge reloads the other timers before counting and sets 70 for its special).
// - Op 3 touches only SPECIAL.
// Ops here:
// - 0: drift 120, special 900, empty 300.
// - 1 (not while flags_lo 0x1800, SPECIAL or SPIRIT_EMPTY): spirit 100 or more sets SPECIAL; spirit 0 or less
//   sets SPIRIT_EMPTY; otherwise every 120 frames the spirit moves toward 50: down 1 from above 50, up 3 below
//   31, up 2 from 31 to 49.
// - 2: SPECIAL counts its timer down; at 0 the bit is cleared, spirit = 50, timers special 900 and drift 120.
//   Then SPIRIT_EMPTY the same way (empty 300, drift 120).
// - 3: a hit while SPECIAL takes 60 off its timer.
// - 4: returns the SPECIAL timer.
s16 spirit_update(Wrestler *w, s16 op) {
    s8 slot = w->slot;  // sp+7
    // Switch on (s16)op, unsigned below 5 (jump table 0x800E7E80).
    switch ((u32)(s32)op) {
    case 0:
        mem_w16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot, 120);
        mem_w16(A_SPECIAL_TIMER + 2 * (s32)slot, 900);
        mem_w16(A_SPIRIT_EMPTY_TIMER + 2 * (s32)slot, 300);
        return 0;
    case 1:
        // flags_hi is tested with mask 0 (the flags are one 64-bit word): only flags_lo counts.
        if (w->flags_lo & flags_lo::SpiritMode)  // SPECIAL | SPIRIT_EMPTY
            return 0;
        if (w->spirit >= 100) {
            w->flags_lo |= flags_lo::Special;  // (flags_hi is rewritten unchanged)
            return 0;
        }
        if (w->spirit <= 0) {
            w->flags_lo |= flags_lo::SpiritEmpty;  // (flags_hi is rewritten unchanged)
            return 0;
        }
        mem_w16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot,
                (u16)(mem_s16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot) - 1));
        if (mem_s16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot) > 0)
            return 0;
        mem_w16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot, 120);
        if (w->spirit >= 51)
            w->spirit = (s16)(w->spirit - 1);
        else if (w->spirit == 50)
            return 0;
        else if (w->spirit < 31)
            w->spirit = (s16)(w->spirit + 3);
        else
            w->spirit = (s16)(w->spirit + 2);  // ? 49 + 2 overshoots 50 (then drifts back down)
        return 0;
    case 2:
        if (w->flags_lo & flags_lo::Special) {
            mem_w16(A_SPECIAL_TIMER + 2 * (s32)slot, (u16)(mem_s16(A_SPECIAL_TIMER + 2 * (s32)slot) - 1));
            if (mem_s16(A_SPECIAL_TIMER + 2 * (s32)slot) <= 0) {
                w->flags_lo &= ~(u32)(flags_lo::Special | flags_lo::SpecialPosed);  // -12289 (flags_hi & -1: unchanged)
                w->spirit = 50;
                mem_w16(A_SPECIAL_TIMER + 2 * (s32)slot, 900);
                mem_w16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot, 120);
            }
        }
        if (w->flags_lo & flags_lo::SpiritEmpty) {
            mem_w16(A_SPIRIT_EMPTY_TIMER + 2 * (s32)slot,
                    (u16)(mem_s16(A_SPIRIT_EMPTY_TIMER + 2 * (s32)slot) - 1));
            if (mem_s16(A_SPIRIT_EMPTY_TIMER + 2 * (s32)slot) <= 0) {
                w->flags_lo &= ~(u32)flags_lo::SpiritEmpty;  // -2049 (flags_hi & -1: unchanged)
                w->spirit = 50;
                mem_w16(A_SPIRIT_EMPTY_TIMER + 2 * (s32)slot, 300);
                mem_w16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot, 120);
            }
        }
        return 0;
    case 3:
        if (w->flags_lo & flags_lo::Special)
            mem_w16(A_SPECIAL_TIMER + 2 * (s32)slot, (u16)(mem_s16(A_SPECIAL_TIMER + 2 * (s32)slot) - 60));
        return 0;
    case 4:
        return mem_s16(A_SPECIAL_TIMER + 2 * (s32)slot);
    default:
        // ? The original returns without setting v0 (whatever the caller left there); the decomp returns 0.
        return 0;
    }
}

// N64 0x800A1998: for each of the four wrestlers, copies joints 1-19 of its model block (A_MODEL_JOINTS, 2852 bytes
// a slot, 124 a joint; two points per joint) into the record. Each point is written x, z, y.
// - The first point (+0x54) goes to +0x4C + 16 * joint (joint 1 lands on point_120, 2-19 on joints[]).
// - The second (+0x6C) goes to +0x1BC + 16 * joint (joints_b[joint - 1]).
// (Revenge's wrestler_joints_update (0x800D49A0), with Revenge's record offsets: a missed pairing.)
void wrestler_joints_update() {
    for (s16 i = 0; i < 4; i++) {
        for (s16 j = 1; j < 20; j++) {
            u32 joint = A_MODEL_JOINTS + (u32)(2852 * (s32)i) + (u32)(124 * (s32)j);
            Wrestler *w = &g_wrestlers[i];
            wf<f32>(w, 0x4C + 16 * j) = mem_f32(joint + 0x54);   // x
            wf<f32>(w, 0x54 + 16 * j) = mem_f32(joint + 0x5C);   // z
            wf<f32>(w, 0x50 + 16 * j) = mem_f32(joint + 0x58);   // y
            wf<f32>(w, 0x1BC + 16 * j) = mem_f32(joint + 0x6C);  // x
            wf<f32>(w, 0x1C4 + 16 * j) = mem_f32(joint + 0x74);  // z
            wf<f32>(w, 0x1C0 + 16 * j) = mem_f32(joint + 0x70);  // y
        }
    }
}

// N64 0x800A5658: the xz distance and angle from a's point_120 to b's point_120; stores the angle in *angle and
// the distance in *distance, each only when its pointer is non-null.
// Revenge: wrestler_dist_angle (0x800A712C). No difference found.
void wrestler_dist_angle(Wrestler *a, Wrestler *b, s32 *angle, f32 *distance) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } offset;  // sp+24: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&a->point_120, &b->point_120, &offset);
    if (angle != nullptr)
        *angle = offset.angle;  // sp+36
    if (distance != nullptr)
        *distance = offset.distance;  // sp+28
}

// N64 0x800C9680: fills g_joint_radii[slot][1..19] for w: half the larger of the joint's x and z extents in
// g_model_joints (the differences of the f32s at +0x30 / +0x3C and +0x38 / +0x44 of its 0x7C-byte record),
// halved in f64, then scaled by the per-joint f32 factor at 0x800E7958.
void joint_radii_init(Wrestler *w) {
    s8 slot = w->slot;  // sp+39
    for (s16 i = 1; i < 20; i++) {
        u32 joint = A_MODEL_JOINTS + (u32)((s32)slot * 2852) + (u32)((s32)i * 124);
        f32 width = absf(mem_f32(joint + 0x30) - mem_f32(joint + 0x3C));  // sp+32
        f32 depth = absf(mem_f32(joint + 0x38) - mem_f32(joint + 0x44));  // sp+28
        u32 radius = A_JOINT_RADIUS + (u32)((s32)slot * 92) + (u32)((s32)i * 4);
        if (depth < width)
            mem_wf32(radius, (f32)((f64)width / 2.0));
        else
            mem_wf32(radius, (f32)((f64)depth / 2.0));
        // f32 per joint at 0x800E7958 (indexed by the joint, 1-19)
        mem_wf32(radius, mem_f32(radius) * mem_f32(0x800E7958u + (u32)((s32)i * 4)));
    }
}

// N64 0x800DD5E8: the time spent out of place: while flags_hi 0x10000 (OutOfPlace, an illegal tag man out
// of his zone; not lying), the slot's counter (0x800F1D40[slot]) goes up and from 211 sets flags_hi 0x20000;
// otherwise flags_hi 0x20000 is cleared and the counter reset.
void out_of_place_timer(Wrestler *w) {
    // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
    if (w->flags_hi & flags_hi::OutOfPlace) {
        // 0x800F1D40: s16 per slot, frames out of place.
        u32 counter_addr = 0x800F1D40u + (u32)((s32)w->slot * 2);
        mem_w16(counter_addr, (u16)(mem_s16(counter_addr) + 1));
        if (mem_s16(0x800F1D40u + (u32)((s32)w->slot * 2)) >= 211)
            w->flags_hi |= flags_hi::OutOfPlaceTooLong;  // the original also ORs 0 into flags_lo
        return;
    }
    w->flags_hi &= ~(u32)flags_hi::OutOfPlaceTooLong;  // flags_lo ANDed with -1 (unchanged)
    mem_w16(0x800F1D40u + (u32)((s32)w->slot * 2), 0);
}
}  // namespace wt
