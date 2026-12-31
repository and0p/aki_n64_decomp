// The match frame: match_tick and the per-frame match rules around the wrestler updates (run-ins,
// the pin count, the clocks, the count-out, the fall causes).
#include "nm_globals.h"
#include "nm_host.h"
#include "nm_main_anim_setup.h"
#include "nm_strings.h"

namespace nm {

// N64 0x80138E80
void clock_init(s32 *clock_state, s32 minutes, s32 seconds) {
    clock_state[0] = minutes;
    clock_state[1] = seconds;
    clock_state[2] = 0;
}

// N64 0x80138E30: one frame on a (minutes, seconds, frames) clock; 1 when a second passed.
s32 clock_tick(s32 *clock_state, s32 frames_per_second) {
    if (++clock_state[2] < frames_per_second)
        return 0;
    clock_state[2] = 0;
    if (++clock_state[1] < 60)
        return 1;
    clock_state[1] = 0;
    clock_state[0]++;
    return 1;
}

// N64 0x800EE064: some wrestler in the match has misc_flags 0x8000.
s32 any_wrestler_leaving_area() {
    for (s32 i = 0; i < 4; i++) {
        if (g_wrestlers[i].roster_id != -1 && (g_wrestlers[i].misc_flags & misc_flags::LeavingArea))
            return 1;
    }
    return 0;
}

// N64 0x8011D5D0: brings slot `slot` in as side `side`'s ally when the side's run-in is armed.
s32 run_in_try(s32 slot, s32 side) {
    if (any_wrestler_leaving_area())
        return 0;
    if (g_match_flags[1] & match_flags1::MatchOver)
        return 0;
    Wrestler *w = &g_wrestlers[slot];
    if (w->roster_id != -1)
        return 0;
    if (!(w->role_flags & role_flags::RunIn))
        return 0;
    u32 cond = (g_match_type & match_type::Handicap) ? mem_u32(A_RUNIN_WHEN_SIDE1) : mem_u32(A_RUNIN_WHEN + 4 * side);
    u16 arm_bit = mem_u16(A_RUNIN_ARM_BITS + 2 * side);
    s32 go = 0;
    if (mem_u16(A_RUNIN_FLAGS) & arm_bit) {
        if (cond == run_in_when::Any)
            go = 1;
        else if (cond & run_in_when::AfterSeconds)
            go = !((g_match_clock[0] * 60 + g_match_clock[1]) < (s32)(cond & 0xFF));
        else if (cond & run_in_when::InArena)
            go = mem_s32(A_ARENA) == (s32)(cond & 0xFF);
    }
    if (!go)
        return 0;
    mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) & ~arm_bit);
    Wrestler *side_wrestler = &g_wrestlers[side];
    w->roster_id = side_wrestler->ally_id;
    side_wrestler->entrant_flags |= entrant_flags::AllyRanIn;
    wrestler_set_state_now(w, state::RunIn);
    w->state_step = 13;
    return 1;
}

// N64 0x8011D400: the run-in rolls, then the elimination re-entry of wrestlers on the floor.
void run_in_check() {
    if ((g_match_type & match_type::Singles) && (g_match_rules & match_rules::RunIns)) {
        s32 slot, side;
        if (chance_check(500)) {
            if (run_in_try(2, 0))
                return;
            slot = 3;
            side = 1;
        } else {
            if (run_in_try(3, 1))
                return;
            slot = 2;
            side = 0;
        }
        if (run_in_try(slot, side))
            return;
    }
    if ((g_match_type & match_type::Handicap) && run_in_try(3, 2))
        return;
    if (!(g_match_type & match_type::Elimination))
        return;
    if (any_wrestler_leaving_area())
        return;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (!(w->entrant_flags & entrant_flags::NextEntrantPending) || !(w->location & location::OnFloor))
            continue;
        if (!(w->state == state::Standing || w->state == state::LyingDown))
            continue;
        w->entrant_flags &= ~entrant_flags::NextEntrantPending;
        w->end_flags &= (u16)~end_flags::Out;
        wrestler_set_state_now(w, state::RunIn);
        if (!(g_match_rules & 0x40000))
            w->state_step = 4;
    }
}

// N64 0x80116378
void pin_count_reset(s32 slot) {
    mem_w32(A_PIN_SLOT, (u32)-1);
    mem_w32(A_PIN_SHOWN, 0);
    s32 count_clock[3];
    clock_init(count_clock, 0, 0);
    for (s32 i = 0; i < 3; i++)
        mem_w32(A_PIN_COUNTS + 12 * slot + 4 * i, (u32)count_clock[i]);
}

// N64 0x801163C4: the referee's pin count, one count a second while the pinned wrestler has
// pose_flags 0x400; three counts give end_flags 0x08. In guest-referee matches it does not count.
void referee_count_tick() {
    s32 slot = mem_s32(A_PIN_SLOT);
    if (slot != -1) {
        Wrestler *w = &g_wrestlers[slot];
        if (g_match_type & match_type::GuestReferee) {
            if (w->pose_flags & pose_flags::PinCount)
                goto find;
            host_hud("hud_count_hide", 0, 0);
            pin_count_reset(slot);
            goto find;
        }
        if (w->pose_flags & pose_flags::PinCount) {
            s32 count_clock[3];
            for (s32 i = 0; i < 3; i++)
                count_clock[i] = mem_s32(A_PIN_COUNTS + 12 * slot + 4 * i);
            clock_tick(count_clock, 30);
            for (s32 i = 0; i < 3; i++)
                mem_w32(A_PIN_COUNTS + 12 * slot + 4 * i, (u32)count_clock[i]);
            if (mem_s32(A_PIN_SHOWN) == count_clock[1])
                return;
            mem_w32(A_PIN_SHOWN, (u32)count_clock[1]);
            host_hud("hud_count_show", (s16)count_clock[1], 0);
            if (w->health < 50)
                host_sfx_slot(slot, mem_s16(A_CHANCE19_BY_RUNG + 4 * mem_s32(A_PIN_SHOWN) + 66));
            if (mem_s32(A_PIN_SHOWN) == 3) {
                w->end_flags |= end_flags::Pinned;
                pin_count_reset(slot);
            }
            return;
        }
        if (mem_s32(A_PIN_COUNTS + 12 * slot + 4) == 2 && mem_s32(A_PIN_COUNTS + 12 * slot + 8) >= 20) {
            host_hud("hud_near_fall_message", 0, 0);
            if (w->health < 50) {
                host_sfx_slot(slot, 73);
                host_sfx_slot(slot, -1);
            }
        }
        host_hud("hud_count_hide", 0, 0);
        pin_count_reset(mem_s32(A_PIN_SLOT));
        return;
    }
find:
    for (s32 i = 0; i < 4; i++) {
        if (!(g_wrestlers[i].pose_flags & pose_flags::PinCount))
            continue;
        if ((g_match_type & match_type::GuestReferee) || !(mem_u8(A_COUNTOUT) & countout_flags::Counting)) {
            mem_w32(A_PIN_SLOT, (u32)i);
            return;
        }
    }
}

// N64 0x80111F18: moves each wrestler's damage history on one entry (once a second).
void damage_history_tick() {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        w->damage_hist_pos = w->damage_hist_pos + 1;
        if (w->damage_hist_pos >= 30)
            w->damage_hist_pos = 0;
        mem_w8(w->damage_history + 2 * w->damage_hist_pos, 0);
        mem_w8(w->damage_history + 2 * w->damage_hist_pos + 1, 0);
    }
}

// N64 0x80116AC4: the clocks, the run-in roll (each second from minute 10), the time limit. Non-zero ends play.
s32 match_clock_tick() {
    clock_tick(g_run_clock, 30);
    if (clock_tick(g_match_clock, 30)) {
        damage_history_tick();
        if ((g_match_rules & match_rules::RunIns) && g_match_clock[0] >= 10) {
            s32 chance = 500;
            bool roll = true;
            if (g_match_type & match_type::Championship) {
                if (mem_u16(A_RUNIN_FLAGS) & runin_flags::ClockRolled)
                    roll = false;
                else {
                    mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | runin_flags::ClockRolled);
                    chance = 250;
                }
            }
            if (roll && chance_check(chance))
                mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | runin_flags::Side0Armed | runin_flags::Side1Armed);
        }
    }
    s8 limit = mem_s8(A_TIME_LIMIT);
    if (limit == time_limit::None) {
        if (g_match_clock[0] == 10000)
            clock_init(g_match_clock, 10000, 0);
        if (g_run_clock[0] == 60)
            clock_init(g_run_clock, 0, 0);
        host_hud("hud_clock_draw", (s16)g_run_clock[1], (s16)g_run_clock[0]);
        return 0;
    }
    // A time limit (option 1-7: 5 / 10 / 15 / 30 / 60 / 3 / 1 minutes, 0x80146574): the HUD shows the match
    // clock, counting down when falls are counted (rule 0x80000: ironman). At the limit a match type
    // 0x2000000 only flags the end (match flag 0x10); any other match is decided by match_result
    // (0x8000: a draw, a decision or the falls), whose result ends play. Read from the asm
    // 2026-11-03, not trace-checked.
    s32 limit_minutes = mem_s8(A_TIME_LIMITS + (u32)limit);
    s16 seconds_shown, minutes_shown;
    if (g_match_rules & match_rules::FallsCounted) {
        s32 minutes_left = limit_minutes - g_match_clock[0];
        s32 seconds_left = 60 - g_match_clock[1];
        if (seconds_left == 60) {
            seconds_shown = 0;
            minutes_shown = (s16)minutes_left;
        } else {
            seconds_shown = (s16)seconds_left;
            minutes_shown = (s16)(minutes_left - 1);
        }
    } else {
        seconds_shown = (s16)g_match_clock[1];
        minutes_shown = (s16)g_match_clock[0];
    }
    host_hud("hud_clock_draw", seconds_shown, minutes_shown);
    if (g_match_clock[0] != limit_minutes)
        return 0;
    if (g_match_type & match_type::Demo) {
        g_match_flags[1] |= match_flags1::TimeUp;
        return 1;
    }
    host_sfx(1);
    return match_result(result_cause::TimeUp, 0);
}

namespace {

// The count-out clock (minutes, seconds, frames) in the RAM image, copied for clock_tick.
void countout_clock_get(s32 count_clock[3]) {
    for (s32 i = 0; i < 3; i++)
        count_clock[i] = mem_s32(A_COUNTOUT_CLOCK + 4u * (u32)i);
}
void countout_clock_put(const s32 count_clock[3]) {
    for (s32 i = 0; i < 3; i++)
        mem_w32(A_COUNTOUT_CLOCK + 4u * (u32)i, (u32)count_clock[i]);
}

}  // namespace

// N64 0x801166B8: the count-out.
// - Op 0 (set-up): count-outs on (g_countout bit 0) when the option (0x800A9462) is not 0, then op 1.
// - Op 1 (restart): the count's clock cleared, counts left from the option (0x80146568: 0 / 10 / 20),
//   the number shown 0, g_countout bit 1 off, the HUD.
// - Op 3 (one count): the clock cleared, shown + 1, left - 1, the HUD number, bit 1 on once something
//   was counted.
// - Op 2 (every frame from match_tick): with count-outs on, in a ring arena (g_arena < 10), while a
//   legal man (role_flags 0x10) is off the ring and apron (location & 3 == 0) and play is not paused
//   (match_play_stopped):
//   - With counts left, outside guest-referee matches (the referee counts there) and while no pin is
//     being counted: the clock runs and a count comes every 2 seconds (6 or more left), 3 (3-5 left)
//     or 4 (fewer).
//   - With none left it is the count-out: under rule 0x80000 (falls counted) the bell and a fall for
//     every legal man still inside whose opponent side has a legal man outside, then the count
//     restarts; otherwise match_result(0x80000), with the bell when it returns 1 (its result is
//     returned).
//   - Nobody outside: op 1 every frame.
// Read from the asm 2026-11-03, not trace-checked.
s32 countout_tick(s32 op) {
    switch (op) {
    case 0:
        mem_w8(A_COUNTOUT, mem_s8(A_COUNTOUT_OPTION) != countout::Off ? countout_flags::Enabled : 0);
        countout_tick(1);
        return 0;
    case 1: {
        s32 count_clock[3];
        clock_init(count_clock, 0, 0);
        countout_clock_put(count_clock);
        s32 left = mem_s32(A_COUNTOUT_COUNTS + 4u * (u32)mem_s8(A_COUNTOUT_OPTION));
        mem_w32(A_COUNTOUT_SHOWN, 0);
        mem_w8(A_COUNTOUT, mem_u8(A_COUNTOUT) & (u8)~countout_flags::Counting);
        mem_w32(A_COUNTOUT_LEFT, (u32)left);
        host_hud("hud_countout_hide", 0, 0);
        return 0;
    }
    case 3: {
        s32 count_clock[3];
        clock_init(count_clock, 0, 0);
        countout_clock_put(count_clock);
        s32 shown = mem_s32(A_COUNTOUT_SHOWN) + 1;
        mem_w32(A_COUNTOUT_SHOWN, (u32)shown);
        mem_w32(A_COUNTOUT_LEFT, (u32)(mem_s32(A_COUNTOUT_LEFT) - 1));
        host_hud("hud_countout_number", (s16)shown, 0);
        if (shown > 0)
            mem_w8(A_COUNTOUT, mem_u8(A_COUNTOUT) | countout_flags::Counting);
        return 0;
    }
    case 2:
        break;
    default:
        return 0;
    }
    if (!(mem_u8(A_COUNTOUT) & countout_flags::Enabled))
        return 0;
    bool outside = false;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1 || !(w->role_flags & role_flags::Legal) || (w->location & (location::InRing | location::OnApron)))
            continue;
        if (mem_s32(A_ARENA) < arena_id::FirstBackstage) {
            outside = true;
            break;
        }
    }
    if (!outside) {
        countout_tick(1);
        return 0;
    }
    if (match_play_stopped())
        return 0;
    if (mem_s32(A_COUNTOUT_LEFT) != 0) {
        if (g_match_type & match_type::GuestReferee)
            return 0;
        if (mem_s32(A_PIN_SLOT) != -1)
            return 0;
        s32 count_clock[3];
        countout_clock_get(count_clock);
        clock_tick(count_clock, 30);
        countout_clock_put(count_clock);
        s32 left = mem_s32(A_COUNTOUT_LEFT);
        s32 seconds_per_count = (left < 3) ? 4 : ((left < 6) ? 3 : 2);
        if (count_clock[1] == seconds_per_count)
            countout_tick(3);
        return 0;
    }
    if (g_match_rules & match_rules::FallsCounted) {
        host_sfx(1);
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *w = &g_wrestlers[i];
            if (w->roster_id == -1 || !(w->role_flags & role_flags::Legal) || !(w->location & (location::InRing | location::OnApron)))
                continue;
            bool scores;
            if (!(g_match_type & (match_type::Tag | match_type::Handicap))) {
                scores = true;
            } else {
                // Slots 0 / 1 against 2 / 3: a legal man of the other pair outside (the second slot of
                // the pair 0 / 1 is not checked for roster_id, the original's quirk).
                const Wrestler *a = &g_wrestlers[i < 2 ? 2 : 0];
                const Wrestler *b = &g_wrestlers[i < 2 ? 3 : 1];
                scores = ((a->role_flags & role_flags::Legal) && !(a->location & (location::InRing | location::OnApron))) ||
                         ((b->role_flags & role_flags::Legal) && !(b->location & (location::InRing | location::OnApron)) && (i >= 2 || b->roster_id != -1));
            }
            if (scores)
                fall_count_add(nullptr, i);
        }
        countout_tick(1);
        return 0;
    }
    s32 result = match_result(result_cause::CountOut, 0);
    if (result == 1)
        host_sfx(1);
    return result;
}

namespace {

// match_result's per-slot statistic: table 0 of stats_count, the slot's own cell (attacks landed).
u16 result_stat(s32 slot) { return mem_u16(A_HIT_STATS + 10u * (u32)slot); }
// The falls each slot has won (fall_count_add): the original loads the word inline; the same read as slot_stat
// (0x80117F14, nm_hud.cpp).
s32 result_falls(s32 slot) { return slot_stat(slot); }

}  // namespace

// N64 0x80117438: decides the result of a time limit (0x8000), a count-out (0x80000) or the guest
// referee's call (0x800000) and records it (match_record_fall). Returns 1 when a result was
// recorded that ends the decision, 0 when play goes on. Lists of up to four slots, -1 ended: A and
// B (the two sides) and `none` (always empty: a draw records it as both winners and losers).
// Read from the asm 2026-11-03 (Hex-Rays loses the lists and the return). Of its paths only the guest referee's
// call with one beaten fighter has been checked against a replay (2026-12-25).
//
// The guest referee's call: when every legal man in play other than the referee (role_flags 0x04) has
// end_flags 0x200 (none unflagged), the referee is recorded over them (0x810400); otherwise in a
// singles-style match (type 0x1000) slot 0 beats slot 1 unless slot 0 is flagged; then in types
// 0x28000 the first flagged slot loses to its opponent.
//
// Otherwise each legal man in play is counted:
// - triple threat / elimination (types 0xC000): inside the ring or apron to A, outside to B; an
//   outside wrestler with another entrant to come (entrant_flags 0x01) or entering (0xA3) stops it (0) unless
//   `at_once` is 1. Under type 0x8000 also: with rule 0x80000 each slot's falls (A lists every slot);
//   without, the healthiest slot (ties to the higher statistic) and the least healthy;
// - type 0x1000: the first slot is side A, the second B, with health, statistic, falls and whether
//   outside;
// - types 0x22000 (teams): by the side bit 0x10 << slot (0x8014636C), summed.
//
// Count-out (0x80000):
// - type 0x8000 (and 0x4000 unless `at_once` 1, which records A over B): nobody inside a draw
//   (0x81400), one inside wins (0x80400), more inside only the outside ones lose (0x80000, play goes
//   on: 0);
// - type 0x1000: equal numbers outside a draw (0x101400), else the side with fewer outside wins
//   (0x80400);
// - types 0x22000: both sides with someone outside a draw (0x101400), else the side with nobody
//   outside wins.
//
// Time limit (0x8000):
// - elimination (0x4000), or neither type 0x200000 nor rule 0x80000: a draw (0x9400);
// - rule 0x80000: the higher falls total wins (0x1008400, the triple threat's scores sorted first), equal
//   a draw (0x9400);
// - type 0x200000 without the rule: the healthier side wins (0x8C00), equal health the higher
//   statistic, equal again chance_check(500).
s32 match_result(u32 code, s32 at_once) {
    s32 A[4], B[4], none[4], score[4];
    for (s32 i = 0; i < 4; i++) {
        A[i] = -1;
        B[i] = -1;
        none[i] = -1;
        score[i] = 0;
    }
    if (code == result_cause::RefereeCall) {
        s32 unflagged = 0;
        for (; unflagged < 4; unflagged++) {
            const Wrestler *w = &g_wrestlers[unflagged];
            if (w->roster_id == -1 || (w->role_flags & role_flags::GuestReferee) || !(w->role_flags & role_flags::Legal))
                continue;
            if (!(w->end_flags & end_flags::RefereeCall))
                break;
        }
        if (unflagged == 4) {
            s32 nb = 0;
            for (s32 i = 0; i < 4; i++) {
                const Wrestler *w = &g_wrestlers[i];
                if (w->roster_id == -1)
                    continue;
                if (w->role_flags & role_flags::GuestReferee)
                    A[0] = i;
                else if (w->role_flags & role_flags::Legal)
                    B[nb++] = i;
            }
            match_record_fall(A, B, code | result_cause::Tko | result_cause::MatchOver, 0);
            return 1;
        }
        if (g_match_type & match_type::Singles) {
            A[0] = 0;
            B[0] = 1;
            if (g_wrestlers[0].end_flags & end_flags::RefereeCall)
                match_record_fall(B, A, code | result_cause::Tko | result_cause::MatchOver, 0);
            else
                match_record_fall(A, B, code | result_cause::Tko | result_cause::MatchOver, 0);
        }
        if (!(g_match_type & (match_type::TripleThreat | match_type::Handicap)))
            return 1;
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *w = &g_wrestlers[i];
            if (w->roster_id == -1 || !(w->end_flags & end_flags::RefereeCall))
                continue;
            B[0] = i;
            A[0] = w->opponent;
            match_record_fall(A, B, code | result_cause::Tko | result_cause::MatchOver, 0);
            return 1;
        }
        return 1;
    }

    u32 type = g_match_type;
    s32 na = 0, nb = 0;          // A / B counts: inside / outside (0xC000), outside per side (others)
    s32 health_a = 0, health_b = 0;
    unsigned long long stat_a = 0, stat_b = 0;  // a 64-bit sum in the original
    s32 falls_a = 0, falls_b = 0;
    s32 max_health = g_wrestlers[0].health, min_health = g_wrestlers[1].health;
    s32 max_slot = 0, min_slot = 1;
    s32 best_stat = 0;
    s32 fill_a = 0, fill_b = 0;  // the team lists' fill (types 0x22000)
    for (s32 slot = 0; slot < 4; slot++) {
        const Wrestler *w = &g_wrestlers[slot];
        if (w->roster_id == -1 || !(w->role_flags & role_flags::Legal))
            continue;
        bool outside = !(w->location & (location::InRing | location::OnApron));
        if (type & (match_type::Elimination | match_type::TripleThreat)) {
            if (!outside) {
                A[na++] = slot;
            } else if ((w->entrant_flags & entrant_flags::NextEntrantPending) || w->state == state::RunIn) {
                if (at_once != 1)
                    return 0;
            } else {
                B[nb++] = slot;
            }
            if (type & match_type::TripleThreat) {
                if (g_match_rules & match_rules::FallsCounted) {
                    A[slot] = slot;
                    score[slot] = result_falls(slot);
                } else {
                    if (w->health == max_health && best_stat < (s32)result_stat(slot)) {
                        best_stat = result_stat(slot);
                        max_slot = slot;
                    }
                    if (max_health < w->health) {
                        max_health = w->health;
                        max_slot = slot;
                    }
                    if (w->health < min_health) {
                        min_health = w->health;
                        min_slot = slot;
                    }
                }
            }
        }
        if (type & match_type::Singles) {
            if (A[0] == -1) {
                A[0] = slot;
                health_a = w->health;
                stat_a = result_stat(slot);
                falls_a = result_falls(slot);
                na += outside;
            } else {
                B[0] = slot;
                health_b = w->health;
                stat_b = result_stat(slot);
                falls_b = result_falls(slot);
                nb += outside;
            }
        }
        if (type & (match_type::Tag | match_type::Handicap)) {
            if (type & mem_u32(A_TEAM_A_TYPE_BITS + 4u * (u32)slot)) {
                A[fill_a++] = slot;
                health_a += w->health;
                stat_a += result_stat(slot);
                falls_a += result_falls(slot);
                na += outside;
            } else {
                B[fill_b++] = slot;
                health_b += w->health;
                stat_b += result_stat(slot);
                falls_b += result_falls(slot);
                nb += outside;
            }
        }
    }

    if (code == result_cause::CountOut) {
        if ((type & match_type::TripleThreat) || (type & match_type::Elimination)) {
            if (!(type & match_type::TripleThreat) && at_once == 1) {
                match_record_fall(A, B, (result_cause::CountOut | result_cause::MatchOver), 0);
                return 1;
            }
            if (na == 0) {
                match_record_fall(none, none, (result_cause::CountOut | result_cause::Draw | result_cause::MatchOver), 0);
                return 1;
            }
            if (na == 1) {
                match_record_fall(A, B, (result_cause::CountOut | result_cause::MatchOver), 0);
                return 1;
            }
            match_record_fall(none, B, code, 0);
            return 0;
        }
        if (type & match_type::Singles) {
            if (na == nb)
                match_record_fall(none, none, (result_cause::DoubleCountOut | result_cause::Draw | result_cause::MatchOver), 1);
            else if (na < nb)
                match_record_fall(A, B, (result_cause::CountOut | result_cause::MatchOver), 1);
            else
                match_record_fall(B, A, (result_cause::CountOut | result_cause::MatchOver), 1);
            return 1;
        }
        if (type & (match_type::Tag | match_type::Handicap)) {
            if (na != 0 && nb != 0) {
                match_record_fall(none, none, (result_cause::DoubleCountOut | result_cause::Draw | result_cause::MatchOver), 1);
                return 1;
            }
            if (na == 0)
                match_record_fall(A, B, (result_cause::CountOut | result_cause::MatchOver), 1);
            if (nb != 0)
                return 1;
            match_record_fall(B, A, (result_cause::CountOut | result_cause::MatchOver), 1);
            return 1;
        }
        return 1;
    }
    if (code != result_cause::TimeUp)
        return 1;

    // The time limit.
    const s32 *win = none, *lose = none;
    u32 result = result_cause::TimeUp | result_cause::Draw | result_cause::MatchOver;
    bool by_falls;
    if (type & match_type::Elimination)
        by_falls = false;  // a draw
    else if (type & match_type::TimeLimitDecision)
        by_falls = (g_match_rules & match_rules::FallsCounted) != 0;
    else if (g_match_rules & match_rules::FallsCounted)
        by_falls = true;
    else
        by_falls = false;
    bool by_health = !(type & match_type::Elimination) && (type & match_type::TimeLimitDecision) && !(g_match_rules & match_rules::FallsCounted);
    if (by_falls) {
        if (type & match_type::TripleThreat) {
            // Sort the first three by falls (highest first), then the top two face each other.
            for (s32 i = 0; i < 2; i++) {
                for (s32 j = i + 1; j < 3; j++) {
                    if (score[i] < score[j]) {
                        s32 swap = score[j];
                        score[j] = score[i];
                        score[i] = swap;
                        swap = A[j];
                        A[j] = A[i];
                        A[i] = swap;
                    }
                }
            }
            falls_a = score[0];
            falls_b = score[1];
            B[0] = A[1];
            A[1] = -1;
        }
        if (falls_a == falls_b) {
            result = result_cause::TimeUp | result_cause::Draw | result_cause::MatchOver;
        } else {
            result = result_cause::TimeUp | result_cause::ByFalls | result_cause::MatchOver;
            win = A;
            lose = B;
            if (falls_a < falls_b) {
                win = B;
                lose = A;
            }
        }
    } else if (by_health) {
        if (type & match_type::TripleThreat) {
            A[0] = max_slot;
            A[1] = -1;
            B[0] = min_slot;
            B[1] = -1;
            health_a = g_wrestlers[max_slot].health;
            health_b = g_wrestlers[min_slot].health;
            stat_a = result_stat(max_slot);
            stat_b = result_stat(min_slot);
        }
        result = result_cause::TimeUp | result_cause::LastStanding | result_cause::MatchOver;
        bool b_wins;
        if (health_a != health_b)
            b_wins = health_a < health_b;
        else if (stat_a != stat_b)
            b_wins = stat_a < stat_b;
        else
            b_wins = chance_check(500) != 0;
        win = b_wins ? B : A;
        lose = b_wins ? A : B;
    }
    match_record_fall(win, lose, result, 1);
    return 1;
}

// ---- the end of a fall: the results bookkeeping ----

enum : u32 {
    A_FALL_MINUTES = 0x800A84C0,    // s16 minutes, +2 s16 seconds, +4 s16 the loser's fall_move (pins / submissions)
    A_FALL_CAUSES = 0x800A84C8,     // u32: the cause word per fall, 12 bytes apart
    A_HEALTH_GAP = 0x80159208,      // s32: the winners' minus the losers' average health, x 100 / 255
    A_EVENT_SLOT = 0x801591E8,      // s32: match_events' slot
    A_DQ_COPY = 0x800AA068,         // u32[4]: their copy; 0x800A10E0 the entrant index; 0x8009FDF1.. arena, minutes, seconds, health x4
    A_BONUS_BITS = 0x80146580,      // u32[4]: result bits per slot with bonus_flags 0x02
};

// N64 0x80119328: the per-wrestler tallies of a fall (0x800A3DC0, 28 bytes a slot, for the results
// screen) in elimination matches (type 0x4000); nothing otherwise. Returns -1.
// - Each tally has two columns, by role_flags 0x08 (A) or not (B).
// - A winner still in the fall gets a win (+0x02 / +0x16).
// - Then, by the result, the number of losers is added to its pins (+0x10 / +0x0C), submissions
//   (+0x11 / +0x0D), TKOs (+0x12 / +0x0E) or count-outs and over-the-top eliminations (+0x13 / +0x0F; and
//   when the winner is out of the fall too, +0x15 / +0x14).
// - A winner still in also counts each loser by slot (+0x08.. / +0x04.. + slot).
// - Each loser gets a loss (+0x03 / +0x17).
// Read from the code 2026-11-03 (the singles path trace-checked), the elimination path not
// trace-checked.
s32 result_stats_record(const s32 *winners, const s32 *losers, u32 code) {
    if (!(g_match_type & match_type::Elimination))
        return -1;
    s32 n_losers = 0;
    while (losers[n_losers] != -1)
        n_losers++;
    auto bump = [](u32 addr, s32 n) { mem_w8(addr, (u8)(mem_u8(addr) + n)); };
    for (const s32 *winner = winners; *winner != -1; winner++) {
        s32 winner_slot = *winner;
        const Wrestler *w = &g_wrestlers[winner_slot];
        u32 tally = A_FALL_TALLIES + 28u * (u32)winner_slot;
        bool column_a = (w->role_flags & role_flags::CpuControlled) != 0;
        if (!(w->end_flags & end_flags::Out))
            bump(tally + (column_a ? 0x02 : 0x16), 1);
        if (code & result_cause::Pinfall) {
            bump(tally + (column_a ? 0x10 : 0x0C), n_losers);
        } else if (code & result_cause::Submission) {
            bump(tally + (column_a ? 0x11 : 0x0D), n_losers);
        } else if (code & result_cause::Tko) {
            bump(tally + (column_a ? 0x12 : 0x0E), n_losers);
        } else if (code & result_cause::CountOut) {
            bump(tally + (column_a ? 0x13 : 0x0F), n_losers);
            if (w->end_flags & end_flags::Out)
                bump(tally + (column_a ? 0x15 : 0x14), n_losers);
        }
        if (w->end_flags & end_flags::Out)
            continue;
        for (const s32 *loser = losers; *loser != -1; loser++) {
            if ((u32)*loser < 4)
                bump(tally + (column_a ? 0x08u : 0x04u) + (u32)*loser, 1);
        }
    }
    for (const s32 *loser = losers; *loser != -1; loser++) {
        const Wrestler *loser_wrestler = &g_wrestlers[*loser];
        bump(A_FALL_TALLIES + 28u * (u32)*loser + ((loser_wrestler->role_flags & role_flags::CpuControlled) ? 0x03 : 0x17), 1);
    }
    return -1;
}

// N64 0x801199F0: after a fall: 1 when another wrestler takes the loser's place.
// - In elimination matches (0x4000): the next entrant (0x80159214 of 0x80159210), or with teams
//   (0x4000000) the team's next member.
// - Otherwise, and when slot 0 is out under rule 0x100000 or type 0x400000: the slot clears
//   (team_member, ally_id, ally_attire) and 0.
s32 elimination_record(s32 slot) {
    Wrestler *w = &g_wrestlers[slot];
    if (!(g_match_type & match_type::Elimination)) {
        w->team_member = 0;
        w->ally_id = 0;
        w->ally_attire = 0;
        return 0;
    }
    if (((g_match_rules & match_rules::Survival) || (g_match_type & match_type::Championship)) && (g_wrestlers[0].end_flags & end_flags::Out)) {
        w->team_member = 0;
        w->ally_id = 0;
        w->ally_attire = 0;
        return 0;
    }
    u32 rec = 0x800A3DD8 + 28u * (u32)slot;
    if (!(g_match_type & match_type::LineUps)) {
        s32 entrant = mem_s32(A_ENTRANT_NEXT);
        if (entrant >= mem_s32(A_ENTRANT_COUNT)) {
            w->team_member = 0;
            w->ally_id = 0;
            w->ally_attire = 0;
            return 0;
        }
        w->team_member = entrant;
        w->ally_id = mem_s16(0x800BD4D0 + 2u * (u32)entrant);
        w->ally_attire = mem_u8(0x800A9358 + (u32)entrant);
        mem_w16(A_CPU_LEVEL + 2u * (u32)slot, mem_u8(0x800A98E0 + (u32)entrant));
        mem_w32(rec, (u32)entrant);
        mem_w32(A_ENTRANT_NEXT, (u32)(entrant + 1));
        return 1;
    }
    s32 next = w->team_member + 1;
    if (next >= w->team_end)
        return 0;
    if (next == w->team_end - 1)
        w->entrant_flags |= entrant_flags::LastEntrant;
    w->team_member = next;
    w->ally_id = mem_s16(0x800BD4D0 + 2u * (u32)next);
    w->ally_attire = mem_u8(0x800A9358 + (u32)next);
    mem_w32(rec, (u32)next);
    return 1;
}

// N64 0x8011723C: marks `slot` out (end_flags 0x01) and says whether the fall ends the match.
// - 1 in the 0x3B000 match types.
// - 0 outside elimination (0x4000).
// - In elimination 1 when slot 0 loses under rules 0x100000 or type 0x400000.
// - With type 0x4000000 (teams): 0 unless three slots have entrant_flags 0x04 and this one too, then 1
//   when fewer than two slots are still in (out but fresh or run-ins count as in).
// - Otherwise 0 while entrants are left, else 1 when fewer than two are in.
s32 wrestler_out_ends_match(s32 slot) {
    g_wrestlers[slot].end_flags |= end_flags::Out;
    if (g_match_type & (match_type::Singles | match_type::Tag | match_type::TripleThreat | match_type::Cage | match_type::Handicap))
        return 1;
    if (!(g_match_type & match_type::Elimination))
        return 0;
    s32 slot0_decides = 0;
    if ((g_match_rules & match_rules::Survival) || (g_match_type & match_type::Championship))
        slot0_decides = 1;
    if (slot0_decides && slot == 0)
        return 1;
    if (g_match_type & match_type::LineUps) {
        s32 n_last_entrants = 0;
        for (s32 i = 0; i < 4; i++)
            n_last_entrants += (g_wrestlers[i].entrant_flags & entrant_flags::LastEntrant) != 0;
        if (n_last_entrants < 3)
            return 0;
        s32 n_in = 0;
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *w = &g_wrestlers[i];
            if (!(w->end_flags & end_flags::Out))
                n_in++;
            else if (w->entrant_flags & entrant_flags::NextEntrantPending)
                n_in++;
            else if (w->state == state::RunIn)
                n_in++;
        }
        if (!(g_wrestlers[slot].entrant_flags & entrant_flags::LastEntrant))
            return 0;
        return n_in < 2 ? 1 : 0;
    }
    if (mem_s32(A_ENTRANT_NEXT) < mem_s32(A_ENTRANT_COUNT))
        return 0;
    s32 n_in = 0;
    for (s32 i = 0; i < 4; i++)
        n_in += (g_wrestlers[i].end_flags & end_flags::Out) == 0;
    return n_in < 2 ? 1 : 0;
}

// N64 0x80118A20: records a fall, in order:
// - the tallies (record_stats), each loser's fall time, the fall's clock and move;
// - the cause word (0x800A10EC: code, + 0x100 / 0x200 by the first winner's team in tag / handicap,
//   the winners' and losers' bits from 0x8014637C / 0x80146384);
// - end_flags 0x04 on the winners and 0x01 on the losers (role_flags 0x08 under type 0x204000;
//   elimination_record sets entrant_flags 0x01 or clears role_flags 0x10);
// - the cause per fall, the health gap (average winner minus average loser, x 100 / 255, floored
//   at 0), the 0x1000 result bits, the DQ record (code 0x400);
// - the fall count and the HUD message.
void match_record_fall(const s32 *winners, const s32 *losers, u32 code, s32 record_stats) {
    if (record_stats)
        result_stats_record(winners, losers, code);
    for (s32 k = 0; k < 3; k++) {
        if (losers[k] != -1)
            mem_w32(A_FALL_TIMES + 4u * (u32)losers[k], (u32)(60 * g_match_clock[0] + g_match_clock[1]));
    }
    mem_w16(A_FALL_COUNT, 0);
    mem_w16(A_FALL_MINUTES, (u16)g_match_clock[0]);
    mem_w16(A_FALL_MINUTES + 2, (u16)g_match_clock[1]);
    s32 fall_move = -1;
    if (losers[0] != -1 && (code & (result_cause::Submission | result_cause::Pinfall)))
        fall_move = g_wrestlers[losers[0]].fall_move;
    mem_w16(A_FALL_MINUTES + 4, (u16)fall_move);
    mem_w32(A_RESULT_CAUSE, code);
    mem_w32(A_FALL_WINNER, (u32)winners[0]);
    if ((g_match_type & (match_type::Tag | match_type::Handicap)) && winners[0] != -1 && losers[0] != -1)
        mem_w32(A_RESULT_CAUSE, (g_wrestlers[winners[0]].role_flags & role_flags::TeamA) ? (code | result_cause::TeamAWon) : (code | result_cause::TeamBWon));
    for (s32 i = 0; i < 4; i++)
        g_wrestlers[i].end_flags &= (u16)~end_flags::WonFall;
    s32 n_win = 0, sum_win = 0;
    const s32 *entry = winners;
    for (s32 k = 0; k < 3; k++) {
        if (*entry == -1)
            continue;
        mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | mem_u16(A_WIN_BITS + 2u * (u32)*entry));
        g_wrestlers[*entry].end_flags |= end_flags::WonFall;
        sum_win += g_wrestlers[*entry].health;
        n_win++;
        entry++;
    }
    if (n_win)
        sum_win = NM_DIV(sum_win, n_win);
    s32 n_lose = 0, sum_lose = 0;
    entry = losers;
    for (s32 k = 0; k < 3; k++) {
        if (*entry == -1)
            continue;
        Wrestler *w = &g_wrestlers[*entry];
        mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | mem_u16(A_LOSE_BITS + 2u * (u32)*entry));
        w->end_flags |= end_flags::Out;
        if ((g_match_type & (match_type::Elimination | match_type::TimeLimitDecision)) == (match_type::Elimination | match_type::TimeLimitDecision))
            w->role_flags |= role_flags::CpuControlled;
        if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::Survival) && (g_wrestlers[0].end_flags & end_flags::WonFall))
        {
            // Which entrants have gone, two 64-bit masks: bit 64 - n, or 128 - n past 64.
            u32 member = (u32)w->team_member;
            u32 mask_addr = member >= 0x41 ? 0x80159230 : A_ENTRANTS_OUT;
            unsigned long long bit = (unsigned long long)1 << ((member >= 0x41 ? 128 - member : 64 - member) & 63);
            mem_w32(mask_addr, mem_u32(mask_addr) | (u32)(bit >> 32));
            mem_w32(mask_addr + 4, mem_u32(mask_addr + 4) | (u32)bit);
        }
        if (elimination_record(*entry))
            w->entrant_flags |= entrant_flags::NextEntrantPending;
        else
            w->role_flags &= ~role_flags::Legal;
        sum_lose += w->health;
        n_lose++;
        entry++;
    }
    if (n_lose)
        sum_lose = NM_DIV(sum_lose, n_lose);
    mem_w32(A_FALL_CAUSES + 12u * (u32)mem_s16(A_FALL_COUNT), mem_u32(A_RESULT_CAUSE));
    s32 gap = sum_win - sum_lose;
    mem_w32(A_HEALTH_GAP, (u32)gap);
    if (gap < 0)
        mem_w32(A_HEALTH_GAP, 0);
    mem_w32(A_HEALTH_GAP, (u32)(s32)((f64)mem_s32(A_HEALTH_GAP) * 0.39215686274509803));
    if (g_match_type & match_type::Singles) {
        if (g_wrestlers[0].entrant_flags & entrant_flags::AllyRanIn)
            mem_w32(A_RESULT_FLAGS, mem_u32(A_RESULT_FLAGS) | result_flags::Slot0AllyRanIn);
        if (g_wrestlers[1].entrant_flags & entrant_flags::AllyRanIn)
            mem_w32(A_RESULT_FLAGS, mem_u32(A_RESULT_FLAGS) | result_flags::Slot1AllyRanIn);
    }
    if (code & result_cause::MatchOver) {
        for (s32 k = 0; k < 4; k++)
            mem_w32(A_DQ_COPY + 4u * (u32)k, mem_u32(A_ENTRANTS_OUT + 4u * (u32)k));
        mem_w32(0x800A10E0, (u32)(mem_s32(A_ENTRANT_NEXT) - 1));
        mem_w8(0x8009FDF2, (u8)g_match_clock[0]);
        mem_w8(0x8009FDF3, (u8)g_match_clock[1]);
        mem_w8(0x8009FDF1, (u8)mem_s32(A_ARENA));
        for (s32 k = 0; k < 4; k++) {
            const Wrestler *w = &g_wrestlers[k];
            if (w->roster_id == -1)
                continue;
            mem_w8(0x8009FDF4 + (u32)k, (u8)w->health);
            if (w->bonus_flags & bonus_flags::Bled)
                mem_w32(A_RESULT_FLAGS, mem_u32(A_RESULT_FLAGS) | mem_u32(A_BONUS_BITS + 4u * (u32)k));
        }
    }
    mem_w16(A_FALL_COUNT, (u16)(mem_u16(A_FALL_COUNT) + 1));
    host_hud("hud_result_message", (s32)mem_u32(A_RESULT_CAUSE), 0);
}

// N64 0x8013111C: starts the end-of-match replay (not in the attract demo, type 0x2000000: 9999); returns the
// end frame.
// - The winner and loser (0x801593F0 / F4).
// - frame_bits 0x100 plus 0x200 (TKO 0x10000), 0x400 (submission 0x2000), 0x800 (pin 0x4000),
//   0x1000 (DQ 0x20000) or 0x2000 (ladder 0x40000).
// - How far back from its end the replay starts (0x80159400: -135, -60, -150, -180 record frames; replay_record
//   adds it).
// - The replay's end frame (0x80159404, copied to 0x8015940C: the record frame 0x801593F8 plus the winner's
//   frames left + 3 / + 6, or plus 3, or minus 60 / 90), wrapped into 0..599 (a negative one wraps under
//   frame_bits 0x80000, else 0).
s32 match_end_start(s32 winner, s32 loser, u32 code) {
    if (g_match_type & match_type::Demo)
        return 9999;
    u32 old_frame_bits = g_frame_bits;
    mem_w32(A_REPLAY_SLOT + 0xC, 9999);
    mem_w32(A_REPLAY_SLOT, (u32)winner);
    mem_w32(A_REPLAY_SLOT + 4, (u32)loser);
    mem_w32(A_REPLAY_SLOT + 0x24, 3);
    g_frame_bits |= frame_bits::EndReplay;
    s32 record_frame = mem_s32(A_REPLAY_SLOT + 8);
    switch (code) {
    case result_cause::Tko:
        g_frame_bits = old_frame_bits | frame_bits::EndReplay | frame_bits::EndTko;
        mem_w32(A_REPLAY_SLOT + 0x10, (u32)-135);
        if (g_wrestlers[loser].end_flags & end_flags::FirstBlood)
            mem_w32(A_REPLAY_SLOT + 0x14, (u32)(record_frame + 3));
        else
            mem_w32(A_REPLAY_SLOT + 0x14, (u32)(record_frame - 90));
        break;
    case result_cause::Dq:
        g_frame_bits = old_frame_bits | frame_bits::EndReplay | frame_bits::EndDq;
        mem_w32(A_REPLAY_SLOT + 0x10, (u32)-60);
        mem_w32(A_REPLAY_SLOT + 0x14, (u32)(record_frame + g_wrestlers[winner].anim_frames_left + 3));
        break;
    case result_cause::Ladder:
        g_frame_bits = old_frame_bits | frame_bits::EndReplay | frame_bits::EndLadder;
        mem_w32(A_REPLAY_SLOT + 0x10, (u32)-150);
        mem_w32(A_REPLAY_SLOT + 0x14, (u32)(record_frame + g_wrestlers[winner].anim_frames_left + 6));
        break;
    case result_cause::Submission:
        g_frame_bits = old_frame_bits | frame_bits::EndReplay | frame_bits::EndSubmission;
        mem_w32(A_REPLAY_SLOT + 0x10, (u32)-135);
        mem_w32(A_REPLAY_SLOT + 0x14, (u32)(record_frame + g_wrestlers[winner].anim_frames_left + 3));
        break;
    case result_cause::Pinfall:
        g_frame_bits = old_frame_bits | frame_bits::EndReplay | frame_bits::EndPin;
        if (!(g_match_type & match_type::Tag)) {
            mem_w32(A_REPLAY_SLOT + 0x10, (u32)-150);
            mem_w32(A_REPLAY_SLOT + 0x14, (u32)(record_frame - 60));
        } else {
            mem_w32(A_REPLAY_SLOT + 0x10, (u32)-180);
            mem_w32(A_REPLAY_SLOT + 0x14, (u32)(record_frame + g_wrestlers[winner].anim_frames_left + 3));
        }
        break;
    default:
        break;
    }
    s32 start = mem_s32(A_REPLAY_SLOT + 0x14);
    if (start >= 600)
        start -= 600;
    if (start < 0)
        start = (g_frame_bits & frame_bits::RecordWrapped) ? start + 600 : 0;
    mem_w32(A_REPLAY_SLOT + 0x14, (u32)start);
    mem_w32(A_REPLAY_SLOT + 0x1C, (u32)start);
    return start;
}

// N64 0x80116CDC: acts on fall cause `cause` (an end_flags bit) when some wrestler has it; returns
// 1 when that decides the match, 0 when play goes on.
// - Cause to result code: 0x08 pin 0x4000, 0x40 TKO 0x10000, 0x20 submission 0x2000, 0x1000 cage
//   0x2000000, 0x10 over the top 0x80000, 0x100 last standing 0x800, 0x200 the guest referee
//   0x800000, 0x400 DQ 0x20000, 0x800 ladder 0x40000.
// - 0x800: the first slot with the flag is the winner alone (match_record_fall, 0x800 | 0x400).
// - 0x80000 (over the top) and 0x800000 (the guest referee) go to match_result (below).
// - The rest: each flagged loser keeps the flags in saved_end_flags, loses the bit, and falls to its
//   pair_other (the dq_victim for a DQ); under rules 0x80000 the fall is only counted
//   (fall_count_add); else wrestler_out_ends_match decides: the match ends (the fall is recorded
//   with 0x400, match_end_start outside the cage, 1) or only the fall is recorded.
s32 match_end(u32 cause) {
    u32 code = 0;
    switch (cause & 0xFFFF) {
    case end_flags::Pinned: code = result_cause::Pinfall; break;
    case end_flags::Tko: code = result_cause::Tko; break;
    case end_flags::Submitted: code = result_cause::Submission; break;
    case end_flags::CageEscaped: code = result_cause::CageEscape; break;
    case end_flags::OverTheTop: code = result_cause::CountOut; break;
    case end_flags::LastStanding: code = result_cause::LastStanding; break;
    case end_flags::RefereeCall: code = result_cause::RefereeCall; break;
    case end_flags::Disqualified: code = result_cause::Dq; break;
    case end_flags::LadderLost: code = result_cause::Ladder; break;
    default: break;
    }
    if (code == result_cause::LastStanding) {
        for (s32 i = 0; i < 4; i++) {
            u16 flags = g_wrestlers[i].end_flags;
            if (!(flags & cause))
                continue;
            g_wrestlers[i].end_flags = flags & (u16)~cause;
            s32 fall[5] = {i, -1, -1, -1, -1};
            match_record_fall(fall, fall + 2, code | result_cause::MatchOver, 0);
            return 1;
        }
        return 0;
    }
    if (code == result_cause::CountOut) {
        // Over the top (cause 0x10; read from the asm 2026-11-03, not trace-checked). Waits until
        // every legal man still in the fall is settled: one in the ring or on the apron must not be
        // on its way to the floor (its animation's end place 2), one outside must have another
        // entrant to come (entrant_flags 0x01), be entering (0xA3) or be flagged itself. Then each flagged wrestler's
        // fall is tallied (result_stats_record) and recorded against its pair_other; under elimination with
        // rule 0x100000, or match type 0x400000, slot 0 going out decides at once (match_result's
        // at_once 1); otherwise wrestler_out_ends_match for the last one decides whether match_result
        // runs. The bell when it returns 1.
        bool any = false;
        for (s32 i = 0; i < 4; i++)
            any = any || (g_wrestlers[i].end_flags & cause);
        if (!any)
            return 0;
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *w = &g_wrestlers[i];
            if (!(w->role_flags & role_flags::Legal) || (w->end_flags & end_flags::Out))
                continue;
            if (w->location & (location::InRing | location::OnApron)) {
                if (w->anim_player.location == 2)
                    return 0;
                continue;
            }
            if ((w->entrant_flags & entrant_flags::NextEntrantPending) || w->state == state::RunIn || (w->end_flags & end_flags::OverTheTop))
                continue;
            return 0;
        }
        for (s32 i = 0; i < 4; i++) {
            if (!(g_wrestlers[i].end_flags & cause))
                continue;
            s32 fall[5] = {g_wrestlers[i].pair_other, -1, i, -1, -1};
            result_stats_record(fall, fall + 2, code);
        }
        s32 last = -1;
        s32 at_once = 0;
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            u16 flags = w->end_flags;
            if (!(flags & cause))
                continue;
            w->saved_end_flags = flags;
            w->end_flags = flags & (u16)~cause;
            s32 fall[5] = {w->pair_other, -1, i, -1, -1};
            match_record_fall(fall, fall + 2, code, 0);
            last = i;
            if (i == 0 && (((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::Survival)) || (g_match_type & match_type::Championship)))
                at_once = 1;
        }
        if (last == -1)
            return 0;
        if (at_once != 1 && !wrestler_out_ends_match(last))
            return 0;
        s32 result = match_result(result_cause::CountOut, at_once);
        if (result == 1)
            host_sfx(1);
        return result;
    }
    if (code == result_cause::RefereeCall) {
        // The guest referee's call: match_result decides, with the bell (the flag stays).
        for (s32 i = 0; i < 4; i++) {
            if (g_wrestlers[i].end_flags & cause) {
                match_result(result_cause::RefereeCall, 0);
                host_sfx(1);
                return 1;
            }
        }
        return 0;
    }
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        u16 flags = w->end_flags;
        if (!(flags & cause))
            continue;
        w->saved_end_flags = flags;
        w->end_flags = flags & (u16)~cause;
        s32 victim = (code == result_cause::Dq) ? w->dq_victim : w->pair_other;
        if (g_match_rules & match_rules::FallsCounted) {
            // Falls are counted (ironman): the winner scores and play goes on; the loser is marked
            // out of the fall (end_flags 0x01) and recovers (fall_count_add's health and meter),
            // except after a DQ.
            if (code == result_cause::Dq) {
                fall_count_add(nullptr, victim);
            } else {
                w->end_flags |= end_flags::Out;
                fall_count_add(w, victim);
            }
            continue;
        }
        s32 fall[5] = {victim, -1, i, -1, -1};
        if (wrestler_out_ends_match(i)) {
            match_record_fall(fall, fall + 2, code | result_cause::MatchOver, 1);
            if (code != result_cause::CageEscape)
                match_end_start(fall[0], fall[2], code);
            return 1;
        }
        match_record_fall(fall, fall + 2, code, 1);
    }
    return 0;
}

// N64 0x80119C28: after a fall: the slots whose bits are in the cause word (winners by 0x8014637C,
// losers by 0x80146384).
// - -1 without a winner (or four).
// - Else the first winner, or the first loser when the winner has role_flags 0x08 and the loser not.
// - In tag / handicap (0x22000) the winner's partner (slot ^ 1) gets end_flags 0x04 when neither has
//   role_flags 0x04.
s32 match_events() {
    s32 win[6], lose[5];
    for (s32 i = 0; i < 5; i++)
        win[i] = lose[i] = -1;
    u32 cause = mem_u32(A_RESULT_CAUSE);
    s32 n = 0, n_win = 0, n_lose = 0;
    for (s32 i = 0; i < 4; i++) {
        if (cause & mem_u16(A_WIN_BITS + 2u * (u32)i)) {
            win[n_win++] = i;
            n++;
        }
        if (cause & mem_u16(A_LOSE_BITS + 2u * (u32)i))
            lose[n_lose++] = i;
    }
    if (n == 0 || n < 0 || n >= 4)
        return -1;
    s32 slot = win[0];
    if (g_wrestlers[slot].role_flags & role_flags::CpuControlled) {
        s32 loser = lose[0];
        // No loser (-1): the original indexes without a check and reads 0x80159721 (AI block 0 +0x61,
        // a byte of its perceived distance); bit 0x08 clear there makes the result -1.
        u8 loser_flags = loser >= 0 ? g_wrestlers[loser].role_flags : mem_u8(A_WRESTLERS + 856u * (u32)loser + 0xE9u);
        if (!(loser_flags & role_flags::CpuControlled))
            slot = loser;
    }
    if (!(g_match_type & (match_type::Tag | match_type::Handicap)))
        return slot;
    s32 winner = win[0];
    if (g_wrestlers[winner].role_flags & role_flags::GuestReferee)
        return slot;
    s32 partner = winner ^ 1;
    if (g_wrestlers[partner].role_flags & role_flags::GuestReferee)
        return slot;
    g_wrestlers[partner].end_flags |= end_flags::WonFall;
    return slot;
}

// The N64's f32 -> u32 conversion (values from 2^31 up go through a subtraction and the top bit).
static u32 f32_to_u32(f32 f) {
    if (2147483648.0f <= f)
        return (u32)(s32)(f - 2147483648.0f) | 0x80000000u;
    return (u32)(s32)f;
}

// N64 0x80114514: the match's frame, by phase: 0 set-up, 1 the wait before play, 2 play, 3 one frame that starts the
// end, 4 the end.
void match_tick() {
    // Not in the original: what objects_draw left for the logic after the last tick, for a build without the draw. A
    // match run without being shown (match_frame) has no draw in the original either.
    if (!g_host_has_draw && !(g_match_type & match_type::Headless))
        objects_probe_points();
    switch (g_match_phase) {
    case 2:
        if (g_frame_bits & frame_bits::Replaying) {
            match_frame_extras();
            return;
        }
        run_in_check();
        wrestlers_update_all(1);
        referee_count_tick();
        if (match_clock_tick() || countout_tick(2) || match_end(end_flags::Pinned) || match_end(end_flags::Tko) || match_end(end_flags::Submitted) ||
            match_end(end_flags::OverTheTop) || match_end(end_flags::LastStanding) || match_end(end_flags::RefereeCall) || match_end(end_flags::Disqualified) || match_end(end_flags::LadderLost) ||
            match_end(end_flags::CageEscaped))
            g_match_phase++;
        return;
    case 3:
        // The fall's frame: the event slot, the end timer (150 under match flag 0x10, else 0 with flag 0x40).
        mem_w32(A_EVENT_SLOT, (u32)match_events());
        if (g_match_flags[1] & match_flags1::TimeUp) {
            g_phase_timer = 150;
        } else {
            g_match_flags[1] |= match_flags1::MatchOver;
            g_phase_timer = 0;
        }
        wrestlers_update_all(1);
        g_match_phase++;
        return;
    case 4: {
        // The end: play goes on while the timer runs; from 91 a button (0xD00F) ends it (or starts the
        // replay under frame_bits 0x100), 271 ends it when there is no such replay (181 in the attract demo).
        // With one the timer is held at 271 and only a button ends it, pressed while the replay plays. At the end
        // match flag 0x80 and the results copy (0x80097FB8) unless 0x8015920C says not to.
        if (g_match_flags[1] & match_flags1::TimeUp) {
            wrestlers_update_all(1);
        } else {
            if ((g_match_flags[1] & match_flags1::PostMatchPose) && mem_s32(A_ARENA) < arena_id::FirstBackstage)
                mem_w16(A_CAM_REQUEST, (u16)(mem_u32(A_CAM_REQUEST_SLOT_HI + 4u * (u32)mem_s32(A_EVENT_SLOT)) | 0x20));
            if (g_frame_bits & frame_bits::Replaying)
                match_frame_extras();
            else
                wrestlers_update_all(1);
        }
        g_phase_timer++;
        // g_phase_timer == 90: match_tick_stub (empty)
        if (g_phase_timer >= 91) {
            if (g_match_type & match_type::Demo) {
                if (g_phase_timer >= 181)
                    g_phase_timer = 30000;
            } else {
                if (g_phase_timer >= 271)
                    g_phase_timer = (g_frame_bits & frame_bits::EndReplay) ? 271 : 30000;
                for (s32 k = 0; k < 4; k++) {
                    if (!(g_pads[k].pressed & (btn::A | btn::B | btn::Start | btn::CButtons)))
                        continue;
                    if (!(g_frame_bits & frame_bits::Replaying) && (g_frame_bits & frame_bits::EndReplay)) {
                        g_frame_bits |= frame_bits::ReplayRequest;
                        g_match_flags[1] &= (u8)~match_flags1::PostMatchPose;
                    } else {
                        g_phase_timer = 30000;
                    }
                }
            }
        }
        if (g_phase_timer < 30000)
            return;
        g_match_flags[1] |= match_flags1::Ended;
        if (mem_s32(A_NO_RESULTS) != 0)
            return;
        for (s32 k = 0; k < 4; k++) {
            const Wrestler *w = &g_wrestlers[k];
            u32 cond = A_SLOT_CONDITION + 8u * (u32)k;
            mem_w8(cond + 0, (u8)w->health);
            mem_w8(cond + 1, (u8)f32_to_u32(w->region[0]));
            mem_w8(cond + 4, (u8)f32_to_u32(w->region[1]));
            mem_w8(cond + 2, (u8)f32_to_u32(w->region[2]));
            mem_w8(cond + 3, (u8)f32_to_u32(w->region[3]));
            mem_w8(cond + 5, (u8)f32_to_u32(w->region[4]));
            mem_w8(cond + 6, 0);
            mem_w8(cond + 7, w->weakest_region);
            if (w->bonus_flags & bonus_flags::Bled)
                mem_w8(cond + 6, 1);
        }
        return;
    }
    case 0:
        // Set-up, unvalidated: a new match clears everything, moving between areas only the record and the objects.
        if (g_match_flags[0] & match_flags0::AreaChange) {
            mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) & ~runin_flags::Arrived);
            match_buffers_reset();
            objects_match_init(0);
        } else {
            wrestlers_update_all(0);
            mem_w16(A_FALL_COUNT, 0);
            mem_w16(A_RUNIN_FLAGS, 0);
            mem_w32(A_NO_RESULTS, 0);
            match_buffers_reset();
            clock_init(g_match_clock, 0, 0);
            clock_init(g_run_clock, 0, 0);
            countout_tick(0);
            objects_match_init(0);
            objects_cleanup();
        }
        host_hud("hud_count_hide", 0, 0);
        match_init_wrestlers();
        g_phase_wait = 30;
        g_match_flags[0] &= (u8)~(match_flags0::PlayStarted | match_flags0::BoundsOn);
        g_match_phase++;
        return;
    case 1: {
        // The 31 frames before play (30 down to 0), unvalidated: those not in yet hidden, then the bell (flag 0x01), or
        // carrying on in a new area.
        s32 wait = g_phase_wait;
        if (wait == 30) {
            for (s32 i = 0; i < 4; i++) {
                const Wrestler *wrestler = &g_wrestlers[i];
                if (wrestler->roster_id == -1 ? (wrestler->role_flags & role_flags::RunIn) != 0 : wrestler->state == state::RunIn)
                    host_model_visible(i, 0);
            }
        }
        if (wait == 28)
            g_match_flags[0] |= match_flags0::BoundsOn;
        wrestlers_update_all(1);
        g_phase_wait = wait - 1;
        if (wait - 1 < 0) {
            u8 old_flags = g_match_flags[0];
            bool changing_area = old_flags & match_flags0::AreaChange;
            g_match_flags[0] = (old_flags & 0xF3) | match_flags0::PlayStarted;
            if (changing_area) {
                g_match_flags[0] = (old_flags | match_flags0::PlayStarted) & 0xF9;
            } else {
                g_match_flags[0] |= match_flags0::BellRung;
                hud_bell_message_set(9, 0);
                host_hud("hud_message_refresh", 0, 0);
            }
            g_match_phase++;
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x801361C0: the guest referee's call gesture (12957).
void state_A9_referee_call(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    wrestler_slide(w, 4.0f);
    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    if (w->state_step == 0) {
        wrestler_set_anim(w, 12957, 3);
        move_event(ctx, 0);
    }
}

// N64 0x80136094: the guest referee counting a wrestler out: 12955 and the count; at the end of a count with the match
// over (flags 0x40) the call, 12957.
void state_A8_referee_countout(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    wrestler_slide(w, 4.0f);
    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 12955, 3);
        countout_tick(3);
        w->state_step++;
        return;
    case 1:
        wrestler_turn_toward(w, w->facing_to_opponent, 341, 0);
        if (move_event(ctx, 0) && (g_match_flags[1] & match_flags1::MatchOver)) {
            wrestler_set_state_now(w, state::GuestRefereeCountOut);
            w->state_step = 2;
        }
        return;
    case 2:
        wrestler_set_anim(w, 12957, 3);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80135720: the guest referee counting a pin (count-outs are 0xA8).
// - Gets into a crouch (12168, skipped when end_pose is 2), then slaps (12933-12939) with the count on the HUD.
// - A kick-out (the pin's state_flags 0x1F) ends in 12935, or 12940 with the near-fall message.
// - Attacker state_flags 0x100 calls the rope break (12956).
// - C-left paces the count; scratch_flags 0x04 chases it off (12936).
void state_A6_referee_count(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *watched = ctx->rec_a;
    Wrestler *attacker, *defender;
    if (watched->state == state::PinAttacker || watched->state == 74) {
        attacker = watched;
        defender = &g_wrestlers[watched->opponent];
    } else {
        attacker = &g_wrestlers[watched->opponent];
        defender = watched;
    }
    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    if (w->scratch_flags & scratch_flags::RefChasedOff)
        w->state_step = 9;
    auto count = [&] {
        w->aux_timer = (u16)(w->aux_timer + 1);
        host_hud("hud_count_show", (s16)w->aux_timer, 0);
        if (defender->health < 50)
            host_sfx_slot(defender->slot, mem_s16(0x8014635E + 4u * (u32)(s32)(s16)w->aux_timer));  // 84 / 85 / 86 for counts 1-3
    };
    switch (w->state_step) {
    case 0:
        w->aux_timer = 0;
        w->stay_flags |= stay_flags::Counting;
        if (attacker->state_flags & state_flags::PinRefRopeBreak) {
            wrestler_set_step(w, 7);
            return;
        }
        if (w->end_pose == 2) {
            wrestler_set_step(w, 1);
            return;
        }
        wrestler_set_anim(w, 12168, 3);
        wrestler_turn_toward(w, w->facing_to_opponent, 227, 0);
        if (w->anim_frames_left <= 0)
            wrestler_set_step(w, 1);
        return;
    case 1:
        wrestler_turn_toward(w, w->facing_to_opponent, 227, 0);
        if (attacker->state_flags & state_flags::PinRefRopeBreak) {
            wrestler_set_step(w, 7);
            return;
        }
        wrestler_set_anim(w, 12933, 3);
        if (w->anim_frames_left <= 0)
            wrestler_set_step(w, 2);
        return;
    case 2:
        wrestler_set_anim(w, 12934, 3);
        wrestler_turn_toward(w, w->facing_to_opponent, 227, 0);
        if ((ctx->pressed & btn::CLeft) || (w->scratch_flags & 2)) {
            s32 next = (s16)w->aux_timer < 2 ? 3 : 4;
            w->scratch_flags &= ~2;
            wrestler_set_step(w, next);
        } else if ((ctx->pressed & (btn::A | btn::B | btn::Z | btn::DPad | btn::L | btn::R | btn::CButtons)) || ctx->stick_pushed || (attacker->state_flags & state_flags::Outcome)) {
            wrestler_set_step(w, 6);
        }
        return;
    case 3:
        wrestler_set_anim(w, 12937, 3);
        if (attacker->state_flags & state_flags::Outcome) {
            wrestler_set_step(w, 6);
            return;
        }
        if (w->anim_frame == 5)
            count();
        if (w->anim_frame >= 5 && (ctx->pressed & btn::CLeft))
            w->scratch_flags |= 2;
        if (w->anim_frames_left <= 0)
            wrestler_set_step(w, 2);
        return;
    case 4:
        wrestler_set_anim(w, 12938, 3);
        if (attacker->state_flags & state_flags::Outcome) {
            w->scratch_flags |= 1;
            wrestler_set_step(w, 6);
        } else if (w->anim_frames_left <= 0) {
            wrestler_set_step(w, 5);
        }
        return;
    case 5:
        wrestler_set_anim(w, 12939, 3);
        if (w->anim_frame == 5) {
            count();
            defender->end_flags |= end_flags::Pinned;
        }
        move_event(ctx, 0);
        return;
    case 6: {
        s32 anim = 12935;
        if (w->scratch_flags & 1) {
            anim = 12940;
            if (w->anim_frame == 1) {
                host_hud("hud_near_fall_message", 0, 0);
                if (defender->health < 50) {
                    host_sfx_slot(defender->slot, 73);
                    host_sfx_slot(defender->slot, -1);
                }
            }
        }
        wrestler_set_anim(w, anim, 3);
        move_event(ctx, 0);
        return;
    }
    case 7:
        wrestler_set_anim(w, 12956, 3);
        attacker->state_flags = (attacker->state_flags & 0xFEFB) | state_flags::RopeBreak;
        if (attacker->role_flags & defender->role_flags & role_flags::Legal)
            host_hud("hud_rope_break_message", 0, 0);
        w->state_step++;
        return;
    case 8:
        wrestler_turn_toward(w, w->facing_to_opponent, 227, 0);
        move_event(ctx, 0);
        return;
    case 9:
        wrestler_set_anim(w, 12936, 3);
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x80135C1C: the guest referee at a hold.
// - Two anim sets in referee_anim: 12941.. (sets stay_flags 0x04; first gets into a crouch, 12168, unless end_pose 2)
//   or 12948.. for a move with 0x800000.
// - Step 1: the ask (base).
// - Step 2: watching (base+1; walks in while stay_flags 0x02 and the distance is over the kept one).
// - C-left: step 3 a check (base+5, twice), then step 4 (base+6, sets the attacker's state_flags 0x408 on frame 1).
// - Other input / attacker 0x20: step 5 (base+3).
// - Attacker 0x200: step 6 the break (base+2 once past step 1, else 12943 / 12950 by end_pose: breaking the grab and
//   ducking back, 12950 ducking less); clears 0x200, sets 0x04, the rope-break message.
// - scratch_flags 0x04 chases it off (step 8, base+4).
void state_A7_referee_at_hold(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *watched = ctx->rec_a;
    Wrestler *attacker, *defender;
    if (watched->state == 72) {
        attacker = watched;
        defender = &g_wrestlers[watched->opponent];
    } else {
        attacker = &g_wrestlers[watched->opponent];
        defender = watched;
    }
    u16 chased_off = w->scratch_flags & scratch_flags::RefChasedOff;
    w->stay_flags &= ~stay_flags::ClosingIn;
    if (chased_off)
        w->state_step = 8;
    s32 anim_base = w->referee_anim;
    switch (w->state_step) {
    case 0:
        if (mem_u32(attacker->move + 0x20) & 0x800000) {
            w->referee_anim = 12948;
        } else {
            w->referee_anim = 12941;
            w->stay_flags |= stay_flags::DownAtHold;
        }
        w->aux_timer = 0;
        if (attacker->state_flags & state_flags::RefRopeBreak) {
            wrestler_set_step(w, 6);
        } else if (!(w->stay_flags & stay_flags::DownAtHold) || w->end_pose == 2) {
            wrestler_set_step(w, 1);
        } else {
            wrestler_set_anim(w, 12168, 3);
            wrestler_turn_toward(w, w->facing_to_opponent, 227, 0);
            if (w->anim_frames_left <= 0)
                wrestler_set_step(w, 1);
        }
        break;
    case 1:
        w->stay_flags |= stay_flags::Watching;
        w->hold_dist = w->opp_distance;
        wrestler_turn_toward(w, w->facing_to_opponent, 227, 0);
        if (attacker->state_flags & state_flags::RefRopeBreak) {
            wrestler_set_step(w, 6);
        } else {
            wrestler_set_anim(w, anim_base, 3);
            if (w->anim_frames_left <= 0)
                wrestler_set_step(w, 2);
        }
        break;
    case 2:
        w->stay_flags |= stay_flags::ClosingIn;
        wrestler_set_anim(w, anim_base + 1, 3);
        wrestler_turn_toward(w, w->facing_to_opponent, 227, 0);
        if (ctx->pressed & btn::CLeft) {
            s32 next = (attacker->state_flags & state_flags::RefRopeBreak) ? 6 : ((s16)w->aux_timer < 2 ? 3 : 4);
            wrestler_set_step(w, next);
        } else if ((ctx->pressed & (btn::A | btn::B | btn::Z | btn::DPad | btn::L | btn::R | btn::CButtons)) || ctx->stick_pushed || (attacker->state_flags & state_flags::Ending)) {
            wrestler_set_step(w, 5);
        }
        break;
    case 3:
        wrestler_set_anim(w, anim_base + 5, 3);
        if (attacker->state_flags & state_flags::Ending) {
            wrestler_set_step(w, 5);
            return;
        }
        if (w->anim_frames_left <= 0) {
            w->aux_timer = (u16)(w->aux_timer + 1);
            wrestler_set_step(w, 2);
        }
        break;
    case 4:
        wrestler_set_anim(w, anim_base + 6, 3);
        if (w->anim_frame == 1)
            attacker->state_flags = state_flags::FallCounted | state_flags::Defeated;
        move_event(ctx, 0);
        break;
    case 5:
        wrestler_set_anim(w, anim_base + 3, 3);
        move_event(ctx, 0);
        break;
    case 6: {
        s32 anim;
        if (w->stay_flags & stay_flags::Watching)
            anim = anim_base + 2;
        else
            anim = w->end_pose == 2 ? 12943 : 12950;
        wrestler_set_anim(w, anim, 3);
        attacker->state_flags = (attacker->state_flags & (u16)~(state_flags::RefRopeBreak | state_flags::RopeBreak)) | state_flags::RopeBreak;
        if (attacker->role_flags & defender->role_flags & role_flags::Legal)
            host_hud("hud_rope_break_message", 0, 0);
        w->state_step++;
        break;
    }
    case 7:
        wrestler_turn_toward(w, w->facing_to_opponent, 227, 0);
        move_event(ctx, 0);
        break;
    case 8:
        wrestler_set_anim(w, anim_base + 4, 3);
        move_event(ctx, 512);
        break;
    default:
        break;
    }
    if ((w->stay_flags & stay_flags::ClosingIn) && w->hold_dist < w->opp_distance) {
        Vec3 walk_step;
        vec_from_angle(w->facing_to_opponent, 0.25f, &walk_step);
        wrestler_translate(w, &walk_step);
    }
    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
}

// N64 0x800EC940: clears the slot's match statistics (three tables of 4 u16 at 0x8009FDF8 + 8 x slot, +0x20, +0x40).
static void stats_clear(s32 slot) {
    u32 stats = A_HIT_STATS + 8u * (u32)slot;
    for (u32 i = 0; i < 4; i++) {
        mem_w16(stats + 2 * i, 0);
        mem_w16(stats + 0x20 + 2 * i, 0);
        mem_w16(stats + 0x40 + 2 * i, 0);
    }
}

// N64 0x80111EC0: points the wrestler's damage history at its 30 byte pairs (0x801590E0 + 60 x slot) and clears them.
static void damage_history_init(Wrestler *w) {
    w->damage_hist_pos = 0;
    w->damage_history = 0x801590E0 + 60u * (u32)w->slot;
    for (u32 i = 0; i < 30; i++) {
        mem_w8(w->damage_history + 2 * i, 0);
        mem_w8(w->damage_history + 2 * i + 1, 0);
    }
}

// N64 0x80114CC4: the weight class in the attributes and the weight traits, from the wrestler's weight
// (string_get_value: pounds less 100, so the limits are 231 and 400 lb; 500-503 are the menu's weight classes).
void wrestler_set_size(Wrestler *w, s32 name, s32 bank) {
    s32 size = string_get_value(name, bank);
    if (size == 501)
        size = 140;
    else if (size == 502)
        size = 300;
    else if (size == 503 || size == 500)
        size = 120;
    mem_w8(w->attrs + offsetof(WrestlerAttrs, weight_class), (u8)(size / 42));
    u32 attr_bits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) &
                    ~(u32)(trait::WeightLight | trait::WeightHeavy | trait::WeightSuperHeavy);
    if (size >= 131)
        attr_bits |= size < 300 ? trait::WeightHeavy : trait::WeightSuperHeavy;
    else
        attr_bits |= trait::WeightLight;
    mem_w32(w->attrs + offsetof(WrestlerAttrs, traits), attr_bits);
}

// N64 0x80114DBC: resets a wrestler for a match or a run-in: spirit 50, its ids, its counters, links and flags (not
// state_timer, count_timer or aux_timer); health 255 and regions 50 for a run-in, else
// the results kept at 0x80097FB8; the AI, stats, damage history and regeneration.
void wrestler_reset(s32 slot, s32 roster, s32 run_in) {
    Wrestler *w = &g_wrestlers[slot];
    w->spirit = 50;
    w->slot = (s16)slot;
    w->roster_id = (s16)roster;
    w->hits_taken = 0;
    w->fall_chance = 0;
    w->down_hits = 0;
    w->down_damage = 0;
    w->escape = 0;
    w->rebound_count = 0;
    w->rebounds_left = -1;
    w->pair_other = 0;
    w->third_slot = 0;
    w->pair_slot = -1;
    w->pair_slot2 = -1;
    w->leap_over_slot = -1;
    w->dq_victim = 0;
    w->tag_state = 0;
    w->pin_count = 0;
    w->tko_count = 0;
    w->last_damage = 0;
    w->fall_move = 0xFFFF;
    w->frame_flags = 0;
    w->meter_flags = 0;
    w->weapon_flags = 0;
    w->reversal_flags = 0;
    w->end_flags = 0;
    w->action_flags = 0;
    w->update_flags = 0;
    w->tag_place_flags = 0;
    w->bonus_flags = 0;
    w->pose_flags = 0;
    w->misc_flags = 0;
    w->contact_flags = 0;
    w->pos.y = 90.0f;
    if (run_in) {
        w->health_max = 255;
        w->health = 255;
        w->weakest_region = 0;
        for (s32 i = 0; i < 5; i++)
            w->region[i] = 50.0f;
        w->role_flags &= (role_flags::CpuControlled | role_flags::Legal | role_flags::TeamA);
    } else {
        u32 cond = A_SLOT_CONDITION + 8u * (u32)slot;
        w->state = 0;
        w->state_step = 0;
        w->health_max = mem_u8(cond);
        w->health = mem_u8(cond);
        w->region[0] = (f32)mem_u8(cond + 1);
        w->region[1] = (f32)mem_u8(cond + 4);
        w->region[2] = (f32)mem_u8(cond + 2);
        w->region[3] = (f32)mem_u8(cond + 3);
        w->region[4] = (f32)mem_u8(cond + 5);
        u8 weakest = mem_u8(cond + 7);
        w->weakest_region = weakest < 4 ? weakest : 0;
    }
    w->tag_health = w->health;
    ai_state_init(slot);
    stats_clear(slot);
    damage_history_init(w);
    health_regen(w, 0);
    spirit_update(w, 0);
    hit_flash(w, 0);
}

// N64 0x80115E54: a wrestler's start spot: from tables by match type (0x80146474 on), on the floor in the shared
// backstage areas (20 and up), else in the ring, or on the apron for the odd slots in tag / handicap without rule 0x40
// (no tag). Empty slots at the origin on the floor.
void wrestler_start_place(Wrestler *w) {
    if (w->roster_id == -1) {
        w->pos = {0.0f, 0.0f, 0.0f};
        w->location |= location::OnFloor;
        return;
    }
    s32 arena = mem_s32(A_ARENA);
    if (arena >= arena_id::FirstSharedArea) {
        s32 column = (g_match_type >> 12) & 2;
        if (g_match_type & match_type::Handicap)
            column = 6;
        u32 spot = 0x80146474 + 4u * (u32)(column + w->slot) + 36u * (u32)(arena - 20);
        w->pos.x = (f32)mem_s16(spot);
        w->pos.y = 0.0f;
        w->location |= location::OnFloor;
        w->pos.z = (f32)mem_s16(spot + 2);
        return;
    }
    if (g_match_type & match_type::Singles) {
        u32 spot = 0x80146528 + 4u * (u32)w->slot;
        w->pos.x = (f32)mem_s16(spot);
        w->location |= location::InRing;
        w->pos.z = (f32)mem_s16(spot + 2);
    }
    if (g_match_type & (match_type::Tag | match_type::Handicap)) {
        if (w->slot == 2 && (g_match_type & match_type::Handicap)) {
            w->pos.x = (f32)mem_s16(0x8014652C);
            w->location |= location::InRing;
            w->pos.z = (f32)mem_s16(0x8014652E);
        } else if (!(g_match_rules & match_rules::NoTag)) {
            u32 spot = 0x80146538 + 4u * (u32)w->slot;
            w->pos.x = (f32)mem_s16(spot);
            w->pos.z = (f32)mem_s16(spot + 2);
            w->location |= (w->slot & 1) ? location::OnApron : location::InRing;
        } else {
            u32 spot = 0x80146548 + 4u * (u32)w->slot;
            w->pos.x = (f32)mem_s16(spot);
            w->location |= location::InRing;
            w->pos.z = (f32)mem_s16(spot + 2);
        }
    }
    if (!(g_match_type & (match_type::Elimination | match_type::TripleThreat)))
        return;
    u32 spot = 0x80146558 + 4u * (u32)w->slot;
    w->pos.x = (f32)mem_s16(spot);
    w->location |= location::InRing;
    w->pos.z = (f32)mem_s16(spot + 2);
}

// N64 0x800ECA54: at a match start and for a run-in (state 0xA3), handles one of the slot's 17 kinds of move a call,
// with the wrestler stood in the ring; the kinds in 0x80145118; 1 after the last. Kinds 0-14: the reach and frames go
// to the list block 0x8016B350 + 136 x slot. Kinds 15 / 16 (moves 265 / 266) are not measured (both stay 0): the move
// gets flag 0x2000000 unless its animation + 1 ends on the floor (player +6 == 2); ai_decide_ring_edge tests that flag.
s32 move_metrics_measure(s32 slot) {
    Wrestler *w = &g_wrestlers[slot];
    u32 lists = A_AI_MOVE_REACH + 136u * (u32)slot;
    s32 kind = mem_s32(0x8014513C);
    u32 entry = lists + 8u * (u32)kind;
    w->location = location::InRing;
    w->pos.x = 0.0f;
    w->pos.z = 0.0f;
    w->facing = 0;
    mem_w16(entry + 4, 0);
    s32 move = mem_s16(0x80145118 + 2u * (u32)kind);
    mem_w16(A_ANIM_SOUND_ON, 0);
    mem_w32(entry, 0);
    f32 stride = mem_f32(A_BUILD_SCALES + 4u * (u32)(s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, dive_reach)));
    if (kind == 11) {
        s32 n = 0;
        for (s32 move_id = 256; move_id < 265; move_id++) {
            wrestler_start_move(w, slot, move_id);
            if (w->move_anim) {
                wrestler_set_anim(w, move_anim_id(w, 0), 0);
                mem_w16(lists + 0x5C, (u16)(mem_u16(lists + 0x5C) + w->anim_player.hit_start));
                n++;
                f64 reach = (f64)mem_s16(w->move + 2);
                mem_wf32(lists + 0x58, (f32)((f64)mem_f32(lists + 0x58) + (reach + reach) * (f64)stride));
            }
        }
        if (n) {
            mem_w16(lists + 0x5C, (u16)NM_DIV(mem_s16(lists + 0x5C), n));
            mem_wf32(lists + 0x58, mem_f32(lists + 0x58) / (f32)n);
        }
    } else if (kind == 12 || kind == 13) {
        wrestler_start_move(w, slot, move);
        wrestler_set_anim(w, move_anim_id(w, 0), 0);
        mem_w16(entry + 4, w->anim_player.hit_start);
        f64 reach = (f64)mem_s16(w->move + 2);
        mem_wf32(entry, (f32)((reach + reach) * (f64)stride));
    } else if (kind < 15) {
        s32 anim = move;
        if (kind < 14) {
            wrestler_start_move(w, slot, move);
            anim = move_anim_id(w, 0);
        }
        wrestler_set_anim(w, anim, 0);
        for (s32 i = 0; i < w->anim_player.hit_start; i++)
            model_pose_in_place(w, nullptr, 0);
        // The move's first attacking joint (record +0xD), as just posed. Kind 14 starts no move, so it takes the joint
        // of kind 13's move 278, which is 0: the body's record, whose point is never written (zeros).
        s32 joint = mem_s8(w->move + 0xD);
        Vec3 joint_pos = {0.0f, 0.0f, 0.0f};
        if (joint > 0)
            joint_pos = g_models[slot].joint[joint - 1].pt_a_world;
        mem_wf32(entry, dist_to(&w->pos, &joint_pos));
        mem_w16(entry + 4, w->anim_player.hit_start);
    } else {
        wrestler_start_move(w, slot, move);
        wrestler_set_anim(w, move_anim_id(w, 1), 0);
        if (w->anim_player.location != 2) {
            u32 move_flags = A_MOVESETS + 19728u * (u32)slot + 36u * (u32)move + 32;
            mem_w32(move_flags, mem_u32(move_flags) | 0x2000000);
        }
    }
    w->location = 0;
    wrestler_set_anim(w, 11744, 0);  // back to standing idle (11744)
    mem_w16(A_ANIM_SOUND_ON, 1);
    s32 next = mem_s32(0x8014513C) + 1;
    mem_w32(0x8014513C, (u32)next);
    if (next >= 17) {
        mem_w32(0x8014513C, 0);
        return 1;
    }
    return 0;
}

// N64 0x801308FC: clears the replay bits (g_frame_bits) and the replay record's position (0x801593F8), and points the
// record's wrestler and object parts at its buffer (+0, +28800).
void match_buffers_reset() {
    g_frame_bits = 0;
    mem_w32(0x801593F8, 0);
    u32 buffer = mem_u32(A_REPLAY_BUF);
    mem_w32(A_REPLAY_WRESTLERS, buffer);
    mem_w32(A_REPLAY_OBJECTS, buffer + 28800);
}

// N64 0x8013140C: plays a recorded frame back (frame 0x80159408 of the 600-frame records at *0x801593E8, wrestlers, and
// *0x801593EC, objects), for a move's instant replay and the end replay: the wrestlers' poses and sounds, the breakable
// tables (host), the objects; the loop counts round. Rendering only.
void match_frame_extras() {
    u16 recorded_cam = (u16)mem_u32(0x80159410);
    if (g_frame_bits & frame_bits::ReplayFirstFrame) {
        mem_w16(A_CAM_REQUEST, recorded_cam);
        host_rope_push(11, 0, 0.0f);
    } else {
        mem_w16(A_CAM_REQUEST, recorded_cam & 0xFF3F);
    }
    g_frame_bits &= ~frame_bits::ReplayFirstFrame;
    s32 arena = mem_s32(A_ARENA);
    s32 frame = mem_s32(0x80159408);
    u32 reload_bit_at = 0x8014DB78;
    for (s32 i = 0; i < 4; i++, reload_bit_at += 4) {
        u32 rec = mem_u32(A_REPLAY_WRESTLERS) + 7200u * (u32)i + 12u * (u32)frame;
        if (g_wrestlers[i].roster_id != -1) {
            if (mem_s16(rec + 8) == -1) {
                host_model_visible(i, 0);
            } else {
                host_model_visible(i, 1);
                u16 anim_word = mem_u16(rec + 10);
                if (g_frame_bits & mem_u32(reload_bit_at))
                    anim_load((s16)i, mem_s16(rec + 8), (s16)(anim_word & 0x3FE));  // from the recorded frame, made even
                Vec3 pos = {(f32)((f64)mem_s16(rec) * 0.1), (f32)((f64)mem_s16(rec + 2) * 0.1), (f32)((f64)mem_s16(rec + 4) * 0.1)};
                // the facing: the low 10 bits of +6, signed, times 4 (the record's u16 +6 also holds the sound bits)
                s32 facing = mem_u16(rec + 6) & 0x3FF;
                if (facing & 0x200)
                    facing |= -1024;
                facing <<= 2;
                if (!(g_match_flags[1] & match_flags1::MatchOver)) {
                    u16 sound_bits = mem_u16(rec + 6);
                    s32 sfx = (sound_bits & 0x8000) ? 0x36 : 0;
                    if (sound_bits & 0x4000)
                        sfx = 47;
                    if (sound_bits & 0x2000)
                        sfx = 40;
                    if (sound_bits & 0x1000)
                        sfx = 0;
                    if (sound_bits & 0x800)
                        sfx = 55;
                    if (sfx)
                        host_sfx_slot(i, sfx);
                }
                s32 anim_frame = anim_word & 0x3FF;
                s32 mode;
                if (g_frame_bits & mem_u32(reload_bit_at)) {
                    anim_frame -= anim_word & 1;
                    mode = 0;
                } else if (anim_word & 0x8000) {
                    mode = 2;
                } else {
                    mode = (anim_word & 0x4000) ? 6 : 0;
                }
                model_animate(i, mem_s16(rec + 8), anim_frame, &pos, facing, nullptr, (s8)mode, 0, 0);
                g_frame_bits &= ~mem_u32(reload_bit_at);
            }
        }
        if (i == 0) {
            u16 anim_word = mem_u16(rec + 10);
            if (anim_word & 0x2000) {
                g_frame_bits |= frame_bits::ReplayTableStanding;
                host_hud(arena < arena_id::FirstBackstage ? "announce_table_reset" : arena == arena_id::Area24 ? "props_area24_reset" : "props_area21_reset", arena, 0);
            } else if (g_frame_bits & frame_bits::ReplayTableStanding) {
                g_frame_bits &= ~frame_bits::ReplayTableStanding;
                if (!(g_match_flags[1] & match_flags1::MatchOver))
                    host_sfx(51);
                host_hud(arena >= arena_id::FirstBackstage ? "props_start" : "announce_table_break", (g_match_flags[1] & match_flags1::MatchOver) ? 1 : 0, 0);
            }
            if (arena < arena_id::FirstBackstage) {
                host_hud((anim_word & 0x1000) ? "ring_steps_show" : "ring_steps_hide", 0, 0);
                host_hud((anim_word & 0x800) ? "ring_steps_show" : "ring_steps_hide", 1, 0);
            } else if (arena == arena_id::Area24) {
                host_hud((anim_word & 0x1000) ? "backstage_group_show" : "effect_group_show", 0, 0);
                host_hud((anim_word & 0x800) ? "backstage_group_show" : "effect_group_show", 1, 0);
            }
        }
    }
    for (s32 i = 0; i < 7; i++) {
        u32 rec = mem_u32(A_REPLAY_OBJECTS) + 7200u * (u32)i + 12u * (u32)frame;
        u8 holder_bits = mem_u8(rec);
        s32 holder = holder_bits & 7;
        if (holder_bits & 4)
            holder = (holder_bits & 7) | 0xFC;
        ObjectPose pose;
        pose.pos = {(f32)((f64)mem_s16(rec + 2) * 0.1), (f32)((f64)mem_s16(rec + 4) * 0.1), (f32)((f64)mem_s16(rec + 6) * 0.1)};
        for (s32 k = 0; k < 4; k++)
            pose.angle[k] = (s32)((f64)mem_s8(rec + 8 + (u32)k) * 16.0);
        object_model_update(i, (s8)holder, mem_s8(rec + 1), &pose);
        if (i == 6)
            ladder_hinge_start((holder_bits & 0x80) == 0, 1);
    }
    if (mem_s32(0x80159418))
        g_frame_bits &= ~frame_bits::ReplayNewFrame;
    else
        g_frame_bits |= frame_bits::ReplayNewFrame;
    s32 n = mem_s32(0x80159418) + 1;
    mem_w32(0x80159418, (u32)n);
    if (n >= mem_s32(0x80159414)) {
        mem_w32(0x80159418, 0);
        mem_w32(0x80159408, (u32)(mem_s32(0x80159408) + 1));
    }
    if (mem_s32(0x80159408) >= 600)
        mem_w32(0x80159408, 0);
    if (mem_s32(0x80159408) == mem_s32(0x8015940C)) {
        mem_w32(0x80159408, mem_u32(0x80159404));
        if (mem_s32(0x801593FC) != 9999)
            mem_w32(0x801593FC, (u32)(mem_s32(0x801593FC) - 1));
        if (mem_s32(0x801593FC) > 0) {
            g_frame_bits = (g_frame_bits & ~(frame_bits::ReplayTableStanding | frame_bits::ReplayFirstFrame | frame_bits::AllSlotsReload)) | frame_bits::ReplayFirstFrame | frame_bits::AllSlotsReload;
        } else {
            mem_w16(A_CAM_REQUEST, 0);
            g_frame_bits &= frame_bits::RecordWrapped;
        }
    }
}

// N64 0x80115000: places the wrestlers when a match or area starts.
// - Moving between areas (match flag 0x02): each at the new area's door by the order 0x80159608 (0x100 running in,
//   0x200 / 0x400 the pair walking in), a run-in going on.
// - A new match: each reset and measured, its role from the match type (referee, manager, run-in, team), start spot,
//   then the run-ins held back, the elimination entrants or line-ups, random health and spirit in the demo, the slots'
//   pads made 0-based, and the elimination tallies set up.
void match_init_wrestlers() {
    s32 arena = mem_s32(A_ARENA);
    u32 order = A_AREA_CHANGE_ORDER;
    if (g_match_flags[0] & match_flags0::AreaChange) {
        s32 door_index = 0;
        s32 prev = mem_s32(A_PREV_ARENA);
        if (arena >= arena_id::FirstBackstage) {
            door_index = arena;
            if (arena < arena_id::Area21) {
                if (arena >= arena_id::Area20)
                    door_index = prev < arena_id::FirstSharedArea ? 25 : prev + 5;
                else
                    door_index = prev >= arena_id::FirstSharedArea ? arena + 1 : arena - 9;
            }
        }
        u32 door = A_AREA_DOOR_SPOTS + 6u * (u32)door_index;
        for (s32 i = 0; i < 4; i++) {
            s32 entry = mem_s32(order + 4u * (u32)i);
            if (entry == -1)
                continue;
            Wrestler *w = &g_wrestlers[(u8)entry];
            if (w->roster_id == -1)
                continue;
            w->location = location::OnFloor;
            w->weapon_flags = 0;
            w->misc_flags &= (u16)~misc_flags::LeavingArea;
            pin_count_reset(w->slot);
            if (w->bonus_flags & bonus_flags::Bled)
                blood_stamp_apply(w->slot);
            w->pos.x = (f32)mem_s16(door);
            w->pos.y = 0.0f;
            w->pos.z = (f32)mem_s16(door + 2);
            w->facing = mem_s16(door + 4);
            if (entry & area_change_order::Running) {
                wrestler_set_state_free(w, state::AreaChange);
                vec_from_angle(w->facing, walk_speed(w, 8), &w->step_vec);
                w->state_step = 1;
                w->aux_timer = 20;
            } else if (entry & area_change_order::Walking) {
                wrestler_set_state_free(w, state::AreaChange);
                vec_from_angle(w->facing, 9.0f, &w->step_vec);
                w->facing = angle_add(w->facing, 2048);
                w->state_step = 3;
                w->aux_timer = 4;
            } else if (entry & area_change_order::Partner) {
                wrestler_set_state_free(w, state::AreaChange);
                const Wrestler *lead = &g_wrestlers[(u8)mem_s32(order + 4u * (u32)(i - 1))];
                Vec3 offset = {-45.0f, 0.0f, 50.0f};
                point_at_offset(&lead->pos, &offset, lead->facing, &w->pos);
                w->step_vec = g_wrestlers[0].step_vec;  // the original copies slot 0's step, not the lead's
                w->state_step = 5;
                w->aux_timer = 4;
            } else {
                if (w->state == state::RunIn) {
                    if (w->state_step < 15) {
                        wrestler_set_state_now(w, state::RunIn);
                        if (g_match_type & (match_type::Singles | match_type::Handicap))
                            w->state_step = 13;
                        else if (!(g_match_rules & 0x40000))
                            w->state_step = 4;
                        Vec3 back_step;
                        vec_from_angle(angle_add(w->facing, 2048), 200.0f, &back_step);
                        vec_add(&w->pos, &back_step, &w->pos);
                        continue;
                    }
                    mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) & (u16)~runin_flags::RunningIn);
                    if (g_match_type & match_type::Elimination)
                        w->entrant_flags |= entrant_flags::EliminationEntry;
                }
                wrestler_set_state_free(w, state::Standing);
            }
        }
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->roster_id != -1 && g_wrestlers[w->opponent].state == state::RunIn)
                opponent_switch_nearest(w, btn::CRight);
        }
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->roster_id != -1 && w->state != state::AreaChange)
                w->facing = angle_to(&w->pos, &g_wrestlers[w->opponent].pos);
        }
        return;
    }
    const u32 pads = A_SLOT_PAD;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        wrestler_reset(i, mem_s16(A_SLOT_ROSTER_LOADED + 2u * (u32)i), 0);
        while (!move_metrics_measure(i)) {
        }
        u32 type = g_match_type;
        if (type & mem_u32(0x80146440 + 4u * (u32)i))
            w->role_flags |= role_flags::CpuControlled;
        if (type & mem_u32(A_TEAM_A_TYPE_BITS + 4u * (u32)i))
            w->role_flags |= role_flags::TeamA;
        if (type & mem_u32(0x80146450 + 4u * (u32)i))
            w->role_flags |= role_flags::GuestReferee;
        if (type & 0x1000) {
            if (w->role_flags & role_flags::GuestReferee) {
                w->facing = 1820;
                w->opponent = 0;
                w->partner = i;
                w->location |= location::InRing;
                w->pos.x = -80.0f;
                w->pos.z = 80.0f;
            } else if (w->role_flags & role_flags::RunIn) {
                w->pos.x = 0.0f;
                w->pos.y = 0.0f;
                w->opponent = !(i & 1);
                w->partner = i & 1;
                w->location |= location::OnFloor;
                w->pos.z = 1500.0f;
            } else if (w->role_flags & role_flags::RingsideAlly) {
                w->location |= location::OnFloor;
                w->pos.x = (f32)mem_s16(0x80146460 + 4u * (u32)i);
                w->pos.y = 0.0f;
                w->opponent = i & 1;
                w->partner = i & 1;
                w->pos.z = (f32)mem_s16(0x80146462 + 4u * (u32)i);
            } else {
                w->role_flags |= role_flags::Legal;
                wrestler_start_place(w);
                w->opponent = i ^ 1;
                w->partner = (g_match_type & (match_type::Cage | match_type::GuestReferee)) ? i : (i | 2);
            }
        }
        if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
            if (w->role_flags & role_flags::GuestReferee) {
                w->facing = -512;
                w->opponent = 0;
                w->partner = i;
                w->location |= location::InRing;
                w->pos.x = 100.0f;
                w->pos.z = -100.0f;
            } else {
                w->role_flags |= role_flags::Legal;
                wrestler_start_place(w);
                w->opponent = (g_match_type & match_type::Elimination) ? (i ^ 3) : mem_s8(0x80146470 + (u32)i);
                w->partner = i;
            }
        }
        if (g_match_type & (match_type::Tag | match_type::Handicap)) {
            if (w->role_flags & role_flags::GuestReferee) {
                w->facing = -512;
                w->opponent = 0;
                w->partner = i;
                w->location |= location::InRing;
                w->pos.x = 100.0f;
                w->pos.z = -100.0f;
            } else if (w->role_flags & role_flags::RunIn) {
                w->pos.x = 0.0f;
                w->pos.y = 0.0f;
                w->opponent = 0;
                w->partner = i ^ 1;
                w->location |= location::OnFloor;
                w->pos.z = 1500.0f;
            } else {
                w->partner = i ^ 1;
                if (i == 2 && (g_match_type & match_type::Handicap))
                    w->partner = 2;
                wrestler_start_place(w);
                if (g_match_rules & match_rules::NoTag) {
                    w->opponent = i ^ 2;
                    w->role_flags |= role_flags::Legal;
                    if (i == 1 && (g_match_type & match_type::Handicap))
                        w->opponent = 2;
                } else {
                    if (!(i & 1))
                        w->role_flags |= role_flags::Legal;
                    w->opponent = (i & 2) ^ 2;
                }
            }
            if (g_match_rules & match_rules::NoTag) {
                if ((i & 1) && mem_s32(pads + 4u * (u32)i) == mem_s32(pads + 4u * (u32)(i ^ 1)))
                    w->role_flags |= role_flags::CpuControlled;
            } else if (!(w->role_flags & role_flags::Legal) && mem_s32(pads + 4u * (u32)i) == mem_s32(pads + 4u * (u32)(i ^ 1))) {
                w->role_flags |= role_flags::CpuControlled;
            }
        }
        pin_count_reset(i);
    }
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->location & location::OnApron)
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)ring_zone_of(&w->pos));
        else if (!(w->role_flags & role_flags::GuestReferee))
            w->facing = angle_to(&w->pos, &g_wrestlers[w->opponent].pos);
    }
    if (g_match_type & match_type::Singles) {
        for (s32 i = 2; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (!(w->role_flags & role_flags::RunIn))
                continue;
            s32 side = i & 1;
            g_wrestlers[side].partner = side;
            g_wrestlers[side].ally_id = w->roster_id;
            w->roster_id = -1;
            w->ally_attire = (u8)mem_u32(0x800A8960 + 4u * (u32)(i - 2));
            if (mem_u32(A_RUNIN_WHEN + 4u * (u32)side))
                mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | mem_u16(A_RUNIN_ARM_BITS + 2u * (u32)side));
            host_model_visible(i, 0);
        }
    }
    if ((g_match_type & match_type::Handicap) && (g_wrestlers[3].role_flags & role_flags::RunIn)) {
        g_wrestlers[2].ally_id = g_wrestlers[3].roster_id;
        g_wrestlers[3].roster_id = -1;
        g_wrestlers[3].ally_attire = (u8)mem_u32(0x800A8964);
        if (mem_u32(A_RUNIN_WHEN_SIDE1))
            mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | runin_flags::Side2Armed);
        host_model_visible(3, 0);
    }
    if (g_match_type & match_type::Elimination) {
        if (g_match_type & match_type::LineUps) {
            for (u32 i = 0; i < 4; i++)
                if (mem_u8(A_LINEUP_SIZE + i) == 1)
                    g_wrestlers[i].entrant_flags |= entrant_flags::LastEntrant;
        } else {
            mem_w32(A_ENTRANT_NEXT, 4);
            mem_w32(A_ENTRANT_COUNT, mem_u32(0x800457AC));
        }
    }
    if (g_match_type & match_type::Demo) {
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->role_flags & role_flags::Legal) {
                s16 health = (u8)rand_pool_next();
                w->health = health;
                w->health_max = health;
                w->spirit = (s16)(rand_pool_next() % 90 + 5);
            }
        }
    }
    if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
        s32 most = 0;
        for (u32 i = 0; i < 4; i++)
            if (mem_s32(pads + 4 * i) && most < mem_s32(pads + 4 * i))
                most = mem_s32(pads + 4 * i);
        s32 next = most + 1;
        for (u32 i = 0; i < 4; i++) {
            s32 pad = mem_s32(pads + 4 * i) - 1;
            if (pad < 0)
                pad = next++ - 1;
            mem_w32(pads + 4 * i, (u32)pad);
        }
    } else {
        for (u32 i = 0; i < 4; i++) {
            s32 pad = mem_s32(pads + 4 * i) - 1;
            mem_w32(pads + 4 * i, (u32)(pad < 0 ? 0 : pad));
        }
        if ((g_match_type & match_type::Singles) && !(g_match_type & match_type::GuestReferee) && !(g_match_type & match_type::Championship)) {
            mem_w32(pads + 8, 2);
            mem_w32(pads + 12, 3);
        }
    }
    if (g_match_type & match_type::Elimination) {
        u32 tally = A_FALL_TALLIES;
        for (s32 i = 0; i < 4; i++, tally += 28) {
            if (g_wrestlers[i].role_flags & role_flags::CpuControlled) {
                mem_w16(tally, 1);
            } else {
                mem_w8(tally, 1);
                mem_w8(tally + 1, 0);
            }
            for (u32 k = 2; k < 24; k++)
                mem_w8(tally + k, 0);
            mem_w32(tally + 24, (u32)g_wrestlers[i].team_member);
        }
    }
}

// N64 0x800EE0B8: 1 while any loaded wrestler (roster_id != -1) is in state 0xD0 (DragAttacker), or in 0xBE
// (AreaChange) at step 0; else 0. Called by match_frame.
s32 match_area_exit_running() {
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        if (w->state == state::DragAttacker)
            return 1;
        if (w->state == state::AreaChange && w->state_step == 0)
            return 1;
    }
    return 0;
}

// N64 0x80131BA0: 1 while g_frame_bits 0x02 (a replay is playing, HUD hidden) is set.
s32 match_hud_hidden() {
    return (g_frame_bits & frame_bits::Replaying) != 0 ? 1 : 0;
}

// N64 0x80131BB4: g_frame_bits bit 18 (0x40000); nm_frame.cpp sets it on frames where the counter 0x80159418 is 0
// (match_frame_extras, once a frame after its object loop) and clears it otherwise. For match_draw.
s32 replay_new_frame() {
    return (s32)((g_frame_bits >> 18) & 1);
}

}  // namespace nm
