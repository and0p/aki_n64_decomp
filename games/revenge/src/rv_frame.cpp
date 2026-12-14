// rv_frame.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_frame.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800B7CF4: the match's frame, by the match phase (s8 at 0x800EB465, No Mercy's g_match_phase).
// No Mercy: match_tick (0x80114514). Same five phases, but:
// - No objects_probe_points first.
// - Phase 0 always does the full set-up (no area change: clears the phase timers, the no-results
//   word, the fall count and the run-in flags, the clocks, the referee and count-out counts, the
//   weapons) and runs wrestlers_update_all.
// - Phase 1 is a 31-frame wait (0x800EB460) that ends with match flag 0x800FADCE 0x01 and
//   hud_count_show_n(9), with no visibility / bounds steps.
// - Phase 2 calls run_in_check instead of run_in_check and adds one to the phase for every check
//   that returns true (referee_count_tick, match_clock_tick, countout_tick and three match_end), not
//   just one on the first.
// - Phase 3 always sets match flag 0x40 and zeroes the timer (no TimeUp case).
// - Phase 4 has no TimeUp / demo / replay-request branches: the results screen at frame 90, held at
//   91 until a pad presses 0xD000, then the results copy, which has bytes from +0x34C.. instead of
//   the region floats.
// What it does:
// - Phase 0: set-up, then phase 1.
// - Phase 1: 31 frames of play, then the bell (0x800FADCE 0x01) and the count HUD 9.
// - Phase 2: play: under frame bit 0x02 (replaying) only the recorded frame; else entrants, the
//   wrestlers, then each end check that fires moves the phase on.
// - Phase 3: the fall: match over (0x800FADCF 0x40), match_events' slot, the timer at 0.
// - Phase 4: the end: the camera request for the event slot under 0x800FADCF 0x20, the wrestlers
//   (or the replay), the results screen at 90, a button from 91 ends it; at the end flag 0x80 and,
//   unless 0x800EB472 says not to, each slot's results bytes at 0x8007E288.
void match_tick() {
    // 0x800EB465: s8 match phase (No Mercy's g_match_phase); read with lb, the switch is unsigned.
    s8 phase = mem_s8(A_MATCH_PHASE);
    if ((u32)(s32)phase >= 5)
        return;
    switch (phase) {
    case match_phase::Setup:
        match_tick_stub();
        mem_w8(A_UPDATE_FIRST_SLOT, 0);
        mem_w16(A_FALL_COUNT, 0);
        mem_w16(0x800EB460, 0);  // phase 1's frame count
        mem_w16(A_NO_RESULTS, 0);  // no-results word (No Mercy's A_NO_RESULTS)
        mem_w16(A_RUNIN_FLAGS, 0);
        match_buffers_reset();  // clears the frame bits 0x800FABD8 and 0x800F97D2 (not a clock)
        clock_set(A_MATCH_MINUTES, 0, 0);
        clock_set(A_RUN_CLOCK, 0, 0);  // the run clock (No Mercy's g_run_clock)
        pin_counts_reset();
        countout_reset();
        objects_match_init();
        match_init_wrestlers();
        wrestlers_update_all();
        mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        return;
    case match_phase::OpeningWait: {
        wrestlers_update_all();
        u16 frames = (u16)(mem_u16(0x800EB460) + 1);
        mem_w16(0x800EB460, frames);
        if ((s16)frames < 31)
            return;
        // 0x800FADCE: match flags byte 0 (No Mercy's g_match_flags[0]); 0x01 the bell.
        mem_w8(A_MATCH_FLAGS, (u8)(mem_u8(A_MATCH_FLAGS) | match_flags0::BellRung));
        hud_count_show_n(hud_caption::Start);
        mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        return;
    }
    case match_phase::Play:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x02 replaying.
        if (mem_u32(A_FRAME_BITS) & frame_bits::Replaying) {
            match_frame_extras();
            return;
        }
        run_in_check();
        wrestlers_update_all();
        if (referee_count_tick())
            mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        if (match_clock_tick())
            mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        if (countout_tick())
            mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        if (match_end(0, flags_lo::Tko))
            mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        if (match_end(0, flags_lo::Submitted))
            mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        if (match_end(0, flags_lo::OverTheTop))
            mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        return;
    case match_phase::Events:
        // 0x800FADCF: match flags byte 1 (No Mercy's g_match_flags[1]); 0x40 match over.
        mem_w8(0x800FADCF, (u8)(mem_u8(0x800FADCF) | match_flags1::MatchOver));
        mem_w8(0x800EB464, (u8)match_events());  // the event slot (No Mercy's A_EVENT_SLOT)
        wrestlers_update_all();
        mem_w16(0x800EB462, 0);  // the end timer (No Mercy's g_phase_timer)
        mem_w8(A_MATCH_PHASE, (u8)(mem_u8(A_MATCH_PHASE) + 1));
        return;
    case match_phase::End: {
        if (mem_u8(0x800FADCF) & match_flags1::PostMatchPose)  // post-match pose
            // The camera request of the event slot: u16 table 0x800E3970 (No Mercy's A_CAM_REQUEST_SLOT_HI).
            mem_w16(A_CAM_REQUEST, (u16)(mem_u16(A_CAM_REQUEST_SLOT_HI + 2 * (s32)mem_s8(0x800EB464)) | 0x20));
        if (mem_u32(A_FRAME_BITS) & frame_bits::Replaying)
            match_frame_extras();
        else
            wrestlers_update_all();
        u16 timer = (u16)(mem_u16(0x800EB462) + 1);
        mem_w16(0x800EB462, timer);
        if ((s16)timer == 90)
            results_screen(mem_s16(A_HEALTH_GAP));  // with the health gap match_record_fall leaves
        if (mem_s16(0x800EB462) >= 91) {
            mem_w16(0x800EB462, 91);
            // The four pads, 12 bytes each from 0x8006E178; +6 the buttons pressed (A / B / Start: 0xD000).
            for (s16 k = 0; k < 4; k++) {
                if (mem_u16(A_PAD_PRESSED + 12 * (s32)k) & (btn::A | btn::B | btn::Start))
                    mem_w16(0x800EB462, 30000);
            }
        }
        if (mem_s16(0x800EB462) < 30000)
            return;
        mem_w8(0x800FADCF, (u8)(mem_u8(0x800FADCF) | match_flags1::Ended));  // ended
        if (mem_s16(A_NO_RESULTS) != 0)
            return;
        // Each slot's result bytes, 8 per slot at 0x8007E288 (No Mercy's A_SLOT_CONDITION).
        for (s16 k = 0; k < 4; k++) {
            Wrestler *w = &g_wrestlers[k];
            u32 rec = A_SLOT_CONDITION + 8 * (u32)(s32)k;
            mem_w8(rec + 0, (u8)(u16)w->health);
            mem_w8(rec + 1, (u8)w->region[0]);
            mem_w8(rec + 4, (u8)w->region[1]);
            mem_w8(rec + 2, (u8)w->region[2]);
            mem_w8(rec + 3, (u8)w->region[3]);
            mem_w8(rec + 5, (u8)w->region[4]);
            u8 slot_byte = mem_u8(A_WEAKEST_REGION + (u32)(s32)k);  // ? a byte per slot at 0x800FADB9
            mem_w8(rec + 6, 0);
            mem_w8(rec + 7, slot_byte);
            if (w->flags_hi & flags_hi::AltLook)
                mem_w8(rec + 6, 2);
            if (g_wrestlers[k].flags_hi & flags_hi::Bled)
                mem_w8(rec + 6, (u8)(mem_u8(rec + 6) | 0x1));
        }
        return;
    }
    }
}

// N64 0x800B8484: decides the result for a cause code: a count-out (0x10000) or the time limit
// (0x4000), and records it (match_record_fall). Returns 1 when the decision is recorded, 0 when play
// goes on. Lists (s8[4], -1 ended): `a` (sp+0x10), `b` (sp+0x18), `none` (sp+0x20, never filled: a
// draw), `a_out` / `b_out` (sp+0x28 / sp+0x30: the legal men outside, filled but never passed on).
// No Mercy: match_result (0x80117438). Rewritten around Revenge's match types (the high half of
// g_match_type):
// - No guest referee call.
// - The side score is health + spirit (averaged per wrestler in teams) where No Mercy sums health, a
//   statistic and falls.
// - No rule 0x80000 / falls branch.
// - In type 0x0400 (battle royal) the legal men are split by flags_lo 0x100 into b (0x100 set) and a;
//   a man in state 143 (0x8F, next entrant) or with byte +0x36E == 2 stops the decision (0) whatever
//   the caller; the battle royal count-out plays sound 2 and records each wrestler of b in the tallies
//   before the fall.
// - Codes differ: count-out draws 0x120800 / 0x100800, decisions 0x120400 / 0x110000 / 0x100000,
//   time limit 0x104800 (draw) / 0x104400 (decision, type 0x0800 within 0x0C00).
// What it does:
// - The legal men in play (+0x02 != -1, flags_lo 0x200), per match type:
//   0x0400 (battle royal): flags_lo 0x100 to b, else a; state 143 / +0x36E == 2 returns 0.
//   0x0100 (singles): the first to a, the second to b, each with health + spirit; flags_lo 0x100
//     counts into a's / b's count (n_a / n_b, shared with the battle royal lists' fill).
//   0x0200 (teams): by the side bits of the u16 table 0x800E397C, summed health + spirit; with
//     flags_lo 0x100 also to a_out / b_out and n_a / n_b.
// - Teams: the sums become averages (the original traps on a side of nobody).
// - Count-out (0x10000): battle royal: sound 2, the tallies, then nobody in a a draw (0x110800 with the
//   code), one a win of a over b (0x110000), more only b loses (play goes on: 0). Singles: equal
//   numbers outside under type 0x0800 the higher score wins (chance_check(500) on a tie), otherwise a
//   draw; fewer outside wins. Teams: both sides outside as singles' tie; else the side with nobody
//   outside wins (both recorded when neither has).
// - Time limit (0x4000): type 0x0800 (of 0x0C00) the higher score wins, a tie chance_check(500);
//   otherwise a draw.
s32 match_result(u32 code) {
    s8 a[4], b[4], none[4], a_out[4], b_out[4];
    (void)a_out;  // written as the original writes its stack lists; nothing here reads them back
    (void)b_out;
    for (s16 i = 0; i < 4; i++) {
        a[i] = -1;
        b[i] = -1;
        none[i] = -1;
        a_out[i] = -1;
        b_out[i] = -1;
    }
    s32 score_a = 0, score_b = 0;  // health + spirit sums, used as s16
    s16 n_a = 0, n_b = 0;          // s2 / t0: the battle royal fill, the outside counts
    s16 fill_a = 0, fill_b = 0;    // t5 / t6: the team lists' fill
    // lhu 0x8007E280: the high half of the match type word.
    u16 type = (u16)(g_match_type >> 16);
    for (s16 slot = 0; slot < 4; slot++) {
        Wrestler *w = &g_wrestlers[slot];
        if (w->roster_id == -1)  // no wrestler in this slot
            continue;
        if (!(w->flags_lo & flags_lo::Legal))  // not a legal man
            continue;
        if (type & (match_type::Elimination >> 16)) {  // battle royal
            if (w->flags_lo & flags_lo::OnFloor) {
                if (w->state == state::RunIn)  // 0x8F: bringing the next entrant in
                    return 0;
                b[n_b++] = (s8)slot;
            } else {
                if (w->anim_player[6] == 2)  // ? byte +0x36E, read as a u8
                    return 0;
                a[n_a++] = (s8)slot;
            }
        }
        if (type & (match_type::Singles >> 16)) {  // singles
            if (a[0] == -1) {
                a[0] = (s8)slot;
                score_a = (u16)w->health + (u16)w->spirit;
                if (w->flags_lo & flags_lo::OnFloor)
                    n_a++;
            } else {
                b[0] = (s8)slot;
                score_b = (u16)w->health + (u16)w->spirit;
                if (w->flags_lo & flags_lo::OnFloor)
                    n_b++;
            }
        }
        if (type & (match_type::Tag >> 16)) {  // teams
            if (mem_u16(A_TEAM_A_TYPE_BITS + 2 * (s32)slot) & type) {
                a[fill_a] = (s8)slot;
                score_a += (u16)w->health + (u16)w->spirit;
                fill_a++;
                if ((w->flags_lo & flags_lo::Legal) && (w->flags_lo & flags_lo::OnFloor))
                    a_out[n_a++] = (s8)slot;
            } else {
                b[fill_b] = (s8)slot;
                score_b += (u16)w->health + (u16)w->spirit;
                fill_b++;
                if ((w->flags_lo & flags_lo::Legal) && (w->flags_lo & flags_lo::OnFloor))
                    b_out[n_b++] = (s8)slot;
            }
        }
    }
    if (type & (match_type::Tag >> 16)) {
        // A side with no legal men divides by zero: the original traps (break 7), as RV_DIV does.
        score_a = RV_DIV((s16)score_a, fill_a);
        score_b = RV_DIV((s16)score_b, fill_b);
    }

    // The decision / draw codes below (0x120400, 0x120800, 0x110000, 0x104800, 0x104400) by name.
    const u32 dco_decision = result_cause::MatchOver | result_cause::DoubleCountOut | result_cause::Decision;
    const u32 dco_draw = result_cause::MatchOver | result_cause::DoubleCountOut | result_cause::Draw;
    const u32 co_win = result_cause::MatchOver | result_cause::CountOut;
    if (code == result_cause::CountOut) {  // count-out
        if (type & (match_type::Elimination >> 16)) {
            host_sfx_slot(0, 2);
            for (s16 i = 0; i < 4 && b[i] != -1; i++) {
                if ((u32)(s32)b[i] >= 4) RV_UNDECOMPILED("match_result: list slot out of range");  // the original does not check
                // ? only bytes 0-1 / 0-2 of these are written; the rest is whatever is on the stack.
                s8 winners[4], losers[4];
                winners[0] = g_wrestlers[b[i]].pair_other;
                winners[1] = -1;
                losers[0] = b[i];
                losers[1] = -1;
                losers[2] = -1;
                result_stats_record(winners, losers, result_cause::CountOut);
            }
            if (n_a == 0) {
                match_record_fall(none, none, code | (result_cause::MatchOver | result_cause::Draw), 0);
                return 1;
            }
            if (n_a == 1) {
                match_record_fall(a, b, code | result_cause::MatchOver, 0);
                return 1;
            }
            match_record_fall(none, b, code, 0);
            return 0;
        }
        if (type & (match_type::Singles >> 16)) {
            if (n_a == n_b) {
                if (type & (match_type::TimeLimitDecision >> 16)) {
                    if ((s16)score_b < (s16)score_a)
                        match_record_fall(a, b, dco_decision, 1);
                    else if ((s16)score_a != (s16)score_b)
                        match_record_fall(b, a, dco_decision, 1);
                    else if (chance_check(500))
                        match_record_fall(a, b, dco_decision, 1);
                    else
                        match_record_fall(b, a, dco_decision, 1);
                } else {
                    match_record_fall(none, none, dco_draw, 1);
                }
            } else if (n_a < n_b) {
                match_record_fall(a, b, co_win, 1);
            } else {
                match_record_fall(b, a, co_win, 1);
            }
            return 1;
        }
        if (!(type & (u16)(match_type::Tag >> 16)))  // (u16): keeps the int type (register order)
            return 1;
        if (n_a != 0 && n_b != 0) {
            if (type & (match_type::TimeLimitDecision >> 16)) {
                if ((s16)score_b < (s16)score_a)
                    match_record_fall(a, b, dco_decision, 1);
                else if ((s16)score_a != (s16)score_b)
                    match_record_fall(b, a, dco_decision, 1);
                else if (chance_check(500))
                    match_record_fall(a, b, dco_decision, 1);
                else
                    match_record_fall(b, a, dco_decision, 1);
            } else {
                match_record_fall(none, none, dco_draw, 1);
            }
            return 1;
        }
        if (n_a == 0)
            match_record_fall(a, b, co_win, 1);
        if (n_b != 0)
            return 1;
        match_record_fall(b, a, co_win, 1);
        return 1;
    }
    if (code != result_cause::TimeUp)
        return 1;

    // The time limit.
    const u32 time_decision = result_cause::MatchOver | result_cause::TimeUp | result_cause::Decision;
    if ((type & ((match_type::Elimination | match_type::TimeLimitDecision) >> 16)) != (match_type::TimeLimitDecision >> 16)) {
        match_record_fall(none, none, result_cause::MatchOver | result_cause::TimeUp | result_cause::Draw, 1);
        return 1;
    }
    if ((s16)score_b < (s16)score_a)
        match_record_fall(a, b, time_decision, 1);
    else if ((s16)score_a != (s16)score_b)
        match_record_fall(b, a, code | (result_cause::MatchOver | result_cause::Decision), 1);
    else if (chance_check(500))
        match_record_fall(a, b, time_decision, 1);
    else
        match_record_fall(b, a, code | (result_cause::MatchOver | result_cause::Decision), 1);
    return 1;
}

// N64 0x800B8D8C: the referee's pin count; returns 1 when the third count ends the match.
// No Mercy: referee_count_tick (0x801163C4).
// - No guest referee.
// - The count is an s16 clock per slot, shown count 0x800EB46E an s8.
// - Three counts record the fall here (pinfall 0x2000, with 0x100000 when wrestler_out_ends_match
//   says the fall ends the match, then match_end_start) instead of setting end_flags.
// - The near-fall sounds are -1 and -1 (No Mercy 73 and -1).
// - The search skips empty slots and is gated by the count-out count instead of a counting flag.
// - Returns a value.
// What it does:
// - Without a pinned slot: while the count-out count 0x800FACE8 is at its start value, the first
//   legal slot with flags_lo 0x400 becomes the pinned one.
// - With a pinned slot (A_PIN_SLOT), while it has flags_lo 0x400: its pin clock (s16 minutes /
//   seconds / frames at 0x800FAF60 + 6 x slot) runs at 30 a second and each new second shows the
//   count (and, under 50 health, a sound from the s16 table 0x800E3992); the third records the
//   pinfall.
// - When the pin is broken: a near fall (2 counts, 20+ frames) shows the referee HUD and, under 50
//   health, sound -1 twice; then the count resets.
u8 referee_count_tick() {
    s8 pin_slot = mem_s8(A_PIN_SLOT);
    if (pin_slot == -1) {
        // No count-out under way: the count-out count (0x800FACE8) still at the option's start
        // value (s8 table 0x800E3978 by the count-out option 0x8007EF2C).
        if (mem_s8(A_COUNTOUT_LEFT) != mem_s8(A_COUNTOUT_COUNTS + (s32)mem_s8(A_COUNTOUT_OPTION)))
            return 0;
        for (s16 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->roster_id == -1)  // no wrestler in this slot
                continue;
            if (w->flags_lo & flags_lo::PinCount) {  // being pinned
                mem_w8(A_PIN_SLOT, (u8)i);
                return 0;
            }
        }
        return 0;
    }
    if ((u32)(s32)pin_slot >= 4) RV_UNDECOMPILED("referee_count_tick: pin slot out of range");  // the original does not check
    // 0x800FAF60: the pin clocks, s16 minutes / seconds (the count) / frames, 6 bytes per slot.
    if (g_wrestlers[pin_slot].flags_lo & flags_lo::PinCount) {
        clock_tick(A_PIN_COUNTS + 6 * (s32)pin_slot, 30);
        s16 count = mem_s16(0x800FAF62 + 6 * (s32)mem_s8(A_PIN_SLOT));
        if (mem_s8(A_PIN_SHOWN) == count)  // the count shown (No Mercy's A_PIN_SHOWN)
            return 0;
        mem_w8(A_PIN_SHOWN, (u8)count);
        hud_count_show((s8)count);
        s8 slot = mem_s8(A_PIN_SLOT);
        if (g_wrestlers[slot].health < 50)
            host_sfx_slot(slot, mem_s16(0x800E3992 + 2 * (s32)mem_s8(A_PIN_SHOWN)));
        if (mem_s8(A_PIN_SHOWN) != 3)
            return 0;
        slot = mem_s8(A_PIN_SLOT);
        // ? only bytes 0-1 / 0-2 of these are written; the rest is whatever is on the stack.
        s8 winners[4], losers[4];
        winners[0] = g_wrestlers[slot].pair_other;
        winners[1] = -1;
        losers[0] = slot;
        losers[1] = -1;
        losers[2] = -1;
        u8 ended;
        if (wrestler_out_ends_match(slot)) {  // the fall ends the match
            match_record_fall(winners, losers, result_cause::MatchOver | result_cause::Pinfall, 1);
            match_end_start(winners[0], losers[0], result_cause::Pinfall);
            ended = 1;
        } else {
            match_record_fall(winners, losers, result_cause::Pinfall, 1);
            ended = 0;
        }
        clock_set(A_PIN_COUNTS + 6 * (s32)mem_s8(A_PIN_SLOT), 0, 0);
        mem_w8(A_PIN_SHOWN, 0);
        mem_w8(A_PIN_SLOT, 0xFF);
        return ended;
    }
    // The pin is broken.
    hud_count_hide();
    u32 clock = A_PIN_COUNTS + 6 * (s32)mem_s8(A_PIN_SLOT);
    if (mem_s16(clock + 2) == 2 && mem_s16(clock + 4) >= 20) {  // a near fall
        hud_near_fall_message();
        s8 slot = mem_s8(A_PIN_SLOT);
        if (g_wrestlers[slot].health < 50) {
            host_sfx_slot(slot, -1);
            host_sfx_slot(mem_s8(A_PIN_SLOT), -1);
        }
    }
    clock_set(A_PIN_COUNTS + 6 * (s32)mem_s8(A_PIN_SLOT), 0, 0);
    mem_w8(A_PIN_SHOWN, 0);
    mem_w8(A_PIN_SLOT, 0xFF);
    return 0;
}

// N64 0x800B93B0: ticks the match clock (s16 minutes / seconds / frames at A_MATCH_MINUTES) and the
// run clock (0x800F9B58) at 30 a second and draws one; returns non-zero when play ends.
// No Mercy: match_clock_tick (0x80116AC4).
// - The clocks are s16 and tick unconditionally (clock_tick's result unused).
// - No damage_history_tick.
// - The run-in roll comes after the time-limit part, only at seconds 0 frame 0, with no run-in rule
//   test, and the once-only roll (type 0x1000) sets 0x100 even when the chance fails.
// - The match clock caps at 1000 minutes (No Mercy 10000).
// - No countdown display, no demo / TimeUp flag and no sound before the time-limit decision.
// What it does:
// - Without a time limit (option 0x8007E2BA 0): the match clock stops at 1000 minutes and the run
//   clock wraps at 60 minutes, and the HUD shows the run clock.
// - With one: the HUD shows the match clock and at the limit (s8 table 0x800E399C) match_result
//   decides by time (0x4000) and its result is returned.
// - Otherwise at each whole minute from 10 the run-in roll: type 0x1000 once (a chance_check(250),
//   then run-in flag 0x100), others chance_check(500) every minute; a hit sets run-in flags 0x30.
u8 match_clock_tick() {
    clock_tick(A_MATCH_MINUTES, 30);
    clock_tick(A_RUN_CLOCK, 30);
    s8 limit = mem_s8(0x8007E2BA);  // the time-limit option (No Mercy's A_TIME_LIMIT)
    if (limit == time_limit::None) {
        if (mem_s16(A_MATCH_MINUTES) == 1000)
            clock_set(A_MATCH_MINUTES, 1000, 0);
        if (mem_s16(A_RUN_CLOCK) == 60)
            clock_set(A_RUN_CLOCK, 0, 0);
        hud_clock_draw(mem_s16(0x800F9B5A), mem_s16(A_RUN_CLOCK));
    } else {
        hud_clock_draw(mem_s16(A_MATCH_MINUTES + 2), mem_s16(A_MATCH_MINUTES));
        // The limit in minutes: s8 table 0x800E399C by option (No Mercy's A_TIME_LIMITS).
        if (mem_s16(A_MATCH_MINUTES) == mem_s8(0x800E399C + (s32)mem_s8(0x8007E2BA)))
            return (u8)(s8)match_result(result_cause::TimeUp);
    }
    if (mem_s16(A_MATCH_MINUTES + 2) != 0)  // seconds
        return 0;
    if (mem_s16(A_MATCH_MINUTES + 4) != 0)  // frames
        return 0;
    if (mem_s16(A_MATCH_MINUTES) < 10)
        return 0;
    // lhu 0x8007E280: the high half of the match type word.
    if ((u16)(g_match_type >> 16) & (match_type::Championship >> 16)) {
        if (mem_u16(A_RUNIN_FLAGS) & runin_flags::ClockRolled)  // already rolled
            return 0;
        if (chance_check(250))
            mem_w16(A_RUNIN_FLAGS, (u16)(mem_u16(A_RUNIN_FLAGS) | (runin_flags::Side0Armed | runin_flags::Side1Armed)));
        mem_w16(A_RUNIN_FLAGS, (u16)(mem_u16(A_RUNIN_FLAGS) | runin_flags::ClockRolled));
        return 0;
    }
    if (!chance_check(500))
        return 0;
    mem_w16(A_RUNIN_FLAGS, (u16)(mem_u16(A_RUNIN_FLAGS) | (runin_flags::Side0Armed | runin_flags::Side1Armed)));
    return 0;
}

// N64 0x800B9730: records a fall.
// No Mercy: match_record_fall (0x80118A20).
// - Lists are s8 (No Mercy s32); at most two winners.
// - No fall times per loser; the stored move is +0x44 for any code.
// - No elimination / survival masks, CPU control or DQ copy; the next entrant (br_next_entrant)
//   replaces elimination_record; no ally run-in bits.
// - The gap is s16; the 0x8007E2B4 byte is new.
// In order:
// - the tallies (result_stats_record) when `record_stats`;
// - the fall count to 0, the fall's clock (0x8007E8D8 / 0x8007E8DA) and the first loser's +0x44
//   (0x8007E8DC, -1 without a loser);
// - the cause word A_RESULT_CAUSE (code; in team matches (type 0x0200) with a winner and a loser,
//   + 0x100 when the first winner has flags_hi 0x02, else + 0x200) and the first winner 0x800FABDC;
// - flags_lo 0x4000 cleared on everyone, then on up to two winners: their bits (u16 table
//   0x800E3984) in the cause, flags_lo 0x4000, their health summed;
// - on up to three losers: their bits (0x800E398C), flags_lo 0x8000, then br_next_entrant: with
//   none left flags_lo 0x200 (legal) cleared, else in a battle royal (0x0400) flags_lo 0x10; health
//   summed;
// - the cause into the per-fall table (0x8007E8E0, 12 bytes apart) at the fall count, which was
//   zeroed above (nothing between writes it), so always entry 0; nullsub_5; the health gap (average winner minus
//   average loser, floored at 0, x 100 / 255) at 0x800EB470;
// - a match-ending code (0x100000) with a pin, submission or TKO (0xB000) bit: 0x8007E2B4 from the
//   byte table 0x800E39A4 when the first winner has flags_hi 0x40000000, else 0;
// - the fall count + 1 (so always 1 after this) and the HUD message.
void match_record_fall(s8 *winners, s8 *losers, u32 code, u8 record_stats) {
    if (record_stats)
        result_stats_record(winners, losers, code);
    u16 minutes = mem_u16(A_MATCH_MINUTES);
    u16 seconds = mem_u16(A_MATCH_MINUTES + 2);
    mem_w16(A_FALL_COUNT, 0);
    mem_w16(0x8007E8D8, minutes);
    mem_w16(0x8007E8DA, seconds);
    u16 fall_move;
    if (losers[0] == -1) {
        fall_move = 0xFFFF;
    } else {
        if ((u32)(s32)losers[0] >= 4) RV_UNDECOMPILED("match_record_fall: loser slot out of range");  // the original does not check
        fall_move = (u16)g_wrestlers[losers[0]].move_link;
    }
    mem_w16(0x8007E8DC, fall_move);
    u8 first_winner = (u8)winners[0];
    mem_w32(A_RESULT_CAUSE, code);
    mem_w8(A_FALL_WINNER, first_winner);
    if ((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) {  // teams (lhu: the high half of the match type)
        if (winners[0] != -1 && losers[0] != -1) {
            if ((u32)(s32)winners[0] >= 4) RV_UNDECOMPILED("match_record_fall: winner slot out of range");  // the original does not check
            if (g_wrestlers[winners[0]].flags_hi & flags_hi::TeamA)
                mem_w32(A_RESULT_CAUSE, code | result_cause::TeamAWon);
            else
                mem_w32(A_RESULT_CAUSE, code | result_cause::TeamBWon);
        }
    }
    for (s32 i = 0; i < 4; i++)
        g_wrestlers[i].flags_lo &= ~(u32)flags_lo::WonFall;  // 64-bit and: hi & -1, lo & ~0x4000
    s32 n_win = 0, sum_win = 0;
    s8 *entry = winners;
    for (s16 k = 0; k < 2; k++) {
        if (*entry == -1)
            continue;
        if ((u32)(s32)*entry >= 4) RV_UNDECOMPILED("match_record_fall: winner slot out of range");  // the original does not check
        s8 slot = *entry;
        mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | mem_u16(A_WIN_BITS + 2 * (s32)slot));
        g_wrestlers[slot].flags_lo |= flags_lo::WonFall;  // won the fall
        sum_win += (u16)g_wrestlers[slot].health;
        n_win++;
        entry++;
    }
    if ((s16)n_win != 0)
        sum_win = RV_DIV((s16)sum_win, (s16)n_win);
    s32 n_lose = 0, sum_lose = 0;
    entry = losers;
    for (s16 k = 0; k < 3; k++) {
        if (*entry == -1)
            continue;
        if ((u32)(s32)*entry >= 4) RV_UNDECOMPILED("match_record_fall: loser slot out of range");  // the original does not check
        s8 slot = *entry;
        mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | mem_u16(A_LOSE_BITS + 2 * (s32)slot));
        g_wrestlers[slot].flags_lo |= flags_lo::Out;  // lost the fall
        if (!br_next_entrant(slot))
            g_wrestlers[slot].flags_lo &= ~(u32)flags_lo::Legal;  // no longer legal
        else if ((u16)(g_match_type >> 16) & (match_type::Elimination >> 16))  // battle royal
            g_wrestlers[slot].flags_lo |= flags_lo::NextEntrantPending;  // the next entrant comes in
        sum_lose += (u16)g_wrestlers[slot].health;
        n_lose++;
        entry++;
    }
    if ((s16)n_lose != 0)
        sum_lose = RV_DIV((s16)sum_lose, (s16)n_lose);
    // A_FALL_COUNT is 0 here (zeroed above; result_stats_record ran before, br_next_entrant does not
    // write it), so this is always entry 0; kept as the original indexes it.
    mem_w32(0x8007E8E0 + 12 * (s32)mem_s16(A_FALL_COUNT), mem_u32(A_RESULT_CAUSE));
    nullsub_5();
    // The health gap, s16 at 0x800EB470 (No Mercy's A_HEALTH_GAP, s32 there).
    s32 gap = sum_win - sum_lose;
    mem_w16(A_HEALTH_GAP, (u16)gap);
    if ((s16)gap < 0)
        mem_w16(A_HEALTH_GAP, 0);
    mem_w16(A_HEALTH_GAP, (u16)(s32)((f64)mem_s16(A_HEALTH_GAP) * 0.39215686274509803));
    if (code & result_cause::MatchOver) {  // ends the match
        mem_w8(0x8007E2B4, 0);
        if (code & (result_cause::Pinfall | result_cause::Submission | result_cause::Tko)) {  // pin, submission, TKO
            s8 slot = mem_s8(A_FALL_WINNER);
            if ((u32)(s32)slot >= 4) RV_UNDECOMPILED("match_record_fall: winner slot out of range");  // the original does not check
            if (g_wrestlers[slot].flags_hi & flags_hi::FavouriteMove)
                mem_w8(0x8007E2B4, mem_u8(0x800E39A4 + (s32)slot));
        }
    }
    u32 cause = mem_u32(A_RESULT_CAUSE);
    mem_w16(A_FALL_COUNT, (u16)(mem_u16(A_FALL_COUNT) + 1));
    hud_result_message(cause);
}

// N64 0x800B9D60: the per-wrestler tallies of a fall (0x8007E850, 24 bytes a slot) in battle royals
// (match type 0x400); nothing otherwise. Returns -1 on every path.
// No Mercy: result_stats_record (0x80119328). The lists are bytes (s8, -1 ends them), not s32; the
// tallies are 24 bytes a slot, not 28; the column bit is flags_lo 0x4 (CPU-controlled), the "out of the
// fall" bit flags_lo 0x8000 (lost the fall); the losers are counted before the match type is tested.
// - Each tally has two columns, by flags_lo 0x4 (A) or not (B).
// - A winner that has not lost a fall gets a win (+0x02 / +0x16).
// - Then, by the result, the number of losers is added to its pins (0x2000: +0x10 / +0x0C),
//   submissions (0x1000: +0x11 / +0x0D), 0x8000 (+0x12 / +0x0E) or count-outs (0x10000: +0x13 / +0x0F;
//   and when the winner has lost a fall too, +0x15 / +0x14).
// - A winner that has not lost a fall also counts each loser by slot (+0x08.. / +0x04.. + slot, slots
//   0-3 only).
// - Each loser gets a loss (+0x03 / +0x17).
s32 result_stats_record(const s8 *winners, const s8 *losers, u32 code) {
    s32 n_losers = 0;
    if (losers[0] != -1) {
        do {
            n_losers++;
        } while (losers[(s8)n_losers] != -1);
    }
    if (!(g_match_type & match_type::Elimination))  // lhu of the upper half: type 0x400, battle royal
        return -1;
    auto bump = [](u32 addr, s32 n) { mem_w8(addr, (u8)(mem_u8(addr) + n)); };
    for (const s8 *winner = winners; *winner != -1; winner++) {
        s8 slot = *winner;
        if ((u32)slot >= 4)
            RV_UNDECOMPILED("winner slot out of range: the original does not check");
        Wrestler *w = &g_wrestlers[slot];
        u32 tally = A_FALL_TALLIES + 24u * (u32)slot;  // fall tallies (No Mercy's A_FALL_TALLIES)
        if (!(w->flags_lo & flags_lo::Out))  // not lost a fall
            bump(tally + ((w->flags_lo & flags_lo::CpuControlled) ? 0x02u : 0x16u), 1);
        if (code & result_cause::Pinfall) {  // pin
            bump(tally + ((w->flags_lo & flags_lo::CpuControlled) ? 0x10u : 0x0Cu), n_losers);
        } else if (code & result_cause::Submission) {  // submission
            bump(tally + ((w->flags_lo & flags_lo::CpuControlled) ? 0x11u : 0x0Du), n_losers);
        } else if (code & result_cause::Tko) {  // TKO
            bump(tally + ((w->flags_lo & flags_lo::CpuControlled) ? 0x12u : 0x0Eu), n_losers);
        } else if (code & result_cause::CountOut) {  // count-out
            if (w->flags_lo & flags_lo::CpuControlled) {
                bump(tally + 0x13, n_losers);
                if (w->flags_lo & flags_lo::Out)
                    bump(tally + 0x15, n_losers);
            } else {
                bump(tally + 0x0F, n_losers);
                if (w->flags_lo & flags_lo::Out)
                    bump(tally + 0x14, n_losers);
            }
        }
        if (w->flags_lo & flags_lo::Out)
            continue;
        u32 by_slot = tally + ((w->flags_lo & flags_lo::CpuControlled) ? 0x08u : 0x04u);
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
            RV_UNDECOMPILED("loser slot out of range: the original does not check");
        const Wrestler *loser_wrestler = &g_wrestlers[slot];
        bump(A_FALL_TALLIES + 24u * (u32)slot + ((loser_wrestler->flags_lo & flags_lo::CpuControlled) ? 0x03u : 0x17u), 1);
    }
    return -1;
}

// N64 0x800BAC30: sets the four wrestlers up when a match starts: each reset with its roster word,
// its CPU / team bits from the match type, its start spot, opponent and partner by match type
// (singles 0x100, tag 0x200, battle royal 0x400), facing, the run-ins held back, the pad map, the
// battle royal entrant counters and the fall tallies.
// No Mercy: match_init_wrestlers (0x80115000).
// - No area-change branch (No Mercy's backstage doors); no move_metrics_measure loop; no guest
//   referee or triple threat branches; no demo branch.
// - Start spots come from tables instead of wrestler_start_place.
// - A legal man gets weapon_give(w, 6) where No Mercy resets the pin count.
// - A run-in only loses its roster word, partner and model (no ally id, run-in flags).
// - The pads are s16 and are set to the slot (singles / battle royal) or decremented (tag).
// - The battle royal sets three entrant counters; the tallies get no team word.
// What it does:
// - Per slot: wrestler_reset (No Mercy's wrestler_reset) with the roster word, flags_lo 0x4 / flags_hi
//   0x2 by the type tables 0x800E39A8 / 0x800E397C, flags_hi 0x40000 / 0x4 by the per-slot byte
//   0x8007E28E.
// - Singles: a run-in (lo 0x2) waits on the floor at z 1496, a ringside ally (lo 0x1) on the floor at
//   its table spot, the others legal in the ring.
// - Battle royal: everyone legal in the ring, opponent slot ^ 3.
// - Tag: partner slot ^ 1, spots by the tag rule (rules 0x40) or the apron (odd slots); a handicap
//   (slot 3 empty) puts slot 2 alone; CPU control for a teammate sharing a pad.
// - Each legal man: weapon_pick_type(w, 6).
// - Facing: apron wrestlers by the side table 0x800E3CA0, the others toward their opponent.
void match_init_wrestlers() {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        wrestler_reset((s8)i, mem_s16(A_SLOT_ROSTER + 2u * (u32)i), 0);
        // The type tests read the upper half of g_match_type (lhu 0x8007E280), as the docs number them.
        if ((g_match_type >> 16) & mem_u16(0x800E39A8u + 2u * (u32)i))
            w->flags_lo |= flags_lo::CpuControlled;  // CPU-controlled
        if ((g_match_type >> 16) & mem_u16(A_TEAM_A_TYPE_BITS + 2u * (u32)i))
            w->flags_hi |= flags_hi::TeamA;  // ? (No Mercy sets TeamA from its second table here)
        // ? a per-slot byte set outside the match (8-byte records from 0x8007E288, +6)
        if (mem_u8(0x8007E28Eu + 8u * (u32)i) & 0x2)
            w->flags_hi |= flags_hi::AltLook;
        if (mem_u8(0x8007E28Eu + 8u * (u32)i) & 0x1)
            w->flags_hi |= flags_hi::Bled;
        if ((g_match_type >> 16) & (match_type::Singles >> 16)) {  // singles
            if (w->flags_lo & flags_lo::RunIn) {  // run-in: waits on the floor
                w->flags_lo |= flags_lo::OnFloor;  // on the floor
                w->pos.x = 0.0f;
                w->pos.y = 0.0f;
                w->opponent = (s8)((i & 1) ^ 1);
                w->partner = (s8)(i & 1);
                w->pos.z = 1496.0f;
            } else if (w->flags_lo & flags_lo::RingsideAlly) {  // ringside ally
                w->flags_lo |= flags_lo::OnFloor;  // on the floor
                w->pos.x = mem_f32(0x800E3A50u + 8u * (u32)i);
                w->pos.y = 0.0f;
                w->opponent = (s8)(i & 1);
                w->partner = (s8)(i & 1);
                w->pos.z = mem_f32(0x800E3A54u + 8u * (u32)i);
            } else {
                w->flags_lo |= (flags_lo::Legal | flags_lo::InRing);  // legal, in the ring
                w->pos.x = mem_f32(0x800E39B0u + 8u * (u32)i);
                w->opponent = (s8)(i ^ 1);
                w->partner = (s8)(i | 2);
                w->pos.z = mem_f32(0x800E39B4u + 8u * (u32)i);
            }
        }
        if ((g_match_type >> 16) & (match_type::Elimination >> 16)) {  // battle royal
            w->flags_lo |= (flags_lo::Legal | flags_lo::InRing);  // legal, in the ring
            w->pos.x = mem_f32(0x800E39D0u + 8u * (u32)i);
            w->opponent = (s8)(i ^ 3);
            w->partner = (s8)i;
            w->pos.z = mem_f32(0x800E39D4u + 8u * (u32)i);
        }
        if ((g_match_type >> 16) & (match_type::Tag >> 16)) {  // tag
            w->partner = (s8)(i ^ 1);
            if (i == 2 && mem_s16(A_SLOT_ROSTER + 6) == -1) {
                // Handicap (slot 3 empty): slot 2 is its own partner, at the second singles spot.
                g_wrestlers[2].partner = 2;
                g_wrestlers[2].pos.x = mem_f32(0x800E39B8u);
                g_wrestlers[2].pos.z = mem_f32(0x800E39BCu);
            } else if ((g_match_rules >> 16) & (match_rules::NoTag >> 16)) {  // tag rules for the illegal man
                w->pos.x = mem_f32(0x800E39F0u + 8u * (u32)i);
                w->pos.z = mem_f32(0x800E39F4u + 8u * (u32)i);
            } else if (i & 1) {
                w->flags_lo |= flags_lo::OnApron;  // on the apron
                w->pos.x = mem_f32(0x800E3A30u + 8u * (u32)i);
                w->pos.z = mem_f32(0x800E3A34u + 8u * (u32)i);
            } else {
                w->pos.x = mem_f32(0x800E3A10u + 8u * (u32)i);
                w->pos.z = mem_f32(0x800E3A14u + 8u * (u32)i);
            }
            if ((g_match_rules >> 16) & (match_rules::NoTag >> 16)) {
                w->opponent = (s8)(i ^ 2);
                w->flags_lo |= (flags_lo::Legal | flags_lo::InRing);  // legal, in the ring
                if (i == 1 && mem_s16(A_SLOT_ROSTER + 6) == -1)
                    g_wrestlers[1].opponent = 2;
            } else {
                if (!(i & 1))
                    w->flags_lo |= (flags_lo::Legal | flags_lo::InRing);  // legal, in the ring
                w->opponent = (s8)((i & 2) ^ 2);
            }
            // A teammate on the same pad as its partner is CPU-controlled (pads: s16[4] at 0x800FAF96,
            // No Mercy's A_SLOT_PAD, s32 there).
            s16 pad = mem_s16(A_SLOT_PAD + 2u * (u32)i);
            s16 partner_pad = mem_s16(A_SLOT_PAD + 2u * (u32)(s16)(i ^ 1));
            if ((g_match_rules >> 16) & (match_rules::NoTag >> 16)) {
                if ((i & 1) && pad == partner_pad)
                    w->flags_lo |= flags_lo::CpuControlled;
            } else if (!(w->flags_lo & flags_lo::Legal) && pad == partner_pad) {
                w->flags_lo |= flags_lo::CpuControlled;
            }
        }
        if (w->flags_lo & flags_lo::Legal)  // legal
            weapon_pick_type(w, 6);
    }
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->flags_lo & flags_lo::OnApron) {  // on the apron: face the ring by the side table
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(s16)ring_zone_of(&w->pos));
        } else {
            s8 opponent_slot = w->opponent;
            if ((u32)opponent_slot >= 4)
                RV_UNDECOMPILED("opponent slot out of range: the original does not check");
            struct {
                f32 dx;
                f32 distance;
                f32 dz;
                s32 angle;
            } toward;  // vec_xz_dist_angle's out record (sp+16; the angle at +0x0C)
            vec_xz_dist_angle(&w->pos, &g_wrestlers[opponent_slot].pos, &toward);
            w->facing = toward.angle;
        }
    }
    if ((g_match_type >> 16) & (match_type::Singles >> 16)) {  // singles: hold the run-ins back
        for (s16 i = 2; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (!(w->flags_lo & flags_lo::RunIn))
                continue;
            w->roster_id = -1;  // roster word (wrestler_reset stores it): the slot is empty for now
            g_wrestlers[i & 1].partner = (s8)(i & 1);
            wrestler_model_visible(i, 0);
        }
    }
    u32 type = g_match_type >> 16;  // read once here (a0) for the next two tests
    if (type & (match_type::Elimination >> 16)) {  // battle royal entrant counters
        s32 total = mem_s32(A_ENTRANT_COUNT_IN);  // ? the entrant count chosen in the menu
        mem_w16(A_ENTRANT_NEXT, 4);                    // index of the next entrant
        mem_w16(A_ENTRANT_COUNT, (u16)total);           // entrants in all
        mem_w16(A_ENTRANTS_WAITING, (u16)(total - 4));     // entrants still waiting
    }
    if (type & ((match_type::Singles | match_type::Elimination) >> 16)) {  // singles or battle royal: pad map = slot
        for (s16 i = 0; i < 4; i++)
            mem_w16(A_SLOT_PAD + 2u * (u32)i, (u16)i);
    }
    if ((g_match_type >> 16) & (match_type::Tag >> 16)) {  // tag: pads one lower, not below 0
        for (s16 i = 0; i < 4; i++) {
            u32 pad_addr = A_SLOT_PAD + 2u * (u32)i;
            u16 pad = (u16)(mem_u16(pad_addr) - 1);
            mem_w16(pad_addr, pad);
            if ((s16)pad < 0)
                mem_w16(pad_addr, 0);
        }
    }
    if ((g_match_type >> 16) & (match_type::Elimination >> 16)) {  // battle royal: clear the fall tallies
        for (s16 i = 0; i < 4; i++) {
            u32 tally = A_FALL_TALLIES + 24u * (u32)i;  // fall tallies (No Mercy's A_FALL_TALLIES)
            if (g_wrestlers[i].flags_lo & flags_lo::CpuControlled) {
                mem_w8(tally + 0, 0);
                mem_w8(tally + 1, 1);
            } else {
                mem_w8(tally + 0, 1);
                mem_w8(tally + 1, 0);
            }
            for (u32 k = 2; k < 24; k++)
                mem_w8(tally + k, 0);
        }
    }
}

// N64 0x800BC7D8: after a fall: lists the slots whose bits are in the cause word (winners by the table
// 0x800E3984, losers by 0x800E398C) and returns the one to act.
// No Mercy: match_events (0x80119C28). -1 also with three winners (No Mercy: four); CPU control is
// flags_lo 0x4; the tag branch (type 0x200) has no guest referee checks and marks the winner's
// partner with flags_lo 0x4000 (won the fall).
// - -1 without a winner, or with three or more.
// - Else the first winner, or the first loser when the winner is CPU-controlled and the loser not.
// - In tag matches the first winner's partner (slot ^ 1) gets flags_lo 0x4000.
s32 match_events() {
    s8 winners[8];  // sp+0; only the first two are preset
    s8 losers[8];   // sp+8; only the first three are preset
    winners[0] = -1;
    winners[1] = -1;
    s16 n_winners = 0;
    for (s16 i = 0; i < 4; i++) {
        if (mem_u32(A_RESULT_CAUSE) & mem_u16(A_WIN_BITS + 2u * (u32)i))  // winner bits per slot
            winners[n_winners++] = (s8)i;
    }
    losers[0] = -1;
    losers[1] = -1;
    losers[2] = -1;
    s16 n_losers = 0;
    for (s16 i = 0; i < 4; i++) {
        if (mem_u32(A_RESULT_CAUSE) & mem_u16(A_LOSE_BITS + 2u * (u32)i))  // loser bits per slot
            losers[n_losers++] = (s8)i;
    }
    if (n_winners == 0)
        return -1;
    if (n_winners < 0)
        return -1;
    if (n_winners >= 3)
        return -1;
    u8 slot = (u8)winners[0];
    if (g_wrestlers[winners[0]].flags_lo & flags_lo::CpuControlled) {  // the winner is CPU-controlled
        s8 loser = losers[0];
        if ((u32)loser >= 4)
            RV_UNDECOMPILED("no loser (-1): the original does not check and reads the bytes before g_wrestlers");
        if (!(g_wrestlers[loser].flags_lo & flags_lo::CpuControlled))
            slot = (u8)loser;
    }
    if (g_match_type & match_type::Tag) {  // lhu of the upper half: type 0x200, tag
        s8 partner = (s8)((u8)winners[0] ^ 1);
        g_wrestlers[partner].flags_lo |= flags_lo::WonFall;  // won the fall
    }
    return (s8)slot;
}

// N64 0x800D548C: clears the match flags 0x800FABD8 (u32) and 0x800F97D2 (u16). Takes no arguments.
// The group's pairing with No Mercy's clock_init (0x80138E80) is wrong: this is the function bulk.toml
// called match_flags_clear.
void match_buffers_reset() {
    mem_w32(A_FRAME_BITS, 0);  // match flags (match_hud_hidden reads bit 2)
    mem_w16(A_REPLAY_POS, 0);
}

// N64 0x800D5D1C: plays a recorded frame back, for a pause's replay and the end replay; rendering only.
// No Mercy: match_frame_extras (0x8013140C). What differs:
// - The records are fixed arrays (No Mercy reads pointers) and the replay words are s16 (No Mercy s32).
// - No frame sounds (No Mercy's 0x36 / 47 / 40 / 55); the facing word is passed whole as the s32 after
//   the position (No Mercy keeps its low 10 bits, signed, times 4, as an argument).
// - The recorded +2 / +4 go to the pose's z / y (No Mercy y / z).
// - The animation load gets the frame (flags & 0x3FE) as a third argument.
// - No crowd / lights / props by slot 0's bits 0x2000 / 0x1000 / 0x800, no MatchOver test.
// - Four objects (No Mercy seven), the holder byte passed signed whole (No Mercy keeps 3 bits, sign
//   from bit 2), no ladder camera.
// - The slow-motion bit is 0x10000 (No Mercy 0x40000).
// - A running countdown only ORs 0xF8 (No Mercy also clears 0x1000F8 first); a finished one clears
//   all frame bits (No Mercy keeps RecordWrapped).
// What it does:
// - The 600-frame records: wrestlers at 0x800EB6D0, 7200 bytes a slot, 12 a frame; objects at
//   0x800F2750, 48 bytes a frame, 12 an object.
// - Frame bits 0x08 (first replay frame): the recorded camera word 0x800F97DE into A_CAM_REQUEST and
//   the rope push; otherwise the word with 0x00C0 cleared. Then frame bits 0x08 cleared.
// - Per occupied slot (record +0x02 not -1): hidden when the recorded animation is -1, else shown,
//   the animation loaded when the slot's bit (0x800E3F38 + 4 x slot) is in the frame bits, and posed
//   (position x 0.1, the recorded facing word whole, frame and mode from the flags word); the slot's
//   bit is then cleared.
// - The four objects, posed from their records.
// - The slow-motion step (0x800F97E2 against 0x800F97E0; frame bits 0x10000 on the step's first
//   frame) moves the frame (0x800F97DA) on, wrapping at 600.
// - At the end frame (0x800F97DC): back to the start (0x800F97D8) and the countdown (0x800F97D4,
//   9999 = endless) down: frame bits | 0xF8 while it lasts, else the frame bits and A_CAM_REQUEST
//   cleared.
void match_frame_extras() {
    const u32 kReloadBits = 0x800E3F38;  // u32[4]: each slot's anim-load bit in the frame bits

    if (mem_u32(A_FRAME_BITS) & frame_bits::ReplayFirstFrame) {  // first frame of a replay
        mem_w16(A_CAM_REQUEST, mem_u16(A_REPLAY_CAMERA));
        ring_rope_push(11, 0, 0.0f);  // a2 = 0: the callee reads its f32 from a2 (mtc1 a2, f12)
    } else {
        mem_w16(A_CAM_REQUEST, (u16)(mem_u16(A_REPLAY_CAMERA) & (u16)~(cam_request::Cut | cam_request::Snap)));
    }
    mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~(u32)frame_bits::ReplayFirstFrame);

    for (s16 i = 0; i < 4; i++) {
        if (g_wrestlers[i].roster_id == -1)  // the slot is empty (No Mercy's roster_id)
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
            s32 load_frame = flags & 0x3FF;
            if (flags & 1)
                load_frame = (flags & 0x3FF) - 1;  // an even frame
            anim_load(i, mem_s16(rec + 8), (s16)load_frame);  // anim_load (No Mercy)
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
        s32 frame = flags & 0x3FF;
        s32 mode;
        if (mem_u32(A_FRAME_BITS) & mem_u32(kReloadBits + 4u * (u32)(s32)i)) {
            if (flags & 1)
                frame = (flags & 0x3FF) - 1;  // an even frame after a load
            mode = 0;
        } else if (flags & 0x8000) {
            mode = 2;
        } else {
            mode = (flags & 0x4000) ? 6 : 0;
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

    if (mem_s16(A_REPLAY_SLOW_COUNT) == 0)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | frame_bits::ReplayNewFrame);  // a new recorded frame (replay_new_frame)
    else
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~(u32)frame_bits::ReplayNewFrame);
    u16 step = (u16)(mem_u16(A_REPLAY_SLOW_COUNT) + 1);
    mem_w16(A_REPLAY_SLOW_COUNT, step);
    if (!((s16)step < mem_s16(A_REPLAY_SLOW_STEPS))) {
        mem_w16(A_REPLAY_SLOW_COUNT, 0);
        mem_w16(A_REPLAY_FRAME, (u16)(mem_u16(A_REPLAY_FRAME) + 1));
    }
    if (mem_s16(A_REPLAY_FRAME) >= 600)
        mem_w16(A_REPLAY_FRAME, 0);
    if (mem_s16(A_REPLAY_FRAME) != mem_s16(A_REPLAY_END))
        return;
    s16 countdown = mem_s16(A_REPLAY_COUNTDOWN);
    mem_w16(A_REPLAY_FRAME, mem_u16(A_REPLAY_START));
    if (countdown != 9999)
        mem_w16(A_REPLAY_COUNTDOWN, (u16)(countdown - 1));
    if (mem_s16(A_REPLAY_COUNTDOWN) > 0) {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | (frame_bits::ReplayFirstFrame | frame_bits::AllSlotsReload));  // the first frame again, every slot reloads
    } else {
        mem_w32(A_FRAME_BITS, 0);
        mem_w16(A_CAM_REQUEST, 0);
    }
}

// N64 0x800D633C: 1 while frame bits 0x02 (play paused / HUD hidden) are set.
// No Mercy: match_hud_hidden (0x80131BA0). No difference found (the bit is the same, in the frame
// bits word 0x800FABD8).
s32 match_hud_hidden() {
    return (mem_u32(A_FRAME_BITS) & frame_bits::Replaying) != 0 ? 1 : 0;  // the frame bits (No Mercy's g_frame_bits)
}

// N64 0x800D6350: frame bits 0x10000 (bit 0 of the word's upper halfword, read as a u16):
// match_frame_extras sets it on frames where the slow-motion step counter is 0. For match_draw.
// No Mercy: replay_new_frame (0x80131BB4). The bit is 0x10000 (No Mercy 0x40000).
s32 replay_new_frame() {
    return mem_u16(A_FRAME_BITS) & 0x1;  // the frame bits' upper halfword (No Mercy's g_frame_bits)
}

// N64 0x800DA850: one frame on a (minutes, seconds, frames) clock of three s16 words.
// No Mercy: clock_tick (0x80138E30). The clock words are s16 (No Mercy s32), the rate an s16, and
// nothing is returned (v0 is left holding a comparison or the minutes; no caller reads it; No Mercy
// returns 1 when a second passed).
void clock_tick(u32 clock, s16 frames_per_second) {  // clock: N64 address of s16 minutes / seconds / frames
    mem_w16(clock + 4, (u16)(mem_s16(clock + 4) + 1));
    if (mem_s16(clock + 4) < frames_per_second)
        return;
    mem_w16(clock + 4, 0);
    mem_w16(clock + 2, (u16)(mem_s16(clock + 2) + 1));
    if (mem_s16(clock + 2) < 60)
        return;
    mem_w16(clock + 2, 0);
    mem_w16(clock, (u16)(mem_s16(clock) + 1));
}

// N64 0x800B9194: the count-out, every frame of play.
// Returns match_result's answer when the count runs out, else 0.
// No Mercy: countout_tick (0x801166B8).
// - No op argument (No Mercy's ops 0 / 1 / 3 are not here: the restart and the count are inline).
// - Count-outs are off when the option byte 0x8007EF2C is 0 or under rule 0x40000; no arena or
//   guest-referee test.
// - "Outside" is a present slot (+0x02 != -1) with flags_lo 0x100 and 0x200 both set.
// - The clock is three s16 words at 0x800EB468 and the counts left an s8 at 0x800FACE8 counting
//   down to 0.
// - No falls-counted branch: at 0 it is match_result(0x10000), returned as an s8, with no bell.
// What it does:
// - Off (option 0), rule 0x40000, or a pin being counted (A_PIN_SLOT byte != -1): 0.
// - Nobody outside: hud_countout_show, the clock to 0:00, the counts left from the option's table
//   (0x800E3978).
// - Somebody outside, match not decided: the clock runs at 30 frames a second; a count comes every
//   4 seconds with fewer than 3 left, 3 with 3-5, else 2: the count drops, the clock restarts, the
//   HUD shows the counts made; at 0 left, match_result(0x10000).
u8 countout_tick() {
    if (mem_s8(A_COUNTOUT_OPTION) == countout::Off)  // the count-out option (index into 0x800E3978)
        return 0;
    if ((u16)(g_match_rules >> 16) & (match_rules::InRingOnly >> 16))  // lhu of g_match_rules' top halfword: 0x40000 of the word
        return 0;
    if (mem_s8(A_PIN_SLOT) != -1)  // lb (rv_globals declares A_PIN_SLOT as s32; the asm reads a byte)
        return 0;
    s16 i;
    for (i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // no wrestler in this slot (the roster word)
            continue;
        // (flags_hi & 0) || (flags_lo & 0x100), then (flags_hi & 0) || (flags_lo & 0x200)
        if ((w->flags_lo & flags_lo::OnFloor) && (w->flags_lo & flags_lo::Legal))
            break;
    }
    if (i == 4) {
        hud_countout_show();
        clock_set(A_COUNTOUT_CLOCK, 0, 0);  // the count-out clock: s16 minutes / seconds / frames
        mem_w8(A_COUNTOUT_LEFT, mem_u8(A_COUNTOUT_COUNTS + (s32)mem_s8(A_COUNTOUT_OPTION)));  // counts left = the option's start
        return 0;
    }
    if (match_can_interrupt())
        return 0;
    clock_tick(A_COUNTOUT_CLOCK, 30);
    s8 counts_left = mem_s8(A_COUNTOUT_LEFT);
    s16 seconds_per_count;
    if (counts_left < 3)
        seconds_per_count = 4;
    else
        seconds_per_count = (counts_left < 6) ? 3 : 2;  // (-(counts_left < 6) & 3) | 2
    if (mem_s16(0x800EB46A) != seconds_per_count)  // the clock's seconds
        return 0;
    mem_w8(A_COUNTOUT_LEFT, (u8)(mem_u8(A_COUNTOUT_LEFT) - 1));
    clock_set(A_COUNTOUT_CLOCK, 0, 0);
    hud_countout_number((s8)(mem_u8(A_COUNTOUT_COUNTS + (s32)mem_s8(A_COUNTOUT_OPTION)) - mem_u8(A_COUNTOUT_LEFT)));  // counts made
    if (mem_s8(A_COUNTOUT_LEFT) != 0)
        return 0;
    return (u8)(s8)match_result(result_cause::CountOut);  // the asm returns the result sign-extended from a byte
}

// N64 0x800C01A8: a run-in into empty slot `slot` (+0x02 == -1) with flags_lo 0x02; returns 1 when it ran in.
// No Mercy: run_in_try (0x8011D5D0).
// - One argument (the side is slot & 1); no leaving-area or match-over test.
// - The condition is the state of the side's wrestler (stand or down) instead of a time / arena
//   condition word.
// - The arm bit comes from a table but 0x30 is what is cleared.
// - The roster word comes from A_SLOT_ROSTER, not the side's ally; no AllyRanIn flag.
// - Step 5 (No Mercy 13).
// What it does:
// - Only when its side's bit (u16 table 0x800E3AB0 by slot & 1) is set in A_RUNIN_FLAGS and the
//   wrestler in slot (slot & 1) stands (1) or is down (0x2C).
// - Then it clears bits 0x30 of A_RUNIN_FLAGS, takes the roster word A_SLOT_ROSTER[slot] and enters
//   state 0x8F at step 5.
s32 run_in_try(s8 slot) {
    if ((u32)slot >= 4) RV_UNDECOMPILED("run_in_try: slot out of range");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    if (w->roster_id != -1)  // the slot already has a wrestler (the roster word)
        return 0;
    if (!(w->flags_lo & flags_lo::RunIn))  // (flags_hi & 0) || (flags_lo & 2)
        return 0;
    s32 side = (u8)slot & 1;  // andi of the raw argument
    u16 runin_bits = mem_u16(A_RUNIN_FLAGS);
    if (!(mem_u16(0x800E3AB0 + 2 * side) & runin_bits))  // the side's run-in bit
        return 0;
    s16 side_state = g_wrestlers[side].state;
    if (!(side_state == state::Standing || side_state == state::LyingDown))
        return 0;
    u16 roster_word = mem_u16(A_SLOT_ROSTER + 2 * (s32)slot);
    mem_w16(A_RUNIN_FLAGS, runin_bits & (u16)~(runin_flags::Side0Armed | runin_flags::Side1Armed));
    w->roster_id = (s16)roster_word;
    wrestler_set_state_now(w, state::RunIn);  // 0x8F
    w->state_step = 5;
    return 1;
}

}  // namespace revenge
