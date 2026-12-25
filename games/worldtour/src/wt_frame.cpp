// wt_frame.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_frame.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x8009DE70: one tick of a (minutes, seconds, ticks) clock of three s16 words: the ticks run up
// to frames_per_second, then carry into the seconds, and at 60 seconds into the minutes.
// Revenge: clock_tick (0x800DA850). No difference found (nothing returned; v0 is never set).
void clock_tick(u32 clock, s16 frames_per_second) {  // clock: N64 address of s16 minutes / seconds / ticks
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

// N64 0x800B099C: the match's frame, by the match phase g_match_phase (read as a u8, 8 phases).
// Revenge: match_tick (0x800B7CF4). Eight phases instead of five, with the tag-team intro in the
// middle:
// - Phase 0 also zeroes the match start flags 0x800F16C2 and seeds the match RNG (rng_seed_match(10));
//   only the match clock is set (no run clock), each slot's referee count is reset
//   (pin_counts_reset(0..3)); no no-results / run-in words other than 0x800F16F6.
// - Phase 2 (new) waits for the intros (match_phase_flags) until 0x800F16C2 bit 0x01 (the bell);
//   tag matches that need tagging go through phases 3 and 4, the others go straight to 5.
// - Phase 5 (Revenge's phase 2): no replay branch, no run-ins; five checks (pin count, clock,
//   count-out, then TKO 0x40 and submission 0x20 through match_check_finish_flags).
// - Phase 6: match_events gives the slot the end follows, whose camera word (s16 table
//   0x800E7BB0 | 0x23) goes to 0x800F1700; the post-match timer is an s32.
// - Phase 7: camera word | 0x20 under match flag 0x20, copied to 0x800F054C every frame; no
//   replay; the results screen at 90, a button from 91 jumps the timer to 900, and from 900 on the
//   match is left (0x80) and, unless 0x800F16F6, each slot's g_match_results are written (every
//   frame, the timer is not held).
// What it does:
// - 0: set-up, then 1.
// - 1: 31 frames of play (g_phase_timer), then 2.
// - 2: the intros; once the bell flag is up: tag without "tagging not required" to 3, else 4 with
//   the timer at 0.
// - 3: wait for wrestler 1 on the apron (flags_lo 0x08), then the fight flag 0x02, cue 9, phase 5.
// - 4: 16 frames, then the fight flag 0x02, cue 9, phase 5.
// - 5: the fight: the wrestlers, then each end check that fires moves the phase on.
// - 6: decided: match flag 0x40, the followed slot and its camera word, the timer at 0.
// - 7: the end: camera, wrestlers, results screen, leaving, the results record.
void match_tick() {
    // g_match_phase: lbu and an unsigned compare against the 8 cases.
    u8 phase = mem_u8(A_MATCH_PHASE);
    if (phase >= 8)
        return;
    switch (phase) {
    case match_phase::Setup:
        match_tick_stub();
        mem_w8(A_UPDATE_FIRST_SLOT, 0);
        mem_w16(A_FALL_COUNT, 0);
        mem_w16(A_MATCH_START_FLAGS, 0);  // match start flags (0x01 bell, 0x02 fight, 4/8 intros: match_phase_flags)
        mem_w16(A_PHASE_TIMER, 0);
        mem_w16(A_NO_RESULTS, 0);  // results not saved (set by match_abort_draw)
        rng_seed_match(10);
        clock_set(A_MATCH_CLOCK, 0, 0);
        pin_counts_reset(0);
        pin_counts_reset(1);
        pin_counts_reset(2);
        pin_counts_reset(3);
        countout_reset();
        objects_match_init();
        match_init_wrestlers();
        wrestlers_update_all();
        mem_w8(A_MATCH_PHASE, (u8)(mem_s8(A_MATCH_PHASE) + 1));
        return;
    case match_phase::OpeningWait:  // 31 frames
        wrestlers_update_all();
        mem_w16(A_PHASE_TIMER, (u16)(mem_s16(A_PHASE_TIMER) + 1));
        if (mem_s16(A_PHASE_TIMER) >= 31)
            mem_w8(A_MATCH_PHASE, (u8)(mem_s8(A_MATCH_PHASE) + 1));
        return;
    case match_phase::Intros:  // until the bell
        match_phase_flags();
        wrestlers_update_all();
        if (mem_u16(A_MATCH_START_FLAGS) & match_start_flags::BellRung) {
            mem_w16(A_CAM_REQUEST, 0);  // camera flags (camera_update's close-up / replay request)
            // Two teams, tagging required.
            if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && !(mem_u16(A_MATCH_RULES) & match_rules::NoTag)) {
                mem_w8(A_MATCH_PHASE, (u8)(mem_s8(A_MATCH_PHASE) + 1));
            } else {
                mem_w16(A_PHASE_TIMER, 0);
                mem_w8(A_MATCH_PHASE, match_phase::FightWait);
            }
        }
        return;
    case match_phase::TagApronWait:  // tag: wait for wrestler 1 on the apron
        wrestlers_update_all();
        // On the apron (the flags are tested as one 64-bit word, high half & 0).
        if (!(g_wrestlers[1].flags_lo & flags_lo::OnApron))
            return;
        // ? the second test reads wrestler 1 again (wrestlers[1] + 0x1C), so it always passes; it
        // looks meant for wrestler 3. g_roster_slots[3] -1 = slot 3 empty.
        if (mem_u32(A_ROSTER_SLOTS + 0xC) != 0xFFFFFFFFu && !(g_wrestlers[1].flags_lo & flags_lo::OnApron))
            return;
        mem_w16(A_MATCH_START_FLAGS, (u16)(mem_u16(A_MATCH_START_FLAGS) | match_start_flags::FightStarted));
        hud_count_show_n(9);
        mem_w8(A_MATCH_PHASE, match_phase::Play);
        return;
    case match_phase::FightWait:  // 16 frames
        wrestlers_update_all();
        mem_w16(A_PHASE_TIMER, (u16)(mem_s16(A_PHASE_TIMER) + 1));
        if (mem_s16(A_PHASE_TIMER) >= 16) {
            mem_w16(A_MATCH_START_FLAGS, (u16)(mem_u16(A_MATCH_START_FLAGS) | match_start_flags::FightStarted));
            hud_count_show_n(9);
            mem_w8(A_MATCH_PHASE, (u8)(mem_s8(A_MATCH_PHASE) + 1));
        }
        return;
    case match_phase::Play:  // the fight
        wrestlers_update_all();
        if (referee_count_tick())
            mem_w8(A_MATCH_PHASE, (u8)(mem_s8(A_MATCH_PHASE) + 1));
        if (match_clock_tick())
            mem_w8(A_MATCH_PHASE, (u8)(mem_s8(A_MATCH_PHASE) + 1));
        if (countout_tick())
            mem_w8(A_MATCH_PHASE, (u8)(mem_s8(A_MATCH_PHASE) + 1));
        if (match_check_finish_flags(0, flags_lo::Tko))
            mem_w8(A_MATCH_PHASE, (u8)(mem_s8(A_MATCH_PHASE) + 1));
        if (match_check_finish_flags(0, flags_lo::Submitted))
            mem_w8(A_MATCH_PHASE, (u8)(mem_s8(A_MATCH_PHASE) + 1));
        return;
    case match_phase::Events:  // decided
        mem_w8(A_MATCH_FLAGS, (u8)(mem_u8(A_MATCH_FLAGS) | match_flags::MatchOver));  // winner decided
        mem_w8(0x800F1702, (u8)match_events());  // s8: the slot the end follows, -1 none
        if (mem_s8(0x800F1702) == -1)
            mem_w16(0x800F1700, 0);  // s16 camera word for the end
        else
            // s16 per slot
            mem_w16(0x800F1700, (u16)(mem_s16(A_CAM_REQUEST_SLOT_HI + 2 * (s32)mem_s8(0x800F1702)) | 0x23));
        wrestlers_update_all();
        mem_w32(A_POST_MATCH_TIMER, 0);
        mem_w8(A_MATCH_PHASE, (u8)(mem_s8(A_MATCH_PHASE) + 1));
        return;
    case match_phase::End: {
        if (mem_u8(A_MATCH_FLAGS) & match_flags::PostMatchPose)  // set by the taunt once the match is over
            // (0x800F1702 is not checked for -1 here: the s16 before the table is read then.)
            mem_w16(0x800F1700, (u16)(mem_s16(A_CAM_REQUEST_SLOT_HI + 2 * (s32)mem_s8(0x800F1702)) | 0x20));
        mem_w16(A_CAM_REQUEST, (u16)mem_s16(0x800F1700));
        wrestlers_update_all();
        mem_w32(A_POST_MATCH_TIMER, (u32)(mem_s32(A_POST_MATCH_TIMER) + 1));
        if (mem_s32(A_POST_MATCH_TIMER) == 90)
            results_screen(mem_s16(A_HEALTH_GAP));
        if (mem_s32(A_POST_MATCH_TIMER) >= 91) {
            // The four pads, 12 bytes each; +6 the buttons pressed (A / B / Start: 0xD000).
            for (s16 k = 0; k < 4; k++) {
                if (mem_u16(A_PADS + 12 * (s32)k + 6) & (btn::A | btn::B | btn::Start))
                    mem_w32(A_POST_MATCH_TIMER, 900);
            }
        }
        if (mem_s32(A_POST_MATCH_TIMER) < 900)
            return;
        mem_w8(A_MATCH_FLAGS, (u8)(mem_u8(A_MATCH_FLAGS) | match_flags::Ended));  // leave the match loop
        if (mem_s16(A_NO_RESULTS) != 0)  // results not saved
            return;
        // Each slot's record kept between matches, 8 bytes per slot.
        for (s16 k = 0; k < 4; k++) {
            u32 rec = A_MATCH_RESULTS + 8 * (s32)k;
            mem_w8(rec + 0, (u8)g_wrestlers[k].health);
            mem_w8(rec + 1, (u8)g_wrestlers[k].region[0]);  // region bytes read with lb
            mem_w8(rec + 4, (u8)g_wrestlers[k].region[1]);
            mem_w8(rec + 2, (u8)g_wrestlers[k].region[2]);
            mem_w8(rec + 3, (u8)g_wrestlers[k].region[3]);
            mem_w8(rec + 5, (u8)g_wrestlers[k].region[4]);
            mem_w8(rec + 7, (u8)mem_s8(A_WEAKEST_REGION + (s32)k));
            mem_w8(rec + 6, 0);
            if (g_wrestlers[k].flags_hi & flags_hi::MaskTorn)  // 64-bit test, low half & 0
                mem_w8(rec + 6, (u8)(mem_u8(rec + 6) | match_results_flags::MaskTorn));
            if (g_wrestlers[k].flags_lo & flags_lo::Bled)  // 64-bit test, high half & 0
                mem_w8(rec + 6, (u8)(mem_u8(rec + 6) | match_results_flags::Bled));
        }
        return;
    }
    }
}

// N64 0x800B12FC: decides a count-out (reason 0x10000) or the time limit (0x4000) and records it
// (match_record_fall). Returns 1 when the match is decided, 0 when play goes on. Lists (s8[4],
// -1 ended): `a` (sp+76), `b` (sp+72), `none` (sp+68, never filled), `a_out` / `b_out` (sp+64 /
// sp+60: the outside men of each team, in tag).
// Revenge: match_result (0x800B8484). Same plan, other bits and a tag-elimination branch:
// - The wrestlers taken are those not out (flags_lo 0x100 clear), not the legal ones; no state /
//   anim checks that return 0.
// - Battle royal (type 0x400): outside (flags_lo 0x10) to b, else a. No sound or tallies; nobody
//   left in a records a draw whose code is a u32 table entry 0x800E74E0[n_b] | 0x100800.
// - Teams count per side the legal men (flags_lo 0x02) and the others; only legal men outside go to
//   a_out / b_out and the outside counts.
// - Tag elimination (rule 0x80, new): sides all out decide as a tie; one side all out loses; otherwise
//   the men outside are recorded (no 0x100000) and tag_partner_takes_over brings their partners in
//   (both sides outside: 0x20000).
// - Codes: decisions 0x120400, double count-out draw 0x120800, count-out reason | 0x100000; time
//   limit reason | 0x100400 (decision) / reason | 0x100800 (draw). The type bits are the low half of
//   g_match_type (lhu 0x80062058), reread at each test.
// - Two paths return with v0 never set (see the end).
s32 match_result(u32 reason) {
    s8 a[4], b[4], none[4], a_out[4], b_out[4];
    s16 score_a = 0;      // sp+58: health + spirit (team: sum, then average)
    s16 n_a = 0;          // sp+56: battle royal fill of a / a's men outside
    s16 fill_a = 0;       // sp+54: team a's fill
    s16 legal_a = 0;      // sp+52: team a's legal men (flags_lo 0x02)
    s16 others_a = 0;     // sp+50: team a's men without 0x02
    s16 score_b = 0;      // sp+48
    s16 n_b = 0;          // sp+46
    s16 fill_b = 0;       // sp+44
    s16 legal_b = 0;      // sp+42
    s16 others_b = 0;     // sp+40
    s16 i;
    for (i = 0; i < 4; i++) {
        a[i] = -1;
        b[i] = -1;
        none[i] = -1;
        a_out[i] = -1;
        b_out[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        if (g_wrestlers[i].roster_id == -1)  // no wrestler in this slot
            continue;
        if (g_wrestlers[i].flags_lo & flags_lo::Out)  // out of the match
            continue;
        if (mem_u16(A_MATCH_TYPE) & match_type::Elimination) {  // everyone for themselves
            if (g_wrestlers[i].flags_lo & flags_lo::OnFloor) {
                b[n_b] = (s8)i;
                n_b++;
            } else {
                a[n_a] = (s8)i;
                n_a++;
            }
        }
        if (mem_u16(A_MATCH_TYPE) & match_type::Singles) {  // one-on-one
            if (a[0] == -1) {
                a[0] = (s8)i;
                score_a = (s16)(g_wrestlers[i].spirit + g_wrestlers[i].health);
                if (g_wrestlers[i].flags_lo & flags_lo::OnFloor)
                    n_a++;
            } else {
                b[0] = (s8)i;
                score_b = (s16)(g_wrestlers[i].spirit + g_wrestlers[i].health);
                if (g_wrestlers[i].flags_lo & flags_lo::OnFloor)
                    n_b++;
            }
        }
        if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {  // two teams
            // u16 per slot at 0x800E7454: the type bits of team a (the low byte of g_match_type).
            if (mem_u16(A_TEAM_A_TYPE_BITS + 2 * (s32)i) & mem_u16(A_MATCH_TYPE)) {
                a[fill_a] = (s8)i;
                score_a = (s16)(score_a + (g_wrestlers[i].health + g_wrestlers[i].spirit));
                fill_a++;
                if (g_wrestlers[i].flags_lo & flags_lo::Legal) {
                    legal_a++;
                    if (g_wrestlers[i].flags_lo & flags_lo::OnFloor) {
                        a_out[n_a] = (s8)i;
                        n_a++;
                    }
                } else {
                    others_a++;
                }
            } else {
                b[fill_b] = (s8)i;
                score_b = (s16)(score_b + (g_wrestlers[i].health + g_wrestlers[i].spirit));
                fill_b++;
                if (g_wrestlers[i].flags_lo & flags_lo::Legal) {
                    legal_b++;
                    if (g_wrestlers[i].flags_lo & flags_lo::OnFloor) {
                        b_out[n_b] = (s8)i;
                        n_b++;
                    }
                } else {
                    others_b++;
                }
            }
        }
    }
    if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {
        // div with the compiler's break trap: a team with nobody left traps on the N64.
        if (fill_a == 0)
            WT_UNDECOMPILED("match_result: team a has nobody (division by zero)");
        score_a = (s16)WT_DIV((s32)score_a, (s32)fill_a);
        if (fill_b == 0)
            WT_UNDECOMPILED("match_result: team b has nobody (division by zero)");
        score_b = (s16)WT_DIV((s32)score_b, (s32)fill_b);
    }

    if (reason == result_cause::CountOut) {
        if (mem_u16(A_MATCH_TYPE) & match_type::Elimination) {
            if (n_a == 0) {
                // u32 cause by the number outside: 0x800E74E0[1..4] = 0x10000, 0x20000, 0x40000, 0x80000.
                match_record_fall(none, none,
                                  mem_u32(0x800E74E0 + 4 * (s32)n_b) | result_cause::Draw | result_cause::MatchOver);
                return 1;
            }
            if (n_a == 1) {
                match_record_fall(a, b, reason | result_cause::MatchOver);
                return 1;
            }
            match_record_fall(none, b, reason);
            return 0;
        }
        if (mem_u16(A_MATCH_TYPE) & match_type::Singles) {
            if (n_a == n_b) {
                if (mem_u16(A_MATCH_TYPE) & match_type::TimeLimitDecision) {  // decide on health + spirit
                    if (score_b < score_a || (score_a == score_b && chance_check(500)))
                        match_record_fall(a, b, result_cause::Decision | result_cause::DoubleCountOut | result_cause::MatchOver);
                    else
                        match_record_fall(b, a, result_cause::Decision | result_cause::DoubleCountOut | result_cause::MatchOver);
                } else {
                    match_record_fall(none, none, result_cause::Draw | result_cause::DoubleCountOut | result_cause::MatchOver);
                }
            } else if (n_a < n_b) {
                match_record_fall(a, b, reason | result_cause::MatchOver);
            } else {
                match_record_fall(b, a, reason | result_cause::MatchOver);
            }
            return 1;
        }
        if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {
            if (mem_u16(A_MATCH_RULES) & match_rules::EliminationTag) {
                if (legal_a == n_a && legal_b == n_b && others_a == 0 && others_b == 0) {
                    // Every man of both teams is out of the ring.
                    if (mem_u16(A_MATCH_TYPE) & match_type::TimeLimitDecision) {
                        if (score_b < score_a || (score_a == score_b && chance_check(500)))
                            match_record_fall(a, b, result_cause::Decision | result_cause::DoubleCountOut | result_cause::MatchOver);
                        else
                            match_record_fall(b, a, result_cause::Decision | result_cause::DoubleCountOut | result_cause::MatchOver);
                    } else {
                        match_record_fall(none, none, result_cause::Draw | result_cause::DoubleCountOut | result_cause::MatchOver);
                    }
                    return 1;
                }
                if (legal_b == n_b && others_b == 0) {  // team b all outside
                    match_record_fall(a, b, reason | result_cause::MatchOver);
                    return 1;
                }
                if (legal_a == n_a && others_a == 0) {  // team a all outside
                    match_record_fall(b, a, reason | result_cause::MatchOver);
                    return 1;
                }
                if (n_a != 0 && n_b == 0) {
                    match_record_fall(none, a_out, reason);
                    tag_partner_takes_over(a_out[0]);
                    return 0;
                }
                if (n_b != 0 && n_a == 0) {
                    match_record_fall(none, b_out, reason);
                    tag_partner_takes_over(b_out[0]);
                    return 0;
                }
                // Both sides outside (or neither): one record with both, 0x20000.
                a_out[1] = b_out[0];
                match_record_fall(none, a_out, result_cause::DoubleCountOut);
                tag_partner_takes_over(a_out[0]);
                tag_partner_takes_over(b_out[0]);
                return 0;
            }
            if (n_a != 0 && n_b != 0) {
                if (mem_u16(A_MATCH_TYPE) & match_type::TimeLimitDecision) {
                    if (score_b < score_a || (score_a == score_b && chance_check(500)))
                        match_record_fall(a, b, result_cause::Decision | result_cause::DoubleCountOut | result_cause::MatchOver);
                    else
                        match_record_fall(b, a, result_cause::Decision | result_cause::DoubleCountOut | result_cause::MatchOver);
                } else {
                    match_record_fall(none, none, result_cause::Draw | result_cause::DoubleCountOut | result_cause::MatchOver);
                }
            } else {
                if (n_a == 0)
                    match_record_fall(a, b, reason | result_cause::MatchOver);
                if (n_b == 0)
                    match_record_fall(b, a, reason | result_cause::MatchOver);
            }
            return 1;
        }
        // No type bit: falls through to the time-limit test below.
    }
    if (reason == result_cause::TimeUp) {  // time limit
        u16 type = mem_u16(A_MATCH_TYPE);
        if ((type & match_type::Elimination) || !(type & match_type::TimeLimitDecision)) {  // a draw
            match_record_fall(none, none, reason | result_cause::Draw | result_cause::MatchOver);
        } else if (score_b < score_a || (score_a == score_b && chance_check(500))) {
            match_record_fall(a, b, reason | result_cause::Decision | result_cause::MatchOver);
        } else {
            match_record_fall(b, a, reason | result_cause::Decision | result_cause::MatchOver);
        }
        return 1;
    }
    // ? v0 is not set on this path (a reason other than 0x10000 / 0x4000, or a count-out with none of
    // the type bits 0x100 / 0x200 / 0x400): the caller gets whatever v0 held on entry. From
    // countout_tick that is the v0 hud_countout_number left (hud_count_show_n does not set it), which
    // can be nonzero (e.g. the pointer loaded at 0x8009812C), so return 0 may differ there.
    return 0;
}

// N64 0x800B2238: the referee's pin count; returns 1 when the third count ends the match.
// Revenge: referee_count_tick (0x800B8D8C).
// - The near-fall cue is hud_near_fall_message and the sounds are 40 and 41 (Revenge -1, -1); the count sound
//   is a u32 table at 0x800E74F0.
// - At three the pinned man is eliminated through wrestler_out_ends_match (match over: 0x102000, returns 1;
//   else 0x2000, returns 0) and the function returns at once: no match_end_start, and the clock,
//   A_PIN_SHOWN and A_PIN_SLOT are left as they are.
// What it does:
// - Without a counted slot: while the count-out count is still at its start value, the first slot
//   in use with flags_lo 0x400 (being counted) becomes the counted one.
// - With one, while it has flags_lo 0x400: its pin clock runs at 30 a second, each new second shows
//   the count (and, under 50 health, a sound); the third records the pinfall.
// - When the 0x400 flag is gone: a near fall (2 counts and 20+ ticks) cues the HUD and, under 50
//   health, sounds 40 and 41; then the clock and the count reset.
s32 referee_count_tick() {
    if (mem_s8(A_PIN_SLOT) == -1) {
        // g_countout_left still at A_COUNTOUT_COUNTS[g_countout_setting]: no ring-out count running.
        if (mem_s8(A_COUNTOUT_COUNTS + (s32)mem_s8(A_COUNTOUT_SETTING)) != mem_s8(A_COUNTOUT_LEFT))
            return 0;
        for (s16 i = 0; i < 4; i++) {
            if (g_wrestlers[i].roster_id == -1)  // no wrestler in this slot
                continue;
            if (g_wrestlers[i].flags_lo & flags_lo::PinCount) {  // being counted (64-bit test, high half & 0)
                mem_w8(A_PIN_SLOT, (u8)i);
                return 0;
            }
        }
        return 0;
    }
    s8 slot = mem_s8(A_PIN_SLOT);
    // the original does not check
    if ((u32)slot >= 4) WT_UNDECOMPILED("referee_count_tick: counted slot out of range");
    if (g_wrestlers[slot].flags_lo & flags_lo::PinCount) {  // still being counted
        clock_tick(A_PIN_COUNTS + 6 * (s32)mem_s8(A_PIN_SLOT), 30);
        // The count is the clock's seconds (s16 at +2), compared with the s8 count shown.
        if (mem_s16(A_PIN_COUNTS + 6 * (s32)mem_s8(A_PIN_SLOT) + 2) == mem_s8(A_PIN_SHOWN))
            return 0;
        mem_w8(A_PIN_SHOWN, (u8)mem_s16(A_PIN_COUNTS + 6 * (s32)mem_s8(A_PIN_SLOT) + 2));
        hud_count_show(mem_s8(A_PIN_SHOWN));
        slot = mem_s8(A_PIN_SLOT);
        if (g_wrestlers[slot].health < 50)
            // sfx_play_slot(slot, code): code from the u32 table 0x800E74F0 by the count (taken as s16).
            host_sfx_slot(mem_s8(A_PIN_SLOT), (s16)mem_u32(0x800E74F0 + 4 * (s32)mem_s8(A_PIN_SHOWN)));
        if (mem_s8(A_PIN_SHOWN) != 3)
            return 0;
        // The pinfall. Only bytes 0-1 / 0-2 of these are written; the rest is whatever is on the stack.
        s8 winners[4], losers[4];
        slot = mem_s8(A_PIN_SLOT);
        winners[0] = g_wrestlers[slot].pair_other;  // the one pinning
        winners[1] = -1;
        losers[0] = mem_s8(A_PIN_SLOT);
        losers[1] = -1;
        losers[2] = -1;
        if (wrestler_out_ends_match(losers[0])) {  // the fall ends the match
            match_record_fall(winners, losers, result_cause::Pinfall | result_cause::MatchOver);
            return 1;
        }
        match_record_fall(winners, losers, result_cause::Pinfall);
        return 0;
    }
    // The count is broken.
    hud_count_hide();
    u32 clock = A_PIN_COUNTS + 6 * (s32)mem_s8(A_PIN_SLOT);
    if (mem_s16(clock + 2) == 2 && mem_s16(clock + 4) >= 20) {  // a near fall: 2 counts and 20 ticks
        hud_near_fall_message();
        slot = mem_s8(A_PIN_SLOT);
        if (g_wrestlers[slot].health < 50) {
            host_sfx_slot(mem_s8(A_PIN_SLOT), 40);
            host_sfx_slot(mem_s8(A_PIN_SLOT), 41);
        }
    }
    clock_set(A_PIN_COUNTS + 6 * (s32)mem_s8(A_PIN_SLOT), 0, 0);
    mem_w8(A_PIN_SHOWN, 0);
    mem_w8(A_PIN_SLOT, 0xFF);
    return 0;
}

// N64 0x800B2680: the ring-out count, every frame of play. Returns match_result's answer when the
// count runs out, else 0.
// Revenge: countout_tick (0x800B9194).
// - Ring-outs are off by rule 0x4 (u16 g_match_rules).
// - "Outside" is a present slot on the floor (flags_lo 0x10) that is not out (flags_lo 0x100), and in a
//   team match (g_match_type 0x200) also legal (flags_lo 0x2).
// - Nobody outside calls countout_reset (Revenge inlines it); no match_play_stopped test.
// - At 0 it returns match_result(0x10000)'s s32 answer as it is.
// What it does:
// - Off (setting 0), rule 0x4, or a referee count running (A_PIN_SLOT != -1): 0.
// - Nobody outside: countout_reset, 0.
// - Somebody outside: the clock runs at 30 ticks a second; a count comes every 4 seconds with fewer
//   than 3 left, 3 with 3-5, else 2: the count drops, the clock restarts, the HUD shows the counts made;
//   at 0 left, match_result(0x10000) (count-out).
s32 countout_tick() {
    if (mem_s8(A_COUNTOUT_SETTING) == countout::Off)  // ring-out count off
        return 0;
    if (mem_u16(A_MATCH_RULES) & match_rules::InRingOnly)  // ring-out count off
        return 0;
    if (mem_s8(A_PIN_SLOT) != -1)  // the referee is counting a pin
        return 0;
    s16 i;
    for (i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // empty slot
            continue;
        // (flags_hi & 0) || (flags_lo & Out): out of the match
        if (w->flags_lo & flags_lo::Out)
            continue;
        // (flags_hi & 0) || (flags_lo & OnFloor)
        if (!(w->flags_lo & flags_lo::OnFloor))
            continue;
        if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {  // two teams: only the legal man counts
            // (flags_hi & 0) || (flags_lo & Legal)
            if (!(w->flags_lo & flags_lo::Legal))
                continue;
        }
        break;
    }
    if (i == 4) {
        countout_reset();
        return 0;
    }
    clock_tick(A_COUNTOUT_CLOCK, 30);
    s16 seconds_per_count;
    if (mem_s8(A_COUNTOUT_LEFT) < 3)
        seconds_per_count = 4;
    else if (mem_s8(A_COUNTOUT_LEFT) < 6)
        seconds_per_count = 3;
    else
        seconds_per_count = 2;
    if (mem_s16(A_COUNTOUT_CLOCK + 2) != seconds_per_count)  // the clock's seconds
        return 0;
    mem_w8(A_COUNTOUT_LEFT, (u8)(mem_s8(A_COUNTOUT_LEFT) - 1));
    clock_set(A_COUNTOUT_CLOCK, 0, 0);
    // counts made = the setting's length - counts left (an s8 stack byte)
    s8 counts_made = (s8)(mem_s8(A_COUNTOUT_COUNTS + (s32)mem_s8(A_COUNTOUT_SETTING)) - mem_s8(A_COUNTOUT_LEFT));
    hud_countout_number(counts_made);
    if (mem_s8(A_COUNTOUT_LEFT) != 0)
        return 0;
    return match_result(result_cause::CountOut);
}

// N64 0x800B2BAC: records a fall: the fall history entry, the result word with its team and
// per-slot winner / loser bits, the winners' and losers' flags, the health margin, the announcement.
// Revenge: match_record_fall (0x800B9730).
// - Three arguments (no record_stats, no result_stats_record).
// - The history entry is written at g_fall_count (which is not zeroed first) from the match clock, and
//   its result word is written at the same index after the bits are in.
// - The team bit is from the first winner's flags_lo 0x20000000 (TeamA: 0x100, else 0x200).
// - Winners get flags_lo 0x80, losers flags_lo 0x100 and lose LEGAL (0x2) with no br_next_entrant.
// - The sums and counts are s16 locals; the margin is scaled by / 255.0 * 100.0 (f64).
// - No 0x8007E2B4 byte for a match-ending code.
// What it does:
// - g_fall_history[g_fall_count]: match clock minutes (+0), seconds (+2), the first loser's
//   fall_move (+4; -1 without a loser);
// - g_match_result = result; in a team match (0x200) with a winner and a loser, | 0x100 when the
//   first winner has flags_lo 0x20000000 (team A), else | 0x200;
// - flags_lo 0x80 (won) cleared on all four;
// - up to two winners: their bit (u16 table 0x800E745C) into the result, flags_lo 0x80, their health
//   summed; the sum becomes the average;
// - up to three losers: their bit (0x800E7464), flags_lo 0x100 (out), LEGAL cleared, health summed
//   and averaged;
// - the result word into the history entry (+8); result_hook_stub; A_HEALTH_GAP = winners'
//   average - losers' average, floored at 0, / 255 * 100; g_fall_count + 1; hud_result_message.
void match_record_fall(s8 *winners, s8 *losers, u32 result) {
    mem_w16(A_FALL_HISTORY + 12 * (s32)mem_s16(A_FALL_COUNT), mem_u16(A_MATCH_CLOCK));      // minutes
    mem_w16(A_FALL_HISTORY + 12 * (s32)mem_s16(A_FALL_COUNT) + 2, mem_u16(A_MATCH_CLOCK + 2));  // seconds
    if (losers[0] != -1) {
        // the original does not check
        if ((u32)(s32)losers[0] >= 4) WT_UNDECOMPILED("match_record_fall: loser slot out of range");
        mem_w16(A_FALL_HISTORY + 12 * (s32)mem_s16(A_FALL_COUNT) + 4, (u16)g_wrestlers[losers[0]].fall_move);
    } else {
        mem_w16(A_FALL_HISTORY + 12 * (s32)mem_s16(A_FALL_COUNT) + 4, 0xFFFF);
    }
    mem_w32(A_MATCH_RESULT, result);
    if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {  // two teams
        if (winners[0] != -1 && losers[0] != -1) {
            // the original does not check
            if ((u32)(s32)winners[0] >= 4) WT_UNDECOMPILED("match_record_fall: winner slot out of range");
            // (flags_hi & 0) || (flags_lo & TeamA): the winner is on team A
            if (g_wrestlers[winners[0]].flags_lo & flags_lo::TeamA)
                mem_w32(A_MATCH_RESULT, mem_u32(A_MATCH_RESULT) | result_cause::TeamAWon);
            else
                mem_w32(A_MATCH_RESULT, mem_u32(A_MATCH_RESULT) | result_cause::TeamBWon);
        }
    }
    // 64-bit and on each record (unrolled in the original): flags_hi & -1, flags_lo & ~0x80
    g_wrestlers[0].flags_lo &= ~(u32)flags_lo::WonFall;
    g_wrestlers[1].flags_lo &= ~(u32)flags_lo::WonFall;
    g_wrestlers[2].flags_lo &= ~(u32)flags_lo::WonFall;
    g_wrestlers[3].flags_lo &= ~(u32)flags_lo::WonFall;
    s16 n_win = 0;
    s16 sum_win = 0;
    for (s16 k = 0; k < 2; k++) {
        if (*winners == -1)  // (the pointer only moves past a present entry)
            continue;
        // the original does not check
        if ((u32)(s32)*winners >= 4) WT_UNDECOMPILED("match_record_fall: winner slot out of range");
        // the slot's winner bit
        mem_w32(A_MATCH_RESULT, mem_u32(A_MATCH_RESULT) | mem_u16(A_WIN_BITS + 2 * (s32)*winners));
        g_wrestlers[*winners].flags_lo |= flags_lo::WonFall;
        sum_win = (s16)(sum_win + g_wrestlers[*winners].health);
        n_win++;
        winners++;
    }
    if (n_win != 0)
        sum_win = (s16)WT_DIV((s32)sum_win, (s32)n_win);
    s16 n_lose = 0;
    s16 sum_lose = 0;
    for (s16 k = 0; k < 3; k++) {
        if (*losers == -1)
            continue;
        // the original does not check
        if ((u32)(s32)*losers >= 4) WT_UNDECOMPILED("match_record_fall: loser slot out of range");
        // the slot's loser bit
        mem_w32(A_MATCH_RESULT, mem_u32(A_MATCH_RESULT) | mem_u16(A_LOSE_BITS + 2 * (s32)*losers));
        g_wrestlers[*losers].flags_lo |= flags_lo::Out;
        g_wrestlers[*losers].flags_lo &= ~(u32)flags_lo::Legal;  // 64-bit and: hi & -1, lo & -3
        sum_lose = (s16)(sum_lose + g_wrestlers[*losers].health);
        n_lose++;
        losers++;
    }
    if (n_lose != 0)
        sum_lose = (s16)WT_DIV((s32)sum_lose, (s32)n_lose);
    mem_w32(A_FALL_HISTORY + 12 * (s32)mem_s16(A_FALL_COUNT) + 8, mem_u32(A_MATCH_RESULT));
    result_hook_stub();
    mem_w16(A_HEALTH_GAP, (u16)(s16)(sum_win - sum_lose));
    if (mem_s16(A_HEALTH_GAP) < 0)
        mem_w16(A_HEALTH_GAP, 0);
    // f64 255.0 (0x800E84B0), then f64 100.0; cvt.w.d with the rounding mode set to truncate
    mem_w16(A_HEALTH_GAP, (u16)(s32)((f64)mem_s16(A_HEALTH_GAP) / 255.0 * 100.0));
    mem_w16(A_FALL_COUNT, (u16)(mem_s16(A_FALL_COUNT) + 1));
    hud_result_message(mem_u32(A_MATCH_RESULT));
}

// N64 0x800B3400: sets the four wrestlers up when a match starts: slot, roster word, health and
// body-region conditions carried over from the last match (g_match_results), timers, AI, CPU / team
// / bleeding / torn-mask bits, start spots, opponent and partner by match type, move statistics;
// then everyone faces its opponent, the tag-in health is noted and ten bytes at 0x80061FD0 cleared.
// Revenge: match_init_wrestlers (0x800BAC30).
// - Much more is done here per slot (no wrestler_reset: the record's fields, the carried-over health /
//   regions / injury region, health_regen and spirit_update resets, attrs, ai_learn_reset, the
//   per-slot counters, ai_state_init, the move statistics).
// - The bits come from g_match_results' flags byte; no run-ins or ringside allies.
// - Singles and battle royal (0x500) share one spot table and opponent slot ^ 1; facing is always
//   toward the opponent.
// - No run-in hold-back, entrant counters, pad remap or fall tallies.
// - tag_in_health_init and the 0x80061FD0 bytes are new.
// What it does:
// - Per slot: slot, roster word (low half of g_roster_slots[i]), spirit 50, state and step 0,
//   hits_taken 0, escape 0, y 90 (the mat), pair links cleared;
// - health and health_max = results[0]; region[0..4] = results[1], [4], [2], [3], [5]; the injury
//   region = results[7]; health_regen(w, 0); spirit_update(w, 0); attrs = the slot's move-set
//   header; ai_learn_reset; pins, ring kick-outs, TKO staggers 0, meter 30; ai_state_init;
// - flags = 1 (CPU) when table 0x800E7508[i] meets the match type, else 0; TEAM_A (flags_lo
//   0x20000000) by table 0x800E7454; flags_hi 0x8000 (mask torn) and flags_lo 0x40000000 (bleeding)
//   from results[6] bits 2 / 1;
// - singles or battle royal (0x500): legal in the ring (flags_lo 0x6), spot table 0x800E7510,
//   opponent slot ^ 1;
// - two teams (0x200): partner slot ^ 1 (slot 2 alone when slot 3 is empty: itself, at the second
//   singles spot); spot table 0x800E7530; under rule 0x40 all four legal in the ring facing
//   slot ^ 2 (slot 1 faces 2 when slot 3 is empty), else slots 0 and 2 legal in the ring, 1 and
//   3 only 0x4, opponent (slot & 2) ^ 2; a teammate on the same pad as its partner is CPU-controlled
//   (odd slots under rule 0x40, the illegal man otherwise);
// - the slot's 58 move statistics pairs to 0.
void match_init_wrestlers() {
    for (s16 i = 0; i < 4; i++) {
        g_wrestlers[i].slot = (s8)i;
        g_wrestlers[i].roster_id = (s16)mem_s32(A_ROSTER_SLOTS + 4 * (s32)i);  // lw, stored as a halfword
        g_wrestlers[i].spirit = 50;
        g_wrestlers[i].state = 0;
        g_wrestlers[i].state_step = 0;
        g_wrestlers[i].hits_taken = 0;
        g_wrestlers[i].escape = 0;
        g_wrestlers[i].pos.y = 90.0f;  // on the mat
        g_wrestlers[i].pair_other = 0;
        g_wrestlers[i].third_slot = 0;
        g_wrestlers[i].pair_slot = -1;
        g_wrestlers[i].pair_slot2 = -1;
        // Carried over from the last match (g_match_results, 8 bytes a slot).
        u32 results = A_MATCH_RESULTS + 8 * (s32)i;
        g_wrestlers[i].health_max = (s16)mem_u8(results + 0);
        g_wrestlers[i].health = (s16)mem_u8(results + 0);
        g_wrestlers[i].region[0] = mem_u8(results + 1);
        g_wrestlers[i].region[1] = mem_u8(results + 4);
        g_wrestlers[i].region[2] = mem_u8(results + 2);
        g_wrestlers[i].region[3] = mem_u8(results + 3);
        // (stored twice in the original, both lbu). The first store goes through a u8 view of the s8 byte (same
        // byte, same value) so the host compiler can still drop the second load, as before region became s8.
        reinterpret_cast<u8 &>(g_wrestlers[i].region[4]) = mem_u8(results + 5);
        g_wrestlers[i].region[4] = mem_u8(results + 5);
        mem_w8(A_WEAKEST_REGION + (s32)i, mem_u8(results + 7));
        health_regen(&g_wrestlers[i], 0);           // op 0: reset
        spirit_update(&g_wrestlers[i], 0);   // op 0: reset
        g_wrestlers[i].attrs = A_ATTRS + 32 * (s32)i;  // the slot's move-set header (RDRAM address)
        ai_learn_reset((s8)i);
        mem_w16(A_PINS_TAKEN + 2 * (s32)i, 0);
        mem_w16(A_PIN_KICKOUTS + 2 * (s32)i, 0);
        mem_w16(A_TKO_KNOCKDOWNS + 2 * (s32)i, 0);   // TKO staggers so far (s16[4], frame_loop.md)
        mem_w16(A_COMBO_METER + 2 * (s32)i, 30);  // the 30-200 meter (s16[4], moves.md)
        ai_state_init((s8)i);
        if (mem_u16(0x800E7508u + 2 * (s32)i) & mem_u16(A_MATCH_TYPE)) {  // per-slot CPU mask by match type
            g_wrestlers[i].flags_hi = 0;
            g_wrestlers[i].flags_lo = flags_lo::CpuControlled;
        } else {
            g_wrestlers[i].flags_hi = 0;
            g_wrestlers[i].flags_lo = 0;
        }
        if (mem_u16(A_TEAM_A_TYPE_BITS + 2 * (s32)i) & mem_u16(A_MATCH_TYPE))  // per-slot team mask
            g_wrestlers[i].flags_lo |= flags_lo::TeamA;
        if (mem_u8(results + 6) & match_results_flags::MaskTorn)
            g_wrestlers[i].flags_hi |= flags_hi::MaskTorn;
        if (mem_u8(results + 6) & match_results_flags::Bled)
            g_wrestlers[i].flags_lo |= flags_lo::Bled;
        // one-on-one or everyone for themselves
        if (mem_u16(A_MATCH_TYPE) & (match_type::Singles | match_type::Elimination)) {
            g_wrestlers[i].flags_lo |= (flags_lo::Legal | flags_lo::InRing);
            g_wrestlers[i].pos.x = mem_f32(0x800E7510u + 8 * (s32)i);  // start spots (x, z), slot 0: -180, -180
            g_wrestlers[i].pos.z = mem_f32(0x800E7514u + 8 * (s32)i);
            g_wrestlers[i].opponent = (s8)(i ^ 1);
        }
        if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {  // two teams
            g_wrestlers[i].partner = (s8)(i ^ 1);
            if (i == 2 && mem_s32(A_ROSTER_SLOTS + 12) == -1)  // handicap: slot 3 empty
                g_wrestlers[i].partner = 2;
            if (i == 2 && mem_s32(A_ROSTER_SLOTS + 12) == -1) {
                g_wrestlers[i].pos.x = mem_f32(0x800E7518u);  // slot 1's singles spot (180, 180)
                g_wrestlers[i].pos.z = mem_f32(0x800E751Cu);
            } else {
                g_wrestlers[i].pos.x = mem_f32(0x800E7530u + 8 * (s32)i);  // tag start spots, slot 0: -120, -180
                g_wrestlers[i].pos.z = mem_f32(0x800E7534u + 8 * (s32)i);
            }
            if (mem_u16(A_MATCH_RULES) & match_rules::NoTag) {  // all four in the ring
                g_wrestlers[i].flags_lo |= (flags_lo::Legal | flags_lo::InRing);
                g_wrestlers[i].opponent = (s8)(i ^ 2);
                if (i == 1 && mem_s32(A_ROSTER_SLOTS + 12) == -1)
                    g_wrestlers[i].opponent = 2;
            } else {
                if (i == 0 || i == 2)
                    g_wrestlers[i].flags_lo |= (flags_lo::Legal | flags_lo::InRing);
                else
                    g_wrestlers[i].flags_lo |= flags_lo::InRing;
                g_wrestlers[i].opponent = (s8)((i & 2) ^ 2);
            }
            // A teammate on the same pad as its partner is CPU-controlled (g_slot_pad: s32[4]).
            if (mem_u16(A_MATCH_RULES) & match_rules::NoTag) {
                if ((i & 1) && mem_s32(A_SLOT_PAD + 4 * (s32)(i ^ 1)) == mem_s32(A_SLOT_PAD + 4 * (s32)i))
                    g_wrestlers[i].flags_lo |= flags_lo::CpuControlled;
            } else {
                // (flags_hi & 0) || (flags_lo & Legal): not legal
                if (!(g_wrestlers[i].flags_lo & flags_lo::Legal) &&
                    mem_s32(A_SLOT_PAD + 4 * (s32)(i ^ 1)) == mem_s32(A_SLOT_PAD + 4 * (s32)i))
                    g_wrestlers[i].flags_lo |= flags_lo::CpuControlled;
            }
        }
        for (s16 k = 0; k < 58; k++) {  // the slot's move statistics: 58 categories x 2 words
            mem_w32(A_MOVE_STATS + 464 * (s32)i + 8 * (s32)k, 0);
            mem_w32(A_MOVE_STATS + 464 * (s32)i + 8 * (s32)k + 4, 0);
        }
    }
    for (s16 i = 0; i < 4; i++) {
        s8 opponent_slot = g_wrestlers[i].opponent;
        // the original does not check
        if ((u32)(s32)opponent_slot >= 4) WT_UNDECOMPILED("match_init_wrestlers: opponent slot out of range");
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } toward;  // vec_xz_dist_angle's out record (sp+28; the angle at +0x0C)
        vec_xz_dist_angle(&g_wrestlers[i].pos, &g_wrestlers[opponent_slot].pos, &toward);
        g_wrestlers[i].facing = toward.angle;
    }
    tag_in_health_init();
    for (u32 k = 0; k < 10; k++)  // ? ten bytes at 0x80061FD0 (unrolled in the original); unnamed
        mem_w8(0x80061FD0u + k, 0);
}

// N64 0x8009AD78: frees the pause menu: clears 0x800F01D0, frees and clears the three words at 0x800F02A0,
// then releases the text objects of the 12-byte records at 0x800F02B0 (13 of them, then the first 2 again)
// and at 0x800F0368 (4).
// Revenge: pause_menu_free (0x800998EC). The first two steps match; where Revenge frees 35 pause files, World
// Tour releases text objects (text_release on each record's +8 word) in three runs, and the second run
// releases the first two records of the first again.
void pause_menu_free() {
    mem_w32(A_PAUSE_NODE_DL, 0);
    for (u32 buffer_at = A_PAUSE_DLS; buffer_at < 0x800F02AC; buffer_at += 4) {  // u32[3]: display lists
        heap_free(mem_u32(buffer_at));
        mem_w32(buffer_at, 0);
    }
    for (u32 rec = A_PAUSE_TEXTS; rec < A_PAUSE_TEXTS_END; rec += 12)  // 13 records: their text objects (+8)
        text_release(mem_u32(rec + 8));
    for (u32 rec = A_PAUSE_TEXTS; rec < 0x800F02C8; rec += 12)  // ? the first 2 again, not the help texts 0x800F0350
        text_release(mem_u32(rec + 8));
    for (u32 rec = A_PAUSE_PLAYER_TEXTS; rec != A_PAUSE_WORD_398; rec += 12)  // 4 records
        text_release(mem_u32(rec + 8));
}

// N64 0x8009DEE8: sets a match clock (s16 minutes, s16 seconds, s16 ticks, in RDRAM) to minutes:seconds and
// 0 ticks.
// Revenge: clock_set (0x800DA8B4). No difference found.
void clock_set(u32 clock, s16 minutes, s16 seconds) {
    mem_w16(clock + 0, (u16)minutes);
    mem_w16(clock + 2, (u16)seconds);
    mem_w16(clock + 4, 0);
}

// N64 0x800AA3F8: state 0x14: a crash into the corner. The wrestler is put on the corner spot for its dir,
// plays animation 3008 and turns toward the side's angle; at the end of the animation the generic move 12 hits
// the wrestler itself, it faces the side's second angle and goes to 0x27 at once.
// Revenge: state_15_turning_in_corner (0x800A0044). The tables are 0x800E7010 (f32 x, z per dir), 0x800E7050
// and 0x800E7060 (s32 per dir); animation 3008 (3842 there); on arriving it counts statistic 37, a use of
// it (move_use_count) and statistic 38, where Revenge counts 77 and a use of it.
// - Every frame: keep_in_bounds_self(2.0, 0, 2).
// - Step 0: pos.x / pos.z from the corner spot for dir, animation 3008 (mode 0), turn toward the s32 at
//   0x800E7050 + 4 x dir by 341; when there: move_stat_count(w, NULL, 37), move_use_count,
//   move_stat_count(w, NULL, 38), step 1.
// - Step 1: at the end of the animation: generic move 12, apply_damage(w, w, w), facing from the s32 at
//   0x800E7060 + 4 x dir, state 0x27 now.
void state_14_turning_in_corner() {
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        // 0x800E7010: corner positions (f32 x, z per dir, 8 bytes each); dir is not checked by the original.
        g_cur_wrestler->pos.x = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)g_cur_wrestler->dir);
        g_cur_wrestler->pos.z = mem_f32(A_CORNER_SPOTS_Z + 8u * (u32)(s32)g_cur_wrestler->dir);
        wrestler_set_anim(g_cur_wrestler, 3008, 0);
        // s32 per dir at 0x800E7050 (Revenge's 0x800E3CB0 table)
        if (wrestler_turn_toward(g_cur_wrestler, mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir), 341, 0)
            != 0) {
            move_stat_count(g_cur_wrestler, nullptr, 37);
            move_use_count(g_cur_wrestler);
            move_stat_count(g_cur_wrestler, nullptr, 38);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
    } else if (step == 1) {
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 12);  // generic move 12
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);  // result unused
        // s32 per dir at 0x800E7060 (Revenge's 0x800E3CC0 table)
        g_cur_wrestler->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
    }
}

// N64 0x800B118C: the bit mask of the wrestlers still in the match.
// - Bit 1 << i for each slot with a roster entry (g_roster_slots[i] != -1), not out (flags_lo 0x100) and legal
//   (flags_lo 0x2).
// - 0x10 more when one of them has flags_hi 0x800.
// Revenge: wrestlers_status_bits (0x800B8278).
u16 match_alive_mask() {
    u16 mask = 0;
    u16 bit = 1;
    for (s16 i = 0; i < 4; i++) {
        if (mem_s32(A_ROSTER_SLOTS + 4u * (u32)(s32)i) != -1) {
            Wrestler *w = &g_wrestlers[i];
            // The flag tests are 64-bit ands over flags_hi:flags_lo with a zero high mask.
            if (!(w->flags_lo & flags_lo::Out) && (w->flags_lo & flags_lo::Legal)) {  // not out, legal
                mask = (u16)(mask | bit);
                if (w->flags_hi & flags_hi::InHold)  // in a pin or hold (the low half of the 64-bit mask is 0)
                    mask = (u16)(mask | 0x10);
            }
        }
        bit = (u16)(bit << 1);
    }
    return mask;
}

// N64 0x800B1FFC: the tag partner (idx ^ 1) of an eliminated wrestler takes over: it becomes legal (flags_lo
// 0x2), and when exactly one of the two is CPU-controlled (flags_lo 0x1) both CPU flags flip, so the human
// controls the partner.
void tag_partner_takes_over(s8 idx) {
    s8 partner = (s8)(idx ^ 1);
    if ((u32)(s32)idx >= 4)
        WT_UNDECOMPILED("tag_partner_takes_over: slot out of range");  // the original does not check
    g_wrestlers[partner].flags_lo |= flags_lo::Legal;  // 64-bit or, high word kept
    // 64-bit xor of the two flag words, masked with 0:1.
    if (((g_wrestlers[partner].flags_lo & flags_lo::CpuControlled) ^ (g_wrestlers[idx].flags_lo & flags_lo::CpuControlled)) != 0) {
        g_wrestlers[idx].flags_lo ^= flags_lo::CpuControlled;
        g_wrestlers[partner].flags_lo ^= flags_lo::CpuControlled;
    }
}

// N64 0x800B2628: no count-out under way: hides the count-out digits, sets the count-out clock to 0:00 and the
// counts left to the ring-out setting's count length.
// Revenge: countout_reset (0x800B9148). No difference found.
void countout_reset() {
    hud_countout_hide();
    clock_set(A_COUNTOUT_CLOCK, 0, 0);
    // counts left = A_COUNTOUT_COUNTS[g_countout_setting] (lb of both: signed)
    mem_w8(A_COUNTOUT_LEFT, (u8)mem_s8(A_COUNTOUT_COUNTS + (u32)(s32)mem_s8(A_COUNTOUT_SETTING)));
}

// N64 0x800B28BC: the match clock, once per frame: ticks it at 30 per second and draws it.
// - With no time limit (g_time_limit_setting 0) it goes back to 0:00 at 60 minutes.
// - With one, reaching g_time_limit_minutes[setting] ends the match with reason 0x4000 (time limit) and returns
//   match_result's result.
// - Otherwise returns 0.
// Revenge: match_clock_tick (0x800B93B0).
s32 match_clock_tick() {
    clock_tick(A_MATCH_CLOCK, 30);
    if (mem_s8(A_TIME_LIMIT_SETTING) == time_limit::None) {
        if (mem_s16(A_MATCH_CLOCK + 0) == 60)  // minutes
            clock_set(A_MATCH_CLOCK, 0, 0);
        hud_clock_draw(mem_s16(A_MATCH_CLOCK + 2), mem_s16(A_MATCH_CLOCK + 0));  // seconds, minutes
        return 0;
    }
    hud_clock_draw(mem_s16(A_MATCH_CLOCK + 2), mem_s16(A_MATCH_CLOCK + 0));
    // g_time_limit_minutes (s8, lb) indexed by the setting (lb, not checked).
    if (mem_s8(A_TIME_LIMIT_MINUTES + (u32)(s32)mem_s8(A_TIME_LIMIT_SETTING)) == mem_s16(A_MATCH_CLOCK + 0))
        return match_result(result_cause::TimeUp);  // v0 left from match_result
    return 0;
}

// N64 0x800B29A0: ends the fall of every wrestler whose flags (flags_hi:flags_lo, a 64-bit mask passed as two
// words) meet hi_mask:lo_mask: clears those bits, records the result with its pair_other as the winner, and
// returns 1 when one of them ended the match (wrestler_out_ends_match), else 0.
// - Result: 0x8000 for lo_mask 0x40 (TKO), 0x1000 for lo_mask 0x20 (submission), both only with hi_mask 0.
// - Per wrestler i (0-3) with a bit set: winners {pair_other, -1}, losers {i, -1, -1}; wrestler_out_ends_match(i)
//   true: match_record_fall(winners, losers, result | 0x100000) and the count goes up; else without 0x100000.
// Revenge: match_end (0x800B955C).
s32 match_check_finish_flags(u32 hi_mask, u32 lo_mask) {
    // ? the result word is left uninitialised in the original for other masks (callers pass only 0:0x40 and
    // 0:0x20); 0 here.
    u32 result = 0;
    s16 ended = 0;
    if (hi_mask == 0 && lo_mask == flags_lo::Tko)
        result = result_cause::Tko;
    if (hi_mask == 0 && lo_mask == flags_lo::Submitted)
        result = result_cause::Submission;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if ((w->flags_hi & hi_mask) == 0 && (w->flags_lo & lo_mask) == 0)
            continue;
        w->flags_lo &= ~lo_mask;
        w->flags_hi &= ~hi_mask;
        s8 winners[2];
        s8 losers[3];
        winners[0] = w->pair_other;  // lb +0x341
        winners[1] = -1;
        losers[0] = (s8)i;
        losers[1] = -1;
        losers[2] = -1;
        if (wrestler_out_ends_match(losers[0]) != 0) {
            match_record_fall(winners, losers, result | result_cause::MatchOver);
            ended = (s16)(ended + 1);
        } else {
            match_record_fall(winners, losers, result);
        }
    }
    if (ended != 0)
        return 1;
    return 0;
}

// N64 0x800B31F8: marks wrestler idx out (flags_lo 0x100) and returns whether the match is over:
// - one-on-one (g_match_type 0x100): yes;
// - two teams (0x200): with elimination tag (g_match_rules 0x80) yes when the partner (idx ^ 1) is absent
//   (roster_id -1) or out too, else the partner takes over (tag_partner_takes_over) and no; without it yes;
// - otherwise: yes when fewer than 2 wrestlers are present (roster_id != -1) and not out.
// Revenge: wrestler_out_ends_match (0x800BA578).
s32 wrestler_out_ends_match(s8 idx) {
    if ((u32)(s32)idx >= 4)
        WT_UNDECOMPILED("wrestler_out_ends_match: slot out of range");  // the original does not check
    g_wrestlers[idx].flags_lo |= flags_lo::Out;  // 64-bit or, high word kept
    if (mem_u16(A_MATCH_TYPE) & match_type::Singles)
        return 1;
    if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {
        if (!(mem_u16(A_MATCH_RULES) & match_rules::EliminationTag))
            return 1;
        s8 partner = (s8)(idx ^ 1);
        Wrestler *teammate = &g_wrestlers[partner];
        // absent or out (64-bit test, high mask 0)
        if (teammate->roster_id == -1 || (teammate->flags_lo & flags_lo::Out))
            return 1;
        tag_partner_takes_over(idx);
        return 0;
    }
    s16 remaining = 0;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (!(w->flags_lo & flags_lo::Out) && w->roster_id != -1)  // not out, present
            remaining = (s16)(remaining + 1);
    }
    if (remaining < 2)
        return 1;
    return 0;
}

// N64 0x800B4DD8: an empty hook called by match_record_fall: tests g_match_result bits 0x1000, 0x2000, 0x4000,
// 0x8000, 0x10000, 0x20000, 0x40000, 0x80000, 0x400, 0x800, 0x100, 0x200, 0x1, 0x2, 0x4, 0x8, 0x10, 0x20, 0x40,
// 0x80, 0x100000 in that order, each with an empty body (the code for each result was left out of the build).
// Revenge: nullsub_5 (0x800BC7D0).
void result_hook_stub() {
}

// N64 0x800B4FE0: match start flags (u16 at 0x800F16C2): sets the per-slot intro turns and the bell.
// - Bits 0x04 / 0x08 / 0x10 / 0x20 are set per slot (0-3) elsewhere as each wrestler's intro ends; this sets
//   the per-slot bits 0x40 / 0x80 / 0x100 / 0x200 from them and bit 0x01 (the bell: fight) once every slot
//   that takes part is through.
// - One-on-one waits on slots 0 and 1.
// - Two teams wait on all four (slot 3's 0x20 is set at once when g_roster_slots[3] is empty).
// - Everyone for themselves waits on all four.
// - The flag word is re-read before every test; each set is a read-modify-write of the u16.
void match_phase_flags() {
    using namespace match_start_flags;
    if (mem_u16(A_MATCH_TYPE) & match_type::Singles) {
        if (!(mem_u16(A_MATCH_START_FLAGS) & Slot1IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot1IntroTurn);
        u16 flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot0IntroDone) && (flags & Slot1IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot0IntroTurn);
        if ((mem_u16(A_MATCH_START_FLAGS) & (Slot0IntroDone | Slot1IntroDone)) == (Slot0IntroDone | Slot1IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | BellRung);  // both through: the bell
    }
    if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {
        if (mem_s32(A_ROSTER_SLOTS + 0xC) == -1)  // slot 3 empty: count it as through
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot3IntroDone);
        if (!(mem_u16(A_MATCH_START_FLAGS) & Slot2IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot2IntroTurn);
        u16 flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot3IntroDone) && (flags & Slot2IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot3IntroTurn);
        flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot0IntroDone) && (flags & (Slot2IntroDone | Slot3IntroDone)) == (Slot2IntroDone | Slot3IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot0IntroTurn);
        flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot1IntroDone) &&
            (flags & (Slot0IntroDone | Slot2IntroDone | Slot3IntroDone)) == (Slot0IntroDone | Slot2IntroDone | Slot3IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot1IntroTurn);
        if ((mem_u16(A_MATCH_START_FLAGS) & IntrosDone) == IntrosDone)
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | BellRung);  // all four through: the bell
    }
    if (mem_u16(A_MATCH_TYPE) & match_type::Elimination) {  // everyone for themselves
        if (!(mem_u16(A_MATCH_START_FLAGS) & Slot3IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot3IntroTurn);
        u16 flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot2IntroDone) && (flags & Slot3IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot2IntroTurn);
        flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot1IntroDone) && (flags & (Slot2IntroDone | Slot3IntroDone)) == (Slot2IntroDone | Slot3IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot1IntroTurn);
        flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot0IntroDone) &&
            (flags & (Slot1IntroDone | Slot2IntroDone | Slot3IntroDone)) == (Slot1IntroDone | Slot2IntroDone | Slot3IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot0IntroTurn);
        if ((mem_u16(A_MATCH_START_FLAGS) & IntrosDone) == IntrosDone)
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | BellRung);  // all four through: the bell
    }
}

// N64 0x800B5304: called once the match is decided: lists the winners and losers and returns the wrestler to
// follow.
// - Winners: g_match_result & the u16 bits at 0x800E745C[slot]; losers: the bits at 0x800E7464[slot].
// - With no winner or more than two: -1.
// - Else the first winner, unless that winner is CPU-controlled (flags_lo 0x1) and the first loser is not,
//   then the first loser.
// - In a two-team match the first winner's partner (slot ^ 1) gets flags_lo 0x80.
// Revenge: match_events (0x800BC7D8).
s8 match_events() {
    s16 i;
    s16 losers_count;
    s16 winners_count;
    // The original keeps winners as s8[2] at sp+20 and the result at sp+23, with no bound on the store: a
    // third or fourth winner would land in sp+22 / sp+23 (the result, written before it is read). Sized 4
    // here so the same stores stay in the array.
    s8 losers[4];   // sp+16; the original initialises 3 entries
    s8 winners[4];  // sp+20; the original initialises 2 entries
    s8 result;      // sp+23

    winners_count = 0;
    winners[0] = -1;
    winners[1] = -1;
    for (i = 0; i < 4; i++) {
        if (mem_u16(A_WIN_BITS + i * 2) & mem_u32(A_MATCH_RESULT))  // per-slot winner bit
            winners[winners_count++] = (s8)i;
    }
    losers_count = 0;
    losers[0] = -1;
    losers[1] = -1;
    losers[2] = -1;
    for (i = 0; i < 4; i++) {
        if (mem_u16(A_LOSE_BITS + i * 2) & mem_u32(A_MATCH_RESULT))  // per-slot loser bit
            losers[losers_count++] = (s8)i;
    }
    (void)losers_count;

    switch (winners_count) {
    case 0:
        return -1;
    case 1:
    case 2:
        break;
    default:
        return -1;
    }
    result = winners[0];
    // 64-bit flag test: the flags_hi half is masked with 0.
    if (g_wrestlers[winners[0]].flags_lo & flags_lo::CpuControlled) {  // the winner is CPU-controlled
        // The original does not check that there is a loser (losers[0] may be -1).
        if ((u32)losers[0] >= 4) WT_UNDECOMPILED("losers[0] out of range (unchecked in the original)");
        if (!(g_wrestlers[losers[0]].flags_lo & flags_lo::CpuControlled))  // the loser is human: follow the loser
            result = losers[0];
    }
    if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {  // two teams: mark the winner's partner
        // 64-bit OR of 0x80 into flags_hi:flags_lo (flags_hi rewritten unchanged).
        g_wrestlers[winners[0] ^ 1].flags_lo |= flags_lo::WonFall;
    }
    return result;
}
}  // namespace wt
