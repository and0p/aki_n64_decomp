// vp_simulate.cpp: deciding a match without playing it (match_simulate_result and its helpers, with the finishing-move
// pick). No No Mercy counterpart file.
// See README.md. Checked against the machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x8012C36C: decides a match without playing it.
// - match_simulate_pick_sides picks the winner(s) and loser(s).
// - The result is drawn for the first winner: count-out / over the top 0x10000 when
//   match_simulate_result_allowed allows it (and, if any other result is allowed, on a 50/1000
//   chance), else TKO 0x8000 (on a 500 / 400 / 100 chance when pin or submission is allowed
//   too), else submission 0x1000 or pin 0x2000 (submission on a 500 / 400 chance when pin is allowed
//   too).
// - For a submission or pin the finishing move (the first loser's fall_move) is drawn from the
//   winner's moves of that kind (finish_moves_list, kind 128 / 512) by category bit (0x80000000 on
//   600/1000, then 0x40000000 and 0x20000000 on 500/1000 each, then 0x10000000), the pin's only on
//   a 500/1000 chance.
// - Then the clock is moved on (match_simulate_advance_clock) and the fall recorded
//   (match_record_fall with 0x01100000).
void match_simulate_result() {
    u32 list = heap_alloc(1168);   // the winner's moves of the kind (finish_moves_list)
    u32 picks = heap_alloc(1168);  // the ones with the category bit (finish_moves_pick)
    // the two 292-word lists are host arrays here (the callees take host pointers); the heap blocks are
    // still taken and freed as in the original but stay unwritten
    static s32 list_h[292], picks_h[292];
    s32 winners[2];
    s32 losers[3];
    match_simulate_pick_sides(winners, losers);
    if ((u32)winners[0] >= 4)
        VP_UNDECOMPILED("winner slot outside 0..3");  // the original does not check
    Wrestler *w = &g_wrestlers[winners[0]];
    u32 code;
    if (match_simulate_result_allowed(w, result_cause::CountOut) &&
        (!(match_simulate_result_allowed(w, result_cause::Pinfall) || match_simulate_result_allowed(w, result_cause::Submission) ||
           match_simulate_result_allowed(w, result_cause::Tko)) ||
         chance_check(50))) {
        code = result_cause::CountOut;
    } else {
        s32 chance;
        if (g_match_rules & match_rules::PointRule)
            chance = 500;
        else
            chance = (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) ? 400 : 100;
        if (match_simulate_result_allowed(w, result_cause::Tko) &&
            (!(match_simulate_result_allowed(w, result_cause::Pinfall) || match_simulate_result_allowed(w, result_cause::Submission)) ||
             chance_check(chance))) {
            code = result_cause::Tko;
        } else {
            chance = (g_match_rules & match_rules::PointRule) ? 500 : 400;
            if (match_simulate_result_allowed(w, result_cause::Submission) &&
                (!match_simulate_result_allowed(w, result_cause::Pinfall) || chance_check(chance)))
                code = result_cause::Submission;
            else
                code = result_cause::Pinfall;
        }
    }
    if ((u32)losers[0] >= 4)
        VP_UNDECOMPILED("loser slot outside 0..3");  // the original does not check
    g_wrestlers[losers[0]].fall_move = -1;
    if (code & (result_cause::Submission | result_cause::Pinfall)) {
        if (code & result_cause::Submission) {
            s32 move_id = -1;
            if (finish_moves_list(w, list_h, 128)) {
                if (chance_check(600))
                    move_id = finish_moves_pick(list_h, picks_h, 0x80000000u);
                if (move_id == -1 && chance_check(500))
                    move_id = finish_moves_pick(list_h, picks_h, 0x40000000u);
                if (move_id == -1 && chance_check(500))
                    move_id = finish_moves_pick(list_h, picks_h, 0x20000000u);
                if (move_id == -1)
                    move_id = finish_moves_pick(list_h, picks_h, 0x10000000u);
            }
            g_wrestlers[losers[0]].fall_move = (s16)move_id;
        }
        if (code & result_cause::Pinfall) {
            if (chance_check(500) && finish_moves_list(w, list_h, 512)) {
                s32 move_id = -1;
                if (chance_check(600))
                    move_id = finish_moves_pick(list_h, picks_h, 0x80000000u);
                if (move_id == -1 && chance_check(500))
                    move_id = finish_moves_pick(list_h, picks_h, 0x40000000u);
                if (move_id == -1 && chance_check(500))
                    move_id = finish_moves_pick(list_h, picks_h, 0x20000000u);
                if (move_id == -1)
                    move_id = finish_moves_pick(list_h, picks_h, 0x10000000u);
                g_wrestlers[losers[0]].fall_move = (s16)move_id;
            }
        }
    }
    match_simulate_advance_clock(&code);
    match_record_fall(winners, losers, code | (result_cause::MatchOver | result_cause::Simulated), 1);
    heap_free(picks);
    heap_free(list);
}

// N64 0x8012C75C: picks the sides of a match decided without playing it.
// - winners[0..1] and losers[0..2] start at -1.
// - In match type 0x400 (elimination, entrants), every slot that is out (end_flags 0x01) takes the
//   next entrant while entrants are left (0x8015DBB8 below the entrant count 0x8015DBB4): the bit
//   is cleared, +0x90 comes from 0x800B5CC0, the slot's CPU level 0x8009B0C0 from 0x800A44A8, the record
//   0x8009FCF8 + 28 x slot gets the entrant index.
// - Then, while entrants are left, a slot drawn from the bottom of the ranking
//   (match_simulate_draw_slot(..., 0)) is replaced by the next entrant the same way.
// - Last: the ranking is drawn again; in match type 0x200 one slot from the top wins with its
//   partner (slot ^ 1) over slot ^ 2 and ^ 3; otherwise one from the top beats one from the bottom.
void match_simulate_pick_sides(s32 *winners, s32 *losers) {
    s32 bins[25];  // match_simulate_rank_slots's ranking: five bins of {slot[4], count}
    winners[0] = -1;
    winners[1] = -1;
    losers[0] = -1;
    losers[1] = -1;
    losers[2] = -1;
    if (g_match_type & match_type::Elimination) {
        s32 count = mem_s32(A_ENTRANT_COUNT);  // the entrant count, read once for this loop
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            u16 flags = w->end_flags;
            if (!(flags & end_flags::Out))
                continue;
            s32 entrant = mem_s32(A_ENTRANT_NEXT);  // the next entrant
            if (!(entrant < count))
                continue;
            w->end_flags = flags & (u16)~end_flags::Out;
            wf<u16>(w, 0x90) = mem_u16(A_ENTRANT_ALLY_IDS + 2u * (u32)entrant);  // No Mercy's ally_id
            u8 level = mem_u8(A_ENTRANT_CPU_LEVEL + (u32)entrant);
            mem_w32(A_ENTRANT_NEXT, (u32)(entrant + 1));
            mem_w16(A_CPU_LEVEL + 2u * (u32)i, level);  // the slot's CPU level (as elimination_record)
            mem_w32(A_FALL_TALLY_ENTRANT + 28u * (u32)i, (u32)entrant);
        }
        if (mem_s32(A_ENTRANT_NEXT) < mem_s32(A_ENTRANT_COUNT)) {
            s32 entrant;
            do {
                match_simulate_rank_slots(bins);
                s32 slot = match_simulate_draw_slot(bins, 0);
                if ((u32)slot >= 4)
                    VP_UNDECOMPILED("slot outside 0..3");  // the original does not check
                entrant = mem_s32(A_ENTRANT_NEXT);
                wf<u16>(&g_wrestlers[slot], 0x90) = mem_u16(A_ENTRANT_ALLY_IDS + 2u * (u32)entrant);
                u8 level = mem_u8(A_ENTRANT_CPU_LEVEL + (u32)entrant);
                mem_w32(A_ENTRANT_NEXT, (u32)(entrant + 1));
                mem_w16(A_CPU_LEVEL + 2u * (u32)slot, level);
                mem_w32(A_FALL_TALLY_ENTRANT + 28u * (u32)slot, (u32)entrant);
            } while (entrant + 1 < mem_s32(A_ENTRANT_COUNT));
        }
    }
    match_simulate_rank_slots(bins);
    if (g_match_type & match_type::Tag) {
        s32 slot = match_simulate_draw_slot(bins, 1);
        winners[0] = slot;
        winners[1] = slot ^ 1;
        losers[0] = winners[0] ^ 2;
        losers[1] = winners[0] ^ 3;
    } else {
        winners[0] = match_simulate_draw_slot(bins, 1);
        losers[0] = match_simulate_draw_slot(bins, 0);
    }
}

// N64 0x8012C9AC: ranks the slots for a match decided without playing it, into five bins of
// {slot[4] (-1 empty), count} (20 bytes a bin).
// - Every legal man (role_flags 0x08) in the match that is not out (end_flags 0x01) goes in the bin
//   of its CPU level 0x8009B0C0[slot], on a 50/1000 chance moved by -5..4 and clamped to 0..4.
// - With fewer than two such slots the ranking is slots 0 and 1 in bin 0 and every other bin empty.
void match_simulate_rank_slots(s32 *bins) {
    for (s32 bin_index = 0; bin_index < 5; bin_index++) {
        for (s32 k = 3; k >= 0; k--)
            bins[5 * bin_index + k] = -1;
        bins[5 * bin_index + 4] = 0;
    }
    s32 n = 0;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // not in the match
            continue;
        if (!(w->role_flags & role_flags::Legal))  // not a legal man
            continue;
        if (w->end_flags & end_flags::Out)  // out
            continue;
        n++;
        s32 rank = mem_s16(A_CPU_LEVEL + 2u * (u32)i);
        if (chance_check(50)) {
            rank = (rank - 5) + rand_pool_next() % 10;
            if (rank < 0)
                rank = 0;
            else if (!(rank < 5))
                rank = 4;
        }
        if ((u32)rank >= 5)
            VP_UNDECOMPILED("rank outside the five bins");  // the original does not check
        s32 *bin = bins + 5 * rank;
        if ((u32)bin[4] >= 4)
            VP_UNDECOMPILED("bin already full");  // the original does not check
        bin[bin[4]] = i;
        bin[4] = bin[4] + 1;
    }
    if (n < 2) {
        bins[4] = 2;
        bins[0] = 0;
        bins[1] = 1;
        bins[9] = 0;
        bins[14] = 0;
        bins[19] = 0;
        bins[24] = 0;
    }
}

// N64 0x8012CB50: draws a slot from match_simulate_rank_slots's ranking and takes it out: from the top bin
// down (from_top != 0, starting at bin 4) or the bottom bin up (bin 0), the first bin with any
// slot, a random one of them (rand_pool_next % count); the rest move down and the last place is
// set to -1.
s32 match_simulate_draw_slot(s32 *bins, s32 from_top) {
    s32 bin_index = (from_top != 0) ? 4 : 0;
    for (;;) {
        if ((u32)bin_index >= 5)
            VP_UNDECOMPILED("every bin empty");  // ? the original walks on past the bins
        s32 *bin = bins + 5 * bin_index;
        if (bin[4] != 0) {
            s32 k = VP_REM(rand_pool_next(), bin[4]);
            if ((u32)k >= 4)
                VP_UNDECOMPILED("draw outside the bin");  // the original does not check
            s32 pick = bin[k];
            for (; k < 3; k++)
                bin[k] = bin[k + 1];
            bin[3] = -1;
            bin[4] = bin[4] - 1;
            return pick;
        }
        if (from_top == 0)
            bin_index++;
        else
            bin_index--;
    }
}

// N64 0x8012CC2C: moves the match clock on for a match decided without playing it.
// - With a pin, submission or TKO (code 0xB000) under g_match_rules 0x08 the code gets
//   0x20000000.
// - The time left to the limit, in seconds: under rule 0x10000 with the round length option
//   0x800A1B91, the round's (table 0x80153784) left, plus whole rounds left of option 0x8009FDC4
//   (table 0x80153790, the round count 0x80174EFC) when that is set; otherwise the time limit
//   option 0x8009C1C0 from the table 0x80153770.
// - It is capped at 180 / 90 s (code 0x20000000; the second under rule 0x10000) or 1500 / 300 s,
//   the cap doubled on a 300/1000 chance, and scaled by a random 0.1-0.999 (rand_pool_next % 900
//   + 100, thousandths); that many seconds go on g_match_minutes / seconds (0x80175AAC /
//   0x80175AB0).
// - In rounds (rule 0x10000, both options set) the minutes past a round's length start the next
//   round (0x80174EFC + 1), a clock at 0:00 is made 0:01, and with code 0x00808000 a clock under
//   0:11 gets 10 s more.
void match_simulate_advance_clock(u32 *code) {
    const u32 kSeconds = 0x80175AB0;  // the match clock's seconds
    u32 cause = *code;
    if ((cause & (result_cause::Submission | result_cause::Pinfall | result_cause::Tko)) && (g_match_rules & match_rules::Knockout))
        *code = cause | result_cause::SimShortMatch;
    s32 time_left;
    if ((g_match_rules & match_rules::PointRule) && mem_s8(A_ROUND_LENGTH_OPTION) != round_length::None &&
        mem_s8(A_ROUND_COUNT_OPTION) != 0) {
        s32 round_minutes = mem_s8(A_ROUND_MINUTES + (u32)(s32)mem_s8(A_ROUND_LENGTH_OPTION));  // the round length, minutes
        s32 rounds = mem_s8(A_ROUND_COUNTS + (u32)(s32)mem_s8(A_ROUND_COUNT_OPTION));
        time_left = (rounds - mem_s32(A_ROUND)) * 60 * round_minutes;
        time_left = time_left + (round_minutes - mem_s32(A_MATCH_CLOCK) - 1) * 60;
    } else if ((g_match_rules & match_rules::PointRule) && mem_s8(A_ROUND_LENGTH_OPTION) != round_length::None &&
               mem_s8(A_ROUND_COUNT_OPTION) == 0) {
        s32 round_minutes = mem_s8(A_ROUND_MINUTES + (u32)(s32)mem_s8(A_ROUND_LENGTH_OPTION));
        time_left = (round_minutes - mem_s32(A_MATCH_CLOCK) - 1) * 60;
    } else {
        s32 limit_minutes = mem_s8(A_TIME_LIMITS + (u32)(s32)mem_s8(A_TIME_LIMIT));  // the time limit, minutes
        time_left = (limit_minutes - mem_s32(A_MATCH_CLOCK) - 1) * 60;
    }
    time_left = time_left + 59 - mem_s32(kSeconds);
    s32 cap;
    if (*code & result_cause::SimShortMatch)
        cap = (g_match_rules & match_rules::PointRule) ? 90 : 180;
    else
        cap = (g_match_rules & match_rules::PointRule) ? 300 : 1500;
    if (chance_check(300))
        cap = cap << 1;
    if (cap < time_left)
        time_left = cap;
    s32 thousandths = rand_pool_next() % 900 + 100;
    f64 scaled = (f64)time_left * 0.001;  // the f64 at 0x80157050
    scaled = scaled * (f64)thousandths;
    s32 added_seconds = (s32)scaled;  // trunc.w.d
    s32 minutes = mem_s32(A_MATCH_CLOCK) + added_seconds / 60;
    mem_w32(A_MATCH_CLOCK, (u32)minutes);
    s32 seconds = mem_s32(kSeconds) + (added_seconds - (added_seconds / 60) * 60);
    mem_w32(kSeconds, (u32)seconds);
    if (!(seconds < 60)) {
        mem_w32(A_MATCH_CLOCK, (u32)(minutes + 1));
        mem_w32(kSeconds, (u32)(seconds - 60));
    }
    if (!(g_match_rules & match_rules::PointRule))
        return;
    s8 length_option = mem_s8(A_ROUND_LENGTH_OPTION);
    if (length_option == round_length::None)
        return;
    if (mem_s8(A_ROUND_COUNT_OPTION) == 0)
        return;
    if (!(mem_s32(A_MATCH_CLOCK) < mem_s8(A_ROUND_MINUTES + (u32)(s32)length_option))) {
        s32 over_minutes;
        do {
            over_minutes = mem_s32(A_MATCH_CLOCK) - mem_s8(A_ROUND_MINUTES + (u32)(s32)length_option);
            mem_w32(A_MATCH_CLOCK, (u32)over_minutes);
            mem_w32(A_ROUND, (u32)(mem_s32(A_ROUND) + 1));
        } while (!(over_minutes < mem_s8(A_ROUND_MINUTES + (u32)(s32)length_option)));
    }
    if (mem_s32(A_MATCH_CLOCK) == 0 && mem_s32(kSeconds) == 0)
        mem_w32(kSeconds, 1);
    if ((*code & (result_cause::Tko | result_cause::OutOfPoints)) && mem_s32(A_MATCH_CLOCK) == 0 && mem_s32(kSeconds) < 11)
        mem_w32(kSeconds, (u32)(mem_s32(kSeconds) + 10));
}

// N64 0x8012D024: whether result `code` is allowed for a match decided without playing it, for the
// winner `w`.
// - 0x2000 (pin): g_match_rules 0x20 without rule 0x10000, and not trait MountOnDowned.
// - 0x1000 (submission): rule 0x10.
// - 0x8000 (TKO): without rule 0x10000 rule 0x1001 (TKO / first blood); with it, rule 0x1001 or a point-rule setting
//   (0x800B5D15) that is not 0.
// - 0x10000 (count-out / over the top): rule 0x400 or the count-out option 0x800A4050.
// - Anything else 0.
s32 match_simulate_result_allowed(Wrestler *w, s32 code) {
    if (code == result_cause::Pinfall) {
        if (g_match_rules & match_rules::PointRule)
            return 0;
        if (!(g_match_rules & match_rules::Pin))
            return 0;
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::MountOnDowned)
            return 0;
        return 1;
    }
    if (code < 0x2001) {
        if (code == result_cause::Submission)
            return (g_match_rules & match_rules::Submission) != 0;
        return 0;
    }
    if (code == result_cause::Tko) {
        u32 rules = g_match_rules;
        if (!(rules & match_rules::PointRule))
            return (rules & (match_rules::Tko | match_rules::FirstBlood)) != 0;
        if (rules & (match_rules::Tko | match_rules::FirstBlood))
            return 1;
        return mem_s8(A_POINT_RULE_SETTING) != point_rule::Off;  // ?
    }
    if (code == result_cause::CountOut) {
        if (g_match_rules & match_rules::OverTheTop)
            return 1;
        return mem_s8(A_COUNTOUT_OPTION) != countout::Off;  // the count-out option
    }
    return 0;
}

// N64 0x8012D118: fills `out` with w's moves that can end the match (a flag of `mask` in the record).
// - out[0..291] are first set to -1.
// - The entry list is the pointer at 0x8003D924 (0x8003D92C with trait StyleShoot, 0x8003D928
//   with bit 0x02, the latter winning), 10-byte entries ended by id -1.
// - Ids 72, 83, 129, 139, 153, 168, 253, 255 and 287 are skipped; otherwise the slot's move for the
//   id (s16 table 0x800906B0, 0x448 bytes a slot) is taken when it is not 0 and the move record's
//   word +0x1C (0x800A4AC0, 0x4480 bytes a slot, 32 a record) has a bit of `mask`.
// - Each kept word is the move's animation number (sign-extended) with bit 0x80000000 when the id is one of the
//   attribute record's +0x1C / +0x20 (No Mercy's finisher fields), 0x40000000 for ids 70, 71, 81,
//   82, 103, 128, 138, 147, 151, 257, 262, 275, 0x20000000 when the record word has 0x8000, and
//   always 0x10000000.
// - Returns the number kept.
s32 finish_moves_list(Wrestler *w, s32 *out, u32 mask) {
    for (s32 i = 291; i >= 0; i--)
        out[i] = -1;
    u32 move_recs = A_MOVESETS + (u32)((s32)w->slot * 0x4480);  // the slot's 32-byte move records
    u32 list = mem_u32(A_MOVE_LISTS);
    u32 attr_flags = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
    s32 n = 0;
    if (attr_flags & 4)
        list = mem_u32(A_MOVE_LIST_ATTR4);
    if (attr_flags & 2)
        list = mem_u32(A_MOVE_LIST_ATTR2);
    for (; mem_s16(list) != -1; list += 10) {
        s16 id = mem_s16(list);
        switch (id) {
        case 72: case 83: case 129: case 139: case 153:
        case 168: case 253: case 255: case 287:
            continue;
        default:
            break;
        }
        s16 move_id = mem_s16(A_MOVE_ANIMS + (u32)((s32)w->slot * 0x448) + (u32)((s32)id * 2));
        if (move_id == 0)
            continue;
        if ((mem_u32(move_recs + (u32)((s32)id * 32) + 28) & mask) == 0)
            continue;
        *out = (s32)move_id;
        if (mem_s16(list) == mem_s16(w->attrs + offsetof(WrestlerAttrs, finisher)) || mem_s16(list) == mem_s16(w->attrs + offsetof(WrestlerAttrs, finisher2)))
            *out = (s32)((u32)(s32)move_id | 0x80000000u);
        switch (mem_s16(list)) {
        case 70: case 71: case 81: case 82: case 103: case 128:
        case 138: case 147: case 151: case 257: case 262: case 275:
            *out = (s32)((u32)*out | 0x40000000u);
            break;
        default:
            break;
        }
        if (mem_u32(move_recs + (u32)((s32)mem_s16(list) * 32) + 28) & 0x8000)
            *out = (s32)((u32)*out | 0x20000000u);
        n++;
        *out = (s32)((u32)*out | 0x10000000u);
        out++;
    }
    return n;
}

// N64 0x8012D3B4: picks one entry at random from a -1-ended list (as finish_moves_list builds): the
// entries with a bit of `mask` are copied to `out` without their top four bits, and one of them is
// returned (rand_pool_next() % count); -1 when none has the bit.
s32 finish_moves_pick(const s32 *list, s32 *out, u32 mask) {
    s32 n = 0;
    if (*list != -1) {
        s32 *dest = out;
        do {
            u32 entry = (u32)*list;
            if (entry & mask) {
                *dest++ = (s32)(entry & 0x0FFFFFFFu);
                n++;
            }
            list++;
        } while (*list != -1);
    }
    if (n == 0)
        return -1;
    s32 roll = rand_pool_next();
    return out[VP_REM(roll, n)];
}
}  // namespace vpw2
