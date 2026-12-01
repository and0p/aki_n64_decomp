// vp_tag.cpp: see README.md. Ported by difference from src/nomercy/nm_tag.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80122A48: state 0xA9, running toward the side ahead (the next one round when the opponent
// faces it), 6 frames turning onto the side's angle, then the run proper (state 3, step 2).
// No Mercy: state_A5_run_to_side (0x8010FD74). Same steps; walk_speed is called (w, 0, 2) where No
// Mercy passes one class (8); the flag set each frame is flags5c 0x800 (No Mercy flags80 0x20) and
// the one set while sliding is flags86 0x8000 (No Mercy 0x2000); the side angle table is 0x80153C10.
void state_A9_run_to_side(WrestlerCtx *ctx) {
    ctx->self->flags5c |= 0x800;
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        w->flags86 = 3;
        w->dir = (s16)side_point(&ctx->self->point_120, ctx->self->facing, nullptr);
        // the side's angle (0x80153C10, No Mercy's 0x8014D1D8): when the opponent faces within 682
        // of it, take the side before it
        if (func_8013F67C(ctx->rec_a->facing, mem_s32(0x80153C10 + 4u * (u32)(s32)ctx->self->dir)) < 682)
            ctx->self->dir = (s16)((u16)(ctx->self->dir - 1) & 3);
        f32 speed = walk_speed(ctx->self, 0, 2);
        w = ctx->self;
        vec_from_angle(mem_s32(0x80153C10 + 4u * (u32)(s32)w->dir), speed, &w->step_vec);
        w = ctx->self;
        ctx->self->turn_step = func_8013F67C(mem_s32(0x80153C10 + 4u * (u32)(s32)w->dir), w->facing) / 6;
        ctx->self->aux_timer = 6;
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
    } else if (w->state_step != 1) {
        return;
    }
    ctx->self->flags86 |= 0x8000;
    w = ctx->self;
    ctx->self->facing = angle_add(w->facing, w->turn_step);
    wrestler_translate(ctx->self, &ctx->self->step_vec);
    keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    w = ctx->self;
    w->aux_timer = (u16)(w->aux_timer - 1);
    if ((s16)w->aux_timer <= 0) {
        w->facing = mem_s32(0x80153C10 + 4u * (u32)(s32)w->dir);
        wrestler_set_state_now(ctx->self, 3);  // run
        ctx->self->state_step = 2;
        ctx->self->flags_f0 &= 0xFD;
        ctx->self->run_counter = 3;
    }
}

// N64 0x801327C0: state 0x87, walking back to the ring to climb in, facing the opponent. Step 0 drops
// the weapon and takes the direction back toward the ring from where it stands; step 1 walks that
// way (d-pad word 0x80153C90 by dir) and, when the walk arrives, takes its ring zone as dir and goes
// into state 0x78.
// No Mercy: state_7E_walk_to_climb (0x8011F2D0). The weapon drop is func_801509CC(w) (No Mercy
// weapon_release(w, 0)); walk_step is called with mode 0 and the opponent distance (No Mercy mode 2);
// on arrival dir is set to ring_zone_of(&point_120) before the state change, which No Mercy does not do.
void state_87_walk_to_climb(WrestlerCtx *ctx) {
    ctx->self->flags5c |= 1;
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        func_801509CC(w);  // drops the weapon
        w = ctx->self;
        s32 a = vec_xz_angle(w->pos.x, w->pos.z);
        ctx->self->dir = (s16)angle_dir8_back(a);
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
    } else if (w->state_step == 1) {
        wrestler_turn_toward(w, ctx->facing_to_opponent, 341, 0x200);
        u16 pad = mem_u16(0x80153C90 + 2u * (u32)(s32)ctx->self->dir);  // the d-pad word for dir
        if ((u16)walk_step(ctx, pad, 0, ctx->opp_distance)) {
            ctx->self->dir = (s16)ring_zone_of(&ctx->self->point_120);
            wrestler_set_state_now(ctx->self, 120);  // 0x78 (No Mercy's ClimbOnto here)
        }
    }
}

// N64 0x801332F0: walks toward `angle` at walk speed (walk_speed(w, 0, 0)), turning at 341 a frame:
// the step goes into step_vec, then the walk animation for the direction moved (anim_pick 0), the
// 2.0 slide and the arena walls (its result returned).
// No Mercy: walk_to_angle (0x8011FD20). walk_speed is (w, 0, 0) where No Mercy passes class 2; the
// step vector is written to w->step_vec (+0x27C) instead of a local; the direction for anim_pick is
// taken from it before wrestler_translate (No Mercy after; same value).
s32 walk_to_angle(WrestlerCtx *ctx, s32 angle) {
    f32 speed = walk_speed(ctx->self, 0, 0);
    wrestler_turn_toward(ctx->self, angle, 341, 0);
    vec_from_angle(angle, speed, &ctx->self->step_vec);
    s32 dir_angle = vec_xz_angle(ctx->self->step_vec.x, ctx->self->step_vec.z);
    wrestler_translate(ctx->self, &ctx->self->step_vec);
    wrestler_set_anim(ctx->self, anim_pick(ctx, 0, dir_angle), 3);
    wrestler_slide_b(ctx->self, 2.0f);
    return (s32)keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
}

// N64 0x8013E4C0: wrestler_move_step(w, scale, 0, -1, 2).
// No Mercy: wrestler_slide_b (0x8012C0A0). This game's wrestler_move_step has no second pointer
// argument: (w, scale, 0, -1, 2) where No Mercy passes (w, nullptr, scale, 0, -1, 2).
s32 wrestler_slide_b(Wrestler *w, f32 scale) { return wrestler_move_step(w, scale, 0, -1, 2); }

// N64 0x80146C28: one step of the slide pair_scripted_place set up: while count_timer runs, move
// the wrestler (and `other`, when given) by step_vec and turn by turn_step; then count down. 1 once
// the count has run out.
// No Mercy: pair_slide_step (0x801356A4). No difference found.
s32 pair_slide_step(Wrestler *w, Wrestler *other) {
    if ((s16)w->count_timer > 0) {
        wrestler_translate(w, &w->step_vec);
        if (other)
            wrestler_translate(other, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
    }
    w->count_timer = (u16)(w->count_timer - 1);
    return (s16)w->count_timer < 1 ? 1 : 0;
}

// N64 0x801489AC: the illegal man of a tag match going back to his apron (state 0x97). Standing
// (state 1, not under rule 0x40): when apron_side_ok says he is where a tag can be made from.
// Otherwise: not the legal man (flags_e9 0x08), on his team's ring side (dir 0 for team flags_e9
// 0x10, else 2), into 0x97 at step 2. 1 when it changed the state.
// No Mercy: illegal_man_leave (0x801380F8). Same logic; the tag match bit is g_match_type 0x200 (No
// Mercy 0x2000), the legal-man bit flags_e9 0x08 (No Mercy 0x10), the team bit flags_e9 0x10 (No
// Mercy 0x20), the state 0x97 (No Mercy 0x95).
s32 illegal_man_leave(Wrestler *w) {
    if (w->state == 1) {  // standing
        if (!(g_match_type & 0x200))
            return 0;
        if (g_match_rules & 0x40)
            return 0;
        if (!apron_side_ok(w))
            return 0;
        wrestler_set_state_now(w, 151);  // 0x97 (No Mercy's ApronPartnerWaiting)
        return 1;
    }
    if (!(g_match_type & 0x200))
        return 0;
    u8 e9 = w->flags_e9;
    if (e9 & 8)  // the legal man
        return 0;
    if (e9 & 0x10) {
        if (w->dir != 0)
            return 0;
    } else {
        if (w->dir != 2)
            return 0;
    }
    wrestler_set_state_now(w, 151);  // 0x97
    w->state_step = 2;
    return 1;
}

// N64 0x80148A94: whether a wrestler is where a tag can be made from: in the ring (flags5c 0x08)
// perched on its own team's corner (state 0x0A with dir 0 for team flags_e9 0x10, else 2); on the
// apron (flags5c 0x10) in its own team's quarter (team 0x10: x and z both above 20; the other: both
// below -20); or, team 0x10 only, with flags5c 0x40 and x above 20, z below 270.
// No Mercy: apron_side_ok (0x801381E0). The ring / apron bits are flags5c 0x08 / 0x10 (No Mercy
// location 1 / 2) and the team bit flags_e9 0x10 (No Mercy 0x20). New here: when the apron test
// fails (or the wrestler is not on the apron), a third test, flags5c 0x40 with team 0x10, x > 20.0
// and z < 270.0 (all f64 compares); No Mercy returns 0 there.
s32 apron_side_ok(const Wrestler *w) {
    if ((w->flags5c & 8) && w->state == 10 && w->dir == (((w->flags_e9 & 0x10) == 0) << 1))
        return 1;
    if (w->flags5c & 0x10) {
        if (w->flags_e9 & 0x10) {
            if ((f64)w->pos.x > 20.0 && (f64)w->pos.z > 20.0)
                return 1;
        } else {
            if ((f64)w->pos.x < -20.0 && (f64)w->pos.z < -20.0)
                return 1;
        }
    }
    // ? flags5c 0x40: a location No Mercy's apron_side_ok does not test (its x / z window, x > 20
    // and z < 270, is the team 0x10 side only)
    if (!(w->flags5c & 0x40))
        return 0;
    if (!(w->flags_e9 & 0x10))
        return 0;
    if (!((f64)w->pos.x > 20.0))
        return 0;
    return (f64)w->pos.z < 270.0 ? 1 : 0;
}

// N64 0x80148BD4: C-up: tries the tag (1 when made). Only in tag matches (g_match_type 0x200)
// without rule 0x40, with a partner. The legal man (flags_e9 0x08) in the ring (flags5c 0x08) tags a
// partner who is where a tag can be made from (apron_side_ok) and within reach (func_80148DB8):
// when the partner holds its hand out (idle_flags 0x08) and the d-pad held has the bit for the
// partner's ring zone (0x80153C50), tag_exchange mode 0; or (idle_flags 0x10) the d-pad holds both
// bits toward the own corner (0x80153C60 by team), mode 1. Otherwise a wrestler that is not the
// legal man, where a tag can be made from and within reach of a partner standing (state 1) in the
// ring, tags it: perched on the corner (state 0x0A) mode 1, else on the apron (flags5c 0x10 or 0x40)
// mode 0.
// No Mercy: tag_try_partner (0x801382BC). Bits differ (tag match 0x200, legal man flags_e9 0x08,
// team flags_e9 0x10, ring flags5c 0x08); the last test is flags5c 0x50 (two locations) where No
// Mercy tests location 2 only; the reach test is func_80148DB8 (point_120 distance below 100.0). A
// legal man in the ring that fails the first part returns 0 (as No Mercy); one not in the ring goes on
// to the second part only when not the legal man (as No Mercy).
s32 tag_try_partner(WrestlerCtx *ctx) {
    if (!(g_match_type & 0x200))
        return 0;
    if (g_match_rules & 0x40)
        return 0;
    Wrestler *w = ctx->self;
    if (w->partner == (s32)w->slot)
        return 0;
    // the original does not check the partner slot
    if ((u32)w->partner >= 4)
        VP_UNPORTED("tag_try_partner: partner slot out of range");
    Wrestler *p = &g_wrestlers[w->partner];
    if (w->flags5c & 8) {  // in the ring
        if (!(w->flags_e9 & 8))  // not the legal man: straight to the second part
            goto second;
        if (apron_side_ok(p) && func_80148DB8(ctx->self, p)) {
            // the partner's hand out, with the d-pad toward its ring zone (0x80153C50)
            if ((p->idle_flags & 8) &&
                (mem_u16(0x80153C50 + 2u * (u32)(s32)p->ring_zone) & ctx->buttons)) {
                func_80148E00(ctx->self, p, 0);  // tag_exchange
                return 1;
            }
            if (p->idle_flags & 0x10) {
                // both d-pad bits toward the own corner (0x80153C60: team 0x10 first, then the other)
                u16 want = mem_u16(0x80153C60 + (((ctx->self->flags_e9 & 0x10) == 0) << 2));
                if ((want & ctx->buttons) == want) {
                    func_80148E00(ctx->self, p, 1);  // tag_exchange from the corner
                    return 1;
                }
            }
        }
    }
    if (ctx->self->flags_e9 & 8)  // the legal man never tags from here
        return 0;
second:
    if (!apron_side_ok(ctx->self))
        return 0;
    if (!func_80148DB8(ctx->self, p))
        return 0;
    if (p->state != 1)  // the partner standing
        return 0;
    if (!(p->flags5c & 8))  // in the ring
        return 0;
    if (ctx->self->state == 10) {  // perched on the corner
        func_80148E00(ctx->self, p, 1);
        return 1;
    }
    if (!(ctx->self->flags5c & 0x50))  // on the apron (0x10) or ? 0x40
        return 0;
    func_80148E00(ctx->self, p, 0);
    return 1;
}

// N64 0x8014908C: state 0x95, taking the tag (from tag_exchange). Step 0: placed on the apron line
// facing into the ring from its zone (0x80153C20), animation 8181 (mode 2), weapon dropped; step 1:
// move_event, then the tag-in (tag_in) when it reports the tag landed. Step 2 (a tag from the
// corner): 8184, or 8185 when facing 1024 or more off its direction's angle (0x80153C40), weapon
// dropped; step 3 at the end of the animation: tag_in, then 7387 and the corner perch (state 0x0A at
// step 3, count_timer 0).
// No Mercy: state_93_tag_received (0x8013874C). Same steps; the animations are 8181 / 8184 / 8185 /
// 7387 (No Mercy 12923 / 12926 / 12927 / 12092); the weapon drop is func_801509CC(w) (No Mercy
// weapon_release(w, 0)); the tables are 0x80153C20 / 0x80153C40.
void state_95_tag_received(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        apron_line_pos(w, &w->pos);
        ctx->self->facing = mem_s32(0x80153C20 + 4u * (u32)(s32)ctx->self->ring_zone);
        wrestler_set_anim(ctx->self, 8181, 2);
        func_801509CC(ctx->self);  // drops the weapon
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        return;
    case 1:
        if (move_event(ctx, 0))
            tag_in(ctx->self);
        return;
    case 2: {
        s32 off = abs_i(func_8013F67C(mem_s32(0x80153C40 + 4u * (u32)(s32)w->dir), w->facing));
        wrestler_set_anim(ctx->self, (off >= 1024) ? 8185 : 8184, 2);
        func_801509CC(ctx->self);  // drops the weapon
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        tag_in(w);
        wrestler_set_anim(ctx->self, 7387, 2);
        wrestler_set_state_now(ctx->self, 10);  // 0x0A, the corner perch
        ctx->self->state_step = 3;
        ctx->self->count_timer = 0;
        return;
    default:
        return;
    }
}

// N64 0x801492D0: the tagged-in partner becomes the legal man: flags_e9 0x08 moves to it from the
// partner (who gets idle_flags 0x04), tag_state (+0x94) restarts at 0 and +0x96 takes its health;
// when the two differ in flags_e9 0x04 it is cleared here and set on the partner; then the opponent
// is re-picked (slot ^ 2, or slot ^ 3 when that one is empty, +0x18 == -1, or not legal) and both
// opponents (when present) now work on this wrestler.
// No Mercy: tag_in (0x80138994). The legal-man bit is flags_e9 0x08 (No Mercy 0x10) and the bit
// handed over is 0x04 (No Mercy 0x08); the health copy is at +0x96 and the empty-slot word at +0x18
// (No Mercy's tag_health / roster_id).
void tag_in(Wrestler *w) {
    w->flags_e9 |= 8;
    // the original does not check the partner slot
    if ((u32)w->partner >= 4)
        VP_UNPORTED("tag_in: partner slot out of range");
    Wrestler *p = &g_wrestlers[w->partner];
    p->flags_e9 &= 0xF7;
    p->idle_flags |= 4;
    u16 health = (u16)w->health;
    u8 e9 = w->flags_e9;
    w->tag_state = 0;
    wf<u16>(w, 0x96) = health;  // No Mercy's tag_health: the health when it came in
    if ((e9 & 4) != (p->flags_e9 & 4)) {
        w->flags_e9 = e9 & 0xFB;
        p->flags_e9 |= 4;
    }
    s32 opp = (s16)((u16)w->slot ^ 2);
    w->opponent = opp;
    // the original does not check the slot
    if ((u32)opp >= 4)
        VP_UNPORTED("tag_in: opponent slot out of range");
    // +0x18: No Mercy's roster_id (-1 = empty slot)
    if (wf<s16>(&g_wrestlers[opp], 0x18) == -1 || !(g_wrestlers[opp].flags_e9 & 8))
        w->opponent = opp ^ 1;
    if (wf<s16>(&g_wrestlers[w->opponent], 0x18) != -1)
        g_wrestlers[w->opponent].opponent = w->slot;
    s32 other = w->opponent ^ 1;
    if (wf<s16>(&g_wrestlers[other], 0x18) != -1)
        g_wrestlers[other].opponent = w->slot;
}

// N64 0x8014951C: whether the wrestler may keep standing where it is (1) or must head back (0; the
// caller, stand_flags_update, then walks it back): the legal man (flags_e9 0x08) may; with the
// partner in a hold (partner_flags80 0x03) it may unless that hold has partner_flags80 0x20; else
// wrestler_may_act, then may_stay_inside.
// No Mercy: idle_check (0x80138BE0). Same logic; legal-man bit is flags_e9 0x08 (No Mercy 0x10),
// partner-in-hold bits are 0x03 and the refusing bit 0x20 of a byte (No Mercy 0xC0 / 0x400 of a u16).
s32 idle_check(Wrestler *w) {
    if (w->flags_e9 & 0x08)  // legal man
        return 1;
    if (w->partner_flags80 & 0x03)  // partner in a hold
        return (w->partner_flags80 & 0x20) ? 0 : 1;
    if (wrestler_may_act(w))
        return 1;
    return may_stay_inside(w) ? 1 : 0;
}

// N64 0x80149590: whether an illegal man may stay in the ring: always outside tag rules (match type
// 0x200 without rule 0x40), for the legal man (flags_e9 0x08), or while its partner is in a hold
// (partner_flags80 0x03); otherwise only while some wrestler still in play (slot +0x18 not -1, not
// end_flags 0x01, not legal, in the ring: flags5c 0x08) has idle_flags 0x04 and not 0x02.
// No Mercy: may_stay_inside (0x80138C54). Same logic; tag-match bit 0x200 (No Mercy 0x2000),
// legal-man bit flags_e9 0x08 (0x10), partner-in-hold 0x03 (0xC0), in-ring test flags5c 0x08
// (No Mercy location 1).
s32 may_stay_inside(Wrestler *w) {
    if (!(g_match_type & 0x200) || (g_match_rules & 0x40))
        return 1;
    if (w->flags_e9 & 0x08)  // legal man
        return 1;
    if (w->partner_flags80 & 0x03)  // partner in a hold
        return 1;
    for (s32 k = 0; k < 4; k++) {
        Wrestler *o = &g_wrestlers[k];
        if (wf<s16>(o, 0x18) == -1)  // empty slot (No Mercy's roster_id)
            continue;
        if (o->end_flags & 0x01)
            continue;
        if (o->flags_e9 & 0x08)  // legal man
            continue;
        if (!(o->flags5c & 0x08))  // not in the ring
            continue;
        if ((o->idle_flags & 0x04) && !(o->idle_flags & 0x02))
            return 1;
    }
    return 0;
}

// N64 0x8014F8AC: C-up pressed (0x08): try the tag; 1 when it was made, else 0.
// No Mercy: input_tag (0x8013F5D4). No difference found.
s32 input_tag(WrestlerCtx *ctx) {
    if (!(ctx->pressed & 0x08))
        return 0;
    return tag_try_partner(ctx) ? 1 : 0;
}

// N64 0x800F955C: moves the whole wrestler (wrestler_translate) by point_120 - pos, so that pos
// meets point_120 in all three axes.
// No Mercy: wrestler_move_pos_to_pelvis (0x800EBBB4). No Mercy zeroes the step's y before the
// translate (pos meets point_120 in x and z only); here y is left as vec_sub wrote it
// (point_120.y - pos.y).
void wrestler_move_pos_to_pelvis(Wrestler *w) {
    Vec3 d;
    vec_sub(&w->pos, &w->point_120, &d);
    wrestler_translate(w, &d);
}

// N64 0x80121070: state 0x02, the apron corner walk: step 0 starts the walk round the apron's
// corner, 6844 when flags8a 0x04 is set, else 6845, and goes on to the events the same frame; from
// then on the animation's events (move_event), and when they report it done, func_8014DF78(ctx, 0, 0).
// No Mercy: state_02_apron_corner_walk (0x8010E550). The animations are 6844 / 6845 (No Mercy 11795
// / 11796); step 0 falls through into move_event in the same frame (No Mercy only from step 1); a
// nonzero move_event result calls func_8014DF78(ctx, 0, 0), which No Mercy does not do.
void state_02_apron_corner_walk(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_set_anim(w, (w->flags8a & 4) ? 6844 : 6845, 0);
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
    } else if (w->state_step != 1) {
        return;
    }
    if (move_event(ctx, 0))
        func_8014DF78(ctx, 0, 0);  // result not used
}

// N64 0x80131048: state 0xA7, a wrestler entering mid-match. One at a time: the run-in word
// 0x80175848 takes the slot's bits (0x80153914 by slot), 0x200 from step 5 on; another's bits there
// stop it (clearing +0x64 bit 0x10). Steps: 0-1 an optional 85-frame wait (+0x64 0x10), 2 the
// entrance sound / music (func_80016C88(slot + 32)), 3 45 frames, 4 the animation's end, 5-9 the
// newcomer's data and model loaded (7 falls into 8 in the same frame), 10 placed (in the aisle when
// the byte 0x800B5D14 is 4, else on the floor at a corner chosen by +0x7B) and the run begun
// (anim_pick 5, 1.25x walk_speed), 11 the run: into the ring (by the build's attrs, or 6913) or the
// run's stop (anim_pick 6), 12 the events, and the run-in bits cleared.
// No Mercy: state_A3_run_in (0x8011D848). Much shorter: no match-end stop, no title count, theme or
// clock steps, no banner text, no name_text_load, wrestler_set_size or arena_ramp_height; the
// step-number gates of the 0x8016C012 word (No Mercy 0x801594D2) are >= 11 / >= 4 with no rule or
// arena test (No Mercy >= 13 / >= 7 under flags, match type and arena); the 85-frame wait counts
// aux_timer up from 0 (No Mercy down from 85 to below 0); a 45-frame wait replaces the title count;
// the record stride of the newcomer's data is 305 (No Mercy 276) and the moveset buffer 60 a slot
// (No Mercy 64); step 7 (wrestler_reset) falls into move_metrics_measure the same frame; the
// costume call takes a byte from 0x800A3FA0 by team member; the placement is new (the aisle at
// (0, 90, 2992) facing 2048, or a corner point from 0x80153920 turned toward 0x80153940), the
// ring-arrival animation is chosen from the build's attrs word +0x30 (8218-8224) and the floor
// arrival (within 10 of the target) uses 6913; the tag bits are g_match_type 0x100 / flags_e9 0x04
// (No Mercy 0x21000 / 0x08, and 0x400000 not tested); the end clears 0x200 (No Mercy 0x800), calls
// no music_select, and flags_f1 0x10 is set under g_match_type 0x400 (No Mercy 0x4000).
void state_A7_run_in(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->flags5c |= 1;
    u16 mine = mem_u16(0x80153914 + 2u * (u32)ctx->slot);  // this slot's run-in bits
    u16 flags = mem_u16(0x80175848);                         // the run-in word (No Mercy 0x8016B650)
    if (flags & (mine ^ 0xF)) {
        // someone else is running in
        wf<u16>(w, 0x64) &= 0xFFEF;  // No Mercy's saved_end_flags 0x10
        return;
    }
    mem_w16(0x80175848, (u16)(flags | mine));
    if (w->state_step >= 5)
        mem_w16(0x80175848, (u16)(flags | mine | 0x200));
    // the camera / HUD word 0x8016C012 (No Mercy 0x801594D2), from the slot's word 0x80153760
    if (w->state_step >= 11)
        mem_w16(0x8016C012, (u16)(mem_u32(0x80153760 + 4u * (u32)ctx->slot) | 0x21));
    else if (w->state_step >= 4)
        mem_w16(0x8016C012, (u16)(mem_u32(0x80153760 + 4u * (u32)ctx->slot) | 0x24));
    // the newcomer's data record (No Mercy's team_member, +0x7D here), 305 bytes each
    u32 tm = (u32)wf<u8>(w, 0x7D);
    switch ((u32)(s32)w->state_step) {  // jump table 0x801572C0
    case 0:
        if (wf<u16>(w, 0x64) & 0x10) {
            w->aux_timer = 0;
            break;  // step + 1
        }
        w->state_step = 2;
        return;
    case 1:
        w->aux_timer = (u16)(w->aux_timer + 1);
        if ((s16)w->aux_timer >= 85)
            break;
        return;
    case 2:
        func_80016C88((s16)(ctx->slot + 32));  // ? the newcomer's entrance sound / music (main segment)
        ctx->self->aux_timer = 0;
        break;
    case 3:
        w->aux_timer = (u16)(w->aux_timer + 1);
        if ((s16)w->aux_timer >= 45)
            break;
        return;
    case 4:
        if (w->anim_frames_left > 0)
            return;
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 5:
        wrestler_model_visible((s16)ctx->slot, 0);
        slot_load_b(ctx->slot, 0x8009819C + 305u * tm);
        break;
    case 6:
        // No Mercy moveset_unpack(slot, 0x80097FE4 + 276 * team_member, 0x8009FE78 + 64 * slot)
        func_8014D03C(ctx->slot, 0x800980D4 + 305u * tm, 0x8009C3B0 + 60u * (u32)ctx->slot);
        break;
    case 7:
        wrestler_reset(ctx->slot, wf<s16>(w, 0x90), 1);  // +0x90: No Mercy's ally_id
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        // falls into step 8 in the same frame
        if (!move_metrics_measure(ctx->slot))
            return;
        break;
    case 8:
        if (!move_metrics_measure(ctx->slot))
            return;
        break;
    case 9:
        // No Mercy wrestler_model_set_costume; the costume byte comes from 0x800A3FA0 by team member
        if ((s16)func_80015A78((s16)ctx->slot, wf<s16>(w, 0x90), mem_u8(0x800A3FA0 + tm)) == 0)
            break;
        return;
    case 10: {
        wrestler_model_visible((s16)ctx->slot, 1);
        if (g_match_type & 0x100) {
            wrestler_add_spirit(ctx->self, 100);
            spirit_update(ctx->self, 5);
            ctx->self->flags_f1 |= 2;
            ctx->self->flags_e9 |= 4;
        }
        s32 p = ctx->self->partner;
        if ((u32)p >= 4) VP_UNPORTED("state_A7_run_in: partner slot out of range");  // the original does not check
        g_wrestlers[p].partner = ctx->slot;
        ctx->self->flags5c &= 0xFF87;
        if (mem_u8(0x800B5D14) == 4) {  // ? a byte set outside the match (No Mercy tests g_arena < 10 here)
            // in the aisle, running toward the ring
            ctx->self->flags5c |= 0x40;
            ctx->self->pos.x = 0.0f;
            ctx->self->pos.z = 2992.0f;
            ctx->self->pos.y = 90.0f;
            ctx->self->facing = 2048;
            f32 speed = walk_speed(ctx->self, 0, 2);
            vec_from_angle(ctx->self->facing, (f32)((f64)speed * 1.25), &ctx->self->step_vec);
        } else {
            // on the floor at a corner: +0x7B picks it (0 / 2 by slot parity under match type 0x100,
            // the slot's byte 0x8015391C under 0x400)
            if (g_match_type & 0x100) {
                if (ctx->slot & 1)
                    wf<s8>(ctx->self, 0x7B) = 0;
                else
                    wf<s8>(ctx->self, 0x7B) = 2;
            }
            if (g_match_type & 0x400)
                wf<s8>(ctx->self, 0x7B) = (s8)mem_u8(0x8015391C + (u32)ctx->slot);
            ctx->self->flags5c |= 0x20;
            ctx->self->pos.x = mem_f32(0x80153920 + 8u * (u32)(s32)wf<s8>(ctx->self, 0x7B));
            ctx->self->pos.z = mem_f32(0x80153924 + 8u * (u32)(s32)wf<s8>(ctx->self, 0x7B));
            ctx->self->pos.y = 0.0f;
            // the point to run toward (0x80153940 by +0x7B); y is not set (func_8013F880 reads x and z only)
            Vec3 to;
            to.x = mem_f32(0x80153940 + 8u * (u32)(s32)wf<s8>(ctx->self, 0x7B));
            to.y = 0.0f;
            to.z = mem_f32(0x80153944 + 8u * (u32)(s32)wf<s8>(ctx->self, 0x7B));
            struct { f32 dx, dist, dz; s32 angle; } seg;
            func_8013F880(&ctx->self->pos, &to, &seg);
            ctx->self->facing = seg.angle;
        }
        wrestler_set_anim(ctx->self, anim_pick(ctx, 5, 0), 0);  // the run
        ctx->self->count_timer = 0;
        break;
    }
    case 11:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer == 5)
            wrestler_bbox(ctx->self);
        if (mem_u8(0x800B5D14) == 4) {
            // down the aisle
            wrestler_translate(ctx->self, &ctx->self->step_vec);
            if (wrestler_slide(ctx->self, 4.0f) != -1) {
                wrestler_set_anim(ctx->self, anim_pick(ctx, 6, 0), 3);  // the run's stop
                break;
            }
            if (!((f64)ctx->self->pos.z < 315.0))
                return;
            // at the ring: into it
            ctx->self->flags5c &= 0xFF87;
            ctx->self->flags5c |= 8;
            u32 a = mem_u32(ctx->self->attrs + 0x30);  // the build's attrs word +0x30
            s32 anim;
            if (a & 0x68000)
                anim = 8220;
            else if (a & 0x10000)
                anim = 8222;
            else if (a & 0x80000)
                anim = 8224;
            else
                anim = 8218;
            wrestler_set_anim(ctx->self, anim, 3);
            break;
        } else {
            // across the floor toward the corner's point, recomputed each frame
            Vec3 to;
            to.x = mem_f32(0x80153940 + 8u * (u32)(s32)wf<s8>(ctx->self, 0x7B));
            to.y = 0.0f;  // ? not set by the original; func_8013F880 reads x and z only
            to.z = mem_f32(0x80153944 + 8u * (u32)(s32)wf<s8>(ctx->self, 0x7B));
            struct { f32 dx, dist, dz; s32 angle; } seg;
            func_8013F880(&ctx->self->pos, &to, &seg);
            f32 speed = walk_speed(ctx->self, 0, 2);
            vec_from_angle(ctx->self->facing, (f32)((f64)speed * 1.25), &ctx->self->step_vec);
            wrestler_translate(ctx->self, &ctx->self->step_vec);
            if (!(g_match_rules & 0x400) && wrestler_slide(ctx->self, 4.0f) != -1) {
                wrestler_set_anim(ctx->self, anim_pick(ctx, 6, 0), 3);  // the run's stop
                break;
            }
            if (!((f64)seg.dist < 10.0))
                return;
            ctx->self->flags5c &= 0xFFDF;
            ctx->self->flags5c |= 0x18;
            wrestler_set_anim(ctx->self, 6913, 3);
            break;
        }
    case 12:
        if (move_event(ctx, 0)) {
            u16 m = mem_u16(0x80153914 + 2u * (u32)ctx->slot);
            mem_w16(0x80175848, (u16)(mem_u16(0x80175848) & (u16)~m & 0xFDFF));
            if (g_match_type & 0x400)
                ctx->self->flags_f1 |= 0x10;
        }
        return;
    default:
        return;
    }
    ctx->self->state_step = (s16)(ctx->self->state_step + 1);
}

// N64 0x801328AC: state 0x98, having lost a fall in the ring: takes its ring zone (from point_120)
// as dir, then walks to that side's ropes (angle 0x80153C10, d-pad word 0x80153C50 by dir) and, when
// the walk arrives, goes into state 0x77.
// No Mercy: state_96_leave_after_fall (0x8011F3A4). walk_step is called with mode 0 and the
// opponent distance (No Mercy mode 2); the flag set each frame is flags5c 0x01 (No Mercy flags80).
void state_98_leave_after_fall(WrestlerCtx *ctx) {
    ctx->self->flags5c |= 1;
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        s32 z = ring_zone_of(&w->point_120);
        ctx->self->dir = (s16)z;
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
    } else if (w->state_step == 1) {
        wrestler_turn_toward(w, mem_s32(0x80153C10 + 4u * (u32)(s32)w->dir), 341, 0);
        u16 pad = mem_u16(0x80153C50 + 2u * (u32)(s32)ctx->self->dir);  // the d-pad word for dir
        if ((u16)walk_step(ctx, pad, 0, ctx->opp_distance))
            wrestler_set_state_now(ctx->self, 119);  // 0x77 (No Mercy's DropDown here)
    }
}

// N64 0x8013297C: state 0xA8, an illegal man who may not stay in the ring walks to his team's
// ropes: step 0 takes the ring zone of point_120 as dir, moved onto his side (slot 2: zone 0 -> 3,
// 1 -> 2; other slots: 2 -> 1, 3 -> 0); step 1 walks that way (angle 0x80153C10, d-pad word
// 0x80153C50) and, when the walk reports that direction, goes into state 0x77.
// No Mercy: state_A4_illegal_leave (0x8011F470). Same logic; walk_step is called with mode 0 and the
// opponent distance (No Mercy mode 2); the d-pad word is read again after the call.
void state_A8_illegal_leave(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        s32 z = ring_zone_of(&w->point_120);
        if (ctx->slot == 2) {
            if (z == 0)
                z = 3;
            else if (z == 1)
                z = 2;
        } else if (z == 2) {
            z = 1;
        } else if (z == 3) {
            z = 0;
        }
        ctx->self->dir = (s16)z;
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
    } else if (w->state_step == 1) {
        wrestler_turn_toward(w, mem_s32(0x80153C10 + 4u * (u32)(s32)w->dir), 341, 0);
        u32 r = walk_step(ctx, mem_u16(0x80153C50 + 2u * (u32)(s32)ctx->self->dir), 0, ctx->opp_distance);
        if (mem_u16(0x80153C50 + 2u * (u32)(s32)ctx->self->dir) & r)
            wrestler_set_state_now(ctx->self, 119);  // 0x77 (No Mercy's DropDown here)
    }
}

// N64 0x80132E2C: state 0x94, an illegal man who may not act goes back to his apron; as soon as he
// may act, back to standing (1). down_count is cleared.
// - In the ring (flags5c 0x08): toward his team's corner (func_80142F20 by corner 0 for team
//   flags_e9 0x10, else 2), aimed 170 off it (the sign by team and whether point_120 is in ring zone
//   0 or 3), at walk speed; when func_8013E200(w, 0, 3) gives that corner, dir = the zone, state
//   0x77 and the weapon dropped.
// - On the apron (0x10): dir = ring_zone, state 0x77.
// - On the floor (0x20): toward a point by the floor side (ring_zone_of(pos)) and team: team 0x10
//   (200, 310) / (310, 200) for sides 0 / 1, (528, -310) / (-310, 528) for 2 / 3; the other team
//   (-528, 310) / (310, -528) for 0 / 1, (-200, -310) / (-310, -200) for 2 / 3. Within 10 (and not
//   end_flags 0x01) dir = the side and state 0x78; else walk_to_angle toward it, and when its result
//   meets the team's mask (0x80153980) dir = the team's side (0x80153978), state 0x78 and
//   state_counter 0x01. Otherwise on to the next test.
// - Under flags5c 0x40 (the aisle): beyond z 528 walk_to_angle(2048); else toward the team's angle
//   (0x80153968 beyond z 400, else 0x80153960), and when the result meets the team's mask
//   (0x80153970) dir = the team's side (0x80153978) and state 0x77.
// No Mercy: state_92_illegal_return (0x8011F8D8). The team (for the tables) is slot bit 1; the
// corner angle is func_80142F20(w, corner), called twice (No Mercy angle_to once); the step goes into
// step_vec (+0x27C) and the anim_pick angle is taken from it (No Mercy the heading); walk_speed is
// (w, 0, 0) (No Mercy class 2); keep_in_bounds_self's result is not used, and the corner test is
// func_8013E200(w, 0, 3) == corner alone (No Mercy needs the wall stop, nearest_corner and the
// wall's zone at +0x24); dir is set to the zone before the drop, and the weapon drop is
// func_801509CC(w) after the state change (No Mercy weapon_release(w, 0)); on the apron dir =
// ring_zone before the drop; on the floor the side comes from ring_zone_of(&pos) (No Mercy
// ring_zone), the points are 200 / 528 (No Mercy 180 / 530), there is no path (zone_info), the
// climb sets dir to the side, walk_to_angle's result is masked by a per-team word and leads to a
// climb (0x78) with dir from a table and state_counter 0x01 (No Mercy: a wall stop on a raised place
// drops down); the aisle (0x40) branch is new. States 1 / 0x77 / 0x78 (No Mercy Standing / DropDown
// / ClimbOnto).
void state_94_illegal_return(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    s32 team = ((u16)w->slot >> 1) & 1;  // slots 2 and 3: 1
    if (wrestler_may_act(w)) {
        wrestler_set_state_now(w, 1);  // standing
        return;
    }
    u16 loc = w->flags5c;
    w->down_count = 0;
    if (loc & 8) {
        // in the ring
        s32 zone = ring_zone_of(&w->point_120);
        s32 corner;
        s32 off;
        if (w->flags_e9 & 0x10) {
            corner = 0;
            off = (zone == 0 || zone == 3) ? -170 : 170;
        } else {
            corner = 2;
            off = (zone == 0 || zone == 3) ? 170 : -170;
        }
        s32 head = angle_add(func_80142F20(w, corner), off);  // the angle from point_120 to the corner
        f32 speed = walk_speed(w, 0, 0);
        vec_from_angle(head, speed, &w->step_vec);
        s32 dir_angle = vec_xz_angle(w->step_vec.x, w->step_vec.z);
        wrestler_translate(w, &w->step_vec);
        wrestler_set_anim(w, anim_pick(ctx, 0, dir_angle), 3);
        wrestler_turn_toward(w, func_80142F20(w, corner), 341, 0);
        wrestler_slide_b(w, 2.0f);
        keep_in_bounds_self(w, 1.0f, 0, 2);  // result not used
        if (func_8013E200(w, nullptr, 3) != corner)  // the corner reached (No Mercy nearest_corner)
            return;
        w->dir = (s16)zone;
        wrestler_set_state_now(w, 119);  // 0x77 (No Mercy's DropDown here)
        func_801509CC(w);  // drops the weapon
        return;
    }
    if (loc & 0x10) {
        // on the apron
        w->dir = (s16)(u16)w->ring_zone;
        wrestler_set_state_now(w, 119);  // 0x77
        return;
    }
    if (loc & 0x20) {
        // on the floor
        s32 side = ring_zone_of(&w->pos);
        Vec3 target;
        target.y = 0.0f;  // ? not set by the original; func_8013F880 reads x and z only
        if (w->flags_e9 & 0x10) {
            switch (side) {
            case 0: target.x = 200.0f; target.z = 310.0f; break;
            case 1: target.x = 310.0f; target.z = 200.0f; break;
            case 2: target.x = 528.0f; target.z = -310.0f; break;
            case 3: target.x = -310.0f; target.z = 528.0f; break;
            default:
                // ? the original goes on with an unset stack point
                VP_UNPORTED("state_94_illegal_return: a floor side outside 0-3");
            }
        } else {
            switch (side) {
            case 0: target.x = -528.0f; target.z = 310.0f; break;
            case 1: target.x = 310.0f; target.z = -528.0f; break;
            case 2: target.x = -200.0f; target.z = -310.0f; break;
            case 3: target.x = -310.0f; target.z = -200.0f; break;
            default:
                // ? the original goes on with an unset stack point
                VP_UNPORTED("state_94_illegal_return: a floor side outside 0-3");
            }
        }
        struct { f32 dx, dist, dz; s32 angle; } seg;
        func_8013F880(&w->point_120, &target, &seg);
        if (!(w->end_flags & 1) && (f64)seg.dist < 10.0) {
            w->dir = (s16)side;
            wrestler_set_state_now(w, 120);  // 0x78 (No Mercy's ClimbOnto here)
            return;
        }
        s32 r = walk_to_angle(ctx, seg.angle);
        if ((u32)r & mem_u32(0x80153980 + 4u * (u32)team)) {
            w->dir = (s16)mem_u32(0x80153978 + 4u * (u32)team);
            wrestler_set_state_now(w, 120);  // 0x78
            w->state_counter |= 1;
            return;
        }
    }
    if (!(w->flags5c & 0x40))
        return;
    // the aisle
    f64 z = (f64)w->pos.z;
    if (528.0 < z) {
        walk_to_angle(ctx, 2048);
        return;
    }
    s32 angle;
    if (400.0 < z)
        angle = mem_s32(0x80153968 + 4u * (u32)team);
    else
        angle = mem_s32(0x80153960 + 4u * (u32)team);
    s32 r = walk_to_angle(ctx, angle);
    if (!((u32)r & mem_u32(0x80153970 + 4u * (u32)team)))
        return;
    w->dir = (s16)mem_u32(0x80153978 + 4u * (u32)team);
    wrestler_set_state_now(w, 119);  // 0x77
}

// N64 0x80145840: places a wrestler for a scripted paired animation against another, by its state:
// each state picks a slide (a point `off` from `base` turned by `along`, or a fixed target), the
// frames it takes and the facing to turn to; then one shared tail snaps pos to the pelvis, sets
// step_vec (x / z) = (target - pos) / frames, count_timer = frames and turn_step = the turn / frames.
// Tables: corner points 0x80153BF0 (x, z by dir), side angles 0x80153C10 / 0x80153C20, corner angles
// 0x80153C30 / 0x80153C40 (No Mercy 0x8014D1D8 / A_SIDE_FACING / 0x8014D1F8 / 0x8014D208).
// No Mercy: pair_scripted_place (0x80134420). One switch on the state with a shared tail instead of
// the if chain; No Mercy's wall placements (place_from_zone / place_from_zone_pair), the ringside-table
// climb, the whip into a corner and the shove / object / pickup / crowd / cage-climb / drag cases are
// gone, and the wall states here slide to fixed coordinates by dir; step_vec.y is left alone (No Mercy
// zeroes it); a state with no case runs the tail on the caller's registers (No Mercy returns).
void pair_scripted_place(Wrestler *w, Wrestler *other, u16 dpad) {
    // The three stack vectors: y is never written or read (point_at_offset and func_8013F830 use x / z).
    // ? Where a case below leaves an x / z unwritten the original uses stack garbage; 0 here.
    Vec3 base = {0.0f, 0.0f, 0.0f};
    Vec3 off = {0.0f, 0.0f, 0.0f};
    Vec3 target = {0.0f, 0.0f, 0.0f};
    s32 along = 0;     // s4: the angle the offset is turned by
    s32 face = 0;      // s2: the facing turned to over the slide
    s32 frames = 0;    // s3
    bool use_off = true;  // s5: target = base + off turned by along
    switch (w->state) {
    case 10:   // 0x0A, the turnbuckle perch: 8 frames to 73.54 out of corner dir, facing 0x80153C30
    case 125:  // 0x7D: the same in 7 frames
    case 145:  // 0x91, catching a flyer off the corner: the same 91.92 out in 10 frames
        off.x = 0.0f;
        off.z = w->state == 145 ? 91.9238815f : 73.5391083f;
        base.x = mem_f32(0x80153BF0 + 8u * (u32)(s32)w->dir);
        base.z = mem_f32(0x80153BF4 + 8u * (u32)(s32)w->dir);
        frames = w->state == 10 ? 8 : (w->state == 125 ? 7 : 10);
        face = mem_s32(0x80153C30 + 4u * (u32)(s32)w->dir);
        along = mem_s32(0x80153C40 + 4u * (u32)(s32)w->dir);
        break;
    case 17:
    case 19: {
        // 0x11 / 0x13, across the ropes: stays put but for the d-pad's way along the side, kept
        // within 125 of its middle; anim_player[4] frames, facing as it does.
        target.x = w->point_120.x;
        frames = w->anim_player[4];
        face = w->facing;
        target.z = w->point_120.z;
        use_off = false;
        s32 d = w->dir;
        if (d == 0 || d == 2) {
            if ((dpad & 0x200) && (f64)w->point_120.x < -125.0)
                target.x = -125.0f;
            if ((dpad & 0x100) && 125.0 < (f64)w->point_120.x)
                target.x = 125.0f;
        } else if (d == 1 || d == 3) {
            if ((dpad & 0x400) && (f64)w->point_120.z < -125.0)
                target.z = -125.0f;
            if ((dpad & 0x800) && 125.0 < (f64)w->point_120.z)
                target.z = 125.0f;
        }
        // dir outside 0..3: no clamp, the slide still runs.
        break;
    }
    case 28:
        // 0x1C, the corner taunt: 8 frames to 73.54 out of corner dir, facing the corner (the move's
        // +0x1C word has 0x18) or out of it.
        off.x = 0.0f;
        off.z = 73.5391083f;
        base.x = mem_f32(0x80153BF0 + 8u * (u32)(s32)w->dir);
        base.z = mem_f32(0x80153BF4 + 8u * (u32)(s32)w->dir);
        along = mem_s32(0x80153C40 + 4u * (u32)(s32)w->dir);
        frames = 8;
        if (mem_u32(w->move + 0x1C) & 0x18)
            face = along;
        else
            face = mem_s32(0x80153C30 + 4u * (u32)(s32)w->dir);
        break;
    case 61:  // 0x3D, the pull down
    case 63:  // 0x3F, the place up
        // 12 frames to 40 from the other, on the side it faces (flags8a 0x01: behind it).
        off.x = 0.0f;
        off.z = 40.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        frames = 12;
        if (other->flags8a & 1) {
            along = angle_add(other->facing, 2048);
            face = other->facing;
        } else {
            along = other->facing;
            face = angle_add(along, 2048);
        }
        break;
    case 67:  // 0x43, the yank down: 12 frames to 40 in front of the other, facing it
        off.x = 0.0f;
        off.z = 40.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        along = other->facing;
        frames = 12;
        face = angle_add(along, 2048);
        break;
    case 90:  // 0x5A, the strike exchange attacker: 6 frames to 130 in front of the other, facing it
        off.x = 0.0f;
        off.z = 130.0f;
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    case 91: {
        // 0x5B, the strike exchange defender: 6 frames in front of the other, facing it, the distance
        // by the move record's +0x04 halfword: 180-203 dive_target.y (+0x290), 1-72 73.5, 73-85 53.5.
        off.x = 0.0f;
        if ((u32)mem_u16(w->move + 4) - 180u < 24u)
            off.z = w->dive_target.y;
        if ((u32)mem_u16(w->move + 4) - 1u < 72u)
            off.z = 73.5f;
        if ((u32)mem_u16(w->move + 4) - 73u < 13u)
            off.z = 53.5f;
        // ? any other value leaves off.z as stack garbage in the original (0 here)
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    }
    case 101:  // 0x65, caught out of the run: 6 frames to 80 in front of the catcher, facing it
        off.x = 0.0f;
        off.z = 80.0f;
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    case 110:  // 0x6E, a strike countered: 6 frames to 100 in front of the other (from its pos)
    case 111:  // 0x6F: the same from its point_120
        off.x = 0.0f;
        off.z = 100.0f;
        if (w->state == 110) {
            base.x = other->pos.x;
            base.z = other->pos.z;
        } else {
            base.x = other->point_120.x;
            base.z = other->point_120.z;
        }
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    case 114:  // 0x72, the catch holder: 6 frames on the spot, turning to the other
        use_off = false;
        frames = 6;
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        face = func_8013F930(&w->point_120, &other->point_120);
        break;
    case 115:  // 0x73, the one caught: 6 frames to 100 from the holder on the line to it, facing it
        off.x = 0.0f;
        off.z = 100.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        frames = 6;
        along = func_8013F930(&other->pos, &w->point_120);
        face = angle_add(along, 2048);
        break;
    case 119:
        // 0x77, climbing onto the apron: 7 frames to 173 out on side dir (at x +-100 with flags5c 0x40),
        // facing 0x80153C10.
        face = mem_s32(0x80153C10 + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 7;
        if (w->flags5c & 0x40) {
            target.x = w->dir == 1 ? 100.0f : -100.0f;
        } else {
            switch (w->dir) {
            case 0: target.z = 173.0f; break;
            case 1: target.x = 173.0f; break;
            case 2: target.z = -173.0f; break;
            case 3: target.x = -173.0f; break;
            default: break;
            }
        }
        break;
    case 120:
        // 0x78: 7 frames; state_counter 0x01: to x -205 (dir 1) or 205, facing 0x80153C10; else facing
        // 2048 to z 285 with flags5c 0x40, or to 335 out on side dir facing 0x80153C20.
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 7;
        if (w->state_counter & 1) {
            face = mem_s32(0x80153C10 + 4u * (u32)(s32)w->dir);
            target.x = w->dir == 1 ? -205.0f : 205.0f;
        } else {
            face = 2048;
            if (w->flags5c & 0x40) {
                target.z = 285.0f;
            } else {
                face = mem_s32(0x80153C20 + 4u * (u32)(s32)w->dir);
                switch (w->dir) {
                case 0: target.z = 335.0f; break;
                case 1: target.x = 335.0f; break;
                case 2: target.z = -335.0f; break;
                case 3: target.x = -335.0f; break;
                default: break;
                }
            }
        }
        break;
    case 121:
        // 0x79, over the ropes: 6 frames to 174 out on side dir (z 286 with flags5c 0x40), facing
        // 0x80153C10 with hit_flags 0x800000, else 0x80153C20.
        use_off = false;
        frames = 6;
        if (w->hit_flags & 0x800000)
            face = mem_s32(0x80153C10 + 4u * (u32)(s32)w->dir);
        else
            face = mem_s32(0x80153C20 + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        if (w->flags5c & 0x40) {
            target.z = 286.0f;
        } else {
            switch (w->dir) {
            case 0: target.z = 174.0f; break;
            case 1: target.x = 174.0f; break;
            case 2: target.z = -174.0f; break;
            case 3: target.x = -174.0f; break;
            default: break;
            }
        }
        break;
    case 123:  // 0x7B, the rope taunt: 7 frames to 183 out on side dir, facing 0x80153C10
        face = mem_s32(0x80153C10 + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 7;
        switch (w->dir) {
        case 0: target.z = 183.0f; break;
        case 1: target.x = 183.0f; break;
        case 2: target.z = -183.0f; break;
        case 3: target.x = -183.0f; break;
        default: break;
        }
        break;
    case 124:
        // 0x7C, the apron move: 7 frames to 180 out on side dir facing 0x80153C10; with flags5c 0x40
        // to z 280 facing 2048.
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 7;
        if (w->flags5c & 0x40) {
            face = 2048;
            target.z = 280.0f;
        } else {
            face = mem_s32(0x80153C10 + 4u * (u32)(s32)w->dir);
            switch (w->dir) {
            case 0: target.z = 180.0f; break;
            case 1: target.x = 180.0f; break;
            case 2: target.z = -180.0f; break;
            case 3: target.x = -180.0f; break;
            default: break;
            }
        }
        break;
    case 128:
        // 0x80: 6 frames; with flags5c 0x50 to 265 out on side ring_zone (from pos) facing
        // 0x80153C20, else to (pos.x, 195) facing 0.
        use_off = false;
        frames = 6;
        if (w->flags5c & 0x50) {
            face = mem_s32(0x80153C20 + 4u * (u32)(s32)w->ring_zone);
            target.x = w->pos.x;
            target.z = w->pos.z;
            switch (w->ring_zone) {
            case 0: target.z = 265.0f; break;
            case 1: target.x = 265.0f; break;
            case 2: target.z = -265.0f; break;
            case 3: target.x = -265.0f; break;
            default: break;
            }
        } else {
            target.x = w->pos.x;
            target.z = 195.0f;
            face = 0;
        }
        break;
    case 136:
        // 0x88, the rear lift: 6 frames; state_counter 0x10 to (own x, 266.5) facing 0x80153C20 by its
        // ring_zone, else to (the other's x, 193.5) facing 0x80153C10 by the other's ring_zone.
        use_off = false;
        if (w->state_counter & 0x10) {
            target.x = w->point_120.x;
            target.z = 266.5f;
            face = mem_s32(0x80153C20 + 4u * (u32)(s32)w->ring_zone);
        } else {
            target.x = other->point_120.x;
            target.z = 193.5f;
            face = mem_s32(0x80153C10 + 4u * (u32)(s32)other->ring_zone);
        }
        frames = 6;
        break;
    case 137: {
        // 0x89, lifted from behind: 6 frames; by the lifter's state_counter: 0x10 to (its pos.x, 193.5)
        // facing 0x80153C20 by its ring_zone, 0x08 to (own x, 266.5) facing 0x80153C10 by own
        // ring_zone, else 73 in front of it, facing as it does.
        u16 sc = other->state_counter;
        frames = 6;
        if (sc & 0x10) {
            target.x = other->pos.x;
            target.z = 193.5f;
            face = mem_s32(0x80153C20 + 4u * (u32)(s32)other->ring_zone);
            use_off = false;
        } else if (sc & 8) {
            target.x = w->point_120.x;
            target.z = 266.5f;
            face = mem_s32(0x80153C10 + 4u * (u32)(s32)w->ring_zone);
            use_off = false;
        } else {
            off.x = 0.0f;
            off.z = 73.0f;
            base.x = other->pos.x;
            base.z = other->pos.z;
            face = other->facing;
            along = face;
        }
        break;
    }
    case 146: {
        // 0x92, caught off a corner: 6 frames to just outside (229.15, the catcher's flags78 0x80,
        // facing 0x80153C30) or inside (230.85, facing 0x80153C40) corner dir.
        use_off = false;
        frames = 6;
        f32 d;
        if (other->flags78 & 0x80) {
            face = mem_s32(0x80153C30 + 4u * (u32)(s32)w->dir);
            d = 229.149994f;
        } else {
            face = mem_s32(0x80153C40 + 4u * (u32)(s32)w->dir);
            d = 230.850006f;
        }
        switch (w->dir) {
        case 0: target.x = d; target.z = d; break;
        case 1: target.x = d; target.z = -d; break;
        case 2: target.x = -d; target.z = -d; break;
        case 3: target.x = -d; target.z = d; break;
        default: break;  // ? dir outside 0..3: the original slides to stack garbage (0, 0 here)
        }
        break;
    }
    case 147: {
        // 0x93: 6 frames facing 0x80153C10 by dir (without its 0x2000 bit); with dir 0x2000 or
        // state_counter 0x01 to x +-85 on sides 1 / 3 only, else to 473 out on side dir.
        s16 k = (s16)((u16)w->dir & 0xDFFF);
        face = mem_s32(0x80153C10 + 4u * (u32)(s32)k);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 6;
        if (((u16)w->dir & 0x2000) || (w->state_counter & 1)) {
            if (k == 1)
                target.x = 85.0f;
            else if (k == 3)
                target.x = -85.0f;
        } else {
            switch (k) {
            case 0: target.z = 473.0f; break;
            case 1: target.x = 473.0f; break;
            case 2: target.z = -473.0f; break;
            case 3: target.x = -473.0f; break;
            default: break;
            }
        }
        break;
    }
    case 150:
        // 0x96: 8 frames to 80 from the partner (`other`): before step 2 at its side of the apron
        // (0x80153C20 by its ring_zone, facing 0x80153C10), from step 2 at its corner (0x80153C40 by its
        // dir, facing 0x80153C30).
        frames = 8;
        off.x = 0.0f;
        off.z = 80.0f;
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        if (w->state_step < 2) {
            face = mem_s32(0x80153C10 + 4u * (u32)(s32)other->ring_zone);
            along = mem_s32(0x80153C20 + 4u * (u32)(s32)other->ring_zone);
        } else {
            face = mem_s32(0x80153C30 + 4u * (u32)(s32)other->dir);
            along = mem_s32(0x80153C40 + 4u * (u32)(s32)other->dir);
        }
        break;
    case 156:  // 0x9C: 6 frames to 150 out on side dir, facing 0x80153C10
        face = mem_s32(0x80153C10 + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 6;
        switch (w->dir) {
        case 0: target.z = 150.0f; break;
        case 1: target.x = 150.0f; break;
        case 2: target.z = -150.0f; break;
        case 3: target.x = -150.0f; break;
        default: break;
        }
        break;
    case 157:  // 0x9D: 6 frames to 335 on the far side from side dir, facing 0x80153C10
        face = mem_s32(0x80153C10 + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 6;
        switch (w->dir) {
        case 0: target.z = -335.0f; break;
        case 1: target.x = -335.0f; break;
        case 2: target.z = 335.0f; break;
        case 3: target.x = 335.0f; break;
        default: break;
        }
        break;
    case 163: {
        // 0xA3, the running grapple defender: 6 frames, placed by the move's side byte (+0x17), move
        // 104 from farther in front; facing the other (turned with its flags78 0x80).
        s32 side = mem_s8(other->move + 0x17);
        if (side == 0) {
            off.x = 0.0f;
            off.z = other->move_num == 104 ? 100.0f : 70.0f;
        } else if (side == 1 || side == 2) {
            off.x = side == 1 ? 33.0f : -33.0f;
            off.z = 52.0f;
        }
        // ? any other side leaves off as stack garbage in the original (0 here)
        base.x = other->pos.x;
        base.z = other->pos.z;
        frames = 6;
        face = angle_add(other->facing, (s32)((other->flags78 & 0x80) == 0) << 11);
        along = other->facing;
        break;
    }
    case 170:  // 0xAA: 14 frames to (+-170 by flags8a 0x04, 265), facing 2048
        use_off = false;
        frames = 14;
        target.x = (w->flags8a & 4) ? 170.0f : -170.0f;
        target.z = 265.0f;
        face = 2048;
        break;
    case 175:  // 0xAF, the cage yank: 8 frames; flags5c 0x08 to (the other's x, 193.25) facing 0, else (own x, 266.75) facing 2048
    case 176:  // 0xB0: the same with the other's pos.x
        use_off = false;
        frames = 8;
        if (w->flags5c & 8) {
            target.x = w->state == 175 ? other->point_120.x : other->pos.x;
            target.z = 193.25f;
            face = 0;
        } else {
            target.x = w->point_120.x;
            target.z = 266.75f;
            face = 2048;
        }
        break;
    default:
        // ? Any other state runs the tail below with use_off set and the caller's s2 / s3 / s4 as the
        // facing, the frames and the offset angle, and stack garbage as the vectors.
        VP_UNPORTED("pair_scripted_place: state with no case (the original uses the caller's registers)");
    }
    wrestler_move_pos_to_pelvis(w);
    if (use_off)
        point_at_offset(&base, &off, along, &target);
    func_8013F830(&w->pos, &target, frames, &w->step_vec);  // step_vec x / z = (target - pos) / frames
    s32 turn = func_8013F67C(face, w->facing);
    // ? frames 0 (state 0x11 / 0x13 with anim_player[4] 0): the original traps on the divide (break 7)
    if (frames == 0)
        VP_UNPORTED("pair_scripted_place: zero frames (the original traps on the divide)");
    w->count_timer = (u16)frames;
    w->turn_step = turn / frames;
}

// N64 0x80148EA4: the partner on the apron (0x97, from illegal_man_leave): illegal_man_check every
// frame. Step 0: 8177 (8178 when its partner has flags5c 0x200), mode 2; step 1: turning toward 2048
// at 341 with flags5c 0x40; C-up while its partner has partner_flags80 0x03 without 0x20 goes back to
// standing (to break it up), else move_event; step 2: 8179 (8180 when facing 1024 or more off corner
// angle 0x80153C40 by dir), mode 1; step 3: flags5c 0x80 each frame, count_timer counts up, R sets
// flags_f0 0x02, and at the end it perches on the corner (7387, state 0x0A at step 3).
// No Mercy: state_95_apron_partner (0x80138588). Step 0 tests the partner's flags5c 0x200 (No Mercy
// flags80 0x08); step 1 adds the turn toward 2048 with flags5c 0x40 and tests partner_flags80 0x03 /
// 0x20 (No Mercy 0xC0 / 0x400); step 3 sets flags5c 0x80 (No Mercy location 0x800); animations
// 8177-8180 / 7387 (No Mercy 12919-12922 / 12092); the perch is state 10.
void state_97_apron_partner(WrestlerCtx *ctx) {
    illegal_man_check(ctx->self);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        // the original does not check the partner slot
        if ((u32)w->partner >= 4)
            VP_UNPORTED("state_97_apron_partner: partner slot out of range");
        wrestler_set_anim(w, (g_wrestlers[w->partner].flags5c & 0x200) ? 8178 : 8177, 2);
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        return;
    }
    case 1:
        if (w->flags5c & 0x40)
            wrestler_turn_toward(w, 2048, 341, 0);
        if (ctx->pressed & 8) {
            Wrestler *s = ctx->self;
            if ((s->partner_flags80 & 3) && !(s->partner_flags80 & 0x20)) {
                wrestler_set_state_now(s, 1);  // standing
                return;
            }
        }
        move_event(ctx, 0);
        return;
    case 2: {
        s32 off = abs_i(func_8013F67C(mem_s32(0x80153C40 + 4u * (u32)(s32)w->dir), w->facing));
        wrestler_set_anim(ctx->self, (off < 1024) ? 8179 : 8180, 1);
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        return;
    }
    case 3:
        w->flags5c |= 0x80;
        ctx->self->count_timer = (u16)(ctx->self->count_timer + 1);
        if (ctx->pressed & 0x10)
            ctx->self->flags_f0 |= 2;
        if (ctx->self->anim_frames_left <= 0) {
            wrestler_set_anim(ctx->self, 7387, 1);
            wrestler_set_state_now(ctx->self, 10);  // 0x0A, the corner perch
            ctx->self->state_step = 3;
        }
        return;
    default:
        return;
    }
}

}  // namespace vpw2
