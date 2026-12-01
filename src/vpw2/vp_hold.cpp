// vp_hold.cpp: see README.md. Ported by difference from src/nomercy/nm_hold.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80147830: holding a ground hold (state 0x4B; paired with 0x4C). Step 0: +0x72 0x05 and the
// hold move, 292 + the follow-up variant of the move just done (0x800A1BA0 by slot and move), its
// style animation (mode 1), +0x72 0x20 for move flag 0x08. Step 1 (held): +0x72 0x05 (0x25); the
// stick pushed (in_byte) sets state_flags 0x100; the bounds (unless move flag 0x400000); with no end
// bit (0x21F) yet, R pressed or func_800FB8A8 lets go (0x01, on the holder only); a give-up (0x08)
// clears 0x10; once the animation ran out, or with 0x10 set and 0x08 clear, and any end bit (0x21F),
// state_flags 0x20 and the end animation: style + 6 for 0x10, + 4 for 0x208, + 2 the rest (mode 0).
// Step 2: the bounds (with move flag 0x400000 only past anim_player[17]); at the end unpaired, 3
// spirit below 49 health, then lying down (move flag 0x02 or 0x10) or 0x33.
// No Mercy: state_48_hold (0x80137044). The hold bits are the byte +0x72 (0x05 / 0x20; No Mercy
// flags80 0x140 / 0x400); the end-bit mask is 0x21F (No Mercy 0x1F); the let-go sets 0x01 on the
// holder only (No Mercy on both); a give-up (0x08) clears 0x10 (No Mercy replaces the word with
// 0x08 / 0x408 and copies it to the held wrestler); the early end is 0x10 without 0x08 (No Mercy any
// 0x10); the + 4 end animation is for 0x208 (No Mercy 0x08); no finisher_effects in step 2.
void state_4B_hold(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        wf<u8>(w, 0x72) |= 5;  // hold bits (No Mercy flags80 0x140 here)
        s32 slot = (s8)w->move_slot;
        // The follow-up variant of the move just done, by slot (548 bytes each) and move.
        wrestler_start_move(w, slot, mem_u8(0x800A1BA0 + 548u * (u32)slot + (u32)(s32)w->move_num) + 292);
        wrestler_set_anim(w, anim_style(w, 0), 1);
        if (mem_u32(w->move + 0x1C) & 8)  // move flags
            wf<u8>(w, 0x72) |= 0x20;
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        u8 b = wf<u8>(w, 0x72);
        wf<u8>(w, 0x72) = b | 5;
        if (mem_u32(w->move + 0x1C) & 8)
            wf<u8>(w, 0x72) = b | 0x25;
        if (ctx->in_byte)  // the stick pushed
            w->state_flags |= 0x100;
        else
            w->state_flags &= 0xFEFF;
        if (!(mem_u32(w->move + 0x1C) & 0x400000))
            w->dpad_held = state_bounds(w, ctx->rec_a, nullptr, 0);
        if (!(w->state_flags & 0x21F) && ((ctx->pressed & 0x10) || func_800FB8A8()))
            w->state_flags |= 1;  // let go (R or func_800FB8A8, No Mercy's match_can_interrupt)
        u16 sf = w->state_flags;
        if (sf & 8)
            w->state_flags = sf & 0xFFEF;
        if (w->anim_frames_left > 0) {
            // ? The asm reads the word at +0x2B8 (partner_flags80, +0x2B9, state_flags): the mask only
            // keeps state_flags bits.
            u32 word = (u32)w->partner_flags80 << 24 | (u32)w->_unk2B9[0] << 16 | w->state_flags;
            if ((word & 0x18) != 0x10)
                return;
        }
        sf = w->state_flags;
        if (!(sf & 0x21F))
            return;
        sf |= 0x20;
        w->state_flags = sf;
        s32 v;
        if (sf & 0x10)
            v = 6;
        else
            v = (sf & 0x208) ? 4 : 2;
        // State 0x47 is the pin attacker (No Mercy 0x44): never true in this handler.
        s32 anim = (w->state == 71) ? v + w->anim_id : anim_style(w, v);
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
        if ((mem_u32(w->move + 0x1C) & 2) || (w->state_flags & 0x10))
            wrestler_settle_pose(w);
        else
            wrestler_set_state_now(w, 51);  // 0x33 settle
        return;
    default:
        return;
    }
}

// N64 0x80147B20: held in a ground hold (state 0x4C; paired with 0x4B). Step 0: +0x72 0x06 (0x26
// for the holder's move flag 0x08), the holder's style animation + 1 (mode 1), the damage clock
// (0x8016BF00 + 4 x slot) cleared, escape = func_80125B08 op 3, the mash counter reset; for a
// submission (move flag 0x80), with rule 0x100 or flags5c 0x08, with both flags_e9 0x08,
// func_800EF698(4, 0). Step 1: +0x72 as step 0; recover_tick; escape below 0 with the stick pushed:
// escape 0 (and +0x72 0x08 with rule 0x100 or flags5c 0x08); still below 0: the holder's 0x02 (no
// end bit yet). With escape below 5 and the holder's 0x100 and end bits (0x21F) clear: under rule
// 0x10, for a submission with both flags_e9 0x08 and (rule 0x100 or flags5c 0x08), the holder's
// attrs +0x30 bit 0x04 and flags_ee 0x04 give a 250 chance of a give-up (+0x72 0x08, 0x08 on both),
// and with spirit 90 or less, the region at or below 0 and +0x72 0x08 a give-up (0x08 on both);
// then for move flag 0x4000, own attrs +0x30 bit 0x8000000, bonus_flags 0x01 clear and own 0x400
// clear, the region at or below 0: own 0x400 and on chance_roll 14 bonus_flags 0x01 and the
// holder's 0x200. Every 31 frames func_801256C4(holder, holder, held), and once (own 0x80) under
// rules 0x10 and 0x08 for a submission with (rule 0x100 or flags5c 0x08) and both flags_e9 0x08,
// chance_roll 8 gives up (0x08 on both). A / B / L / R / C crawl (ground_hold_crawl; not for move
// flag 0x200000). The bounds (not for 0x400000): touching (state_bounds non-zero) under rule 0x02,
// flags5c 0x60 clear, for move flag 0x100: a rope break (holder's 0x04; under rule 0x10000 only with
// a C button pressed, and then apply_damage(held, 0) and func_800EF834 when 0x800A4048 is 4; else
// func_800EF834 with both flags_e9 0x08). Once the holder's 0x20 is set: func_800EFBAC for a
// submission not broken (0x0C) with both flags_e9 0x08; the holder's 0x02 with (rule 0x100 or
// flags5c 0x08) sets +0x72 0x08; the end animation: the holder's style + 7 (0x10), + 5 (0x208),
// + 3 the rest (mode 0). Step 2: the bounds as 0x4B's; after a give-up end_flags 0x20 at a frame of
// the holder's animation event list (func_800118C0) whose kind is 2, or at the end (unless 0x21);
// the holder's 0x200 at frame 40: 100 spirit, func_800140FC and (bonus_flags 0x02) func_80014594;
// at the end down (flags5c 0x20, move flag 0x04 or end_flags 0x01) or 0x33 (flags8a 0x10), then
// move_aftermath_check unless end_flags & 3 is 1.
// No Mercy: state_49_held (0x80137364). Hold bits are +0x72 0x06 / 0x20 (No Mercy flags80 0x180 /
// 0x400); no guest-referee (match type 0x80000) checks anywhere; the in-ring test is flags5c 0x08 or
// rule 0x100 (No Mercy location 0x01 or rule 0x4000) and the both-in-play bit flags_e9 0x08 (No Mercy
// 0x10); end-bit masks are 0x21F (No Mercy 0x1F); the escape path adds +0x72 0x08; the give-up
// checks run with escape below 5 each frame (No Mercy: every 31 frames after the damage, spirit and
// region only) and add the trait chance (attrs +0x30 0x04, flags_ee 0x04, chance 250), the
// +0x72 0x08 requirement, and the move flag 0x4000 / attrs 0x8000000 chance_roll 14 path (bonus_flags
// 0x01, holder 0x200); the damage every 31 frames is one call func_801256C4(a, a, w) (No Mercy
// hit_move_copy + apply_damage) followed by a one-time chance_roll 8 give-up under rules 0x10 / 0x08;
// the crawl does not need rule 0x02; the rope break is state_bounds touching (No Mercy: 19 body /
// model points beyond 230) with the rule 0x10000 C-button / apply_damage variant and func_800EF834
// for the message; at the end-animation start func_800EFBAC and the +0x72 0x08 for an escape are new;
// the end animation uses 0x208 for + 5 (No Mercy 0x08); step 2 has no submission_fall, sfx,
// fall_count_add or finisher_effects: a give-up only sets end_flags 0x20 at an event-2 frame (or at
// the end); the frame-40 spirit / func_800140FC / func_80014594 branch is new; the end has no rule
// 0x80000 stand-up and no flags8c 0x800, and lies down for flags5c 0x20 / move flag 0x04 / end_flags
// 0x01 only (No Mercy also location 0x3C4 and state_flags 0x08).
void state_4C_held(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *a = ctx->rec_a;
    u32 tick = 0x8016BF00 + 4u * (u32)(s32)w->slot;  // the hold damage clock (No Mercy's A_HOLD_TICK)
    switch (w->state_step) {
    case 0: {
        u8 b = wf<u8>(w, 0x72);
        wf<u8>(w, 0x72) = b | 6;  // held bits (No Mercy flags80 0x180 here)
        if (mem_u32(a->move + 0x1C) & 8)
            wf<u8>(w, 0x72) = b | 0x26;
        wrestler_set_anim(w, anim_style(a, 1), 1);
        mem_w32(tick, 0);
        w->escape = (s16)func_80125B08(w, a, 3);  // No Mercy's escape_time
        mash_count(w, 0, 0);
        if ((mem_u32(a->move + 0x1C) & 0x80) && ((g_match_rules & 0x100) || (w->flags5c & 8)) &&
            (w->flags_e9 & a->flags_e9 & 8))
            func_800EF698(4, 0);  // No Mercy's ref_count_reset(4, 0)
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        u8 b = wf<u8>(w, 0x72);
        wf<u8>(w, 0x72) = b | 6;
        if (mem_u32(a->move + 0x1C) & 8)
            wf<u8>(w, 0x72) = b | 0x26;
        recover_tick(w, ctx->pressed);
        if (w->escape < 0) {
            if (ctx->in_byte) {
                if ((g_match_rules & 0x100) || (w->flags5c & 8))
                    wf<u8>(w, 0x72) |= 8;
                w->escape = 0;
            }
            if (w->escape < 0) {
                u16 sf = a->state_flags;
                if (!(sf & 0x21F))
                    a->state_flags = sf | 2;  // escaped
            }
        }
        if (w->escape < 5) {
            u16 sf = a->state_flags;
            if (!(sf & 0x100) && !(sf & 0x21F)) {
                u32 rules = g_match_rules;
                if ((rules & 0x10) && (mem_u32(a->move + 0x1C) & 0x80) && (w->flags_e9 & a->flags_e9 & 8) &&
                    ((rules & 0x100) || (w->flags5c & 8))) {
                    if ((mem_u32(a->attrs + 48) & 4) && (a->flags_ee & 4) && chance_check(250)) {
                        wf<u8>(w, 0x72) |= 8;
                        w->state_flags |= 8;
                        a->state_flags |= 8;
                    }
                    if (w->spirit < 91) {
                        // The condition of the region the hold works on (move byte 12).
                        f32 region = wf<f32>(w, 0x2A4 + 4 * (s32)mem_s8(a->move + 12));
                        if ((f64)region <= 0.0 && (wf<u8>(w, 0x72) & 8)) {
                            w->state_flags |= 8;
                            a->state_flags |= 8;
                        }
                    }
                }
                u32 m = a->move;
                if ((mem_u32(m + 0x1C) & 0x4000) && (mem_u32(w->attrs + 48) & 0x8000000) &&
                    !(w->bonus_flags & 1) && !(w->state_flags & 0x400)) {
                    u16 wsf = w->state_flags;
                    f32 region = wf<f32>(w, 0x2A4 + 4 * (s32)mem_s8(m + 12));
                    if ((f64)region <= 0.0) {
                        w->state_flags = wsf | 0x400;
                        if (chance_roll(w, nullptr, 14)) {
                            w->bonus_flags |= 1;
                            a->state_flags |= 0x200;
                        }
                    }
                }
            }
        }
        s32 t = mem_s32(tick) + 1;
        mem_w32(tick, (u32)t);
        if (!(t < 31)) {
            func_801256C4(a, a, w);  // the hold's damage (No Mercy hit_move_copy + apply_damage)
            mem_w32(tick, 0);
            u16 sf = a->state_flags;
            if (!(sf & 0x100) && !(sf & 0x21F)) {
                u16 wsf = w->state_flags;
                if (!(wsf & 0x80)) {
                    w->state_flags = wsf | 0x80;  // the one-time give-up roll is used
                    u32 rules = g_match_rules;
                    if ((rules & 0x10) && (rules & 8) && (mem_u32(a->move + 0x1C) & 0x80) &&
                        ((rules & 0x100) || (w->flags5c & 8)) && (w->flags_e9 & a->flags_e9 & 8) &&
                        chance_roll(w, nullptr, 8)) {
                        w->state_flags |= 8;
                        a->state_flags |= 8;
                    }
                }
            }
        }
        if (!(mem_u32(a->move + 0x1C) & 0x200000) && (ctx->pressed & 0xC03F))
            ground_hold_crawl(w, a, ctx->buttons);
        if (!(mem_u32(a->move + 0x1C) & 0x400000)) {
            u16 r = state_bounds(w, a, nullptr, 0);
            w->dpad_held = r;
            if (r != 0) {
                u16 sf = a->state_flags;
                u32 rules = g_match_rules;
                if (!(sf & 0x21F) && (rules & 2) && !(w->flags5c & 0x60) && (mem_u32(a->move + 0x1C) & 0x100)) {
                    u32 c_rule = rules & 0x10000;
                    if (c_rule == 0 || (ctx->pressed & 0xF)) {
                        a->state_flags = sf | 4;  // rope break
                        if (c_rule != 0) {
                            apply_damage(w, 0);  // a1 = 0: apply_damage takes a kind (0 / 1 / 2), not a second record
                            if (mem_s8(0x800A4048) == 4)  // ?
                                func_800EF834();
                        } else if (w->flags_e9 & a->flags_e9 & 8) {
                            func_800EF834();
                        }
                    }
                }
            }
        }
        u16 sf = a->state_flags;
        if (!(sf & 0x20))
            return;
        if ((mem_u32(a->move + 0x1C) & 0x80) && !(sf & 0xC) && (w->flags_e9 & a->flags_e9 & 8))
            func_800EFBAC();
        if ((a->state_flags & 2) && ((g_match_rules & 0x100) || (w->flags5c & 8)))
            wf<u8>(w, 0x72) |= 8;
        sf = a->state_flags;
        s32 v;
        if (sf & 0x10)
            v = 7;
        else
            v = (sf & 0x208) ? 5 : 3;
        wrestler_set_anim(w, anim_style(a, v), 0);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 2:
        if (!(mem_u32(a->move + 0x1C) & 0x400000) || w->anim_player[17] < w->anim_frame)
            state_bounds(w, a, nullptr, 0);
        if (w->state_flags & 8) {
            // The holder's animation's 8 (frame, kind) event pairs; a kind-2 event at this frame is
            // the give-up (end_flags 0x20). Frame 0 entries are skipped.
            u32 ev = func_800118C0(a->anim_id);
            for (s32 k = 0; k < 8; k++, ev += 2) {
                u8 f = mem_u8(ev);
                if (f != 0 && f == w->anim_frame && mem_u8(ev + 1) == 2)
                    w->end_flags |= 0x20;
            }
            if (w->anim_frames_left <= 0) {
                u16 ef = w->end_flags;
                if (!(ef & 0x21))
                    w->end_flags = ef | 0x20;
            }
        }
        if ((a->state_flags & 0x200) && w->anim_frame == 40) {
            wrestler_add_spirit(w, 100);
            // ? The asm reads ctx +2 as an s16: the low half of ctx->slot.
            func_800140FC((s16)ctx->slot);
            if (w->bonus_flags & 2)
                func_80014594((s16)ctx->slot);
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if ((w->flags5c & 0x20) || (mem_u32(a->move + 0x1C) & 4) || (w->end_flags & 1)) {
            wrestler_settle_pose(w);
        } else {
            w->flags8a |= 0x10;
            wrestler_set_state_now(w, 51);  // 0x33 settle
        }
        // The original reads end_flags with the two bytes after it as one word: (word & 0x30000) is
        // end_flags & 3.
        if ((((u32)w->end_flags << 16 | (u32)w->flags_e9 << 8 | w->flags_ea) & 0x30000) != 0x10000)
            move_aftermath_check(a, a, w, 2);
        return;
    default:
        return;
    }
}

// N64 0x80148360: the held wrestler crawls for the ropes (a press in the ground hold). With the
// holder's flags5c 0x08 (in the ring) both move toward the nearest side of the ring, by the larger of
// |x| and |z| of the held wrestler's position (x on a tie), toward its sign: 2.5 scaled by the held
// wrestler's condition (in state 0x4C the hold's region x 0.02, else regions 0 + 1 x 0.01), a
// quarter of that in state 0x61 when the holder's flags_ee 0x04 is set (func_80142C74 on each). d-pad
// right / left (0x100 / 0x200) also turn both by +11 / -11 and swing the held wrestler's x / z round
// the holder.
// No Mercy: ground_hold_crawl (0x80137B6C). The in-ring test is flags5c 0x08 (No Mercy location
// 0x01); the 2.5 step is scaled by the region condition (new) and quartered in state 0x61 with the
// holder's flags_ee 0x04 (new); the move is func_80142C74 (No Mercy wrestler_translate); the swing
// takes the offset from func_8013FB14 (No Mercy vec_sub) and writes the turned x / z straight into
// the held wrestler's position (No Mercy translates it by the difference, keeping y).
void ground_hold_crawl(Wrestler *held, Wrestler *holder, u16 buttons) {
    if (!(holder->flags5c & 8))
        return;
    f32 ax = absf(held->pos.x);
    f32 az = absf(held->pos.z);
    s32 side;
    if (az <= ax)
        side = (held->pos.x < 0.0f) ? 3 : 1;
    else
        side = (held->pos.z < 0.0f) ? 2 : 0;
    Vec4 d;  // x, y, z the step; reused (all four) as func_8013FB14's output below
    d.z = 0.0f;
    d.x = 0.0f;
    d.y = 0.0f;
    switch (side) {
    case 0: d.z = 2.5f; break;
    case 1: d.x = 2.5f; break;
    case 2: d.z = -2.5f; break;
    case 3: d.x = -2.5f; break;
    }
    f32 scale;
    if (held->state == 76) {  // 0x4C, held in a ground hold: the region the hold works on
        f32 region = wf<f32>(held, 0x2A4 + 4 * (s32)mem_s8(holder->move + 12));
        scale = (f32)((f64)region * 0.02);
    } else {
        scale = (f32)((f64)(wf<f32>(held, 0x2A4) + wf<f32>(held, 0x2A8)) * 0.01);
    }
    f32 dx = d.x * scale;
    f32 dz = d.z * scale;
    d.x = dx;
    d.z = dz;
    if (held->state == 97 && (holder->flags_ee & 4)) {  // ? state 0x61
        d.x = (f32)((f64)dx * 0.25);
        d.z = (f32)((f64)dz * 0.25);
    }
    func_80142C74(held, (const Vec3 *)&d);
    func_80142C74(holder, (const Vec3 *)&d);
    s32 turn = (buttons & 0x100) ? 11 : 0;
    if (buttons & 0x200)
        turn = -11;
    if (turn == 0)
        return;
    held->facing = angle_add(held->facing, turn);
    holder->facing = angle_add(holder->facing, turn);
    // x dx, y the distance, z dz (holder -> held), w the angle; the radius 0 test result is unused.
    func_8013FB14(&holder->pos, &held->pos, 0.0f, &d);
    point_at_offset(&holder->pos, (const Vec3 *)&d, turn, (Vec3 *)&d);
    held->pos.x = d.x;
    held->pos.z = d.z;
}

}  // namespace vpw2
