// vp_new.cpp: see README.md. Ported by difference from src/nomercy/nm_new.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F4F2C: state 0x1D, L at a runner: 7122 (attrs +0x30 bit 0x100000, or bit 0x400000 with a
// d-pad direction held) or 7121. Within the strike window (anim_player[8] to [9]) it counts as dodging
// (state_counter 0x01), and a runner it is pushed into that is in 0x03 step 2 goes over it (0x1E),
// paired to this wrestler. After the window the slide; bounds; events.
// No Mercy: state_1D_l_vs_runner (0x800E7498) (the group file lists no counterpart; this is it, line for
// line). Animations 7122 / 7121 (No Mercy 11976 / 11975); the attribute word is attrs +0x30 (No Mercy
// +52); the pushed wrestler is not checked against 4 before indexing, and it is skipped when its state is
// 4 before the state 3 / step 2 test (No Mercy tests only state 3 step 2).
void state_1D_anim_frame_event_a(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->state_counter &= 0xFFFE;
    if (w->state_step == 0) {
        u32 at = mem_u32(w->attrs + 0x30);
        u32 v = (at & 0x400000) ? (u32)(ctx->buttons & 0xF00) : (at & 0x100000);
        wrestler_set_anim(w, v ? 7122 : 7121, 3);
        w->state_step++;
        return;
    }
    if (w->state_step < 0 || w->state_step > 2)
        return;
    // anim_player[8] / [9]: the first / last frame of the strike window (No Mercy's AP_HIT_FROM / AP_HOLD_FRAME)
    if (w->state_step == 1 && !(w->anim_frame < w->anim_player[8]) && !(w->anim_player[9] < w->anim_frame)) {
        w->state_counter |= 1;
        s32 t = wrestler_translate_pushed(w, nullptr, -1);
        if (t != -1) {
            // the original does not check t against the four wrestlers
            if ((u32)t >= 4)
                VP_UNPORTED("state_1D_anim_frame_event_a: pushed into a slot past the four wrestlers");
            Wrestler *x = &g_wrestlers[t];
            // ? the state is tested against 4 first, then state and step as one word against 0x00030002
            // (state 3, step 2): the first test can never decide anything the second does not
            if (x->state != 4 && ((u32)(u16)x->state << 16 | (u16)x->state_step) == 0x00030002) {
                x->opponent = w->slot;
                x->pair_other = w->slot;
                wrestler_set_state_now(x, 30);  // 0x1E, the runner hopping over
                w->state_step++;
            }
        }
    }
    if (w->anim_player[9] < w->anim_frame)
        wrestler_slide(w, 4.0f);
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    move_event(ctx, 0);
}

// N64 0x800F57EC: state 0x32, a cut: staggering from a blow that made the wrestler bleed. flags5c 0x01
// and bonus_flags 0x02 (one cut a match), the blood stamp (func_80014594). The reaction by the cut flags
// (+0x66): 0x04, or flags8a 0x02, 7917, else 7916, straight to step 2; with 0x08 the end pose's
// animation (0x801542D8 by end_pose) and step 1, whose next animation is 7919 (flags8a 0x01) or 7918.
// Step 2: with +0x66 0x100 sound 1 two frames before the end and end_flags 0xC0 on the last frame; the
// events.
// No Mercy: state_2F_bleeding (0x800E7AD4) (the group file lists no counterpart; this is it). The cut
// flags are +0x66 (No Mercy tko_flags +0x92) and step 2 tests their 0x100 (No Mercy 0x80); flags5c 0x01
// is set where No Mercy sets flags80 0x01; the stamp is func_80014594((s16)ctx->slot) (No Mercy
// blood_stamp_apply(ctx->slot)); animations 7917 / 7916 / 7919 / 7918 (No Mercy 12622 / 12621 / 12624 /
// 12623) and the pose table 0x801542D8 (No Mercy 0x8014DA98); no guest-referee flag (flags8c 0x800) after
// the events.
void state_32(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    switch (w->state_step) {
    case 0:
        w->flags5c |= 1;
        w->bonus_flags |= 2;
        func_80014594((s16)ctx->slot);  // No Mercy's blood_stamp_apply
        if (wf<u16>(w, 0x66) & 4) {
            wrestler_set_anim(w, 7917, 3);
        } else if (wf<u16>(w, 0x66) & 8) {
            wrestler_set_anim(w, mem_s16(0x801542D8 + 2 * (s32)(s8)w->end_pose), 1);  // the pose's animation
            w->state_step++;
            return;
        } else {
            wrestler_set_anim(w, (w->flags8a & 2) ? 7917 : 7916, 3);
        }
        w->state_step = 2;
        return;
    case 1:
        wrestler_set_anim(w, (w->flags8a & 1) ? 7919 : 7918, 6);
        w->state_step++;
        return;
    case 2:
        if (wf<u16>(w, 0x66) & 0x100) {
            if (w->anim_frame == w->anim_player[4] - 2)  // anim_player[4]: the frame count
                host_sfx(1);
            if (w->anim_frames_left == 1)
                w->end_flags |= 0xC0;
        }
        move_event(ctx, 0x200);
        return;
    default:
        return;
    }
}

// N64 0x800F7FA4: state 0x75: kept in bounds every frame; step 0 plays 6963, or, when the opponent
// (rec_a) has attrs +0x30 bit 0x04 and flags78 0x04, 6967 (this wrestler's attrs +0x30 bit 0x04 too) or
// 6965; step 1 the events.
void state_75_hit_holding_weapon(WrestlerCtx *ctx) {
    keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        Wrestler *o = ctx->rec_a;
        s32 anim = 6963;
        if ((mem_u32(o->attrs + 0x30) & 4) && (o->flags78 & 4))
            anim = (mem_u32(w->attrs + 0x30) & 4) ? 6967 : 6965;
        wrestler_set_anim(ctx->self, anim, 3);
        ctx->self->state_step++;
    } else if (w->state_step == 1) {
        move_event(ctx, 0);
    }
}

// N64 0x800F8C44: state 0xB1. Every frame: from step 4 on, the move step (mask 3072, 4.0) and bounds
// (2.0, mask 3072); before it the slide (4.0) and bounds (4.0, joints 2). Step 0: 8234 with
// state_counter 0x01 when the wrestler faces within 1024 of its direction's angle (0x80153C10 by dir),
// else 8233. Steps 1 / 2: at each animation's end the animation two on. Step 3: the events. Step 4: the
// hit (func_801256C4(rec_a, rec_a, w)), then 8240 / 8239 (hit_flags 0x2000) or 8242 / 8241 by
// state_counter 0x01, flags5c bits 0x78 cleared and 0x20 set. Step 5: the events (0x200).
void state_B1(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step >= 4) {
        wrestler_move_step_b(w, 3072, 4.0f);
        keep_in_bounds_self(w, 2.0f, 3072, 0xFFFFE);
    } else {
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 2);
    }
    switch ((u32)(s32)w->state_step) {
    case 0: {
        s32 d = func_8013F67C(mem_s32(0x80153C10 + 4 * (s32)w->dir), w->facing);  // an angle per direction
        s32 anim;
        if (abs_i(d) < 1024) {
            w->state_counter |= 1;
            anim = 8234;
        } else {
            anim = 8233;
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step++;
        break;
    }
    case 1: case 2:
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, w->anim_id + 2, 3);
        w->state_step++;
        break;
    case 3:
        move_event(ctx, 0);
        break;
    case 4: {
        func_801256C4(ctx->rec_a, ctx->rec_a, w);
        s32 anim;
        if (w->hit_flags & 0x2000)
            anim = (w->state_counter & 1) ? 8240 : 8239;
        else
            anim = (w->state_counter & 1) ? 8242 : 8241;
        wrestler_set_anim(w, anim, 3);
        w->flags5c = (u16)((w->flags5c & 0xFF87) | 0x20);
        w->state_step++;
        break;
    }
    case 5:
        move_event(ctx, 0x200);
        break;
    default:
        break;
    }
}

// N64 0x8010AC90: state 0x5A, the attacker of the standing strike exchange out of a grapple (the
// defender in 0x5B). flags8a 0x2000 and the pair's bounds every frame. Step 0 loads generic moves 284,
// 285 and 286 and keeps each one's two animation styles per slot (0x8015D9D0 / D9D8, D9E0 / D9E8, D9F0 /
// D9F8), plays the first, and sets the blow count (aux_timer) to 10 with flags78 0x01, else 6. Step 1
// waits for the last frame; step 2 plays the guard (D9E0); step 3 waits for the blow (state_flags 0x01,
// set in step 5) or func_8010CA04, and with the events puts the defender at step 3. Step 4 starts the
// blow (ground_grapple_start): with flags78 0x100000 the finishing move (D9F0, step 6, defender step 7),
// else the blow's animation, one blow used, the defender at step 4. Step 5: up to the hit frame
// (anim_player[9]) it closes on 130 in front of the defender and turns to face it; on the hit frame it
// flags the defender (state_flags 0x04); a blocked or countered blow (defender's 0x02) that ends the
// exchange (no blows left or a counter, 0x08) without flags78 0x800000 plays the defender's reaction
// style; a blow that lands is counted (stats_count 0). From 4 frames before the end func_8010CA04 may
// queue the next blow. At the end: blows left with the defender still in 0x5B and no flags78 0x800000
// back to step 2, else settle (0x33). Step 6: the finishing move's slide, then state 0x66.
void state_5A_grapple_strikes_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    s32 slot = ctx->slot;
    w->flags8a |= 0x2000;
    state_bounds(w, o, nullptr, 0);
    switch ((u32)(s32)w->state_step) {
    case 0: {
        // per slot, two s16 animation styles of each of the three moves
        wrestler_start_move(w, slot, 284);
        mem_w16(0x8015D9D0 + 2 * slot, (u16)anim_style(w, 0));
        mem_w16(0x8015D9D8 + 2 * slot, (u16)anim_style(w, 1));
        wrestler_start_move(w, slot, 285);
        mem_w16(0x8015D9E0 + 2 * slot, (u16)anim_style(w, 0));
        mem_w16(0x8015D9E8 + 2 * slot, (u16)anim_style(w, 1));
        wrestler_start_move(w, slot, 286);
        mem_w16(0x8015D9F0 + 2 * slot, (u16)anim_style(w, 0));
        mem_w16(0x8015D9F8 + 2 * slot, (u16)anim_style(w, 1));
        wrestler_set_anim(w, mem_s16(0x8015D9D0 + 2 * slot), 3);
        w->aux_timer = (w->flags78 & 1) ? 10 : 6;  // the blows in the exchange
        w->state_step++;
        return;
    }
    case 1:
        if (w->anim_frames_left != 1)
            return;
        w->state_step++;
        return;
    case 2:
        wrestler_set_anim(w, mem_s16(0x8015D9E0 + 2 * slot), 3);
        w->state_step++;
        [[fallthrough]];
    case 3:
        if (w->state_flags & 1) {  // the next blow is queued
            w->state_flags &= 0xFFFE;
            w->state_step++;
            return;
        }
        if (func_8010CA04(ctx))
            w->state_step++;
        if (move_event(ctx, 0))
            o->state_step = 3;
        return;
    case 4:
        ground_grapple_start(ctx);
        if (w->flags78 & 0x100000) {  // the finishing move
            pair_scripted_place(w, o, 0);
            wrestler_set_anim(w, mem_s16(0x8015D9F0 + 2 * slot), 2);
            w->state_step = 6;
            w->aux_timer = (u16)(w->aux_timer - 1);
            o->state_step = 7;
        } else {
            wrestler_move_pos_to_pelvis(w);
            func_80140CF8(w, anim_style(w, 0), 2);
            w->aux_timer = (u16)(w->aux_timer - 1);
            w->state_step++;
            o->state_step = 4;
            o->state_flags &= 0xFFFD;
        }
        return;
    case 5: {
        if (!(w->anim_player[9] < w->anim_frame)) {
            // closing in on 130 in front of the defender and turning to face it by the hit frame
            s32 frames = w->anim_player[9] - w->anim_frame + 1;
            Vec3 off;
            off.x = 0.0f;
            off.y = 0.0f;  // ? not written by the original (stack); point_at_offset reads only x / z
            off.z = 130.0f;
            Vec3 goal;
            goal.y = 0.0f;  // ? not written by the original or its callees; only x / z are used
            point_at_offset(&o->point_120, &off, o->facing, &goal);
            func_8013F830(&w->pos, &goal, frames, &w->step_vec);
            wrestler_translate(w, &w->step_vec);
            s32 d = func_8013F67C(angle_add(o->facing, 2048), w->facing);
            w->facing = angle_add(w->facing, d / frames);
        }
        if (w->anim_frame == w->anim_player[9]) {  // the hit frame
            u16 df = (u16)(o->state_flags | 4);
            o->state_flags = df;
            if (df & 2) {  // blocked or countered
                if ((w->aux_timer == 0 || (df & 8)) && !(w->flags78 & 0x800000)) {
                    if (mem_s16(o->move + 4) != 0) {
                        wrestler_move_pos_to_pelvis(w);
                        wrestler_set_anim(w, anim_style(o, 1), 2);
                    } else {
                        wrestler_set_anim(w, anim_style(o, 1), 1);
                    }
                }
            } else {
                stats_count(ctx->self, 0);
            }
        }
        if (!(w->anim_frame < w->anim_player[4] - 4)) {
            if (func_8010CA04(ctx))
                w->state_flags |= 1;
        }
        if (w->anim_frames_left > 0)
            return;
        if ((s16)w->aux_timer != 0 && o->state == 91 && !(w->flags78 & 0x800000)) {  // 0x5B
            wrestler_set_step(w, 2);
        } else {
            anim_end_apply(w);
            wrestler_unpair(w);
            wrestler_set_state_now(w, 51);  // 0x33, settle
        }
        return;
    }
    case 6:
        pair_slide_step(w, nullptr);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, anim_style(w, 0), 1);
        wrestler_set_state(w, 102);  // 0x66
        return;
    default:
        return;
    }
}

// N64 0x8010B1B8: state 0x5B, the defender of the standing strike exchange (the attacker in 0x5A,
// ctx slot_a). flags8a 0x2000 and the pair's bounds every frame. Steps 0-2 hold the two guard animations
// the attacker stored for its slot (0x8015D9D8, then 0x8015D9E8 looped), the block count +0x8A cleared
// at step 0. Step 4, each blow: the guard looped; func_8010CCC0 reads the d-pad (1: block, state_flags
// 0x02; 2: counter, 0x0A). When the attacker flags the hit frame (state_flags 0x04): not blocked takes the
// blow (func_801256C4) and, unless move_aftermath_check takes over (flags8a 0x02 cleared), plays the
// attacker's reaction style, step 5; blocked with blows left plays the block and hits back
// (func_801256C4(w, w, o)), step 5; a counter (or the last blow blocked) without the attacker's flags78
// 0x800000 is counted (stats_count 1) and by the counter move's number (+4 of the move record) either
// sound 300 and move_chain_check, or its animation (and the pair placed, step 6). Step 5 goes back to the
// guard (step 2) while the attacker has blows left and is still in 0x5A; else (and at step 3) the end
// of the animation and the settle pose. Step 6: the counter move's slide, then this wrestler 0x68 and the
// attacker 0x69, unpaired. Steps 7 / 8 the attacker's finishing move (0x8015D9F8), with a last chance to
// reverse it (func_8010CE50), then 0x67.
void state_5B_grapple_strikes_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->flags8a |= 0x2000;
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    s32 a = ctx->slot_a;  // the attacker's slot: its stored animations
    switch ((u32)(s32)w->state_step) {
    case 0:
        wrestler_set_anim(w, mem_s16(0x8015D9D8 + 2 * a), 3);
        w->slide_frames = 0;  // ? +0x8A here counts the defender's blocks (func_8010CCC0)
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, mem_s16(0x8015D9E8 + 2 * a), 3);
        w->state_step++;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        func_80140CF8(w, mem_s16(0x8015D9E8 + 2 * a), 3);
        return;
    case 3:
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    case 4: {
        Wrestler *o = ctx->rec_a;
        if (!(w->anim_frames_left > 0))
            func_80140CF8(w, mem_s16(0x8015D9E8 + 2 * a), 3);
        s32 r = func_8010CCC0(ctx);
        if (r == 1)
            w->state_flags |= 2;  // block
        else if (r == 2)
            w->state_flags |= 0xA;  // counter
        u16 sf = w->state_flags;
        if (!(sf & 4))  // the attacker's hit frame
            return;
        w->state_flags = sf & 0xFFFB;
        sf = w->state_flags;
        if (sf & 2) {
            if ((o->aux_timer == 0 || (sf & 8)) && !(o->flags78 & 0x800000)) {
                stats_count(w, 1);
                s16 m = mem_s16(w->move + 4);
                bool chain;
                if (m == 0) {
                    func_80140CF8(w, anim_style(w, 0), 1);
                    chain = false;
                    w->state_step = 6;
                } else {
                    // jump table 0x80155E98 on m - 180 (0..23); outside it the animation branch
                    switch ((u32)(s32)(s16)(m - 180)) {
                    case 0: case 1: case 2: case 3: case 4: case 5:
                    case 7: case 9: case 11: case 13: case 15: case 17: case 19: case 21: case 23:
                        chain = true;
                        break;
                    default:
                        chain = false;
                        break;
                    }
                    if (chain) {
                        func_8001606C(w->slot, 300);
                        move_chain_check(ctx);
                        return;
                    }
                    func_80140CF8(w, anim_style(w, 0), 2);
                    // ? ctx +0x30 (opp_distance) copied to +0x290 (dive_target.y)
                    w->dive_target.y = ctx->opp_distance;
                    pair_scripted_place(w, ctx->rec_a, 0);
                    w->state_step = 6;
                }
            } else {
                func_80140CF8(w, anim_style(w, 0), 1);
                func_801256C4(w, w, o);
                w->state_step++;
            }
        } else {
            func_801256C4(o, o, w);
            if (move_aftermath_check(o, o, w, 0)) {
                w->flags8a &= 0xFFFD;
                return;
            }
            func_80140CF8(w, anim_style(o, 1), 1);
            w->state_step++;
        }
        w->state_flags &= 0xFFFD;
        w->flags88 |= 1;
        return;
    }
    case 5: {
        if (w->anim_frames_left > 0)
            return;
        Wrestler *o = ctx->rec_a;
        if ((s16)o->aux_timer != 0 && o->state == 90 && !(o->flags78 & 0x800000)) {  // 0x5A
            wrestler_set_anim(w, mem_s16(0x8015D9E8 + 2 * a), 3);
            w->state_step = 2;
            w->flags88 |= 1;
        } else {
            anim_end_apply(w);
            wrestler_settle_pose(w);
        }
        return;
    }
    case 6:
        if (mem_s16(w->move + 4) != 0) {
            if (!pair_slide_step(w, nullptr))
                return;
        }
        wrestler_set_state(w, 104);              // 0x68
        wrestler_set_state(ctx->rec_a, 105);     // 0x69
        wrestler_unpair(ctx->rec_a);
        w->flags88 |= 4;
        w->pair_slot = ctx->slot_a;
        ctx->rec_a->pair_other = ctx->slot;
        return;
    case 7:
        w->flags_f0 &= 0xF0;
        wrestler_set_anim(w, mem_s16(0x8015D9F8 + 2 * a), 3);
        w->state_step++;
        [[fallthrough]];
    case 8:
        func_8010CE50(ctx);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, anim_style(ctx->rec_a, 1), 1);
        wrestler_set_state(w, 103);  // 0x67
        return;
    default:
        return;
    }
}

// N64 0x8010B698: state 0x5C, the attacker getting onto a downed opponent to strike it there (the
// tackle into the mount). Step 0 snaps the position to the pelvis and plays 7965, or 8000 (going for a
// tackle from a low position) with its own flags78 0x80; counts frames at count_timer, keeps the pair
// in bounds (6.0, joints 0x8F1FE) and hands on through move_event(1024) from step 0 on.
void state_5C_ground_strikes_start_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, (w->flags78 & 0x80) ? 8000 : 7965, 2);
        w->count_timer = 0;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        keep_in_bounds_pair(w, ctx->rec_a, nullptr, 6.0f, 0x8F1FE);
        move_event(ctx, 1024);
        break;
    default:
        break;
    }
}

// N64 0x8010B750: state 0x5D, the partner of 0x5C. Step 0 slides into place under the attacker over 6
// frames (func_800F9538 toward the attacker's pos + (-5, 63.5) turned by its facing, or (5, 73.5) with
// the attacker's flags78 0x80), turning to face it (its facing + 0x800, or the same way with 0x80) by
// turn_step = the difference / 6 a frame, and plays the attacker's animation + 1 (8001, getting
// tackled from behind, after 8000). Frames 1-6 move by step_vec and turn; every frame from step 0 on
// keeps the pair in bounds (6.0, joints 0x8F1FE).
void state_5D_ground_strikes_start_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *a = ctx->rec_a;
    switch (w->state_step) {
    case 0: {
        s32 face = angle_add(a->facing, 2048);
        // off.y is never written (stack leftover); point_at_offset reads x / z only
        Vec3 off = {-5.0f, 0.0f, 63.5f};
        if (a->flags78 & 0x80) {
            off.x = 5.0f;
            off.z = 73.5f;
            face = a->facing;
        }
        Vec3 p = {0.0f, 0.0f, 0.0f};  // p.y is never written; func_800F9538 reads x / z only
        point_at_offset(&a->pos, &off, a->facing, &p);
        func_800F9538(w, &p, 6);  // step_vec toward p over 6 frames
        w->turn_step = func_8013F67C(face, w->facing) / 6;  // angle_diff, a sixth a frame
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, a->anim_id + 1, 2);
        w->count_timer = 0;
        w->state_step = (s16)(w->state_step + 1);
    }
        [[fallthrough]];
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 7) {
            wrestler_translate(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);
        }
        keep_in_bounds_pair(w, a, nullptr, 6.0f, 0x8F1FE);
        break;
    default:
        break;
    }
}

// N64 0x8010B8D0: state 0x5E, the other way into the ground strikes: walks to the downed opponent's
// side and turns across it. Step 0 (flags5c 0x01, flags8a 0x100) plays anim_pick 0. Step 1 picks the
// side by the angle to the opponent against its facing (x 90 and aux_timer 1, turning to its facing
// - 0x400; or x -90, aux_timer 0, facing + 0x400), z 5 and aux_timer + 2 with the opponent face down
// (flags8a 0x01) else z -5, plans the walk to that point off the opponent's point_120
// (ground_approach_plan) and the facing to turn to (lockup_facing). Step 2 walks and turns (56 a
// frame); with both done plays the 0x80152DFC animation by aux_timer and sets state_flags 0x01 for
// the partner in 0x5F. Step 3 keeps the pair in bounds (4.0, 0xFFFFE) and hands on (move_event 1024).
void state_5E_ground_strikes_approach_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        w->flags5c |= 1;
        w->flags8a |= 0x100;
        wrestler_set_anim(w, anim_pick(ctx, 0, 0), 3);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 1: {
        // off.y is never written (stack leftover); point_at_offset reads x / z only
        Vec3 off = {0.0f, 0.0f, 0.0f};
        s32 turn;
        if (func_8013F67C(o->facing, ctx->facing_to_opponent) < 0) {  // angle_diff
            off.x = -90.0f;
            turn = 1024;
            w->aux_timer = 0;
        } else {
            off.x = 90.0f;
            turn = -1024;
            w->aux_timer = 1;
        }
        if (o->flags8a & 1) {  // the opponent lies face down
            off.z = 5.0f;
            w->aux_timer = (u16)(w->aux_timer + 2);
        } else {
            off.z = -5.0f;
        }
        Vec3 p = {0.0f, 0.0f, 0.0f};  // p.y is never written; ground_approach_plan reads x / z only
        point_at_offset(&o->point_120, &off, o->facing, &p);
        ground_approach_plan(ctx, &p, 0);
        w->lockup_facing = angle_add(o->facing, turn);
        w->state_step = (s16)(w->state_step + 1);
    }
        [[fallthrough]];
    case 2: {
        w->flags5c |= 1;
        w->flags8a |= 0x100;
        keep_in_bounds_pair_c(w, o, 2.0f, (Vec3 *)ctx->self->approach_pts, 2);
        s32 done = ground_approach_plan(ctx, nullptr, 1);
        done += wrestler_turn_toward(w, w->lockup_facing, 56, 0);
        if (done != 2)
            break;
        // ? aux_timer (u16 in types.h) is read with lh here: the table index 0-3
        wrestler_set_anim(w, mem_s16(0x80152DFC + 2 * (s32)(s16)w->aux_timer), 2);  // the four approach animations
        w->state_flags |= 1;  // tells the partner (state 0x5F) to follow
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 3:
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        move_event(ctx, 1024);
        break;
    default:
        break;
    }
}

// N64 0x8010BB2C: state 0x5F, the partner of 0x5E: flags5c 0x201 every frame; step 0 runs
// func_8014158C, then lies there until the attacker's state_flags 0x01 and plays the attacker's
// animation + 1 (mode 6); step 2 keeps the pair in bounds (4.0, 0xFFFFE).
void state_5F_ground_strikes_approach_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->flags5c |= 0x201;
    switch (w->state_step) {
    case 0:
        func_8014158C(w);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1: {
        Wrestler *a = ctx->rec_a;
        if (!(a->state_flags & 1))
            break;
        wrestler_set_anim(w, a->anim_id + 1, 6);
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 2:
        keep_in_bounds_pair(w, ctx->rec_a, nullptr, 4.0f, 0xFFFFE);
        break;
    default:
        break;
    }
}

// N64 0x8010BC00: state 0x60, the attacker sitting on a downed opponent (the mount) and striking.
// state_bounds every frame. Animations 7967 and up with the opponent face up, 8002 (in top mount,
// struggling for control) and up face down (the opponent's flags8a 0x01). Step 0 clears the counters
// (aux_timer: blows, +0x8C: blows on a face-up opponent, +0x64: the sides hit, the opponent's
// slide_frames). Step 1 plays the mount idle (mode 6 once state_flags 0x01 is set, else 1) and sets
// the wait, 60 frames (90 with flags_ee 0x0C). Step 2, the wait (state_flags 0x01): func_8010C808
// first; time out: step 7 with state_flags 0x2C; a rope break (state_flags 0x1000, set by 0x61) under
// rule 0x02 in the ring (flags5c 0x08) costs the opponent a point under rule 0x10000 (apply_damage 0,
// and the HUD message when 0x800A4048 is 4) or shows the message with both flags_e9 0x08, and gets
// off as R does (7969 / 8004, state_flags 0x02). Else func_8010C78C reads the strike buttons: B a blow
// on the side the d-pad gives (7971 / 8006 + 2 x side, generic move 45 / 54 + side, stats), A the
// time-out move (step 7); the stick alone a taunt from on top (7991 / 8022 + side, generic move 53,
// state_flags 0x200; 7993 cut-throat, 7994 pointing at the cheek, 8022 / 8023 taunts). Step 4, the
// blow: at the hit frame (anim_player[8]) state_flags 0x100; past anim_player[9] func_8010C78C again;
// at the last frame func_801256C4 lands it: the defender's 0x20 / 0x40 turn it into a reversal (7981 /
// 8014, +2 and generic move + 1 with 0x40, which is passed to the defender); a taunt (0x200) goes back
// to step 1; else the side is kept in +0x64, and four sides or more with the opponent's +0x2A4 at or
// under 5.0, a 50% roll, rule 0x10, both flags_e9 0x08 and rule 0x100 or flags5c 0x08 start the finish
// (7987 / 8018, state_flags 0x400, step 9); ten blows on a face-up opponent play 7985 (0x80, step 6),
// else back to step 1. Step 5 the reversal; step 6 the ten-blow animation, then remounts (8002,
// generic move 52, func_801256C4); steps 7-10 end through move_event.
void state_60_ground_strikes_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        // ? aux_timer (+0x88) and the opponent's slide_frames (+0x8A) are counters here (blows,
        // guards), not their No Mercy meanings
        w->aux_timer = 0;
        wf<s16>(w, 0x8C) = 0;   // blows on a face-up opponent
        wf<u16>(w, 0x64) = 0;   // the sides hit, as bits
        o->slide_frames = 0;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        wf<u8>(w, 0x72) |= 1;
        wrestler_set_anim(w, (o->flags8a & 1) ? 8002 : 7967, (w->state_flags & 1) ? 6 : 1);
        w->count_timer = (w->flags_ee & 0xC) ? 90 : 60;
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 2: {
        w->state_flags |= 1;
        if (func_8010C808(ctx))
            break;
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer < 0) {  // the time ran out: the move (step 7)
            w->state_step = 7;
            w->state_flags |= 0x2C;
            break;
        }
        u16 f = w->state_flags;
        if ((f & 0x1000) && (g_match_rules & 2) && (w->flags5c & 8)) {  // a rope break
            if (g_match_rules & 0x10000) {
                w->state_flags = f | 2;
                apply_damage(o, 0);  // the point rule's rope-break deduction
                if (mem_s8(0x800A4048) == 4)
                    func_800EF834();  // the HUD message
            } else {
                w->state_flags = f | 2;
                if (w->flags_e9 & o->flags_e9 & 8)
                    func_800EF834();
            }
        }
        if ((ctx->pressed & 0x10) || (w->state_flags & 2)) {  // R (or the rope break): get off
            w->state_flags |= 2;
            wrestler_set_anim(w, (o->flags8a & 1) ? 8004 : 7969, 6);
            w->state_step = (s16)(w->state_step + 1);
            break;
        }
        func_8010C78C(ctx);  // A / B: state_flags 0x04, the side at +0x7B, A also 0x08
        f = w->state_flags;
        if (f & 4) {
            if (f & 8) {  // A: the move
                w->state_step = 7;
                break;
            }
            s32 anim, move;
            if (o->flags8a & 1) {
                anim = 8006;
                move = 54;
            } else {
                anim = 7971;
                move = 45;
            }
            wrestler_set_anim(w, anim + 2 * (s32)wf<s8>(w, 0x7B), 6);
            wrestler_set_generic_move(w, move + (s32)wf<s8>(w, 0x7B));
            stats_count(w, 0);
        } else {
            if (ctx->in_byte == 0)  // no stick
                break;
            w->state_flags = f | 0x200;  // a taunt
            // ctx +0x18 / +0x1C: the stick x / y (s32)
            s32 side = angle_to_side(vec_xz_angle((f32) * (s32 *)ctx->_unk18, (f32)ctx->in_s16_b));
            wf<s8>(w, 0x7B) = (s8)side;
            wrestler_set_anim(w, ((o->flags8a & 1) ? 8022 : 7991) + (s32)(s8)side, 6);
            wf<u8>(w, 0x7B) = (u8)(wf<u8>(w, 0x7B) + 1);
            wrestler_set_generic_move(w, 53);
        }
        w->state_step = 4;
        break;
    }
    case 3:
        move_event(ctx, 0);
        break;
    case 4: {
        if (func_8010C808(ctx))
            break;
        if (w->anim_frame == w->anim_player[8])  // the hit frame
            w->state_flags |= 0x100;
        else
            w->state_flags &= 0xFEFF;
        if ((s32)w->anim_player[9] < w->anim_frame)
            func_8010C78C(ctx);
        s32 left = w->anim_frames_left;
        if (left != 1)
            break;
        func_801256C4(w, w, o);  // the blow lands
        u16 f = w->state_flags;
        if (f & 0x60) {  // the defender guarded it: the reversal
            w->state_flags = f & 0xFDFF;
            s32 anim, move;
            if (o->flags8a & 1) {
                anim = 8014;
                move = 59;
            } else {
                anim = 7981;
                move = 50;
            }
            if (w->state_flags & 0x40) {
                anim += 2;
                move += 1;
                o->state_flags |= 0x40;
            }
            wrestler_set_anim(w, anim, 6);
            wrestler_set_generic_move(w, move);
            wf<s16>(w, 0x8C) = 0;
            wf<u16>(w, 0x64) = 0;
            w->state_step = (s16)(w->state_step + 1);
            break;
        }
        if (f & 0x200) {  // a taunt: back to the wait
            w->state_flags = f & 0xFDFF;
            w->state_step = 1;
            break;
        }
        w->aux_timer = (u16)(w->aux_timer + 1);
        // ? sllv: the shift count is the side's low 5 bits; left is 1 here
        u32 m = (u32)wf<u16>(w, 0x64) | ((u32)left << ((u32)(s32)wf<s8>(w, 0x7B) & 31));
        wf<u16>(w, 0x64) = (u16)m;
        s32 n = 0;  // the sides hit (the bits of the low half)
        u32 bits = m;
        if (bits & 0xFFFF) {
            u32 b0 = bits & 1;
            do {
                n += (s32)b0;
                bits = (bits & 0xFFFF) >> 1;
                b0 = bits & 1;
            } while (bits != 0);
        }
        if (n >= 4 && (f64)wf<f32>(o, 0x2A4) <= 5.0 && chance_check(500) && (g_match_rules & 0x10) &&
            (w->flags_e9 & o->flags_e9 & 8) && ((g_match_rules & 0x100) || (w->flags5c & 8))) {
            w->state_flags |= 0x400;  // the finish
            wrestler_set_anim(w, (o->flags8a & 1) ? 8018 : 7987, 6);
            w->state_step = 9;
            break;
        }
        wf<s16>(w, 0x8C) = (s16)(wf<s16>(w, 0x8C) + 1);
        if (wf<s16>(w, 0x8C) < 10 || (o->flags8a & 1)) {
            w->state_step = 1;
            break;
        }
        w->state_flags |= 0x80;  // ten blows on a face-up opponent
        wrestler_set_anim(w, 7985, 6);
        wf<u16>(w, 0x64) = 0;
        w->state_step = 6;
        break;
    }
    case 5:
        if (!(w->state_flags & 0x40) && func_8010C808(ctx))
            break;
        if (w->anim_frames_left != 1)
            break;
        func_801256C4(w, o, w);  // the reversal lands on the attacker
        if (w->state_flags & 0x40) {
            move_event(ctx, 512);
        } else {
            w->state_flags &= 0xFF9F;
            w->state_step = 1;
        }
        break;
    case 6:
        wf<u8>(w, 0x72) |= 1;
        if (w->anim_frames_left > 0)
            break;
        w->state_flags &= 0xFF7F;
        anim_end_apply(w);
        wrestler_set_anim(w, 8002, 1);  // back in top mount
        wrestler_set_generic_move(w, 52);
        func_801256C4(w, w, o);
        w->state_step = 1;
        break;
    case 7: {
        s32 anim;
        if (w->state_flags & 0x20) {
            anim = anim_style(o, 1);
        } else {
            wrestler_start_move(w, ctx->slot, (o->flags8a & 1) ? 254 : 252);
            anim = anim_style(w, 0);
        }
        wrestler_set_anim(w, anim, 6);
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 8:
        move_event(ctx, (w->state_flags & 0x20) ? 512 : 9344);
        break;
    case 9:
        move_event(ctx, 0);
        break;
    case 10:
        move_event(ctx, 512);
        break;
    default:
        break;
    }
}

// N64 0x8010C2DC: state 0x61, the partner of 0x60 (mounted, struggling), following the attacker's
// animation + 1. Any of A / B / C / L / R pressed: ground_hold_crawl with the stick. state_bounds into
// dpad_held; on the ropes, unless rule 0x10000 wants a C button pressed, sets the attacker's
// state_flags 0x1000 (the rope break). Step 1 at the attacker's flags: func_8010C808 first; getting
// off (0x02) follows; a blow (0x04, cleared) follows into step 3, or for the A move (0x08) the guard
// test func_8010C8D8 (or 0x20 already set) sets 0x20 and starts move 253 / 255 (face down) into step
// 6; a taunt (0x200) plays 7995 / 8026 (mounted, struggling), clears the attacker's 0x800 and keeps
// the stick (+0x64) for step 3. Step 2: once let go, flags8a 0x10 and state 0x33. Step 3: a change of
// stick sets the attacker's 0x800; at the hit frame (0x100) during a taunt with a change both stats
// and 0x60 (turned), else the guard test both stats, 0x20 and slide_frames + 1; at the last frame
// with 0x4E0 the attacker's animation + 1 into step 5 (0x80), 8 (0x400) or 4, else step 0. Step 4:
// move_event with its own 0x40, else back to step 0 at the last frame; step 5 remounts (the
// attacker's animation + 1) into step 0; steps 6-8 end through move_event (step 8 also marks
// end_flags 0x20 by the attacker's kind-2 events).
void state_61_ground_strikes_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *a = ctx->rec_a;
    if (ctx->pressed & 0xC03F)
        ground_hold_crawl(w, a, ctx->buttons);
    u16 b = state_bounds(w, a, nullptr, 0);
    w->dpad_held = b;
    if (b != 0) {
        if (!(g_match_rules & 0x10000) || (ctx->pressed & 0xF))
            a->state_flags |= 0x1000;  // the rope break
    }
    switch (w->state_step) {
    case 0:
        wf<u8>(w, 0x72) |= 2;
        wrestler_set_anim(w, a->anim_id + 1, (a->state_flags & 1) ? 6 : 1);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 1: {
        if (func_8010C808(ctx))
            break;
        u16 f = a->state_flags;
        if (f & 2) {  // the attacker gets off
            wrestler_set_anim(w, a->anim_id + 1, 6);
            w->state_step = (s16)(w->state_step + 1);
            break;
        }
        if (f & 4) {  // a blow
            a->state_flags = f & 0xFFFB;
            if (f & 8) {  // the A move
                if (func_8010C8D8(ctx) || (a->state_flags & 0x20)) {
                    stats_count(w, 1);
                    a->state_flags |= 0x20;
                    wrestler_start_move(w, ctx->slot, (w->flags8a & 1) ? 255 : 253);
                }
                w->state_step = 6;
                break;
            }
            wrestler_set_anim(w, a->anim_id + 1, 6);
            w->state_step = 3;
            break;
        }
        if (!(f & 0x200))  // not a taunt
            break;
        wrestler_set_anim(w, (w->flags8a & 1) ? 8026 : 7995, 6);
        a->state_flags &= 0xF7FF;
        w->state_step = 3;
        wf<u16>(w, 0x64) = (u16)ctx->in_byte;  // the stick when the taunt started
        break;
    }
    case 2:
        if (ctx->self->anim_frames_left > 0)
            break;
        w->flags8a |= 0x10;
        wrestler_set_state_now(w, 51);  // 0x33 settle
        break;
    case 3: {
        if (func_8010C808(ctx))
            break;
        // ? the asm reads ctx +0x16 as a u16: the low half of in_byte
        if (wf<u16>(w, 0x64) != (u16)ctx->in_byte)
            a->state_flags |= 0x800;  // the stick changed
        wf<u16>(w, 0x64) = (u16)ctx->in_byte;
        u16 f = a->state_flags;
        if (f & 0x100) {  // the attacker's hit frame
            if (f & 0x200) {  // a taunt
                if (f & 0x800) {
                    stats_count(w, 0);
                    stats_count(w, 1);
                    a->state_flags |= 0x60;
                }
            } else if (func_8010C8D8(ctx)) {  // the guard test
                stats_count(w, 0);
                stats_count(w, 1);
                a->state_flags |= 0x20;
                w->slide_frames = (s16)(w->slide_frames + 1);  // ? a guard count here
            }
        }
        if (w->anim_frames_left != 1)
            break;
        if (!(a->state_flags & 0x4E0)) {
            w->state_step = 0;
            break;
        }
        wrestler_set_anim(w, a->anim_id + 1, 6);
        u16 g = a->state_flags;
        if (g & 0x80)
            w->state_step = 5;
        else if (g & 0x400)
            w->state_step = 8;
        else
            w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 4:
        if (w->state_flags & 0x40) {
            move_event(ctx, 0);
            break;
        }
        if (func_8010C808(ctx))
            break;
        if (w->anim_frames_left != 1)
            break;
        w->state_step = 0;
        break;
    case 5:
        wf<u8>(w, 0x72) |= 2;
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_anim(w, a->anim_id + 1, 1);
        w->state_step = 0;
        break;
    case 6:
        if (a->state_flags & 0x20) {
            w->state_flags |= 0x20;
            wrestler_set_anim(w, anim_style(w, 0), 6);
        } else {
            wrestler_set_anim(w, a->anim_id + 1, 6);
        }
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 7:
        if ((w->state_flags | a->state_flags) & 0x20)
            move_event(ctx, 9344);
        else
            move_event(ctx, 512);
        break;
    case 8: {
        // The attacker's animation's 8 (frame, kind) event pairs; a kind-2 event at this frame marks
        // end_flags 0x20. Frame 0 entries are skipped.
        u32 ev = func_800118C0(a->anim_id);
        for (s32 k = 0; k < 8; k++, ev += 2) {
            u8 fr = mem_u8(ev);
            if (fr != 0 && fr == w->anim_frame && mem_u8(ev + 1) == 2)
                w->end_flags |= 0x20;
        }
        if (move_event(ctx, 512))
            w->end_flags |= 0x20;
        break;
    }
    default:
        break;
    }
}

// N64 0x80111794: mode 22, walk to an opponent that is down and pick it up. Step 0: not down (15)
// mode 0; out of its body's reach the d-pad toward it, else step 1. Step 1: R. Step 2: while its own
// state is 0x3B (the pickup) R is held for the first four steps; any other state mode 0.
void ai_mode_22_walk_and_pick_up() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        if (mem_s32(blk(0x48)) != 15) {
            ai_set_mode(0);
            return;
        }
        if (mem_f32(blk(0x84)) < mem_f32(blk(0x68))) {
            Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
            Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // the opponent's point copy
            s32 dir = func_8013F5B0(&sp, &op);  // dir8_to
            mem_w16(blk(0x0C), mem_u16(0x80153C90 + 2u * (u32)dir));
        } else {
            mem_w32(blk(0x04), 1);
        }
        return;
    }
    if (step == 1) {
        mem_w16(blk(0x0C), 16);  // R
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 2)
        return;
    Wrestler *s = g_ai_self;
    if (s->state != 59) {  // 0x3B, the pickup
        ai_set_mode(0);
        return;
    }
    if (s->state_step < 4)
        mem_w16(blk(0x0C), 16);
}

// N64 0x801118C4: mode 23, pick up a downed opponent: step 0 R; step 1 its own situation 59 goes on,
// else mode 0 (the saved mode +0x8E cleared); step 2 waits through 59, then the mode saved at +0x8E.
void ai_mode_23_pick_up() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w16(blk(0x0C), 16);  // R
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step == 1) {
        if (mem_s32(blk(0x24)) == 59) {
            mem_w32(blk(0x04), 2);
            return;
        }
        mem_w16(blk(0x8E), 0);
        ai_set_mode(0);
        return;
    }
    if (step != 2)
        return;
    if (mem_s32(blk(0x24)) == 59)
        return;
    ai_set_mode(mem_s16(blk(0x8E)));  // back to the saved mode
}

// N64 0x80111B74: AI mode 25, a strike at a downed opponent. Step 0: against an opponent in situation
// 15 (down) B is pressed (held, +0x0C) and the step moves on; otherwise the return mode (+0x8E) is
// cleared and the CPU thinks again (mode 0). Step 1: its own strike (situation 9) moves on to step 2;
// otherwise as step 0's give-up. Step 2: once its strike (situation 9) is over, the mode saved at
// +0x8E (kept, not cleared).
void ai_mode_25_strike_downed() {
    switch (mem_s32(blk(0x04))) {
    case 0:
        if (mem_s32(blk(0x48)) == 15) {  // the opponent's situation: down
            mem_w16(blk(0x0C), 0x4000);  // held: B
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        mem_w16(blk(0x8E), 0);  // the return mode
        ai_set_mode(0);  // think (inlined in the original)
        return;
    case 1:
        if (mem_s32(blk(0x24)) == 9) {  // its own situation: striking
            mem_w32(blk(0x04), 2);
            return;
        }
        mem_w16(blk(0x8E), 0);  // the return mode
        ai_set_mode(0);  // think (inlined in the original)
        return;
    case 2:
        if (mem_s32(blk(0x24)) == 9)  // still striking
            return;
        ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the original; +0x8E kept)
        return;
    default:
        return;
    }
}

// N64 0x80111C80: AI modes 26 / 27, a grapple. Step 0: mode 26 first goes to mode 22 (walk to the
// opponent and pick it up) when func_80111E88 says so; otherwise the step moves on. Step 1:
// standing (situation 1) holds A, or A + B in mode 26 with the opponent's perceived spirit (+0x4E)
// under 10 and the CPU's flags_ee 0x04; in the grapple (situation 62) step 2; anything else thinks
// (mode 0). Step 2: while in the grapple, on the floor (flags5c 0x20) with the rule 0x100 off, the
// count-out option (s8 0x800A4050) on and fewer than 3 counts left (0x80175120), R is pressed (+0x0E);
// out of the grapple, mode 0.
void ai_mode_26_grapple() {
    switch (mem_s32(blk(0x04))) {
    case 0:
        if (mem_s32(blk(0x00)) == 26 && func_80111E88()) {
            ai_set_mode(22);  // pick-up (inlined in the original)
            return;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1: {
        s32 own = mem_s32(blk(0x24));  // its own situation
        if (own == 1) {  // standing
            if (mem_s32(blk(0x00)) == 26 && mem_s16(blk(0x4E)) < 10 && (g_ai_self->flags_ee & 4)) {
                mem_w16(blk(0x0C), 0xC000);  // held: A + B
                return;
            }
            mem_w16(blk(0x0C), 0x8000);  // held: A
            return;
        }
        if (own == 62) {  // in the grapple
            mem_w32(blk(0x04), 2);
            return;
        }
        ai_set_mode(0);  // think (inlined in the original)
        return;
    }
    case 2:
        if (mem_s32(blk(0x24)) == 62) {
            if ((g_ai_self->flags5c & 0x20) && !(g_match_rules & 0x100) && mem_s8(0x800A4050) != 0 &&
                mem_s32(0x80175120) < 3)  // the count-out option, g_countout_left
                mem_w16(blk(0x0E), 0x10);  // pressed: R
            return;
        }
        ai_set_mode(0);  // think (inlined in the original)
        return;
    default:
        return;
    }
}

// N64 0x80113F50: AI mode 30, the CPU's side of the strike exchange inside a grapple (own situation
// 37). Step 0: a timer (+0x18) of 3-6 (rand_pool_next & 3, + 3). Step 1: out of situation 37 it thinks
// (mode 0); else the timer counts down and, once below 0 (so every frame from then on), acts. n is
// the CPU's exchange count (func_8010CF88: aux_timer in state 90, else -1). With flags78 0x01: a roll
// under the s16 at 0x801532C0 + 2 x (10 - n) either presses A + B (+0x0E) (weak-opponent flag with
// plan move 72, or without it the opponent's perceived spirit under 10 and a 10% roll), or pushes the
// stick up (+0x13 = 80) (plan move 70, or attrs +0x38 bit 0x01), or goes to mode 29 (lock-up move);
// a failed roll falls to the B path. Without flags78 0x01: a roll on the skill (+0x20; halved when
// the opponent's count, func_8010CFD0, is 2; 0 when under 2) goes to mode 29. The B path: B pressed
// (+0x0E), then a held input (+0x0C) from the five 4-byte (s16 move, u16 buttons) entries at
// 0x801532AC: with the weak-opponent flag and a 15% roll the plan move's entry; else with a 15% roll
// the first whose move record (32 bytes at AI block +0x90, flags at +0x1C) has 0x8000; both only when
// the record has 0x80000 and n < 3 (a match that fails sets nothing); else a random entry (r % 5),
// set unless its record has 0x80000 and n >= 3.
void ai_mode_30_grapple_strikes() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        s32 r = rand_pool_next();
        mem_w32(blk(0x18), (u32)((r & 3) + 3));  // the timer
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(0x24)) != 37) {  // its own situation: the strike exchange
        ai_set_mode(0);  // think (inlined in the original)
        return;
    }
    s32 t = mem_s32(blk(0x18)) - 1;
    mem_w32(blk(0x18), (u32)t);
    if (t >= 0)
        return;
    s32 n = func_8010CF88(g_ai_self->slot);  // the CPU's exchange count (-1 out of state 90)
    if (g_ai_self->flags78 & 1) {
        if (rand_pool_next() < mem_s16(0x801532C0 + 2u * (u32)(10 - n))) {
            s32 slot = g_ai_self->slot;
            if (mem_s8(0x801758D0 + (u32)slot) != 0) {  // the weak-opponent flag
                s32 plan = mem_s32(0x80175130 + 4u * (u32)slot);  // the planned move
                if (plan == 72) {
                    mem_w16(blk(0x0E), 0xC000);  // pressed: A + B
                    return;
                }
                if (plan == 70) {
                    mem_w8(blk(0x13), 80);  // stick up
                    return;
                }
            } else {
                if (mem_s16(blk(0x4E)) < 10 && chance_check(100)) {  // the opponent's spirit, perceived
                    mem_w16(blk(0x0E), 0xC000);  // pressed: A + B
                    return;
                }
                if (mem_u16(g_ai_self->attrs + 0x38) & 1) {
                    mem_w8(blk(0x13), 80);  // stick up
                    return;
                }
            }
            ai_set_mode(29);  // the lock-up move (inlined in the original)
            return;
        }
        // a failed roll: the B path below
    } else {
        s32 c = 0;
        s32 k = func_8010CFD0(g_ai_opp->slot);  // the opponent's exchange count (0 out of 0x5B / 0x61)
        if (k == 2)
            c = mem_s32(blk(0x20)) / 2;  // the skill, halved
        if (!(k < 3))
            c = mem_s32(blk(0x20));  // the skill
        if (chance_check(c)) {
            ai_set_mode(29);  // the lock-up move (inlined in the original)
            return;
        }
    }
    mem_w16(blk(0x0E), 0x4000);  // pressed: B
    const u32 table = 0x801532AC;  // five (s16 move, u16 buttons) entries
    if (mem_s8(0x801758D0 + (u32)(s32)g_ai_self->slot) != 0 && chance_check(150)) {
        for (s32 i = 0; i < 5; i++) {
            u32 e = table + 4u * (u32)i;
            s32 plan = mem_s32(0x80175130 + 4u * (u32)(s32)g_ai_self->slot);  // the planned move
            if (plan == mem_s16(e)) {
                if ((mem_u32(mem_u32(blk(0x90)) + 32u * (u32)plan + 0x1C) & 0x80000) && n < 3)
                    mem_w16(blk(0x0C), mem_u16(e + 2));  // held: the entry's buttons
                return;
            }
        }
    }
    if (chance_check(150)) {
        u32 recs = mem_u32(blk(0x90));  // the move records (read once by the original)
        for (s32 i = 0; i < 5; i++) {
            u32 e = table + 4u * (u32)i;
            u32 f = mem_u32(recs + 32u * (u32)(s32)mem_s16(e) + 0x1C);
            if (f & 0x8000) {  // a favourite
                if ((f & 0x80000) && n < 3)
                    mem_w16(blk(0x0C), mem_u16(e + 2));
                return;
            }
        }
    }
    s32 r = rand_pool_next();
    u32 e = table + 4u * (u32)(r % 5);
    if (!(mem_u32(mem_u32(blk(0x90)) + 32u * (u32)(s32)mem_s16(e) + 0x1C) & 0x80000) || n < 3)
        mem_w16(blk(0x0C), mem_u16(e + 2));  // held: the entry's buttons
}

// N64 0x8011437C: AI mode 31, the defending side of the strike exchange inside a grapple (own
// situation 38): each frame a held d-pad direction (+0x0C) from the weighted list at 0x80153040
// (ai_pick_dpad's walk, inlined). Out of situation 38 it thinks (mode 0).
void ai_mode_31_grapple_strikes_defend() {
    if (mem_s32(blk(0x24)) != 38) {
        ai_set_mode(0);  // think (inlined in the original)
        return;
    }
    mem_w16(blk(0x0C), ai_pick_dpad(0x80153040));  // inlined in the original (same walk, r drawn first)
}

// N64 0x80115894: AI modes 43 / 44 / 45, leaving the ring through the ropes. Modes 43 and 45 give up
// (mode 0) under the rules 0x404, and in step 0 with the count-out option (s8 0x800A4050) on and
// fewer than 4 counts left (0x80175120). Step 0, mode 45: past z 498 (the CPU's point, 0x8016C198)
// holds d-pad down and stays; else the d-pad by the opponent's ring quarter (+0x52: 0-1 right, 2-3
// left) into +0x10; beyond |x| 75 C-up pressed and that d-pad held (step 2), else it with C-down held
// (step 1). Step 0, modes 43 / 44: the CPU's distance to the ropes of the opponent's ring zone (+0x54;
// 0 for mode 43 when the opponent is in the ring, flags5c 0x08); under 180 C-up pressed and the d-pad
// toward the opponent held (step 2), else C-down held (step 1). Step 1: situation 4 goes to mode 132;
// situation 2 holds C-down; situation 54 (on the ropes) within 160 of an opponent in situation 8 / 11
// rolls the skill for step 4 (else step 5); others think. Step 2: C-up pressed with the d-pad (45: the
// one in +0x10; else toward the opponent) held; situation 54 steps on; standing (1) with the opponent
// in the ring, or any other situation, thinks. Step 3: on the ropes C-up held, and within 160 of an
// opponent in situation 8 / 11 the skill roll for step 4 / 5. Step 4: on the ropes L against
// situation 11, R against 8. Step 5: waits on the ropes. Off the ropes in steps 3-5: mode 0.
void ai_mode_43_leave_ring_through_ropes() {
    s32 mode = mem_s32(blk(0x00));
    if ((mode == 43 || mode == 45) && (g_match_rules & 0x404)) {
        ai_set_mode(0);  // think (inlined in the original)
        return;
    }
    switch ((u32)mem_s32(blk(0x04))) {
    case 0: {
        mode = mem_s32(blk(0x00));
        if ((mode == 43 || mode == 45) && mem_s8(0x800A4050) != 0 && mem_s32(0x80175120) < 4) {  // g_countout_left
            ai_set_mode(0);
            return;
        }
        if (mem_s32(blk(0x00)) == 45) {
            if (498.0 < (f64)mem_f32(0x8016C198)) {  // the CPU's point z
                mem_w16(blk(0x0C), 0x400);  // held: d-pad down
                return;
            }
            s32 q = mem_s16(blk(0x52));  // the opponent's ring quarter
            if (q >= 0) {
                if (q < 2)
                    mem_w16(blk(0x10), 0x100);  // d-pad right
                else if (q < 4)
                    mem_w16(blk(0x10), 0x200);  // d-pad left
            }
            if (75.0 < (f64)absf(mem_f32(0x8016C190))) {  // the CPU's point x
                u16 d = mem_u16(blk(0x10));
                mem_w16(blk(0x0E), 8);  // pressed: C-up
                mem_w32(blk(0x04), 2);
                mem_w16(blk(0x0C), d);
            } else {
                mem_w32(blk(0x04), 1);
                mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x10)) | 4));  // held: the d-pad + C-down
            }
            return;
        }
        f32 dist = 0.0f;
        bool set = true;
        switch (mem_s16(blk(0x54))) {  // the opponent's ring zone
        case 0: dist = (f32)(230.0 - (f64)mem_f32(0x8016C198)); break;
        case 1: dist = (f32)(230.0 - (f64)mem_f32(0x8016C190)); break;
        case 2: dist = (f32)((f64)mem_f32(0x8016C198) + 230.0); break;
        case 3: dist = (f32)((f64)mem_f32(0x8016C190) + 230.0); break;
        default: set = false; break;
        }
        if (mem_s32(blk(0x00)) == 43 && (g_ai_opp->flags5c & 8)) {  // the opponent in the ring
            dist = 0.0f;
            set = true;
        }
        // ? a zone outside 0-3 leaves f0 unset: the original compares whatever the register held.
        if (!set)
            VP_UNPORTED("ring zone outside 0-3: the original compares a stale f0");
        if ((f64)dist < 180.0) {
            mem_w16(blk(0x0E), 8);  // pressed: C-up
            Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
            Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
            s32 d = func_8013F5B0(&sp, &op);  // dir8_to
            mem_w16(blk(0x0C), mem_u16(0x80153C90 + 2u * (u32)d));  // held: that direction's d-pad
            mem_w32(blk(0x04), 2);
        } else {
            mem_w16(blk(0x0C), 4);  // held: C-down
            mem_w32(blk(0x04), 1);
        }
        return;
    }
    case 1: {
        s32 own = mem_s32(blk(0x24));  // its own situation
        if (own == 4) {
            ai_set_mode(132);  // inlined in the original
            return;
        }
        if (own < 5) {
            if (own == 2) {
                mem_w16(blk(0x0C), 4);  // held: C-down
                return;
            }
            ai_set_mode(0);
            return;
        }
        if (own != 54) {
            ai_set_mode(0);
            return;
        }
        if ((f64)mem_f32(blk(0x60)) < 160.0) {  // the perceived distance
            s32 o = mem_s32(blk(0x48));
            if (o == 11 || o == 8) {
                if (chance_check(mem_s32(blk(0x20))))
                    mem_w32(blk(0x04), 4);
                else
                    mem_w32(blk(0x04), 5);
            }
        }
        return;
    }
    case 2: {
        mem_w16(blk(0x0E), 8);  // pressed: C-up
        if (mem_s32(blk(0x00)) == 45) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        } else {
            Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
            Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
            s32 d = func_8013F5B0(&sp, &op);  // dir8_to
            mem_w16(blk(0x0C), mem_u16(0x80153C90 + 2u * (u32)d));
        }
        s32 own = mem_s32(blk(0x24));
        if (own == 1) {
            if (g_ai_opp->flags5c & 8)
                ai_set_mode(0);  // the original jumps into the inlined ai_set_mode past its opponent load
            return;
        }
        if (own == 54) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(0);
        return;
    }
    case 3: {
        if (mem_s32(blk(0x24)) != 54) {
            ai_set_mode(0);
            return;
        }
        bool within = (f64)mem_f32(blk(0x60)) < 160.0;
        mem_w16(blk(0x0C), 8);  // held: C-up (the branch delay slot: set either way)
        if (!within)
            return;
        s32 o = mem_s32(blk(0x48));
        if (o == 11 || o == 8) {
            if (chance_check(mem_s32(blk(0x20))))
                mem_w32(blk(0x04), 4);
            else
                mem_w32(blk(0x04), 5);
        }
        return;
    }
    case 4:
        if (mem_s32(blk(0x24)) != 54) {
            ai_set_mode(0);
            return;
        }
        if (mem_s32(blk(0x48)) == 11)
            mem_w16(blk(0x0C), 0x20);  // held: L
        if (mem_s32(blk(0x48)) == 8)
            mem_w16(blk(0x0C), 0x10);  // held: R
        return;
    case 5:
        if (mem_s32(blk(0x24)) == 54)
            return;
        ai_set_mode(0);
        return;
    default:
        return;
    }
}

// N64 0x80116410: AI mode 48: a taunt with the stick (ai_stick_taunt) unless the CPU has flags_ee
// 0x06 or the trait at 0x80175B52 is 2, then straight back to thinking (mode 0).
void ai_mode_48() {
    if (!(g_ai_self->flags_ee & 6) && mem_s8(0x80175B52) != 2)
        ai_stick_taunt();
    ai_set_mode(0);  // think (inlined in the original)
}

// N64 0x80116498: AI mode 49, a walk toward the opponent. Step 0, standing (situation 1): nothing held,
// the d-pad toward the opponent (func_8013F5B0 from the CPU's point to the opponent's, table 0x80153C90)
// kept in +0x10 and a timer (+0x18) of rand_pool_next & 0x16. Step 1, standing: the timer counts down
// (at 0 or below, mode 0). Within 180 (perceived) it resets to mode 0, and again when the opponent's
// state differs from the one noted (+0x56), but carries on; on the floor (flags5c 0x20) with a d-pad
// held it thinks and stops. Then the kept d-pad is held, replaced by the d-pad of the opponent's
// ring zone (+0x54, table 0x80153C50) when the where-class has 0x400 and the CPU's zone differs.
// Not standing: mode 0.
void ai_mode_49() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        mem_w16(blk(0x0C), 0);
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        s32 d = func_8013F5B0(&sp, &op);  // dir8_to
        mem_w16(blk(0x10), mem_u16(0x80153C90 + 2u * (u32)d));  // the d-pad toward the opponent
        s32 r = rand_pool_next();
        mem_w32(blk(0x18), (u32)(r & 0x16));  // the timer
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(0x24)) != 1) {
        ai_set_mode(0);
        return;
    }
    s32 t = mem_s32(blk(0x18)) - 1;
    mem_w32(blk(0x18), (u32)t);
    if (t <= 0) {
        ai_set_mode(0);
        return;
    }
    // ? the two resets below do not return: the code goes on and sets the held input after them.
    if ((f64)mem_f32(blk(0x60)) < 180.0)  // the perceived distance
        ai_set_mode(0);
    if (mem_s16(blk(0x56)) != g_ai_opp->state)  // the opponent's state when the mode was set
        ai_set_mode(0);
    if ((g_ai_self->flags5c & 0x20) && g_ai_self->dpad_held != 0) {
        ai_set_mode(0);
        return;
    }
    mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held: the kept d-pad
    if ((mem_u16(blk(0x8A)) & 0x400) && mem_s16(blk(0x42)) != mem_s16(blk(0x54)))
        mem_w16(blk(0x0C), mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(blk(0x54))));  // the opponent zone's d-pad
}

// N64 0x801166E8: AI mode 50. Step 0: C-down held, with the d-pad of the opponent's ring zone (+0x54,
// table 0x80153C50) when the where-class has 0x400 and the CPU's zone (+0x42) differs; step 1.
// Step 1: standing (situation 1) within 180 (perceived) presses the whole d-pad (0xF00, +0x0E) and
// goes to mode 132; situation 4 goes to mode 132; standing further off waits; anything else thinks.
void ai_mode_50() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w16(blk(0x0C), 4);  // held: C-down
        if ((mem_u16(blk(0x8A)) & 0x400) && mem_s16(blk(0x42)) != mem_s16(blk(0x54)))
            mem_w16(blk(0x0C), (u16)(mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(blk(0x54))) | 4));
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 own = mem_s32(blk(0x24));
    if (own == 1) {
        if ((f64)mem_f32(blk(0x60)) < 180.0) {
            mem_w16(blk(0x0E), 0xF00);  // pressed: the whole d-pad
            ai_set_mode(132);  // inlined in the original
        }
        return;
    }
    if (own == 4) {
        ai_set_mode(132);  // inlined in the original
        return;
    }
    ai_set_mode(0);  // think (inlined in the original)
}

// N64 0x80116CC4: AI mode 53, a timed A. Step 0: a wait (+0x18) of 0, or against an opponent in state
// 83 after a skill roll the frames left of its animation (anim_player[8] - anim_frame - 1, at least
// 0). Step 1: once the wait runs out, A held and mode 1 (engage) set, then its step forced to 1.
void ai_mode_53() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        s32 wait = 0;
        if (g_ai_opp->state == 83 && chance_check(mem_s32(blk(0x20)))) {
            wait = (s32)g_ai_opp->anim_player[8] - g_ai_opp->anim_frame - 1;  // +0x2D0
            wait &= ~wait >> 31;  // not below 0
        }
        mem_w32(blk(0x18), (u32)wait);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 t = mem_s32(blk(0x18)) - 1;
    mem_w32(blk(0x18), (u32)t);
    if (t > 0)
        return;
    mem_w16(blk(0x0C), 0x8000);  // held: A
    ai_set_mode(1);  // engage (inlined in the original; the mode is the step value, 1)
    mem_w32(blk(0x04), 1);  // and its step 1 at once
}

// N64 0x8011718C: AI mode 56, R held. Step 0: R. Step 1: in situation 14, while the opponent stays
// in the state noted (+0x56) and its animation has more than 3 frames to go (anim_frame at most
// anim_player[4] - 3), R stays held; otherwise, or out of situation 14, mode 0.
void ai_mode_56() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w16(blk(0x0C), 0x10);  // held: R
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(0x24)) == 14 && mem_s16(blk(0x56)) == g_ai_opp->state) {
        if (!((s32)g_ai_opp->anim_player[4] - 3 < g_ai_opp->anim_frame)) {  // +0x2CC
            mem_w16(blk(0x0C), 0x10);  // held: R
            return;
        }
    }
    ai_set_mode(0);  // think (inlined in the original)
}

// N64 0x80117D84: mode 62: C-left (pin) for one frame, then waits while the CPU is in the cover
// approach (situation 58, state 0x39); anything else ends the mode (Think).
// No Mercy: ai_mode_52_c_left (0x801050D0). The wait is on situation 58 (No Mercy 53); otherwise no
// difference found. (Not paired by the group file; lined up by the code.)
void ai_mode_62() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0:
        mem_w16(blk(0x0C), 2);  // held: C-left
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1:
        if (mem_s32(blk(0x24)) != 58)  // its own situation: no longer the cover approach
            ai_set_mode(0);  // think (inlined in the original)
        return;
    default:
        return;
    }
}

// N64 0x801185F4: mode 65, a long wait: up to 150 frames (timer +0x18) while standing (situation 1),
// the opponent not dazed (16) and still in the state it was in when the mode began (+0x56); then Think.
// No Mercy: ai_mode_55_wait_long (0x801057BC). No difference found beyond the block offsets.
// (Not paired by the group file; lined up by the code and by ai_decide_wait_or_engage.)
void ai_mode_65() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0:
        mem_w32(blk(0x18), 150);  // the mode timer
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1: {
        if (mem_s32(blk(0x48)) == 16) {  // the opponent's situation: dazed
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        if (mem_s32(blk(0x24)) != 1 || mem_s16(blk(0x56)) != g_ai_opp->state) {  // not standing, or the opponent changed state
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t >= 0)
            return;
        ai_set_mode(0);  // think (inlined in the original)
        return;
    }
    default:
        return;
    }
}

// N64 0x801186F4: mode 66, on the apron: holds the d-pad away from the opponent (the direction from
// its point to the CPU's) while standing (situation 1) and the opponent dives (situation 26) from the
// corner it is within 380 of; anything else ends the mode (Think).
// No Mercy: ai_mode_56_dodge_dive (0x80105854). The dive is situation 26 (No Mercy 25); the corner
// distances are at block +0x74 (No Mercy +0x6C); the direction is func_8013F5B0 and the d-pad table
// 0x80153C90 (No Mercy dir8_to / dir8_buttons); the distance test is `380 < d` ends (No Mercy
// `380 >= d` holds: differs only for a NaN). (Not paired by the group file.)
void ai_mode_66() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // the opponent's point copy
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
        s32 dir = func_8013F5B0(&op, &sp);  // dir8 from the opponent to the CPU
        u16 b = mem_u16(0x80153C90 + 2u * (u32)dir);  // the d-pad bits for that direction
        mem_w16(blk(0x10), b);  // pending
        mem_w16(blk(0x0C), b);  // held
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1:
        if (mem_s32(blk(0x24)) != 1) {  // its own situation: not standing
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        if (380.0 < (f64)mem_f32(blk(0x74) + 4u * (u32)(s32)g_ai_opp->dir)) {  // distance to the opponent's corner
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        if (mem_s32(blk(0x48)) == 26) {  // the opponent's situation: diving
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
            return;
        }
        ai_set_mode(0);  // think (inlined in the original)
        return;
    default:
        return;
    }
}

// N64 0x80118824: modes 67 / 68, out of the opponent's corner while it is perched / diving
// (situation 26): the d-pad toward its corner (0x80153C60 by its dir; 68 also C-down once, then
// nothing pending), until within 160 of it: standing goes to mode 1, otherwise presses the whole d-pad
// (0x0F00) and goes to mode 132 (keep running). The opponent leaving situation 26 ends it the same
// way, standing to Think. A run rebound (situation 4) goes to 132; mode 68 standing ends at once.
// No Mercy: ai_mode_57_move_from_corner (0x80105934). The corner situation is 26 (No Mercy 25); the
// d-pad table is 0x80153C60 (No Mercy 0x8014D228), the corner distances block +0x74 (No Mercy +0x6C);
// keep running is mode 132 (No Mercy 119). No difference in the logic found. (Not paired by the
// group file; lined up by ai_decide_wait_or_engage.)
void ai_mode_67() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0:
        if (mem_s32(blk(0x00)) == 67) {
            u16 b = mem_u16(0x80153C60 + 2u * (u32)(s32)g_ai_opp->dir);  // the d-pad toward the opponent's corner
            mem_w16(blk(0x10), b);  // pending
            mem_w16(blk(0x0C), b);  // held
        } else {
            u16 b = mem_u16(0x80153C60 + 2u * (u32)(s32)g_ai_opp->dir);
            mem_w16(blk(0x10), 0);  // pending: nothing
            mem_w16(blk(0x0C), (u16)(b | 4));  // held: that way and C-down (run)
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1: {
        s32 sit = mem_s32(blk(0x24));  // its own situation
        if (sit != 2) {  // not running
            if (sit >= 3) {
                if (sit == 4)  // run rebound
                    ai_set_mode(132);  // keep running (inlined in the original)
                else
                    ai_set_mode(0);  // think (inlined in the original)
                return;
            }
            if (sit != 1) {  // not standing
                ai_set_mode(0);  // think (inlined in the original)
                return;
            }
            if (mem_s32(blk(0x00)) == 68) {
                ai_set_mode(0);  // think (inlined in the original)
                return;
            }
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
        }
        if (mem_s32(blk(0x48)) != 26) {  // the opponent left the corner
            if (g_ai_self->state == 1) {  // standing
                ai_set_mode(0);  // think (inlined in the original)
            } else {
                mem_w16(blk(0x0E), 0x0F00);  // pressed: the whole d-pad
                ai_set_mode(132);  // keep running (inlined in the original)
            }
            return;
        }
        if ((f64)mem_f32(blk(0x74) + 4u * (u32)(s32)g_ai_opp->dir) < 160.0) {  // distance to its corner
            if (g_ai_self->state == 1) {  // standing
                ai_set_mode(1);  // engage (inlined in the original)
            } else {
                mem_w16(blk(0x0E), 0x0F00);  // pressed: the whole d-pad
                ai_set_mode(132);  // keep running (inlined in the original)
            }
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8011AD50: mode 81: holds d-pad down while the CPU's z (its point copy) is 330 or more; the
// mode ends (Think) once z is below 330, and d-pad down is still held that frame.
// No Mercy: ai_mode_71_walk_down (0x8010761C). No difference found. (Not paired by the group file.)
void ai_mode_81() {
    if ((f64)mem_f32(0x8016C198) < 330.0)  // the CPU's point copy, z
        ai_set_mode(0);  // think (inlined in the original)
    mem_w16(blk(0x0C), 0x400);  // held: d-pad down
}

// N64 0x8011AFBC: modes 83-86, at a downed opponent: 83 / 85 press C-left when the opponent is face up
// (flags8a 0x01), 84 / 86 when face down, then wait it out (situation 58, then 52 / 58 until
// standing); otherwise (or after) the opponent still on the mat (flags5c 0x200): 83 / 84 go on, 85 / 86
// first get it lying (flags5c 0x400) through mode 23 (the pick-up, coming back to this mode), then B,
// waited out through situation 9.
// No Mercy: ai_mode_73_c_left_at_downed_opponent (0x80107854). The on-the-mat and lying tests are
// flags5c 0x200 / 0x400 (No Mercy flags80 0x08 / 0x10); the waits are situations 58, 52 (No Mercy 53,
// 47); the return mode is block +0x8E (No Mercy +0x86). No difference in the logic found.
void ai_mode_83_c_left_at_downed() {
    switch (mem_s32(blk(0x04))) {  // the step (jump table 0x80156970, steps 0-5)
    case 0: {
        s32 mode = mem_s32(blk(0x00));
        mem_w16(blk(0x8E), 0);  // the return mode
        bool c_left;
        if (mode == 83 || mode == 85)
            c_left = (g_ai_opp->flags8a & 1) != 0;  // face up
        else if (mode == 84 || mode == 86)
            c_left = !(g_ai_opp->flags8a & 1);  // face down
        else
            return;
        if (c_left) {
            mem_w16(blk(0x0C), 2);  // held: C-left
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else {
            mem_w32(blk(0x04), 3);
        }
        return;
    }
    case 1:
        if (mem_s32(blk(0x24)) == 58)  // its own situation: the cover approach
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(0);  // think (inlined in the original)
        return;
    case 2: {
        s32 sit = mem_s32(blk(0x24));  // its own situation
        if (sit == 52 || sit == 58)
            return;
        if (sit == 1)  // standing
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(0);  // think (inlined in the original)
        return;
    }
    case 3: {
        u16 of = g_ai_opp->flags5c;
        if (!(of & 0x200)) {  // the opponent no longer on the mat
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        s32 mode = mem_s32(blk(0x00));
        if (mode < 83)
            return;
        if (mode < 85) {  // 83, 84
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if (mode >= 87)
            return;
        if (of & 0x400) {  // 85, 86: lying
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        // ai_set_mode(23) inlined, with the return mode stored after the mode word.
        mem_w16(blk(0x8E), (u16)mode);  // come back to this mode
        ai_set_mode(23);  // the pick-up
        return;
    }
    case 4:
        if (!(g_ai_opp->flags5c & 0x200)) {  // the opponent no longer on the mat
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        mem_w16(blk(0x0C), 0x4000);  // held: B
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 5:
        if (mem_s32(blk(0x24)) != 9)  // its own situation: the ground strike over
            ai_set_mode(0);  // think (inlined in the original)
        return;
    default:
        return;
    }
}

// N64 0x8011B278: modes 87-91, at a downed opponent: 88 / 90 C-left when face up, 89 / 91 when face
// down (90 / 91 first get it lying through mode 23), as ai_mode_83_c_left_at_downed; 87 only the run:
// a direction away from the opponent (turned a quarter, at even odds either way, when the CPU is past
// 150 from the ring centre and that direction is within 768 of the centre's), walked while standing
// until past the body distance + 20 (a d-pad already held ends it), then C-down, and B in reach
// while running; a rebound (situation 4) goes to mode 132. The opponent must stay down (situation 15)
// through the walk.
// No Mercy: ai_mode_77_c_left_or_strike_at_downed_opponent (0x80107A64). The distance from the centre
// is func_8013F880(centre, own point) and the centre's direction func_8013F5B0(centre, own point) (No
// Mercy vec2_len and angle_dir8(vec_xz_angle)); the angle table is 0x80153C70 (No Mercy 0x8014D238),
// the d-pad table 0x80153C90; the walk test is `body + 20 < dist` goes on (No Mercy `dist <= body +
// 20` walks: differs only for a NaN); flags5c 0x200 / 0x400 (No Mercy flags80 0x08 / 0x10);
// situations 58, 52 (No Mercy 53, 47); keep running is mode 132 (No Mercy 119). No other difference
// found.
void ai_mode_87_c_left_or_strike_at_downed() {
    switch (mem_s32(blk(0x04))) {  // the step (jump table 0x80156988, steps 0-7)
    case 0: {
        s32 mode = mem_s32(blk(0x00));
        mem_w16(blk(0x8E), 0);  // the return mode
        bool c_left;
        switch (mode) {  // jump table 0x801569A8 on mode - 87
        case 87:
            mem_w32(blk(0x04), 4);  // straight to the run
            return;
        case 88: case 90:
            c_left = (g_ai_opp->flags8a & 1) != 0;  // face up
            break;
        case 89: case 91:
            c_left = !(g_ai_opp->flags8a & 1);  // face down
            break;
        default:
            return;
        }
        if (c_left) {
            mem_w16(blk(0x0C), 2);  // held: C-left
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else {
            mem_w32(blk(0x04), 3);
        }
        return;
    }
    case 1:
        if (mem_s32(blk(0x24)) == 58)  // its own situation: the cover approach
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(0);  // think (inlined in the original)
        return;
    case 2: {
        s32 sit = mem_s32(blk(0x24));  // its own situation
        if (sit == 52 || sit == 58)
            return;
        if (sit == 1)  // standing
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(0);  // think (inlined in the original)
        return;
    }
    case 3: {
        u16 of = g_ai_opp->flags5c;
        if (!(of & 0x200)) {  // the opponent no longer on the mat
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        s32 mode = mem_s32(blk(0x00));
        if (mode < 88)
            return;
        if (mode < 90) {  // 88, 89
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if (mode >= 92)
            return;
        if (of & 0x400) {  // 90, 91: lying
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        // ai_set_mode(23) inlined, with the return mode stored after the mode word.
        mem_w16(blk(0x8E), (u16)mode);  // come back to this mode
        ai_set_mode(23);  // the pick-up
        return;
    }
    case 4: {
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // the opponent's point copy
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
        // The ring centre: x and z are zeroed on the stack; y is an unset stack word, which neither
        // callee reads.
        Vec3 centre = {0.0f, 0.0f, 0.0f};
        s32 d = func_8013F5B0(&op, &sp);  // dir8 from the opponent to the CPU
        f32 out = func_8013F880(&centre, &sp, nullptr);  // the CPU's distance from the centre
        if (150.0 < (f64)out) {
            s32 c = func_8013F5B0(&centre, &sp);  // dir8 from the centre to the CPU
            if (abs_i(func_8013F67C(mem_s32(0x80153C70 + 4u * (u32)c), mem_s32(0x80153C70 + 4u * (u32)d))) < 768)
                d = (d + (chance_check(500) ? 2 : -2)) & 7;  // a quarter turn off the way out
        }
        mem_w16(blk(0x10), mem_u16(0x80153C90 + 2u * (u32)d));  // pending: the d-pad for that direction
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 5:
        if (g_ai_self->state != 1) {  // not standing
            ai_set_mode(0);  // think (inlined in the original)
        } else if ((f64)mem_f32(blk(0x84)) + 20.0 < (f64)mem_f32(blk(0x68))) {  // past the body distance + 20
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else if (g_ai_self->dpad_held != 0) {
            ai_set_mode(0);  // think (inlined in the original)
        } else {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
        }
        if (mem_s32(blk(0x48)) != 15)  // the opponent's situation: no longer down
            ai_set_mode(0);  // think (inlined in the original)
        return;
    case 6:
        mem_w16(blk(0x0C), 4);  // held: C-down (run)
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 7: {
        s32 sit = mem_s32(blk(0x24));  // its own situation
        if (sit == 4) {  // run rebound
            ai_set_mode(132);  // keep running (inlined in the original)
        } else if (sit < 5) {
            if (sit == 2) {  // running
                if (mem_f32(blk(0x68)) < mem_f32(blk(0x84))) {  // in reach of its body
                    mem_w16(blk(0x0E), 0x4000);  // pressed: B
                    mem_w16(blk(0x0C), 0x4000);  // held: B
                }
            } else {
                ai_set_mode(0);  // think (inlined in the original)
            }
        } else if (sit != 10) {
            ai_set_mode(0);  // think (inlined in the original)
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8011BE14: modes 97 / 98, the CPU and its opponent in the same ring zone, on the apron: walks
// until within 30 of the opponent along the side's axis (97: x on zones 0 / 2, z on 1 / 3; 98: always
// z), then, the opponent not bouncing (flags5c 0x01), not in situation 53, and the CPU on the apron
// (flags5c 0x10), A with the d-pad toward the opponent's zone side (97) or d-pad right / left by the
// opponent's quarter 0 / 3 (98), and waits out situation 27. Mode 98 first holds d-pad right / left
// (quarter 0 / 3; other quarters end the mode) until its d-pad shows it.
// No Mercy: ai_mode_87_walk_to_opponent_zone_axis (0x8010838C), not hit_candidates as the group's
// call-graph pairing says. Mode 98 is new (its z axis, its step 0 and its d-pad in step 2); a zone
// outside 0-3 is not ended here (No Mercy ends it, see the // ? below); the tests are flags5c 0x01 /
// 0x10 (No Mercy flags80 0x01 / location 0x02), situations 53 / 27 (No Mercy 48 / 26); the zone
// d-pad table is 0x80153C50 (No Mercy 0x8014D218).
void ai_mode_97_hit_candidates() {
    s32 zone = mem_s16(blk(0x42));  // its own ring zone
    if (zone != mem_s16(blk(0x54))) {  // not the opponent's
        ai_set_mode(0);  // think (inlined in the original)
        return;
    }
    s32 mode = mem_s32(blk(0x00));
    f32 own, other;  // the axis coordinate of the CPU's and the opponent's point copies (f22 / f20)
    if (mode == 98 || zone == 1 || zone == 3) {
        own = mem_f32(0x8016C198);
        other = mem_f32(0x80175B48);
    } else if (zone == 0 || zone == 2) {
        own = mem_f32(0x8016C190);
        other = mem_f32(0x80175B40);
    } else {
        // ? the asm leaves f22 / f20 holding the caller's values; the zone comes from ring_zone_of
        // (0-3), so this is not reached.
        VP_UNPORTED("zone out of 0-3: the axis values are the caller's f22 / f20");
    }
    f32 d = absf(own - other);
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        if (mode != 98) {
            mem_w32(blk(0x04), 1);
            return;
        }
        s32 q = mem_s16(blk(0x52));  // the opponent's ring quarter
        u16 b;
        if (q == 0) {
            b = 0x100;  // d-pad right
        } else if (q == 3) {
            b = 0x200;  // d-pad left
        } else {
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        mem_w16(blk(0x0C), b);  // held
        // ? a u16 read at +0xA4: the upper half of the s32 dpad_held.
        if ((u16)((u32)g_ai_self->dpad_held >> 16) & mem_u16(blk(0x0C)))
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1:
        if (g_ai_self->state != 1) {  // not standing
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        if ((f64)d < 30.0) {
            mem_w32(blk(0x04), 2);
            return;
        }
        if (mode == 98) {
            mem_w16(blk(0x0C), other < own ? 0x400 : 0x800);  // held: d-pad down / up
            return;
        }
        switch (zone) {
        case 1: case 3:
            mem_w16(blk(0x0C), other < own ? 0x400 : 0x800);  // held: d-pad down / up
            return;
        case 0: case 2:
            mem_w16(blk(0x0C), other < own ? 0x200 : 0x100);  // held: d-pad left / right
            return;
        default:
            return;
        }
    case 2: {
        if (g_ai_opp->flags5c & 1)
            return;
        if (mem_s32(blk(0x48)) == 53) {  // the opponent's situation
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        if (!(g_ai_self->flags5c & 0x10)) {  // not on the apron
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        mem_w16(blk(0x0E), 0x8000);  // pressed: A
        u16 b;
        if (mode == 98) {
            s32 q = mem_s16(blk(0x52));  // the opponent's ring quarter
            if (q == 0) {
                b = 0x100;  // d-pad right
            } else if (q == 3) {
                b = 0x200;  // d-pad left
            } else {
                ai_set_mode(0);  // think (inlined in the original)
                return;
            }
        } else {
            b = mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(blk(0x54)));  // the d-pad toward the opponent's zone side
        }
        mem_w16(blk(0x0C), b);  // held
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 3:
        if (mem_s32(blk(0x24)) != 27)  // its own situation: the leap over
            ai_set_mode(0);  // think (inlined in the original)
        return;
    default:
        return;
    }
}

// N64 0x8011C1F8: mode 99, a running attack: C-down (not with 0x800B5D14 at 4 in zone 0); running
// (situation 2), within the list block's reach (+0x60 of the block at AI +0x94) of the perceived
// distance, A (at an opponent in situation 53 the whole d-pad instead); ends with situation 27 over.
// No Mercy: ai_mode_88_run_attack (0x801085D8). New: step 0 ends the mode (Think) when the byte at
// 0x800B5D14 is 4 and the CPU's zone (+0x42) is 0; the situations are 53 / 27 (No Mercy 48 / 26); the
// list block pointer is AI +0x94 (No Mercy +0x8C). (Not paired by the group file; lined up by
// ai_decide_apron_jump.)
void ai_mode_99() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0:
        // ? 0x800B5D14: a byte global (also tested against 4 in the dive code), not known.
        if (mem_u8(0x800B5D14) == 4 && mem_s16(blk(0x42)) == 0) {
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        mem_w16(blk(0x0C), 4);  // held: C-down (run)
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1:
        if (mem_s32(blk(0x24)) != 2) {  // its own situation: not running
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        if (mem_f32(blk(0x60)) < mem_f32(mem_u32(blk(0x94)) + 0x60)) {  // perceived distance within the reach
            if (mem_s32(blk(0x48)) == 53) {  // the opponent's situation
                mem_w16(blk(0x0E), 0x0F00);  // pressed: the whole d-pad
                return;
            }
            mem_w16(blk(0x0E), 0x8000);  // pressed: A
            mem_w16(blk(0x0C), 0x8000);  // held: A
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        }
        return;
    case 2:
        if (mem_s32(blk(0x24)) != 27)  // its own situation: the running move over
            ai_set_mode(0);  // think (inlined in the original)
        return;
    default:
        return;
    }
}

// N64 0x8011CD84: mode 103, a downed opponent (situation 15): runs (C-down) toward the corner of its
// quarter; standing within 60 of that corner goes on, then (standing, the opponent still down) holds
// the way there and presses A once its d-pad shows it. Situation 28 (the apron move) is the next
// step's landing. Under rule 0x10000 an opponent in state 49 (0x31, the TKO check) ends it.
// No Mercy: ai_mode_92_go_to_corner (0x80108E28). New: the rule 0x10000 / opponent state 49 end in
// step 2. The corner is an x / z pair at 0x80153BF0 + 8 x quarter, y unset (No Mercy a Vec3 at
// 0x8014D1A8 + 12 x quarter); the distance is func_8013F880 (No Mercy dist_to); the d-pad table is
// 0x80153C60 (No Mercy 0x8014D228); the situations are 47 / 28 (No Mercy 42 / 27); keep running is
// mode 132 (No Mercy 119); step 2 checks its own situation before the opponent's (same result). Not
// paired by the group file; lined up by ai_try_ground_move.
void ai_mode_103() {
    s32 q = mem_s16(blk(0x52));  // the opponent's ring quarter
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        u16 b = (u16)(mem_u16(0x80153C60 + 2u * (u32)q) | 4);  // the d-pad toward its corner, C-down
        mem_w16(blk(0x10), b);  // pending
        mem_w16(blk(0x0C), b);  // held
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        if (mem_s32(blk(0x48)) != 15) {  // the opponent's situation: no longer down
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        s32 sit = mem_s32(blk(0x24));  // its own situation
        if (sit == 2)  // running
            return;
        if (sit == 1) {  // standing
            // The quarter's corner; y is an unset stack word, which func_8013F880 does not read.
            Vec3 corner = {mem_f32(0x80153BF0 + 8u * (u32)q), 0.0f, mem_f32(0x80153BF4 + 8u * (u32)q)};
            Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
            if ((f64)func_8013F880(&corner, &sp, nullptr) < 60.0)
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            else
                mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
            return;
        }
        if (sit == 4) {  // run rebound
            ai_set_mode(132);  // keep running (inlined in the original)
            return;
        }
        if (sit == 47) {  // leapfrog / run dodge
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
            return;
        }
        ai_set_mode(0);  // think (inlined in the original)
        return;
    }
    case 2: {
        s32 sit = mem_s32(blk(0x24));  // its own situation
        if (sit == 28) {  // the apron move
            mem_w32(blk(0x04), 3);
            return;
        }
        if (sit != 1) {  // not standing
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        if (mem_s32(blk(0x48)) != 15) {  // the opponent no longer down
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        if ((g_match_rules & 0x10000) && g_ai_opp->state == 49) {  // the opponent in the TKO check (0x31)
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        mem_w16(blk(0x0C), mem_u16(0x80153C60 + 2u * (u32)q));  // held: the way to the corner
        if ((u32)g_ai_self->dpad_held & (u32)mem_u16(0x80153C60 + 2u * (u32)q))
            mem_w16(blk(0x0E), 0x8000);  // pressed: A
        return;
    }
    default:
        return;
    }
}

// N64 0x8011D064: AI mode 104. Step 0: with flags_ee 0x04 pushes the stick up (AI block +0x13 = 80)
// and goes on to step 1, else thinks. Step 1: in its own situation 1 with flags_ee 0x08 and the
// opponent within 130 (perceived distance) goes to mode 2; situation 48 waits; anything else thinks.
void ai_mode_104() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0:
        if (g_ai_self->flags_ee & 4) {
            mem_w8(blk(0x13), 80);  // stick y: up
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(0);  // think (inlined in the asm)
        return;
    case 1: {
        s32 own = mem_s32(blk(0x24));  // its own situation
        if (own == 1) {
            if ((g_ai_self->flags_ee & 8) && (f64)mem_f32(blk(0x60)) < 130.0) {  // perceived distance
                ai_set_mode(2);  // inlined in the asm
                return;
            }
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        if (own == 48)
            return;
        ai_set_mode(0);  // think (inlined in the asm)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011D1B8: AI mode 105, a detour that comes back to the mode noted in AI block +0x8E. Step 0:
// holds L (0x20); step 1: its own situation 22 goes on to step 2, anything else clears the return
// mode and thinks; step 2 waits through situation 22, then sets the return mode (step 1 of it when
// that mode is 2).
void ai_mode_105() {
    s32 step = mem_s32(blk(0x04));
    switch (step) {
    case 0:
        mem_w16(blk(0x0C), 0x20);  // held: L
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1:
        if (mem_s32(blk(0x24)) == 22) {  // its own situation
            mem_w32(blk(0x04), 2);
            return;
        }
        mem_w16(blk(0x8E), 0);  // the return mode
        ai_set_mode(0);         // think (inlined in the asm)
        return;
    case 2:
        if (mem_s32(blk(0x24)) == 22)
            return;
        ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
        if (mem_s16(blk(0x8E)) == 2)      // return mode 2: resume it at step 1 (the asm compares with the step, 2)
            mem_w32(blk(0x04), 1);
        return;
    default:
        return;
    }
}

// N64 0x8011D9B0: AI mode 111, a detour that comes back to the mode noted in AI block +0x8E (modes 4 /
// 5 set it). Step 0: walks at the opponent (the d-pad toward its point from 0x80153C90) and moves on
// to step 1 within 90; thinks when the opponent's state is no longer the one noted at +0x56 (the
// d-pad is written all the same). Step 1: holds L (0x20); step 2: its own situation 56 goes on to
// step 3, anything else clears the return mode and thinks; step 3 waits through situation 56, then
// sets the return mode, at step 1 for mode 2 and step 4 for modes 4 / 5.
void ai_mode_111() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        if ((f64)mem_f32(blk(0x68)) < 90.0)  // the distance to the opponent
            mem_w32(blk(0x04), 1);
        if (mem_s16(blk(0x56)) != g_ai_opp->state)  // the opponent's state when the mode was set
            ai_set_mode(0);                          // think (inlined in the asm)
        // The CPU's and the opponent's point_120 copies (No Mercy A_AI_SELF_POINT / A_AI_OPP_POINT).
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        s32 d = func_8013F5B0(&sp, &op);  // dir8_to
        mem_w16(blk(0x0C), mem_u16(0x80153C90 + 2u * (u32)d));  // held: that direction's d-pad bits
        return;
    }
    case 1:
        mem_w16(blk(0x0C), 0x20);  // held: L
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 2:
        if (mem_s32(blk(0x24)) == 56) {  // its own situation
            mem_w32(blk(0x04), 3);
            return;
        }
        mem_w16(blk(0x8E), 0);  // the return mode
        ai_set_mode(0);         // think (inlined in the asm)
        return;
    case 3: {
        if (mem_s32(blk(0x24)) == 56)
            return;
        ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
        s16 ret = mem_s16(blk(0x8E));
        if (ret == 2) {
            mem_w32(blk(0x04), 1);
            return;
        }
        if (ret == 4 || ret == 5)  // the asm tests ret >= 2, < 6, >= 4
            mem_w32(blk(0x04), 4);
        return;
    }
    default:
        return;
    }
}

// N64 0x8011E540: AI mode 116, the attacker's side of the strikes on a downed opponent. Step 0: a
// timer (AI block +0x18) of 3-6 frames (rand_pool_next & 3, + 3). Step 1: waits through its own
// situation 39 (getting on); in situation 40 counts the timer down, and once it is below 0 (it is not
// reset, so from then on every frame) while its state waits at step 2: A by the chance
// func_8011E6DC gives (from the opponent), else by the chance func_8011E7E4 gives (falls with the
// opponent's health, AI block +0x4C) the stick for a taunt while mounting (ai_stick_taunt), else B
// with a d-pad direction picked from the table at 0x80153040. Any other situation: think.
void ai_mode_116_ground_strikes() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        s32 r = rand_pool_next();
        mem_w32(blk(0x18), (u32)((r & 3) + 3));  // the mode's own timer
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        s32 own = mem_s32(blk(0x24));  // its own situation
        if (own == 39)
            return;
        if (own != 40) {
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t >= 0)
            return;
        if (g_ai_self->state_step != 2)
            return;
        if (chance_check(func_8011E6DC())) {
            mem_w16(blk(0x0E), 0x8000);  // pressed: A
            return;
        }
        if (chance_check(func_8011E7E4())) {
            ai_stick_taunt();
            return;
        }
        mem_w16(blk(0x0E), 0x4000);                  // pressed: B
        mem_w16(blk(0x0C), ai_pick_dpad(0x80153040));  // held: a d-pad direction (inlined in the asm)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011E9A8: AI mode 117, the defender's side of the strikes on a downed opponent. Waits through
// its own situation 41; in situation 42, while the attacker is at step 4 of its state: against a
// blow with the attacker's state_flags 0x200 (the mounting taunt), by the skill chance (AI block
// +0x20) a 2-frame timer then the stick up (+0x13 = 80) every frame while that lasts (step 1), else
// step 2, which waits for it to end; against any other blow a d-pad direction picked each frame from
// the table at 0x80153040 (the guard). Back at step 0 once the attacker leaves step 4 or the bit
// clears; out of situation 42 (41 at step 0): think.
void ai_mode_117_ground_strikes_defend() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        s32 own = mem_s32(blk(0x24));  // its own situation
        if (own == 41)
            return;
        if (own != 42) {
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        Wrestler *o = g_ai_opp;
        if (o->state_step != 4)
            return;
        if (o->state_flags & 0x200) {
            if (chance_check(mem_s32(blk(0x20)))) {  // skill
                mem_w32(blk(0x18), 2);  // the mode's own timer
                mem_w32(blk(0x04), 1);
            } else {
                mem_w32(blk(0x04), 2);
            }
            return;
        }
        mem_w16(blk(0x0C), ai_pick_dpad(0x80153040));  // held: a d-pad direction (inlined in the asm)
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 42) {
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t >= 0)
            return;
        Wrestler *o = g_ai_opp;
        if (o->state_step == 4 && (o->state_flags & 0x200)) {
            mem_w8(blk(0x13), 80);  // stick y: up
            return;
        }
        mem_w32(blk(0x04), 0);
        return;
    }
    case 2: {
        if (mem_s32(blk(0x24)) != 42) {
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        Wrestler *o = g_ai_opp;
        if (o->state_step != 4) {
            mem_w32(blk(0x04), 0);
            return;
        }
        if (!(o->state_flags & 0x200))
            mem_w32(blk(0x04), 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x8011F4A0: AI modes 124 / 125: in a lock-up (its own situation 13) with flags78 0x80, holds
// and presses L (0x20, mode 124) or C-up (0x08, any other mode); otherwise thinks.
void ai_mode_124_lockup_l_or_c_up() {
    if (mem_s32(blk(0x24)) == 13 && (g_ai_self->flags78 & 0x80)) {
        u16 v = mem_s32(blk(0x00)) == 124 ? 0x20 : 8;  // L / C-up
        mem_w16(blk(0x0E), v);  // pressed
        mem_w16(blk(0x0C), v);  // held
        return;
    }
    ai_set_mode(0);  // think (inlined in the asm)
}

// N64 0x8011F538: AI mode 126. Step 0: thinks with SPECIAL (flags_ee 0x02) or the trait byte
// 0x80175B52 == 2, or unless the slot's animation for move 232 (0x80090880 + 1096 x slot) is of one
// of twelve styles (the s16 table at 0x8016D0B0, + 8278: 12776-12778, 12780, 12926, 12929, 12930,
// 12932, 12933, 13086-13088); else presses C-down (4) and holds C-down with the d-pad from
// 0x80153C68 for the opponent's ring quarter (AI block +0x52) when the CPU is more than 100 from the
// corner opposite it (+0x74 by quarter ^ 2), else for quarter ^ 1; step 1. Step 1, by its own
// situation: 4 goes to mode 132, 2 pushes the stick up (+0x13 = 80), 48 waits, anything else thinks.
void ai_mode_126() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        Wrestler *s = g_ai_self;
        if ((s->flags_ee & 2) || mem_s8(0x80175B52) == 2) {  // SPECIAL; a trait byte
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        // The slot's animation for move 232 (the per-slot table at 0x800906B0, entry 232), then its
        // style in the s16 table at 0x8016D0B0; the asm adds 8278 before comparing.
        s16 anim = mem_s16(0x80090880 + 1096u * (u32)(s32)s->slot);
        s32 v = mem_s16(0x8016D0B0 + 2u * (u32)(s32)anim) + 8278;
        switch (v) {
        case 12776: case 12777: case 12778: case 12780:
        case 12926: case 12929: case 12930: case 12932: case 12933:
        case 13086: case 13087: case 13088:
            break;
        default:
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        u16 q = mem_u16(blk(0x52));  // the opponent's ring quarter
        mem_w16(blk(0x0E), 4);       // pressed: C-down
        f32 d = mem_f32(blk(0x74) + 4u * (u32)(s32)(s16)(q ^ 2));  // the distance to the opposite corner
        s32 i = (100.0 < (f64)d) ? (s32)(s16)q : (s32)(s16)(q ^ 1);
        mem_w16(blk(0x0C), (u16)(mem_u16(0x80153C68 + 2u * (u32)i) | 4));  // held: that d-pad + C-down
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        s32 own = mem_s32(blk(0x24));  // its own situation
        if (own == 4) {
            ai_set_mode(132);  // inlined in the asm
            return;
        }
        if (own == 2) {
            mem_w8(blk(0x13), 80);  // stick y: up
            return;
        }
        if (own == 48)
            return;
        ai_set_mode(0);  // think (inlined in the asm)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011FB20: AI mode 128. Step 0: needs the opponent in situation 46 (AI block +0x48), else
// thinks; a timer (+0x18) of the opponent's anim_frames_left - 6 - the s16 at +4 of the slot's list
// block (+0x94). Step 1: until the timer runs out, beyond 130 the d-pad toward the opponent
// (0x80153C90); then holds B and goes on to step 2. Step 2: its own situation 8, holding B while in
// state 34; any other situation thinks.
void ai_mode_128() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        if (mem_s32(blk(0x48)) != 46) {  // the opponent's situation
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        s32 t = g_ai_opp->anim_frames_left;
        mem_w32(blk(0x18), (u32)t);  // the mode's own timer (written twice by the original)
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w32(blk(0x18), (u32)(t - 6 - mem_s16(mem_u32(blk(0x94)) + 4)));  // +0x94: the slot's list block
        return;
    }
    case 1: {
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t < 0) {
            mem_w16(blk(0x0C), 0x4000);  // held: B
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if (130.0 < (f64)mem_f32(blk(0x68))) {  // the distance to the opponent
            // The CPU's and the opponent's point_120 copies (No Mercy A_AI_SELF_POINT / A_AI_OPP_POINT).
            Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
            Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
            s32 d = func_8013F5B0(&sp, &op);  // dir8_to
            mem_w16(blk(0x0C), mem_u16(0x80153C90 + 2u * (u32)d));  // held: that direction's d-pad bits
        }
        return;
    }
    case 2:
        if (mem_s32(blk(0x24)) != 8) {  // its own situation
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        if (g_ai_self->state == 34)
            mem_w16(blk(0x0C), 0x4000);  // held: B
        return;
    default:
        return;
    }
}

// N64 0x801207D8: AI mode 132: in its own situation 2 presses all four d-pad bits (0x0F00); waits
// through situation 4; anything else thinks.
void ai_mode_132() {
    s32 own = mem_s32(blk(0x24));  // its own situation
    if (own == 2) {
        mem_w16(blk(0x0E), 0x0F00);  // pressed: all four d-pad bits
        return;
    }
    if (own == 4)
        return;
    ai_set_mode(0);  // think (inlined in the asm)
}

// N64 0x80120848: AI mode 133. Step 0: in ring zone 0 and in ring quarter 0 / 3 (AI block +0x40),
// notes the d-pad 0x200 / 0x100 as pending (+0x10) and goes on, else thinks. Step 1: in its own
// situation 1 holds the pending d-pad; situation 64 goes on to step 2; else thinks. Step 2 (in 64):
// within 160 (perceived) of an opponent in situation 11 or 8, by the skill chance step 3, else
// step 4. Step 3 (in 64): holds L (0x20) against situation 11, R (0x10) against 8. Step 4 waits
// through 64. Out of 64 at steps 2-4: think.
void ai_mode_133() {
    switch ((u32)mem_s32(blk(0x04))) {  // jump table 0x80156BB0, steps 0-4
    case 0: {
        if (g_ai_self->ring_zone == 0) {
            s16 q = mem_s16(blk(0x40));  // its ring quarter
            u16 v;
            if (q == 0)
                v = 0x200;
            else if (q == 3)
                v = 0x100;
            else {
                ai_set_mode(0);  // think (inlined in the asm)
                return;
            }
            mem_w16(blk(0x10), v);  // pending d-pad
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(0);  // think (inlined in the asm)
        return;
    }
    case 1: {
        s32 own = mem_s32(blk(0x24));  // its own situation
        if (own == 1) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
            return;
        }
        if (own == 64) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(0);  // think (inlined in the asm)
        return;
    }
    case 2: {
        if (mem_s32(blk(0x24)) != 64) {
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        if (!((f64)mem_f32(blk(0x60)) < 160.0))  // perceived distance
            return;
        s32 so = mem_s32(blk(0x48));  // the opponent's situation
        if (!(so == 11 || so == 8))
            return;
        if (chance_check(mem_s32(blk(0x20))))  // skill
            mem_w32(blk(0x04), 3);
        else
            mem_w32(blk(0x04), 4);
        return;
    }
    case 3:
        if (mem_s32(blk(0x24)) != 64) {
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        if (mem_s32(blk(0x48)) == 11)
            mem_w16(blk(0x0C), 0x20);  // held: L
        if (mem_s32(blk(0x48)) == 8)
            mem_w16(blk(0x0C), 0x10);  // held: R
        return;
    case 4:
        if (mem_s32(blk(0x24)) == 64)
            return;
        ai_set_mode(0);  // think (inlined in the asm)
        return;
    default:
        return;
    }
}

// N64 0x80120A88: AI mode 134: holds button 0x400 every frame (AI block +0x0C). Not standing (own
// situation 1) or without flags5c 0x40, or once the CPU's dpad_held has 0x400: mode 0 (think). Else,
// within 160 (perceived distance, +0x60), on a skill roll, and with the opponent targeting the CPU
// (its opponent is the CPU's slot): an opponent in situation 2, 3 or 8 gives mode 7, in 11 mode 24;
// otherwise the mode carries on.
void ai_mode_134() {
    mem_w16(blk(0x0C), 0x400);  // held
    if (mem_s32(blk(0x24)) != 1 || !(g_ai_self->flags5c & 0x40)) {  // its own situation: standing
        ai_set_mode(0);  // think (inlined in the original)
        return;
    }
    if (g_ai_self->dpad_held & 0x400) {
        ai_set_mode(0);  // think (inlined)
        return;
    }
    if (!((f64)mem_f32(blk(0x60)) < 160.0))  // the perceived distance
        return;
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        return;
    if (g_ai_opp->opponent != g_ai_self->slot)
        return;
    s32 so = mem_s32(blk(0x48));  // the opponent's situation
    if (so == 8 || so == 2 || so == 3)
        ai_set_mode(7);  // inlined
    else if (so == 11)
        ai_set_mode(24);  // inlined
}

// N64 0x8012D6F4: state 0x89, held from behind (paired with 0x88, the holder). Step 0: when the
// holder has flags78 0x20 (from the apron) or +0x58 0x18 the slide into place with the holder's
// animation + 1, else 7936 and step 2. Step 2: when that ends, the holder's animation + 1, the
// escape time (func_80125B08 op 5, 1.5 times with the holder's flags78 0x04) and the mash count
// reset. Step 3: without the holder's 0x20 / 0x18 byte +0x72 |= 0x12; while the holder is in 0x88:
// its state_flags 0x04 takes the next step at once, else mashing (recover_tick) breaks out (escape 0
// with in_byte, else the holder's state_flags 0x02); kept in bounds (none with flags78 0x20 or +0x58
// 0x10; +0x58 0x08 func_8013EB78 mask 0x300; else keep_in_bounds_pair); when it lets go, on.
// Step 4: the end animation (8277 / 7934 / 7942 / 7940); step 5 flags5c 0x01, kept in bounds, events.
// No Mercy: state_80_carried_escape (0x8011A06C), found by reading (the group file paired it with
// state_8C_lift_object, which is a different function). The holder's +0x58 bits 0x18 (none in No
// Mercy) take the slide-in path, skip the +0x72 flags, pick the bounds and give the end 8277; the
// non-apron start is 7936 mode 0 (No Mercy 12642 mode 6); pair_scripted_place takes a third
// argument 0; the escape time is func_80125B08 op 5 (No Mercy escape_time op 5); the flags set in
// step 3 are byte +0x72 0x12 (No Mercy flags80 0x280) and in step 5 flags5c 0x01 (No Mercy flags80
// 0x01); the bounds in step 3 have the +0x58 0x10 / 0x08 cases.
void state_89_lift_object(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        if (!(o->flags78 & 0x20) && !(o->state_counter & 0x18)) {
            wrestler_set_anim(w, 7936, 0);
            w->state_step = 2;
            return;
        }
        pair_scripted_place(w, o, 0);
        wrestler_set_anim(w, o->anim_id + 1, 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, o->anim_id + 1, 0);
        s32 e = func_80125B08(w, o, 5);  // the escape time (No Mercy's escape_time)
        w->escape = (s16)e;
        if (o->flags78 & 4)  // a strong hold: half as long again
            w->escape = (s16)(e + (s16)e / 2);
        mash_count(w, 0, 0);
        w->state_step++;
        return;
    }
    case 3:
        if (!(o->flags78 & 0x20) && !(o->state_counter & 0x18))
            wf<u8>(w, 0x72) |= 0x12;  // No Mercy's flags80 0x280 here
        if (o->state != 136) {  // 0x88: the holder lets go
            w->state_step++;
            return;
        }
        if (o->state_flags & 4) {
            wrestler_set_step(w, -1);
        } else if (recover_tick(w, ctx->pressed)) {
            if (ctx->in_byte)
                w->escape = 0;
            else
                o->state_flags |= 2;  // broke out
        }
        if (o->flags78 & 0x20)
            return;
        if (o->state_counter & 0x10)
            return;
        if (o->state_counter & 8)
            func_8013EB78(w, o, nullptr, 2.0f, 768, 2);
        else
            keep_in_bounds_pair(w, o, nullptr, 2.0f, 2);
        return;
    case 4: {
        s32 anim;
        if (o->state_counter & 0x18)
            anim = 8277;
        else if (o->flags78 & 0x20)
            anim = 7934;  // from the apron
        else if (o->state != 136)
            anim = 7942;
        else
            anim = (o->state_flags & 1) ? 7940 : 7942;  // the holder let go (0x1F04), else 0x1F06
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
        [[fallthrough]];
    }
    case 5:
        w->flags5c |= 1;
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80132428: state 0x78. Step 0: on the apron (flags5c 0x10) flags5c 0x78 cleared and 0x08 set,
// the animation by the attrs record's +0x30 bits (0x10000 7479, 0x80000 7482, none of 0x78000 or
// health_eff under 128 7477, else the last of 0x8000 7478 / 0x20000 7480 / 0x40000 7481) and step 3.
// Off the apron: unless flags5c 0x40, 0x78 cleared and 0x40 (+0x58 0x01) or 0x10 set; without
// illegal_check func_801509CC; anim_pick 1 mode 0, pair_scripted_place with no other, and on. Step 1:
// flags5c 0x01; when pair_slide_step ends: +0x58 0x01 8205; flags5c 0x40: 0x78 cleared, 0x08 set and
// 8212 (attrs 0x68000) / 8214 (0x10000) / 8216 (0x80000) / 8210; armed (flags_ef 0x01) and
// illegal_check 7810: those mode 2 into step 3; else 7487 (attrs 0x80000) / 7474 mode 2, on. Step 2:
// state_2F_bleeding (6.0); when the animation ends its id + 1, or + 2 / - 1 (attrs bit 0x10000) with
// C-button 0x08 held and illegal_check (flags5c 0x10 cleared, 0x08 set), on. Step 3: the bleeding
// and the events.
void state_78(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        u16 f = w->flags5c;
        if (f & 0x10) {  // on the apron
            w->flags5c = f & 0xFF87;
            w->flags5c |= 8;
            u32 a = mem_u32(w->attrs + 0x30);
            s32 anim = 0;  // ? the original leaves s0 as it was if none of the cases below sets it
            if (a & 0x10000) {
                anim = 7479;
            } else if (a & 0x80000) {
                anim = 7482;
            } else if (!(a & 0x78000)) {
                anim = 7477;
            } else if (wrestler_health_eff(w) < 128) {
                anim = 7477;
            } else {
                a = mem_u32(w->attrs + 0x30);  // read again after the call
                if (a & 0x8000)
                    anim = 7478;
                if (a & 0x20000)
                    anim = 7480;
                if (a & 0x40000)
                    anim = 7481;
            }
            wrestler_set_anim(w, anim, 2);
            w->state_step = 3;
            return;
        }
        if (!(f & 0x40)) {
            w->flags5c = f & 0xFF87;
            if (w->state_counter & 1)
                w->flags5c |= 0x40;
            else
                w->flags5c |= 0x10;
        }
        if (!illegal_check(w))
            func_801509CC(w);
        wrestler_set_anim(w, anim_pick(ctx, 1, 0), 0);
        pair_scripted_place(w, nullptr, 0);
        w->state_step++;
        [[fallthrough]];
    }
    case 1: {
        w->flags5c |= 1;
        if (!pair_slide_step(w, nullptr))
            return;
        s32 anim;
        if (w->state_counter & 1) {
            anim = 8205;
        } else if (w->flags5c & 0x40) {
            w->flags5c = w->flags5c & 0xFF87;
            w->flags5c |= 8;
            u32 a = mem_u32(w->attrs + 0x30);
            if (a & 0x68000)
                anim = 8212;
            else if (a & 0x10000)
                anim = 8214;
            else if (a & 0x80000)
                anim = 8216;
            else
                anim = 8210;
        } else if ((w->flags_ef & 1) && illegal_check(w)) {  // holding a weapon
            anim = 7810;
        } else {
            wrestler_set_anim(w, (mem_u32(w->attrs + 0x30) & 0x80000) ? 7487 : 7474, 2);  // 0x1D3F / 0x1D32
            w->state_step++;
            return;
        }
        wrestler_set_anim(w, anim, 2);
        w->state_step = 3;
        return;
    }
    case 2: {
        state_2F_bleeding(ctx, 6.0f);
        if (w->anim_frames_left > 0)
            return;
        s32 add = 1;
        if ((ctx->buttons & 8) && illegal_check(w)) {
            w->flags5c &= 0xFFEF;
            w->flags5c |= 8;
            add = (mem_u16(w->attrs + 0x30) & 1) ? -1 : 2;  // the upper half: attrs word bit 0x10000
        }
        wrestler_set_anim(w, w->anim_id + add, 0);
        w->state_step++;
        return;
    }
    case 3:
        state_2F_bleeding(ctx, 6.0f);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80137BD8: states 0x2D, 0x2E and 0x2F, a strike with generic move 82 / 83 / 84 and animation
// 8174 / 8175 / 8176 (mode 3) by state. Step 0: the slot's bit cleared from 0x80174EF4, the
// animation and move, on. Step 1: strike_hit_test kind 23; on a hit, on, and strike_land with flags
// 0x100000 / 0x200000 / 0x400000 by state. Steps 1 and 2: the slide (2.0), kept in bounds (2.0,
// joints 2) and the events.
void state_2D(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        // the frame's slot bits (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        s32 anim, move;
        switch (w->state) {
        case 45:
            anim = 8174;
            move = 82;
            break;
        case 46:
            anim = 8175;
            move = 83;
            break;
        case 47:
            anim = 8176;
            move = 84;
            break;
        default:
            // ? the original leaves a1 / s1 unset here (the handler is only installed for 0x2D-0x2F)
            VP_UNPORTED("state_2D: state not 0x2D-0x2F");
        }
        wrestler_set_anim(w, anim, 3);
        wrestler_set_generic_move(w, move);
        w->state_step++;
        return;
    }
    case 1: {
        s32 t = strike_hit_test(w, 23);
        if (t != -1) {
            w->state_step++;
            u32 fl;
            switch (w->state) {
            case 45:
                fl = 0x100000;
                break;
            case 46:
                fl = 0x200000;
                break;
            case 47:
                fl = 0x400000;
                break;
            default:
                // ? the original leaves s2 unset here
                VP_UNPORTED("state_2D: state not 0x2D-0x2F");
            }
            if ((u32)t >= 4)
                VP_UNPORTED("strike_hit_test slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[t], fl);
        }
        break;
    }
    case 2:
        break;
    default:
        return;
    }
    wrestler_slide(w, 2.0f);
    keep_in_bounds_self(w, 2.0f, 0, 2);
    move_event(ctx, 0);
}

// N64 0x8013C528: state 0x56, the attacker of a lock-up struggle (paired with 0x57). The pair's
// bounds every frame. Step 0: the grapple pose (grapple_anim_defender), on. Step 1: until
// count_timer reaches slide_frames it moves by step_vec and turns by turn_step (with flags78 0x800
// kept in bounds with the other, 16.0), counting up; then facing = lockup_facing, count_timer the
// lock-up's time limit, on. Step 2: when the animation ends 7091 (mode 1), the mash count reset, 30
// frames, on. Step 3: mashing (mash_count op 2); time up sets state_flags 0x01; at the animation's end
// with 0x01: 0x02, and unless the weaker one (lower spirit; the other on a tie) has attrs +0x30 bit
// 0x02, 0x04 (and 0x08 when it is this one): 7094 (0x08) / 7093 and on; without 0x04 step 5;
// without 0x01 the animation again (func_80140CF8). Step 4: mashing until the animation ends, on.
// Step 5: the higher mash count (mash_count op 3; a tie to this one) starts move 153: this one's
// style 0 / 1 for the pair and states 0x68 / 0x69; else the other's move, this one playing the
// other's style 1.
void state_56(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        grapple_anim_defender(w, o);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!((s16)w->count_timer < w->slide_frames)) {
            w->facing = w->lockup_facing;
            w->count_timer = (u16)lockup_time_limit(w, o);
            w->state_step++;
            return;
        }
        wrestler_translate(w, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
        if (w->flags78 & 0x800)
            keep_in_bounds_pair(w, o, nullptr, 16.0f, 0xFFFFE);
        w->count_timer++;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 7091, 1);
        mash_count(w, 0, 0);
        w->count_timer = 30;
        w->state_step++;
        return;
    case 3: {
        mash_count(w, ctx->pressed, 2);
        w->count_timer--;
        if ((s16)w->count_timer < 0)
            w->state_flags |= 1;  // time up
        if (w->anim_frames_left > 0)
            return;
        u16 sf = w->state_flags;
        if (!(sf & 1)) {
            func_80140CF8(w, w->anim_id, 1);  // the struggle again
            return;
        }
        w->state_flags = sf | 2;
        Wrestler *weak = (w->spirit < o->spirit) ? w : o;
        if (!(mem_u32(weak->attrs + 0x30) & 2)) {
            w->state_flags |= 4;
            if (weak == w)
                w->state_flags |= 8;
        }
        if (w->state_flags & 4) {
            wrestler_set_anim(w, (w->state_flags & 8) ? 7094 : 7093, 1);
            w->state_step++;
        } else {
            w->state_step = 5;
        }
        return;
    }
    case 4:
        mash_count(w, ctx->pressed, 2);
        if (w->anim_frames_left > 0)
            return;
        w->state_step++;
        return;
    case 5: {
        s32 mine = mash_count(w, 0, 3);
        s32 theirs = mash_count(o, 0, 3);
        if (!(mine < theirs)) {
            wrestler_start_move(w, ctx->slot, 153);
            wrestler_set_anim(w, anim_style(w, 0), 1);
            wrestler_set_anim(o, anim_style(w, 1), 1);
            func_800F9090(w, 104, o, 105);  // states 0x68 / 0x69
        } else {
            wrestler_start_move(o, ctx->slot_a, 153);
            wrestler_set_anim(w, anim_style(o, 1), 1);
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8013C888: state 0x57, the defender of the lock-up struggle (paired with 0x56). The pair's
// bounds every frame. Step 0: the defender's pose (grapple_defender_anim), count_timer 0, on. Step 1:
// counting up; past slide_frames facing = lockup_facing and on, else (with the other's flags78 0x400)
// moved by step_vec and turned by turn_step. Step 2: when the animation ends 7092 (mode 1), the mash
// count reset, on. Step 3: mashing (op 2); the other's state_flags 0x02 settles it: with 0x04 7093
// (0x08) / 7094 and on, else step 5; without 0x02 the animation again when it ends (func_80140CF8).
// Step 4: mashing until the animation ends, on. Step 5: its style 0 (mode 1) and states 0x68 / 0x69.
void state_57(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        grapple_defender_anim(w, o);
        w->count_timer = 0;
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->count_timer++;
        if (w->slide_frames < (s16)w->count_timer) {
            w->facing = w->lockup_facing;
            w->state_step++;
            return;
        }
        if (o->flags78 & 0x400)
            wrestler_translate(w, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 7092, 1);
        mash_count(w, 0, 0);
        w->state_step++;
        return;
    case 3: {
        mash_count(w, ctx->pressed, 2);
        u16 sf = o->state_flags;
        if (sf & 2) {
            if (sf & 4) {
                wrestler_set_anim(w, (sf & 8) ? 7093 : 7094, 1);
                w->state_step++;
            } else {
                w->state_step = 5;
            }
            return;
        }
        if (w->anim_frames_left > 0)
            return;
        func_80140CF8(w, w->anim_id, 1);  // the struggle again
        return;
    }
    case 4:
        mash_count(w, ctx->pressed, 2);
        if (w->anim_frames_left > 0)
            return;
        w->state_step++;
        return;
    case 5:
        wrestler_set_anim(w, anim_style(w, 0), 1);
        func_800F9090(w, 104, o, 105);  // states 0x68 / 0x69
        return;
    default:
        return;
    }
}

// N64 0x8013D954: state 0xA4, the attacker of a grapple move (paired with 0xA5). Step 0: the grapple
// pose (grapple_anim_defender), move 107 (flags78 0x80) or 106, its style 0 (mode 2), on. Step 1:
// until count_timer reaches slide_frames it moves by step_vec and turns by turn_step (with flags78
// 0x800 kept in bounds with the other, 16.0), counting up; then facing = lockup_facing, count_timer
// the lock-up's time limit, on. Step 2: the events (0x2400).
void state_A4(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        grapple_anim_defender(w, ctx->rec_a);
        wrestler_start_move(w, ctx->slot, (w->flags78 & 0x80) ? 107 : 106);  // 0x6B / 0x6A
        wrestler_set_anim(w, anim_style(w, 0), 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!((s16)w->count_timer < w->slide_frames)) {
            w->facing = w->lockup_facing;
            w->count_timer = (u16)lockup_time_limit(w, ctx->rec_a);
            w->state_step++;
            return;
        }
        wrestler_translate(w, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
        if (w->flags78 & 0x800)
            keep_in_bounds_pair(w, ctx->rec_a, nullptr, 16.0f, 0xFFFFE);
        w->count_timer++;
        return;
    case 2:
        move_event(ctx, 0x2400);
        return;
    default:
        return;
    }
}

// N64 0x8013DAC4: state 0xA5, the defender of the 0xA4 grapple move. Step 0: the defender's pose
// (grapple_defender_anim), count_timer 0, the attacker's style 1 (mode 2), on. Step 1: counting up;
// past slide_frames facing = lockup_facing and on, else (with the other's flags78 0x400) moved by
// step_vec and turned by turn_step. Step 2: the events (0x1A00).
void state_A5(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        grapple_defender_anim(w, ctx->rec_a);
        w->count_timer = 0;
        wrestler_set_anim(w, anim_style(ctx->rec_a, 1), 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->count_timer++;
        if (w->slide_frames < (s16)w->count_timer) {
            w->facing = w->lockup_facing;
            w->state_step++;
            return;
        }
        if (ctx->rec_a->flags78 & 0x400)
            wrestler_translate(w, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
        return;
    case 2:
        move_event(ctx, 0x1A00);
        return;
    default:
        return;
    }
}

// N64 0x8013DFE0: state 0xB0. Step 0: flags_f0 0, pair_scripted_place, 6990 (mode 2), on. Step 1:
// unless only the other has flags_ee 0x0C, and once only (flags_f0 0x08): with a press of 0xC030
// (or always with attrs +0x30 bit 0x1000) a chance_roll kind 1 against the other sets flags_f0 0x04
// (not with flags_e9 0x01 unless attrs 0x1000), and flags_f0 0x08 is set; when pair_slide_step ends
// the other's animation + 1 (mode 3), on. Step 2: pair_follow (4.0, mask 0x300); when the other's
// flags_f0 has 0x01, its own animation + 1 (mode 1), stats_count 1, generic move the other's move_num
// + 1, states 0xAF / 0xB0 and both at step 2; the events (0x1A00).
void state_B0(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        w->flags_f0 = 0;
        pair_scripted_place(w, ctx->rec_a, 0);
        wrestler_set_anim(w, 6990, 2);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        u16 p = ctx->pressed;
        Wrestler *o = ctx->rec_a;
        if (((w->flags_ee & 0xC) || !(o->flags_ee & 0xC)) && !(w->flags_f0 & 8)) {
            if (mem_u32(w->attrs + 0x30) & 0x1000)
                p = 0xC030;
            if (p & 0xC030) {
                if (chance_roll(w, o, 1)) {
                    if (!(w->flags_e9 & 1) || (mem_u32(w->attrs + 0x30) & 0x1000))
                        w->flags_f0 |= 4;
                }
                w->flags_f0 |= 8;  // tried
            }
        }
        if (pair_slide_step(w, nullptr)) {
            wrestler_set_anim(w, ctx->rec_a->anim_id + 1, 3);
            w->state_step++;
        }
        return;
    }
    case 2:
        pair_follow(w, ctx->rec_a, nullptr, 4.0f, 768, 0xFFFFE);
        if (ctx->rec_a->flags_f0 & 1) {
            wrestler_set_anim(w, w->anim_id + 1, 1);
            stats_count(w, 1);
            wrestler_set_generic_move(w, ctx->rec_a->move_num + 1);
            func_800F9090(w, 175, ctx->rec_a, 176);  // states 0xAF / 0xB0
            w->state_step = 2;
            ctx->rec_a->state_step = 2;
        }
        move_event(ctx, 0x1A00);
        return;
    default:
        return;
    }
}

// N64 0x801491EC: state 0x96. Steps 0 and 2 play 8182, slide w into place against its partner's
// record (pair_scripted_place), drop w's weapon and advance; steps 1 and 3 run the slide and the
// move's events.
// ? Steps 0 and 2 run the same set-up and steps 1 and 3 the same slide, as the asm's compare chain
// does; nothing here returns the step to 0 or stops it at 3 except the move's events.
void state_96_cage_yank(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
    case 2: {
        wrestler_set_anim(w, 8182, 2);
        // the original does not check the slot
        if ((u32)w->partner >= 4) VP_UNPORTED("partner out of range");
        pair_scripted_place(w, &g_wrestlers[w->partner], 0);
        func_801509CC(w);  // drops the weapon
        w->state_step++;
        return;
    }
    case 1:
    case 3:
        pair_slide_step(w, nullptr);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8014BB98: state 0x80, an aerial in the style of state_7B's: step 0 starts w's move
// (move_num) from ctx->slot, plays anim_style(w, 0) and slides into place (pair_scripted_place),
// step 1 waits for the slide. Step 2 clears w's slot bit in the frame bits and, on a hit
// (special_move_kind), counts it and goes to step 3. Steps 2-3: the height past the hold frame
// (wrestler_slide), the flight (aerial_step, aimed); at the end of the animation a landing without
// a hit (still step 2) gives the move's spirit, hurts w if it lands lying (generic move 35) and
// settles the pose; after a hit the settle state 0x33.
void state_80(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, ctx->slot, w->move_num);
        wrestler_set_anim(w, anim_style(w, 0), 3);
        pair_scripted_place(w, nullptr, 0);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        return;
    case 2:
        // 0x80174EF4: the frame bits (No Mercy's g_frame_bits); 0x801543BC: the per-slot bits
        // (No Mercy's A_SLOT_BITS)
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        // ? the original never sets a2 (the kind) here: special_move_kind gets whatever the
        // caller of the state handler left in a2
        if (special_move_kind(w, ctx->rec_a, 0)) {
            stats_count(w, 0);
            w->state_step++;
        }
        [[fallthrough]];
    case 3: {
        // the height past the hold frame (No Mercy's aerial_height(w, 0), inlined)
        s32 slide = 0;
        f32 scale;
        if ((s32)w->anim_player[9] < w->anim_frame) {
            scale = (f32)((f64)((f32)w->anim_frames_left /
                                (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) * 8.0 + 6.0);
            slide = 1;
        }
        if (slide) {
            wrestler_slide(w, scale);
            if (pose_lying(w))
                w->flags8a |= 0x6000;
        }
        aerial_step(w, ctx->rec_a, 1);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 2) {
            // no hit: the move's spirit (record +0x18), and a landing lying down hurts w itself
            wrestler_add_spirit(w, mem_s8(w->move + 0x18));
            if (pose_is_lying(w)) {
                wrestler_set_generic_move(w, 35);
                func_801256C4(w, w, w);
            }
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, 51);  // 0x33 settle
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80150230: state 0xA6: does nothing.
void state_A6(WrestlerCtx *ctx) { (void)ctx; }

// N64 0x80150238: state 0xAA. Step 0 clears flags5c bits 0x78 and sets 0x10, slides into place
// against rec_a (pair_scripted_place), plays anim_pick(ctx, 0, 0). Step 1 (every frame) sets flags5c
// bit 0 and slides w at 4.0; when the slide meets a wrestler r, w goes back to standing (state 1)
// once it is past r toward the centre along x (w at x < 0: r.x < w.x; else w.x < r.x). Then the
// scripted slide; standing (state 1) when it ends.
void state_AA(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        w->flags5c &= 0xFF87;
        w->flags5c |= 0x10;
        pair_scripted_place(w, ctx->rec_a, 0);
        wrestler_set_anim(w, anim_pick(ctx, 0, 0), 2);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        w->flags5c |= 1;
        s32 r = wrestler_slide(w, 4.0f);
        if (r != -1) {
            f32 x = w->pos.x;
            s32 past;
            // the original does not check the slot
            if ((u32)r >= 4) VP_UNPORTED("slide slot out of range");
            if ((f64)x < 0.0)
                past = g_wrestlers[r].pos.x < x;
            else
                past = x < g_wrestlers[r].pos.x;
            if (past)
                wrestler_set_state_now(w, 1);  // standing
        }
        if (pair_slide_step(w, nullptr))
            wrestler_set_state_now(w, 1);  // standing
        return;
    }
    default:
        return;
    }
}

// N64 0x801503B4: state 0xAB. Step 0 clears flags5c bits 0x78 and sets 0x40. Step 1 (every frame)
// sets flags5c bit 0, turns w toward the opponent (ctx's angle, step 341, 512), and walks it along x
// only: with flags8a 0x04 it takes the walk speed's x when w is behind rec_a in point_120.x, else its
// z; without, the negated x when rec_a is behind w, else the negated z. The direction picks the
// walk animation (anim_pick(ctx, 0, angle)); w goes to standing (wrestler_set_state 1) once its x is
// past -100.0 (flags8a 0x04) or short of 100.0 (without).
void state_AB(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        w->flags5c &= 0xFF87;
        w->flags5c |= 0x40;
        w->state_step++;
        [[fallthrough]];
    case 1: {
        w->flags5c |= 1;
        wrestler_turn_toward(w, ctx->facing_to_opponent, 341, 512);
        Vec3 d;
        d.x = 0.0f;
        d.z = 0.0f;
        d.y = 0.0f;
        Vec3 v;
        walk_speed(w, &v, 0);
        if (w->flags8a & 4) {
            if (w->point_120.x < ctx->rec_a->point_120.x)
                d.x = v.x;
            else
                d.x = v.z;
        } else {
            if (ctx->rec_a->point_120.x < w->point_120.x)
                d.x = -v.x;
            else
                d.x = -v.z;
        }
        s32 angle = vec_xz_angle(d.x, d.z);
        func_80142C74(w, &d);
        wrestler_set_anim(w, anim_pick(ctx, 0, angle), 3);
        s32 done;
        if (w->flags8a & 4)
            done = -100.0 < (f64)w->pos.x;
        else
            done = (f64)w->pos.x < 100.0;
        if (done)
            wrestler_set_state(w, 1);  // standing
        return;
    }
    default:
        return;
    }
}

// N64 0x8015134C: state 0x93. Step 0 sets flags5c bit 0, drops w's weapon, plays anim_pick(ctx, 1, 0)
// and slides into place. Step 1 (flags5c bit 0 every frame) waits for the slide, then plays 8251
// (flags5c 0x40) or 7773, and with the attrs byte +6 set and chance_roll(w, 0, 11) gives w a weapon
// (func_801505D8(w, 1)); step 2. Step 2 at the animation's end: holding a weapon (flags_ef bit 0),
// the held object's record word +0x04 takes its +0x00, and the animation is 8252 / 7776 (flags_ef
// bit 1) or 8253 / 7775; without one 8254 / 7774 (the first of each pair with flags5c 0x40); step 3.
// Step 3 at the animation's end: standing.
void state_93(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        w->flags5c |= 1;
        func_801509CC(w);  // drops the weapon
        wrestler_set_anim(w, anim_pick(ctx, 1, 0), 2);
        pair_scripted_place(w, nullptr, 0);
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->flags5c |= 1;
        if (!pair_slide_step(w, nullptr))
            return;
        wrestler_set_anim(w, (w->flags5c & 0x40) ? 8251 : 7773, 2);
        if (mem_s8(w->attrs + 6) != 0 && chance_roll(w, nullptr, 11))
            func_801505D8(w, 1);  // gives w a weapon
        w->state_step++;
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        s32 anim;
        if (w->flags_ef & 1) {  // holding a weapon
            // the held object's record (64 bytes each at 0x8016BF10): +0x04 = +0x00 (its kind)
            u32 obj = 0x8016BF10 + ((u32)wf<s32>(w, 0x2FC) << 6);
            mem_w32(obj + 4, mem_u32(obj));
            if (w->flags_ef & 2)
                anim = (w->flags5c & 0x40) ? 8252 : 7776;
            else
                anim = (w->flags5c & 0x40) ? 8253 : 7775;
        } else {
            anim = (w->flags5c & 0x40) ? 8254 : 7774;
        }
        wrestler_set_anim(w, anim, 1);
        w->state_step++;
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, 1);  // standing
        return;
    default:
        return;
    }
}

}  // namespace vpw2
