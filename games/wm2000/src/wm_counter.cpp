// wm_counter.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_counter.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800F2D9C: state 0x70, its strike countered: the counterer's move.
// No Mercy: state_65_strike_countered (0x800E9C44). The move flag word is at move +0x1C (No Mercy +0x20); no
// other difference found.
// - Step 0: copies the opponent's move number; a move with flag 0x1000000 (move record +0x1C) goes to
//   step 2, the others play the opponent's animation (move_anim_id part 1) slid into place.
// - Step 1: the slide, state_bounds, events 6656 while the two move numbers match, else 512.
// - Step 2: pose_flags 0x6000, wrestler_slide 4.0, keep_in_bounds_self 4.0 (joints 0xFFFFE), events 512.
void state_70_strike_counter_defender() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->move_num = g_cur_opponent->move_num;
        if (mem_u32(g_cur_opponent->move + 0x1C) & 0x1000000) {
            wrestler_set_step(g_cur_wrestler, 2);
            return;
        }
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_opponent, 1), 2);
        pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(g_cur_wrestler, nullptr);
        state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
        move_event(A_CUR_SLOT, g_cur_wrestler->move_num == g_cur_opponent->move_num ? 6656 : 512);
        return;
    case 2:
        w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);  // in a move, sliding
        wrestler_slide(g_cur_wrestler, 4.0f);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        move_event(A_CUR_SLOT, 512);
        return;
    default:
        return;
    }
}

// N64 0x800F334C: state 0x74, holding a caught kick (5752, played through the slide into place).
// No Mercy: state_69_catch_holder (0x800EA01C). Step 0 here first counts statistic 33 (stats_slot_count) and calls
// 0x800F6964, and places before setting the animation; the end events are 0x2400 (No Mercy 0x2480).
// - Step 1: after the slide, the strong roll sets state_flags 0x10; otherwise count_timer 90 (30 when the
//   opponent is in finisher mode, meter_flags 0x04).
// - Step 2: the strong roll: move 185; A or B pressed: move 183 (A) or 184 (B); state_flags 0x02 with
//   either. Otherwise the timer counts down, and below 0 sets state_flags 0x04.
// - Step 3: own animation (move_anim_id part 0); step 4: events 0x2400.
void state_74_caught_leg_holder() {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    switch (g_cur_wrestler->state_step) {
    case 0:
        stats_slot_count(g_cur_wrestler, 33);
        stats_count_landed(g_cur_wrestler);
        pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);
        wrestler_set_anim(g_cur_wrestler, 5752, 2);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if (!(u8)pair_slide_step(g_cur_wrestler, nullptr))
            return;
        if ((u8)finisher_full_spirit_roll(g_cur_wrestler))
            g_cur_wrestler->state_flags |= 0x10;
        else
            g_cur_wrestler->count_timer = (g_cur_opponent->meter_flags & meter_flags::FinisherMode) ? 30 : 90;  // finisher mode
        g_cur_wrestler->state_step++;
        return;
    case 2: {
        Wrestler *w = g_cur_wrestler;
        u16 flags = w->state_flags;
        if (flags & 0x10) {
            w->state_flags = flags | 2;
            wrestler_start_move(g_cur_wrestler, g_cur_wrestler->slot, 185);
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_pressed & (btn::A | btn::B)) {
            w->state_flags = flags | 2;
            wrestler_start_move(g_cur_wrestler, g_cur_wrestler->slot, (g_cur_pressed & btn::A) ? 183 : 184);
            g_cur_wrestler->state_step++;
            return;
        }
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer < 0)
            g_cur_wrestler->state_flags |= 4;
        return;
    }
    case 3:
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 2);
        g_cur_wrestler->state_step++;
        return;
    case 4:
        move_event(A_CUR_SLOT, 9216);  // 0x2400
        return;
    default:
        return;
    }
}

// N64 0x800F3598: state 0x75, its kick caught (5753: held, balancing on one leg).
// No Mercy: state_6A_catch_held (0x800EA1E4). The reversal here also counts statistic 0 (stats_slot_count) and
// calls 0x800F6964 after starting move 182; no other difference found.
// - Step 2: when the holder has picked (state_flags 0x02) and not the strong move (0x10), holding the same
//   button alone (A for 183, B for 184) breaks out, state_flags 0x08; without a break-out, step 3.
// - The break-out or the holder's time running out (0x04) reverses the pair: move 182, states 0x74 / 0x75
//   swapped, both at step 3.
// - Step 3: the holder's animation (move_anim_id part 1); step 4: events 0x1A00.
void state_75_caught_leg_held() {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    switch (g_cur_wrestler->state_step) {
    case 0:
        pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);
        wrestler_set_anim(g_cur_wrestler, 5753, 2);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if ((u8)pair_slide_step(g_cur_wrestler, nullptr))
            g_cur_wrestler->state_step++;
        return;
    case 2: {
        Wrestler *o = g_cur_opponent;
        u16 holder_flags = o->state_flags;
        if (holder_flags & 2) {
            if (!(holder_flags & 0x10)) {
                u16 buttons = g_cur_buttons;
                u16 held_ab = buttons & (btn::A | btn::B);
                if (held_ab != 0 && held_ab != (btn::A | btn::B)) {
                    if ((buttons & btn::A) && o->move_num == 183)
                        g_cur_wrestler->state_flags |= 8;
                    if ((g_cur_buttons & btn::B) && g_cur_opponent->move_num == 184)
                        g_cur_wrestler->state_flags |= 8;
                }
            }
            if (!(g_cur_wrestler->state_flags & 8)) {
                g_cur_wrestler->state_step++;
                return;
            }
        }
        if ((g_cur_opponent->state_flags & 4) || (g_cur_wrestler->state_flags & 8)) {
            wrestler_start_move(g_cur_wrestler, g_cur_wrestler->slot, 182);
            stats_slot_count(g_cur_wrestler, 0);
            stats_count_landed(g_cur_wrestler);
            wrestler_pair_set_state_move(g_cur_wrestler, state::CaughtLegHolder, g_cur_opponent, state::CaughtLegHeld);  // 0x74 catch_holder / 0x75 catch_held
            g_cur_wrestler->state_step = 3;
            g_cur_opponent->state_step = 3;
        }
        return;
    }
    case 3:
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_opponent, 1), 2);
        g_cur_wrestler->state_step++;
        return;
    case 4:
        move_event(A_CUR_SLOT, 6656);  // 0x1A00
        return;
    default:
        return;
    }
}

// N64 0x800F3968: state 0x78, the grapple deflected: the deflector's animation + 1, events 0x200.
// No Mercy: state_6D_grapple_deflected (0x800EA4F0). No difference found.
void state_78_grapple_deflect_defender() {
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    if (g_cur_wrestler->state_step == 0) {
        wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 3);
        g_cur_wrestler->state_step++;
    } else if (g_cur_wrestler->state_step == 1) {
        move_event(A_CUR_SLOT, 512);
    }
}

// N64 0x800F4054: state 0x93, catching a flyer off the corner `dir`: move 141, or 142 (grapple_flags 0x80) when it
// faces 1024 or more away from the corner's angle (s32 table 0x8014E620 by dir); the slide, events 0x2400.
// No Mercy: state_88_catch_flyer (0x800EA8FC). Counts statistic 0 (stats_slot_count on itself alone) and calls
// 0x800F6964 after the animation; no other difference found.
void state_93_catch_flyer_attacker() {
    Wrestler *w = g_cur_wrestler;
    if (w->state_step == 0) {
        w->dir = g_cur_opponent->dir;
        s32 move_id;
        // the corner's inward angle (No Mercy's A_CORNER_IN_ANGLES), by dir
        if (abs_i(angle_diff(g_cur_opponent->facing,
                                mem_s32(A_CORNER_IN_ANGLES + (u32)(4 * (s32)g_cur_wrestler->dir)))) < 1024) {
            move_id = 141;
        } else {
            move_id = 142;
            g_cur_wrestler->grapple_flags |= grapple_flags::Rear;  // from behind
        }
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move_id);
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 2);
        stats_slot_count(g_cur_wrestler, 0);
        stats_count_landed(g_cur_wrestler);
        pair_scripted_place(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step++;
    } else if (w->state_step != 1) {
        return;
    }
    pair_slide_step(g_cur_wrestler, nullptr);
    move_event(A_CUR_SLOT, 9216);  // 0x2400
}

// N64 0x800F4194: state 0x94, caught flying: the catcher's animation (move_anim_id part 1), sliding in unless
// the catcher's grapple_flags 0x8000000 (a catch where it was); events 0x1A00.
// No Mercy: state_89_caught_flying (0x800EAA08). No difference found.
void state_94_catch_flyer_defender() {
    Wrestler *w = g_cur_wrestler;
    if (w->state_step == 0) {
        if (g_cur_opponent->grapple_flags & grapple_flags::CatchInPlace) {
            wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_opponent, 1), 3);
        } else {
            wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_opponent, 1), 2);
            pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);
        }
        g_cur_wrestler->state_step++;
    } else if (w->state_step == 1) {
        if (!(g_cur_opponent->grapple_flags & grapple_flags::CatchInPlace))
            pair_slide_step(g_cur_wrestler, nullptr);
        move_event(A_CUR_SLOT, 6656);  // 0x1A00
    }
}

// N64 0x8012F87C: whether a countering wrestler's reversal is the strong one: chance_check by spirit from
// the table 0x8014E530 (s16 limit, s16 chance; -1 ends), 100 only counting in finisher mode (meter_flags 0x04).
// No Mercy: finisher_full_spirit_roll (0x8012253C). Returns the chance_check result as a signed byte; no
// other difference found.
s8 finisher_full_spirit_roll(const Wrestler *w) {
    s16 spirit = (s16)w->spirit;
    if (w->spirit == 100 && !(w->meter_flags & meter_flags::FinisherMode))
        spirit = 99;
    for (s16 i = 0; mem_s16(0x8014E530 + (u32)(4 * i)) != -1; i++) {
        if (mem_s16(0x8014E530 + (u32)(4 * i)) >= spirit)
            return (s8)chance_check(mem_s16(0x8014E530 + (u32)(4 * i) + 2));
    }
    return 0;
}

// N64 0x8014BC30: w takes the object `from` holds.
// No Mercy: object_hand_over (0x801426CC).
// - The held object is a byte table by slot (No Mercy: the record's held_obj).
// - The object records are 48 bytes with one slot byte at +2 (No Mercy: 180 bytes, holder and owner words
//   at +8 / +0xC).
// - Only weapon_flags 0x03 is moved and OR-ed in (No Mercy copies the whole byte).
// - The s8 per-slot held-object table at 0x80166E50 is copied from `from`'s slot to w's.
// - The object's 48-byte record (0x80166D90) gets w's slot at +2.
// - Bits 0x03 of weapon_flags (HoldingWeapon | WeaponKindBelow17) move from `from` to w.
void object_hand_over(Wrestler *w, Wrestler *from) {
    u8 object = mem_u8(A_HELD_OBJECT + (u32)(s32)from->slot);  // the slot's held object
    mem_w8(A_HELD_OBJECT + (u32)(s32)w->slot, object);
    // ? an object index of -1 (none) is not checked: the original writes into record -1 (0x80166D62)
    mem_w8(0x80166D92 + (u32)((s32)(s8)object * 48), (u8)w->slot);  // the object record's holder slot
    w->weapon_flags |= from->weapon_flags & (weapon_flags::HoldingWeapon | weapon_flags::WeaponKindBelow17);
    from->weapon_flags &= (u8)~(weapon_flags::HoldingWeapon | weapon_flags::WeaponKindBelow17);
}

// N64 0x800F2B4C: state 0x6F, countering a strike with a timed R. The move by counter_bits:
// - 0x002..0x200: 187..203 (the highest bit set wins) at the opponent's slot.
// - 0x001: 183 or 184 at random, at its own slot.
// - Else: 180, or the strong 181 (finisher_full_spirit_roll), at its own slot.
// Then moves with record flag 0x1000000 (move +0x1C) slide on the spot; the others run the paired move step
// toward state 0x70. Events 0x2400.
// No Mercy: state_64_counter_strike (0x800E9A54). Step 0 here also counts statistic 0 (stats_slot_count) and calls
// 0x800F6964 after starting the move; the move flag word is at move +0x1C (No Mercy +0x20); the move step is
// 0x80138B14 (state 0x70, 3, steps 0x2); the events are 0x2400 (No Mercy 0x2480).
// - Step 0: start the move (0x800F653C), stats_slot_count 0, 0x800F6964, position to the pelvis, own animation
//   (move_anim_id part 0) mode 2.
// - Step 1: the slide 4.0 and keep_in_bounds_self 4.0 (joints 0xFFFFE), or the move step and state_bounds;
//   then events 0x2400.
void state_6F_strike_counter_attacker() {
    switch (g_cur_wrestler->state_step) {
    case 0: {
        u32 counters = g_cur_wrestler->counter_bits;
        s32 slot;
        s32 move_id = 0;  // ? the original leaves the register unset here; one of the bits below is always set
        if (counters & counter_bits::StrikeBack) {
            slot = g_cur_opp_slot;
            for (s32 k = 1; k <= 8; k++) {
                if (counters & (1u << k))
                    move_id = 185 + 2 * k;  // 187..201
            }
            if (g_cur_wrestler->counter_bits & counter_bits::Move202)  // re-read from the record
                move_id = 203;
        } else {
            slot = g_cur_slot;
            if (counters & counter_bits::Kick)
                move_id = (s16)rand_pool_next() % 2 + 183;
            else
                move_id = (u8)finisher_full_spirit_roll(g_cur_wrestler) ? 181 : 180;
        }
        wrestler_start_move(g_cur_wrestler, (s8)slot, (s16)move_id);
        stats_slot_count(g_cur_wrestler, 0);
        stats_count_landed(g_cur_wrestler);
        wrestler_move_pos_to_pelvis(g_cur_wrestler);
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 2);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        if (mem_u32(g_cur_wrestler->move + 0x1C) & 0x1000000) {  // move slides on the spot
            wrestler_slide(g_cur_wrestler, 4.0f);
            keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        } else {
            state_move_step(A_CUR_SLOT, state::StrikeCounterDefender, 3, 2);  // 0x70 strike_countered
            state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
        }
        move_event(A_CUR_SLOT, 9216);  // 0x2400
        return;
    default:
        return;
    }
}

// N64 0x800F2F44: state 0x71, the countering side of a pair reversal picked by its own counter_bits.
// No Mercy: state_66_counter_b (0x800E9DA8).
// - The animation is chosen from four counter_bits masks (No Mercy: 12427 / 12431 + 8 x weapon_anim_family)
//   and the follow-up is chosen the same way (No Mercy: animation + 2).
// - It counts statistic 38, or 39 with counter_bits 0x60000 (No Mercy: hit_stat Reversal with the
//   opponent), and calls 0x800F6964.
// - pair_scripted_place takes a third argument 0; the end events are 69 (No Mercy 0).
// - counter_bits is read once, after state_bounds, before the step switch.
// - Step 0: plays 6224 (0x22000), 6228 (0x4000), 6232 (0x48000) or 6236 (0x10000), the last matching mask
//   winning, placed against the opponent.
// - Step 1: at the slide's and animation's end, takes the opponent's object (object_hand_over) and plays
//   the next animation (6226 / 6230 / 6234 / 6238, mode 0).
// - Step 2: events 69 (0x45).
void state_71_weapon_take_away_attacker() {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    u32 counters = g_cur_wrestler->counter_bits;
    s32 anim = 0;  // ? the original leaves s1 (the caller's register) when no mask below matches
    switch (g_cur_wrestler->state_step) {
    case 0:
        if (counters & (counter_bits::WeaponSwing20 | counter_bits::WeaponStrike41))
            anim = 6224;
        if (counters & counter_bits::WeaponSwing21)
            anim = 6228;
        if (counters & (counter_bits::WeaponSwing23 | counter_bits::WeaponStrike42))
            anim = 6232;
        if (counters & counter_bits::WeaponSwing24)
            anim = 6236;
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 2);
        pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);
        stats_slot_count(g_cur_wrestler, (g_cur_wrestler->counter_bits & (counter_bits::WeaponStrike41 | counter_bits::WeaponStrike42)) ? 39 : 38);
        stats_count_landed(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(g_cur_wrestler, nullptr);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        object_hand_over(g_cur_wrestler, g_cur_opponent);
        if (counters & (counter_bits::WeaponSwing20 | counter_bits::WeaponStrike41))
            anim = 6226;
        if (counters & counter_bits::WeaponSwing21)
            anim = 6230;
        if (counters & (counter_bits::WeaponSwing23 | counter_bits::WeaponStrike42))
            anim = 6234;
        if (counters & counter_bits::WeaponSwing24)
            anim = 6238;
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 0);
        g_cur_wrestler->state_step++;
        return;
    case 2:
        move_event(A_CUR_SLOT, 69);  // 0x45
        return;
    default:
        return;
    }
}

// N64 0x800F3130: state 0x72, the countered side of state 0x71, its animations picked by the opponent's
// counter_bits.
// No Mercy: state_67_counter_b_taken (0x800E9EC8). The animations come from the opponent's counter_bits masks
// (No Mercy: the counterer's animation - 1, then own + 2); the end events are 0x200 (No Mercy 0x248).
// - The opponent's counter_bits is read once, after state_bounds, before the step switch.
// - Step 0: 6223 (0x22000), 6227 (0x4000), 6231 (0x48000) or 6235 (0x10000), the last matching mask
//   winning, from the pelvis.
// - Step 1: at the animation's end 6225 / 6229 / 6233 / 6237 (mode 0).
// - Step 2: events 0x200.
void state_72_weapon_take_away_defender() {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);
    u32 counters = g_cur_opponent->counter_bits;
    s32 anim = 0;  // ? the original leaves s0 (the caller's register) when no mask below matches
    switch (g_cur_wrestler->state_step) {
    case 0:
        if (counters & (counter_bits::WeaponSwing20 | counter_bits::WeaponStrike41))
            anim = 6223;
        if (counters & counter_bits::WeaponSwing21)
            anim = 6227;
        if (counters & (counter_bits::WeaponSwing23 | counter_bits::WeaponStrike42))
            anim = 6231;
        if (counters & counter_bits::WeaponSwing24)
            anim = 6235;
        wrestler_move_pos_to_pelvis(g_cur_wrestler);
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 2);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        if (counters & (counter_bits::WeaponSwing20 | counter_bits::WeaponStrike41))
            anim = 6225;
        if (counters & counter_bits::WeaponSwing21)
            anim = 6229;
        if (counters & (counter_bits::WeaponSwing23 | counter_bits::WeaponStrike42))
            anim = 6233;
        if (counters & counter_bits::WeaponSwing24)
            anim = 6237;
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 0);
        g_cur_wrestler->state_step++;
        return;
    case 2:
        move_event(A_CUR_SLOT, 512);  // 0x200
        return;
    default:
        return;
    }
}

// N64 0x800F32A4: state 0x73, the roll dodging a dive (5751), kept in bounds, events 0.
// No Mercy: state_68_dive_dodge (0x800E9F90). The busy bit is place_action_flags (+0x40) 0x01 here; no other
// difference found.
void state_73_dive_dodge() {
    g_cur_wrestler->place_action_flags |= place_action_flags::Busy;  // busy (No Mercy action_flags Busy)
    if (g_cur_wrestler->state_step == 0) {
        wrestler_set_anim(g_cur_wrestler, 5751, 3);
        g_cur_wrestler->state_step++;
    } else if (g_cur_wrestler->state_step == 1) {
        keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 0xFFFFE);
        move_event(A_CUR_SLOT, 0);
    }
}

// N64 0x800F38B0: state 0x77, deflecting a grapple with L: 5747, or 5749 when the opponent's attribute word
// +0x30 has 0x04 and its grapple_flags has 0x04; events 0.
// No Mercy: state_6C_grapple_deflect (0x800EA474). The animation has a second choice by the opponent's
// attributes and grapple_flags (No Mercy: always 11881); no other difference found.
void state_77_grapple_deflect_attacker() {
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    if (g_cur_wrestler->state_step == 0) {
        Wrestler *o = g_cur_opponent;
        s32 anim = 5747;
        // a strong grapple by one with trait StyleShoot trait (which usually reaches with 5762, not 5756)
        if ((mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (o->grapple_flags & grapple_flags::Strong))
            anim = 5749;
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step++;
    } else if (g_cur_wrestler->state_step == 1) {
        move_event(A_CUR_SLOT, 0);
    }
}

}  // namespace wm2000
