// Holds and submissions: the hold states 0x48 / 0x49, on the ground or standing in the corner (a
// move whose record flags 0x400 / 0x800 / 0x1000 chain into it, move_chain_check), the held wrestler's crawl for the ropes, giving up and
// the submission fall. Read from the code (2026-11-03). Recorded calls cover holding, the crawl, the mash-out,
// the rope break and the break-up; letting go, giving up and the submission fall have not been recorded. Checked
// against the emulator (the pad scripts nm_ground_hold / nm_submission of the trace harness removed 2026-12-14): the
// chain into 0x48 / 0x49, escape_time op 3, the 31-frame damage clock, the mash-out and the end animations.
#include "nm_funcs.h"

namespace nm {

namespace {

enum : u32 {
    A_HOLD_TICK = 0x801594C0,       // s32[4]: frames since the hold last applied its damage
};

// Move record flags (MoveRecord.flags, +0x20) the hold reads.
enum : u32 {
    MF_HOLD_ENDS_DOWN = 0x02,      // the holder settles by its end pose after it (wrestler_settle_pose)
    MF_HELD_ENDS_DOWN = 0x04,      // the held wrestler stays down after it
    MF_HOLD_FLAGS80 = 0x08,        // action_flags 0x400 on both while held
    MF_SUBMISSION = 0x80,          // the held wrestler can give up
    MF_ROPE_BREAK = 0x100,         // the ropes break it (rule 0x02)
    MF_NO_CRAWL = 0x200000,        // the held wrestler cannot crawl for the ropes
    MF_LATE_BOUNDS = 0x400000,     // no bounds while held; after it, only past the player's pair_free_frame
};

u32 move_flags(const Wrestler *w) { return mem_u32(w->move + 0x20); }

// The region of the held wrestler that a submission works on: the holder's move record +0x0C
// (MoveRecord.hit_region) indexes region[]. The original has no range check (0x80137590 lb, sll 2, the
// f32 at Wrestler +0x2C4 + 4k; the same at 0x80137988 and 0x80137A0C for the fall's reset to 5), and
// none is needed: the holder's move is always a g_movesets record (state_48_hold step 0 starts it
// with wrestler_start_move), g_movesets is copied from file 495, nothing in the match writes a
// record's +0x0C, and all 2,136 records of file 495 (and all 256 generic ones of file 494) hold 0-4
// there (the 198 submission records, flag 0x80, use 0-3). So the index is always in region[0..4].
f32 *hold_region(Wrestler *held, const Wrestler *holder) {
    s32 k = (s8)mem_u8(holder->move + 0x0C);
    return &held->region[k];
}

// A fall by submission: the bell, and under rule 0x80000 (falls counted) a fall for the opponent with
// the region reset to 5, else end_flags 0x20 (the submission fall).
void submission_fall(Wrestler *w, Wrestler *holder) {
    host_sfx(1);
    if (g_match_rules & match_rules::FallsCounted) {
        fall_count_add(w, w->opponent);
        *hold_region(w, holder) = 5.0f;
    } else {
        w->end_flags |= end_flags::Submitted;
    }
}

}  // namespace

// N64 0x800E1454: sets the value of the HUD message shown at the bell (0x80144890). Only kind 9 does
// anything: the value 0x80154632 = count and, for 0 or less, the value last shown 0x80154634 = -1, else
// hud_message_refresh; the hold's kind 4 is a no-op in No Mercy.
void hud_bell_message_set(s32 kind, s32 count) {
    if (kind != 9)
        return;
    mem_w16(A_MSG_REFRESH_VALUE, (u16)count);
    if ((s16)count <= 0)
        mem_w16(A_MSG_REFRESH_SHOWN, 0xFFFF);
    else if (mem_s16(A_MSG_REFRESH_VALUE) != mem_s16(A_MSG_REFRESH_SHOWN)) {
        // hud_message_refresh (0x800DDA6C): only when the value changed.
        mem_w16(A_MSG_REFRESH_SHOWN, mem_u16(A_MSG_REFRESH_VALUE));
        host_hud("hud_message_refresh", 0, 0);
        mem_w16(A_MSG_REFRESH_TIMER, 0);
    }
}

// N64 0x80117EB0: a counted fall (rule 0x80000: ironman): one more (99 at most) in the falls tally
// of `slot` (0x80159218); the wrestler who lost it gets 60 health at least and the attitude meter
// reset to 50 (spirit_update 7).
void fall_count_add(Wrestler *w, s32 slot) {
    u32 tally = A_FALLS_WON + 4u * (u32)slot;
    s32 n = mem_s32(tally) + 1;
    mem_w32(tally, (u32)n);
    if (n >= 100)
        mem_w32(tally, 99);
    if (w != nullptr) {
        if (w->health < 60)
            w->health = 60;
        spirit_update(w, 7);
    }
}

// N64 0x80137B6C: the held wrestler crawls for the ropes (a press in the ground hold).
// - Only with the holder in the ring.
// - Both move 2.5 toward the nearest side of the ring: by the larger of |x| and |z| of the held
//   wrestler's position (x on a tie), toward its sign.
// - d-pad right / left (0x100 / 0x200) also turn both by +11 / -11 (about 1 degree) and swing the held
//   wrestler round the holder.
void ground_hold_crawl(Wrestler *held, Wrestler *holder, u16 buttons) {
    if (!(holder->location & location::InRing))
        return;
    f32 abs_x = absf(held->pos.x);
    f32 abs_z = absf(held->pos.z);
    s32 side;
    if (abs_z <= abs_x)
        side = (held->pos.x < 0.0f) ? ring_side::Left : ring_side::Right;
    else
        side = (held->pos.z < 0.0f) ? ring_side::Near : ring_side::Far;
    Vec3 delta = {0.0f, 0.0f, 0.0f};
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
    Vec3 offset, swung;
    vec_sub(&holder->pos, &held->pos, &offset);  // holder -> held
    point_at_offset(&holder->pos, &offset, turn, &swung);
    swung.y = held->pos.y;
    vec_sub(&held->pos, &swung, &delta);
    wrestler_translate(held, &delta);
}

// N64 0x80137044: holding a hold (state 0x48; paired with 0x49).
// - Step 0: action_flags 0x140 and the hold move, 292 + the follow-up variant of the move just done
//   (0x800A5720 by slot and move: the same table the pin reads), its style animation (mode 1),
//   action_flags 0x400 for record flag 0x08.
// - Step 1 (held): action_flags 0x140 (0x540).
//   - The stick pushed (stick_pushed) sets state_flags 0x100, which keeps the held wrestler from giving up.
//   - The bounds (unless record flag 0x400000).
//   - R pressed or a pause lets go (0x01 on both).
//   - A give-up (0x08, set by the held side) is made the whole word, 0x408 for a counted submission,
//     and copied to the held wrestler.
//   - When the animation runs out, or at once when a third wrestler broke the hold up (0x10: state_29_break_up,
//     a dive landing), and anything ended it (bits 0x1F: 0x01 let go,
//     0x02 mashed out, 0x04 rope break, 0x08 gave up): the end animation, style + 6 for 0x10, + 4 gave
//     up, + 2 the rest (state_flags 0x20, mode 0; the RAM shows + 2 for a mash-out).
// - Step 2: the bounds (with record flag 0x400000 only past the player's pair_free_frame, byte 0x11), the table
//   breaking (move_table_break); at the end unpaired, 3 spirit below 49 health, then settled by the end pose
//   (wrestler_settle_pose: record flag 0x02, or broken up) or 0x30.
void state_48_hold(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *d = ctx->rec_a;
    switch (w->state_step) {
    case 0: {
        w->action_flags |= (action_flags::Holding | action_flags::BreakUpTarget);
        s32 slot = (s8)w->move_slot;
        wrestler_start_move(w, slot, mem_u8(A_MOVE_FOLLOWUP + 548u * (u32)slot + (u32)(s32)w->move_num) + 292);
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        if (move_flags(w) & MF_HOLD_FLAGS80)
            w->action_flags |= action_flags::NoPartnerSave;
        w->state_step = w->state_step + 1;
        return;
    }
    case 1: {
        u16 prev_action_flags = w->action_flags;
        w->action_flags = prev_action_flags | (action_flags::Holding | action_flags::BreakUpTarget);
        if (move_flags(w) & MF_HOLD_FLAGS80)
            w->action_flags = prev_action_flags | (action_flags::Holding | action_flags::BreakUpTarget | action_flags::NoPartnerSave);
        if (ctx->stick_pushed)
            w->state_flags |= 0x100;
        else
            w->state_flags &= 0xFEFF;
        if (!(move_flags(w) & MF_LATE_BOUNDS))
            w->wall_dirs = state_bounds(w, d, nullptr, 0);
        if (!(w->state_flags & state_flags::Outcome) && ((ctx->pressed & btn::R) || match_play_stopped())) {
            w->state_flags |= state_flags::LetGo;
            d->state_flags |= state_flags::LetGo;
        }
        if (w->state_flags & state_flags::Defeated) {
            // Assigned, not or-ed: the give-up replaces every other bit on both.
            w->state_flags = (w->state_flags & state_flags::FallCounted) ? (state_flags::FallCounted | state_flags::Defeated) : state_flags::Defeated;
            d->state_flags = w->state_flags;
        }
        if (w->anim_frames_left > 0 && !(w->state_flags & state_flags::BrokenUp))
            return;
        if (!(w->state_flags & state_flags::Outcome))
            return;
        w->state_flags |= state_flags::Ending;
        s32 style_offset;
        if (w->state_flags & state_flags::BrokenUp)
            style_offset = 6;
        else
            style_offset = (w->state_flags & state_flags::Defeated) ? 4 : 2;
        // The state 68 test is the pin handler's (0x44): never true in this one.
        s32 anim = (w->state == state::PinAttacker) ? style_offset + w->anim_id : move_anim_id(w, style_offset);
        wrestler_set_anim(w, anim, 0);
        w->state_step = w->state_step + 1;
        return;
    }
    case 2:
        if (!(move_flags(w) & MF_LATE_BOUNDS) || w->anim_player.pair_free_frame < w->anim_frame)
            state_bounds(w, d, nullptr, 0);
        move_table_break(w);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_unpair(w);
        if (wrestler_health_eff(w) < 49)
            wrestler_add_spirit(w, 3);
        if ((move_flags(w) & MF_HOLD_ENDS_DOWN) || (w->state_flags & state_flags::BrokenUp))
            wrestler_settle_pose(w);
        else
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x80137364: held in a hold (state 0x49; paired with 0x48).
// - Step 0: action_flags 0x180 (0x580 for record flag 0x08), the holder's style animation + 1 (mode 1), the
//   damage clock cleared, escape = escape_time op 3, the mash counter reset; for a submission (record
//   flag 0x80) outside guest-referee matches, in the ring (or rule 0x4000) with both in play,
//   hud_bell_message_set(4) (a no-op).
// - Step 1:
//   - escape counts down one a frame and one more per four counted presses (recover_tick); below 0
//     (not while the stick is pushed: that keeps it at 0) the held wrestler escapes (the holder's
//     state_flags 0x02).
//   - Every 31 frames the hold's damage (hit_move_copy, apply_damage); then a submission gives up when
//     the region it works on is at 0 or below and spirit is 90 or less, unless the holder pushes the
//     stick (its state_flags 0x100): the holder's 0x08, and with submissions on (rule 0x10) outside
//     guest-referee matches, in the ring (or rule 0x4000), with both in play, 0x408 (the fall).
//   - A / B / L / R / C under rule 0x02 crawl for the ropes (ground_hold_crawl; not for record flag
//     0x200000).
//   - The bounds (not for 0x400000); under rule 0x02 in the ring, for record flag 0x100, any of the
//     held wrestler's 19 body points (point_120 and joints[0..17]) or its model's 19 joint points
//     (pt_b_world) more than 230 from the ring centre in x or z breaks the hold: the holder's 0x04
//     (0x200 in a guest-referee match, for the referee) and the HUD message with both in play.
//   - Once the holder's 0x20 is set, the end animation: the holder's style + 7 (0x10), + 5 gave up,
//     + 3 the rest (mode 0).
// - Step 2: the bounds as 0x48's.
//   - After a counted give-up (0x408) the fall at the frame of the holder animation's sound code 2 (or at the end
//     without one): submission_fall, scratch_flags 0x01.
//   - At the end: under rule 0x80000 a counted give-up stands up through 0x30 (pose_flags 0x10); else
//     down (on the floor or a raised place, record flag 0x04, a lost fall or a give-up: misc_flags 0x800 for a give-up
//     that was not a fall) or 0x30; then move_aftermath_check unless the fall is lost and not yet
//     decided (end_flags & 3 == 1).
void state_49_held(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *a = ctx->rec_a;
    u32 tick = A_HOLD_TICK + 4u * (u32)w->slot;
    switch (w->state_step) {
    case 0: {
        u16 prev_action_flags = w->action_flags;
        w->action_flags = prev_action_flags | (action_flags::Held | action_flags::BreakUpTarget);
        if (move_flags(a) & MF_HOLD_FLAGS80)
            w->action_flags = prev_action_flags | (action_flags::Held | action_flags::BreakUpTarget | action_flags::NoPartnerSave);
        wrestler_set_anim(w, move_anim_id(a, 1), 1);
        mem_w32(tick, 0);
        w->escape = (s16)escape_time(w, a, 3);
        mash_count(w, 0, 0);
        if (!(g_match_type & match_type::GuestReferee) && (move_flags(a) & MF_SUBMISSION) &&
            ((g_match_rules & match_rules::FallsCountAnywhere) || (w->location & location::InRing)) && (w->role_flags & a->role_flags & role_flags::Legal))
            hud_bell_message_set(4, 0);
        w->state_step = w->state_step + 1;
        return;
    }
    case 1: {
        u16 prev_action_flags = w->action_flags;
        w->action_flags = prev_action_flags | (action_flags::Held | action_flags::BreakUpTarget);
        if (move_flags(a) & MF_HOLD_FLAGS80)
            w->action_flags = prev_action_flags | (action_flags::Held | action_flags::BreakUpTarget | action_flags::NoPartnerSave);
        recover_tick(w, ctx->pressed);
        if (w->escape < 0) {
            if (ctx->stick_pushed)
                w->escape = 0;
            if (w->escape < 0 && !(a->state_flags & state_flags::Outcome))
                a->state_flags |= state_flags::Escaped;
        }
        s32 ticks = mem_s32(tick) + 1;
        mem_w32(tick, (u32)ticks);
        if (ticks >= 31) {
            hit_move_copy(a, w);
            apply_damage(a, w);
            mem_w32(tick, 0);
            u16 holder_flags = a->state_flags;
            if (!(holder_flags & 0x100) && !(holder_flags & state_flags::Outcome) && (move_flags(a) & MF_SUBMISSION) &&
                w->spirit < 91 && (f64)*hold_region(w, a) <= 0.0) {
                a->state_flags = holder_flags | state_flags::Defeated;
                if ((g_match_rules & match_rules::Submission) && !(g_match_type & match_type::GuestReferee) &&
                    ((g_match_rules & match_rules::FallsCountAnywhere) || (w->location & location::InRing)) && (w->role_flags & a->role_flags & role_flags::Legal))
                    a->state_flags = holder_flags | state_flags::FallCounted | state_flags::Defeated;
            }
        }
        if (!(move_flags(a) & MF_NO_CRAWL) && (g_match_rules & match_rules::RopeBreak) && (ctx->pressed & (btn::A | btn::B | btn::L | btn::R | btn::CUp | btn::CDown | btn::CLeft | btn::CRight)))
            ground_hold_crawl(w, a, ctx->buttons);
        if (!(move_flags(a) & MF_LATE_BOUNDS)) {
            w->wall_dirs = state_bounds(w, a, nullptr, 0);
            if (!(a->state_flags & state_flags::Outcome) && (g_match_rules & match_rules::RopeBreak) && (w->location & location::InRing) &&
                (move_flags(a) & MF_ROPE_BREAK)) {
                bool at_ropes = false;
                for (s32 k = 1; k < 20 && !at_ropes; k++) {
                    const Vec3 *body_point = wrestler_joint(w, k - 1);
                    const Vec3 *model_point = &g_models[w->slot].joint[k - 1].pt_b_world;
                    at_ropes = (f64)absf(body_point->x) > 230.0 || (f64)absf(body_point->z) > 230.0 ||
                               (f64)absf(model_point->x) > 230.0 || (f64)absf(model_point->z) > 230.0;
                }
                if (at_ropes) {
                    if (g_match_type & match_type::GuestReferee) {
                        a->state_flags |= state_flags::RefRopeBreak;
                    } else {
                        a->state_flags |= state_flags::RopeBreak;
                        if (w->role_flags & a->role_flags & role_flags::Legal)
                            host_hud("submission_message", 0, 0);
                    }
                }
            }
        }
        u16 holder_flags = a->state_flags;
        if (!(holder_flags & state_flags::Ending))
            return;
        // nullsub_hud_c (0x800E1510) is called here for a submission that ended neither by a rope break (0x04)
        // nor by a give-up (0x08), outside guest-referee matches, with both in play: empty in the release build.
        s32 style_offset;
        if (holder_flags & state_flags::BrokenUp)
            style_offset = 7;
        else
            style_offset = (holder_flags & state_flags::Defeated) ? 5 : 3;
        wrestler_set_anim(w, move_anim_id(a, style_offset), 0);
        w->state_step = w->state_step + 1;
        return;
    }
    case 2:
        if (!(move_flags(a) & MF_LATE_BOUNDS) || w->anim_player.pair_free_frame < w->anim_frame)
            state_bounds(w, a, nullptr, 0);
        if ((w->state_flags & state_flags::Defeated) && (w->state_flags & state_flags::FallCounted)) {
            if (w->anim_frame == anim_event_frame(a->anim_id, 2)) {
                // The scratch_flags bit is set before the fall either way, so the end-of-animation
                // check below does not count it twice.
                host_sfx(1);
                w->scratch_flags |= 1;
                if (g_match_rules & match_rules::FallsCounted) {
                    fall_count_add(w, w->opponent);
                    *hold_region(w, a) = 5.0f;
                } else {
                    w->end_flags |= end_flags::Submitted;
                }
            }
            if (w->anim_frames_left <= 0 && !(w->end_flags & (end_flags::Out | end_flags::Submitted)) && !(w->scratch_flags & 1))
                submission_fall(w, a);
        }
        move_table_break(w);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        // The original reads state_flags and end_flags as 32-bit words (the half after each is
        // masked off): (word & 0x04080000) is state_flags & 0x408, (word & 0x30000) end_flags & 3.
        if ((g_match_rules & match_rules::FallsCounted) && (w->state_flags & (state_flags::FallCounted | state_flags::Defeated)) == (state_flags::FallCounted | state_flags::Defeated)) {
            w->pose_flags |= pose_flags::SettleGetUp;
            wrestler_set_state_now(w, state::SettleAfterAnimation);
            return;
        }
        if ((w->location & (location::OnFloor | location::RaisedPlaces)) || (move_flags(a) & MF_HELD_ENDS_DOWN) || (w->end_flags & end_flags::Out) ||
            (w->state_flags & state_flags::Defeated)) {
            if ((w->state_flags & (state_flags::FallCounted | state_flags::Defeated)) == state_flags::Defeated)
                w->misc_flags |= misc_flags::Beaten;
            wrestler_settle_pose(w);
        } else {
            w->pose_flags |= pose_flags::SettleGetUp;
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        }
        if ((w->end_flags & (end_flags::Out | end_flags::OutSettled)) != end_flags::Out)
            move_aftermath_check(a, a, w, 2);
        return;
    default:
        return;
    }
}

}  // namespace nm
