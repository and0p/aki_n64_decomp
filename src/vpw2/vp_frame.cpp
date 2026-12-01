// vp_frame.cpp: see README.md. Ported by difference from src/nomercy/nm_frame.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800FA2FC: clears the slot's match statistics: its u16 entry in each of the three tables of
// four at 0x8009C1A8, 0x8009C1B0 and 0x8009C1B8.
// No Mercy: stats_clear (0x800EC940). No Mercy's tables hold 4 u16 per slot (8 bytes a slot, the
// tables 0x20 apart) and clears all four; here each table is one u16 per slot (the tables 8 bytes
// apart) and one entry per table is cleared.
void stats_clear(s32 slot) {
    mem_w16(0x8009C1A8 + 2u * (u32)slot, 0);
    mem_w16(0x8009C1B0 + 2u * (u32)slot, 0);
    mem_w16(0x8009C1B8 + 2u * (u32)slot, 0);
}

// N64 0x800FA3BC: at a match start, measures one of the 17 kinds of move a call for the slot (the
// kind counter 0x801524FC, the move by kind in 0x801524D8) with the wrestler stood in the ring
// centre, and records its reach and frame count (f32 + u16, 8 bytes a kind, 120 bytes a slot at
// 0x80174F40); kind 11 averages moves 256-264; kinds 12 / 13 take the move's step length; kinds
// below 15 pose the animation frame by frame and measure the distance to a joint's point; kinds 15
// and up flag the move (0x02000000) unless its animation ends in place 2. Returns 1 after the last.
// No Mercy: move_metrics_measure (0x800ECA54). The whole flags5c word is set to 8 during the
// measurement and to 0 after (No Mercy: location 1 / 0); the kind's entry is not cleared first (No
// Mercy clears it for every kind; here only kind 11 clears its entry); the posing call is
// func_80011CFC(slot, anim_id, frame, &pos, 0, 0) where No Mercy calls model_pose_in_place(w, 0, 0);
// the distance is func_8013F880(&pos, &p, 0) (No Mercy dist_to); kinds 12 / 13 and the posed kinds
// re-read the kind counter for the entry's address after the calls; the move flag table is 32 bytes
// a move and 17536 a slot at 0x800A4ADC (No Mercy 36 / 19728 at 0x800AA090 + 32); the closing
// animation is 6807 (No Mercy 11744). Table and global addresses differ throughout.
s32 move_metrics_measure(s32 slot) {
    Wrestler *w = &g_wrestlers[slot];
    s32 kind = mem_s32(0x801524FC);  // the kind being measured (No Mercy 0x8014513C)
    mem_w16(0x8009B184, 0);          // No Mercy's 0x8009EDD4 (animation sounds off)
    w->flags5c = 8;                  // the whole word: in the ring
    w->pos.x = 0.0f;
    w->pos.z = 0.0f;
    w->facing = 0;
    s32 move = mem_s16(0x801524D8 + 2u * (u32)kind);
    if (kind == 11) {
        // Moves 256-264: the average frame count and step length of those with an animation.
        u32 e = 0x80174F98 + 120u * (u32)slot;  // the slot's entry for kind 11 (0x80174F40 + 0x58)
        mem_w16(e + 4, 0);
        mem_w32(e, 0);
        s32 n = 0;
        for (s32 m = 256; m < 265; m++) {
            wrestler_start_move(w, slot, m);
            if (wf<s16>(w, 0x2EA) == 0)  // the move's animation (No Mercy's move_anim)
                continue;
            wrestler_set_anim(w, anim_style(w, 0), 0);
            mem_w16(e + 4, (u16)(mem_u16(e + 4) + w->anim_player[8]));
            f64 v = (f64)mem_s16(w->move + 2);
            f32 stride = mem_f32(0x80154520 + 4u * (u32)(s32)mem_s8(w->attrs + 20));
            n++;
            mem_wf32(e, (f32)((f64)mem_f32(e) + (v + v) * (f64)stride));
        }
        if (n) {
            s32 frames = mem_s16(e + 4) / n;
            mem_wf32(e, mem_f32(e) / (f32)n);
            mem_w16(e + 4, (u16)frames);
        }
    } else if ((u32)(kind - 12) < 2) {
        // Kinds 12 / 13: the move's frame count and twice its step length, scaled by the stride.
        wrestler_start_move(w, slot, move);
        wrestler_set_anim(w, anim_style(w, 0), 0);
        u32 e = 0x80174F40 + 8u * (u32)(15 * slot + mem_s32(0x801524FC));
        mem_w16(e + 4, w->anim_player[8]);
        f64 v = (f64)mem_s16(w->move + 2);
        f32 stride = mem_f32(0x80154520 + 4u * (u32)(s32)mem_s8(w->attrs + 20));
        mem_wf32(e, (f32)((v + v) * (f64)stride));
    } else if (kind >= 15) {
        // Kinds 15 and up: flag the move unless its animation ends in place 2.
        wrestler_start_move(w, slot, move);
        wrestler_set_anim(w, anim_style(w, 1), 0);
        if (w->anim_player[6] != 2) {
            u32 m = 0x800A4ADC + 17536u * (u32)slot + 32u * (u32)move;
            mem_w32(m, mem_u32(m) | 0x2000000);
        }
    } else {
        // Kinds 0-10 and 14 (14 plays `move` as an animation id): pose every frame of the
        // animation in place, then measure the ground distance to the move's joint point.
        s32 anim = move;
        if (kind < 14) {
            wrestler_start_move(w, slot, move);
            anim = anim_style(w, 0);
        }
        wrestler_set_anim(w, anim, 0);
        for (s32 i = 0; i < (s32)w->anim_player[8]; i++)
            func_80011CFC((s16)slot, w->anim_id, (s16)i, &w->pos, 0, 0);
        // The joint point: 12 bytes at 0x8009D674 + 2480 x slot + 124 x the move's joint (+0x0D).
        u32 pt = 0x8009D674 + 2480u * (u32)slot + 124u * (u32)(s32)mem_s8(w->move + 13);
        Vec3 p;
        p.x = mem_f32(pt);
        p.z = mem_f32(pt + 8);
        p.y = mem_f32(pt + 4);
        f32 d = func_8013F880(&w->pos, &p, nullptr);
        u32 e = 0x80174F40 + 8u * (u32)(15 * slot + mem_s32(0x801524FC));
        mem_wf32(e, d);
        mem_w16(e + 4, w->anim_player[8]);
    }
    w->flags5c = 0;
    wrestler_set_anim(w, 6807, 0);
    mem_w16(0x8009B184, 1);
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
    wf<s32>(w, 0x2F4) = 0;  // the history index (No Mercy's damage_hist_pos)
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
        wf<s32>(w, 0x2F4) = wf<s32>(w, 0x2F4) + 1;
        if (wf<s32>(w, 0x2F4) >= 30)
            wf<s32>(w, 0x2F4) = 0;
        mem_w8(w->damage_history + 2u * (u32)wf<s32>(w, 0x2F4), 0);
        mem_w8(w->damage_history + 2u * (u32)wf<s32>(w, 0x2F4) + 1, 0);
    }
}

// N64 0x8012875C: the referee's pin count. With a pin under way (slot in 0x8015DBA8) and the
// pinned wrestler still flags8a 0x400, one count each 30 frames (60 under g_match_rules 0x80000),
// shown on the HUD with the count's sound below 50 health; three gives end_flags 0x08. When the pin
// breaks the count is hidden, a near fall (two counts and at least 20 frames, 45 under rule 0x80000,
// into the third) gets its message and two sounds below 50 health, and the count is reset. With no
// pin under way, the first wrestler in the match with flags8a 0x400 starts one, but only while the
// count-out count is at its start value.
// No Mercy: referee_count_tick (0x801163C4). No match type 0x80000 branch (No Mercy keeps the count
// going, or hides it, without counting); the count rate is 30 or 60 frames by rule 0x80000 (No Mercy
// always 30); the near-fall threshold is 20 or 45 frames by rule 0x80000 (No Mercy 20) and is tested
// after hud_count_hide (No Mercy before); the near-fall sounds are 48 and 226 (No Mercy 73 and -1);
// the reset is inline (no pin_count_reset call); a new pin is looked for only when the count-out
// count 0x80175120 equals its start value from 0x80153780 (No Mercy: match type 0x80000 or the
// count-out byte without bit 2), and only among slots in the match (+0x18 != -1).
void referee_count_tick() {
    s32 slot = mem_s32(0x8015DBA8);  // the pinned wrestler, -1 none (No Mercy's A_PIN_SLOT)
    if (slot == -1) {
        // g_countout_left against the start value for the count-out option (0x800A4050).
        if (mem_s32(0x80175120) != mem_s8(0x80153780 + (u32)(s32)mem_s8(0x800A4050)))
            return;
        for (s32 i = 0; i < 4; i++) {
            if (wf<s16>(&g_wrestlers[i], 0x18) == -1)  // the slot is empty (No Mercy's roster_id)
                continue;
            if (g_wrestlers[i].flags8a & 0x400) {
                mem_w32(0x8015DBA8, (u32)i);
                return;
            }
        }
        return;
    }
    if ((u32)slot >= 4)
        VP_UNPORTED("pin slot outside 0..3");  // the original does not check
    if (g_wrestlers[slot].flags8a & 0x400) {
        // The count goes on: the slot's (counts, frames) clock at 0x80175A78 + 12 x slot.
        u32 counts = 0x80175A78 + 12u * (u32)slot;
        s32 c[3];
        for (s32 i = 0; i < 3; i++)
            c[i] = mem_s32(counts + 4u * (u32)i);
        clock_tick(c, (g_match_rules & 0x80000) ? 60 : 30);
        for (s32 i = 0; i < 3; i++)
            mem_w32(counts + 4u * (u32)i, (u32)c[i]);
        s32 now = mem_s32(0x80175A7C + 12u * (u32)mem_s32(0x8015DBA8));
        if (mem_s32(0x8015DBA4) == now)  // the count shown (No Mercy's A_PIN_SHOWN)
            return;
        mem_w32(0x8015DBA4, (u32)now);
        hud_count_show((s16)now);
        slot = mem_s32(0x8015DBA8);
        if (g_wrestlers[slot].health < 50)
            host_sfx_slot((s16)slot, mem_s16(0x801537DA + 2u * (u32)mem_s32(0x8015DBA4)));
        if (mem_s32(0x8015DBA4) != 3)
            return;
        // Three: the fall, and the count is reset.
        slot = mem_s32(0x8015DBA8);
        mem_w32(0x8015DBA4, 0);
        mem_w32(0x8015DBA8, (u32)-1);
        g_wrestlers[slot].end_flags |= 8;
        s32 z[3];
        match_flags_clear(z, 0, 0);
        for (s32 i = 0; i < 3; i++)
            mem_w32(0x80175A78 + 12u * (u32)slot + 4u * (u32)i, (u32)z[i]);
        return;
    }
    // The pin is broken.
    hud_count_hide();
    slot = mem_s32(0x8015DBA8);
    u32 counts = 0x80175A78 + 12u * (u32)slot;
    if (mem_s32(counts + 4) == 2) {
        s32 near = (g_match_rules & 0x80000) ? 45 : 20;
        if (mem_s32(counts + 8) >= near) {
            func_800EF898();  // the near-fall message (No Mercy's hud_near_fall_message)
            if (g_wrestlers[mem_s32(0x8015DBA8)].health < 50) {
                host_sfx_slot((s16)mem_s32(0x8015DBA8), 48);
                host_sfx_slot(mem_s16(0x8015DBAA), 226);  // the low half of 0x8015DBA8: the slot
            }
        }
    }
    slot = mem_s32(0x8015DBA8);
    mem_w32(0x8015DBA8, (u32)-1);
    mem_w32(0x8015DBA4, 0);
    s32 z[3];
    match_flags_clear(z, 0, 0);
    for (s32 i = 0; i < 3; i++)
        mem_w32(0x80175A78 + 12u * (u32)slot + 4u * (u32)i, (u32)z[i]);
}

// N64 0x80128CD4: the match clock (g_match_minutes 0x80175AAC: minutes, seconds, frames, 30 frames
// a second) and a second clock at 0x8016C138, then the time limit. Returns non-zero when the frame
// ends play.
// Under g_match_rules 0x10000 the clocks stop while the flag byte 0x80175791 has bit 0x04; the limit
// is option 0x800A1B91 in the table 0x80153784; at the limit a match type 0x8000 sets flag 0x10 and
// returns 1; otherwise it sets flag 0x04, waits (returns 0) while slot 0 or 1 is in state 49 at step
// 4 or later (unless rule 0x20000) or has end_flags 0x40, then either rings the bell and returns
// match_result(0x4000) when the s32 0x80174EFC has reached the value for option 0x8009FDC4 in
// 0x80153790, or sets flag 0x08, rings the bell and returns 1.
// Otherwise: each minute from 10 with run-ins on (rule 0x200) it rolls chance_check(500) (250 once,
// under match type 0x1000, marking 0x80175848 bit 0x100) to arm both run-ins (0x80175848 | 0x30); the
// limit is option 0x8009C1C0 in the table 0x80153770; at the limit type 0x8000 sets flag 0x10 and
// returns 1, any other the bell and match_result(0x4000).
// With no limit the match clock is held at 1000 minutes, the second clock wraps at 60 minutes, and
// the HUD shows the second clock.
// No Mercy: match_clock_tick (0x80116AC4). The whole g_match_rules 0x10000 path (clock pause flag
// 0x04, the wait on states 49 / end_flags 0x40, the 0x80174EFC test, flag 0x08) is new; there is no
// countdown display (No Mercy counts down under rule 0x80000) and the HUD shows the match clock
// before the limit test; the limit's end flag is under match type 0x8000 (No Mercy 0x2000000); the
// result code is 0x4000 with one argument (No Mercy match_result(0x8000, 0)); the halved chance is
// under match type 0x1000 with bit 0x100 (No Mercy type 0x400000, bit 0x400); the no-limit hold is
// 1000 minutes (No Mercy 10000) and the HUD there draws the second clock.
s32 match_clock_tick() {
    const u32 kRunClock = 0x8016C138;    // the second clock (No Mercy's g_run_clock)
    const u32 kMatchClock = 0x80175AAC;  // g_match_minutes, seconds, frames (No Mercy's g_match_clock)
    const u32 kFlags = 0x80175791;       // match flag byte (No Mercy's g_match_flags[1])
    s32 c[3];
    if (g_match_rules & 0x10000) {
        if (!(mem_u8(kFlags) & 4)) {
            for (s32 i = 0; i < 3; i++)
                c[i] = mem_s32(kRunClock + 4u * (u32)i);
            clock_tick(c, 30);
            for (s32 i = 0; i < 3; i++)
                mem_w32(kRunClock + 4u * (u32)i, (u32)c[i]);
            for (s32 i = 0; i < 3; i++)
                c[i] = mem_s32(kMatchClock + 4u * (u32)i);
            s32 sec = clock_tick(c, 30);
            for (s32 i = 0; i < 3; i++)
                mem_w32(kMatchClock + 4u * (u32)i, (u32)c[i]);
            if (sec)
                damage_history_tick();
        }
        if (mem_s8(0x800A1B91) == 0)
            goto no_limit;
        hud_clock_draw(mem_s16(kMatchClock + 6), mem_s16(kMatchClock + 2));  // seconds, minutes
        if (mem_s32(kMatchClock) != mem_s8(0x80153784 + (u32)(s32)mem_s8(0x800A1B91)))
            return 0;
        if (g_match_type & 0x8000)
            goto flag_end;
        mem_w8(kFlags, (u8)(mem_u8(kFlags) | 4));  // stops the clocks
        if (!(g_match_rules & 0x20000)) {
            if (g_wrestlers[0].state == 49 && g_wrestlers[0].state_step >= 4)
                return 0;
            if (g_wrestlers[1].state == 49 && g_wrestlers[1].state_step >= 4)
                return 0;
        }
        if (g_wrestlers[0].end_flags & 0x40)
            return 0;
        if (g_wrestlers[1].end_flags & 0x40)
            return 0;
        // ? 0x80174EFC against the value for option 0x8009FDC4 (table 0x80153790): not understood.
        if (mem_s32(0x80174EFC) == mem_s8(0x80153790 + (u32)(s32)mem_s8(0x8009FDC4)))
            goto decide;
        mem_w8(kFlags, (u8)(mem_u8(kFlags) | 8));
        host_sfx(1);
        return 1;
    }
    for (s32 i = 0; i < 3; i++)
        c[i] = mem_s32(kRunClock + 4u * (u32)i);
    clock_tick(c, 30);
    for (s32 i = 0; i < 3; i++)
        mem_w32(kRunClock + 4u * (u32)i, (u32)c[i]);
    {
        for (s32 i = 0; i < 3; i++)
            c[i] = mem_s32(kMatchClock + 4u * (u32)i);
        s32 sec = clock_tick(c, 30);
        for (s32 i = 0; i < 3; i++)
            mem_w32(kMatchClock + 4u * (u32)i, (u32)c[i]);
        if (sec) {
            damage_history_tick();
            if ((g_match_rules & 0x200) && mem_s32(kMatchClock) >= 10) {
                s32 chance = 500;
                bool roll = true;
                if (g_match_type & 0x1000) {
                    u16 f = mem_u16(0x80175848);  // run-in flags (No Mercy's A_RUNIN_FLAGS)
                    if (f & 0x100) {
                        roll = false;
                    } else {
                        mem_w16(0x80175848, (u16)(f | 0x100));
                        chance = 250;
                    }
                }
                if (roll && chance_check(chance))
                    mem_w16(0x80175848, (u16)(mem_u16(0x80175848) | 0x30));
            }
        }
    }
    if (mem_s8(0x8009C1C0) != 0) {
        hud_clock_draw(mem_s16(kMatchClock + 6), mem_s16(kMatchClock + 2));  // seconds, minutes
        if (mem_s32(kMatchClock) != mem_s8(0x80153770 + (u32)(s32)mem_s8(0x8009C1C0)))
            return 0;
        if (g_match_type & 0x8000)
            goto flag_end;
        goto decide;
    }
no_limit:
    if (mem_s32(kMatchClock) == 1000) {
        match_flags_clear(c, 1000, 0);
        for (s32 i = 0; i < 3; i++)
            mem_w32(kMatchClock + 4u * (u32)i, (u32)c[i]);
    }
    if (mem_s32(kRunClock) == 60) {
        match_flags_clear(c, 0, 0);
        for (s32 i = 0; i < 3; i++)
            mem_w32(kRunClock + 4u * (u32)i, (u32)c[i]);
    }
    hud_clock_draw(mem_s16(kRunClock + 6), mem_s16(kRunClock + 2));  // seconds, minutes
    return 0;
flag_end:
    mem_w8(kFlags, (u8)(mem_u8(kFlags) | 0x10));
    return 1;
decide:
    host_sfx(1);  // the bell
    return match_result(0x4000);
}

// N64 0x8012901C: acts on fall cause `cause` (an end_flags bit) when some wrestler has it; returns
// 1 when it did. Cause to result code: 0x08 pin 0x2000, 0x40 0x8000, 0x20 0x1000, 0x10 0x10000,
// 0x100 0x400, 0x200 0x800000. 0x400 (cause 0x100): the first slot with the flag clears it and is
// recorded as the winner alone (match_record_fall, 0x100400). 0x10000 (cause 0x10): waits until
// every legal man (flags_e9 0x08) still in the fall is settled, tallies (result_stats_record) and
// records each flagged wrestler's fall against its pair_other, then tag_partner_takes_over for the
// last one decides whether match_result(0x10000) runs (the bell when it returns 1). The rest: each
// flagged loser keeps its end_flags at +0x64 and loses the bit; tag_partner_takes_over decides
// whether the fall ends the match (match_record_fall with 0x100000, match_end_start, 1) or is only
// recorded.
// No Mercy: match_end (0x80116CDC). Result codes differ (No Mercy 0x08 0x4000, 0x40 0x10000, 0x20
// 0x2000, 0x10 0x80000, 0x100 0x800, 0x200 0x800000 handled by match_result; 0x400 DQ, 0x800 ladder,
// 0x1000 cage are not here); the "ends the match" bit is 0x100000 (No Mercy 0x400); no guest-referee
// branch (cause 0x200 takes the common path); no falls-counted (rule 0x80000) path, no DQ victim and
// no cage exception to match_end_start; the over-the-top path has no "slot 0 decides at once" case
// and calls match_result with one argument; the legal-man bit is flags_e9 0x08 (No Mercy 0x10) and
// "outside" is flags5c 0x20 (No Mercy !(location & 3)); end_flags are saved at +0x64 (No Mercy +0x90).
s32 match_end(u32 cause) {
    u32 code;
    switch (cause & 0xFFFF) {
    case 0x08: code = 0x2000; break;
    case 0x40: code = 0x8000; break;
    case 0x20: code = 0x1000; break;
    case 0x10: code = 0x10000; break;
    case 0x100: code = 0x400; break;
    case 0x200: code = 0x800000; break;
    default:
        // ? the original leaves the code register (s3) as the caller had it; match_tick only passes
        // the six causes above.
        VP_UNPORTED("match_end: cause with no result code");
    }
    if (code == 0x400) {
        for (s32 i = 0; i < 4; i++) {
            u16 f = g_wrestlers[i].end_flags;
            if (!(cause & f))
                continue;
            g_wrestlers[i].end_flags = f & (u16)~cause;
            s32 rec[5] = {i, -1, -1, -1, -1};
            match_record_fall(rec, rec + 2, code | 0x100000, 0);
            return 1;
        }
        return 0;
    }
    if (code == 0x10000) {
        s32 i = 0;
        for (; i < 4; i++) {
            if (cause & g_wrestlers[i].end_flags)
                break;
        }
        if (i >= 4)
            return 0;
        // Every legal man still in the fall must be settled: one inside must not be on its way out
        // (its animation's end place, anim_player[6], 2); one outside (flags5c 0x20) must be just
        // out (flags_f1 0x01), entering (state 167) or flagged itself (end_flags 0x10).
        for (s32 t = 0; t < 4; t++) {
            const Wrestler *w = &g_wrestlers[t];
            if (!(w->flags_e9 & 8))
                continue;
            u16 f = w->end_flags;
            if (f & 1)
                continue;
            if (w->flags5c & 0x20) {
                if (w->flags_f1 & 1)
                    continue;
                if (w->state == 167)
                    continue;
                if (f & 0x10)
                    continue;
                return 0;
            }
            if (w->anim_player[6] == 2)
                return 0;
        }
        for (s32 t = 0; t < 4; t++) {
            if (!(cause & g_wrestlers[t].end_flags))
                continue;
            s32 rec[5] = {g_wrestlers[t].pair_other, -1, t, -1, -1};
            result_stats_record(rec, rec + 2, code);
        }
        s32 last = -1;
        for (s32 t = 0; t < 4; t++) {
            Wrestler *w = &g_wrestlers[t];
            u16 f = w->end_flags;
            if (!(cause & f))
                continue;
            wf<u16>(w, 0x64) = f;  // the end_flags before the fall (No Mercy's saved_end_flags)
            w->end_flags = w->end_flags & (u16)~cause;
            s32 rec[5] = {w->pair_other, -1, t, -1, -1};
            match_record_fall(rec, rec + 2, code, 0);
            last = t;
        }
        if (last == -1)
            return 0;
        if (!tag_partner_takes_over(last))
            return 0;
        s32 r = match_result(0x10000);
        if (r != 1)
            return r;
        host_sfx(1);  // the bell
        return r;
    }
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        u16 f = w->end_flags;
        if (!(cause & f))
            continue;
        wf<u16>(w, 0x64) = f;  // the end_flags before the fall (No Mercy's saved_end_flags)
        w->end_flags = w->end_flags & (u16)~cause;
        s32 rec[5] = {w->pair_other, -1, i, -1, -1};
        if (tag_partner_takes_over(i)) {
            match_record_fall(rec, rec + 2, code | 0x100000, 1);
            match_end_start(rec[0], rec[2], code);
            return 1;
        }
        match_record_fall(rec, rec + 2, code, 1);
    }
    return 0;
}

// N64 0x80129428: marks `slot` out (end_flags 0x01) and says whether its fall ends the match: 1 in
// the 0x10300 match types; 0 outside match type 0x400; with type 0x40000, 0 unless at least three
// slots and this one have flags_f1 0x04, then 1 when fewer than two slots are still in (not out, or
// out but flags_f1 0x01, or entering, state 167); otherwise 0 while entrants are left (0x8015DBB8 <
// 0x8015DBB4), else 1 when fewer than two are not out.
// No Mercy: tag_partner_takes_over (0x8011723C). The type masks are 0x10300 / 0x400 / 0x40000 (No
// Mercy 0x3B000 / 0x4000 / 0x4000000); no "slot 0 loses" case (No Mercy returns 1 for slot 0 under
// rule 0x100000 or type 0x400000); the entering state is 167 and the entrant counters are at
// 0x8015DBB8 / 0x8015DBB4.
s32 tag_partner_takes_over(s32 slot) {
    if ((u32)slot >= 4)
        VP_UNPORTED("slot outside 0..3");  // the original does not check
    g_wrestlers[slot].end_flags |= 1;
    if (g_match_type & 0x10300)
        return 1;
    if (!(g_match_type & 0x400))
        return 0;
    if (g_match_type & 0x40000) {
        s32 last = 0;
        for (s32 i = 0; i < 4; i++)
            last += (g_wrestlers[i].flags_f1 & 4) != 0;
        if (last < 3)
            return 0;
        s32 in = 0;
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *w = &g_wrestlers[i];
            if (!(w->end_flags & 1))
                in++;
            else if (w->flags_f1 & 1)
                in++;
            else if (w->state == 167)
                in++;
        }
        if (!(g_wrestlers[slot].flags_f1 & 4))
            return 0;
        return in < 2 ? 1 : 0;
    }
    if (mem_s32(0x8015DBB8) < mem_s32(0x8015DBB4))  // the next entrant, the entrant count
        return 0;
    s32 in = 0;
    for (s32 i = 0; i < 4; i++)
        in += (g_wrestlers[i].end_flags & 1) == 0;
    return in < 2 ? 1 : 0;
}

// N64 0x801295E0: decides the result of a count-out / over the top (0x10000) or a time limit
// (0x4000) and records it (match_record_fall). Returns 1 when a result was recorded that ends the
// decision, 0 when play goes on. Lists of up to four slots, -1 ended: A and B (the two sides) and
// `none` (always empty). Each legal man in play (slot not empty, flags_e9 0x08) is counted:
// - types 0x10400: inside to A, outside (flags5c 0x20) to B; an outside wrestler just out of the
//   fall (flags_f1 0x01) or entering (state 167) stops it (returns 0); under type 0x10000 also the
//   healthiest slot (ties to the higher statistic 0x8009C1A8) and the least healthy;
// - type 0x100: the first slot is side A, the second B, with health, statistic and whether outside;
// - type 0x200: by the side mask in 0x8015379C (by slot) against the match type, summed.
// Count-out (0x10000): types 0x10000 / 0x400: nobody inside a draw (0x110800), one inside wins
// (0x110000), more inside only the outside ones lose (0x10000, returns 0); type 0x100: equal numbers
// outside a draw (0x120800), else the side with fewer outside wins (0x110000); type 0x200: both
// sides with someone outside a draw (0x120800), else the side with nobody outside wins. Time limit
// (0x4000): a draw (0x104800) under type 0x400, or without type 0x800 and rule 0x4000; else, with
// rule 0x10000 and the byte 0x800B5D15 set, the higher of slot 0's and 1's s32 +0x30C wins
// (0x104400); else (type 0x10000: the healthiest against the least healthy) the healthier side wins
// (0x104400), equal health the higher statistic, equal again chance_check(500).
// No Mercy: match_result (0x80117438). One argument (No Mercy's `arg` is gone: an outside wrestler
// just out or entering always stops the count); no guest-referee (0x800000) branch; codes 0x10000 /
// 0x4000 (No Mercy 0x80000 / 0x8000) and the recorded codes 0x110800 / 0x110000 / 0x120800 /
// 0x104800 / 0x104400 (No Mercy 0x81400 / 0x80400 / 0x101400 / 0x9400 / 0x8C00); type masks
// 0x10400 / 0x10000 / 0x100 / 0x200 (No Mercy 0xC000 / 0x8000 / 0x1000 / 0x22000); no falls lists
// (result_falls, rule 0x80000 sorting) at all; the time limit's decision is gated by type 0x800 or
// rule 0x4000 (No Mercy type 0x200000 / rule 0x80000) and has the new +0x30C comparison; legal man
// flags_e9 0x08 (No Mercy 0x10); outside is flags5c 0x20; the statistic is the u16 table 0x8009C1A8
// read directly (No Mercy result_stat()).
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
    s32 na = 0, nb = 0;          // types 0x10400: inside / outside; others: outside per side
    s32 health_a = 0, health_b = 0;
    unsigned long long stat_a = 0, stat_b = 0;  // a 64-bit sum in the original
    s32 max_health = g_wrestlers[0].health, min_health = g_wrestlers[1].health;
    s32 max_slot = 0, min_slot = 1;
    s32 best_stat = 0;
    s32 fill_a = 0, fill_b = 0;  // the type 0x200 lists' fill
    u32 type = g_match_type;
    for (s32 t = 0; t < 4; t++) {
        Wrestler *w = &g_wrestlers[t];
        if (wf<s16>(w, 0x18) == -1)  // the slot is empty (No Mercy's roster_id)
            continue;
        if (!(w->flags_e9 & 8))
            continue;
        u32 stat = 0x8009C1A8 + 2u * (u32)t;  // the slot's statistic (u16)
        if (type & 0x10400) {
            if (w->flags5c & 0x20) {
                if (w->flags_f1 & 1)
                    return 0;
                if (w->state == 167)
                    return 0;
                B[nb++] = t;
            } else {
                A[na++] = t;
            }
            if (type & 0x10000) {
                if (w->health == max_health && best_stat < (s32)mem_u16(stat)) {
                    best_stat = mem_u16(stat);
                    max_slot = t;
                }
                if (max_health < w->health) {
                    max_health = w->health;
                    max_slot = t;
                }
                if (w->health < min_health) {
                    min_health = w->health;
                    min_slot = t;
                }
            }
        }
        if (type & 0x100) {
            if (A[0] == -1) {
                A[0] = t;
                health_a = w->health;
                stat_a = mem_u16(stat);
                na += (w->flags5c & 0x20) != 0;
            } else {
                B[0] = t;
                health_b = w->health;
                stat_b = mem_u16(stat);
                nb += (w->flags5c & 0x20) != 0;
            }
        }
        if (type & 0x200) {
            if (type & mem_u32(0x8015379C + 4u * (u32)t)) {
                A[fill_a++] = t;
                health_a += w->health;
                na += (w->flags5c & 0x20) != 0;
                stat_a += mem_u16(stat);
            } else {
                B[fill_b++] = t;
                health_b += w->health;
                nb += (w->flags5c & 0x20) != 0;
                stat_b += mem_u16(stat);
            }
        }
    }

    if (code == 0x10000) {
        type = g_match_type;
        if ((type & code) || (type & 0x400)) {
            if (na == 0) {
                match_record_fall(none, none, 0x110800, 0);
                return 1;
            }
            if (na == 1) {
                match_record_fall(A, B, 0x110000, 0);
                return 1;
            }
            match_record_fall(none, B, code, 0);
            return 0;
        }
        if (type & 0x100) {
            if (na == nb)
                match_record_fall(none, none, 0x120800, 1);
            else if (na < nb)
                match_record_fall(A, B, 0x110000, 1);
            else
                match_record_fall(B, A, 0x110000, 1);
            return 1;
        }
        if (type & 0x200) {
            if (na != 0 && nb != 0) {
                match_record_fall(none, none, 0x120800, 1);
                return 1;
            }
            if (na == 0)
                match_record_fall(A, B, 0x110000, 1);
            if (nb != 0)
                return 1;
            match_record_fall(B, A, 0x110000, 1);
            return 1;
        }
        return 1;
    }
    if (code != 0x4000)
        return 1;

    // The time limit.
    type = g_match_type;
    if ((type & 0x400) || (!(type & 0x800) && !(g_match_rules & 0x4000))) {
        match_record_fall(none, none, 0x104800, 1);  // a draw
        return 1;
    }
    if ((g_match_rules & 0x10000) && mem_s8(0x800B5D15) != 0) {
        // ? slot 0's and slot 1's s32 at +0x30C decide when they differ (not understood).
        s32 a = wf<s32>(&g_wrestlers[0], 0x30C);
        s32 b = wf<s32>(&g_wrestlers[1], 0x30C);
        if (a != b) {
            if (b < a)
                match_record_fall(A, B, code | 0x100400, 1);
            else
                match_record_fall(B, A, code | 0x100400, 1);
            return 1;
        }
    }
    if (g_match_type & 0x10000) {
        // The healthiest against the least healthy.
        A[1] = -1;
        B[1] = -1;
        A[0] = max_slot;
        B[0] = min_slot;
        health_a = g_wrestlers[max_slot].health;
        stat_a = mem_u16(0x8009C1A8 + 2u * (u32)max_slot);
        stat_b = mem_u16(0x8009C1A8 + 2u * (u32)min_slot);
        health_b = g_wrestlers[min_slot].health;
    }
    code |= 0x100400;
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

// N64 0x80129C74: resets a wrestler for a match (mode 0), a run-in (mode 1) or mode 2: spirit 50,
// its ids, all timers and flags; under rule 0x10000 the +0x30C value from the table 0x801537E4;
// health and the five regions from the slot's 8-byte record at 0x800980A8 (mode 0) or 255 / 50
// (mode 1); then, except in mode 2, the attribute and 0x80175150 block pointers, the tag health,
// the AI and the stats; always the damage history, regeneration, spirit and hit flash.
// No Mercy: wrestler_reset (0x80114DBC). The third argument has three values here (No Mercy a
// run-in flag): mode 2 skips +0x30C (under rule 0x10000) / +0x310 / bonus_flags, the attrs / +0x248
// pointers, the tag health, ai_state_init and stats_clear; modes other than 0 and 1 clear state and
// state_step. New: +0x30C (s32, rule 0x10000 table or -1), +0x310 and bonus_flags cleared only
// outside mode 2, attrs set here (0x8009C3B0 + 60 x slot) and +0x248 (0x80175150 + 400 x slot). Not
// written here: No Mercy's dq_victim, tko_count, flags8e; bonus_flags moved under the mode test; the
// byte +0x72 is cleared (No Mercy's flags80 is the flags5c word here). The weakest region is copied
// without No Mercy's < 4 check; a run-in keeps flags_e9 & 0x1C (No Mercy 0x38).
void wrestler_reset(s32 slot, s32 roster, s32 mode) {
    if ((u32)slot >= 4)
        VP_UNPORTED("wrestler_reset slot outside g_wrestlers");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    w->spirit = 50;
    w->slot = (s16)slot;
    wf<s16>(w, 0x18) = (s16)roster;  // roster_id (No Mercy +0xA0)
    w->hits_taken = 0;
    w->fall_chance = 0;
    wf<u8>(w, 0x7A) = 0;    // down_hit_kind (No Mercy +0xE5)
    wf<s16>(w, 0x80) = 0;   // down_hit_count (No Mercy +0xCA)
    w->escape = 0;
    w->rebound_count = 0;
    w->run_counter = -1;
    w->pair_other = 0;
    w->slot_d = 0;
    w->pair_slot = -1;
    wf<s32>(w, 0x2C0) = -1;  // pair_slot2 (No Mercy +0x34)
    w->runner_slot = -1;
    w->tag_state = 0;
    wf<s16>(w, 0x36) = 0;   // pin_count (No Mercy +0xBA)
    w->finisher_heat = 0;
    w->move_link = -1;
    w->frame_flags = 0;
    w->flags_ee = 0;
    w->flags_ef = 0;
    w->flags_f0 = 0;
    w->end_flags = 0;
    wf<u8>(w, 0x72) = 0;
    w->flags5c = 0;
    w->flags88 = 0;
    w->idle_flags = 0;
    w->flags8a = 0;
    w->flags8c = 0;
    w->pos.y = 90.0f;
    if ((g_match_rules & 0x10000) && mem_s8(0x800B5D15) != 0) {
        if (mode != 2)
            wf<s32>(w, 0x30C) = mem_s16(0x801537E4 + 2u * (u32)(s32)mem_s8(0x800B5D15));
    } else {
        wf<s32>(w, 0x30C) = -1;  // written in mode 2 too
    }
    if (mode != 2) {
        wf<s32>(w, 0x310) = 0;
        w->bonus_flags = 0;
    }
    if (mode == 0) {
        // A match: health and the regions from the slot's record (8 bytes: health, the regions
        // in the order 1, 4, 2, 3, 5, the bonus bits, the weakest region).
        u32 r = 0x800980A8 + 8u * (u32)slot;
        w->state = 0;
        w->state_step = 0;
        wf<s16>(w, 0x28) = (s16)mem_u8(r);  // health_max (No Mercy +0xAC)
        w->health = (s16)mem_u8(r);
        wf<f32>(w, 0x2A4) = (f32)(s32)mem_u8(r + 1);  // region[0..4] (No Mercy +0x2C4)
        wf<f32>(w, 0x2A8) = (f32)(s32)mem_u8(r + 4);
        wf<f32>(w, 0x2AC) = (f32)(s32)mem_u8(r + 2);
        wf<f32>(w, 0x2B0) = (f32)(s32)mem_u8(r + 3);
        wf<f32>(w, 0x2B4) = (f32)(s32)mem_u8(r + 5);
        w->weakest_region = mem_u8(r + 7);  // no range check here
    } else if (mode == 1) {
        // A run-in: full health, every region at 50.
        u8 e9 = w->flags_e9;
        wf<s16>(w, 0x28) = 255;
        w->health = 255;
        w->weakest_region = 0;
        wf<f32>(w, 0x2A4) = 50.0f;
        wf<f32>(w, 0x2A8) = 50.0f;
        wf<f32>(w, 0x2AC) = 50.0f;
        wf<f32>(w, 0x2B0) = 50.0f;
        wf<f32>(w, 0x2B4) = 50.0f;
        w->flags_e9 = e9 & 0x1C;
    } else {
        w->state = 0;
        w->state_step = 0;
    }
    if (mode != 2) {
        u16 h = (u16)w->health;
        w->attrs = 0x8009C3B0 + 60u * (u32)slot;  // the slot's attribute record
        wf<u32>(w, 0x248) = 0x80175150 + 400u * (u32)slot;  // ? a 400-byte block per slot
        wf<s16>(w, 0x96) = (s16)h;  // tag_health (No Mercy +0xDE)
        ai_state_init(slot);
        stats_clear(slot);
    }
    damage_history_init(w);
    health_regen(w, 0);
    spirit_update(w, 0);
    hit_flash(w, 0);
}

// N64 0x80129F5C: places the wrestlers when a match starts: each reset and measured, its flags_e9
// roles from the match type tables (0x801537F0 -> 0x04, 0x8015379C -> 0x10) and bonus bits from its
// record, its start spot, opponent and partner by the match type (0x100, 0x10400, 0x200), the pin
// count reset; then its facing (the ring-zone table on the apron, else toward the opponent), the
// run-ins held back (type 0x100), the elimination set-up (type 0x400), random health and spirit
// (type 0x8000), the controller order and the elimination tallies.
// No Mercy: match_init_wrestlers (0x80115000). No area-change branch (No Mercy's match flag 0x02
// door placement) at all. Per slot: roster ids at 0x80175124; two role tables (No Mercy three:
// no manager bit); new bonus_flags 0x01 / 0x02 from bits 0x02 / 0x01 of the record byte
// 0x800980AE + 8 x slot. Start spots come from f32 tables (8 bytes a slot) here instead of
// wrestler_start_place / s16 tables; flags5c gets 0x08 (in the ring), 0x10 (apron) or 0x20
// (outside) where No Mercy sets location. Type masks and flags_e9 bits all differ (see the json);
// no manager / referee (No Mercy flags_e9 0x04) branches; the type 0x200 block has a handicap case
// (slot 2 with slot 3 empty) where No Mercy tests type 0x20000. Facing is set for every wrestler
// not on the apron (No Mercy skips flags_e9 0x04). Run-ins: no run_in_e8 or 0x8016B650 bits.
// The pin count reset is inline. The pad fix-up for type 0x100 is unconditional on 0x80000 /
// 0x400000.
void match_init_wrestlers() {
    const u32 pads = 0x80175B58;  // u32[4]: the controller per slot (No Mercy 0x8016B9D0)
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        wrestler_reset(i, mem_s16(0x80175124 + 2u * (u32)i), 0);
        while (!move_metrics_measure(i)) {
        }
        if (g_match_type & mem_u32(0x801537F0 + 4u * (u32)i))
            w->flags_e9 |= 4;
        if (g_match_type & mem_u32(0x8015379C + 4u * (u32)i))
            w->flags_e9 |= 0x10;
        if (mem_u8(0x800980AE + 8u * (u32)i) & 2)
            w->bonus_flags |= 1;
        if (mem_u8(0x800980AE + 8u * (u32)i) & 1)
            w->bonus_flags |= 2;
        if (g_match_type & 0x100) {
            u8 e9 = w->flags_e9;
            if (e9 & 2) {
                // Held back outside, far down the aisle.
                w->pos.x = 0.0f;
                w->pos.y = 0.0f;
                w->opponent = (i & 1) ^ 1;
                w->partner = i & 1;
                w->flags5c |= 0x20;
                w->pos.z = 1496.0f;
            } else if (e9 & 1) {
                // Outside, at the spot from 0x801538A0.
                w->flags5c |= 0x20;
                w->pos.x = mem_f32(0x801538A0 + 8u * (u32)i);
                f32 z = mem_f32(0x801538A4 + 8u * (u32)i);
                w->pos.y = 0.0f;
                w->opponent = i & 1;
                w->partner = i & 1;
                w->pos.z = z;
            } else {
                // In the ring, at the spot from 0x80153800.
                w->flags_e9 = e9 | 8;
                w->flags5c |= 8;
                w->pos.x = mem_f32(0x80153800 + 8u * (u32)i);
                f32 z = mem_f32(0x80153804 + 8u * (u32)i);
                w->opponent = i ^ 1;
                w->partner = i | 2;
                w->pos.z = z;
            }
        }
        if (g_match_type & 0x10400) {
            w->flags_e9 |= 8;
            w->flags5c |= 8;
            w->pos.x = mem_f32(0x80153820 + 8u * (u32)i);
            w->pos.z = mem_f32(0x80153824 + 8u * (u32)i);
            w->opponent = (g_match_type & 0x400) ? (i ^ 3) : (s32)mem_s8(0x801538C0 + (u32)i);
            w->partner = i;
        }
        if (g_match_type & 0x200) {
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
                if (g_match_rules & 0x40) {
                    w->pos.x = mem_f32(0x80153840 + 8u * (u32)i);
                    w->pos.z = mem_f32(0x80153844 + 8u * (u32)i);
                } else if (i & 1) {
                    w->flags5c |= 0x10;  // on the apron
                    w->pos.x = mem_f32(0x80153880 + 8u * (u32)i);
                    w->pos.z = mem_f32(0x80153884 + 8u * (u32)i);
                } else {
                    w->pos.x = mem_f32(0x80153860 + 8u * (u32)i);
                    w->pos.z = mem_f32(0x80153864 + 8u * (u32)i);
                }
            }
            if (g_match_rules & 0x40) {
                w->opponent = i ^ 2;
                w->flags_e9 |= 8;
                w->flags5c |= 8;
                if (i == 1 && mem_s16(0x8017512A) == -1)
                    w->opponent = 2;
            } else {
                if (!(i & 1)) {
                    w->flags_e9 |= 8;
                    w->flags5c |= 8;
                }
                w->opponent = (i & 2) ^ 2;
            }
            if (g_match_rules & 0x40) {
                if ((i & 1) && mem_s32(pads + 4u * (u32)i) == mem_s32(pads + 4u * (u32)(i ^ 1)))
                    w->flags_e9 |= 4;
            } else if (!(w->flags_e9 & 8) &&
                       mem_s32(pads + 4u * (u32)i) == mem_s32(pads + 4u * (u32)(i ^ 1))) {
                w->flags_e9 |= 4;
            }
        }
        // The pin count reset (No Mercy's pin_count_reset): shown 0, slot -1, the slot's counts.
        mem_w32(0x8015DBA4, 0);
        mem_w32(0x8015DBA8, (u32)-1);
        s32 z[3];
        for (s32 k = 0; k < 3; k++)
            z[k] = mem_s32(0x80175A78 + 12u * (u32)i + 4u * (u32)k);
        match_flags_clear(z, 0, 0);
        for (s32 k = 0; k < 3; k++)
            mem_w32(0x80175A78 + 12u * (u32)i + 4u * (u32)k, (u32)z[k]);
    }
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->flags5c & 0x10) {
            // On the apron: the facing for its ring zone.
            w->facing = mem_s32(0x80153C20 + 4u * (u32)ring_zone_of(&w->pos));
        } else {
            if ((u32)w->opponent >= 4)
                VP_UNPORTED("match_init_wrestlers opponent outside g_wrestlers");  // the original does not check
            Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
            func_8013F880(&w->pos, &g_wrestlers[w->opponent].pos, &rel);
            s32 angle;
            std::memcpy(&angle, &rel.w, 4);
            w->facing = angle;
        }
    }
    if (g_match_type & 0x100) {
        // The wrestlers held back (flags_e9 0x02) in slots 2 / 3 become their side's run-in.
        for (s32 i = 2; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (!(w->flags_e9 & 2))
                continue;
            s32 t = i & 1;
            wf<s16>(&g_wrestlers[t], 0x90) = wf<s16>(w, 0x18);  // ally_id (No Mercy +0xD8) = roster_id
            wf<s16>(w, 0x18) = -1;
            g_wrestlers[t].partner = t;
            wrestler_model_visible((s16)i, 0);
        }
    }
    if (g_match_type & 0x400) {
        if (g_match_type & 0x40000) {
            for (s32 i = 0; i < 4; i++)
                if (mem_u8(0x8009B0D0 + (u32)i) == 1)
                    g_wrestlers[i].flags_f1 |= 4;
        } else {
            u32 n = mem_u32(0x8003ED44);
            mem_w32(0x8015DBB8, 4);  // the next entrant (No Mercy 0x80159214)
            mem_w32(0x8015DBB4, n);  // the entrant count (No Mercy 0x80159210)
        }
    }
    if (g_match_type & 0x8000) {
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->flags_e9 & 8) {
                s16 h = (s16)(rand_pool_next() & 0xFF);
                w->health = h;
                wf<s16>(w, 0x28) = h;  // health_max
                w->spirit = (s16)(rand_pool_next() % 90 + 5);
            }
        }
    }
    if (g_match_type & 0x10400) {
        s32 most = 0;
        for (s32 i = 0; i < 4; i++) {
            s32 v = mem_s32(pads + 4u * (u32)i);
            if (v != 0 && most < v)
                most = v;
        }
        s32 next = most + 1;
        for (s32 i = 0; i < 4; i++) {
            s32 v = mem_s32(pads + 4u * (u32)i) - 1;
            mem_w32(pads + 4u * (u32)i, (u32)v);
            if (v < 0) {
                mem_w32(pads + 4u * (u32)i, (u32)(next - 1));
                next++;
            }
        }
    } else {
        for (s32 i = 0; i < 4; i++) {
            s32 v = mem_s32(pads + 4u * (u32)i) - 1;
            mem_w32(pads + 4u * (u32)i, (u32)v);
            if (v < 0)
                mem_w32(pads + 4u * (u32)i, 0);
        }
        if (g_match_type & 0x100) {
            mem_w32(pads + 8, 2);
            mem_w32(pads + 12, 3);
        }
    }
    if (g_match_type & 0x400) {
        // The elimination tallies (28 bytes a slot at 0x8009FCE0; No Mercy 0x800A3DC0).
        u32 r = 0x8009FCE0;
        for (s32 i = 0; i < 4; i++, r += 28) {
            if (g_wrestlers[i].flags_e9 & 4) {
                mem_w8(r, 0);
                mem_w8(r + 1, 1);
            } else {
                mem_w8(r, 1);
                mem_w8(r + 1, 0);
            }
            for (u32 k = 2; k < 24; k++)
                mem_w8(r + k, 0);
            mem_w32(r + 24, (u32)wf<u8>(&g_wrestlers[i], 0x7D));  // team_member (No Mercy +0xF8)
        }
    }
}

// N64 0x8012B1F8: records a fall: the tallies (record_stats), the fall record (12 bytes at
// 0x800A3148 by the fall count 0x800A33E4: the rule-0x10000 round, minutes, seconds, the losing
// move, the cause word), the cause word 0x8009D5DC (code; 0x8000 with code 0x800000; 0x100 / 0x200
// by the first winner's flags_e9 0x10 in type 0x200; the winners' bits from 0x801537AC and the
// losers' from 0x801537B4; 0x400000 / 0x200000 for slots 0 / 1 with flags_f1 0x08 in type 0x100),
// end_flags 0x04 on the winners and 0x01 on the losers, the health gap, the result record on code
// 0x100000, the fall count and the HUD message.
// No Mercy: match_record_fall (0x80118A20). No per-loser fall times; the fall record gains a first
// s16 (s32 0x80174EFC under rule 0x10000, else 0) and the move is stored by the fall count; the
// move test is code 0x3000 (No Mercy 0x6000); new 0x8000 for code 0x800000; the team bit is ORed
// into the cause (No Mercy rewrites it from code) by flags_e9 0x10 under type 0x200 (No Mercy 0x20
// under 0x22000); only two winners are read (No Mercy three); a loser gets flags_e9 0x04 under type
// 0xC00 (No Mercy 0x08 under 0x204000), no battle-royal entrant masks, flags_e9 0x08 cleared when
// not eliminated (No Mercy 0x10); the type 0x100 bits go into the cause word, before the cause is
// stored (No Mercy result flags 1 / 2 under 0x1000, after); an empty nullsub_9 call; the result
// record (code 0x100000, No Mercy 0x400) has no DQ copies, entrant index or arena, writes the
// round byte 0x8009C1A0 and ORs the bonus bits into the cause word. All addresses differ.
void match_record_fall(const s32 *winners, const s32 *losers, u32 code, s32 record_stats) {
    if (record_stats)
        result_stats_record(winners, losers, code);
    const u32 kCause = 0x8009D5DC;  // the fall's cause word (No Mercy 0x800A10EC)
    const u32 kFalls = 0x800A33E4;  // s16: falls recorded (No Mercy 0x800A8784)
    s32 minutes = mem_s32(0x80175AAC);  // g_match_minutes
    s32 seconds = mem_s32(0x80175AB0);
    mem_w16(kFalls, 0);
    mem_w16(0x800A314A, (u16)minutes);
    mem_w16(0x800A314C, (u16)seconds);
    if (g_match_rules & 0x10000)
        mem_w16(0x800A3148, (u16)mem_s32(0x80174EFC));
    else
        mem_w16(0x800A3148, 0);
    u16 mv;
    s32 l0 = losers[0];
    if (l0 != -1 && (code & 0x3000)) {
        if ((u32)l0 >= 4)
            VP_UNPORTED("match_record_fall loser outside g_wrestlers");  // the original does not check
        mv = (u16)g_wrestlers[l0].move_link;  // the move that ended a pin / submission
    } else {
        mv = 0xFFFF;
    }
    mem_w16(0x800A314E + 12u * (u32)(s32)mem_s16(kFalls), mv);
    s32 w0 = winners[0];
    mem_w32(kCause, code);
    mem_w32(0x80174EF8, (u32)w0);  // the fall's first winner (No Mercy 0x80162A84)
    if (code & 0x800000)
        mem_w32(kCause, code | 0x8000);
    if (g_match_type & 0x200) {
        if (winners[0] != -1 && losers[0] != -1) {
            if ((u32)winners[0] >= 4)
                VP_UNPORTED("match_record_fall winner outside g_wrestlers");  // the original does not check
            if (g_wrestlers[winners[0]].flags_e9 & 0x10)
                mem_w32(kCause, mem_u32(kCause) | 0x100);
            else
                mem_w32(kCause, mem_u32(kCause) | 0x200);
        }
    }
    for (s32 i = 0; i < 4; i++)
        g_wrestlers[i].end_flags &= 0xFFFB;
    s32 n_win = 0, sum_win = 0;
    const s32 *p = winners;
    for (s32 k = 0; k < 2; k++) {
        if (*p == -1)
            continue;
        if ((u32)*p >= 4)
            VP_UNPORTED("match_record_fall winner outside g_wrestlers");  // the original does not check
        mem_w32(kCause, mem_u32(kCause) | mem_u16(0x801537AC + 2u * (u32)*p));
        g_wrestlers[*p].end_flags |= 4;
        n_win++;
        sum_win += g_wrestlers[*p].health;
        p++;
    }
    if (n_win)
        sum_win /= n_win;
    s32 n_lose = 0, sum_lose = 0;
    p = losers;
    for (s32 k = 0; k < 3; k++) {
        if (*p == -1)
            continue;
        if ((u32)*p >= 4)
            VP_UNPORTED("match_record_fall loser outside g_wrestlers");  // the original does not check
        mem_w32(kCause, mem_u32(kCause) | mem_u16(0x801537B4 + 2u * (u32)*p));
        g_wrestlers[*p].end_flags |= 1;
        if ((g_match_type & 0xC00) == 0xC00)
            g_wrestlers[*p].flags_e9 |= 4;
        if (elimination_record(*p))
            g_wrestlers[*p].flags_f1 |= 1;
        else
            g_wrestlers[*p].flags_e9 &= 0xF7;
        n_lose++;
        sum_lose += g_wrestlers[*p].health;
        p++;
    }
    if (n_lose)
        sum_lose /= n_lose;
    if (g_match_type & 0x100) {
        if (g_wrestlers[0].flags_f1 & 8)
            mem_w32(kCause, mem_u32(kCause) | 0x400000);
        if (g_wrestlers[1].flags_f1 & 8)
            mem_w32(kCause, mem_u32(kCause) | 0x200000);
    }
    mem_w32(0x800A3150 + 12u * (u32)(s32)mem_s16(kFalls), mem_u32(kCause));
    nullsub_9();  // ? an empty function; a0 holds the cause word at the call
    // The health gap: the winners' average minus the losers', floored at 0, x 100 / 255.
    s32 gap = sum_win - sum_lose;
    mem_w32(0x8015DBAC, (u32)gap);  // No Mercy 0x80159208
    if (gap < 0)
        mem_w32(0x8015DBAC, 0);
    mem_w32(0x8015DBAC, (u32)(s32)((f64)mem_s32(0x8015DBAC) * 0.39215686274509803));
    if (code & 0x100000) {
        // The fall ends the match: the result record at 0x8009C1A0.
        if (g_match_rules & 0x10000)
            mem_w8(0x8009C1A0, (u8)mem_s32(0x80174EFC));
        else
            mem_w8(0x8009C1A0, 0);
        mem_w8(0x8009C1A2, (u8)mem_s32(0x80175AAC));
        mem_w8(0x8009C1A3, (u8)mem_s32(0x80175AB0));
        for (s32 k = 0; k < 4; k++) {
            Wrestler *w = &g_wrestlers[k];
            if (wf<s16>(w, 0x18) == -1)  // roster_id: nobody in the slot
                continue;
            mem_w8(0x8009C1A4 + (u32)k, (u8)w->health);
            if (w->bonus_flags & 2)
                mem_w32(kCause, mem_u32(kCause) | mem_u32(0x801538C4 + 4u * (u32)k));
        }
    }
    u32 cause = mem_u32(kCause);
    mem_w16(kFalls, (u16)(mem_u16(kFalls) + 1));
    hud_result_message(cause);
}

// N64 0x8012B8C8: the per-wrestler tallies of a fall (0x8009FCE0, 28 bytes a slot, for the results
// screen) in elimination matches (type 0x400); nothing otherwise. Returns -1. Two columns by
// flags_e9 0x04 (A) or not (B): a winner still in gets a win (+0x02 / +0x16); then, by the result,
// the number of losers is added to its pins (code 0x2000: +0x10 / +0x0C), submissions (0x1000:
// +0x11 / +0x0D), count-outs (0x8000: +0x12 / +0x0E) or over-the-top eliminations (0x10000:
// +0x13 / +0x0F, and +0x15 / +0x14 when the winner is out too); a winner still in counts each loser
// by slot (+0x08.. / +0x04.. + slot); each loser gets a loss (+0x03 / +0x17).
// No Mercy: result_stats_record (0x80119328). Same structure and record offsets; the type is 0x400
// (No Mercy 0x4000), the column bit flags_e9 0x04 (No Mercy 0x08), the codes 0x2000 / 0x1000 /
// 0x8000 / 0x10000 (No Mercy 0x4000 / 0x2000 / 0x10000 / 0x80000), the record 0x8009FCE0 (No Mercy
// 0x800A3DC0). The losers are counted before the type test (no effect).
s32 result_stats_record(const s32 *winners, const s32 *losers, u32 code) {
    s32 nl = 0;
    while (losers[nl] != -1)
        nl++;
    if (!(g_match_type & 0x400))
        return -1;
    auto bump = [](u32 a, s32 n) { mem_w8(a, (u8)(mem_u8(a) + n)); };
    for (const s32 *wp = winners; *wp != -1; wp++) {
        s32 ws = *wp;
        if ((u32)ws >= 4)
            VP_UNPORTED("result_stats_record winner outside g_wrestlers");  // the original does not check
        const Wrestler *w = &g_wrestlers[ws];
        u32 t = 0x8009FCE0 + 28u * (u32)ws;
        if (!(w->end_flags & 1))
            bump(t + ((w->flags_e9 & 4) ? 0x02 : 0x16), 1);
        if (code & 0x2000) {
            bump(t + ((w->flags_e9 & 4) ? 0x10 : 0x0C), nl);
        } else if (code & 0x1000) {
            bump(t + ((w->flags_e9 & 4) ? 0x11 : 0x0D), nl);
        } else if (code & 0x8000) {
            bump(t + ((w->flags_e9 & 4) ? 0x12 : 0x0E), nl);
        } else if (code & 0x10000) {
            bool a = (w->flags_e9 & 4) != 0;
            bump(t + (a ? 0x13 : 0x0F), nl);
            if (w->end_flags & 1)
                bump(t + (a ? 0x15 : 0x14), nl);
        }
        if (w->end_flags & 1)
            continue;
        u32 col = (w->flags_e9 & 4) ? 0x08u : 0x04u;
        for (const s32 *lp = losers; *lp != -1; lp++) {
            if ((u32)*lp < 4)
                bump(t + col + (u32)*lp, 1);
        }
    }
    for (const s32 *lp = losers; *lp != -1; lp++) {
        if ((u32)*lp >= 4)
            VP_UNPORTED("result_stats_record loser outside g_wrestlers");  // the original does not check
        const Wrestler *l = &g_wrestlers[*lp];
        bump(0x8009FCE0 + 28u * (u32)*lp + ((l->flags_e9 & 4) ? 0x03 : 0x17), 1);
    }
    return -1;
}

// N64 0x8012C008: after a fall: 1 when another wrestler takes the loser's place. Only in match
// type 0x400: with type 0x40000 the team's next member (team_member +0x7D + 1 below team_size
// +0x7E; flags_f1 0x04 on the last one), else the next entrant (0x8015DBB8 below the entrant count
// 0x8015DBB4, which then counts on; the name word 0x8009B0C0[slot] from 0x800A44A8). Either way
// the ally id +0x90 comes from 0x800B5CC0, the record 0x8009FCF8 + 28 x slot gets the index and
// flags_f1 gets 0x01. Otherwise team_member and +0x90 clear and 0.
// No Mercy: elimination_record (0x801199F0). Type masks 0x400 / 0x40000 (No Mercy 0x4000 /
// 0x4000000); no "slot 0 has lost under rule 0x100000 or type 0x400000" case; no run_in_e8 field
// (No Mercy's third cleared / loaded field is gone); the team path, when the team is used up,
// clears team_member and +0x90 (No Mercy returns 0 leaving them); both success paths set flags_f1
// 0x01 (No Mercy does not); the entrant path writes the record word too (as No Mercy) but the team
// path's flags_f1 0x04 test is on the new member (as No Mercy).
s32 elimination_record(s32 slot) {
    if ((u32)slot >= 4)
        VP_UNPORTED("slot outside 0..3");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    u32 type = g_match_type;
    if (type & 0x400) {
        if (type & 0x40000) {
            // the next member of the slot's team
            s32 next = wf<u8>(w, 0x7D) + 1;     // No Mercy's team_member
            s32 size = wf<u8>(w, 0x7E);         // No Mercy's team_size
            if (next < size) {
                if (next == size - 1)
                    w->flags_f1 |= 4;           // the team's last member
                wf<u8>(w, 0x7D) = (u8)next;
                wf<u16>(w, 0x90) = mem_u16(0x800B5CC0 + 2 * next);  // No Mercy's ally_id
                mem_w32(0x8009FCF8 + 28 * slot, (u32)next);
                w->flags_f1 |= 1;
                return 1;
            }
        } else {
            // the next entrant of the list
            s32 e = mem_s32(0x8015DBB8);
            if (e < mem_s32(0x8015DBB4)) {
                wf<u8>(w, 0x7D) = (u8)e;
                e = mem_s32(0x8015DBB8);
                wf<u16>(w, 0x90) = mem_u16(0x800B5CC0 + 2 * e);
                u8 name = mem_u8(0x800A44A8 + e);
                mem_w32(0x8015DBB8, (u32)(e + 1));
                mem_w16(0x8009B0C0 + 2 * slot, name);  // the slot's name word (No Mercy's 0x8009ED10)
                mem_w32(0x8009FCF8 + 28 * slot, (u32)e);
                w->flags_f1 |= 1;
                return 1;
            }
        }
    }
    wf<u8>(w, 0x7D) = 0;
    wf<u16>(w, 0x90) = 0;
    return 0;
}

// N64 0x8012C1D4: after a fall: the slots whose bits are in the cause word 0x8009D5DC (winners by
// the table 0x801537AC, losers by 0x801537B4); -1 without a winner or with three or more; else the
// first winner, or the first loser when the winner has flags_e9 0x04 and the loser not. In match
// type 0x200 the first winner's partner (slot ^ 1) gets end_flags 0x04.
// No Mercy: match_events (0x80119C28). Winners are capped below 3 (No Mercy below 4); the
// winner / loser test is flags_e9 0x04 (No Mercy 0x08); the partner mark is under type 0x200 (No
// Mercy 0x22000) and is unconditional (No Mercy skips it when the winner or the partner has
// flags_e9 0x04); the cause word and tables are at 0x8009D5DC / 0x801537AC / 0x801537B4. The two
// lists are one stack area here: the winner list has two words and the loser list starts on its
// third, so the loser list's initialisation overwrites winners 3 and 4 (never read).
s32 match_events() {
    s32 st[6];  // sp+0: winners [0..1], losers from [2] (st[5] is never initialised)
    s32 nw = 0;
    u32 cause = mem_u32(0x8009D5DC);  // No Mercy's A_RESULT_CAUSE
    st[0] = -1;
    st[1] = -1;
    s32 *p = st;
    for (s32 i = 0; i < 4; i++) {
        if (cause & mem_u16(0x801537AC + 2 * i)) {
            *p++ = i;
            nw++;
        }
    }
    cause = mem_u32(0x8009D5DC);
    p = st;
    st[2] = -1;
    st[3] = -1;
    st[4] = -1;
    for (s32 i = 0; i < 4; i++) {
        if (cause & mem_u16(0x801537B4 + 2 * i))
            *(p++ + 2) = i;
    }
    if (nw == 0)
        return -1;
    if (nw < 0)
        return -1;
    if (nw >= 3)
        return -1;
    s32 slot = st[0];
    if (g_wrestlers[slot].flags_e9 & 4) {
        s32 l = st[2];
        if ((u32)l >= 4)
            VP_UNPORTED("match_events: no loser listed (slot -1)");  // the original does not check
        if (!(g_wrestlers[l].flags_e9 & 4))
            slot = l;
    }
    if (!(g_match_type & 0x200))
        return slot;
    g_wrestlers[st[0] ^ 1].end_flags |= 4;
    return slot;
}

// N64 0x80130EC8: brings a run-in into empty slot `slot` (roster +0x18 == -1, flags_e9 0x02) for
// its side (slot & 1), unless the match is over (0x80175791 bit 0x40): when the side's run-in bit
// (0x80153910[side]) is set in the run-in flags 0x80175848 and the side's wrestler is standing
// (state 1) or in state 0x34. Clears both run-in bits (0x30), takes the side wrestler's ally id
// (+0x90) as the roster, sets flags_f1 0x08 on the side wrestler and starts state 167 at step 10.
// No Mercy: run_in_try (0x8011D5D0). One argument: the side is slot & 1 (No Mercy passes it); no
// any_wrestler_flag8c_8000() check; no condition word (0x800AA07C / 0x800AA078: any time, clock,
// arena) at all, instead the side's wrestler must be in state 1 or 0x34; both run-in bits are
// cleared (No Mercy clears only the side's); the state is 167 at step 10 (No Mercy's RunIn at 13).
s32 run_in_try(s32 slot) {
    if (mem_u8(0x80175791) & 0x40)  // the match is over (No Mercy's g_match_flags[1])
        return 0;
    if ((u32)slot >= 4)
        VP_UNPORTED("slot outside 0..3");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    if (wf<s16>(w, 0x18) != -1)  // the slot is taken (No Mercy's roster_id)
        return 0;
    if (!(w->flags_e9 & 2))
        return 0;
    s32 side = slot & 1;
    u16 flags = mem_u16(0x80175848);  // run-in flags (No Mercy's A_RUNIN_FLAGS)
    if (!(mem_u16(0x80153910 + 2 * side) & flags))  // the side's run-in is not armed
        return 0;
    Wrestler *s = &g_wrestlers[side];
    if (!((s->state == 1) | (s->state == 0x34)))  // standing, or state 0x34
        return 0;
    u16 ally = wf<u16>(s, 0x90);  // No Mercy's ally_id
    mem_w16(0x80175848, (u16)(flags & 0xFFCF));
    wf<s16>(w, 0x18) = (s16)ally;
    s->flags_f1 |= 8;
    wrestler_set_state_now(w, 167);  // 0xA7: entering (No Mercy's RunIn)
    w->state_step = 10;
    return 1;
}

// N64 0x80142340: starts the end-of-match replay (not in match type 0x8000: 9999). The end-replay
// block 0x8016BE50: winner (+0), loser (+4), countdown +0xC = 9999, slow-motion step +0x24 = 3;
// frame bits 0x80174EF4 | 0x100 and, by the result code, 0x200 / 0x400 / 0x800 / 0x1000, the
// camera delay +0x10 and the replay's start frame +0x14 from the record frame +8:
// - 0x8000: 0x300; the loser's end_flags 0x80: -135, +3; else 0x400: -120, -360; else -135, -90;
// - 0x1000: 0x500; -135, + the winner's frames left + 3;
// - 0x2000: 0x900; in type 0x200: + the winner's frames left + 3 and -270 under rule 0x80000, else
//   -180; otherwise -144 under rule 0x80000, else -60, and -135;
// - 0x800000: 0x1100; -135, + the winner's frames left + 3.
// The start wraps into 0..599 (600 off when 600 or more, 600 on when negative), is copied to +0x1C
// (the replay's end frame) and returned.
// No Mercy: match_end_start (0x8013111C). Skips under type 0x8000 (No Mercy 0x2000000); the codes
// are 0x8000 / 0x1000 / 0x2000 / 0x800000 (No Mercy 0x10000 / 0x2000 / 0x4000 / 0x20000), with no
// fifth (No Mercy's 0x40000, bits 0x2100, -150, +6); code 0x8000 has a new end_flags 0x400 case
// (-120, -360); code 0x1000 / 0x800000 use delay -135 (No Mercy -135 / -60); code 0x2000 tests type
// 0x200 (No Mercy !0x2000, the branches the other way round), adds the rule 0x80000 cases (-270,
// -144) and uses -135 where No Mercy uses -150; a negative start always wraps (No Mercy wraps only
// under frame bits 0x80000, else 0). The block is at 0x8016BE50 (No Mercy 0x801593F0) and the frame
// bits at 0x80174EF4.
s32 match_end_start(s32 winner, s32 loser, u32 code) {
    const u32 E = 0x8016BE50;  // the end-replay block (No Mercy's A_END_REPLAY)
    u32 type = g_match_type;
    if (type & 0x8000)
        return 9999;
    u32 bits = mem_u32(0x80174EF4);  // the frame bits (No Mercy's g_frame_bits)
    mem_w32(E + 0xC, 9999);
    mem_w32(E + 0x0, (u32)winner);
    mem_w32(E + 0x4, (u32)loser);
    mem_w32(E + 0x24, 3);
    mem_w32(0x80174EF4, bits | 0x100);
    switch (code) {
    case 0x8000: {
        if ((u32)loser >= 4)
            VP_UNPORTED("loser outside 0..3");  // the original does not check
        u16 ef = g_wrestlers[loser].end_flags;
        mem_w32(0x80174EF4, bits | 0x300);
        if (ef & 0x80) {
            mem_w32(E + 0x10, (u32)-135);
            mem_w32(E + 0x14, (u32)(mem_s32(E + 8) + 3));
        } else if (ef & 0x400) {
            mem_w32(E + 0x10, (u32)-120);
            mem_w32(E + 0x14, (u32)(mem_s32(E + 8) - 360));
        } else {
            mem_w32(E + 0x10, (u32)-135);
            mem_w32(E + 0x14, (u32)(mem_s32(E + 8) - 90));
        }
        break;
    }
    case 0x1000: {
        if ((u32)winner >= 4)
            VP_UNPORTED("winner outside 0..3");  // the original does not check
        s32 left = g_wrestlers[winner].anim_frames_left;
        s32 rec = mem_s32(E + 8);
        mem_w32(0x80174EF4, bits | 0x500);
        mem_w32(E + 0x10, (u32)-135);
        mem_w32(E + 0x14, (u32)(rec + left + 3));
        break;
    }
    case 0x2000:
        mem_w32(0x80174EF4, bits | 0x900);
        if (type & 0x200) {
            if ((u32)winner >= 4)
                VP_UNPORTED("winner outside 0..3");  // the original does not check
            s32 left = g_wrestlers[winner].anim_frames_left;
            mem_w32(E + 0x14, (u32)(mem_s32(E + 8) + left + 3));
            if (g_match_rules & 0x80000)
                mem_w32(E + 0x10, (u32)-270);
            else
                mem_w32(E + 0x10, (u32)-180);
        } else {
            if (g_match_rules & 0x80000)
                mem_w32(E + 0x14, (u32)(mem_s32(E + 8) - 144));
            else
                mem_w32(E + 0x14, (u32)(mem_s32(E + 8) - 60));
            mem_w32(E + 0x10, (u32)-135);
        }
        break;
    case 0x800000: {
        if ((u32)winner >= 4)
            VP_UNPORTED("winner outside 0..3");  // the original does not check
        s32 left = g_wrestlers[winner].anim_frames_left;
        s32 rec = mem_s32(E + 8);
        mem_w32(0x80174EF4, bits | 0x1100);
        mem_w32(E + 0x10, (u32)-135);
        mem_w32(E + 0x14, (u32)(rec + left + 3));
        break;
    }
    default:
        break;
    }
    s32 start = mem_s32(E + 0x14);
    if (start >= 600)
        mem_w32(E + 0x14, (u32)(start - 600));
    start = mem_s32(E + 0x14);
    if (start < 0) {
        mem_w32(E + 0x14, (u32)(start + 600));
        start = mem_s32(E + 0x14);
    }
    mem_w32(E + 0x1C, (u32)start);
    return start;
}

// N64 0x8014261C: plays a recorded frame back (the 600-frame records: wrestlers at 0x8015DD50,
// 7200 bytes a slot, 12 a frame; objects at 0x80164DD0, 48 bytes a frame, 12 an object), for a
// pause's replay and the end replay. Frame bits 0x08: the rope push and the saved word +0x20 of the
// end-replay block into 0x8016C012 (else with 0x00C0 cleared). Per occupied slot: hidden when the
// recorded animation is -1, else shown, the animation loaded when the slot's bit (0x801543D4) is in
// the frame bits, and posed (position x 0.1, the recorded facing word, frame and mode from the
// flags word). Then the four objects; the slow-motion step (+0x28 against +0x24, frame bits
// 0x20000 on the step's first frame) moves the frame (+0x18) on, wrapping at 600; at the end frame
// (+0x1C) back to the start (+0x14) and the countdown (+0xC, 9999 = endless) down: frame bits
// | 0xF8 while it lasts, else frame bits and 0x8016C012 cleared. Rendering only.
// No Mercy: match_frame_extras (0x8013140C). The records are fixed arrays (No Mercy reads pointers
// at 0x801593E8 / 0x801593EC); no frame sounds (No Mercy's 0x36 / 47 / 40 / 55 by the facing
// word's top bits) and the facing word is passed whole (No Mercy keeps its low 10 bits, signed,
// times 4); the recorded +2 / +4 go to the pose's z / y (No Mercy y / z); anim_load gets the frame
// (flags & 0x3FE) as a third argument; no crowd / lights / pyro (slot 0's bits 0x2000 / 0x1000 /
// 0x800, frame bits 0x100000) at all; four objects (No Mercy seven), the holder byte passed signed
// whole (No Mercy keeps 3 bits, sign from bit 2), no ladder camera; the slow-motion bit is 0x20000
// (No Mercy 0x40000); a running countdown only ORs 0xF8 (No Mercy also clears 0x1000F8 first); a
// finished one clears all frame bits (No Mercy keeps 0x80000).
void match_frame_extras() {
    const u32 E = 0x8016BE50;     // the end-replay block (No Mercy's A_END_REPLAY)
    const u32 FB = 0x80174EF4;    // the frame bits (No Mercy's g_frame_bits)
    if (mem_u32(FB) & 8) {
        mem_w16(0x8016C012, (u16)mem_u32(E + 0x20));
        ring_rope_push(11, 0, 0.0f);  // ? the third argument is a2 = 0 (an integer register)
    } else {
        mem_w16(0x8016C012, (u16)(mem_u32(E + 0x20) & 0xFF3F));
    }
    mem_w32(FB, mem_u32(FB) & 0xFFFFFFF7);
    u32 bits_at = 0x801543D4;  // the slots' anim-load bits in the frame bits
    for (s32 i = 0; i < 4; i++, bits_at += 4) {
        Wrestler *w = &g_wrestlers[i];
        if (wf<s16>(w, 0x18) == -1)  // the slot is empty (No Mercy's roster_id)
            continue;
        u32 rec = 0x8015DD50 + 7200 * i + 12 * mem_s32(E + 0x18);
        if (mem_s16(rec + 8) == -1) {
            wrestler_model_visible(i, 0);
            continue;
        }
        wrestler_model_visible(i, 1);
        if (mem_u32(FB) & mem_u32(bits_at)) {
            rec = 0x8015DD50 + 7200 * i + 12 * mem_s32(E + 0x18);
            anim_load(i, mem_s16(rec + 8), mem_u16(rec + 10) & 0x3FE);
        }
        rec = 0x8015DD50 + 7200 * i + 12 * mem_s32(E + 0x18);
        // the pose on the stack (sp+24): a position and, right after it, the facing word, which
        // func_80011CFC reads at pos + 0xC (as a wrestler's facing follows its pos)
        struct { Vec3 pos; s32 facing; } pose;
        pose.pos.x = (f32)((f64)mem_s16(rec + 0) * 0.1);
        pose.pos.z = (f32)((f64)mem_s16(rec + 2) * 0.1);
        pose.pos.y = (f32)((f64)mem_s16(rec + 4) * 0.1);
        pose.facing = mem_s16(rec + 6);
        u16 fl = mem_u16(rec + 10);
        s32 frame = fl & 0x3FF;
        s32 mode = fl;
        if (mem_u32(FB) & mem_u32(bits_at)) {
            frame -= frame & 1;  // an even frame after a load
            mode = 0;
        } else if (mode & 0x8000) {
            mode = 2;
        } else {
            mode = (mode & 0x4000) ? 6 : 0;
        }
        rec = 0x8015DD50 + 7200 * i + 12 * mem_s32(E + 0x18);
        func_80011CFC((s16)i, mem_s16(rec + 8), (s16)frame, &pose.pos, 0, (s8)mode);
        mem_w32(FB, mem_u32(FB) & ~mem_u32(bits_at));
    }
    for (s32 i = 0; i < 4; i++) {
        u32 r = 0x80164DD0 + 48 * mem_s32(E + 0x18) + 12 * i;
        ObjectPose op;
        op.pos.x = (f32)((f64)mem_s16(r + 2) * 0.1);
        op.pos.y = (f32)((f64)mem_s16(r + 4) * 0.1);
        op.pos.z = (f32)((f64)mem_s16(r + 6) * 0.1);
        for (s32 k = 0; k < 4; k++)
            op.angle[k] = (s32)((f64)mem_s8(r + 8 + k) * 16.0);
        object_model_update((s16)i, mem_s8(r + 0), mem_s8(r + 1), &op);
    }
    if (mem_s32(E + 0x28) == 0)
        mem_w32(FB, mem_u32(FB) | 0x20000);
    else
        mem_w32(FB, mem_u32(FB) & 0xFFFDFFFF);
    s32 n = mem_s32(E + 0x28) + 1;
    mem_w32(E + 0x28, (u32)n);
    if (!(n < mem_s32(E + 0x24))) {
        mem_w32(E + 0x28, 0);
        mem_w32(E + 0x18, (u32)(mem_s32(E + 0x18) + 1));
    }
    if (mem_s32(E + 0x18) >= 600)
        mem_w32(E + 0x18, 0);
    if (mem_s32(E + 0x18) != mem_s32(E + 0x1C))
        return;
    mem_w32(E + 0x18, mem_u32(E + 0x14));
    s32 left = mem_s32(E + 0xC);
    if (left != 9999)
        mem_w32(E + 0xC, (u32)(left - 1));
    if (mem_s32(E + 0xC) > 0) {
        mem_w32(FB, mem_u32(FB) | 0xF8);
    } else {
        mem_w32(FB, 0);
        mem_w16(0x8016C012, 0);
    }
}

// N64 0x80149770: one frame on a (minutes, seconds, frames) clock; 1 when a second passed.
// No Mercy: clock_tick (0x80138E30). No difference found.
s32 clock_tick(s32 *c, s32 frames_per_second) {
    if (++c[2] < frames_per_second)
        return 0;
    c[2] = 0;
    if (++c[1] < 60)
        return 1;
    c[1] = 0;
    c[0]++;
    return 1;
}

// N64 0x801497C0: sets a three-word block: the two given words, the third cleared.
// No Mercy: match_flags_clear (0x80138E80). No difference found.
void match_flags_clear(s32 *p, s32 a, s32 b) {
    p[0] = a;
    p[1] = b;
    p[2] = 0;
}

// The compiler's f32 -> u32 conversion (cvt sequence against 2^31), inlined in match_tick; no address
// of its own. Values at or above 2^31 are converted less 2^31 and get the top bit back.
static u32 f32_to_u32_trunc(f32 f) {
    if (2147483648.0f <= f)
        return (u32)(s32)(f - 2147483648.0f) | 0x80000000u;
    return (u32)(s32)f;
}

// N64 0x80127AA0: the match's per-frame step, a switch on the phase word 0x8015DBA0 (0-9). 0: set-up
// (clocks, countout, the per-slot block 0x8016BF10, match_init_wrestlers), then 9 under match type
// 0x80000, else 1. 1: 30 frames (0x8015DB90), then the bell (0x80175790 bit 0) and message 9, or, under
// rule 0x10000 with option 0x8009FDC4 set, message 9 with the round (0x80174EFE) and phase 8. 2: play
// (match_frame_extras when 0x80174EF4 bit 1): run_in_check, wrestlers_update_all(1), referee_count_tick,
// then every end check is called and each non-zero one adds 1 to the phase. 3: match_events into
// 0x8015DB98 and the end timer 0x8015DB94 (flag 0x08 there: straight on to phase 5). 4: the end (button
// 0xD00F after 91 frames, 181 in mode 0x8000) and the results copy. 5-8: between rounds (fade in, the
// wrestlers reset to their corners at 15 frames, fade out, round + 1, 50 frames, back to phase 2).
// 9: flag 0x80 and func_8012C36C.
// No Mercy: match_tick (0x80114514). Phases 0-4 differ in their set-up, play and end details (see the
// differences list); phases 5-9 are new here; there is no objects_probe_points call; play calls all
// the end checks every frame (No Mercy stops at the first) with no 0x400 / 0x800 / 0x1000 causes.
void match_tick() {
    const u32 kPhase = 0x8015DBA0;      // the phase (No Mercy's g_match_phase)
    const u32 kWait = 0x8015DB90;       // the frame counter of phases 1 and 8 (No Mercy's 0x801591E0)
    const u32 kTimer = 0x8015DB94;      // the end / between-rounds timer (No Mercy's g_phase_timer)
    const u32 kEventSlot = 0x8015DB98;  // match_events' result (No Mercy's A_EVENT_SLOT)
    const u32 kNoResults = 0x8015DBB0;  // non-zero: no results copy (No Mercy's A_NO_RESULTS)
    const u32 kFlags0 = 0x80175790;     // match flag bytes (No Mercy's g_match_flags[0] / [1])
    const u32 kFlags1 = 0x80175791;
    const u32 kFrameBits = 0x80174EF4;  // No Mercy's g_frame_bits
    const u32 kRound = 0x80174EFC;      // s32: the round (counted from 1)
    const u32 kMatchClock = 0x80175AAC; // g_match_minutes, seconds, frames (No Mercy's g_match_clock)
    const u32 kRunClock = 0x8016C138;   // the second clock (No Mercy's g_run_clock)
    s32 c[3];
    switch (mem_u32(kPhase)) {
    case 0:
        wrestlers_update_all(0);
        mem_w16(0x800A33E4, 0);
        mem_w32(kWait, 0);
        mem_w32(kNoResults, 0);
        mem_w16(0x80175848, 0);  // the run-in bits (vp_frame: match_clock_tick arms 0x30 / 0x100)
        mem_w32(kRound, 1);
        func_80141E2C();  // clears 0x80174EF4 and 0x8016BE58
        match_flags_clear(c, 0, 0);
        for (s32 i = 0; i < 3; i++)
            mem_w32(kMatchClock + 4u * (u32)i, (u32)c[i]);
        match_flags_clear(c, 0, 0);
        for (s32 i = 0; i < 3; i++)
            mem_w32(kRunClock + 4u * (u32)i, (u32)c[i]);
        func_80128A8C();  // countout reset: hud_countout_show, its clock cleared, g_countout_left from 0x80153780
        func_80150580();  // the per-slot block 0x8016BF10 (64 bytes a slot) reset
        hud_count_hide();
        match_init_wrestlers();
        wrestlers_update_all(1);
        if (g_match_type & 0x80000) {
            mem_w32(kPhase, 9);
            return;
        }
        break;
    case 1: {
        wrestlers_update_all(1);
        s32 t = mem_s32(kWait) + 1;
        mem_w32(kWait, (u32)t);
        if (t < 31)
            return;
        if ((g_match_rules & 0x10000) && mem_s8(0x8009FDC4) != 0) {
            func_800EF698(9, mem_s16(0x80174EFE));  // message 9 with the round (the low half of 0x80174EFC)
            mem_w32(kWait, 0);
            mem_w32(kPhase, 8);
            return;
        }
        mem_w8(kFlags0, mem_u8(kFlags0) | 1);  // the bell
        func_800EF698(9, 0);
        break;
    }
    case 2:
        if (mem_u32(kFrameBits) & 2) {
            match_frame_extras();
            return;
        }
        run_in_check();
        wrestlers_update_all(1);
        referee_count_tick();
        // Every check is made; each that acts adds 1 to the phase (the phase is re-read each time).
        if (match_clock_tick())
            mem_w32(kPhase, mem_u32(kPhase) + 1);
        if (func_80128AD8())  // the countout check (No Mercy's countout_tick(2))
            mem_w32(kPhase, mem_u32(kPhase) + 1);
        if (match_end(0x08))
            mem_w32(kPhase, mem_u32(kPhase) + 1);
        if (match_end(0x40))
            mem_w32(kPhase, mem_u32(kPhase) + 1);
        if (match_end(0x20))
            mem_w32(kPhase, mem_u32(kPhase) + 1);
        if (match_end(0x10))
            mem_w32(kPhase, mem_u32(kPhase) + 1);
        if (match_end(0x100))
            mem_w32(kPhase, mem_u32(kPhase) + 1);
        if (!match_end(0x200))
            return;
        break;
    case 3: {
        s32 ev = match_events();
        u8 f = mem_u8(kFlags1);
        mem_w32(kEventSlot, (u32)ev);
        if (f & 8) {
            // Flag 0x08: the timer cleared and phase 4 skipped (the phase goes up by 2 this frame).
            mem_w32(kTimer, 0);
            mem_w32(kPhase, mem_u32(kPhase) + 1);
        } else if (f & 0x10) {
            mem_w32(kTimer, 150);
        } else {
            mem_w8(kFlags1, f | 0x40);
            mem_w32(kTimer, 0);
        }
        wrestlers_update_all(1);
        break;
    }
    case 4: {
        u8 f = mem_u8(kFlags1);
        bool extras = false;
        if (!(f & 0x10)) {
            if (f & 0x20)  // the camera word (0x8016C012) from the table 0x80153760 by the event slot
                mem_w16(0x8016C012, (u16)(mem_u32(0x80153760 + 4u * (u32)mem_s32(kEventSlot)) | 0x20));
            if (mem_u32(kFrameBits) & 2) {
                match_frame_extras();
                extras = true;
            }
        }
        if (!extras)
            wrestlers_update_all(1);
        s32 t = mem_s32(kTimer) + 1;
        mem_w32(kTimer, (u32)t);
        if (t == 90)
            match_tick_stub(mem_s16(0x8015DBAE));  // empty; passed the low half of 0x8015DBAC
        t = mem_s32(kTimer);
        if (t >= 91) {
            if (g_match_type & 0x8000) {
                if (t >= 181)
                    mem_w32(kTimer, 30000);
            } else {
                // Held at 91 until a button: with frame bit 0x100 (and not 0x02) it sets frame bit 0x01
                // and clears flag 0x20 instead of ending.
                mem_w32(kTimer, 91);
                for (s32 k = 0; k < 4; k++) {
                    if (!(mem_u16(0x8009B156 + 12u * (u32)k) & 0xD00F))  // pad k's pressed (No Mercy's g_pads)
                        continue;
                    u32 fb = mem_u32(kFrameBits);
                    if (!(fb & 2) && (fb & 0x100)) {
                        mem_w32(kFrameBits, fb | 1);
                        mem_w8(kFlags1, mem_u8(kFlags1) & 0xDF);
                    } else {
                        mem_w32(kTimer, 30000);
                    }
                }
            }
        }
        if (mem_s32(kTimer) < 30000)
            return;
        mem_w8(kFlags1, mem_u8(kFlags1) | 0x80);
        if (mem_s32(kNoResults) != 0)
            return;
        // The results copy (0x800980A8, 8 bytes a slot): health, the five region values, the bonus
        // byte, the weakest region.
        for (s32 k = 0; k < 4; k++) {
            Wrestler *w = &g_wrestlers[k];
            u32 o = 0x800980A8 + 8u * (u32)k;
            mem_w8(o + 0, (u8)w->health);
            mem_w8(o + 1, (u8)f32_to_u32_trunc(wf<f32>(w, 0x2A4)));
            mem_w8(o + 4, (u8)f32_to_u32_trunc(wf<f32>(w, 0x2A8)));
            mem_w8(o + 2, (u8)f32_to_u32_trunc(wf<f32>(w, 0x2AC)));
            mem_w8(o + 3, (u8)f32_to_u32_trunc(wf<f32>(w, 0x2B0)));
            mem_w8(o + 5, (u8)f32_to_u32_trunc(wf<f32>(w, 0x2B4)));
            mem_w8(o + 6, 0);
            mem_w8(o + 7, w->weakest_region);
            if (w->bonus_flags & 1)
                mem_w8(o + 6, 2);
            if (w->bonus_flags & 2)
                mem_w8(o + 6, mem_u8(o + 6) | 1);
        }
        return;
    }
    case 5: {
        wrestlers_update_all(1);
        s32 t = mem_s32(kTimer) + 1;
        mem_w32(kTimer, (u32)t);
        if (t < 46)
            return;
        if (fade_in_step(255, 255, 255))
            return;
        mem_w32(kTimer, 0);
        break;
    }
    case 6: {
        s32 t = mem_s32(kTimer) + 1;
        mem_w32(kTimer, (u32)t);
        if (t == 15) {
            // The next round: the bell flag off, the clocks cleared and drawn, every wrestler reset to
            // its place (x, z from 0x801537BC, 8 bytes a slot; slots 0-1 in the ring, flags5c 0x08,
            // slots 2-3 on the floor, flags5c 0x20 and y 0), each turned to face its opponent.
            mem_w8(kFlags0, mem_u8(kFlags0) & 0xFE);
            match_flags_clear(c, 0, 0);
            for (s32 i = 0; i < 3; i++)
                mem_w32(kMatchClock + 4u * (u32)i, (u32)c[i]);
            match_flags_clear(c, 0, 0);
            for (s32 i = 0; i < 3; i++)
                mem_w32(kRunClock + 4u * (u32)i, (u32)c[i]);
            hud_clock_draw(mem_s16(kMatchClock + 6), mem_s16(kMatchClock + 2));  // seconds, minutes
            func_80141E2C();
            wrestlers_update_all(0);
            for (s32 i = 0; i < 4; i++) {
                Wrestler *w = &g_wrestlers[i];
                wrestler_reset(i, wf<s16>(w, 0x18), 2);  // +0x18: the roster entry
                w->pos.x = mem_f32(0x801537BC + 8u * (u32)i);
                w->pos.z = mem_f32(0x801537C0 + 8u * (u32)i);
                if (i < 2) {
                    w->flags5c |= 8;
                } else {
                    w->flags5c |= 0x20;
                    w->pos.y = 0.0f;
                }
            }
            for (s32 i = 0; i < 4; i++) {
                Wrestler *w = &g_wrestlers[i];
                struct { f32 a, b, c; s32 angle; } seg;
                s32 opp = w->opponent;
                if ((u32)opp >= 4) VP_UNPORTED("opponent slot out of range");  // the original does not check
                func_8013F880(&w->pos, &g_wrestlers[opp].pos, &seg);  // segment_distance
                w->facing = seg.angle;
            }
        }
        if (mem_s32(kTimer) < 31)
            return;
        wrestlers_update_all(1);
        break;
    }
    case 7: {
        wrestlers_update_all(1);
        if (fade_out_step(255, 255, 255))
            return;
        s32 r = mem_s32(kRound) + 1;
        mem_w32(kRound, (u32)r);
        func_800EF698(9, (s16)r);  // message 9 with the new round
        mem_w32(kWait, 0);
        break;
    }
    case 8: {
        wrestlers_update_all(1);
        s32 t = mem_s32(kWait) + 1;
        mem_w32(kWait, (u32)t);
        if (t != 50)
            return;
        u8 f0 = mem_u8(kFlags0);
        u8 f1 = mem_u8(kFlags1);
        mem_w32(kPhase, 2);
        mem_w8(kFlags0, f0 | 1);  // the bell
        mem_w8(kFlags1, f1 & 0xF3);
        return;
    }
    case 9:
        mem_w8(kFlags1, mem_u8(kFlags1) | 0x80);
        func_8012C36C();
        break;
    default:
        return;
    }
    mem_w32(kPhase, mem_u32(kPhase) + 1);
}

// N64 0x80130D70: the run-in rolls under match type 0x100 and rule 0x200 (chance_check(500) picks
// whether slot 2 or slot 3 tries first), then, under match type 0x400, the re-entry of wrestlers marked
// flags_f1 0x01 who are outside (flags5c 0x20 / 0x40) and standing or lying: they start state 0xA7.
// No Mercy: run_in_check (0x8011D400). The match type bit is 0x100 (No Mercy 0x1000) and run_in_try
// takes only the slot; there is no 0x20000 path (run_in_try(3, 2)); the re-entry is under type 0x400
// (No Mercy 0x4000), with no any_wrestler_flag8c_8000 test and no state_step 4 under rule 0x40000.
void run_in_check() {
    if ((g_match_type & 0x100) && (g_match_rules & 0x200)) {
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
    if (!(g_match_type & 0x400))
        return;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        u8 f1 = w->flags_f1;
        if (!(f1 & 1))
            continue;
        if (!(w->flags5c & 0x60))
            continue;
        if (!(w->state == 1 || w->state == 0x34))  // standing / lying down
            continue;
        w->flags_f1 = f1 & 0xFE;
        w->end_flags &= 0xFFFE;
        wrestler_set_state_now(w, 167);  // 0xA7: entering (No Mercy's RunIn)
    }
}

// N64 0x80142BA0: 1 while frame bits 0x02 (play paused / HUD hidden) are set, unless the match flag
// byte 0x80175791 has 0x04 or 0x08 (then 0).
// No Mercy: match_hud_hidden (0x80131BA0). Tests the match flag byte 0x80175791 & 0xC first and
// returns 0 when either is set; No Mercy tests only the frame bits.
s32 match_hud_hidden() {
    if (mem_u8(0x80175791) & 0xC)  // the match flag byte (No Mercy's g_match_flags[1])
        return 0;
    return (mem_u32(0x80174EF4) & 2) != 0 ? 1 : 0;  // the frame bits (No Mercy's g_frame_bits)
}

}  // namespace vpw2
