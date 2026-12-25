// rv_hold.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hold.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800B8D04: resets the referee's count: 0x800EB46E = 0, the byte at A_PIN_SLOT = -1, hides the count display,
// and sets the four clocks at 0x800FAF60 (6 bytes each) to 0:00.
// No Mercy: hud_bell_message_set (0x800E1454). Not the same function: that one is a count display call for kind 9.
void pin_counts_reset() {
    mem_w8(A_PIN_SHOWN, 0);   // the pin count last shown (0-3)
    mem_w8(A_PIN_SLOT, 0xFF);  // sb -1
    hud_count_hide();
    for (s16 i = 0; i < 4; i++)
        clock_set(A_PIN_COUNTS + 6u * (u32)(s32)i, 0, 0);
}

// N64 0x800CCC64: the held wrestler crawls for the ropes in a ground hold.
// No Mercy: ground_hold_crawl (0x80137B6C).
// - No in-ring test on the holder.
// - The swing takes the holder-to-held record from point_in_reach (dx, distance, dz), turns it with
//   point_at_offset in place (its y is the distance) and writes only the held wrestler's pos x / z (no
//   wrestler_translate, y kept).
// The steps:
// - Both move 2.5 toward the nearest ring side (by the larger of |x| and |z| of the held wrestler's position, x on
//   a tie, toward its sign).
// - D-pad right / left (0x100 / 0x200) turn both by +11 / -11 and swing the held wrestler round the holder.
void ground_hold_crawl(Wrestler *held, Wrestler *holder, u16 buttons) {
    f32 abs_x = absf(held->pos.x);
    f32 abs_z = absf(held->pos.z);
    s32 side;
    if (abs_z <= abs_x)
        side = (held->pos.x < 0.0f) ? ring_side::Left : ring_side::Right;
    else
        side = (held->pos.z < 0.0f) ? ring_side::Near : ring_side::Far;
    Vec3 delta;  // sp+16; y is not set by the original (wrestler_translate reads only x and z)
    delta.x = 0.0f;
    delta.y = 0.0f;
    delta.z = 0.0f;
    switch (side) {
    case ring_side::Far: delta.z = 2.5f; break;
    case ring_side::Right: delta.x = 2.5f; break;
    case ring_side::Near: delta.z = -2.5f; break;
    case ring_side::Left: delta.x = -2.5f; break;
    }
    wrestler_translate(held, &delta);
    wrestler_translate(holder, &delta);
    s32 turn = (buttons & btn::DRight) ? 11 : 0;
    if (buttons & btn::DLeft)
        turn = -11;
    if (turn == 0)
        return;
    held->facing = angle_add(held->facing, turn);
    holder->facing = angle_add(holder->facing, turn);
    struct {
        Vec3 offset;  // dx, distance, dz
        s32 angle;
    } reach;          // sp+16, reusing delta's stack slot
    point_in_reach(&holder->pos, &held->pos, 0.0f, &reach);
    point_at_offset(&holder->pos, &reach.offset, turn, &reach.offset);  // offset and out are the same record
    held->pos.x = reach.offset.x;
    held->pos.z = reach.offset.z;
}

// N64 0x800A2DF8: handler of state 0x3C (ground hold, attacker): calls its body.
// No Mercy: state_48_hold (0x80137044). Revenge's handler is only a call to state_3C_ground_hold_attacker_body
// (0x800CBE28), which holds the code No Mercy's handler pairs with.
void state_3C_ground_hold_attacker() {
    state_3C_ground_hold_attacker_body();
}

// N64 0x800A2E14: handler of state 0x3D (ground hold, defender): calls its body.
// No Mercy: state_49_held (0x80137364). Revenge's handler is only a call to state_3D_ground_hold_defender_body
// (0x800CC158), which holds the code No Mercy's handler pairs with.
void state_3D_ground_hold_defender() {
    state_3D_ground_hold_defender_body();
}

// N64 0x800CC158: the held wrestler in a hold (the body of state 0x3D; the holder is g_cur_opponent).
// No Mercy: state_49_held (0x80137364). Same three steps, with Revenge's bits:
// - The 31-frame damage clock is an s16 table at 0x800EB5B8 by slot; damage is apply_damage(holder, holder, held).
// - The give-up test reads the condition byte at +0x34C indexed by the holder's move_params[0xA] (<= 0), and needs
//   flags_hi 0x8000 (set by the input byte) for the counted fall.
// - The torn mask: a chance_roll(13) test (holder move 0x4000) sets flags_hi 0x40000 and the holder's 0x200, and at the
//   hold's frame 40 that gives spirit 100 and torn_mask_apply / blood_apply.
// - A once-only chance_roll(7) give-up after the first damage.
// - No rope-break distance test (keep_in_bounds_pair plus rule 0x20000 / move 0x100 makes the break,
//   move_stat_count(w, 86)).
// - The end animation is move_anim_id(holder, 7 / 5 / 3).
// - Step 2 is pair_follow plus a scan of the holder animation's eight event bytes for this frame with kind 2
//   (flags_lo 0x1000), and ends in state 0x2B or wrestler_settle_pose.
// The steps:
// - Step 0: flags_hi 0x4000; the holder's animation 1 (mode 1); the damage clock 0; escape = escape_time(w,
//   holder, 3); mash_count reset; for a holder move with 0x80 (submission?), under rule 0x1000000 or flags_lo 0x40,
//   with flags_lo 0x200 on both, hud_count_show_n(4).
// - Step 1: flags_hi 0x4000; recover_tick; with the input byte (0x800FAF78) set, escape 1 (and flags_hi 0x8000 under
//   rule 0x1000000 / flags_lo 0x40 when it was 0 or below); escape below 0 gives the holder's 0x02 (escaped) unless
//   an outcome bit (0x21F) is set; then the give-up tests below 5 escape; the damage clock every 31 frames; A / B / L /
//   R (0xC030) under flags_lo 0x40 crawl (not for holder move 0x200000); the bounds (not for move 0x400000); once the
//   holder's 0x20 is set, the count HUD reset, flags_hi 0x8000 for an escape, the end animation, step 2.
// - Step 2: pair_follow; the event scan; spirit 100 at frame 40 after the 0x200 test; at the end
//   anim_end_apply, then wrestler_settle_pose (flags_lo 0x100, holder move 0x04 or flags_lo 0x8000) or flags_hi
//   0x800000 and state 0x2B; move_aftermath_check(holder, w, 2) unless flags_lo 0x8000 without 0x10000.
void state_3D_ground_hold_defender_body() {
    // The original re-reads g_cur_wrestler_b / g_cur_opponent_b (0x800FAF5C / 0x800F9B00) at each use; no callee
    // here changes them.
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    switch (w->state_step) {
    case 0: {
        w->flags_hi |= flags_hi::Held;  // (0x4000, 0)
        wrestler_set_anim(w, (s16)move_anim_id(o, 1), 1);
        mem_w16(0x800EB5B8 + 2 * (s32)(s8)g_cur_slot, 0);  // the hold's damage clock (No Mercy's A_HOLD_TICK)
        w->escape = escape_time(w, o, 3);
        mash_count(w, 0, 0);
        if (o->move & 0x80) {
            // lhu: 0x1000000 of the word
            if (((u16)(g_match_rules >> 16) & (match_rules::FallsCountAnywhere >> 16)) || (w->flags_lo & flags_lo::InRing)) {
                if ((w->flags_lo & o->flags_lo) & flags_lo::Legal)  // both (flags_hi & 0) || (flags_lo & 0x200)
                    hud_count_show_n(hud_caption::SubmissionHold);
            }
        }
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        w->flags_hi |= flags_hi::Held;
        recover_tick(w, g_cur_pressed);
        // 0x800FAF78: the s8 input byte (No Mercy's ctx->stick_pushed, the stick).
        if (mem_s8(A_CUR_STICK_PUSHED) != 0) {
            if (!(w->escape > 0)) {
                if (((u16)(g_match_rules >> 16) & (match_rules::FallsCountAnywhere >> 16)) || (w->flags_lo & flags_lo::InRing))
                    w->flags_hi |= flags_hi::GiveUpArmed;  // (0x8000, 0)
            }
            w->escape = 1;
        }
        if (w->escape < 0) {
            u16 holder_flags = o->state_flags;
            if (!(holder_flags & state_flags::HoldOutcome))
                o->state_flags = holder_flags | state_flags::Escaped;  // escaped
        }
        if (w->escape < 5 && !(o->state_flags & state_flags::StickPushed) && !(o->state_flags & state_flags::HoldOutcome)) {
            u16 rules = (u16)(g_match_rules >> 16);
            if ((rules & (match_rules::Submission >> 16)) && (o->move & 0x80) && ((w->flags_lo & o->flags_lo) & flags_lo::Legal) &&
                ((rules & (u16)(match_rules::FallsCountAnywhere >> 16)) || (w->flags_lo & flags_lo::InRing)) && w->spirit < 91) {
                s8 region = (s8)o->move_params[0xA];  // lb holder +0x396
                // ? The original reads the byte at w + 0x34C + region with no check.
                if ((u32)region >= 5) RV_UNDECOMPILED("state_3D_ground_hold_defender_body: region index out of range");
                if (!(w->region[(s32)region] > 0) && (w->flags_hi & flags_hi::GiveUpArmed))
                    o->state_flags |= state_flags::Defeated;  // gave up
            }
            if ((o->move & 0x4000) && (s16)torn_mask_loaded((s8)w->slot) != 0 && !(w->flags_hi & flags_hi::MaskTorn) &&
                !(w->state_flags & 0x400)) {
                s8 region = (s8)o->move_params[0xA];
                // unchecked
                if ((u32)region >= 5) RV_UNDECOMPILED("state_3D_ground_hold_defender_body: region index out of range");
                if (!(w->region[(s32)region] > 0)) {
                    w->state_flags |= 0x400;  // tested once
                    if ((u8)chance_roll(w, nullptr, 13)) {
                        w->flags_hi |= flags_hi::MaskTorn;  // (0x40000, 0)
                        o->state_flags |= state_flags::MaskTorn;
                    }
                }
            }
        }
        u32 damage_clock = 0x800EB5B8 + 2 * (s32)(s8)g_cur_slot;
        u16 ticks = (u16)(mem_u16(damage_clock) + 1);
        mem_w16(damage_clock, ticks);
        if (!((s16)ticks < 31)) {
            apply_damage(o, o, w);
            mem_w16(0x800EB5B8 + 2 * (s32)(s8)g_cur_slot, 0);
            u16 holder_flags = o->state_flags;
            if (!(holder_flags & state_flags::StickPushed) && !(holder_flags & state_flags::HoldOutcome)) {
                u16 own_flags = w->state_flags;
                if (!(own_flags & 0x80)) {
                    u16 rules = (u16)(g_match_rules >> 16);
                    w->state_flags = own_flags | 0x80;  // the first damage has been dealt
                    if ((rules & (match_rules::Knockout >> 16)) && (o->move & 0x80) &&
                        ((rules & (match_rules::FallsCountAnywhere >> 16)) || (w->flags_lo & flags_lo::InRing)) &&
                        ((w->flags_lo & o->flags_lo) & flags_lo::Legal) && w->spirit < 91 && (u8)chance_roll(w, nullptr, 7))
                        o->state_flags |= state_flags::Defeated;  // gave up
                }
            }
        }
        // A / B / L / R
        if ((w->flags_lo & flags_lo::InRing) && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R))) {
            if (!(o->move & 0x200000))
                ground_hold_crawl(w, o, g_cur_buttons);
        }
        if (!(o->move & 0x400000)) {
            if (keep_in_bounds_pair(w, o, 4.0f, 0xFFFFC)) {
                u16 holder_flags = o->state_flags;
                if (!(holder_flags & state_flags::HoldOutcome) && ((u16)(g_match_rules >> 16) & (match_rules::RopeBreak >> 16)) && !(w->flags_lo & flags_lo::OnFloor) &&
                    (o->move & 0x100)) {
                    o->state_flags = holder_flags | state_flags::RopeBreak;  // broken (at the ropes)
                    move_stat_count(w, 86);
                    move_use_count(w);
                    o->state_flags |= state_flags::RopeBreak;
                    if ((w->flags_lo & o->flags_lo) & flags_lo::Legal)
                        hud_rope_break_message();
                }
            }
        }
        u16 holder_flags = o->state_flags;
        if (!(holder_flags & state_flags::Ending))  // the hold is ending
            return;
        if ((o->move & 0x80) && !(holder_flags & (state_flags::RopeBreak | state_flags::Defeated)) && ((w->flags_lo & o->flags_lo) & flags_lo::Legal))
            hud_count_reset();
        if (o->state_flags & state_flags::Escaped) {
            if (((u16)(g_match_rules >> 16) & (match_rules::FallsCountAnywhere >> 16)) || (w->flags_lo & flags_lo::InRing))
                w->flags_hi |= flags_hi::GiveUpArmed;
        }
        holder_flags = o->state_flags;
        s32 end_style;
        if (holder_flags & state_flags::BrokenUp)
            end_style = 7;
        else
            end_style = (holder_flags & (state_flags::MaskTorn | state_flags::Defeated)) ? 5 : 3;
        wrestler_set_anim(w, (s16)move_anim_id(o, end_style), 0);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 2: {
        pair_follow(w, o, nullptr, 2.0f, 0, 0xFFFFE);
        if (o->state_flags & state_flags::Defeated) {
            // The holder animation's eight (frame, kind) event bytes: one at this frame with kind 2 sets flags_lo
            // 0x1000.
            u32 events = anim_events_ptr(o->anim_id);
            for (s16 i = 0; i < 8; i++, events += 2) {
                u8 frame = mem_u8(events);
                if (frame != 0 && (s32)frame == (s32)w->anim_frame && mem_u8(events + 1) == 2)
                    w->flags_lo |= flags_lo::Submitted;  // (0, 0x1000)
            }
        }
        if ((o->state_flags & state_flags::MaskTorn) && w->anim_frame == 40) {
            w->spirit = 100;
            torn_mask_apply((s8)g_cur_slot);
            if (w->flags_hi & flags_hi::Bled)  // (flags_hi & 4) || (flags_lo & 0)
                blood_apply((s8)g_cur_slot);
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if ((w->flags_lo & flags_lo::OnFloor) || (o->move & 0x4) || (w->flags_lo & flags_lo::Out)) {
            wrestler_settle_pose(w);  // a0 still holds w
        } else {
            w->flags_hi |= flags_hi::SettleGetUp;  // (0x800000, 0)
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B
        }
        if (!(w->flags_lo & flags_lo::Out) || (w->flags_lo & flags_lo::OutSettled))
            move_aftermath_check(o, w, 2);
        return;
    }
    default:
        return;
    }
}

// N64 0x800CBE28: the ground hold (state 0x3C; World Tour's state_35_hold_attacker), its handler only calls
// this.
// - Step 0: flags_hi 0x2000; move 239 + move_params[27] of the move set, its animation 0 (mode 1), step 1.
// - Step 1: flags_hi 0x2000; state_flags 0x100 follows the byte 0x800FAF78; stays in bounds unless the move
//   has 0x00400000. No end flag (0x21F) and R (pressed 0x10) or play stopped (match_play_stopped): state_flags
//   0x01. 0x08 clears 0x10.
//   Once the animation is over, or 0x10 is set without 0x08, and any of 0x21F: state_flags 0x20,
//   offset 6 (0x10), 4 (0x208) or 2; the animation + offset (state 56) or the move animation `offset`
//   (mode 0), step 2.
// - Step 2: follows the opponent; at the end unpair, the frame, spirit + 3 when the effective health is below
//   49, then wrestler_settle_pose (move 0x02) or state 0x2B.
// No Mercy: state_48_hold (0x80137044).
void state_3C_ground_hold_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->flags_hi |= flags_hi::Holding;
        w->flags_lo |= 0;
        // The set is move_slot (+0x384, read with lb).
        wrestler_start_move(w, w->move_slot, (s16)((s8)w->move_params[27] + 239));
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 1);
        g_cur_wrestler->state_step++;
        return;
    case 1: {
        w->flags_hi |= flags_hi::Holding;
        w->flags_lo |= 0;
        // 0x800FAF78: an s8 input byte (No Mercy's ctx->stick_pushed?)
        if (mem_s8(A_CUR_STICK_PUSHED) != 0)
            w->state_flags |= state_flags::StickPushed;
        else
            w->state_flags &= (u16)~state_flags::StickPushed;
        if (!(w->move & 0x00400000))
            keep_in_bounds_pair(w, g_cur_opponent, 4.0f, 0xFFFFE);
        if (!(w->state_flags & state_flags::HoldOutcome)) {
            if ((g_cur_pressed & btn::R) || match_play_stopped() != 0)
                w->state_flags |= state_flags::LetGo;
        }
        u16 flags = w->state_flags;
        if (flags & state_flags::Defeated)
            w->state_flags = flags & (u16)~state_flags::BrokenUp;
        if (w->anim_frames_left > 0) {
            // The original reads the word at +0x360 (lw: state_flags and the pair_slot bytes) and masks it
            // with 0x00180000, which keeps only state_flags 0x18.
            if ((w->state_flags & (state_flags::Defeated | state_flags::BrokenUp)) != state_flags::BrokenUp)
                return;
        }
        flags = w->state_flags;
        if (!(flags & state_flags::HoldOutcome))
            return;
        flags |= state_flags::Ending;
        w->state_flags = flags;
        s32 offset;
        if (flags & state_flags::BrokenUp)
            offset = 6;
        else if (flags & (state_flags::MaskTorn | state_flags::Defeated))
            offset = 4;
        else
            offset = 2;
        s32 anim;
        // ? 0x38 pin_attacker: the "from the cover" test of state_38_pin_attacker_body
        if (w->state == state::PinAttacker)
            anim = offset + (u16)w->anim_id;
        else
            anim = move_anim_id(w, (s16)offset);
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        pair_follow(w, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFFu;
        w->flags_lo &= ~flags_lo::PairLeader;
        anim_end_apply(w);
        if (wrestler_health_eff(w) < 49)
            wrestler_add_spirit(w, 3);
        if (w->move & 0x2)
            wrestler_settle_pose(w);
        else
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        return;
    default:
        return;
    }
}
}  // namespace revenge
