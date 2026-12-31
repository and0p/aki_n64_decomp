// Strikes: the B input, the strike states (0x22 weak, 0x23 strong), the hit test and its
// candidate list, the landing (strike_land: who can be hit, blocks and counters, the reaction),
// damage and spirit, the odds (chance_roll), and the reaction states (0x2D knocked down, 0x33 off
// balance, 0x35 knocked back, 0x4C blocking).
#include "nm_funcs.h"

namespace nm {

namespace {

enum : u32 {
    A_JOINT_LISTS = 0x80146844,   // s8 *[22]: lists of attacking joints, indexed by the move's bytes +0x0D-0x0F for the list kinds (5-16 / 28 / 31)
    A_TARGET_JOINTS = 0x8014689C, // s8[]: the target joints a strike must reach (5, 1, -1)
    A_HEIGHT_WINDOW = 0x8016B778, // A_JOINT_RADIUS + 76, the last f32 of each slot's 112-byte radius block: the height of the window above its lowest joint, always 180.0 (wrestler_bbox is its only writer)
    A_HEALTH_BANDS = 0x801468A0,  // s16[4]: 128 64 32 0, the health bands of the reaction tables
    A_SPIRIT_BONUS = 0x801465B4,  // s8[]: spirit bonus by attrs +5
    A_REGION_TABLE = 0x801461C0,  // f32[?][3]: extra region damage in state 73 by attrs +22 of both
    A_REACT_TBL = 0x80146898,     // + 16 * hits_taken (1-4) + 4 * health band: the weak strike's reaction weights, s16 pairs that add up to 1000 (first row 0x801468A8)
    A_ZONE_SOUNDS = 0x801451BC,   // s16[4]: zone_landing_sound's sound ids
    A_STATS_B = 0x8009FE18,
    A_STATS_C = 0x8009FE38,
    A_PRESS_COUNT = 0x80159450,   // s16[4]: timed_press_check's press counter
    A_PRESS_BITS = 0x80159458,    // u16[4]: its bits
    A_EVENT_MOVES = 0x8014DB00,   // u8[64]: generic move by move_event code
};

// ---- helpers over the record ----

// The move record at an image address, host order.
MoveRecord move_record_load(u32 a) {
    MoveRecord r;
    u8 raw[36];
    std::memcpy(raw, g_ram + ram_off(a), 36);
    std::memcpy(&r, raw, 36);
    swap_runs((u8 *)&r, kMoveRecordSwap, (int)(sizeof(kMoveRecordSwap) / sizeof(SwapRun)));
    return r;
}

s8 attr(const Wrestler *w, u32 off) { return mem_s8(w->attrs + off); }

// The first entry of a table of (threshold, value) s16 pairs whose threshold x reaches.
u32 band_pairs(u32 tbl, s32 x) {
    u32 i = 0;
    if (x < mem_s16(tbl)) {
        i = 1;
        while (x < mem_s16(tbl + 4 * i))
            i++;
    }
    return i;
}

// The ring side (0-3) a world point is nearest to by its diagonal half-planes (strike_land's
// apron and the frame events share the shape).
}  // namespace

// The move record at an image address, host order (for the other files).
MoveRecord move_record_at(u32 a) { return move_record_load(a); }

// N64 0x8012E1B4: the ring side an angle points at.
s32 angle_to_side(s32 angle) {
    s32 shifted = angle + 4608;
    if (shifted < 0)
        shifted += 1023;
    return (shifted >> 10) & 3;
}

// N64 0x80132AC0: clears the second entry (the frame before) of the slot's button histories, so
// input_press_kind counts a hold only from the first frame of the state that calls this.
void input_history_clear(s32 slot) {
    g_input[slot].held_hist[1] = 0;
    g_input[slot].pressed_hist[1] = 0;
}

// N64 0x80132AE8: how A / B was pressed, from the slot's button history.
// - *out = 0x01 when held through the last 8 entries (a hold; 0x10 with both A and B),
// - 0 when A or B is down now but not through those 8 entries,
// - or 0x02 when neither is down now (a tap; set even when no recent press is found),
// - with 0x04 for A, 0x08 for B and 0x20 when a d-pad direction was held with it.
void input_press_kind(s32 slot, u8 *out) {
    const InputSlot *input = &g_input[slot];
    *out = 0;
    if (input->held & (btn::A | btn::B)) {
        s32 n = 0;
        while (n < 8 && (input->held_hist[n] & (btn::A | btn::B)))
            n++;
        if (n < 8)
            return;
        *out |= press_kind::Held;
        if ((input->held & (btn::A | btn::B)) == (btn::A | btn::B))
            *out |= press_kind::BothHeld;
        if (input->held & btn::A)
            *out |= press_kind::A;
        if (input->held & btn::B)
            *out |= press_kind::B;
        if (input->held & btn::DPad)
            *out |= press_kind::WithDirection;
        return;
    }
    *out = press_kind::Tapped;
    for (s32 i = 1; i < 10; i++) {
        u16 held = input->held_hist[i];
        if (!(held & (btn::A | btn::B)))
            continue;
        if (held & btn::A)
            *out |= press_kind::A;
        if (held & btn::B)
            *out |= press_kind::B;
        if (held & btn::DPad)
            *out |= press_kind::WithDirection;
        return;
    }
}

// N64 0x800EC698: makes move `move` of slot `from`'s move set the wrestler's current move.
// - Sets the record pointer, its animation, its record index and the repeat count.
// - misc_flags bits: 0x01 (record flag 0x8000), 0x02 (one of its finishers, attrs +0x1C / +0x20)
//   and 0x04 (moves 70 / 81).
void wrestler_start_move(Wrestler *w, s32 from, s32 move) {
    w->move_record_id_prev = w->move_record_id;
    w->move_repeat = (s16)(w->move_num == move ? w->move_repeat + 1 : 1);
    w->move_slot = (u8)from;
    w->move = A_MOVESETS + 19728u * (u32)from + 36u * (u32)move;
    w->move_num = (s16)move;
    w->move_anim = (s16)mem_u16(A_MOVE_ANIMS + 1096u * (u32)from + 2u * (u32)move);
    w->move_record_id = (s16)mem_u16(A_MOVE_RECORD_IDS + 1096u * (u32)from + 2u * (u32)move);
    if (mem_u32(w->move + 0x20) & 0x8000)
        w->misc_flags |= misc_flags::FavouriteMove;
    else
        w->misc_flags &= (u16)~misc_flags::FavouriteMove;
    if (w->move_num == mem_s16(w->attrs + offsetof(WrestlerAttrs, finisher)) || w->move_num == mem_s16(w->attrs + offsetof(WrestlerAttrs, finisher2)))
        w->misc_flags |= misc_flags::OwnFinisher;
    else
        w->misc_flags &= (u16)~misc_flags::OwnFinisher;
    if (w->move_num == 70 || w->move_num == 81)
        w->misc_flags |= misc_flags::GrappleFinisher;
    else
        w->misc_flags &= (u16)~misc_flags::GrappleFinisher;
}

// N64 0x800EC880: makes entry `move` of the shared move table the current move (107-111 pick by
// the held object's form).
void wrestler_set_generic_move(Wrestler *w, s32 move) {
    w->move_num = (s16)move;
    w->move_slot = (u8)w->slot;
    s32 table_index = move;
    if ((u32)(move - 107) < 5)
        table_index = move + 5 * mem_s32(A_OBJECTS + 180 * w->held_obj + 4);
    w->move = A_GENERIC_MOVES + 36u * (u32)table_index;
}

// N64 0x80130878: the animation file of the current move: the table 0x8015A700 (by move_anim) plus
// 13090 plus `part`, the part (for most paired moves 0 the attacker's, 1 the receiver's).
s32 move_anim_id(const Wrestler *w, s32 part) {
    return mem_s16(A_MOVE_ANIM_BASES + (u32)(2 * (s32)w->move_anim)) + part + 13090;
}

// N64 0x800EB948: the state step (or the next one with -1) and update_flags bit 0.
void wrestler_set_step(Wrestler *w, s32 step) {
    if (step != -1)
        w->state_step = step;
    else
        w->state_step = w->state_step + 1;
    w->update_flags |= update_flags::RunAgain;
}

// N64 0x800EC8EC: copies the attacker's current move (slot, repeat, number, animations and the
// 36-byte record) into the defender's hit_move fields.
void hit_move_copy(const Wrestler *src, Wrestler *dst) {
    dst->hit_by = src->move_slot;
    dst->hit_move_repeat = src->move_repeat;
    dst->hit_move_num = src->move_num;
    dst->hit_move_anim = src->move_anim;
    dst->hit_move_record_id = src->move_record_id;
    dst->hit_move_record_id_prev = src->move_record_id_prev;
    dst->hit_move = move_record_load(src->move);
}

// N64 0x800EB8B0: clears every loaded wrestler's pair links to w (w's own record included) (pair_slot / pair_slot2
// to -1; update_flags 0x04 off once both are clear).
void pair_link_clear_others(const Wrestler *w) {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)
            continue;
        if (other->pair_slot == w->slot)
            other->pair_slot = -1;
        if (other->pair_slot2 == w->slot)
            other->pair_slot2 = -1;
        if (other->pair_slot == -1 && other->pair_slot2 == -1)
            other->update_flags &= ~update_flags::PairLeader;
    }
}

// N64 0x800EB824: puts two wrestlers into a paired move: states a (w) and b (other), both freed
// of other pairs, linked through pair_slot / pair_other / opponent.
void wrestler_pair_set_state(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b) {
    wrestler_set_state_free(w, state_a);
    wrestler_set_state_free(other, state_b);
    pair_link_clear_others(w);
    pair_link_clear_others(other);
    w->update_flags |= update_flags::PairLeader;
    w->pair_slot = other->slot;
    w->pair_other = other->slot;
    w->opponent = other->slot;
    other->opponent = w->slot;
    other->pair_other = w->slot;
}

// N64 0x800EB77C: wrestler_pair_set_state for a move: both get action_flags 0x01 and update_flags 0x02.
void wrestler_pair_set_state_move(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b) {
    wrestler_pair_set_state(w, state_a, other, state_b);
    w->action_flags |= action_flags::Busy;
    other->action_flags |= action_flags::Busy;
    w->update_flags |= update_flags::Updated;
    other->update_flags |= update_flags::Updated;
}

// N64 0x8011CD3C: the health the odds use: health_max in finisher mode, else health.
s32 wrestler_health_eff(const Wrestler *w) { return (w->meter_flags & meter_flags::FinisherMode) ? w->health_max : w->health; }

// N64 0x8011D05C: adds to the attitude meter unless it is in a fixed mode (meter_flags 0x05, or
// 0x07 off the cage).
// - 100 and above gives SPECIAL (600 frames; 99 for a ringside ally, role_flags 0x01).
// - 0 and below gives the empty meter (300 frames).
void wrestler_add_spirit(Wrestler *w, s32 amount) {
    u8 fixed_mask = (w->location & location::CageWall) ? (meter_flags::SpiritEmpty | meter_flags::FinisherMode) : (meter_flags::SpiritEmpty | meter_flags::Special | meter_flags::FinisherMode);
    if (w->meter_flags & fixed_mask)
        return;
    w->spirit = (s16)(w->spirit + amount);
    if (w->spirit >= 100) {
        if (w->role_flags & role_flags::RingsideAlly) {
            w->spirit = 99;
        } else {
            w->spirit = 100;
            w->spirit_timer = 600;
            w->meter_flags |= meter_flags::Special;
        }
    }
    if (w->spirit <= 0) {
        w->spirit = 0;
        w->spirit_timer = 300;
        w->meter_flags |= meter_flags::SpiritEmpty;
    }
}

// N64 0x8011CF9C: the spirit each side gets from a landed move (`rec`'s hit_move: +0x07 for the
// attacker, +0x08 for the defender).
// - The attacker gets 3 more below 49 health (not in state 73).
// - Each gets a bonus by attrs +5 with bonus_flags 0x02 (the attacker's not below 0).
void spirit_exchange(Wrestler *att, Wrestler *def, const Wrestler *rec) {
    s32 att_gain = rec->hit_move.spirit_att;
    if (att->state != state::GroundHoldDefender && att->health < 49)
        att_gain += 3;
    if (att->bonus_flags & bonus_flags::Bled) {
        att_gain += mem_s8(A_SPIRIT_BONUS + (u32)attr(att, offsetof(WrestlerAttrs, bled_spirit)));
        if (att_gain < 0)
            att_gain = 0;
    }
    wrestler_add_spirit(att, att_gain);
    s32 def_gain = rec->hit_move.spirit_def;
    if (def->bonus_flags & bonus_flags::Bled)
        def_gain += mem_s8(A_SPIRIT_BONUS + (u32)attr(def, offsetof(WrestlerAttrs, bled_spirit)));
    wrestler_add_spirit(def, def_gain);
}

// N64 0x80111F90: counts a hit (and its damage) in the current damage history entry; nothing in
// mode 1 (a pin or ground hold) or 2 (record flag 0x8000000), or for no damage.
void damage_history_add(Wrestler *w, s32 damage, s32 mode) {
    if (mode != 0 || damage == 0)
        return;
    u32 entry = w->damage_history + 2u * (u32)w->damage_hist_pos;
    mem_w8(entry, (u8)(mem_u8(entry) + 1));
    mem_w8(entry + 1, (u8)(mem_u8(entry + 1) + damage));
}

// N64 0x8011CCAC: adds to a body region's condition, not below 0.
void region_add(Wrestler *w, s32 region, f32 delta) {
    f32 condition = w->region[region] + delta;
    if ((f64)condition < 0.0)
        condition = 0.0f;
    w->region[region] = condition;
}

// N64 0x80112074: the damage of the move that hit `d` (its hit_move), from attacker `w`. Returns
// the damage.
// - The base (or the alternate when hit_move_record_id_prev matches move_check) scaled by the
//   attacker's region condition + 50 %, plus (strength - defence) x base / 10 and the spirit
//   difference / 20 (each part not below 0), x1.2 in finisher mode.
// - Off health, and a quarter off health_max (not below 64); with record flag 0x8000000, off neither.
// - Into the damage history, the five regions (state 73 adds the table by both +22 traits), the
//   weakest region, then the spirit exchange.
s32 apply_damage(Wrestler *w, Wrestler *d) {
    d->misc_flags &= (u16)~misc_flags::AltDamage;
    s32 base;
    if (d->hit_move.move_check != 0 && d->hit_move_record_id_prev == d->hit_move.move_check) {
        d->misc_flags |= misc_flags::AltDamage;
        base = (s8)d->hit_move.alt_damage;
    } else {
        base = (s8)d->hit_move.damage;
    }
    s32 region = d->hit_move.region;
    s32 hit_region = d->hit_move.hit_region;
    f32 condition = wrestler_region_condition(w, region);
    s32 parts[3];
    parts[0] = (s32)(((f64)condition + 50.0) * (f64)base * 0.01);
    parts[1] = ((s32)attr(w, offsetof(WrestlerAttrs, attack) + region) - (s32)attr(d, offsetof(WrestlerAttrs, defence) + hit_region)) * base / 10;
    parts[2] = base != 0 ? (w->spirit - d->spirit) / 20 : 0;
    s32 sum = 0;
    for (s32 i = 0; i < 3; i++) {
        if (parts[i] < 0)
            parts[i] = 0;
        sum += parts[i];
    }
    if (w->meter_flags & meter_flags::FinisherMode)
        sum = (s32)((f64)sum * 1.2);
    s32 mode = (d->state == state::GroundHoldDefender || d->state == state::PinDefender || d->state == state::PinFromMoveDefender) ? 1 : 0;
    if (d->hit_move.flags & 0x8000000)
        mode = 2;
    wrestler_add_health(d, -sum, mode);
    damage_history_add(d, sum, mode);
    if (!(d->hit_move.flags & 0x8000000)) {
        s32 max_loss = sum / 4;
        if (max_loss <= 0 && base != 0)
            max_loss = 1;
        d->health_max = (s16)(d->health_max - max_loss);
        if (d->health_max < 65)
            d->health_max = 64;
    }
    for (s32 i = 0; i < 5; i++) {
        f32 region_damage = (f32)(s8)d->hit_move.region_damage[i];
        if (d->state == state::GroundHoldDefender && (f64)region_damage != 0.0)
            region_damage = region_damage + mem_f32(A_REGION_TABLE + 12u * (u32)attr(w, offsetof(WrestlerAttrs, hold_skill)) + 4u * (u32)attr(d, offsetof(WrestlerAttrs, hold_skill)));
        region_damage = -region_damage;
        region_add(d, i, region_damage);
    }
    if (hit_region != 4) {
        f32 weakest = 50.0f;
        for (s32 i = 0; i < 4; i++)
            if (d->region[i] <= weakest)
                weakest = d->region[i];
        if (d->region[hit_region] <= weakest)
            d->weakest_region = (u8)hit_region;
    }
    spirit_exchange(w, d, d);
    spirit_update(d, 3);
    w->meter_flags |= meter_flags::DamageExchanged;
    d->meter_flags |= meter_flags::DamageExchanged;
    return sum;
}

// N64 0x801128C8: rolls a per-mille chance of `kind` for w (against opp): the tables and
// formulas are in the symbol's desc. Kinds 16-18 are fall_chance x 100.
s32 chance_roll(Wrestler *w, Wrestler *opp, s32 kind) {
    s32 health = wrestler_health_eff(w);
    s32 chance = 0;
    switch (kind) {
    case 0: {
        u32 i = band_pairs(0x801461F4, w->spirit);
        chance = mem_s16(0x801461F6 + 4 * i);
        break;
    }
    case 1: {
        s32 own_level = (s8)(attr(w, offsetof(WrestlerAttrs, weight_class)) / 3), opp_level = (s8)(attr(opp, offsetof(WrestlerAttrs, weight_class)) / 3);
        s32 diff = own_level - opp_level;
        u32 i = 0;
        while (w->spirit < mem_s16(0x8014620C + 4 * i))
            i++;
        chance = mem_s16(0x8014620E + 4 * i);
        if (diff > 0)
            chance <<= 1;
        if (opp->grapple_flags & grapple_flags::Strong) {
            s32 own_health = wrestler_health_eff(w);
            if (!(own_health < 192))
                chance <<= 2;
            else if (!(own_health < 128))
                chance <<= 1;
        }
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy)
            return chance_roll(w, opp, 8);
        break;
    }
    case 2: {
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        u32 i = 0;
        if (health < mem_s16(0x80146224)) {
            i = 1;
            while (health < mem_s16(0x80146224 + 8 * i))
                i++;
        }
        chance = (s32)mem_f32(0x80146228 + 8 * i);
        break;
    }
    case 3: {
        u32 i = band_pairs(0x8014624C, w->spirit);
        chance = mem_s16(0x8014624E + 4 * i);
        break;
    }
    case 4: {
        s32 divisor = 15 - attr(opp, offsetof(WrestlerAttrs, bleed_tendency)) - mem_s8(w->move + 9) - (s16)(w->spirit / 30);
        chance = (s32)(1.0 / (f64)divisor * 1000.0);
        break;
    }
    case 5:
        if (wrestler_health_eff(opp) >= 25) {
            chance = 0;
            break;
        }
        chance = (s32)mem_f32(0x80146270 + 4u * (u32)mem_s8(w->move + 10));
        break;
    case 6:
        // Staying in after a TKO stagger: 1000 / (the attrs' +7 row, 0x80146288, + 6 x staggers so far).
        chance = (s32)(1.0 / (f64)(f32)(mem_s8(0x80146288 + (u32)(s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, tko_save))) + 6 * (w->tko_count - 1)) * 1000.0);
        break;
    case 7: {
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        u32 i = 0;
        while (health < mem_s16(0x80146264 + 8 * i))
            i++;
        f32 ratio = (f32)((100 - w->spirit) / 40);
        ratio = ratio / mem_f32(0x80146268 + 8 * i);
        chance = (s32)((f64)ratio * 1000.0);
        break;
    }
    case 8: {
        s32 diff = opp->spirit - w->spirit;
        if (diff < 0)
            diff = 0;
        chance = 500 - 10 * diff;
        break;
    }
    case 9:
        chance = (s32)(1.0 / (f64)(4 - attr(w, offsetof(WrestlerAttrs, weapon_luck))) * 1000.0);
        break;
    case 10: {
        if (w->meter_flags & meter_flags::FinisherMode) {
            chance = 1000;
            break;
        }
        s32 diff = (s8)(attr(opp, offsetof(WrestlerAttrs, weight_class)) / 3) - (s8)(attr(w, offsetof(WrestlerAttrs, weight_class)) / 3);
        s32 row = diff >= 0 ? diff + 1 : 0;
        s32 opp_health = wrestler_health_eff(opp);
        u32 table = 0x8014628C + 20u * (u32)row;
        u32 i = 0;
        if (opp_health < mem_s16(table)) {
            i = 4;
            while (opp_health < mem_s16(table + i))
                i += 4;
        }
        chance = mem_s16(table + i + 2);
        break;
    }
    case 11: {
        u32 i = band_pairs(0x801462F0, w->spirit);
        chance = mem_s16(0x801462F2 + 4 * i);
        break;
    }
    case 12: {
        u32 i = band_pairs(0x80146304, w->escape);
        chance = mem_s16(0x80146306 + 4 * i);
        break;
    }
    case 13: chance = 700; break;
    case 14: chance = 500; break;
    case 15: chance = 600; break;
    case 16:
    case 17:
    case 18: chance = 100 * (s8)w->fall_chance; break;
    case 19: {
        s32 rung_bonus = mem_s8(A_CHANCE19_BY_RUNG + (u32)w->ladder_rung);
        s32 spirit_diff = (s16)(opp->spirit / 5) - (s16)(w->spirit / 5);
        chance = 10 * (rung_bonus + spirit_diff);
        break;
    }
    default: chance = 0; break;
    }
    if (chance > 1000)
        chance = 1000;
    if (chance < 0)
        chance = 0;
    return chance_check(chance);
}

// N64 0x800EC990: counts a landed move in the per-pair statistics (kind 0, 1 or 2: three
// 4 x 4 u16 tables by attacker and defender slot), saturating.
void stats_count(const Wrestler *w, const Wrestler *d, s32 kind) {
    u32 table;
    if (kind == hit_stat::Landed)
        table = A_HIT_STATS;
    else if (kind == hit_stat::Reversal)
        table = A_STATS_B;
    else if (kind == hit_stat::Weapon)
        table = A_STATS_C;
    else
        return;
    u32 own_cell = table + 8u * (u32)w->slot + 2u * (u32)w->slot;
    if (mem_u16(own_cell) <= 0xFFFE)
        mem_w16(own_cell, (u16)(mem_u16(own_cell) + 1));
    u32 pair_cell = table + 8u * (u32)w->slot + 2u * (u32)d->slot;
    if (mem_u16(pair_cell) <= 0xFFFE)
        mem_w16(pair_cell, (u16)(mem_u16(pair_cell) + 1));
}

// N64 0x80122480: an illegal strike under rule 0x2000 (in the ring, on a non-partner's slot that
// shares role_flags 0x10).
// - Under match type 0x80000: marks both (misc_flags 0x1000 / 0x2000, dq_victim).
// - Else: disqualifies the striker (end_flags 0x400) with a sound.
void strike_dq_check(Wrestler *w, const Wrestler *d) {
    if (!(g_match_rules & match_rules::Dq))
        return;
    if (!(w->location & location::InRing))
        return;
    if (w->partner == d->slot || w->slot == d->slot)
        return;
    if (!(w->role_flags & d->role_flags & role_flags::Legal))
        return;
    if (g_match_type & match_type::GuestReferee) {
        w->misc_flags |= misc_flags::Fouled;
        const_cast<Wrestler *>(d)->misc_flags |= misc_flags::FoulVictim;
        w->dq_victim = d->slot;
        return;
    }
    w->end_flags |= end_flags::Disqualified;
    w->dq_victim = d->slot;
    host_sfx(1);
}

// N64 0x80132FFC: the timed-press tracker (R, L, A; per slot a press counter 0x80159450 and bits
// 0x80159458).
// - Op 0 clears bit 1 ("checked this frame").
// - Op 1 records the frame's buttons: a new press of A / L / R restarts the counter with its bit
//   (0x04 A, 0x10 L, 0x08 R), a held one counts it up, and the state adds a bit (0x100 in 51,
//   0x20 / 0x40 in 50 by step, 0x80 in 53).
// - Ops 2 / 3 / 4 (R / L / A) return 1 when that is the recorded button, checked this frame and
//   held less than 3 frames (1 on the frame of the press, so a window of 2), the wrestler has no role_flags 0x01, and a roll of kind 12-15 by the
//   state bit succeeds.
s32 timed_press_check(Wrestler *w, u16 held, u16 pressed, s32 op) {
    u32 counter = A_PRESS_COUNT + 2u * (u32)w->slot;
    u32 bits = A_PRESS_BITS + 2u * (u32)w->slot;
    s32 in_time = 0;
    switch (op) {
    case 0:
        mem_w16(bits, mem_u16(bits) & 0xFFFE);
        return 0;
    case 1: {
        if (pressed & (btn::A | btn::L | btn::R)) {
            mem_w16(counter, 0);
            u16 new_bit = (pressed & btn::R) ? 8 : (pressed & btn::L) ? 16 : 4;
            mem_w16(bits, new_bit);
        }
        if (held & (btn::A | btn::L | btn::R)) {
            s32 counting = 0;
            if ((held & btn::R) && (mem_u16(bits) & 8))
                counting = 1;
            else if ((held & btn::L) && (mem_u16(bits) & 0x10))
                counting = 1;
            else if ((held & btn::A) && (mem_u16(bits) & 4))
                counting = 1;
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
            state_bit = w->state_step == 1 ? 32 : 64;
        else if (w->state == state::KnockedBack)
            state_bit = 128;
        mem_w16(bits, mem_u16(bits) | state_bit);
        return 0;
    }
    case 2:
        if ((mem_u16(bits) & 8) && mem_s16(counter) < 3)
            in_time = 2;
        break;
    case 3:
        if ((mem_u16(bits) & 0x10) && mem_s16(counter) < 3)
            in_time = 2;
        break;
    case 4:
        if ((mem_u16(bits) & 4) && mem_s16(counter) < 3)
            in_time = 2;
        break;
    default:
        break;
    }
    if (w->role_flags & role_flags::RingsideAlly)
        return 0;
    if (in_time == 0)
        return 0;
    u16 tracked_bits = mem_u16(bits);
    if (!(tracked_bits & 1))
        return 0;
    s32 kind = 12;
    if (tracked_bits & 0x20)
        kind = 12;
    if (tracked_bits & 0x40)
        kind = 13;
    if (tracked_bits & 0x80)
        kind = 14;
    if (tracked_bits & 0x100)
        kind = 15;
    return chance_roll(w, nullptr, kind) ? 1 : 0;
}

// N64 0x8012265C: which side the strike comes from.
// - The attacker's facing (reversed for the moves from behind: 219, 61, 269-271, 278, 207 with
//   record flag 0x100000, or up on the cage) halfway toward the direction to the defender.
// - When the defender faces within a quarter turn of that (its back to the strike) it is hit from
//   behind: pose_flags 0x02, strike_flags 0x10000, hit_flags 0x2000000.
// - `no_reversal` (set for strike_flags 0x100000 hits) skips the reversal.
void relative_facing(const Wrestler *w, Wrestler *d, s32 no_reversal) {
    d->pose_flags &= (u16)~pose_flags::FromBehind;
    s32 strike_facing;
    if (no_reversal) {
        strike_facing = w->facing;
    } else {
        s32 move_num = w->move_num;
        s32 reversed;
        if (move_num == 219 || move_num == 61 || (move_num >= 269 && move_num < 272) || move_num == 278)
            reversed = 1;
        else if (move_num == 207)
            reversed = (mem_u32(w->move + 0x20) & 0x100000) != 0;
        else
            reversed = 0;
        if (!reversed && (w->location & location::CageWall))
            reversed = 1;
        strike_facing = reversed ? angle_add(w->facing, 2048) : w->facing;
    }
    s32 angle = angle_to(&w->point_120, &d->point_120);
    s32 diff = angle_diff(angle, strike_facing);
    s32 mid = angle_add(strike_facing, diff / 2);
    if (abs_i(angle_diff(d->facing, mid)) < 1024) {
        d->pose_flags |= pose_flags::FromBehind;
        d->strike_flags |= strike_flags::FromBehind;
        d->hit_flags |= hit_flags::FromBehind;
    }
}

// N64 0x801250C4: the fall animation for the hit's reaction bits (hit_flags 0x100000-0x1000000,
// the highest set wins).
// - 12565 + 2 x the bit's index, + 1 when struck from behind (0x2000000); 12565 is knocked hard
//   onto its back.
// - + 14 below 100 health: 12579 knocked onto its butt, sitting dazed.
// - `fallback` (the caller's a1) when no bit is set, + 14 the same way.
s32 strike_reaction_anim(const Wrestler *w, s32 fallback) {
    u32 reaction_bits = w->hit_flags;
    s32 anim = fallback;
    if (reaction_bits & hit_flags::FromBehind) {
        if (reaction_bits & hit_flags::Reaction0) anim = 12566;
        if (reaction_bits & hit_flags::Reaction1) anim = 12568;
        if (reaction_bits & hit_flags::Reaction2) anim = 12570;
        if (reaction_bits & hit_flags::Reaction3) anim = 12572;
        if (reaction_bits & hit_flags::Reaction6) anim = 12574;
    } else {
        if (reaction_bits & hit_flags::Reaction0) anim = 12565;
        if (reaction_bits & hit_flags::Reaction1) anim = 12567;
        if (reaction_bits & hit_flags::Reaction2) anim = 12569;
        if (reaction_bits & hit_flags::Reaction3) anim = 12571;
        if (reaction_bits & hit_flags::Reaction6) anim = 12573;
    }
    if (w->health < 100)
        anim += 14;
    return anim;
}

// N64 0x8012201C: defender d (blocking in 0x4C, or 50 / 51 / 53 with the timed R) countering
// attacker w's strike.
// - Refused for a partner (unless strike_flags 0x100000).
// - With pose_flags 0x02 on d (from relative_facing; refused in 0x4C, and without strike_flags
//   0x100000 from attacker states that cannot be countered): d dodges alone: sfx 21, d to 0x68
//   (104), no move read.
// - Otherwise with strike_flags 0x100000: d to 0x90 (144).
// - From 183: the pair to 0xBA / 0xBB.
// - Refused when d is on a ladder (location 0x08).
// - From 204: sfx 278 and 0xCD / 0xCE.
// - Refused from states that cannot be countered (by the attacker's state, and move 204 from 0x07).
// - Else d's counter_bits get the move's bit, sfx 21, and the pair goes into a counter: 0x66 / 0x67
//   for bits 0x3800, 0x86 / 0x87 for 0x4400 (grapple_flags), 0x69 / 0x6A (leg caught) for bit 0x01
//   (moves 174 / 175), 0x64 / 0x65 otherwise.
s32 strike_counter_check(Wrestler *d, Wrestler *w) {
    u32 thrown_object = d->strike_flags & strike_flags::ThrownObject;
    if (!thrown_object && d->partner == w->slot)
        return 0;
    s32 attacker_state = w->state;
    // The attacker's state: 0 cannot be countered, 1 can when both are in the same place, 2 can.
    auto counterable = [&](s32 kick) -> s32 {
        if (attacker_state < 36) {
            if (attacker_state < 34) {
                if (attacker_state == state::RunningWeaponStrike)
                    return 1;
                if (attacker_state == state::RunningShoulderBlock)
                    return (!kick && w->move_num == 204) ? 0 : 1;
                return attacker_state == state::ApronStrikeDownToFloor ? 2 : 0;
            }
            return 1;  // 34, 35
        }
        if (attacker_state == state::StrikeFromRaisedPlaceAtFloor)
            return 2;
        if (attacker_state < 192)
            return (attacker_state == state::WeaponSwingLight || attacker_state == state::WeaponSwingHard) ? 1 : 0;
        return attacker_state == state::CageWallStrike ? 2 : 0;
    };
    if (d->pose_flags & pose_flags::FromBehind) {
        if (d->state == state::Blocking)
            return 0;
        if (!thrown_object) {
            s32 can_counter = counterable(1);
            if (can_counter == 0)
                return 0;
            if (can_counter == 1 && !(w->location & d->location & (location::InRing | location::OnFloor | location::RaisedPlaces)))
                return 0;
        }
        host_sfx_slot(d->slot, 21);
        wrestler_set_state_now(d, state::DiveDodge);
        return 1;
    }
    if (thrown_object) {
        wrestler_set_state_now(d, state::HitHoldingBigWeapon);
        return 1;
    }
    if (attacker_state == state::LadderTopStrike) {
        wrestler_pair_set_state_move(d, state::LadderTopShove, w, state::LadderTopYank);
        return 1;
    }
    if (d->location & location::OnLadder)
        return 0;
    d->counter_bits = 0;
    if (attacker_state == state::CageWallStrike) {
        host_sfx_slot(d->slot, 278);
        wrestler_pair_set_state_move(d, state::CageYankAttacker, w, state::CageYankDefender);
        return 1;
    }
    {
        s32 can_counter = counterable(0);
        if (can_counter == 0)
            return 0;
        if (can_counter == 1 && !(w->location & d->location & (location::InRing | location::OnFloor | location::RaisedPlaces)))
            return 0;
    }
    if ((u32)(w->move_num - 174) < 2)
        d->counter_bits |= counter_bits::Kick;
    {
        s32 move_num = w->move_num;
        u32 bit = 0;
        if (move_num == 190) bit = counter_bits::Lunge190;
        else if (move_num == 108) bit = counter_bits::WeaponSwing108;
        else if (move_num == 73) bit = counter_bits::Move73;
        else if (move_num == 107) bit = counter_bits::WeaponSwing107;
        else if (move_num == 186) bit = counter_bits::StrongStrike186;
        else if (move_num == 109) bit = counter_bits::WeaponSwing109;
        else if (move_num == 188) bit = counter_bits::StrongStrike188;
        else if (move_num == 198) bit = counter_bits::Move198;
        else if (move_num == 194) bit = counter_bits::Move194;
        else if (move_num == 192) bit = counter_bits::Move192;
        else if (move_num == 196) bit = counter_bits::Move196;
        else if (move_num == 202) bit = counter_bits::Move202;
        else if (move_num == 200) bit = counter_bits::Move200;
        else if (move_num == 219) bit = counter_bits::Move219;
        d->counter_bits |= bit;
    }
    host_sfx_slot(d->slot, 21);
    if (d->counter_bits & counter_bits::WeaponSwing) {
        wrestler_pair_set_state_move(d, state::WeaponTakeAwayAttacker, w, state::WeaponTakeAwayDefender);
        return 1;
    }
    if (d->counter_bits & counter_bits::GrabCounter) {
        wrestler_pair_set_state_move(d, state::GrappleFromFloorAttacker, w, state::GrappleFromFloorDefender);
        d->grapple_flags = (d->counter_bits & counter_bits::Move219) ? (grapple_flags::FloorToApron | grapple_flags::CounterGrab) : (u32)grapple_flags::CounterGrab;
        return 1;
    }
    stats_count(d, w, hit_stat::Reversal);
    if (d->counter_bits & counter_bits::Kick)
        wrestler_pair_set_state_move(d, state::CaughtLegHolder, w, state::CaughtLegHeld);
    else
        wrestler_pair_set_state_move(d, state::StrikeCounterAttacker, w, state::StrikeCounterDefender);
    return 1;
}

// N64 0x801227A4: after a landed move, whether the defender bleeds or staggers toward a TKO.
// - Bleeds: rule 0x800, the move's bleed class, the defender's bleed trait, not a partner,
//   chance_roll kind 4.
// - Staggers toward a TKO: the move's TKO class, chance_roll kind 5; not on the apron nor in
//   finisher mode.
// - Sets tko_flags and the state: 0x2F (47) when it bleeds, else 0x2E (46). `how` (0 from a strike
//   or dive, 1 from a hit while down, 2 from a move) picks the pose bits: 0x04 slumped in the
//   corner, 0x08 lying; 2 also sets end_pose, and FaceDown when lying.
s32 move_aftermath_check(const Wrestler *w, Wrestler *att, Wrestler *d, s32 how) {
    d->fall_move = (s16)mem_u16(A_MOVE_ANIMS + 1096u * (u32)(s32)(s8)w->move_slot + 2u * (u32)(s32)w->move_num);
    u32 tko_bits = 0;
    if ((g_match_rules & match_rules::Bleeding) && mem_s8(w->move + 9) != 0 && attr(d, offsetof(WrestlerAttrs, bleed_tendency)) != 0 && att->partner != d->slot &&
        att->slot != d->slot && chance_roll(att, d, 4)) {
        if (g_match_rules & match_rules::FirstBlood) {
            u8 att_e9 = att->role_flags, def_e9 = d->role_flags;
            if ((att_e9 & def_e9 & role_flags::Legal) || ((att_e9 & role_flags::GuestReferee) && (def_e9 & role_flags::Legal)))
                tko_bits = ((g_match_type & match_type::GuestReferee) ? 0 : tko_flags::FirstBlood) | tko_flags::Bleeding;
            else if (!(def_e9 & role_flags::Legal) && !(d->bonus_flags & bonus_flags::Bled))
                tko_bits |= tko_flags::Bleeding;
        } else if (!(d->bonus_flags & bonus_flags::Bled)) {
            tko_bits = tko_flags::Bleeding;
        }
    }
    if (mem_s8(w->move + 10) != 0 && !(d->location & location::OnApron) && !(d->meter_flags & meter_flags::FinisherMode) && chance_roll(att, d, 5)) {
        tko_bits |= tko_flags::TkoRoll;
        if (att->meter_flags & meter_flags::FinisherMode)
            tko_bits |= tko_flags::StayInByChance;
        if (g_match_rules & match_rules::Tko) {
            if (g_match_type & match_type::GuestReferee)
                tko_bits |= tko_flags::NoFall;
            else if ((d->location & (location::OnFloor | location::RaisedPlaces)) && !(g_match_rules & match_rules::FallsCountAnywhere))
                tko_bits |= tko_flags::NoFall;
            else if (!(att->role_flags & d->role_flags & role_flags::Legal))
                tko_bits |= tko_flags::NoFall;
            else if (att->partner == d->slot)
                tko_bits |= tko_flags::NoFall;
            else if (att->slot == d->slot)
                tko_bits |= tko_flags::NoFall;
        } else {
            tko_bits |= tko_flags::NoFall;
        }
    }
    if (!(tko_bits & (tko_flags::TkoRoll | tko_flags::Bleeding)))
        return 0;
    if (how == 0) {
        if (d->state == state::SlumpedInCorner)
            tko_bits |= tko_flags::FromSlump;
    } else if (how == 1) {
        tko_bits |= tko_flags::FromLyingPose;
    } else if (how == 2) {
        u8 pose = d->anim_player.pose_class;
        d->end_pose = pose;
        if ((s8)pose >= 20) {
            tko_bits |= tko_flags::FromLyingPose;
            if (pose & 1)
                d->pose_flags |= pose_flags::FaceDown;
            else
                d->pose_flags &= (u16)~pose_flags::FaceDown;
        }
    }
    d->tko_flags = (u16)tko_bits;
    wrestler_set_state_free_now(d, (tko_bits & tko_flags::Bleeding) ? state::BleedingStagger : state::TechnicalKnockoutStagger);
    return 1;
}

// N64 0x80120D98: who strike / grapple kind `kind` (0-31) could reach, into out[] (-1 ended; up
// to 10).
// - By kind: an exclude mask over action_flags | location << 16, an include mask and one state always
//   accepted.
// - The loaded wrestlers other than itself (kind 0 skips the partner, 24 the object's last_hit).
// - Then (except kinds 25 / 26) standing ladders as 100 + index: within 150 in height, or at any
//   height for kind 24.
// - The current opponent is swapped with the first.
void hit_candidates(const Wrestler *w, s32 obj, s32 kind, s32 *out) {
    for (s32 i = 0; i < 11; i++)
        out[i] = -1;
    u32 ex_f80 = 0, ex_loc = 0;
    u32 include_mask = 0xFFFFFFFFu;
    s32 accept_state = -1;
    s32 frame = w->anim_frame, hold_frame = w->anim_player.hit_end;
    u16 loc = w->location;
    switch (kind) {
    case 0:
        if (w->grapple_flags & grapple_flags::Grab) {
            ex_f80 = 195; ex_loc = 26; include_mask = 32;
        } else {
            ex_f80 = 3;
            if (w->grapple_flags & grapple_flags::FromApron) {
                ex_loc = 6;
            } else {
                accept_state = 82;
                if (loc & location::InRing)
                    ex_loc = 4;
                else if (loc & location::RaisedPlaces)
                    ex_loc = 4;
            }
        }
        break;
    case 1: case 3: case 21: case 22: case 25: case 28: case 29: case 30:
        ex_f80 = 13;
        if (loc & location::InRing)
            ex_loc = 4;
        else if (loc & location::OnFloor)
            ex_loc = 961;
        accept_state = 9;
        break;
    case 2: case 4:
        ex_f80 = 5; include_mask = 8;
        break;
    case 5: case 8: case 9: case 12: case 31:
        ex_f80 = 5;
        if (frame < hold_frame || (mem_u32(w->move + 0x20) & 0x100))
            ex_f80 = 13;
        else if (frame == hold_frame)
            include_mask = 8;
        if (loc & location::InRing)
            ex_loc = 1028;
        else if (loc & location::OnFloor)
            ex_loc = 3;
        accept_state = 130;
        break;
    case 6: case 7: case 11: case 14:
        ex_f80 = 5;
        if (frame < hold_frame)
            include_mask = 0x80000;
        else if (frame == hold_frame)
            include_mask = 8;
        if (loc & location::InRing)
            ex_loc = 4;
        else if (loc & location::OnFloor)
            ex_loc = 3;
        break;
    case 10: case 13:
        ex_f80 = 13;
        if (loc & location::InRing)
            ex_loc = 4;
        else if (!(loc & location::OnApron))
            ex_loc = 3;
        break;
    case 15: case 16:
        ex_f80 = 5;
        if (loc & location::InRing)
            ex_loc = 4;
        else if (loc & location::OnFloor)
            ex_loc = 3;
        accept_state = 130;
        break;
    case 17: ex_f80 = 13; ex_loc = 6; break;
    case 18: ex_f80 = 5; ex_loc = 5; break;
    case 19: ex_f80 = 13; ex_loc = 3; break;
    case 20: ex_f80 = 517; include_mask = 256; break;
    case 23: ex_f80 = 13; break;
    case 24: ex_f80 = 13; accept_state = 9; break;
    case 26: ex_f80 = 13; include_mask = 0x80000; break;
    case 27: ex_f80 = 13; ex_loc = 963; break;
    default: break;
    }
    u32 exclude_mask = ex_f80 | (ex_loc << 16);
    s32 n = 0;
    for (s32 slot = 0; slot < 4; slot++) {
        const Wrestler *other = &g_wrestlers[slot];
        if (slot == w->slot || other->roster_id == -1)
            continue;
        if (kind == 24 && slot == mem_s32(A_OBJECTS + 180 * obj + 0x10))
            continue;
        u32 place_flags = (u32)other->action_flags | ((u32)other->location << 16);
        if (other->state != accept_state) {
            if (place_flags & exclude_mask)
                continue;
            if (!(place_flags & include_mask))
                continue;
        }
        if (kind == 0 && slot == w->partner)
            continue;
        out[n++] = slot;
    }
    if ((u32)(kind - 25) >= 2) {
        for (s32 j = 0; j < 7; j++) {
            u32 obj_addr = A_OBJECTS + 180u * (u32)j;
            if (mem_s32(obj_addr + 4) != 25)
                continue;
            if ((mem_u32(obj_addr + 0x20) & 0x41040000u) != 0x1040000u)
                continue;
            f32 dy = absf(mem_f32(obj_addr + 0x48) - w->pos.y);
            if ((f64)dy < 150.0 || kind == 24)
                out[n++] = 100 + j;
        }
    }
    if (out[0] != -1) {
        for (s32 i = 0; out[i] != -1; i++) {
            if (out[i] != w->opponent)
                continue;
            if (i == 0)
                break;
            s32 swap = out[0];
            out[0] = out[i];
            out[i] = swap;
            break;
        }
    }
}

// N64 0x8012069C: the target a strike of kind `kind` reaches this frame: a slot, 100 + an object,
// or -1.
// - Only inside the move's active window (anim_player.hit_start to +9; not for a thrown object, kind 24).
// - For each candidate: kinds 2 / 4 take the current opponent in the same place, 20 / 23 any
//   wrestler.
// - The others need the two bodies (for kind 24 the object's tip and the target's body) within 460
//   and an attacking joint (the move's joint lists,
//   kinds 5-16 / 28 / 31; the move's joint bytes 13-15 for the rest; the held or thrown
//   weapon's middle, with half its length as the reach, for 3 / 24)
//   within the summed joint radii of the target's joints 5 and 1 (an object: 60) and inside the
//   target's height window.
s32 strike_hit_test(Wrestler *w, s32 obj, s32 kind) {
    if (kind != 24) {
        if (w->anim_frame < w->anim_player.hit_start || w->anim_player.hit_end < w->anim_frame)
            return -1;
    }
    s32 candidates[11];
    hit_candidates(w, obj, kind, candidates);
    Vec3 origin;
    f32 tip_radius = 0.0f;
    if (kind == 24)
        tip_radius = weapon_mid_point(w, obj, &origin);
    else
        origin = w->point_120;
    for (s32 i = 0; candidates[i] != -1; i++) {
        s32 target = candidates[i];
        const Wrestler *target_wrestler = nullptr;
        Vec3 target_pos;
        f32 low, high;
        f32 obj_reach = 60.0f;
        if (target < 100) {
            target_wrestler = &g_wrestlers[target];
            target_pos = target_wrestler->point_120;
            f32 lowest = 10000.0f;
            for (s32 j = 0; j < 19; j++) {
                f32 y = wrestler_joint(target_wrestler, j)->y;
                if (y < lowest)
                    lowest = y;
            }
            low = lowest;
            high = lowest + mem_f32(A_HEIGHT_WINDOW + 112u * (u32)target);
        } else {
            u32 obj_addr = A_OBJECTS + 180u * (u32)(target - 100);
            target_pos.x = mem_f32(obj_addr + 0x44);
            target_pos.y = mem_f32(obj_addr + 0x48);
            target_pos.z = mem_f32(obj_addr + 0x4C);
            high = (f32)((f64)target_pos.y + 126.0);
            low = (f32)((f64)target_pos.y - 126.0);
        }
        if ((u32)(kind - 1) >= 31)
            continue;
        s32 path;  // 0: opponent in place, 1: any wrestler, 2: joint lists, 3: move joints
        switch (kind) {
        case 2: case 4: path = 0; break;
        case 20: case 23: path = 1; break;
        case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 16:
        case 28: case 31: path = 2; break;
        default: path = 3; break;
        }
        if (path == 0) {
            if (target < 100 && target == w->opponent && (w->location & target_wrestler->location & (location::InRing | location::OnFloor | location::RaisedPlaces)))
                return target;
            continue;
        }
        if (path == 1) {
            if (target < 100)
                return target;
            continue;
        }
        if (!((f64)dist_to(&origin, &target_pos) <= 460.0))
            continue;
        u32 target_radius = A_JOINT_RADIUS_1BASED + 112u * (u32)target;
        s32 rows = 3;
        if (path == 3 && (kind == 3 || kind == 24))
            rows = 1;
        for (s32 row = 0; row < rows; row++) {
            s32 joint_byte = mem_s8(w->move + 13 + row);
            // The attacking joints of this row.
            s8 single[2] = {(s8)joint_byte, -1};
            const s8 *list = single;
            u32 joint_list = 0;
            if (path == 2) {
                joint_list = mem_u32(A_JOINT_LISTS + 4u * (u32)joint_byte);
                if (mem_s8(joint_list) == -1)
                    continue;
            }
            for (s32 k = 0;; k++) {
                s32 j;
                if (path == 2) {
                    j = mem_s8(joint_list + (u32)k);
                    if (j == -1)
                        break;
                } else {
                    if (k > 0)
                        break;
                    j = list[0];
                }
                Vec3 joint_pos;
                f32 reach;
                if (path == 3 && kind == 3) {
                    reach = weapon_mid_point(w, w->held_obj, &joint_pos);
                } else if (path == 3 && kind == 24) {
                    joint_pos = origin;
                    reach = tip_radius;
                } else {
                    joint_pos = *wrestler_joint(w, j - 1);
                    reach = mem_f32(A_JOINT_RADIUS_1BASED + 112u * (u32)w->slot + 4u * (u32)j);
                }
                if (target < 100) {
                    for (s32 entry = 0;; entry++) {
                        s32 target_joint = mem_s8(A_TARGET_JOINTS + (u32)entry);
                        if (target_joint == -1)
                            break;
                        f32 dist = dist_to(&joint_pos, wrestler_joint(target_wrestler, target_joint - 1));
                        f32 limit = reach + mem_f32(target_radius + 4u * (u32)target_joint);
                        if (dist <= limit && joint_pos.y <= high && low <= joint_pos.y)
                            return target;
                    }
                } else {
                    f32 dist = dist_to(&joint_pos, &target_pos);
                    if (dist <= reach + obj_reach && joint_pos.y <= high && low <= joint_pos.y)
                        return target;
                }
            }
        }
    }
    return -1;
}

// N64 0x80121330: strike `flags` from w lands on `target` (a slot, or 100 + an object, which is
// knocked away).
// - A wrestler is hit unless in a hold without action_flags 0x200, or a guest referee counting or at a hold (stay_flags
//   0x05).
// - It takes the strike (opponent, strike_flags, weapon dropped, the side it was hit from, the
//   move copied) and the reaction bit by the move's reaction kind.
// - A blocking defender may counter (within 3 frames: strike_counter_check) or hold the block
//   (0x4D) unless the strike is unblockable; states 50 / 51 / 53 may counter with the timed R press.
// - Then the statistics and the DQ check.
// - Then where it goes: a ladder (178), the cage wall, the apron (45 with a hit bit: onto it or off it), or the
//   ring: the aftermath (bleeding / TKO), hits_taken, the hit bits, and a weighted reaction
//   (knocked down 45 or knocked back 53) from the tables by strike flags, health band, the defender's
//   state (running, off balance, dazed, else) and, for a weak strike in the last case, hits_taken.
void strike_land(Wrestler *w, s32 target, u32 flags) {
    if (target >= 100) {
        s32 kind = (flags & (strike_flags::ShoulderBlock | strike_flags::RunningAtWhippedOrSlumped | strike_flags::RunningWeapon | strike_flags::RunningAtUpsideDown)) ? 4 : 5;
        if (flags & (strike_flags::Strong | strike_flags::AtRunner | strike_flags::GetupAttack))
            kind = 6;
        if (flags & strike_flags::WeaponSwing)
            kind = w->state == state::WeaponSwingHard ? 8 : 7;
        u32 obj_pos_addr = A_OBJECTS + 180u * (u32)(target - 100) + 0x44;
        Vec3 obj_pos = {mem_f32(obj_pos_addr), mem_f32(obj_pos_addr + 4), mem_f32(obj_pos_addr + 8)}, dir;
        vec_from_angle(angle_to(&w->point_120, &obj_pos), 1.0f, &dir);
        object_set_motion(target - 100, kind, &dir);
        return;
    }
    Wrestler *d = &g_wrestlers[target];
    if ((d->action_flags & action_flags::InHold) && !(d->action_flags & action_flags::RearHold))
        return;
    if (d->stay_flags & stay_flags::OnTheMat)
        return;
    w->hits_taken = 0;
    d->pair_other = w->slot;
    if (w->partner != d->slot)
        d->opponent = w->slot;
    d->strike_flags = flags;
    d->hit_flags = 0;
    weapon_release(d, 0);
    if (d->strike_flags & strike_flags::ThrownObject) {
        relative_facing(w, d, 1);
        d->hit_flags |= hit_flags::ThrownObject;
    } else {
        relative_facing(w, d, 0);
        hit_move_copy(w, d);
    }
    switch (d->hit_move.reaction) {
    case 0: d->hit_flags |= hit_flags::Reaction0; break;
    case 1: d->hit_flags |= hit_flags::Reaction1; break;
    case 2: case 5: d->hit_flags |= hit_flags::Reaction2; break;
    case 6: d->hit_flags |= hit_flags::Reaction6; break;
    default: d->hit_flags |= hit_flags::Reaction3; break;
    }
    s32 defender_state = d->state;
    s32 stat_kind = hit_stat::Landed;
    if (defender_state == state::Blocking) {
        if (!(d->role_flags & role_flags::RingsideAlly)) {
            if ((s16)d->count_timer < 3 && strike_counter_check(d, w))
                return;
            if (!(d->strike_flags & (strike_flags::WeaponSwing | strike_flags::RunningWeapon | strike_flags::ThrownObject))) {
                if (!(d->pose_flags & pose_flags::FromBehind)) {
                    if (!((d->strike_flags & strike_flags::ApronToFloor) && (d->location & location::LadderTop))) {
                        wrestler_set_state_now(d, state::BlockHit);
                        if (d->location & location::OnLadder)
                            d->state_step = 4;
                        return;
                    }
                }
            }
        }
    } else if (defender_state == state::BlockHit) {
        if (!(d->role_flags & role_flags::RingsideAlly) && !(d->strike_flags & (strike_flags::WeaponSwing | strike_flags::RunningWeapon | strike_flags::ThrownObject)) && !(d->pose_flags & pose_flags::FromBehind)) {
            if (!(d->strike_flags & strike_flags::ApronToFloor))
                return;
            if (!(d->location & location::LadderTop))
                return;
        }
    } else if (defender_state == state::Dazed || defender_state == state::OffBalance || defender_state == state::KnockedBack) {
        if (timed_press_check(d, 0, 0, 2) && strike_counter_check(d, w))
            return;
    } else if (defender_state == state::DrapedOverRopes) {
        d->strike_flags |= strike_flags::DrapedOnRopes;
    } else if (defender_state == state::HeldUpsideDown) {
        d->strike_flags |= strike_flags::HeldUpsideDown;
    } else if (defender_state == state::TeeteringAtEdge) {
        d->strike_flags |= strike_flags::AtDropEdge;
    } else if (defender_state == state::SlumpedInCorner) {
        if (d->frame_flags & frame_flags::CornerSlumped)
            d->strike_flags |= strike_flags::CornerSlumped;
    } else if (defender_state == state::Taunt) {
        wrestler_add_spirit(d, -10);
    } else if (defender_state == state::ApronDodge) {
        if ((d->strike_flags & (strike_flags::Weak | strike_flags::Strong | strike_flags::ShoulderBlock | strike_flags::WeaponSwing | strike_flags::RunningWeapon | strike_flags::AtCornerSlump | strike_flags::AtUpsideDown)) && (w->location & location::InRing))
            return;
    }
    if (d->strike_flags & (strike_flags::WeaponSwing | strike_flags::RunningWeapon | strike_flags::ThrownObject)) {
        if (d->strike_flags & (strike_flags::WeaponSwing | strike_flags::RunningWeapon))
            object_sfx(w->slot, w->held_obj, 0);
        stat_kind = hit_stat::Weapon;
    }
    stats_count(w, d, stat_kind);
    w->contact_flags &= ~contact_flags::StrikeDodged;
    if (d->strike_flags & (strike_flags::WeaponSwing | strike_flags::RunningWeapon | strike_flags::ThrownObject))
        strike_dq_check(w, d);
    if (d->location & location::OnLadder) {
        wrestler_set_state_free_now(d, state::LadderHit);
        if (!(d->strike_flags & (strike_flags::Weak | strike_flags::ApronIntoRing | strike_flags::ApronToFloor)))
            d->scratch_flags |= 1;
        if (d->strike_flags & (strike_flags::ShoulderBlock | strike_flags::RunningAtWhippedOrSlumped | strike_flags::RunningWeapon | strike_flags::RunningAtUpsideDown))
            d->scratch_flags |= 2;
        if ((d->strike_flags & strike_flags::WeaponSwing) && w->state == state::WeaponSwingHard)
            d->scratch_flags |= 2;
        return;
    }
    if (d->location & location::CageWall) {
        if (d->strike_flags & strike_flags::AtCageClimber)
            w->cage_flags |= cage_flags::HitClimber;
        return;
    }
    if (d->location & location::OnApron) {
        u32 strike_bits = d->strike_flags;
        u32 apron_bit = 0;
        if (strike_bits & strike_flags::Weak)
            apron_bit = chance_check(700) ? hit_flags::ApronFall : hit_flags::OffApron;
        if (strike_bits & (strike_flags::ApronIntoRing | strike_flags::ApronToFloor | strike_flags::ApronAlong))
            apron_bit = chance_check(800) ? hit_flags::ApronFall : hit_flags::OffApron;
        if (strike_bits & (strike_flags::Strong | strike_flags::AtRunner | strike_flags::GetupAttack | strike_flags::WeaponSwing | strike_flags::ThrownObject))
            apron_bit = hit_flags::OffApron;
        if (strike_bits & (strike_flags::ShoulderBlock | strike_flags::RunningAtWhippedOrSlumped | strike_flags::RunningWeapon | strike_flags::RunningAtUpsideDown)) {
            apron_bit = hit_flags::OffApronByRunner;
            if (w->location & location::OnFloor)
                apron_bit = hit_flags::OffApron;
        }
        if (apron_bit == 0)
            apron_bit = hit_flags::OffApron;
        d->hit_flags |= apron_bit;
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    if (!(d->strike_flags & (strike_flags::HeldUpsideDown | strike_flags::ThrownObject))) {
        if (move_aftermath_check(w, w, d, 0))
            return;
    }
    if (!(d->strike_flags & strike_flags::ThrownObject)) {
        d->hits_taken = (u8)(d->hits_taken + 1);
        if ((s8)d->hits_taken >= 5)
            d->hits_taken = 4;
    }
    hits_taken_decay(d, 0);
    u32 strike_bits = d->strike_flags;
    if ((strike_bits & (strike_flags::RunningAtWhippedOrSlumped | strike_flags::CornerSlumped)) == (strike_flags::RunningAtWhippedOrSlumped | strike_flags::CornerSlumped))
        d->hit_flags |= (hit_flags::CornerRunHit | hit_flags::KnockedBack);
    if ((strike_bits & (strike_flags::RunningAtWhippedOrSlumped | strike_flags::FromBehind)) == strike_flags::RunningAtWhippedOrSlumped && !(d->hit_flags & hit_flags::CornerRunHit))
        d->hit_flags |= hit_flags::RunningStrikeFront;
    if ((strike_bits & (strike_flags::RunningAtUpsideDown | strike_flags::HeldUpsideDown)) == (strike_flags::RunningAtUpsideDown | strike_flags::HeldUpsideDown))
        d->hit_flags |= hit_flags::UpsideDownFall;
    if ((strike_bits & (strike_flags::ShoulderBlock | strike_flags::FromBehind)) == strike_flags::ShoulderBlock)
        d->hit_flags |= hit_flags::RunningStrikeFront;
    if ((strike_bits & strike_flags::Strong) && d->hit_move.fall != 0)
        d->hit_flags |= hit_flags::StrongStrikeFall;
    if (strike_bits & strike_flags::CornerRebound) {
        d->hit_flags |= hit_flags::CornerRebound;
        if (chance_check(500))
            d->hit_flags |= hit_flags::KnockedBack;
    }
    if ((strike_bits & (strike_flags::RunningWeapon | strike_flags::FromBehind | strike_flags::CornerSlumped | strike_flags::HeldUpsideDown)) == strike_flags::RunningWeapon)
        d->hit_flags |= hit_flags::RunningWeaponFront;
    if (strike_bits & strike_flags::AtCornerSlump) {
        if (strike_bits & strike_flags::CornerSlumped)
            d->hit_flags |= hit_flags::CornerStrike;
        else
            d->strike_flags = (strike_bits & ~strike_flags::AtCornerSlump) | strike_flags::Weak;
    }
    strike_bits = d->strike_flags;
    if (strike_bits & strike_flags::AtUpsideDown) {
        if (strike_bits & strike_flags::HeldUpsideDown)
            d->hit_flags |= hit_flags::UpsideDownStrike;
        else
            d->strike_flags = (strike_bits & ~strike_flags::AtUpsideDown) | strike_flags::Weak;
    }
    strike_bits = d->strike_flags;
    if (strike_bits & strike_flags::DrapedOnRopes) {
        if (strike_bits & strike_flags::ApronIntoRing) {
            d->strike_flags &= ~strike_flags::DrapedOnRopes;
        } else {
            if ((strike_bits & strike_flags::Weak) && !chance_roll(d, nullptr, 18)) {
                wrestler_set_state_now(d, state::DrapedOverRopes);
                d->state_step = 6;
                return;
            }
            wrestler_set_state_now(d, state::KnockedOverTopRope);
            d->scratch_flags |= 1;
            return;
        }
    }
    if (d->hit_flags & hit_flags::KnockedBack) {
        wrestler_set_state_free_now(d, state::KnockedBack);
        return;
    }
    strike_bits = d->strike_flags;
    if (strike_bits & strike_flags::CornerSlumped)
        d->hit_flags |= (strike_bits & strike_flags::ApronIntoRing) ? (hit_flags::CornerKnockdown | hit_flags::CornerFromApron) : hit_flags::CornerKnockdown;
    if ((strike_bits & strike_flags::HeldUpsideDown) && !(d->hit_flags & hit_flags::UpsideDownStrike))
        d->hit_flags |= hit_flags::UpsideDownFall;
    if ((strike_bits & strike_flags::AtDropEdge) && (mem_u16(d->grab_zone_info + 40) & 4)) {
        d->hit_flags |= (strike_bits & strike_flags::Weak) ? hit_flags::EdgeFallWeak : hit_flags::EdgeFallOther;
        d->state_step = 4;
        return;
    }
    if (d->hit_flags & (hit_flags::UpsideDownStrike | hit_flags::UpsideDownFall | hit_flags::CornerKnockdown | hit_flags::CornerStrike | hit_flags::CornerRunHit | hit_flags::CornerRebound | hit_flags::RunningStrikeFront | hit_flags::RunningWeaponFront | hit_flags::StrongStrikeFall)) {
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    if (strike_bits & (strike_flags::ShoulderBlock | strike_flags::RunningAtWhippedOrSlumped | strike_flags::RunningWeapon | strike_flags::RunningAtUpsideDown)) {
        // The GetupAttack test is in the machine code (0x80121C5C-0x80121C78) but never passes: each of the 17 calls
        // passes one strike bit, and nothing above adds GetupAttack (0x100) to a running bit. A running strike
        // always takes the else.
        if ((strike_bits & strike_flags::GetupAttack) && d->hit_move.reaction == 4)
            d->hit_flags |= hit_flags::MoveReaction;
        else
            d->hit_flags |= hit_flags::KnockedDown;
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    if (d->hit_move.reaction == 4) {
        d->hit_flags |= hit_flags::MoveReaction;
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    if (strike_bits & strike_flags::FromCage) {
        if (w->meter_flags & meter_flags::FinisherMode) {
            if (chance_check(300)) {
                d->hit_flags |= hit_flags::MoveReaction;
                wrestler_set_state_free_now(d, state::KnockedDown);
            } else if (chance_check(850)) {
                d->hit_flags |= hit_flags::KnockedBack;
                wrestler_set_state_free_now(d, state::KnockedBack);
            } else {
                d->hit_flags |= hit_flags::KnockedDown;
                wrestler_set_state_free_now(d, state::KnockedDown);
            }
        } else if (chance_check(800)) {
            d->hit_flags |= hit_flags::MoveReaction;
            wrestler_set_state_free_now(d, state::KnockedDown);
        } else {
            d->hit_flags |= hit_flags::KnockedBack;
            wrestler_set_state_free_now(d, state::KnockedBack);
        }
        return;
    }
    s32 health = wrestler_health_eff(d);
    u32 band = 0;
    while (band < 4 && health < mem_s16(A_HEALTH_BANDS + 2 * band))
        band++;
    u32 row;
    if (strike_bits & strike_flags::ApronToFloor) {
        row = 0x80146980 + 4 * band;
    } else if (d->action_flags & action_flags::Running) {
        if (strike_bits & (strike_flags::Strong | strike_flags::WeaponSwing | strike_flags::ThrownObject)) row = 0x80146910 + 4 * band;
        else if (strike_bits & strike_flags::AtRunner) row = 0x80146920;
        else if (strike_bits & strike_flags::Weak) row = 0x80146900 + 4 * band;
        else row = 0x80146924;
    } else if (d->state == state::OffBalance) {
        if (strike_bits & (strike_flags::Strong | strike_flags::WeaponSwing | strike_flags::ThrownObject)) row = 0x80146938 + 4 * band;
        else if (strike_bits & strike_flags::AtRunner) row = 0x80146948;
        else if (strike_bits & strike_flags::Weak) row = 0x80146928 + 4 * band;
        else row = 0x8014694C;
    } else if (d->state == state::Dazed) {
        if (strike_bits & (strike_flags::Strong | strike_flags::WeaponSwing | strike_flags::ThrownObject)) row = 0x80146968 + 4 * band;
        else if (strike_bits & strike_flags::AtRunner) row = 0x80146978;
        else if (strike_bits & strike_flags::Weak) row = 0x80146950 + 6 * band;
        else row = 0x8014697C;
    } else {
        if (strike_bits & (strike_flags::Strong | strike_flags::WeaponSwing | strike_flags::ThrownObject)) row = 0x801468E8 + 4 * band;
        else if (strike_bits & strike_flags::AtRunner) row = 0x801468F8;
        else if (strike_bits & strike_flags::Weak) row = A_REACT_TBL + 16u * (u32)(s8)d->hits_taken + 4 * band;
        else row = 0x801468FC;
    }
    s32 roll = rand_pool_next();
    s32 pick = 0;
    for (;;) {
        s32 weight = mem_s16(row + 2u * (u32)pick);
        if (!(weight < roll))
            break;
        roll -= weight;
        pick++;
        if (pick >= 4)
            break;
    }
    if (strike_bits & (strike_flags::Strong | strike_flags::AtRunner | strike_flags::GetupAttack | strike_flags::WeaponSwing | strike_flags::ThrownObject))
        pick++;
    if (pick == 0) {
        d->hit_flags |= hit_flags::MoveReaction;
        wrestler_set_state_free_now(d, state::KnockedDown);
    } else if (pick == 1) {
        d->hit_flags |= hit_flags::KnockedBack;
        wrestler_set_state_free_now(d, state::KnockedBack);
    } else if (pick == 2) {
        d->hit_flags |= hit_flags::KnockedDown;
        wrestler_set_state_free_now(d, state::KnockedDown);
    } else {
        wrestler_set_state_free_now(d, state::KnockedDown);
    }
}

// N64 0x80122B18: keeps a striker inside its place with scale 2 (joints 24782; in state 26 past
// the hit window's last frame, hit_end, joints 14).
void strike_keep_in_bounds(Wrestler *w) {
    if (w->state == state::CornerReboundStrike) {
        if (!(w->anim_player.hit_end < w->anim_frame))
            return;
        keep_in_bounds_self(w, 2.0f, 0, 14);
        return;
    }
    keep_in_bounds_self(w, 2.0f, 0, 24782);
}

// N64 0x8012C0D8: the strong strike's push against the other bodies: scale 2 up to the last frame of
// the hit window (hit_end); past it scale 4, with pose_flags 0x6000 while the end pose is 20-47 or 2.
void strike_slide(Wrestler *w) {
    f32 scale;
    s32 exclude = -1;
    if (!(w->anim_player.hit_end < w->anim_frame)) {
        scale = 2.0f;
    } else {
        scale = 4.0f;
        u8 pose = w->anim_player.pose_class;
        if ((u32)(pose - 20) < 28 || pose == 2)
            w->pose_flags |= pose_flags::InMove | pose_flags::Sliding;
    }
    wrestler_push_apart(w, nullptr, scale, 0, exclude, 1);
}

// N64 0x800EB970: whether `opp`'s body is within `reach` of w's point_120 (ground attacks, break-ups,
// pick-ups, covers and the like).
// - The opponent's body: a lying body when it is down, has pose_flags 0x2000, or in mode 1; else a
//   33-unit disc at its facing.
// - *angle gets the direction to it.
s32 body_in_reach(Wrestler *w, Wrestler *opp, f32 reach, s32 *angle, s32 mode) {
    Body body;
    if ((opp->action_flags & action_flags::Down) || ((opp->pose_flags >> 13) & 1) || mode == 1) {
        lying_body_axis(opp, &body);
    } else {
        body.rx = 33.0f;
        body.ry = 0.0f;
        body.rz = 33.0f;
        body.angle = opp->facing;
        body.center = opp->point_120;
    }
    f32 body_dist = body_radius_toward(&body, &w->point_120);
    f32 segment[9];
    segment_distance(&w->point_120, &body.center, segment);
    if (angle)
        *angle = (s32)segment[7];
    return (segment[4] < body_dist + reach) ? 1 : 0;
}

// N64 0x801301F4: whether `w`'s animation is in the lying-animation list at 0x8014DAC0.
// - The list (0 ended): 12877-12900, 12202, 12227, 12520, 12521, and 12613 (supine, continued) /
//   12614 (12612's prone get-up, continued).
// - When it is: *angle gets its facing plus anim_player.yaw_delta; returns 1.
// - Else: *angle gets its facing; returns 0.
s32 lying_anim_check(const Wrestler *w, s32 *angle) {
    for (u32 entry_addr = 0x8014DAC0;; entry_addr += 2) {
        s16 entry_anim = mem_s16(entry_addr);
        if (entry_anim == 0) {
            if (angle)
                *angle = w->facing;
            return 0;
        }
        if (entry_anim == w->anim_id) {
            if (angle) {
                *angle = angle_add(w->facing, w->anim_player.yaw_delta);
            }
            return 1;
        }
    }
}

// N64 0x8013E6C0: B on the apron picks the apron strike.
// - The d-pad toward the ring (0x8014D220 by zone) gives 0x1F, away (0x8014D218) 0x20.
// - Else at an opponent in the ring 0x1F, on the floor or a raised place 0x20.
// - Against an opponent on the apron the strike along it, 0x21 (pose_flags 0x04 by the side).
void apron_strike_start(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u32 zone = (u32)w->ring_zone;
    s32 new_state;
    if (mem_u16(A_SIDE_IN_DPAD + 2 * zone) & ctx->buttons) {
        new_state = state::ApronStrikeIntoRing;
    } else if (mem_u16(A_SIDE_DPAD + 2 * zone) & ctx->buttons) {
        new_state = state::ApronStrikeDownToFloor;
    } else {
        u16 opp_loc = ctx->rec_a->location;
        if (opp_loc & location::InRing) {
            new_state = state::ApronStrikeIntoRing;
        } else if (opp_loc & (location::OnFloor | location::RaisedPlaces)) {
            new_state = state::ApronStrikeDownToFloor;
        } else if (opp_loc & location::OnApron) {
            w->pose_flags &= (u16)~pose_flags::CounterClockwise;
            if (angle_diff(w->facing, w->facing_to_opponent) <= 0)
                w->pose_flags |= pose_flags::CounterClockwise;
            new_state = state::ApronStrikeAlongApron;
        } else {
            return;
        }
    }
    wrestler_set_state_now(w, new_state);
}

// N64 0x8013E4C4: B held from standing picks the strike. (Named input_cup_opponent until
// 2026-12-20: it tests B, buttons 0x4000, and never C-up.) State numbers below are hex.
// - In a place shared with the opponent: a downed opponent (action_flags 0x08) within 120 and facing it
//   within 341 (a twelfth of a turn either side) gives the ground attack: 0x28 WeaponGroundAttack
//   holding a weapon, else 0x61 BareHandedGroundAttack (both state_28_weapon_ground_attack; the
//   one hit goes to 0x63). Seen in the emulator 2026-12-20: 0x61 with move 214 at one on all
//   fours, 0x28 with generic move 110 holding a weapon.
// - A guest referee counting or at a hold (stay_flags 0x05), or one holding (action_flags 0x40 without 0x200: the
//   attacker of a pin, ground hold or carry) within 120 and facing within 512 (an eighth of a turn either side) gives
//   0x29 BreakUpPinOrHold.
// - Else the strike 0x22 (pose_flags 0x80 when coming from the taunt 0x1B).
// - On the apron apron_strike_start; up on the cage wall 0xCC at an opponent in the ring.
s32 input_b(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags &= (u16)~pose_flags::FromTaunt;
    if (!(ctx->buttons & btn::B))
        return 0;
    Wrestler *o = ctx->rec_a;
    u16 loc = w->location;
    if (loc & (location::InRing | location::OnFloor | location::RaisedPlaces)) {
        s32 new_state;
        if (loc & o->location & (location::InRing | location::OnFloor | location::RaisedPlaces)) {
            s32 angle;
            if (o->action_flags & action_flags::Down) {
                if (body_in_reach(w, o, 120.0f, &angle, 0)) {
                    lying_anim_check(o, nullptr);
                    angle = abs_i(angle_diff(w->facing, angle));
                    if (angle < 341) {
                        new_state = (w->weapon_flags & weapon_flags::HoldingWeapon) ? state::WeaponGroundAttack : state::BareHandedGroundAttack;
                        wrestler_set_state_now(w, new_state);
                        return 1;
                    }
                }
            }
            if (w->location & o->location & (location::InRing | location::OnFloor | location::RaisedPlaces)) {
                if (body_in_reach(w, o, 120.0f, &angle, 1)) {
                    angle = abs_i(angle_diff(angle, w->facing));
                    if (angle < 512) {
                        if ((o->stay_flags & stay_flags::OnTheMat) || (o->action_flags & (action_flags::Holding | action_flags::RearHold)) == action_flags::Holding) {
                            wrestler_set_state_now(w, state::BreakUpPinOrHold);
                            return 1;
                        }
                    }
                }
            }
        }
        if (w->state == state::Taunt)
            w->pose_flags |= pose_flags::FromTaunt;
        wrestler_set_state_now(w, state::Strike);
        return 1;
    }
    if (loc & location::OnApron) {
        apron_strike_start(ctx);
        return 1;
    }
    if (loc & location::CageWall) {
        if (o->location & location::InRing) {
            wrestler_set_state_now(w, state::CageWallStrike);
            return 1;
        }
        return 0;
    }
    return 0;
}

// N64 0x800EE4D4: the sound of landing against the arena segment `zone` (its +0x24 kind, +0x26
// bits, +0x28 flags): a table of four by the segment's class.
s32 zone_landing_sound(u32 zone) {
    u16 bits = mem_u16(zone + 0x26);
    s32 sound_class;
    if (bits & 8) {
        u16 kind = mem_u16(zone + 0x24);
        if ((u32)(kind - 25) < 3) sound_class = 1;
        else if ((u32)(kind - 46) < 3) sound_class = 2;
        else if ((u32)(kind - 51) < 3) sound_class = 2;
        else sound_class = 0;
    } else if (bits & 0x10) {
        sound_class = 1;
    } else {
        u16 kind = mem_u16(zone + 0x24);
        if ((u32)(kind - 196) < 4 || (u32)(kind - 370) < 3 || (u32)(kind - 151) < 2 || (u32)(kind - 156) < 4)
            sound_class = 1;
        else
            sound_class = (mem_u16(zone + 0x28) & 0x2000) ? 0 : 3;
    }
    return mem_s16(A_ZONE_SOUNDS + 2u * (u32)sound_class);
}

// N64 0x800EBBF4: the point on the apron line of the wrestler's zone nearest its body.
void apron_line_pos(const Wrestler *w, Vec3 *out) {
    out->x = w->point_120.x;
    out->z = w->point_120.z;
    switch (w->ring_zone) {
    case ring_side::Far: out->z = 265.0f; break;
    case ring_side::Right: out->x = 265.0f; break;
    case ring_side::Near: out->z = -265.0f; break;
    case ring_side::Left: out->x = -265.0f; break;
    default: break;
    }
}

// N64 0x801202F4: whether a knockdown against the wall goes over it: on 1 its three callers (state_2D, state_35,
// run_step) enter 0x70, over the top rope (run_step in a cage sends the runner into the cage wall instead).
// - From the wall's normal (zone_info +0x18 / +0x20, which points back into the ring) the angle turned half round: the
//   way out through the wall.
// - With hit_flags 0x2000000 (hit from behind) facing within 227 (20 deg) of that way out, or without it facing 1821
//   (160 deg) or more from it, back to the wall: dir gets the side of that angle; returns 1 then.
s32 knockdown_dir_from_zone(Wrestler *w) {
    s32 away = angle_add(vec_xz_angle(mem_f32(w->zone_info + 24), mem_f32(w->zone_info + 32)), 2048);
    s32 diff = abs_i(angle_diff(away, w->facing));
    s32 from_behind = (w->hit_flags >> 25) & 1;
    if ((from_behind && diff < 227) || (!from_behind && !(diff < 1821))) {
        w->dir = (s16)angle_to_side(away);
        return 1;
    }
    return 0;
}

// N64 0x800ED6E8: the end of a move: the pose class the player ends in (anim_player.pose_class) decides
// the state.
// - 0-2, 13, 49: stand 0x30 with pose_flags 0x10.
// - 3 -> 51; 4 -> 50.
// - 7 / 8 -> 24 step 3 (with pose_flags bit 0 by the pose's low bit).
// - 10 -> 52 step 1.
// - 20-47 lying -> 49 (pose_flags bit 0 by the low bit, action_flags 0x10 for 44 / 45; down_damage and
//   down_hits cleared).
// - Else stand 1.
void wrestler_settle_pose(Wrestler *w) {
    u8 pose = w->anim_player.pose_class;
    w->end_pose = pose;
    s32 signed_pose = (s8)pose;
    if ((u32)signed_pose < 50) {
        switch (signed_pose) {
        case 0: case 1: case 2: case 13: case 49:
            w->pose_flags |= pose_flags::SettleGetUp;
            wrestler_set_state_now(w, state::SettleAfterAnimation);
            return;
        case 3: wrestler_set_state_now(w, state::OffBalance); return;
        case 4: wrestler_set_state_now(w, state::Dazed); return;
        case 7: case 8:
            if (w->end_pose & 1)
                w->pose_flags &= (u16)~pose_flags::FaceDown;
            else
                w->pose_flags |= pose_flags::FaceDown;
            wrestler_set_state_now(w, state::SlumpedInCorner);
            w->state_step = 3;
            return;
        case 10:
            wrestler_set_state_now(w, state::HeldUpsideDown);
            w->state_step = 1;
            return;
        default: break;
        }
    }
    if ((u32)(w->end_pose - 20) < 28) {
        if (w->end_pose & 1)
            w->pose_flags |= pose_flags::FaceDown;
        else
            w->pose_flags &= (u16)~pose_flags::FaceDown;
        if ((u32)(w->end_pose - 44) < 2)
            w->action_flags |= action_flags::Sitting;
        else
            w->action_flags &= (u16)~action_flags::Sitting;
        w->down_damage = 0;
        w->down_hits = 0;
        wrestler_set_state_now(w, state::LyingDown);
        return;
    }
    wrestler_set_state_now(w, state::Standing);
}

// ---- the states ----

// N64 0x80123288: the A / B action start (state 0x22).
// - Step 0 clears the input history.
// - Step 1 walks and turns toward the opponent unless pose_flags 0x80 (held over from state 27 while
//   the countdown runs) or on the apron, then reads the press kind:
//   - A without B (press_kind & 0x0C == 0x04), held or tapped: the grapple attempt 0x50 (step 1).
//   - Else held: the strong strike 0x23 (or 0x27 with a weapon; across the ropes on the apron).
//   - A tap picks by place: across the ropes on the apron; 0xC9 at an opponent up on the cage
//     (within 100, the angle to it within 1024 of its ring side's outward angle);
//     0x26 with a weapon; 0xBF from a raised place at one on the floor; 0x24 at a
//     runner (action_flags 0x20) coming back head-on (facings 1537+ apart); 0x2B at one slumped in
//     the corner (frame_flags 0x01) and 0x2C at one held upside down (0x08), both in the ring
//     within 180.
//   - Else the weak strike (move 172 / 174 by distance, + 1 with a direction) with its style
//     animation, mode 3 (step 2).
// - Step 2: turns toward the opponent before the active window (22 a frame in its first half, then
//   11), the hit test (strike_land on a hit, step 3), the slide, bounds and move_event.
void state_22_strike(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        input_history_clear(ctx->slot);
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1: {
        if (w->pose_flags & pose_flags::FromTaunt) {
            if (!(w->anim_frames_left > 0))
                w->pose_flags &= (u16)~pose_flags::FromTaunt;
        }
        if (!(w->pose_flags & pose_flags::FromTaunt) && !(w->location & location::OnApron)) {
            walk_step(ctx, ctx->buttons, 2);
            wrestler_turn_toward(w, w->facing_to_opponent, 341, pose_flags::FaceOpponent);
        }
        input_press_kind(ctx->slot, &w->press_kind);
        u8 pressed_as = w->press_kind;
        if (!(pressed_as & press_kind::Pressed))
            return;
        if ((pressed_as & (press_kind::A | press_kind::B)) == press_kind::A) {
            wrestler_set_state_now(w, state::GrappleAttempt);
            w->state_step = 1;
            return;
        }
        if (pressed_as & press_kind::Held) {
            if (w->location & location::OnApron) {
                apron_strike_start(ctx);
                return;
            }
            wrestler_set_state_now(w, (w->weapon_flags & weapon_flags::HoldingWeapon) ? state::WeaponSwingHard : state::StrongStrike);
            return;
        }
        u16 loc = w->location;
        if (loc & location::OnApron) {
            apron_strike_start(ctx);
            return;
        }
        Wrestler *o = ctx->rec_a;
        if ((loc & location::InRing) && (o->location & location::CageWall) && (f64)w->opp_distance < 100.0 &&
            abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)o->ring_zone), w->facing_to_opponent))< 1024) {
            wrestler_set_state_now(w, state::StrikeAtOpponentOnCageWall);
            return;
        }
        if (w->weapon_flags & weapon_flags::HoldingWeapon) {
            wrestler_set_state_now(w, state::WeaponSwingLight);
            return;
        }
        if ((loc & location::RaisedPlaces) && (o->location & location::OnFloor) && (f64)w->opp_distance < 160.0 &&
            abs_i(angle_diff(w->facing_to_opponent, w->facing)) < 1024) {
            wrestler_set_state_now(w, state::StrikeFromRaisedPlaceAtFloor);
            return;
        }
        if ((o->action_flags & action_flags::Running) && (w->location & o->location & (location::InRing | location::OnFloor | location::RaisedPlaces)) &&
            !(abs_i(angle_diff(w->facing, o->facing)) < 1537)) {
            wrestler_set_state_now(w, state::StrikeAtRunner);
            return;
        }
        if ((o->frame_flags & frame_flags::CornerSlumped) && (w->location & o->location & location::InRing) && (f64)w->opp_distance < 180.0) {
            wrestler_set_state_now(w, state::StrikeAtOpponentSlumpedInCorner);
            return;
        }
        if ((o->frame_flags & frame_flags::HeldUpsideDown) && (w->location & o->location & location::InRing) && (f64)w->opp_distance < 180.0) {
            wrestler_set_state_now(w, state::StrikeAtOpponentHeldUpsideDown);
            return;
        }
        s32 move = ((f64)w->opp_distance < 100.0) ? 172 : 174;
        wrestler_start_move(w, ctx->slot, move + ((w->press_kind & press_kind::WithDirection) ? 1 : 0));
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        w->state_step = w->state_step + 1;
        return;
    }
    case 2: {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        u8 hit_from = w->anim_player.hit_start;
        if (w->anim_frame < (hit_from >> 1))
            wrestler_turn_toward(w, w->facing_to_opponent, 22, 0);
        else if (w->anim_frame < hit_from)
            wrestler_turn_toward(w, w->facing_to_opponent, 11, 0);
        s32 target = strike_hit_test(w, 0, 1);
        if (target != -1) {
            w->state_step = w->state_step + 1;
            strike_land(w, target, strike_flags::Weak);
        }
        [[fallthrough]];
    }
    case 3:
        wrestler_slide(ctx->self, 2.0f);
        strike_keep_in_bounds(ctx->self);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x801237A4: the strong strike (state 0x23).
// - Step 0 picks the move (190 with A+B held, 188 with a direction, else 186) and goes to step 2
//   (run again this frame).
// - Step 1 (the counter-strike) uses the move's follow-up.
// - Step 2 starts the style animation (mode 3) and runs on into step 3.
// - Step 3: the turn toward the opponent before the hit window, the hit test (strike_land with
//   flags 2), then (and step 4) the slide, bounds and move_event.
void state_23_strong_strike(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 move;
        if (w->press_kind & press_kind::BothHeld)
            move = 190;
        else if (w->press_kind & press_kind::WithDirection)
            move = 188;
        else
            move = 186;
        wrestler_start_move(w, ctx->slot, move);
        wrestler_set_step(w, 2);
        return;
    }
    case 1:
        wrestler_start_move(w, ctx->slot, mem_s16(w->move + 4));
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 2:
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 3: {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        u8 hit_from = w->anim_player.hit_start;
        if (w->anim_frame < (hit_from >> 1))
            wrestler_turn_toward(w, w->facing_to_opponent, 22, 0);
        else if (w->anim_frame < hit_from)
            wrestler_turn_toward(w, w->facing_to_opponent, 11, 0);
        s32 target = strike_hit_test(w, 0, 1);
        if (target != -1) {
            w->state_step = w->state_step + 1;
            strike_land(w, target, strike_flags::Strong);
        }
        [[fallthrough]];
    }
    case 4:
        strike_slide(ctx->self);
        strike_keep_in_bounds(ctx->self);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80124AE4: knocked down by a strike (state 0x2D).
// - Step 0: the damage (unless hit_flags 0x80000), then the fall animation:
//   - A dive's landing (strike_flags 0x800) by the diver's move number: 12626 with the move's flag
//     0x40 or for 265 / 266, else 12565 knocked hard onto the back, and hit bits; or 53 with bits
//     0x190000, always for 261 / 262 / 264 / 269 / 274, else a 10 % chance in the ring.
//   - Else by hit_flags: 0x40000 picks the hit reaction by the move's reaction (12531 standing and
//     hit by default, 12533 / 12535 / 12537 / 12575 / 12539 for 1-5); 0x20000 / 0x40 the
//     strike_reaction_anim fall; 0x8000 the fall by hit_move +0x17; 0x80 its 12628 variant; 0x20
//     12064; 0x4 12064 (with 0x8 also bit 0x2000000 flipped); 0x10 the knockdown roll (kind 16:
//     12062); 0x1 the roll of kind 17 (12079 / 12080); 0x2 12080; 0x100 12629; 0x8000000 the wall
//     fall 12868 with the zone's sound; 0x200 the apron fall 12907 (facing in toward the ring, placed
//     on the line).
//   - Then + 1 on the animation for a hit from behind (0x2000000) unless a bit of 0x201C3 is set (a
//     dive always adds it), and mode 2 with one of the corner / upside-down bits 0x13, else 3.
//   - The machine code keeps the animation in s0 and never gives it a starting value, so when nothing above picks one
//     (a dive by a move number outside the three lists that does not roll the knock-back; or hit_flags with none of
//     0x8069FF7) it is whatever the caller left there: the dispatcher's s0, the context's address 0x80159080, which
//     wrestler_set_anim takes as (s16) -28544. The order here is the original's.
// - Step 1: past 3/4 of the player's frames when lying, pose_flags 0x2000; animations 12079 /
//   12062-12063 set frame_flags 0x08 / 0x01, 12575-12576 and 12598-12599 misc_flags 0x20; without the
//   corner / upside-down bits 0x13 the slide, the bounds (in the ring with hit bits 0x281C0 in the first 5 frames,
//   not in the cage, a wall knockdown goes to 112), then move_event with the end pose.
void state_2D_knocked_down(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        if (!(w->hit_flags & hit_flags::NoDamage))
            apply_damage(ctx->rec_c, w);
        s32 anim = (s32)A_WRESTLER_CTX;  // never set by the asm on the fallthrough paths: the dispatcher's s0, &g_wrestler_ctx ((s16) -28544 in wrestler_set_anim)
        s32 mode = 3;
        if (w->strike_flags & strike_flags::Dive) {
            // The diver's (pair_other, rec_c) move: 0 the fall by the record's flag
            // 0x40, 1 the heavy fall, 3 the knockdown 53, 2 none (the asm keeps the dispatcher's s0, &g_wrestler_ctx).
            s32 move_num = ctx->rec_c->move_num;
            s32 kind = 2;
            if (move_num == 61 || move_num == 75 || move_num == 256 || move_num == 257 || move_num == 263 ||
                move_num == 268 || (move_num >= 271 && move_num <= 273) || move_num == 275 ||
                (move_num >= 278 && move_num <= 281))
                kind = 0;
            else if (move_num == 265 || move_num == 266)
                kind = 1;
            else if (move_num == 261 || move_num == 262 || move_num == 264 || move_num == 269 || move_num == 274)
                kind = 3;
            if (kind == 0) {
                w->hit_flags |= hit_flags::KnockedDown;
                if (mem_u32(ctx->rec_c->move + 0x20) & 0x40) {
                    anim = 12626;
                    w->hit_flags |= hit_flags::Reaction2;
                } else {
                    anim = 12565;
                    w->hit_flags |= hit_flags::Reaction0;
                }
            } else if (kind == 1) {
                anim = 12626;
                w->hit_flags |= (hit_flags::KnockedDown | hit_flags::Reaction2);
            }
            if (kind == 3 || ((w->location & location::InRing) && chance_check(100))) {
                w->hit_flags |= (hit_flags::KnockedBack | hit_flags::NoDamage | hit_flags::Reaction0);
                wrestler_set_state_now(w, state::KnockedBack);
                return;
            }
            anim += (w->hit_flags >> 25) & 1;
            wrestler_set_anim(w, anim, 3);
            w->state_step = w->state_step + 1;
            return;
        }
        if (w->hit_flags & hit_flags::MoveReaction) {
            switch (w->hit_move.reaction) {
            case 1: anim = 12533; break;
            case 2: anim = 12535; break;
            case 3: anim = 12537; break;
            case 4: anim = 12575; break;
            case 5: anim = 12539; break;
            default: anim = 12531; break;
            }
        }
        if (w->hit_flags & (hit_flags::CornerRebound | hit_flags::KnockedDown))
            // asm a1 (0x80124D50): w's address (0x80124AF8) when apply_damage was skipped, else 3 left by
            // apply_damage -> spirit_update(d, 3); the reaction anim above is not passed.
            anim = strike_reaction_anim(w, (w->hit_flags & hit_flags::NoDamage) ? (s32)wrestler_n64_addr(w) : 3);
        u32 hit_bits = w->hit_flags;
        if (hit_bits & hit_flags::StrongStrikeFall)
            anim = 2 * w->hit_move.fall + 12596;
        if (hit_bits & hit_flags::RunningStrikeFront)
            anim = w->hit_move.fall + 12628;
        if (hit_bits & hit_flags::CornerRunHit)
            anim = 12064;
        if (hit_bits & hit_flags::CornerKnockdown) {
            anim = 12064;  // set in the delay slot of the bit-8 test: bit 4 alone is enough
            if (hit_bits & hit_flags::CornerFromApron) {
                if (hit_bits & hit_flags::FromBehind)
                    w->hit_flags = hit_bits & ~hit_flags::FromBehind;
                else
                    w->hit_flags = hit_bits | hit_flags::FromBehind;
            }
        }
        if (w->hit_flags & hit_flags::CornerStrike)
            anim = chance_roll(w, nullptr, 16) ? 12064 : 12062;
        if (w->hit_flags & hit_flags::UpsideDownStrike)
            anim = chance_roll(w, nullptr, 17) ? 12080 : 12079;
        hit_bits = w->hit_flags;
        if (hit_bits & hit_flags::UpsideDownFall)
            anim = 12080;
        if (hit_bits & hit_flags::RunningWeaponFront)
            anim = 12629;
        if (hit_bits & hit_flags::IntoWall) {
            anim = 12868;
            host_sfx_slot(w->slot, (s16)zone_landing_sound(w->zone_info));
        }
        hit_bits = w->hit_flags;
        if (hit_bits & hit_flags::ApronFall) {
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)w->ring_zone);
            apron_line_pos(w, &w->pos);
            wrestler_set_anim(w, 12907, 2);
            w->state_step = w->state_step + 1;
            return;
        }
        if (hit_bits & (hit_flags::OffApron | hit_flags::OffApronByRunner | hit_flags::OffApronByFloorStrike)) {
            wrestler_set_state_now(w, state::KnockedOverTopRope);
            return;
        }
        if (!(hit_bits & (hit_flags::UpsideDownStrike | hit_flags::UpsideDownFall | hit_flags::CornerRebound | hit_flags::RunningStrikeFront | hit_flags::RunningWeaponFront | hit_flags::KnockedDown)))
            anim += (hit_bits >> 25) & 1;
        mode = (hit_bits & (hit_flags::UpsideDownStrike | hit_flags::UpsideDownFall | hit_flags::CornerStrike)) ? 2 : 3;
        wrestler_set_anim(w, anim, mode);
        w->state_step = w->state_step + 1;
        return;
    }
    case 1: {
        if (pose_lying(w)) {
            s32 frame_limit = (s32)((f64)w->anim_player.frame_count * 0.75);
            if (!(w->anim_frame < frame_limit))
                w->pose_flags |= pose_flags::InMove;
        }
        if (w->anim_id == 12079)
            w->frame_flags |= frame_flags::HeldUpsideDown;
        if ((u32)(w->anim_id - 12062) < 2)
            w->frame_flags |= frame_flags::CornerSlumped;
        if ((u32)(w->anim_id - 12575) < 2 || (u32)(w->anim_id - 12598) < 2)
            w->misc_flags |= misc_flags::KnockdownCue;
        if (!(w->hit_flags & (hit_flags::UpsideDownStrike | hit_flags::UpsideDownFall | hit_flags::CornerStrike))) {
            wrestler_slide(w, 4.0f);
            if (!(w->hit_flags & (hit_flags::UpsideDownStrike | hit_flags::UpsideDownFall | hit_flags::CornerStrike))) {
                if (keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE) != 0) {
                    if ((w->location & location::InRing) && (w->hit_flags & (hit_flags::CornerRebound | hit_flags::RunningStrikeFront | hit_flags::RunningWeaponFront | hit_flags::StrongStrikeFall | hit_flags::KnockedDown)) && w->anim_frame < 5 &&
                        !(g_match_type & match_type::Cage) && knockdown_dir_from_zone(w)) {
                        wrestler_set_state_now(w, state::KnockedOverTopRope);
                        return;
                    }
                }
            }
        }
        move_event(ctx, 512);
        return;
    }
    default:
        return;
    }
}

// N64 0x800E866C: off balance (state 0x33), after any animation that ends in end pose 3 (a counter, a
// knock-back, a slam into a table ...).
// - Every frame: the slide (4), bounds, the timed press.
// - Step 0 plays 12562 (mode 1: dazed, shaking the head, half crouched).
// - Step 1 waits for the countdown then plays 12563 (recovering up into the fighting stance).
// - Step 2 waits for the countdown then stands.
void state_33_off_balance(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    wrestler_slide(w, 4.0f);
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    timed_press_check(w, ctx->buttons, ctx->pressed, 1);
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 12562, 1);
        w->state_step = w->state_step + 1;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 12563, 1);
        w->state_step = w->state_step + 1;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_state_now(w, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x800E873C: knocked back (state 0x35).
// - Step 0: the damage (unless hit_flags 0x80000) and the stagger animation: 12060 for hit_flags
//   0x20 (hit in a corner or against the ropes, stumbling forward out of it); else 12867 into a
//   wall with its sound, 12541 for 0x1300000, 12543 for 0x400000, else 12545; + 1 when hit
//   from behind, mode 3.
// - Step 1: the timed press, the slide (4), and unless strike_flags 0x20000 the bounds (joints
//   16514). Against a wall:
//   - In the ring within 10 frames: an 80 % chance past 5 frames of draping over the ropes (0x17)
//     when facing along the wall normal (dot > cos 20 deg), else over the top rope (0x70) when
//     knockdown_dir_from_zone allows it (not in a cage), or at a free corner, unless side-on to it,
//     the slump 24 (pose_flags bit 0 clear facing out of the corner, set facing into it).
//   - Or (segment flag 0x400) the edge of a raised place, 0xC1 (193), when facing within 45 deg of
//     the wall normal either way (scratch_flags bit 0 when dot < 0, facing the edge). The test is reached in the ring
//     too, after the corner test, but cannot pass there: the ring's set (0x80146BF0) holds only the four rope walls
//     1-4, whose flags are 0x0094. A wrestler teeters only on a raised place or at a backstage stage edge.
//   - In the ring the wall touched is always one of those four (the state sets no bounds_override), and wall type
//     bit +0x26 0x02 is on no other wall, so "location InRing" and "against the ropes" are the same test here and in
//     state_2D.
//   - Then move_event with the end pose.
void state_35_knocked_back(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        if (!(w->hit_flags & hit_flags::NoDamage))
            apply_damage(ctx->rec_c, w);
        u32 hit_bits = w->hit_flags;
        s32 anim = 12060;
        if (!(hit_bits & hit_flags::CornerRunHit)) {
            if (hit_bits & hit_flags::IntoWall) {
                anim = 12867;
                host_sfx_slot(w->slot, (s16)zone_landing_sound(w->zone_info));
            } else if (hit_bits & (hit_flags::Reaction0 | hit_flags::Reaction1 | hit_flags::Reaction6)) {
                anim = 12541;
            } else if (hit_bits & hit_flags::Reaction2) {
                anim = 12543;
            } else {
                anim = 12545;
            }
        }
        wrestler_set_anim(w, anim + ((w->hit_flags >> 25) & 1), 3);
        w->state_step = w->state_step + 1;
        return;
    }
    case 1: {
        timed_press_check(w, ctx->buttons, ctx->pressed, 1);
        wrestler_slide(w, 4.0f);
        if (w->strike_flags & strike_flags::CornerSlumped) {
            move_event(ctx, 512);
            return;
        }
        if (keep_in_bounds_self(w, 2.0f, 0, 16514) == 0) {
            move_event(ctx, 512);
            return;
        }
        Vec3 fwd;
        vec_from_angle(w->facing, 1.0f, &fwd);
        Vec3 normal = {mem_f32(w->zone_info + 24), mem_f32(w->zone_info + 28), mem_f32(w->zone_info + 32)};
        f32 dot = vec_cos_angle(&normal, &fwd);
        if ((w->location & location::InRing) && w->anim_frame < 11) {
            if (!(w->anim_frame < 5) && chance_check(800) && 0.93969262 < (f64)dot) {
                wrestler_set_state_now(w, state::DrapedOverRopes);
                return;
            }
            if (!(g_match_type & match_type::Cage)) {
                if (knockdown_dir_from_zone(w)) {
                    wrestler_set_state_now(w, state::KnockedOverTopRope);
                    return;
                }
            }
            s32 corner = nearest_corner(&w->point_120, 0);
            w->dir = (s16)corner;
            if (corner != ring_corner::None && corner_free(w)) {
                s32 corner_diff = abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)corner), w->facing));
                if (!((u32)(corner_diff - 768) < 513)) {
                    if (corner_diff < 768)
                        w->pose_flags &= (u16)~pose_flags::FaceDown;
                    else
                        w->pose_flags |= pose_flags::FaceDown;
                    w->run_flags = 0;
                    wrestler_set_state_now(w, state::SlumpedInCorner);
                    return;
                }
            }
        }
        if (mem_u16(w->zone_info + 40) & 0x400) {
            if (0.707106781 < (f64)absf(dot)) {
                wrestler_set_state_now(w, state::TeeteringAtEdge);
                if ((f64)dot < 0.0)
                    w->scratch_flags |= 1;
                return;
            }
        }
        move_event(ctx, 512);
        return;
    }
    default:
        return;
    }
}

// N64 0x800E8A70: blocking with R (state 0x4C; steps 5-7 on a ladder).
// - Steps 0-4: pose_flags 0x100, the slide (4) and bounds (scale 1, joints 2).
// - Step 0 starts the block pose (anim_pick 2) and clears count_timer.
// - Step 1 turns toward the opponent and counts it up (cap 100), holds 5 frames, then releasing R
//   (or match_play_stopped) plays the release pose (anim_pick 1, step 2, count_timer 100).
// - Step 2 turns and after 106 stands.
// - Step 3 is a dive stopped by the block (dive_counter; 12105, pose_flags 0x100 off).
// - Step 4 the end of it: move_event 71 (the blocker takes the damage of generic move 2, entry 7 of
//   0x8014DB00).
// - Steps 5-7 guard on the ladder's top (ladder_pose; 12990 one hand up blocking, held at least 5
//   frames; releasing R, match_play_stopped or the ladder object's flag 0x4000 plays 12989, idle
//   near the top, then after 106 back to 0xB1).
void state_4C_block(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step < 5) {
        w->pose_flags |= pose_flags::HeadLook;
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 2);
    } else {
        if (ladder_pose(w))
            return;
    }
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, anim_pick(ctx, 2, 0), 3);
        w->count_timer = 0;
        w->state_step = w->state_step + 1;
        return;
    case 1:
        wrestler_turn_toward(w, w->facing_to_opponent, 341, pose_flags::FaceOpponent);
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 5)
            return;
        if (!((s16)w->count_timer < 100))
            w->count_timer = 100;
        if ((ctx->buttons & btn::R) && match_play_stopped() == 0)
            return;
        wrestler_set_anim(w, anim_pick(ctx, 1, 0), 3);
        w->count_timer = 100;
        w->state_step = w->state_step + 1;
        return;
    case 2:
        wrestler_turn_toward(w, w->facing_to_opponent, 341, pose_flags::FaceOpponent);
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 106)
            return;
        wrestler_set_state_now(w, state::Standing);
        return;
    case 3:
        w->pose_flags &= (u16)~pose_flags::HeadLook;
        wrestler_set_anim(w, 12105, 3);
        w->state_step = w->state_step + 1;
        return;
    case 4:
        w->pose_flags &= (u16)~pose_flags::HeadLook;
        move_event(ctx, 71);
        return;
    case 5:
        wrestler_set_anim(w, 12990, 6);
        w->count_timer = 0;
        w->state_step++;
        return;
    case 6:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 5)
            return;
        if (!((s16)w->count_timer < 100))
            w->count_timer = 100;
        if ((ctx->buttons & btn::R) && !match_play_stopped() &&
            !(mem_u16(A_OBJECTS + 180u * (u32)w->held_obj + 0x20) & 0x4000))
            return;
        wrestler_set_anim(w, 12989, 6);
        w->count_timer = 100;
        w->state_step++;
        return;
    case 7:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 106)
            return;
        wrestler_set_state_now(w, state::OnLadderTop);
        return;
    default:
        return;
    }
}

// N64 0x80123058: states 0x1F / 0x20 / 0x21, a strike from the apron (into the ring, down to the
// floor, along the apron; apron_strike_start picks one).
// - Step 0: the move (218 / 219, 0x21 220 or 221 the other way round, pose_flags 0x04) and its
//   animation.
// - Step 1: the hit test (kinds 17 / 19 / 18), on a hit step 2 and strike_land (flags 0x20 / 0x40
//   / 0x80).
// - Every step: the 2.0 slide, kept in bounds, and the animation's events.
void state_1F_apron_strike(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    s32 this_state = w->state;
    switch (w->state_step) {
    case 0: {
        s32 move = this_state == state::ApronStrikeIntoRing ? 218 : this_state == state::ApronStrikeDownToFloor ? 219 : ((w->pose_flags & pose_flags::CounterClockwise) ? 221 : 220);
        wrestler_start_move(w, ctx->slot, move);
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        w->state_step++;
        [[fallthrough]];
    }
    case 1: {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        s32 kind = this_state == state::ApronStrikeIntoRing ? 17 : this_state == state::ApronStrikeDownToFloor ? 19 : 18;
        s32 target = strike_hit_test(w, 0, kind);
        if (target != -1) {
            w->state_step++;
            strike_land(w, target, this_state == state::ApronStrikeIntoRing ? strike_flags::ApronIntoRing : this_state == state::ApronStrikeDownToFloor ? strike_flags::ApronToFloor : strike_flags::ApronAlong);
        }
        [[fallthrough]];
    }
    case 2:
        wrestler_slide(w, 2.0f);
        keep_in_bounds_self(w, 2.0f, 0, 14);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80122D24: state 0x07, the running strike (every one: a shoulder block, 15256, for most wrestlers' 192).
// - Step 0 the move: both in the ring at an opponent running from a whip into a corner (action_flags
//   0x20 with run_flags 0x28) or slumped in one (state 24), 200; at one with frame_flags 0x08, 204;
//   else 196 (192 with run_flags 0x04); +2 with A in the input entry's +0x0A (not for 204); then
//   step 2.
// - Step 1: the move's follow-up (record +4), facing the opponent.
// - Step 2: its animation; when nobody has misc_flags 0x10 yet, both legal, the opponent not down and
//   within 200 in the same place (ring and ring or apron, or both on the floor) and faced within
//   114, misc_flags 0x10.
// - Step 3 the hit test (kind 1): strike_land with 0x10 for 200 / 202, 0x4000 for 204, else 0x08.
// - Then the strike's slide, bounds and events.
void state_07_running_shoulder_block(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0: {
        s32 move;
        if ((w->location & o->location & location::InRing) &&
            (((o->action_flags & action_flags::Running) && (o->run_flags & (run_flags::ToCorner | run_flags::Whipped)) == (run_flags::ToCorner | run_flags::Whipped)) || o->state == state::SlumpedInCorner))
            move = 200;
        else if ((w->location & o->location & location::InRing) && (o->frame_flags & frame_flags::HeldUpsideDown))
            move = 204;
        else
            move = (w->run_flags & run_flags::AtOpponent) ? 192 : 196;
        if (move != 204 && (ctx->held2 & btn::A))
            move += 2;
        wrestler_start_move(w, ctx->slot, move);
        wrestler_set_step(w, 2);
        return;
    }
    case 1:
        wrestler_start_move(w, ctx->slot, mem_s16(w->move + 4));
        w->facing = w->facing_to_opponent;
        w->state_step++;
        [[fallthrough]];
    case 2: {
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        bool taken = false;
        for (s32 i = 0; i < 4; i++)
            if (g_wrestlers[i].roster_id != -1 && (g_wrestlers[i].misc_flags & misc_flags::RunStrikeCamera))
                taken = true;
        if (!taken) {
            bool same_place = ((w->location & location::InRing) && (o->location & (location::InRing | location::OnApron))) || ((w->location & location::OnFloor) && (o->location & location::OnFloor));
            if (same_place && (w->role_flags & o->role_flags & role_flags::Legal) && !(o->action_flags & action_flags::Down) && (f64)w->opp_distance <= 200.0 &&
                abs_i(angle_diff(w->facing, w->facing_to_opponent)) < 114)
                w->misc_flags |= misc_flags::RunStrikeCamera;
        }
        w->state_step++;
        [[fallthrough]];
    }
    case 3: {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        s32 target = strike_hit_test(w, 0, 1);
        if (target != -1) {
            w->state_step++;
            s32 move_num = w->move_num;
            u32 land_flags = (move_num == 200 || move_num == 202) ? strike_flags::RunningAtWhippedOrSlumped : (move_num == 204 ? strike_flags::RunningAtUpsideDown : strike_flags::ShoulderBlock);
            strike_land(w, target, land_flags);
        }
        [[fallthrough]];
    }
    case 4:
        strike_slide(w);
        strike_keep_in_bounds(w);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80123BD4: states 0x28 / 0x61 / 0x62, the ground attack at a downed opponent (0x28 with a
// weapon, 0x61 bare, 0x62 from the run).
// - Step 0 the move: 0x62 with a weapon the weapon's animation 12494 + 5 * family and generic move
//   104; 0x28 12493 + 5 * family and generic move 110; else the wrestler's own move from the s16
//   table 0x801469B0 (0x61: 209, 210, 213, 214) or 0x801469B8 (0x62: 211, 212, 215, 216): two
//   entries on at an opponent sitting up or on all fours (action_flags 0x10 Sitting, which also sets
//   scratch_flags 0x01), one entry on when it is face down (pose_flags 0x01). So 209 / 210 at one
//   lying flat face up / face down, 213 at one sitting, 214 at one on all fours. The opponent's
//   escape grows by the last frame of the attack's hit window (hit_end).
// - Step 1 the hit test (kind 4 in 0x28, else 2, also for 0x62 with a weapon): the hit wrestler
//   takes the move (hit_move_copy; only in 0x28 the weapon's sound, the DQ check and stats kind 2),
//   pairs with the attacker and goes to 0x63;
//   the opponent's escape shrinks by 30 less the frames left (at least 0) and
//   the attacker's own hits_taken clears.
// - Steps 1-2 the slide: with nobody in reach 8.0 past hit_end; at a lying wrestler 8.0 from
//   hit_end on, or 4.0 before it when scratch_flags 0x01; anything else 4.0 with pose_flags
//   0x6000. Then pose_flags 0x6000, bounds and events.
void state_28_weapon_ground_attack(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 this_state = w->state;
        if (this_state == state::RunningGroundAttack && (w->weapon_flags & weapon_flags::HoldingWeapon)) {
            wrestler_set_anim(w, 5 * weapon_anim_family(w, this_state) + 12494, 3);
            wrestler_set_generic_move(w, 104);
        } else if (this_state == state::WeaponGroundAttack) {
            wrestler_set_anim(w, 5 * weapon_anim_family(w, this_state) + 12493, 3);
            wrestler_set_generic_move(w, 110);
        } else {
            u32 entry = this_state == state::RunningGroundAttack ? 0x801469B8u : 0x801469B0u;
            if (ctx->rec_a->action_flags & action_flags::Sitting) {
                entry += 4;
                w->scratch_flags |= 1;
            }
            if (ctx->rec_a->pose_flags & pose_flags::FaceDown)
                entry += 2;
            wrestler_start_move(w, ctx->slot, mem_s16(entry));
            wrestler_set_anim(w, move_anim_id(w, 0), 3);
        }
        ctx->rec_a->escape = (s16)(ctx->rec_a->escape + w->anim_player.hit_end);
        w->state_step++;
        return;
    }
    case 1: {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        s32 target = strike_hit_test(w, 0, w->state == state::WeaponGroundAttack ? 4 : 2);
        if (target != -1) {
            Wrestler *d = &g_wrestlers[target];
            hit_move_copy(w, d);
            s32 kind = hit_stat::Landed;
            if (w->state == state::WeaponGroundAttack) {
                object_sfx(w->slot, w->held_obj, 0);
                kind = hit_stat::Weapon;
                strike_dq_check(w, d);
            }
            stats_count(w, ctx->rec_a, kind);
            d->pair_other = ctx->slot;
            d->opponent = ctx->slot;
            wrestler_set_state_now(d, state::HitWhileDown);
            s32 frames_left = (s32)w->anim_player.frame_count - w->anim_frame;
            ctx->rec_a->escape = (s16)(ctx->rec_a->escape - (frames_left < 30 ? 30 - frames_left : 0));
            w->hits_taken = 0;
            w->state_step++;
        }
        [[fallthrough]];
    }
    case 2: {
        s32 contact = wrestler_probe_contact(w, nullptr, -1);
        bool past_hold = w->anim_player.hit_end < w->anim_frame;
        if (contact == -1) {
            if (past_hold)
                wrestler_slide(w, 8.0f);
        } else if (contact < 4 && (g_wrestlers[contact].action_flags & action_flags::Down)) {
            if (!(w->anim_frame < w->anim_player.hit_end))
                wrestler_slide(w, 8.0f);
            else if (w->scratch_flags & 1)
                wrestler_slide(w, 4.0f);
        } else {
            w->pose_flags |= pose_flags::InMove | pose_flags::Sliding;
            wrestler_slide(w, 4.0f);
        }
        w->pose_flags |= pose_flags::InMove | pose_flags::Sliding;
        strike_keep_in_bounds(w);
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80123FDC: states 0x26 / 0x27, a swing of the held weapon (0x26 light, 0x27 hard).
// - Step 0: 12490 / 12491 + 5 x the weapon's family (weapon_anim_family 0-3), generic move 107 /
//   108. The hard swings: 12491 a large two-handed hit (stairs, half a table), 12496 a big
//   two-handed hit (bat or smaller object), 12501 a big swing with a large object, 12506 a
//   battering-ram smack.
// - Step 1 the hit test (kind 3, the whole weapon: weapon_mid_point): a hit lands with strike flags 0x200 (step 2).
// - Steps 1-2 bounds and the events.
void state_26_weapon_swing(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 family_offset = 5 * weapon_anim_family(w, 0);
        bool hard = w->state == state::WeaponSwingHard;
        wrestler_set_anim(w, family_offset + (hard ? 12491 : 12490), 3);
        wrestler_set_generic_move(w, hard ? 108 : 107);
        w->state_step++;
        return;
    }
    case 1: {
        s32 target = strike_hit_test(w, 0, 3);
        if (target != -1) {
            w->state_step++;
            strike_land(w, target, strike_flags::WeaponSwing);
        }
        strike_keep_in_bounds(w);
        move_event(ctx, 0);
        return;
    }
    case 2:
        strike_keep_in_bounds(w);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8012394C: state 0x24, the strike at a runner coming head-on (move 205), pose_flags 0x6000
// throughout: step 0 the move; step 1 the hit test (kind 1; a hit lands with strike flags 0x04, step
// 2); steps 1-2 the slide (4.0), bounds and the events.
// - Its one setter is state_22_strike: a B tap at an opponent with action_flags 0x20 (Running: a whipped
//   opponent coming back, or one running by itself) whose facing is 1537 or more from the striker's.
//   It is not a strike from behind: B behind a standing or dazed opponent is the weak strike (0x22,
//   move 172 / 174), and "from behind" is a mark on the one hit (relative_facing: pose_flags 0x02,
//   strike_flags 0x10000, hit_flags 0x2000000).
void state_24(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags |= pose_flags::InMove | pose_flags::Sliding;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, w->slot, 205);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        s32 target = strike_hit_test(w, 0, 1);
        if (target != -1) {
            w->state_step++;
            strike_land(w, target, strike_flags::AtRunner);
        }
        [[fallthrough]];
    }
    case 2:
        wrestler_slide(w, 4.0f);
        strike_keep_in_bounds(w);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}


// N64 0x80124974: state 0xCC, a strike from the cage wall.
// - Step 0 by where the opponent is against the wall's side angle (0x8014D1D8 by ring zone): 12852
//   / 12854 to either side, 12853 beyond 1821 (behind), with generic move anim - 12787.
// - Step 1 the hit test (kind 30; strike flags 0x1000000, step 2).
// - Steps 1-2 on the last frame (anim_frames_left == 1) back to the cage-climb idle (12804, hanging
//   on the cage with no input) and state 1.
void state_CC_cage_climb_idle(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 side_diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)w->ring_zone), w->facing_to_opponent);
        s32 anim = abs_i(side_diff) >= 1821 ? 12853 : (side_diff >= 0 ? 12854 : 12852);
        wrestler_set_generic_move(w, anim - 12787);
        wrestler_set_anim(w, anim, 14);
        w->state_step++;
        return;
    }
    case 1: {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        s32 target = strike_hit_test(w, 0, 30);
        if (target != -1) {
            w->state_step++;
            strike_land(w, target, strike_flags::FromCage);
        }
        [[fallthrough]];
    }
    case 2:
        if (w->anim_frames_left == 1) {
            wrestler_set_anim(w, 12804, 14);
            wrestler_set_state_now(w, state::Standing);
        }
        return;
    default:
        return;
    }
}

// N64 0x800E8D28: state 0x4D, a hit taken through the block (anim_pick 3).
// - Step 1 at the end (anim_frames_left <= 0): the damage of generic move 3 goes to spirit
//   (spirit_exchange), and back to the block (0x4C step 1, at 100).
// - Steps 2-3 the same with no spirit, from a blocked run.
// - Step 4 on a ladder's top (ladder_pose): 12991 (the ladder-top idle with a small twitch) until
//   it ends, then generic move 3 hurts it (apply_damage from itself), back to the ladder's guard
//   (12990, one hand up at the ladder top; 0x4C step 6).
void state_4D_block_hit(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    auto back_to_block = [&](s32 step) {
        wrestler_set_state_now(w, state::Blocking);
        w->count_timer = 100;
        w->state_step = step;
    };
    switch (w->state_step) {
    case 0:
    case 2:
        wrestler_set_anim(w, anim_pick(ctx, 3, 0), 1);
        w->state_step++;
        return;
    case 1:
        keep_in_bounds_self(w, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 3);
        hit_move_copy(w, w);
        spirit_exchange(w, ctx->rec_a, w);
        wrestler_set_anim(w, anim_pick(ctx, 2, 0), 3);
        back_to_block(1);
        return;
    case 3:
        keep_in_bounds_self(w, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, anim_pick(ctx, 2, 0), 3);
        back_to_block(1);
        return;
    case 4:
        if (ladder_pose(w))
            return;
        wrestler_set_anim(w, 12991, 6);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 3);
        hit_move_copy(w, w);
        apply_damage(w, w);
        wrestler_set_anim(w, 12990, 6);
        back_to_block(6);
        return;
    default:
        return;
    }
}

// N64 0x801244C0: the strike with move 0xB0 (0xB1 for a press_kind 0x20): swings until it lands
// (strike_land with 0x1000).
void state_2B(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_start_move(w, ctx->slot, ((w->press_kind & press_kind::WithDirection) ? 1 : 0) | 0xB0);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        w->state_step++;
    }
    if (w->state_step == 1) {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        s32 target = strike_hit_test(w, 0, 21);
        if (target != -1) {
            w->state_step++;
            strike_land(w, target, strike_flags::AtCornerSlump);
        }
    } else if (w->state_step != 2) {
        return;
    }
    wrestler_slide(w, 2.0f);
    strike_keep_in_bounds(w);
    move_event(ctx, 0);
}

// N64 0x80124850: a strike at an opponent on the cage wall (12849, move 62).
void state_C9_strike_at_cage_wall(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_set_anim(w, 12849, 3);
        wrestler_set_generic_move(w, 62);
        w->state_step++;
        return;
    }
    if (w->state_step == 1) {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        s32 target = strike_hit_test(w, 0, 29);
        if (target != -1) {
            w->state_step++;
            strike_land(w, target, strike_flags::AtCageClimber);
        }
    } else if (w->state_step != 2) {
        return;
    }
    keep_in_bounds_self(w, 4.0f, 0, 2);
    if (move_event(ctx, 0))
        w->cage_flags &= ~cage_flags::HitClimber;
}

// N64 0x801245F0: a strike at an opponent held upside down (moves 0xB2 / 0xB3).
void state_2C_strike_held_upside_down(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_start_move(w, ctx->slot, ((w->press_kind & press_kind::WithDirection) ? 1 : 0) | 0xB2);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        w->state_step++;
    }
    if (w->state_step == 1) {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        s32 target = strike_hit_test(w, 0, 22);
        if (target != -1) {
            w->state_step++;
            strike_land(w, target, strike_flags::AtUpsideDown);
        }
    } else if (w->state_step != 2) {
        return;
    }
    wrestler_slide(w, 2.0f);
    strike_keep_in_bounds(w);
    move_event(ctx, 0);
}

// N64 0x80124720: a strike from a raised place at the floor (13067, move 73).
void state_BF_strike_raised_at_floor(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_set_anim(w, 13067, 3);
        wrestler_set_generic_move(w, 73);
        w->state_step++;
        return;
    }
    if (w->state_step == 1) {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        s32 target = strike_hit_test(w, 0, 27);
        if (target != -1) {
            w->state_step++;
            strike_land(w, target, strike_flags::FromRaised);
        }
    } else if (w->state_step != 2) {
        return;
    }
    wrestler_slide(w, 2.0f);
    keep_in_bounds_self(w, 2.0f, 0, 2);
    move_event(ctx, 0);
}

// N64 0x80122B6C: a strike off the corner's rebound.
// - Step 0: move 207, placed at its corner.
// - Step 1: turned in.
// - Step 2: the strike.
// - Then pose_flags 0x40 in the window of a move with 0x4000.
void state_1A_corner_rebound_strike(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        corner_place(w, w->dir, 0);
        wrestler_start_move(w, w->slot, 207);
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        w->state_step++;
        return;
    case 1: {
        u32 angles = (mem_u32(w->move + 0x20) & 0x100000) ? A_CORNER_OUT_ANGLES : A_CORNER_IN_ANGLES;
        if (wrestler_turn_toward(w, mem_s32(angles + 4u * (u32)(s32)w->dir), 341, 0))
            w->state_step++;
        return;
    }
    case 2: {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        s32 target = strike_hit_test(w, 0, 1);
        if (target != -1) {
            w->state_step++;
            strike_land(w, target, strike_flags::CornerRebound);
        }
        break;
    }
    case 3:
        break;
    default:
        return;
    }
    if ((mem_u32(w->move + 0x20) & 0x4000) && w->anim_player.hit_end >= w->anim_frame)
        w->pose_flags |= pose_flags::Airborne;
    move_event(ctx, 0x400);
}

// N64 0x80120560: a wrestler's reach per joint 1-19 for the strike tests (0x8016B72C, 112 x slot).
// - Joints 1-19: the wider of the joint box's x and z extents (0x800A1160 + 2852 x slot + 124 x joint) times half
//   the joint's scale (0x801467A0).
// - The scales, joints 1-19 (entry 0 is 0.0): 2.6, 1.5, 1.25, 1.0, 1.5, 2.0, 2.0, 2.0, 2.0, 2.0, 3.0, 2.0, 2.0, 2.0,
//   1.5, 3.0, 2.0, 2.0, 2.0. The forearms (11, 16) have 3.0; the right foot (15) has 1.5 where the left (8) has 2.0,
//   so the same foot mesh reaches three quarters as far on the right.
// - The boxes are those of the meshes the attire in the slot uses (model_part_bounds, run by wrestler_model_build),
//   so the radii are per wrestler and attire: most of the roster has an attire whose radii differ from its others.
// - Called at the bell (state_00_pre_bell) and for a newcomer at state_A3_run_in step 14, after step 12 has waited
//   for its model to load, so the boxes are the newcomer's; wrestler_set_size after it does not touch them.
// - The last entry is 180.
void wrestler_bbox(Wrestler *w) {
    s32 slot = w->slot;
    u32 out = A_JOINT_RADIUS + 112u * (u32)slot;
    for (s32 j = 1; j < 20; j++) {
        const ModelJoint &joint = g_models[slot].joint[j - 1];
        f32 span_x = absf(joint.box_max.x - joint.box_min.x);
        f32 span = absf(joint.box_max.z - joint.box_min.z);
        if (span < span_x)
            span = span_x;
        mem_wf32(out + 4u * (u32)(j - 1), (f32)((f64)span * ((f64)mem_f32(0x801467A0 + 4u * (u32)j) * 0.5)));
    }
    mem_wf32(out + 76, 180.0f);
}

// N64 0x801241E0: breaking up a pin or hold.
// - Step 0: a weapon swing (move 104) or moves 0xDE / 0xDF.
// - With the guest referee as the opponent (role_flags 0x04): a hit on one counting or at a hold
//   (stay_flags 0x05) chases it off (scratch_flags 0x04).
// - Else a hit frees the victim: a carrier gets state_flags 0x04 and the striker as its
//   pair_other, another holder 0x10; the hold's other half 0x10.
void state_29_break_up(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (w->state_step == 0) {
        if (w->weapon_flags & weapon_flags::HoldingWeapon) {
            wrestler_set_generic_move(w, 104);
            wrestler_set_anim(w, 5 * weapon_anim_family(w, (s32)A_GENERIC_MOVES) + 12494, 3);  // v1 left by wrestler_set_generic_move
        } else {
            wrestler_start_move(w, ctx->slot, (w->state == state::RunningBreakUpPinOrHold ? 1 : 0) | 0xDE);
            wrestler_set_anim(w, move_anim_id(w, 0), 3);
        }
        w->state_step++;
        return;
    }
    if (w->state_step == 1) {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        if (o->role_flags & role_flags::GuestReferee) {
            s32 target = strike_hit_test(w, 0, 23);
            if (target != -1) {
                if (g_wrestlers[target].stay_flags & stay_flags::OnTheMat) {
                    stats_count(w, o, hit_stat::Landed);
                    g_wrestlers[target].scratch_flags |= scratch_flags::RefChasedOff;
                }
                w->hits_taken = 0;
                w->state_step++;
            }
        } else {
            s32 target = strike_hit_test(w, 0, 20);
            if (target != -1) {
                stats_count(w, o, hit_stat::Landed);
                Wrestler *hit_one = &g_wrestlers[target];
                if (hit_one->action_flags & action_flags::Holding) {
                    if (hit_one->state == state::CarryAttacker) {
                        hit_one->state_flags |= 4;
                        hit_one->pair_other = w->slot;
                    } else {
                        hit_one->state_flags |= state_flags::BrokenUp;
                    }
                } else {
                    g_wrestlers[hit_one->opponent].state_flags |= state_flags::BrokenUp;
                }
                w->hits_taken = 0;
                w->state_step++;
            }
        }
    } else if (w->state_step != 2) {
        return;
    }
    strike_keep_in_bounds(w);
    move_event(ctx, 0);
}

// N64 0x800E7778: the technical knockout stagger.
// - Steps 0-1: staggers (12602, else 12603+ by the hit).
// - Step 2: lying (end pose table 0x8014DA98).
// - Steps 3-4: starts to get up (12611 supine / 12612 prone, pose_flags 0x01) and holds it (12613 / 12614).
// - Step 5: a 60-frame count, mashing to stay in.
// - Then struggles up (12617 / 12618, step 7) or fails to rise and twitches (12615 / 12616, step 6): the stop,
//   match rule 0x80000 a fall to the attacker, else the bell (end_flags 0x40).
void state_2E_tko_check(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    bool prone = w->pose_flags & pose_flags::FaceDown;
    switch (w->state_step) {
    case 0: {
        if (w->tko_flags & tko_flags::FromLyingPose) {
            wrestler_set_step(w, 2);
            return;
        }
        s32 anim;
        if (w->tko_flags & tko_flags::FromSlump) {
            anim = 12602;
        } else {
            s32 base = 12603;
            if (w->strike_flags & (strike_flags::Strong | strike_flags::ShoulderBlock))
                base = 2 * mem_s8(0x8014503C + (u32)(s32)mem_s8(ctx->rec_c->move + 0x11)) + 12603;
            anim = base + ((w->pose_flags & pose_flags::FromBehind) ? 1 : 0);
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step++;
        return;
    }
    case 1:
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            pose_lying_set_flags(w);
            wrestler_set_step(w, 2);
        }
        return;
    case 2:
        w->action_flags |= action_flags::Busy;
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)(s32)(s8)w->end_pose), 1);
        w->state_step++;
        return;
    case 3:
        spirit_update(w, 4);
        wrestler_set_anim(w, prone ? 12612 : 12611, 6);
        w->state_step++;
        return;
    case 4:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, prone ? 12614 : 12613, 6);
        w->count_timer = 60;
        w->tko_count++;
        if (!(w->tko_flags & tko_flags::StayInByChance) || chance_check(500))
            w->scratch_flags |= 1;
        w->state_step++;
        return;
    case 5:
        if ((w->scratch_flags & 1) && (ctx->pressed & (btn::A | btn::B | btn::L | btn::R)) && chance_roll(w, nullptr, 6))
            w->tko_flags |= tko_flags::StayedIn;
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer < 0) {
            if (match_play_stopped())
                w->tko_flags |= tko_flags::NoFall;
            if (w->tko_flags & tko_flags::StayedIn) {
                // stayed in: struggles to stand (12617 supine, ending in a crouch / 12618 prone, onto one knee)
                w->state_step = 7;
                wrestler_set_anim(w, prone ? 12618 : 12617, 6);
            } else {
                // the stop: fails to finish getting up and twitches (12615 supine / 12616 prone)
                w->state_step++;
                wrestler_set_anim(w, prone ? 12616 : 12615, 6);
            }
        }
        return;
    case 6:
        if (w->tko_flags & tko_flags::NoFall) {
            w->misc_flags |= misc_flags::Beaten;
        } else if (g_match_rules & match_rules::FallsCounted) {
            if (w->anim_frames_left == 2) {
                host_sfx(1);
                fall_count_add(w, w->pair_other);
            }
        } else {
            if (w->anim_frames_left == 2)
                host_sfx(1);
            if (w->anim_frames_left == 1)
                w->end_flags |= end_flags::Tko;
        }
        move_event(ctx, 0x200);
        return;
    case 7:
        move_event(ctx, 0x200);
        return;
    default:
        return;
    }
}

// N64 0x801225CC: where `other` is around w.
// - pose_flags 0x02 and 0x04 cleared; then the angle from w's point_120 to other's.
// - 0x02 when that is a quarter turn (1024) or more off w's facing (other behind w).
// - 0x04 when angle_diff(facing, it) is negative (other on one side).
// angle_diff runs twice. No caller found; relative_facing (0x8012265C) is the strike version.
// Returns nothing (v0 left as the last angle_diff or flag value).
void relative_side(Wrestler *w, const Wrestler *other) {
    w->pose_flags &= (u16)~(pose_flags::FromBehind | pose_flags::CounterClockwise);
    s32 angle = angle_to(&w->point_120, &other->point_120);
    if (abs_i(angle_diff(w->facing, angle)) >= 1024)
        w->pose_flags |= pose_flags::FromBehind;
    if (angle_diff(w->facing, angle) < 0)
        w->pose_flags |= pose_flags::CounterClockwise;
}

}  // namespace nm
