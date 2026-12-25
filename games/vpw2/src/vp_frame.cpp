// vp_frame.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_frame.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800FA2FC: clears the slot's match statistics: its u16 entry in each of the three tables of
// four at 0x8009C1A8, 0x8009C1B0 and 0x8009C1B8.
// No Mercy: stats_clear (0x800EC940). No Mercy's tables hold 4 u16 per slot (8 bytes a slot, the
// tables 0x20 apart) and clears all four; here each table is one u16 per slot (the tables 8 bytes
// apart) and one entry per table is cleared.
void stats_clear(s32 slot) {
    mem_w16(A_HIT_STATS + 2u * (u32)slot, 0);
    mem_w16(A_HIT_STATS_1 + 2u * (u32)slot, 0);
    mem_w16(A_HIT_STATS_2 + 2u * (u32)slot, 0);
}

// N64 0x800FA3BC: at a match start and for a run-in (state 0xA7), handles one of the 17 kinds of move a call
// for the slot.
// No Mercy: move_metrics_measure (0x800ECA54). What differs:
// - The whole place_action_flags word is set to 8 during the measurement and to 0 after (No Mercy: location
//   1 / 0).
// - The kind's entry is not cleared first (No Mercy clears it for every kind; here only kind 11
//   clears its entry).
// - The posing call is model_animate(slot, anim_id, frame, &pos, 0, 0) where No Mercy calls
//   model_pose_in_place(w, 0, 0); the distance is line_xz(&pos, &p, 0) (No Mercy dist_to).
// - Kinds 12 / 13 and the posed kinds re-read the kind counter for the entry's address after the
//   calls.
// - The move flag table is 32 bytes a move and 17536 a slot at 0x800A4ADC (No Mercy 36 / 19728 at
//   0x800AA090 + 32); the closing animation is 6807 (No Mercy 11744).
// - Table and global addresses differ throughout.
// The kind comes from the kind counter 0x801524FC, the move by kind from 0x801524D8. The wrestler is
// stood in the ring centre, and the kind's reach and frame count are recorded (f32 + u16, 8 bytes a
// kind, 120 bytes a slot at 0x80174F40):
// - Kind 11: averages moves 256-264.
// - Kinds 12 / 13: take the move's step length.
// - Kinds 15 / 16: not measured (no entry): flag the move (0x02000000) unless its animation + 1 ends on the
//   floor (player +6 == 2).
// - Other kinds (below 15): pose the animation frame by frame and measure the distance to a
//   joint's point.
// - Returns 1 after the last kind.
s32 move_metrics_measure(s32 slot) {
    Wrestler *w = &g_wrestlers[slot];
    s32 kind = mem_s32(0x801524FC);  // the kind being measured (No Mercy 0x8014513C)
    mem_w16(A_ANIM_SOUND_ON, 0);          // No Mercy's 0x8009EDD4 (animation sounds off)
    w->place_action_flags = place_action_flags::InRing;    // the whole word: in the ring
    w->pos.x = 0.0f;
    w->pos.z = 0.0f;
    w->facing = 0;
    s32 move = mem_s16(0x801524D8 + 2u * (u32)kind);
    if (kind == 11) {
        // Moves 256-264: the average frame count and step length of those with an animation.
        u32 entry = 0x80174F98 + 120u * (u32)slot;  // the slot's entry for kind 11 (0x80174F40 + 0x58)
        mem_w16(entry + 4, 0);
        mem_w32(entry, 0);
        s32 n = 0;
        for (s32 move_id = 256; move_id < 265; move_id++) {
            wrestler_start_move(w, slot, move_id);
            if (w->move_anim == 0)  // the move's animation (No Mercy's move_anim)
                continue;
            wrestler_set_anim(w, move_anim_id(w, 0), 0);
            mem_w16(entry + 4, (u16)(mem_u16(entry + 4) + w->anim_player[8]));
            f64 step = (f64)mem_s16(w->move + 2);
            f32 stride = mem_f32(A_BUILD_SCALES + 4u * (u32)(s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, dive_reach)));
            n++;
            mem_wf32(entry, (f32)((f64)mem_f32(entry) + (step + step) * (f64)stride));
        }
        if (n) {
            s32 frames = VP_DIV(mem_s16(entry + 4), n);
            mem_wf32(entry, mem_f32(entry) / (f32)n);
            mem_w16(entry + 4, (u16)frames);
        }
    } else if ((u32)(kind - 12) < 2) {
        // Kinds 12 / 13: the move's frame count and twice its step length, scaled by the stride.
        wrestler_start_move(w, slot, move);
        wrestler_set_anim(w, move_anim_id(w, 0), 0);
        u32 entry = A_AI_MOVE_REACH + 8u * (u32)(15 * slot + mem_s32(0x801524FC));
        mem_w16(entry + 4, w->anim_player[8]);
        f64 step = (f64)mem_s16(w->move + 2);
        f32 stride = mem_f32(A_BUILD_SCALES + 4u * (u32)(s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, dive_reach)));
        mem_wf32(entry, (f32)((step + step) * (f64)stride));
    } else if (kind >= 15) {
        // Kinds 15 and up: flag the move unless its animation ends in place 2.
        wrestler_start_move(w, slot, move);
        wrestler_set_anim(w, move_anim_id(w, 1), 0);
        if (w->anim_player[6] != 2) {
            u32 move_flags = A_MOVESET_FLAGS + 17536u * (u32)slot + 32u * (u32)move;
            mem_w32(move_flags, mem_u32(move_flags) | 0x2000000);
        }
    } else {
        // Kinds 0-10 and 14 (14 plays `move` as an animation id): pose every frame of the
        // animation in place, then measure the ground distance to the move's joint point.
        s32 anim = move;
        if (kind < 14) {
            wrestler_start_move(w, slot, move);
            anim = move_anim_id(w, 0);
        }
        wrestler_set_anim(w, anim, 0);
        for (s32 i = 0; i < (s32)w->anim_player[8]; i++)
            model_animate((s16)slot, w->anim_id, (s16)i, &w->pos, 0, 0);
        // The joint point: 12 bytes at 0x8009D674 + 2480 x slot + 124 x the move's joint (+0x0D).
        u32 joint = A_MODEL_JOINT_PT_A_WORLD + 2480u * (u32)slot + 124u * (u32)(s32)mem_s8(w->move + 13);
        Vec3 point;
        point.x = mem_f32(joint);
        point.z = mem_f32(joint + 8);
        point.y = mem_f32(joint + 4);
        f32 dist = line_xz(&w->pos, &point, nullptr);
        u32 entry = A_AI_MOVE_REACH + 8u * (u32)(15 * slot + mem_s32(0x801524FC));
        mem_wf32(entry, dist);
        mem_w16(entry + 4, w->anim_player[8]);
    }
    w->place_action_flags = 0;
    wrestler_set_anim(w, 6807, 0);
    mem_w16(A_ANIM_SOUND_ON, 1);
    s32 next = mem_s32(0x801524FC) + 1;
    mem_w32(0x801524FC, (u32)next);
    if (next >= 17) {
        mem_w32(0x801524FC, 0);
        return 1;
    }
    return 0;
}

// N64 0x80125510: points the wrestler's damage history at its 30 byte pairs (0x8015DA90 + 60 x
// slot), resets its index (+0x2F4) and clears the pairs.
// No Mercy: damage_history_init (0x80111EC0). Only the addresses differ (the pairs at 0x8015DA90,
// No Mercy 0x801590E0).
void damage_history_init(Wrestler *w) {
    w->damage_hist_pos = 0;  // the history index (No Mercy's damage_hist_pos)
    w->damage_history = 0x8015DA90 + 60u * (u32)(s32)w->slot;
    for (s32 i = 0; i < 30; i++) {
        mem_w8(w->damage_history + 2u * (u32)i, 0);
        mem_w8(w->damage_history + 2u * (u32)i + 1, 0);
    }
}

// N64 0x80125568: moves each wrestler's damage-history index on one entry (wrapping at 30) and
// clears that entry; called once a second by match_clock_tick.
// No Mercy: damage_history_tick (0x80111F18). No difference found.
void damage_history_tick() {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        w->damage_hist_pos = w->damage_hist_pos + 1;
        if (w->damage_hist_pos >= 30)
            w->damage_hist_pos = 0;
        mem_w8(w->damage_history + 2u * (u32)w->damage_hist_pos, 0);
        mem_w8(w->damage_history + 2u * (u32)w->damage_hist_pos + 1, 0);
    }
}

// N64 0x8012875C: the referee's pin count.
// No Mercy: referee_count_tick (0x801163C4). What differs:
// - No match type 0x80000 branch (No Mercy keeps the count going, or hides it, without counting).
// - The count rate is 30 or 60 frames by rule 0x80000 (No Mercy always 30).
// - The near-fall threshold is 20 or 45 frames by rule 0x80000 (No Mercy 20) and is tested after
//   hud_count_hide (No Mercy before); the near-fall sounds are 48 and 226 (No Mercy 73 and -1).
// - The reset is inline (no pin_count_reset call).
// - A new pin is looked for only when the count-out count 0x80175120 equals its start value from
//   0x80153780 (No Mercy: match type 0x80000 or the count-out byte without bit 2), and only among
//   slots in the match (+0x18 != -1).
// Steps:
// - No pin under way: the first wrestler in the match with pose_flags 0x400 starts one, but only while
//   the count-out count is at its start value.
// - A pin under way (slot in 0x8015DBA8) and the pinned wrestler still pose_flags 0x400: one count each
//   30 frames (60 under g_match_rules 0x80000), shown on the HUD with the count's sound below 50
//   health; three gives end_flags 0x08.
// - The pin breaks: the count is hidden, a near fall (two counts and at least 20 frames, 45 under
//   rule 0x80000, into the third) gets its message and two sounds below 50 health, and the count is
//   reset.
void referee_count_tick() {
    s32 slot = mem_s32(A_PIN_SLOT);  // the pinned wrestler, -1 none (No Mercy's A_PIN_SLOT)
    if (slot == -1) {
        // g_countout_left against the start value for the count-out option (0x800A4050).
        if (mem_s32(A_COUNTOUT_LEFT) != mem_s8(A_COUNTOUT_COUNTS + (u32)(s32)mem_s8(A_COUNTOUT_OPTION)))
            return;
        for (s32 i = 0; i < 4; i++) {
            if (g_wrestlers[i].roster_id == -1)  // the slot is empty (No Mercy's roster_id)
                continue;
            if (g_wrestlers[i].pose_flags & pose_flags::PinCount) {
                mem_w32(A_PIN_SLOT, (u32)i);
                return;
            }
        }
        return;
    }
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("pin slot outside 0..3");  // the original does not check
    if (g_wrestlers[slot].pose_flags & pose_flags::PinCount) {
        // The count goes on: the slot's (counts, frames) clock at 0x80175A78 + 12 x slot.
        u32 counts = A_PIN_COUNTS + 12u * (u32)slot;
        s32 timer[3];
        for (s32 i = 0; i < 3; i++)
            timer[i] = mem_s32(counts + 4u * (u32)i);
        clock_tick(timer, (g_match_rules & match_rules::SlowCount) ? 60 : 30);
        for (s32 i = 0; i < 3; i++)
            mem_w32(counts + 4u * (u32)i, (u32)timer[i]);
        s32 count_now = mem_s32(0x80175A7C + 12u * (u32)mem_s32(A_PIN_SLOT));
        if (mem_s32(A_PIN_SHOWN) == count_now)  // the count shown (No Mercy's A_PIN_SHOWN)
            return;
        mem_w32(A_PIN_SHOWN, (u32)count_now);
        hud_count_show((s16)count_now);
        slot = mem_s32(A_PIN_SLOT);
        if (g_wrestlers[slot].health < 50)
            host_sfx_slot((s16)slot, mem_s16(0x801537DA + 2u * (u32)mem_s32(A_PIN_SHOWN)));
        if (mem_s32(A_PIN_SHOWN) != 3)
            return;
        // Three: the fall, and the count is reset.
        slot = mem_s32(A_PIN_SLOT);
        mem_w32(A_PIN_SHOWN, 0);
        mem_w32(A_PIN_SLOT, (u32)-1);
        g_wrestlers[slot].end_flags |= end_flags::Pinned;
        s32 cleared[3];
        clock_init(cleared, 0, 0);
        for (s32 i = 0; i < 3; i++)
            mem_w32(A_PIN_COUNTS + 12u * (u32)slot + 4u * (u32)i, (u32)cleared[i]);
        return;
    }
    // The pin is broken.
    hud_count_hide();
    slot = mem_s32(A_PIN_SLOT);
    u32 counts = A_PIN_COUNTS + 12u * (u32)slot;
    if (mem_s32(counts + 4) == 2) {
        s32 near_frames = (g_match_rules & match_rules::SlowCount) ? 45 : 20;
        if (mem_s32(counts + 8) >= near_frames) {
            hud_near_fall_message();  // the near-fall message (No Mercy's hud_near_fall_message)
            if (g_wrestlers[mem_s32(A_PIN_SLOT)].health < 50) {
                host_sfx_slot((s16)mem_s32(A_PIN_SLOT), 48);
                host_sfx_slot(mem_s16(0x8015DBAA), 226);  // the low half of 0x8015DBA8: the slot
            }
        }
    }
    slot = mem_s32(A_PIN_SLOT);
    mem_w32(A_PIN_SLOT, (u32)-1);
    mem_w32(A_PIN_SHOWN, 0);
    s32 cleared[3];
    clock_init(cleared, 0, 0);
    for (s32 i = 0; i < 3; i++)
        mem_w32(A_PIN_COUNTS + 12u * (u32)slot + 4u * (u32)i, (u32)cleared[i]);
}

// N64 0x80128CD4: the match clock (g_match_minutes 0x80175AAC: minutes, seconds, frames, 30 frames
// a second) and a second clock at 0x8016C138, then the time limit. Returns non-zero when the frame
// ends play.
// No Mercy: match_clock_tick (0x80116AC4). What differs:
// - The whole g_match_rules 0x10000 path (clock pause flag 0x04, the wait on states 49 / end_flags
//   0x40, the 0x80174EFC test, flag 0x08) is new.
// - There is no countdown display (No Mercy counts down under rule 0x80000).
// - The limit's end flag is under match type 0x8000 (No Mercy 0x2000000); the result code is 0x4000
//   with one argument (No Mercy match_result(0x8000, 0)).
// - The halved chance is under match type 0x1000 with bit 0x100 (No Mercy type 0x400000, bit 0x400).
// - The no-limit hold is 1000 minutes (No Mercy 10000).
// Paths:
// - Under g_match_rules 0x10000: the clocks stop while the flag byte 0x80175791 has bit 0x04; the
//   limit is option 0x800A1B91 in the table 0x80153784. At the limit a match type 0x8000 sets flag
//   0x10 and returns 1; otherwise it sets flag 0x04, waits (returns 0) while slot 0 or 1 is in state
//   49 at step 4 or later (unless rule 0x20000) or has end_flags 0x40, then either rings the bell
//   and returns match_result(0x4000) when the round 0x80174EFC is the last (the number of rounds for
//   option 0x8009FDC4 in 0x80153790), or sets flag 0x08 (next round), rings the bell and returns 1.
// - Otherwise: each second from minute 10 on with run-ins on (rule 0x200) it rolls chance_check(500)
//   (250 once, under match type 0x1000, marking 0x80175848 bit 0x100) to arm both run-ins (0x80175848 |
//   0x30); the limit is option 0x8009C1C0 in the table 0x80153770; at the limit type 0x8000 sets
//   flag 0x10 and returns 1, any other the bell and match_result(0x4000).
// - With no limit: the match clock is held at 1000 minutes, the second clock wraps at 60 minutes,
//   and the HUD shows the second clock.
s32 match_clock_tick() {
    const u32 kFlags = 0x80175791;       // match flag byte (No Mercy's g_match_flags[1])
    s32 timer[3];
    if (g_match_rules & match_rules::PointRule) {
        if (!(mem_u8(kFlags) & match_flags1::RoundTimeUp)) {
            for (s32 i = 0; i < 3; i++)
                timer[i] = mem_s32(A_RUN_CLOCK + 4u * (u32)i);
            clock_tick(timer, 30);
            for (s32 i = 0; i < 3; i++)
                mem_w32(A_RUN_CLOCK + 4u * (u32)i, (u32)timer[i]);
            for (s32 i = 0; i < 3; i++)
                timer[i] = mem_s32(A_MATCH_CLOCK + 4u * (u32)i);
            s32 second_passed = clock_tick(timer, 30);
            for (s32 i = 0; i < 3; i++)
                mem_w32(A_MATCH_CLOCK + 4u * (u32)i, (u32)timer[i]);
            if (second_passed)
                damage_history_tick();
        }
        if (mem_s8(A_ROUND_LENGTH_OPTION) == round_length::None)
            goto no_limit;
        hud_clock_draw(mem_s16(A_MATCH_CLOCK + 6), mem_s16(A_MATCH_CLOCK + 2));  // seconds, minutes
        if (mem_s32(A_MATCH_CLOCK) != mem_s8(A_ROUND_MINUTES + (u32)(s32)mem_s8(A_ROUND_LENGTH_OPTION)))
            return 0;
        if (g_match_type & match_type::Demo)
            goto flag_end;
        mem_w8(kFlags, (u8)(mem_u8(kFlags) | match_flags1::RoundTimeUp));  // stops the clocks
        if (!(g_match_rules & 0x20000)) {
            if (g_wrestlers[0].state == state::TechnicalKnockoutStagger && g_wrestlers[0].state_step >= 4)
                return 0;
            if (g_wrestlers[1].state == state::TechnicalKnockoutStagger && g_wrestlers[1].state_step >= 4)
                return 0;
        }
        if (g_wrestlers[0].end_flags & end_flags::Tko)
            return 0;
        if (g_wrestlers[1].end_flags & end_flags::Tko)
            return 0;
        // The last round (A_ROUND against the number of rounds by option 0x8009FDC4): decide the match.
        if (mem_s32(A_ROUND) == mem_s8(A_ROUND_COUNTS + (u32)(s32)mem_s8(A_ROUND_COUNT_OPTION)))
            goto decide;
        mem_w8(kFlags, (u8)(mem_u8(kFlags) | match_flags1::NextRound));
        host_sfx(1);
        return 1;
    }
    for (s32 i = 0; i < 3; i++)
        timer[i] = mem_s32(A_RUN_CLOCK + 4u * (u32)i);
    clock_tick(timer, 30);
    for (s32 i = 0; i < 3; i++)
        mem_w32(A_RUN_CLOCK + 4u * (u32)i, (u32)timer[i]);
    {
        for (s32 i = 0; i < 3; i++)
            timer[i] = mem_s32(A_MATCH_CLOCK + 4u * (u32)i);
        s32 second_passed = clock_tick(timer, 30);
        for (s32 i = 0; i < 3; i++)
            mem_w32(A_MATCH_CLOCK + 4u * (u32)i, (u32)timer[i]);
        if (second_passed) {
            damage_history_tick();
            if ((g_match_rules & match_rules::RunIns) && mem_s32(A_MATCH_CLOCK) >= 10) {
                s32 chance = 500;
                bool roll = true;
                if (g_match_type & match_type::Championship) {
                    u16 runin_bits = mem_u16(A_RUNIN_FLAGS);  // run-in flags (No Mercy's A_RUNIN_FLAGS)
                    if (runin_bits & runin_flags::ClockRolled) {
                        roll = false;
                    } else {
                        mem_w16(A_RUNIN_FLAGS, (u16)(runin_bits | runin_flags::ClockRolled));
                        chance = 250;
                    }
                }
                if (roll && chance_check(chance))
                    mem_w16(A_RUNIN_FLAGS, (u16)(mem_u16(A_RUNIN_FLAGS) | (runin_flags::Side0Armed | runin_flags::Side1Armed)));
            }
        }
    }
    if (mem_s8(A_TIME_LIMIT) != time_limit::None) {
        hud_clock_draw(mem_s16(A_MATCH_CLOCK + 6), mem_s16(A_MATCH_CLOCK + 2));  // seconds, minutes
        if (mem_s32(A_MATCH_CLOCK) != mem_s8(A_TIME_LIMITS + (u32)(s32)mem_s8(A_TIME_LIMIT)))
            return 0;
        if (g_match_type & match_type::Demo)
            goto flag_end;
        goto decide;
    }
no_limit:
    if (mem_s32(A_MATCH_CLOCK) == 1000) {
        clock_init(timer, 1000, 0);
        for (s32 i = 0; i < 3; i++)
            mem_w32(A_MATCH_CLOCK + 4u * (u32)i, (u32)timer[i]);
    }
    if (mem_s32(A_RUN_CLOCK) == 60) {
        clock_init(timer, 0, 0);
        for (s32 i = 0; i < 3; i++)
            mem_w32(A_RUN_CLOCK + 4u * (u32)i, (u32)timer[i]);
    }
    hud_clock_draw(mem_s16(A_RUN_CLOCK + 6), mem_s16(A_RUN_CLOCK + 2));  // seconds, minutes
    return 0;
flag_end:
    mem_w8(kFlags, (u8)(mem_u8(kFlags) | match_flags1::TimeUp));
    return 1;
decide:
    host_sfx(1);  // the bell
    return match_result(result_cause::TimeUp);
}

// N64 0x8012901C: acts on fall cause `cause` (an end_flags bit) when some wrestler has it; returns
// 1 when that decides the match, 0 when play goes on.
// No Mercy: match_end (0x80116CDC). What differs:
// - Result codes differ (No Mercy 0x08 0x4000, 0x40 0x10000, 0x20 0x2000, 0x10 0x80000, 0x100 0x800,
//   0x200 0x800000 handled by match_result; 0x400 DQ, 0x800 ladder, 0x1000 cage are not here); the
//   "ends the match" bit is 0x100000 (No Mercy 0x400).
// - No guest-referee branch (cause 0x200 takes the common path); no falls-counted (rule 0x80000)
//   path, no DQ victim and no cage exception to match_end_start.
// - The over-the-top path has no "slot 0 decides at once" case and calls match_result with one
//   argument.
// - The legal-man bit is role_flags 0x08 (No Mercy 0x10) and "outside" is place_action_flags 0x20 (No Mercy
//   !(location & 3)); end_flags are saved at +0x64 (No Mercy +0x90).
// Cause to result code: 0x08 pin 0x2000, 0x40 0x8000, 0x20 0x1000, 0x10 0x10000, 0x100 0x400, 0x200
// 0x800000. Then:
// - 0x400 (cause 0x100): the first slot with the flag clears it and is recorded as the winner alone
//   (match_record_fall, 0x100400).
// - 0x10000 (cause 0x10): waits until every legal man (role_flags 0x08) still in the fall is settled,
//   tallies (result_stats_record) and records each flagged wrestler's fall against its pair_other,
//   then wrestler_out_ends_match for the last one decides whether match_result(0x10000) runs (the
//   bell when it returns 1).
// - The rest: each flagged loser keeps its end_flags at +0x64 and loses the bit;
//   wrestler_out_ends_match decides whether the fall ends the match (match_record_fall with
//   0x100000, match_end_start, 1) or is only recorded.
s32 match_end(u32 cause) {
    u32 code;
    switch (cause & 0xFFFF) {
    case end_flags::Pinned: code = result_cause::Pinfall; break;
    case end_flags::Tko: code = result_cause::Tko; break;
    case end_flags::Submitted: code = result_cause::Submission; break;
    case end_flags::OverTheTop: code = result_cause::CountOut; break;
    case end_flags::LastStanding: code = result_cause::LastStanding; break;
    case end_flags::OutOfPoints: code = result_cause::OutOfPoints; break;
    default:
        // ? the original leaves the code register (s3) as the caller had it; match_tick only passes
        // the six causes above.
        VP_UNDECOMPILED("match_end: cause with no result code");
    }
    if (code == result_cause::LastStanding) {
        for (s32 i = 0; i < 4; i++) {
            u16 flags = g_wrestlers[i].end_flags;
            if (!(cause & flags))
                continue;
            g_wrestlers[i].end_flags = flags & (u16)~cause;
            s32 rec[5] = {i, -1, -1, -1, -1};
            match_record_fall(rec, rec + 2, code | result_cause::MatchOver, 0);
            return 1;
        }
        return 0;
    }
    if (code == result_cause::CountOut) {
        s32 i = 0;
        for (; i < 4; i++) {
            if (cause & g_wrestlers[i].end_flags)
                break;
        }
        if (i >= 4)
            return 0;
        // Every legal man still in the fall must be settled: one inside must not be on its way out
        // (its animation's end place, anim_player[6], 2); one outside (place_action_flags 0x20) must have another
        // entrant to come (entrant_flags 0x01), be entering (state 167) or be flagged itself (end_flags 0x10).
        for (s32 slot = 0; slot < 4; slot++) {
            const Wrestler *w = &g_wrestlers[slot];
            if (!(w->role_flags & role_flags::Legal))
                continue;
            u16 flags = w->end_flags;
            if (flags & end_flags::Out)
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
            if (w->anim_player[6] == 2)
                return 0;
        }
        for (s32 slot = 0; slot < 4; slot++) {
            if (!(cause & g_wrestlers[slot].end_flags))
                continue;
            s32 rec[5] = {g_wrestlers[slot].pair_other, -1, slot, -1, -1};
            result_stats_record(rec, rec + 2, code);
        }
        s32 last = -1;
        for (s32 slot = 0; slot < 4; slot++) {
            Wrestler *w = &g_wrestlers[slot];
            u16 flags = w->end_flags;
            if (!(cause & flags))
                continue;
            w->saved_end_flags = flags;  // the end_flags before the fall (No Mercy's saved_end_flags)
            w->end_flags = w->end_flags & (u16)~cause;
            s32 rec[5] = {w->pair_other, -1, slot, -1, -1};
            match_record_fall(rec, rec + 2, code, 0);
            last = slot;
        }
        if (last == -1)
            return 0;
        if (!wrestler_out_ends_match(last))
            return 0;
        s32 result = match_result(result_cause::CountOut);
        if (result != 1)
            return result;
        host_sfx(1);  // the bell
        return result;
    }
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        u16 flags = w->end_flags;
        if (!(cause & flags))
            continue;
        w->saved_end_flags = flags;  // the end_flags before the fall (No Mercy's saved_end_flags)
        w->end_flags = w->end_flags & (u16)~cause;
        s32 rec[5] = {w->pair_other, -1, i, -1, -1};
        if (wrestler_out_ends_match(i)) {
            match_record_fall(rec, rec + 2, code | result_cause::MatchOver, 1);
            match_end_start(rec[0], rec[2], code);
            return 1;
        }
        match_record_fall(rec, rec + 2, code, 1);
    }
    return 0;
}

// N64 0x80129428: marks `slot` out (end_flags 0x01) and says whether its fall ends the match.
// No Mercy: wrestler_out_ends_match (0x8011723C). What differs:
// - The type masks are 0x10300 / 0x400 / 0x40000 (No Mercy 0x3B000 / 0x4000 / 0x4000000).
// - No "slot 0 loses" case (No Mercy returns 1 for slot 0 under rule 0x100000 or type 0x400000).
// - The entering state is 167 and the entrant counters are at 0x8015DBB8 / 0x8015DBB4.
// Returns:
// - 1 in the 0x10300 match types.
// - 0 outside match type 0x400.
// - With type 0x40000: 0 unless at least three slots and this one have entrant_flags 0x04, then 1 when
//   fewer than two slots are still in (not out, or out but entrant_flags 0x01, or entering, state 167).
// - Otherwise: 0 while entrants are left (0x8015DBB8 < 0x8015DBB4), else 1 when fewer than two are
//   not out.
s32 wrestler_out_ends_match(s32 slot) {
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("slot outside 0..3");  // the original does not check
    g_wrestlers[slot].end_flags |= end_flags::Out;
    if (g_match_type & (match_type::TripleThreat | match_type::Tag | match_type::Singles))
        return 1;
    if (!(g_match_type & match_type::Elimination))
        return 0;
    if (g_match_type & match_type::LineUps) {
        s32 last_entrants = 0;
        for (s32 i = 0; i < 4; i++)
            last_entrants += (g_wrestlers[i].entrant_flags & entrant_flags::LastEntrant) != 0;
        if (last_entrants < 3)
            return 0;
        s32 still_in = 0;
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *w = &g_wrestlers[i];
            if (!(w->end_flags & end_flags::Out))
                still_in++;
            else if (w->entrant_flags & entrant_flags::NextEntrantPending)
                still_in++;
            else if (w->state == state::RunIn)
                still_in++;
        }
        if (!(g_wrestlers[slot].entrant_flags & entrant_flags::LastEntrant))
            return 0;
        return still_in < 2 ? 1 : 0;
    }
    if (mem_s32(A_ENTRANT_NEXT) < mem_s32(A_ENTRANT_COUNT))  // the next entrant, the entrant count
        return 0;
    s32 still_in = 0;
    for (s32 i = 0; i < 4; i++)
        still_in += (g_wrestlers[i].end_flags & end_flags::Out) == 0;
    return still_in < 2 ? 1 : 0;
}

// N64 0x801295E0: decides the result of a count-out / over the top (0x10000) or a time limit
// (0x4000) and records it (match_record_fall).
// No Mercy: match_result (0x80117438). What differs:
// - One argument (No Mercy's `arg` is gone: an outside wrestler with another entrant to come or entering always stops
//   the count); no guest-referee (0x800000) branch.
// - Codes 0x10000 / 0x4000 (No Mercy 0x80000 / 0x8000) and the recorded codes 0x110800 / 0x110000 /
//   0x120800 / 0x104800 / 0x104400 (No Mercy 0x81400 / 0x80400 / 0x101400 / 0x9400 / 0x8C00).
// - Type masks 0x10400 / 0x10000 / 0x100 / 0x200 (No Mercy 0xC000 / 0x8000 / 0x1000 / 0x22000).
// - No falls lists (result_falls, rule 0x80000 sorting) at all.
// - The time limit's decision is gated by type 0x800 or rule 0x4000 (No Mercy type 0x200000 / rule
//   0x80000) and has the new +0x30C comparison.
// - Legal man role_flags 0x08 (No Mercy 0x10); outside is place_action_flags 0x20; the statistic is the u16
//   table 0x8009C1A8 read directly (No Mercy result_stat()).
// Returns 1 when a result was recorded that ends the decision, 0 when play goes on. Lists of up to
// four slots, -1 ended: A and B (the two sides) and `none` (always empty). Each legal man in play
// (slot not empty, role_flags 0x08) is counted:
// - Types 0x10400: inside to A, outside (place_action_flags 0x20) to B; an outside wrestler with another
//   entrant to come (entrant_flags 0x01) or entering (state 167) stops it (returns 0); under type 0x10000 also the
//   healthiest slot (ties to the higher statistic 0x8009C1A8) and the least healthy.
// - Type 0x100: the first slot is side A, the second B, with health, statistic and whether outside.
// - Type 0x200: by the side mask in 0x8015379C (by slot) against the match type, summed.
// Count-out (0x10000):
// - Types 0x10000 / 0x400: nobody inside a draw (0x110800), one inside wins (0x110000), more inside
//   only the outside ones lose (0x10000, returns 0).
// - Type 0x100: equal numbers outside a draw (0x120800), else the side with fewer outside wins
//   (0x110000).
// - Type 0x200: both sides with someone outside a draw (0x120800), else the side with nobody
//   outside wins.
// Time limit (0x4000):
// - A draw (0x104800) under type 0x400, or without type 0x800 and rule 0x4000.
// - Else, with rule 0x10000 and the byte 0x800B5D15 set, the higher of slot 0's and 1's s32 +0x30C
//   wins (0x104400).
// - Else (type 0x10000: the healthiest against the least healthy) the healthier side wins
//   (0x104400), equal health the higher statistic, equal again chance_check(500).
s32 match_result(u32 code) {
    // A, B and none as laid out on the stack (sp+16 / +32 / +48); the counts index A and B
    // unchecked, as in the original.
    s32 lists[12];
    for (s32 i = 0; i < 4; i++) {
        lists[i] = -1;
        lists[4 + i] = -1;
        lists[8 + i] = -1;
    }
    s32 *A = lists, *B = lists + 4, *none = lists + 8;
    s32 count_a = 0, count_b = 0;  // types 0x10400: inside / outside; others: outside per side
    s32 health_a = 0, health_b = 0;
    unsigned long long stat_a = 0, stat_b = 0;  // a 64-bit sum in the original
    s32 max_health = g_wrestlers[0].health, min_health = g_wrestlers[1].health;
    s32 max_slot = 0, min_slot = 1;
    s32 best_stat = 0;
    s32 fill_a = 0, fill_b = 0;  // the type 0x200 lists' fill
    u32 type = g_match_type;
    for (s32 slot = 0; slot < 4; slot++) {
        Wrestler *w = &g_wrestlers[slot];
        if (w->roster_id == -1)  // the slot is empty (No Mercy's roster_id)
            continue;
        if (!(w->role_flags & role_flags::Legal))
            continue;
        u32 stat_entry = A_HIT_STATS + 2u * (u32)slot;  // the slot's statistic (u16)
        if (type & (match_type::TripleThreat | match_type::Elimination)) {
            if (w->place_action_flags & place_action_flags::OnFloor) {
                if (w->entrant_flags & entrant_flags::NextEntrantPending)
                    return 0;
                if (w->state == state::RunIn)
                    return 0;
                B[count_b++] = slot;
            } else {
                A[count_a++] = slot;
            }
            if (type & match_type::TripleThreat) {
                if (w->health == max_health && best_stat < (s32)mem_u16(stat_entry)) {
                    best_stat = mem_u16(stat_entry);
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
        if (type & match_type::Singles) {
            if (A[0] == -1) {
                A[0] = slot;
                health_a = w->health;
                stat_a = mem_u16(stat_entry);
                count_a += (w->place_action_flags & place_action_flags::OnFloor) != 0;
            } else {
                B[0] = slot;
                health_b = w->health;
                stat_b = mem_u16(stat_entry);
                count_b += (w->place_action_flags & place_action_flags::OnFloor) != 0;
            }
        }
        if (type & match_type::Tag) {
            if (type & mem_u32(A_TEAM_A_TYPE_BITS + 4u * (u32)slot)) {
                A[fill_a++] = slot;
                health_a += w->health;
                count_a += (w->place_action_flags & place_action_flags::OnFloor) != 0;
                stat_a += mem_u16(stat_entry);
            } else {
                B[fill_b++] = slot;
                health_b += w->health;
                count_b += (w->place_action_flags & place_action_flags::OnFloor) != 0;
                stat_b += mem_u16(stat_entry);
            }
        }
    }

    if (code == result_cause::CountOut) {
        type = g_match_type;
        if ((type & code) || (type & match_type::Elimination)) {
            if (count_a == 0) {
                match_record_fall(none, none, (result_cause::MatchOver | result_cause::CountOut | result_cause::Draw), 0);
                return 1;
            }
            if (count_a == 1) {
                match_record_fall(A, B, (result_cause::MatchOver | result_cause::CountOut), 0);
                return 1;
            }
            match_record_fall(none, B, code, 0);
            return 0;
        }
        if (type & match_type::Singles) {
            if (count_a == count_b)
                match_record_fall(none, none, (result_cause::MatchOver | result_cause::DoubleCountOut | result_cause::Draw), 1);
            else if (count_a < count_b)
                match_record_fall(A, B, (result_cause::MatchOver | result_cause::CountOut), 1);
            else
                match_record_fall(B, A, (result_cause::MatchOver | result_cause::CountOut), 1);
            return 1;
        }
        if (type & match_type::Tag) {
            if (count_a != 0 && count_b != 0) {
                match_record_fall(none, none, (result_cause::MatchOver | result_cause::DoubleCountOut | result_cause::Draw), 1);
                return 1;
            }
            if (count_a == 0)
                match_record_fall(A, B, (result_cause::MatchOver | result_cause::CountOut), 1);
            if (count_b != 0)
                return 1;
            match_record_fall(B, A, (result_cause::MatchOver | result_cause::CountOut), 1);
            return 1;
        }
        return 1;
    }
    if (code != result_cause::TimeUp)
        return 1;

    // The time limit.
    type = g_match_type;
    if ((type & match_type::Elimination) || (!(type & match_type::TimeLimitDecision) && !(g_match_rules & match_rules::TimeLimitDecision))) {
        match_record_fall(none, none, (result_cause::MatchOver | result_cause::TimeUp | result_cause::Draw), 1);  // a draw
        return 1;
    }
    if ((g_match_rules & match_rules::PointRule) && mem_s8(A_POINT_RULE_SETTING) != point_rule::Off) {
        // The point rule: the higher of slot 0's and slot 1's points (+0x30C) wins when they differ.
        s32 a = g_wrestlers[0].points;
        s32 b = g_wrestlers[1].points;
        if (a != b) {
            if (b < a)
                match_record_fall(A, B, code | (result_cause::MatchOver | result_cause::LastStanding), 1);
            else
                match_record_fall(B, A, code | (result_cause::MatchOver | result_cause::LastStanding), 1);
            return 1;
        }
    }
    if (g_match_type & match_type::TripleThreat) {
        // The healthiest against the least healthy.
        A[1] = -1;
        B[1] = -1;
        A[0] = max_slot;
        B[0] = min_slot;
        health_a = g_wrestlers[max_slot].health;
        stat_a = mem_u16(A_HIT_STATS + 2u * (u32)max_slot);
        stat_b = mem_u16(A_HIT_STATS + 2u * (u32)min_slot);
        health_b = g_wrestlers[min_slot].health;
    }
    code |= (result_cause::MatchOver | result_cause::LastStanding);
    s32 b_wins;
    if (health_a != health_b)
        b_wins = health_a < health_b;
    else if (stat_a != stat_b)
        b_wins = stat_a < stat_b;
    else
        b_wins = chance_check(500) != 0;
    if (b_wins)
        match_record_fall(B, A, code, 1);
    else
        match_record_fall(A, B, code, 1);
    return 1;
}

// N64 0x80129C74: resets a wrestler for a match (mode 0), a run-in (mode 1) or mode 2.
// No Mercy: wrestler_reset (0x80114DBC). What differs:
// - The third argument has three values here (No Mercy a run-in flag): mode 2 skips +0x30C (under
//   rule 0x10000) / +0x310 / bonus_flags, the attrs / +0x248 pointers, the tag health,
//   ai_state_init and stats_clear; modes other than 0 and 1 clear state and state_step.
// - New: +0x30C (the points: rule 0x10000 table or -1), attrs set here (0x8009C3B0 + 60 x slot) and
//   +0x248 (0x80175150 + 400 x slot).
// - Not written here: No Mercy's dq_victim, contact_flags; tko_count (+0x310) and bonus_flags moved under the
//   mode test; the byte +0x72 is cleared (No Mercy's action_flags is the place_action_flags word here).
// - The weakest region is copied without No Mercy's < 4 check; a run-in keeps role_flags & 0x1C (No
//   Mercy 0x38).
// Steps:
// - Spirit 50, its ids, its counters, links and flags (not state_timer, count_timer or aux_timer).
// - Under rule 0x10000: the +0x30C value from the table 0x801537E4.
// - Health and the five regions from the slot's 8-byte record at 0x800980A8 (mode 0) or 255 / 50
//   (mode 1).
// - Except in mode 2: the attribute and 0x80175150 block pointers, the tag health, the AI and the
//   stats.
// - Always: the damage history, regeneration, spirit and hit flash.
void wrestler_reset(s32 slot, s32 roster, s32 mode) {
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("wrestler_reset slot outside g_wrestlers");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    w->spirit = 50;
    w->slot = (s16)slot;
    w->roster_id = (s16)roster;  // roster_id (No Mercy +0xA0)
    w->hits_taken = 0;
    w->fall_chance = 0;
    w->down_hits = 0;    // down_hits (No Mercy +0xE5)
    w->down_damage = 0;   // down_damage (No Mercy +0xCA)
    w->escape = 0;
    w->rebound_count = 0;
    w->rebounds_left = -1;
    w->pair_other = 0;
    w->third_slot = 0;
    w->pair_slot = -1;
    w->pair_slot2 = -1;  // pair_slot2 (No Mercy +0x34)
    w->runner_slot = -1;
    w->tag_state = 0;
    w->pin_count = 0;   // pin_count (No Mercy +0xBA)
    w->last_damage = 0;
    w->fall_move = -1;
    w->frame_flags = 0;
    w->meter_flags = 0;
    w->weapon_flags = 0;
    w->reversal_flags = 0;
    w->end_flags = 0;
    w->hold_flags = 0;
    w->place_action_flags = 0;
    w->update_flags = 0;
    w->tag_place_flags = 0;
    w->pose_flags = 0;
    w->misc_flags = 0;
    w->pos.y = 90.0f;
    if ((g_match_rules & match_rules::PointRule) && mem_s8(A_POINT_RULE_SETTING) != point_rule::Off) {
        if (mode != 2)
            w->points = mem_s16(0x801537E4 + 2u * (u32)(s32)mem_s8(A_POINT_RULE_SETTING));
    } else {
        w->points = -1;  // written in mode 2 too
    }
    if (mode != 2) {
        w->tko_count = 0;
        w->bonus_flags = 0;
    }
    if (mode == 0) {
        // A match: health and the regions from the slot's record (8 bytes: health, the regions
        // in the order 1, 4, 2, 3, 5, the bonus bits, the weakest region).
        u32 record = A_SLOT_CONDITION + 8u * (u32)slot;
        w->state = state::PreBell;
        w->state_step = 0;
        w->health_max = (s16)mem_u8(record);  // health_max (No Mercy +0xAC)
        w->health = (s16)mem_u8(record);
        w->region[0] = (f32)(s32)mem_u8(record + 1);  // region[0..4] (No Mercy +0x2C4)
        w->region[1] = (f32)(s32)mem_u8(record + 4);
        w->region[2] = (f32)(s32)mem_u8(record + 2);
        w->region[3] = (f32)(s32)mem_u8(record + 3);
        w->region[4] = (f32)(s32)mem_u8(record + 5);
        w->weakest_region = mem_u8(record + 7);  // no range check here
    } else if (mode == 1) {
        // A run-in: full health, every region at 50.
        u8 role_flags = w->role_flags;
        w->health_max = 255;
        w->health = 255;
        w->weakest_region = 0;
        w->region[0] = 50.0f;
        w->region[1] = 50.0f;
        w->region[2] = 50.0f;
        w->region[3] = 50.0f;
        w->region[4] = 50.0f;
        w->role_flags = role_flags & (role_flags::CpuControlled | role_flags::Legal | role_flags::TeamA);
    } else {
        w->state = state::PreBell;
        w->state_step = 0;
    }
    if (mode != 2) {
        u16 start_health = (u16)w->health;
        w->attrs = A_ATTRS + 60u * (u32)slot;  // the slot's attribute record
        w->joint_pts2 = 0x80175150 + 400u * (u32)slot;  // the slot's second joint points (25 x 16 bytes)
        w->tag_health = (s16)start_health;  // tag_health (No Mercy +0xDE)
        ai_state_init(slot);
        stats_clear(slot);
    }
    damage_history_init(w);
    health_regen(w, 0);
    spirit_update(w, 0);
    hit_flash(w, 0);
}

// N64 0x80129F5C: places the wrestlers when a match starts.
// No Mercy: match_init_wrestlers (0x80115000). What differs:
// - No area-change branch (No Mercy's match flag 0x02 door placement) at all.
// - Per slot: roster ids at 0x80175124; two role tables (No Mercy three: no guest referee); new
//   bonus_flags 0x01 / 0x02 from bits 0x02 / 0x01 of the record byte 0x800980AE + 8 x slot.
// - Start spots come from f32 tables (8 bytes a slot) here instead of wrestler_start_place / s16
//   tables; place_action_flags gets 0x08 (in the ring), 0x10 (apron) or 0x20 (outside) where No Mercy sets
//   location.
// - Type masks and most role_flags bits differ (0x01 and 0x02 are the same); no guest referee (No Mercy
//   role_flags 0x04) branches; the type 0x200 block has a handicap case (slot 2 with slot 3 empty) where No
//   Mercy tests type 0x20000.
// - Facing is set for every wrestler not on the apron (No Mercy skips role_flags 0x04).
// - Run-ins: no ally_attire or 0x8016B650 bits.
// - The pin count reset is inline.
// - The pad fix-up for type 0x100 is unconditional on 0x80000 / 0x400000.
// Steps:
// - Per slot: reset and measured; its role_flags roles from the match type tables (0x801537F0 ->
//   0x04, 0x8015379C -> 0x10) and bonus bits from its record; its start spot, opponent and partner
//   by the match type (0x100, 0x10400, 0x200); the pin count reset.
// - Its facing (the ring-zone table on the apron, else toward the opponent).
// - The run-ins held back (type 0x100).
// - The elimination set-up (type 0x400).
// - Random health and spirit (type 0x8000).
// - The controller order.
// - The elimination tallies.
void match_init_wrestlers() {
    const u32 pads = A_SLOT_PAD;  // u32[4]: the controller per slot (No Mercy 0x8016B9D0)
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        wrestler_reset(i, mem_s16(A_SLOT_ROSTER + 2u * (u32)i), 0);
        while (!move_metrics_measure(i)) {
        }
        if (g_match_type & mem_u32(0x801537F0 + 4u * (u32)i))
            w->role_flags |= role_flags::CpuControlled;
        if (g_match_type & mem_u32(A_TEAM_A_TYPE_BITS + 4u * (u32)i))
            w->role_flags |= role_flags::TeamA;
        if (mem_u8(0x800980AE + 8u * (u32)i) & 2)
            w->bonus_flags |= bonus_flags::MaskTorn;
        if (mem_u8(0x800980AE + 8u * (u32)i) & 1)
            w->bonus_flags |= bonus_flags::Bled;
        if (g_match_type & match_type::Singles) {
            u8 role_flags = w->role_flags;
            if (role_flags & role_flags::RunIn) {
                // Held back outside, far down the aisle.
                w->pos.x = 0.0f;
                w->pos.y = 0.0f;
                w->opponent = (i & 1) ^ 1;
                w->partner = i & 1;
                w->place_action_flags |= place_action_flags::OnFloor;
                w->pos.z = 1500.0f;
            } else if (role_flags & role_flags::RingsideAlly) {
                // Outside, at the spot from 0x801538A0.
                w->place_action_flags |= place_action_flags::OnFloor;
                w->pos.x = mem_f32(0x801538A0 + 8u * (u32)i);
                f32 z = mem_f32(0x801538A4 + 8u * (u32)i);
                w->pos.y = 0.0f;
                w->opponent = i & 1;
                w->partner = i & 1;
                w->pos.z = z;
            } else {
                // In the ring, at the spot from 0x80153800.
                w->role_flags = role_flags | role_flags::Legal;
                w->place_action_flags |= place_action_flags::InRing;
                w->pos.x = mem_f32(0x80153800 + 8u * (u32)i);
                f32 z = mem_f32(0x80153804 + 8u * (u32)i);
                w->opponent = i ^ 1;
                w->partner = i | 2;
                w->pos.z = z;
            }
        }
        if (g_match_type & (match_type::TripleThreat | match_type::Elimination)) {
            w->role_flags |= role_flags::Legal;
            w->place_action_flags |= place_action_flags::InRing;
            w->pos.x = mem_f32(0x80153820 + 8u * (u32)i);
            w->pos.z = mem_f32(0x80153824 + 8u * (u32)i);
            w->opponent = (g_match_type & match_type::Elimination) ? (i ^ 3) : (s32)mem_s8(0x801538C0 + (u32)i);
            w->partner = i;
        }
        if (g_match_type & match_type::Tag) {
            w->partner = i ^ 1;
            bool placed = false;
            // 0x8017512A: slot 3's roster id (-1: nobody, a handicap match).
            if (i == 2 && mem_s16(0x8017512A) == -1) {
                w->partner = i;
                if (mem_s16(0x8017512A) == -1) {  // re-read by the original
                    w->pos.x = mem_f32(0x80153808);
                    w->pos.z = mem_f32(0x8015380C);
                    placed = true;
                }
            }
            if (!placed) {
                if (g_match_rules & match_rules::NoTag) {
                    w->pos.x = mem_f32(0x80153840 + 8u * (u32)i);
                    w->pos.z = mem_f32(0x80153844 + 8u * (u32)i);
                } else if (i & 1) {
                    w->place_action_flags |= place_action_flags::OnApron;  // on the apron
                    w->pos.x = mem_f32(0x80153880 + 8u * (u32)i);
                    w->pos.z = mem_f32(0x80153884 + 8u * (u32)i);
                } else {
                    w->pos.x = mem_f32(0x80153860 + 8u * (u32)i);
                    w->pos.z = mem_f32(0x80153864 + 8u * (u32)i);
                }
            }
            if (g_match_rules & match_rules::NoTag) {
                w->opponent = i ^ 2;
                w->role_flags |= role_flags::Legal;
                w->place_action_flags |= place_action_flags::InRing;
                if (i == 1 && mem_s16(0x8017512A) == -1)
                    w->opponent = 2;
            } else {
                if (!(i & 1)) {
                    w->role_flags |= role_flags::Legal;
                    w->place_action_flags |= place_action_flags::InRing;
                }
                w->opponent = (i & 2) ^ 2;
            }
            if (g_match_rules & match_rules::NoTag) {
                if ((i & 1) && mem_s32(pads + 4u * (u32)i) == mem_s32(pads + 4u * (u32)(i ^ 1)))
                    w->role_flags |= role_flags::CpuControlled;
            } else if (!(w->role_flags & role_flags::Legal) &&
                       mem_s32(pads + 4u * (u32)i) == mem_s32(pads + 4u * (u32)(i ^ 1))) {
                w->role_flags |= role_flags::CpuControlled;
            }
        }
        // The pin count reset (No Mercy's pin_count_reset): shown 0, slot -1, the slot's counts.
        mem_w32(A_PIN_SHOWN, 0);
        mem_w32(A_PIN_SLOT, (u32)-1);
        s32 cleared[3];
        for (s32 k = 0; k < 3; k++)
            cleared[k] = mem_s32(A_PIN_COUNTS + 12u * (u32)i + 4u * (u32)k);
        clock_init(cleared, 0, 0);
        for (s32 k = 0; k < 3; k++)
            mem_w32(A_PIN_COUNTS + 12u * (u32)i + 4u * (u32)k, (u32)cleared[k]);
    }
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->place_action_flags & place_action_flags::OnApron) {
            // On the apron: the facing for its ring zone.
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)ring_zone_of(&w->pos));
        } else {
            if ((u32)w->opponent >= 4)
                VP_UNDECOMPILED("match_init_wrestlers opponent outside g_wrestlers");  // the original does not check
            Vec4 line;  // x dx, y the distance, z dz, w the angle (an s32)
            line_xz(&w->pos, &g_wrestlers[w->opponent].pos, &line);
            s32 angle;
            std::memcpy(&angle, &line.w, 4);
            w->facing = angle;
        }
    }
    if (g_match_type & match_type::Singles) {
        // The wrestlers held back (role_flags 0x02) in slots 2 / 3 become their side's run-in.
        for (s32 i = 2; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (!(w->role_flags & role_flags::RunIn))
                continue;
            s32 side = i & 1;
            g_wrestlers[side].ally_id = w->roster_id;  // ally_id (No Mercy +0xD8) = roster_id
            w->roster_id = -1;
            g_wrestlers[side].partner = side;
            wrestler_model_visible((s16)i, 0);
        }
    }
    if (g_match_type & match_type::Elimination) {
        if (g_match_type & match_type::LineUps) {
            for (s32 i = 0; i < 4; i++)
                if (mem_u8(A_LINEUP_SIZE + (u32)i) == 1)
                    g_wrestlers[i].entrant_flags |= entrant_flags::LastEntrant;
        } else {
            u32 n = mem_u32(0x8003ED44);
            mem_w32(A_ENTRANT_NEXT, 4);  // the next entrant (No Mercy 0x80159214)
            mem_w32(A_ENTRANT_COUNT, n);  // the entrant count (No Mercy 0x80159210)
        }
    }
    if (g_match_type & match_type::Demo) {
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->role_flags & role_flags::Legal) {
                s16 random_health = (s16)(rand_pool_next() & 0xFF);
                w->health = random_health;
                w->health_max = random_health;  // health_max
                w->spirit = (s16)(rand_pool_next() % 90 + 5);
            }
        }
    }
    if (g_match_type & (match_type::TripleThreat | match_type::Elimination)) {
        s32 highest_pad = 0;
        for (s32 i = 0; i < 4; i++) {
            s32 pad = mem_s32(pads + 4u * (u32)i);
            if (pad != 0 && highest_pad < pad)
                highest_pad = pad;
        }
        s32 next_pad = highest_pad + 1;
        for (s32 i = 0; i < 4; i++) {
            s32 pad = mem_s32(pads + 4u * (u32)i) - 1;
            mem_w32(pads + 4u * (u32)i, (u32)pad);
            if (pad < 0) {
                mem_w32(pads + 4u * (u32)i, (u32)(next_pad - 1));
                next_pad++;
            }
        }
    } else {
        for (s32 i = 0; i < 4; i++) {
            s32 pad = mem_s32(pads + 4u * (u32)i) - 1;
            mem_w32(pads + 4u * (u32)i, (u32)pad);
            if (pad < 0)
                mem_w32(pads + 4u * (u32)i, 0);
        }
        if (g_match_type & match_type::Singles) {
            mem_w32(pads + 8, 2);
            mem_w32(pads + 12, 3);
        }
    }
    if (g_match_type & match_type::Elimination) {
        // The elimination tallies (28 bytes a slot at 0x8009FCE0; No Mercy 0x800A3DC0).
        u32 tally = A_FALL_TALLIES;
        for (s32 i = 0; i < 4; i++, tally += 28) {
            if (g_wrestlers[i].role_flags & role_flags::CpuControlled) {
                mem_w8(tally, 0);
                mem_w8(tally + 1, 1);
            } else {
                mem_w8(tally, 1);
                mem_w8(tally + 1, 0);
            }
            for (u32 k = 2; k < 24; k++)
                mem_w8(tally + k, 0);
            mem_w32(tally + 24, (u32)g_wrestlers[i].team_member);  // team_member (No Mercy +0xF8)
        }
    }
}

// N64 0x8012B1F8: records a fall.
// No Mercy: match_record_fall (0x80118A20). What differs:
// - No per-loser fall times; the fall record gains a first s16 (s32 0x80174EFC under rule 0x10000,
//   else 0) and the move is stored by the fall count; the move test is code 0x3000 (No Mercy
//   0x6000).
// - New 0x8000 for code 0x800000; the team bit is ORed into the cause (No Mercy rewrites it from
//   code) by role_flags 0x10 under type 0x200 (No Mercy 0x20 under 0x22000).
// - Only two winners are read (No Mercy three).
// - A loser gets role_flags 0x04 under type 0xC00 (No Mercy 0x08 under 0x204000), no battle-royal
//   entrant masks, role_flags 0x08 cleared when no entrant follows (No Mercy 0x10).
// - The type 0x100 bits go into the cause word, before the cause is stored (No Mercy result flags
//   1 / 2 under 0x1000, after); an empty match_fall_recorded_nop call.
// - The result record (code 0x100000, No Mercy 0x400) has no DQ copies, entrant index or arena,
//   writes the round byte 0x8009C1A0 and ORs the bonus bits into the cause word.
// - All addresses differ.
// Steps:
// - The tallies (record_stats).
// - The fall count 0x800A33E4 set to 0, so always the first fall record (12 bytes at 0x800A3148: the round,
//   minutes, seconds, the losing move, the cause word).
// - The cause word 0x8009D5DC: code; 0x8000 with code 0x800000; 0x100 / 0x200 by the first
//   winner's role_flags 0x10 in type 0x200; the winners' bits from 0x801537AC and the losers' from
//   0x801537B4; 0x400000 / 0x200000 for slots 0 / 1 with entrant_flags 0x08 in type 0x100.
// - end_flags 0x04 on the winners and 0x01 on the losers.
// - The health gap.
// - The result record on code 0x100000.
// - The fall count and the HUD message.
void match_record_fall(const s32 *winners, const s32 *losers, u32 code, s32 record_stats) {
    if (record_stats)
        result_stats_record(winners, losers, code);
    s32 minutes = mem_s32(A_MATCH_CLOCK);  // g_match_minutes
    s32 seconds = mem_s32(0x80175AB0);
    mem_w16(A_FALL_COUNT, 0);
    mem_w16(0x800A314A, (u16)minutes);
    mem_w16(0x800A314C, (u16)seconds);
    if (g_match_rules & match_rules::PointRule)
        mem_w16(0x800A3148, (u16)mem_s32(A_ROUND));
    else
        mem_w16(0x800A3148, 0);
    u16 move_id;
    s32 loser = losers[0];
    if (loser != -1 && (code & (result_cause::Pinfall | result_cause::Submission))) {
        if ((u32)loser >= 4)
            VP_UNDECOMPILED("match_record_fall loser outside g_wrestlers");  // the original does not check
        move_id = (u16)g_wrestlers[loser].fall_move;  // the move that ended a pin / submission
    } else {
        move_id = 0xFFFF;
    }
    mem_w16(0x800A314E + 12u * (u32)(s32)mem_s16(A_FALL_COUNT), move_id);
    s32 winner = winners[0];
    mem_w32(A_RESULT_CAUSE, code);
    mem_w32(A_FALL_WINNER, (u32)winner);  // the fall's first winner (No Mercy 0x80162A84)
    if (code & result_cause::OutOfPoints)
        mem_w32(A_RESULT_CAUSE, code | result_cause::Tko);
    if (g_match_type & match_type::Tag) {
        if (winners[0] != -1 && losers[0] != -1) {
            if ((u32)winners[0] >= 4)
                VP_UNDECOMPILED("match_record_fall winner outside g_wrestlers");  // the original does not check
            if (g_wrestlers[winners[0]].role_flags & role_flags::TeamA)
                mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | result_cause::TeamAWon);
            else
                mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | result_cause::TeamBWon);
        }
    }
    for (s32 i = 0; i < 4; i++)
        g_wrestlers[i].end_flags &= (u16)~end_flags::WonFall;
    s32 n_win = 0, sum_win = 0;
    const s32 *cursor = winners;
    for (s32 k = 0; k < 2; k++) {
        if (*cursor == -1)
            continue;
        if ((u32)*cursor >= 4)
            VP_UNDECOMPILED("match_record_fall winner outside g_wrestlers");  // the original does not check
        mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | mem_u16(A_WIN_BITS + 2u * (u32)*cursor));
        g_wrestlers[*cursor].end_flags |= end_flags::WonFall;
        n_win++;
        sum_win += g_wrestlers[*cursor].health;
        cursor++;
    }
    if (n_win)
        sum_win = VP_DIV(sum_win, n_win);
    s32 n_lose = 0, sum_lose = 0;
    cursor = losers;
    for (s32 k = 0; k < 3; k++) {
        if (*cursor == -1)
            continue;
        if ((u32)*cursor >= 4)
            VP_UNDECOMPILED("match_record_fall loser outside g_wrestlers");  // the original does not check
        mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | mem_u16(A_LOSE_BITS + 2u * (u32)*cursor));
        g_wrestlers[*cursor].end_flags |= end_flags::Out;
        if ((g_match_type & (match_type::TimeLimitDecision | match_type::Elimination)) == (match_type::TimeLimitDecision | match_type::Elimination))
            g_wrestlers[*cursor].role_flags |= role_flags::CpuControlled;
        if (elimination_record(*cursor))
            g_wrestlers[*cursor].entrant_flags |= entrant_flags::NextEntrantPending;
        else
            g_wrestlers[*cursor].role_flags &= (u8)~role_flags::Legal;
        n_lose++;
        sum_lose += g_wrestlers[*cursor].health;
        cursor++;
    }
    if (n_lose)
        sum_lose = VP_DIV(sum_lose, n_lose);
    if (g_match_type & match_type::Singles) {
        if (g_wrestlers[0].entrant_flags & entrant_flags::AllyRanIn)
            mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | result_cause::Slot0AllyRanIn);
        if (g_wrestlers[1].entrant_flags & entrant_flags::AllyRanIn)
            mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | result_cause::Slot1AllyRanIn);
    }
    mem_w32(0x800A3150 + 12u * (u32)(s32)mem_s16(A_FALL_COUNT), mem_u32(A_RESULT_CAUSE));
    match_fall_recorded_nop();  // ? an empty function; a0 holds the cause word at the call
    // The health gap: the winners' average minus the losers', floored at 0, x 100 / 255.
    s32 gap = sum_win - sum_lose;
    mem_w32(0x8015DBAC, (u32)gap);  // No Mercy 0x80159208
    if (gap < 0)
        mem_w32(0x8015DBAC, 0);
    mem_w32(0x8015DBAC, (u32)(s32)((f64)mem_s32(0x8015DBAC) * 0.39215686274509803));
    if (code & result_cause::MatchOver) {
        // The fall ends the match: the result record at 0x8009C1A0.
        if (g_match_rules & match_rules::PointRule)
            mem_w8(0x8009C1A0, (u8)mem_s32(A_ROUND));
        else
            mem_w8(0x8009C1A0, 0);
        mem_w8(0x8009C1A2, (u8)mem_s32(A_MATCH_CLOCK));
        mem_w8(0x8009C1A3, (u8)mem_s32(0x80175AB0));
        for (s32 k = 0; k < 4; k++) {
            Wrestler *w = &g_wrestlers[k];
            if (w->roster_id == -1)  // roster_id: nobody in the slot
                continue;
            mem_w8(0x8009C1A4 + (u32)k, (u8)w->health);
            if (w->bonus_flags & bonus_flags::Bled)
                mem_w32(A_RESULT_CAUSE, mem_u32(A_RESULT_CAUSE) | mem_u32(0x801538C4 + 4u * (u32)k));
        }
    }
    u32 cause = mem_u32(A_RESULT_CAUSE);
    mem_w16(A_FALL_COUNT, (u16)(mem_u16(A_FALL_COUNT) + 1));
    hud_result_message(cause);
}

// N64 0x8012B8C8: the per-wrestler tallies of a fall (0x8009FCE0, 28 bytes a slot, for the results
// screen) in elimination matches (type 0x400); nothing otherwise. Returns -1.
// - Two columns: role_flags 0x04 (A) or not (B); each offset below is given as A / B.
// - Per winner: a winner still in gets a win (+0x02 / +0x16).
// - Then, by the result, the number of losers is added to its pins (code 0x2000: +0x10 / +0x0C),
//   submissions (0x1000: +0x11 / +0x0D), TKOs (0x8000: +0x12 / +0x0E) or over-the-top
//   eliminations (0x10000: +0x13 / +0x0F, and +0x15 / +0x14 when the winner is out too).
// - A winner still in counts each loser by slot (+0x08.. / +0x04.. + slot).
// - Each loser gets a loss (+0x03 / +0x17).
// No Mercy: result_stats_record (0x80119328). Same structure and record offsets.
// - The type is 0x400 (No Mercy 0x4000), the column bit role_flags 0x04 (No Mercy 0x08).
// - The codes 0x2000 / 0x1000 / 0x8000 / 0x10000 (No Mercy 0x4000 / 0x2000 / 0x10000 / 0x80000).
// - The record 0x8009FCE0 (No Mercy 0x800A3DC0).
// - The losers are counted before the type test (no effect).
s32 result_stats_record(const s32 *winners, const s32 *losers, u32 code) {
    s32 n_losers = 0;
    while (losers[n_losers] != -1)
        n_losers++;
    if (!(g_match_type & match_type::Elimination))
        return -1;
    auto bump = [](u32 addr, s32 amount) { mem_w8(addr, (u8)(mem_u8(addr) + amount)); };
    for (const s32 *winner = winners; *winner != -1; winner++) {
        s32 winner_slot = *winner;
        if ((u32)winner_slot >= 4)
            VP_UNDECOMPILED("result_stats_record winner outside g_wrestlers");  // the original does not check
        const Wrestler *w = &g_wrestlers[winner_slot];
        u32 tally = A_FALL_TALLIES + 28u * (u32)winner_slot;
        if (!(w->end_flags & end_flags::Out))
            bump(tally + ((w->role_flags & role_flags::CpuControlled) ? 0x02 : 0x16), 1);
        if (code & result_cause::Pinfall) {
            bump(tally + ((w->role_flags & role_flags::CpuControlled) ? 0x10 : 0x0C), n_losers);
        } else if (code & result_cause::Submission) {
            bump(tally + ((w->role_flags & role_flags::CpuControlled) ? 0x11 : 0x0D), n_losers);
        } else if (code & result_cause::Tko) {
            bump(tally + ((w->role_flags & role_flags::CpuControlled) ? 0x12 : 0x0E), n_losers);
        } else if (code & result_cause::CountOut) {
            bool column_a = (w->role_flags & role_flags::CpuControlled) != 0;
            bump(tally + (column_a ? 0x13 : 0x0F), n_losers);
            if (w->end_flags & end_flags::Out)
                bump(tally + (column_a ? 0x15 : 0x14), n_losers);
        }
        if (w->end_flags & end_flags::Out)
            continue;
        u32 column = (w->role_flags & role_flags::CpuControlled) ? 0x08u : 0x04u;
        for (const s32 *loser = losers; *loser != -1; loser++) {
            if ((u32)*loser < 4)
                bump(tally + column + (u32)*loser, 1);
        }
    }
    for (const s32 *loser = losers; *loser != -1; loser++) {
        if ((u32)*loser >= 4)
            VP_UNDECOMPILED("result_stats_record loser outside g_wrestlers");  // the original does not check
        const Wrestler *loser_wrestler = &g_wrestlers[*loser];
        bump(A_FALL_TALLIES + 28u * (u32)*loser + ((loser_wrestler->role_flags & role_flags::CpuControlled) ? 0x03 : 0x17), 1);
    }
    return -1;
}

// N64 0x8012C008: after a fall: 1 when another wrestler takes the loser's place. Only in match
// type 0x400:
// - With type 0x40000: the team's next member (team_member +0x7D + 1 below team_end +0x7E;
//   entrant_flags 0x04 on the last one).
// - Else the next entrant (0x8015DBB8 below the entrant count 0x8015DBB4, which then counts on;
//   the slot's CPU level 0x8009B0C0[slot] from 0x800A44A8).
// - Either way the ally id +0x90 comes from 0x800B5CC0, the record 0x8009FCF8 + 28 x slot gets the
//   index and entrant_flags gets 0x01.
// - Otherwise team_member and +0x90 clear and 0.
// No Mercy: elimination_record (0x801199F0).
// - Type masks 0x400 / 0x40000 (No Mercy 0x4000 / 0x4000000).
// - No "slot 0 has lost under rule 0x100000 or type 0x400000" case.
// - No ally_attire field (No Mercy's third cleared / loaded field is gone).
// - The team path, when the team is used up, clears team_member and +0x90 (No Mercy returns 0
//   leaving them).
// - Both success paths set entrant_flags 0x01 (No Mercy does not).
// - The entrant path writes the record word too (as No Mercy) but the team path's entrant_flags 0x04
//   test is on the new member (as No Mercy).
s32 elimination_record(s32 slot) {
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("slot outside 0..3");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    u32 type = g_match_type;
    if (type & match_type::Elimination) {
        if (type & match_type::LineUps) {
            // the next member of the slot's team
            s32 next = w->team_member + 1;     // No Mercy's team_member
            s32 size = w->team_end;         // No Mercy's team_end
            if (next < size) {
                if (next == size - 1)
                    w->entrant_flags |= entrant_flags::LastEntrant;  // the team's last member
                w->team_member = (u8)next;
                wf<u16>(w, 0x90) = mem_u16(A_ENTRANT_ALLY_IDS + 2 * next);  // No Mercy's ally_id
                mem_w32(A_FALL_TALLY_ENTRANT + 28 * slot, (u32)next);
                w->entrant_flags |= entrant_flags::NextEntrantPending;
                return 1;
            }
        } else {
            // the next entrant of the list
            s32 entrant = mem_s32(A_ENTRANT_NEXT);
            if (entrant < mem_s32(A_ENTRANT_COUNT)) {
                w->team_member = (u8)entrant;
                entrant = mem_s32(A_ENTRANT_NEXT);
                wf<u16>(w, 0x90) = mem_u16(A_ENTRANT_ALLY_IDS + 2 * entrant);
                u8 entrant_level = mem_u8(A_ENTRANT_CPU_LEVEL + entrant);
                mem_w32(A_ENTRANT_NEXT, (u32)(entrant + 1));
                mem_w16(A_CPU_LEVEL + 2 * slot, entrant_level);  // the slot's CPU level (No Mercy's 0x8009ED10)
                mem_w32(A_FALL_TALLY_ENTRANT + 28 * slot, (u32)entrant);
                w->entrant_flags |= entrant_flags::NextEntrantPending;
                return 1;
            }
        }
    }
    w->team_member = 0;
    wf<u16>(w, 0x90) = 0;
    return 0;
}

// N64 0x8012C1D4: after a fall: the slots whose bits are in the cause word 0x8009D5DC (winners by
// the table 0x801537AC, losers by 0x801537B4).
// - Returns -1 without a winner or with three or more.
// - Else returns the first winner, or the first loser when the winner has role_flags 0x04 and the
//   loser not.
// - In match type 0x200 the first winner's partner (slot ^ 1) gets end_flags 0x04.
// No Mercy: match_events (0x80119C28).
// - Winners are capped below 3 (No Mercy below 4).
// - The winner / loser test is role_flags 0x04 (No Mercy 0x08).
// - The partner mark is under type 0x200 (No Mercy 0x22000) and is unconditional (No Mercy skips it
//   when the winner or the partner has role_flags 0x04).
// - The cause word and tables are at 0x8009D5DC / 0x801537AC / 0x801537B4.
// - The two lists are one stack area here: the winner list has two words and the loser list starts
//   on its third, so the loser list's initialisation overwrites winners 3 and 4 (never read).
s32 match_events() {
    s32 slots[6];  // sp+0: winners [0..1], losers from [2] (slots[5] is never initialised)
    s32 n_winners = 0;
    u32 cause = mem_u32(A_RESULT_CAUSE);  // No Mercy's A_RESULT_CAUSE
    slots[0] = -1;
    slots[1] = -1;
    s32 *out = slots;
    for (s32 i = 0; i < 4; i++) {
        if (cause & mem_u16(A_WIN_BITS + 2 * i)) {
            *out++ = i;
            n_winners++;
        }
    }
    cause = mem_u32(A_RESULT_CAUSE);
    out = slots;
    slots[2] = -1;
    slots[3] = -1;
    slots[4] = -1;
    for (s32 i = 0; i < 4; i++) {
        if (cause & mem_u16(A_LOSE_BITS + 2 * i))
            *(out++ + 2) = i;
    }
    if (n_winners == 0)
        return -1;
    if (n_winners < 0)
        return -1;
    if (n_winners >= 3)
        return -1;
    s32 slot = slots[0];
    if (g_wrestlers[slot].role_flags & role_flags::CpuControlled) {
        s32 loser = slots[2];
        if ((u32)loser >= 4)
            VP_UNDECOMPILED("match_events: no loser listed (slot -1)");  // the original does not check
        if (!(g_wrestlers[loser].role_flags & role_flags::CpuControlled))
            slot = loser;
    }
    if (!(g_match_type & match_type::Tag))
        return slot;
    g_wrestlers[slots[0] ^ 1].end_flags |= end_flags::WonFall;
    return slot;
}

// N64 0x80130EC8: brings a run-in into empty slot `slot` (roster +0x18 == -1, role_flags 0x02) for
// its side (slot & 1), unless the match is over (0x80175791 bit 0x40).
// - Only when the side's run-in bit (0x80153910[side]) is set in the run-in flags 0x80175848 and
//   the side's wrestler is standing (state 1) or in state 0x34.
// - Then clears both run-in bits (0x30), takes the side wrestler's ally id (+0x90) as the roster,
//   sets entrant_flags 0x08 on the side wrestler and starts state 167 at step 10.
// No Mercy: run_in_try (0x8011D5D0).
// - One argument: the side is slot & 1 (No Mercy passes it).
// - No any_wrestler_leaving_area() check.
// - No condition word (0x800AA07C / 0x800AA078: a clock time or an arena, 0 not armed) at all; instead the side's
//   wrestler must be in state 1 or 0x34.
// - Both run-in bits are cleared (No Mercy clears only the side's).
// - The state is 167 at step 10 (No Mercy's RunIn at 13).
s32 run_in_try(s32 slot) {
    if (mem_u8(0x80175791) & match_flags1::MatchOver)  // the match is over (No Mercy's g_match_flags[1])
        return 0;
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("slot outside 0..3");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    if (w->roster_id != -1)  // the slot is taken (No Mercy's roster_id)
        return 0;
    if (!(w->role_flags & role_flags::RunIn))
        return 0;
    s32 side = slot & 1;
    u16 flags = mem_u16(A_RUNIN_FLAGS);  // run-in flags (No Mercy's A_RUNIN_FLAGS)
    if (!(mem_u16(0x80153910 + 2 * side) & flags))  // the side's run-in is not armed
        return 0;
    Wrestler *side_wrestler = &g_wrestlers[side];
    if (!((side_wrestler->state == state::Standing) | (side_wrestler->state == state::LyingDown)))  // standing, or state 0x34
        return 0;
    u16 ally = (u16)side_wrestler->ally_id;  // No Mercy's ally_id
    mem_w16(A_RUNIN_FLAGS, (u16)(flags & (u16)~(runin_flags::Side0Armed | runin_flags::Side1Armed)));
    w->roster_id = (s16)ally;
    side_wrestler->entrant_flags |= entrant_flags::AllyRanIn;
    wrestler_set_state_now(w, state::RunIn);  // 0xA7: entering (No Mercy's RunIn)
    w->state_step = 10;
    return 1;
}

// N64 0x80142340: starts the end-of-match replay (not in match type 0x8000: 9999).
// - The end-replay block 0x8016BE50: winner (+0), loser (+4), countdown +0xC = 9999, slow-motion
//   step +0x24 = 3; frame bits 0x80174EF4 | 0x100.
// - Then, by the result code: frame bits 0x200 / 0x400 / 0x800 / 0x1000, how far back the replay starts
//   +0x10 (replay_record adds it) and the replay's end frame +0x14 from the record frame +8:
//   - 0x8000: 0x300; the loser's end_flags 0x80: -135, +3; else 0x400: -120, -360; else -135, -90.
//   - 0x1000: 0x500; -135, + the winner's frames left + 3.
//   - 0x2000: 0x900; in type 0x200: + the winner's frames left + 3 and -270 under rule 0x80000,
//     else -180; otherwise -144 under rule 0x80000, else -60, and -135.
//   - 0x800000: 0x1100; -135, + the winner's frames left + 3.
// - The end frame wraps into 0..599 (600 off when 600 or more, 600 on when negative), is copied to
//   +0x1C and returned.
// No Mercy: match_end_start (0x8013111C).
// - Skips under type 0x8000 (No Mercy 0x2000000).
// - The codes are 0x8000 / 0x1000 / 0x2000 / 0x800000 (No Mercy 0x10000 / 0x2000 / 0x4000 /
//   0x20000), with no fifth (No Mercy's 0x40000, bits 0x2100, -150, +6).
// - Code 0x8000 has a new end_flags 0x400 case (-120, -360).
// - Code 0x1000 / 0x800000 go back -135 (No Mercy -135 / -60).
// - Code 0x2000 tests type 0x200 (No Mercy !0x2000, the branches the other way round), adds the
//   rule 0x80000 cases (-270, -144) and uses -135 where No Mercy uses -150.
// - A negative end frame always wraps (No Mercy wraps only under frame bits 0x80000, else 0).
// - The block is at 0x8016BE50 (No Mercy 0x801593F0) and the frame bits at 0x80174EF4.
s32 match_end_start(s32 winner, s32 loser, u32 code) {
    const u32 replay = A_REPLAY_BLOCK;  // the end-replay block (No Mercy's A_END_REPLAY)
    u32 type = g_match_type;
    if (type & match_type::Demo)
        return 9999;
    u32 bits = mem_u32(A_FRAME_BITS);  // the frame bits (No Mercy's g_frame_bits)
    mem_w32(replay + 0xC, 9999);
    mem_w32(replay + 0x0, (u32)winner);
    mem_w32(replay + 0x4, (u32)loser);
    mem_w32(replay + 0x24, 3);
    mem_w32(A_FRAME_BITS, bits | frame_bits::EndReplay);
    switch (code) {
    case result_cause::Tko: {
        if ((u32)loser >= 4)
            VP_UNDECOMPILED("loser outside 0..3");  // the original does not check
        u16 loser_end_flags = g_wrestlers[loser].end_flags;
        mem_w32(A_FRAME_BITS, bits | (frame_bits::EndReplay | frame_bits::EndTko));
        if (loser_end_flags & end_flags::FirstBlood) {
            mem_w32(replay + 0x10, (u32)-135);
            mem_w32(replay + 0x14, (u32)(mem_s32(replay + 8) + 3));
        } else if (loser_end_flags & end_flags::KnockedOut) {
            mem_w32(replay + 0x10, (u32)-120);
            mem_w32(replay + 0x14, (u32)(mem_s32(replay + 8) - 360));
        } else {
            mem_w32(replay + 0x10, (u32)-135);
            mem_w32(replay + 0x14, (u32)(mem_s32(replay + 8) - 90));
        }
        break;
    }
    case result_cause::Submission: {
        if ((u32)winner >= 4)
            VP_UNDECOMPILED("winner outside 0..3");  // the original does not check
        s32 frames_left = g_wrestlers[winner].anim_frames_left;
        s32 rec_frame = mem_s32(replay + 8);
        mem_w32(A_FRAME_BITS, bits | (frame_bits::EndReplay | frame_bits::EndSubmission));
        mem_w32(replay + 0x10, (u32)-135);
        mem_w32(replay + 0x14, (u32)(rec_frame + frames_left + 3));
        break;
    }
    case result_cause::Pinfall:
        mem_w32(A_FRAME_BITS, bits | (frame_bits::EndReplay | frame_bits::EndPin));
        if (type & match_type::Tag) {
            if ((u32)winner >= 4)
                VP_UNDECOMPILED("winner outside 0..3");  // the original does not check
            s32 frames_left = g_wrestlers[winner].anim_frames_left;
            mem_w32(replay + 0x14, (u32)(mem_s32(replay + 8) + frames_left + 3));
            if (g_match_rules & match_rules::SlowCount)
                mem_w32(replay + 0x10, (u32)-270);
            else
                mem_w32(replay + 0x10, (u32)-180);
        } else {
            if (g_match_rules & match_rules::SlowCount)
                mem_w32(replay + 0x14, (u32)(mem_s32(replay + 8) - 144));
            else
                mem_w32(replay + 0x14, (u32)(mem_s32(replay + 8) - 60));
            mem_w32(replay + 0x10, (u32)-135);
        }
        break;
    case result_cause::OutOfPoints: {
        if ((u32)winner >= 4)
            VP_UNDECOMPILED("winner outside 0..3");  // the original does not check
        s32 frames_left = g_wrestlers[winner].anim_frames_left;
        s32 rec_frame = mem_s32(replay + 8);
        mem_w32(A_FRAME_BITS, bits | (frame_bits::EndReplay | frame_bits::EndOutOfPoints));
        mem_w32(replay + 0x10, (u32)-135);
        mem_w32(replay + 0x14, (u32)(rec_frame + frames_left + 3));
        break;
    }
    default:
        break;
    }
    s32 start = mem_s32(replay + 0x14);
    if (start >= 600)
        mem_w32(replay + 0x14, (u32)(start - 600));
    start = mem_s32(replay + 0x14);
    if (start < 0) {
        mem_w32(replay + 0x14, (u32)(start + 600));
        start = mem_s32(replay + 0x14);
    }
    mem_w32(replay + 0x1C, (u32)start);
    return start;
}

// N64 0x8014261C: plays a recorded frame back (the 600-frame records: wrestlers at 0x8015DD50,
// 7200 bytes a slot, 12 a frame; objects at 0x80164DD0, 48 bytes a frame, 12 an object), for a
// move's instant replay and the end replay. Rendering only.
// - Frame bits 0x08: the rope push and the saved word +0x20 of the end-replay block into 0x8016C012
//   (else with 0x00C0 cleared).
// - Per occupied slot: hidden when the recorded animation is -1, else shown, the animation loaded
//   when the slot's bit (0x801543D4) is in the frame bits, and posed (position x 0.1, the recorded
//   facing word, frame and mode from the flags word).
// - Then the four objects.
// - The slow-motion step (+0x28 against +0x24, frame bits 0x20000 on the step's first frame) moves
//   the frame (+0x18) on, wrapping at 600.
// - At the end frame (+0x1C): back to the start (+0x14) and the countdown (+0xC, 9999 = endless)
//   down: frame bits | 0xF8 while it lasts, else frame bits and 0x8016C012 cleared.
// No Mercy: match_frame_extras (0x8013140C).
// - The records are fixed arrays (No Mercy reads pointers at 0x801593E8 / 0x801593EC).
// - No frame sounds (No Mercy's 0x36 / 47 / 40 / 55 by the facing word's top bits) and the facing
//   word is passed whole (No Mercy keeps its low 10 bits, signed, times 4).
// - The recorded +2 / +4 go to the pose's z / y (No Mercy y / z).
// - No breakable tables (slot 0's bits 0x2000 / 0x1000 / 0x800, frame bits 0x100000) at all.
// - Four objects (No Mercy seven), the holder byte passed signed whole (No Mercy keeps 3 bits, sign
//   from bit 2), no ladder hinge.
// - The slow-motion bit is 0x20000 (No Mercy 0x40000).
// - A running countdown only ORs 0xF8 (No Mercy also clears 0x1000F8 first); a finished one clears
//   all frame bits (No Mercy keeps 0x80000).
void match_frame_extras() {
    const u32 replay = A_REPLAY_BLOCK;     // the end-replay block (No Mercy's A_END_REPLAY)
    const u32 bits_word = A_FRAME_BITS;    // the frame bits (No Mercy's g_frame_bits)
    if (mem_u32(bits_word) & frame_bits::ReplayFirstFrame) {
        mem_w16(A_CAM_REQUEST, (u16)mem_u32(replay + 0x20));
        ring_rope_push(11, 0, 0.0f);  // ? the third argument is a2 = 0 (an integer register)
    } else {
        mem_w16(A_CAM_REQUEST, (u16)(mem_u32(replay + 0x20) & (cam_request::Slot | cam_request::Preset)));
    }
    mem_w32(bits_word, mem_u32(bits_word) & ~frame_bits::ReplayFirstFrame);
    u32 bits_at = 0x801543D4;  // the slots' anim-load bits in the frame bits
    for (s32 i = 0; i < 4; i++, bits_at += 4) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // the slot is empty (No Mercy's roster_id)
            continue;
        u32 rec = A_REPLAY_WRESTLER_FRAMES + 7200 * i + 12 * mem_s32(replay + 0x18);
        if (mem_s16(rec + 8) == -1) {
            wrestler_model_visible(i, 0);
            continue;
        }
        wrestler_model_visible(i, 1);
        if (mem_u32(bits_word) & mem_u32(bits_at)) {
            rec = A_REPLAY_WRESTLER_FRAMES + 7200 * i + 12 * mem_s32(replay + 0x18);
            anim_load(i, mem_s16(rec + 8), mem_u16(rec + 10) & 0x3FE);
        }
        rec = A_REPLAY_WRESTLER_FRAMES + 7200 * i + 12 * mem_s32(replay + 0x18);
        // the pose on the stack (sp+24): a position and, right after it, the facing word, which
        // model_animate reads at pos + 0xC (as a wrestler's facing follows its pos)
        struct { Vec3 pos; s32 facing; } pose;
        pose.pos.x = (f32)((f64)mem_s16(rec + 0) * 0.1);
        pose.pos.z = (f32)((f64)mem_s16(rec + 2) * 0.1);
        pose.pos.y = (f32)((f64)mem_s16(rec + 4) * 0.1);
        pose.facing = mem_s16(rec + 6);
        u16 rec_flags = mem_u16(rec + 10);
        s32 frame = rec_flags & 0x3FF;
        s32 mode = rec_flags;
        if (mem_u32(bits_word) & mem_u32(bits_at)) {
            frame -= frame & 1;  // an even frame after a load
            mode = 0;
        } else if (mode & 0x8000) {
            mode = 2;
        } else {
            mode = (mode & 0x4000) ? 6 : 0;
        }
        rec = A_REPLAY_WRESTLER_FRAMES + 7200 * i + 12 * mem_s32(replay + 0x18);
        model_animate((s16)i, mem_s16(rec + 8), (s16)frame, &pose.pos, 0, (s8)mode);
        mem_w32(bits_word, mem_u32(bits_word) & ~mem_u32(bits_at));
    }
    for (s32 i = 0; i < 4; i++) {
        u32 obj_rec = A_REPLAY_OBJECT_FRAMES + 48 * mem_s32(replay + 0x18) + 12 * i;
        ObjectPose obj_pose;
        obj_pose.pos.x = (f32)((f64)mem_s16(obj_rec + 2) * 0.1);
        obj_pose.pos.y = (f32)((f64)mem_s16(obj_rec + 4) * 0.1);
        obj_pose.pos.z = (f32)((f64)mem_s16(obj_rec + 6) * 0.1);
        for (s32 k = 0; k < 4; k++)
            obj_pose.angle[k] = (s32)((f64)mem_s8(obj_rec + 8 + k) * 16.0);
        object_model_update((s16)i, mem_s8(obj_rec + 0), mem_s8(obj_rec + 1), &obj_pose);
    }
    if (mem_s32(replay + 0x28) == 0)
        mem_w32(bits_word, mem_u32(bits_word) | frame_bits::ReplayNewFrame);
    else
        mem_w32(bits_word, mem_u32(bits_word) & ~frame_bits::ReplayNewFrame);
    s32 step = mem_s32(replay + 0x28) + 1;
    mem_w32(replay + 0x28, (u32)step);
    if (!(step < mem_s32(replay + 0x24))) {
        mem_w32(replay + 0x28, 0);
        mem_w32(replay + 0x18, (u32)(mem_s32(replay + 0x18) + 1));
    }
    if (mem_s32(replay + 0x18) >= 600)
        mem_w32(replay + 0x18, 0);
    if (mem_s32(replay + 0x18) != mem_s32(replay + 0x1C))
        return;
    mem_w32(replay + 0x18, mem_u32(replay + 0x14));
    s32 countdown = mem_s32(replay + 0xC);
    if (countdown != 9999)
        mem_w32(replay + 0xC, (u32)(countdown - 1));
    if (mem_s32(replay + 0xC) > 0) {
        mem_w32(bits_word, mem_u32(bits_word) | (frame_bits::ReplayFirstFrame | frame_bits::AllSlotsReload));
    } else {
        mem_w32(bits_word, 0);
        mem_w16(A_CAM_REQUEST, 0);
    }
}

// N64 0x80149770: one frame on a (minutes, seconds, frames) clock; 1 when a second passed.
// No Mercy: clock_tick (0x80138E30). No difference found.
s32 clock_tick(s32 *clock_words, s32 frames_per_second) {
    if (++clock_words[2] < frames_per_second)
        return 0;
    clock_words[2] = 0;
    if (++clock_words[1] < 60)
        return 1;
    clock_words[1] = 0;
    clock_words[0]++;
    return 1;
}

// N64 0x801497C0: sets a three-word block: the two given words, the third cleared.
// No Mercy: clock_init (0x80138E80). No difference found.
void clock_init(s32 *block, s32 first, s32 second) {
    block[0] = first;
    block[1] = second;
    block[2] = 0;
}

// The compiler's f32 -> u32 conversion (cvt sequence against 2^31), inlined in match_tick; no address
// of its own. Values at or above 2^31 are converted less 2^31 and get the top bit back.
static u32 f32_to_u32_trunc(f32 value) {
    if (2147483648.0f <= value)
        return (u32)(s32)(value - 2147483648.0f) | 0x80000000u;
    return (u32)(s32)value;
}

// N64 0x80127AA0: the match's per-frame step, a switch on the phase word 0x8015DBA0 (0-9).
// - 0: set-up (clocks, countout, the object records 0x8016BF10, match_init_wrestlers), then 9 under
//   match type 0x80000, else 1.
// - 1: 31 frames (0x8015DB90 counted up to 31), then the bell (0x80175790 bit 0) and message 9, or, under rule
//   0x10000 with option 0x8009FDC4 set, message 9 with the round (0x80174EFE) and phase 8.
// - 2: play (match_frame_extras when 0x80174EF4 bit 1): run_in_check, wrestlers_update_all(1),
//   referee_count_tick, then every end check is called and each non-zero one adds 1 to the phase.
// - 3: match_events into 0x8015DB98 and the end timer 0x8015DB94 (flag 0x08 there: straight on to
//   phase 5).
// - 4: the end (a button 0xD00F from frame 91; in type 0x8000 by itself at 181) and the results copy.
// - 5-8: between rounds (fade in, the wrestlers reset to their corners at 15 frames, fade out,
//   round + 1, 50 frames, back to phase 2).
// - 9: flag 0x80 and match_simulate_result.
// No Mercy: match_tick (0x80114514).
// - Phases 0-4 differ in their set-up, play and end details (see the differences list).
// - Phases 5-9 are new here.
// - Play calls all the end checks every frame (No Mercy stops at the first) with no 0x400 / 0x800 /
//   0x1000 causes.
void match_tick() {
    const u32 kWait = 0x8015DB90;       // the frame counter of phases 1 and 8 (No Mercy's 0x801591E0)
    const u32 kTimer = 0x8015DB94;      // the end / between-rounds timer (No Mercy's g_phase_timer)
    const u32 kEventSlot = 0x8015DB98;  // match_events' result (No Mercy's A_EVENT_SLOT)
    const u32 kFlags1 = 0x80175791;
    s32 clock_words[3];
    switch (mem_u32(A_MATCH_PHASE)) {
    case match_phase::Setup:
        wrestlers_update_all(0);
        mem_w16(A_FALL_COUNT, 0);
        mem_w32(kWait, 0);
        mem_w32(A_NO_RESULTS, 0);
        mem_w16(A_RUNIN_FLAGS, 0);  // the run-in bits (vp_frame: match_clock_tick arms 0x30 / 0x100)
        mem_w32(A_ROUND, 1);
        match_buffers_reset();  // clears 0x80174EF4 and 0x8016BE58
        clock_init(clock_words, 0, 0);
        for (s32 i = 0; i < 3; i++)
            mem_w32(A_MATCH_CLOCK + 4u * (u32)i, (u32)clock_words[i]);
        clock_init(clock_words, 0, 0);
        for (s32 i = 0; i < 3; i++)
            mem_w32(A_RUN_CLOCK + 4u * (u32)i, (u32)clock_words[i]);
        countout_restart();  // countout reset: hud_countout_hide, its clock cleared, g_countout_left from 0x80153780
        objects_match_init();  // the four object records 0x8016BF10 (64 bytes each) reset
        hud_count_hide();
        match_init_wrestlers();
        wrestlers_update_all(1);
        if (g_match_type & match_type::Headless) {
            mem_w32(A_MATCH_PHASE, match_phase::Simulate);
            return;
        }
        break;
    case match_phase::OpeningWait: {
        wrestlers_update_all(1);
        s32 frames_waited = mem_s32(kWait) + 1;
        mem_w32(kWait, (u32)frames_waited);
        if (frames_waited < 31)
            return;
        if ((g_match_rules & match_rules::PointRule) && mem_s8(A_ROUND_COUNT_OPTION) != 0) {
            hud_caption_show(hud_caption::Start, mem_s16(0x80174EFE));  // message 9 with the round (the low half of 0x80174EFC)
            mem_w32(kWait, 0);
            mem_w32(A_MATCH_PHASE, match_phase::RoundStartWait);
            return;
        }
        mem_w8(A_MATCH_FLAGS, mem_u8(A_MATCH_FLAGS) | match_flags0::BellRung);  // the bell
        hud_caption_show(hud_caption::Start, 0);
        break;
    }
    case match_phase::Play:
        if (mem_u32(A_FRAME_BITS) & frame_bits::Replaying) {
            match_frame_extras();
            return;
        }
        run_in_check();
        wrestlers_update_all(1);
        referee_count_tick();
        // Every check is made; each that acts adds 1 to the phase (the phase is re-read each time).
        if (match_clock_tick())
            mem_w32(A_MATCH_PHASE, mem_u32(A_MATCH_PHASE) + 1);
        if (countout_tick())  // the countout check (No Mercy's countout_tick(2))
            mem_w32(A_MATCH_PHASE, mem_u32(A_MATCH_PHASE) + 1);
        if (match_end(end_flags::Pinned))
            mem_w32(A_MATCH_PHASE, mem_u32(A_MATCH_PHASE) + 1);
        if (match_end(end_flags::Tko))
            mem_w32(A_MATCH_PHASE, mem_u32(A_MATCH_PHASE) + 1);
        if (match_end(end_flags::Submitted))
            mem_w32(A_MATCH_PHASE, mem_u32(A_MATCH_PHASE) + 1);
        if (match_end(end_flags::OverTheTop))
            mem_w32(A_MATCH_PHASE, mem_u32(A_MATCH_PHASE) + 1);
        if (match_end(end_flags::LastStanding))
            mem_w32(A_MATCH_PHASE, mem_u32(A_MATCH_PHASE) + 1);
        if (!match_end(end_flags::OutOfPoints))
            return;
        break;
    case match_phase::Events: {
        s32 event_slot = match_events();
        u8 flags1 = mem_u8(kFlags1);
        mem_w32(kEventSlot, (u32)event_slot);
        if (flags1 & match_flags1::NextRound) {
            // Flag 0x08: the timer cleared and phase 4 skipped (the phase goes up by 2 this frame).
            mem_w32(kTimer, 0);
            mem_w32(A_MATCH_PHASE, mem_u32(A_MATCH_PHASE) + 1);
        } else if (flags1 & match_flags1::TimeUp) {
            mem_w32(kTimer, 150);
        } else {
            mem_w8(kFlags1, flags1 | match_flags1::MatchOver);
            mem_w32(kTimer, 0);
        }
        wrestlers_update_all(1);
        break;
    }
    case match_phase::End: {
        u8 flags1 = mem_u8(kFlags1);
        bool extras = false;
        if (!(flags1 & match_flags1::TimeUp)) {
            if (flags1 & match_flags1::PostMatchPose)  // the camera word (0x8016C012) from the table 0x80153760 by the event slot
                mem_w16(A_CAM_REQUEST, (u16)(mem_u32(A_CAM_REQUEST_SLOT_HI + 4u * (u32)mem_s32(kEventSlot)) | 0x20));
            if (mem_u32(A_FRAME_BITS) & frame_bits::Replaying) {
                match_frame_extras();
                extras = true;
            }
        }
        if (!extras)
            wrestlers_update_all(1);
        s32 timer = mem_s32(kTimer) + 1;
        mem_w32(kTimer, (u32)timer);
        if (timer == 90)
            match_tick_stub(mem_s16(0x8015DBAE));  // empty; passed the low half of 0x8015DBAC
        timer = mem_s32(kTimer);
        if (timer >= 91) {
            if (g_match_type & match_type::Demo) {
                if (timer >= 181)
                    mem_w32(kTimer, 30000);
            } else {
                // Held at 91 until a button: with frame bit 0x100 (and not 0x02) it sets frame bit 0x01
                // and clears flag 0x20 instead of ending.
                mem_w32(kTimer, 91);
                for (s32 k = 0; k < 4; k++) {
                    if (!(mem_u16(A_PAD_PRESSED + 12u * (u32)k) & (btn::A | btn::B | btn::Start | btn::CButtons)))  // pad k's pressed (No Mercy's g_pads)
                        continue;
                    u32 bits = mem_u32(A_FRAME_BITS);
                    if (!(bits & frame_bits::Replaying) && (bits & frame_bits::EndReplay)) {
                        mem_w32(A_FRAME_BITS, bits | frame_bits::ReplayRequest);
                        mem_w8(kFlags1, mem_u8(kFlags1) & (u8)~match_flags1::PostMatchPose);
                    } else {
                        mem_w32(kTimer, 30000);
                    }
                }
            }
        }
        if (mem_s32(kTimer) < 30000)
            return;
        mem_w8(kFlags1, mem_u8(kFlags1) | match_flags1::Ended);
        if (mem_s32(A_NO_RESULTS) != 0)
            return;
        // The results copy (0x800980A8, 8 bytes a slot): health, the five region values, the bonus
        // byte, the weakest region.
        for (s32 k = 0; k < 4; k++) {
            Wrestler *w = &g_wrestlers[k];
            u32 condition = A_SLOT_CONDITION + 8u * (u32)k;
            mem_w8(condition + 0, (u8)w->health);
            mem_w8(condition + 1, (u8)f32_to_u32_trunc(w->region[0]));
            mem_w8(condition + 4, (u8)f32_to_u32_trunc(w->region[1]));
            mem_w8(condition + 2, (u8)f32_to_u32_trunc(w->region[2]));
            mem_w8(condition + 3, (u8)f32_to_u32_trunc(w->region[3]));
            mem_w8(condition + 5, (u8)f32_to_u32_trunc(w->region[4]));
            mem_w8(condition + 6, 0);
            mem_w8(condition + 7, w->weakest_region);
            if (w->bonus_flags & bonus_flags::MaskTorn)
                mem_w8(condition + 6, 2);
            if (w->bonus_flags & bonus_flags::Bled)
                mem_w8(condition + 6, mem_u8(condition + 6) | 1);
        }
        return;
    }
    case match_phase::RoundFadeIn: {
        wrestlers_update_all(1);
        s32 timer = mem_s32(kTimer) + 1;
        mem_w32(kTimer, (u32)timer);
        if (timer < 46)
            return;
        if (fade_in_step(255, 255, 255))
            return;
        mem_w32(kTimer, 0);
        break;
    }
    case match_phase::RoundReset: {
        s32 timer = mem_s32(kTimer) + 1;
        mem_w32(kTimer, (u32)timer);
        if (timer == 15) {
            // The next round: the bell flag off, the clocks cleared and drawn, every wrestler reset to
            // its place (x, z from 0x801537BC, 8 bytes a slot; slots 0-1 in the ring, place_action_flags 0x08,
            // slots 2-3 on the floor, place_action_flags 0x20 and y 0), each turned to face its opponent.
            mem_w8(A_MATCH_FLAGS, mem_u8(A_MATCH_FLAGS) & (u8)~match_flags0::BellRung);
            clock_init(clock_words, 0, 0);
            for (s32 i = 0; i < 3; i++)
                mem_w32(A_MATCH_CLOCK + 4u * (u32)i, (u32)clock_words[i]);
            clock_init(clock_words, 0, 0);
            for (s32 i = 0; i < 3; i++)
                mem_w32(A_RUN_CLOCK + 4u * (u32)i, (u32)clock_words[i]);
            hud_clock_draw(mem_s16(A_MATCH_CLOCK + 6), mem_s16(A_MATCH_CLOCK + 2));  // seconds, minutes
            match_buffers_reset();
            wrestlers_update_all(0);
            for (s32 i = 0; i < 4; i++) {
                Wrestler *w = &g_wrestlers[i];
                wrestler_reset(i, w->roster_id, 2);  // +0x18: the roster entry
                w->pos.x = mem_f32(0x801537BC + 8u * (u32)i);
                w->pos.z = mem_f32(0x801537C0 + 8u * (u32)i);
                if (i < 2) {
                    w->place_action_flags |= place_action_flags::InRing;
                } else {
                    w->place_action_flags |= place_action_flags::OnFloor;
                    w->pos.y = 0.0f;
                }
            }
            for (s32 i = 0; i < 4; i++) {
                Wrestler *w = &g_wrestlers[i];
                struct { f32 a, b, c; s32 angle; } seg;
                s32 opp = w->opponent;
                if ((u32)opp >= 4) VP_UNDECOMPILED("opponent slot out of range");  // the original does not check
                line_xz(&w->pos, &g_wrestlers[opp].pos, &seg);  // segment_distance
                w->facing = seg.angle;
            }
        }
        if (mem_s32(kTimer) < 31)
            return;
        wrestlers_update_all(1);
        break;
    }
    case match_phase::RoundFadeOut: {
        wrestlers_update_all(1);
        if (fade_out_step(255, 255, 255))
            return;
        s32 next_round = mem_s32(A_ROUND) + 1;
        mem_w32(A_ROUND, (u32)next_round);
        hud_caption_show(hud_caption::Start, (s16)next_round);  // message 9 with the new round
        mem_w32(kWait, 0);
        break;
    }
    case match_phase::RoundStartWait: {
        wrestlers_update_all(1);
        s32 frames_waited = mem_s32(kWait) + 1;
        mem_w32(kWait, (u32)frames_waited);
        if (frames_waited != 50)
            return;
        u8 flags0 = mem_u8(A_MATCH_FLAGS);
        u8 flags1 = mem_u8(kFlags1);
        mem_w32(A_MATCH_PHASE, match_phase::Play);
        mem_w8(A_MATCH_FLAGS, flags0 | match_flags0::BellRung);  // the bell
        mem_w8(kFlags1, flags1 & (u8)~(match_flags1::RoundTimeUp | match_flags1::NextRound));
        return;
    }
    case match_phase::Simulate:
        mem_w8(kFlags1, mem_u8(kFlags1) | match_flags1::Ended);
        match_simulate_result();
        break;
    default:
        return;
    }
    mem_w32(A_MATCH_PHASE, mem_u32(A_MATCH_PHASE) + 1);
}

// N64 0x80130D70: the run-in rolls, then the re-entries.
// - Under match type 0x100 and rule 0x200: the run-in rolls (chance_check(500) picks whether slot 2
//   or slot 3 tries first).
// - Then, under match type 0x400: the re-entry of wrestlers marked entrant_flags 0x01 who are outside
//   (place_action_flags 0x20 / 0x40) and standing or lying: they start state 0xA7.
// No Mercy: run_in_check (0x8011D400).
// - The match type bit is 0x100 (No Mercy 0x1000) and run_in_try takes only the slot.
// - There is no 0x20000 path (run_in_try(3, 2)).
// - The re-entry is under type 0x400 (No Mercy 0x4000), with no any_wrestler_leaving_area test and
//   no state_step 4 (No Mercy sets it unless rule 0x40000 is set).
void run_in_check() {
    if ((g_match_type & match_type::Singles) && (g_match_rules & match_rules::RunIns)) {
        if (chance_check(500)) {
            if (run_in_try(2))
                return;
            if (run_in_try(3))
                return;
        } else {
            if (run_in_try(3))
                return;
            if (run_in_try(2))
                return;
        }
    }
    if (!(g_match_type & match_type::Elimination))
        return;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        u8 entry_flags = w->entrant_flags;
        if (!(entry_flags & entrant_flags::NextEntrantPending))
            continue;
        if (!(w->place_action_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
            continue;
        if (!(w->state == state::Standing || w->state == state::LyingDown))  // standing / lying down
            continue;
        w->entrant_flags = entry_flags & (u8)~entrant_flags::NextEntrantPending;
        w->end_flags &= (u16)~end_flags::Out;
        wrestler_set_state_now(w, state::RunIn);  // 0xA7: entering (No Mercy's RunIn)
    }
}

// N64 0x80142BA0: 1 while frame bits 0x02 (a replay is playing, HUD hidden) are set, unless the match flag
// byte 0x80175791 has 0x04 or 0x08 (then 0).
// No Mercy: match_hud_hidden (0x80131BA0). Tests the match flag byte 0x80175791 & 0xC first and
// returns 0 when either is set; No Mercy tests only the frame bits.
s32 match_hud_hidden() {
    if (mem_u8(0x80175791) & (match_flags1::RoundTimeUp | match_flags1::NextRound))  // the match flag byte (No Mercy's g_match_flags[1])
        return 0;
    return (mem_u32(A_FRAME_BITS) & frame_bits::Replaying) != 0 ? 1 : 0;  // the frame bits (No Mercy's g_frame_bits)
}

// N64 0x800EAA28: builds the match HUD (called from the match set-up with a count it never reads).
// No Mercy: hud_init (0x800DDB10).
// With 0x8003FDB0 zeroed until the end:
// - The panel count 0x8015D788 = the byte table 0x80152028 at the s32 0x800A3140; 0x8016C010 / 14 / 18 =
//   0 / 1 / 0, 0x8015A444 and 0x8015AFE2 = 0; 0x8016C016 = 1 when fewer than 3 panels and 0x800A4053 is set,
//   else 0.
// - The 5 clock glyph nodes 0x80159CA0 (220 apart), each an empty box at x 32, hidden at depth -3000; the clock
//   glyph textures 0x8015A0F0[11] (files 864-874, palette 863).
// - Node 0x80159B10: an empty box at x 192, hidden at -3000; its +0x10 buffer freed, three 2560-byte buffers at
//   0x80159BEC; 0x80159C8A = 128, 0x80159C8C.. cleared, 0x80159C90 = 111, 0x80159C88 = 0.
// - 18 textures 0x80159BF8 (files 1193 + 2k + b, palettes 1192 + 2k + b, b from the byte table 0x8015202C at
//   0x800A4053), greyed when 0x8003FDB0 is 1.
// - Three pairs of tinted digit sprites 0x8015A308 (files 880-882, palette 879) and 0x8015A3A8 (876-878 / 875);
//   screen nodes 0x8015A148 (shadow 0x8015A228).
// - Twice (520 bytes apart): ten tinted sprites 0x8015A7C0 (files 904 + 2k, palettes 903 + 2k) and 0x8015ABD0
//   (884 + 2k / 883 + 2k); screen nodes 0x8015A448 (shadows 0x8015A600; +220).
// - 0x8015AFE2 / E0 / EC = -1, 0x8015AFEE = 0; 15 sprite pairs 0x8015B1B0 / 0x8015B4C0, tinted from the s16
//   table 0x80151C08 / u16 table 0x80151C28 (file v + 1, palette v) where the first entry is > 0; screen nodes
//   0x8015B0D0, 0x8015AFF0; 0x8015B7CC / D0 / D2 / D4 = -1.
// - Textures 0x8015D138[20] (files 923-942, palette 943); 4 sprites 0x8015D1D8 with screen nodes 0x8015CDC8,
//   bytes 0x8015D2A8[4] = -1.
// - 0x8015BB78[4] cleared; 0x8015BB98 / A0 (970 / 971, palette 960); 20 palettes 0x8015BBA8 (file 0, palettes
//   from the s16 table 0x80151E78); 0x8015C090 / 98 / A0 (973 / 972, 975 / 974, 977 / 976); 2 at 0x8015C318
//   from the u16 table 0x80151E5C, or 0x80151E60 with g_match_type 0x8000 (file v + 1, palette v); with
//   g_match_rules 0x10000, 16 pairs 0x8015C768 / 0x8015C7E8 (files 1048 + k, palettes 1047 / 1046).
// - Sprite 0x8015C950 bound to 0x8015C320, drawn once at (64, 24), scale 2 x 1, through screen node 0x8015C870.
// - Per slot i:
//   - sprite 0x8015BC48 + 52i bound to the texture 0x8015BB78 + 8i: file 970 / palette 961 unless
//     0x800A0730[i] > 0, then 964 + the s8 tables 0x80151EA0 (slots 0-1, or slot 0) / 0x80151EA8 at
//     0x800A24B0[i]: with g_match_type 0x100 slot 0 palette 944, the others 948; with 0x400 the palette from the
//     s16 table 0x80151E78 at 4 x 0x800A24B0[i]; else 945 (slots 0-1) / 949;
//   - screen nodes 0x8015B808, 0x8015C988, 0x8015BD20 (+220i) with sprite 0x8015CCF8 + 52i;
//   - sprites 0x8015C0A8 / 0x8015C178 / 0x8015C248 (+52i) bound to 0x8015C090 / 98 / A0;
//   - sprite 0x8015C698 + 52i with screen node 0x8015C328 + 220i, bound (when 0x800A0730[i] > 0) to 0x8015C318,
//     or with g_match_rules 0x10000 to 0x8015C768.
// - hud_slots_layout, hud_layout_init, then 0x8003FDB0 restored.
void match_hud_init(s32 count) {
    (void)count;  // the original never reads a0
    // ? saved, zeroed and restored like No Mercy's 0x80047EB0 in hud_init
    u16 saved_greyscale = mem_u16(A_TLUT_GREYSCALE);
    mem_w16(A_TLUT_GREYSCALE, 0);
    u8 panels = mem_u8(0x80152028 + (u32)mem_s32(A_MATCH_KIND));  // panel count by 0x800A3140 (the match kind)
    mem_w16(A_RESULT_SHOWN, 0);
    mem_w16(A_PLAY_LOCK, 1);
    mem_w16(A_PANELS_ON, 0);
    mem_w16(A_HUD_PIN_COUNT, 0);
    mem_w16(A_CO_COUNT, 0);
    mem_w16(A_HUD_PANEL_COUNT, panels);  // the HUD panel count (No Mercy's A_HUD_PANELS); hud_slots_layout reads it

    // The 5 clock glyph nodes: empty boxes at x 32, hidden, depth -3000.
    for (u32 i = 0; i < 5; i++) {
        u32 node = A_HUD_CLOCK_NODES + 220 * i;
        node_init(node, 5, 0.0f, 0.0f, 0.0f);
        hud_image_build(node, 0, 32.0f, 0.0f);  // x: the f64 32.0 at 0x80154838, rounded to f32
        node_tree_update(node);
        u32 disp = mem_u32(node + 20);
        mem_w32(disp, mem_u32(disp) | 0x80);
        mem_wf32(mem_u32(node + 20) + 36, -3000.0f);  // 0xC53B8000
    }
    for (u32 i = 0; i < 11; i++)
        tex_pair_load(A_DIGIT_GLYPHS + 8 * i, (s16)(864 + i), 863);  // the clock glyph textures
    if (mem_u16(A_HUD_PANEL_COUNT) < 3 && mem_u8(A_OPT_4053) != 0)
        mem_w16(A_HUD_CAPTIONS_ON, 1);
    else
        mem_w16(A_HUD_CAPTIONS_ON, 0);

    mem_w8(A_HUD_CAPTION_TIMER, 0);
    mem_w8(A_HUD_CAPTION_STEP, 0);
    mem_w16(A_HUD_CAPTION_SLIDE, 0);
    mem_w16(A_HUD_CAPTION_Y, 111);
    mem_w8(A_HUD_CAPTION_KIND, hud_caption::None);
    mem_w8(A_HUD_CAPTION_GLYPH, 0);
    node_init(A_HUD_CAPTION_NODE, 5, 0.0f, 0.0f, 0.0f);
    hud_image_build(A_HUD_CAPTION_NODE, 0, 192.0f, 0.0f);
    node_tree_update(A_HUD_CAPTION_NODE);
    {
        u32 disp = mem_u32(A_HUD_CAPTION_NODE_DISP);  // node 0x80159B10 + 0x14
        mem_w32(disp, mem_u32(disp) | 0x80);
        mem_wf32(mem_u32(A_HUD_CAPTION_NODE_DISP) + 36, -3000.0f);  // 0xC53B8000
    }
    mem_w16(A_HUD_CAPTION_FLAGS, hud_caption_flags::Parked);
    heap_free(mem_u32(A_HUD_CAPTION_NODE_DL));  // node 0x80159B10 + 0x10
    mem_w32(A_HUD_CAPTION_NODE_DL, 0);
    for (u32 i = 0; i < 3; i++)
        mem_w32(A_HUD_CAPTION_BUFS + 4 * i, heap_alloc(2560));
    mem_w16(A_HUD_CAPTION_BUF_INDEX, 0);

    // 18 textures; the file and palette move with the byte table 0x8015202C at 0x800A4053 (re-read each time).
    for (u32 i = 0; i < 18; i++) {
        u8 file_offset = mem_u8(0x8015202C + mem_u8(A_OPT_4053));
        tex_pair_load(A_HUD_CAPTION_GLYPHS + 8 * i, (s16)(file_offset + 2 * i + 1193),
                         (s16)(file_offset + 1192 + 2 * i));
        if (mem_u16(A_TLUT_GREYSCALE) == 1)  // ? zeroed above; only true if a callee sets it
            tlut_greyscale(mem_u32(0x80159BFC + 8 * i), 16);
    }

    // Three pairs of tinted sprites.
    for (u32 i = 0; i < 3; i++) {
        u32 sprite = A_HUD_PIN_SPRITES + 52 * i;
        hud_sprite_alloc(sprite, 2);
        texture_load(sprite, (s16)(880 + i), 879);
        hud_sprite_tint(sprite);
        u32 shadow = A_HUD_PIN_SHADOW_SPRITES + 52 * i;
        hud_sprite_alloc(shadow, 2);
        texture_load(shadow, (s16)(876 + i), 875);
        hud_sprite_tint(shadow);
    }
    hud_screen_node(A_HUD_PIN_SHADOW_NODE);
    hud_screen_node(A_HUD_PIN_NODE);

    // Twice (520 bytes apart): ten pairs of tinted sprites, then two screen nodes (220 apart).
    for (u32 copy = 0; copy < 2; copy++) {
        for (u32 k = 0; k < 10; k++) {
            u32 sprite = A_CO_SPRITES + 520 * copy + 52 * k;
            hud_sprite_alloc(sprite, 2);
            texture_load(sprite, (s16)(904 + 2 * k), (s16)(903 + 2 * k));
            hud_sprite_tint(sprite);
            u32 shadow = A_CO_SHADOW_SPRITES + 520 * copy + 52 * k;
            hud_sprite_alloc(shadow, 2);
            texture_load(shadow, (s16)(884 + 2 * k), (s16)(883 + 2 * k));
            hud_sprite_tint(shadow);
        }
        hud_screen_node(A_CO_SHADOW_NODES + 220 * copy);
        hud_screen_node(A_CO_NODES + 220 * copy);
    }
    mem_w16(A_CO_COUNT, 0xFFFF);
    mem_w16(A_CO_STEP, 0xFFFF);
    mem_w16(A_RESULT_MSG_KIND, result_msg::None);
    mem_w16(A_RESULT_MSG_DELAY, 0);

    // 15 sprite pairs, loaded and tinted only where the s16 table 0x80151C08 has a file.
    for (u32 k = 0; k < 15; k++) {
        u32 sprite = A_CLOCK_EVENT_SPRITES + 52 * k;
        u32 layer_sprite = A_CLOCK_EVENT_LAYER_SPRITES + 52 * k;
        hud_sprite_alloc(sprite, 2);
        hud_sprite_alloc(layer_sprite, 2);
        s16 palette_id = mem_s16(0x80151C08 + 2 * k);
        if (palette_id > 0) {
            texture_load(sprite, (s16)(palette_id + 1), palette_id);
            hud_sprite_tint(sprite);
            u16 layer_palette = mem_u16(0x80151C28 + 2 * k);
            texture_load(layer_sprite, (s16)(layer_palette + 1), (s16)layer_palette);
            hud_sprite_tint(layer_sprite);
        }
    }
    hud_screen_node(A_CLOCK_EVENT_LAYER_NODE);
    hud_screen_node(A_CLOCK_EVENT_NODE);  // the original writes 0x8015B7CC.. below between this node's +0x24 and +0x20 stores
    mem_w16(A_CLOCK_EVENT, 0xFFFF);
    mem_w16(A_MSG_REFRESH_TIMER, 0xFFFF);
    mem_w16(A_MSG_REFRESH_VALUE, 0xFFFF);
    mem_w16(A_MSG_REFRESH_SHOWN, 0xFFFF);

    for (u32 i = 0; i < 20; i++)
        tex_pair_load(A_BLOWS_PAIRS + 8 * i, (s16)(923 + i), 943);
    for (u32 i = 0; i < 4; i++) {
        hud_sprite_alloc(A_BLOWS_SPRITES + 52 * i, 1);
        hud_screen_node(A_BLOWS_NODES + 220 * i);
        mem_w8(A_BLOWS_SHOWN + i, 0xFF);
    }

    for (u32 k = 0; k < 32; k += 8) {  // the per-slot texture records 0x8015BB78[4]
        mem_w32(A_PANEL_PAIRS + k, 0);
        mem_w32(0x8015BB7C + k, 0);
    }
    tex_pair_load(A_PANEL_TEMPLATES, 970, 960);
    tex_pair_load(0x8015BBA0, 971, 960);
    for (u32 k = 0; k < 20; k++) {
        mem_w32(A_PALETTES + 8 * k, 0);
        tex_pair_load(A_PALETTES + 8 * k, 0, mem_s16(0x80151E78 + 2 * k));
    }
    tex_pair_load(A_BADGE_SPECIAL_ALT_PAIR, 973, 972);
    tex_pair_load(A_BADGE_SPECIAL_PAIR, 975, 974);
    tex_pair_load(A_BADGE_EMPTY_PAIR, 977, 976);
    const u32 icon_table = (g_match_type & match_type::Demo) ? 0x80151E60 : 0x80151E5C;
    for (u32 k = 0; k < 2; k++) {
        u16 icon_palette = mem_u16(icon_table + 2 * k);
        tex_pair_load(A_HUD_ICON_PAIRS + 8 * k, (s16)(icon_palette + 1), (s16)icon_palette);
    }
    if (g_match_rules & match_rules::PointRule) {
        for (u32 k = 0; k < 16; k++) {
            s16 mark_file = (s16)(1048 + k);
            tex_pair_load(A_MARK_PAIRS_SLOT0 + 8 * k, mark_file, 1047);
            tex_pair_load(A_MARK_PAIRS_OTHERS + 8 * k, mark_file, 1046);
        }
    }

    // Sprite 0x8015C950 bound to 0x8015C320, drawn once at (64, 24), scale 2 x 1.
    hud_sprite_alloc(A_BLINK_SPRITE, 1);
    hud_screen_node(0x8015C870);
    mem_w32(0x8015C970, mem_u32(0x8015C320));
    mem_w32(0x8015C974, mem_u32(0x8015C324));
    texture_load(A_BLINK_SPRITE, 0, 0);
    mem_w32(0x8015C970, 0);
    mem_w32(0x8015C974, 0);
    HudTextStyle text_style = {64, 24, 0.0f, 0.0f, 2.0f, 1.0f, 255, 255, 255, 255};
    hud_text(0x8015C870, A_BLINK_SPRITE, &text_style);

    for (u32 i = 0; i < 4; i++) {
        hud_sprite_alloc(A_FRAME_SPRITES + 52 * i, 1);
        s32 file, pal;
        if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0) {
            u32 type = g_match_type;
            if (type & match_type::Singles) {
                if (i == 0) {
                    file = (s8)mem_u8(0x80151EA0 + (u32)mem_s32(A_SLOT_PAD_IN)) + 964;
                    pal = 944;
                } else {
                    file = (s8)mem_u8(0x80151EA8 + (u32)mem_s32(A_SLOT_PAD_IN + 4 * i)) + 964;
                    pal = 948;
                }
            } else if (type & match_type::Elimination) {
                s32 pad_entry = mem_s32(A_SLOT_PAD_IN + 4 * i);
                file = (s8)mem_u8((i < 2 ? 0x80151EA0 : 0x80151EA8) + (u32)pad_entry) + 964;
                pal = mem_s16(0x80151E78 + ((u32)pad_entry << 2));
            } else if (i < 2) {
                file = (s8)mem_u8(0x80151EA0 + (u32)mem_s32(A_SLOT_PAD_IN + 4 * i)) + 964;
                pal = 945;
            } else {
                file = (s8)mem_u8(0x80151EA8 + (u32)mem_s32(A_SLOT_PAD_IN + 4 * i)) + 964;
                pal = 949;
            }
        } else {
            file = 970;
            pal = 961;
        }
        u32 texture = A_PANEL_PAIRS + 8 * i;
        tex_pair_load(texture, (s16)file, (s16)pal);
        hud_sprite_bind(A_FRAME_SPRITES + 52 * i, texture);
        hud_screen_node(A_FRAME_NODES + 220 * i);
        hud_sprite_alloc(A_BAR_SPRITES + 52 * i, 1);
        hud_screen_node(A_BAR_NODES + 220 * i);
        hud_screen_node(A_BADGE_NODES + 220 * i);
        hud_sprite_alloc(A_BADGE_SPECIAL_ALT_SPRITES + 52 * i, 0);
        hud_sprite_bind(A_BADGE_SPECIAL_ALT_SPRITES + 52 * i, A_BADGE_SPECIAL_ALT_PAIR);
        hud_sprite_alloc(A_BADGE_SPECIAL_SPRITES + 52 * i, 0);
        hud_sprite_bind(A_BADGE_SPECIAL_SPRITES + 52 * i, A_BADGE_SPECIAL_PAIR);
        hud_sprite_alloc(A_BADGE_EMPTY_SPRITES + 52 * i, 0);
        hud_sprite_bind(A_BADGE_EMPTY_SPRITES + 52 * i, A_BADGE_EMPTY_PAIR);
        u32 mark_sprite = A_MARK_SPRITES + 52 * i;
        if (!(g_match_rules & match_rules::PointRule)) {
            hud_sprite_alloc(mark_sprite, 1);
            hud_screen_node(A_MARK_NODES + 220 * i);
            if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0)
                hud_sprite_bind(mark_sprite, A_HUD_ICON_PAIRS);
        } else {
            hud_sprite_alloc(mark_sprite, 1);
            hud_screen_node(A_MARK_NODES + 220 * i);
            if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0)
                hud_sprite_bind(mark_sprite, A_MARK_PAIRS_SLOT0);  // ? entry 0 of the 0x8015C768 table for every slot
        }
    }
    hud_slots_layout();
    hud_layout_init();
    mem_w16(A_TLUT_GREYSCALE, saved_greyscale);
}

// N64 0x80128A8C: resets the count-out count: hides the count-out digits, clears the count-out clock
// (0x8015DBBC: minutes, seconds, frames) and sets g_countout_left (0x80175120) to the start value
// for the count-out option (0x800A4050) from the table 0x80153780.
void countout_restart() {
    hud_countout_hide();
    s32 zero_clock[3];
    clock_init(zero_clock, 0, 0);
    for (s32 i = 0; i < 3; i++)
        mem_w32(A_COUNTOUT_CLOCK + 4u * (u32)i, (u32)zero_clock[i]);
    mem_w32(A_COUNTOUT_LEFT, (u32)(s32)mem_s8(A_COUNTOUT_COUNTS + (u32)(s32)mem_s8(A_COUNTOUT_OPTION)));  // g_countout_left
}

// N64 0x80128AD8: the count-out count, once a frame.
// - Only with the count-out option on (0x800A4050), without g_match_rules 0x04 and with no pin under
//   way (0x8015DBA8 == -1); returns 0 otherwise.
// - With no legal man (role_flags 0x08) of the match outside the ring (place_action_flags 0x20) the count is
//   reset (as countout_restart).
// - Otherwise, unless match_play_stopped, the count-out clock 0x8015DBBC ticks at 30 frames a
//   second and each time its seconds reach the pace (2 while 6 or more counts are left, 3 for 3-5,
//   4 below 3) one count goes off g_countout_left, the clock is cleared and the HUD shows the counts
//   made.
// - When no counts are left: match_result(0x10000), with the bell when it returns 1; returns its
//   result.
s32 countout_tick() {
    if (mem_s8(A_COUNTOUT_OPTION) == countout::Off)  // the count-out option
        return 0;
    if (g_match_rules & match_rules::InRingOnly)
        return 0;
    if (mem_s32(A_PIN_SLOT) != -1)  // a pin under way (No Mercy's A_PIN_SLOT)
        return 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // not in the match
            continue;
        if (!(w->place_action_flags & place_action_flags::OnFloor))  // in the ring
            continue;
        if (w->role_flags & role_flags::Legal)  // a legal man outside
            break;
    }
    if (i == 4) {
        // Nobody to count: the count starts again (countout_restart inline).
        hud_countout_hide();
        s32 zero_clock[3];
        clock_init(zero_clock, 0, 0);
        for (s32 k = 0; k < 3; k++)
            mem_w32(A_COUNTOUT_CLOCK + 4u * (u32)k, (u32)zero_clock[k]);
        mem_w32(A_COUNTOUT_LEFT, (u32)(s32)mem_s8(A_COUNTOUT_COUNTS + (u32)(s32)mem_s8(A_COUNTOUT_OPTION)));  // g_countout_left
        return 0;
    }
    if (match_play_stopped())  // No Mercy's match_play_stopped
        return 0;
    if (mem_s32(A_COUNTOUT_LEFT) != 0) {  // g_countout_left
        s32 count_clock[3];
        for (s32 k = 0; k < 3; k++)
            count_clock[k] = mem_s32(A_COUNTOUT_CLOCK + 4u * (u32)k);
        clock_tick(count_clock, 30);
        for (s32 k = 0; k < 3; k++)
            mem_w32(A_COUNTOUT_CLOCK + 4u * (u32)k, (u32)count_clock[k]);
        s32 left = mem_s32(A_COUNTOUT_LEFT);
        s32 pace;
        if (left < 3)
            pace = 4;
        else
            pace = (left < 6) ? 3 : 2;  // (-(left < 6) & 3) | 2
        if (mem_s32(0x8015DBC0) != pace)  // the clock's seconds
            return 0;
        mem_w32(A_COUNTOUT_LEFT, (u32)(mem_s32(A_COUNTOUT_LEFT) - 1));
        s32 zero_clock[3];
        clock_init(zero_clock, 0, 0);
        for (s32 k = 0; k < 3; k++)
            mem_w32(A_COUNTOUT_CLOCK + 4u * (u32)k, (u32)zero_clock[k]);
        // The counts made: the start value less the counts left.
        hud_countout_number((s16)((s32)(s8)mem_u8(A_COUNTOUT_COUNTS + (u32)(s32)mem_s8(A_COUNTOUT_OPTION)) -
                                  mem_s32(A_COUNTOUT_LEFT)));
        if (mem_s32(A_COUNTOUT_LEFT) != 0)
            return 0;
    }
    s32 result = match_result(result_cause::CountOut);
    if (result != 1)
        return result;
    host_sfx(1);  // the bell
    return result;
}

// N64 0x8012C1CC: does nothing.
void match_fall_recorded_nop() {
}

// N64 0x80141E2C: clears the words at 0x80174EF4 and 0x8016BE58.
void match_buffers_reset() {
    mem_w32(A_FRAME_BITS, 0);  // ? a flag word (replay_new_frame reads its bit 17)
    mem_w32(0x8016BE58, 0);  // ?
}

// N64 0x80142BCC: bit 17 of the word at 0x80174EF4 (set or cleared by match_frame_extras once a frame after its
// object loop; cleared by match_buffers_reset).
s32 replay_new_frame() {
    return (s32)((mem_u32(A_FRAME_BITS) >> 17) & 1);
}
}  // namespace vpw2
