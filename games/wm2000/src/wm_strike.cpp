// wm_strike.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_strike.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800F069C: knocked down by a strike (state 0x30): hands the context block to the knockdown body at
// 0x80132974, which takes it as an argument.
// No Mercy: state_2D_knocked_down (0x80124AE4). The whole No Mercy handler is the callee here
// (0x80132974, named state_30_knocked_down_body in this game's symbols, reading self at ctx +0x08 and rec_c at
// ctx +0x14); this function is only the no-argument wrapper the state table calls.
void state_30_knocked_down() {
    state_30_knocked_down_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F156C: off balance (state 0x36), after any animation that ends in end pose 3.
// No Mercy: state_33_off_balance (0x800E866C). The animations are 6300 / 6301 and standing up is
// wrestler_set_state_now(w, 1); otherwise no difference found.
// - Every frame: the slide (4), bounds (scale 2, joints 0xFFFFE), the timed press (mode 1).
// - Step 0 plays 6300 (mode 1); step 1 waits for the animation, then plays 6301 (mode 1); step 2 waits
//   for it, then stands.
void state_36_off_balance() {
    wrestler_slide(g_cur_wrestler, 4.0f);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    timed_press_check(g_cur_wrestler, g_cur_buttons, g_cur_pressed, 1);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, 6300, 1);
        g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(g_cur_wrestler, 6301, 1);
        g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_state_now(g_cur_wrestler, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x800F1BA4: blocking with R (state 0x4F).
// No Mercy: state_4C_block (0x800E8A70). The slide and bounds run every frame (No Mercy: steps 0-4 only);
// pose_flags 0x100 is set inside steps 0-2 only (No Mercy sets it before the switch, and steps 3 / 4 clear
// it: here they leave it alone); the stopped dive is 5938 and its end move_event 68 (No Mercy 12105, 71); no
// ladder steps (5-7): steps 5 and up do nothing.
// - Every frame: the slide (4) and bounds (scale 1, joints 2).
// - Step 0: pose_flags 0x100, the block pose (anim_pick 2), count_timer 0.
// - Step 1: pose_flags 0x100, turns toward the opponent (ctx +0x38), counts up (cap 100), holds 5 frames,
//   then releasing R (or match_play_stopped: no control) plays the release pose (anim_pick 1), count_timer 100.
// - Step 2: pose_flags 0x100, turns, after 106 stands.
// - Step 3: a dive stopped by the block (set by dive_counter; 5938). Step 4: its end, move_event 68 (the blocker
//   takes the damage of generic move 2, entry 4 of 0x8014ED80, the diver as attacker).
void state_4F_blocking() {
    wrestler_slide(g_cur_wrestler, 4.0f);
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    switch ((u32)(s32)g_cur_wrestler->state_step) {
    case 0: {
        g_cur_wrestler->pose_flags |= pose_flags::HeadLook;
        s16 anim = anim_pick(A_CUR_SLOT, 2, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
        return;
    }
    case 1: {
        g_cur_wrestler->pose_flags |= pose_flags::HeadLook;
        // ctx +0x38: the angle to the opponent (No Mercy's facing_to_opponent)
        wrestler_turn_toward(g_cur_wrestler, mem_s32(A_CUR_SLOT + 0x38), 341, 0x200);
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        if ((s16)g_cur_wrestler->count_timer < 5)
            return;
        if (!((s16)g_cur_wrestler->count_timer < 100))
            g_cur_wrestler->count_timer = 100;
        if (g_cur_buttons & btn::R) {
            if ((u8)match_play_stopped() == 0)  // No Mercy's match_play_stopped
                return;
        }
        s16 anim = anim_pick(A_CUR_SLOT, 1, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->count_timer = 100;
        g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
        return;
    }
    case 2:
        g_cur_wrestler->pose_flags |= pose_flags::HeadLook;
        wrestler_turn_toward(g_cur_wrestler, mem_s32(A_CUR_SLOT + 0x38), 341, 0x200);
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        if ((s16)g_cur_wrestler->count_timer < 106)
            return;
        wrestler_set_state_now(g_cur_wrestler, state::Standing);
        return;
    case 3:
        wrestler_set_anim(g_cur_wrestler, 5938, 3);
        g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
        return;
    case 4:
        move_event(A_CUR_SLOT, 68);
        return;
    default:
        return;
    }
}

// N64 0x800F5460: sets the state step (the next one with -1) and update_flags bit 0 (run again this frame).
// No Mercy: wrestler_set_step (0x800EB948). No difference found.
void wrestler_set_step(Wrestler *w, s32 step) {
    if ((s16)step != -1)
        w->state_step = (s16)step;
    else
        w->state_step = w->state_step + 1;
    w->update_flags |= update_flags::RunAgain;  // run again
}

// N64 0x800F54F0: whether w's point_120 is within `reach` of o's body (beyond the body's own extent),
// for a running / standing ground attack; *angle (when given) gets the direction to the body's centre.
// - The body: wrestler_contact_list's lying body (0x8013AA20, mode 0) when o is down (place_action_flags 0x200), has
//   pose_flags 0x2000 or mode is 1; else a 33-unit disc at o's facing and point_120.
// No Mercy: body_in_reach (0x800EB970). The disc's ry is not written (No Mercy: 0) and its
// fourth centre word (+0xB8) is copied with the centre; the distance and angle come from vec_xz_offset's
// record (words 1 and 3), the angle copied as a raw word.
s32 body_in_reach(Wrestler *w, Wrestler *o, f32 reach, s32 *angle, s32 mode) {
    Body body;  // sp+16
    if ((o->place_action_flags & place_action_flags::Down) || ((o->pose_flags >> 13) & 1) || (s16)mode == 1) {
        lying_body_axis(o, &body, 0);  // No Mercy's lying_body_axis
    } else {
        body.rx = 33.0f;
        // ? body.ry (sp+20) is not written by the original (stack garbage); body_radius_toward does not
        // read it (it reads body +0/+8/+12/+16/+20/+24 only). Set here only so the host does not read an
        // uninitialised value.
        body.ry = 0.0f;
        body.rz = 33.0f;
        body.angle = o->facing;
        body.center = o->point_120;
        std::memcpy(&body.center_w, &o->point_120_w, 4);  // lw / sw of point_120's fourth word
    }
    f32 body_dist = body_radius_toward(&body, &w->point_120);
    f32 toward[4];  // sp+48: dx, xz distance, dz, the angle (an s32)
    vec_xz_offset(&w->point_120, &body.center, toward);
    f32 limit = body_dist + reach;
    if (angle)
        std::memcpy(angle, &toward[3], 4);
    return (toward[1] < limit) ? 1 : 0;
}

// N64 0x800F571C: the point on the apron line (x or z = +-265) of the wrestler's ring_zone side, nearest its
// point_120 (x and z; y is not written).
// No Mercy: apron_line_pos (0x800EBBF4). No difference found (the line is at 265, as in No Mercy).
void apron_line_pos(Wrestler *w, Vec3 *out) {
    out->x = w->point_120.x;
    out->z = w->point_120.z;
    switch (w->ring_zone) {
    case ring_side::Far: out->z = 265.0f; break;  // 0x43848000
    case ring_side::Right: out->x = 265.0f; break;
    case ring_side::Near: out->z = -265.0f; break;
    case ring_side::Left: out->x = -265.0f; break;
    default: break;
    }
}

// N64 0x8012018C: the damage of the move in src's move record (src->move), from attacker `att` to `def`.
// Returns the damage (s16).
// No Mercy: apply_damage (0x80112074).
// - The move comes from a third record (src, the knockdown passes rec_c twice) and is read through its
//   +0x450 pointer, not the defender's hit_move copy; no alternate damage (+0x1B / misc_flags 0x4000).
// - After the finisher x1.2 a second scale from a per-slot setting (0x800974A0, the attacker's slot)
//   through the f32 table 0x8014DFBC.
// - Health mode 1 in states 72 / 76 / 78, 2 with move flag 0x2000 (word +0x1C); the history is kept
//   inline (only in mode 0, nonzero damage).
// - health_max always loses damage / 4 (at least 1), even with damage 0 and in mode 2.
// - Regions are bytes (+0x414) and drop by the move's bytes +0x12.. with no submission table; the weakest
//   region goes to +0x62.
// - No spirit_exchange: each side gets the move's spirit byte (+0x07 attacker, +3 when below 49 health
//   outside state 76; +0x08 defender), plus 0x8014DFE0[attrs +5] with byte +0x5B bit 0x02 (the
//   attacker's sum not below 0), then spirit_update(def, 0, 3) and meter_flags 0x10 on both.
// - The base D (+0x06), region r (+0x0B), kind k (+0x0C).
// - Three parts, each not below 0: (condition(att, r) + 50) x D / 100; (att attrs[0x0A + r] - def
//   attrs[0x0F + k]) x D / 10; (att.spirit - def.spirit) / 20 when D != 0.
// - x1.2 in finisher mode (meter_flags 0x04), then x the slot table's f32.
// - Off health, the history, health_max, the five regions, the weakest region, the spirit.
// VPW2: apply_damage (0x801256C4).
s16 apply_damage(Wrestler *src, Wrestler *att, Wrestler *def) {
    // the move record (RDRAM); the asm reloads src->move after each callee, but none of them
    // (wrestler_add_health / region_add / wrestler_add_spirit) writes +0x450, so caching it is equivalent
    u32 move = src->move;
    s32 base = (s8)mem_u8(move + 6);
    s32 kind = (s8)mem_u8(move + 12);
    s32 region = mem_s8(move + 11);
    s16 parts[3];  // sp+16
    s16 condition = (s16)wrestler_region_condition(att, (s16)region);
    parts[0] = (s16)((condition + 50) * (s16)base / 100);
    parts[1] = (s16)((mem_s8(att->attrs + region + 10) - mem_s8(def->attrs + (s16)kind + 15)) * base / 10);
    if (base != 0)
        parts[2] = (s16)((att->spirit - def->spirit) / 20);
    else
        parts[2] = 0;
    s32 damage = 0;
    for (s16 i = 0; i < 3; i++) {
        if (parts[i] < 0)
            parts[i] = 0;
        damage += (u16)parts[i];
    }
    if (att->meter_flags & meter_flags::FinisherMode)  // finisher mode
        damage = (s32)((f64)(s16)damage * 1.2);
    // ? the attacker's slot picks a word at 0x800974A0 (a per-slot setting, set outside the match), which
    // indexes the f32 damage scales from 0x8014DFBC: 1-8 give 0.5, 0.625, 0.75, 0.875, 1.0, 1.16, 1.33, 1.5
    // (0 would read the word before them, 0xFFFFFC00, which is no scale)
    s32 setting = mem_s32(0x800974A0 + 4 * (s32)att->slot);
    damage = (s32)((f32)(s16)damage * mem_f32(0x8014DFBC + 4 * setting));
    s32 mode;
    s16 def_state = def->state;
    if (def_state == state::GroundHoldDefender || def_state == state::PinDefender ||
        def_state == state::PinFromMoveDefender)
        mode = 1;
    else
        mode = 0;
    if (mem_u32(move + 0x1C) & 0x2000)
        mode = 2;
    wrestler_add_health(def, (s16)(-damage), mode);
    if (mode == 0 && (s16)damage != 0) {
        // The damage history (No Mercy's damage_history_add): the index byte +0x454, then per entry a
        // hit count (+0x455) and a damage sum (+0x456), two bytes each.
        s32 entry = def->damage_hist_pos;
        wf<u8>(def, 0x455 + 2 * entry) = (u8)(wf<u8>(def, 0x455 + 2 * entry) + 1);
        entry = def->damage_hist_pos;
        wf<u8>(def, 0x456 + 2 * entry) = (u8)(damage + wf<u8>(def, 0x456 + 2 * entry));
    }
    s32 max_loss = (s16)damage / 4;
    if (!(max_loss > 0))
        max_loss = 1;
    def->health_max = (s16)((u16)def->health_max - max_loss);
    if (def->health_max < 65)
        def->health_max = 64;
    for (s16 i = 0; i < 5; i++)
        region_add(def, i, (s8)(-(s32)mem_u8(move + 18 + i)));
    if ((s16)kind != 4) {
        s16 weakest = 50;
        for (s16 i = 0; i < 4; i++) {
            s8 region_condition = wf<s8>(def, 0x414 + i);
            if (!(weakest < region_condition))
                weakest = region_condition;
        }
        if (!(weakest < wf<s8>(def, 0x414 + (s16)kind)))
            def->weakest_region = (u8)kind;  // the weakest region (No Mercy's weakest_region)
    }
    s32 spirit = (s8)mem_u8(move + 7);
    if (att->state != state::GroundHoldDefender && att->health < 49)
        spirit += 3;
    if (att->bonus_flags & bonus_flags::Bled) {
        spirit = spirit + (s8)mem_u8(0x8014DFE0 + mem_s8(att->attrs + offsetof(WrestlerAttrs, bled_spirit)));
        if ((s16)spirit < 0)  // nor / sra 31 / and: not below 0
            spirit = 0;
    }
    wrestler_add_spirit(att, (s16)spirit);
    spirit = (s8)mem_u8(move + 8);
    if (def->bonus_flags & bonus_flags::Bled)
        spirit += (s8)mem_u8(0x8014DFE0 + mem_s8(def->attrs + offsetof(WrestlerAttrs, bled_spirit)));
    wrestler_add_spirit(def, (s16)spirit);
    spirit_update(def, 0, 3);  // No Mercy's spirit_update(d, 3)
    att->meter_flags |= meter_flags::DamageExchanged;
    def->meter_flags |= meter_flags::DamageExchanged;
    return (s16)damage;
}

// N64 0x80120BA0: rolls a per-mille chance of `kind` for w (against o): picks the chance (capped at 1000,
// not floored at 0) and returns chance_check's result (s8).
// No Mercy: chance_roll (0x801128C8). The kinds are renumbered and several differ (No Mercy's number in
// brackets); every table is this game's:
// - 0 [0]; 1 [1] without the attrs +0x34 0x1000 reversal; 2 [2]; 3 [3]; 4 [4] (the divisor taken as s16 whole).
// - 5 [5] with no health check; 6 [6] from a u16 table; 7 new (an f32 by health_eff); 8 [7].
// - 9 new (an f32 by spirit); 10 [9]; 11 [10]; 12 [11]; 13 new (1000 / (health / 10 + spirit / 10 + 1)).
// - 14 [12]; 15-17 [13-15] 700 / 500 / 600; 18-19 [16-18] 100 x fall_chance.
// - No Mercy's 8 (spirit difference) and 19 (ladder) are gone.
s32 chance_roll(Wrestler *w, Wrestler *o, s32 kind) {
    s16 health = wrestler_health_eff(w);  // a2
    s32 chance;                           // s1
    s32 i;
    switch ((u32)(s32)(s16)kind) {
    case 0:
        // by spirit: {s16 at least, s16 chance} pairs at 0x8014DFF4
        i = 0;
        while (w->spirit < mem_s16(0x8014DFF4 + 4 * i))
            i++;
        chance = mem_u16(0x8014DFF6 + 4 * i);
        break;
    case 1: {
        // the grapple reversal: by spirit (0x8014E00C), doubled when w's size class (attrs +0x15 / 3) is
        // above o's; with o's grapple_flags 0x04, doubled again at 128 health_eff, x4 at 192
        s32 own_class = (s8)((s8)mem_u8(w->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
        s32 opp_class = (s8)((s8)mem_u8(o->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
        s16 diff = (s16)(own_class - opp_class);
        i = 0;
        while (w->spirit < mem_s16(0x8014E00C + 4 * i))
            i++;
        chance = mem_u16(0x8014E00E + 4 * i);
        if (diff > 0)
            chance <<= 1;
        if (!(o->grapple_flags & grapple_flags::Strong))
            break;
        s16 own_health = wrestler_health_eff(w);
        if (!(own_health < 192))
            chance = (s32)((u32)(chance & 0xFFFF) << 2);
        else if (!(own_health < 128))
            chance = (s32)((u32)(chance & 0xFFFF) << 1);
        break;
    }
    case 2:
        // by health_eff: {s16 at least, pad, f32 chance} at 0x8014E024; none in finisher mode
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        i = 0;
        while (health < mem_s16(0x8014E024 + 8 * i))
            i++;
        chance = (s32)mem_f32(0x8014E028 + 8 * i);
        break;
    case 3:
        // by spirit: 0x8014E04C pairs
        i = 0;
        while (w->spirit < mem_s16(0x8014E04C + 4 * i))
            i++;
        chance = mem_u16(0x8014E04E + 4 * i);
        break;
    case 4: {
        // bleeding: 1000 / (15 - o's attrs +2 - w's move byte +9 - w's spirit / 30)
        s16 divisor = (s16)(15 - (s8)mem_u8(o->attrs + offsetof(WrestlerAttrs, bleed_tendency)) - (s8)mem_u8(w->move + 9) - w->spirit / 30);
        chance = (s32)(1.0 / (f64)divisor * 1000.0);
        break;
    }
    case 5:
        // by w's move byte +0x0A: the f32 table 0x8014E0B8
        chance = (s32)mem_f32(0x8014E0B8 + 4 * mem_s8(w->move + 10));
        break;
    case 6: {
        // 1000 / (0x8014E0D0[attrs +7] (u16) + 6 x (+0x24 - 1)); +0x24 is No Mercy's tko_count
        s32 tries = w->tko_count - 1;
        s16 divisor = (s16)(mem_u16(0x8014E0D0 + 2 * mem_s8(w->attrs + offsetof(WrestlerAttrs, tko_save))) + 6 * tries);
        chance = (s32)(1.0 / (f64)(f32)divisor * 1000.0);
        break;
    }
    case 7:
        // by health_eff: {s16 at least, pad, f32 chance} at 0x8014E064
        i = 0;
        while (health < mem_s16(0x8014E064 + 8 * i))
            i++;
        chance = (s32)mem_f32(0x8014E068 + 8 * i);
        break;
    case 8: {
        // getting up: (100 - spirit) / 40 / 0x8014E088[by health_eff] x 1000; none in finisher mode
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        i = 0;
        s32 offset;
        do {
            offset = 8 * i;
            i++;
        } while (health < mem_s16(0x8014E084 + offset));
        f32 ratio = (f32)((100 - w->spirit) / 40) / mem_f32(0x8014E088 + offset);
        chance = (s32)((f64)ratio * 1000.0);
        break;
    }
    case 9:
        // by spirit: {s16 at least, pad, f32 chance} at 0x8014E094
        i = 0;
        while (w->spirit < mem_s16(0x8014E094 + 8 * i))
            i++;
        chance = (s32)mem_f32(0x8014E098 + 8 * i);
        break;
    case 10:
        // 1000 / (4 - attrs +6)
        chance = (s32)(1.0 / (f64)(4 - (s8)mem_u8(w->attrs + offsetof(WrestlerAttrs, weapon_luck))) * 1000.0);
        break;
    case 11: {
        // lifting: 1000 in finisher mode, else by the size difference row (o's class - w's, + 1, or 0
        // when negative) and o's health_eff, 20-byte rows of {s16 at least, s16 chance} at 0x8014E0D8
        if (w->meter_flags & meter_flags::FinisherMode) {
            chance = 1000;
            break;
        }
        s32 opp_class = (s8)((s8)mem_u8(o->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
        s32 own_class = (s8)((s8)mem_u8(w->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
        s32 diff = opp_class - own_class;
        s32 row = ((s16)diff >= 0) ? diff + 1 : 0;
        s16 opp_health = wrestler_health_eff(o);
        u32 table = 0x8014E0D8 + 20 * (s16)row;
        i = 0;
        while (opp_health < mem_s16(table + 4 * i))
            i++;
        chance = mem_u16(table + 2 + 4 * i);
        break;
    }
    case 12:
        // by spirit: 0x8014E13C pairs
        i = 0;
        while (w->spirit < mem_s16(0x8014E13C + 4 * i))
            i++;
        chance = mem_u16(0x8014E13E + 4 * i);
        break;
    case 13: {
        // 1000 / (health_eff / 10 + spirit / 10 + 1)
        s16 divisor = (s16)(health / 10 + w->spirit / 10 + 1);
        chance = (s32)(1.0 / (f64)(f32)divisor * 1000.0);
        break;
    }
    case 14:
        // by the escape counter: 0x8014E150 pairs
        i = 0;
        while (w->escape < mem_s16(0x8014E150 + 4 * i))
            i++;
        chance = mem_u16(0x8014E152 + 4 * i);
        break;
    case 15: chance = 700; break;
    case 16: chance = 500; break;
    case 17: chance = 600; break;
    case 18:
    case 19: chance = 100 * (s8)w->fall_chance; break;
    default:
        // ? the original jumps to the cap with s1 never set (the caller's s1); 0 here
        chance = 0;
        break;
    }
    if (!((s16)chance < 1001))
        chance = 1000;
    return (s8)chance_check((s16)chance);
}

// N64 0x8012A678: adds `delta` to a body region's condition byte (+0x414 + region), not below 0.
// No Mercy: region_add (0x8011CCAC). The regions are bytes (No Mercy: f32) and delta an integer: the byte
// sum is stored, then cleared when it reads negative as s8.
// VPW2: region_add (0x8013067C).
void region_add(Wrestler *w, s32 region, s32 delta) {
    u32 offset = 0x414 + (s16)region;
    u8 condition = (u8)(wf<u8>(w, offset) + delta);
    wf<u8>(w, offset) = condition;
    if ((s8)condition < 0)
        wf<u8>(w, offset) = 0;
}

// N64 0x8012A71C: the health the odds use: health_max with meter_flags 0x04 or 0x08, else health.
// No Mercy: wrestler_health_eff (0x8011CD3C). The mask is 0x0C (No Mercy: 0x04, finisher mode, only).
s16 wrestler_health_eff(Wrestler *w) { return (w->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost)) ? w->health_max : w->health; }

// N64 0x8012A9F4: adds `n` to the spirit meter unless it is held in a mode (meter_flags 0x0F, or 0x0D
// with place_action_flags 0x80).
// - 100 and above: 99 with role_flags 0x01, else 100 and meter_flags 0x02 (SPECIAL).
// - 0 and below: 0 and meter_flags 0x01 (empty).
// No Mercy: wrestler_add_spirit (0x8011D05C). The blocking mask has 0x08 too (0x0F, 0x0D with location
// 0x80, where No Mercy's are 0x07 / 0x05); no meter timer is set (No Mercy sets 600 / 300 frames).
void wrestler_add_spirit(Wrestler *w, s32 n) {
    u8 fixed_mask = (w->place_action_flags & place_action_flags::CageWall)
                        ? (meter_flags::SpiritEmpty | meter_flags::FinisherMode | meter_flags::FinisherTauntBoost)
                        : (meter_flags::SpiritEmpty | meter_flags::Special | meter_flags::FinisherMode |
                           meter_flags::FinisherTauntBoost);  // ? 0x80: No Mercy's cage wall bit
    if (w->meter_flags & fixed_mask)
        return;
    w->spirit = (s16)(w->spirit + n);
    if (w->spirit >= 100) {
        if (w->role_flags & role_flags::RingsideAlly) {
            w->spirit = 99;
        } else {
            w->spirit = 100;
            w->meter_flags |= meter_flags::Special;  // SPECIAL
        }
    }
    if (w->spirit <= 0) {
        w->spirit = 0;
        w->meter_flags |= meter_flags::SpiritEmpty;  // empty meter
    }
}

// N64 0x8012D780: a wrestler's reach per joint 1-19 for the strike tests (0x8016EEF0 + 100 x slot,
// indexed by joint): the wider of the joint box's x and z extents (0x80097520 + 2480 x slot + 124 x
// joint) times 0.5, then times the joint's scale (0x8014E340).
// No Mercy: wrestler_bbox (0x80120560). The half width is stored at index j (No Mercy j - 1) and then
// multiplied in place by the f32 scale (No Mercy folds the scale into the f64 product); no last entry
// of 180 is written.
void wrestler_bbox(Wrestler *w) {
    s32 slot = w->slot;
    u32 boxes = 0x80097520 + 2480u * (u32)slot;  // A_MODELS + 0x30: the model's joint boxes
    u32 radii = A_JOINT_RADIUS + 100u * (u32)slot;   // No Mercy's A_JOINT_RADIUS (0x8016B72C)
    for (s16 j = 1; j < 20; j++) {
        u32 joint_box = boxes + 124u * (u32)j;
        f32 span_x = absf(mem_f32(joint_box) - mem_f32(joint_box + 0xC));
        f32 span_z = absf(mem_f32(joint_box + 8) - mem_f32(joint_box + 0x14));
        f64 half;
        if (span_z < span_x)
            half = (f64)span_x * 0.5;  // 0x80151C40
        else
            half = (f64)span_z * 0.5;  // 0x80151C48
        mem_wf32(radii + 4u * (u32)j, (f32)half);
        mem_wf32(radii + 4u * (u32)j,
                 mem_f32(radii + 4u * (u32)j) * mem_f32(0x8014E340 + 4u * (u32)j));  // joint scale
    }
}

// N64 0x8012EB24: w's strike (strike_flags `flags`) lands on d.
// No Mercy: strike_land (0x80121330).
// - Takes the defender's record (no object targets); the hold / stay-down test is d's +0x58 (0x03
//   without 0x10); no move copy or DQ check; the statistic is stats_count_landed(w).
// - The reaction bit only for reaction kinds 0-5; the blocking and counter states are 0x4F / 0x50 and
//   0x35 / 0x36 / 0x38.
// - On place_action_flags 0x80 it only marks w's +0x4C; no ladder branch; the apron picks hit bits 0x200-0x1000.
// - The aftermath runs for every strike; the hit bits, tables and reactions are this game's.
// - d unless +0x58 has 0x03 without 0x10. w->hits_taken 0; d's pair_other (and opponent unless
//   w's partner) w's slot; strike_flags, hit_flags 0; weapon dropped (0x8014BC98); relative_facing.
// - Move reaction kind (+0x11): 0 hit 0x40000, 1 0x80000, 2-5 0x100000.
// - By d's state: 0x18 a slump (frame_flags 0x01) strike 0x20000; 0x1B spirit -10; 0x35 / 0x36 /
//   0x38 a timed press counters; 0x37 strike 0x40000; 0x4F (block) counters within 3 frames or holds
//   the block (0x50) unless 0x600 or from behind; 0x50 ignores the strike unless 0x600 or from behind.
// - stats_count_landed (w), then place_action_flags 0x80 (w's +0x4C bits), the apron (0x30 with a fall bit), else the
//   aftermath, hits_taken, the hit bits and a weighted reaction from the tables by health band:
//   0x30 (knocked down) or 0x38 (knocked back).
void strike_land(Wrestler *w, Wrestler *d, u32 flags) {
    u8 hold = d->hold_flags;  // ? No Mercy's action_flags InHold / stay bits
    if ((hold & hold_flags::InHold) && !(hold & hold_flags::RearHold))
        return;
    w->hits_taken = 0;
    d->pair_other = w->slot;
    if (w->partner != d->slot)
        d->opponent = w->slot;
    d->strike_flags = flags;
    d->hit_flags = 0;
    weapon_release(d);  // drop any weapon
    relative_facing(w, d);
    s32 reaction = mem_s8(w->move + 0x11);  // the move's reaction kind
    if (reaction == 1)
        d->hit_flags |= hit_flags::Reaction1;
    else if (reaction < 2) {
        if (reaction == 0)
            d->hit_flags |= hit_flags::Reaction0;
    } else if (reaction < 6) {
        d->hit_flags |= hit_flags::Reaction2;
    }
    switch ((s16)(d->state - state::SlumpedInCorner)) {
    case state::SlumpedInCorner - state::SlumpedInCorner:  // 0x18 slumped in the corner
        if (d->frame_flags & frame_flags::CornerSlumped)
            d->strike_flags |= strike_flags::CornerSlumped;
        break;
    case state::Taunt - state::SlumpedInCorner:  // 0x1B taunt
        wrestler_add_spirit(d, -10);
        break;
    case state::Dazed - state::SlumpedInCorner:
    case state::OffBalance - state::SlumpedInCorner:
    case state::KnockedBack - state::SlumpedInCorner:  // 0x35 dazed, 0x36 off balance, 0x38 knocked back
        if ((s8)timed_press_check(d, 0, 0, 2) && (s8)strike_counter_check(d, w))
            return;
        break;
    case state::HeldUpsideDown - state::SlumpedInCorner:  // 0x37 held upside down
        d->strike_flags |= strike_flags::HeldUpsideDown;
        break;
    case state::Blocking - state::SlumpedInCorner:  // 0x4F blocking
        if (d->role_flags & role_flags::RingsideAlly)
            break;
        if ((s16)d->count_timer < 3 && (s8)strike_counter_check(d, w))
            return;
        if (d->strike_flags & (strike_flags::WeaponSwing | strike_flags::RunningWeapon))
            break;
        if (d->pose_flags & pose_flags::FromBehind)  // from behind
            break;
        wrestler_set_state_now(d, state::BlockHit);
        return;
    case state::BlockHit - state::SlumpedInCorner:  // 0x50 block hit
        if (d->role_flags & role_flags::RingsideAlly)
            break;
        if (d->strike_flags & (strike_flags::WeaponSwing | strike_flags::RunningWeapon))
            break;
        if (!(d->pose_flags & pose_flags::FromBehind))
            return;
        break;
    default:
        break;
    }
    stats_count_landed(w);
    if (d->place_action_flags & place_action_flags::CageWall) {  // ? No Mercy's cage wall
        if (d->strike_flags & strike_flags::AtCageClimber)
            w->cage_flags |= cage_flags::HitClimber;
        if (d->strike_flags & strike_flags::FromCageAtClimber)
            w->cage_flags |= cage_flags::WallStrikeHitClimber;
        return;
    }
    if (d->place_action_flags & place_action_flags::OnApron) {  // on the apron
        u32 apron_bit = 0;
        if (d->strike_flags & strike_flags::Weak)
            apron_bit = (s8)chance_check(700) ? hit_flags::ApronFall : hit_flags::OffApron;
        if (d->strike_flags & (strike_flags::FloorAtApron | strike_flags::ApronAlong | strike_flags::ApronToFloor |
                               strike_flags::ApronIntoRing))
            apron_bit = (s8)chance_check(800) ? hit_flags::ApronFall : hit_flags::OffApron;
        if (d->strike_flags &
            (strike_flags::WeaponSwing | strike_flags::GetupAttack | strike_flags::AtRunner | strike_flags::Strong))
            apron_bit = hit_flags::OffApron;
        if (d->strike_flags & (strike_flags::RunningAtUpsideDown | strike_flags::RunningWeapon |
                               strike_flags::RunningAtWhippedOrSlumped | strike_flags::ShoulderBlock))
            apron_bit = (w->place_action_flags & place_action_flags::OnFloor) ? hit_flags::OffApron : hit_flags::OffApronByRunner;
        if (d->strike_flags & (strike_flags::FloorStrongAtApron | strike_flags::RunningFloorAtApron))
            apron_bit = hit_flags::OffApronByFloorStrike;
        if (apron_bit == 0)
            apron_bit = hit_flags::OffApron;
        d->hit_flags |= apron_bit;
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    if ((s8)move_aftermath_check(w, w, d, 0))
        return;
    d->hits_taken = (u8)(d->hits_taken + 1);
    if ((s8)d->hits_taken >= 5)
        d->hits_taken = 4;
    hits_taken_decay(d, 0);
    if ((d->strike_flags & (strike_flags::CornerSlumped | strike_flags::RunningAtWhippedOrSlumped)) ==
        (strike_flags::CornerSlumped | strike_flags::RunningAtWhippedOrSlumped)) {
        d->hit_flags |= hit_flags::CornerRunHit;
        if ((s8)chance_check(300))
            d->hit_flags |= hit_flags::KnockedBack;
    }
    if ((d->strike_flags & (strike_flags::HeldUpsideDown | strike_flags::RunningAtUpsideDown)) ==
        (strike_flags::HeldUpsideDown | strike_flags::RunningAtUpsideDown))
        d->hit_flags |= hit_flags::UpsideDownFall;
    if ((d->strike_flags & (strike_flags::RunningFloorAtApron | strike_flags::ShoulderBlock)) &&
        !(d->strike_flags & strike_flags::FromBehind))
        d->hit_flags |= hit_flags::RunningStrikeFront;
    if ((d->strike_flags & (strike_flags::FloorStrongAtApron | strike_flags::Strong)) && mem_s8(w->move + 0x17) != 0)
        d->hit_flags |= hit_flags::StrongStrikeFall;
    if (d->strike_flags & strike_flags::CornerRebound) {
        d->hit_flags |= hit_flags::CornerRebound;
        if ((s8)chance_check(500))
            d->hit_flags |= hit_flags::KnockedBack;
    }
    if ((d->strike_flags & (strike_flags::HeldUpsideDown | strike_flags::CornerSlumped | strike_flags::FromBehind |
                            strike_flags::RunningWeapon)) == strike_flags::RunningWeapon)
        d->hit_flags |= hit_flags::RunningWeaponFront;
    u32 strike_bits = d->strike_flags;
    if (strike_bits & strike_flags::AtCornerSlump) {
        if (strike_bits & strike_flags::CornerSlumped)
            d->hit_flags |= hit_flags::CornerStrike;
        else
            d->strike_flags = (strike_bits & ~(u32)strike_flags::AtCornerSlump) | strike_flags::Weak;
        strike_bits = d->strike_flags;
    }
    if (strike_bits & strike_flags::AtUpsideDown) {
        if (strike_bits & strike_flags::HeldUpsideDown)
            d->hit_flags |= hit_flags::UpsideDownStrike;
        else
            d->strike_flags = (strike_bits & ~(u32)strike_flags::AtUpsideDown) | strike_flags::Weak;
    }
    u32 hit = d->hit_flags;
    if (hit & hit_flags::KnockedBack) {
        wrestler_set_state_free_now(d, state::KnockedBack);
        return;
    }
    if (d->strike_flags & strike_flags::CornerSlumped) {
        d->hit_flags = hit | hit_flags::CornerKnockdown;
        if (d->strike_flags & strike_flags::ApronIntoRing)
            d->hit_flags = hit | (hit_flags::CornerKnockdown | hit_flags::CornerFromApron);
    }
    if (d->strike_flags & strike_flags::HeldUpsideDown) {
        u32 hit_now = d->hit_flags;
        if (!(hit_now & hit_flags::UpsideDownStrike))
            d->hit_flags = hit_now | hit_flags::UpsideDownFall;
    }
    hit = d->hit_flags;
    if (hit & (hit_flags::StrongStrikeFall | hit_flags::RunningWeaponFront | hit_flags::RunningStrikeFront |
               hit_flags::CornerRebound | hit_flags::CornerRunHit | hit_flags::CornerStrike |
               hit_flags::CornerKnockdown | hit_flags::UpsideDownFall | hit_flags::UpsideDownStrike)) {
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    strike_bits = d->strike_flags;
    if (strike_bits & (strike_flags::RunningFloorAtApron | strike_flags::RunningAtUpsideDown |
                       strike_flags::RunningWeapon | strike_flags::GetupAttack |
                       strike_flags::RunningAtWhippedOrSlumped | strike_flags::ShoulderBlock)) {
        if ((strike_bits & strike_flags::GetupAttack) && mem_s8(w->move + 0x11) == 4)
            d->hit_flags = hit | hit_flags::MoveReaction;
        else
            d->hit_flags |= hit_flags::KnockedDown;
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    if (strike_bits & strike_flags::FromCage) {
        if (w->meter_flags & meter_flags::FinisherMode) {  // finisher mode
            if ((s8)chance_check(300)) {
                d->hit_flags |= hit_flags::MoveReaction;
                wrestler_set_state_free_now(d, state::KnockedDown);
            } else if ((s8)chance_check(850)) {
                d->hit_flags |= hit_flags::KnockedBack;
                wrestler_set_state_free_now(d, state::KnockedBack);
            } else {
                d->hit_flags |= hit_flags::KnockedDown;
                wrestler_set_state_free_now(d, state::KnockedDown);
            }
        } else if ((s8)chance_check(800)) {
            d->hit_flags |= hit_flags::MoveReaction;
            wrestler_set_state_free_now(d, state::KnockedDown);
        } else {
            d->hit_flags |= hit_flags::KnockedBack;
            wrestler_set_state_free_now(d, state::KnockedBack);
        }
        return;
    }
    s16 health = wrestler_health_eff(d);
    s16 band = 0;
    while (health < mem_s16(0x8014E440 + 2u * (u32)band)) {  // health bands (No Mercy A_HEALTH_BANDS)
        band++;
        if (band >= 4)
            break;
    }
    strike_bits = d->strike_flags;
    u32 row;
    const u32 strong_kinds = strike_flags::FloorStrongAtApron | strike_flags::WeaponSwing | strike_flags::Strong;
    if (strike_bits & strike_flags::ApronToFloor) {
        row = 0x8014E520 + 4u * (u32)band;
    } else if (d->place_action_flags & place_action_flags::Running) {  // ? No Mercy's action_flags Running
        if (strike_bits & strong_kinds) row = 0x8014E4B0 + 4u * (u32)band;
        else if (strike_bits & strike_flags::AtRunner) row = 0x8014E4C0;
        else if (strike_bits & strike_flags::Weak) row = 0x8014E4A0 + 4u * (u32)band;
        else row = 0x8014E4C4;
    } else if (d->state == state::OffBalance) {
        if (strike_bits & strong_kinds) row = 0x8014E4D8 + 4u * (u32)band;
        else if (strike_bits & strike_flags::AtRunner) row = 0x8014E4E8;
        else if (strike_bits & strike_flags::Weak) row = 0x8014E4C8 + 4u * (u32)band;
        else row = 0x8014E4EC;
    } else if (d->state == state::Dazed) {
        if (strike_bits & strong_kinds) row = 0x8014E508 + 4u * (u32)band;
        else if (strike_bits & strike_flags::AtRunner) row = 0x8014E518;
        else if (strike_bits & strike_flags::Weak) row = 0x8014E4F0 + 6u * (u32)band;
        else row = 0x8014E51C;
    } else {
        if (strike_bits & strong_kinds) row = 0x8014E488 + 4u * (u32)band;
        else if (strike_bits & strike_flags::AtRunner) row = 0x8014E498;
        else if (strike_bits & strike_flags::Weak) row = A_HIT_TARGET_JOINTS_25 + 16u * (u32)(s32)(s8)d->hits_taken + 4u * (u32)band;
        else row = 0x8014E49C;
    }
    s32 roll = rand_pool_next();
    s16 pick = 0;
    for (;;) {
        s16 weight = mem_s16(row + 2u * (u32)pick);
        if (!(weight < (s16)roll))
            break;
        pick++;
        roll -= weight;
        if (pick >= 4)
            break;
    }
    if (d->strike_flags & (strike_flags::FloorStrongAtApron | strike_flags::WeaponSwing | strike_flags::AtRunner |
                           strike_flags::Strong))
        pick++;
    if (pick == 1) {
        d->hit_flags |= hit_flags::KnockedBack;
        wrestler_set_state_free_now(d, state::KnockedBack);
    } else if (pick == 0) {
        d->hit_flags |= hit_flags::MoveReaction;
        wrestler_set_state_free_now(d, state::KnockedDown);
    } else if (pick == 2) {
        d->hit_flags |= hit_flags::KnockedDown;
        wrestler_set_state_free_now(d, state::KnockedDown);
    } else {
        wrestler_set_state_free_now(d, state::KnockedDown);
    }
}

// N64 0x8012F4CC: blocking (or timed-press) defender d counters attacker w's strike.
// No Mercy: strike_counter_check (0x8012201C).
// - No thrown-object or ladder cases (the cage one is kept); the sound is 300; no statistics call.
// - From behind d dodges (0x73) only from attacker states 0x07, 0x20, 0x22, 0x23, 0x2D-0x2F, 0xB2 with
//   no place test.
// - The attacker states and the counter bits by move number are this game's (0x7E000 the weapon counter
//   0x71 / 0x72, 0x400 the grab 0x91 / 0x92 with grapple_flags 0x4020000); an attacker in 0xB2 gives 0xAE / 0xAF.
// - Refused against the own partner.
// - From behind (pose_flags 0x02): refused while in 0x4F; from 0x07, 0x20, 0x22, 0x23, 0x2D-0x2F, 0xB2:
//   sound 300, d to 0x73.
// - counter_bits cleared. Attacker 0xB2: sound 300, pair 0xAE / 0xAF. Attacker 0x07 / 0x22 (not move
//   204), 0x08, 0x20, 0x23, 0x26, 0x27, 0x2D-0x2F: d's counter_bits get the move's bit, sound 300 and
//   the pair's counter states; else refused.
s32 strike_counter_check(Wrestler *d, Wrestler *w) {
    if (d->partner == w->slot)
        return 0;
    if (d->pose_flags & pose_flags::FromBehind) {  // from behind
        if (d->state == state::Blocking)
            return 0;
        s32 att_state = w->state;
        if (att_state < state::StrikeAtRunner) {
            if (att_state < state::Strike && att_state != state::RunningShoulderBlock &&
                att_state != state::ApronStrikeDownToFloor)
                return 0;
        } else {
            if (att_state < state::FloorStrikeAtApronOpponent)
                return 0;
            if (att_state >= state::KnockedDown && att_state != state::CageWallStrike)
                return 0;
        }
        host_sfx_slot(d->slot, 300);
        wrestler_set_state_now(d, state::DiveDodge);
        return 1;
    }
    d->counter_bits = 0;
    s32 att_state = w->state;
    s32 check_204 = 0;
    if (att_state == state::StrongStrike) {
    } else if (att_state < state::StrikeAtRunner) {
        if (att_state == state::RunningWeaponStrike) {
        } else if (att_state < state::ApronDodge) {
            if (att_state != state::RunningShoulderBlock)
                return 0;
            check_204 = 1;
        } else if (att_state == state::ApronStrikeDownToFloor) {
        } else if (att_state == state::Strike) {
            check_204 = 1;
        } else {
            return 0;
        }
    } else if (att_state < state::KnockedDown) {
        if (att_state < state::FloorStrikeAtApronOpponent) {
            if (att_state >= state::WeaponGroundAttack)
                return 0;
            if (att_state < state::WeaponSwingLight)
                return 0;
        }
    } else {
        if (att_state != state::CageWallStrike)
            return 0;
        // 0xB2: the pair to 0xAE / 0xAF
        host_sfx_slot(d->slot, 300);
        wrestler_pair_set_state_move(d, state::CageYankAttacker, w, state::CageYankDefender);
        return 1;
    }
    if (check_204 && w->move_num == 204)
        return 0;
    if ((u32)((u16)w->move_num - 174) < 2)
        d->counter_bits |= counter_bits::Kick;
    u32 bit;
    switch (w->move_num) {
    case 188: bit = counter_bits::StrongStrike188; break;
    case 20: bit = counter_bits::WeaponSwing20; break;
    case 21: bit = counter_bits::WeaponSwing21; break;
    case 23: bit = counter_bits::WeaponSwing23; break;
    case 24: bit = counter_bits::WeaponSwing24; break;
    case 41: bit = counter_bits::WeaponStrike41; break;
    case 42: bit = counter_bits::WeaponStrike42; break;
    case 186: bit = counter_bits::StrongStrike186; break;
    case 190: bit = counter_bits::Lunge190; break;
    case 192: bit = counter_bits::Move192; break;
    case 194: bit = counter_bits::Move194; break;
    case 196: bit = counter_bits::Move196; break;
    case 198: bit = counter_bits::Move198; break;
    case 200: bit = counter_bits::Move200; break;
    case 202: bit = counter_bits::Move202; break;
    case 219: bit = counter_bits::Move219; break;
    default: bit = 0; break;
    }
    d->counter_bits |= bit;
    host_sfx_slot(d->slot, 300);
    if (d->counter_bits & counter_bits::WeaponSwing) {
        wrestler_pair_set_state_move(d, state::WeaponTakeAwayAttacker, w, state::WeaponTakeAwayDefender);
        return 1;
    }
    if (d->counter_bits & counter_bits::Move219) {
        wrestler_pair_set_state_move(d, state::GrappleFromFloorAttacker, w, state::GrappleFromFloorDefender);
        d->grapple_flags = grapple_flags::CounterGrab | grapple_flags::FloorToApron;
        return 1;
    }
    if (d->counter_bits & counter_bits::Kick)
        wrestler_pair_set_state_move(d, state::CaughtLegHolder, w, state::CaughtLegHeld);
    else
        wrestler_pair_set_state_move(d, state::StrikeCounterAttacker, w, state::StrikeCounterDefender);
    return 1;
}

// N64 0x8012F9B8: whether w's strike hits d from behind.
// - The attacker's facing (reversed for moves 219, 73, 269-271, 278, 207 with the move's flag 0x100000,
//   or on place_action_flags 0x80), turned halfway toward the direction to d.
// - When d faces within a quarter turn of that: pose_flags 0x02, strike_flags 0x10000 and hit_flags 0x200000.
// No Mercy: relative_facing (0x8012265C). No third parameter (No Mercy's no_reversal); move 73
// where No Mercy has 61; the move flag is read at +0x1C; the hit bit is 0x200000.
void relative_facing(Wrestler *w, Wrestler *d) {
    d->pose_flags &= (u16)~pose_flags::FromBehind;
    s32 move_num = w->move_num;
    s32 reversed;
    if (move_num == 219 || move_num == 73 || (move_num >= 269 && move_num < 272) || move_num == 278)
        reversed = 1;
    else if (move_num == 207 && (mem_u32(w->move + 0x1C) & 0x100000))
        reversed = 1;
    else
        reversed = (w->place_action_flags & place_action_flags::CageWall) != 0;  // ? No Mercy's cage wall
    s32 strike_facing = reversed ? angle_add(w->facing, 2048) : w->facing;  // angle_add
    f32 delta[4];  // dx, distance, dz, and the angle (an s32) at +0x0C
    vec_xz_offset(&w->point_120, &d->point_120, delta);
    s32 angle;
    std::memcpy(&angle, &delta[3], 4);
    s32 diff = angle_diff(angle, strike_facing);  // angle_diff
    s32 midway = angle_add(strike_facing, diff / 2);
    if (abs_i(angle_diff(d->facing, midway)) < 1024) {
        d->pose_flags |= pose_flags::FromBehind;
        d->strike_flags |= strike_flags::FromBehind;
        d->hit_flags |= hit_flags::FromBehind;
    }
}

// N64 0x8012FB00: after a landed strike or move w (att the attacker): rolls whether d bleeds or takes
// a TKO stagger; sets d's +0x4A bits and the state 0x31 / 0x32. Returns 1 when it did.
// No Mercy: move_aftermath_check (0x801227A4).
// - The move-anim word goes to d's +0x74 and +0x4A is cleared first.
// - Bleeding also needs d's +0x5B 0x02 clear and gives 2 (first blood: 0x102 for two legal men, else
//   nothing).
// - The TKO roll needs health_eff < 25 and takes no defender (chance_roll(att, null, 5)), with bits
//   0x20 / 0x40 / 0x80 instead of No Mercy's no-fall tests.
// - The `how` results are ORed into +0x4A; the states are 50 (bleeding) / 49 (0x31) through 0x800F5078.
s32 move_aftermath_check(Wrestler *w, Wrestler *att, Wrestler *d, s32 how) {
    u16 move_anim = mem_u16(A_MOVE_ANIMS + 1096u * (u32)(s32)(s8)w->move_slot + 2u * (u32)(s32)w->move_num);
    u32 bits = 0;
    d->tko_flags = 0;  // No Mercy's tko_flags
    d->fall_move = (s16)move_anim;  // No Mercy's fall_move
    if ((g_match_rules & match_rules::Bleeding) && !(d->bonus_flags & bonus_flags::Bled) && mem_s8(w->move + 9) != 0 &&
        mem_s8(d->attrs + offsetof(WrestlerAttrs, bleed_tendency)) != 0 && att->partner != d->slot && att->slot != d->slot && (s8)chance_roll(att, d, 4)) {
        bits = tko_flags::Bleeding;  // bleeding
        if (g_match_rules & match_rules::FirstBlood)  // first blood
            bits = (att->role_flags & d->role_flags & role_flags::Legal) ? (u32)(tko_flags::FirstBlood | tko_flags::Bleeding)
                                                                    : 0;
    }
    if ((g_match_rules & match_rules::Tko) && mem_s8(w->move + 10) != 0 && !(d->place_action_flags & place_action_flags::OnApron) &&
        !(d->meter_flags & meter_flags::FinisherMode) && (s16)wrestler_health_eff(d) < 25 &&
        (s8)chance_roll(att, nullptr, 5)) {
        bits |= tko_flags::TkoRoll;  // the TKO stagger
        if (att->partner == d->slot)
            bits |= tko_flags::FromPartnerOrSelf;
        if (att->slot == d->slot)
            bits |= tko_flags::FromPartnerOrSelf;
        if (att->meter_flags & meter_flags::FinisherMode)
            bits |= tko_flags::StayInByChance;
        if (!(att->role_flags & role_flags::Legal))
            bits |= tko_flags::FromOutsider;
    }
    if (!(bits & (tko_flags::TkoRoll | tko_flags::Bleeding)))
        return 0;
    switch ((s16)how) {
    case 0:
        if (d->state == state::SlumpedInCorner)
            bits |= tko_flags::FromSlump;
        break;
    case 1:
        bits |= tko_flags::FromLyingPose;
        break;
    case 2: {
        u8 pose = d->anim_player[7];  // the anim player's end pose
        d->end_pose = pose;
        if ((s8)pose >= 20) {
            bits |= tko_flags::FromLyingPose;
            if (pose & 0x1)
                d->pose_flags |= pose_flags::FaceDown;  // face down
            else
                d->pose_flags &= (u16)~pose_flags::FaceDown;
        }
        break;
    }
    default:
        break;
    }
    d->tko_flags |= (u16)bits;
    wrestler_set_state_free_now(d, (bits & tko_flags::Bleeding) ? state::BleedingStagger : state::TechnicalKnockoutStagger);
    return 1;
}

// N64 0x80132974: knocked down by a strike (state 0x30, through state_30_knocked_down with the context
// block). The striker is g_cur_rec_c (ctx +0x14).
// No Mercy: state_2D_knocked_down (0x80124AE4).
// - Takes the context block; the striker is rec_c.
// - The dive (strike_flags 0x800) moves, the reaction animations by the move's reaction kind
//   (6269-6277, 6308), the hit-bit animations and the apron fall (6581) are this game's.
// - Hit bits 0x1C00 go to 0x7B; step 1's in-ring fall over the top rope also goes to 0x7B.
// - Step 0: the damage (unless hit_flags 0x20000), then the fall animation:
//   - A dive (strike_flags 0x800): by its move number, 6345 / 6302 with hit bits 0x8000 and
//     0x80000 / 0x40000; or knocked back (0x38) with 0x64000 for some, else a 10 % chance in the ring.
//     + 1 with hit_flags 0x200000, mode 3.
//   - Else by hit_flags: 0x10000 the move's reaction animation; 0x8040 strike_reaction_anim; 0x2000 /
//     0x80 by the move's +0x17; 0x20 5890; 0x04 5890 (with 0x08 bit 0x200000 flipped); 0x10 the roll
//     of kind 18 (0x1700 / 0x1702); 0x01 kind 19 (0x1712 / 0x1713); 0x02 5907; 0x100 6348; 0x400000
//     6546; 0x200 the apron fall 6581 (facing into the ring, placed on the line); 0x1C00 to 0x7B.
//   - + 1 for a hit from behind without 0x4081C3; mode 2 with hit bits 0x13, else 3.
// - Step 1: past 3/4 of +0x42C frames when lying, pose_flags 0x2000; animations 5906 / 5888-5889 set
//   frame_flags 0x08 / 0x01, 6308-6309 and 6325-6326 misc_flags 0x20; without hit bits 0x13 the slide,
//   the bounds (in the ring with hit bits 0xA1C0 in the first 5 frames, not match type 0x20000, a
//   fall over the top rope via 0x8012D340 goes to 0x7B), then move_event 0x200.
void state_30_knocked_down_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *att = g_cur_rec_c;    // ctx +0x14: the striker (pair_other)
    if (w->state_step == 0) {
        // ? anim is s0, which the original does not set on some paths (moves outside the lists below,
        // a reaction kind outside 0-5): it keeps the value the caller left in s0.
        s32 anim = 0;
        if (!(w->hit_flags & hit_flags::NoDamage))
            apply_damage(att, att, w);
        w = g_cur_wrestler;
        if (w->strike_flags & strike_flags::Dive) {
            s32 move_num = att->move_num;
            s32 kind;  // 0: none, 1: the back fall, 2: 6345 with 0x88000, 3: knocked back
            if (move_num == 73 || move_num == 256 || move_num == 257 || move_num == 263 || move_num == 268 ||
                (move_num >= 271 && move_num < 274) || move_num == 275 || (move_num >= 278 && move_num < 282))
                kind = 1;
            else if (move_num == 265 || move_num == 266)
                kind = 2;
            else if (move_num == 261 || move_num == 262 || move_num == 264 || move_num == 269 || move_num == 274)
                kind = 3;
            else
                kind = 0;
            if (kind == 1) {
                w->hit_flags |= hit_flags::KnockedDown;
                if (mem_u32(att->move + 0x1C) & 0x40) {
                    anim = 6345;
                    w->hit_flags |= hit_flags::Reaction1;
                } else {
                    anim = 6302;
                    w->hit_flags |= hit_flags::Reaction0;
                }
            } else if (kind == 2) {
                anim = 6345;
                w->hit_flags |= (hit_flags::Reaction1 | hit_flags::KnockedDown);
            }
            if (kind == 3 || ((g_cur_wrestler->place_action_flags & place_action_flags::InRing) && (s8)chance_check(100))) {
                g_cur_wrestler->hit_flags |= (hit_flags::Reaction0 | hit_flags::NoDamage | hit_flags::KnockedBack);
                wrestler_set_state_now(g_cur_wrestler, state::KnockedBack);
                return;
            }
            if (g_cur_wrestler->hit_flags & hit_flags::FromBehind)
                anim++;
            wrestler_set_anim(g_cur_wrestler, (s16)anim, 3);
            g_cur_wrestler->state_step++;
            return;
        }
        if (w->hit_flags & hit_flags::MoveReaction) {
            switch ((u32)(s32)mem_s8(att->move + 0x11)) {  // the move's reaction kind
            case 0: anim = 6269; break;
            case 1: anim = 6271; break;
            case 2: anim = 6273; break;
            case 3: anim = 6275; break;
            case 4: anim = 6308; break;
            case 5: anim = 6277; break;
            default: break;
            }
        }
        w = g_cur_wrestler;
        if (w->hit_flags & (hit_flags::KnockedDown | hit_flags::CornerRebound))
            // a1 is not set here: apply_damage leaves it 0 (its spirit_update call); with NoDamage (0x20000) it is
            // whatever the caller left
            anim = strike_reaction_anim(w, 0);
        w = g_cur_wrestler;
        u32 hit = w->hit_flags;
        if (hit & hit_flags::StrongStrikeFall)
            anim = mem_s8(att->move + 0x17) * 2 + 6323;
        if (hit & hit_flags::RunningStrikeFront)
            anim = mem_s8(att->move + 0x17) + 6347;
        if (hit & hit_flags::CornerRunHit)
            anim = 5890;
        if (hit & hit_flags::CornerKnockdown) {
            anim = 5890;
            if (hit & hit_flags::CornerFromApron)
                w->hit_flags = (hit & hit_flags::FromBehind) ? (hit & ~(u32)hit_flags::FromBehind)
                                                             : (hit | hit_flags::FromBehind);
        }
        if (g_cur_wrestler->hit_flags & hit_flags::CornerStrike)
            anim = (s8)chance_roll(g_cur_wrestler, nullptr, 18) ? 0x1702 : 0x1700;
        if (g_cur_wrestler->hit_flags & hit_flags::UpsideDownStrike)
            anim = (s8)chance_roll(g_cur_wrestler, nullptr, 19) ? 0x1713 : 0x1712;
        w = g_cur_wrestler;
        hit = w->hit_flags;
        if (hit & hit_flags::UpsideDownFall)
            anim = 5907;
        if (hit & hit_flags::RunningWeaponFront)
            anim = 6348;
        if (hit & hit_flags::IntoWall)
            anim = 6546;
        if (hit & hit_flags::ApronFall) {  // a fall on the apron
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone);  // facing into the ring
            apron_line_pos(g_cur_wrestler, &g_cur_wrestler->pos);
            wrestler_set_anim(g_cur_wrestler, 6581, 2);
        } else if (hit & (hit_flags::OffApron | hit_flags::OffApronByRunner | hit_flags::OffApronByFloorStrike)) {
            wrestler_set_state_now(w, state::KnockedOverTopRope);
            return;
        } else {
            if (!(hit & (hit_flags::IntoWall | hit_flags::KnockedDown | hit_flags::RunningWeaponFront |
                         hit_flags::RunningStrikeFront | hit_flags::CornerRebound | hit_flags::UpsideDownFall |
                         hit_flags::UpsideDownStrike)) &&
                (hit & hit_flags::FromBehind))
                anim++;
            if (g_cur_wrestler->hit_flags & (hit_flags::CornerStrike | hit_flags::UpsideDownFall |
                                             hit_flags::UpsideDownStrike))
                wrestler_set_anim(g_cur_wrestler, (s16)anim, 2);
            else
                wrestler_set_anim(g_cur_wrestler, (s16)anim, 3);
        }
        g_cur_wrestler->state_step++;
        return;
    }
    if (w->state_step != 1)
        return;
    if ((s8)pose_lying(w)) {
        Wrestler *self = g_cur_wrestler;
        s32 three_quarters = (s32)((f64)(s32)self->anim_player[4] * 0.75);  // 0x80153178; the player's frame count
        if (!(self->anim_frame < (s16)three_quarters))
            self->pose_flags |= pose_flags::InMove;
    }
    w = g_cur_wrestler;
    if (w->anim_id == 5906)
        w->frame_flags |= frame_flags::HeldUpsideDown;
    if ((u32)((u16)g_cur_wrestler->anim_id - 5888) < 2)
        g_cur_wrestler->frame_flags |= frame_flags::CornerSlumped;
    w = g_cur_wrestler;
    if ((u32)((u16)w->anim_id - 6308) < 2 || (u32)((u16)w->anim_id - 6325) < 2)
        w->misc_flags |= misc_flags::KnockdownCue;
    if (!(g_cur_wrestler->hit_flags & (hit_flags::CornerStrike | hit_flags::UpsideDownFall |
                                       hit_flags::UpsideDownStrike))) {
        wrestler_slide(g_cur_wrestler, 4.0f);
        if (!(g_cur_wrestler->hit_flags & (hit_flags::CornerStrike | hit_flags::UpsideDownFall |
                                           hit_flags::UpsideDownStrike))) {
            u16 sides = (u16)keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
            if (sides != 0) {
                w = g_cur_wrestler;
                if ((w->place_action_flags & place_action_flags::InRing) &&
                    (w->hit_flags & (hit_flags::KnockedDown | hit_flags::StrongStrikeFall |
                                     hit_flags::RunningWeaponFront | hit_flags::RunningStrikeFront |
                                     hit_flags::CornerRebound)) &&
                    w->anim_frame < 5 && !(g_match_type & match_type::Cage) && (s8)knockdown_dir_from_zone(w, sides)) {
                    wrestler_set_state_now(g_cur_wrestler, state::KnockedOverTopRope);
                    return;
                }
            }
        }
    }
    move_event(ctx, 512);
}

// N64 0x80132F80: the knockdown fall animation for the hit's reaction bits.
// No Mercy: strike_reaction_anim (0x801250C4). Three reaction bits (0x40000-0x100000) and this game's
// animations; from the front 0x40000 is tested last, so it wins over the others; + 8 below 100 health
// (No Mercy + 14); returns an s16.
// - Hit from behind (0x200000): 6303 / 6305 / 6307 for 0x40000 / 0x80000 / 0x100000 (the last set wins).
// - Else 6304 / 6306 / 6302 for 0x80000 / 0x100000 / 0x40000 (in that order).
// - `fallback` when none; + 8 below 100 health.
s16 strike_reaction_anim(Wrestler *w, s32 fallback) {
    u32 reaction_bits = w->hit_flags;
    s32 anim = fallback;
    if (reaction_bits & hit_flags::FromBehind) {  // from behind
        if (reaction_bits & hit_flags::Reaction0) anim = 6303;
        if (reaction_bits & hit_flags::Reaction1) anim = 6305;
        if (reaction_bits & hit_flags::Reaction2) anim = 6307;
    } else {
        if (reaction_bits & hit_flags::Reaction1) anim = 6304;
        if (reaction_bits & hit_flags::Reaction2) anim = 6306;
        if (reaction_bits & hit_flags::Reaction0) anim = 6302;
    }
    if (w->health < 100)
        anim += 8;
    return (s16)anim;
}

// N64 0x80138A88: a strong strike's push out of the bodies it overlaps: wrestler_push_apart (mode 1)
// with scale 2 up to the animation's hold frame (+0x431), then 4; past it an end pose (+0x42F) of
// 18-47 or 2 sets pose_flags 0x6000.
// No Mercy: strike_slide (0x8012C0D8). The end-pose range starts at 18 (No Mercy 20); returns
// wrestler_push_apart's result.
s8 strike_slide(Wrestler *w) {
    f32 scale;
    if (!(w->anim_player[9] < w->anim_frame)) {  // the anim player's hold frame
        scale = 2.0f;
    } else {
        scale = 4.0f;
        u8 pose = w->anim_player[7];  // the anim player's end pose
        if ((u32)(pose - 18) < 30 || pose == 2)
            w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
    }
    return wrestler_push_apart(w, scale, 0, -1, 1);
}

// N64 0x80139F38: the ring side an angle (4096 a turn) points at: ((angle + 4608) >> 10) & 3.
// No Mercy: angle_to_side (0x8012E1B4). No difference found.
s32 angle_to_side(s32 angle) {
    s32 shifted = angle + 4608;
    if (shifted < 0)
        shifted += 1023;
    return (shifted >> 10) & 3;
}

// N64 0x8013CA68: the animation of the wrestler's current move: the u16 table 0x80168440
// (by the move animation code, +0x44A) plus `variant` plus 6619, cut to an s16.
// No Mercy: move_anim_id (0x80130878). The table is read as u16 (lhu) and the base is 6619 (No Mercy
// 13090); the sum is truncated to s16 on return.
s16 move_anim_id(Wrestler *w, s32 variant) {
    // 0x80168440: the move animation table (No Mercy's A_MOVE_ANIM_BASES), indexed by +0x44A (lh)
    u16 base = mem_u16(A_STYLE_ANIMS + (u32)(2 * (s32)w->move_anim));
    return (s16)(base + (variant + 6619));
}

// N64 0x8013EC88: clears the second entry (the frame before) of the slot's held and pressed button histories,
// so input_press_kind counts a hold only from the first frame of the state that calls this (0x22, 0x53).
// No Mercy: input_history_clear (0x80132AC0). No difference found (the input entries are at
// 0x80166EB0, 0x36 bytes a slot: held history +0x00, pressed history +0x14).
void input_history_clear(s8 slot) {
    u32 entry = A_INPUT + 0x36u * (u32)(s32)slot;  // the slot's input entry (No Mercy's g_input[slot])
    mem_w16(entry + 0x02, 0);  // held_hist[1]
    mem_w16(entry + 0x16, 0);  // pressed_hist[1]
}

// N64 0x8013ECC0: how A / B was pressed, from the slot's button history.
// No Mercy: input_press_kind (0x80132AE8). No difference found.
// - *out = 0x01 when A or B was held through the last 8 history entries (a hold; 0x11 with both),
// - 0 when A or B is down now but not through those 8 entries,
// - or 0x02 when neither is down now (a tap; set even when entries 1-9 hold no recent press),
// - with 0x04 for A, 0x08 for B and 0x20 when a d-pad direction was held with it.
void input_press_kind(s8 slot, u8 *out) {
    // The callers pass a third argument (a2 = 0) that is not read.
    u32 entry = A_INPUT + 0x36u * (u32)(s32)slot;  // held_hist[10] +0x00, held +0x28
    *out = 0;
    if (mem_u16(entry + 0x28) & (btn::A | btn::B)) {
        s16 n = 0;
        while (n < 8 && (mem_u16(entry + 2u * (u32)(s32)n) & (btn::A | btn::B)))
            n++;
        if (n < 8)
            return;
        u8 prior_kind = *out;
        *out = prior_kind | 0x01;
        if ((mem_u16(entry + 0x28) & (btn::A | btn::B)) == (btn::A | btn::B))
            *out = prior_kind | 0x11;
        if (mem_u16(entry + 0x28) & btn::A)
            *out |= 0x04;
        if (mem_u16(entry + 0x28) & btn::B)
            *out |= 0x08;
        if (mem_u16(entry + 0x28) & btn::DPad)
            *out |= 0x20;
        return;
    }
    *out = 2;
    for (s16 i = 1; i < 10; i++) {
        u32 hist = entry + 2u * (u32)(s32)i;
        if (!(mem_u16(hist) & (btn::A | btn::B)))
            continue;
        if (mem_u16(hist) & btn::A)
            *out |= 0x04;
        if (mem_u16(hist) & btn::B)
            *out |= 0x08;
        if (mem_u16(hist) & btn::DPad)
            *out |= 0x20;
        return;
    }
}

// N64 0x8013F314: the timed-press tracker behind the R / L / A counters (per slot a frame counter
// at 0x80166CF8 and bits at 0x80166D00).
// No Mercy: timed_press_check (0x80132FFC). The state bits come from states 0x36 / 0x35 / 0x38 and
// the roll kinds are 14-17 (No Mercy 12-15); ops 0 and 1 fall through to the common tail (which
// returns 0) instead of returning directly.
// - Op 0 clears bit 0x01 ("checked this frame").
// - Op 1 records the frame's buttons: a new press of A / R / L restarts the counter with its bit
//   (0x08 R, 0x10 L, else 0x04 A), a held one counts it up, nothing held clears the bits; then sets
//   0x01 and a state bit (0x100 in 0x36 off balance, 0x20 / 0x40 in 0x35 dazed by step, 0x80 in 0x38
//   knocked back).
// - Ops 2 / 3 / 4: R / L / A recorded and held fewer than 3 frames; then, unless role_flags 0x01, a
//   chance_roll of kind 14-17 by the state bit decides.
s32 timed_press_check(Wrestler *w, u16 held, u16 pressed, s32 op) {
    const u32 counter = 0x80166CF8 + 2u * (u32)(s32)w->slot;  // frames held since the press (s16)
    const u32 bits = 0x80166D00 + 2u * (u32)(s32)w->slot;     // the recorded button and state bits
    s32 in_time = 0;
    switch ((s16)op) {
    case 0:
        mem_w16(bits, mem_u16(bits) & 0xFFFE);
        break;
    case 1: {
        if (pressed & (btn::A | btn::L | btn::R)) {
            mem_w16(counter, 0);
            u16 new_bit;
            if (pressed & btn::R)
                new_bit = 8;
            else if (pressed & btn::L)
                new_bit = 16;
            else
                new_bit = 4;
            mem_w16(bits, new_bit);
        }
        if (held & (btn::A | btn::L | btn::R)) {
            bool counting = false;
            if ((held & btn::R) && (mem_u16(bits) & 0x8))
                counting = true;
            else if ((held & btn::L) && (mem_u16(bits) & 0x10))
                counting = true;
            else if ((held & btn::A) && (mem_u16(bits) & 0x4))
                counting = true;
            if (counting)
                mem_w16(counter, (u16)(mem_u16(counter) + 1));
        } else {
            mem_w16(bits, 0);
        }
        mem_w16(bits, mem_u16(bits) | 1);
        u16 state_bit = 0;
        if (w->state == state::OffBalance)
            state_bit = 256;
        else if (w->state == state::Dazed)
            state_bit = (w->state_step == 1) ? 32 : 64;
        else if (w->state == state::KnockedBack)
            state_bit = 128;
        mem_w16(bits, mem_u16(bits) | state_bit);
        break;
    }
    case 2:  // R
        if ((mem_u16(bits) & 0x8) && mem_s16(counter) < 3)
            in_time = 2;
        break;
    case 3:  // L
        if ((mem_u16(bits) & 0x10) && mem_s16(counter) < 3)
            in_time = 2;
        break;
    case 4:  // A
        if ((mem_u16(bits) & 0x4) && mem_s16(counter) < 3)
            in_time = 2;
        break;
    default:  // the switch is on op as unsigned (sltiu 5): negative ops land here too
        break;
    }
    if (w->role_flags & role_flags::RingsideAlly)
        return 0;
    if (in_time == 0)
        return 0;
    u16 tracked = mem_u16(bits);
    if (!(tracked & 1))
        return 0;
    s32 kind;
    bool kind_set = false;
    if (tracked & 0x20) { kind = 14; kind_set = true; }
    if (tracked & 0x40) { kind = 15; kind_set = true; }
    if (tracked & 0x80) { kind = 16; kind_set = true; }
    if (tracked & 0x100) { kind = 17; kind_set = true; }
    if (!kind_set) {
        // ? With none of 0x20-0x100 set the original passes whatever its caller left in t1 (not an
        // argument register; never set in this function). No Mercy's decomp uses its lowest kind there.
        WM_UNDECOMPILED("timed_press_check: chance_roll kind from the caller's t1");
        kind = 0;
    }
    return (u8)chance_roll(w, nullptr, (s32)(s16)kind) ? 1 : 0;
}

// N64 0x80149CB0: B held from standing picks the strike.
// No Mercy: input_b (0x8013E4C4). The downed check is place_action_flags 0x200 within 100 (No Mercy
// action_flags Down within 120) giving 40 / 0x6C; the break-up check tests the opponent's +0x58 bits (0x01
// without 0x10) before the range check (No Mercy stay_flags / action_flags after it); up on the cage the
// strike 0xB2 is taken whatever the opponent's place.
// - Clears pose_flags 0x80; nothing without B held.
// - In the ring or on the floor (0x28), sharing the place with the opponent: a downed opponent
//   (place_action_flags 0x200) within 100 and facing it within 341 gives 40 (holding a weapon, weapon_flags 0x01) or
//   0x6C; an opponent with +0x58 0x01 and not 0x10 within 120 and facing within 512 gives 41 (break up).
// - Else the strike 0x22 (pose_flags 0x80 when coming from the taunt 0x1B).
// - On the apron (0x10) the apron strike; on the cage (0x80) 0xB2.
s32 input_b(u32 ctx) {
    (void)ctx;  // the context block: self +0x08, opponent +0x0C, buttons +0x1C
    g_cur_wrestler->pose_flags &= (u16)~pose_flags::FromTaunt;
    if (!(g_cur_buttons & btn::B))
        return 0;
    Wrestler *w = g_cur_wrestler;
    u16 place = w->place_action_flags;
    s32 new_state;
    if (place & (place_action_flags::InRing | place_action_flags::OnFloor)) {  // in the ring / on the floor
        if (place & g_cur_opponent->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)) {
            s32 angle;
            if (g_cur_opponent->place_action_flags & place_action_flags::Down) {  // down
                if ((u8)body_in_reach(g_cur_wrestler, g_cur_opponent, 100.0f, &angle, 0)) {
                    lying_anim_check(g_cur_opponent, nullptr);
                    angle = abs_i(angle_diff(g_cur_wrestler->facing, angle));  // angle_diff
                    if (angle < 341) {
                        w = g_cur_wrestler;
                        new_state = (w->weapon_flags & weapon_flags::HoldingWeapon) ? state::WeaponGroundAttack
                                                                            : state::BareHandedGroundAttack;
                        wrestler_set_state_now(w, new_state);
                        return 1;
                    }
                }
            }
            Wrestler *o = g_cur_opponent;
            if ((g_cur_wrestler->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)) &&
                (o->hold_flags & hold_flags::Holding) && !(o->hold_flags & hold_flags::RearHold)) {
                if ((u8)body_in_reach(g_cur_wrestler, g_cur_opponent, 120.0f, &angle, 1)) {
                    angle = abs_i(angle_diff(angle, g_cur_wrestler->facing));  // angle_diff
                    if (angle < 512) {
                        wrestler_set_state_now(g_cur_wrestler, state::BreakUpPinOrHold);
                        return 1;
                    }
                }
            }
        }
        w = g_cur_wrestler;
        if (w->state == state::Taunt)
            w->pose_flags |= pose_flags::FromTaunt;
        wrestler_set_state_now(g_cur_wrestler, state::Strike);
        return 1;
    }
    if (place & place_action_flags::OnApron) {  // on the apron
        apron_strike_start(ctx);
        return 1;
    }
    if (place & place_action_flags::CageWall) {  // on the cage
        wrestler_set_state_now(w, state::CageWallStrike);
        return 1;
    }
    return 0;
}

// N64 0x80149E84: B on the apron (or A, from input_a, with trait StyleShoot) picks the apron strike.
// No Mercy: apron_strike_start (0x8013E6C0). An opponent "elsewhere" is place_action_flags 0x20 only (No Mercy
// floor or raised places); the angle to the opponent is the context block's +0x38.
// - The d-pad toward the ring (0x8014E638 by ring_zone) gives 0x1F, away (0x8014E630) 0x20.
// - Else at an opponent in the ring (0x08) 0x1F, on the floor (0x20) 0x20.
// - Against an opponent on the apron (0x10) the strike along the apron 0x21 (pose_flags 0x04 by the side).
// - Else no state.
void apron_strike_start(u32 ctx) {
    Wrestler *w = g_cur_wrestler;
    u32 zone_offset = 2u * (u32)(s32)w->ring_zone;
    u16 buttons = g_cur_buttons;
    s32 new_state;
    if (mem_u16(A_SIDE_IN_DPAD + zone_offset) & buttons) {  // d-pad toward the ring by zone (No Mercy A_SIDE_IN_DPAD)
        new_state = state::ApronStrikeIntoRing;
    } else if (mem_u16(A_SIDE_DPAD + zone_offset) & buttons) {  // d-pad away by zone (No Mercy A_SIDE_DPAD)
        new_state = state::ApronStrikeDownToFloor;
    } else {
        u16 opponent_place = g_cur_opponent->place_action_flags;
        if (opponent_place & place_action_flags::InRing) {
            new_state = state::ApronStrikeIntoRing;
        } else if (opponent_place & place_action_flags::OnFloor) {
            new_state = state::ApronStrikeDownToFloor;
        } else if (opponent_place & place_action_flags::OnApron) {
            w->pose_flags &= (u16)~pose_flags::CounterClockwise;
            if (angle_diff(g_cur_wrestler->facing, mem_s32(ctx + 0x38)) <= 0)  // angle_diff to the opponent
                g_cur_wrestler->pose_flags |= pose_flags::CounterClockwise;
            w = g_cur_wrestler;
            new_state = state::ApronStrikeAlongApron;
        } else {
            return;
        }
    }
    wrestler_set_state_now(w, new_state);
}

// N64 0x800EF3D8: the running strike (state 0x07): hands the context block to the running-strike body at
// 0x8013005C, which takes it as an argument.
// No Mercy: state_07_running_shoulder_block (0x80122D24). The whole No Mercy handler is the callee here
// (0x8013005C: moves 192 / 196 / 200 / 204 and the follow-up step 1, as No Mercy's); this function is only the
// no-argument wrapper the state table calls.
void state_07_running_shoulder_block() {
    state_07_running_shoulder_block_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF664: a strike off the corner's rebound (state 0x1A): hands the context block to the body at
// 0x8012FE34.
// No Mercy: state_1A_corner_rebound_strike (0x80122B6C). The whole No Mercy handler is the callee here
// (0x8012FE34: move 207, anim mode 2, as No Mercy's); this function is only the wrapper.
void state_1A_corner_rebound_strike() {
    state_1A_corner_rebound_strike_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F055C: a strike from the apron (states 0x1F / 0x20 / 0x21): hands the context block to the body
// at 0x801304B0.
// No Mercy: state_1F_apron_strike_into_ring (0x80123058). The whole No Mercy handler is the callee here
// (0x801304B0: moves 218 / 219, as No Mercy's); this function is only the wrapper.
void state_1F_apron_strike_into_ring() {
    state_1F_apron_strike_into_ring_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F057C: the A / B action start (state 0x22): hands the context block to the body at 0x80130730.
// No Mercy: state_22_strike (0x80123288). The whole No Mercy handler is the callee here (0x80130730:
// input_history_clear, walk_step, input_press_kind, as No Mercy's); this function is only the wrapper.
void state_22_strike() {
    state_22_strike_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F059C: the strong strike (state 0x23): hands the context block to the body at 0x80130DAC.
// No Mercy: state_23_strong_strike (0x801237A4). The whole No Mercy handler is the callee here
// (0x80130DAC: moves 190 / 188 / 186, as No Mercy's); this function is only the wrapper.
void state_23_strong_strike() {
    state_23_strong_strike_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F05BC: the strike at a runner coming head-on, whipped or not (state 0x24): hands the context block
// to the body at 0x80130FE8.
// No Mercy: state_24_strike_at_runner (0x8012394C). The whole No Mercy handler is the
// callee here (0x80130FE8: move 205, strike_land with 4, as No Mercy's); this function is only the wrapper.
void state_24_strike_at_runner() {
    state_24_strike_at_runner_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F061C: breaking up a pin or hold (states 0x29 / 0x2A): hands the context block to the body at
// 0x80131C40.
// No Mercy: state_29_break_up_pin_or_hold (0x801241E0). The whole No Mercy handler is the callee here
// (0x80131C40: hit test kind 20, ends in move_event); this function is only the wrapper.
void state_29_break_up_pin_or_hold() {
    state_29_break_up_pin_or_hold_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F063C: the strike at an opponent slumped in the corner (state 0x2B): hands the context block to
// the body at 0x80131F10.
// No Mercy: state_2B_strike_at_opponent_slumped_in_corner (0x801244C0). The whole No Mercy handler is the
// callee here (0x80131F10: hit test kind 21, strike_land with 0x1000, as No Mercy's); this function is only
// the wrapper.
void state_2B_strike_at_opponent_slumped_in_corner() {
    state_2B_strike_at_opponent_slumped_in_corner_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F065C: the strike at an opponent held upside down (state 0x2C): hands the context block to the
// body at 0x80132128.
// No Mercy: state_2C_strike_at_opponent_held_upside_down (0x801245F0). The whole No Mercy handler is the
// callee here (0x80132128: hit test kind 22, strike_land with 0x2000); this function is only the wrapper.
void state_2C_strike_at_opponent_held_upside_down() {
    state_2C_strike_at_opponent_held_upside_down_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F06BC: the technical knockout stagger (state 0x31).
// No Mercy: state_2E_tko_check (0x800E7778).
// - Step 0 first calls spirit_update(w, 0, 5); a stagger from the lying pose sets step 2 and update_flags 0x01
//   inline (No Mercy wrestler_set_step).
// - The stagger animations are 6329 (slump) / 6330 / 6331 by pose_flags 0x02, with no strong-strike table.
// - No spirit_update in step 3.
// - The count runs up from 0 to 61 (No Mercy down from 60); after the count three more things set
//   tko_flags 0x10 (place_action_flags 0x20 without match rule 0x100, role_flags without 0x08, match_play_stopped)
//   and any of tko_flags 0xB0 gets up (step 7).
// - Step 6 has one sound at anim frame 41 and end_flags 0x40 on the last frame, no fall count branch.
// - Step 7's move_event is 0 (No Mercy 0x200).
// This game's steps:
// - Every frame: bounds (scale 2, joints 0xFFFFE).
// - Step 0: spirit_update(w, 0, 5); from the lying pose (tko_flags 0x08) straight to step 2; else the
//   stagger (6329 with tko_flags 0x04, else 6330 / 6331 from behind), mode 3.
// - Step 1: when the animation ends, the end pose and lying flags, step 2.
// - Step 2: busy (place_action_flags 0x01), the lying animation from the end-pose table 0x8014ED18 (mode 1).
// - Step 3: starts to get up (6332 / 6333 face down), mode 6.
// - Step 4: when it ends, holds (6334 / 6335), the count from 0, tko_count + 1, and scratch_flags 0x01
//   (with tko_flags 0x40 only on a 500 chance).
// - Step 5: mashing (A / B / L / R with scratch_flags 0x01) can set tko_flags 0x10; after 61 frames the
//   checks above, then gets up (6338 / 6339, step 7) or fails (6336 / 6337, step 6).
// - Step 6: the sound at frame 41, end_flags 0x40 on the last frame, move_event 512.
// - Step 7: move_event 0.
// The pose_flags meanings (0x02 from behind, 0x01 face down) are No Mercy's; this asm only proves the bit tests.
void state_31_technical_knockout_stagger() {
    Wrestler *w = g_cur_wrestler;
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    switch ((u32)(s32)w->state_step) {
    case 0: {
        spirit_update(w, 0, 5);
        u16 tko_bits = w->tko_flags;  // tko_flags (No Mercy +0x92)
        if (tko_bits & tko_flags::FromLyingPose) {  // from the lying pose
            w->state_step = 2;
            w->update_flags |= update_flags::RunAgain;
            return;
        }
        s32 anim;
        if (tko_bits & tko_flags::FromSlump)  // from a slump
            anim = 6329;
        else
            anim = (w->pose_flags & pose_flags::FromBehind) ? 6331 : 6330;  // from behind
        wrestler_set_anim(w, anim, 3);
        w->state_step = w->state_step + 1;
        return;
    }
    case 1:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        pose_lying_set_flags(w);
        w->state_step = w->state_step + 1;
        w->update_flags |= update_flags::RunAgain;
        return;
    case 2:
        w->place_action_flags |= place_action_flags::Busy;  // busy (No Mercy action_flags 0x01)
        // the lying animation by end pose (No Mercy's A_LYING_ANIMS table)
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)(s32)(s8)w->end_pose), 1);
        w->state_step = w->state_step + 1;
        return;
    case 3:
        wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 6333 : 6332, 6);  // face down : face up
        w->state_step = w->state_step + 1;
        return;
    case 4:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 6335 : 6334, 6);
        w->count_timer = 0;
        w->tko_count = (s16)((u16)w->tko_count + 1);  // tko_count (No Mercy's)
        if (!(w->tko_flags & tko_flags::StayInByChance) || (u8)chance_check(500) != 0)
            w->scratch_flags |= 0x1;
        w->state_step = w->state_step + 1;
        return;
    case 5:
        if ((w->scratch_flags & 0x1) && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R)) &&
            (u8)chance_roll(w, nullptr, 6) != 0)
            w->tko_flags |= tko_flags::StayedIn;  // stays in
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 61)
            return;
        if ((w->place_action_flags & place_action_flags::OnFloor) && !(g_match_rules & match_rules::FallsCountAnywhere))
            w->tko_flags |= tko_flags::StayedIn;
        if (!(w->role_flags & role_flags::Legal))
            w->tko_flags |= tko_flags::StayedIn;
        if ((u8)match_play_stopped() != 0)  // ? No Mercy's match_play_stopped (that set NoFall there)
            w->tko_flags |= tko_flags::StayedIn;
        if (w->tko_flags & (tko_flags::FromOutsider | tko_flags::FromPartnerOrSelf | tko_flags::StayedIn)) {
            // gets up (6338 / 6339 face down)
            w->state_step = 7;
            wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 6339 : 6338, 6);
        } else {
            // the stop: fails to get up (6336 / 6337 face down)
            w->state_step = w->state_step + 1;
            wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 6337 : 6336, 6);
        }
        return;
    case 6:
        if (w->anim_frame == 41)
            host_sfx_slot(w->slot, 2);
        if (w->anim_frames_left == 1)
            w->end_flags |= end_flags::Tko;  // the TKO
        move_event(A_CUR_SLOT, 512);
        return;
    case 7:
        move_event(A_CUR_SLOT, 0);
        return;
    default:
        return;
    }
}

// N64 0x800F1684: knocked back by a strike (state 0x38).
// No Mercy: state_35_knocked_back (0x800E873C).
// - The damage is skipped on hit_flags 0x20000 and is apply_damage(rec_c, rec_c, w).
// - The animations are this game's: 6545 for 0x400000 with no front/back + 1, 5886 for 0x20, else
//   6279 / 6281 / 6283 for 0x40000 / 0x80000 / 0x100000, the last set bit winning.
// - No sound with the wall animation (6545), no drape over the ropes, no raised-place edge branch; the bounds
//   joints are 46.
// - The fall over the top rope is knockdown_dir_from_zone to 0x7B; the corner slump (0x18) is tried at any frame
//   in the ring, not only in the first 10.
// This game's steps:
// - Step 0: the damage (unless hit_flags 0x20000), the stagger animation (+ 1 with hit_flags 0x200000
//   except for 6545), mode 3.
// - Step 1: the timed press (mode 1), the slide (4); unless strike_flags 0x20000, the bounds (scale 2,
//   joints 46). Against a wall in the ring (place_action_flags 0x08):
//   - within 10 frames and not match type 0x20000, the wall knockdown (knockdown_dir_from_zone) goes over the ropes
//     (0x7B);
//   - else at a free corner (nearest_corner, into dir) facing under 768 or over 1280 off its angle, the
//     slump (0x18; pose_flags bit 0 when 768 or more off).
//   - Otherwise move_event 0x200.
void state_38_knocked_back() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        // ? anim is s1, which the original does not set when hit_flags has none of 0x400000 / 0x20 /
        // 0x40000 / 0x80000 / 0x100000: it keeps the value the caller left in s1.
        s32 anim = 0;
        if (!(w->hit_flags & hit_flags::NoDamage))
            apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        u32 hit_bits = w->hit_flags;
        if (hit_bits & hit_flags::IntoWall) {
            anim = 6545;
        } else {
            if (hit_bits & hit_flags::CornerRunHit) {
                anim = 5886;
            } else {
                if (hit_bits & hit_flags::Reaction0)
                    anim = 6279;
                if (hit_bits & hit_flags::Reaction1)
                    anim = 6281;
                if (hit_bits & hit_flags::Reaction2)
                    anim = 6283;
            }
            if (w->hit_flags & hit_flags::FromBehind)  // hit from the front / back
                anim = anim + 1;
        }
        wrestler_set_anim(w, (s16)anim, 3);
        w->state_step = w->state_step + 1;
        return;
    }
    case 1: {
        timed_press_check(w, g_cur_buttons, g_cur_pressed, 1);
        wrestler_slide(w, 4.0f);
        if (w->strike_flags & strike_flags::CornerSlumped) {
            move_event(A_CUR_SLOT, 512);
            return;
        }
        u16 wall_sides = (u16)keep_in_bounds_self(w, 2.0f, 0, 46);
        if (wall_sides == 0 || !(w->place_action_flags & place_action_flags::InRing)) {  // no wall, or not in the ring
            move_event(A_CUR_SLOT, 512);
            return;
        }
        if (w->anim_frame < 11 && !(g_match_type & match_type::Cage)) {
            if ((u8)knockdown_dir_from_zone(w, wall_sides)) {  // a wall knockdown (No Mercy knockdown_dir_from_zone)
                wrestler_set_state_now(w, state::KnockedOverTopRope);  // (No Mercy wrestler_set_state_now)
                return;
            }
        }
        w->dir = (s16)nearest_corner(w, nullptr, 0);  // the nearest corner (No Mercy nearest_corner)
        if (w->dir == ring_corner::None) {
            move_event(A_CUR_SLOT, 512);
            return;
        }
        if (!(u8)corner_free(w)) {
            move_event(A_CUR_SLOT, 512);
            return;
        }
        // corner-in angles (No Mercy A_CORNER_IN_ANGLES); angle_diff: No Mercy angle_diff
        s32 corner_diff = abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir), w->facing));
        if ((u32)(corner_diff - 768) < 513) {
            move_event(A_CUR_SLOT, 512);
            return;
        }
        if (corner_diff < 768)
            w->pose_flags &= (u16)~pose_flags::FaceDown;
        else
            w->pose_flags |= pose_flags::FaceDown;
        w->run_flags = 0;
        wrestler_set_state_now(w, state::SlumpedInCorner);
        return;
    }
    default:
        return;
    }
}

// N64 0x800F1DE4: a hit taken through the block (state 0x50).
// No Mercy: state_4D_block_hit (0x800E8D28). Step 1's hurt is generic move 3 (wrestler_set_generic_move) and
// apply_damage(w, w, w) (No Mercy: hit_move_copy and spirit_exchange to spirit); the return to the block
// is wrestler_set_state_now(w, 79); no ladder step 4.
// - Steps 0 / 2: the hit animation (anim_pick 3), mode 1.
// - Step 1: bounds (scale 1, joints 2); at the end, generic move 3 hurts it, the block pose (anim_pick 2,
//   mode 3), back to the block (0x4F) step 1 with count_timer 100.
// - Step 3: the same without the hurt.
void state_50_block_hit() {
    switch (g_cur_wrestler->state_step) {
    case 0:
    case 2: {
        s16 anim = anim_pick(A_CUR_SLOT, 3, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
        return;
    }
    case 1: {
        keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 3);  // generic move 3 (No Mercy wrestler_set_generic_move)
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
        s16 anim = anim_pick(A_CUR_SLOT, 2, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        wrestler_set_state_now(g_cur_wrestler, state::Blocking);  // (No Mercy wrestler_set_state_now)
        g_cur_wrestler->count_timer = 100;
        g_cur_wrestler->state_step = 1;
        return;
    }
    case 3: {
        keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        s16 anim = anim_pick(A_CUR_SLOT, 2, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        wrestler_set_state_now(g_cur_wrestler, state::Blocking);  // (No Mercy wrestler_set_state_now)
        g_cur_wrestler->count_timer = 100;
        g_cur_wrestler->state_step = 1;
        return;
    }
    default:
        return;
    }
}

// N64 0x800F284C: the ground attack at a downed opponent (states 0x28, 0x6C, 0x6D): hands the context
// block to the body at 0x801313EC, which takes it as an argument.
// No Mercy: state_28_weapon_ground_attack (0x80123BD4). The whole No Mercy handler is the callee here
// (0x801313EC, state_28_weapon_ground_attack_body, reading self at ctx +0x08); this
// function is only the no-argument wrapper the state table calls.
void state_28_weapon_ground_attack() {
    state_28_weapon_ground_attack_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4C70: a strike at an opponent on the cage wall (state 0xB0): hands the context block to its
// worker (state_B0_strike_at_opponent_on_cage_wall_body, 0x80132558).
// No Mercy: state_C9_strike_at_cage_wall (0x80124850). The No Mercy handler is the callee here; this
// function is only the no-argument wrapper the state table calls.
void state_B0_strike_at_opponent_on_cage_wall() {
    state_B0_strike_at_opponent_on_cage_wall_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F67DC: counts a statistic for w.
// No Mercy: stats_count (0x800EC990). Not the same function: No Mercy's adds to the attacker / pair cells
// of three 4 x 4 u16 tables by kind and takes the defender; this one takes a statistic number and counts
// it per slot.
// - The statistic is kind, or when kind is 0 the one its move_num maps to (u8 table at 0x8014D0C8; 87
//   there: by the move and the wrestler's +0x30 bit 0x02 / whether the move's slot is w's own); it is
//   kept at +0x44E.
// - Then the slot's u32 counter for it (87 eight-byte entries per slot at 0x8009F2D0) goes up by one,
//   saturating. 87 counts nothing.
void stats_slot_count(Wrestler *w, s32 kind) {
    s32 stat;
    if ((s16)kind != 0) {
        stat = kind;
        w->stat_kind = (s16)stat;
    } else {
        s32 move_num = w->move_num;
        stat = mem_u8(0x8014D0C8u + (u32)move_num);  // the statistic of each move number
        if (stat != 87) {
            w->stat_kind = (s16)stat;
        } else {
            if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleHybrid) {
                switch ((s16)(move_num - 45)) {  // jump table 0x8014F848
                case 0: case 2: case 5: case 7: case 10: case 12: case 15: case 17: case 20: case 22:
                    stat = 9;
                    break;
                default:
                    break;
                }
            } else {
                switch ((s16)(move_num - 45)) {  // jump table 0x8014F8A8
                case 0: case 5: case 10: case 15:
                    stat = 11;
                    break;
                case 2: case 7: case 12: case 17:
                    stat = 27;
                    break;
                default:
                    break;
                }
            }
            switch ((s16)(move_num - 236)) {  // jump table 0x8014F8F0
            case 0: case 2: case 8: case 10:
                stat = ((s8)w->move_slot != w->slot) ? 47 : 46;
                break;
            case 4: case 6: case 12: case 14:
                stat = ((s8)w->move_slot != w->slot) ? 49 : 48;
                break;
            default:
                break;
            }
            w->stat_kind = (s16)stat;
        }
    }
    stat = (s16)stat;
    if (stat == 87)
        return;
    // the slot's counters (No Mercy's stats tables; stats_clear clears them)
    u32 cell = A_MOVE_STATS + 8u * (u32)(87 * (s32)w->slot + stat);
    u32 count = mem_u32(cell);
    if (count < 0xFFFFFFFFu)
        mem_w32(cell, count + 1);
}

// N64 0x8012F930: where `other` is around w: clears pose_flags 0x02 / 0x04, then sets 0x02 when the angle
// from w's point_120 to other's is a quarter turn (1024) or more off w's facing, and 0x04 when
// angle_diff(facing, that angle) is negative. angle_diff runs twice.
// No Mercy: relative_side (0x801225CC). The angle is word 3 of vec_xz_offset's record (No Mercy angle_to);
// otherwise no difference found.
void relative_side(Wrestler *w, Wrestler *other) {
    w->pose_flags &= (u16)~(pose_flags::FromBehind | pose_flags::CounterClockwise);
    f32 toward[4];  // sp+16: vec_xz_offset's record, the angle (an s32) in word 3
    vec_xz_offset(&w->point_120, &other->point_120, toward);
    s32 angle;
    std::memcpy(&angle, &toward[3], 4);
    if (!(abs_i(angle_diff(w->facing, angle)) < 1024))  // angle_diff: No Mercy angle_diff
        w->pose_flags |= pose_flags::FromBehind;
    if (angle_diff(w->facing, angle) < 0)
        w->pose_flags |= pose_flags::CounterClockwise;
}

// N64 0x80132558: a strike at an opponent on the cage wall (6527, generic move 74), from the context block.
// No Mercy: state_C9_strike_at_cage_wall (0x80124850). Takes the context block (self at +0x08, slot at
// +0x00); the animation is 6527 and the move 74; the slot's frame bit is cleared in step 0 (No Mercy: each
// frame of step 1); the hit test is strike_hit_test(w, 23) with strike_land flags 0x80000; the strike_land
// target is a record from the slot.
// - Step 0: the slot's frame bit off, the animation (mode 3), generic move 74.
// - Step 1: the hit test; on a hit, the next step and strike_land.
// - Steps 1-2: bounds (scale 4, joints 2), move_event 0; when it ends the move, cage_flags 0x02 off.
void state_B0_strike_at_opponent_on_cage_wall_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot]); ctx +0x00: the slot
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        wrestler_set_anim(w, 6527, 3);
        wrestler_set_generic_move(g_cur_wrestler, 74);  // generic move 74 (No Mercy wrestler_set_generic_move)
        g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
        return;
    case 1: {
        s8 target = (s8)strike_hit_test(w, 23);  // No Mercy strike_hit_test
        if (target != -1) {
            g_cur_wrestler->state_step = g_cur_wrestler->state_step + 1;
            if ((u32)target >= 4) WM_UNDECOMPILED("state_B0_strike_at_opponent_on_cage_wall_body: hit slot");  // the original does not check
            strike_land(g_cur_wrestler, &g_wrestlers[target], strike_flags::AtCageClimber);
        }
        break;
    }
    case 2:
        break;
    default:
        return;
    }
    keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 2);
    if ((u8)move_event(ctx, 0))
        g_cur_wrestler->cage_flags &= (u16)~cage_flags::HitClimber;
}

// N64 0x8013C15C: whether w's animation is in the lying-animation list at 0x8014ED40 (s16, 0-ended).
// No Mercy: lying_anim_check (0x801301F4). The list is at 0x8014ED40 and the turn is the s32 at +0x428
// added with angle_add (No Mercy angle_add); no difference found.
// - In the list: *out (when given) gets the facing plus the animation player's turn (+0x428); returns 1.
// - Else *out (when given) gets the facing; returns 0.
s32 lying_anim_check(Wrestler *w, s32 *out) {
    for (s16 i = 0;; i = (s16)(i + 1)) {
        s16 entry_anim = mem_s16(A_LYING_ANIM_LIST + 2 * (s32)i);
        if (entry_anim == 0) {
            if (out == nullptr)
                return 0;
            *out = w->facing;
            return 0;
        }
        if (w->anim_id == entry_anim) {
            if (out == nullptr)
                return 1;
            *out = angle_add(w->facing, wf<s32>(w, 0x428));  // No Mercy angle_add
            return 1;
        }
    }
}

// N64 0x800F5138: puts two wrestlers into a paired move (wrestler_pair_set_state), then sets +0x40 bit 0x01 and
// update_flags 0x02 on both.
// No Mercy: wrestler_pair_set_state_move (0x800EB77C). Not paired by the group file; same job (No Mercy
// sets action_flags Busy and update_flags Updated on both).
void wrestler_pair_set_state_move(Wrestler *w, s32 state, Wrestler *o, s32 o_state) {
    wrestler_pair_set_state(w, (s16)state, o, (s16)o_state);
    w->place_action_flags |= place_action_flags::Busy;  // ? No Mercy's action_flags Busy
    o->place_action_flags |= place_action_flags::Busy;
    w->update_flags |= update_flags::Updated;     // already updated this frame
    o->update_flags |= update_flags::Updated;
}

// N64 0x800F5200: puts two wrestlers into a paired move: w into `state`, o into `o_state`, both freed of
// their pairs, every other wrestler's links to either cleared, w the pair's leader, and the two linked.
// No Mercy: wrestler_pair_set_state (0x800EB824). Not paired by the group file. The two state changes are
// inlined (wrestler_set_state_free's body); w's pair_other (+0x419) is set to -1 where No Mercy sets it to o's slot.
// - w: the inlined state change with update_flags 0x10, wrestler_unpair; the same for o.
// - pair_link_clear_others for w, then for o.
// - w: update_flags 0x04 (pair leader), pair_other -1, pair_slot = o's slot, opponent = o's slot.
// - o: opponent = w's slot, pair_other = w's slot.
void wrestler_pair_set_state(Wrestler *w, s32 state, Wrestler *o, s32 o_state) {
    w->state = (s16)state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->state_timer = 0;  // the state timer
    input_apron_dpad(w, 0, 0, 0, 0);
    w->update_flags &= (u16)~update_flags::RunAgain;
    w->misc_flags &= (u16)~misc_flags::RunStrikeCamera;
    w->cage_flags &= (u16)~cage_flags::ShakingClimber;
    w->place_action_flags |= place_action_flags::Busy;  // ? No Mercy's action_flags Busy
    w->pose_flags &= (u16)~pose_flags::PushingDazed;
    w->update_flags |= update_flags::StateSet;
    wrestler_unpair(w);

    o->state = (s16)o_state;
    o->state_step = 0;
    o->scratch_flags = 0;
    o->state_flags = 0;
    o->state_timer = 0;
    input_apron_dpad(o, 0, 0, 0, 0);
    o->update_flags &= (u16)~update_flags::RunAgain;
    o->misc_flags &= (u16)~misc_flags::RunStrikeCamera;
    o->cage_flags &= (u16)~cage_flags::ShakingClimber;
    o->place_action_flags |= place_action_flags::Busy;  // ? No Mercy's action_flags Busy
    o->pose_flags &= (u16)~pose_flags::PushingDazed;
    o->update_flags |= update_flags::StateSet;
    wrestler_unpair(o);

    pair_link_clear_others(w);
    pair_link_clear_others(o);
    w->update_flags |= update_flags::PairLeader;  // pair leader
    w->pair_other = -1;  // ? No Mercy sets pair_other to the other's slot; this stores -1 (sb -1 at +0x419)
    w->pair_slot = (s8)o->slot;
    w->opponent = o->slot;
    o->opponent = w->slot;
    o->pair_other = w->slot;
}

// N64 0x800F5370: clears every loaded wrestler's pair links to w (w's own record included): a pair_slot or
// pair_slot2 equal to w's slot becomes -1, and update_flags 0x04 (pair leader) goes off wherever both are -1.
// No Mercy: pair_link_clear_others (0x800EB8B0). Not paired by the group file; no difference found.
void pair_link_clear_others(Wrestler *w) {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // the roster id: no wrestler in this slot
            continue;
        if (other->pair_slot == w->slot)  // lb: read signed
            other->pair_slot = -1;
        if (other->pair_slot2 == w->slot)
            other->pair_slot2 = -1;
        if (other->pair_slot == -1 && other->pair_slot2 == other->pair_slot)
            other->update_flags &= (u16)~update_flags::PairLeader;  // pair leader off
    }
}

// N64 0x800F653C: makes move `move` of slot `slot`'s move set w's current move. It sets:
// - the repeat count (+0x446), the slot (+0x444) and the move number (+0x448);
// - its 32-byte record (0x8009FDC0, 548 per slot);
// - its animation word (+0x44A from 0x80086210) and record index (+0x44C from 0x80096370);
// - the misc_flags bits 0x01 (record +0x1C bit 0x8000), 0x02 (one of its two finishers, attrs +0x1C / +0x20),
//   0x04 (moves 70-72 or 81-83).
// No Mercy: wrestler_start_move (0x800EC698), not paired by the group.
// - The repeat count compares the old slot byte (+0x444, lb) with the new move number, not the old move number.
// - No move_record_id_prev save.
// - The record is 32 bytes (No Mercy 36) and its flag word +0x1C (+0x20).
// - 0x04 covers 70-72 / 81-83 (No Mercy 70 / 81).
void wrestler_start_move(Wrestler *w, s32 slot, s32 move) {
    s16 move_index = (s16)move;
    // ? The asm compares (s8)+0x444 (the slot of the last move) with the move number: kept as written.
    if ((s8)w->move_slot != move_index)
        w->move_repeat = 1;  // repeat count (No Mercy's move_repeat)
    else
        w->move_repeat = (u16)(w->move_repeat + 1);
    s32 slot_index = (s8)slot;
    w->move_slot = (u8)slot;
    w->move_num = (s16)move;
    // the move sets (No Mercy A_MOVESETS)
    w->move = A_MOVESETS + (u32)(slot_index * 17536) + (u32)((s32)move_index * 32);
    // No Mercy's move_anim
    w->move_anim = (s16)(mem_u16(A_MOVE_ANIMS + (u32)(slot_index * 1096) + (u32)((s32)move_index * 2)));
    // the move-record indices (No Mercy A_MOVE_RECORD_IDS); No Mercy's move_record_id
    w->move_record_id = mem_u16(A_MOVE_RECORD_IDS + (u32)(slot_index * 1096) + (u32)((s32)move_index * 2));
    if (mem_u32(w->move + 28) & 0x8000)
        w->misc_flags |= misc_flags::FavouriteMove;
    else
        w->misc_flags &= (u16)~misc_flags::FavouriteMove;
    s16 stored_move = w->move_num;
    if (stored_move == mem_s16(w->attrs + offsetof(WrestlerAttrs, finisher)) || stored_move == mem_s16(w->attrs + offsetof(WrestlerAttrs, finisher2)))
        w->misc_flags |= misc_flags::OwnFinisher;  // one of its finishers
    else
        w->misc_flags &= (u16)~misc_flags::OwnFinisher;
    u16 stored_move_unsigned = (u16)w->move_num;
    if ((u32)(stored_move_unsigned - 70) < 3 || (u32)(stored_move_unsigned - 81) < 3)
        w->misc_flags |= misc_flags::GrappleFinisher;
    else
        w->misc_flags &= (u16)~misc_flags::GrappleFinisher;
}

// N64 0x800F76E8: puts a wrestler into the state a finished move leaves it in, from the end pose the move set
// (+0x42F, copied to end_pose +0x5D).
// - 0..2: settle (state 51) with pose_flags 0x10 (SettleGetUp).
// - 3: off balance (54); 4: dazed (53).
// - 7, 8: corner slump (24) at step 3, pose_flags bit 0 = not the pose's bit 0.
// - 10: held upside down (55) at step 1.
// - Else 20..47: down (52), pose_flags bit 0 = the pose's bit 0, place_action_flags 0x400 for 44 and 45.
// - Else stand (1).
// - Each state change clears the step, +0x3C, +0x420 and +0x0E, calls input_apron_dpad(w, 0, 0, 0, 0) and sets the
//   standard flag words.
// No Mercy: wrestler_settle_pose (0x800ED6E8).
void wrestler_settle_pose(Wrestler *w) {
    w->end_pose = w->anim_player[7];
    s32 pose = (s8)w->end_pose;
    s16 new_state;
    s16 step;
    switch ((u32)pose < 11 ? pose : -1) {
    case 0:
    case 1:
    case 2: {
        u16 old_pose_flags = w->pose_flags;
        w->state = state::SettleAfterAnimation;  // settle
        w->state_step = 0;
        w->scratch_flags = 0;
        w->state_flags = 0;
        w->state_timer = 0;
        w->pose_flags = old_pose_flags | pose_flags::SettleGetUp;
        goto plain;
    }
    case 3:
        new_state = state::OffBalance;  // off_balance
        goto set_state;
    case 4:
        new_state = state::Dazed;  // dazed
        goto set_state;
    case 7:
    case 8:
        if (w->end_pose & 1)
            w->pose_flags &= (u16)~pose_flags::FaceDown;
        else
            w->pose_flags |= pose_flags::FaceDown;
        w->state = state::SlumpedInCorner;  // corner_slump
        step = 3;
        goto stepped;
    case 10:
        w->state = state::HeldUpsideDown;  // held_upside_down
        step = 1;
        goto stepped;
    default:
        if ((u32)(w->end_pose - 20) < 28) {
            // down poses 20..47
            if (w->end_pose & 1)
                w->pose_flags |= pose_flags::FaceDown;
            else
                w->pose_flags &= (u16)~pose_flags::FaceDown;
            if ((u32)(w->end_pose - 44) < 2)
                w->place_action_flags |= place_action_flags::Sitting;
            else
                w->place_action_flags &= (u16)~place_action_flags::Sitting;
            w->down_damage = 0;
            w->down_hits = 0;
            new_state = state::LyingDown;  // down
        } else {
            new_state = state::Standing;  // stand
        }
        goto set_state;
    }

set_state:
    w->state = new_state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->state_timer = 0;
plain:
    input_apron_dpad(w, 0, 0, 0, 0);
    w->update_flags &= (u16)~update_flags::RunAgain;
    w->misc_flags &= (u16)~misc_flags::RunStrikeCamera;
    w->cage_flags &= (u16)~cage_flags::ShakingClimber;
    w->place_action_flags |= place_action_flags::Busy;
    w->pose_flags &= (u16)~pose_flags::PushingDazed;
    w->update_flags |= (update_flags::StateSet | update_flags::RunAgain);
    return;

stepped: {
    // the state is stored; the step is set after input_apron_dpad
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->state_timer = 0;
    input_apron_dpad(w, 0, 0, 0, 0);
    u16 old_pose_flags = w->pose_flags;
    u16 old_misc_flags = w->misc_flags;
    u16 old_cage_flags = w->cage_flags;
    u16 old_place = w->place_action_flags;
    w->update_flags &= (u16)~update_flags::RunAgain;
    u16 old_update_flags = w->update_flags;
    w->state_step = step;
    w->pose_flags = old_pose_flags & (u16)~pose_flags::PushingDazed;
    w->misc_flags = old_misc_flags & (u16)~misc_flags::RunStrikeCamera;
    w->cage_flags = old_cage_flags & (u16)~cage_flags::ShakingClimber;
    w->place_action_flags = old_place | place_action_flags::Busy;
    w->update_flags = old_update_flags | (update_flags::StateSet | update_flags::RunAgain);
}
}

// N64 0x80120098: with `skip` 0 and `amount` non-zero, counts one into the current ring entry (+0x455 +
// 2 x the index at +0x454) and adds `amount` to its second byte.
// No Mercy: damage_history_add (0x80111F90).
void damage_history_add(Wrestler *w, s32 amount, s32 skip) {
    if ((s16)skip != 0 || (s16)amount == 0)
        return;
    u32 entry = (u32)(0x455 + 2 * (s32)w->damage_hist_pos);
    wf<u8>(w, entry) = (u8)(wf<u8>(w, entry) + 1);
    entry = (u32)(0x455 + 2 * (s32)w->damage_hist_pos);
    wf<u8>(w, entry + 1) = (u8)(amount + wf<u8>(w, entry + 1));
}

// N64 0x8012D340: whether a wrestler knocked or carried into the ropes goes over, and at which ring side. `sides`
// is what the bounds check pushed him off (keep_in_bounds_self, in d-pad bits), not the held pad.
// - A diagonal (by dpad_diagonal_quadrant) gives side 0..3 (up-right, down-right, down-left, up-left), moved on
//   by one when the side's angle is 513..1535 off the facing.
// - A single side gives 0..3 (up, right, down, left).
// - With hit_flags bit 0x200000 the side counts when its angle is within 226 of the facing, otherwise when it is
//   1821 or more away.
// - When it counts, dir = side and 1 is returned, else 0.
// No Mercy: knockdown_dir_from_zone (0x801202F4).
s32 knockdown_dir_from_zone(Wrestler *w, u16 sides) {
    s32 side = 0;  // ? s1 is not set on entry: when `sides` matches none of the values below the original keeps
                   // the caller's s1 (state_38_knocked_back: 0x20000, same as 0 in every use; run_step and
                   // state_30_knocked_down_body: the context block pointer). Only a keep_in_bounds result outside the
                   // single sides and the four diagonal pairs (e.g. 0x300, or extra low bits) gets there.
    if ((s16)dpad_diagonal_quadrant(sides) != -1) {
        if (sides == (btn::DUp | btn::DRight))
            side = 0;
        if (sides == (btn::DDown | btn::DRight))
            side = 1;
        if (sides == (btn::DDown | btn::DLeft))
            side = 2;
        if (sides == (btn::DUp | btn::DLeft))
            side = 3;
        s32 diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)(s16)side), w->facing);  // angle_diff
        if ((u32)(abs_i(diff) - 513) < 1023)
            side = (side + 1) & 0x3;
    } else {
        if (sides == btn::DUp)
            side = ring_side::Far;
        if (sides == btn::DRight)
            side = ring_side::Right;
        if (sides == btn::DDown)
            side = ring_side::Near;
        if (sides == btn::DLeft)
            side = ring_side::Left;
    }
    s32 angle_off = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)(s16)side), w->facing));
    u32 near_bit = (w->hit_flags >> 21) & 0x1;  // hit_flags 0x200000
    if (near_bit & (u32)(angle_off < 227)) {
        w->dir = (s16)side;
        return 1;
    }
    if ((near_bit ^ 0x1) & (u32)!(angle_off < 1821)) {
        w->dir = (s16)side;
        return 1;
    }
    return 0;
}

// N64 0x8012D8E0: the wrestler a strike of kind `kind` reaches this frame: a slot, or -1.
// - Only inside the hit window (anim_frame from +0x430 to +0x431).
// - The candidates come from hit_candidates(w, kind, list) (-1 ended, the current opponent first).
// - Kind 2: the current opponent sharing place bit 0x28. Kinds 4 / 20: the first candidate.
// - Kind 3 (a held weapon): the two places line up, the bodies within 350, then the weapon's centre and
//   half-length (weapon_mid_point) against the target's points 1 and 5.
// - Kinds 5-16 / 26: places line up, bodies within 180, then each attacking point of the move's three joint
//   lists (0x8014E3D8 by the move's bytes +13..+15) against the target's points 1 and 5 (summed radii); for
//   kinds 5 / 8 / 9 / 12 / 26 also within the radius in height unless on the last hit frame against a
//   target with place_action_flags 0x200.
// - Kinds 1 / 17 / 18 / 19 / 21 / 22: places line up, bodies within 180, then per move byte a pair of points
//   (a limb's two ends for some bytes) against the target's points 1 and 5.
// - Kind 27: bodies within 180, then the move's three points against point 1 with 2/3 of its radius.
// - Kinds 23 / 24 / 25: the move's three points against the target points of lists 0x8014E430 (1 entry),
//   0x8014E434 (3) and 0x8014E438 (7), each also within the radius in height.
// No Mercy: strike_hit_test (0x8012069C).
s32 strike_hit_test(Wrestler *w, s16 kind) {
    if (w->anim_frame < w->anim_player[8])  // before the hit window
        return -1;
    if (w->anim_player[9] < w->anim_frame)  // after it
        return -1;
    s8 list[8];  // sp+16
    hit_candidates(w, kind, list);
    if (list[0] == -1)
        return -1;
    // sp+24 / sp+40: the attacking pair of points (16 bytes each). ? The original does not set them before the
    // first row whose move byte falls outside 1-19 (kinds 1 / 17-22) and reads its stack there; zeroed here.
    Vec4 a = {}, b = {};
    s16 n = 0;
    do {
        s32 target_slot = list[n];
        // The original does not check the slot.
        if ((u32)target_slot >= 4) WM_UNDECOMPILED("strike_hit_test: candidate slot out of range");
        Wrestler *o = &g_wrestlers[target_slot];
        switch (kind) {
        case 2:  // the current opponent in the ring or on the floor with us
            if (o->slot == w->opponent && ((w->place_action_flags & o->place_action_flags) & (place_action_flags::InRing | place_action_flags::OnFloor)))
                return o->slot;
            break;
        case 4:
        case 20:
            return o->slot;
        case 3: {  // the held weapon
            u16 place = w->place_action_flags;
            if (!((place & place_action_flags::InRing) && (o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnApron)))) {
                if (!(place & place_action_flags::OnFloor))
                    break;
                if (!(o->place_action_flags & (place_action_flags::OnApron | place_action_flags::OnFloor)))
                    break;
            }
            if (!(u8)vec_xz_within(&w->point_120, &o->point_120, 350.0f, nullptr))
                break;
            f32 reach = weapon_mid_point(w, (Vec3 *)&a) + body_radius_8012D8E0(o->slot, 1);
            if ((u8)vec_xz_within((const Vec3 *)&a, &o->point_120, reach, nullptr))
                return o->slot;
            reach = weapon_mid_point(w, (Vec3 *)&a) + body_radius_8012D8E0(o->slot, 5);
            if ((u8)vec_xz_within((const Vec3 *)&a, body_point_8012D8E0(o, 5), reach, nullptr))
                return o->slot;
            break;
        }
        case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 16:
        case 26: {  // the move's joint lists
            u16 place = w->place_action_flags;
            if (!((place & place_action_flags::InRing) && (o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnApron)))) {
                if (!((place & place_action_flags::OnApron) && (o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnApron | place_action_flags::OnFloor)))) {
                    if (!(place & place_action_flags::OnFloor))
                        break;
                    if (!(o->place_action_flags & place_action_flags::OnFloor))
                        break;
                }
            }
            if (!(u8)vec_xz_within(&w->point_120, &o->point_120, 180.0f, nullptr))
                break;
            s16 kind_index = (s16)(kind - 5);
            bool in_table = (u32)(s32)kind_index < 22;  // always so for the kinds that come here
            // What a touch does by kind - 5 (the two tables 0x80151CC0 / 0x80151D18 agree): 0 check the height,
            // 1 hit, 2 no hit.
            s32 rule = 2;
            switch (kind_index) {
            case 0: case 3: case 4: case 7: case 21: rule = 0; break;
            case 1: case 2: case 5: case 6: case 8: case 9: case 10: case 11: rule = 1; break;
            default: rule = 2; break;
            }
            for (s16 row = 0; row < 3; row++) {
                u32 joints = mem_u32(0x8014E3D8 + 4 * mem_s8(w->move + 13 + row));  // the row's point list
                for (u32 entry_at = joints; mem_s8(entry_at) != -1; entry_at++) {
                    s32 point = mem_s8(entry_at);
                    f32 reach = body_radius_8012D8E0(w->slot, point) + body_radius_8012D8E0(o->slot, 1);
                    if ((u8)vec_xz_within(body_point_8012D8E0(w, point), &o->point_120, reach, nullptr) && in_table) {
                        if (rule == 1)
                            return o->slot;
                        if (rule == 0) {
                            if (w->anim_frame == w->anim_player[9] && (o->place_action_flags & place_action_flags::Down))
                                return o->slot;
                            if (absf(body_point_8012D8E0(w, point)->y - o->point_120.y) < reach)
                                return o->slot;
                        }
                    }
                    reach = body_radius_8012D8E0(w->slot, point) + body_radius_8012D8E0(o->slot, 5);
                    if ((u8)vec_xz_within(body_point_8012D8E0(w, point), body_point_8012D8E0(o, 5), reach, nullptr)
                        && in_table) {
                        if (rule == 1)
                            return o->slot;
                        if (rule == 0) {
                            if (w->anim_frame == w->anim_player[9] && (o->place_action_flags & place_action_flags::Down))
                                return o->slot;
                            if (absf(body_point_8012D8E0(w, point)->y - body_point_8012D8E0(o, 5)->y) < reach)
                                return o->slot;
                        }
                    }
                }
            }
            break;
        }
        case 1: case 17: case 18: case 19: case 21: case 22: {  // a pair of points per move byte
            u16 place = w->place_action_flags;
            if (!((place & place_action_flags::InRing) && (o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnApron)))) {
                if (!((place & place_action_flags::OnApron) && (o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnApron | place_action_flags::OnFloor)))) {
                    if (!(place & place_action_flags::OnFloor))
                        break;
                    if (!(o->place_action_flags & place_action_flags::OnFloor))
                        break;
                }
            }
            if (!(u8)vec_xz_within(&w->point_120, &o->point_120, 180.0f, nullptr))
                break;
            for (s16 row = 0; row < 3; row++) {
                s32 point = mem_s8(w->move + 13 + row);
                switch (point) {
                case 1: case 2: case 3: case 4: case 5: case 8: case 9: case 10: case 15: case 17: case 18:
                    a = wf<Vec4>(w, 0x9C + 16 * point);
                    b = wf<Vec4>(w, 0x9C + 16 * point);
                    break;
                case 6: a = w->joint_pts2[6]; b = w->joint_pts2[8]; break;   // points 31 / 33
                case 7: a = w->joint_pts2[7]; b = w->joint_pts2[6]; break;   // points 32 / 31
                case 11: a = w->joint_pts2[11]; b = w->joint_pts2[9]; break;  // points 36 / 34
                case 12: a = w->joint_pts2[12]; b = w->joint_pts2[11]; break;  // points 37 / 36
                case 13: a = w->joint_pts2[13]; b = w->joint_pts2[15]; break;  // points 38 / 40
                case 14: a = w->joint_pts2[14]; b = w->joint_pts2[13]; break;  // points 39 / 38
                case 16: a = w->joint_pts2[16]; b = w->joint_pts2[17]; break;  // points 41 / 42
                case 19: a = w->joint_pts2[19]; b = w->joint_pts2[16]; break;  // points 44 / 41
                default: break;  // ? a / b keep the previous row's (or stale stack) points
                }
                f32 reach = body_radius_8012D8E0(w->slot, point) + body_radius_8012D8E0(o->slot, 1);
                if ((u8)vec_xz_within((const Vec3 *)&a, &o->point_120, reach, nullptr))
                    return o->slot;
                if ((u8)vec_xz_within((const Vec3 *)&b, &o->point_120, reach, nullptr))
                    return o->slot;
                reach = body_radius_8012D8E0(w->slot, point) + body_radius_8012D8E0(o->slot, 5);
                if ((u8)vec_xz_within((const Vec3 *)&a, body_point_8012D8E0(o, 5), reach, nullptr))
                    return o->slot;
                if ((u8)vec_xz_within((const Vec3 *)&b, body_point_8012D8E0(o, 5), reach, nullptr))
                    return o->slot;
            }
            break;
        }
        case 27: {  // the move's points against point 1 with 2/3 of its radius; no place test
            if (!(u8)vec_xz_within(&w->point_120, &o->point_120, 180.0f, nullptr))
                break;
            for (s16 row = 0; row < 3; row++) {
                s32 point = mem_s8(w->move + 13 + row);
                f64 part = (f64)body_radius_8012D8E0(o->slot, 1) * 0.6666666666666666;
                f32 reach = (f32)((f64)body_radius_8012D8E0(w->slot, point) + part);
                if ((u8)vec_xz_within(body_point_8012D8E0(w, point), &o->point_120, reach, nullptr))
                    return o->slot;
            }
            break;
        }
        case 23:
        case 24:
        case 25: {  // the move's points against a list of target points, also within the radius in height
            u32 targets = kind == 23 ? 0x8014E430u : kind == 24 ? 0x8014E434u : A_HIT_TARGET_JOINTS_25;
            // Kind 23's loop runs once (the asm's blez on (k + 1) << 16), 24's three times, 25's seven.
            s16 count = kind == 23 ? 1 : kind == 24 ? 3 : 7;
            for (s16 row = 0; row < 3; row++) {
                s32 point = mem_s8(w->move + 13 + row);
                for (s16 k = 0; k < count; k++) {
                    s32 target_point = mem_s8(targets + k);
                    f32 reach = body_radius_8012D8E0(w->slot, point) + body_radius_8012D8E0(o->slot, target_point);
                    if ((u8)vec_xz_within(body_point_8012D8E0(w, point), body_point_8012D8E0(o, target_point), reach,
                                          nullptr)) {
                        if (absf(body_point_8012D8E0(w, point)->y - body_point_8012D8E0(o, target_point)->y) < reach)
                            return o->slot;
                    }
                }
            }
            break;
        }
        default:
            break;
        }
        n++;
    } while (list[n] != -1);
    return -1;
}

// N64 0x8012E710: who a strike / grab of kind `kind` (0-27) could reach, into out[] (-1 ended, up to three).
// - By kind: an exclude mask and an include mask over place_action_flags | +0x58 << 16, and one state always accepted.
// - The loaded wrestlers other than itself (kind 0 also skips the partner).
// - The current opponent is moved to the front.
// No Mercy: hit_candidates (0x80120D98).
void hit_candidates(Wrestler *w, s32 kind, s8 *out) {
    for (s8 i = 0; i < 4; i++)
        out[i] = -1;
    u32 exclude = 0;          // t0
    u32 include = 0xFFFFFFFFu;  // t3
    s32 accept_state = -1;    // a0
    switch ((s16)kind) {
    case 0:  // a grab
        if (w->grapple_flags & grapple_flags::Grab) {
            exclude = 0x30013;
            include = 0x800;
        } else if (w->grapple_flags & grapple_flags::FromApron) {
            exclude = 51;
        } else {
            exclude = (w->place_action_flags & place_action_flags::InRing) ? 35 : 3;
            accept_state = state::LockupDefender;
        }
        break;
    case 1: case 3: case 10: case 13: case 21: case 22: case 23: case 24: case 25:
        exclude = 517;
        break;
    case 2: case 4: case 6: case 7: case 11: case 14:
        exclude = 5;
        include = 512;
        break;
    case 5: case 8: case 9: case 12: case 26: {
        s16 frame = w->anim_frame;
        if (!(frame < w->anim_player[8]) && frame < w->anim_player[9]) {
            exclude = 517;
            accept_state = state::CarryDefender;
            break;
        }
        if (frame != w->anim_player[9])
            return;  // the list stays empty
        if ((s16)kind == 9 || (s16)kind == 26 || w->anim_player[6] == 2) {
            exclude = 5;
            include = 512;
        } else {
            exclude = 517;
        }
        accept_state = state::CarryDefender;
        break;
    }
    case 15: case 16:
        exclude = 5;
        accept_state = state::CarryDefender;
        break;
    case 17: exclude = 565; break;
    case 18: exclude = 45; break;
    case 19: exclude = 541; break;
    case 20:
        exclude = 0x100005;
        include = 0x40000;
        break;
    case 27:
        exclude = 525;
        accept_state = state::ApronDodge;
        break;
    default:
        // ? The original leaves t0 (the exclude mask) unset for a kind outside 0-27.
        WM_UNDECOMPILED("hit_candidates: kind outside 0-27 reads an unset exclude mask");
    }
    s8 n = 0;  // t1
    for (s8 i = 0; i < 4; i++) {
        if (i == w->slot)
            continue;
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)  // not loaded
            continue;
        u32 place = (u32)o->place_action_flags | ((u32)o->hold_flags << 16);
        if (o->state != (s16)accept_state) {
            if (place & exclude)
                continue;
            if (!(place & include))
                continue;
        }
        if ((s16)kind == 0 && i == w->partner)
            continue;
        out[n] = i;
        n++;
    }
    if (out[0] == -1)
        return;
    for (s8 i = 0;;) {
        if (out[i] == w->opponent) {
            if (i != 0) {
                s8 first = out[0];
                out[0] = out[i];
                out[i] = first;
            }
            return;
        }
        i++;
        if (out[i] == -1)
            return;
    }
}

// N64 0x8012FE34: a strike from a corner: move 207 placed at the corner's spot, a turn, the hit test and the
// strike.
// - Step 0: pos x / z from the corner spot table 0x8014E5D0 by dir, move 207 for its own slot, the style's
//   animation, stats_slot_count, stats_count_landed; next step.
// - Step 1: turn (341 a frame) to the corner angle (0x8014E610 by dir with the move's flag 0x100000, else
//   0x8014E620); next step once facing it.
// - Step 2: clears its frame bit; a kind-1 hit lands with flags 0x8000 (next step).
// - Steps 2 / 3: with the move's flag 0x4000, up to the last hit frame pose_flags |= 0x40; move_event(1024).
// No Mercy: state_1A_corner_rebound_strike (0x80122B6C).
void state_1A_corner_rebound_strike_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0: {
        Wrestler *w = g_cur_wrestler;
        w->pos.x = mem_f32(A_CORNER_SPOTS + 8 * w->dir);  // the corner spots, x / z by dir
        w->pos.z = mem_f32(0x8014E5D4 + 8 * w->dir);
        wrestler_start_move(w, w->slot, 207);
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        stats_slot_count(w, 0);
        stats_count_landed(w);
        w->state_step++;
        break;
    }
    case 1: {
        Wrestler *w = g_cur_wrestler;
        s32 angle;
        if (mem_u32(w->move + 0x1C) & 0x100000)
            angle = mem_s32(A_CORNER_OUT_ANGLES + 4 * w->dir);
        else
            angle = mem_s32(A_CORNER_IN_ANGLES + 4 * w->dir);  // No Mercy's A_CORNER_IN_ANGLES
        if ((u8)wrestler_turn_toward(w, angle, 341, 0))
            w->state_step++;
        break;
    }
    case 2:
    case 3: {
        if (g_cur_wrestler->state_step == 2) {
            // 0x8016EA7C: the frame bits (No Mercy's g_frame_bits); 0x8014EE38: each slot's bit
            mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
            s8 hit_slot = (s8)strike_hit_test(g_cur_wrestler, 1);
            if (hit_slot != -1) {
                g_cur_wrestler->state_step++;
                // The original does not check the slot.
                if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_1A_corner_rebound_strike_body: hit slot out of range");
                strike_land(g_cur_wrestler, &g_wrestlers[hit_slot], strike_flags::CornerRebound);
            }
        }
        Wrestler *w = g_cur_wrestler;
        if ((mem_u32(w->move + 0x1C) & 0x4000) && !(w->anim_player[9] < w->anim_frame))
            w->pose_flags |= pose_flags::Airborne;
        move_event(ctx, 1024);
        break;
    }
    default:
        break;
    }
}

// N64 0x8013005C: a strike handler: the move by place and input, the turn to the opponent, the hit test, the
// strike, the slide and keeping in bounds.
// - Step 0: move 200 (opponent in the ring with place_action_flags 0x800 and run_flags 0x28 both set, or in state 24),
//   204 (its frame_flags 0x8), else 196 (192 with own run_flags 0x4); +2 unless 204 with input word 0x8000;
//   step 2.
// - Step 1: the move from the move record's +4, facing the opponent (ctx +0x38); next step and on into 2.
// - Step 2: the style's animation, stats_slot_count; with no wrestler having misc_flags 0x10, the places line up,
//   both role_flags 0x08, the opponent without place_action_flags 0x200 and within 200 and 114 of facing: misc_flags
//   0x10. Next step and on into 3.
// - Step 3: clears its frame bit; a kind-1 hit lands with flags by move (200 / 202: 0x10; 204: 0x4000; else 8).
// - Steps 3 / 4: strike_slide, keep_in_bounds_self by place and state, move_event(0).
// No Mercy: state_07_running_shoulder_block (0x80122D24).
void state_07_running_shoulder_block_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0: {
        Wrestler *w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;  // ctx +0x0C
        s32 move;
        bool chosen = false;
        if ((w->place_action_flags & o->place_action_flags) & place_action_flags::InRing) {  // both in the ring
            // ? lw of the word at +0x3C: its low half is run_flags (+0x3E)
            if ((o->place_action_flags & place_action_flags::Running) && (o->run_flags & (run_flags::ToCorner | run_flags::Whipped)) == (run_flags::ToCorner | run_flags::Whipped)) {
                move = 200;
                chosen = true;
            } else if (o->state == state::SlumpedInCorner) {
                move = 200;
                chosen = true;
            } else if (o->frame_flags & frame_flags::HeldUpsideDown) {
                move = 204;
                chosen = true;
            }
        }
        if (!chosen)
            move = (w->run_flags & run_flags::AtOpponent) ? 192 : 196;
        if ((s16)move != 204 && (g_cur_held2 & btn::A))  // ctx +0x20
            move += 2;
        wrestler_start_move(w, g_cur_slot, (s16)move);
        wrestler_set_step(w, 2);
        break;
    }
    case 1:
    case 2:
    case 3:
    case 4: {
        s32 step = g_cur_wrestler->state_step;
        if (step == 1) {
            Wrestler *w = g_cur_wrestler;
            wrestler_start_move(w, g_cur_slot, mem_s16(w->move + 4));
            w->facing = mem_s32(ctx + 0x38);  // ctx +0x38: the facing to the opponent
            w->state_step++;
        }
        if (step <= 2) {
            Wrestler *w = g_cur_wrestler;
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            stats_slot_count(w, 0);
            s16 i;
            for (i = 0; i < 4; i++) {
                if (g_wrestlers[i].roster_id != -1 && (g_wrestlers[i].misc_flags & misc_flags::RunStrikeCamera))
                    break;
            }
            if (i == 4) {
                Wrestler *o = g_cur_opponent;
                u16 place = g_cur_wrestler->place_action_flags;
                bool placed = (place & place_action_flags::InRing) && (o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnApron));
                if (!placed)
                    placed = (place & place_action_flags::OnFloor) && (g_cur_opponent->place_action_flags & place_action_flags::OnFloor);
                if (placed) {
                    Wrestler *a = g_cur_wrestler;
                    Wrestler *d = g_cur_opponent;
                    if (((a->role_flags & d->role_flags) & role_flags::Legal) && !(d->place_action_flags & place_action_flags::Down)) {
                        f32 rec[4];  // sp+16: vec_xz_within's record, the angle in word 3
                        if ((u8)vec_xz_within(&a->point_120, &d->point_120, 200.0f, rec)) {
                            s32 angle;
                            std::memcpy(&angle, &rec[3], 4);
                            if (abs_i(angle_diff(g_cur_wrestler->facing, angle)) < 114)
                                g_cur_wrestler->misc_flags |= misc_flags::RunStrikeCamera;
                        }
                    }
                }
            }
            g_cur_wrestler->state_step++;
        }
        if (step <= 3) {
            mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
            s8 hit_slot = (s8)strike_hit_test(g_cur_wrestler, 1);
            if (hit_slot != -1) {
                g_cur_wrestler->state_step++;
                s16 move = g_cur_wrestler->move_num;
                u32 flags;
                if (move == 202)
                    flags = strike_flags::RunningAtWhippedOrSlumped;
                else if (move < 203)
                    flags = move == 200 ? strike_flags::RunningAtWhippedOrSlumped : strike_flags::ShoulderBlock;
                else
                    flags = move == 204 ? strike_flags::RunningAtUpsideDown : strike_flags::ShoulderBlock;
                // The original does not check the slot.
                if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_07_running_shoulder_block_body: hit slot out of range");
                strike_land(g_cur_wrestler, &g_wrestlers[hit_slot], flags);
            }
        }
        Wrestler *w = g_cur_wrestler;
        strike_slide(w);
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            // By state (jump table 0x80151F38): 0 none, 1 after the last hit frame wide, 2 always narrow.
            s32 rule;
            switch (w->state) {
            case state::RunningShoulderBlock:
            case state::StrongStrike:
            case state::StrikeAtRunner:
            case state::GetUpAttack:
            case state::WeaponGroundAttack:
            case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold:
            case state::BareHandedGroundAttack:
            case state::RunningGroundAttack:
                rule = 1;
                break;
            case state::RunningWeaponStrike:
            case state::Strike:
            case state::WeaponSwingLight:
            case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                rule = 2;
                break;
            case state::CornerReboundStrike: rule = 3; break;
            default: rule = 0; break;
            }
            if (rule == 3) {
                // State 26: narrow only after the last hit frame, else nothing.
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
            } else if (rule == 1) {
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
            } else if (rule == 2) {
                keep_in_bounds_self(w, 2.0f, 0, 14);
            }
        }
        move_event(ctx, 0);
        break;
    }
    default:
        break;
    }
}

// N64 0x801304B0: a strike handler for states 31 / 32 / 33: the move by state, the hit test of the state's
// kind, the strike, the slide and keeping in bounds.
// - Step 0: move 218 (state 31), 219 (32), 220 / 221 (33, with pose_flags 0x4); the style's animation,
//   stats_slot_count; next step and on into 1.
// - Step 1: clears its frame bit; a hit of kind 17 / 19 / 18 (states 31 / 32 / 33) lands with flags 32 / 64 /
//   128 (next step).
// - Steps 1 / 2: wrestler_slide(2), keep_in_bounds_self(2, 0, 14), move_event(0).
// No Mercy: state_1F_apron_strike (0x80123058).
void state_1F_apron_strike_into_ring_body(u32 ctx) {
    s32 step = g_cur_wrestler->state_step;  // ctx +0x08
    if (step < 0 || step > 2)
        return;
    if (step == 0) {
        Wrestler *w = g_cur_wrestler;
        s16 cur_state = w->state;
        s32 move = 0;
        if (cur_state == state::ApronStrikeDownToFloor) {
            move = 219;
        } else if (cur_state < state::ApronStrikeAlongApron) {
            if (cur_state == state::ApronStrikeIntoRing)
                move = 218;
            else
                WM_UNDECOMPILED("state_1F_apron_strike_into_ring_body: state other than 31-33 passes a stale a2 as the move");
        } else if (cur_state == state::ApronStrikeAlongApron) {
            move = (w->pose_flags & pose_flags::CounterClockwise) ? 221 : 220;
        } else {
            WM_UNDECOMPILED("state_1F_apron_strike_into_ring_body: state other than 31-33 passes a stale a2 as the move");
        }
        wrestler_start_move(w, g_cur_slot, (s16)move);
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        stats_slot_count(w, 0);
        w->state_step++;
    }
    if (step <= 1) {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        s16 cur_state = g_cur_wrestler->state;
        s32 kind = 0;
        if (cur_state == state::ApronStrikeDownToFloor)
            kind = 19;
        else if (cur_state == state::ApronStrikeIntoRing)
            kind = 17;
        else if (cur_state == state::ApronStrikeAlongApron)
            kind = 18;
        else
            WM_UNDECOMPILED("state_1F_apron_strike_into_ring_body: state other than 31-33 passes a stale s1 as the hit kind");
        s8 hit_slot = (s8)strike_hit_test(g_cur_wrestler, (s16)kind);
        if (hit_slot != -1) {
            g_cur_wrestler->state_step++;
            s16 state_at_hit = g_cur_wrestler->state;
            u32 flags = 0;
            if (state_at_hit == state::ApronStrikeDownToFloor)
                flags = strike_flags::ApronToFloor;
            else if (state_at_hit == state::ApronStrikeIntoRing)
                flags = strike_flags::ApronIntoRing;
            else if (state_at_hit == state::ApronStrikeAlongApron)
                flags = strike_flags::ApronAlong;
            else
                WM_UNDECOMPILED("state_1F_apron_strike_into_ring_body: state other than 31-33 passes a stale s2 as the strike flags");
            // The original does not check the slot.
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_1F_apron_strike_into_ring_body: hit slot out of range");
            strike_land(g_cur_wrestler, &g_wrestlers[hit_slot], flags);
        }
    }
    wrestler_slide(g_cur_wrestler, 2.0f);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);
    move_event(ctx, 0);
}

// N64 0x80130730: the A / B action start (state 0x22, the body of state_22_strike): reads how A / B was pressed
// and picks the follow-on state by place, or starts the weak strike and lands it.
// No Mercy: state_22_strike (0x80123288). Same shape, except:
// - No turning toward the opponent before the hit window in step 2; walk_step gets flags 0 (No Mercy 2).
// - The held-button branch tests the weapon (weapon_flags 0x01, state 39) before the floor-to-apron strike (state 46,
//   from the floor at an opponent on the apron, same ring_zone, within 150 and the way to it within 1024 of
//   A_SIDE_IN_ANGLES); the tap has the same test (state 45) where No Mercy strikes from a raised place at the floor.
// - The cage-wall strike is state 176 within 100; the strike at a runner is state 36 by place_action_flags 0x800; the
//   corner / upside-down strikes are states 43 / 44 within 180.
// - The bounds are inlined (No Mercy strike_keep_in_bounds) with a per-state rule.
// - Step 0: clears the input history, then on into step 1.
// - Step 1: unless pose_flags 0x80 (held while the animation runs) or on the apron (place_action_flags 0x10), walks and
//   turns toward the opponent; then the press kind: A only (press_kind & 0x0C == 0x04) the grapple attempt (83,
//   step 1); held the strong strike (35), a weapon swing (39) or 46; a tap by place 176 / 38 / 45 / 36 / 43 / 44,
//   else move 172 / 174 (+1 with a direction), its animation (move_anim_id) and step 2.
// - Step 2: clears its frame bit; a kind-1 hit lands with strike flags 1 (step 3).
// - Steps 2-3: the slide (2.0), the bounds by place and state, move_event(0).
void state_22_strike_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        input_history_clear(g_cur_slot);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        if (w->pose_flags & pose_flags::FromTaunt) {
            if (!(w->anim_frames_left > 0))
                w->pose_flags &= (u16)~pose_flags::FromTaunt;
        }
        if (!(w->pose_flags & pose_flags::FromTaunt) && !(w->place_action_flags & place_action_flags::OnApron)) {
            // ? the asm also loads the word at ctx +0x30 (the distance) into a3; walk_step takes three
            walk_step(ctx, g_cur_buttons, 0);                     // ctx +0x1C: buttons held
            wrestler_turn_toward(w, mem_s32(ctx + 0x38), 341, 512);  // ctx +0x38: the angle to the opponent
        }
        input_press_kind(g_cur_slot, &w->press_kind);
        u8 press = w->press_kind;
        if (!(press & 0x3))
            return;
        // ? lw of the word at +0x54 masked with 0x0C000000: the top byte is press_kind
        if ((w->press_kind & 0x0C) == 0x04) {  // A without B
            wrestler_set_state_now(w, state::GrappleAttempt);  // 0x53 grapple attempt
            w->state_step = 1;
            return;
        }
        Wrestler *o = g_cur_opponent;  // ctx +0x0C
        f32 dist = mem_f32(ctx + 0x30);  // ctx +0x30: the distance to the opponent
        if (press & 0x1) {  // held
            u16 place = w->place_action_flags;
            if (place & place_action_flags::OnApron) {  // on the apron
                apron_strike_start(ctx);
                return;
            }
            if (w->weapon_flags & weapon_flags::HoldingWeapon) {  // holding a weapon
                wrestler_set_state_now(w, state::WeaponSwingHard);  // 0x27: the hard weapon swing
                return;
            }
            if ((place & place_action_flags::OnFloor) && (o->place_action_flags & place_action_flags::OnApron) && w->ring_zone == o->ring_zone && (f64)dist < 150.0 &&
                abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone), mem_s32(ctx + 0x38))) < 1024) {
                // 0x8014E600: an s32 angle per ring side (the table after A_SIDE_ANGLES)
                wrestler_set_state_now(w, state::FloorStrongStrikeAtApronOpponent);  // 0x2E
                return;
            }
            wrestler_set_state_now(w, state::StrongStrike);  // 0x23 strong strike
            return;
        }
        u16 place = w->place_action_flags;
        if (place & place_action_flags::OnApron) {  // on the apron
            apron_strike_start(ctx);
            return;
        }
        if ((place & place_action_flags::InRing) && (o->place_action_flags & place_action_flags::CageWall) && (f64)dist < 100.0 &&
            abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4 * (s32)o->ring_zone), mem_s32(ctx + 0x38))) < 1024) {
            wrestler_set_state_now(w, state::StrikeAtOpponentOnCageWall);  // 0xB0 strike at the cage wall
            return;
        }
        if (w->weapon_flags & weapon_flags::HoldingWeapon) {  // holding a weapon
            wrestler_set_state_now(w, state::WeaponSwingLight);  // 0x26: the light weapon swing
            return;
        }
        if ((w->place_action_flags & place_action_flags::OnFloor) && (o->place_action_flags & place_action_flags::OnApron) && w->ring_zone == o->ring_zone && (f64)dist < 150.0 &&
            abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone), mem_s32(ctx + 0x38))) < 1024) {
            wrestler_set_state_now(w, state::FloorStrikeAtApronOpponent);  // 0x2D
            return;
        }
        if ((o->place_action_flags & place_action_flags::Running) && (w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)) &&
            !(abs_i(angle_diff(w->facing, o->facing)) < 1537)) {
            wrestler_set_state_now(w, state::StrikeAtRunner);  // 0x24: at a runner coming back head-on
            return;
        }
        if ((o->frame_flags & frame_flags::CornerSlumped) && (w->place_action_flags & o->place_action_flags & place_action_flags::InRing) && (f64)dist < 180.0) {
            wrestler_set_state_now(w, state::StrikeAtOpponentSlumpedInCorner);  // 0x2B: at one slumped in the corner
            return;
        }
        if ((o->frame_flags & frame_flags::HeldUpsideDown) && (w->place_action_flags & o->place_action_flags & place_action_flags::InRing) && (f64)dist < 180.0) {
            wrestler_set_state_now(w, state::StrikeAtOpponentHeldUpsideDown);  // 0x2C: at one held upside down
            return;
        }
        s32 move = ((f64)dist < 100.0) ? 172 : 174;
        if (w->press_kind & 0x20)  // with a direction
            move++;
        wrestler_start_move(w, g_cur_slot, (s16)move);  // No Mercy wrestler_start_move
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        return;
    }
    case 2: {
        // 0x8016EA7C: the frame bits (No Mercy g_frame_bits); 0x8014EE38: each slot's bit
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        s8 hit_slot = (s8)strike_hit_test(w, 1);  // the hit test, kind 1 (No Mercy strike_hit_test)
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_22_strike_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 1);
        }
        [[fallthrough]];
    }
    case 3: {
        wrestler_slide(w, 2.0f);
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152108, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80130DAC: the strong strike (state 0x23, the body of state_23_strong_strike): the move by the press, the
// style animation, the hit test and the strike.
// No Mercy: state_23_strong_strike (0x801237A4).
// - No turning toward the opponent before the hit window; step 2 also counts the move (stats_slot_count).
// - Step 4's push is strike_slide as No Mercy's; the bounds inlined.
// - Step 0: move 190 (press_kind 0x10), 188 (0x20), else 186; wrestler_set_step(2).
// - Step 1: the move record's follow-up (+4), then on into 2.
// - Step 2: the style animation (mode 3), stats_slot_count, then on into 3.
// - Step 3: clears its frame bit; a kind-1 hit lands with strike flags 2 (step 4).
// - Steps 3-4: strike_slide, the bounds by place and state, move_event(0).
void state_23_strong_strike_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {  // jump table 0x801522A8
    case 0: {
        s32 move;
        if (w->press_kind & 0x10)
            move = 190;
        else if (w->press_kind & 0x20)
            move = 188;
        else
            move = 186;
        wrestler_start_move(w, g_cur_slot, move);
        wrestler_set_step(w, 2);
        return;
    }
    case 1:
        wrestler_start_move(w, g_cur_slot, mem_s16(w->move + 4));  // the move's follow-up
        w->state_step++;
        [[fallthrough]];
    case 2:
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 3: {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));  // its frame bit off
        s8 hit_slot = (s8)strike_hit_test(w, 1);
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_23_strong_strike_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 2);
        }
        [[fallthrough]];
    }
    case 4: {
        strike_slide(w);
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x801522C0, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80130FE8: the strike at a runner coming head-on, whipped or not (state 0x24, the body of
// state_24_strike_at_runner): move 205, pose_flags 0x6000 throughout.
// No Mercy: state_24_strike_at_runner (0x8012394C). Step 0 also counts the move (stats_slot_count);
// the bounds inlined.
// - Step 0: move 205 for its own slot (the record's +0x00), the style animation (mode 3), stats_slot_count,
//   on into 1.
// - Step 1: clears its frame bit; a kind-1 hit lands with strike flags 4 (step 2).
// - Steps 1-2: the slide (4.0), the bounds by place and state, move_event(0).
void state_24_strike_at_runner_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, w->slot, 205);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));  // its frame bit off
        s8 hit_slot = (s8)strike_hit_test(w, 1);
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_24_strike_at_runner_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 4);
        }
        [[fallthrough]];
    }
    case 2: {
        wrestler_slide(w, 4.0f);
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152460, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x801313EC: the ground attack at a downed opponent (states 0x28 / 0x6C / 0x6D, the body of
// state_28_weapon_ground_attack): the move, the hit test, the hit-while-down pairing and the escape count.
// No Mercy: state_28_weapon_ground_attack (0x80123BD4).
// - State 40 takes anim 6251 / 6255 (weapon_flags 0x02) with generic move 22 / 25 and stats_slot_count 73 instead
//   of a weapon family animation; no 0x6D weapon branch.
// - On a hit stats_count_landed(w) where No Mercy has stats_slot_count: no hit_move_copy, weapon sound or DQ check.
// - The probe's slot is not range-checked; the bounds inlined.
// - Step 0: state 40 the animation above; else the move from 0x8014E550 (0x8014E558 for 109; +4 with the
//   opponent's place_action_flags 0x400, which also sets scratch_flags 0x01; +2 with its pose_flags 0x01), its style
//   animation and stats_slot_count 0. The opponent's escape grows by the hit window's last frame (+0x431).
// - Step 1: clears its frame bit; a hit (kind 4 in state 40, else 2) counts as landed, pairs the hit wrestler
//   with this one and puts it in 110 (0x6E); the opponent's escape shrinks by 30 less the frames to +0x42C (at
//   least 0); hits_taken cleared; step 2.
// - Steps 1-2: the slide by contact (8.0 / 4.0), pose_flags 0x6000, the bounds by place and state, move_event(0).
void state_28_weapon_ground_attack_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s16 cur_state = w->state;
        if (cur_state == state::WeaponGroundAttack) {
            s32 anim, generic_move;
            if (w->weapon_flags & weapon_flags::WeaponKindBelow17) {
                anim = 6255;
                generic_move = 25;
            } else {
                anim = 6251;
                generic_move = 22;
            }
            wrestler_set_anim(w, anim, 3);
            wrestler_set_generic_move(w, generic_move);  // No Mercy wrestler_set_generic_move
            stats_slot_count(w, 73);
        } else {
            u32 entry = (cur_state == state::RunningGroundAttack) ? 0x8014E558u : 0x8014E550u;  // s16 x4: the move by the opponent's lie
            Wrestler *o = g_cur_opponent;  // ctx +0x0C
            if (o->place_action_flags & place_action_flags::Sitting) {
                w->scratch_flags |= 0x1;
                entry += 4;
            }
            if (g_cur_opponent->pose_flags & pose_flags::FaceDown)
                entry += 2;
            wrestler_start_move(w, g_cur_slot, mem_s16(entry));
            wrestler_set_anim(w, move_anim_id(w, 0), 3);
            stats_slot_count(w, 0);
        }
        Wrestler *o = g_cur_opponent;
        o->escape = (s16)(o->escape + w->anim_player[9]);  // + the hit window's last frame
        w->state_step++;
        return;
    }
    case 1: {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));  // its frame bit off
        s8 hit_slot = (s8)strike_hit_test(w, (w->state == state::WeaponGroundAttack) ? 4 : 2);
        if (hit_slot != -1) {
            stats_count_landed(w);  // counts the attack as landed
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_28_weapon_ground_attack_body: hit slot out of range");  // the original does not check
            Wrestler *d = &g_wrestlers[hit_slot];
            d->pair_other = (s8)(u8)g_cur_slot;  // lbu of ctx +0x00
            d->opponent = (s8)(u8)g_cur_slot;
            wrestler_set_state_now(d, state::HitWhileDown);  // 0x6E hit while down
            s32 frames_left = (s32)w->anim_player[4] - (s32)(u16)w->anim_frame;  // lbu - lhu
            s32 escape_cut = ((s16)frames_left < 30) ? 30 - frames_left : 0;
            Wrestler *o = g_cur_opponent;
            o->escape = (s16)(o->escape - escape_cut);
            w->hits_taken = 0;
            w->state_step++;
        }
        [[fallthrough]];
    }
    case 2: {
        s8 contact = (s8)wrestler_probe_contact(w, nullptr, -1);
        if (contact != -1) {
            if ((u32)contact >= 4) WM_UNDECOMPILED("state_28_weapon_ground_attack_body: contact slot out of range");  // the original does not check
            if (g_wrestlers[contact].place_action_flags & place_action_flags::Down) {  // lying
                if (!(w->anim_frame < (s32)w->anim_player[9]))
                    wrestler_slide(w, 8.0f);
                else if (w->scratch_flags & 0x1)
                    wrestler_slide(w, 4.0f);
            } else {
                w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
                wrestler_slide(w, 4.0f);
            }
        } else if ((s32)w->anim_player[9] < w->anim_frame) {
            wrestler_slide(w, 8.0f);
        }
        w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x801527A0, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x801317EC: a swing (states 0x26 / 0x27, the body of state_26_weapon_swing_light): a fixed animation,
// a generic move by the animation, the hit test (kind 3) and the strike.
// No Mercy: state_26_weapon_swing_light (0x80123FDC).
// - The animation is 6249 / 6253 by weapon_flags 0x02 (+1 in state 39), not a weapon family.
// - The generic move comes from the animation set (6249 20, 6250 21, 6253 23, 6254 24).
// - stats_slot_count 71 / 72; the slide (2.0) and the bounds after the hit test.
// - Step 0: the animation (mode 3), the generic move, stats_slot_count; step 1; return.
// - Step 1: a kind-3 hit (no frame-bit clear) lands with strike flags 0x200 (step 2).
// - Steps 1-2: the slide (2.0), the bounds by place and state, move_event(0).
void state_26_weapon_swing_light_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s32 base_anim = (w->weapon_flags & weapon_flags::WeaponKindBelow17) ? 6253 : 6249;  // (-(bit != 0) & 0x186D) | 0x1869
        s32 anim = base_anim;
        s32 stats_kind;
        if (w->state == state::WeaponSwingHard) {
            anim = base_anim + 1;
            stats_kind = 72;
        } else {
            stats_kind = 71;
        }
        wrestler_set_anim(w, anim, 3);
        s32 generic_move = 0;  // the original leaves s1 stale on the (unreachable) default path
        switch (w->anim_id) {
        case 6249: generic_move = 20; break;
        case 6250: generic_move = 21; break;
        case 6253: generic_move = 23; break;
        case 6254: generic_move = 24; break;
        default:
            // Unreachable: wrestler_set_anim always stores its a1 at +0x08 (0x8013B780), so anim_id is one
            // of the four above. Were it reached, the caller's s1 would go to wrestler_set_generic_move.
            WM_UNDECOMPILED("state_26_weapon_swing_light_body: anim_id outside 6249/6250/6253/6254 passes a stale s1");
        }
        wrestler_set_generic_move(w, (s16)generic_move);  // No Mercy wrestler_set_generic_move
        stats_slot_count(w, stats_kind);
        w->state_step++;
        return;
    }
    case 1: {
        s8 hit_slot = (s8)strike_hit_test(w, 3);
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_26_weapon_swing_light_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 512);
        }
        [[fallthrough]];
    }
    case 2: {
        wrestler_slide(w, 2.0f);
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152940, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80131C40: breaking up a pin or hold (states 0x29 / 0x2A, the body of state_29_break_up_pin_or_hold).
// No Mercy: state_29_break_up_pin_or_hold (0x801241E0).
// - Step 0 drops any weapon (weapon_release) and always takes move 0xDE / 0xDF (no weapon swing branch) with
//   stats_slot_count; no guest-referee branch.
// - A hit counts as landed with stats_count_landed (No Mercy stats_slot_count). No slide, as No Mercy's.
// - Step 0: drop the weapon, move 222 (223 in state 42), the style animation (mode 3), stats_slot_count;
//   step 1; return.
// - Step 1: clears its frame bit; a kind-20 hit frees the victim: a holder (+0x58 0x01) in state 140 (0x8C carry)
//   gets state_flags 0x04 and this one as pair_other, another holder state_flags 0x10; else the hit one's
//   opponent gets state_flags 0x10. hits_taken cleared; step 2.
// - Steps 1-2: the bounds by place and state, move_event(0).
void state_29_break_up_pin_or_hold_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        weapon_release(w);  // drop the weapon (No Mercy weapon_release)
        wrestler_start_move(w, g_cur_slot, (w->state == state::RunningBreakUpPinOrHold) ? 223 : 222);  // (-(state == 42) & 0xDF) | 0xDE
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        return;
    case 1: {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));  // its frame bit off
        s8 hit_slot = (s8)strike_hit_test(w, 20);
        if (hit_slot != -1) {
            stats_count_landed(w);  // counts the break-up as landed (No Mercy stats_slot_count)
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_29_break_up_pin_or_hold_body: hit slot out of range");  // the original does not check
            Wrestler *d = &g_wrestlers[hit_slot];
            if (d->hold_flags & hold_flags::Holding) {  // ? holding (No Mercy action_flags Holding)
                if (d->state == state::CarryAttacker) {  // 0x8C carry
                    d->state_flags |= 0x4;
                    d->pair_other = (s8)(u8)g_cur_wrestler->slot;  // lbu
                } else {
                    d->state_flags |= state_flags::BrokenUp;  // broken up
                }
            } else {
                if ((u32)d->opponent >= 4) WM_UNDECOMPILED("state_29_break_up_pin_or_hold_body: hit one's opponent slot out of range");  // the original does not check
                g_wrestlers[d->opponent].state_flags |= state_flags::BrokenUp;  // broken up
            }
            g_cur_wrestler->hits_taken = 0;
            g_cur_wrestler->state_step++;
        }
        [[fallthrough]];
    }
    case 2: {
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152C80, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80131F10: the strike at an opponent slumped in the corner (state 0x2B, the body of
// state_2B_strike_at_opponent_slumped_in_corner): move 0xB0 (0xB1 with a direction), a kind-21 hit with strike
// flags 0x1000.
// No Mercy: state_2B_strike_at_opponent_slumped_in_corner (0x801244C0). Step 0 also counts the move
// (stats_slot_count); the bounds inlined.
// - Step 0: the move, the style animation (mode 3), stats_slot_count; on into 1.
// - Step 1: clears its frame bit; a kind-21 hit lands with strike flags 0x1000 (step 2).
// - Steps 1-2: the slide (2.0), the bounds by place and state, move_event(0).
void state_2B_strike_at_opponent_slumped_in_corner_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, g_cur_slot, (w->press_kind & 0x20) ? 177 : 176);  // (-(bit != 0) & 0xB1) | 0xB0
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));  // its frame bit off
        s8 hit_slot = (s8)strike_hit_test(w, 21);
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_2B_strike_at_opponent_slumped_in_corner_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 4096);
        }
        [[fallthrough]];
    }
    case 2: {
        wrestler_slide(w, 2.0f);
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152E20, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80132128: the body of state 0x2C (state_2C_strike_at_opponent_held_upside_down passes the context
// block 0x801588F0): a strike at an opponent held upside down. The bounds switch is the one inlined in most
// strike bodies, so it lists states that never run this one.
// - Step 0: the move (wrestler_start_move: 0xB3 with press_kind 0x20, else 0xB2), the style animation (mode 3),
//   stats_slot_count kind 0; on to step 1 in the same frame.
// - Step 1: the slot's frame bit off; the hit test (kind 22): a hit moves on and lands the strike
//   (strike_land flags 0x2000).
// - Steps 1-2: the slide (2.0), then the bounds: on the floor (place_action_flags 0x20) scale 2.0 all joints; else by
//   the state: 7, 35-37, 40-42, 108, 109 scale 4.0 all joints past the hit window's last frame (+0x431), else
//   2.0 / joints 14; 8, 34, 38, 39, 43, 44 always 2.0 / 14; 26 2.0 / 14 past the hit window only; other
//   states no bounds. Then move_event 0.
// No Mercy: state_2C_strike_held_upside_down (0x801245F0).
void state_2C_strike_at_opponent_held_upside_down_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, g_cur_slot, (w->press_kind & 0x20) ? 0xB3 : 0xB2);  // ctx +0x00: the slot
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 3);
        stats_slot_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1: {
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        s8 hit_slot = (s8)strike_hit_test(g_cur_wrestler, 22);  // hit test, kind 22
        if (hit_slot != -1) {
            g_cur_wrestler->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_2C_strike_at_opponent_held_upside_down_body: hit slot out of range");  // the original does not check
            strike_land(g_cur_wrestler, &g_wrestlers[hit_slot], 0x2000);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_slide(g_cur_wrestler, 2.0f);
        w = g_cur_wrestler;
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152FC0, states 7..109
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if ((s32)w->anim_player[9] < (s32)w->anim_frame)  // +0x431: the hit window's last frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if ((s32)w->anim_player[9] < (s32)w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x801326A4: the worker of state 0xB2 (state_B2_cage_wall_strike passes the context block 0x801588F0):
// a strike whose animation is picked by where the opponent is.
// - Step 0, opponent on the cage wall (place_action_flags 0x80): the two side points along w's ring_zone
//   (cage_wall_unfold_point, joint 1, w's then the opponent's), the angle between them (vec_xz_offset's record word 3),
//   animation 6513 + angle_dir8(angle); 6513 itself at 114 or more off becomes 6514 (angle > 0) / 6520; 6517 under
//   1934 off becomes 6516 (angle > 0) / 6518; generic move animation - 6448.
// - Step 0, otherwise: scratch_flags 0x01; the angle from w's side angle (A_SIDE_ANGLES by ring_zone) to
//   the angle to the opponent (ctx +0x38): 1821 or more off 6531, else 6532 (>= 0) / 6530; generic move
//   animation - 6453.
// - Then the slot's frame bit off, the animation (mode 14), step 1.
// - Step 1: the hit test (kind 25, or 24 with scratch_flags 0x01): a hit moves on and lands the strike
//   (flags 0x200000, or 0x100000 with scratch_flags 0x01).
// - Steps 1-2: at the animation's last frame cage_flags loses 0x04, animation 6482 (mode 14) and
//   wrestler_set_state_now(w, 1).
// No Mercy: state_CC_cage_climb_idle (0x80124974).
void state_B2_cage_wall_strike_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s32 anim;
        if (g_cur_opponent->place_action_flags & place_action_flags::CageWall) {  // ctx +0x0C: the opponent on the cage wall too
            // ? The two points are on the N64 stack (sp+32 / sp+48); 0x807FF000 + 32 / + 48 stand in for them
            // as in cage_wall_corner_clear. cage_wall_unfold_point writes x and z only: y is whatever the stack held.
            cage_wall_unfold_point(w, w->ring_zone, 1, A_STACK + 32);
            cage_wall_unfold_point(g_cur_opponent, g_cur_wrestler->ring_zone, 1, A_STACK + 48);
            Vec3 from = {mem_f32(A_STACK + 32), mem_f32(A_STACK + 36), mem_f32(A_STACK + 40)};
            Vec3 to = {mem_f32(A_STACK + 48), mem_f32(A_STACK + 52), mem_f32(A_STACK + 56)};
            f32 rec[4];  // sp+16: vec_xz_offset's record, the angle in word 3
            vec_xz_offset(&from, &to, rec);
            s32 angle;
            std::memcpy(&angle, &rec[3], 4);
            anim = angle_dir8(angle) + 6513;
            if ((s16)anim == 6513 && abs_i(angle) >= 114)
                anim = (angle > 0) ? 6514 : 6520;
            if ((s16)anim == 6517 && abs_i(angle) < 1934)
                anim = (angle < 1) ? 6518 : 6516;  // ((angle < 1 ? 0x1976 : 0) | 0x1974)
            wrestler_set_generic_move(g_cur_wrestler, (s16)(anim - 6448));  // generic move (No Mercy wrestler_set_generic_move)
        } else {
            w->scratch_flags |= 0x1;
            s32 side_diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4 * (s32)g_cur_wrestler->ring_zone),
                                    mem_s32(ctx + 0x38));  // ctx +0x38: the angle to the opponent
            if (abs_i(side_diff) >= 1821)
                anim = 6531;
            else
                anim = (side_diff >= 0) ? 6532 : 6530;
            wrestler_set_generic_move(g_cur_wrestler, (s16)(anim - 6453));  // generic move
        }
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 14);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1: {
        s8 hit_slot = (s8)strike_hit_test(w, (w->scratch_flags & 0x1) ? 24 : 25);  // hit test
        if (hit_slot != -1) {
            g_cur_wrestler->state_step++;
            w = g_cur_wrestler;
            u32 flags = (w->scratch_flags & 0x1) ? strike_flags::FromCage : strike_flags::FromCageAtClimber;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_B2_cage_wall_strike_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], flags);
        }
    }
        [[fallthrough]];
    case 2:
        w = g_cur_wrestler;
        if (w->anim_frames_left != 1)
            return;
        w->cage_flags &= (u16)~cage_flags::WallStrikeHitClimber;
        wrestler_set_anim(g_cur_wrestler, 6482, 14);
        wrestler_set_state_now(g_cur_wrestler, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x8014A65C: C-left held at an opponent in the same place (ring or floor): the ground and corner
// pairs (1 when it acted).
// No Mercy: input_c_left_held (0x8013EE00). Only its anyone part: no guest referee, no weapon use,
// nothing done when none applies (No Mercy taunts).
// - At a downed opponent (place_action_flags 0x200 without 0x01) that body_in_reach finds within 100:
//   the weapon dropped, the flip pair 57 / 58.
// - At one in state 53 (dazed) under 85: the weapon dropped, the spin pair 155 / 156.
// - At one with frame_flags 0x01 (not 0x02) under 120: the weapon dropped, the corner turn pair 63 / 64.
s32 input_c_left_held(u32 ctx) {
    Wrestler *o = g_cur_opponent;
    if (!(g_cur_wrestler->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)))  // the same place: ring or floor
        return 0;
    if (!(g_cur_buttons & btn::CLeft))
        return 0;
    // the asm loads the word at +0x40 (place_action_flags in the high half, update_flags in the low) and tests
    // & 0x02010000 == 0x02000000: place_action_flags 0x200 without 0x01
    if ((o->place_action_flags & (place_action_flags::Down | place_action_flags::Busy)) == place_action_flags::Down) {  // down, not busy
        if ((u8)body_in_reach(g_cur_wrestler, g_cur_opponent, 100.0f, nullptr, 0)) {
            weapon_release(g_cur_wrestler);  // drop the weapon (No Mercy weapon_release)
            wrestler_pair_set_state_move(g_cur_wrestler, state::FlipDownedOpponentAttacker, g_cur_opponent, state::FlipDownedOpponentDefender);  // flip pair (No Mercy wrestler_pair_set_state_move)
            return 1;
        }
    }
    // ctx +0x30 (0x80158920): ? the distance to the opponent (No Mercy w->opp_distance)
    if (g_cur_opponent->state == state::Dazed && (f64)mem_f32(ctx + 0x30) < 85.0) {  // dazed
        weapon_release(g_cur_wrestler);
        wrestler_pair_set_state_move(g_cur_wrestler, state::SpinDazedOpponentAttacker, g_cur_opponent, state::SpinDazedOpponentDefender);  // spin pair
        return 1;
    }
    u8 o_frame_flags = g_cur_opponent->frame_flags;
    if (!(o_frame_flags & frame_flags::CornerSlumped))
        return 0;
    if (o_frame_flags & frame_flags::CornerSlumpRising)
        return 0;
    if (!((f64)mem_f32(ctx + 0x30) < 120.0))
        return 0;
    weapon_release(g_cur_wrestler);
    wrestler_pair_set_state_move(g_cur_wrestler, state::CornerTurnRoundAttacker, g_cur_opponent, state::CornerTurnRoundDefender);  // the corner turn
    return 1;
}

// N64 0x800F05FC: states 0x26 and 0x27: the handler only passes the context block (0x801588F0) to its worker
// (0x801317EC, state_26_weapon_swing_light_body).
// No Mercy: state_26_weapon_swing (0x80123FDC).
void state_26_weapon_swing_light() {
    state_26_weapon_swing_light_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F0A28: state 0x32: keeps the wrestler in bounds every frame.
// - Step 0: sets place_action_flags bit 0x1 and +0x5B bit 0x2, calls 0x8001424C on the slot, then picks the animation
//   by +0x4A:
//   - bit 0x4: anim 6341 (mode 3, to step 2);
//   - bit 0x8: the anim from the table at 0x8014ED18 by end_pose (mode 1, to step 1);
//   - otherwise: 6340 / 6341 by pose_flags 0x2 (mode 3, to step 2).
// - Step 1: sets 6342 / 6343 by pose_flags 0x1 (mode 6) and steps on.
// - Step 2: with +0x4A bit 0x100, plays sound 2 at 20 frames left and sets end_flags 0xC0 at 1 frame left;
//   then runs the move's events (512).
// No Mercy: state_2F_bleeding (0x800E7AD4).
void state_32_bleeding_stagger() {
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        w->place_action_flags |= place_action_flags::Busy;
        g_cur_wrestler->bonus_flags |= bonus_flags::Bled;  // has bled
        blood_stamp_apply(g_cur_slot);
        w = g_cur_wrestler;
        u16 bits = w->tko_flags;
        s32 anim;
        if (bits & tko_flags::FromSlump) {
            anim = 6341;
        } else if (bits & tko_flags::FromLyingPose) {
            // anim table at 0x8014ED18 (s16 per entry), indexed by end_pose read signed (lb)
            anim = mem_s16(A_LYING_ANIMS + (s32)(s8)w->end_pose * 2);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            g_cur_wrestler->state_step++;  // to step 1 (the asm shares step 1's tail)
            return;
        } else {
            anim = (w->pose_flags & pose_flags::FromBehind) ? 0x18C5 : 0x18C4;  // 6341 / 6340
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = 2;
        return;
    }
    if (step == 1) {
        s32 anim = (w->pose_flags & pose_flags::FaceDown) ? 0x18C7 : 0x18C6;  // 6343 / 6342
        wrestler_set_anim(g_cur_wrestler, anim, 6);
        g_cur_wrestler->state_step++;
        return;
    }
    if (step != 2)
        return;
    if (w->tko_flags & tko_flags::FirstBlood) {
        if (w->anim_frames_left == 20)
            host_sfx_slot(w->slot, 2);  // sfx_play_slot(slot, 2)
        w = g_cur_wrestler;
        if (w->anim_frames_left == 1)
            w->end_flags |= (end_flags::Tko | end_flags::FirstBlood);
    }
    move_event(A_CUR_SLOT, 512);
}

// N64 0x800F4CB0: state 0xB2: the handler only passes the context block (0x801588F0) to its worker
// (0x801326A4, state_B2_cage_wall_strike_body; a strike that lands through strike_land).
// No Mercy: state_CC_cage_climb_idle (0x80124974).
void state_B2_cage_wall_strike() {
    state_B2_cage_wall_strike_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F6744: makes a move the wrestler's current one: the move number (+0x448), its 32-byte move record
// (0x8009CE50 + 32 x move, kept as an N64 address at +0x450) and the wrestler's own slot as the move's owner
// (+0x444).
// No Mercy: wrestler_set_generic_move (0x800EC880).
void wrestler_set_generic_move(Wrestler *w, s32 move) {
    u8 owner = (u8)w->slot;
    w->move_num = (s16)move;
    w->move = A_GENERIC_MOVES + (u32)((s32)(s16)move << 5);  // the move records (32 bytes a move)
    w->move_slot = owner;
}

// N64 0x800F6964: counts as landed the wrestler's current table entry (+0x44E; 87 = none): the entry's second
// word in the slot's move-use table (0x8009F2D4 + 8 x (87 x slot + entry)) goes up by one, stopping at
// 0xFFFFFFFF.
void stats_count_landed(Wrestler *w) {
    s16 entry = w->stat_kind;
    if (entry == 87)  // no entry
        return;
    u32 addr = A_MOVE_STATS_LANDED + (u32)(((s32)w->slot * 87 + entry) << 3);
    u32 count = mem_u32(addr);
    if (count < 0xFFFFFFFFu)
        mem_w32(addr, count + 1);
}

// N64 0x800F69C4: the total of a slot's landed counts: the second word of all 87 entries of its table
// (0x8009F2D4 + 8 x (87 x slot + i)), summed as a 64-bit number (returned in v0:v1).
u64 stats_landed_total(s32 slot) {
    s32 base = (s32)(s8)slot * 87 * 8;
    u64 total = 0;
    for (s16 i = 0; i < 87; i++)
        total += (u64)mem_u32(A_MOVE_STATS_LANDED + (u32)(base + ((s32)i << 3)));
    return total;
}
}  // namespace wm2000
