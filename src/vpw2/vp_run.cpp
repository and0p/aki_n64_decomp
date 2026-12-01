// vp_run.cpp: see README.md. Ported by difference from src/nomercy/nm_run.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F597C: state 0x33: after an animation, step 0 plays the idle for the end pose
// (anim_player[7]), step 1 picks the next state from it. Poses 0 / 1: weapon (+0x70 bit 0) anim_pick
// 1, on the apron (flags5c 0x10) settle_zone and 6808, else 7826; step 1 with +0x58 0x200 plays 7871
// into 0x53 step 5, else standing. Pose 2: 7570 into 0x52 / 0x51 step 2. Pose 3: 0x36 at once. Pose 4:
// on the apron settle_zone and 7865 into 0x35, else 7826. Pose 9: 7387 into 0x0A step 3. Pose 12:
// the opponent's flags8c 0x200, anim_pick 5, into 0xA9. Poses 20-47: the 0x801542D8 table into 0x52 /
// 0x51. Anything else 7826 into standing.
// No Mercy: state_30_settle (0x800E7CA0). No ladder check at the start (No Mercy goes to the ladder
// states with location 8); poses 13 and 49 are not in the standing group (they take the default, 7826
// and standing); no cage (location 0x400) branch, so the animation mode is only 0 / 1 (No Mercy 0 / 9
// / 1); the standing fallback is the one animation 7826 where No Mercy picks by pose 1 or not (12519 /
// 12745), in pose 0 / 1 off the apron, pose 4 off the apron and out-of-range poses alike.
void state_33_settle(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->flags5c |= 1;
    if (w->state_step == 0) {
        u8 pose = w->anim_player[7];  // the pose class the animation ends in (No Mercy's AP_END_POSE)
        w->end_pose = pose;
        s32 anim;
        s8 sp = (s8)pose;
        switch ((u32)(s32)sp < 13 ? sp : -1) {
        case 0: case 1:
            if (w->flags_ef & 1) {  // holding a weapon (No Mercy's flags_ef 0x01)
                anim = anim_pick(ctx, 1, 0);
            } else if (w->flags5c & 0x10) {  // on the apron
                settle_zone(w);
                anim = 6808;
            } else {
                anim = 7826;
            }
            break;
        case 2:
            anim = 7570;
            break;
        case 3:
            wrestler_set_state_now(w, 54);  // 0x36 (No Mercy's OffBalance here)
            return;
        case 4:
            if (w->flags5c & 0x10) {
                settle_zone(w);
                anim = 7865;
            } else {
                anim = 7826;
            }
            break;
        case 9:
            anim = 7387;
            break;
        case 12:
            ctx->rec_a->flags8c |= 0x200;
            anim = anim_pick(ctx, 5, 0);
            break;
        default: {
            u8 p = w->end_pose;
            if ((u32)(p - 20) < 28) {
                if (p & 1)
                    w->flags8a |= 1;
                else
                    w->flags8a &= 0xFFFE;
                anim = mem_s16(0x801542D8 + 2 * (s32)(s8)w->end_pose);  // the get-up / crouch idles by pose
            } else {
                anim = 7826;
            }
            break;
        }
        }
        wrestler_set_anim(w, anim, (w->flags5c & 0x10) == 0);
        w->state_step++;
        return;
    }
    if (w->state_step != 1)
        return;
    s8 sp = (s8)w->end_pose;
    switch ((u32)(s32)sp < 13 ? sp : -1) {
    case 0: case 1:
        // ? +0x58 (types.h: state_counter) is tested as a flag word: bit 0x200 is set by state 0x03's
        // dodge on the striker, the place of No Mercy's flags8e 0x40.
        if (w->state_counter & 0x200) {
            wrestler_set_anim(ctx->self, 7871, 3);
            wrestler_set_state_now(w, 83);  // 0x53 (No Mercy's GrappleAttempt here)
            w->state_step = 5;
        } else {
            wrestler_set_state_now(w, 1);  // standing
        }
        break;
    case 2:
        if (w->flags8a & 0x10) {
            wrestler_set_state_now(w, 82);  // 0x52 (No Mercy's GetUp here)
            w->count_timer = 60;
        } else {
            wrestler_set_state_now(w, 81);  // 0x51 (No Mercy's CrouchAfterGetUp here)
        }
        w->state_step = 2;
        break;
    case 3:
        wrestler_set_state_now(w, 54);  // 0x36 (No Mercy's OffBalance here)
        break;
    case 4:
        wrestler_set_state_now(w, 53);  // 0x35 (No Mercy's Dazed here)
        break;
    case 9:
        wrestler_set_state_now(w, 10);  // 0x0A (No Mercy's TurnbucklePerch here)
        w->state_step = 3;
        w->count_timer = 0;
        w->aux_timer = 0;
        break;
    case 12:
        wrestler_set_state_now(w, 169);  // 0xA9 (No Mercy's RunToSidePoint here)
        break;
    default:
        if ((u32)(w->end_pose - 20) < 28)
            wrestler_set_state_now(w, (w->flags8a & 0x10) ? 82 : 81);
        else
            wrestler_set_state_now(w, 1);  // standing
        break;
    }
    w->flags8a &= 0xFFEF;
}

// N64 0x800F88BC: state 0xA0, leapfrog over a downed wrestler ahead (runner_slot): kept in bounds
// every frame first; step 0 plays 7191, adds the jump's length (anim_player[4]) to the downed one's
// escape unless its +0x58 bit 0x02, faces turn_step; then (steps 0 and 1) the pushed move, sliding 4,
// or 8 from frame 14 when pushed into someone with flags5c 0x200, and the events.
// No Mercy: state_9E_leapfrog (0x800EAD70). keep_in_bounds_self runs at the start of the frame, not
// the end, and only that for steps past 1; the pushed result is not checked against 4 before indexing
// the wrestlers.
void state_A0_leapfrog(WrestlerCtx *ctx) {
    keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 7191, 3);
        Wrestler *r = &g_wrestlers[w->runner_slot];
        if (!(r->state_counter & 2))
            r->escape = (s16)(r->escape + w->anim_player[4]);  // + the frame count
        w->facing = w->turn_step;
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        s32 t = wrestler_translate_pushed(w, nullptr, -1);
        if (t != -1) {
            // ? the asm indexes the wrestlers with t unchecked (No Mercy tests t < 4)
            if (t < 0 || t >= 4)
                VP_UNPORTED("state_A0_leapfrog: pushed into a slot past the four wrestlers");
            if (!(g_wrestlers[t].flags5c & 0x200))
                wrestler_slide(w, 4.0f);
            else if (!(w->anim_frame < 14))
                wrestler_slide(w, 8.0f);
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x800F8A20: state 0xA1, a runner jumping over a downed wrestler in its path (7192; runner_slot
// is the one down, its escape gets the jump's length as 0xA0); flags5c 0x800, kept in bounds first. At
// the end with C-down held the run on (anim_pick 5, state 0x03 step 2), else anim_pick 6; step 2
// slides 12, is kept in bounds again, and runs the events.
// No Mercy: state_9F_run_dodge (0x800EAEDC). keep_in_bounds_self runs at the start of every frame (No
// Mercy: at the end), and step 2 calls it a second time after the slide; the pushed result is not
// checked against 4 before indexing the wrestlers (No Mercy slides when t >= 4).
void state_A1_run_dodge(WrestlerCtx *ctx) {
    ctx->self->flags5c |= 0x800;
    keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    Wrestler *w = ctx->self;
    if (w->state_step == 1) {
        s32 t = wrestler_translate_pushed(w, nullptr, -1);
        if (t != -1) {
            // ? the asm indexes the wrestlers with t unchecked (No Mercy slides when t >= 4)
            if (t < 0 || t >= 4)
                VP_UNPORTED("state_A1_run_dodge: pushed into a slot past the four wrestlers");
            if (!(g_wrestlers[t].flags5c & 0x200))
                wrestler_slide(w, 4.0f);
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (ctx->buttons & 4) {  // C-down held
            wrestler_set_anim(w, anim_pick(ctx, 5, 0), 3);
            wrestler_set_state_now(w, 3);  // run
            w->state_step = 2;
            w->flags_f0 &= 0xFD;
            return;
        }
        wrestler_set_anim(w, anim_pick(ctx, 6, 0), 1);
        w->state_step++;
    } else if (w->state_step < 2) {
        if (w->state_step != 0)
            return;
        wrestler_set_anim(w, 7192, 3);
        Wrestler *r = &g_wrestlers[w->runner_slot];
        if (!(r->state_counter & 2))
            r->escape = (s16)(r->escape + w->anim_player[4]);  // + the frame count
        w->state_step++;
    } else if (w->state_step == 2) {
        wrestler_slide(w, 12.0f);
        keep_in_bounds_self(w, 1.0f, 0, 2);
        move_event(ctx, 0);
    }
}

// N64 0x80121764: slumped in a corner after being run into it (ids +1 when flags8a bit 0): turns to
// the corner's facing in 7250, then 7252 and generic move 13 hit once it ends; slumped in 7256, held by
// the escape count (frame_flags 0x05) until recover_tick lets it stand in 7258 (mode 0); once
// eliminated (0x80175791 0x40, end_flags 4) it plays 7258 at once in mode 2. flags86 0x40 with flags8a
// bit 0 clear instead plays 7260 and slides out at 4.0 in step 6.
// No Mercy: state_18_corner_slump (0x8010E9E8). The step-1 hit is one call, func_801256C4(w, rec_a, w)
// (No Mercy: hit_move_copy(w, w) then apply_damage(rec_a, w)), and wrestler_set_step gets -1 (next
// step) where No Mercy passes 2; the escape time is func_80125B08(w, 0, 2) (No Mercy escape_time).
void state_18_corner_slump(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 angle = corner_place(w, w->dir, 0);
        wrestler_set_anim(w, (w->flags8a & 1) | 0x1C52, 2);  // 7250 / 7251
        if (!wrestler_turn_toward(w, angle, 341, 0))
            return;
        if ((w->flags8a & 1) || !(w->flags86 & 0x40)) {
            wrestler_set_anim(w, (w->flags8a & 1) | 0x1C54, 2);  // 7252 / 7253
            w->state_step++;
        } else {
            wrestler_set_anim(w, 7260, 2);
            w->state_step = 6;
        }
        return;
    }
    case 1:
        w->frame_flags |= 1;
        if (w->anim_frames_left <= 0) {
            wrestler_set_generic_move(w, 13);
            func_801256C4(w, ctx->rec_a, w);  // the hit (No Mercy: hit_move_copy + apply_damage)
            wrestler_set_step(w, -1);  // the next step
        }
        return;
    case 2:
        w->escape = (s16)func_80125B08(w, nullptr, 2);  // the escape time (No Mercy's escape_time)
        w->fall_chance = 0;
        mash_count(w, 0, 0);
        w->state_step++;
        [[fallthrough]];
    case 3:
        corner_place(w, w->dir, 1);
        wrestler_set_anim(w, (w->flags8a & 1) | 0x1C58, 0);  // 7256 / 7257
        w->fall_chance++;
        w->state_step++;
        [[fallthrough]];
    case 4:
        w->frame_flags |= 5;
        if ((mem_u8(0x80175791) & 0x40) && (w->end_flags & 4)) {  // eliminated (No Mercy's g_match_flags[1])
            wrestler_set_anim(w, (w->flags8a & 1) | 0x1C5A, 2);  // 7258 / 7259
            w->state_step++;
        } else if (recover_tick(w, ctx->pressed)) {
            if (ctx->in_byte) {
                w->escape = 0;
            } else {
                wrestler_set_anim(w, (w->flags8a & 1) | 0x1C5A, 0);
                w->state_step++;
            }
        }
        return;
    case 5:
        w->frame_flags |= 3;
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    case 6:
        w->flags8c |= 0x40;
        wrestler_slide(w, 4.0f);
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x80121A04: placed at corner `dir`, a running turn to a stop (7255) toward the corner's facing
// (0x80153C30 by dir, 341 a frame); turned, the events 0x46.
// No Mercy: state_19_run_stop_turn (0x8010EC90). No difference found.
void state_19_run_stop_turn(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        corner_place(w, w->dir, 0);
        wrestler_set_anim(w, 7255, 0);
        if (wrestler_turn_toward(w, mem_s32(0x80153C30 + 4 * (s32)w->dir), 341, 0))
            w->state_step++;
    } else if (w->state_step == 1) {
        move_event(ctx, 70);
    }
}

// N64 0x80121C50: at corner `dir`: pos x / z from 0x80153540 (flags8a bit 0) or 0x80153520 (x, z
// pairs); with `set_facing` also the corner's facing (0x80153C30 / 0x80153C40), which it returns
// either way.
// No Mercy: corner_place (0x8010EEE8). The corner tables hold x and z only (8 bytes a corner): pos.y
// is not written, where No Mercy copies a whole x / y / z point (12 bytes a corner).
s32 corner_place(Wrestler *w, s32 dir, s32 set_facing) {
    s32 angle;
    if (w->flags8a & 1) {
        w->pos.x = mem_f32(0x80153540 + 8 * dir);
        w->pos.z = mem_f32(0x80153544 + 8 * dir);
        angle = mem_s32(0x80153C30 + 4 * dir);
    } else {
        w->pos.x = mem_f32(0x80153520 + 8 * dir);
        w->pos.z = mem_f32(0x80153524 + 8 * dir);
        angle = mem_s32(0x80153C40 + 4 * dir);
    }
    if (set_facing)
        w->facing = angle;
    return angle;
}

// N64 0x80121CE0: state 0x03, the run. Steps: 0 start, 1 the start-up turn, 2 running, 3 the turn
// after a new direction, 4 / 5 the L dodge to its left out of the run (6906, running dodge to left), 6
// its finish (6907).
// No Mercy: state_03_run (0x8010EFB0). Step 2 keeps the current animation in mode 1 when it is 6899 /
// 6900 with flags5c 0x40 (No Mercy always anim_pick 5); with flags86 8 the facing is
// func_80142F20(w, dir) (No Mercy: angle_to from point_120 to the corner point), and walk_speed takes
// (w, 0, 2); No Mercy's object_underfoot block (flags8e 1 / frame 1) is not here; after run_inputs the
// weapon is dropped with func_801509CC(w) unless the state is now 8 (No Mercy: weapon_release(w, 0)
// unless the weapon strike, or the two ground states while holding a weapon); run_inputs is also
// passed the ctx word at +0x30. The dodge test
// reads the distance and facing to the opponent from the ctx (+0x30, +0x38), and marks the striker
// with +0x58 0x200 (No Mercy: flags8e 0x40). Step 0 on failure checks anims 6843 / 6808.
void state_03_run(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->flags5c |= 0x800;
    illegal_man_check(w);
    switch (w->state_step) {
    case 0: {
        u32 run_dir = 0x8015DA80 + 4 * ctx->slot;  // the run direction by slot (No Mercy's A_RUN_DIR)
        s32 dir = mem_s32(run_dir);
        s32 ok = run_start(ctx, &dir);  // run_start gets the global's address; written back here
        mem_w32(run_dir, (u32)dir);
        if (!ok) {
            // The run did not start: on the apron, unless already in 6843 / 6808, 6808 (mode 2); then
            // standing.
            if ((w->flags5c & 0x10) && w->anim_id != 6843 && w->anim_id != 6808)
                wrestler_set_anim(w, 6808, 2);
            wrestler_set_state(w, 1);  // standing
            w->flags5c &= 0xFFFE;
            w->flags8a |= 0x100;
            return;
        }
        w->run_counter = -1;
        if (w->flags86 & 0x2000) {
            wrestler_set_state_now(w, 4);  // rope rebound
            w->state_step = 5;
            return;
        }
        s32 mode = (w->flags5c & 0x10) ? 2 : 3;
        w->run_dir_copy = mem_s32(0x8015DA80 + 4 * ctx->slot);
        wrestler_set_anim(w, anim_pick(ctx, 4, 0), mode);
        s32 turn = func_8013F67C(mem_s32(0x8015DA80 + 4 * ctx->slot), w->facing);  // angle_diff
        s32 n = w->anim_frames_left;
        if (n == 0)
            VP_UNPORTED("state_03_run: a start-up animation of no frames (division by zero)");
        if (n == -1 && turn == (s32)0x80000000)
            VP_UNPORTED("state_03_run: division overflow trap");
        turn = turn / n;
        w->state_step++;
        w->turn_step = turn;
    }
        [[fallthrough]];  // into the start-up
    case 1:
        w->flags86 |= 0x8000;
        if (w->anim_frames_left > 0) {
            if (w->flags5c & 0x68)
                w->facing = angle_add(w->facing, w->turn_step);
            if (run_step(ctx, 0))
                return;
            if (func_8012396C(ctx, mem_s32(0x8015DA80 + 4 * ctx->slot)))  // No Mercy's run_exit_check
                w->turn_step = mem_s32(0x8015DA80 + 4 * ctx->slot);
            return;
        }
        w->facing = mem_s32(0x8015DA80 + 4 * ctx->slot);
        if (w->flags5c & 0x10) {
            wrestler_set_anim(w, anim_pick(ctx, 5, 0), 0);
            wrestler_translate(w, &w->step_vec);
            keep_in_bounds_self(w, 1.0f, 0, 2);
        } else {
            w->flags88 |= 1;
        }
        w->state_step++;
        return;
    case 2: {
        if (stand_flags_update(w)) {
            w->state_step++;
            return;
        }
        u16 f = w->flags5c;
        if (f & 0x10)
            wrestler_set_anim(w, anim_pick(ctx, 5, 0), 0);
        else if ((f & 0x40) && (u32)((u16)w->anim_id - 6899) < 2)
            wrestler_set_anim(w, w->anim_id, 1);  // already in 6899 / 6900: kept
        else
            wrestler_set_anim(w, anim_pick(ctx, 5, 0), 1);
        if (w->flags86 & 8) {
            w->facing = func_80142F20(w, w->dir);  // the angle from point_120 to the corner by dir
            f32 speed = walk_speed(w, 0, 2);
            vec_from_angle(w->facing, speed, &w->step_vec);
        }
        if (run_step(ctx, 1))
            return;
        if (func_8012396C(ctx, w->facing)) {
            w->turn_step = w->facing;
            return;
        }
        // ? run_inputs gets the ctx word at +0x30 (the distance to the opponent, an f32) in a1; its
        // code does not appear to read a1.
        if (run_inputs(ctx, ctx->opp_distance) && w->state != 8)
            func_801509CC(w);  // drops the weapon (sets +0x70 off; No Mercy's weapon_release)
        if (w->flags_f0 & 2)
            w->state_step++;
        return;
    }
    case 3:
        wrestler_set_anim(w, anim_pick(ctx, 6, 0), (w->flags5c & 0x10) == 0);
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 2);
        if (run_attack_input(ctx))
            return;
        move_event(ctx, 0);
        return;
    case 4:
        wrestler_set_anim(w, 6906, 3);  // running dodge to left
        w->state_step++;
        [[fallthrough]];  // into the side-step
    case 5: {
        // The L dodge carried on by the run's step and the slide. Past the active window's start
        // (anim_player[14]) a strike coming at it from the opponent (states 0x07, 0x08, 0x22 from step
        // 2, 0x23-0x27) in its hit window (anim_player[8]..[9]), within 120, from the front (facings 683+
        // apart) and to the side (the facing to the opponent -1535..-228 off) is dodged (the opponent's
        // +0x58 0x200). At frame 11 with L not held the finish (6907, step 6); at the end back to
        // running (step 2).
        wrestler_translate(w, &w->step_vec);
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 34);
        if (!(w->anim_frame < w->anim_player[14])) {
            Wrestler *o = ctx->rec_a;
            if ((w->flags5c & o->flags5c & 0x68) && o->opponent == w->slot) {
                bool strike = false;
                switch (o->state) {
                case 0x22: strike = o->state_step >= 2; break;
                case 7: case 8: case 0x23: case 0x24: case 0x25: case 0x26: case 0x27: strike = true; break;
                default: break;
                }
                if (strike && !(o->anim_frame < o->anim_player[8]) && !(o->anim_player[9] < o->anim_frame) &&
                    (f64)ctx->opp_distance < 120.0 &&
                    !(abs_i(func_8013F67C(w->facing, o->facing)) < 683) &&
                    (u32)(func_8013F67C(w->facing, ctx->facing_to_opponent) + 1535) < 1308)
                    o->state_counter |= 0x200;
            }
        }
        if (w->anim_frame == 11 && !(ctx->buttons & 0x20)) {
            wrestler_set_anim(w, 6907, 1);
            w->state_step++;
        }
        if (w->anim_frames_left <= 0)
            w->state_step = 2;
        return;
    }
    case 6:
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 34);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80122328: state 0x04, the rope rebound. Step 0 drops any weapon (func_801509CC) and goes into
// the ropes 7105 facing 0x80153C10 by dir, step 1 off them (7106, facing 0x80153C20), step 2 the
// relaunch. With B / L / R (not A) pressed in the first 3 frames of the first rebound and
// chance_roll(3): step 3 7107, step 4 7108 ending in move_event 0x44; A instead sets flags86 0x200.
// Steps 5-7: the rebound turned round off a corner bounce, 7110, then on the bounds hit 7109.
// No Mercy: state_04_run_rebound (0x8010F624). No weapon variants of the animations: step 0 calls
// func_801509CC(w) (weapon drop) and plays the one animation 7105 (No Mercy 11959 + 2 *
// wrestler_move_anim with a weapon), and the step-1 trick test has no "no weapon" (flags_ef) term;
// steps 1 / 6 use fixed ids 7106 / 7109 (No Mercy anim_id + 1 / anim_id - 1 or - 4); in step 1 the
// facing is set before the animation; the collide check is func_80134AA0(w, 129, 2048) (No Mercy
// run_collide_check(w, 2048)); walk_speed takes (w, 0, 2) (No Mercy (w, 8)); the step-2 test reads
// +0x58 as a 32-bit word.
void state_04_run_rebound(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->runner_slot = -1;
    w->flags5c |= 0x800;
    switch (w->state_step) {
    case 0:
        func_801509CC(w);  // drops the weapon
        wrestler_set_anim(w, 7105, 1);
        w->rebound_count++;
        w->run_counter--;
        w->state_step++;
        w->facing = mem_s32(0x80153C10 + 4 * (s32)w->dir);  // No Mercy's side_angle
        [[fallthrough]];  // into the slide off the ropes
    case 1:
        func_80134AA0(w, 129, 2048);  // No Mercy's run_collide_check
        func_800F9E7C(w);  // No Mercy's rope_rebound_slide
        if (!(w->flags_e9 & 1) && (mem_u32(w->attrs + 0x30) & 0x2000) && (w->flags86 & 0x20) &&
            !(w->flags86 & 0x280) && w->rebound_count == 1 &&
            ((w->flags_ee & 4) || !(ctx->rec_a->flags_ee & 4)) && w->anim_frame < 3 && (ctx->pressed & 0xC030))
        {
            if (chance_roll(w, nullptr, 3)) {
                if (!(ctx->pressed & 0x8000)) {
                    wrestler_set_anim(w, 7107, 1);
                    w->state_step = 3;
                    return;
                }
                w->flags86 |= 0x200;
            }
        }
        if (w->anim_frames_left > 0)
            return;
        w->facing = mem_s32(0x80153C20 + 4 * (s32)w->dir);  // No Mercy's side_back
        wrestler_set_anim(w, 7106, 1);
        w->state_step++;
        return;
    case 2: {
        func_800F9E7C(w);
        if (w->anim_frames_left > 0)
            return;
        w->dir ^= 2;
        f32 speed = walk_speed(w, 0, 2);
        vec_from_angle(w->facing, speed, &w->step_vec);
        u16 f86 = w->flags86;
        w->flags86 = f86 & 0xFF7F;
        // ? a 32-bit load of +0x58 (state_counter in the high half, flags86 in the low): only flags86's
        // bits are tested.
        if ((((u32)w->state_counter << 16 | w->flags86) & 0x220) == 0x20) {
            if (!(w->rebound_count < 2)) {
                wrestler_set_state_now(w, 1);  // standing
                return;
            }
        } else {
            w->flags86 = (f86 & 0xFF5B) | 3;
            if (w->run_counter < 0)
                w->run_counter = -1;
            if (w->run_counter == 0) {
                wrestler_set_state_now(w, 3);  // run
                w->state_step = 3;
                return;
            }
        }
        wrestler_set_state_now(w, 3);  // run
        w->state_step = 2;
        w->flags_f0 &= 0xFD;
        return;
    }
    case 3:
        func_800F9E7C(w);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 7108, 1);
        w->state_step++;
        w->facing = mem_s32(0x80153C20 + 4 * (s32)w->dir);
        return;
    case 4:
        func_800F9E7C(w);
        move_event(ctx, 68);
        return;
    case 5: {
        wrestler_set_anim(w, 7110, 3);
        f32 speed = walk_speed(w, 0, 2);
        vec_from_angle(mem_s32(0x80153C10 + 4 * (s32)w->dir), speed, &w->step_vec);
        s32 d = func_8013F67C(mem_s32(0x80153C20 + 4 * (s32)w->dir), w->facing);  // angle_diff
        w->count_timer = 0;
        w->state_step++;
        w->turn_step = d / 6;
    }
        [[fallthrough]];
    case 6: {
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 7)
            w->facing = angle_add(w->facing, w->turn_step);
        wrestler_translate(w, &w->step_vec);
        u16 hit = keep_in_bounds_self(w, 1.0f, 0, 2);
        if (hit && (mem_u16(0x80153C50 + 2 * (s32)w->dir) & hit)) {
            wrestler_set_anim(w, 7109, 3);
            w->rebound_count++;
            w->state_step++;
            w->facing = mem_s32(0x80153C20 + 4 * (s32)w->dir);
        }
        return;
    }
    case 7: {
        func_80134AA0(w, 129, 2048);
        if (w->anim_frames_left > 0)
            return;
        w->dir ^= 2;
        f32 speed = walk_speed(w, 0, 2);
        vec_from_angle(w->facing, speed, &w->step_vec);
        w->flags_f0 &= 0xFD;
        w->flags86 = (w->flags86 & 0xFF7F) | 3;
        wrestler_set_state_now(w, 3);  // run
        w->state_step = 2;
        return;
    }
    default:
        return;
    }
}

// N64 0x80122800: state 0x05, the runner's own bump: kept in bounds every frame. Step 0: on the apron
// (flags5c 0x10) facing 0x80153C20 by ring_zone with 8165; with flags8a 0x02 6921; 70% the stagger
// 6920 / 6921 (6921 with attrs +0x30 0x400); else 50 / 50 a fall (hit_flags 0x100000,
// strike_reaction_anim; step 2) or knocked back (hit_flags 0x190000, state 0x38). Step 1: the 4.0
// slide until the animation ends, then standing. Step 2: flags8a 0x2000, the slide and the events
// (0x200).
// No Mercy: state_05_run_collide_hit (0x8010FB2C). No difference found beyond offsets, ids and the
// attrs offset (+0x30 here, +0x34 there); strike_reaction_anim is called without a1 being set.
void state_05_run_collide_hit(WrestlerCtx *ctx) {
    keep_in_bounds_self(ctx->self, 2.0f, 0, 0xFFFFE);
    Wrestler *w = ctx->self;
    if (w->state_step == 1) {
        wrestler_slide(w, 4.0f);
        if (w->anim_frames_left <= 0)
            wrestler_set_state_now(w, 1);  // standing
        return;
    }
    if (w->state_step >= 2) {
        if (w->state_step != 2)
            return;
        w->flags8a |= 0x2000;
        wrestler_slide(w, 4.0f);
        move_event(ctx, 512);
        return;
    }
    if (w->state_step != 0)
        return;
    s32 anim;
    if (w->flags5c & 0x10) {
        w->facing = mem_s32(0x80153C20 + 4 * (s32)w->ring_zone);
        anim = 8165;
    } else if (w->flags8a & 2) {
        anim = 6921;
    } else if (!chance_check(300)) {
        anim = (mem_u32(w->attrs + 0x30) & 0x400) ? 6921 : 6920;
    } else if (chance_check(500)) {
        w->hit_flags = 0x100000;
        // ? a1 (strike_reaction_anim's fallback) is not set here; with hit_flags 0x100000 its code
        // picks 7872 (+8 below 100 health) and does not use it.
        wrestler_set_anim(w, strike_reaction_anim(w, 0), 3);
        w->state_step = 2;
        return;
    } else {
        w->hit_flags = 0x190000;
        wrestler_set_state_now(w, 56);  // 0x38 (No Mercy's KnockedBack here)
        return;
    }
    wrestler_set_anim(w, anim, 3);
    w->state_step++;
}

// N64 0x801229B0: state 0x06, R while running: step 0 the running move 208 (its animation by the
// move's style, mode 1); step 1 bounds (1.0) and the move's events, which do any hitting.
// No Mercy: state_06_run_r_move (0x8010FCDC). No difference found.
void state_06_run_r_move(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, ctx->slot, 208);
        wrestler_set_anim(w, anim_style(w, 0), 1);
        w->state_step++;
        return;
    case 1:
        keep_in_bounds_self(w, 1.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80122C50: sets the run's direction (*dir, an angle) and w->dir from the d-pad and the place,
// and its step at walk_speed(w, 0, 2). flags86 starts from 0: 9 a run at the corner the d-pad's
// diagonal points to (in the ring, flags5c 0x08), 3 a run at a side, 4 with no d-pad a run toward
// the opponent (ctx->facing_to_opponent). 0 when the run cannot start (the d-pad corner is the one it
// stands in, no side to run along the apron, pushed into someone, or a wall it may not run at).
// No Mercy: run_start (0x8010FF78). Flag values differ (corner 9 / side 3 / toward 4, then 0x10 /
// 0x2000 / 0x02 / 0x08 set below, where No Mercy uses 0xA / 0x13 / 4, 0x1000, 1, 8). The place tests
// are separate ifs here, not one if / else chain: in a side run, outside the ring (flags5c 0x60) a
// diagonal d-pad runs at the 0x80153C30 angle by quadrant (flags86 0x10); then in the ring or
// outside (0x68) dpad_to_side picks the side (0x80153C10 by side), and run_toward_ropes_check sets
// 0x2000 and drops the weapon (func_801509CC); then on the apron (0x10) the run along it. In the run
// toward the opponent the ring, apron and outside (0x60) branches also run one after another, the
// outside one only setting *dir. The corner run's angle is func_80142F20(w, dir) (No Mercy angle_to
// the corner point); walk_speed takes (w, 0, 2); nearest_corner is func_8013E200(w, point, kind) with
// a null point meaning point_120. The end test is on the bits wrestler_translate_bounded returns in
// its high half (none, or any of 0x0A: 1; other bits: 0) for a side or toward-opponent run (flags86 0x06), off
// the apron (apron: 0), and not for a 0x2000 run (1), outside only (in the ring: 1); No Mercy reads
// the wall's flags and its normal (vec_normalize_two < -0.642787609).
s32 run_start(WrestlerCtx *ctx, s32 *dir) {
    Wrestler *w = ctx->self;
    w->flags86 = 0;
    w->flags8a &= 0xFFFB;
    w->flags_f0 &= 0xFD;
    u16 held = ctx->buttons;
    u16 f86;
    if (held & 0xF00) {
        if (w->flags5c & 8) {  // in the ring
            w->dir = (s16)dpad_diagonal_quadrant(held);
            s32 corner = w->dir;
            if (corner != -1) {
                // At the corner the diagonal points to; not the one it is already in.
                if (corner == func_8013E200(w, nullptr, 2))  // No Mercy's nearest_corner(&point_120, 2)
                    return 0;
                f86 = w->flags86 | 9;
            } else {
                f86 = w->flags86 | 3;
            }
        } else {
            f86 = w->flags86 | 3;
        }
    } else {
        f86 = 4;
    }
    w->flags86 = f86;
    if (w->flags86 & 2) {
        // A run at a side (or, outside, at a diagonal).
        bool diagonal = false;
        if (w->flags5c & 0x60) {  // outside
            s32 q = dpad_diagonal_quadrant(ctx->buttons);
            if (q != -1) {
                w->flags86 |= 0x10;
                *dir = mem_s32(0x80153C30 + 4 * q);  // the corner facings by quadrant
                diagonal = true;
            }
        }
        if (!diagonal) {
            if (w->flags5c & 0x68) {  // in the ring or outside
                w->dir = (s16)dpad_to_side(ctx->buttons);
                *dir = mem_s32(0x80153C10 + 4 * (s32)w->dir);  // No Mercy's side_angle
                if (run_toward_ropes_check(w)) {
                    w->flags86 |= 0x2000;
                    func_801509CC(w);  // drops the weapon
                }
            }
            if (w->flags5c & 0x10) {  // on the apron: along it
                s32 along = side_input_check(w, ctx->buttons);
                if (!along)
                    return 0;
                s32 side = w->ring_zone;
                if (along == 1) {
                    side--;
                    w->flags8a |= 4;
                } else {
                    side++;
                }
                w->dir = (s16)(side & 3);
                *dir = mem_s32(0x80153C10 + 4 * (side & 3));
            }
        }
    }
    if (w->flags86 & 4) {
        // No d-pad: toward the opponent.
        if (w->flags5c & 8) {  // in the ring: at the corner the line to it ends in, else at its side
            Vec3 p;
            side_point(&w->point_120, ctx->facing_to_opponent, &p);
            w->dir = (s16)func_8013E200(w, &p, 0);
            if (w->dir == -1) {
                w->dir = (s16)ring_zone_of(&p);
                *dir = ctx->facing_to_opponent;
                w->flags86 |= 2;
            } else {
                w->flags86 |= 8;
            }
        }
        if (w->flags5c & 0x10) {  // on the apron: along it, the way the opponent is
            s32 side = w->ring_zone;
            if (func_8013F67C(mem_s32(0x80153C20 + 4 * side), ctx->facing_to_opponent) >= 0) {  // angle_diff
                side++;
            } else {
                side--;
                w->flags8a |= 4;
            }
            w->dir = (s16)(side & 3);
            *dir = mem_s32(0x80153C10 + 4 * (side & 3));
            w->flags86 |= 2;
        }
        if (w->flags5c & 0x60)  // outside
            *dir = ctx->facing_to_opponent;
    }
    if (w->flags86 & 8)
        *dir = func_80142F20(w, w->dir);  // the angle from point_120 to the corner by dir
    f32 speed = walk_speed(w, 0, 2);
    vec_from_angle(*dir, speed, &w->step_vec);
    if (wrestler_translate_pushed(w, &w->step_vec, -1) != -1)
        return 0;
    u32 bounds = wrestler_translate_bounded(w, 2, &w->step_vec);
    if (!bounds)
        return 1;
    u16 f = w->flags86;
    if (!(f & 6))
        return 1;
    u16 loc = w->flags5c;
    if (loc & 0x10)
        return 0;
    if (f & 0x2000)
        return 1;
    if (!(loc & 0x60))
        return 1;
    // ? the high half of keep_in_bounds' result (the bounds bits it met); with none, or any of 0x0A, the
    // run starts.
    u32 hi = bounds >> 16;
    if (hi == 0)
        return 1;
    if (hi & 0xA)
        return 1;
    return 0;
}

// N64 0x80123174: the buttons while running. Whipped (flags86 0x20): only whip_run_inputs. Unless
// the rules forbid it (g_match_rules 0x404): from the apron at an opponent outside (flags5c 0x20) with
// A held and the trait attrs +0x34 0x10000, the apron dive (state 0x7F), except in arena kind 4 on
// ring side 0; from the ring at one outside, the running dives over the ropes, move 267 (attrs 0x800,
// A held or ctx->in_byte, a corner-less side run), 265 (0x200, A, not a side run), 266 (0x400, A, a
// side run), when the ropes ahead are 12 or less short of the reach (180, or 390 with attrs 0x08 for
// 266 / 0x04 for 265) -> state 0x7A. Both in the ring or on the floor (0x48) with attrs 0x80000 in a
// side run with A pressed and run_corner_stop(w, 0): state 0x81. B at a downed opponent ahead (the
// opponent's +0x72 bit 0 without 0x10, running_ground_attack_check 180 and within 512 of the facing):
// 0x2A. Then run_attack_input; then in the ring or outside: R 0x06, L the dodge (step 4), B the
// running strike (0x08 with a weapon, 0x2F at an opponent on the apron or the 0x40 place close and
// ahead, else 0x07), A with ctx +0x28 0x8000 and attrs 0x1800000 the grapple (0x53 step 8). A d-pad
// press: step 3.
// No Mercy: run_inputs (0x80110410). Takes a second argument it never reads (the caller passes the
// ctx's opponent distance). The rules mask is 0x404 (No Mercy 0x400); the apron dive has the arena
// kind 4 / ring side 0 exception; the over-the-ropes dives are refused in arena kind 4 at side 0 when
// a point 100 ahead plus the rope point is within 140 in x; reach and the 12 margin are tested through
// func_8013FB14 (No Mercy dist_to); the trait attrs are at +0x34 (No Mercy +0x38); the flying move
// (0x81) uses wrestler_set_state, like No Mercy, but needs the in-ring / floor bits 0x48; the
// break-up (0x2A) test reads the opponent's +0x72 (No Mercy stay_flags / flags80) and has no check
// on the opponent being down beyond that byte; No Mercy's cage branch (RunAtCageClimber) is replaced
// by the 0x2F tests on the opponent's place, distance (ctx +0x30) and the facing to it (ctx +0x38),
// and without them the B strike is wrestler_set_state 0x07 (No Mercy set_state_now); a weapon makes
// it 0x08 before any place test.
s32 run_inputs(WrestlerCtx *ctx, f32 /*opp_distance: not read*/) {
    Wrestler *w = ctx->self;
    if (w->flags86 & 0x20) {
        whip_run_inputs(w, ctx->rec_a, ctx->pressed);
        return 0;
    }
    if (!(g_match_rules & 0x404)) {
        if ((w->flags5c & 0x10) && (ctx->rec_a->flags5c & 0x20) && (ctx->buttons & 0x8000) &&
            (mem_u32(w->attrs + 0x34) & 0x10000)) {
            // ? 0x800B5D14: a byte the original tests for 4 (an arena kind, by its use with ring side 0)
            if (mem_u8(0x800B5D14) != 4 || w->ring_zone != 0) {
                wrestler_set_state_now(w, 127);  // 0x7F (No Mercy's ApronDiveMove272 here)
                return 1;
            }
        }
        if ((w->flags5c & 8) && (ctx->rec_a->flags5c & 0x20)) {
            s32 move = 0;
            if ((mem_u32(w->attrs + 0x34) & 0x800) && ((ctx->buttons & 0x8000) || ctx->in_byte) &&
                (w->flags86 & 1) && !(w->flags86 & 8))
                move = 267;
            if ((mem_u32(w->attrs + 0x34) & 0x200) && (ctx->buttons & 0x8000) && !(w->flags86 & 1))
                move = 265;
            if ((mem_u32(w->attrs + 0x34) & 0x400) && (ctx->buttons & 0x8000) && (w->flags86 & 1))
                move = 266;
            if (move) {
                Vec3 at;
                s32 side = side_point(&w->point_120, w->facing, &at);
                wf<s16>(w, 0x92) = (s16)side;  // the rope side ahead (No Mercy's run_target)
                if (mem_u8(0x800B5D14) == 4 && (side & 0xFFFF) == 0) {
                    Vec3 ahead;
                    vec_from_angle(w->facing, 100.0f, &ahead);
                    ahead.x = ahead.x + at.x;
                    if ((f64)absf(ahead.x) < 140.0)
                        move = 0;
                }
                if (move) {
                    // In reach of the ropes ahead and at most 12 short of the reach.
                    f32 reach;
                    if (move == 267) {
                        reach = 180.0f;
                    } else {
                        u32 bit = 0;  // the asm leaves it unset for another move; move is 265 / 266 here
                        if (move == 266)
                            bit = 8;
                        if (move == 265)
                            bit = 4;
                        reach = 180.0f;
                        if (mem_u32(w->attrs + 0x34) & bit)
                            reach = 390.0f;
                    }
                    Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
                    if (!func_8013FB14(&w->point_120, &at, reach, &rel))
                        return 0;
                    if ((f64)(reach - rel.y) <= 12.0) {
                        w->move_num = (s16)move;
                        wrestler_set_state_now(w, 122);  // 0x7A (No Mercy's 113 here)
                        return 1;
                    }
                    return 0;
                }
            }
        }
    }
    if ((w->flags5c & ctx->rec_a->flags5c & 0x48) && (mem_u32(w->attrs + 0x34) & 0x80000) && (w->flags86 & 1) &&
        !(w->flags86 & 8) && (ctx->pressed & 0x8000) && run_corner_stop(w, 0)) {
        wrestler_set_state(w, 129);  // 0x81 (No Mercy's RunningFlyingMove here)
        return 1;
    }
    {
        Wrestler *o = ctx->rec_a;
        if ((w->flags5c & o->flags5c & 0x68) && (ctx->buttons & 0x4000) && (wf<u8>(o, 0x72) & 1) &&
            !(wf<u8>(o, 0x72) & 0x10)) {
            s32 angle;
            if (running_ground_attack_check(w, ctx->rec_a, 180.0f, &angle, 1)) {
                angle = abs_i(func_8013F67C(angle, w->facing));  // angle_diff
                if (angle < 512) {
                    wrestler_set_state_now(w, 42);  // 0x2A (No Mercy's RunningBreakUpPinOrHold here)
                    return 1;
                }
            }
        }
    }
    if (run_attack_input(ctx))
        return 1;
    u16 loc = w->flags5c;
    if (loc & 0x68) {
        u16 held = ctx->buttons;
        if (held & 0x10) {
            wrestler_set_state_now(w, 6);  // the R move while running
            return 1;
        }
        if (held & 0x20) {
            w->state_step = 4;  // the L dodge
            return 1;
        }
        if (held & 0x4000) {
            if (w->flags_ef & 1) {  // holding a weapon
                wrestler_set_state_now(w, 8);  // 0x08 (No Mercy's RunningWeaponStrike here)
                return 1;
            }
            if (loc & 0x20) {
                // Outside: at an opponent on the apron on its side, closer than 220 and the apron's back
                // within 1024 of the facing to it; or at one in the 0x40 place from ring side 0, closer
                // than 300 and within 341 of the facing: 0x2F.
                Wrestler *o = ctx->rec_a;
                if ((o->flags5c & 0x10) && w->ring_zone == o->ring_zone && (f64)ctx->opp_distance < 220.0 &&
                    abs_i(func_8013F67C(mem_s32(0x80153C20 + 4 * (s32)w->ring_zone), ctx->facing_to_opponent)) < 1024) {
                    wrestler_set_state_now(ctx->self, 47);  // 0x2F
                    return 1;
                }
                if ((w->flags5c & 0x20) && (ctx->rec_a->flags5c & 0x40) && w->ring_zone == 0 &&
                    (f64)ctx->opp_distance < 300.0 &&
                    abs_i(func_8013F67C(ctx->facing_to_opponent, w->facing)) < 341) {
                    wrestler_set_state_now(ctx->self, 47);  // 0x2F
                    return 1;
                }
            }
            wrestler_set_state(w, 7);  // 0x07 (No Mercy's RunningShoulderBlock here)
            return 1;
        }
        if ((held & 0x8000) && (*(u16 *)((u8 *)ctx + 0x28) & 0x8000) &&  // ctx +0x28 (No Mercy's in_0e)
            (mem_u32(ctx->self->attrs + 0x34) & 0x1800000)) {
            wrestler_set_state_now(w, 83);  // 0x53 (No Mercy's GrappleAttempt here)
            w->state_step = 8;
            return 1;
        }
    }
    if (ctx->pressed & 0xF00)
        w->state_step = 3;
    return 0;
}

// N64 0x80123744: the whipped runner's reversal try (returns 0): in the ring (flags5c 0x08), not
// flags_e9 0x01, with the trait attrs +0x30 0x2000, while whipped (flags86 0x20), in finisher mode or
// against a whipper who is not, on the way back (flags86 0x08 without 0x80) and not tried yet
// (flags86 0x400): a press of A / B / L / R 75.27-175.27 (x / z) from the corner point by dir
// (0x80153BF0) uses the try (flags86 0x400), and a chance_roll of kind 3 adds 0x1000 (A) or 0x800 (the
// others).
// No Mercy: whip_run_inputs (0x80110880). The tried flag is flags86 0x400 (No Mercy state_counter
// 0x01), tested with the 0x08 / 0x80 bits in one 32-bit read of +0x58; the reversal bits are 0x1000
// (A) / 0x800 (No Mercy 0x800 / 0x400); the point table holds x / z pairs (8 bytes) and the distance is
// func_8013F880's x / z distance (No Mercy dist_to on 12-byte points).
s32 whip_run_inputs(Wrestler *w, Wrestler *opp, u16 pressed) {
    if (!(w->flags5c & 8))
        return 0;
    if (w->flags_e9 & 1)
        return 0;
    if (!(mem_u32(w->attrs + 0x30) & 0x2000))
        return 0;
    // ? y is left unset by the asm; func_8013F880 reads only x and z.
    Vec3 c = {mem_f32(0x80153BF0 + 8 * (s32)w->dir), 0.0f, mem_f32(0x80153BF4 + 8 * (s32)w->dir)};
    f32 d = func_8013F880(&w->point_120, &c, nullptr);
    if (!(w->flags86 & 0x20))
        return 0;
    if (!(w->flags_ee & 4) && (opp->flags_ee & 4))
        return 0;
    // ? a 32-bit load of +0x58 (state_counter in the high half, flags86 in the low): only flags86's bits.
    if ((((u32)w->state_counter << 16 | w->flags86) & 0x488) != 8)
        return 0;
    if (!(pressed & 0xC030))
        return 0;
    if (!(75.26911943162372 <= (f64)d))
        return 0;
    if (!((f64)d <= 175.26911943162372))
        return 0;
    u16 bits = 0x400;  // tried
    if (chance_roll(w, nullptr, 3))
        bits = (pressed & 0x8000) ? 0x1400 : 0xC00;
    w->flags86 |= bits;
    return 0;
}

// N64 0x801238A8: B held, both in the ring or outside (flags5c 0x68) with the opponent down (0x200):
// running_ground_attack_check within 130 and the angle within 512 of the facing -> state 0x6B (the
// running attack on a downed opponent), dropping the weapon (func_801509CC).
// No Mercy: run_attack_input (0x801109D8). The weapon is dropped after the state is set
// (func_801509CC); No Mercy does not drop it here.
s32 run_attack_input(WrestlerCtx *ctx) {
    if (!(ctx->buttons & 0x4000))
        return 0;
    if (!(ctx->self->flags5c & ctx->rec_a->flags5c & 0x68))
        return 0;
    if (!(ctx->rec_a->flags5c & 0x200))
        return 0;
    s32 angle;
    if (!running_ground_attack_check(ctx->self, ctx->rec_a, 130.0f, &angle, 0))
        return 0;
    angle = abs_i(func_8013F67C(angle, ctx->self->facing));  // angle_diff
    if (!(angle < 512))
        return 0;
    wrestler_set_state_now(ctx->self, 107);  // 0x6B (No Mercy's RunningGroundAttack here)
    func_801509CC(ctx->self);  // drops the weapon
    return 1;
}

// N64 0x801242A4: one frame of the run: the step, what it meets (run_collide), the arena kind 4 ramp
// switch, the ropes (rebound 0x04), the barrier and walls outside, the corners. 1 when the state
// changed.
// No Mercy: run_step (0x80110D7C). Largely different. run_collide comes before the interrupt check
// (func_800FB8A8, No Mercy match_can_interrupt), and the position is not saved. In arena kind 4
// (0x800B5D14) at ring side 0, not whipped / 0x80, on the apron or the 0x40 place and z < 274, facing
// along the x axis (within 22 of 1024 or 2026+ off): |x| < 140 puts it in the 0x40 place (returns 0),
// else on the apron (0x10) with flags8a 4 by the angle and the weapon dropped. The bounds result is a
// 32-bit word (high half: more bits) and no wall record is read (No Mercy: zone_info and
// vec_normalize_two). A whipped side run: in the 0x40 place bounds bit 1 rebounds at dir 2, then past
// z 295: bit 0x8000000 knocked back (0x38, hit_flags 0x980000) or, facing 46-2002 off angle 0, 0xB1
// with dir 1 / 3 by bits 0x1000000 / 0x2000000; outside (0x20) the four step points (0x80153570) 0x17
// within 55, else 0x15, or by the high half 0x15 / 0x16 / the run; else at the axis' ropes the rebound,
// or over the top (0x79) as No Mercy's 0x180 case (func_80133834), without No Mercy's cage branch.
// Not whipped: the 0x40 place rebound, the barrier (func_80150F8C) for 0x10 runs and outside, the
// rebound in the ring, the apron corner climb as No Mercy. A run toward the opponent (flags86 0x0E =
// 4) also rebounds / meets the barrier when it hits the ropes 23-2025 off their axis. The corner
// taunt (0x1C) drops the weapon (No Mercy refuses it with one); the whip corner states are 0x19 (flags86
// 0x800) / 0x1A (0x1000).
s32 run_step(WrestlerCtx *ctx, s32 mode) {
    Wrestler *w = ctx->self;
    wrestler_translate(w, &w->step_vec);
    if (run_collide(w, mode, ctx->buttons))
        return 1;
    if (func_800FB8A8())  // No Mercy's match_can_interrupt
        goto back_to_run;
    if (mem_u8(0x800B5D14) == 4 && w->ring_zone == 0 && !(w->flags86 & 0xA0) && (w->flags5c & 0x50) &&
        (f64)w->pos.z < 274.0) {
        // ? arena kind 4 (0x800B5D14), ring side 0: switching between the apron (0x10) and the 0x40
        // place by |x|.
        s32 d = func_8013F67C(1024, w->facing);  // angle_diff
        if (abs_i(d) < 22 || !(abs_i(d) < 2026)) {
            if ((f64)absf(w->pos.x) < 140.0) {
                w->flags5c = (w->flags5c & 0xFF87) | 0x40;
                return 0;
            }
            w->flags5c = (w->flags5c & 0xFF87) | 0x10;
            if (abs_i(d) < 45)
                w->flags8a &= 0xFFFB;
            else
                w->flags8a |= 4;
            func_801509CC(w);  // drops the weapon
        }
    }
    {
        // ? keep_in_bounds_self's result is used as 32 bits here (bits 0x1000000-0x8000000 and the high
        // half); vp_funcs.h declares it u16.
        u32 hit = keep_in_bounds_self(w, 1.0f, 0, 2);
        if (hit && mode == 1) {
            u16 f86 = w->flags86;
            if (f86 & 2) {
                // A side run.
                if (f86 & 0x20) {
                    // Whipped.
                    u16 loc = w->flags5c;
                    if (loc & 0x40) {
                        if (hit & 1) {
                            w->dir = 2;
                            wrestler_set_state_now(w, 4);  // rope rebound
                            return 1;
                        }
                        if (!(295.0 < (f64)w->point_120.z))
                            goto back_to_run;
                        if (hit & 0x8000000) {
                            w->hit_flags = 0x980000;
                            wrestler_set_state_now(w, 56);  // 0x38 (No Mercy's KnockedBack here)
                            return 1;
                        }
                        if ((u32)(abs_i(func_8013F67C(0, w->facing)) - 46) < 1957) {
                            if (hit & 0x1000000)
                                w->dir = 1;
                            if (hit & 0x2000000)
                                w->dir = 3;
                            wrestler_set_state_now(w, 177);  // 0xB1
                            return 1;
                        }
                        return 0;
                    }
                    if (loc & 0x20) {
                        // Outside.
                        if (hit & 0xFFFF) {
                            // Into the steps: 0x17 near one of the four step points (0x80153570), else
                            // 0x15 with dir the side of the bits.
                            for (s32 i = 0; i < 4; i++) {
                                // ? y is left unset by the asm; func_8013FB14 reads only x and z.
                                Vec3 c = {mem_f32(0x80153570 + 8 * i), 0.0f, mem_f32(0x80153574 + 8 * i)};
                                if (func_8013FB14(&w->point_120, &c, 55.0f, nullptr)) {
                                    wrestler_set_state_now(w, 23);  // 0x17 (No Mercy's RunKnockoutFall here)
                                    return 1;
                                }
                            }
                            w->dir = (s16)dpad_to_side((u16)(hit & 0xFFFF));
                            wrestler_set_state_now(w, 21);  // 0x15 (No Mercy's RunIntoCorner here)
                            return 1;
                        }
                        u32 hi = hit >> 16;
                        w->dir = (s16)dpad_to_side((u16)hi);
                        if ((hi & 0x2000) && (hi & 0x800))
                            goto back_to_run;
                        if (!(hi & mem_u16(0x80153C90 + 2 * angle_dir8(w->facing))))  // the bits by octant
                            return 0;
                        s32 st = 22;  // 0x16
                        if ((w->dir & 1) && (hi & 0xA))
                            st = 21;  // 0x15
                        wrestler_set_state_now(w, st);
                        return 1;
                    }
                    if (!(hit & mem_u32(0x80153560 + 4 * (w->dir & 1))))  // the ropes' bits by axis
                        goto toward;
                    if (f86 & 0x80) {
                        if (f86 & 0x100) {
                            // A charged whip: before frame 20 at a side it can go over, over the top.
                            w->hit_flags = 0x800000;
                            if (w->anim_frame < 20 && func_80133834(w, (u16)(hit & 0xFFFF))) {
                                wrestler_set_state_now(w, 121);  // 0x79 (No Mercy's KnockedOverTopRope here)
                                return 1;
                            }
                        }
                        wrestler_set_state_now(w, 4);  // rope rebound
                        return 1;
                    }
                    wrestler_set_state_now(w, 4);  // rope rebound
                    return 1;
                }
                // Not whipped.
                if ((w->flags5c & 0x40) && (hit & mem_u32(0x80153560 + 4 * (w->dir & 1))) && (hit & 1)) {
                    w->dir = 2;
                    wrestler_set_state_now(w, 4);  // rope rebound
                    return 1;
                }
                if (w->flags86 & 0x10) {
                    // The diagonal run outside: the barrier (C-up) or the run goes on.
                    if (func_80150F8C(ctx, hit >> 16))
                        return 1;
                    goto back_to_run;
                }
                if (!(hit & mem_u32(0x80153560 + 4 * (w->dir & 1))))
                    goto toward;
                u16 loc = w->flags5c;
                if (loc & 8) {
                    wrestler_set_state_now(w, 4);  // rope rebound
                    return 1;
                }
                if (loc & 0x10) {
                    // Along the apron into its corner with C-down held: up onto the turnbuckle (state
                    // 0x0A) for the dive climb_check allows (move_num), facing the corner ahead.
                    s32 move = climb_check(w, ctx->rec_a);
                    if (!move)
                        goto back_to_run;
                    if (!(ctx->buttons & 4))
                        goto back_to_run;
                    s32 rz = w->ring_zone;
                    w->flags8a &= 0xFFFB;
                    if (side_input_check(w, (u16)(hit & 0xFFFF)) != 1) {
                        w->dir = (s16)rz;
                    } else {
                        w->flags8a |= 4;
                        w->dir = (s16)((rz - 1) & 3);
                    }
                    if (!corner_free(w))
                        goto back_to_run;
                    w->move_num = (s16)move;
                    w->flags8a |= 0x1000;
                    wrestler_set_state_now(w, 10);  // 0x0A (No Mercy's TurnbucklePerch here)
                    return 1;
                }
                if (loc & 0x60) {
                    if (func_80150F8C(ctx, hit >> 16))
                        return 1;
                    goto back_to_run;
                }
            }
        toward:
            // ? a 32-bit load of +0x58: only flags86's bits are tested (a run toward the opponent).
            if ((((u32)w->state_counter << 16 | w->flags86) & 0xE) == 4) {
                for (s32 i = 0; i < 2; i++) {
                    if (!(hit & mem_u32(0x80153560 + 4 * i)))
                        continue;
                    if (!((u32)(abs_i(func_8013F67C(w->facing, mem_s32(0x80153568 + 4 * i))) - 23) < 2003))
                        continue;
                    if ((w->flags5c & 0x40) && (hit & 1)) {
                        w->dir = 2;
                        wrestler_set_state_now(w, 4);  // rope rebound
                        return 1;
                    }
                    if (func_80150F8C(ctx, (hit >> 16) & 0xFFFF))
                        return 1;
                    goto back_to_run;
                }
            }
        }
    }
    // Running at a corner (flags86 0x08), not whipped.
    if ((((u32)w->state_counter << 16 | w->flags86) & 0x28) == 8) {  // ? a 32-bit load of +0x58
        s32 nc = func_8013E200(w, nullptr, 2);  // No Mercy's nearest_corner(&point_120, 2)
        if (nc != -1 && nc == w->dir && corner_free(w)) {
            if (ctx->in_byte) {
                func_801509CC(w);  // drops the weapon
                wrestler_set_state_now(w, 28);  // 0x1C (No Mercy's CornerTaunt here)
                return 1;
            }
            if (ctx->buttons & 4) {
                s32 m = climb_check(w, ctx->rec_a);
                if (m) {
                    w->move_num = (s16)m;
                    wrestler_set_state_now(w, 10);  // 0x0A (No Mercy's TurnbucklePerch here)
                    return 1;
                }
            }
        }
    }
    if (!(w->flags86 & 8))
        return 0;
    {
        s32 nc = func_8013E200(w, nullptr, 0);
        if (nc == -1)
            return 0;
        if (w->flags86 & 0xA0) {
            w->dir = (s16)nc;
            u16 f = w->flags86;
            s32 st;
            if (f & 0x800) {
                st = 25;  // 0x19 (No Mercy's TurningInCorner place)
            } else if (f & 0x1000) {
                st = 26;  // 0x1A (No Mercy's CornerReboundStrike place)
            } else {
                if (!corner_free(w))
                    goto back_to_run;
                w->flags8a &= 0xFFFE;
                st = 24;  // 0x18, slumped in the corner
            }
            wrestler_set_state_now(w, st);
            return 1;
        }
        if (nc == w->dir)
            goto back_to_run;
        return 0;
    }

back_to_run:
    wrestler_set_state_now(w, 3);  // run
    w->state_step = 3;
    return 1;
}

// N64 0x80124AA8: what a running wrestler runs into (wrestler_translate_pushed). Nothing: runner_slot
// -1, 0. Another runner (flags5c 0x800): from the apron both knocked down (0x30 free, hit_flags
// 0x80400, each the other's pair_other), except in arena kind 4 at ring side 0; else both drop their
// weapons and bounce (0x05). A blocker (0x4F / 0x50) facing it: runner 0x05, blocker 0x50 at step 2. A
// whipped runner into one slumped in the corner (0x18): runner 0x05, it knocked down (0x30, hit flags
// 4). run_target_downed 1: the runner dodges (0xA1). From the apron into one standing (not flags5c
// 0x81): both knocked down, except in arena kind 4 at ring side 0. Otherwise the run goes on (state 3,
// step 3), or in mode 0 it stops in place (flags_f0 0x02, step x / z 0).
// No Mercy: run_collide (0x801112F0). No object branch (No Mercy handles ladders / objects at index
// 100+) and no store of the result to a contact field; the slot is not checked before indexing. The
// knock-downs use func_800F8F88 and do not clear strike_flags; the arena kind 4 / side 0 exceptions are
// new; in the whipped branch only the corner slump is tested (No Mercy also the frame_flags 0x10 over
// the ropes and the ladder); weapons are dropped with func_801509CC (No Mercy weapon_release(w, 0)),
// the dodge too.
s32 run_collide(Wrestler *w, s32 mode, u16 held) {
    s32 hit = wrestler_translate_pushed(w, nullptr, -1);
    if (hit == -1) {
        w->runner_slot = -1;
        return 0;
    }
    w->flags8a &= 0xFFFD;
    // The original does not check the slot.
    if ((u32)hit >= 4)
        VP_UNPORTED("run_collide: pushed into a slot past the four wrestlers");
    Wrestler *o = &g_wrestlers[hit];
    o->flags8a &= 0xFFFD;
    u32 rp = func_8013FCBC(w, o);  // No Mercy's relative_position
    if (rp & 2)
        w->flags8a |= 2;
    if (rp & 8)
        o->flags8a |= 2;
    if (o->flags5c & 0x800) {
        // Two runners.
        if (w->flags5c & 0x10) {
            // ? 0x800B5D14 kind 4 at ring side 0 skips to the blocker test.
            if (mem_u8(0x800B5D14) != 4 || w->ring_zone != 0) {
                func_800F8F88(w, 48);  // 0x30 (No Mercy's wrestler_set_state_free KnockedDown)
                func_800F8F88(o, 48);
                w->hit_flags = 0x80400;
                o->hit_flags = 0x80400;
                w->pair_other = o->slot;
                o->pair_other = w->slot;
                return 1;
            }
        } else {
            func_801509CC(w);  // drops the weapon
            func_801509CC(o);
            wrestler_set_state(w, 5);  // the runner's bump
            wrestler_set_state(o, 5);
            return 1;
        }
    }
    if ((u32)((u16)o->state - 79) < 2 && !(o->flags8a & 2)) {
        // Into a blocker facing it (0x4F / 0x50).
        func_801509CC(w);
        wrestler_set_state(w, 5);
        wrestler_set_state(o, 80);  // 0x50 (No Mercy's BlockHit here)
        o->state_step = 2;
        return 1;
    }
    if ((w->flags86 & 0x20) && o->state == 24) {
        // A whipped runner into one slumped in the corner.
        wrestler_set_state(w, 5);
        func_800F8F88(o, 48);  // 0x30 knocked down
        o->hit_flags = 4;
        return 1;
    }
    s32 down = run_target_downed(w, o, held);
    if (down != 0) {
        if (down != 1)
            return 0;
        func_801509CC(w);
        wrestler_set_state_now(w, 161);  // 0xA1, the run over a downed wrestler
        return 1;
    }
    if ((w->flags86 & 0x80) && hit == w->pair_other && g_wrestlers[hit].state == 29)
        return 0;  // 0x1D (No Mercy's DuckingRunner here)
    if (o->state == 29 && (o->state_counter & 1))
        return 0;
    if (w->flags5c & 0x10) {
        if (!(o->flags5c & 0x81) && (mem_u8(0x800B5D14) != 4 || w->ring_zone != 0)) {
            // From the apron into a standing wrestler: both go down.
            func_800F8F88(w, 48);
            w->hit_flags = 0x80200;
            func_800F8F88(o, 48);
            o->hit_flags = 0x80400;
            o->pair_other = w->slot;
            return 1;
        }
        if (mode == 0) {
            w->step_vec.x = 0.0f;
            w->step_vec.z = 0.0f;
            w->flags_f0 |= 2;
            return 0;
        }
    }
    wrestler_set_state_now(w, 3);  // run
    w->state_step = 3;
    return 1;
}

// N64 0x80124E2C: run_collide: a downed opponent in the running path as the target, with C-down
// held: not whipped (flags86 0x20), both in the ring or outside (flags5c 0x68), it down (0x200). 2 when
// it already is the runner_slot; 1 (runner_slot = its slot) when the angle to it is within 682 of the
// run direction (the facing, or run_dir_copy when flags86 0x8000), and with 0x8000 the facing becomes
// run_dir_copy.
// No Mercy: run_target_downed (0x801117E4). The angle comes from func_8013F880's fourth word (No Mercy
// angle_to).
s32 run_target_downed(Wrestler *w, Wrestler *o, u16 held) {
    if (w->flags86 & 0x20)
        return 0;
    if (!(held & 4))
        return 0;
    if (!(w->flags5c & o->flags5c & 0x68))
        return 0;
    if (!(o->flags5c & 0x200))
        return 0;
    if (w->runner_slot == o->slot)
        return 2;
    Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
    func_8013F880(&w->point_120, &o->point_120, &rel);
    s32 angle;
    std::memcpy(&angle, &rel.w, 4);
    s32 heading = (w->flags86 & 0x8000) ? w->run_dir_copy : w->facing;
    if (!(abs_i(func_8013F67C(angle, heading)) < 682))
        return 0;
    w->runner_slot = o->slot;
    if (w->flags86 & 0x8000)
        w->facing = w->run_dir_copy;
    return 1;
}

// N64 0x80124F14: run_step, and when it did not change the state run_corner_stop (mode 1). 1 only
// when run_corner_stop stopped it: a state changed by run_step returns 0.
// No Mercy: corner_run_step (0x801118D8). No difference found.
s32 corner_run_step(WrestlerCtx *ctx) {
    if (run_step(ctx, 1))
        return 0;
    return run_corner_stop(ctx->self, 1) != 0;
}

// N64 0x80124F54: the stop at the end of a corner run. In the 0x40 place (flags5c) only toward dir 2,
// by point_120.z: mode 0 1 when 280 < z <= 330; mode 1 when z <= 280 moved back by 280 - z in z
// (func_80142C74) and 1. Elsewhere by |x| (dir 1 / 3) or |z| (dir 0 / 2) of point_120: mode 0 1 when
// 130 <= it < 180; mode 1 from 180 on moved back to 180 (+ for dir 0 / 1, - for 2 / 3) and 1.
// No Mercy: run_corner_stop (0x80111918). The 0x40 place branch is new; mode 0 tests the absolute
// coordinate (No Mercy the signed one, 130..180 on dir 0 / 1 and -180..-130 on 2 / 3); the move is
// func_80142C74 (No Mercy wrestler_translate).
s32 run_corner_stop(Wrestler *w, s32 mode) {
    if (w->flags5c & 0x40) {
        if (w->dir != 2)
            return 0;
        f64 z = (f64)w->point_120.z;
        if (mode == 0) {
            if (!(z <= 330.0))
                return 0;
            return (280.0 < z) ? 1 : 0;
        }
        if (!(z <= 280.0))
            return 0;
        Vec3 d;
        d.x = 0.0f;
        d.y = 0.0f;
        d.z = (f32)(280.0 - z);
        func_80142C74(w, &d);
        return 1;
    }
    // ? for a dir outside 0-3 the asm uses f4 unset (whatever the caller left there); 0.0f here.
    f32 a = 0.0f;
    switch (w->dir) {
    case 0: case 2: a = absf(w->point_120.z); break;
    case 1: case 3: a = absf(w->point_120.x); break;
    default: break;
    }
    if (mode == 0) {
        f64 v = (f64)a;
        if (!(130.0 <= v))
            return 0;
        return (v < 180.0) ? 1 : 0;
    }
    f64 v = (f64)a;
    if (!(180.0 <= v))
        return 0;
    Vec3 d = {0.0f, 0.0f, 0.0f};
    switch (w->dir) {
    case 0: d.z = (f32)(180.0 - v); break;
    case 1: d.x = (f32)(180.0 - v); break;
    case 2: d.z = (f32)(v - 180.0); break;
    case 3: d.x = (f32)(v - 180.0); break;
    default: break;
    }
    func_80142C74(w, &d);
    return 1;
}

// N64 0x8012F980: states 0x0E / 0x10, shoved by rec_a (0x0E) or put onto something by it (0x10).
// Step 0 sets the place bits of flags5c (clears 0x78): 0x0E with rec_a's +0x58 bit 0x01 0x40, without
// it only sets the own +0x58 bit 0x04 (the place is kept); 0x10 0x40 with rec_a's +0x58 bit 0x10, else
// 0x08; then rec_a's animation + 1 (mode 2). Step 1: flags5c 0x100; with +0x58 bit 0x04 from frame 35
// the place becomes 0x20; pair_follow at 8.0 (+0x58 bit 0x04) or 4.0 with the wall mask 768 / 3072 by
// dir bit 0; the events 2643 (0x0E) / 2644 (0x10).
// No Mercy: state_0E_shoved (0x8011B934). The place is chosen by the state and by the shover's +0x58
// bits (No Mercy: by the own state_counter, six places); step 1 sets flags5c 0x100 (No Mercy location
// 0x1000) and switches to 0x20 at frame 35; pair_follow gets a wall mask (768 / 3072) and its scale
// from +0x58 bit 0x04 (No Mercy: 12.0 / 4.0 by 0x3FC, mask 0); the events by state (2643 / 2644), not
// by flags78 0x04, and the return value of move_event is not used (no flags8a 0x8000 landing).
void state_0E_shoved(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        if (w->state == 14) {  // 0x0E
            if (ctx->rec_a->state_counter & 1) {  // ? +0x58 used as flag bits
                w->flags5c &= 0xFF87;
                ctx->self->flags5c |= 0x40;
            } else {
                w->state_counter |= 4;  // ? +0x58 used as flag bits; the place is kept
            }
        } else {  // 0x10
            w->flags5c &= 0xFF87;
            if (ctx->rec_a->state_counter & 0x10)
                ctx->self->flags5c |= 0x40;
            else
                ctx->self->flags5c |= 8;
        }
        wrestler_set_anim(ctx->self, ctx->rec_a->anim_id + 1, 2);
        ctx->self->state_step++;
        return;
    case 1: {
        w->flags5c |= 0x100;
        Wrestler *s = ctx->self;
        if ((s->state_counter & 4) && !(s->anim_frame < 35)) {
            s->flags5c &= 0xFF87;
            ctx->self->flags5c |= 0x20;
            s = ctx->self;
        }
        u16 mask = (s->dir & 1) ? 3072 : 768;  // the walls along the side faced
        f32 scale = (s->state_counter & 4) ? 8.0f : 4.0f;
        pair_follow(ctx->self, ctx->rec_a, nullptr, scale, mask, 0xFFFFE);
        move_event(ctx, ctx->self->state == 14 ? 2643 : 2644);
        return;
    }
    default:
        return;
    }
}

// N64 0x80132AA0: state 0x9B, rolling along the ring: to the ring side dir (ring_zone_of; with the
// byte 0x800B5D14 at 4, side 0 becomes 3 or 1 by the sign of pos.x). Step 0: 7522 / 7524 (7523 / 7525
// with flags8a bit 0) by the angle to the side's facing (mode 6). Step 1, kept in bounds (2.0), at its
// end: 7526 rolling to side dir + 1 (from 7522 / 7523) or 7527 to dir - 1 (from 7524 / 7525), its turn
// and its step to the 185 line spread over its length. Step 2: the roll, kept in bounds, then its
// animation + 2. Step 3: the events (0x200).
// No Mercy: state_99_roll (0x8011F590). The 0x800B5D14 == 4 rewrite of side 0 is new; the side
// facings are at 0x80153C10; step 1 does not clear step_vec.y (wrestler_translate reads only x and z
// here). Otherwise the same.
void state_9B_roll(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        ctx->self->dir = (s16)ring_zone_of(&w->pos);
        // ? a byte global (0x800B5D14) at 4: side 0 is not used, the roll goes to side 3 or 1
        if (mem_u8(0x800B5D14) == 4) {
            Wrestler *s = ctx->self;
            if (s->dir == 0)
                s->dir = ((f64)s->pos.x < 0.0) ? 3 : 1;
        }
        Wrestler *s = ctx->self;
        s32 d = func_8013F67C(s->facing, mem_s32(0x80153C10 + 4 * (s32)s->dir));  // angle to the side's facing
        s32 anim;
        if (ctx->self->flags8a & 1)
            anim = d <= 0 ? 7525 : 7523;
        else
            anim = d <= 0 ? 7522 : 7524;
        wrestler_set_anim(ctx->self, anim, 6);
        ctx->self->state_step++;
        return;
    }
    case 1: {
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        Wrestler *s = ctx->self;
        if (s->anim_frames_left > 0)
            return;
        if (!(s->flags8a & 1))
            ctx->self->facing = angle_add(s->facing, 2048);
        anim_end_apply(ctx->self);
        s = ctx->self;
        s32 id = s->anim_id, anim, to;
        if (id < 7522) {
            // ? the original passes stale registers (the caller's s1 / s2) as the animation and the target
            VP_UNPORTED("state_9B_roll: an animation below 7522");
        } else if (id < 7524) {
            anim = 7526;
            to = mem_s32(0x80153C10 + 4 * (((s32)s->dir + 1) & 3));
        } else if (id < 7526) {
            anim = 7527;
            to = mem_s32(0x80153C10 + 4 * (((s32)s->dir - 1) & 3));
        } else {
            // ? the original passes stale registers (the caller's s1 / s2) as the animation and the target
            VP_UNPORTED("state_9B_roll: an animation past 7525");
        }
        wrestler_set_anim(ctx->self, anim, 1);
        s = ctx->self;
        s32 n = s->anim_player[4];  // the animation's frame count
        // ? n == 0 traps (break) in the original
        ctx->self->turn_step = func_8013F67C(to, s->facing) / n;
        s = ctx->self;
        switch (s->dir) {
        case 0:
            s->step_vec.x = 0.0f;
            ctx->self->step_vec.z = (f32)((185.0 - (f64)ctx->self->point_120.z) / (f64)n);
            break;
        case 1:
            s->step_vec.x = (f32)((185.0 - (f64)s->point_120.x) / (f64)n);
            ctx->self->step_vec.z = 0.0f;
            break;
        case 2:
            s->step_vec.x = 0.0f;
            ctx->self->step_vec.z = (f32)((-185.0 - (f64)ctx->self->point_120.z) / (f64)n);
            break;
        case 3:
            s->step_vec.x = (f32)((-185.0 - (f64)s->point_120.x) / (f64)n);
            ctx->self->step_vec.z = 0.0f;
            break;
        default:
            break;
        }
        ctx->self->state_step++;
        return;
    }
    case 2:
        ctx->self->facing = angle_add(w->facing, w->turn_step);
        wrestler_translate(ctx->self, &ctx->self->step_vec);
        keep_in_bounds_self(ctx->self, 2.0f, 0, 0xFFFFE);
        if (ctx->self->anim_frames_left > 0)
            return;
        wrestler_set_anim(ctx->self, ctx->self->anim_id + 2, 1);
        ctx->self->state_step++;
        return;
    case 3:
        move_event(ctx, 0x200);
        return;
    default:
        return;
    }
}

// N64 0x801333C4: states 0x9C / 0x9D, a run off an edge or onto a raised place; the way is read from
// the place bits of flags5c, not the state. Step 0 from 0x08: with flags86 0x4000 the scripted place
// and 6915 (mode 2, place 0x10, straight to step 1 next frame); else a turn of a third of the angle to
// turn_step, aux_timer 0, and with +0x58 bit 0x04 place 0x40 and 8217 / 8219 / 8221 / 8223 by the
// attrs traits (+0x30), else place 0x08 -> 0x30 and 6912. From 0x20: with flags86 0x4000 the scripted
// place and 6917 (0x20 -> 0x10); else the turn, and with +0x58 bit 0x01 place 0x40 and 8207, else
// 0x20 -> 0x18 and 6913. Otherwise: the turn, and with +0x58 bit 0x08 place 0x08 and 8218 / 8220 /
// 8222 / 8224 by the traits, else place 0x20 and 8208. Step 1: flags5c 0x01; the slide (flags86
// 0x4000) or 6 frames of the turn, then step 2, or step 3 when +0x58 is not 0. Step 2: the helper
// 0x8013397C (scale 2.0) and the events. Step 3: the wall slide (4.0) and bounds, the events.
// No Mercy: state_9A_climb (0x8011FDE8). Different code throughout: the branch is on the place bits
// (0x08 / 0x20) and flags86 0x4000, not the state and state_counter 0x01; no zone_info walls, no
// bounds_override sets, no weapon drop, no in-under-the-ropes place changes by frame; the turn adds a
// third of the angle 6 times (No Mercy spreads it over 3 frames); a new step 3; the move_event return
// value is not used (no flags8a 0x8000 landing).
void state_9C_climb(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        u16 place = w->flags5c;
        s32 anim;
        if (place & 0x8) {
            if (w->flags86 & 0x4000) {
                pair_scripted_place(w, nullptr, 0);
                ctx->self->flags5c &= 0xFFF7;
                ctx->self->flags5c |= 0x10;
                wrestler_set_anim(ctx->self, 6915, 2);
                ctx->self->state_step++;
                return;  // step 1 runs from the next frame
            }
            ctx->self->turn_step = func_8013F67C(w->turn_step, w->facing) / 3;
            ctx->self->aux_timer = 0;
            Wrestler *s = ctx->self;
            if (s->state_counter & 4) {  // ? +0x58 used as flag bits
                s->flags5c &= 0xFF87;
                ctx->self->flags5c |= 0x40;
                u32 traits = mem_u32(ctx->self->attrs + 0x30);  // the attribute record's trait bits
                if (traits & 0x68000)
                    anim = 8219;
                else if (traits & 0x10000)
                    anim = 8221;
                else
                    anim = (traits & 0x80000) ? 8223 : 8217;
            } else {
                anim = 6912;
                s->flags5c &= 0xFFF7;
                ctx->self->flags5c |= 0x30;
            }
        } else if (place & 0x20) {
            if (w->flags86 & 0x4000) {
                pair_scripted_place(w, nullptr, 0);
                ctx->self->flags5c &= 0xFFDF;
                ctx->self->flags5c |= 0x10;
                anim = 6917;
            } else {
                ctx->self->turn_step = func_8013F67C(w->turn_step, w->facing) / 3;
                ctx->self->aux_timer = 0;
                Wrestler *s = ctx->self;
                if (s->state_counter & 1) {  // ? +0x58 used as flag bits
                    anim = 8207;
                    s->flags5c &= 0xFF87;
                    ctx->self->flags5c |= 0x40;
                } else {
                    s->flags5c &= 0xFFDF;
                    anim = 6913;
                    ctx->self->flags5c |= 0x18;
                }
            }
        } else {
            ctx->self->turn_step = func_8013F67C(w->turn_step, w->facing) / 3;
            ctx->self->aux_timer = 0;
            Wrestler *s = ctx->self;
            if (s->state_counter & 8) {  // ? +0x58 used as flag bits
                s->flags5c &= 0xFF87;
                ctx->self->flags5c |= 0x8;
                u32 traits = mem_u32(ctx->self->attrs + 0x30);  // the attribute record's trait bits
                if (traits & 0x68000)
                    anim = 8220;
                else if (traits & 0x10000)
                    anim = 8222;
                else if (traits & 0x80000)
                    anim = 8224;
                else
                    anim = 8218;
            } else {
                anim = 8208;
                s->flags5c &= 0xFF87;
                ctx->self->flags5c |= 0x20;
            }
        }
        wrestler_set_anim(ctx->self, anim, 3);
        ctx->self->state_step++;
    }
        [[fallthrough]];
    case 1: {
        ctx->self->flags5c |= 1;
        Wrestler *s = ctx->self;
        if (s->flags86 & 0x4000) {
            if (pair_slide_step(s, nullptr))
                ctx->self->state_step++;
            return;
        }
        ctx->self->facing = angle_add(s->facing, s->turn_step);
        s = ctx->self;
        s->aux_timer = (u16)(s->aux_timer + 1);
        if ((s16)s->aux_timer < 6)
            return;
        s = ctx->self;
        if (s->state_counter != 0)  // ? +0x58 compared whole
            s->state_step += 2;
        else
            s->state_step += 1;
        return;
    }
    case 2:
        state_2F_bleeding(ctx, 2.0f);  // ? misnamed helper: the wall slide (4.0) and bounds at scale 2.0
        move_event(ctx, 0);
        return;
    case 3: {
        u16 mask = (w->dir & 1) ? 3072 : 768;  // the walls along the side faced
        wrestler_move_step_b(w, mask, 4.0f);
        keep_in_bounds_self(ctx->self, 4.0f, mask, 2);
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x8013D764: state 0xA2, a running grapple: kept in bounds by the state table; step 0 style 1
// or 3 by rear (flags78 0x80) against the move (104 the other way), the move's entry +4, if not 0, set
// to 73 / 30 for its rear / front variant, pos moved to the pelvis, and the current animation + the
// style (mode 2). Step 1 the events (0x480).
// No Mercy: state_A0_running_grapple_attacker (0x80129F04). The animation is anim_id + style (No
// Mercy: anim_style(w, style)); no finisher_effects in step 1.
void state_A2_running_grapple_attacker(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 style;
        if (w->move_num == 104)
            style = (w->flags78 & 0x80) ? 3 : 1;
        else
            style = (w->flags78 & 0x80) ? 1 : 3;
        Wrestler *s = ctx->self;
        u32 m = s->move;
        if (mem_s16(m + 4) != 0) {
            if (s->move_num == 104) {
                if (s->flags78 & 0x80)
                    mem_w16(m + 4, 73);
            } else if (!(s->flags78 & 0x80)) {
                mem_w16(m + 4, 30);
            }
        }
        wrestler_move_pos_to_pelvis(ctx->self);
        wrestler_set_anim(ctx->self, ctx->self->anim_id + style, 2);
        ctx->self->state_step++;
        return;
    }
    case 1:
        move_event(ctx, 0x480);
        return;
    default:
        return;
    }
}

// N64 0x8013D880: state 0xA3, taken by a running grapple: kept in bounds by the state table; step 0
// the scripted place against rec_a and its animation + 1 (mode 2); step 1 the slide; step 2 the events
// (0x7A00).
// No Mercy: state_A1_running_grapple_defender (0x8012A034). No finisher_effects in step 2.
void state_A3_running_grapple_defender(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        pair_scripted_place(w, ctx->rec_a, 0);
        wrestler_set_anim(ctx->self, ctx->rec_a->anim_id + 1, 2);
        ctx->self->state_step++;
        w = ctx->self;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(w, nullptr))
            ctx->self->state_step++;
        return;
    case 2:
        move_event(ctx, 0x7A00);
        return;
    default:
        return;
    }
}

// N64 0x8013E35C: the slot the wrestler would overlap after moving by d (it is moved back).
// No Mercy: wrestler_translate_pushed (0x8012BF50). wrestler_move_step here takes no `other` argument
// (w, 0.0, mask 0, exclude, mode 0); the vector's y is not zeroed for a null d nor negated for the move
// back, which changes nothing since this game's wrestler_translate reads only x and z.
s32 wrestler_translate_pushed(Wrestler *w, const Vec3 *d, s32 exclude) {
    Vec3 v;
    if (d) {
        v = *d;  // ? the original copies 16 bytes (one word past the vector); only x and z are read
    } else {
        v.x = 0.0f;
        v.y = 0.0f;  // ? left unset on the stack in the original (not read)
        v.z = 0.0f;
    }
    wrestler_translate(w, &v);
    s32 hit = wrestler_move_step(w, 0.0f, 0, exclude, 0);
    v.x = -v.x;
    v.z = -v.z;
    wrestler_translate(w, &v);
    return hit;
}

// N64 0x8013EA60: the walls the wrestler would touch after moving by d (it is moved back).
// No Mercy: wrestler_translate_bounded (0x8012C884). The move back negates only x and z (y is left
// unset on the stack); this game's wrestler_translate reads only x and z, so no difference in effect.
u16 wrestler_translate_bounded(Wrestler *w, u32 joints, const Vec3 *d) {
    wrestler_translate(w, d);
    u16 dirs = keep_in_bounds(w, nullptr, nullptr, 1.0f, nullptr, nullptr, nullptr, 0, joints, 0);
    Vec3 back;
    back.x = -d->x;
    back.y = 0.0f;  // ? left unset on the stack in the original (not read)
    back.z = -d->z;
    wrestler_translate(w, &back);
    return dirs;
}

// N64 0x80144304: the d-pad as a ring side (0 up, 1 right, 2 down, 3 left), or -1.
// No Mercy: dpad_to_side (0x80132EEC). No difference found.
s32 dpad_to_side(u16 buttons) {
    if (buttons & 0x800) return 0;
    if (buttons & 0x100) return 1;
    if (buttons & 0x400) return 2;
    return (buttons & 0x200) ? 3 : -1;
}

// N64 0x801443C8: the diagonal as a corner (0 up-right, 1 down-right, 2 down-left, 3 up-left), or -1.
// No Mercy: dpad_diagonal_quadrant (0x80132F90). No difference found (the same result, tested as a
// chain of compares).
s32 dpad_diagonal_quadrant(u16 buttons) {
    u16 d = buttons & 0xF00;
    if (d == 0x900) return 0;
    if (d == 0x500) return 1;
    if (d == 0x600) return 2;
    return d != 0xA00 ? -1 : 3;
}

// N64 0x8014A9FC: the dive w may make from the turnbuckle at `o` (0 for none), by w's trait bits
// (attrs +0x34): at a wrestler in state 0x8B before step 3 279 / 280 (traits 0x100000, 0x200000 when
// it has place bit 0x20); at one on the apron (0x10) 263 (traits 0x80); at one with 0x40 when w may not
// act (wrestler_may_act) and faces side 1 or 2, 263; in the ring (0x48) at a downed one 262 if
// allowed, else 261 (traits 0x40), at a standing one 257 if allowed, else 256 (traits 0x20); at one
// with 0x20, 264 at a downed one (traits 0x100), else 263 (traits 0x80).
// No Mercy: climb_check (0x8013A738). The traits are at attrs +0x34 (No Mercy +0x38); a new 263 case
// for a target with place 0x40 while w may not act and faces side 1 / 2 (no trait check); the downed
// test (No Mercy's dive_target_down) is inline: +0x72 bits 0x03 (No Mercy flags80 0xC0) with states
// 71-72 / 96-97 down, 75-78 down unless the move's +0x1C bit 0x800000 (the own move with +0x72 bit
// 0x01, else the opponent's), else flags5c 0x200 (No Mercy flags80 0x08); the "allowed" check is
// 0x800FB940 (No Mercy move_allowed).
s32 climb_check(Wrestler *w, Wrestler *o) {
    u32 traits = mem_u32(w->attrs + 0x34);  // the attribute record's trait bits
    if (o->state == 139 && o->state_step < 3) {  // 0x8B (No Mercy's CarryDefender here)
        u32 bit = (o->flags5c & 0x20) ? 0x200000 : 0x100000;
        if (traits & bit)
            return (bit & 0x200000) ? 280 : 279;
    }
    if ((o->flags5c & 0x10) && (mem_u32(w->attrs + 0x34) & 0x80))
        return 263;
    if ((o->flags5c & 0x40) && !wrestler_may_act(w) && (u32)((u16)w->dir - 1) < 2)
        return 263;
    if (o->flags5c & 0x48) {
        s32 down = 0;
        if (wf<u8>(o, 0x72) & 3) {  // ? +0x72 (No Mercy's flags80 0xC0 here)
            s32 k = (s16)(u16)(o->state - 71);
            if ((u32)k < 27) {
                switch (k) {
                case 0: case 1: case 25: case 26:  // states 71, 72, 96, 97
                    down = 512;
                    break;
                case 4: case 5: case 6: case 7: {  // states 75-78: down unless the move says not
                    u32 m;
                    if (wf<u8>(o, 0x72) & 1) {
                        m = o->move;
                    } else {
                        // the original does not check the slot
                        if ((u32)o->opponent >= 4) VP_UNPORTED("climb_check: opponent slot past the four wrestlers");
                        m = g_wrestlers[o->opponent].move;
                    }
                    if (!(mem_u32(m + 28) & 0x800000))
                        down = 512;
                    break;
                }
                default:
                    break;
                }
            }
        } else if (o->flags5c & 0x200) {
            down = 512;
        }
        if (down) {
            if (func_800FB940(w, o, 262))  // allowed (No Mercy's move_allowed)
                return 262;
            if (mem_u32(w->attrs + 0x34) & 0x40)
                return 261;
        } else {
            if (func_800FB940(w, o, 257))
                return 257;
            if (mem_u32(w->attrs + 0x34) & 0x20)
                return 256;
        }
    }
    if (!(o->flags5c & 0x20))
        return 0;
    s32 down = 0;
    if (wf<u8>(o, 0x72) & 3) {
        s32 k = (s16)(u16)(o->state - 71);
        if ((u32)k < 27) {
            switch (k) {
            case 0: case 1: case 25: case 26:
                down = 512;
                break;
            case 4: case 5: case 6: case 7: {
                u32 m;
                if (wf<u8>(o, 0x72) & 1) {
                    m = o->move;
                } else {
                    // the original does not check the slot
                    if ((u32)o->opponent >= 4) VP_UNPORTED("climb_check: opponent slot past the four wrestlers");
                    m = g_wrestlers[o->opponent].move;
                }
                if (!(mem_u32(m + 28) & 0x800000))
                    down = 512;
                break;
            }
            default:
                break;
            }
        }
    } else if (o->flags5c & 0x200) {
        down = 512;
    }
    if (down)
        return (mem_u32(w->attrs + 0x34) & 0x100) ? 264 : 0;
    return (mem_u32(w->attrs + 0x34) & 0x80) ? 263 : 0;
}

// N64 0x8014F9D8: after a move (settle): clears flags88 0x01, takes the ring zone from point_120,
// faces the zone's side-back angle (table 0x80153C20 by zone) and snaps to point_120's x/z, with the
// zone's side pinned to +-265 (zone 0: z = 265, 1: x = 265, 2: z = -265, 3: x = -265).
// No Mercy: settle_zone (0x8013F8E4). No difference found.
void settle_zone(Wrestler *w) {
    w->flags88 &= 0xFFFE;
    w->ring_zone = (s16)ring_zone_of(&w->point_120);
    // The facing index is the s16 of ring_zone_of's return (sll 16 / sra 14), the stored zone.
    w->facing = mem_s32(0x80153C20 + 4 * (s32)w->ring_zone);  // No Mercy's side_back table
    w->pos.x = w->point_120.x;
    w->pos.z = w->point_120.z;
    switch (w->ring_zone) {  // re-read as s16 from +0x82
    case 0: w->pos.z = 265.0f; break;   // 0x43848000
    case 1: w->pos.x = 265.0f; break;
    case 2: w->pos.z = -265.0f; break;  // 0xC3848000
    case 3: w->pos.x = -265.0f; break;
    default: break;
    }
}

// N64 0x801214E0: states 0x15 / 0x16, run into the corner (7215), turning toward the facing of the
// side w->dir (the 0x80153C20 table) over 5 frames. A mash (A, B, L, R; one try, not when the opponent
// is in a finisher mode and w is not) rolls chance_roll kind 3 to stay up. At the animation's end:
// stayed up 7217 (0x15) / 7214 (0x16) into step 3, else 7216 (0x15) / 7213 (0x16) into step 2 (the
// time down: move_event 0x24C, then the escape time and the mash count reset). Step 3: move_event 0x45.
// No Mercy: state_15_run_into_corner (0x800E6424). Handles two states, with animation ids by state;
// the turn target is the table angle 0x80153C20[dir & 3] (No Mercy: the angle of the zone_info
// vector) through func_8013F67C, divided by 5 and applied while count_timer < 6 (No Mercy / 6, < 7);
// no landing sound at the animation's end; move_event bits 0x24C / 0x45 as No Mercy.
void state_15_run_into_corner(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 7215, 3);
        // ? dir is read as u16 here (lhu), types.h has s16; masked with 3 so the sign does not matter
        s32 a = func_8013F67C(mem_s32(0x80153C20 + 4 * ((u16)w->dir & 3)), w->facing);
        w->count_timer = 0;
        w->state_step++;
        w->turn_step = a / 5;
        [[fallthrough]];
    }
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 6)
            w->facing = angle_add(w->facing, w->turn_step);
        if (!(w->flags86 & 0x80) && ((w->flags_ee & 4) || !(ctx->rec_a->flags_ee & 4))) {
            // ? +0x58 (types.h: state_counter) is used as flag bits: 0x01 tried, 0x02 stayed up
            if (!(w->state_counter & 1) && (ctx->pressed & 0xC030)) {
                w->state_counter |= 1;
                if (chance_roll(w, nullptr, 3))
                    w->state_counter |= 2;
            }
        }
        if (w->anim_frames_left > 0)
            return;
        {
            s32 a;
            if (w->state_counter & 2) {
                a = (w->state == 21) ? 7217 : 7214;
                w->state_step = 3;
            } else {
                a = (w->state == 21) ? 7216 : 7213;
                w->state_step++;
            }
            wrestler_set_anim(w, a, 3);
        }
        return;
    case 2:
        if (move_event(ctx, 0x24C)) {
            w->escape = (s16)func_80125B08(w, nullptr, 4);  // No Mercy's escape_time(w, nullptr, 4)
            mash_count(w, 0, 0);
        }
        return;
    case 3:
        move_event(ctx, 0x45);
        return;
    default:
        return;
    }
}

// N64 0x801216FC: state 0x17, knocked out by the run: step 0 plays 7920, step 1 waits for its end
// (move_event 0xA4D).
// No Mercy: state_16_run_knockout_fall (0x8010E9AC). Stepped: the animation is set once in step 0
// and move_event runs from step 1 (No Mercy sets the animation and calls move_event every frame);
// the animation is 7920 (No Mercy 12625); bits 0xA4D as No Mercy.
void state_17_run_knockout_fall(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0:
        wrestler_set_anim(ctx->self, 7920, 3);
        ctx->self->state_step++;
        return;
    case 1:
        move_event(ctx, 0xA4D);
        return;
    default:
        return;
    }
}

// N64 0x80123004: from run_start: running at side w->dir from close to it, facing away from it. In
// the ring (flags5c 0x08): past 150 along dir (z for 0 / 2, x for 1 / 3) and within 967 of the side's
// angle (0x80153C20[dir]). Otherwise, or failing that, in the 0x40 place (flags5c): only toward dir
// 2, with z < 310 and within 967 of 0x80153C20[2].
// No Mercy: run_toward_ropes_check (0x80110308). The ring test is flags5c 0x08 (No Mercy location
// 0x01); a second test No Mercy does not have: in the 0x40 place, dir 2 and z < 310, against the
// table's entry 2; a failed ring test falls through to it instead of returning 0.
s32 run_toward_ropes_check(Wrestler *w) {
    if (w->flags5c & 0x08) {
        s32 near = 0;
        switch (w->dir) {
        case 0: near = 150.0 < (f64)w->pos.z; break;
        case 1: near = 150.0 < (f64)w->pos.x; break;
        case 2: near = (f64)w->pos.z < -150.0; break;
        case 3: near = (f64)w->pos.x < -150.0; break;
        default: break;
        }
        if (near && abs_i(func_8013F67C(mem_s32(0x80153C20 + 4 * w->dir), w->facing)) < 967)
            return 1;
    }
    if (!(w->flags5c & 0x40))
        return 0;
    if (w->dir != 2)
        return 0;
    if (!((f64)w->pos.z < 310.0))
        return 0;
    return abs_i(func_8013F67C(mem_s32(0x80153C28), w->facing)) < 967;
}

// N64 0x801375E4: state 0x08, a running weapon strike: 7825 with generic move 42 when flags_ef bit
// 0x02, else 7821 with move 41; strike_hit_test kind 3, strike_land 0x400 on the one hit; slides
// (scale 2), func_80135E90, move_event 0.
// No Mercy: state_08_run_weapon_strike (0x801240F4). The animation and move come from flags_ef 0x02
// (two fixed pairs) where No Mercy plays 12492 + 5 x wrestler_move_anim with move 109; the frame's
// movement is wrestler_slide(2.0) and func_80135E90 where No Mercy calls strike_keep_in_bounds.
void state_08_run_weapon_strike(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 anim, move;
        if (ctx->self->flags_ef & 2) {  // ? +0x70 bit 0x02 (a weapon kind; bit 0x01 is holding one)
            anim = 7825;
            move = 42;
        } else {
            anim = 7821;
            move = 41;
        }
        wrestler_set_anim(ctx->self, anim, 1);
        wrestler_set_generic_move(ctx->self, move);
        ctx->self->state_step++;
        [[fallthrough]];
    }
    case 1: {
        s32 t = strike_hit_test(ctx->self, 3);
        if (t != -1) {
            ctx->self->state_step++;
            // the original does not check the slot
            if ((u32)t >= 4) VP_UNPORTED("strike_hit_test slot out of range");
            strike_land(ctx->self, &g_wrestlers[t], 0x400);
        }
        [[fallthrough]];
    }
    case 2:
        wrestler_slide(ctx->self, 2.0f);
        func_80135E90(ctx->self);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x801409B0: the common end of a move's animation (once anim_frames_left < 2), by `bits`: 0x40
// generic move 0x80154340[bits & 0x3F] and func_801256C4(self, rec_a, self); 0x2000 func_801256C4
// on the opponent (or with 0x4000 on itself) and apply_damage(.., 2) when the move's attribute bit
// 0x04000000 is set and w is not in the 0x40 place; 0x400 move_chain_check (a chain returns 1 at
// once); 0x80 a statistic (kind bits & 0x3F; 0x100 for the opponent); then anim_end_apply and
// wrestler_unpair; 0x200 wrestler_settle_pose (with 0x800 move_aftermath_check), else state 0x33
// keeping +0x58 bit 0x200. Returns 1 when the animation ended.
// No Mercy: move_event (0x8012F660). 0x40 is one func_801256C4(self, rec_a, self) where No Mercy
// calls hit_move_copy(w, w) and apply_damage(rec_a, w); 0x2000 is func_801256C4(rec_a, rec_a, self) /
// func_801256C4(self, self, rec_a) (No Mercy hit_move_copy + apply_damage), followed by an
// apply_damage(x, 2) No Mercy does not have, gated by flags5c 0x40 and the move's +0x1C bit
// 0x04000000; stats_count takes 2 arguments (No Mercy also passes the opponent record); the flag
// kept across state 0x33 is +0x58 0x200 (No Mercy flags8e 0x40); the generic move table is
// 0x80154340 (No Mercy 0x8014DB00).
s32 move_event(WrestlerCtx *ctx, u32 bits) {
    Wrestler *w = ctx->self;
    if (!(w->anim_frames_left < 2))
        return 0;
    if (bits & 0x40) {
        wrestler_set_generic_move(w, mem_u8(0x80154340 + (bits & 0x3F)));
        func_801256C4(ctx->self, ctx->rec_a, ctx->self);
    }
    if (bits & 0x2000) {
        if (bits & 0x4000) {
            func_801256C4(ctx->rec_a, ctx->rec_a, ctx->self);
            // ? the place test is on self, the move attribute on rec_a's move
            if (!(ctx->self->flags5c & 0x40) && (mem_u32(ctx->rec_a->move + 0x1C) & 0x04000000))
                apply_damage(ctx->self, 2);
        } else {
            func_801256C4(ctx->self, ctx->self, ctx->rec_a);
            if (!(ctx->self->flags5c & 0x40) && (mem_u32(ctx->self->move + 0x1C) & 0x04000000))
                apply_damage(ctx->rec_a, 2);
        }
    }
    if ((bits & 0x400) && move_chain_check(ctx))
        return 1;
    if (bits & 0x80)
        stats_count((bits & 0x100) ? ctx->rec_a : ctx->self, (s32)(bits & 0x3F));
    anim_end_apply(ctx->self);
    wrestler_unpair(ctx->self);
    if (bits & 0x200) {
        wrestler_settle_pose(ctx->self);
        if (bits & 0x800)
            move_aftermath_check((bits & 0x1000) ? ctx->rec_a : ctx->self, ctx->rec_a, ctx->self, 2);
        return 1;
    }
    w = ctx->self;
    // ? +0x58 (types.h: state_counter) as flag bits: 0x200 (a dodged striker) survives the settle
    if (w->state_counter & 0x200) {
        wrestler_set_state_now(w, 51);  // 0x33 settle
        ctx->self->state_counter |= 0x200;
        return 1;
    }
    wrestler_set_state_now(w, 51);  // 0x33 settle
    return 1;
}

// N64 0x8014133C: at the end of an animation: end_pose = the animation's end pose (anim_player +7),
// facing += its turn (the word at anim_player +0), then pose_is_lying and anim_end_height.
// No Mercy: anim_end_apply (0x8012FFF0). No difference found (the turn is read straight from the
// anim player's first word where No Mercy calls anim_turn).
void anim_end_apply(Wrestler *w) {
    w->end_pose = w->anim_player[7];
    u32 turn = (u32)w->anim_player[0] << 24 | (u32)w->anim_player[1] << 16 |
               (u32)w->anim_player[2] << 8 | w->anim_player[3];
    w->facing = angle_add(w->facing, (s32)turn);
    pose_is_lying(w);
    anim_end_height(w);
}

// N64 0x80141384: after an animation, the height by its end place (anim_player +6): 2 -> 0, 1 / 3 /
// 7 -> 90, anything else unchanged; then anim_end_location.
// No Mercy: anim_end_height (0x80130038). No final test of end place 0 (No Mercy then sets the
// height to 0 or 90 by location 0x04).
void anim_end_height(Wrestler *w) {
    switch (w->anim_player[6]) {
    case 2:
        w->pos.y = 0.0f;  // stored as the integer word 0
        break;
    case 1: case 3: case 7:
        w->pos.y = 90.0f;
        break;
    default:
        break;
    }
    anim_end_location(w);
}

// N64 0x80143B00: where a line from p at `angle` meets the rope square (x / z +-230): writes x and z
// to *out (when given) and returns that point's ring zone.
// No Mercy: side_point (0x80132700). The point's y is never set (No Mercy sets 90): only x and z are
// written to *out, and ring_zone_of reads only x and z.
s32 side_point(const Vec3 *p, s32 angle, Vec3 *out) {
    Vec3 hit;  // ? hit.y is left unset (stack), as the original; nothing reads it
    if (angle == 0) {
        hit.x = p->x;
        hit.z = 230.0f;
    } else if (angle == 1024) {
        hit.x = 230.0f;
        hit.z = p->z;
    } else if (angle == 2048 || angle == -2048) {
        hit.x = p->x;
        hit.z = -230.0f;
    } else if (angle == -1024) {
        hit.x = -230.0f;
        hit.z = p->z;
    } else {
        f32 zline = (u32)(angle + 1023) < 2047 ? 230.0f : -230.0f;
        f32 t = absf(zline - p->z);
        t = absf(t / cosf_n64(angle_to_float(angle)));
        f32 x = t * sinf_n64(angle_to_float(angle)) + p->x;
        if (-230.0 <= (f64)x && (f64)x <= 230.0) {
            hit.x = x;
            hit.z = zline;
        } else {
            f32 xline = angle < 0 ? -230.0f : 230.0f;
            t = absf(xline - p->x);
            t = absf(t / sinf_n64(angle_to_float(angle)));
            f32 z = t * cosf_n64(angle_to_float(angle)) + p->z;
            hit.x = xline;
            hit.z = z;
        }
    }
    if (out) {
        out->x = hit.x;
        out->z = hit.z;
    }
    return ring_zone_of(&hit);  // reads x and z only (vec_xz_angle)
}

// N64 0x8014BDFC: state 0x81, the running flying move (278) off the run to a corner: step 0 runs
// (corner_run_step) until it takes off, starts move 278 with anim_style 0 (end place forced to 7 in
// the 0x40 place). Step 1 clears the slot's frame bit and tries special_move_kind (a hit counts a
// statistic and goes to step 2). Steps 1-2: past anim_player +9 a slide (scale by the frames left,
// lying sets flags8a 0x6000), aerial_step 1. At the end: a hit (step 2) settles in 0x33; a miss (step
// 1) adds the move's spirit, a lying landing hurts itself (generic move 35), wrestler_settle_pose.
// No Mercy: state_78_running_move (0x8013B9E0). No flags_ea reset at the start; sets anim_player +6
// = 7 in the 0x40 place; the frame bit is cleared only in step 1 and unconditionally (No Mercy every
// frame of steps 1-2 unless flags_ea 8); a hit is the step reached (No Mercy flags_ea 8) and always
// counts a statistic; a slide past anim_player +9 replaces No Mercy's aerial_height(w, 0); the miss
// ending is inline (spirit, generic move 35 + func_801256C4, settle pose) where No Mercy calls
// special_move_land; stats_count takes 2 arguments.
void state_81_running_move(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0:
        if (corner_run_step(ctx)) {
            wrestler_start_move(ctx->self, ctx->slot, 278);
            wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 1);
            Wrestler *w = ctx->self;
            if (w->flags5c & 0x40)
                w->anim_player[6] = 7;  // the end place
            w->state_step++;
        }
        return;
    case 1:
        // 0x80174EF4: the frame bits (No Mercy's g_frame_bits); 0x801543BC: the per-slot bits
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        // ? a2 is not set: the kind is the caller's leftover register; move 278 makes it 9 inside
        if (special_move_kind(ctx->self, ctx->rec_a, 1)) {
            stats_count(ctx->self, 0);
            ctx->self->state_step++;
        }
        [[fallthrough]];
    case 2: {
        Wrestler *w = ctx->self;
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
        aerial_step(ctx->self, ctx->rec_a, 1);
        if (ctx->self->anim_frames_left > 0)
            return;
        anim_end_apply(ctx->self);
        w = ctx->self;
        if (w->state_step == 1) {  // missed
            wrestler_add_spirit(w, mem_s8(w->move + 0x18));  // the move's spirit (record +0x18)
            if (pose_is_lying(w)) {
                wrestler_set_generic_move(w, 35);
                func_801256C4(w, w, w);
            }
            wrestler_settle_pose(w);
            return;
        }
        wrestler_set_state_now(w, 51);  // 0x33 settle
        return;
    }
    default:
        return;
    }
}

// N64 0x8014C1B4: state 0x7A, a running move at a target off the side (move_num; 267 straight to step
// 4, else the take-off anim_style 0, then anim_style 1). Step 2: clears the slot's frame bit; from
// anim_player +8 flags5c 0x20 replaces 0x08; special_move_kind (a hit counts a statistic, step 3);
// unless the end place (anim_player +6) is 2, flags5c 0x08 replaces 0x20. Steps 2-3: flags8a 0x40
// and func_80134AA0(1, 0x400) until anim_player +9; from there end place 2 slides (as state 0x81)
// and keeps in bounds with mask 0, else keeps in bounds with mask 3072 / 768 by +0x92 bit 0. At the
// end: a hit (step 3) settles in 0x33; a miss (step 2) the move's spirit, a lying landing hurts itself,
// wrestler_settle_pose. Step 4 (move 267): the bounds unless end place 2, move_event 0x2000.
// No Mercy: state_71_running_target_move (0x8013BB78). No flags_ea reset and no climb_target /
// bounds_override setup in step 0; the frame bit is cleared in step 2 only and unconditionally; the
// place flags are flags5c 0x08 / 0x20 (No Mercy location 0x01 / 0x04, set at its hit window from
// AP_HIT_FROM, here anim_player +8); a hit is the step reached (No Mercy flags_ea 8) and always counts
// a statistic; past anim_player +9 end place 2 slides instead of aerial_height, and the other places
// call keep_in_bounds_self(4.0, 3072 / 768, 0xFFFFE) alone where No Mercy steps toward climb_target
// (wrestler_move_step_b) and then keeps in bounds with mask 0; step 4 likewise; the miss ending is
// inline where No Mercy calls special_move_land; stats_count takes 2 arguments.
void state_7A_running_target_move(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0: {
        Wrestler *w = ctx->self;
        wrestler_start_move(w, ctx->slot, w->move_num);
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 1);
        w = ctx->self;
        if (w->move_num == 267)
            w->state_step = 4;
        else
            w->state_step++;
        return;
    }
    case 1:
        if (ctx->self->anim_frames_left > 0)
            return;
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 1), 1);
        ctx->self->state_step++;
        return;
    case 2: {
        // 0x80174EF4: the frame bits (No Mercy's g_frame_bits); 0x801543BC: the per-slot bits
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        Wrestler *w = ctx->self;
        if (!(w->anim_frame < (s32)w->anim_player[8])) {
            w->flags5c &= 0xFFF7;
            ctx->self->flags5c |= 0x20;
        }
        // ? a2 is not set: the kind is the caller's leftover register (special_move_kind replaces it
        // for the moves it knows)
        if (special_move_kind(ctx->self, ctx->rec_a, 1)) {
            stats_count(ctx->self, 0);
            ctx->self->state_step++;
        }
        w = ctx->self;
        if (w->anim_player[6] != 2) {
            w->flags5c &= 0xFFDF;
            ctx->self->flags5c |= 0x08;
        }
        [[fallthrough]];
    }
    case 3: {
        ctx->self->flags8a |= 0x40;
        func_80134AA0(ctx->self, 1, 0x400);  // No Mercy: run_collide_check(w, 0x400)
        Wrestler *w = ctx->self;
        if (!(w->anim_frame < (s32)w->anim_player[9])) {
            w->flags8a &= 0xFFBF;
            w = ctx->self;
            if (w->anim_player[6] == 2) {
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
                keep_in_bounds_self(ctx->self, 4.0f, 0, 0xFFFFE);
            } else {
                // ? +0x92 bit 0 picks the bounds mask (No Mercy's run_target bit 0 picked climb_target)
                keep_in_bounds_self(w, 4.0f, (wf<u16>(w, 0x92) & 1) ? 3072 : 768, 0xFFFFE);
            }
            w = ctx->self;
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w = ctx->self;
        if (w->state_step == 2) {  // missed
            wrestler_add_spirit(w, mem_s8(w->move + 0x18));  // the move's spirit (record +0x18)
            if (pose_is_lying(w)) {
                wrestler_set_generic_move(w, 35);
                func_801256C4(w, w, w);
            }
            wrestler_settle_pose(w);
            return;
        }
        wrestler_set_state_now(w, 51);  // 0x33 settle
        return;
    }
    case 4: {
        Wrestler *w = ctx->self;
        if (w->anim_player[6] != 2)
            keep_in_bounds_self(w, 4.0f, (wf<u16>(w, 0x92) & 1) ? 3072 : 768, 0xFFFFE);
        move_event(ctx, 0x2000);
        return;
    }
    default:
        return;
    }
}

// N64 0x800F50E0: state 0x1E, the runner going over someone ducking it at L (0x1D): 7124, flags86
// 0x1A0, generic move 43 and its hit (func_801256C4), running on; at the animation's end back to the run
// (0x03 step 2), the rebound count kept if it had a run going.
// No Mercy: state_1E_run_hop_over (0x800E7658). The first call is func_801509CC(w) with no second
// argument (No Mercy weapon_release(w, 0)); animation 7124 (No Mercy 11978); generic move 43 (No Mercy
// 31); one call func_801256C4(w, rec_a, w) where No Mercy calls hit_move_copy(w, w) then
// apply_damage(rec_a, w). Otherwise the same.
void state_1E_run_hop_over(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        func_801509CC(w);
        wrestler_set_anim(w, 7124, 2);
        w->flags86 |= 0x1A0;
        wrestler_set_generic_move(w, 43);
        func_801256C4(w, ctx->rec_a, w);  // the hop's hit (No Mercy's hit_move_copy + apply_damage)
        w->state_step++;
        [[fallthrough]];
    case 1:
        run_step(ctx, 1);
        if (w->anim_frames_left > 0)
            return;
        w->flags86 &= 0xFEFF;
        if (w->run_timer > 0)
            w->flags86 &= 0xFF7F;
        else
            w->rebound_count = 0;
        w->run_timer = (s16)(w->run_timer + 1);
        wrestler_set_state_now(w, 3);  // run
        w->state_step = 2;
        w->flags_f0 &= 0xFD;
        return;
    default:
        return;
    }
}

// N64 0x8012F7C4: states 0x0D and 0x0F, the attacker's side of a shove from a lock-up. Step 0: the
// distance to the other (func_8013F880) kept by slot at 0x8015DBF0, and the animation by state and
// +0x58: 0x0D 8229 (0x01) / 8225 (0x08) / 7207, 0x0F 8231 (0x02) / 8227 (0x10) / 7209, mode 2. Step
// 1 (and step 0 on): while count_timer, counted down, stays >= 0 it moves by step_vec, turns by
// turn_step, turns the other to face it and puts the other's x / z that distance ahead of it; then
// pair_follow (4.0, mask 0xC00 with dir bit 0x01, else 0x300) and the events. Other steps do nothing.
// No Mercy: state_0D_shove (0x8011B5B0). Much shorter: no places, no bounds_override sets, no copying
// of state_counter / flags78 to the other, no pair_scripted_place / pair_slide_step; the distance is
// kept in a table by slot (No Mercy's hold_dist field); the motion is a step_vec / turn_step slide
// with count_timer counted down (No Mercy slides with pair_slide_step) and the other is placed with
// point_at_offset straight into its pos x / z (No Mercy a vec_sub and wrestler_translate); the
// pair_follow scale is always 4.0 with a mask 0xC00 / 0x300 by dir bit 0x01 (No Mercy 12.0 / 4.0 by
// place, mask 0); steps other than 0 and 1 return at once (No Mercy step 2 follows and runs the events).
void state_0D_shove(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        // 0x8015DBF0: the hold distance by slot (No Mercy's hold_dist)
        mem_wf32(0x8015DBF0 + 4u * (u32)ctx->slot, func_8013F880(&w->pos, &ctx->rec_a->pos, nullptr));
        u16 c = w->state_counter;
        s32 a;
        if (w->state == 13) {  // 0x0D
            if (c & 1)
                a = 8229;
            else if (c & 8)
                a = 8225;
            else
                a = 7207;
        } else {  // 0x0F
            if (c & 2)
                a = 8231;
            else if (c & 0x10)
                a = 8227;
            else
                a = 7209;
        }
        wrestler_set_anim(w, a, 2);
        w->state_step++;
        [[fallthrough]];
    }
    case 1: {
        w->count_timer--;
        if ((s16)w->count_timer >= 0) {
            wrestler_translate(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);
            ctx->rec_a->facing = angle_add(w->facing, 2048);  // the other faces it
            // y is never written in the original (point_at_offset reads only x and z)
            Vec3 off = {0.0f, 0.0f, mem_f32(0x8015DBF0 + 4u * (u32)ctx->slot)};
            point_at_offset(&w->pos, &off, w->facing, &ctx->rec_a->pos);
        }
        pair_follow(w, ctx->rec_a, nullptr, 4.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

}  // namespace vpw2
