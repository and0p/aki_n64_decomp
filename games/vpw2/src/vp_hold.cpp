// vp_hold.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hold.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80147830: holding a ground hold (state 0x4B; paired with 0x4C).
// - Step 0: +0x72 0x05 and the hold move, 292 + the follow-up variant of the move just done (0x800A1BA0 by
//   slot and move), its style animation (mode 1), +0x72 0x20 for move flag 0x08.
// - Step 1 (held): +0x72 0x05 (0x25); the stick pushed (stick_pushed) sets state_flags 0x100; the bounds (unless
//   move flag 0x400000).
//   - With no end bit (0x21F) yet, R pressed or match_play_stopped lets go (0x01, on the holder only).
//   - A give-up (0x08) clears 0x10.
//   - Once the animation ran out, or with 0x10 set and 0x08 clear, and any end bit (0x21F): state_flags 0x20
//     and the end animation: style + 6 for 0x10, + 4 for 0x208, + 2 the rest (mode 0).
// - Step 2: the bounds (with move flag 0x400000 only past anim_player[17]); at the end unpaired, 3 spirit
//   below 49 health, then lying down (move flag 0x02 or 0x10) or 0x33.
// No Mercy: state_48_hold (0x80137044).
// - The hold bits are the byte +0x72 (0x05 / 0x20; No Mercy action_flags 0x140 / 0x400); the end-bit mask is
//   0x21F (No Mercy 0x1F).
// - The let-go sets 0x01 on the holder only (No Mercy on both).
// - A give-up (0x08) clears 0x10 (No Mercy replaces the word with 0x08 / 0x408 and copies it to the held
//   wrestler); the early end is 0x10 without 0x08 (No Mercy any 0x10).
// - The + 4 end animation is for 0x208 (No Mercy 0x08); no move_table_break in step 2.
void state_4B_hold(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        w->hold_flags |= (hold_flags::Holding | hold_flags::BreakUpTarget);  // hold bits (No Mercy action_flags 0x140 here)
        s32 slot = (s8)w->move_slot;
        // The follow-up variant of the move just done, by slot (548 bytes each) and move.
        wrestler_start_move(w, slot, mem_u8(A_MOVE_FOLLOWUP + 548u * (u32)slot + (u32)(s32)w->move_num) + 292);
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        if (mem_u32(w->move + 0x1C) & 8)  // move flags
            w->hold_flags |= hold_flags::NoPartnerSave;
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        u8 hold_bits = w->hold_flags;
        w->hold_flags = hold_bits | (hold_flags::Holding | hold_flags::BreakUpTarget);
        if (mem_u32(w->move + 0x1C) & 8)
            w->hold_flags = hold_bits | (hold_flags::Holding | hold_flags::BreakUpTarget | hold_flags::NoPartnerSave);
        if (ctx->stick_pushed)  // the stick pushed
            w->state_flags |= state_flags::StickPushed;
        else
            w->state_flags &= (u16)~state_flags::StickPushed;
        if (!(mem_u32(w->move + 0x1C) & 0x400000))
            w->wall_dirs = state_bounds(w, ctx->rec_a, nullptr, 0);
        if (!(w->state_flags & state_flags::HoldOutcome) && ((ctx->pressed & btn::R) || match_play_stopped()))
            w->state_flags |= state_flags::LetGo;  // let go (R or match_play_stopped, No Mercy's match_play_stopped)
        u16 outcome_flags = w->state_flags;
        if (outcome_flags & state_flags::Defeated)
            w->state_flags = outcome_flags & (u16)~state_flags::BrokenUp;
        if (w->anim_frames_left > 0) {
            // The asm reads the whole word at +0x2B8, but the mask only keeps state_flags bits.
            if ((w->state_flags & (state_flags::Defeated | state_flags::BrokenUp)) != state_flags::BrokenUp)
                return;
        }
        outcome_flags = w->state_flags;
        if (!(outcome_flags & state_flags::HoldOutcome))
            return;
        outcome_flags |= state_flags::Ending;
        w->state_flags = outcome_flags;
        s32 style;
        if (outcome_flags & state_flags::BrokenUp)
            style = 6;
        else
            style = (outcome_flags & (state_flags::Defeated | state_flags::MaskTorn)) ? 4 : 2;
        // State 0x47 is the pin attacker (No Mercy 0x44): never true in this handler.
        s32 anim = (w->state == state::PinAttacker) ? style + w->anim_id : move_anim_id(w, style);
        wrestler_set_anim(w, anim, 0);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 2:
        if (!(mem_u32(w->move + 0x1C) & 0x400000) || w->anim_player[17] < w->anim_frame)
            state_bounds(w, ctx->rec_a, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_unpair(w);
        if (wrestler_health_eff(w) < 49)
            wrestler_add_spirit(w, 3);
        if ((mem_u32(w->move + 0x1C) & 2) || (w->state_flags & state_flags::BrokenUp))
            wrestler_settle_pose(w);
        else
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle
        return;
    default:
        return;
    }
}

// N64 0x80147B20: held in a ground hold (state 0x4C; paired with 0x4B).
// - Step 0: +0x72 0x06 (0x26 for the holder's move flag 0x08), the holder's style animation + 1 (mode 1),
//   the damage clock (0x8016BF00 + 4 x slot) cleared, escape = escape_time op 3, the mash counter reset;
//   for a submission (move flag 0x80), with rule 0x100 or place_action_flags 0x08, with both role_flags 0x08,
//   hud_caption_show(4, 0).
// - Step 1: +0x72 as step 0; recover_tick.
//   - Escape below 0 with the stick pushed: escape 0 (and +0x72 0x08 with rule 0x100 or place_action_flags 0x08);
//     still below 0: the holder's 0x02 (no end bit yet).
//   - With escape below 5 and the holder's 0x100 and end bits (0x21F) clear: under rule 0x10, for a
//     submission with both role_flags 0x08 and (rule 0x100 or place_action_flags 0x08), the holder's attrs +0x30 bit
//     0x04 and meter_flags 0x04 give a 250 chance of a give-up (+0x72 0x08, 0x08 on both), and with spirit 90 or
//     less, the region at or below 0 and +0x72 0x08 a give-up (0x08 on both); then for move flag 0x4000,
//     own trait MaskCanTear, bonus_flags 0x01 clear and own 0x400 clear, the region at or below 0:
//     own 0x400 and on chance_roll 14 bonus_flags 0x01 and the holder's 0x200.
//   - Every 31 frames apply_damage(holder, holder, held), and once (own 0x80) under rules 0x10 and 0x08 for
//     a submission with (rule 0x100 or place_action_flags 0x08) and both role_flags 0x08, chance_roll 8 gives up (0x08
//     on both).
//   - A / B / L / R / C crawl (ground_hold_crawl; not for move flag 0x200000).
//   - The bounds (not for 0x400000): touching (state_bounds non-zero) under rule 0x02, place_action_flags 0x60 clear,
//     for move flag 0x100: a rope break (holder's 0x04; under rule 0x10000 only with a C button pressed, and
//     then point_rule_deduct(held, 0) and hud_rope_break_message when 0x800A4048 is 4; else
//     hud_rope_break_message with both role_flags 0x08).
//   - Once the holder's 0x20 is set: hud_caption_clear for a submission that ended neither by a rope break
//     (0x04) nor by a give-up (0x08), with both role_flags 0x08; the holder's 0x02 with (rule 0x100 or
//     place_action_flags 0x08) sets +0x72 0x08; the end
//     animation: the holder's style + 7 (0x10), + 5 (0x208), + 3 the rest (mode 0).
// - Step 2: the bounds as 0x4B's.
//   - After a give-up end_flags 0x20 at a frame of the holder's animation event list (anim_events_ptr) whose
//     kind is 2, or at the end (unless 0x21).
//   - The holder's 0x200 at frame 40: 100 spirit, torn_mask_apply and (bonus_flags 0x02) blood_stamp_apply.
//   - At the end down (place_action_flags 0x20, move flag 0x04 or end_flags 0x01) or 0x33 (pose_flags 0x10), then
//     move_aftermath_check unless end_flags & 3 is 1.
// No Mercy: state_49_held (0x80137364).
// - Hold bits are +0x72 0x06 / 0x20 (No Mercy action_flags 0x180 / 0x400); no guest-referee (match type 0x80000)
//   checks anywhere.
// - The in-ring test is place_action_flags 0x08 or rule 0x100 (No Mercy location 0x01 or rule 0x4000) and the
//   both-in-play bit role_flags 0x08 (No Mercy 0x10); end-bit masks are 0x21F (No Mercy 0x1F).
// - The escape path adds +0x72 0x08.
// - The give-up checks run with escape below 5 each frame (No Mercy: every 31 frames after the damage,
//   spirit and region only) and add the trait chance (trait StyleShoot, meter_flags 0x04, chance 250), the
//   +0x72 0x08 requirement, and the move flag 0x4000 / attrs 0x8000000 chance_roll 14 path (bonus_flags
//   0x01, holder 0x200).
// - The damage every 31 frames is one call apply_damage(holder, holder, w) (No Mercy hit_move_copy +
//   apply_damage) followed by a one-time chance_roll 8 give-up under rules 0x10 / 0x08.
// - The crawl does not need rule 0x02.
// - The rope break is state_bounds touching (No Mercy: 19 body / model points beyond 230) with the rule
//   0x10000 C-button / point_rule_deduct variant and hud_rope_break_message for the message.
// - At the end-animation start hud_caption_clear is called where No Mercy calls an empty function (nullsub_hud_c
//   0x800E1510), and the +0x72 0x08 for an escape is new; the end animation uses 0x208 for + 5 (No Mercy 0x08).
// - Step 2 has no submission_fall, sfx, fall_count_add or move_table_break: a give-up only sets end_flags
//   0x20 at an event-2 frame (or at the end); the frame-40 spirit / torn_mask_apply / blood_stamp_apply branch is
//   new.
// - The end has no rule 0x80000 stand-up and no misc_flags 0x800, and lies down for place_action_flags 0x20 / move flag
//   0x04 / end_flags 0x01 only (No Mercy also location 0x3C4 and state_flags 0x08).
void state_4C_held(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *holder = ctx->rec_a;
    u32 damage_clock = 0x8016BF00 + 4u * (u32)(s32)w->slot;  // the hold damage clock (No Mercy's A_HOLD_TICK)
    switch (w->state_step) {
    case 0: {
        u8 held_bits = w->hold_flags;
        w->hold_flags = held_bits | (hold_flags::Held | hold_flags::BreakUpTarget);  // held bits (No Mercy action_flags 0x180 here)
        if (mem_u32(holder->move + 0x1C) & 8)
            w->hold_flags = held_bits | (hold_flags::Held | hold_flags::BreakUpTarget | hold_flags::NoPartnerSave);
        wrestler_set_anim(w, move_anim_id(holder, 1), 1);
        mem_w32(damage_clock, 0);
        w->escape = (s16)escape_time(w, holder, 3);  // No Mercy's escape_time
        mash_count(w, 0, 0);
        if ((mem_u32(holder->move + 0x1C) & 0x80) && ((g_match_rules & match_rules::FallsCountAnywhere) || (w->place_action_flags & place_action_flags::InRing)) &&
            (w->role_flags & holder->role_flags & role_flags::Legal))
            hud_caption_show(4, 0);  // No Mercy's hud_bell_message_set(4, 0)
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        u8 held_bits = w->hold_flags;
        w->hold_flags = held_bits | (hold_flags::Held | hold_flags::BreakUpTarget);
        if (mem_u32(holder->move + 0x1C) & 8)
            w->hold_flags = held_bits | (hold_flags::Held | hold_flags::BreakUpTarget | hold_flags::NoPartnerSave);
        recover_tick(w, ctx->pressed);
        if (w->escape < 0) {
            if (ctx->stick_pushed) {
                if ((g_match_rules & match_rules::FallsCountAnywhere) || (w->place_action_flags & place_action_flags::InRing))
                    w->hold_flags |= 8;
                w->escape = 0;
            }
            if (w->escape < 0) {
                u16 holder_flags = holder->state_flags;
                if (!(holder_flags & state_flags::HoldOutcome))
                    holder->state_flags = holder_flags | state_flags::Escaped;  // escaped
            }
        }
        if (w->escape < 5) {
            u16 holder_flags = holder->state_flags;
            if (!(holder_flags & state_flags::StickPushed) && !(holder_flags & state_flags::HoldOutcome)) {
                u32 rules = g_match_rules;
                if ((rules & match_rules::Submission) && (mem_u32(holder->move + 0x1C) & 0x80) && (w->role_flags & holder->role_flags & role_flags::Legal) &&
                    ((rules & match_rules::FallsCountAnywhere) || (w->place_action_flags & place_action_flags::InRing))) {
                    if ((mem_u32(holder->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (holder->meter_flags & meter_flags::FinisherMode) && chance_check(250)) {
                        w->hold_flags |= 8;
                        w->state_flags |= state_flags::Defeated;
                        holder->state_flags |= state_flags::Defeated;
                    }
                    if (w->spirit < 91) {
                        // The condition of the region the hold works on (move byte 12).
                        f32 region = wf<f32>(w, 0x2A4 + 4 * (s32)mem_s8(holder->move + 12));
                        if ((f64)region <= 0.0 && (w->hold_flags & 8)) {
                            w->state_flags |= state_flags::Defeated;
                            holder->state_flags |= state_flags::Defeated;
                        }
                    }
                }
                u32 move_rec = holder->move;
                if ((mem_u32(move_rec + 0x1C) & 0x4000) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::MaskCanTear) &&
                    !(w->bonus_flags & bonus_flags::MaskTorn) && !(w->state_flags & 0x400)) {
                    u16 own_flags = w->state_flags;
                    f32 region = wf<f32>(w, 0x2A4 + 4 * (s32)mem_s8(move_rec + 12));
                    if ((f64)region <= 0.0) {
                        w->state_flags = own_flags | 0x400;
                        if (chance_roll(w, nullptr, 14)) {
                            w->bonus_flags |= bonus_flags::MaskTorn;
                            holder->state_flags |= state_flags::MaskTorn;
                        }
                    }
                }
            }
        }
        s32 ticks = mem_s32(damage_clock) + 1;
        mem_w32(damage_clock, (u32)ticks);
        if (!(ticks < 31)) {
            apply_damage(holder, holder, w);  // the hold's damage (No Mercy hit_move_copy + apply_damage)
            mem_w32(damage_clock, 0);
            u16 holder_flags = holder->state_flags;
            if (!(holder_flags & state_flags::StickPushed) && !(holder_flags & state_flags::HoldOutcome)) {
                u16 own_flags = w->state_flags;
                if (!(own_flags & 0x80)) {
                    w->state_flags = own_flags | 0x80;  // the one-time give-up roll is used
                    u32 rules = g_match_rules;
                    if ((rules & match_rules::Submission) && (rules & match_rules::Knockout) && (mem_u32(holder->move + 0x1C) & 0x80) &&
                        ((rules & match_rules::FallsCountAnywhere) || (w->place_action_flags & place_action_flags::InRing)) && (w->role_flags & holder->role_flags & role_flags::Legal) &&
                        chance_roll(w, nullptr, 8)) {
                        w->state_flags |= state_flags::Defeated;
                        holder->state_flags |= state_flags::Defeated;
                    }
                }
            }
        }
        if (!(mem_u32(holder->move + 0x1C) & 0x200000) && (ctx->pressed & (btn::A | btn::B | btn::L | btn::R | btn::CButtons)))
            ground_hold_crawl(w, holder, ctx->buttons);
        if (!(mem_u32(holder->move + 0x1C) & 0x400000)) {
            u32 touching = state_bounds(w, holder, nullptr, 0);
            w->wall_dirs = touching;
            if (touching != 0) {
                u16 holder_flags = holder->state_flags;
                u32 rules = g_match_rules;
                if (!(holder_flags & state_flags::HoldOutcome) && (rules & match_rules::RopeBreak) && !(w->place_action_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)) && (mem_u32(holder->move + 0x1C) & 0x100)) {
                    u32 point_rule_bit = rules & match_rules::PointRule;
                    if (point_rule_bit == 0 || (ctx->pressed & btn::CButtons)) {
                        holder->state_flags = holder_flags | state_flags::RopeBreak;  // rope break
                        if (point_rule_bit != 0) {
                            point_rule_deduct(w, 0);  // a1 = 0: point_rule_deduct takes a kind (0 / 1 / 2), not a second record
                            if (mem_s8(A_ROPE_BREAK_OPTION) == 4)  // ?
                                hud_rope_break_message();
                        } else if (w->role_flags & holder->role_flags & role_flags::Legal) {
                            hud_rope_break_message();
                        }
                    }
                }
            }
        }
        u16 holder_flags = holder->state_flags;
        if (!(holder_flags & state_flags::Ending))
            return;
        if ((mem_u32(holder->move + 0x1C) & 0x80) && !(holder_flags & (state_flags::RopeBreak | state_flags::Defeated)) && (w->role_flags & holder->role_flags & role_flags::Legal))
            hud_caption_clear();
        if ((holder->state_flags & state_flags::Escaped) && ((g_match_rules & match_rules::FallsCountAnywhere) || (w->place_action_flags & place_action_flags::InRing)))
            w->hold_flags |= 8;
        holder_flags = holder->state_flags;
        s32 style;
        if (holder_flags & state_flags::BrokenUp)
            style = 7;
        else
            style = (holder_flags & (state_flags::Defeated | state_flags::MaskTorn)) ? 5 : 3;
        wrestler_set_anim(w, move_anim_id(holder, style), 0);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 2:
        if (!(mem_u32(holder->move + 0x1C) & 0x400000) || w->anim_player[17] < w->anim_frame)
            state_bounds(w, holder, nullptr, 0);
        if (w->state_flags & state_flags::Defeated) {
            // The holder's animation's 8 (frame, kind) event pairs; a kind-2 event at this frame is
            // the give-up (end_flags 0x20). Frame 0 entries are skipped.
            u32 event = anim_events_ptr(holder->anim_id);
            for (s32 k = 0; k < 8; k++, event += 2) {
                u8 frame = mem_u8(event);
                if (frame != 0 && frame == w->anim_frame && mem_u8(event + 1) == 2)
                    w->end_flags |= end_flags::Submitted;
            }
            if (w->anim_frames_left <= 0) {
                u16 ends = w->end_flags;
                if (!(ends & (end_flags::Out | end_flags::Submitted)))
                    w->end_flags = ends | end_flags::Submitted;
            }
        }
        if ((holder->state_flags & state_flags::MaskTorn) && w->anim_frame == 40) {
            wrestler_add_spirit(w, 100);
            // ? The asm reads ctx +2 as an s16: the low half of ctx->slot.
            torn_mask_apply((s16)ctx->slot);
            if (w->bonus_flags & bonus_flags::Bled)
                blood_stamp_apply((s16)ctx->slot);
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if ((w->place_action_flags & place_action_flags::OnFloor) || (mem_u32(holder->move + 0x1C) & 4) || (w->end_flags & end_flags::Out)) {
            wrestler_settle_pose(w);
        } else {
            w->pose_flags |= pose_flags::SettleGetUp;
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle
        }
        // The original reads end_flags with the two bytes after it as one word: (word & 0x30000) is
        // end_flags & 3.
        if ((((u32)w->end_flags << 16 | (u32)w->role_flags << 8 | w->dive_flags) & 0x30000) != 0x10000)
            move_aftermath_check(holder, holder, w, 2);
        return;
    default:
        return;
    }
}

// N64 0x80148360: the held wrestler crawls for the ropes (a press in the ground hold).
// - With the holder's place_action_flags 0x08 (in the ring) both move toward the nearest side of the ring, by the
//   larger of |x| and |z| of the held wrestler's position (x on a tie), toward its sign.
// - The step: 2.5 scaled by the held wrestler's condition (in state 0x4C the hold's region x 0.02, else
//   regions 0 + 1 x 0.01), a quarter of that in state 0x61 when the holder's meter_flags 0x04 is set
//   (wrestler_translate_xyz on each).
// - d-pad right / left (0x100 / 0x200) also turn both by +11 / -11 and swing the held wrestler's x / z round
//   the holder.
// No Mercy: ground_hold_crawl (0x80137B6C).
// - The in-ring test is place_action_flags 0x08 (No Mercy location 0x01).
// - The 2.5 step is scaled by the region condition (new) and quartered in state 0x61 with the holder's
//   meter_flags 0x04 (new); the move is wrestler_translate_xyz (No Mercy wrestler_translate).
// - The swing takes the offset from vec_xz_within (No Mercy vec_sub) and writes the turned x / z straight
//   into the held wrestler's position (No Mercy translates it by the difference, keeping y).
void ground_hold_crawl(Wrestler *held, Wrestler *holder, u16 buttons) {
    if (!(holder->place_action_flags & place_action_flags::InRing))
        return;
    f32 abs_x = absf(held->pos.x);
    f32 abs_z = absf(held->pos.z);
    s32 side;
    if (abs_z <= abs_x)
        side = (held->pos.x < 0.0f) ? ring_side::Left : ring_side::Right;
    else
        side = (held->pos.z < 0.0f) ? ring_side::Near : ring_side::Far;
    Vec4 step;  // x, y, z the step; reused (all four) as vec_xz_within's output below
    step.z = 0.0f;
    step.x = 0.0f;
    step.y = 0.0f;
    switch (side) {
    case ring_side::Far: step.z = 2.5f; break;
    case ring_side::Right: step.x = 2.5f; break;
    case ring_side::Near: step.z = -2.5f; break;
    case ring_side::Left: step.x = -2.5f; break;
    }
    f32 scale;
    if (held->state == state::GroundHoldDefender) {  // 0x4C, held in a ground hold: the region the hold works on
        f32 region = wf<f32>(held, 0x2A4 + 4 * (s32)mem_s8(holder->move + 12));
        scale = (f32)((f64)region * 0.02);
    } else {
        scale = (f32)((f64)(held->region[0] + held->region[1]) * 0.01);
    }
    f32 dx = step.x * scale;
    f32 dz = step.z * scale;
    step.x = dx;
    step.z = dz;
    if (held->state == state::MountDefender && (holder->meter_flags & meter_flags::FinisherMode)) {  // ? state 0x61
        step.x = (f32)((f64)dx * 0.25);
        step.z = (f32)((f64)dz * 0.25);
    }
    wrestler_translate_xyz(held, (const Vec3 *)&step);
    wrestler_translate_xyz(holder, (const Vec3 *)&step);
    s32 turn = (buttons & btn::DRight) ? 11 : 0;
    if (buttons & btn::DLeft)
        turn = -11;
    if (turn == 0)
        return;
    held->facing = angle_add(held->facing, turn);
    holder->facing = angle_add(holder->facing, turn);
    // x dx, y the distance, z dz (holder -> held), w the angle; the radius 0 test result is unused.
    vec_xz_within(&holder->pos, &held->pos, 0.0f, &step);
    point_at_offset(&holder->pos, (const Vec3 *)&step, turn, (Vec3 *)&step);
    held->pos.x = step.x;
    held->pos.z = step.z;
}

// N64 0x800EF698: shows caption `kind`.
// - Kind 9 first records `value` (0x8015B7D2):
//   - 0 or less forgets the value shown (0x8015B7D4 = -1);
//   - otherwise the caption becomes kind 11, and a value not already shown is recorded and queues its message
//     unless one is playing (0x8015D780): 0x801517F4 with sprite base (value - 1) * 4 while below the limit for
//     option 0x8009FDC4 (table 0x8015201C), else 0x8015183C; 0x8015B7D0 is cleared.
// - Then, with 0x8016C016 set, the caption is started at its sequence's first entry (glyph, time, row, flags
//   0x80159C8A cleared); without it, the caption is cleared (hud_caption_clear).
void hud_caption_show(s16 kind, s16 value) {
    s32 caption_kind = kind;  // a3: the caption kind written below
    if (kind == hud_caption::Start) {
        // No Mercy's hud_bell_message_set (0x80117EB0) kind 9, with hud_message_refresh inline
        mem_w16(A_MSG_REFRESH_VALUE, (u16)value);
        if (value <= 0) {
            mem_w16(A_MSG_REFRESH_SHOWN, 0xFFFF);
        } else {
            caption_kind = hud_caption::RoundStart;  // set in a branch delay slot: both ways past here use caption 11
            if (value != mem_s16(A_MSG_REFRESH_SHOWN)) {
                mem_w16(A_MSG_REFRESH_SHOWN, (u16)value);
                if (value == 0) {
                    // ? never reached (value > 0 here); kept as the asm has it
                    if (mem_u32(A_MSG_PTR) == 0) {
                        mem_w32(A_MSG_PTR, A_MSG_REFRESH_SCRIPT);
                        mem_w16(A_MSG_FILE_BASE, 0);
                    }
                } else if (value < mem_s8(0x8015201C + (s32)mem_s8(A_ROUND_COUNT_OPTION))) {
                    if (mem_u32(A_MSG_PTR) == 0) {  // the first message wins
                        mem_w32(A_MSG_PTR, 0x801517F4);
                        mem_w16(A_MSG_FILE_BASE, (u16)((s32)(s16)(value - 1) << 2));
                    }
                } else {
                    if (mem_u32(A_MSG_PTR) == 0) {
                        mem_w32(A_MSG_PTR, 0x8015183C);
                        mem_w16(A_MSG_FILE_BASE, 0);
                    }
                }
                mem_w16(A_MSG_REFRESH_TIMER, 0);
            }
        }
    }
    if (mem_s16(A_HUD_CAPTIONS_ON) != 0) {  // ? a HUD word next to the HUD hold (0x8016C010); what it means is not known
        s32 kind_index = (s8)caption_kind;
        u32 sequence = mem_u32(A_HUD_CAPTION_SEQS + 4 * kind_index);  // the kind's sequence
        mem_w8(A_HUD_CAPTION_KIND, (u8)caption_kind);
        mem_w8(A_HUD_CAPTION_STEP, 0);
        u8 first = mem_u8(sequence + 1);  // the low byte of the first s16 entry
        u32 frame_table = mem_u32(A_HUD_CAPTION_FRAMES + 4 * kind_index);
        s32 glyph = (s32)(s8)(first + 88) / 2;
        mem_w8(A_HUD_CAPTION_GLYPH, (u8)glyph);
        mem_w8(A_HUD_CAPTION_TIMER, mem_u8(frame_table));
        mem_w16(A_HUD_CAPTION_Y, glyph < 5 ? 80 : 111);
        mem_w16(A_HUD_CAPTION_FLAGS, 0);
    } else {
        hud_caption_clear();
    }
}
}  // namespace vpw2
