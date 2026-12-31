// vp_tag.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_tag.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80122A48: state 0xA9, running toward the side ahead, or the one before it (dir - 1) when the
// opponent's facing minus the side's angle is below 682 (signed, so not only when it faces that side),
// 6 frames turning onto the side's angle, then the run proper (state 3, step 2).
// No Mercy: state_A5_run_to_side (0x8010FD74). Same steps;
// - walk_speed is called (w, 0, 2) where No Mercy passes one class (8);
// - the flag set each frame is place_action_flags 0x800 (No Mercy action_flags 0x20);
// - the one set while sliding is run_flags 0x8000 (No Mercy 0x2000);
// - the side angle table is 0x80153C10.
void state_A9_run_to_side(WrestlerCtx *ctx) {
    ctx->self->place_action_flags |= place_action_flags::Running;
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        w->run_flags = (run_flags::Directed | run_flags::ToSide);
        w->dir = (s16)side_point(&ctx->self->point_120, ctx->self->facing, nullptr);
        // the side's angle (0x80153C10, No Mercy's 0x8014D1D8): when the opponent's facing minus it is
        // below 682 (signed), take the side before it
        if (angle_diff(ctx->rec_a->facing, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)ctx->self->dir)) < 682)
            ctx->self->dir = (s16)((u16)(ctx->self->dir - 1) & 3);
        f32 speed = walk_speed(ctx->self, 0, 2);
        w = ctx->self;
        vec_from_angle(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), speed, &w->step_vec);
        w = ctx->self;
        ctx->self->turn_step = angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), w->facing) / 6;
        ctx->self->aux_timer = 6;
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
    } else if (w->state_step != 1) {
        return;
    }
    ctx->self->run_flags |= run_flags::StartupTurn;
    w = ctx->self;
    ctx->self->facing = angle_add(w->facing, w->turn_step);
    wrestler_translate(ctx->self, &ctx->self->step_vec);
    keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    w = ctx->self;
    w->aux_timer = (u16)(w->aux_timer - 1);
    if ((s16)w->aux_timer <= 0) {
        w->facing = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        wrestler_set_state_now(ctx->self, state::Running);  // run
        ctx->self->state_step = 2;
        ctx->self->reversal_flags &= (u8)~reversal_flags::MoveReversal;
        ctx->self->rebounds_left = 3;
    }
}

// N64 0x801327C0: state 0x87, walking back to the ring to climb in, facing the opponent.
// No Mercy: state_7E_walk_to_climb (0x8011F2D0).
// - The weapon drop is weapon_release(w) (No Mercy weapon_release(w, 0)).
// - walk_step is called with mode 0 and the opponent distance (No Mercy mode 2).
// - On arrival dir is set to ring_zone_of(&point_120) before the state change, which No Mercy does
//   not do.
// - Step 0: drops the weapon and takes the direction back toward the ring from where it stands.
// - Step 1: walks that way (d-pad word 0x80153C90 by dir) and, when the walk arrives, takes its ring
//   zone as dir and goes into state 0x78.
void state_87_walk_to_climb(WrestlerCtx *ctx) {
    ctx->self->place_action_flags |= place_action_flags::Busy;
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        weapon_release(w);  // drops the weapon
        w = ctx->self;
        s32 angle = vec_xz_angle(w->pos.x, w->pos.z);
        ctx->self->dir = (s16)angle_dir8_back(angle);
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
    } else if (w->state_step == 1) {
        wrestler_turn_toward(w, ctx->facing_to_opponent, 341, 0x200);
        u16 pad = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)ctx->self->dir);  // the d-pad word for dir
        if ((u16)walk_step(ctx, pad, 0, ctx->opp_distance)) {
            ctx->self->dir = (s16)ring_zone_of(&ctx->self->point_120);
            wrestler_set_state_now(ctx->self, state::ClimbOnto);  // 0x78 (No Mercy's ClimbOnto here)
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

// N64 0x8013E4C0: wrestler_push_apart(w, scale, 0, -1, 2).
// No Mercy: wrestler_slide_b (0x8012C0A0). This game's wrestler_push_apart has no second pointer
// argument: (w, scale, 0, -1, 2) where No Mercy passes (w, nullptr, scale, 0, -1, 2).
s32 wrestler_slide_b(Wrestler *w, f32 scale) { return wrestler_push_apart(w, scale, 0, -1, 2); }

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

// N64 0x801489AC: puts the illegal man of a tag match, on his apron or perched on his corner, into state 0x97.
// No Mercy: apron_partner_start (0x801380F8). Same logic;
// - the tag match bit is g_match_type 0x200 (No Mercy 0x2000);
// - the legal-man bit role_flags 0x08 (No Mercy 0x10), the team bit role_flags 0x10 (No Mercy 0x20);
// - the state 0x97 (No Mercy 0x95).
// - Standing (state 1, not under rule 0x40): when apron_side_ok says he is where a tag can be made
//   from.
// - Otherwise (the turnbuckle perch): not the legal man (role_flags 0x08), on his team's corner (dir 0 for team
//   role_flags 0x10, else 2), into 0x97 at step 2.
// - Returns 1 when it changed the state.
s32 apron_partner_start(Wrestler *w) {
    if (w->state == state::Standing) {  // standing
        if (!(g_match_type & match_type::Tag))
            return 0;
        if (g_match_rules & match_rules::NoTag)
            return 0;
        if (!apron_side_ok(w))
            return 0;
        wrestler_set_state_now(w, state::ApronPartnerWaiting);  // 0x97 (No Mercy's ApronPartnerWaiting)
        return 1;
    }
    if (!(g_match_type & match_type::Tag))
        return 0;
    u8 e9_flags = w->role_flags;
    if (e9_flags & role_flags::Legal)  // the legal man
        return 0;
    if (e9_flags & role_flags::TeamA) {
        if (w->dir != 0)
            return 0;
    } else {
        if (w->dir != 2)
            return 0;
    }
    wrestler_set_state_now(w, state::ApronPartnerWaiting);  // 0x97
    w->state_step = 2;
    return 1;
}

// N64 0x80148A94: whether a wrestler is where a tag can be made from (1 when any test passes).
// No Mercy: apron_side_ok (0x801381E0).
// - The ring / apron bits are place_action_flags 0x08 / 0x10 (No Mercy location 1 / 2) and the team bit
//   role_flags 0x10 (No Mercy 0x20).
// - New here: when the apron test fails (or the wrestler is not on the apron), a third test,
//   place_action_flags 0x40 with team 0x10, x > 20.0 and z < 270.0 (all f64 compares); No Mercy returns 0 there.
// - In the ring (place_action_flags 0x08) perched on its own team's corner (state 0x0A with dir 0 for team
//   role_flags 0x10, else 2).
// - On the apron (place_action_flags 0x10) in its own team's quarter (team 0x10: x and z both above 20; the
//   other: both below -20).
// - Or, team 0x10 only, with place_action_flags 0x40 and x above 20, z below 270.
s32 apron_side_ok(const Wrestler *w) {
    if ((w->place_action_flags & place_action_flags::InRing) && w->state == state::TurnbucklePerch && w->dir == (((w->role_flags & role_flags::TeamA) == 0) << 1))
        return 1;
    if (w->place_action_flags & place_action_flags::OnApron) {
        if (w->role_flags & role_flags::TeamA) {
            if ((f64)w->pos.x > 20.0 && (f64)w->pos.z > 20.0)
                return 1;
        } else {
            if ((f64)w->pos.x < -20.0 && (f64)w->pos.z < -20.0)
                return 1;
        }
    }
    // ? place_action_flags 0x40: a location No Mercy's apron_side_ok does not test (its x / z window, x > 20
    // and z < 270, is the team 0x10 side only)
    if (!(w->place_action_flags & place_action_flags::RaisedPlace))
        return 0;
    if (!(w->role_flags & role_flags::TeamA))
        return 0;
    if (!((f64)w->pos.x > 20.0))
        return 0;
    return (f64)w->pos.z < 270.0 ? 1 : 0;
}

// N64 0x80148BD4: C-up: tries the tag (1 when made).
// No Mercy: tag_try_partner (0x801382BC).
// - Bits differ (tag match 0x200, legal man role_flags 0x08, team role_flags 0x10, ring place_action_flags 0x08).
// - The last test is place_action_flags 0x50 (two locations) where No Mercy tests location 2 only.
// - The reach test is dist_between (point_120 distance below 100.0).
// - A legal man in the ring that fails the first part returns 0 (as No Mercy); one not in the ring
//   goes on to the second part only when not the legal man (as No Mercy).
// - Only in tag matches (g_match_type 0x200) without rule 0x40, with a partner.
// - First part: the legal man (role_flags 0x08) in the ring (place_action_flags 0x08) tags a partner who is where
//   a tag can be made from (apron_side_ok) and within reach (dist_between):
//   - when the partner holds its hand out (tag_place_flags 0x08) and the d-pad held has the bit for the
//     partner's ring zone (0x80153C50), tag_exchange mode 0;
//   - or (tag_place_flags 0x10) the d-pad holds both bits toward the own corner (0x80153C60 by team),
//     mode 1.
// - Second part: otherwise a wrestler that is not the legal man, where a tag can be made from and
//   within reach of a partner standing (state 1) in the ring, tags it: perched on the corner (state
//   0x0A) mode 1, else on the apron (place_action_flags 0x10 or 0x40) mode 0.
s32 tag_try_partner(WrestlerCtx *ctx) {
    if (!(g_match_type & match_type::Tag))
        return 0;
    if (g_match_rules & match_rules::NoTag)
        return 0;
    Wrestler *w = ctx->self;
    if (w->partner == (s32)w->slot)
        return 0;
    // the original does not check the partner slot
    if ((u32)w->partner >= 4)
        VP_UNDECOMPILED("tag_try_partner: partner slot out of range");
    Wrestler *partner = &g_wrestlers[w->partner];
    if (w->place_action_flags & place_action_flags::InRing) {  // in the ring
        if (!(w->role_flags & role_flags::Legal))  // not the legal man: straight to the second part
            goto second;
        if (apron_side_ok(partner) && dist_between(ctx->self, partner)) {
            // the partner's hand out, with the d-pad toward its ring zone (0x80153C50)
            if ((partner->tag_place_flags & tag_place_flags::TagReachSide) &&
                (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)partner->ring_zone) & ctx->buttons)) {
                tag_exchange(ctx->self, partner, 0);  // tag_exchange
                return 1;
            }
            if (partner->tag_place_flags & tag_place_flags::TagReachCorner) {
                // both d-pad bits toward the own corner (0x80153C60: team 0x10 first, then the other)
                u16 want = mem_u16(A_CORNER_DPAD + (((ctx->self->role_flags & role_flags::TeamA) == 0) << 2));
                if ((want & ctx->buttons) == want) {
                    tag_exchange(ctx->self, partner, 1);  // tag_exchange from the corner
                    return 1;
                }
            }
        }
    }
    if (ctx->self->role_flags & role_flags::Legal)  // the legal man never tags from here
        return 0;
second:
    if (!apron_side_ok(ctx->self))
        return 0;
    if (!dist_between(ctx->self, partner))
        return 0;
    if (partner->state != state::Standing)  // the partner standing
        return 0;
    if (!(partner->place_action_flags & place_action_flags::InRing))  // in the ring
        return 0;
    if (ctx->self->state == state::TurnbucklePerch) {  // perched on the corner
        tag_exchange(ctx->self, partner, 1);
        return 1;
    }
    if (!(ctx->self->place_action_flags & (place_action_flags::OnApron | place_action_flags::RaisedPlace)))  // on the apron (0x10) or ? 0x40
        return 0;
    tag_exchange(ctx->self, partner, 0);
    return 1;
}

// N64 0x8014908C: state 0x95, taking the tag (from tag_exchange).
// No Mercy: state_93_tag_received (0x8013874C). Same steps;
// - the animations are 8181 / 8184 / 8185 / 7387 (No Mercy 12923 / 12926 / 12927 / 12092);
// - the weapon drop is weapon_release(w) (No Mercy weapon_release(w, 0));
// - the tables are 0x80153C20 / 0x80153C40.
// - Step 0: placed on the apron line facing into the ring from its zone (0x80153C20), animation
//   8181 (mode 2), weapon dropped.
// - Step 1: move_event, then the tag-in (tag_in) when it reports the tag landed.
// - Step 2 (a tag from the corner): 8184, or 8185 when facing 1024 or more off its direction's
//   angle (0x80153C40), weapon dropped.
// - Step 3 at the end of the animation: tag_in, then 7387 and the corner perch (state 0x0A at
//   step 3, count_timer 0).
void state_95_tag_received(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        apron_line_pos(w, &w->pos);
        ctx->self->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)ctx->self->ring_zone);
        wrestler_set_anim(ctx->self, 8181, 2);
        weapon_release(ctx->self);  // drops the weapon
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        return;
    case 1:
        if (move_event(ctx, 0))
            tag_in(ctx->self);
        return;
    case 2: {
        s32 off = abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir), w->facing));
        wrestler_set_anim(ctx->self, (off >= 1024) ? 8185 : 8184, 2);
        weapon_release(ctx->self);  // drops the weapon
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        tag_in(w);
        wrestler_set_anim(ctx->self, 7387, 2);
        wrestler_set_state_now(ctx->self, state::TurnbucklePerch);  // 0x0A, the corner perch
        ctx->self->state_step = 3;
        ctx->self->count_timer = 0;
        return;
    default:
        return;
    }
}

// N64 0x801492D0: the tagged-in partner becomes the legal man.
// No Mercy: tag_in (0x80138994).
// - The legal-man bit is role_flags 0x08 (No Mercy 0x10) and the bit handed over is 0x04 (No Mercy
//   0x08).
// - The health copy is at +0x96 and the empty-slot word at +0x18 (No Mercy's tag_health / roster_id).
// - role_flags 0x08 moves to it from the partner (who gets tag_place_flags 0x04), tag_state (+0x94)
//   restarts at 0 and +0x96 takes its health.
// - When the two differ in role_flags 0x04 it is cleared here and set on the partner.
// - Then the opponent is re-picked (slot ^ 2, or slot ^ 3 when that one is empty, +0x18 == -1, or
//   not legal) and both opponents (when present) now work on this wrestler.
void tag_in(Wrestler *w) {
    w->role_flags |= role_flags::Legal;
    // the original does not check the partner slot
    if ((u32)w->partner >= 4)
        VP_UNDECOMPILED("tag_in: partner slot out of range");
    Wrestler *partner = &g_wrestlers[w->partner];
    partner->role_flags &= (u8)~role_flags::Legal;
    partner->tag_place_flags |= tag_place_flags::TaggedOut;
    u16 health = (u16)w->health;
    u8 e9_flags = w->role_flags;
    w->tag_state = 0;
    wf<u16>(w, 0x96) = health;  // No Mercy's tag_health: the health when it came in
    if ((e9_flags & role_flags::CpuControlled) != (partner->role_flags & role_flags::CpuControlled)) {
        w->role_flags = e9_flags & (u8)~role_flags::CpuControlled;
        partner->role_flags |= role_flags::CpuControlled;
    }
    s32 opp = (s16)((u16)w->slot ^ 2);
    w->opponent = opp;
    // the original does not check the slot
    if ((u32)opp >= 4)
        VP_UNDECOMPILED("tag_in: opponent slot out of range");
    // +0x18: No Mercy's roster_id (-1 = empty slot)
    if (g_wrestlers[opp].roster_id == -1 || !(g_wrestlers[opp].role_flags & role_flags::Legal))
        w->opponent = opp ^ 1;
    if (g_wrestlers[w->opponent].roster_id != -1)
        g_wrestlers[w->opponent].opponent = w->slot;
    s32 other = w->opponent ^ 1;
    if (g_wrestlers[other].roster_id != -1)
        g_wrestlers[other].opponent = w->slot;
}

// N64 0x8014951C: whether the tag rules let the wrestler be in the ring now (1) or not (0); illegal_check's tag case.
// No Mercy: tag_may_be_in_ring (0x80138BE0). Same logic; legal-man bit is role_flags 0x08 (No Mercy 0x10),
// partner-in-hold bits are 0x03 and the refusing bit 0x20 of a byte (No Mercy 0xC0 / 0x400 of a u16).
// - The legal man (role_flags 0x08) may.
// - With the partner in a hold (partner_hold_flags 0x03) it may unless that hold has partner_hold_flags 0x20.
// - Else wrestler_may_act, then may_stay_inside.
s32 tag_may_be_in_ring(Wrestler *w) {
    if (w->role_flags & role_flags::Legal)  // legal man
        return 1;
    if (w->partner_hold_flags & hold_flags::InHold)  // partner in a hold
        return (w->partner_hold_flags & hold_flags::NoPartnerSave) ? 0 : 1;
    if (wrestler_may_act(w))
        return 1;
    return may_stay_inside(w) ? 1 : 0;
}

// N64 0x80149590: whether an illegal man may stay in the ring.
// No Mercy: may_stay_inside (0x80138C54). Same logic; tag-match bit 0x200 (No Mercy 0x2000),
// legal-man bit role_flags 0x08 (0x10), partner-in-hold 0x03 (0xC0), in-ring test place_action_flags 0x08
// (No Mercy location 1).
// - Always outside tag rules (match type 0x200 without rule 0x40), for the legal man (role_flags
//   0x08), or while its partner is in a hold (partner_hold_flags 0x03).
// - Otherwise only while some wrestler still in play (slot +0x18 not -1, not end_flags 0x01, not
//   legal, in the ring: place_action_flags 0x08) has tag_place_flags 0x04 and not 0x02.
s32 may_stay_inside(Wrestler *w) {
    if (!(g_match_type & match_type::Tag) || (g_match_rules & match_rules::NoTag))
        return 1;
    if (w->role_flags & role_flags::Legal)  // legal man
        return 1;
    if (w->partner_hold_flags & hold_flags::InHold)  // partner in a hold
        return 1;
    for (s32 k = 0; k < 4; k++) {
        Wrestler *other = &g_wrestlers[k];
        if (other->roster_id == -1)  // empty slot (No Mercy's roster_id)
            continue;
        if (other->end_flags & end_flags::Out)
            continue;
        if (other->role_flags & role_flags::Legal)  // legal man
            continue;
        if (!(other->place_action_flags & place_action_flags::InRing))  // not in the ring
            continue;
        if ((other->tag_place_flags & tag_place_flags::TaggedOut) && !(other->tag_place_flags & tag_place_flags::OutOfPlaceTooLong))
            return 1;
    }
    return 0;
}

// N64 0x8014F8AC: C-up pressed (0x08): try the tag; 1 when it was made, else 0.
// No Mercy: input_tag (0x8013F5D4). No difference found.
s32 input_tag(WrestlerCtx *ctx) {
    if (!(ctx->pressed & btn::CUp))
        return 0;
    return tag_try_partner(ctx) ? 1 : 0;
}

// N64 0x800F955C: moves the whole wrestler (wrestler_translate) by point_120 - pos, so that pos
// meets point_120 in all three axes.
// No Mercy: wrestler_move_pos_to_pelvis (0x800EBBB4). No Mercy zeroes the step's y before the
// translate (pos meets point_120 in x and z only); here y is left as vec_sub wrote it
// (point_120.y - pos.y).
void wrestler_move_pos_to_pelvis(Wrestler *w) {
    Vec3 delta;
    vec_sub(&w->pos, &w->point_120, &delta);
    wrestler_translate(w, &delta);
}

// N64 0x80121070: state 0x02, the apron corner walk.
// No Mercy: state_02_apron_corner_walk (0x8010E550).
// - The animations are 6844 / 6845 (No Mercy 11795 / 11796).
// - Step 0 falls through into move_event in the same frame (No Mercy only from step 1).
// - A nonzero move_event result calls input_apron_dpad(ctx, 0, 0), which No Mercy does not do.
// - Step 0: starts the walk round the apron's corner, 6844 when pose_flags 0x04 is set, else 6845, and
//   goes on to the events the same frame.
// - From then on the animation's events (move_event), and when they report it done,
//   input_apron_dpad(ctx, 0, 0).
void state_02_apron_corner_walk(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_set_anim(w, (w->pose_flags & pose_flags::CounterClockwise) ? 6844 : 6845, 0);
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
    } else if (w->state_step != 1) {
        return;
    }
    if (move_event(ctx, 0))
        input_apron_dpad(ctx, 0, 0);  // result not used
}

// N64 0x80131048: state 0xA7, a wrestler entering mid-match.
// No Mercy: state_A3_run_in (0x8011D848). Much shorter:
// - no match-end stop, no title count, theme or clock steps, no banner text, no name_text_load,
//   wrestler_set_size or arena_ramp_height;
// - the step-number gates of the 0x8016C012 word (No Mercy 0x801594D2) are >= 11 / >= 4 with no
//   rule or arena test (No Mercy >= 13 / >= 7 under flags, match type and arena);
// - the 85-frame wait counts aux_timer up from 0 (No Mercy down from 85 to below 0);
// - a 45-frame wait replaces the title count;
// - the record stride of the newcomer's data is 305 (No Mercy 276) and the moveset buffer 60 a slot
//   (No Mercy 64);
// - step 7 (wrestler_reset) falls into move_metrics_measure the same frame;
// - the costume call takes a byte from 0x800A3FA0 by team member;
// - the placement is new (the aisle at (0, 90, 3000) facing 2048, or a corner point from 0x80153920
//   turned toward 0x80153940);
// - the ring-arrival animation is chosen from the build's attrs word +0x30 (8218-8224) and the floor
//   arrival (within 10 of the target) uses 6913;
// - the run-in made a CPU: g_match_type 0x100 / role_flags 0x04 (No Mercy 0x21000 / 0x08, and 0x400000 not
//   tested);
// - the end clears 0x200 (No Mercy 0x800), calls no music_select, and entrant_flags 0x10 is set under
//   g_match_type 0x400 (No Mercy 0x4000).
// - One at a time: the run-in word 0x80175848 takes the slot's bits (0x80153914 by slot), 0x200 from
//   step 5 on; another's bits there stop it (clearing +0x64 bit 0x10).
// - Steps 0-1: an optional 85-frame wait (+0x64 0x10).
// - Step 2: the entrance sound / music (sfx_bank1_play(slot + 32)).
// - Step 3: 45 frames.
// - Step 4: the animation's end.
// - Steps 5-9: the newcomer's data and model loaded (7 falls into 8 in the same frame).
// - Step 10: placed (in the aisle when the byte 0x800B5D14 is 4, else on the floor at a corner
//   chosen by +0x7B) and the run begun (anim_pick 5, 1.25x walk_speed).
// - Step 11: the run: into the ring (by the build's attrs, or 6913) or the run's stop (anim_pick 6).
// - Step 12: the events, and the run-in bits cleared.
void state_A7_run_in(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->place_action_flags |= place_action_flags::Busy;
    u16 slot_bits = mem_u16(0x80153914 + 2u * (u32)ctx->slot);  // this slot's run-in bits
    u16 runin_word = mem_u16(A_RUNIN_FLAGS);                    // the run-in word (No Mercy 0x8016B650)
    if (runin_word & (slot_bits ^ runin_flags::RunningIn)) {
        // someone else is running in
        w->saved_end_flags &= 0xFFEF;  // No Mercy's saved_end_flags 0x10
        return;
    }
    mem_w16(A_RUNIN_FLAGS, (u16)(runin_word | slot_bits));
    if (w->state_step >= 5)
        mem_w16(A_RUNIN_FLAGS, (u16)(runin_word | slot_bits | runin_flags::Arrived));
    // the camera / HUD word 0x8016C012 (No Mercy 0x801594D2), from the slot's word 0x80153760
    if (w->state_step >= 11)
        mem_w16(A_CAM_REQUEST, (u16)(mem_u32(A_CAM_REQUEST_SLOT_HI + 4u * (u32)ctx->slot) | 0x21));
    else if (w->state_step >= 4)
        mem_w16(A_CAM_REQUEST, (u16)(mem_u32(A_CAM_REQUEST_SLOT_HI + 4u * (u32)ctx->slot) | 0x24));
    // the newcomer's data record (No Mercy's team_member, +0x7D here), 305 bytes each
    u32 member = (u32)w->team_member;
    switch ((u32)(s32)w->state_step) {  // jump table 0x801572C0
    case 0:
        if (w->saved_end_flags & 0x10) {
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
        sfx_bank1_play((s16)(ctx->slot + 32));  // ? the newcomer's entrance sound / music (main segment)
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
        slot_load_b(ctx->slot, A_ROSTER_RECORD_DATA + 305u * member);
        break;
    case 6:
        // No Mercy moveset_unpack(slot, 0x80097FE4 + 276 * team_member, 0x8009FE78 + 64 * slot)
        moveset_unpack(ctx->slot, A_ROSTER_RECORDS + 305u * member, A_ATTRS + 60u * (u32)ctx->slot);
        break;
    case 7:
        wrestler_reset(ctx->slot, w->ally_id, 1);  // +0x90: No Mercy's ally_id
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
        if ((s16)wrestler_model_set_costume((s16)ctx->slot, w->ally_id, mem_u8(0x800A3FA0 + member)) == 0)
            break;
        return;
    case 10: {
        wrestler_model_visible((s16)ctx->slot, 1);
        if (g_match_type & match_type::Singles) {
            wrestler_add_spirit(ctx->self, 100);
            spirit_update(ctx->self, 5);
            ctx->self->entrant_flags |= entrant_flags::FreshRunIn;
            ctx->self->role_flags |= role_flags::CpuControlled;
        }
        s32 partner = ctx->self->partner;
        if ((u32)partner >= 4) VP_UNDECOMPILED("state_A7_run_in: partner slot out of range");  // the original does not check
        g_wrestlers[partner].partner = ctx->slot;
        ctx->self->place_action_flags &= (u16)~place_action_flags::AnyPlace;
        if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar) {  // ? a byte set outside the match (No Mercy tests g_arena < 10 here)
            // in the aisle, running toward the ring
            ctx->self->place_action_flags |= place_action_flags::RaisedPlace;
            ctx->self->pos.x = 0.0f;
            ctx->self->pos.z = 3000.0f;
            ctx->self->pos.y = 90.0f;
            ctx->self->facing = 2048;
            f32 speed = walk_speed(ctx->self, 0, 2);
            vec_from_angle(ctx->self->facing, (f32)((f64)speed * 1.25), &ctx->self->step_vec);
        } else {
            // on the floor at a corner: +0x7B picks it (0 / 2 by slot parity under match type 0x100,
            // the slot's byte 0x8015391C under 0x400)
            if (g_match_type & match_type::Singles) {
                if (ctx->slot & 1)
                    ctx->self->side_index = 0;
                else
                    ctx->self->side_index = 2;
            }
            if (g_match_type & match_type::Elimination)
                ctx->self->side_index = (s8)mem_u8(0x8015391C + (u32)ctx->slot);
            ctx->self->place_action_flags |= place_action_flags::OnFloor;
            ctx->self->pos.x = mem_f32(0x80153920 + 8u * (u32)(s32)ctx->self->side_index);
            ctx->self->pos.z = mem_f32(0x80153924 + 8u * (u32)(s32)ctx->self->side_index);
            ctx->self->pos.y = 0.0f;
            // the point to run toward (0x80153940 by +0x7B); y is not set (line_xz reads x and z only)
            Vec3 target;
            target.x = mem_f32(0x80153940 + 8u * (u32)(s32)ctx->self->side_index);
            target.y = 0.0f;
            target.z = mem_f32(0x80153944 + 8u * (u32)(s32)ctx->self->side_index);
            struct { f32 dx, dist, dz; s32 angle; } seg;
            line_xz(&ctx->self->pos, &target, &seg);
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
        if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar) {
            // down the aisle
            wrestler_translate(ctx->self, &ctx->self->step_vec);
            if (wrestler_slide(ctx->self, 4.0f) != -1) {
                wrestler_set_anim(ctx->self, anim_pick(ctx, 6, 0), 3);  // the run's stop
                break;
            }
            if (!((f64)ctx->self->pos.z < 315.0))
                return;
            // at the ring: into it
            ctx->self->place_action_flags &= (u16)~place_action_flags::AnyPlace;
            ctx->self->place_action_flags |= place_action_flags::InRing;
            u32 attrs_word = mem_u32(ctx->self->attrs + offsetof(WrestlerAttrs, traits));  // the build's attrs word +0x30
            s32 anim;
            if (attrs_word & (trait::EntryJump | trait::EntryLeapFrog | trait::EntryFlipOver))
                anim = 8220;
            else if (attrs_word & trait::EntryOverTop)
                anim = 8222;
            else if (attrs_word & trait::EntryWomen)
                anim = 8224;
            else
                anim = 8218;
            wrestler_set_anim(ctx->self, anim, 3);
            break;
        } else {
            // across the floor toward the corner's point, recomputed each frame
            Vec3 target;
            target.x = mem_f32(0x80153940 + 8u * (u32)(s32)ctx->self->side_index);
            target.y = 0.0f;  // ? not set by the original; line_xz reads x and z only
            target.z = mem_f32(0x80153944 + 8u * (u32)(s32)ctx->self->side_index);
            struct { f32 dx, dist, dz; s32 angle; } seg;
            line_xz(&ctx->self->pos, &target, &seg);
            f32 speed = walk_speed(ctx->self, 0, 2);
            vec_from_angle(ctx->self->facing, (f32)((f64)speed * 1.25), &ctx->self->step_vec);
            wrestler_translate(ctx->self, &ctx->self->step_vec);
            if (!(g_match_rules & match_rules::OverTheTop) && wrestler_slide(ctx->self, 4.0f) != -1) {
                wrestler_set_anim(ctx->self, anim_pick(ctx, 6, 0), 3);  // the run's stop
                break;
            }
            if (!((f64)seg.dist < 10.0))
                return;
            ctx->self->place_action_flags &= (u16)~place_action_flags::OnFloor;
            ctx->self->place_action_flags |= (place_action_flags::InRing | place_action_flags::OnApron);
            wrestler_set_anim(ctx->self, 6913, 3);
            break;
        }
    case 12:
        if (move_event(ctx, 0)) {
            u16 own_bits = mem_u16(0x80153914 + 2u * (u32)ctx->slot);
            mem_w16(A_RUNIN_FLAGS, (u16)(mem_u16(A_RUNIN_FLAGS) & (u16)~own_bits & (u16)~runin_flags::Arrived));
            if (g_match_type & match_type::Elimination)
                ctx->self->entrant_flags |= entrant_flags::EliminationEntry;
        }
        return;
    default:
        return;
    }
    ctx->self->state_step = (s16)(ctx->self->state_step + 1);
}

// N64 0x801328AC: state 0x98, having lost a fall in the ring.
// No Mercy: state_96_leave_after_fall (0x8011F3A4). walk_step is called with mode 0 and the
// opponent distance (No Mercy mode 2); the flag set each frame is place_action_flags 0x01 (No Mercy action_flags).
// - Step 0: takes its ring zone (from point_120) as dir.
// - Step 1: walks to that side's ropes (angle 0x80153C10, d-pad word 0x80153C50 by dir) and, when
//   the walk arrives, goes into state 0x77.
void state_98_leave_after_fall(WrestlerCtx *ctx) {
    ctx->self->place_action_flags |= place_action_flags::Busy;
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        s32 zone = ring_zone_of(&w->point_120);
        ctx->self->dir = (s16)zone;
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
    } else if (w->state_step == 1) {
        wrestler_turn_toward(w, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), 341, 0);
        u16 pad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)ctx->self->dir);  // the d-pad word for dir
        if ((u16)walk_step(ctx, pad, 0, ctx->opp_distance))
            wrestler_set_state_now(ctx->self, state::DropDown);  // 0x77 (No Mercy's DropDown here)
    }
}

// N64 0x8013297C: state 0xA8, an illegal man who may not stay in the ring walks to his team's
// ropes.
// No Mercy: state_A4_illegal_leave (0x8011F470). Same logic; walk_step is called with mode 0 and the
// opponent distance (No Mercy mode 2); the d-pad word is read again after the call.
// - Step 0: takes the ring zone of point_120 as dir, moved by slot (slot 2: zone 0 -> 3,
//   1 -> 2; other slots: 2 -> 1, 3 -> 0).
// - Step 1: walks that way (angle 0x80153C10, d-pad word 0x80153C50) and, when the walk reports that
//   direction, goes into state 0x77.
void state_A8_illegal_leave(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        s32 zone = ring_zone_of(&w->point_120);
        if (ctx->slot == 2) {
            if (zone == ring_side::Far)
                zone = ring_side::Left;
            else if (zone == ring_side::Right)
                zone = ring_side::Near;
        } else if (zone == ring_side::Near) {
            zone = ring_side::Right;
        } else if (zone == ring_side::Left) {
            zone = ring_side::Far;
        }
        ctx->self->dir = (s16)zone;
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
    } else if (w->state_step == 1) {
        wrestler_turn_toward(w, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), 341, 0);
        u32 walked = walk_step(ctx, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)ctx->self->dir), 0, ctx->opp_distance);
        if (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)ctx->self->dir) & walked)
            wrestler_set_state_now(ctx->self, state::DropDown);  // 0x77 (No Mercy's DropDown here)
    }
}

// N64 0x80132E2C: state 0x94, an illegal man who may not act goes back to his apron; as soon as he
// may act, back to standing (1). down_count is cleared.
// - In the ring (place_action_flags 0x08): toward his team's corner (angle_to_corner by corner 0 for team
//   role_flags 0x10, else 2), aimed 170 off it (the sign by team and whether point_120 is in ring zone
//   0 or 3), at walk speed; when nearest_corner(w, 0, 3) gives that corner, dir = the zone, state
//   0x77 and the weapon dropped.
// - On the apron (0x10): dir = ring_zone, state 0x77.
// - On the floor (0x20): toward a point by the floor side (ring_zone_of(pos)) and team: team 0x10
//   (200, 310) / (310, 200) for sides 0 / 1, (528, -310) / (-310, 528) for 2 / 3; the other team
//   (-528, 310) / (310, -528) for 0 / 1, (-200, -310) / (-310, -200) for 2 / 3. Within 10 (and not
//   end_flags 0x01) dir = the side and state 0x78; else walk_to_angle toward it, and when its result
//   meets the team's mask (0x80153980) dir = the team's side (0x80153978), state 0x78 and
//   scratch_flags 0x01. Otherwise on to the next test.
// - Under place_action_flags 0x40 (the aisle): beyond z 528 walk_to_angle(2048); else toward the team's angle
//   (0x80153968 beyond z 400, else 0x80153960), and when the result meets the team's mask
//   (0x80153970) dir = the team's side (0x80153978) and state 0x77.
// No Mercy: state_92_illegal_return (0x8011F8D8).
// - The team (for the tables) is slot bit 1.
// - The corner angle is angle_to_corner(w, corner), called twice (No Mercy angle_to once).
// - The step goes into step_vec (+0x27C) and the anim_pick angle is taken from it (No Mercy the
//   heading); walk_speed is (w, 0, 0) (No Mercy class 2).
// - keep_in_bounds_self's result is not used, and the corner test is nearest_corner(w, 0, 3) ==
//   corner alone (No Mercy needs the wall stop, nearest_corner and the wall's zone at +0x24).
// - dir is set to the zone before the drop, and the weapon drop is weapon_release(w) after the
//   state change (No Mercy weapon_release(w, 0)).
// - On the apron dir = ring_zone before the drop.
// - On the floor the side comes from ring_zone_of(&pos) (No Mercy ring_zone), the points are
//   200 / 528 (No Mercy 180 / 530), there is no path (zone_info), the climb sets dir to the side,
//   walk_to_angle's result is masked by a per-team word and leads to a climb (0x78) with dir from a
//   table and scratch_flags 0x01 (No Mercy: a wall stop on a raised place drops down).
// - The aisle (0x40) branch is new.
// - States 1 / 0x77 / 0x78 (No Mercy Standing / DropDown / ClimbOnto).
void state_94_illegal_return(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    s32 team = ((u16)w->slot >> 1) & 1;  // slots 2 and 3: 1
    if (wrestler_may_act(w)) {
        wrestler_set_state_now(w, state::Standing);  // standing
        return;
    }
    u16 place_flags = w->place_action_flags;
    w->down_count = 0;
    if (place_flags & place_action_flags::InRing) {
        // in the ring
        s32 zone = ring_zone_of(&w->point_120);
        s32 corner;
        s32 off;
        if (w->role_flags & role_flags::TeamA) {
            corner = ring_corner::FarRight;
            off = (zone == ring_side::Far || zone == ring_side::Left) ? -170 : 170;
        } else {
            corner = ring_corner::NearLeft;
            off = (zone == ring_side::Far || zone == ring_side::Left) ? 170 : -170;
        }
        s32 heading = angle_add(angle_to_corner(w, corner), off);  // the angle from point_120 to the corner
        f32 speed = walk_speed(w, 0, 0);
        vec_from_angle(heading, speed, &w->step_vec);
        s32 dir_angle = vec_xz_angle(w->step_vec.x, w->step_vec.z);
        wrestler_translate(w, &w->step_vec);
        wrestler_set_anim(w, anim_pick(ctx, 0, dir_angle), 3);
        wrestler_turn_toward(w, angle_to_corner(w, corner), 341, 0);
        wrestler_slide_b(w, 2.0f);
        keep_in_bounds_self(w, 1.0f, 0, 2);  // result not used
        if (nearest_corner(w, nullptr, 3) != corner)  // the corner reached (No Mercy nearest_corner)
            return;
        w->dir = (s16)zone;
        wrestler_set_state_now(w, state::DropDown);  // 0x77 (No Mercy's DropDown here)
        weapon_release(w);  // drops the weapon
        return;
    }
    if (place_flags & place_action_flags::OnApron) {
        // on the apron
        w->dir = (s16)(u16)w->ring_zone;
        wrestler_set_state_now(w, state::DropDown);  // 0x77
        return;
    }
    if (place_flags & place_action_flags::OnFloor) {
        // on the floor
        s32 side = ring_zone_of(&w->pos);
        Vec3 target;
        target.y = 0.0f;  // ? not set by the original; line_xz reads x and z only
        if (w->role_flags & role_flags::TeamA) {
            switch (side) {
            case ring_side::Far: target.x = 200.0f; target.z = 310.0f; break;
            case ring_side::Right: target.x = 310.0f; target.z = 200.0f; break;
            case ring_side::Near: target.x = 528.0f; target.z = -310.0f; break;
            case ring_side::Left: target.x = -310.0f; target.z = 528.0f; break;
            default:
                // ? the original goes on with an unset stack point
                VP_UNDECOMPILED("state_94_illegal_return: a floor side outside 0-3");
            }
        } else {
            switch (side) {
            case ring_side::Far: target.x = -528.0f; target.z = 310.0f; break;
            case ring_side::Right: target.x = 310.0f; target.z = -528.0f; break;
            case ring_side::Near: target.x = -200.0f; target.z = -310.0f; break;
            case ring_side::Left: target.x = -310.0f; target.z = -200.0f; break;
            default:
                // ? the original goes on with an unset stack point
                VP_UNDECOMPILED("state_94_illegal_return: a floor side outside 0-3");
            }
        }
        struct { f32 dx, dist, dz; s32 angle; } seg;
        line_xz(&w->point_120, &target, &seg);
        if (!(w->end_flags & end_flags::Out) && (f64)seg.dist < 10.0) {
            w->dir = (s16)side;
            wrestler_set_state_now(w, state::ClimbOnto);  // 0x78 (No Mercy's ClimbOnto here)
            return;
        }
        s32 walked = walk_to_angle(ctx, seg.angle);
        if ((u32)walked & mem_u32(0x80153980 + 4u * (u32)team)) {
            w->dir = (s16)mem_u32(0x80153978 + 4u * (u32)team);
            wrestler_set_state_now(w, state::ClimbOnto);  // 0x78
            w->scratch_flags |= 1;
            return;
        }
    }
    if (!(w->place_action_flags & place_action_flags::RaisedPlace))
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
    s32 walked = walk_to_angle(ctx, angle);
    if (!((u32)walked & mem_u32(0x80153970 + 4u * (u32)team)))
        return;
    w->dir = (s16)mem_u32(0x80153978 + 4u * (u32)team);
    wrestler_set_state_now(w, state::DropDown);  // 0x77
}

// N64 0x80145840: places a wrestler for a scripted paired animation against another, by its state.
// No Mercy: pair_scripted_place (0x80134420).
// - One switch on the state with a shared tail instead of the if chain.
// - No Mercy's wall placements (place_from_zone / place_from_zone_pair), the corner-steps climb,
//   the head slam at a corner and the shove / object / pickup / crowd / cage-climb / drag cases are
//   gone, and the wall states here slide to fixed coordinates by dir.
// - step_vec.y is left alone (No Mercy zeroes it).
// - A state with no case runs the tail on the caller's registers (No Mercy returns).
// - Each state picks a slide (a point `off` from `base` turned by `along`, or a fixed target), the
//   frames it takes and the facing to turn to.
// - Then one shared tail snaps pos to the pelvis, sets step_vec (x / z) = (target - pos) / frames,
//   count_timer = frames and turn_step = the turn / frames.
// - Tables: corner points 0x80153BF0 (x, z by dir), side angles 0x80153C10 / 0x80153C20, corner
//   angles 0x80153C30 / 0x80153C40 (No Mercy 0x8014D1D8 / 0x8014D1E8 / 0x8014D1F8 / 0x8014D208).
void pair_scripted_place(Wrestler *w, Wrestler *other, u16 dpad) {
    // The three stack vectors: y is never written or read (point_at_offset and step_xz_over_frames use x / z).
    // ? Where a case below leaves an x / z unwritten the original uses stack garbage; 0 here.
    Vec3 base = {0.0f, 0.0f, 0.0f};
    Vec3 off = {0.0f, 0.0f, 0.0f};
    Vec3 target = {0.0f, 0.0f, 0.0f};
    s32 along = 0;     // s4: the angle the offset is turned by
    s32 face = 0;      // s2: the facing turned to over the slide
    s32 frames = 0;    // s3
    bool use_off = true;  // s5: target = base + off turned by along
    switch (w->state) {
    case state::TurnbucklePerch:               // 0x0A, the turnbuckle perch: 8 frames to 73.54 out of corner dir, facing 0x80153C30
    case state::AerialAttackAtDownedOpponent:  // 0x7D: the same in 7 frames
    case state::CatchFlyerAttacker:            // 0x91, catching a flyer off the corner: the same 91.92 out in 10 frames
        off.x = 0.0f;
        off.z = w->state == state::CatchFlyerAttacker ? 91.9238815f : 73.5391083f;
        base.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)w->dir);
        base.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)w->dir);
        frames = w->state == state::TurnbucklePerch ? 8 : (w->state == state::AerialAttackAtDownedOpponent ? 7 : 10);
        face = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);
        along = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);
        break;
    case state::RopesLockupPushFromRingAttacker:
    case state::RopesLockupPushFromApronAttacker: {
        // 0x11 / 0x13, across the ropes: stays put but for the d-pad's way along the side, kept
        // within 125 of its middle; anim_player[4] frames, facing as it does.
        target.x = w->point_120.x;
        frames = w->anim_player[4];
        face = w->facing;
        target.z = w->point_120.z;
        use_off = false;
        s32 side = w->dir;
        if (side == ring_side::Far || side == ring_side::Near) {
            if ((dpad & btn::DLeft) && (f64)w->point_120.x < -125.0)
                target.x = -125.0f;
            if ((dpad & btn::DRight) && 125.0 < (f64)w->point_120.x)
                target.x = 125.0f;
        } else if (side == ring_side::Right || side == ring_side::Left) {
            if ((dpad & btn::DDown) && (f64)w->point_120.z < -125.0)
                target.z = -125.0f;
            if ((dpad & btn::DUp) && 125.0 < (f64)w->point_120.z)
                target.z = 125.0f;
        }
        // dir outside 0..3: no clamp, the slide still runs.
        break;
    }
    case state::CornerTaunt:
        // 0x1C, the corner taunt: 8 frames to 73.54 out of corner dir, facing the ring centre (the move's
        // +0x1C word has 0x18) or the corner.
        off.x = 0.0f;
        off.z = 73.5391083f;
        base.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)w->dir);
        base.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)w->dir);
        along = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);
        frames = 8;
        if (mem_u32(w->move + 0x1C) & 0x18)
            face = along;
        else
            face = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);
        break;
    case state::CornerPullDownAttacker:   // 0x3D, the pull down
    case state::CornerTurnRoundAttacker:  // 0x3F, the corner turn
        // 12 frames to 40 from the other, on the side it faces (pose_flags 0x01: behind it).
        off.x = 0.0f;
        off.z = 40.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        frames = 12;
        if (other->pose_flags & pose_flags::FaceDown) {
            along = angle_add(other->facing, 2048);
            face = other->facing;
        } else {
            along = other->facing;
            face = angle_add(along, 2048);
        }
        break;
    case state::YankDownAttacker:  // 0x43, the yank down: 12 frames to 40 in front of the other, facing it
        off.x = 0.0f;
        off.z = 40.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        along = other->facing;
        frames = 12;
        face = angle_add(along, 2048);
        break;
    case state::StrikeExchangeAttacker:  // 0x5A, the strike exchange attacker: 6 frames to 130 in front of the other, facing it
        off.x = 0.0f;
        off.z = 130.0f;
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    case state::StrikeExchangeDefender: {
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
    case state::CatchWhippedRunnerDefender:  // 0x65, caught out of the run: 6 frames to 80 in front of the catcher, facing it
        off.x = 0.0f;
        off.z = 80.0f;
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    case state::StrikeCounterDefender:   // 0x6E, a strike countered: 6 frames to 100 in front of the other (from its pos)
    case state::WeaponTakeAwayAttacker:  // 0x6F: the same from its point_120
        off.x = 0.0f;
        off.z = 100.0f;
        if (w->state == state::StrikeCounterDefender) {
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
    case state::CaughtLegHolder:  // 0x72, the catch holder: 6 frames on the spot, turning to the other
        use_off = false;
        frames = 6;
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        face = angle_to(&w->point_120, &other->point_120);
        break;
    case state::CaughtLegHeld:  // 0x73, the one caught: 6 frames to 100 from the holder on the line to it, facing it
        off.x = 0.0f;
        off.z = 100.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        frames = 6;
        along = angle_to(&other->pos, &w->point_120);
        face = angle_add(along, 2048);
        break;
    case state::DropDown:
        // 0x77, getting out or down: 7 frames to 173 out on side dir (at x +-100 with place_action_flags 0x40),
        // facing 0x80153C10.
        face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 7;
        if (w->place_action_flags & place_action_flags::RaisedPlace) {
            target.x = w->dir == ring_side::Right ? 100.0f : -100.0f;
        } else {
            switch (w->dir) {
            case ring_side::Far: target.z = 173.0f; break;
            case ring_side::Right: target.x = 173.0f; break;
            case ring_side::Near: target.z = -173.0f; break;
            case ring_side::Left: target.x = -173.0f; break;
            default: break;
            }
        }
        break;
    case state::ClimbOnto:
        // 0x78: 7 frames; scratch_flags 0x01: to x -205 (dir 1) or 205, facing 0x80153C10; else facing
        // 2048 to z 285 with place_action_flags 0x40, or to 335 out on side dir facing 0x80153C20.
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 7;
        if (w->scratch_flags & 1) {
            face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
            target.x = w->dir == ring_side::Right ? -205.0f : 205.0f;
        } else {
            face = 2048;
            if (w->place_action_flags & place_action_flags::RaisedPlace) {
                target.z = 285.0f;
            } else {
                face = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir);
                switch (w->dir) {
                case ring_side::Far: target.z = 335.0f; break;
                case ring_side::Right: target.x = 335.0f; break;
                case ring_side::Near: target.z = -335.0f; break;
                case ring_side::Left: target.x = -335.0f; break;
                default: break;
                }
            }
        }
        break;
    case state::KnockedOverTopRope:
        // 0x79, over the ropes: 6 frames to 174 out on side dir (z 286 with place_action_flags 0x40), facing
        // 0x80153C10 with hit_flags 0x800000, else 0x80153C20.
        use_off = false;
        frames = 6;
        if (w->hit_flags & hit_flags::FromBehind)
            face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        else
            face = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        if (w->place_action_flags & place_action_flags::RaisedPlace) {
            target.z = 286.0f;
        } else {
            switch (w->dir) {
            case ring_side::Far: target.z = 174.0f; break;
            case ring_side::Right: target.x = 174.0f; break;
            case ring_side::Near: target.z = -174.0f; break;
            case ring_side::Left: target.x = -174.0f; break;
            default: break;
            }
        }
        break;
    case state::RopeTaunt:  // 0x7B, the rope taunt: 7 frames to 183 out on side dir, facing 0x80153C10
        face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 7;
        switch (w->dir) {
        case ring_side::Far: target.z = 183.0f; break;
        case ring_side::Right: target.x = 183.0f; break;
        case ring_side::Near: target.z = -183.0f; break;
        case ring_side::Left: target.x = -183.0f; break;
        default: break;
        }
        break;
    case state::RopesAerial:
        // 0x7C, the aerial off the ropes: 7 frames to 180 out on side dir facing 0x80153C10; with place_action_flags
        // 0x40 to z 280 facing 2048.
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 7;
        if (w->place_action_flags & place_action_flags::RaisedPlace) {
            face = 2048;
            target.z = 280.0f;
        } else {
            face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
            switch (w->dir) {
            case ring_side::Far: target.z = 180.0f; break;
            case ring_side::Right: target.x = 180.0f; break;
            case ring_side::Near: target.z = -180.0f; break;
            case ring_side::Left: target.x = -180.0f; break;
            default: break;
            }
        }
        break;
    case state::ApronToRingMove:
        // 0x80: 6 frames; with place_action_flags 0x50 to 265 out on side ring_zone (from pos) facing
        // 0x80153C20, else to (pos.x, 195) facing 0.
        use_off = false;
        frames = 6;
        if (w->place_action_flags & (place_action_flags::OnApron | place_action_flags::RaisedPlace)) {
            face = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone);
            target.x = w->pos.x;
            target.z = w->pos.z;
            switch (w->ring_zone) {
            case ring_side::Far: target.z = 265.0f; break;
            case ring_side::Right: target.x = 265.0f; break;
            case ring_side::Near: target.z = -265.0f; break;
            case ring_side::Left: target.x = -265.0f; break;
            default: break;
            }
        } else {
            target.x = w->pos.x;
            target.z = 195.0f;
            face = 0;
        }
        break;
    case state::RearHoldAttacker:
        // 0x88, the rear hold: 6 frames; scratch_flags 0x10 to (own x, 266.5) facing 0x80153C20 by its
        // ring_zone, else to (the other's x, 193.5) facing 0x80153C10 by the other's ring_zone.
        use_off = false;
        if (w->scratch_flags & 0x10) {
            target.x = w->point_120.x;
            target.z = 266.5f;
            face = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone);
        } else {
            target.x = other->point_120.x;
            target.z = 193.5f;
            face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)other->ring_zone);
        }
        frames = 6;
        break;
    case state::RearHoldDefender: {
        // 0x89, lifted from behind: 6 frames; by the lifter's scratch_flags: 0x10 to (its pos.x, 193.5)
        // facing 0x80153C20 by its ring_zone, 0x08 to (own x, 266.5) facing 0x80153C10 by own
        // ring_zone, else 73 in front of it, facing as it does.
        u16 lifter_counter = other->scratch_flags;
        frames = 6;
        if (lifter_counter & 0x10) {
            target.x = other->pos.x;
            target.z = 193.5f;
            face = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)other->ring_zone);
            use_off = false;
        } else if (lifter_counter & 8) {
            target.x = w->point_120.x;
            target.z = 266.5f;
            face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->ring_zone);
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
    case state::CatchFlyerDefender: {
        // 0x92, caught off a corner: 6 frames to just outside (229.15, the catcher's grapple_flags 0x80,
        // facing 0x80153C30) or inside (230.85, facing 0x80153C40) corner dir.
        use_off = false;
        frames = 6;
        f32 coord;
        if (other->grapple_flags & grapple_flags::Rear) {
            face = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);
            coord = 229.149994f;
        } else {
            face = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);
            coord = 230.850006f;
        }
        switch (w->dir) {
        case ring_corner::FarRight: target.x = coord; target.z = coord; break;
        case ring_corner::NearRight: target.x = coord; target.z = -coord; break;
        case ring_corner::NearLeft: target.x = -coord; target.z = -coord; break;
        case ring_corner::FarLeft: target.x = -coord; target.z = coord; break;
        default: break;  // ? dir outside 0..3: the original slides to stack garbage (0, 0 here)
        }
        break;
    }
    case state::CrowdWeaponGrab: {
        // 0x93: 6 frames facing 0x80153C10 by dir (without its 0x2000 bit); with dir 0x2000 or
        // scratch_flags 0x01 to x +-85 on sides 1 / 3 only, else to 473 out on side dir.
        s16 side = (s16)((u16)w->dir & 0xDFFF);
        face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)side);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 6;
        if (((u16)w->dir & 0x2000) || (w->scratch_flags & 1)) {
            if (side == ring_side::Right)
                target.x = 85.0f;
            else if (side == ring_side::Left)
                target.x = -85.0f;
        } else {
            switch (side) {
            case ring_side::Far: target.z = 473.0f; break;
            case ring_side::Right: target.x = 473.0f; break;
            case ring_side::Near: target.z = -473.0f; break;
            case ring_side::Left: target.x = -473.0f; break;
            default: break;
            }
        }
        break;
    }
    case state::TagOut:
        // 0x96: 8 frames to 80 from the partner (`other`): before step 2 at its side of the apron
        // (0x80153C20 by its ring_zone, facing 0x80153C10), from step 2 at its corner (0x80153C40 by its
        // dir, facing 0x80153C30).
        frames = 8;
        off.x = 0.0f;
        off.z = 80.0f;
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        if (w->state_step < 2) {
            face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)other->ring_zone);
            along = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)other->ring_zone);
        } else {
            face = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)other->dir);
            along = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)other->dir);
        }
        break;
    case state::RunOffEdge:  // 0x9C: 6 frames to 150 out on side dir, facing 0x80153C10
        face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 6;
        switch (w->dir) {
        case ring_side::Far: target.z = 150.0f; break;
        case ring_side::Right: target.x = 150.0f; break;
        case ring_side::Near: target.z = -150.0f; break;
        case ring_side::Left: target.x = -150.0f; break;
        default: break;
        }
        break;
    case state::RunOntoRaisedPlace:  // 0x9D: 6 frames to 335 on the far side from side dir, facing 0x80153C10
        face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_off = false;
        frames = 6;
        switch (w->dir) {
        case ring_side::Far: target.z = -335.0f; break;
        case ring_side::Right: target.x = -335.0f; break;
        case ring_side::Near: target.z = 335.0f; break;
        case ring_side::Left: target.x = 335.0f; break;
        default: break;
        }
        break;
    case state::RunningGrappleDefender: {
        // 0xA3, the running grapple defender: 6 frames, placed by the move's side byte (+0x17), move
        // 104 from farther in front; facing the other (turned with its grapple_flags 0x80).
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
        face = angle_add(other->facing, (s32)((other->grapple_flags & grapple_flags::Rear) == 0) << 11);
        along = other->facing;
        break;
    }
    case state::RaisedPlaceToApron:  // 0xAA: 14 frames to (+-170 by pose_flags 0x04, 265), facing 2048
        use_off = false;
        frames = 14;
        target.x = (w->pose_flags & pose_flags::CounterClockwise) ? 170.0f : -170.0f;
        target.z = 265.0f;
        face = 2048;
        break;
    case state::RaisedPlaceRopesGrappleAttacker:
        // 0xAF, across the ropes: 8 frames; place_action_flags 0x08 to (the other's x, 193.25) facing 0, else (own x,
        // 266.75) facing 2048
    case state::RaisedPlaceRopesGrappleDefender:  // 0xB0: the same with the other's pos.x
        use_off = false;
        frames = 8;
        if (w->place_action_flags & place_action_flags::InRing) {
            target.x = w->state == state::RaisedPlaceRopesGrappleAttacker ? other->point_120.x : other->pos.x;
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
        VP_UNDECOMPILED("pair_scripted_place: state with no case (the original uses the caller's registers)");
    }
    wrestler_move_pos_to_pelvis(w);
    if (use_off)
        point_at_offset(&base, &off, along, &target);
    step_xz_over_frames(&w->pos, &target, frames, &w->step_vec);  // step_vec x / z = (target - pos) / frames
    s32 turn = angle_diff(face, w->facing);
    // frames 0 (state 0x11 / 0x13 with anim_player[4] 0): the original traps on the divide (break 7)
    w->count_timer = (u16)frames;
    w->turn_step = VP_DIV(turn, frames);
}

// N64 0x80148EA4: the partner on the apron (0x97, from apron_partner_start): tag_reach_flags_update every
// frame.
// - Step 0: 8177 (8178 when its partner has place_action_flags 0x200), mode 2.
// - Step 1: turning toward 2048 at 341 with place_action_flags 0x40; C-up while its partner has partner_hold_flags
//   0x03 without 0x20 goes back to standing (to break it up), else move_event.
// - Step 2: 8179 (8180 when facing 1024 or more off corner angle 0x80153C40 by dir), mode 1.
// - Step 3: place_action_flags 0x80 each frame, count_timer counts up, R sets reversal_flags 0x02, and at the end it
//   perches on the corner (7387, state 0x0A at step 3).
// No Mercy: state_95_apron_partner (0x80138588).
// - Step 0 tests the partner's place_action_flags 0x200 (No Mercy action_flags 0x08).
// - Step 1 adds the turn toward 2048 with place_action_flags 0x40 and tests partner_hold_flags 0x03 / 0x20 (No
//   Mercy 0xC0 / 0x400).
// - Step 3 sets place_action_flags 0x80 (No Mercy location 0x800).
// - Animations 8177-8180 / 7387 (No Mercy 12919-12922 / 12092); the perch is state 10.
void state_97_apron_partner(WrestlerCtx *ctx) {
    tag_reach_flags_update(ctx->self);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        // the original does not check the partner slot
        if ((u32)w->partner >= 4)
            VP_UNDECOMPILED("state_97_apron_partner: partner slot out of range");
        wrestler_set_anim(w, (g_wrestlers[w->partner].place_action_flags & place_action_flags::Down) ? 8178 : 8177, 2);
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        return;
    }
    case 1:
        if (w->place_action_flags & place_action_flags::RaisedPlace)
            wrestler_turn_toward(w, 2048, 341, 0);
        if (ctx->pressed & btn::CUp) {
            Wrestler *self = ctx->self;
            if ((self->partner_hold_flags & hold_flags::InHold) && !(self->partner_hold_flags & hold_flags::NoPartnerSave)) {
                wrestler_set_state_now(self, state::Standing);  // standing
                return;
            }
        }
        move_event(ctx, 0);
        return;
    case 2: {
        s32 off_corner = abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir), w->facing));
        wrestler_set_anim(ctx->self, (off_corner < 1024) ? 8179 : 8180, 1);
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        return;
    }
    case 3:
        w->place_action_flags |= place_action_flags::AtCornerPost;
        ctx->self->count_timer = (u16)(ctx->self->count_timer + 1);
        if (ctx->pressed & btn::R)
            ctx->self->reversal_flags |= reversal_flags::MoveReversal;
        if (ctx->self->anim_frames_left <= 0) {
            wrestler_set_anim(ctx->self, 7387, 1);
            wrestler_set_state_now(ctx->self, state::TurnbucklePerch);  // 0x0A, the corner perch
            ctx->self->state_step = 3;
        }
        return;
    default:
        return;
    }
}

// N64 0x80148DB8: the two wrestlers' point_120 within 100 of each other (the tag's reach): 1 when
// line_xz's distance is below 100.0.
// No Mercy: dist_between (0x801384A0). The reach is 100.0 (No Mercy 130.0); the distance comes from
// line_xz with a null third argument (No Mercy's dist_to takes two).
s32 dist_between(Wrestler *a, Wrestler *b) {
    return (f64)line_xz(&a->point_120, &b->point_120, nullptr) < 100.0 ? 1 : 0;  // a2 = 0
}

// N64 0x80148E00: the tag: the legal man (w's role_flags 0x08) goes to 0x96 (tagging out), the other
// to 0x95 (taking the tag); both place_action_flags 0x01, partner's update_flags 0x02; `corner` starts both at step 2.
// No Mercy: tag_exchange (0x801384E4). No difference found beyond the numbers: legal man role_flags
// 0x08 (No Mercy 0x10), the 0x01 bit is in place_action_flags (No Mercy action_flags), states 150 / 149.
void tag_exchange(Wrestler *w, Wrestler *partner, s32 corner) {
    wrestler_set_state(w, (w->role_flags & role_flags::Legal) ? state::TagOut : state::TagReceived);  // 0x96 : 0x95
    w->place_action_flags |= place_action_flags::Busy;
    wrestler_set_state(partner, (w->role_flags & role_flags::Legal) ? state::TagReceived : state::TagOut);  // tested on w again, as the original
    partner->place_action_flags |= place_action_flags::Busy;
    partner->update_flags |= update_flags::Updated;
    if (corner) {
        w->state_step = 2;
        partner->state_step = 2;
    }
}

// N64 0x8014967C: a wrestler about to climb in (input_c_up) re-targets by his partner's move: the partner's opponent's
// partner when the partner is the attacker (states 71, 75, 77, 136, 138), the partner's opponent
// when he is the defender (72, 76, 78, 137, 139). Nothing for a wrestler who is his own partner.
// No Mercy: partner_in_move (0x80138D40). No difference found beyond the state numbers (No Mercy
// 0x44 / 0x48 / 0x4A / 0x7F / 0x81 and 0x45 / 0x49 / 0x4B / 0x80 / 0x82).
void partner_in_move(Wrestler *w) {
    if ((s32)w->slot == w->partner)
        return;
    // the original does not check the partner slot
    if ((u32)w->partner >= 4)
        VP_UNDECOMPILED("partner_in_move: partner slot out of range");
    const Wrestler *partner = &g_wrestlers[w->partner];
    s16 offset = (s16)((u16)partner->state - state::PinAttacker);  // lhu, -71, sign-extended; then an unsigned < 69 (jump table 0x80157F00)
    if ((u32)(s32)offset >= 69)
        return;
    switch (offset) {
    case state::PinAttacker - 71:           // 71 0x47
    case state::GroundHoldAttacker - 71:    // 75 0x4B
    case state::PinFromMoveAttacker - 71:   // 77 0x4D
    case state::RearHoldAttacker - 71:      // 136 0x88
    case state::CarryAttacker - 71:         // 138 0x8A
    {
        s32 opp_slot = partner->opponent;
        // the original does not check the partner's opponent slot
        if ((u32)opp_slot >= 4)
            VP_UNDECOMPILED("partner_in_move: partner's opponent slot out of range");
        w->opponent = g_wrestlers[opp_slot].partner;
        return;
    }
    case state::PinDefender - 71:           // 72 0x48
    case state::GroundHoldDefender - 71:    // 76 0x4C
    case state::PinFromMoveDefender - 71:   // 78 0x4E
    case state::RearHoldDefender - 71:      // 137 0x89
    case state::CarryDefender - 71:         // 139 0x8B
        w->opponent = partner->opponent;
        return;
    default:
        return;
    }
}
}  // namespace vpw2
