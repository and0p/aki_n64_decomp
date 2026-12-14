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
//   0x20 and the holder's 0x08; else the power-out (trait 0x1000000, holder move 0x8000, once per hold,
//   chance_roll(14)) gives flags_hi 0x8000 and the holder's 0x200. With debug flag 1 and Z held, the give-up
//   skips the spirit / region / 0x1000 tests and the power-out skips the region test and the chance.
// - The damage clock: every 31 frames apply_damage(holder, holder, w); at the first, with rule 0x08, the
//   once-only chance_roll(7) give-up.
// - A / B / L / R pressed in the ring: ground_hold_crawl (not for holder move 0x400000).
// - The rope break (not for holder move 0x800000): keep_in_bounds_pair at 4.0, rule 0x02, not on the floor
//   (flags_lo 0x10), holder move 0x200: the holder's 0x04, move_use_count, hud_submission_message.
// - Once the holder's 0x20 (the hold is ending) is set: hud_cue_stub, flags_hi 0x1000 for an escape in the ring,
//   the end animation (holder's part 7 for 0x10, 5 for 0x208, else 3, mode 0), the power-out's spirit 100,
//   model_alt_look_apply and blood_apply when bleeding; step 2.
// - Step 2: pair_follow; at the animation's end anim_end_apply, then wrestler_settle_pose
//   (on the floor, holder move 0x04, or out once the winner is decided) or flags_hi 0x80000 and state 0x27;
//   move_aftermath_check(holder, w, 2) unless out (flags_lo 0x100) without 0x200.
// Revenge: state_3D_ground_hold_defender_body (0x800CC158). What differs, besides the bits:
// - No hud_count_show_n / hud_count_reset / hud_submission_message (World Tour has empty cue stubs); a
//   move_stat_count(w, 0, 30) at step 0; escape from escape_time (Revenge: escape_time).
// - The debug Z branch; the singles-or-both-legal test is match type 0x200 with both flags_lo 0x2 (Revenge:
//   both flags_lo Legal); the region / 0x1000 tests are part of the give-up here.
// - The power-out takes chance_roll(14) and the region test, and its spirit 100 / model_alt_look_apply / blood_apply
//   happen at once when the hold ends (Revenge: at frame 40 of step 2).
// - Crawling (ground_hold_crawl) and the rope break have no extra rule; the rope break needs no legal test,
//   ends the move and cues the break (Revenge: move_stat_count / move_use_count / hud message).
// - Step 2 has no event scan; the end is wrestler_settle_pose or state 0x27 with flags_hi 0x80000.
void state_36_ground_hold_defender_body() {
    // The original re-reads g_cur_wrestler2 / g_cur_opponent2 (0x800F1670 / 0x800F1674) at each use; no callee
    // here changes them.
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    switch (w->state_step) {
    case 0: {
        w->flags_hi |= flags_hi::InHold;  // in a hold (the 64-bit OR leaves flags_lo as is)
        // flags_hi & 0 / flags_lo & 0x4: the 64-bit flag pair tested as two words
        if ((o->move & move_flags::Submission) && (w->flags_lo & flags_lo::InRing))  // a hold that can submit, defender in the ring
            hud_count_show_n(4);
        wrestler_set_anim(w, anim_style(o, 1), 1);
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
                w->flags_hi |= flags_hi::GiveUpArmed;  // escaped a hold in the ring (arms later give-ups)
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
                } else if ((mem_u32(w->attrs + 0x1C) & 0x1000000) && (o->move & move_flags::PowerOutAllowed) &&  // header traits
                           !(w->flags_hi & flags_hi::AltLook) && !(w->state_flags & 0x400)) {
                    w->state_flags |= 0x400;  // power-out tested
                    w->flags_hi |= flags_hi::AltLook;    // powered out (the alternate look)
                    o->state_flags |= state_flags::HeldPowersUp;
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
            } else if ((mem_u32(w->attrs + 0x1C) & 0x1000000) && (o->move & move_flags::PowerOutAllowed) &&  // header traits
                       !(w->flags_hi & flags_hi::AltLook) && !(w->state_flags & 0x400)) {
                s8 region = (s8)o->move_params[0xA];
                if ((u32)region >= 5)  // unchecked in the original
                    WT_UNDECOMPILED("state_36_ground_hold_defender_body: region index out of range");
                if (!(w->region[(s32)region] > 0)) {
                    w->state_flags |= 0x400;  // power-out tested
                    if (chance_roll(w, nullptr, 14)) {
                        w->flags_hi |= flags_hi::AltLook;  // powered out (the alternate look)
                        o->state_flags |= state_flags::HeldPowersUp;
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
            hud_submission_message();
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
        else if (o->state_flags & (state_flags::Defeated | state_flags::HeldPowersUp))
            part = 5;
        else
            part = 3;
        wrestler_set_anim(w, anim_style(o, part), 0);
        if (o->state_flags & state_flags::HeldPowersUp) {  // powered out
            w->spirit = 100;
            model_alt_look_apply(g_cur_slot);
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
// state_35_ground_hold_attacker_body, 0x800D1DF0, in both).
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

}  // namespace wt
