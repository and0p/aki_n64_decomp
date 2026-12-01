// vp_counter.cpp: see README.md. Ported by difference from src/nomercy/nm_counter.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F765C: state 0x6E, its strike countered: takes the counterer's move number; when the
// move's flag word (+0x1C) has 0x1000000 it goes to step 2 (flags8a 0x6000, sliding 4.0, events 512),
// else the counterer's paired animation (style 1), the scripted slide to it, events 6656 while the
// two move numbers still match, 512 once they differ.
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
        wrestler_set_anim(w, anim_style(o, 1), 2);
        pair_scripted_place(w, o, 0);
        w->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(w, nullptr);
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, w->move_num == o->move_num ? 6656 : 512);
        return;
    case 2:
        w->flags8a |= 0x6000;
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x800F7AA0: state 0x71, the roll dodging a dive: flags5c bit 0 every frame; step 0 plays 6969
// (mode 3), step 1 keeps in bounds and runs the move events (0).
// No Mercy: state_68_dive_dodge (0x800E9F90). No difference found (the flag set is flags5c 0x01 here,
// No Mercy's flags80 0x01).
void state_71_dive_dodge(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->flags5c |= 1;
    if (w->state_step == 0) {
        wrestler_set_anim(w, 6969, 3);
        w->state_step++;
    } else if (w->state_step == 1) {
        keep_in_bounds_self(w, 1.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
    }
}

// N64 0x800F7B2C: state 0x72, holding a caught kick (6970, played through the slide into place). Once
// in place: a full-spirit roll sets state_flags 0x10 and the strong move 185 follows; otherwise
// count_timer 90 (30 when the held one's flags_ee has 0x04) for A (183) or B (184), which set
// state_flags 0x02; the timer running out sets 0x04. Then the own animation (style 0), events 0x2480.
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
            w->count_timer = (o->flags_ee & 4) ? 30 : 90;
        w->state_step++;
        return;
    case 2:
        if (w->state_flags & 0x10) {
            w->state_flags |= 2;
            wrestler_start_move(w, w->slot, 185);
            w->state_step++;
            return;
        }
        if (ctx->pressed & 0xC000) {
            w->state_flags |= 2;
            wrestler_start_move(w, w->slot, (ctx->pressed & 0x8000) ? 183 : 184);
            w->state_step++;
            return;
        }
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer < 0)
            w->state_flags |= 4;
        return;
    case 3:
        wrestler_set_anim(w, anim_style(w, 0), 2);
        w->state_step++;
        return;
    case 4:
        move_event(ctx, 0x2480);
        return;
    default:
        return;
    }
}

// N64 0x800F7CF4: state 0x73, its kick caught (6971, through the slide into place). When the holder
// has picked A or B (state_flags 0x02, not the strong roll 0x10), holding that same button alone breaks
// out (state_flags 0x08); that or the holder's time running out (0x04) reverses the pair: move 182,
// this one to 0x72 and the holder to 0x73, both at step 3. Otherwise the holder's animation (style 1),
// events 0x1A00.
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
        u16 sf = o->state_flags;
        if (sf & 2) {
            u16 b = ctx->buttons & 0xC000;
            if (!(sf & 0x10) && b != 0 && b != 0xC000) {
                if ((ctx->buttons & 0x8000) && o->move_num == 183)
                    w->state_flags |= 8;
                if ((ctx->buttons & 0x4000) && o->move_num == 184)
                    w->state_flags |= 8;
            }
            if (!(w->state_flags & 8)) {
                w->state_step++;
                return;
            }
        }
        if ((o->state_flags & 4) || (w->state_flags & 8)) {
            wrestler_start_move(w, w->slot, 182);
            func_800F9090(w, 114, o, 115);  // pair states: this one 0x72 (catch holder), the other 0x73 (catch held)
            w->state_step = 3;
            o->state_step = 3;
        }
        return;
    }
    case 3:
        wrestler_set_anim(w, anim_style(o, 1), 2);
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

// N64 0x800F8458: state 0x91, catching a flyer off the corner `dir` (copied from the flyer): move 141,
// or 142 (flags78 0x80) when the flyer's facing is 1024 or more off the corner's facing
// (0x80153C40); the own animation (style 0), the catch counted in the stats (kind 0), the scripted
// slide (no partner), events 0x2400.
// No Mercy: state_88_catch_flyer (0x800EA8FC). stats_count takes the wrestler and the kind only (No
// Mercy also passes the opponent); pair_scripted_place takes a third argument, 0.
void state_91_catch_flyer(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (w->state_step == 0) {
        w->dir = o->dir;
        s32 m = 141;
        if (abs_i(func_8013F67C(o->facing, mem_s32(0x80153C40 + 4 * (s32)w->dir))) >= 1024) {  // angle_diff; the corners' facings
            m = 142;
            w->flags78 |= 0x80;
        }
        wrestler_start_move(w, ctx->slot, m);
        wrestler_set_anim(w, anim_style(w, 0), 2);
        stats_count(w, 0);
        pair_scripted_place(w, nullptr, 0);
        w->state_step++;
    } else if (w->state_step != 1) {
        return;
    }
    pair_slide_step(w, nullptr);
    move_event(ctx, 0x2400);
}

// N64 0x800F8560: state 0x92, caught flying: the catcher's animation (style 1), mode 3 and no slide
// when the catcher's flags78 has 0x8000000 (a catch where it stands), else mode 2 sliding in;
// events 0x1A00.
// No Mercy: state_89_caught_flying (0x800EAA08). No difference found (pair_scripted_place takes a
// third argument, 0).
void state_92_caught_flying(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (w->state_step == 0) {
        if (o->flags78 & 0x8000000) {
            wrestler_set_anim(w, anim_style(o, 1), 3);
        } else {
            wrestler_set_anim(w, anim_style(o, 1), 2);
            pair_scripted_place(w, o, 0);
        }
        w->state_step++;
    } else if (w->state_step == 1) {
        if (!(o->flags78 & 0x8000000))
            pair_slide_step(w, nullptr);
        move_event(ctx, 0x1A00);
    }
}

// N64 0x80150D3C: w takes the object `from` holds: the object index (+0x2FC), w's slot written into
// the object's record (64 bytes each, the word at 0x8016BF18 + 64 * index), and the held bits 0-1
// of flags_ef moved from `from` to w.
// No Mercy: object_hand_over (0x801426CC). Only one word of the object record is written (No Mercy
// writes holder and owner, +8 and +0xC of a 180-byte record); flags_ef bits 0-1 are OR'ed into w's
// and cleared in from's, where No Mercy copies the whole byte and zeroes from's.
void object_hand_over(Wrestler *w, Wrestler *from) {
    s32 obj = wf<s32>(from, 0x2FC);  // the held object (No Mercy's held_obj)
    s16 slot = w->slot;
    wf<s32>(w, 0x2FC) = obj;
    // ? the object's holder, by No Mercy's code: which record base and field 0x8016BF18 is is unknown
    mem_w32(0x8016BF18 + ((u32)obj << 6), (u32)(s32)slot);
    w->flags_ef = (u8)(w->flags_ef | (from->flags_ef & 3));
    from->flags_ef = (u8)(from->flags_ef & 0xFC);
}

// N64 0x800F746C: state 0x6D, countering a strike with a timed R: by counter_bits (0x2..0x200 give 187..203 from
// slot_a, the highest bit winning), else from slot 0x01 183 or 184 at random, else 180 or the strong 181
// (finisher_full_spirit_roll). Moves with record flag 0x1000000 (+0x1C) slide on the spot; the others run the
// paired move step. Events 0x2480.
// No Mercy: state_64_counter_strike (0x800E9A54). The move record's flag word is at +0x1C (No Mercy +0x20);
// state_move_step's second argument is 110 (No Mercy 101).
void state_6D_counter_strike(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        u32 c = w->counter_bits;
        s32 slot, m = 0;  // ? m is a2, left unset in the original when no bit matches (it cannot: c & 0x3FE != 0)
        if (c & 0x3FE) {
            slot = ctx->slot_a;
            if (c & 0x2) m = 187;
            if (c & 0x4) m = 189;
            if (c & 0x8) m = 191;
            if (c & 0x10) m = 193;
            if (c & 0x20) m = 195;
            if (c & 0x40) m = 197;
            if (c & 0x80) m = 199;
            if (c & 0x100) m = 201;
            if (w->counter_bits & 0x200) m = 203;  // re-read from the record
        } else {
            slot = ctx->slot;
            if (c & 1)
                m = rand_pool_next() % 2 + 183;
            else
                m = (finisher_full_spirit_roll(w) != 0) ? 0xB5 : 0xB4;
        }
        wrestler_start_move(w, slot, m);
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, anim_style(w, 0), 2);
        w->state_step++;
        return;
    }
    case 1:
        if (mem_u32(w->move + 0x1C) & 0x1000000) {
            wrestler_slide(w, 4.0f);
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        } else {
            state_move_step(ctx, 110, 3, 2);
            state_bounds(w, ctx->rec_a, nullptr, 0);
        }
        move_event(ctx, 0x2480);
        return;
    default:
        return;
    }
}

// N64 0x800F77C0: state 0x6F, taking a weapon off a swing: the animation by counter_bits (0x22000: 7793,
// 0x4000: 7797, 0x48000: 7801, 0x10000: 7805, the last match winning), the pair placed and the stat counted; at
// the slide's and animation's end the weapon changes hands (object_hand_over) and the follow-up (the same choice,
// + 2: 7795 / 7799 / 7803 / 7807, mode 0) plays; then the events 0x48.
// No Mercy: state_66_counter_b (0x800E9DA8). The animations come from this record's counter_bits read once at
// entry (No Mercy: 12427 / 12431 by counter bit 0x1000, + 8 x the opponent's move animation kind), and the
// follow-up is chosen again from them (No Mercy: anim_id + 2); stats_count takes (w, 1) (No Mercy (w, o, 1));
// pair_scripted_place takes a third argument, 0; the event mask is 0x48 (No Mercy 0).
void state_6F_counter_b(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    state_bounds(w, ctx->rec_a, nullptr, 0);
    u32 c = w->counter_bits;  // s1, read before the step test
    s32 anim = 0;  // ? s2: the original leaves it as the caller's s2 when none of the bits below is set
    switch (w->state_step) {
    case 0:
        if (c & 0x22000) anim = 7793;
        if (c & 0x4000) anim = 7797;
        if (c & 0x48000) anim = 7801;
        if (c & 0x10000) anim = 7805;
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
        if (c & 0x22000) anim = 7795;
        if (c & 0x4000) anim = 7799;
        if (c & 0x48000) anim = 7803;
        if (c & 0x10000) anim = 7807;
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

// N64 0x800F7950: state 0x70, the weapon taken: the animation by the taker's (rec_a) counter_bits (0x22000: 7792,
// 0x4000: 7796, 0x48000: 7800, 0x10000: 7804, the last match winning) after moving to the pelvis; at its end the
// follow-up (7794 / 7798 / 7802 / 7806, mode 0); then the events 0x200.
// No Mercy: state_67_counter_b_taken (0x800E9EC8). The animations come from the taker's counter_bits (No Mercy:
// the taker's anim_id - 1, then this record's anim_id + 2); the event mask is 0x200 (No Mercy 0x248).
void state_70_counter_b_taken(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    state_bounds(w, ctx->rec_a, nullptr, 0);
    u32 c = ctx->rec_a->counter_bits;  // a1, read before the step test
    s32 anim = 0;  // ? s0: the original leaves it as the caller's s0 when none of the bits below is set
    switch (w->state_step) {
    case 0:
        if (c & 0x22000) anim = 7792;
        if (c & 0x4000) anim = 7796;
        if (c & 0x48000) anim = 7800;
        if (c & 0x10000) anim = 7804;
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, anim, 2);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        if (c & 0x22000) anim = 7794;
        if (c & 0x4000) anim = 7798;
        if (c & 0x48000) anim = 7802;
        if (c & 0x10000) anim = 7806;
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
// (flags_ee 0x04).
// No Mercy: finisher_full_spirit_roll (0x8012253C). No difference found (the table is at 0x80153B70).
s32 finisher_full_spirit_roll(const Wrestler *w) {
    s32 s = w->spirit;
    if (s == 100 && !(w->flags_ee & 4))
        s = 99;
    for (u32 p = 0x80153B70; mem_s16(p) != -1; p += 4) {
        if (!(mem_s16(p) < s))
            return chance_check(mem_s16(p + 2));
    }
    return 0;
}

}  // namespace vpw2
