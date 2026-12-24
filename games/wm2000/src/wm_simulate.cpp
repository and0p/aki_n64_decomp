// wm_simulate.cpp: deciding a match quit from the pause menu without playing it (match_simulate_result and its helpers).
// No No Mercy counterpart file.
// See README.md. Checked against the machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x80122F2C: decides a match's result without it being played (a simulated match) and records it.
// - Types 0x20300: type 0x200 plays slot 0 against 1 and 2 against 3 by their CPU levels (s16 at 0x80090290, the
//   higher wins; a tie goes to chance_check(500)), then the two winners; else slot 0 against 1.
// - Else type 0x10000: groups the loaded slots by CPU level (match_simulate_rank_slots), picks a winner from the
//   highest non-empty group (match_simulate_draw_top) and a loser from the lowest (match_simulate_draw_bottom),
//   the loser drawn again until they differ.
// - Else type 0x400: each slot with end_flags 0x01 clears it and takes the next entry of the list (index
//   0x801589E6, length 0x801589E4): +0x76 from the u16 table 0x800B0FC0, its CPU level from the byte table
//   0x8009EDE8, the index into 0x80099BC8 + 28 x slot; then each remaining entry goes to a random slot of the lowest
//   group (a level byte of 3 or more becomes a random 0-2), then winner and loser as for 0x10000.
// - The result code: 0x200000 for type 0x20000; for types 0x10300 0x10000 by chance_check(50) with
//   count-outs on, else 0x2000 by chance_check(600), else 0x1000; for type 0x400 0x10000. With a code, adds a
//   random 0-29 to the s16 at 0x8016F0AC and a random 0-59 to the s16 at 0x8016F0AE (each mod 60) and calls
//   match_record_fall(winner, loser, code | 0x100000, 1).
void match_simulate_result() {
    u32 code = 0;  // s6
    s8 winners[8] = {-1, -1};  // sp+16: bytes 0-1 set to -1 (? the rest is not written by the original)
    s8 losers[8] = {-1, -1, -1};  // sp+24: bytes 0-2 set to -1 (? the rest is not written by the original)
    s8 groups[16] = {};  // sp+32: three groups of four slots and a count (match_simulate_rank_slots fills it)
    u32 type = g_match_type;
    if (type & (match_type::Singles | match_type::Tag | match_type::Cage)) {
        if (type & match_type::Tag) {
            // Slots 0 / 1: s4 the higher CPU level, s5 the other.
            s32 top_a, low_a;  // s4, s5
            if (mem_s16(A_CPU_LEVEL) == mem_s16(0x80090292)) {
                // ? a tie gives 0 / 0 or 1 / 1: the asm sets both to the same slot.
                if ((s8)chance_check(500) != 0) {
                    top_a = 0;
                    low_a = 0;
                } else {
                    top_a = 1;
                    low_a = 1;
                }
            } else if (mem_s16(0x80090292) < mem_s16(A_CPU_LEVEL)) {
                top_a = 0;
                low_a = 1;
            } else {
                top_a = 1;
                low_a = 0;
            }
            // Slots 2 / 3: s0 the higher CPU level, s1 the other.
            s32 top_b, low_b;  // s0, s1
            if (mem_s16(0x80090294) == mem_s16(0x80090296)) {
                // ? the same tie quirk: 2 / 2 or 3 / 3.
                if ((s8)chance_check(500) != 0) {
                    top_b = 2;
                    low_b = 2;
                } else {
                    top_b = 3;
                    low_b = 3;
                }
            } else if (mem_s16(0x80090296) < mem_s16(0x80090294)) {
                top_b = 2;
                low_b = 3;
            } else {
                top_b = 3;
                low_b = 2;
            }
            u32 score_a = A_CPU_LEVEL + 2 * top_a;  // s3
            u32 score_b = A_CPU_LEVEL + 2 * top_b;  // s2
            if (mem_s16(score_a) == mem_s16(score_b) && (s8)chance_check(500) != 0) {
                winners[0] = (s8)top_a;
                losers[0] = (s8)low_b;
            } else if (mem_s16(score_b) < mem_s16(score_a)) {
                winners[0] = (s8)top_a;
                losers[0] = (s8)low_b;
            } else {
                winners[0] = (s8)top_b;
                losers[0] = (s8)low_a;
            }
        } else {
            if (mem_s16(A_CPU_LEVEL) == mem_s16(0x80090292) && (s8)chance_check(500) != 0) {
                winners[0] = 0;
                losers[0] = 1;
            } else if (mem_s16(0x80090292) < mem_s16(A_CPU_LEVEL)) {
                winners[0] = 0;
                losers[0] = 1;
            } else {
                winners[0] = 1;
                losers[0] = 0;
            }
        }
    } else if (type & match_type::TripleThreat) {
        match_simulate_rank_slots(groups);
        winners[0] = match_simulate_draw_top(groups);
        do {
            losers[0] = match_simulate_draw_bottom(groups);
        } while (winners[0] == losers[0]);
    } else if (type & match_type::Elimination) {
        s16 count = mem_s16(A_ENTRANT_COUNT);  // t2: the list's length
        for (s16 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            u16 end_bits = w->end_flags;
            if (!(end_bits & end_flags::Out))
                continue;
            s16 next = mem_s16(A_ENTRANT_NEXT);  // the list's next entry
            if (!(next < count))
                continue;
            w->end_flags = end_bits & (u16)~end_flags::Out;
            w->ally_id = (s16)(mem_u16(A_ENTRANT_ALLY_IDS + 2 * next));
            u8 level = mem_u8(A_ENTRANT_CPU_LEVEL + next);
            mem_w16(A_ENTRANT_NEXT, (u16)(next + 1));
            mem_w16(A_CPU_LEVEL + 2 * i, level);
            mem_w32(A_FALL_TALLY_ENTRANT + 28 * i, (u32)(s32)next);
        }
        if (mem_s16(A_ENTRANT_NEXT) < mem_s16(A_ENTRANT_COUNT)) {
            s16 next;
            do {
                match_simulate_rank_slots(groups);
                s8 slot = match_simulate_draw_bottom(groups);  // s0
                s16 entry = mem_s16(A_ENTRANT_NEXT);
                if ((u32)slot >= 4)
                    WM_UNDECOMPILED("match_simulate_result: slot from match_simulate_draw_bottom out of range");  // the original does not check
                g_wrestlers[slot].ally_id = (s16)(mem_u16(A_ENTRANT_ALLY_IDS + 2 * entry));
                u8 level_byte = mem_u8(A_ENTRANT_CPU_LEVEL + entry);
                s8 level;
                if (level_byte < 3) {
                    level = (s8)level_byte;
                } else {
                    s16 roll = (s16)rand_pool_next();
                    level = (s8)(roll - (roll / 3) * 3);  // a random 0-2
                }
                mem_w16(A_CPU_LEVEL + 2 * slot, (u16)(s16)level);
                s16 current_entry = mem_s16(A_ENTRANT_NEXT);
                mem_w32(A_FALL_TALLY_ENTRANT + 28 * slot, (u32)(s32)current_entry);
                next = (s16)(current_entry + 1);
                mem_w16(A_ENTRANT_NEXT, (u16)next);
            } while (next < mem_s16(A_ENTRANT_COUNT));
        }
        match_simulate_rank_slots(groups);
        winners[0] = match_simulate_draw_top(groups);
        do {
            losers[0] = match_simulate_draw_bottom(groups);
        } while (winners[0] == losers[0]);
    }
    // The result code.
    u32 type_now = g_match_type;
    if (type_now & match_type::Cage) {
        code = result_cause::CageEscape;
    } else if (type_now & (match_type::Singles | match_type::Tag | match_type::TripleThreat)) {
        if (mem_s8(A_COUNTOUT_OPTION) != countout::Off && (s8)chance_check(50) != 0)
            code = result_cause::CountOut;
        else if ((s8)chance_check(600) != 0)
            code = result_cause::Pinfall;
        else
            code = result_cause::Submission;
    } else if (type_now & match_type::Elimination) {
        code = result_cause::CountOut;
    }
    if (code == 0)
        return;
    // The match clock (No Mercy's g_match_minutes, read here as two s16: +0 and +2).
    s16 roll = (s16)rand_pool_next();
    s32 clock_value = mem_s16(A_MATCH_CLOCK) + (s16)(roll % 30);
    mem_w16(A_MATCH_CLOCK, (u16)(clock_value % 60));
    roll = (s16)rand_pool_next();
    clock_value = mem_s16(A_MATCH_CLOCK + 2) + (s16)(roll % 60);
    mem_w16(A_MATCH_CLOCK + 2, (u16)(clock_value % 60));
    match_record_fall(winners, losers, code | result_cause::MatchOver, 1);
}

// N64 0x8012353C: groups the loaded slots (+0x02 not -1) without end_flags 0x01 by their CPU level (0-2, the s16
// at 0x80090290 + 2 x slot): three groups of 5 bytes, four slots and a count at +4.
void match_simulate_rank_slots(s8 *groups) {
    for (s16 group_index = 0; group_index < 3; group_index++) {
        for (s16 j = 0; j < 4; j++)
            groups[group_index * 5 + j] = 0;
        groups[group_index * 5 + 4] = 0;
    }
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        if (w->end_flags & end_flags::Out)
            continue;
        s16 level = mem_s16(A_CPU_LEVEL + 2 * i);
        if ((u32)level >= 3)
            WM_UNDECOMPILED("match_simulate_rank_slots: level out of range");  // the original does not check
        s8 *group = groups + level * 5;
        group[group[4]] = (s8)i;
        group = groups + mem_s16(A_CPU_LEVEL + 2 * i) * 5;
        group[4] = (s8)((u8)group[4] + 1);
    }
}

// N64 0x80123680: a random slot of the last non-empty group of match_simulate_rank_slots's record (groups 2, 1, 0); 0
// if all are empty.
s8 match_simulate_draw_top(s8 *groups) {
    for (s16 group_index = 2; group_index >= 0; group_index--) {
        s8 *group = groups + group_index * 5;
        if (group[4] == 0)
            continue;
        s16 roll = (s16)rand_pool_next();
        s32 pick = WM_REM(roll, group[4]);
        if (pick < 0)
            WM_UNDECOMPILED("match_simulate_draw_top: negative pick");  // the original does not check
        return group[pick];
    }
    return 0;
}

// N64 0x80123720: a random slot of the first non-empty group of match_simulate_rank_slots's record (groups 0, 1, 2); 1
// if all are empty.
s8 match_simulate_draw_bottom(s8 *groups) {
    for (s16 group_index = 0; group_index < 3; group_index++) {
        s8 *group = groups + group_index * 5;
        if (group[4] == 0)
            continue;
        s16 roll = (s16)rand_pool_next();
        s32 pick = WM_REM(roll, group[4]);
        if (pick < 0)
            WM_UNDECOMPILED("match_simulate_draw_bottom: negative pick");  // the original does not check
        return group[pick];
    }
    return 1;
}
}  // namespace wm2000
