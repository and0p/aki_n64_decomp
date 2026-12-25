// wt_hold.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_hold.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800ACEF4: handler of state 0x36 (in a hold, defender): calls its body.
// Revenge: state_3D_ground_hold_defender (0x800A2E14). No difference found.
void state_36_ground_hold_defender() {
    state_36_ground_hold_defender_body();
}

// N64 0x800D2338: the held wrestler in a hold (the body of state 0x36; the holder is g_cur_opponent).
// - Step 0: flags_hi 0x800 (in a hold); hud_count_show_n(4) for a hold that can submit (holder move 0x100) with
//   the defender legal in the ring (flags_lo 0x4); the holder's part 1 animation (mode 1); the damage clock
//   (0x800F1C00[slot]) 0; escape = escape_time(w, holder, 3); mash_count reset;
//   move_stat_count(w, 0, 30); step 1.
// - Step 1: flags_hi 0x800; recover_tick; with g_cur_far set, escape 1 (and flags_hi 0x1000 in the ring when it
//   was 0 or below); escape below 0 gives the holder's 0x02 (escaped) unless 0x21F is set. Below 5 escape with no
//   0x31F on the holder: the give-up test (rule 0x10, in the ring, spirit under 91, holder move 0x100, singles or
//   both flags_lo 0x2, the targeted region's condition at 0 or below, flags_hi 0x1000, not out) gives flags_lo
//   0x20 and the holder's 0x08; else the torn mask (trait 0x1000000, holder move 0x8000, once per hold,
//   chance_roll(14)) gives flags_hi 0x8000 and the holder's 0x200. With debug flag 1 and Z held, the give-up
//   skips the spirit / region / 0x1000 tests and the torn mask skips the region test and the chance.
// - The damage clock: every 31 frames apply_damage(holder, holder, w); at the first, with rule 0x08, the
//   once-only chance_roll(7) give-up.
// - A / B / L / R pressed in the ring: ground_hold_crawl (not for holder move 0x400000).
// - The rope break (not for holder move 0x800000): keep_in_bounds_pair at 4.0, rule 0x02, not on the floor
//   (flags_lo 0x10), holder move 0x200: the holder's 0x04, move_use_count, hud_rope_break_message.
// - Once the holder's 0x20 (the hold is ending) is set: hud_cue_stub, flags_hi 0x1000 for an escape in the ring,
//   the end animation (holder's part 7 for 0x10, 5 for 0x208, else 3, mode 0), the torn mask's spirit 100,
//   torn_mask_apply and blood_apply when bleeding; step 2.
// - Step 2: pair_follow; at the animation's end anim_end_apply, then wrestler_settle_pose
//   (on the floor, holder move 0x04, or out once the winner is decided) or flags_hi 0x80000 and state 0x27;
//   move_aftermath_check(holder, w, 2) unless out (flags_lo 0x100) without 0x200.
// Revenge: state_3D_ground_hold_defender_body (0x800CC158). What differs, besides the bits:
// - hud_count_show_n and hud_cue_stub (Revenge's hud_count_reset) are empty here; a move_stat_count(w, 0, 30) at
//   step 0.
// - The debug Z branch; the both-legal test (flags_lo 0x2) applies only in match type 0x200 (Revenge: always); a
//   give-up sets flags_lo 0x20 at once (Revenge: from an animation event in step 2).
// - The torn mask is tried only when the give-up's rule / ring / spirit / move tests fail (Revenge tries both), with
//   chance_roll(14) (Revenge 13); its spirit 100 / torn_mask_apply / blood_apply happen at once when the hold ends
//   (Revenge: at frame 40 of step 2).
// - The rope break has no move_stat_count(w, 86), and its message needs no legal test (Revenge: both Legal).
// - Step 2 has no event scan; being out leads to wrestler_settle_pose only once the match is decided (Revenge: always).
void state_36_ground_hold_defender_body() {
    // The original re-reads g_cur_wrestler2 / g_cur_opponent2 (0x800F1670 / 0x800F1674) at each use; no callee
    // here changes them.
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    switch (w->state_step) {
    case 0: {
        w->flags_hi |= flags_hi::InHold;  // in a hold (the 64-bit OR leaves flags_lo as is)
        // flags_hi & 0 / flags_lo & 0x4: the 64-bit flag pair tested as two words
        // a hold that can submit, defender in the ring
        if ((o->move & move_flags::Submission) && (w->flags_lo & flags_lo::InRing))
            hud_count_show_n(4);
        wrestler_set_anim(w, move_anim_id(o, 1), 1);
        // s16 per slot at 0x800F1C00: the hold's damage clock; the slot is not checked
        mem_w16(0x800F1C00 + 2 * (s32)g_cur_slot, 0);
        w->escape = escape_time(w, o, 3);
        mash_count(w, 0, 0);
        move_stat_count(w, nullptr, 30);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        w->flags_hi |= flags_hi::InHold;  // in a hold
        recover_tick(w, g_cur_pressed);
        if (g_cur_far != 0) {  // the stick pushed (or the AI's)
            if (!(w->escape > 0) && (w->flags_lo & flags_lo::InRing))
                w->flags_hi |= flags_hi::GiveUpArmed;  // his count ran out in the ring, stick pushed (arms the give-up)
            w->escape = 1;
        }
        if (w->escape < 0) {
            if (!(o->state_flags & state_flags::HoldOutcome))
                o->state_flags |= state_flags::Escaped;  // escaped
        }
        if (w->escape < 5 && !(o->state_flags & (state_flags::HoldOutcome | state_flags::StickPushed))) {
            if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (g_cur_buttons & btn::Z)) {  // debug: Z held
                if ((mem_u16(A_MATCH_RULES) & match_rules::Submission) && (w->flags_lo & flags_lo::InRing) &&
                    (o->move & move_flags::Submission)) {  // submissions
                    if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag) ||
                        ((w->flags_lo & flags_lo::Legal) && (o->flags_lo & flags_lo::Legal))) {
                        if (!(w->flags_lo & flags_lo::Out)) {  // not out
                            w->flags_lo |= flags_lo::Submitted;  // gave up
                            o->state_flags |= state_flags::Defeated;
                        }
                    }
                } else if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x1000000) && (o->move & move_flags::MayTearMask) &&
                           // header traits
                           !(w->flags_hi & flags_hi::MaskTorn) && !(w->state_flags & 0x400)) {
                    w->state_flags |= 0x400;  // torn mask tested
                    w->flags_hi |= flags_hi::MaskTorn;    // the mask is torn
                    o->state_flags |= state_flags::MaskTorn;
                }
            } else if ((mem_u16(A_MATCH_RULES) & match_rules::Submission) && (w->flags_lo & flags_lo::InRing) &&
                       w->spirit < 91 && (o->move & move_flags::Submission)) {  // submissions
                if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag) ||
                    ((w->flags_lo & flags_lo::Legal) && (o->flags_lo & flags_lo::Legal))) {
                    s8 region = (s8)o->move_params[0xA];  // lb holder +0x382: the targeted region
                    // The original reads the byte at w + 0x33C + region with no check.
                    if ((u32)region >= 5)
                        WT_UNDECOMPILED("state_36_ground_hold_defender_body: region index out of range");
                    if (!(w->region[(s32)region] > 0) && (w->flags_hi & flags_hi::GiveUpArmed) &&
                        !(w->flags_lo & flags_lo::Out)) {
                        w->flags_lo |= flags_lo::Submitted;  // gave up
                        o->state_flags |= state_flags::Defeated;
                    }
                }
            } else if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x1000000) && (o->move & move_flags::MayTearMask) &&
                       // header traits
                       !(w->flags_hi & flags_hi::MaskTorn) && !(w->state_flags & 0x400)) {
                s8 region = (s8)o->move_params[0xA];
                if ((u32)region >= 5)  // unchecked in the original
                    WT_UNDECOMPILED("state_36_ground_hold_defender_body: region index out of range");
                if (!(w->region[(s32)region] > 0)) {
                    w->state_flags |= 0x400;  // torn mask tested
                    if (chance_roll(w, nullptr, 14)) {
                        w->flags_hi |= flags_hi::MaskTorn;  // the mask is torn
                        o->state_flags |= state_flags::MaskTorn;
                    }
                }
            }
        }
        u32 damage_clock = 0x800F1C00 + 2 * (s32)g_cur_slot;  // the slot is not checked
        mem_w16(damage_clock, (u16)(mem_s16(damage_clock) + 1));
        if (!(mem_s16(0x800F1C00 + 2 * (s32)g_cur_slot) < 31)) {
            apply_damage(o, o, w);
            mem_w16(0x800F1C00 + 2 * (s32)g_cur_slot, 0);
            if (!(o->state_flags & (state_flags::HoldOutcome | state_flags::StickPushed)) && !(w->state_flags & 0x80)) {
                w->state_flags |= 0x80;  // the first damage has been dealt
                if ((mem_u16(A_MATCH_RULES) & match_rules::Knockout) && (o->move & move_flags::Submission) &&
                    (w->flags_lo & flags_lo::InRing) && w->spirit < 91 && chance_roll(w, nullptr, 7) &&
                    !(w->flags_lo & flags_lo::Out)) {
                    w->flags_lo |= flags_lo::Submitted;  // gave up
                    o->state_flags |= state_flags::Defeated;
                }
            }
        }
        if ((w->flags_lo & flags_lo::InRing) && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R)) &&
            !(o->move & move_flags::NoCrawl))
            ground_hold_crawl(w, o, g_cur_buttons);
        if (!(o->move & move_flags::NoHoldBounds) && keep_in_bounds_pair(w, o, 4.0f, 0xFFFFC) &&
            !(o->state_flags & state_flags::HoldOutcome) && (mem_u16(A_MATCH_RULES) & match_rules::RopeBreak) &&
            !(w->flags_lo & flags_lo::OnFloor) && (o->move & move_flags::RopeBreakAllowed)) {  // rope breaks
            o->state_flags |= state_flags::RopeBreak;  // broken at the ropes
            move_use_count(w);
            hud_rope_break_message();
        }
        if (!(o->state_flags & state_flags::Ending))  // the hold is not ending
            return;
        if ((o->move & move_flags::Submission) && (w->flags_lo & flags_lo::InRing))
            hud_cue_stub();
        if ((w->flags_lo & flags_lo::InRing) && (o->state_flags & state_flags::Escaped))
            w->flags_hi |= flags_hi::GiveUpArmed;  // escaped a hold in the ring
        s16 part;
        if (o->state_flags & state_flags::BrokenUp)
            part = 7;
        else if (o->state_flags & (state_flags::Defeated | state_flags::MaskTorn))
            part = 5;
        else
            part = 3;
        wrestler_set_anim(w, move_anim_id(o, part), 0);
        if (o->state_flags & state_flags::MaskTorn) {  // the mask was torn
            w->spirit = 100;
            torn_mask_apply(g_cur_slot);
            if (w->flags_lo & flags_lo::Bled)  // bleeding
                blood_apply(g_cur_slot);
        }
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 2: {
        pair_follow(w, o, nullptr, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        // The original reuses the flags_lo word it loaded for the 0x10 test in the 0x100 test.
        if ((w->flags_lo & flags_lo::OnFloor) || (o->move & move_flags::DefenderStaysDown) ||
            ((mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver) && (w->flags_lo & flags_lo::Out))) {
            wrestler_settle_pose(w);
        } else {
            w->flags_hi |= flags_hi::SettleGetUp;
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        if (!(w->flags_lo & flags_lo::Out) || (w->flags_lo & flags_lo::OutSettled))
            move_aftermath_check(o, w, 2);
        return;
    }
    default:
        return;
    }
}

// N64 0x800ACECC: handler of state 0x35 (hold, attacker): calls its body.
// Revenge: state_3C_ground_hold_attacker (0x800A2DF8). No difference found (the body is
// 0x800D1DF0 here, state_3C_ground_hold_attacker_body 0x800CBE28 in Revenge).
void state_35_ground_hold_attacker() {
    state_35_ground_hold_attacker_body();
}

// N64 0x800B21D0: resets the referee's count for one slot: count 0, counted slot -1, hides the count
// display, and sets that slot's pin clock to 0:00.
// Revenge: pin_counts_reset (0x800B8D04). World Tour's takes the slot and resets only its clock (Revenge takes
// none and resets all four).
void pin_counts_reset(s8 slot) {
    mem_w8(A_PIN_SHOWN, 0);
    mem_w8(A_PIN_SLOT, (u8)-1);
    hud_count_hide();
    clock_set(A_PIN_COUNTS + 6u * (u32)(s32)slot, 0, 0);  // MatchClock (6 bytes) per slot; slot not checked
}

// N64 0x800D1DF0: the ground hold (state 0x35): holds the opponent until an outcome, then the end
// animation; after it spirit, and the settle by pose or state 0x27.
// Revenge: state_3C_ground_hold_attacker_body (0x800CBE28). What differs:
// - flags_hi 0x800 (Revenge 0x2000).
// - Move 190 + followup_190 with wrestler_start_move / move_anim_id (Revenge 239 +, wrestler_start_move /
//   move_anim_id).
// - state_flags 0x100 follows g_cur_far (0x800F16B1; Revenge's byte 0x800FAF78).
// - The bounds are skipped by move 0x800000 (Revenge 0x400000).
// - The opponent out (flags_lo 0x100 without 0x200) sets state_flags 0x08 and the debug Z sets 0x10 (Revenge
//   has neither, and its 0x08 clears 0x10 instead).
// - With no outcome (0x21E) the match decided or R pressed each set 0x01; the animation's end is skipped only
//   by 0x10 (Revenge: 0x10 without 0x08); "from the cover" is state 0x31.
// - Step 2 clears flags_lo 0x4000000 before pair_slot and uses wrestler_settle_pose (Revenge
//   wrestler_settle_pose).
// - Step 0: flags_hi 0x800; move 190 + followup_190, its animation 0 (mode 1), step 1.
// - Step 1: flags_hi 0x800; the stick bit, bounds, the outcome bits; once the animation is over (or 0x10)
//   and any of 0x21F: state_flags 0x20, offset 6 (0x10), 4 (0x208) or 2; the animation + offset (state 0x31)
//   or the move animation `offset` (mode 0), step 2.
// - Step 2: follows the opponent; at the end unpair, the frame, spirit + 3 when the effective health is
//   below 49, then wrestler_settle_pose (move 0x02) or state 0x27.
void state_35_ground_hold_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        w->flags_hi |= flags_hi::InHold;  // (64-bit or: hi 0x800, lo 0)
        // move_slot (+0x370) and followup_190 (move_params[0x1B], +0x393) are read with lb.
        wrestler_start_move(g_cur_wrestler, g_cur_wrestler->move_slot,
                          (s16)((s8)g_cur_wrestler->move_params[0x1B] + 190));
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1: {
        w->flags_hi |= flags_hi::InHold;  // (64-bit or: hi 0x800, lo 0)
        if (g_cur_far != 0)  // the stick pushed
            g_cur_wrestler->state_flags |= state_flags::StickPushed;
        else
            g_cur_wrestler->state_flags &= (u16)~state_flags::StickPushed;
        if (!(g_cur_wrestler->move & move_flags::NoHoldBounds))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        // The flag pair is tested as 64-bit masks; their flags_hi halves are 0.
        // the opponent out
        if ((g_cur_opponent->flags_lo & flags_lo::Out) && !(g_cur_opponent->flags_lo & flags_lo::OutSettled))
            g_cur_wrestler->state_flags |= state_flags::Defeated;
        if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (g_cur_pressed & btn::Z))  // debug: Z ends the hold
            g_cur_wrestler->state_flags |= state_flags::BrokenUp;
        // no outcome yet
        if (!(g_cur_wrestler->state_flags & (state_flags::Escaped | state_flags::RopeBreak | state_flags::Defeated |
                                             state_flags::BrokenUp | state_flags::MaskTorn))) {
            if (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)  // winner decided
                g_cur_wrestler->state_flags |= state_flags::LetGo;
            if (g_cur_pressed & btn::R)  // let go
                g_cur_wrestler->state_flags |= state_flags::LetGo;
        }
        if (g_cur_wrestler->anim_frames_left > 0 && !(g_cur_wrestler->state_flags & state_flags::BrokenUp))
            return;
        if (!(g_cur_wrestler->state_flags & state_flags::HoldOutcome))
            return;
        g_cur_wrestler->state_flags |= state_flags::Ending;
        s16 anim;
        if (g_cur_wrestler->state_flags & state_flags::BrokenUp)
            anim = 6;
        else if (g_cur_wrestler->state_flags & (state_flags::Defeated | state_flags::MaskTorn))
            anim = 4;
        else
            anim = 2;
        if (g_cur_wrestler->state == state::PinAttacker)  // 0x31 (as Revenge's test of its pin state)
            anim = (s16)(g_cur_wrestler->anim_id + anim);
        else
            anim = move_anim_id(g_cur_wrestler, anim);
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 2:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // (the asm also ands flags_hi with -1)
        g_cur_wrestler->pair_slot = -1;
        anim_end_apply(g_cur_wrestler);
        if (wrestler_health_eff(g_cur_wrestler) < 49)
            wrestler_add_spirit(g_cur_wrestler, 3);
        if (g_cur_wrestler->move & move_flags::AttackerStaysDown)
            wrestler_settle_pose(g_cur_wrestler);
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800D31C0: one frame of a hold's turn: `w` and `o` (the two in the hold) are pushed together toward
// the side w is nearest, and with d-pad right / left both turn about o. The speed is weighted by the two
// wrestlers' header byte 0x0F (strength?): ratio = max(1, w's - o's + 1) / 2 + 1; the push is ratio * 0.8,
// the turn ratio * 9 (1/4096 turns).
// - Side by the larger of |pos.x| and |pos.z| (x wins ties): x < 0 side 3, else 1; z < 0 side 2, else 0.
//   Side 0: +z, 1: +x, 2: -z, 3: -x.
// - Both wrestlers translated by the push.
// - Turn: + with d-pad right (0x100), - with d-pad left (0x200, wins). When turning: both facings + turn,
//   w's x / z put at its offset from o turned by the angle.
// Revenge: ground_hold_crawl (0x800CCC64).
void ground_hold_crawl(Wrestler *w, Wrestler *o, u16 held) {
    // The header byte +0x0F of each wrestler's attrs record (lb).
    f32 ratio = (f32)((s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, crawl_weight)) - (s32)mem_s8(o->attrs + offsetof(WrestlerAttrs, crawl_weight)) + 1);  // sp+52
    if ((f64)ratio <= 1.0)
        ratio = 1.0f;
    ratio = (f32)((f64)ratio / 2.0 + 1.0);
    f32 speed = (f32)((f64)ratio * 0.8);  // f64 0.8 at 0x800E8D38; sp+56
    // cvt.w.s with the rounding mode set to toward zero, as a C cast.
    s32 turn_full = (s32)(ratio * 9.0f);  // sp+60
    s16 side;                             // sp+70
    f32 abs_x = absf(w->pos.x);
    if (absf(w->pos.z) <= abs_x) {
        if (w->pos.x < 0.0f)
            side = 3;
        else
            side = 1;
    } else {
        if (w->pos.z < 0.0f)
            side = 2;
        else
            side = 0;
    }
    // sp+72: the push (x, y, z), then vec_xz_dist_angle's 16-byte record {dx, distance, dz, angle} and the
    // turned point. ? y (sp+76) is never set before wrestler_translate, which reads only x and z.
    struct {
        Vec3 v;
        s32 angle;  // sp+84
    } step;
    step.v.z = 0.0f;
    step.v.x = 0.0f;
    switch (side) {
    case 0: step.v.z = speed; break;
    case 1: step.v.x = speed; break;
    case 2: step.v.z = -speed; break;
    case 3: step.v.x = -speed; break;
    }
    wrestler_translate(w, &step.v);
    wrestler_translate(o, &step.v);
    s32 turn = 0;  // sp+64
    if (held & btn::DRight)  // d-pad right
        turn = turn_full;
    if (held & btn::DLeft)  // d-pad left
        turn = -turn_full;
    if (turn != 0) {
        w->facing = angle_add(w->facing, turn);
        o->facing = angle_add(o->facing, turn);
        // w's offset from o (radius 0: only the record is wanted; the result is not used).
        xz_within(&o->pos, &w->pos, 0.0f, &step);
        point_at_offset(&o->pos, &step.v, turn, &step.v);
        w->pos.x = step.v.x;
        w->pos.z = step.v.z;
    }
}
}  // namespace wt
