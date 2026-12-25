// wm_frame.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_frame.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x801226A0: the match's per-frame step, a switch on the phase byte 0x801589D6 (0-4).
// No Mercy: match_tick (0x80114514). The phase is a byte here and the switch has its five cases in
// its own way: phase 0 is a plain set-up (no area change), runs the frame and goes on at once; phase 1
// counts a halfword up to 31 (No Mercy counts a word down from 30) and only then sets match flag 0x01
// and the HUD message 9 (no hiding of absent wrestlers, no bounds flag); in play every end check that
// fires adds one to the phase and the next still runs (No Mercy stops at the first), there is no
// objects_probe_points, and match_end runs for 0x08, 0x40, 0x20, 0x10, 0x100, 0x200 only; in phase 4
// the timer stops at 91 until a button (no 271 limit) and the results copy takes bytes +0x414-0x418.
// - Phase 0: everything cleared, the clocks and count-out reset, match_init_wrestlers, a frame, phase 1.
// - Phase 1: frames until the wait reaches 31; then the bell flag (match flags 0x01), message 9, phase 2.
// - Phase 2: the replay frame (match_frame_extras) under frame bit 0x02; otherwise run-ins, the
//   wrestlers, the referee's count, the clock, the count-out and the end causes, each one that ends
//   play advancing the phase.
// - Phase 3: the event slot, the end timer (150 under match flag 0x10, else 0 and match flag 0x40), a
//   frame, phase 4.
// - Phase 4: the end: the camera request, the frame, the timer; at 90 result_message_build with the health gap;
//   from 91 a button ends it (or asks for the replay); at 30000 match flag 0x80 and the results copy.
void match_tick() {
    switch (mem_s8(A_MATCH_PHASE)) {  // the match phase (No Mercy's g_match_phase)
    case match_phase::Setup:
        wrestlers_update_all(0);
        mem_w16(A_FALL_COUNT, 0);
        mem_w16(0x801589D0, 0);  // the phase wait (No Mercy's A_PHASE_WAIT)
        mem_w16(A_NO_RESULTS, 0);  // ? the no-results halfword (No Mercy's A_NO_RESULTS, a word there)
        mem_w16(A_RUNIN_FLAGS, 0);
        frame_bits_clear();  // clears the frame bits (0x8016EA7C) and 0x80166CC2
        clock_init(A_MATCH_CLOCK, 0, 0);  // the match clock
        clock_init(A_RUN_CLOCK, 0, 0);       // the run clock (No Mercy's g_run_clock)
        countout_restart();  // the count-out reset (No Mercy's countout_tick(0))
        objects_clear_all();
        hud_count_hide();
        match_init_wrestlers();
        wrestlers_update_all(1);
        break;
    case match_phase::OpeningWait: {
        wrestlers_update_all(1);
        s16 wait = (s16)(mem_u16(0x801589D0) + 1);
        mem_w16(0x801589D0, (u16)wait);
        if (wait < 31)
            return;
        mem_w8(A_MATCH_FLAGS, mem_u8(A_MATCH_FLAGS) | match_flags0::BellRung);  // match flags[0] 0x01: the bell (No Mercy's g_match_flags[0])
        hud_caption_show(hud_caption::Start);  // the HUD message 9
        break;
    }
    case match_phase::Play:
        if (mem_u32(A_FRAME_BITS) & frame_bits::Replaying) {  // frame bits (No Mercy's g_frame_bits): the replay
            match_frame_extras();
            return;
        }
        run_in_check();
        wrestlers_update_all(1);
        referee_count_tick();
        // Each check that ends play advances the phase; the ones after it still run.
        if (match_clock_tick())
            mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        if (countout_tick())  // the count-out (No Mercy's countout_tick(2))
            mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        if (match_end(end_flags::Pinned))  // pinned
            mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        if (match_end(end_flags::Tko))
            mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        if (match_end(end_flags::Submitted))
            mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        if (match_end(end_flags::OverTheTop))
            mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        if (match_end(end_flags::CageEscaped))
            mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        if (!match_end(end_flags::LastStanding))
            return;
        break;
    case match_phase::Events: {
        mem_w8(0x801589D4, (u8)match_events());  // the event slot (No Mercy's A_EVENT_SLOT)
        u8 flags1 = mem_u8((A_MATCH_FLAGS + 0x1));           // match flags[1]
        if (flags1 & match_flags1::TimeUp) {
            mem_w16(0x801589D2, 150);  // the phase timer (No Mercy's g_phase_timer)
        } else {
            mem_w8((A_MATCH_FLAGS + 0x1), flags1 | match_flags1::MatchOver);
            mem_w16(0x801589D2, 0);
        }
        wrestlers_update_all(1);
        break;
    }
    case match_phase::End: {
        u8 flags1 = mem_u8((A_MATCH_FLAGS + 0x1));
        if (flags1 & match_flags1::TimeUp) {
            wrestlers_update_all(1);
        } else {
            if (flags1 & match_flags1::PostMatchPose)  // the post-match camera for the event slot
                mem_w16(A_CAM_REQUEST, (u16)(mem_u16(A_CAM_REQUEST_SLOT_HI + 2 * (s32)mem_s8(0x801589D4)) | 0x20));
            if (mem_u32(A_FRAME_BITS) & frame_bits::Replaying)
                match_frame_extras();
            else
                wrestlers_update_all(1);
        }
        s16 timer = (s16)(mem_u16(0x801589D2) + 1);
        mem_w16(0x801589D2, (u16)timer);
        if (timer == 90)
            result_message_build(mem_s16(A_HEALTH_GAP));  // the health gap match_record_fall left
        timer = mem_s16(0x801589D2);
        if (timer >= 91) {
            if (g_match_type & match_type::Demo) {
                if (timer >= 181)
                    mem_w16(0x801589D2, 30000);
            } else {
                mem_w16(0x801589D2, 91);  // waits here for a button
                for (s16 k = 0; k < 4; k++) {
                    if (!(mem_u16(A_PADS_PRESSED + 12 * (s32)k) & (btn::A | btn::B | btn::Start)))  // pad k's buttons
                        continue;
                    u32 bits = mem_u32(A_FRAME_BITS);
                    if (!(bits & frame_bits::Replaying) && (bits & frame_bits::EndReplay)) {
                        // The replay: frame bit 0x01 asks for it, match flag 0x20 (the camera) goes.
                        mem_w32(A_FRAME_BITS, bits | frame_bits::ReplayRequest);
                        mem_w8((A_MATCH_FLAGS + 0x1), mem_u8((A_MATCH_FLAGS + 0x1)) & (u8)~match_flags1::PostMatchPose);
                    } else {
                        mem_w16(0x801589D2, 30000);
                    }
                }
            }
        }
        if (mem_s16(0x801589D2) < 30000)
            return;
        mem_w8((A_MATCH_FLAGS + 0x1), mem_u8((A_MATCH_FLAGS + 0x1)) | match_flags1::Ended);  // the match has ended
        if (mem_s16(A_NO_RESULTS) != 0)
            return;
        // Each slot's condition into the results (8 bytes a slot at 0x8008DC08).
        for (s16 k = 0; k < 4; k++) {
            Wrestler *w = &g_wrestlers[k];
            u32 cond = A_SLOT_CONDITION + 8 * (u32)k;
            mem_w8(cond + 0, (u8)w->health);
            mem_w8(cond + 1, (u8)w->region[0]);
            mem_w8(cond + 4, (u8)w->region[1]);
            mem_w8(cond + 2, (u8)w->region[2]);
            mem_w8(cond + 3, (u8)w->region[3]);
            mem_w8(cond + 5, (u8)w->region[4]);
            u8 weakest = w->weakest_region;  // No Mercy's weakest_region (+0xE7 there)
            mem_w8(cond + 6, 0);
            mem_w8(cond + 7, weakest);
            if (w->bonus_flags & bonus_flags::MaskTorn)  // No Mercy's bonus_flags (+0xF3 there)
                mem_w8(cond + 6, slot_condition_flags::MaskTorn);
            if (w->bonus_flags & bonus_flags::Bled)
                mem_w8(cond + 6, mem_u8(cond + 6) | slot_condition_flags::Bled);
        }
        return;
    }
    default:
        return;
    }
    mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
}

// N64 0x801237C8: the referee's pin count each frame.
// No Mercy: referee_count_tick (0x801163C4). What differs:
// - The pin slot and the count shown are bytes and the clocks halfwords; there is no guest-referee path.
// - The near fall plays sound -1 twice (No Mercy's 73, then -1).
// - The count-out test compares 0x8016ECC0 with the option's start value (No Mercy's counting bit) and
//   the search also needs the +0x02 halfword not -1.
// What it does:
// - With no counted slot: the first wrestler with a roster entry and pose_flags 0x400 (PinCount) is taken,
//   only while the count-out (0x8016ECC0) stands at its start value.
// - While the counted slot has pose_flags 0x400: its pin clock (0x8016F090, three halfwords a slot) ticks
//   at 30 frames a count; each new count goes to the HUD (with a sound under 50 health), and the third
//   sets end_flags 0x08 (Pinned) and resets the count.
// - When the cover breaks: the count is hidden and reset (after a two-count of 20+ frames, the
//   near-fall message).
void referee_count_tick() {
    s32 slot = mem_s8(A_PIN_SLOT);
    if (slot == -1) {
        if (mem_s8(A_COUNTOUT_LEFT) != mem_s8(A_COUNTOUT_COUNTS + (s32)mem_s8(A_COUNTOUT_OPTION)))
            return;  // the count-out is running
        for (s16 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->roster_id == -1)  // ? no roster entry
                continue;
            if (w->pose_flags & pose_flags::PinCount) {  // pin count
                mem_w8(A_PIN_SLOT, (u8)i);
                return;
            }
        }
        return;
    }
    if ((u32)slot >= 4) WM_UNDECOMPILED("referee_count_tick: pin slot out of range");  // the original does not check
    if (g_wrestlers[slot].pose_flags & pose_flags::PinCount) {
        clock_tick(A_PIN_COUNTS + 6 * (u32)slot, 30);
        slot = mem_s8(A_PIN_SLOT);
        s16 count = mem_s16((A_PIN_COUNTS + 0x2) + 6 * slot);
        if (mem_s8(A_PIN_SHOWN) == count)  // the count shown
            return;
        mem_w8(A_PIN_SHOWN, (u8)count);
        hud_count_show((s8)count);
        slot = mem_s8(A_PIN_SLOT);
        if (g_wrestlers[slot].health < 50)
            host_sfx_slot(slot, mem_s16(0x8014E1BA + 2 * (s32)mem_s8(A_PIN_SHOWN)));
        if (mem_s8(A_PIN_SHOWN) != 3)
            return;
        slot = mem_s8(A_PIN_SLOT);
        mem_w8(A_PIN_SHOWN, 0);
        mem_w8(A_PIN_SLOT, 0xFF);
        g_wrestlers[slot].end_flags |= end_flags::Pinned;  // pinned
        clock_init(A_PIN_COUNTS + 6 * (u32)slot, 0, 0);
        return;
    }
    hud_count_hide();
    slot = mem_s8(A_PIN_SLOT);
    if (mem_s16((A_PIN_COUNTS + 0x2) + 6 * slot) == 2 && mem_s16((A_PIN_COUNTS + 0x4) + 6 * slot) >= 20) {
        hud_near_fall_message();  // the near-fall message
        slot = mem_s8(A_PIN_SLOT);
        if (g_wrestlers[slot].health < 50) {
            host_sfx_slot(slot, -1);
            host_sfx_slot(mem_s8(A_PIN_SLOT), -1);
        }
    }
    slot = (s8)mem_u8(A_PIN_SLOT);
    mem_w8(A_PIN_SLOT, 0xFF);
    mem_w8(A_PIN_SHOWN, 0);
    clock_init(A_PIN_COUNTS + 6 * (u32)slot, 0, 0);
}

// N64 0x80123D64: the clocks each frame (the run clock 0x80166F88 and the match clock, halfwords, 30
// frames a second); non-zero ends play.
// No Mercy: match_clock_tick (0x80116AC4). What differs:
// - The clocks are halfwords; the roll needs no rule bit; the match clock is held at 1000 (No Mercy's
//   10000).
// - The limit table holds halfwords; the time-limit clock never counts down; no bell at the limit.
// What it does:
// - Each second (clock_tick returns 1 on every seconds rollover) from minute 10, a run-in roll arms
//   both sides (A_RUNIN_FLAGS 0x30): 500 per mille, or under match type 0x1000 one roll of 250
//   (flag 0x100).
// - Without a time limit: the HUD shows the run clock (the match clock held at 1000 minutes, the run
//   clock wrapping at 60).
// - With one: the HUD shows the match clock; at the limit (table 0x8014E1C4) match type 0x8000 sets
//   match flag 0x10 and returns 1, any other match returns match_result(0x4000).
s32 match_clock_tick() {
    clock_tick(A_RUN_CLOCK, 30);
    if (clock_tick(A_MATCH_CLOCK, 30)) {
        damage_history_tick();  // No Mercy's damage_history_tick
        if (mem_s16(A_MATCH_CLOCK) >= 10) {
            if (g_match_type & match_type::Championship) {
                if (!(mem_u16(A_RUNIN_FLAGS) & runin_flags::ClockRolled)) {
                    if (chance_check(250))
                        mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | (runin_flags::Side0Armed | runin_flags::Side1Armed));
                    mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | runin_flags::ClockRolled);
                }
            } else if (chance_check(500)) {
                mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | (runin_flags::Side0Armed | runin_flags::Side1Armed));
            }
        }
    }
    if (mem_s8(A_TIME_LIMIT) == time_limit::None) {
        if (mem_s16(A_MATCH_CLOCK) == 1000)
            clock_init(A_MATCH_CLOCK, 1000, 0);
        if (mem_s16(A_RUN_CLOCK) == 60)
            clock_init(A_RUN_CLOCK, 0, 0);
        hud_clock_draw(mem_s16(0x80166F8A), mem_s16(A_RUN_CLOCK));
        return 0;
    }
    hud_clock_draw(mem_s16(A_MATCH_CLOCK + 2), mem_s16(A_MATCH_CLOCK));
    if (mem_s16(A_MATCH_CLOCK) != mem_s16(0x8014E1C4 + 2 * (s32)mem_s8(A_TIME_LIMIT)))
        return 0;
    if (g_match_type & match_type::Demo) {
        mem_w8((A_MATCH_FLAGS + 0x1), mem_u8((A_MATCH_FLAGS + 0x1)) | match_flags1::TimeUp);  // match flags[1] 0x10: time up
        return 1;
    }
    return (s8)match_result(result_cause::TimeUp);  // No Mercy's match_result: the time limit
}

// N64 0x80123F34: acts on fall cause `cause` (an end_flags bit) when some wrestler has it; returns 1
// when that decides the match, 0 when play goes on.
// No Mercy: match_end (0x80116CDC). What differs:
// - The codes are this game's; there is no guest-referee path, no rule-0x80000 fall counting, no
//   saved_end_flags, no DQ victim and no slot-0 elimination rule.
// - The over-the-top wait tests outside / inside by place_action_flags 0x20 and plays sound 2 before deciding.
// - The winner-alone cause is 0x200.
// What it does:
// - Cause to result code: 0x08 -> 0x2000, 0x40 -> 0x8000, 0x20 -> 0x1000, 0x100 -> 0x200000,
//   0x10 -> 0x10000, 0x200 -> 0x400.
// - 0x400 (cause 0x200): the first slot with the flag clears it and is recorded as the winner alone
//   (match_record_fall with 0x400 | 0x100000).
// - 0x10000 (cause 0x10): waits until every legal man (role_flags 0x08) still in is settled: one outside
//   (place_action_flags 0x20) must have entrant_flags 0x01, state 169 or end_flags 0x10 itself; one inside must not
//   have anim byte +0x42E 2. Then each flagged wrestler's fall is tallied and recorded against its
//   pair_other, sound 2, and wrestler_out_ends_match for the last decides whether match_result runs.
// - The rest: each flagged loser loses the bit; wrestler_out_ends_match decides: the fall is recorded
//   with 0x100000 and match_end_start runs (not for 0x200000), 1; or the fall is recorded and the
//   search goes on.
s32 match_end(u32 cause) {
    u32 code = 0;  // ? the original leaves the caller's s1 when cause matches none of the six
    switch (cause & 0xFFFF) {
    case end_flags::Pinned: code = result_cause::Pinfall; break;
    case end_flags::Tko: code = result_cause::Tko; break;
    case end_flags::Submitted: code = result_cause::Submission; break;
    case end_flags::CageEscaped: code = result_cause::CageEscape; break;
    case end_flags::OverTheTop: code = result_cause::CountOut; break;
    case end_flags::LastStanding: code = result_cause::LastStanding; break;
    default: break;
    }
    s8 winners[2];  // the original's stack bytes: two winners, three losers
    s8 losers[3];
    if (code == result_cause::LastStanding) {
        for (s16 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            u16 flags = w->end_flags;
            if (!(flags & cause))
                continue;
            w->end_flags = flags & (u16)~cause;
            winners[0] = (s8)i;
            winners[1] = -1;
            losers[0] = -1;
            losers[1] = -1;
            losers[2] = -1;
            match_record_fall(winners, losers, code | result_cause::MatchOver, 0);
            return 1;
        }
        return 0;
    }
    if (code == result_cause::CountOut) {
        s16 i;
        for (i = 0; i < 4; i++) {
            if (g_wrestlers[i].end_flags & cause)
                break;
        }
        if (i >= 4)
            return 0;
        for (i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (!(w->role_flags & role_flags::Legal))  // legal
                continue;
            u16 flags = w->end_flags;
            if (flags & end_flags::Out)  // out
                continue;
            if (w->place_action_flags & place_action_flags::OnFloor) {
                if (w->entrant_flags & entrant_flags::NextEntrantPending)
                    continue;
                if (w->state == state::RunIn)
                    continue;
                if (flags & end_flags::OverTheTop)
                    continue;
                return 0;
            }
            if (w->anim_player[6] == 2)  // the anim player's byte +6 (No Mercy's anim_player[AP_END_PLACE])
                return 0;
        }
        for (i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (!(w->end_flags & cause))
                continue;
            winners[0] = (s8)(u8)w->pair_other;
            winners[1] = -1;
            losers[0] = (s8)i;
            losers[1] = -1;
            losers[2] = -1;
            result_stats_record(winners, losers, code);
        }
        s16 last = -1;
        for (i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            u16 flags = w->end_flags;
            if (!(cause & flags))
                continue;
            last = i;
            w->end_flags = flags & (u16)~cause;
            winners[0] = (s8)(u8)w->pair_other;
            winners[1] = -1;
            losers[0] = (s8)i;
            losers[1] = -1;
            losers[2] = -1;
            match_record_fall(winners, losers, code, 0);
        }
        if (last == -1)
            return 0;
        host_sfx_slot(0, 2);
        if (!wrestler_out_ends_match((s8)last))
            return 0;
        return (s8)match_result(result_cause::CountOut);  // No Mercy's match_result
    }
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        u16 flags = w->end_flags;
        if (!(cause & flags))
            continue;
        w->end_flags = flags & (u16)~cause;
        winners[0] = (s8)(u8)w->pair_other;
        winners[1] = -1;
        losers[0] = (s8)i;
        losers[1] = -1;
        losers[2] = -1;
        if (wrestler_out_ends_match((s8)i)) {
            match_record_fall(winners, losers, code | result_cause::MatchOver, 1);
            if (code == result_cause::CageEscape)
                return 1;
            match_end_start(winners[0], losers[0], code);
            return 1;
        }
        match_record_fall(winners, losers, code, 1);
    }
    return 0;
}

// N64 0x8012444C: marks `slot` out (end_flags 0x01) and says whether its fall ends the match.
// No Mercy: wrestler_out_ends_match (0x8011723C). What differs:
// - The type masks are this game's (0x30300, 0x400, 0x40000); there is no slot-0 rule.
// - The line-up branch does not ask whether this slot has entrant_flags 0x04 itself.
// - The entrant counters are halfwords.
// What it does:
// - 1 in the 0x30300 match types; 0 outside match type 0x400.
// - Under match type 0x40000: 0 while fewer than three slots have entrant_flags 0x04; else 1 when fewer
//   than two are still in (out but with entrant_flags 0x01, or in state 169, count as in).
// - Otherwise 0 while entrants are left (0x801589E6 < 0x801589E4), else 1 when fewer than two are in.
s32 wrestler_out_ends_match(s8 slot) {
    if ((u32)slot >= 4) WM_UNDECOMPILED("wrestler_out_ends_match: slot out of range");  // the original does not check
    g_wrestlers[slot].end_flags |= end_flags::Out;  // out
    if (g_match_type & (match_type::Singles | match_type::Tag | match_type::TripleThreat | match_type::Cage))
        return 1;
    if (!(g_match_type & match_type::Elimination))
        return 0;
    s16 n = 0;
    if (g_match_type & match_type::LineUps) {
        for (s16 i = 0; i < 4; i++) {
            if (g_wrestlers[i].entrant_flags & entrant_flags::LastEntrant)
                n++;
        }
        if (n < 3)
            return 0;
        n = 0;
        for (s16 i = 0; i < 4; i++) {
            const Wrestler *w = &g_wrestlers[i];
            if (!(w->end_flags & end_flags::Out))
                n++;
            else if (w->entrant_flags & entrant_flags::NextEntrantPending)
                n++;
            else if (w->state == state::RunIn)
                n++;
        }
        return n < 2 ? 1 : 0;
    }
    if (mem_s16(A_ENTRANT_NEXT) < mem_s16(A_ENTRANT_COUNT))  // entrants left (No Mercy's A_ENTRANT_NEXT < A_ENTRANT_COUNT)
        return 0;
    for (s16 i = 0; i < 4; i++) {
        if (!(g_wrestlers[i].end_flags & end_flags::Out))
            n++;
    }
    return n < 2 ? 1 : 0;
}

// N64 0x80124B60: records a fall.
// No Mercy: match_record_fall (0x80118A20). What differs:
// - No per-slot fall times; the move is read for any code.
// - Two winners (No Mercy's three); the team, elimination and run-in bits are under this game's masks.
// - No entrant masks and no DQ / clock / health result copy, only the byte at 0x800961CC.
// - The health gap is a halfword.
// What it does, in order:
// - the tallies (result_stats_record) when asked; the fall count back to 0; the fall's clock
//   (0x8009D998) and its move, the first loser's fall_move; -1 without a loser or under code 0x200000;
// - the cause word (A_RESULT_CAUSE: code, + 0x100 / 0x200 by the first winner's role_flags 0x10 under
//   match type 0x200), the fall winner;
// - end_flags 0x04 off everyone, then on the (up to two) winners with their bits from 0x8014E1AC;
//   end_flags 0x01 on the (up to three) losers with their bits from 0x8014E1B4, role_flags 0x04 under
//   match type 0xC00, and entrant_flags 0x01 or role_flags 0x08 off by elimination_record;
// - under match type 0x100 the cause bits 0x800000 / 0x400000 for slot 0 / 1 with entrant_flags 0x08;
// - the cause per fall (0x8009D9A0 + 12 x the count), the health gap (average winner minus average
//   loser, floored at 0, x 100 / 255) at 0x801589E0;
// - for a deciding fall (0x100000), 0x800961CC: 0, or for a 0xB000 code and a winner with misc_flags 0x01
//   the winner's byte from 0x8014E1E4;
// - the fall count and the HUD message.
void match_record_fall(const s8 *winners, const s8 *losers, u32 code, s32 record_stats) {
    if ((s8)record_stats)
        result_stats_record(winners, losers, code);
    mem_w16(A_FALL_COUNT, 0);
    mem_w16(0x8009D998, mem_u16(A_MATCH_CLOCK));      // the fall's minutes
    mem_w16(0x8009D99A, mem_u16(A_MATCH_CLOCK + 2));  // and seconds
    u16 fall_move = 0xFFFF;
    if (losers[0] != -1) {
        if ((u32)losers[0] >= 4) WM_UNDECOMPILED("match_record_fall: loser slot out of range");  // the original does not check
        fall_move = (u16)g_wrestlers[losers[0]].fall_move;
    }
    mem_w16(0x8009D99C, fall_move);  // the fall's move
    if (code & result_cause::CageEscape)
        mem_w16(0x8009D99C + 12 * (s32)mem_s16(A_FALL_COUNT), 0xFFFF);
    mem_w32(A_RESULT_CAUSE, code);
    mem_w8(A_FALL_WINNER, (u8)winners[0]);
    if ((g_match_type & match_type::Tag) && winners[0] != -1 && losers[0] != -1) {
        if ((u32)winners[0] >= 4) WM_UNDECOMPILED("match_record_fall: winner slot out of range");  // the original does not check
        mem_w32(A_RESULT_CAUSE, (g_wrestlers[winners[0]].role_flags & role_flags::TeamA) ? (code | result_cause::TeamAWon) : (code | result_cause::TeamBWon));
    }
    for (s32 i = 0; i < 4; i++)
        g_wrestlers[i].end_flags &= (u16)~end_flags::WonFall;
    s32 n_win = 0, sum_win = 0;
    const s8 *entry = winners;
    for (s16 k = 0; k < 2; k++) {
        if (*entry == -1)
            continue;
        if ((u32)*entry >= 4) WM_UNDECOMPILED("match_record_fall: winner slot out of range");  // the original does not check
        mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | mem_u16(A_WIN_BITS + 2 * (s32)*entry));
        g_wrestlers[*entry].end_flags |= end_flags::WonFall;  // won the fall
        sum_win += (u16)g_wrestlers[*entry].health;
        n_win++;
        entry++;
    }
    if ((s16)n_win != 0)
        sum_win = WM_DIV((s16)sum_win, (s16)n_win);
    s32 n_lose = 0, sum_lose = 0;
    entry = losers;
    for (s16 k = 0; k < 3; k++) {
        if (*entry == -1)
            continue;
        if ((u32)*entry >= 4) WM_UNDECOMPILED("match_record_fall: loser slot out of range");  // the original does not check
        Wrestler *w = &g_wrestlers[*entry];
        mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | mem_u16(A_LOSE_BITS + 2 * (s32)*entry));
        w->end_flags |= end_flags::Out;  // out
        if ((g_match_type & (match_type::Elimination | match_type::TimeLimitDecision)) == (match_type::Elimination | match_type::TimeLimitDecision))
            w->role_flags |= role_flags::CpuControlled;
        if (elimination_record(*entry))
            w->entrant_flags |= entrant_flags::NextEntrantPending;
        else
            w->role_flags &= (u8)~role_flags::Legal;  // no longer legal
        sum_lose += (u16)w->health;
        n_lose++;
        entry++;
    }
    if ((s16)n_lose != 0)
        sum_lose = WM_DIV((s16)sum_lose, (s16)n_lose);
    if (g_match_type & match_type::Singles) {
        if (g_wrestlers[0].entrant_flags & entrant_flags::AllyRanIn)
            mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | result_cause::Slot0AllyRanIn);
        if (g_wrestlers[1].entrant_flags & entrant_flags::AllyRanIn)
            mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | result_cause::Slot1AllyRanIn);
    }
    u32 result = mem_u32(A_RESULT_CAUSE);
    mem_w32(0x8009D9A0 + 12 * (s32)mem_s16(A_FALL_COUNT), result);  // the cause per fall
    nullsub_5(result);
    // The health gap (0x801589E0, a halfword): floored at 0, then x 100 / 255 in f64, truncated.
    mem_w16(A_HEALTH_GAP, (u16)(sum_win - sum_lose));
    if (mem_s16(A_HEALTH_GAP) < 0)
        mem_w16(A_HEALTH_GAP, 0);
    mem_w16(A_HEALTH_GAP, (u16)(s32)((f64)mem_s16(A_HEALTH_GAP) * 0.39215686274509803));
    if (code & result_cause::MatchOver) {
        mem_w8(0x800961CC, 0);
        if (code & (result_cause::Submission | result_cause::Pinfall | result_cause::Tko)) {
            s32 winner = mem_s8(A_FALL_WINNER);
            if ((u32)winner >= 4) WM_UNDECOMPILED("match_record_fall: fall winner out of range");  // the original does not check
            if (g_wrestlers[winner].misc_flags & misc_flags::FavouriteMove)
                mem_w8(0x800961CC, mem_u8(0x8014E1E4 + winner));
        }
    }
    mem_w16(A_FALL_COUNT, (u16)(mem_u16(A_FALL_COUNT) + 1));
    hud_result_message(mem_u32(A_RESULT_CAUSE));
}

// N64 0x801251AC: the per-wrestler tallies of a fall (0x80099BB0, 28 bytes a slot, for the results
// screen) in elimination matches (match type 0x400); nothing otherwise. Returns -1 on every path.
// No Mercy: result_stats_record (0x80119328). The lists are bytes (s8, -1 ends them), not s32; the
// losers are counted before the match type is tested; the column bit is role_flags 0x04 (No Mercy 0x08)
// and the winner's "out" bit end_flags 0x01; the type bit is 0x400; the tallies sit at 0x80099BB0.
// - Each tally has two columns, by role_flags 0x04 (A) or not (B).
// - A winner not out (end_flags 0x01 clear) gets a win (+0x02 / +0x16).
// - Then, by the result, the number of losers is added to its pins (0x2000: +0x10 / +0x0C),
//   submissions (0x1000: +0x11 / +0x0D), TKOs (0x8000: +0x12 / +0x0E) or over the top (0x10000: +0x13 / +0x0F;
//   and when the winner is out too, +0x15 / +0x14).
// - A winner not out also counts each loser by slot (+0x08.. / +0x04.. + slot, slots 0-3 only).
// - Each loser gets a loss (+0x03 / +0x17).
s32 result_stats_record(const s8 *winners, const s8 *losers, u32 code) {
    s32 n_losers = 0;
    if (losers[0] != -1) {
        do {
            n_losers++;
        } while (losers[(s8)n_losers] != -1);
    }
    if (!(g_match_type & match_type::Elimination))  // not an elimination match
        return -1;
    auto bump = [](u32 addr, s32 n) { mem_w8(addr, (u8)(mem_u8(addr) + n)); };
    for (const s8 *winner = winners; *winner != -1; winner++) {
        s8 slot = *winner;
        if ((u32)slot >= 4)
            WM_UNDECOMPILED("winner slot out of range");  // the original does not check
        Wrestler *w = &g_wrestlers[slot];
        u32 tally = A_FALL_TALLIES + 28u * (u32)(s32)slot;
        if (!(w->end_flags & end_flags::Out))  // not out of the fall
            bump(tally + ((w->role_flags & role_flags::CpuControlled) ? 0x02u : 0x16u), 1);
        if (code & result_cause::Pinfall) {  // pin
            bump(tally + ((w->role_flags & role_flags::CpuControlled) ? 0x10u : 0x0Cu), n_losers);
        } else if (code & result_cause::Submission) {  // submission
            bump(tally + ((w->role_flags & role_flags::CpuControlled) ? 0x11u : 0x0Du), n_losers);
        } else if (code & result_cause::Tko) {  // TKO
            bump(tally + ((w->role_flags & role_flags::CpuControlled) ? 0x12u : 0x0Eu), n_losers);
        } else if (code & result_cause::CountOut) {  // over the top
            if (w->role_flags & role_flags::CpuControlled) {
                bump(tally + 0x13, n_losers);
                if (w->end_flags & end_flags::Out)
                    bump(tally + 0x15, n_losers);
            } else {
                bump(tally + 0x0F, n_losers);
                if (w->end_flags & end_flags::Out)
                    bump(tally + 0x14, n_losers);
            }
        }
        if (w->end_flags & end_flags::Out)
            continue;
        u32 by_slot = tally + ((w->role_flags & role_flags::CpuControlled) ? 0x08u : 0x04u);
        if (losers[0] == -1)
            continue;
        s32 k = 0;
        do {
            switch (losers[(s8)k]) {
            case 0: bump(by_slot + 0, 1); break;
            case 1: bump(by_slot + 1, 1); break;
            case 2: bump(by_slot + 2, 1); break;
            case 3: bump(by_slot + 3, 1); break;
            default: break;
            }
            k++;
        } while (losers[(s8)k] != -1);
    }
    for (const s8 *loser = losers; *loser != -1; loser++) {
        s8 slot = *loser;
        if ((u32)slot >= 4)
            WM_UNDECOMPILED("loser slot out of range");  // the original does not check
        const Wrestler *loser_wrestler = &g_wrestlers[slot];
        bump(A_FALL_TALLIES + 28u * (u32)(s32)slot + ((loser_wrestler->role_flags & role_flags::CpuControlled) ? 0x03u : 0x17u), 1);
    }
    return -1;
}

// N64 0x80125900: after a fall, brings the next wrestler into a slot of an elimination match; 1 when
// one comes in, else the slot's team member (+0x63) and ally id (+0x76) are cleared and 0.
// No Mercy: elimination_record (0x801199F0). The elimination type bit is 0x400 (No Mercy 0x4000);
// no rule 0x100000 / type 0x400000 test on slot 0; the team branch is taken on type 0x40000 (No Mercy:
// the entrant list unless 0x4000000); no ally_attire copy; both branches set entrant_flags 0x01 (the next
// entrant pending, which run_in_check reads); the entrant branch's per-slot word goes to
// 0x80090290 + 2 x slot from the byte table 0x8009EDE8.
// - Team (type 0x40000): the next member (+0x63 + 1) while below the line-up's end (+0x64); entrant_flags 0x04
//   on the last; ally id from the u16 table 0x800B0FC0; the tally record's word +0x18 = the member.
// - Entrant list: the next entrant (0x801589E6) while below the count (0x801589E4); the same without
//   entrant_flags 0x04, plus the byte 0x8009EDE8[entrant] into 0x80090290 + 2 x slot, and the counter stepped.
s32 elimination_record(s8 slot) {
    if ((u32)slot >= 4)
        WM_UNDECOMPILED("slot out of range");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    u32 type = g_match_type;
    if (type & match_type::Elimination) {  // elimination
        if (type & match_type::LineUps) {  // teams: the next member
            s32 next = w->team_member + 1;  // team member (No Mercy's team_member)
            s32 size = w->team_end;       // one past the last member (No Mercy's team_end)
            if (next < size) {
                if (next == size - 1)
                    w->entrant_flags |= entrant_flags::LastEntrant;  // the last member
                w->team_member = (u8)next;
                w->ally_id = (s16)(mem_u16(A_ENTRANT_ALLY_IDS + 2u * (u32)next));  // ally id (No Mercy's 0x800BD4D0)
                mem_w32(A_FALL_TALLY_ENTRANT + 28u * (u32)(s32)slot, (u32)next);   // the tally record's +0x18 word
                w->entrant_flags |= entrant_flags::NextEntrantPending;  // the next entrant pending
                return 1;
            }
        } else {  // the entrant list
            s16 next = mem_s16(A_ENTRANT_NEXT);  // next entrant (No Mercy's A_ENTRANT_NEXT)
            if (next < mem_s16(A_ENTRANT_COUNT)) {  // entrant count (No Mercy's A_ENTRANT_COUNT)
                w->team_member = (u8)next;
                next = mem_s16(A_ENTRANT_NEXT);
                w->ally_id = (s16)(mem_u16(A_ENTRANT_ALLY_IDS + 2u * (u32)(s32)next));
                u8 level = mem_u8(A_ENTRANT_CPU_LEVEL + (u32)(s32)next);  // ? per-entrant byte (No Mercy's 0x800A98E0)
                mem_w16(A_ENTRANT_NEXT, (u16)(next + 1));
                mem_w16(A_CPU_LEVEL + 2u * (u32)(s32)slot, level);  // ? per-slot u16 (No Mercy's A_CPU_LEVEL)
                mem_w32(A_FALL_TALLY_ENTRANT + 28u * (u32)(s32)slot, (u32)(s32)next);
                w->entrant_flags |= entrant_flags::NextEntrantPending;  // the next entrant pending
                return 1;
            }
        }
    }
    w->team_member = 0;
    w->ally_id = 0;
    return 0;
}

// N64 0x80125B14: resets a wrestler for a match or a run-in: spirit 50, slot, roster word, counters,
// links and flags cleared, pos.y 90; health and the five body-part bytes from the slot's condition record
// (0x8008DC08, 8 bytes a slot) or, for a run-in, 255 / 50; the attribute block; then the damage
// history, regeneration, spirit, AI, the hit-flash timer and the stats.
// No Mercy: wrestler_reset (0x80114DBC). What differs:
// - The body parts are five bytes (+0x414..+0x418; No Mercy f32 regions), the weakest part byte
//   (+0x62) is copied unclamped (No Mercy: 0 unless below 4), the run-in clears it.
// - The run-in keeps role_flags 0x1C (No Mercy 0x38).
// - No dq_victim or fall_move (0xFFFF) writes; cage_flags (+0x4C) is cleared where No Mercy clears
//   contact_flags.
// - attrs = A_ATTRS + 60 x slot (set here; No Mercy does not set it in this function).
// - The callees: damage history (0x8011FF90), health_regen, 0x8012AA8C (w, 0, 0), ai_state_init,
//   0x8012A6A4 (slot), 0x800F676C (slot) (No Mercy: ai_state_init, stats_clear,
//   damage_history_init, health_regen, spirit_update, hit_flash).
void wrestler_reset(s8 slot, s16 roster, s16 run_in) {
    if ((u32)slot >= 4)
        WM_UNDECOMPILED("slot out of range");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    w->spirit = 50;
    w->rebounds_left = -1;
    w->slot = slot;
    w->roster_id = roster;  // the roster word (No Mercy's roster_id)
    w->hits_taken = 0;
    w->fall_chance = 0;
    w->down_hits = 0;
    w->down_damage = 0;  // ? No Mercy's down_damage
    w->escape = 0;
    w->rebound_count = 0;  // ? No Mercy's rebound_count
    w->pair_other = 0;
    w->third_slot = 0;
    w->pair_slot = -1;
    w->pair_slot2 = -1;
    w->runner_slot = -1;  // ? No Mercy's leap_over_slot
    w->tag_state = 0;
    w->pin_count = 0;  // ? No Mercy's pin_count
    w->kickout_count = 0;
    w->tko_count = 0;
    w->frame_flags = 0;
    w->meter_flags = 0;
    w->weapon_flags = 0;
    w->reversal_flags = 0;
    w->end_flags = 0;
    w->hold_flags = 0;  // hold / carry bits
    w->place_action_flags = 0;
    w->update_flags = 0;
    w->tag_place_flags = 0;
    w->bonus_flags = 0;
    w->pose_flags = 0;
    w->misc_flags = 0;
    w->cage_flags = 0;
    w->pos.y = 90.0f;
    if (run_in == 0) {
        // 0x8008DC08 + 8 x slot: the slot's condition record (No Mercy's A_SLOT_CONDITION)
        u32 cond = A_SLOT_CONDITION + 8u * (u32)(s32)slot;
        w->state = state::PreBell;
        w->state_step = 0;
        w->health_max = (s16)mem_u8(cond);
        w->health = (s16)mem_u8(cond);
        w->region[0] = (s8)(mem_u8(cond + 1));  // body-part bytes (No Mercy's region[0..4], f32 there)
        w->region[1] = (s8)(mem_u8(cond + 4));
        w->region[2] = (s8)(mem_u8(cond + 2));
        w->region[3] = (s8)(mem_u8(cond + 3));
        w->region[4] = (s8)(mem_u8(cond + 5));
        w->weakest_region = mem_u8(cond + 7);  // weakest part (No Mercy's weakest_region)
    } else {
        w->health_max = 255;
        w->health = 255;
        w->region[0] = 50;
        w->region[1] = 50;
        w->region[2] = 50;
        w->region[3] = 50;
        w->region[4] = 50;
        w->weakest_region = 0;
        w->role_flags &= (role_flags::CpuControlled | role_flags::Legal | role_flags::TeamA);
    }
    u16 health = (u16)w->health;
    w->attrs = A_ATTRS + 60u * (u32)(s32)slot;  // the slot's attribute block (stride 60 in the asm)
    w->tag_health = (s16)health;
    // a1 holds the health here (set for the tag_health store); the callee does not read it.
    damage_history_init(w);  // damage history clear (No Mercy's damage_history_init)
    health_regen(w, 0);
    spirit_update(w, 0, 0);  // ? No Mercy's spirit_update(w, 0)
    ai_state_init(slot);
    hit_flash_clear(slot);  // clears the slot's s16 at 0x80158A60
    stats_clear(slot);  // clears the slot's 87 word pairs at 0x8009F2D0 (No Mercy's stats_clear)
}

// N64 0x80127388: after a fall: lists the slots whose bits are in the cause word (winners by the table
// 0x8014E1AC, losers by 0x8014E1B4) and returns the one to act.
// No Mercy: match_events (0x80119C28). What differs:
// - The lists are bytes (winners: two preset to -1, losers: three); -1 also with three winners (No
//   Mercy: four).
// - CPU control is role_flags 0x04 (No Mercy 0x08).
// - The tag branch is type 0x200 alone (No Mercy: tag / handicap 0x22000), has no guest referee
//   (role_flags 0x04) checks and marks the winner's partner with end_flags 0x04.
// What it does:
// - -1 without a winner, or with three or more.
// - Else the first winner, or the first loser when the winner has role_flags 0x04 and the loser not.
// - In tag matches the first winner's partner (slot ^ 1) gets end_flags 0x04.
s32 match_events() {
    s8 winners[8];  // sp+0; only the first two are preset
    s8 losers[8];   // sp+8; only the first three are preset
    winners[0] = -1;
    winners[1] = -1;
    s16 n_winners = 0;
    for (s16 i = 0; i < 4; i++) {
        if (mem_u32(A_RESULT_CAUSE) & mem_u16(A_WIN_BITS + 2u * (u32)(s32)i))  // winner bits per slot
            winners[n_winners++] = (s8)i;
    }
    losers[0] = -1;
    losers[1] = -1;
    losers[2] = -1;
    s16 n_losers = 0;
    for (s16 i = 0; i < 4; i++) {
        if (mem_u32(A_RESULT_CAUSE) & mem_u16(A_LOSE_BITS + 2u * (u32)(s32)i))  // loser bits per slot
            losers[n_losers++] = (s8)i;
    }
    if (n_winners == 0)
        return -1;
    if (n_winners < 0)
        return -1;
    if (n_winners >= 3)
        return -1;
    u8 slot = (u8)winners[0];
    if (g_wrestlers[winners[0]].role_flags & role_flags::CpuControlled) {  // the winner is CPU-controlled
        s8 loser = losers[0];
        if ((u32)loser >= 4)
            WM_UNDECOMPILED("no loser (-1): the original does not check and reads the bytes before g_wrestlers");
        if (!(g_wrestlers[loser].role_flags & role_flags::CpuControlled))
            slot = (u8)loser;
    }
    if (g_match_type & match_type::Tag) {  // tag
        s8 partner = (s8)((u8)winners[0] ^ 1);
        g_wrestlers[partner].end_flags |= end_flags::WonFall;  // won the fall
    }
    return (s8)slot;
}

// N64 0x8012B080: the per-frame run-in check: in a singles match with run-ins the two run-in slots
// are tried in an order chance_check(500) picks; in an elimination match each wrestler with a next
// entrant pending, on the floor and standing or down, comes back in through the run-in state.
// No Mercy: run_in_check (0x8011D400). What differs:
// - The run-in try (0x8012B23C) takes the slot only (No Mercy run_in_try(slot, side)); no handicap
//   try; no any_wrestler_leaving_area test.
// - The run-in's step is 2 unless rules 0x8000 (No Mercy: 4 unless rules 0x40000).
// What it does:
// - Singles (type 0x100) with run-ins (rules 0x200): try slot 2 then 3, or 3 then 2.
// - Elimination (type 0x400): per slot with entrant_flags 0x01 and place_action_flags 0x20, in state 0x01 (stand) or
//   0x34 (down): entrant_flags 0x01 and end_flags 0x01 cleared, state 0xA9 (run in), step 2 unless rules
//   0x8000.
void run_in_check() {
    if ((g_match_type & match_type::Singles) && (g_match_rules & match_rules::RunIns)) {  // singles with run-ins
        if ((u8)chance_check(500)) {
            if ((u8)run_in_try(2))
                return;
            if ((u8)run_in_try(3))
                return;
        } else {
            if ((u8)run_in_try(3))
                return;
            if ((u8)run_in_try(2))
                return;
        }
    }
    if (!(g_match_type & match_type::Elimination))  // elimination
        return;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        u8 entrant_bits = w->entrant_flags;
        if (!(entrant_bits & entrant_flags::NextEntrantPending))  // a next entrant pending
            continue;
        if (!(w->place_action_flags & place_action_flags::OnFloor))  // ? on the floor (No Mercy's location::OnFloor)
            continue;
        if (!(w->state == state::Standing || w->state == state::LyingDown))
            continue;
        w->entrant_flags = entrant_bits & (u8)~entrant_flags::NextEntrantPending;
        w->end_flags &= (u16)~end_flags::Out;  // back in the match
        wrestler_set_state_now(w, state::RunIn);
        if (!(g_match_rules & match_rules::EntrantTitleCount))
            w->state_step = 2;
    }
}

// N64 0x8013D144: starts the end-of-match replay. Returns its end frame (u16), or 0x8000 (the type
// bit, left in v0) when match type 0x8000 skips it all.
// No Mercy: match_end_start (0x8013111C). What differs:
// - The skip is type 0x8000 and returns 0x8000 (No Mercy: 9999).
// - The replay words are s16 / bytes in one block at 0x80166CC0 (No Mercy s32).
// - Three causes (pin 0x2000, submission 0x1000, TKO 0x8000; No Mercy also DQ 0x20000 and ladder
//   0x40000); a non-tag pin goes back -135 frames (No Mercy -150).
// - A negative start always wraps (+600; No Mercy only under RecordWrapped, else 0).
// What it does:
// - Winner / loser bytes 0x80166CC0 / 0x80166CC1, the replay countdown 0x80166CC4 = 9999 (endless),
//   the slow-motion steps 0x80166CD0 = 3, frame bits 0x8016EA7C | 0x100.
// - Then, by the cause, how far back from its end the replay starts (0x80166CC6; replay_record adds it to
//   0x80166CC8 when the replay begins) and the replay's end frame, put in 0x80166CC8:
// - Pin: frame bits | 0x900; tag (type 0x200): back -180, end = the record frame 0x80166CC2 + the
//   winner's anim_frames_left + 3; else back -135, end = the record frame - 60.
// - Submission: frame bits | 0x500, back -135, end = the record frame + the winner's anim_frames_left + 3.
// - TKO: frame bits | 0x300, back -135, end = the record frame + 3 with the loser's end_flags 0x80,
//   else - 90.
// - The end frame wrapped into 0..599 and copied to 0x80166CCC.
s32 match_end_start(s8 winner, s8 loser, u32 code) {
    u32 type = g_match_type;
    if (type & match_type::Demo)
        return (s32)(type & match_type::Demo);  // v0 keeps the tested bit
    u32 bits = mem_u32(A_FRAME_BITS);  // the frame bits (No Mercy's g_frame_bits)
    mem_w16(A_REPLAY_LOOPS, 9999);       // replay countdown
    mem_w8(A_REPLAY_SLOT, (u8)winner);
    mem_w8(A_REPLAY_OPPONENT, (u8)loser);
    mem_w16(A_REPLAY_SLOWMO, 3);          // slow-motion steps
    mem_w32(A_FRAME_BITS, bits | frame_bits::EndReplay);
    if (code == result_cause::Pinfall) {  // pin
        mem_w32(A_FRAME_BITS, bits | (frame_bits::EndReplay | frame_bits::EndPin));
        if (type & match_type::Tag) {  // tag
            if ((u32)winner >= 4)
                WM_UNDECOMPILED("winner slot out of range");  // the original does not check
            u16 frames = (u16)g_wrestlers[winner].anim_frames_left;  // lhu
            mem_w16(A_REPLAY_BACK, (u16)-180);
            mem_w16(A_REPLAY_START, (u16)(mem_u16(A_REPLAY_POS) + frames + 3));
        } else {
            mem_w16(A_REPLAY_BACK, (u16)-135);
            mem_w16(A_REPLAY_START, (u16)(mem_u16(A_REPLAY_POS) - 60));
        }
    } else if (code == result_cause::Submission) {  // submission
        if ((u32)winner >= 4)
            WM_UNDECOMPILED("winner slot out of range");  // the original does not check
        u16 record_frame = mem_u16(A_REPLAY_POS);
        u16 frames = (u16)g_wrestlers[winner].anim_frames_left;  // lhu
        mem_w32(A_FRAME_BITS, bits | (frame_bits::EndReplay | frame_bits::EndSubmission));
        mem_w16(A_REPLAY_BACK, (u16)-135);
        mem_w16(A_REPLAY_START, (u16)(record_frame + frames + 3));
    } else if (code == result_cause::Tko) {  // TKO
        if ((u32)loser >= 4)
            WM_UNDECOMPILED("loser slot out of range");  // the original does not check
        u16 loser_end = g_wrestlers[loser].end_flags;
        mem_w32(A_FRAME_BITS, bits | (frame_bits::EndReplay | frame_bits::EndTko));
        if (loser_end & end_flags::FirstBlood) {
            mem_w16(A_REPLAY_BACK, (u16)-135);
            mem_w16(A_REPLAY_START, (u16)(mem_u16(A_REPLAY_POS) + 3));
        } else {
            mem_w16(A_REPLAY_BACK, (u16)-135);
            mem_w16(A_REPLAY_START, (u16)(mem_u16(A_REPLAY_POS) - 90));
        }
    }
    s16 start = mem_s16(A_REPLAY_START);
    if (start >= 600)
        mem_w16(A_REPLAY_START, (u16)(start - 600));
    start = mem_s16(A_REPLAY_START);
    if (start < 0)
        mem_w16(A_REPLAY_START, (u16)(start + 600));
    mem_w16(A_REPLAY_END, mem_u16(A_REPLAY_START));  // the end frame
    return mem_u16(A_REPLAY_START);
}

// N64 0x8013D35C: plays a recorded frame back, for a move's instant replay and the end replay; rendering only.
// No Mercy: match_frame_extras (0x8013140C). What differs:
// - The records are fixed arrays (No Mercy reads pointers) and the replay words are s16 (No Mercy s32).
// - No frame sounds (No Mercy's 0x36 / 47 / 40 / 55); the facing word is passed whole as the s32 after
//   the position (No Mercy keeps its low 10 bits, signed, times 4, as an argument).
// - The recorded +2 / +4 go to the pose's z / y (No Mercy y / z).
// - No breakable tables by slot 0's bits 0x2000 / 0x1000 / 0x800, no MatchOver test.
// - Four objects (No Mercy seven), the holder byte passed signed whole (No Mercy keeps 3 bits, sign
//   from bit 2), no ladder hinge.
// - The slow-motion bit is 0x10000 (No Mercy 0x40000).
// - A running countdown only ORs 0xF8 (No Mercy also clears 0x1000F8 first); a finished one clears
//   all frame bits (No Mercy keeps RecordWrapped).
// What it does:
// - The 600-frame records: wrestlers at 0x80158BC0, 7200 bytes a slot, 12 a frame; objects at
//   0x8015FC40, 48 bytes a frame, 12 an object.
// - Frame bits 0x08 (first replay frame): the recorded camera word 0x80166CCE into A_CAM_REQUEST and
//   the rope push; otherwise the word with 0x00C0 cleared. Then frame bits 0x08 cleared.
// - Per occupied slot (record +0x02 not -1): hidden when the recorded animation is -1, else shown,
//   the animation loaded when the slot's bit (0x8014EE50 + 4 x slot) is in the frame bits, and posed;
//   the slot's bit is then cleared.
// - The four objects, posed from their records.
// - The slow-motion step (0x80166CD2 against 0x80166CD0; frame bits 0x10000 on the step's first
//   frame) moves the frame (0x80166CCA) on, wrapping at 600.
// - At the end frame (0x80166CCC): back to the start (0x80166CC8) and the countdown (0x80166CC4,
//   9999 = endless) down: frame bits | 0xF8 while it lasts, else the frame bits and A_CAM_REQUEST
//   cleared.
void match_frame_extras() {
    const u32 kReloadBits = 0x8014EE50;     // u32[4]: each slot's anim-load bit in the frame bits

    if (mem_u32(A_FRAME_BITS) & frame_bits::ReplayFirstFrame) {  // first frame of a replay
        mem_w16(A_CAM_REQUEST, mem_u16(A_REPLAY_CAMERA));  // the recorded camera word
        ring_rope_push(11, 0, 0.0f);  // ? ring_rope_push (Revenge); a2 = 0: the callee reads its f32 from a2 (mtc1 a2, f12)
    } else {
        mem_w16(A_CAM_REQUEST, (u16)(mem_u16(A_REPLAY_CAMERA) & (cam_request::Slot | cam_request::Preset)));
    }
    mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~(u32)frame_bits::ReplayFirstFrame);

    for (s16 i = 0; i < 4; i++) {
        if (g_wrestlers[i].roster_id == -1)  // the slot is empty (the roster word)
            continue;
        u32 rec = A_REPLAY_WRESTLERS + 7200u * (u32)(s32)i + 12u * (u32)(s32)mem_s16(A_REPLAY_FRAME);
        if (mem_s16(rec + 8) == -1) {
            wrestler_model_visible(i, 0);
            continue;
        }
        wrestler_model_visible(i, 1);
        if (mem_u32(A_FRAME_BITS) & mem_u32(kReloadBits + 4u * (u32)(s32)i)) {
            rec = A_REPLAY_WRESTLERS + 7200u * (u32)(s32)i + 12u * (u32)(s32)mem_s16(A_REPLAY_FRAME);
            u16 flags = mem_u16(rec + 10);
            s32 load_frame = flags & replay_frame_flags::Frame;
            if (flags & 1)
                load_frame = (flags & replay_frame_flags::Frame) - 1;  // an even frame
            anim_load(i, mem_s16(rec + 8), (s16)load_frame);  // ? anim_load (Revenge)
        }
        rec = A_REPLAY_WRESTLERS + 7200u * (u32)(s32)i + 12u * (u32)(s32)mem_s16(A_REPLAY_FRAME);
        // the pose on the stack (sp+24): a position and, right after it, the facing word, which
        // model_animate reads at pos + 0xC
        struct { Vec3 pos; s32 facing; } pose;
        pose.pos.x = (f32)((f64)mem_s16(rec + 0) * 0.1);
        pose.pos.z = (f32)((f64)mem_s16(rec + 2) * 0.1);
        pose.pos.y = (f32)((f64)mem_s16(rec + 4) * 0.1);
        pose.facing = mem_s16(rec + 6);
        u16 flags = mem_u16(rec + 10);
        s32 frame = flags & replay_frame_flags::Frame;
        s32 mode;
        if (mem_u32(A_FRAME_BITS) & mem_u32(kReloadBits + 4u * (u32)(s32)i)) {
            if (flags & 1)
                frame = (flags & replay_frame_flags::Frame) - 1;  // an even frame after a load
            mode = 0;
        } else if (flags & replay_frame_flags::AnimMode2) {
            mode = 2;
        } else {
            mode = (flags & replay_frame_flags::AnimMode6) ? 6 : 0;
        }
        model_animate(i, mem_s16(rec + 8), (s16)frame, &pose.pos, 0, (s8)mode);
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(kReloadBits + 4u * (u32)(s32)i));
    }

    for (s16 i = 0; i < 4; i++) {
        u32 rec = A_REPLAY_OBJECTS + 12u * (u32)(s32)i + 48u * (u32)(s32)mem_s16(A_REPLAY_FRAME);
        // what object_model_update reads and writes back (sp+40): a position and four angles
        struct { Vec3 pos; s32 angle[4]; } pose;
        pose.pos.x = (f32)((f64)mem_s16(rec + 2) * 0.1);
        pose.pos.y = (f32)((f64)mem_s16(rec + 4) * 0.1);
        pose.pos.z = (f32)((f64)mem_s16(rec + 6) * 0.1);
        for (s32 k = 0; k < 4; k++)
            pose.angle[k] = (s32)((f64)mem_s8(rec + 8 + (u32)k) * 16.0);  // trunc.w.d
        object_model_update(i, mem_s8(rec + 0), mem_s8(rec + 1), &pose);
    }

    if (mem_s16(A_REPLAY_SLOWMO_TICK) == 0)  // the slow-motion step counter
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | frame_bits::ReplayNewFrame);  // a new recorded frame (replay_new_frame)
    else
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~(u32)frame_bits::ReplayNewFrame);
    u16 step = (u16)(mem_u16(A_REPLAY_SLOWMO_TICK) + 1);
    mem_w16(A_REPLAY_SLOWMO_TICK, step);
    if (!((s16)step < mem_s16(A_REPLAY_SLOWMO))) {  // the slow-motion steps
        mem_w16(A_REPLAY_SLOWMO_TICK, 0);
        mem_w16(A_REPLAY_FRAME, (u16)(mem_u16(A_REPLAY_FRAME) + 1));
    }
    if (mem_s16(A_REPLAY_FRAME) >= 600)
        mem_w16(A_REPLAY_FRAME, 0);
    if (mem_s16(A_REPLAY_FRAME) != mem_s16(A_REPLAY_END))  // the end frame
        return;
    s16 countdown = mem_s16(A_REPLAY_LOOPS);
    mem_w16(A_REPLAY_FRAME, mem_u16(A_REPLAY_START));  // back to the start frame
    if (countdown != 9999)
        mem_w16(A_REPLAY_LOOPS, (u16)(countdown - 1));
    if (mem_s16(A_REPLAY_LOOPS) > 0) {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | (frame_bits::AllSlotsReload | frame_bits::ReplayFirstFrame));  // the first frame again, every slot reloads
    } else {
        mem_w32(A_FRAME_BITS, 0);
        mem_w16(A_CAM_REQUEST, 0);
    }
}

// N64 0x8013D980: 1 while frame bits 0x02 (a replay is playing, HUD hidden) are set.
// No Mercy: match_hud_hidden (0x80131BA0). No difference found (the bit is the same, in the frame bits
// word 0x8016EA7C).
s32 match_hud_hidden() {
    return (mem_u32(A_FRAME_BITS) & frame_bits::Replaying) != 0 ? 1 : 0;  // the frame bits (No Mercy's g_frame_bits)
}

// N64 0x8013D994: frame bits 0x10000 (bit 0 of the word's upper halfword, read as a u16):
// match_frame_extras sets it on frames where the slow-motion step counter is 0. For match_draw.
// No Mercy: replay_new_frame (0x80131BB4). The bit is 0x10000 (No Mercy 0x40000).
s32 replay_new_frame() {
    return mem_u16(A_FRAME_BITS) & 0x1;  // the frame bits' upper halfword (No Mercy's g_frame_bits)
}

// N64 0x801444E0: one frame on a (minutes, seconds, frames) clock of three s16 words; 1 when a second
// passed, else 0.
// No Mercy: clock_tick (0x80138E30). The clock words are s16 (No Mercy s32) and the rate an s16.
s32 clock_tick(u32 clock, s16 frames_per_second) {  // clock: N64 address of s16 minutes / seconds / frames
    u16 frames = (u16)(mem_u16(clock + 4) + 1);
    mem_w16(clock + 4, frames);
    if ((s16)frames < frames_per_second)
        return 0;
    mem_w16(clock + 4, 0);
    u16 seconds = (u16)(mem_u16(clock + 2) + 1);
    mem_w16(clock + 2, seconds);
    if ((s16)seconds < 60)
        return 1;
    mem_w16(clock + 2, 0);
    mem_w16(clock, (u16)(mem_u16(clock) + 1));
    return 1;
}

// N64 0x80125D34: sets the four wrestlers up when a match starts: each reset and measured, its role and
// team bits from the match type tables, its start spot, opponent and partner, its pin clock reset; then
// each faces its opponent (or the ring from the apron), run-ins are hidden, elimination / demo / pad set-up.
// No Mercy: match_init_wrestlers (0x80115000). What differs:
// - No area-change branch (No Mercy's match flag 0x02 door placement) and no guest referee role.
// - The roles are role_flags 0x02 (run-in: x 0, z 1500), 0x01 (ringside: spot from 0x8014E298), else
//   legal (0x08); start spots come from tables (no wrestler_start_place).
// - The 0x8008DC0E bits set +0x5B; pin_count_reset is inlined.
// - Run-ins only get roster -1 and a partner (no ally id, run-in arm bits); demo sets health only (no
//   spirit).
// - The entrant counters are halfwords; the pad renumbering's singles fix-up has no guest referee /
//   championship test.
// What it does:
// - Per slot: wrestler_reset, move_metrics_measure until it says done, role_flags 0x04 / 0x10 from the
//   type tables, +0x5B bits from 0x8008DC0E.
// - Singles (type 0x100), elimination / 0x10000 (0x10400), tag (0x200): role, spot, opponent, partner;
//   tag: CPU control for a partner sharing a pad.
// - Pin count / clock reset.
// - Facings; run-ins (slots 2 / 3 in singles) hidden; elimination line-ups or entrant counters; demo
//   health; the pad numbers made 0-based; elimination tallies.
void match_init_wrestlers() {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        wrestler_reset((s8)i, mem_s16(A_SLOT_ROSTER + 2u * (u32)i), 0);
        while (!(s8)move_metrics_measure((s8)i)) {
        }
        if (g_match_type & mem_u32(0x8014E1E8 + 4u * (u32)i))  // per-slot type bits: CPU controlled
            w->role_flags |= role_flags::CpuControlled;
        if (g_match_type & mem_u32(A_TEAM_A_TYPE_BITS + 4u * (u32)i))  // per-slot type bits (No Mercy's team A table)
            w->role_flags |= role_flags::TeamA;
        // the slot's condition record (A_SLOT_CONDITION +6), which match_tick writes at a match's end
        if (mem_u8(0x8008DC0E + 8u * (u32)i) & slot_condition_flags::MaskTorn)
            w->bonus_flags |= bonus_flags::MaskTorn;
        if (mem_u8(0x8008DC0E + 8u * (u32)i) & slot_condition_flags::Bled)
            w->bonus_flags |= bonus_flags::Bled;

        // Singles: run-in, ringside ally, or the legal man.
        if (g_match_type & match_type::Singles) {
            u8 role = w->role_flags;
            if (role & role_flags::RunIn) {  // run-in: off-screen up the aisle
                w->pos.x = 0.0f;
                w->pos.y = 0.0f;
                w->opponent = (s8)((i & 1) ^ 1);
                w->partner = (s8)(i & 1);
                w->place_action_flags |= place_action_flags::OnFloor;
                w->pos.z = 1500.0f;
            } else if (role & role_flags::RingsideAlly) {  // ringside ally
                w->place_action_flags |= place_action_flags::OnFloor;
                w->pos.x = mem_f32(0x8014E298 + 8u * (u32)i);
                w->pos.y = 0.0f;
                w->opponent = (s8)(i & 1);
                w->partner = (s8)(i & 1);
                w->pos.z = mem_f32(0x8014E29C + 8u * (u32)i);
            } else {  // legal, in the ring
                w->role_flags = (u8)(role | role_flags::Legal);
                w->place_action_flags |= place_action_flags::InRing;
                w->pos.x = mem_f32(0x8014E1F8 + 8u * (u32)i);
                w->pos.z = mem_f32(0x8014E1FC + 8u * (u32)i);
                w->opponent = (s8)(i ^ 1);
                if (g_match_type & match_type::Cage)
                    w->partner = (s8)i;
                else
                    w->partner = (s8)(i | 2);
            }
        }

        // Elimination (0x400) or type 0x10000: everyone legal, in the ring.
        if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
            w->role_flags |= role_flags::Legal;
            w->place_action_flags |= place_action_flags::InRing;
            w->pos.x = mem_f32(0x8014E218 + 8u * (u32)i);
            w->pos.z = mem_f32(0x8014E21C + 8u * (u32)i);
            if (g_match_type & match_type::Elimination)
                w->opponent = (s8)(i ^ 3);
            else
                w->opponent = (s8)mem_u8(0x8014E2B8 + (u32)i);  // per-slot opponent table
            w->partner = (s8)i;
        }

        // Tag (0x200).
        if (g_match_type & match_type::Tag) {
            w->partner = (s8)(i ^ 1);
            bool placed = false;
            if (i == 2 && mem_s16(A_SLOT_ROSTER + 6) == -1) {  // handicap: no fourth wrestler
                w->partner = 2;
                if (mem_s16(A_SLOT_ROSTER + 6) == -1) {  // ? read and tested again; always true here
                    w->pos.x = mem_f32(0x8014E200);
                    w->pos.z = mem_f32(0x8014E204);
                    placed = true;
                }
            }
            if (!placed) {
                if (g_match_rules & match_rules::NoTag) {  // No Mercy's NoTag rule
                    w->pos.x = mem_f32(0x8014E238 + 8u * (u32)i);
                    w->pos.z = mem_f32(0x8014E23C + 8u * (u32)i);
                } else if (i & 1) {  // the partner on the apron
                    w->place_action_flags |= place_action_flags::OnApron;
                    w->pos.x = mem_f32(0x8014E278 + 8u * (u32)i);
                    w->pos.z = mem_f32(0x8014E27C + 8u * (u32)i);
                } else {
                    w->pos.x = mem_f32(0x8014E258 + 8u * (u32)i);
                    w->pos.z = mem_f32(0x8014E25C + 8u * (u32)i);
                }
            }
            if (g_match_rules & match_rules::NoTag) {
                w->opponent = (s8)(i ^ 2);
                w->role_flags |= role_flags::Legal;
                w->place_action_flags |= place_action_flags::InRing;
                if (i == 1 && mem_s16(A_SLOT_ROSTER + 6) == -1)
                    w->opponent = 2;
            } else {
                if (!(i & 1)) {
                    w->role_flags |= role_flags::Legal;
                    w->place_action_flags |= place_action_flags::InRing;
                }
                w->opponent = (s8)((i & 2) ^ 2);
            }
            // A partner sharing its teammate's pad is CPU controlled.
            if (g_match_rules & match_rules::NoTag) {
                if ((i & 1) && mem_s16(A_SLOT_PAD + 2u * (u32)i) == mem_s16(A_SLOT_PAD + 2u * (u32)(i ^ 1)))
                    w->role_flags |= role_flags::CpuControlled;
            } else {
                u8 flags = w->role_flags;
                if (!(flags & role_flags::Legal) && mem_s16(A_SLOT_PAD + 2u * (u32)i) == mem_s16(A_SLOT_PAD + 2u * (u32)(i ^ 1)))
                    w->role_flags = (u8)(flags | role_flags::CpuControlled);
            }
        }

        // pin_count_reset, inlined: no pin, the slot's clock cleared.
        mem_w8(A_PIN_SHOWN, 0);  // No Mercy's pin count
        mem_w8(A_PIN_SLOT, 0xFF);
        clock_init(A_PIN_COUNTS + 6u * (u32)i, 0, 0);  // the slot's 6-byte clock
    }

    // Facings: from the apron, into the ring by the side; otherwise at the opponent.
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->place_action_flags & place_action_flags::OnApron) {
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s16)ring_zone_of(&w->pos));  // side in-angles
        } else {
            f32 delta[4];  // dx, distance, dz, angle (an s32 in the fourth word)
            if ((u32)w->opponent >= 4) WM_UNDECOMPILED("match_init_wrestlers: opponent slot");  // the original does not check
            vec_xz_offset(&w->pos, &g_wrestlers[w->opponent].pos, delta);
            s32 angle;
            std::memcpy(&angle, &delta[3], 4);
            w->facing = angle;
        }
    }

    // Singles: run-ins (slots 2 / 3) wait unseen; their side's man partners itself.
    if (g_match_type & match_type::Singles) {
        for (s32 i = 2; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (!(w->role_flags & role_flags::RunIn))
                continue;
            w->roster_id = -1;  // roster id
            g_wrestlers[i & 1].partner = (s8)(i & 1);
            wrestler_model_visible(i, 0);
        }
    }

    // Elimination: line-ups mark the last entrant, otherwise the entrant counters.
    u32 type = g_match_type;
    if (type & match_type::Elimination) {
        if (type & match_type::LineUps) {
            for (s32 i = 0; i < 4; i++)
                if (mem_u8(A_LINEUP_SIZE + (u32)i) == 1)  // No Mercy's A_LINEUP_SIZE
                    g_wrestlers[i].entrant_flags |= entrant_flags::LastEntrant;
        } else {
            u32 entrant_count = mem_u32(0x8003DD1C);  // No Mercy's entrant count source (0x800457AC)
            mem_w16(A_ENTRANT_NEXT, 4);            // No Mercy's A_ENTRANT_NEXT (a word there)
            mem_w16(A_ENTRANT_COUNT, (u16)entrant_count);   // No Mercy's A_ENTRANT_COUNT (a word there)
        }
    }

    // Demo: the legal men get a random health.
    if (g_match_type & match_type::Demo) {
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->role_flags & role_flags::Legal) {
                s16 health = (s16)(rand_pool_next() & 0xFF);
                w->health = health;
                w->health_max = health;
            }
        }
    }

    // Pad numbers (0x8016F160, s16 per slot, 1-based, 0 none) made 0-based.
    const u32 pads = A_SLOT_PAD;  // No Mercy's A_SLOT_PAD (s32 there)
    if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
        // Slots without a pad get the numbers after the highest.
        s32 next_pad = 0;
        for (s32 i = 0; i < 4; i++) {
            s16 pad = mem_s16(pads + 2u * (u32)i);
            if (pad != 0 && (s16)next_pad < pad)
                next_pad = pad;
        }
        next_pad++;
        for (s32 i = 0; i < 4; i++) {
            u16 pad = (u16)(mem_u16(pads + 2u * (u32)i) - 1);
            mem_w16(pads + 2u * (u32)i, pad);
            if ((s16)pad < 0) {
                mem_w16(pads + 2u * (u32)i, (u16)(next_pad - 1));
                next_pad++;
            }
        }
    } else {
        for (s32 i = 0; i < 4; i++) {
            u16 pad = (u16)(mem_u16(pads + 2u * (u32)i) - 1);
            mem_w16(pads + 2u * (u32)i, pad);
            if ((s16)pad < 0)
                mem_w16(pads + 2u * (u32)i, 0);
        }
        if (g_match_type & match_type::Singles) {
            mem_w16(pads + 4, 2);
            mem_w16(pads + 6, 3);
        }
    }

    // Elimination: each slot's tally record (28 bytes at 0x80099BB0).
    if (g_match_type & match_type::Elimination) {
        for (s32 i = 0; i < 4; i++) {
            u32 tally = A_FALL_TALLIES + 28u * (u32)i;  // No Mercy's A_FALL_TALLIES
            if (g_wrestlers[i].role_flags & role_flags::CpuControlled) {
                mem_w8(tally, 0);
                mem_w8(tally + 1, 1);
            } else {
                mem_w8(tally, 1);
                mem_w8(tally + 1, 0);
            }
            for (u32 k = 2; k < 24; k++)
                mem_w8(tally + k, 0);
            mem_w32(tally + 24, (u32)g_wrestlers[i].team_member);  // No Mercy's team_member
        }
    }
}

// N64 0x80144548: sets a (minutes, seconds, frames) clock in RDRAM to (minutes, seconds, 0), as halfwords.
// No Mercy: clock_init (0x80138E80). The three fields are s16 (No Mercy s32).
void clock_init(u32 clock, s32 minutes, s32 seconds) {
    mem_w16(clock + 0, (u16)minutes);
    mem_w16(clock + 2, (u16)seconds);
    mem_w16(clock + 4, 0);
}

// N64 0x800E3A24: builds the result message once (the winner's name(s) and the result line) in the buffer
// 0x801551C0 and makes it a text object. Runs only while 0x801552C2 is negative; stores the argument there first.
// As Revenge's results_screen, without the decision prefix / suffix.
// - Stores the argument in 0x801552C2 and clears 0x80166E68 (the panels-on word).
// - Scans the four slots of the cause word (A_RESULT_CAUSE): bit 1 << i marks the winner (last one kept); bit
//   0x10 << i with a pad in (A_SLOT_PAD_IN) a human loser (last one kept, counted).
// - Team matches (g_match_type 0x200): the winning pair's names (slots winner & ~1 and winner | 1, joined by
//   0x8014F2A0), or slot 2's name alone when the winner is slot 2 and the match kind 0x8009D990 is 2; the line
//   0x8014F2A8 for slot 2 alone, 0x8014F2B0 for a pair, 0x8014F2B8 with no winner.
// - Otherwise: the winner's name, or the human loser's when the winner has no pad in, g_match_type lacks 0x10000
//   and exactly one loser has a pad in; the line 0x8014F2A8 (the winner's name), 0x8014F2C0 (the loser's) or
//   0x8014F2CC (no winner).
// - Names are string_get(roster_name_id(slot), the slot's bank word 0x8009DF78 + 4 x slot).
// - text_create(0x801551C0, 0x8030) into 0x801551BC, and 0x801551B4 = 0.
void result_message_build(s16 health_gap) {
    if (mem_s16(A_TEXT_B_SHOW) >= 0)  // s16: the result message is made (negative: not yet; No Mercy's A_TEXT_B_SHOW)
        return;
    s32 winner = -1;       // s2
    s32 loser = -1;        // t0
    s32 human_losers = 0;  // a3
    u32 cause = mem_u32(A_RESULT_CAUSE);
    mem_w16(A_TEXT_B_SHOW, (u16)health_gap);
    mem_w16(A_PANELS_ON, 0);  // s16: the panels on (No Mercy's A_PANELS_ON)
    for (u32 i = 0; i < 4; i++) {
        if (cause & (1u << i)) {
            winner = (s32)i;
        } else if ((cause & (16u << i)) && mem_u32(A_SLOT_PAD_IN + 4 * i) != 0) {
            loser = (s32)i;
            human_losers++;
        }
    }
    u32 cursor = A_TEXT_B_BUF;  // the message buffer
    u32 line;                 // the result line's string
    if (g_match_type & match_type::Tag) {  // teams
        if ((s16)winner < 0) {
            line = 0x8014F2B8;
        } else {
            if ((s16)winner == 2 && mem_s32(A_MATCH_KIND) == match_kind::Handicap) {  // the match kind (Revenge's A_MATCH_KIND)
                // Slot 2 wins alone: its name only.
                s16 character = roster_name_id(2);
                u32 name = string_get(character, mem_u32(0x8009DF80));  // slot 2's bank word
                cursor = str_copy(cursor, name);
            } else {
                s16 first = (s16)(winner & -2);
                s16 character = roster_name_id(first);
                // 0x8009DF78: u32[4], each slot's bank (attire) word
                u32 name = string_get(character, mem_u32(A_SLOT_BANK_IN + 4u * (u32)(s32)first));
                cursor = str_copy(str_copy(cursor, name), 0x8014F2A0);
                s16 second = (s16)(winner | 1);
                character = roster_name_id(second);
                name = string_get(character, mem_u32(A_SLOT_BANK_IN + 4u * (u32)(s32)second));
                cursor = str_copy(cursor, name);
            }
            // The winner test again (cannot be negative here).
            if ((s16)winner < 0)
                line = 0x8014F2B8;
            else if ((s16)winner == 2 && mem_s32(A_MATCH_KIND) == (s16)winner)
                line = 0x8014F2A8;
            else
                line = 0x8014F2B0;
        }
    } else {
        if ((s16)winner < 0) {
            line = 0x8014F2CC;
        } else {
            s32 shown = winner;
            // The loser's name when the winner has no pad in, g_match_type's 0x10000 bit is clear (lw, srl 16, & 1)
            // and exactly one loser has a pad in.
            if (mem_s32(A_SLOT_PAD_IN + 4u * (u32)(s32)(s16)winner) == 0 && !((g_match_type >> 16) & 1) &&
                (s16)human_losers == 1)
                shown = loser;
            s16 shown_slot = (s16)shown;
            s16 character = roster_name_id(shown_slot);
            u32 name = string_get(character, mem_u32(A_SLOT_BANK_IN + 4u * (u32)(s32)shown_slot));
            cursor = str_copy(cursor, name);
            // The winner test again (cannot be negative here).
            if ((s16)winner < 0)
                line = 0x8014F2CC;
            else if (shown_slot == (s16)winner)
                line = 0x8014F2A8;
            else
                line = 0x8014F2C0;
        }
    }
    str_copy(cursor, line);
    mem_w32(A_TEXT_B_TEXT, text_create(A_TEXT_B_BUF, 0x8030));  // the message's text handle
    mem_w16(A_TEXT_B_REC, 0);  // s16: the message's palette (-1 hidden)
}

// N64 0x800F676C: clears a slot's move-use table: 87 entries of two words (0x8009F2D0 + 8 x (87 x slot + i)).
// No Mercy: stats_clear (0x800EC940). Medium confidence.
void stats_clear(s32 slot) {
    s32 base = (s32)(s8)slot * 87 * 8;
    for (s16 i = 0; i < 87; i++) {
        u32 entry = A_MOVE_STATS + (u32)(base + ((s32)i << 3));  // ? per-slot table, 87 entries of 8 bytes
        mem_w32(entry + 0, 0);
        mem_w32(entry + 4, 0);
    }
}

// N64 0x800F6A48: measures one entry of a slot's CPU list block (0x8016EAE0, 120 bytes a slot, 8 an entry: f32
// reach, s16 frame count) per call, the entry number kept at 0x8014D20E (0..16).
// - Returns 1 once the last entry is done (the counter wraps to 0), else 0.
// - Sound off; the wrestler at the origin facing 0, place_action_flags 8; the entry's move from the table at
//   0x8014D1EC.
// - Entry 11: plays every move 256..264; for each that has an animation (+0x44A), adds its frame count (+0x430)
//   and its reach (2 x the record's +2 x the attribute scale) into entry 11, then averages both over the count.
// - Entries 12, 13: plays the entry's move; the entry is its frame count and reach.
// - Entries 15, 16: plays the move with the style-1 animation; unless +0x42E is 2, marks the move in the slot's
//   move records (0x8009FDDC + 0x4480 x slot + 32 x move) with 0x02000000. Nothing is stored in the block.
// - Entries 0..10, 14: plays the move (14: the table value is the animation itself, no move is started), runs
//   the model through all +0x430 frames, and stores the distance from the wrestler to the posed model joint
//   the move record's +0x0D names (0x80097544) and the frame count.
// - Then place_action_flags 0, animation 5648, sound back on, the entry number advances.
// No Mercy: move_metrics_measure (0x800ECA54).
s32 move_metrics_measure(s32 slot) {
    s32 slot_index = (s8)slot;
    // the original does not check the slot
    if ((u32)slot_index >= 4) WM_UNDECOMPILED("move_metrics_measure: slot out of range");
    Wrestler *w = &g_wrestlers[slot_index];
    s16 entry = mem_s16(0x8014D20E);  // the entry being measured

    mem_w16(A_ANIM_SOUND_ON, 0);
    w->place_action_flags = place_action_flags::InRing;
    w->pos.x = 0.0f;
    w->pos.z = 0.0f;
    w->facing = 0;
    u16 move = mem_u16(0x8014D1EC + (u32)((s32)entry << 1));  // the entry's move (or animation for 14)

    if (entry == 11) {
        // entry 11: the average over moves 256..264
        u32 block = (u32)(slot_index * 120);
        s32 count = 0;
        mem_w16(0x8016EB3C + block, 0);  // entry 11 frames
        mem_w32(0x8016EB38 + block, 0);  // entry 11 reach (0.0f)
        s32 move_index = 256;
        do {
            wrestler_start_move(w, slot_index, (s16)move_index);
            if (w->move_anim != 0) {
                wrestler_set_anim(w, move_anim_id(w, 0), 0);
                mem_w16(0x8016EB3C + block, (u16)(mem_u16(0x8016EB3C + block) + w->anim_player[8]));
                f64 reach = (f64)mem_s16(w->move + 2);
                f64 scale = (f64)mem_f32(A_BUILD_SCALES + (u32)((s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, dive_reach)) << 2));  // attribute scale
                reach = reach + reach;
                reach = reach * scale;
                mem_wf32(0x8016EB38 + block, (f32)((f64)mem_f32(0x8016EB38 + block) + reach));
                count++;
            }
            move_index++;
        } while ((s16)move_index < 265);

        s16 n = (s16)count;
        if (n != 0) {
            u32 slot_block = (u32)((s32)(s8)slot * 120);
            s16 frames = (s16)WM_DIV(mem_s16(0x8016EB3C + slot_block), n);  // div at 0x800F6C20
            mem_wf32(0x8016EB38 + slot_block, mem_f32(0x8016EB38 + slot_block) / (f32)n);
            mem_w16(0x8016EB3C + slot_block, (u16)frames);
        }
    } else if ((u16)(entry - 12) < 2) {
        // entries 12, 13: one move's frames and reach
        wrestler_start_move(w, slot_index, (s16)move);
        wrestler_set_anim(w, move_anim_id(w, 0), 0);
        u32 addr = A_AI_MOVE_REACH + (u32)((slot_index * 15 + mem_s16(0x8014D20E)) << 3);
        mem_w16(addr + 4, w->anim_player[8]);
        f64 reach = (f64)mem_s16(w->move + 2);
        f32 scale = mem_f32(A_BUILD_SCALES + (u32)((s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, dive_reach)) << 2));  // attribute scale
        reach = reach + reach;
        reach = reach * (f64)scale;
        mem_wf32(addr, (f32)reach);
    } else if (entry >= 15) {
        // entries 15, 16: mark the move in the slot's move records
        s16 move_index = (s16)move;
        wrestler_start_move(w, slot_index, move_index);
        wrestler_set_anim(w, move_anim_id(w, 1), 0);
        if (w->anim_player[6] != 2) {
            // the slot's move records
            u32 record = A_MOVESET_FLAGS + (u32)((s32)move_index << 5) + (u32)(slot_index * 0x4480);
            mem_w32(record, mem_u32(record) | 0x02000000);
        }
    } else {
        // entries 0..10, 14: the distance to the move's joint
        s32 anim;
        if (entry < 14) {
            wrestler_start_move(w, slot_index, (s16)move);
            anim = move_anim_id(w, 0);
        } else {
            anim = (s16)move;  // entry 14: the table value is the animation
        }
        wrestler_set_anim(w, anim, 0);
        for (s16 i = 0; i < (s32)w->anim_player[8]; i++)
            model_animate((s8)slot, w->anim_id, i, &w->pos, 0, 0);

        // the slot's model joints: 2480 bytes a slot, 124 a joint; the move record's +0x0D is the joint
        u32 point = A_MODEL_JOINTS_1BASED + (u32)((s32)mem_s8(w->move + 13) * 124 + slot_index * 2480);
        Vec3 target;
        target.x = mem_f32(point + 0);
        target.z = mem_f32(point + 8);
        target.y = mem_f32(point + 4);
        f32 dist = vec_xz_offset(&w->pos, &target, nullptr);
        u32 addr = A_AI_MOVE_REACH + (u32)((slot_index * 15 + mem_s16(0x8014D20E)) << 3);
        mem_wf32(addr, dist);
        mem_w16(addr + 4, w->anim_player[8]);
    }

    w->place_action_flags = 0;
    wrestler_set_anim(w, 5648, 0);
    mem_w16(A_ANIM_SOUND_ON, 1);
    u16 next = (u16)(mem_u16(0x8014D20E) + 1);
    mem_w16(0x8014D20E, next);
    if ((s16)next < 17)
        return 0;
    mem_w16(0x8014D20E, 0);
    return 1;
}

// N64 0x8011FF90: clears the wrestler's 30-entry ring of byte pairs at +0x455 and its index at +0x454.
// No Mercy: damage_history_init (0x80111EC0).
void damage_history_init(Wrestler *w) {
    w->damage_hist_pos = 0;
    for (s16 i = 0; i < 30; i++) {
        wf<u8>(w, 0x455 + 2u * (u32)(s32)i) = 0;
        wf<u8>(w, 0x456 + 2u * (u32)(s32)i) = 0;
    }
}

// N64 0x8011FFCC: for each of the four wrestlers, advances the ring index at +0x454 (back to 0 at 30) and
// clears the new entry's two bytes (+0x455 / +0x456 + 2 x index).
// No Mercy: damage_history_tick (0x80111F18).
void damage_history_tick() {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        u8 index = (u8)((u8)w->damage_hist_pos + 1);
        w->damage_hist_pos = (s8)index;
        if (!((s8)index < 30))
            w->damage_hist_pos = 0;
        wf<u8>(w, (u32)(0x455 + 2 * (s32)w->damage_hist_pos)) = 0;
        wf<u8>(w, (u32)(0x456 + 2 * (s32)w->damage_hist_pos)) = 0;
    }
}

// N64 0x80123AFC: restarts the count-out: hides its HUD digits (hud_countout_hide: not while the full count
// is showing), resets its clock (0x801589D8) and sets the counts left (0x8016ECC0) from
// the option's start (u8 table 0x8014E198 by A_COUNTOUT_OPTION).
void countout_restart() {
    hud_countout_hide();
    clock_init(A_COUNTOUT_CLOCK, 0, 0);
    mem_w8(A_COUNTOUT_LEFT, mem_u8(A_COUNTOUT_COUNTS + mem_s8(A_COUNTOUT_OPTION)));
}

// N64 0x80123B48: the count-out tick; returns match_result(0x10000)'s result when the count runs out, else
// 0. Nothing with count-outs off, rule 0x04, or a pin on (A_PIN_SLOT not -1).
// - No loaded slot at place_action_flags 0x20 with role_flags 0x08: restarts the count (as countout_restart) and
//   returns 0.
// - match_play_stopped non-zero: returns 0.
// - With counts left: ticks the clock at 30 frames a second; when its +2 (seconds) reaches 4 (under 3 counts
//   left), 3 (under 6) or 2, takes a count, resets the clock and shows the count (start - left); at 0 left
//   falls to match_result.
// - With no counts left: match_result(0x10000).
// No Mercy: countout_tick (0x801166B8).
s8 countout_tick() {
    if (mem_s8(A_COUNTOUT_OPTION) == countout::Off)
        return 0;
    if (g_match_rules & match_rules::InRingOnly)
        return 0;
    if (mem_s8(A_PIN_SLOT) != -1)  // lb: a byte here
        return 0;
    s16 i;
    for (i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        if (!(w->place_action_flags & place_action_flags::OnFloor))
            continue;
        if (w->role_flags & role_flags::Legal)
            break;
    }
    if (i == 4) {
        hud_countout_hide();
        clock_init(A_COUNTOUT_CLOCK, 0, 0);
        mem_w8(A_COUNTOUT_LEFT, mem_u8(A_COUNTOUT_COUNTS + mem_s8(A_COUNTOUT_OPTION)));
        return 0;
    }
    if ((s8)match_play_stopped() != 0)
        return 0;
    if (mem_s8(A_COUNTOUT_LEFT) != 0) {
        clock_tick(A_COUNTOUT_CLOCK, 30);
        s8 left = mem_s8(A_COUNTOUT_LEFT);
        s16 seconds;
        if (left < 3)
            seconds = 4;
        else
            seconds = (left < 6) ? 3 : 2;
        if (mem_s16(0x801589DA) != seconds)  // the clock's seconds
            return 0;
        mem_w8(A_COUNTOUT_LEFT, (u8)(mem_u8(A_COUNTOUT_LEFT) - 1));
        clock_init(A_COUNTOUT_CLOCK, 0, 0);
        s8 start = (s8)mem_u8(A_COUNTOUT_COUNTS + mem_s8(A_COUNTOUT_OPTION));
        hud_countout_number((s16)(start - (s8)mem_u8(A_COUNTOUT_LEFT)));
        if (mem_s8(A_COUNTOUT_LEFT) != 0)
            return 0;
    }
    return (s8)match_result(result_cause::CountOut);
}

// N64 0x80124668: decides the result of a count-out or an over-the-top elimination (`code` 0x10000; the second
// from match_end) or a time limit (0x4000) and records it (match_record_fall).
// - Returns 1 when it acted or nothing is left to decide, 0 when play goes on (an outside wrestler with another
//   entrant to come or running in, or more than one wrestler still inside).
// - Lists of up to four slots, -1 ended: side_a and side_b (the two sides) and `none` (always empty: a draw
//   records it as both winners and losers).
// No Mercy: match_result (0x80117438), not paired by the group file (the callers in wm_frame.cpp name it).
// - Much smaller here: no guest-referee path, no `at_once`, no health / statistic / falls scores, no rule
//   0x80000; the time limit is always a draw (0x104800).
// The counting by match type:
// - types 0x10400: each legal man (role_flags 0x08) in play inside (place_action_flags 0x20 clear) to side_a, outside
//   to side_b; an outside one with entrant_flags 0x01 or in state 0xA9 (run-in) stops it (0).
// - type 0x100: the first such slot is side_a, the next side_b; the count of each that is outside; the slot's
//   total of landed moves is read (stats_landed_total) and dropped.
// - type 0x200: by the side bit (0x8014E19C by slot, against g_match_type) to side_a or side_b, counting the
//   outside ones; stats_landed_total again.
// Count-out (0x10000):
// - types 0x10000, then 0x400: nobody inside a draw (0x110800); one inside wins over side_b (0x110000); more
//   inside only side_b loses (0x10000, `none` as winners) and play goes on (0);
// - type 0x100: equal numbers outside a draw (0x120800, tallied), else the side with fewer outside wins
//   (0x110000, tallied);
// - type 0x200: both sides with someone outside a draw (0x120800); else side_a over side_b when side_a has
//   nobody outside, then side_b over side_a when side_b has nobody outside (both, when neither has: as the
//   asm does).
// Time limit (0x4000): a draw (0x104800, tallied).
s8 match_result(u32 code) {
    s8 side_a[4], side_b[4], none[4];  // the original's three stack lists (8 bytes apart)
    for (s16 i = 0; i < 4; i++) {
        side_a[i] = -1;
        side_b[i] = -1;
        none[i] = -1;
    }
    s16 count_a = 0;  // s1: side_a's count (inside under 0x10400; outside under 0x100 / 0x200)
    s16 count_b = 0;  // s2: side_b's count
    s16 fill_a = 0;   // s4: side_a's fill index under 0x200
    s16 fill_b = 0;   // s3: side_b's fill index under 0x200
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // not in the match (No Mercy's roster_id)
            continue;
        if (!(w->role_flags & role_flags::Legal))  // not a legal man
            continue;
        if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
            if (w->place_action_flags & place_action_flags::OnFloor) {  // outside the ring
                if (w->entrant_flags & entrant_flags::NextEntrantPending)
                    return 0;
                if (w->state == state::RunIn)
                    return 0;
                side_b[count_b] = (s8)i;
                count_b++;
            } else {
                side_a[count_a] = (s8)i;
                count_a++;
            }
        }
        if (g_match_type & match_type::Singles) {
            if (side_a[0] == -1) {
                side_a[0] = (s8)i;
                if (g_wrestlers[i].place_action_flags & place_action_flags::OnFloor)
                    count_a++;
            } else {
                side_b[0] = (s8)i;
                if (g_wrestlers[i].place_action_flags & place_action_flags::OnFloor)
                    count_b++;
            }
            stats_landed_total((s8)i);  // the slot's landed total; the result is not used
        }
        u32 type = g_match_type;
        if (type & match_type::Tag) {
            if (type & mem_u32(A_TEAM_A_TYPE_BITS + 4u * (u32)(s32)i)) {  // the slot's side bit (No Mercy 0x8014636C)
                side_a[fill_a] = (s8)i;
                fill_a++;
                if (g_wrestlers[i].place_action_flags & place_action_flags::OnFloor)
                    count_a++;
            } else {
                side_b[fill_b] = (s8)i;
                fill_b++;
                if (g_wrestlers[i].place_action_flags & place_action_flags::OnFloor)
                    count_b++;
            }
            stats_landed_total((s8)i);  // ? the result is not used
        }
    }
    if (code == result_cause::CountOut) {
        u32 type = g_match_type;
        if ((type & code) || (type & match_type::Elimination)) {
            if (count_a == 0) {
                match_record_fall(none, none, (result_cause::MatchOver | result_cause::CountOut | result_cause::Draw), 0);
                return 1;
            }
            if (count_a == 1) {
                match_record_fall(side_a, side_b, (result_cause::MatchOver | result_cause::CountOut), 0);
                return 1;
            }
            match_record_fall(none, side_b, code, 0);
            return 0;
        }
        if (type & match_type::Singles) {
            if (count_a == count_b)
                match_record_fall(none, none, (result_cause::MatchOver | result_cause::DoubleCountOut | result_cause::Draw), 1);
            else if (count_a < count_b)
                match_record_fall(side_a, side_b, (result_cause::MatchOver | result_cause::CountOut), 1);
            else
                match_record_fall(side_b, side_a, (result_cause::MatchOver | result_cause::CountOut), 1);
            return 1;
        }
        if (type & match_type::Tag) {
            if (count_a != 0 && count_b != 0) {
                match_record_fall(none, none, (result_cause::MatchOver | result_cause::DoubleCountOut | result_cause::Draw), 1);
                return 1;
            }
            if (count_a == 0)
                match_record_fall(side_a, side_b, (result_cause::MatchOver | result_cause::CountOut), 1);
            if (count_b != 0)
                return 1;
            match_record_fall(side_b, side_a, (result_cause::MatchOver | result_cause::CountOut), 1);
            return 1;
        }
    }
    if (code != result_cause::TimeUp)
        return 1;
    match_record_fall(none, none, (result_cause::MatchOver | result_cause::TimeUp | result_cause::Draw), 1);
    return 1;
}

// N64 0x8012B23C: tries to bring in a run-in wrestler at `slot` (2 or 3, from run_in_check).
// - It goes ahead when: the byte at 0x8016ED2A has no 0x40; the slot's +0x02 word is -1; its role_flags has 0x02;
//   the side's run-in bit (0x8014E2F0 by slot & 1) is set in A_RUNIN_FLAGS; and wrestler `slot & 1` is standing
//   (0x01) or down (0x34).
// - Then it clears run-in bits 0x30, takes the slot's roster entry into +0x02, marks the partner (entrant_flags 0x08)
//   and starts state 0xA9 (run in) at step 3.
// - Returns 1 when it did, otherwise 0.
// No Mercy: run_in_try (0x8011D5D0).
s32 run_in_try(s32 slot) {
    if (mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver)  // g_match_flags[1]: the match is over
        return 0;
    s32 slot_index = (s8)slot;
    if ((u32)slot_index >= 4) WM_UNDECOMPILED("run_in_try: slot out of range");  // the original does not check
    Wrestler *w = &g_wrestlers[slot_index];
    if (w->roster_id != -1)
        return 0;
    if (!(w->role_flags & role_flags::RunIn))
        return 0;
    s32 side = slot & 1;
    u16 runin_bits = mem_u16(A_RUNIN_FLAGS);
    if (!(mem_u16(0x8014E2F0 + 2u * (u32)side) & runin_bits))  // ? u16[2]: the run-in bit of each side
        return 0;
    Wrestler *partner = &g_wrestlers[side];
    s16 partner_state = partner->state;
    if (!(partner_state == state::Standing || partner_state == state::LyingDown))
        return 0;
    u16 roster_entry = mem_u16(A_SLOT_ROSTER + 2u * (u32)slot_index);
    mem_w16(A_RUNIN_FLAGS, (u16)(runin_bits & (u16)~(runin_flags::Side0Armed | runin_flags::Side1Armed)));
    w->roster_id = (s16)roster_entry;
    partner->entrant_flags |= entrant_flags::AllyRanIn;
    wrestler_set_state_now(w, state::RunIn);
    w->state_step = 3;
    return 1;
}

// N64 0x8013CA90: clears the frame bits (0x8016EA7C, No Mercy's g_frame_bits) and the replay record's
// position (0x80166CC2). No Mercy: match_buffers_reset (0x801308FC), which also sets the record's pointers.
// No Mercy: match_buffers_reset (0x801308FC).
void frame_bits_clear() {
    mem_w32(A_FRAME_BITS, 0);  // the frame bits
    mem_w16(A_REPLAY_POS, 0);  // the replay record's position (0..599)
}
}  // namespace wm2000
