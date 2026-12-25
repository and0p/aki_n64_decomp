// vp_counter.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_counter.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F765C: state 0x6E, its strike countered: takes the counterer's move number.
// - When the move's flag word (+0x1C) has 0x1000000: step 2 (pose_flags 0x6000, sliding 4.0, events 512).
// - Else the counterer's paired animation (style 1), the scripted slide to it, events 6656 while the two
//   move numbers still match, 512 once they differ.
// No Mercy: state_65_strike_countered (0x800E9C44). No difference found (the move flag word is read at
// +0x1C of the move record, No Mercy +0x20; pair_scripted_place takes a third argument, 0).
void state_6E_strike_countered(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        w->move_num = o->move_num;
        if (mem_u32(o->move + 0x1C) & 0x1000000) {
            wrestler_set_step(w, 2);
            return;
        }
        wrestler_set_anim(w, move_anim_id(o, 1), 2);
        pair_scripted_place(w, o, 0);
        w->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(w, nullptr);
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, w->move_num == o->move_num ? 6656 : 512);
        return;
    case 2:
        w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x800F7AA0: state 0x71, the roll dodging a dive: place_action_flags bit 0 every frame; step 0 plays 6969
// (mode 3), step 1 keeps in bounds and runs the move events (0).
// No Mercy: state_68_dive_dodge (0x800E9F90). No difference found (the flag set is place_action_flags 0x01 here,
// No Mercy's action_flags 0x01).
void state_71_dive_dodge(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->place_action_flags |= place_action_flags::Busy;
    if (w->state_step == 0) {
        wrestler_set_anim(w, 6969, 3);
        w->state_step++;
    } else if (w->state_step == 1) {
        keep_in_bounds_self(w, 1.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
    }
}

// N64 0x800F7B2C: state 0x72, holding a caught kick (6970, played through the slide into place).
// - Once in place, a full-spirit roll sets state_flags 0x10 and the strong move 185 follows.
// - Otherwise count_timer 90 (30 when the held one's meter_flags has 0x04) for A (183) or B (184), which set
//   state_flags 0x02; the timer running out sets 0x04.
// - Then the own animation (style 0), events 0x2480.
// No Mercy: state_69_catch_holder (0x800EA01C). No difference found.
void state_72_catch_holder(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        pair_scripted_place(w, o, 0);
        wrestler_set_anim(w, 6970, 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!pair_slide_step(w, nullptr))
            return;
        if (finisher_full_spirit_roll(w))
            w->state_flags |= 0x10;
        else
            w->count_timer = (o->meter_flags & meter_flags::FinisherMode) ? 30 : 90;
        w->state_step++;
        return;
    case 2:
        if (w->state_flags & 0x10) {
            w->state_flags |= 2;
            wrestler_start_move(w, w->slot, 185);
            w->state_step++;
            return;
        }
        if (ctx->pressed & (btn::A | btn::B)) {
            w->state_flags |= 2;
            wrestler_start_move(w, w->slot, (ctx->pressed & btn::A) ? 183 : 184);
            w->state_step++;
            return;
        }
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer < 0)
            w->state_flags |= 4;
        return;
    case 3:
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        w->state_step++;
        return;
    case 4:
        move_event(ctx, 0x2480);
        return;
    default:
        return;
    }
}

// N64 0x800F7CF4: state 0x73, its kick caught (6971, through the slide into place).
// - When the holder has picked A or B (state_flags 0x02, not the strong roll 0x10), holding that same button
//   alone breaks out (state_flags 0x08).
// - That or the holder's time running out (0x04) reverses the pair: move 182, this one to 0x72 and the holder
//   to 0x73, both at step 3.
// - Otherwise the holder's animation (style 1), events 0x1A00.
// No Mercy: state_6A_catch_held (0x800EA1E4). No difference found.
void state_73_catch_held(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        pair_scripted_place(w, o, 0);
        wrestler_set_anim(w, 6971, 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        return;
    case 2: {
        u16 holder_flags = o->state_flags;
        if (holder_flags & 2) {
            u16 held_buttons = ctx->buttons & (btn::A | btn::B);
            if (!(holder_flags & 0x10) && held_buttons != 0 && held_buttons != (btn::A | btn::B)) {
                if ((ctx->buttons & btn::A) && o->move_num == 183)
                    w->state_flags |= 8;
                if ((ctx->buttons & btn::B) && o->move_num == 184)
                    w->state_flags |= 8;
            }
            if (!(w->state_flags & 8)) {
                w->state_step++;
                return;
            }
        }
        if ((o->state_flags & 4) || (w->state_flags & 8)) {
            wrestler_start_move(w, w->slot, 182);
            wrestler_pair_set_state_move(w, state::CaughtLegHolder, o, state::CaughtLegHeld);  // pair states: this one 0x72 (catch holder), the other 0x73 (catch held)
            w->state_step = 3;
            o->state_step = 3;
        }
        return;
    }
    case 3:
        wrestler_set_anim(w, move_anim_id(o, 1), 2);
        w->state_step++;
        return;
    case 4:
        move_event(ctx, 0x1A00);
        return;
    default:
        return;
    }
}

// N64 0x800F8064: state 0x76, the grapple deflected: kept in bounds every frame; step 0 plays the
// deflector's animation + 1 (mode 3), step 1 the move events (0x200).
// No Mercy: state_6D_grapple_deflected (0x800EA4F0). No difference found.
void state_76_grapple_deflected(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    keep_in_bounds_self(w, 1.0f, 0, 2);
    if (w->state_step == 0) {
        wrestler_set_anim(w, ctx->rec_a->anim_id + 1, 3);
        w->state_step++;
    } else if (w->state_step == 1) {
        move_event(ctx, 0x200);
    }
}

// N64 0x800F8458: state 0x91, catching a flyer off the corner `dir` (copied from the flyer).
// - Move 141, or 142 (grapple_flags 0x80) when the flyer's facing is 1024 or more off the corner's facing
//   (0x80153C40).
// - The own animation (style 0), the catch counted in the stats (kind 0), the scripted slide (no partner),
//   events 0x2400.
// No Mercy: state_88_catch_flyer (0x800EA8FC). stats_count takes the wrestler and the kind only (No
// Mercy also passes the opponent); pair_scripted_place takes a third argument, 0.
void state_91_catch_flyer(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (w->state_step == 0) {
        w->dir = o->dir;
        s32 move_id = 141;
        if (abs_i(angle_diff(o->facing, mem_s32(A_CORNER_IN_ANGLES + 4 * (s32)w->dir))) >= 1024) {  // angle_diff; the corners' facings
            move_id = 142;
            w->grapple_flags |= grapple_flags::Rear;
        }
        wrestler_start_move(w, ctx->slot, move_id);
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        stats_count(w, 0);
        pair_scripted_place(w, nullptr, 0);
        w->state_step++;
    } else if (w->state_step != 1) {
        return;
    }
    pair_slide_step(w, nullptr);
    move_event(ctx, 0x2400);
}

// N64 0x800F8560: state 0x92, caught flying: the catcher's animation (style 1).
// - Mode 3 and no slide when the catcher's grapple_flags has 0x8000000 (a catch where it stands).
// - Else mode 2 sliding in.
// - Events 0x1A00.
// No Mercy: state_89_caught_flying (0x800EAA08). No difference found (pair_scripted_place takes a
// third argument, 0).
void state_92_caught_flying(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (w->state_step == 0) {
        if (o->grapple_flags & grapple_flags::CatchInPlace) {
            wrestler_set_anim(w, move_anim_id(o, 1), 3);
        } else {
            wrestler_set_anim(w, move_anim_id(o, 1), 2);
            pair_scripted_place(w, o, 0);
        }
        w->state_step++;
    } else if (w->state_step == 1) {
        if (!(o->grapple_flags & grapple_flags::CatchInPlace))
            pair_slide_step(w, nullptr);
        move_event(ctx, 0x1A00);
    }
}

// N64 0x80150D3C: w takes the object `from` holds: the object index (+0x2FC), w's slot written into
// the object's record (64 bytes each, the word at 0x8016BF18 + 64 * index), and the held bits 0-1
// of weapon_flags moved from `from` to w.
// No Mercy: object_hand_over (0x801426CC).
// - Only one word of the object record is written (No Mercy writes holder and owner, +8 and +0xC of a
//   180-byte record).
// - weapon_flags bits 0-1 are OR'ed into w's and cleared in from's, where No Mercy copies the whole byte and
//   zeroes from's.
void object_hand_over(Wrestler *w, Wrestler *from) {
    s32 obj = from->held_obj;  // the held object (No Mercy's held_obj)
    s16 slot = w->slot;
    w->held_obj = obj;
    // the object's holder: g_objects (0x8016BF10, 64 bytes each) +0x08
    mem_w32(0x8016BF18 + ((u32)obj << 6), (u32)(s32)slot);
    w->weapon_flags = (u8)(w->weapon_flags | (from->weapon_flags & (weapon_flags::HoldingWeapon | weapon_flags::WeaponKindBelow5)));
    from->weapon_flags = (u8)(from->weapon_flags & (u8)~(weapon_flags::HoldingWeapon | weapon_flags::WeaponKindBelow5));
}

// N64 0x800F746C: state 0x6D, countering a strike with a timed R. The move:
// - by counter_bits 0x2..0x200, 187, 189 ... 203 from slot_a's move set (the highest bit winning);
// - else from its own slot: 183 or 184 at random with counter_bits 0x01, else 180 or the strong 181
//   (finisher_full_spirit_roll).
// Moves with record flag 0x1000000 (+0x1C) slide on the spot; the others run the paired move step. Events 0x2480.
// No Mercy: state_64_counter_strike (0x800E9A54). The move record's flag word is at +0x1C (No Mercy +0x20);
// state_move_step's second argument is 110 (No Mercy 101).
void state_6D_counter_strike(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        u32 bits = w->counter_bits;
        s32 slot, move_id = 0;  // ? move_id is a2, left unset in the original when no bit matches (it cannot: bits & 0x3FE != 0)
        if (bits & counter_bits::StrikeBack) {
            slot = ctx->slot_a;
            if (bits & counter_bits::StrongStrike186) move_id = 187;
            if (bits & counter_bits::StrongStrike188) move_id = 189;
            if (bits & counter_bits::Lunge190) move_id = 191;
            if (bits & counter_bits::Move192) move_id = 193;
            if (bits & counter_bits::Move194) move_id = 195;
            if (bits & counter_bits::Move196) move_id = 197;
            if (bits & counter_bits::Move198) move_id = 199;
            if (bits & counter_bits::Move200) move_id = 201;
            if (w->counter_bits & counter_bits::Move202) move_id = 203;  // re-read from the record
        } else {
            slot = ctx->slot;
            if (bits & counter_bits::Kick)
                move_id = rand_pool_next() % 2 + 183;
            else
                move_id = (finisher_full_spirit_roll(w) != 0) ? 0xB5 : 0xB4;
        }
        wrestler_start_move(w, slot, move_id);
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        w->state_step++;
        return;
    }
    case 1:
        if (mem_u32(w->move + 0x1C) & 0x1000000) {
            wrestler_slide(w, 4.0f);
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        } else {
            state_move_step(ctx, state::StrikeCounterDefender, 3, 2);
            state_bounds(w, ctx->rec_a, nullptr, 0);
        }
        move_event(ctx, 0x2480);
        return;
    default:
        return;
    }
}

// N64 0x800F77C0: state 0x6F, taking a weapon off a swing.
// - Step 0: the animation by counter_bits (0x22000: 7793, 0x4000: 7797, 0x48000: 7801, 0x10000: 7805, the
//   last match winning), the pair placed and the stat counted.
// - It slides in, and at the animation's end the weapon changes hands (object_hand_over) and the follow-up (the
//   same choice, + 2: 7795 / 7799 / 7803 / 7807, mode 0) plays.
// - Then the events 0x48.
// No Mercy: state_66_counter_b (0x800E9DA8).
// - The animations come from this record's counter_bits read once at entry (No Mercy: 12427 / 12431 by
//   counter bit 0x1000, + 8 x the opponent's move animation kind), and the follow-up is chosen again from them
//   (No Mercy: anim_id + 2).
// - stats_count takes (w, 1) (No Mercy (w, o, 1)); pair_scripted_place takes a third argument, 0; the event
//   mask is 0x48 (No Mercy 0).
void state_6F_counter_b(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    state_bounds(w, ctx->rec_a, nullptr, 0);
    u32 bits = w->counter_bits;  // s1, read before the step test
    s32 anim = 0;  // ? s2: the original leaves it as the caller's s2 when none of the bits below is set
    switch (w->state_step) {
    case 0:
        if (bits & (counter_bits::WeaponSwing20 | counter_bits::WeaponStrike41)) anim = 7793;
        if (bits & counter_bits::WeaponSwing21) anim = 7797;
        if (bits & (counter_bits::WeaponSwing23 | counter_bits::WeaponStrike42)) anim = 7801;
        if (bits & counter_bits::WeaponSwing24) anim = 7805;
        wrestler_set_anim(w, anim, 2);
        pair_scripted_place(w, ctx->rec_a, 0);
        stats_count(w, 1);
        w->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(w, nullptr);
        if (w->anim_frames_left > 0)
            return;
        object_hand_over(w, ctx->rec_a);
        if (bits & (counter_bits::WeaponSwing20 | counter_bits::WeaponStrike41)) anim = 7795;
        if (bits & counter_bits::WeaponSwing21) anim = 7799;
        if (bits & (counter_bits::WeaponSwing23 | counter_bits::WeaponStrike42)) anim = 7803;
        if (bits & counter_bits::WeaponSwing24) anim = 7807;
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
        return;
    case 2:
        move_event(ctx, 0x48);
        return;
    default:
        return;
    }
}

// N64 0x800F7950: state 0x70, the weapon taken.
// - Step 0: the animation by the taker's (rec_a) counter_bits (0x22000: 7792, 0x4000: 7796, 0x48000: 7800,
//   0x10000: 7804, the last match winning) after moving to the pelvis.
// - At its end the follow-up (7794 / 7798 / 7802 / 7806, mode 0).
// - Then the events 0x200.
// No Mercy: state_67_counter_b_taken (0x800E9EC8). The animations come from the taker's counter_bits (No Mercy:
// the taker's anim_id - 1, then this record's anim_id + 2); the event mask is 0x200 (No Mercy 0x248).
void state_70_counter_b_taken(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    state_bounds(w, ctx->rec_a, nullptr, 0);
    u32 taker_bits = ctx->rec_a->counter_bits;  // a1, read before the step test
    s32 anim = 0;  // ? s0: the original leaves it as the caller's s0 when none of the bits below is set
    switch (w->state_step) {
    case 0:
        if (taker_bits & (counter_bits::WeaponSwing20 | counter_bits::WeaponStrike41)) anim = 7792;
        if (taker_bits & counter_bits::WeaponSwing21) anim = 7796;
        if (taker_bits & (counter_bits::WeaponSwing23 | counter_bits::WeaponStrike42)) anim = 7800;
        if (taker_bits & counter_bits::WeaponSwing24) anim = 7804;
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, anim, 2);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        if (taker_bits & (counter_bits::WeaponSwing20 | counter_bits::WeaponStrike41)) anim = 7794;
        if (taker_bits & counter_bits::WeaponSwing21) anim = 7798;
        if (taker_bits & (counter_bits::WeaponSwing23 | counter_bits::WeaponStrike42)) anim = 7802;
        if (taker_bits & counter_bits::WeaponSwing24) anim = 7806;
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
        return;
    case 2:
        move_event(ctx, 0x200);
        return;
    default:
        return;
    }
}

// N64 0x8013591C: whether a countering wrestler's reversal is the strong one: chance_check by spirit
// from the table 0x80153B70 (s16 limit, s16 chance; -1 ends), 100 only counting in finisher mode
// (meter_flags 0x04).
// No Mercy: finisher_full_spirit_roll (0x8012253C). No difference found (the table is at 0x80153B70).
s32 finisher_full_spirit_roll(const Wrestler *w) {
    s32 spirit = w->spirit;
    if (spirit == 100 && !(w->meter_flags & meter_flags::FinisherMode))
        spirit = 99;
    for (u32 entry = 0x80153B70; mem_s16(entry) != -1; entry += 4) {
        if (!(mem_s16(entry) < spirit))
            return chance_check(mem_s16(entry + 2));
    }
    return 0;
}

// N64 0x800F7FA4: state 0x75: kept in bounds every frame; step 0 plays 6963, or, when the opponent
// (rec_a) has trait StyleShoot and grapple_flags 0x04, 6967 (this wrestler's trait StyleShoot too) or
// 6965; step 1 the events.
void state_75_grapple_deflect(WrestlerCtx *ctx) {
    keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        Wrestler *o = ctx->rec_a;
        s32 anim = 6963;
        if ((mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (o->grapple_flags & grapple_flags::Strong))
            anim = (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) ? 6967 : 6965;
        wrestler_set_anim(ctx->self, anim, 3);
        ctx->self->state_step++;
    } else if (w->state_step == 1) {
        move_event(ctx, 0);
    }
}
}  // namespace vpw2
