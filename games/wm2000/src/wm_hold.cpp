// wm_hold.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hold.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800F1B24: handler of state 0x4B (hold): passes the context block (0x801588F0) to its worker (0x801424F4,
// named state_4B_ground_hold_attacker_body in the symbols).
// No Mercy: state_48_hold (0x80137044). The body is not here: it is the worker 0x801424F4.
void state_4B_ground_hold_attacker() {
    state_4B_ground_hold_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x801424F4: the worker of state 0x4B (state_4B_ground_hold_attacker passes the context block): holding a hold.
// No Mercy: state_48_hold (0x80137044). Takes the context block's address. What differs:
// - The hold flags are the byte +0x58 (0x05, 0x20 for record flag 0x08) where No Mercy has action_flags 0x140 / 0x400.
// - Step 1: a give-up (0x08) only clears 0x10 (No Mercy rewrites the whole word on both); the end test reads
//   +0x420 as a word and goes on when the animation ran out or 0x10 is set without 0x08; the end needs any of
//   0x21F (No Mercy 0x1F); the end animation's + 4 is for 0x208 (No Mercy 0x08).
// - Step 2 has no move_table_break.
// - The bounds' result goes to +0x88 (s32).
// The steps:
// - Step 0: +0x58 0x05, the hold move 292 + the follow-up byte (0x8009C530, 548 by move_slot, by move_num),
//   its style animation (mode 1), +0x58 0x20 for record flag 0x08.
// - Step 1: +0x58 0x05 (0x25 with record flag 0x08); the stick (stick_pushed) sets state_flags 0x100, else
//   clears it; the bounds (unless record flag 0x400000); with none of 0x21F, R or match_play_stopped lets go
//   (0x01 on both); 0x08 clears 0x10; at the end with any of 0x21F: 0x20, the end animation style + 6 for
//   0x10, + 4 for 0x208, + 2 otherwise (state 0x47 adds to anim_id instead: never here), mode 0.
// - Step 2: the bounds (with record flag 0x400000 only past the player's byte +0x11); at the end
//   anim_end_apply, unpaired, 3 spirit below 49 health, then the settle (record flag 0x02 or state_flags
//   0x10) or state 0x33.
void state_4B_ground_hold_attacker_body(u32 ctx) {
    (void)ctx;  // read only through the globals below (ctx +0x08 / +0x0C / +0x1E / +0x24)
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        w->hold_flags |= (hold_flags::Holding | hold_flags::BreakUpTarget);  // holding (No Mercy action_flags 0x140)
        s32 slot = (s8)w->move_slot;
        wrestler_start_move(w, slot, mem_u8(A_MOVE_FOLLOWUP + 548u * (u32)slot + (u32)(s32)w->move_num) + 292);  // wrestler_start_move
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        if (mem_u32(w->move + 0x1C) & 0x8)  // the move record's flags
            w->hold_flags |= hold_flags::NoPartnerSave;  // No Mercy action_flags 0x400 (no partner save)
        break;
    }
    case 1: {
        u8 hold_flags = w->hold_flags;
        w->hold_flags = hold_flags | (hold_flags::Holding | hold_flags::BreakUpTarget);
        if (mem_u32(w->move + 0x1C) & 0x8)
            w->hold_flags = hold_flags | (hold_flags::Holding | hold_flags::BreakUpTarget | hold_flags::NoPartnerSave);
        if ((s16)g_cur_stick_pushed != 0)  // the stick pushed
            w->state_flags |= state_flags::StickPushed;
        else
            w->state_flags &= (u16)~state_flags::StickPushed;
        if (!(mem_u32(w->move + 0x1C) & 0x400000))
            w->wall_dirs = (u32)((s32)state_bounds(w, g_cur_opponent, nullptr, 0));  // No Mercy's wall_dirs
        if (!(w->state_flags & state_flags::HoldOutcome)) {
            if ((g_cur_pressed & btn::R) || (u8)match_play_stopped()) {
                w->state_flags |= state_flags::LetGo;  // let go
                g_cur_opponent->state_flags |= state_flags::LetGo;
            }
        }
        if (w->state_flags & state_flags::Defeated)  // gave up
            w->state_flags &= (u16)~state_flags::BrokenUp;
        // The original reads +0x420 as a word (lw) and masks 0x180000: state_flags (the upper half) & 0x18.
        if (w->anim_frames_left > 0 && (w->state_flags & (state_flags::Defeated | state_flags::BrokenUp)) != state_flags::BrokenUp)
            return;
        u16 flags = w->state_flags;
        if (!(flags & state_flags::HoldOutcome))
            return;
        flags |= state_flags::Ending;  // ending
        w->state_flags = flags;
        s32 style_offset;
        if (flags & state_flags::BrokenUp)
            style_offset = 6;
        else if (flags & (state_flags::Defeated | state_flags::MaskTorn))
            style_offset = 4;
        else
            style_offset = 2;
        s32 anim;
        if (w->state == state::PinAttacker)  // 0x47 (pin attacker): the pin handler's test, never true here
            anim = style_offset + (u16)w->anim_id;
        else
            anim = move_anim_id(w, (s16)style_offset);
        wrestler_set_anim(w, (s16)anim, 0);
        break;
    }
    case 2:
        if (!(mem_u32(w->move + 0x1C) & 0x400000) || w->anim_player[17] < w->anim_frame)  // player byte +0x11
            state_bounds(w, g_cur_opponent, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_unpair(w);
        if (wrestler_health_eff(w) < 49)
            wrestler_add_spirit(w, 3);
        if ((mem_u32(w->move + 0x1C) & 0x2) || (w->state_flags & state_flags::BrokenUp))
            wrestler_settle_pose(w);  // settle (No Mercy wrestler_settle_pose)
        else
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle (No Mercy wrestler_set_state_now)
        return;
    default:
        return;
    }
    w->state_step++;
}

// N64 0x80143000: the held wrestler's crawl toward the ropes in a ground hold.
// No Mercy: ground_hold_crawl (0x80137B6C). What differs:
// - No in-ring test of the holder here.
// - The swing turns the holder-to-held offset (vec_xz_within's dx / dz) in place and writes the held
//   wrestler's pos x / z directly (No Mercy translates it by the difference, which moves its points too).
// The steps:
// - Both move 2.5 toward the nearest side of the ring (by the larger of |x| and |z| of the held wrestler's
//   position, x on a tie, toward its sign).
// - D-pad right / left (0x100 / 0x200) turn both by +11 / -11 and swing the held wrestler round the holder.
void ground_hold_crawl(Wrestler *held, Wrestler *holder, u16 buttons) {
    f32 abs_x = absf(held->pos.x);
    f32 abs_z = absf(held->pos.z);
    s32 side;
    if (abs_z <= abs_x)
        side = (held->pos.x < 0.0f) ? ring_side::Left : ring_side::Right;
    else
        side = (held->pos.z < 0.0f) ? ring_side::Near : ring_side::Far;
    // One 16-byte stack buffer: the step (x, y, z), then vec_xz_within's {dx, dist, dz, angle}.
    f32 buf[4];
    buf[2] = 0.0f;
    buf[0] = 0.0f;
    buf[1] = 0.0f;  // ? y is not written by the original (wrestler_translate_xz reads x / z only)
    buf[3] = 0.0f;  // ? not written before vec_xz_within either
    Vec3 *delta = (Vec3 *)buf;
    switch (side) {
    case ring_side::Far:
        delta->z = 2.5f;
        break;
    case ring_side::Right:
        delta->x = 2.5f;
        break;
    case ring_side::Near:
        delta->z = -2.5f;
        break;
    case ring_side::Left:
        delta->x = -2.5f;
        break;
    default:
        break;
    }
    wrestler_translate_xz(held, delta);    // translate (No Mercy wrestler_translate)
    wrestler_translate_xz(holder, delta);
    s32 turn = (buttons & btn::DRight) ? 11 : 0;
    if (buttons & btn::DLeft)
        turn = -11;
    if (turn == 0)
        return;
    held->facing = angle_add(held->facing, turn);  // angle_add
    holder->facing = angle_add(holder->facing, turn);
    vec_xz_within(&holder->pos, &held->pos, 0.0f, buf);  // the offset holder -> held into buf (a2 = 0)
    point_at_offset(&holder->pos, delta, turn, delta);   // turned in place round the holder
    held->pos.x = buf[0];
    held->pos.z = buf[2];
}

// N64 0x800F1B44: state 0x4C, held in a ground hold: the handler only passes the context block (0x801588F0) to its
// worker (0x80142814, named state_4C_ground_hold_defender_body in the symbols).
// No Mercy: state_49_held (0x80137364). The body is not here: it is the worker 0x80142814.
void state_4C_ground_hold_defender() {
    state_4C_ground_hold_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x80142814: the worker of state 0x4C (state_4C_ground_hold_defender passes the context block,
// 0x801588F0): held in a hold.
// No Mercy: state_49_held (0x80137364). Takes the context block's address (No Mercy's handler itself). What
// differs:
// - The flags are a byte at +0x58 (0x06, 0x26 for move flag 0x08); no guest-referee tests.
// - The escape uses the context's stick_pushed with byte +0x58 0x08.
// - The damage clock is an s16 (0x80166D50); the damage is apply_damage (a, a, w) with no hit_move_copy.
// - The submission give-up tests an s8 region (+0x414 + move +0x0C), a set byte +0x58 0x08 and both
//   state_flags 0x08 (no fall bit 0x400).
// - A mask-tear path (move flag 0x4000, attribute 0x04000000, +0x5B, chance_roll 13: the holder's 0x200, no
//   give-up) and a random give-up tried at one damage tick only (chance_roll 7; state_flags 0x80 marks it).
// - The crawl needs place_action_flags 0x08 and A / B / L / R only.
// - The rope break needs state_bounds' result, not place_action_flags 0x20, and counts the stat 86 and hit_move_copy
//   (stats_count_landed) with no body-point test.
// - Step 2 ends the fall through the animation's event-2 entries (end_flags 0x20), and a frame-40 spirit
//   refill for 0x200.
// The steps:
// - Step 0: byte +0x58 |= 0x06 (0x26 for move flag 0x08), the holder's style + 1 (mode 1), the damage clock
//   cleared, escape = escape_time(w, a, 3), mash_count; a submission (move flag 0x80) in the ring (or rule
//   0x100) with both legal calls hud_caption_show(4).
// - Step 1:
//   - The +0x58 bits as step 0; recover_tick; escape below 0: with stick_pushed set, escape 0 (and +0x58 0x08 in the
//     ring or under rule 0x100); still below 0, the holder's state_flags 0x02 unless an outcome is set.
//   - Escape under 5 with no outcome on the holder (and not its 0x100): a submission with rule 0x10, both legal,
//     in the ring (or rule 0x100), spirit under 91, the region at 0 or below and +0x58 0x08 gives up (both
//     0x08); move flag 0x4000 with attribute word +0x30 bit 0x04000000, +0x5B bit 0x01 clear, state_flags
//     0x400 clear and the region at 0 or below: state_flags 0x400, and on chance_roll 13 +0x5B 0x01 and the
//     holder's 0x200.
//   - Every 31 frames apply_damage(a, a, w); with no outcome yet and w's 0x80 clear, w's 0x80; then for a
//     submission under rule 0x08: outside the ring without rule 0x100 the crawl is skipped; else both legal,
//     spirit under 91 and chance_roll 7 give up (both 0x08).
//   - In the ring A / B / L / R crawl (ground_hold_crawl; not for move flag 0x200000).
//   - The bounds (not for move flag 0x400000); when they hold w back with no outcome, rule 0x02, not location
//     0x20 and move flag 0x100: the holder's 0x04 (rope break), stats_slot_count 86, stats_count_landed, and with both
//     legal hud_rope_break_message.
//   - Once the holder's 0x20 is set: hud_caption_clear for an unbroken submission with both legal; holder 0x02 in
//     the ring (or rule 0x100) sets +0x58 0x08; the holder's style + 7 (0x10), + 5 (0x208) or + 3 (mode 0).
// - Step 2: the bounds as step 1 (or past the +0x439 frame); after a give-up (0x08) end_flags 0x20 at an
//   event-2 frame of the holder's animation (or at the end unless end_flags 0x21); the holder's 0x200 at frame
//   40: spirit 100, face_alt_apply, blood_stamp_apply for +0x5B 0x02; at the end anim_end_apply, then down
//   (wrestler_settle_pose: place_action_flags 0x20, move flag 0x04, state_flags 0x01 or end_flags 0x01) or settle
//   (pose_flags 0x10, state 0x33), then move_aftermath_check unless end_flags & 3 == 1.
void state_4C_ground_hold_defender_body(u32 ctx) {
    (void)ctx;  // the context block (0x801588F0): +0x00 slot, +0x08 self, +0x0C opponent, +0x1C / +0x1E / +0x24
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *a = g_cur_opponent;  // ctx +0x0C: the holder
    switch (w->state_step) {
    case 0: {
        u8 hold_flags = w->hold_flags;  // +0x58: No Mercy's action_flags (held)
        w->hold_flags = hold_flags | (hold_flags::Held | hold_flags::BreakUpTarget);
        if (mem_u32(a->move + 0x1C) & 0x8)  // the holder's move record flags
            w->hold_flags = hold_flags | (hold_flags::Held | hold_flags::BreakUpTarget | hold_flags::NoPartnerSave);
        wrestler_set_anim(w, move_anim_id(a, 1), 1);
        mem_w16(0x80166D50 + 2u * (u32)(s32)g_cur_slot, 0);  // the damage clock (No Mercy A_HOLD_TICK)
        w->escape = escape_time(w, a, 3);  // escape time (No Mercy escape_time)
        mash_count(w, 0, 0);
        if ((mem_u32(a->move + 0x1C) & 0x80) && ((g_match_rules & match_rules::FallsCountAnywhere) || (w->place_action_flags & place_action_flags::InRing)) &&
            (w->role_flags & a->role_flags & role_flags::Legal))
            hud_caption_show(hud_caption::SubmissionHold);  // No Mercy hud_bell_message_set(4)
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        u8 hold_flags = w->hold_flags;
        w->hold_flags = hold_flags | (hold_flags::Held | hold_flags::BreakUpTarget);
        if (mem_u32(a->move + 0x1C) & 0x8)
            w->hold_flags = hold_flags | (hold_flags::Held | hold_flags::BreakUpTarget | hold_flags::NoPartnerSave);
        recover_tick(w, g_cur_pressed);
        if (w->escape < 0) {
            if (g_cur_stick_pushed != 0) {  // read as lh (ctx +0x24); only tested for zero
                if ((g_match_rules & match_rules::FallsCountAnywhere) || (w->place_action_flags & place_action_flags::InRing))
                    w->hold_flags |= hold_flags::EscapeReached;
                w->escape = 0;
            }
            if (w->escape < 0 && !(a->state_flags & state_flags::HoldOutcome))
                a->state_flags |= state_flags::Escaped;  // mashed out
        }
        if (w->escape < 5) {
            u16 holder_flags = a->state_flags;
            if (!(holder_flags & state_flags::StickPushed) && !(holder_flags & state_flags::HoldOutcome)) {
                u32 rules = g_match_rules;
                u32 hold_move = a->move;
                if ((rules & match_rules::Submission) && (mem_u32(hold_move + 0x1C) & 0x80) && (w->role_flags & a->role_flags & role_flags::Legal) &&
                    ((rules & match_rules::FallsCountAnywhere) || (w->place_action_flags & place_action_flags::InRing)) && w->spirit < 91 &&
                    wf<s8>(w, 0x414 + (u32)(s32)mem_s8(hold_move + 0x0C)) <= 0 && (w->hold_flags & hold_flags::EscapeReached)) {
                    // The submission: the region the move works on (s8 at +0x414 + the move's +0x0C) is spent.
                    w->state_flags |= state_flags::Defeated;
                    a->state_flags |= state_flags::Defeated;
                }
                hold_move = a->move;
                if ((mem_u32(hold_move + 0x1C) & 0x4000) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::MaskCanTear) &&
                    !(w->bonus_flags & bonus_flags::MaskTorn)) {
                    u16 flags = w->state_flags;
                    if (!(flags & 0x400) && wf<s8>(w, 0x414 + (u32)(s32)mem_s8(hold_move + 0x0C)) <= 0) {
                        w->state_flags = flags | 0x400;
                        if ((u8)chance_roll(w, nullptr, 13)) {
                            w->bonus_flags |= bonus_flags::MaskTorn;
                            a->state_flags |= state_flags::MaskTorn;
                        }
                    }
                }
            }
        }
        u32 clock = 0x80166D50 + 2u * (u32)(s32)g_cur_slot;
        mem_w16(clock, (u16)(mem_u16(clock) + 1));
        bool skip_crawl = false;
        if (!(mem_s16(clock) < 31)) {
            apply_damage(a, a, w);
            mem_w16(clock, 0);
            u16 holder_flags = a->state_flags;
            if (!(holder_flags & state_flags::StickPushed) && !(holder_flags & state_flags::HoldOutcome)) {
                u16 flags = w->state_flags;
                if (!(flags & 0x80)) {
                    u32 rules = g_match_rules;
                    w->state_flags = flags | 0x80;
                    if ((rules & match_rules::Knockout) && (mem_u32(a->move + 0x1C) & 0x80)) {
                        if (!(rules & match_rules::FallsCountAnywhere) && !(w->place_action_flags & place_action_flags::InRing)) {
                            // ? the original branches past the crawl test here (to the bounds), not just past
                            // the give-up: kept literally.
                            skip_crawl = true;
                        } else if ((w->role_flags & a->role_flags & role_flags::Legal) && w->spirit < 91 &&
                                   (u8)chance_roll(w, nullptr, 7)) {
                            w->state_flags |= state_flags::Defeated;
                            a->state_flags |= state_flags::Defeated;
                        }
                    }
                }
            }
        }
        if (!skip_crawl && (w->place_action_flags & place_action_flags::InRing) && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R)) &&
            !(mem_u32(a->move + 0x1C) & 0x200000))
            ground_hold_crawl(w, a, g_cur_buttons);
        if (!(mem_u32(a->move + 0x1C) & 0x400000) && state_bounds(w, a, nullptr, 0)) {
            u16 holder_flags = a->state_flags;
            if (!(holder_flags & state_flags::HoldOutcome) && (g_match_rules & match_rules::RopeBreak) && !(w->place_action_flags & place_action_flags::OnFloor) &&
                (mem_u32(a->move + 0x1C) & 0x100)) {
                // The rope break.
                a->state_flags = holder_flags | state_flags::RopeBreak;
                stats_slot_count(w, 86);
                stats_count_landed(w);  // counts the move as landed
                a->state_flags |= state_flags::RopeBreak;
                if (w->role_flags & a->role_flags & role_flags::Legal)
                    hud_rope_break_message();
            }
        }
        u16 holder_flags = a->state_flags;
        if (!(holder_flags & state_flags::Ending))
            return;
        if ((mem_u32(a->move + 0x1C) & 0x80) && !(holder_flags & (state_flags::RopeBreak | state_flags::Defeated)) && (w->role_flags & a->role_flags & role_flags::Legal))
            hud_caption_clear();
        if ((a->state_flags & state_flags::Escaped) && ((g_match_rules & match_rules::FallsCountAnywhere) || (w->place_action_flags & place_action_flags::InRing)))
            w->hold_flags |= hold_flags::EscapeReached;
        holder_flags = a->state_flags;
        s32 style_offset;
        if (holder_flags & state_flags::BrokenUp)
            style_offset = 7;
        else
            style_offset = (holder_flags & (state_flags::Defeated | state_flags::MaskTorn)) ? 5 : 3;
        wrestler_set_anim(w, move_anim_id(a, style_offset), 0);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 2: {
        if (!(mem_u32(a->move + 0x1C) & 0x400000) || w->anim_player[17] < w->anim_frame)  // +0x439: pair frame
            state_bounds(w, a, nullptr, 0);
        if (w->state_flags & state_flags::Defeated) {
            // The holder animation's event list (8 two-byte entries: frame, kind): event 2 ends the hold.
            u32 event = anim_record_events(a->anim_id);
            for (s16 k = 0; k < 8; k++, event += 2) {
                u8 frame = mem_u8(event);
                if (frame != 0 && frame == w->anim_frame && mem_u8(event + 1) == 2)
                    w->end_flags |= end_flags::Submitted;
            }
            if (w->anim_frames_left <= 0 && !(w->end_flags & (end_flags::Out | end_flags::Submitted)))
                w->end_flags |= end_flags::Submitted;
        }
        if ((a->state_flags & state_flags::MaskTorn) && w->anim_frame == 40) {
            w->spirit = 100;
            face_alt_apply(g_cur_slot);
            if (w->bonus_flags & bonus_flags::Bled)
                blood_stamp_apply(g_cur_slot);
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if ((w->place_action_flags & place_action_flags::OnFloor) || (mem_u32(a->move + 0x1C) & 0x4) || (w->state_flags & state_flags::LetGo) || (w->end_flags & end_flags::Out)) {
            wrestler_settle_pose(w);  // down (No Mercy wrestler_settle_pose)
        } else {
            w->pose_flags |= pose_flags::SettleGetUp;
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // settle (0x33)
        }
        // The original reads the word at +0x4C (cage_flags, end_flags): & 3 is end_flags & 3.
        if ((w->end_flags & (end_flags::Out | end_flags::OutSettled)) != end_flags::Out)
            move_aftermath_check(a, a, w, 2);
        return;
    }
    default:
        return;
    }
}

}  // namespace wm2000
