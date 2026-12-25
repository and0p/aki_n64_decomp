// vp_run.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_run.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F597C: state 0x33: after an animation, step 0 plays the idle for the end pose
// (anim_player[7]), step 1 picks the next state from it.
// - Poses 0 / 1: weapon (+0x70 bit 0) anim_pick 1, on the apron (place_action_flags 0x10) apron_settle_on_side
//   and 6808, else 7826; step 1 with +0x58 0x200 plays 7871 into 0x53 step 5, else standing.
// - Pose 2: 7570 into 0x52 / 0x51 step 2.
// - Pose 3: 0x36 at once.
// - Pose 4: on the apron apron_settle_on_side and 7865 into 0x35, else 7826.
// - Pose 9: 7387 into 0x0A step 3.
// - Pose 12: the opponent's misc_flags 0x200, anim_pick 5, into 0xA9.
// - Poses 20-47: the 0x801542D8 table into 0x52 / 0x51.
// - Anything else: 7826 into standing.
// No Mercy: state_30_settle (0x800E7CA0).
// - No ladder check at the start (No Mercy goes to the ladder states with location 8).
// - Poses 13 and 49 are not in the standing group (they take the default, 7826 and standing).
// - No cage (location 0x400) branch, so the animation mode is only 0 / 1 (No Mercy 0 / 9 / 1).
// - The standing fallback is the one animation 7826 where No Mercy picks by pose 1 or not (12519 /
//   12745), in pose 0 / 1 off the apron, pose 4 off the apron and out-of-range poses alike.
void state_33_settle(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->place_action_flags |= place_action_flags::Busy;
    if (w->state_step == 0) {
        u8 pose = w->anim_player[7];  // the pose class the animation ends in (No Mercy's AP_END_POSE)
        w->end_pose = pose;
        s32 anim;
        s8 signed_pose = (s8)pose;
        switch ((u32)(s32)signed_pose < 13 ? signed_pose : -1) {
        case 0: case 1:
            if (w->weapon_flags & weapon_flags::HoldingWeapon) {  // holding a weapon (No Mercy's weapon_flags 0x01)
                anim = anim_pick(ctx, 1, 0);
            } else if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
                apron_settle_on_side(w);
                anim = 6808;
            } else {
                anim = 7826;
            }
            break;
        case 2:
            anim = 7570;
            break;
        case 3:
            wrestler_set_state_now(w, state::OffBalance);  // 0x36 (No Mercy's OffBalance here)
            return;
        case 4:
            if (w->place_action_flags & place_action_flags::OnApron) {
                apron_settle_on_side(w);
                anim = 7865;
            } else {
                anim = 7826;
            }
            break;
        case 9:
            anim = 7387;
            break;
        case 12:
            ctx->rec_a->misc_flags |= misc_flags::ForcedStayDown;
            anim = anim_pick(ctx, 5, 0);
            break;
        default: {
            u8 end_pose = w->end_pose;
            if ((u32)(end_pose - 20) < 28) {
                if (end_pose & 1)
                    w->pose_flags |= pose_flags::FaceDown;
                else
                    w->pose_flags &= (u16)~pose_flags::FaceDown;
                anim = mem_s16(A_LYING_ANIMS + 2 * (s32)(s8)w->end_pose);  // the get-up / crouch idles by pose
            } else {
                anim = 7826;
            }
            break;
        }
        }
        wrestler_set_anim(w, anim, (w->place_action_flags & place_action_flags::OnApron) == 0);
        w->state_step++;
        return;
    }
    if (w->state_step != 1)
        return;
    s8 signed_pose = (s8)w->end_pose;
    switch ((u32)(s32)signed_pose < 13 ? signed_pose : -1) {
    case 0: case 1:
        // ? +0x58 (types.h: scratch_flags) is tested as a flag word: bit 0x200 is set by state 0x03's
        // dodge on the striker, the place of No Mercy's contact_flags 0x40.
        if (w->scratch_flags & scratch_flags::StrikeDodged) {
            wrestler_set_anim(ctx->self, 7871, 3);
            wrestler_set_state_now(w, state::GrappleAttempt);  // 0x53 (No Mercy's GrappleAttempt here)
            w->state_step = 5;
        } else {
            wrestler_set_state_now(w, state::Standing);  // standing
        }
        break;
    case 2:
        if (w->pose_flags & pose_flags::SettleGetUp) {
            wrestler_set_state_now(w, state::GetUp);  // 0x52 (No Mercy's GetUp here)
            w->count_timer = 60;
        } else {
            wrestler_set_state_now(w, state::CrouchAfterGetUp);  // 0x51 (No Mercy's CrouchAfterGetUp here)
        }
        w->state_step = 2;
        break;
    case 3:
        wrestler_set_state_now(w, state::OffBalance);  // 0x36 (No Mercy's OffBalance here)
        break;
    case 4:
        wrestler_set_state_now(w, state::Dazed);  // 0x35 (No Mercy's Dazed here)
        break;
    case 9:
        wrestler_set_state_now(w, state::TurnbucklePerch);  // 0x0A (No Mercy's TurnbucklePerch here)
        w->state_step = 3;
        w->count_timer = 0;
        w->aux_timer = 0;
        break;
    case 12:
        wrestler_set_state_now(w, state::RunToSidePoint);  // 0xA9 (No Mercy's RunToSidePoint here)
        break;
    default:
        if ((u32)(w->end_pose - 20) < 28)
            wrestler_set_state_now(w, (w->pose_flags & pose_flags::SettleGetUp) ? state::GetUp : state::CrouchAfterGetUp);
        else
            wrestler_set_state_now(w, state::Standing);  // standing
        break;
    }
    w->pose_flags &= (u16)~pose_flags::SettleGetUp;
}

// N64 0x800F88BC: state 0xA0, leapfrog over a downed wrestler ahead (runner_slot): kept in bounds
// every frame first.
// - Step 0: plays 7191, adds the jump's length (anim_player[4]) to the downed one's escape unless its
//   +0x58 bit 0x02, faces turn_step.
// - Then (steps 0 and 1): the pushed move, sliding 4, or 8 from frame 14 when pushed into someone with
//   place_action_flags 0x200, and the events.
// No Mercy: state_9E_leapfrog (0x800EAD70).
// - keep_in_bounds_self runs at the start of the frame, not the end, and only that for steps past 1.
// - The pushed result is not checked against 4 before indexing the wrestlers.
void state_A0_leapfrog(WrestlerCtx *ctx) {
    keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 7191, 3);
        Wrestler *downed = &g_wrestlers[w->runner_slot];
        if (!(downed->scratch_flags & 2))
            downed->escape = (s16)(downed->escape + w->anim_player[4]);  // + the frame count
        w->facing = w->turn_step;
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        s32 pushed_slot = wrestler_probe_contact(w, nullptr, -1);
        if (pushed_slot != -1) {
            // ? the asm indexes the wrestlers with pushed_slot unchecked (No Mercy tests it < 4)
            if (pushed_slot < 0 || pushed_slot >= 4)
                VP_UNDECOMPILED("state_A0_leapfrog: pushed into a slot past the four wrestlers");
            if (!(g_wrestlers[pushed_slot].place_action_flags & place_action_flags::Down))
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
// is the one down, its escape gets the jump's length as 0xA0); place_action_flags 0x800, kept in bounds first.
// - At the end with C-down held: the run on (anim_pick 5, state 0x03 step 2), else anim_pick 6.
// - Step 2: slides 12, is kept in bounds again, and runs the events.
// No Mercy: state_9F_run_dodge (0x800EAEDC).
// - keep_in_bounds_self runs at the start of every frame (No Mercy: at the end), and step 2 calls it a
//   second time after the slide.
// - The pushed result is not checked against 4 before indexing the wrestlers (No Mercy slides when the
//   pushed slot >= 4).
void state_A1_run_dodge(WrestlerCtx *ctx) {
    ctx->self->place_action_flags |= place_action_flags::Running;
    keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    Wrestler *w = ctx->self;
    if (w->state_step == 1) {
        s32 pushed_slot = wrestler_probe_contact(w, nullptr, -1);
        if (pushed_slot != -1) {
            // ? the asm indexes the wrestlers with pushed_slot unchecked (No Mercy slides when it is >= 4)
            if (pushed_slot < 0 || pushed_slot >= 4)
                VP_UNDECOMPILED("state_A1_run_dodge: pushed into a slot past the four wrestlers");
            if (!(g_wrestlers[pushed_slot].place_action_flags & place_action_flags::Down))
                wrestler_slide(w, 4.0f);
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (ctx->buttons & btn::CDown) {  // C-down held
            wrestler_set_anim(w, anim_pick(ctx, 5, 0), 3);
            wrestler_set_state_now(w, state::Running);  // run
            w->state_step = 2;
            w->reversal_flags &= (u8)~reversal_flags::MoveReversal;
            return;
        }
        wrestler_set_anim(w, anim_pick(ctx, 6, 0), 1);
        w->state_step++;
    } else if (w->state_step < 2) {
        if (w->state_step != 0)
            return;
        wrestler_set_anim(w, 7192, 3);
        Wrestler *downed = &g_wrestlers[w->runner_slot];
        if (!(downed->scratch_flags & 2))
            downed->escape = (s16)(downed->escape + w->anim_player[4]);  // + the frame count
        w->state_step++;
    } else if (w->state_step == 2) {
        wrestler_slide(w, 12.0f);
        keep_in_bounds_self(w, 1.0f, 0, 2);
        move_event(ctx, 0);
    }
}

// N64 0x80121764: slumped in a corner after being run into it (ids +1 when pose_flags bit 0).
// - Turns to the corner's facing in 7250, then 7252 and generic move 13 hit once it ends.
// - Slumped in 7256, held by the escape count (frame_flags 0x05) until recover_tick lets it stand in
//   7258 (mode 0).
// - Once the match is over (0x80175791 0x40) the fall's winner (end_flags 4) rises at once: 7258, mode 2.
// - run_flags 0x40 with pose_flags bit 0 clear instead plays 7260 and slides out at 4.0 in step 6.
// No Mercy: state_18_corner_slump (0x8010E9E8).
// - The step-1 hit is one call, apply_damage(w, rec_a, w) (No Mercy: hit_move_copy(w, w) then
//   apply_damage(rec_a, w)), and wrestler_set_step gets -1 (next step) where No Mercy passes 2.
// - The escape time is escape_time(w, 0, 2) (No Mercy escape_time).
void state_18_corner_slump(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 angle = corner_place(w, w->dir, 0);
        wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) | 0x1C52, 2);  // 7250 / 7251
        if (!wrestler_turn_toward(w, angle, 341, 0))
            return;
        if ((w->pose_flags & pose_flags::FaceDown) || !(w->run_flags & run_flags::StrongWhip)) {
            wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) | 0x1C54, 2);  // 7252 / 7253
            w->state_step++;
        } else {
            wrestler_set_anim(w, 7260, 2);
            w->state_step = 6;
        }
        return;
    }
    case 1:
        w->frame_flags |= frame_flags::CornerSlumped;
        if (w->anim_frames_left <= 0) {
            wrestler_set_generic_move(w, 13);
            apply_damage(w, ctx->rec_a, w);  // the hit (No Mercy: hit_move_copy + apply_damage)
            wrestler_set_step(w, -1);  // the next step
        }
        return;
    case 2:
        w->escape = (s16)escape_time(w, nullptr, 2);  // the escape time (No Mercy's escape_time)
        w->fall_chance = 0;
        mash_count(w, 0, 0);
        w->state_step++;
        [[fallthrough]];
    case 3:
        corner_place(w, w->dir, 1);
        wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) | 0x1C58, 0);  // 7256 / 7257
        w->fall_chance++;
        w->state_step++;
        [[fallthrough]];
    case 4:
        w->frame_flags |= (frame_flags::CornerSlumped | frame_flags::CornerSlumpWaiting);
        if ((mem_u8(0x80175791) & match_flags1::MatchOver) && (w->end_flags & end_flags::WonFall)) {  // the winner (No Mercy's g_match_flags[1])
            wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) | 0x1C5A, 2);  // 7258 / 7259
            w->state_step++;
        } else if (recover_tick(w, ctx->pressed)) {
            if (ctx->stick_pushed) {
                w->escape = 0;
            } else {
                wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) | 0x1C5A, 0);
                w->state_step++;
            }
        }
        return;
    case 5:
        w->frame_flags |= (frame_flags::CornerSlumped | frame_flags::CornerSlumpRising);
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    case 6:
        w->misc_flags |= misc_flags::CornerStumble;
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
        if (wrestler_turn_toward(w, mem_s32(A_CORNER_OUT_ANGLES + 4 * (s32)w->dir), 341, 0))
            w->state_step++;
    } else if (w->state_step == 1) {
        move_event(ctx, 70);
    }
}

// N64 0x80121C50: at corner `dir`: pos x / z from 0x80153540 (pose_flags bit 0) or 0x80153520 (x, z
// pairs); with `set_facing` also the corner's facing (0x80153C30 / 0x80153C40), which it returns
// either way.
// No Mercy: corner_place (0x8010EEE8). The corner tables hold x and z only (8 bytes a corner): pos.y
// is not written, where No Mercy copies a whole x / y / z point (12 bytes a corner).
s32 corner_place(Wrestler *w, s32 dir, s32 set_facing) {
    s32 angle;
    if (w->pose_flags & pose_flags::FaceDown) {
        w->pos.x = mem_f32(0x80153540 + 8 * dir);
        w->pos.z = mem_f32(0x80153544 + 8 * dir);
        angle = mem_s32(A_CORNER_OUT_ANGLES + 4 * dir);
    } else {
        w->pos.x = mem_f32(0x80153520 + 8 * dir);
        w->pos.z = mem_f32(0x80153524 + 8 * dir);
        angle = mem_s32(A_CORNER_IN_ANGLES + 4 * dir);
    }
    if (set_facing)
        w->facing = angle;
    return angle;
}

// N64 0x80121CE0: state 0x03, the run.
// - Step 0: start.
// - Step 1: the start-up turn.
// - Step 2: running.
// - Step 3: the stop (anim_pick 6, a slide, run_attack_input, move_event 0).
// - Steps 4 / 5: the L dodge to its left out of the run (6906, running dodge to left).
// - Step 6: its finish (6907).
// No Mercy: state_03_run (0x8010EFB0).
// - Step 2 keeps the current animation in mode 1 when it is 6899 / 6900 with place_action_flags 0x40 (No Mercy
//   always anim_pick 5).
// - With run_flags 8 the facing is angle_to_corner(w, dir) (No Mercy: angle_to from point_120 to the
//   corner point), and walk_speed takes (w, 0, 2).
// - No Mercy's object_underfoot block (contact_flags 1 / frame 1) is not here.
// - After run_inputs the weapon is dropped with weapon_release(w) unless the state is now 8 (No Mercy:
//   weapon_release(w, 0) unless the weapon strike, or the two ground states while holding a weapon);
//   run_inputs is also passed the ctx word at +0x30.
// - The dodge test reads the distance and facing to the opponent from the ctx (+0x30, +0x38), and
//   marks the striker with +0x58 0x200 (No Mercy: contact_flags 0x40).
// - Step 0 on failure checks anims 6843 / 6808.
void state_03_run(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->place_action_flags |= place_action_flags::Running;
    tag_reach_flags_update(w);
    switch (w->state_step) {
    case 0: {
        u32 run_dir_addr = 0x8015DA80 + 4 * ctx->slot;  // the run direction by slot (No Mercy's A_RUN_DIR)
        s32 dir = mem_s32(run_dir_addr);
        s32 started = run_start(ctx, &dir);  // run_start gets the global's address; written back here
        mem_w32(run_dir_addr, (u32)dir);
        if (!started) {
            // The run did not start: on the apron, unless already in 6843 / 6808, 6808 (mode 2); then
            // standing.
            if ((w->place_action_flags & place_action_flags::OnApron) && w->anim_id != 6843 && w->anim_id != 6808)
                wrestler_set_anim(w, 6808, 2);
            wrestler_set_state(w, state::Standing);  // standing
            w->place_action_flags &= (u16)~place_action_flags::Busy;
            w->pose_flags |= pose_flags::HeadLook;
            return;
        }
        w->rebounds_left = -1;
        if (w->run_flags & run_flags::StartAtRopes) {
            wrestler_set_state_now(w, state::RunningRopeRebound);  // rope rebound
            w->state_step = 5;
            return;
        }
        s32 mode = (w->place_action_flags & place_action_flags::OnApron) ? 2 : 3;
        w->run_dir_copy = mem_s32(0x8015DA80 + 4 * ctx->slot);
        wrestler_set_anim(w, anim_pick(ctx, 4, 0), mode);
        s32 turn = angle_diff(mem_s32(0x8015DA80 + 4 * ctx->slot), w->facing);  // angle_diff
        s32 n = w->anim_frames_left;
        turn = VP_DIV(turn, n);  // the original traps on n == 0 (break 7) and INT32_MIN / -1 (break 6)
        w->state_step++;
        w->turn_step = turn;
    }
        [[fallthrough]];  // into the start-up
    case 1:
        w->run_flags |= run_flags::StartupTurn;
        if (w->anim_frames_left > 0) {
            if (w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace))
                w->facing = angle_add(w->facing, w->turn_step);
            if (run_step(ctx, 0))
                return;
            if (run_exit_check(ctx, mem_s32(0x8015DA80 + 4 * ctx->slot)))  // No Mercy's run_exit_check
                w->turn_step = mem_s32(0x8015DA80 + 4 * ctx->slot);
            return;
        }
        w->facing = mem_s32(0x8015DA80 + 4 * ctx->slot);
        if (w->place_action_flags & place_action_flags::OnApron) {
            wrestler_set_anim(w, anim_pick(ctx, 5, 0), 0);
            wrestler_translate(w, &w->step_vec);
            keep_in_bounds_self(w, 1.0f, 0, 2);
        } else {
            w->update_flags |= update_flags::RunAgain;
        }
        w->state_step++;
        return;
    case 2: {
        if (stand_flags_update(w)) {
            w->state_step++;
            return;
        }
        u16 place = w->place_action_flags;
        if (place & place_action_flags::OnApron)
            wrestler_set_anim(w, anim_pick(ctx, 5, 0), 0);
        else if ((place & place_action_flags::RaisedPlace) && (u32)((u16)w->anim_id - 6899) < 2)
            wrestler_set_anim(w, w->anim_id, 1);  // already in 6899 / 6900: kept
        else
            wrestler_set_anim(w, anim_pick(ctx, 5, 0), 1);
        if (w->run_flags & run_flags::ToCorner) {
            w->facing = angle_to_corner(w, w->dir);  // the angle from point_120 to the corner by dir
            f32 speed = walk_speed(w, 0, 2);
            vec_from_angle(w->facing, speed, &w->step_vec);
        }
        if (run_step(ctx, 1))
            return;
        if (run_exit_check(ctx, w->facing)) {
            w->turn_step = w->facing;
            return;
        }
        // ? run_inputs gets the ctx word at +0x30 (the distance to the opponent, an f32) in a1; its
        // code does not appear to read a1.
        if (run_inputs(ctx, ctx->opp_distance) && w->state != state::RunningWeaponStrike)
            weapon_release(w);  // drops the weapon (sets +0x70 off; No Mercy's weapon_release)
        if (w->reversal_flags & reversal_flags::MoveReversal)
            w->state_step++;
        return;
    }
    case 3:
        wrestler_set_anim(w, anim_pick(ctx, 6, 0), (w->place_action_flags & place_action_flags::OnApron) == 0);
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
            if ((w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) &&
                o->opponent == w->slot) {
                bool strike = false;
                switch (o->state) {
                case state::Strike: strike = o->state_step >= 2; break;
                case state::RunningShoulderBlock: case state::RunningWeaponStrike: case state::StrongStrike:
                case state::StrikeAtRunner: case state::GetUpAttack: case state::WeaponSwingLight:
                case state::WeaponSwingHard: strike = true; break;
                default: break;
                }
                if (strike && !(o->anim_frame < o->anim_player[8]) && !(o->anim_player[9] < o->anim_frame) &&
                    (f64)ctx->opp_distance < 120.0 &&
                    !(abs_i(angle_diff(w->facing, o->facing)) < 683) &&
                    (u32)(angle_diff(w->facing, ctx->facing_to_opponent) + 1535) < 1308)
                    o->scratch_flags |= scratch_flags::StrikeDodged;
            }
        }
        if (w->anim_frame == 11 && !(ctx->buttons & btn::L)) {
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

// N64 0x80122328: state 0x04, the rope rebound.
// - Step 0: drops any weapon (weapon_release) and goes into the ropes 7105 facing 0x80153C10 by dir.
// - Step 1: off them (7106, facing 0x80153C20).
// - Step 2: the relaunch.
// - With B / L / R (not A) pressed in the first 3 frames of the first rebound and chance_roll(3):
//   step 3 7107, step 4 7108 ending in move_event 0x44; A instead sets run_flags 0x200.
// - Steps 5-7: the rebound of a run started at the ropes, facing away from them (run_flags 0x2000): 7110, then on
//   the bounds hit 7109.
// No Mercy: state_04_run_rebound (0x8010F624).
// - No weapon variants of the animations: step 0 calls weapon_release(w) (weapon drop) and plays the
//   one animation 7105 (No Mercy 11959 + 2 * weapon_anim_family with a weapon), and the step-1 trick
//   test has no "no weapon" (weapon_flags) term.
// - Steps 1 / 6 use fixed ids 7106 / 7109 (No Mercy anim_id + 1 / anim_id - 1 or - 4).
// - In step 1 the facing is set before the animation.
// - The collide check is wrestlers_knock_off_apron(w, 129, 2048) (No Mercy
//   wrestlers_knock_off_apron(w, 2048)).
// - walk_speed takes (w, 0, 2) (No Mercy (w, 8)).
// - The step-2 test reads +0x58 as a 32-bit word.
void state_04_run_rebound(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->runner_slot = -1;
    w->place_action_flags |= place_action_flags::Running;
    switch (w->state_step) {
    case 0:
        weapon_release(w);  // drops the weapon
        wrestler_set_anim(w, 7105, 1);
        w->rebound_count++;
        w->rebounds_left--;
        w->state_step++;
        w->facing = mem_s32(A_SIDE_ANGLES + 4 * (s32)w->dir);  // No Mercy's side_angle
        [[fallthrough]];  // into the slide into the ropes
    case 1:
        wrestlers_knock_off_apron(w, 129, 2048);  // No Mercy's wrestlers_knock_off_apron
        rope_rebound_slide(w);  // No Mercy's rope_rebound_slide
        if (!(w->role_flags & role_flags::RingsideAlly) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip) &&
            (w->run_flags & run_flags::Whipped) && !(w->run_flags & (run_flags::AfterHop | run_flags::RopeReversal)) &&
            w->rebound_count == 1 &&
            ((w->meter_flags & meter_flags::FinisherMode) || !(ctx->rec_a->meter_flags & meter_flags::FinisherMode)) &&
            w->anim_frame < 3 && (ctx->pressed & (btn::A | btn::B | btn::L | btn::R)))
        {
            if (chance_roll(w, nullptr, 3)) {
                if (!(ctx->pressed & btn::A)) {
                    wrestler_set_anim(w, 7107, 1);
                    w->state_step = 3;
                    return;
                }
                w->run_flags |= run_flags::RopeReversal;
            }
        }
        if (w->anim_frames_left > 0)
            return;
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->dir);  // No Mercy's side_back
        wrestler_set_anim(w, 7106, 1);
        w->state_step++;
        return;
    case 2: {
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        w->dir ^= 2;
        f32 speed = walk_speed(w, 0, 2);
        vec_from_angle(w->facing, speed, &w->step_vec);
        u16 run_flags_before = w->run_flags;
        w->run_flags = run_flags_before & (u16)~run_flags::AfterHop;
        // ? a 32-bit load of +0x58 (scratch_flags in the high half, run_flags in the low): only run_flags's
        // bits are tested.
        if ((((u32)w->scratch_flags << 16 | w->run_flags) & (run_flags::Whipped | run_flags::RopeReversal)) ==
            run_flags::Whipped) {
            if (!(w->rebound_count < 2)) {
                wrestler_set_state_now(w, state::Standing);  // standing
                return;
            }
        } else {
            w->run_flags = (run_flags_before & (u16)~(run_flags::AtOpponent | run_flags::Whipped | run_flags::AfterHop)) |
                         (run_flags::Directed | run_flags::ToSide);
            if (w->rebounds_left < 0)
                w->rebounds_left = -1;
            if (w->rebounds_left == 0) {
                wrestler_set_state_now(w, state::Running);  // run
                w->state_step = 3;
                return;
            }
        }
        wrestler_set_state_now(w, state::Running);  // run
        w->state_step = 2;
        w->reversal_flags &= (u8)~reversal_flags::MoveReversal;
        return;
    }
    case 3:
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 7108, 1);
        w->state_step++;
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->dir);
        return;
    case 4:
        rope_rebound_slide(w);
        move_event(ctx, 68);
        return;
    case 5: {
        wrestler_set_anim(w, 7110, 3);
        f32 speed = walk_speed(w, 0, 2);
        vec_from_angle(mem_s32(A_SIDE_ANGLES + 4 * (s32)w->dir), speed, &w->step_vec);
        s32 turn = angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->dir), w->facing);  // angle_diff
        w->count_timer = 0;
        w->state_step++;
        w->turn_step = turn / 6;
    }
        [[fallthrough]];
    case 6: {
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 7)
            w->facing = angle_add(w->facing, w->turn_step);
        wrestler_translate(w, &w->step_vec);
        u16 hit = keep_in_bounds_self(w, 1.0f, 0, 2);
        if (hit && (mem_u16(A_SIDE_DPAD + 2 * (s32)w->dir) & hit)) {
            wrestler_set_anim(w, 7109, 3);
            w->rebound_count++;
            w->state_step++;
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->dir);
        }
        return;
    }
    case 7: {
        wrestlers_knock_off_apron(w, 129, 2048);
        if (w->anim_frames_left > 0)
            return;
        w->dir ^= 2;
        f32 speed = walk_speed(w, 0, 2);
        vec_from_angle(w->facing, speed, &w->step_vec);
        w->reversal_flags &= (u8)~reversal_flags::MoveReversal;
        w->run_flags = (w->run_flags & (u16)~run_flags::AfterHop) | (run_flags::Directed | run_flags::ToSide);
        wrestler_set_state_now(w, state::Running);  // run
        w->state_step = 2;
        return;
    }
    default:
        return;
    }
}

// N64 0x80122800: state 0x05, the runner's own bump: kept in bounds every frame.
// - Step 0: on the apron (place_action_flags 0x10) facing 0x80153C20 by ring_zone with 8165; with pose_flags 0x02
//   6921; 70% the stagger 6920 / 6921 (6921 with trait WeightLight); else 50 / 50 a fall (hit_flags
//   0x100000, strike_reaction_anim; step 2) or knocked back (hit_flags 0x190000, state 0x38).
// - Step 1: the 4.0 slide until the animation ends, then standing.
// - Step 2: pose_flags 0x2000, the slide and the events (0x200).
// No Mercy: state_05_runner_bump (0x8010FB2C). No difference found beyond offsets, ids and the
// attrs offset (+0x30 here, +0x34 there); strike_reaction_anim is called without a1 being set.
void state_05_runner_bump(WrestlerCtx *ctx) {
    keep_in_bounds_self(ctx->self, 2.0f, 0, 0xFFFFE);
    Wrestler *w = ctx->self;
    if (w->state_step == 1) {
        wrestler_slide(w, 4.0f);
        if (w->anim_frames_left <= 0)
            wrestler_set_state_now(w, state::Standing);  // standing
        return;
    }
    if (w->state_step >= 2) {
        if (w->state_step != 2)
            return;
        w->pose_flags |= pose_flags::InMove;
        wrestler_slide(w, 4.0f);
        move_event(ctx, 512);
        return;
    }
    if (w->state_step != 0)
        return;
    s32 anim;
    if (w->place_action_flags & place_action_flags::OnApron) {
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone);
        anim = 8165;
    } else if (w->pose_flags & pose_flags::FromBehind) {
        anim = 6921;
    } else if (!chance_check(300)) {
        anim = (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightLight) ? 6921 : 6920;
    } else if (chance_check(500)) {
        w->hit_flags = hit_flags::Reaction0;
        // ? a1 (strike_reaction_anim's fallback) is not set here; with hit_flags 0x100000 its code
        // picks 7872 (+8 below 100 health) and does not use it.
        wrestler_set_anim(w, strike_reaction_anim(w, 0), 3);
        w->state_step = 2;
        return;
    } else {
        w->hit_flags = (hit_flags::KnockedBack | hit_flags::NoDamage | hit_flags::Reaction0);
        wrestler_set_state_now(w, state::KnockedBack);  // 0x38 (No Mercy's KnockedBack here)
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
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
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
// and its step at walk_speed(w, 0, 2). run_flags starts from 0:
// - 9: a run at the corner the d-pad's diagonal points to (in the ring, place_action_flags 0x08).
// - 3: a run at a side.
// - 4: with no d-pad, a run toward the opponent (ctx->facing_to_opponent).
// - Returns 0 when the run cannot start (the d-pad corner is the one it stands in, no side to run
//   along the apron, pushed into someone, or a wall it may not run at).
// No Mercy: run_start (0x8010FF78).
// - Flag values differ (corner 9 / side 3 / toward 4, then 0x10 / 0x2000 / 0x02 / 0x08 set below,
//   where No Mercy uses 0xA / 0x13 / 4, 0x1000, 1, 8).
// - The place tests are separate ifs here, not one if / else chain: in a side run, outside the ring
//   (place_action_flags 0x60) a diagonal d-pad runs at the 0x80153C30 angle by quadrant (run_flags 0x10); then in
//   the ring or outside (0x68) dpad_to_side picks the side (0x80153C10 by side), and
//   run_toward_ropes_check sets 0x2000 and drops the weapon (weapon_release); then on the apron (0x10)
//   the run along it.
// - In the run toward the opponent the ring, apron and outside (0x60) branches also run one after
//   another, the outside one only setting *dir.
// - The corner run's angle is angle_to_corner(w, dir) (No Mercy angle_to the corner point); walk_speed
//   takes (w, 0, 2); nearest_corner is nearest_corner(w, point, kind) with a null point meaning
//   point_120.
// - The end test is on the bits wrestler_probe_walls returns in its high half (none, or any of 0x0A:
//   1; other bits: 0) for a side or toward-opponent run (run_flags 0x06), off the apron (apron: 0), and
//   not for a 0x2000 run (1), outside only (in the ring: 1); No Mercy reads the wall's flags and its
//   normal (vec_cos_angle < -0.642787609).
s32 run_start(WrestlerCtx *ctx, s32 *dir) {
    Wrestler *w = ctx->self;
    w->run_flags = 0;
    w->pose_flags &= (u16)~pose_flags::CounterClockwise;
    w->reversal_flags &= (u8)~reversal_flags::MoveReversal;
    u16 held = ctx->buttons;
    u16 new_run_flags;
    if (held & btn::DPad) {
        if (w->place_action_flags & place_action_flags::InRing) {  // in the ring
            w->dir = (s16)dpad_diagonal_quadrant(held);
            s32 corner = w->dir;
            if (corner != -1) {
                // At the corner the diagonal points to; not the one it is already in.
                if (corner == nearest_corner(w, nullptr, 2))  // No Mercy's nearest_corner(&point_120, 2)
                    return 0;
                new_run_flags = w->run_flags | (run_flags::Directed | run_flags::ToCorner);
            } else {
                new_run_flags = w->run_flags | (run_flags::Directed | run_flags::ToSide);
            }
        } else {
            new_run_flags = w->run_flags | (run_flags::Directed | run_flags::ToSide);
        }
    } else {
        new_run_flags = run_flags::AtOpponent;
    }
    w->run_flags = new_run_flags;
    if (w->run_flags & run_flags::ToSide) {
        // A run at a side (or, outside, at a diagonal).
        bool diagonal = false;
        if (w->place_action_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)) {  // outside
            s32 quadrant = dpad_diagonal_quadrant(ctx->buttons);
            if (quadrant != -1) {
                w->run_flags |= run_flags::OutsideDiagonal;
                *dir = mem_s32(A_CORNER_OUT_ANGLES + 4 * quadrant);  // the corner facings by quadrant
                diagonal = true;
            }
        }
        if (!diagonal) {
            if (w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) {  // in the ring or outside
                w->dir = (s16)dpad_to_side(ctx->buttons);
                *dir = mem_s32(A_SIDE_ANGLES + 4 * (s32)w->dir);  // No Mercy's side_angle
                if (run_toward_ropes_check(w)) {
                    w->run_flags |= run_flags::StartAtRopes;
                    weapon_release(w);  // drops the weapon
                }
            }
            if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron: along it
                s32 along = side_input_check(w, ctx->buttons);
                if (!along)
                    return 0;
                s32 side = w->ring_zone;
                if (along == 1) {
                    side--;
                    w->pose_flags |= pose_flags::CounterClockwise;
                } else {
                    side++;
                }
                w->dir = (s16)(side & 3);
                *dir = mem_s32(A_SIDE_ANGLES + 4 * (side & 3));
            }
        }
    }
    if (w->run_flags & run_flags::AtOpponent) {
        // No d-pad: toward the opponent.
        if (w->place_action_flags & place_action_flags::InRing) {  // in the ring: at the corner the line to it ends in, else at its side
            Vec3 rope_point;
            side_point(&w->point_120, ctx->facing_to_opponent, &rope_point);
            w->dir = (s16)nearest_corner(w, &rope_point, 0);
            if (w->dir == -1) {
                w->dir = (s16)ring_zone_of(&rope_point);
                *dir = ctx->facing_to_opponent;
                w->run_flags |= run_flags::ToSide;
            } else {
                w->run_flags |= run_flags::ToCorner;
            }
        }
        if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron: along it, the way the opponent is
            s32 side = w->ring_zone;
            if (angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * side), ctx->facing_to_opponent) >= 0) {  // angle_diff
                side++;
            } else {
                side--;
                w->pose_flags |= pose_flags::CounterClockwise;
            }
            w->dir = (s16)(side & 3);
            *dir = mem_s32(A_SIDE_ANGLES + 4 * (side & 3));
            w->run_flags |= run_flags::ToSide;
        }
        if (w->place_action_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace))  // outside
            *dir = ctx->facing_to_opponent;
    }
    if (w->run_flags & run_flags::ToCorner)
        *dir = angle_to_corner(w, w->dir);  // the angle from point_120 to the corner by dir
    f32 speed = walk_speed(w, 0, 2);
    vec_from_angle(*dir, speed, &w->step_vec);
    if (wrestler_probe_contact(w, &w->step_vec, -1) != -1)
        return 0;
    u32 bounds = wrestler_probe_walls(w, 2, &w->step_vec);
    if (!bounds)
        return 1;
    u16 run_flags = w->run_flags;
    if (!(run_flags & (run_flags::ToSide | run_flags::AtOpponent)))
        return 1;
    u16 place = w->place_action_flags;
    if (place & place_action_flags::OnApron)
        return 0;
    if (run_flags & run_flags::StartAtRopes)
        return 1;
    if (!(place & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
        return 1;
    // The high half of wrestler_probe_walls' result: on the floor the barrier's side, or the raised place's side
    // with 0x08 / 0x02 added. With none, or any of 0x0A, the run starts.
    u32 bounds_high = bounds >> 16;
    if (bounds_high == 0)
        return 1;
    if (bounds_high & 0xA)
        return 1;
    return 0;
}

// N64 0x80123174: the buttons while running.
// - Whipped (run_flags 0x20): only whip_run_inputs.
// - Unless the rules forbid it (g_match_rules 0x404): from the apron at an opponent outside (place_action_flags
//   0x20) with A held and the trait attrs +0x34 0x10000, the apron dive (state 0x7F), except in arena
//   kind 4 on ring side 0; from the ring at one outside, the running dives over the ropes, move 267
//   (attrs 0x800, A held or ctx->stick_pushed, a directed run (run_flags 0x01) not at a corner), 265 (0x200, A, a
//   run started with no d-pad), 266 (0x400, A, any directed run), when the ropes ahead are 12 or less
//   short of the reach (180, or 390 with attrs 0x08 for 266 / 0x04 for 265) -> state 0x7A.
// - Both in the ring or on the 0x40 place (0x48) with attrs 0x80000 in a directed side run with A pressed and
//   run_corner_stop(w, 0): state 0x81.
// - B at an opponent ahead holding someone (its +0x72 bit 0 without 0x10, body_in_reach
//   180 and within 512 of the facing): the break-up 0x2A.
// - Then run_attack_input.
// - Then in the ring or outside: R 0x06, L the dodge (step 4), B the running strike (0x08 with a
//   weapon, 0x2F at an opponent on the apron or the 0x40 place close and ahead, else 0x07), A with
//   ctx +0x28 0x8000 and attrs 0x1800000 the grapple (0x53 step 8).
// - A d-pad press: step 3.
// No Mercy: run_inputs (0x80110410).
// - Takes a second argument it never reads (the caller passes the ctx's opponent distance).
// - The rules mask is 0x404 (No Mercy 0x400); the apron dive has the arena kind 4 / ring side 0
//   exception.
// - The over-the-ropes dives are refused in arena kind 4 at side 0 when a point 100 ahead plus the rope
//   point is within 140 in x; reach and the 12 margin are tested through vec_xz_within (No Mercy
//   dist_to); the trait attrs are at +0x34 (No Mercy +0x38).
// - The flying move (0x81) uses wrestler_set_state, like No Mercy, but also runs on the 0x40
//   place (0x48; No Mercy only in the ring).
// - The break-up (0x2A) test reads only the opponent's +0x72 (No Mercy also stay_flags 0x05); neither
//   tests the opponent being down.
// - No Mercy's cage branch (RunAtCageClimber) is replaced by the 0x2F tests on the opponent's place,
//   distance (ctx +0x30) and the facing to it (ctx +0x38), and without them the B strike is
//   wrestler_set_state 0x07 (No Mercy set_state_now); a weapon makes it 0x08 before any place test.
s32 run_inputs(WrestlerCtx *ctx, f32 opp_distance) {
    (void)opp_distance;  // not read
    Wrestler *w = ctx->self;
    if (w->run_flags & run_flags::Whipped) {
        whip_run_inputs(w, ctx->rec_a, ctx->pressed);
        return 0;
    }
    if (!(g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop))) {
        if ((w->place_action_flags & place_action_flags::OnApron) && (ctx->rec_a->place_action_flags & place_action_flags::OnFloor) && (ctx->buttons & btn::A) &&
            (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x10000)) {
            // ? 0x800B5D14: a byte the original tests for 4 (an arena kind, by its use with ring side 0)
            if (mem_u8(A_ARENA_KIND_B5D14) != arena_kind::RaisedPlaceAtFar || w->ring_zone != ring_side::Far) {
                wrestler_set_state_now(w, state::ApronDiveMove272);  // 0x7F (No Mercy's ApronDiveMove272 here)
                return 1;
            }
        }
        if ((w->place_action_flags & place_action_flags::InRing) && (ctx->rec_a->place_action_flags & place_action_flags::OnFloor)) {
            s32 move = 0;
            if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x800) && ((ctx->buttons & btn::A) || ctx->stick_pushed) &&
                (w->run_flags & run_flags::Directed) && !(w->run_flags & run_flags::ToCorner))
                move = 267;
            if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x200) && (ctx->buttons & btn::A) && !(w->run_flags & run_flags::Directed))
                move = 265;
            if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x400) && (ctx->buttons & btn::A) && (w->run_flags & run_flags::Directed))
                move = 266;
            if (move) {
                Vec3 rope_point;
                s32 side = side_point(&w->point_120, w->facing, &rope_point);
                w->run_target = (s16)side;  // the rope side ahead (No Mercy's run_target)
                if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && (side & 0xFFFF) == 0) {
                    Vec3 ahead;
                    vec_from_angle(w->facing, 100.0f, &ahead);
                    ahead.x = ahead.x + rope_point.x;
                    if ((f64)absf(ahead.x) < 140.0)
                        move = 0;
                }
                if (move) {
                    // In reach of the ropes ahead and at most 12 short of the reach.
                    f32 reach;
                    if (move == 267) {
                        reach = 180.0f;
                    } else {
                        u32 reach_bit = 0;  // the asm leaves it unset for another move; move is 265 / 266 here
                        if (move == 266)
                            reach_bit = 8;
                        if (move == 265)
                            reach_bit = 4;
                        reach = 180.0f;
                        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & reach_bit)
                            reach = 390.0f;
                    }
                    Vec4 relative;  // x dx, y the distance, z dz, w the angle (an s32)
                    if (!vec_xz_within(&w->point_120, &rope_point, reach, &relative))
                        return 0;
                    if ((f64)(reach - relative.y) <= 12.0) {
                        w->move_num = (s16)move;
                        wrestler_set_state_now(w, state::RunningMoveOffTheSide);  // 0x7A (No Mercy's 113 here)
                        return 1;
                    }
                    return 0;
                }
            }
        }
    }
    if ((w->place_action_flags & ctx->rec_a->place_action_flags & (place_action_flags::InRing | place_action_flags::RaisedPlace)) &&
        (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80000) && (w->run_flags & run_flags::Directed) &&
        !(w->run_flags & run_flags::ToCorner) && (ctx->pressed & btn::A) && run_corner_stop(w, 0)) {
        wrestler_set_state(w, state::RunningFlyingMove);  // 0x81 (No Mercy's RunningFlyingMove here)
        return 1;
    }
    {
        Wrestler *o = ctx->rec_a;
        if ((w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) &&
            (ctx->buttons & btn::B) && (o->hold_flags & hold_flags::Holding) && !(o->hold_flags & hold_flags::RearHold)) {
            s32 angle;
            if (body_in_reach(w, ctx->rec_a, 180.0f, &angle, 1)) {
                angle = abs_i(angle_diff(angle, w->facing));  // angle_diff
                if (angle < 512) {
                    wrestler_set_state_now(w, state::RunningBreakUpPinOrHold);  // 0x2A (No Mercy's RunningBreakUpPinOrHold here)
                    return 1;
                }
            }
        }
    }
    if (run_attack_input(ctx))
        return 1;
    u16 place = w->place_action_flags;
    if (place & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) {
        u16 held = ctx->buttons;
        if (held & btn::R) {
            wrestler_set_state_now(w, state::RunningRButtonMove);  // the R move while running
            return 1;
        }
        if (held & btn::L) {
            w->state_step = 4;  // the L dodge
            return 1;
        }
        if (held & btn::B) {
            if (w->weapon_flags & weapon_flags::HoldingWeapon) {  // holding a weapon
                wrestler_set_state_now(w, state::RunningWeaponStrike);  // 0x08 (No Mercy's RunningWeaponStrike here)
                return 1;
            }
            if (place & place_action_flags::OnFloor) {
                // Outside: at an opponent on the apron on its side, closer than 220 and the facing
                // to it within 1024 of straight in from that side; or at one in the 0x40 place from ring side 0, closer
                // than 300 and within 341 of the facing: 0x2F.
                Wrestler *o = ctx->rec_a;
                if ((o->place_action_flags & place_action_flags::OnApron) && w->ring_zone == o->ring_zone && (f64)ctx->opp_distance < 220.0 &&
                    abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone), ctx->facing_to_opponent)) < 1024) {
                    wrestler_set_state_now(ctx->self, state::RunningFloorStrikeAtApronOpponent);  // 0x2F
                    return 1;
                }
                if ((w->place_action_flags & place_action_flags::OnFloor) && (ctx->rec_a->place_action_flags & place_action_flags::RaisedPlace) &&
                    w->ring_zone == ring_side::Far &&
                    (f64)ctx->opp_distance < 300.0 &&
                    abs_i(angle_diff(ctx->facing_to_opponent, w->facing)) < 341) {
                    wrestler_set_state_now(ctx->self, state::RunningFloorStrikeAtApronOpponent);  // 0x2F
                    return 1;
                }
            }
            wrestler_set_state(w, state::RunningShoulderBlock);  // 0x07 (No Mercy's RunningShoulderBlock here)
            return 1;
        }
        if ((held & btn::A) && (ctx->held_prev & btn::A) &&
            (mem_u32(ctx->self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1800000)) {
            wrestler_set_state_now(w, state::GrappleAttempt);  // 0x53 (No Mercy's GrappleAttempt here)
            w->state_step = 8;
            return 1;
        }
    }
    if (ctx->pressed & btn::DPad)
        w->state_step = 3;
    return 0;
}

// N64 0x80123744: the whipped runner's reversal try (returns 0).
// - Needs: in the ring (place_action_flags 0x08), not role_flags 0x01, the trait IrishWhip, whipped
//   (run_flags 0x20), in finisher mode or against a whipper who is not, running into a corner (run_flags
//   0x08, not after a hop, 0x80) and not tried yet (run_flags 0x400).
// - Then a press of A / B / L / R 75.27-175.27 (x / z) from the corner point by dir (0x80153BF0) uses
//   the try (run_flags 0x400), and a chance_roll of kind 3 adds 0x1000 (A) or 0x800 (the others).
// No Mercy: whip_run_inputs (0x80110880).
// - The tried flag is run_flags 0x400 (No Mercy scratch_flags 0x01), tested with the 0x08 / 0x80 bits in
//   one 32-bit read of +0x58.
// - The reversal bits are 0x1000 (A) / 0x800 (No Mercy 0x800 / 0x400).
// - The point table holds x / z pairs (8 bytes) and the distance is line_xz's x / z distance (No Mercy
//   dist_to on 12-byte points).
s32 whip_run_inputs(Wrestler *w, Wrestler *whipper, u16 pressed) {
    if (!(w->place_action_flags & place_action_flags::InRing))
        return 0;
    if (w->role_flags & role_flags::RingsideAlly)
        return 0;
    if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip))
        return 0;
    // ? y is left unset by the asm; line_xz reads only x and z.
    Vec3 corner = {mem_f32(A_RING_CORNERS + 8 * (s32)w->dir), 0.0f, mem_f32(A_RING_CORNERS_Z + 8 * (s32)w->dir)};
    f32 dist = line_xz(&w->point_120, &corner, nullptr);
    if (!(w->run_flags & run_flags::Whipped))
        return 0;
    if (!(w->meter_flags & meter_flags::FinisherMode) && (whipper->meter_flags & meter_flags::FinisherMode))
        return 0;
    // ? a 32-bit load of +0x58 (scratch_flags in the high half, run_flags in the low): only run_flags's bits.
    if ((((u32)w->scratch_flags << 16 | w->run_flags) &
         (run_flags::CornerReversalTried | run_flags::AfterHop | run_flags::ToCorner)) != run_flags::ToCorner)
        return 0;
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))
        return 0;
    if (!(75.26911943162372 <= (f64)dist))
        return 0;
    if (!((f64)dist <= 175.26911943162372))
        return 0;
    u16 bits = run_flags::CornerReversalTried;  // tried
    if (chance_roll(w, nullptr, 3))
        bits = (pressed & btn::A) ? (run_flags::CornerStrikeReversal | run_flags::CornerReversalTried)
                                  : (run_flags::CornerTurnReversal | run_flags::CornerReversalTried);
    w->run_flags |= bits;
    return 0;
}

// N64 0x801238A8: B held, both in the ring or outside (place_action_flags 0x68) with the opponent down (0x200):
// body_in_reach within 130 and the angle within 512 of the facing -> state 0x6B (the
// running attack on a downed opponent), dropping the weapon (weapon_release).
// No Mercy: run_attack_input (0x801109D8). The weapon is dropped after the state is set
// (weapon_release); No Mercy does not drop it here.
s32 run_attack_input(WrestlerCtx *ctx) {
    if (!(ctx->buttons & btn::B))
        return 0;
    if (!(ctx->self->place_action_flags & ctx->rec_a->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
        return 0;
    if (!(ctx->rec_a->place_action_flags & place_action_flags::Down))
        return 0;
    s32 angle;
    if (!body_in_reach(ctx->self, ctx->rec_a, 130.0f, &angle, 0))
        return 0;
    angle = abs_i(angle_diff(angle, ctx->self->facing));  // angle_diff
    if (!(angle < 512))
        return 0;
    wrestler_set_state_now(ctx->self, state::RunningGroundAttack);  // 0x6B (No Mercy's RunningGroundAttack here)
    weapon_release(ctx->self);  // drops the weapon
    return 1;
}

// N64 0x801242A4: one frame of the run: the step, what it meets (run_collide), the arena kind 4 ramp
// switch, the ropes (rebound 0x04), the barrier and walls outside, the corners. 1 when the state
// changed.
// No Mercy: run_step (0x80110D7C). Largely different.
// - run_collide comes before the interrupt check (match_play_stopped, No Mercy match_play_stopped),
//   and the position is not saved.
// - In arena kind 4 (0x800B5D14) at ring side 0, not whipped / 0x80, on the apron or the 0x40 place
//   and z < 274, facing along the x axis (within 22 of 1024 or 2026+ off): |x| < 140 puts it in the
//   0x40 place (returns 0), else on the apron (0x10) with pose_flags 4 by the angle and the weapon
//   dropped.
// - The bounds result is a 32-bit word (high half: more bits) and no wall record is read (No Mercy:
//   zone_info and vec_cos_angle).
// - A whipped side run: in the 0x40 place bounds bit 1 rebounds at dir 2, then past z 295: bit
//   0x8000000 knocked back (0x38, hit_flags 0x980000) or, facing 46-2002 off angle 0, 0xB1 with dir
//   1 / 3 by bits 0x1000000 / 0x2000000; outside (0x20) into the ring's side (low half) 0x17 within
//   55 of one of the ring's four outer corners (0x80153570, x / z +-280), else 0x15; by the high half 0x15
//   (the raised place's side), 0x16 (the barrier) or the run; else at the axis' ropes the rebound, or
//   over the top (0x79) as No Mercy's 0x180 case (knockdown_dir_from_zone), without No Mercy's cage
//   branch.
// - Not whipped: the 0x40 place rebound, the barrier (input_weapon_grab) for 0x10 runs and outside,
//   the rebound in the ring, the apron corner climb as No Mercy.
// - A run toward the opponent (run_flags 0x0E = 4) also rebounds / meets the barrier when it hits the
//   ropes 23-2025 off their axis.
// - The corner taunt (0x1C) drops the weapon (No Mercy refuses it with one); the whip corner states
//   are 0x19 (run_flags 0x800) / 0x1A (0x1000).
s32 run_step(WrestlerCtx *ctx, s32 mode) {
    Wrestler *w = ctx->self;
    wrestler_translate(w, &w->step_vec);
    if (run_collide(w, mode, ctx->buttons))
        return 1;
    if (match_play_stopped())  // No Mercy's match_play_stopped
        goto back_to_run;
    if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && w->ring_zone == ring_side::Far &&
        !(w->run_flags & (run_flags::Whipped | run_flags::AfterHop)) &&
        (w->place_action_flags & (place_action_flags::OnApron | place_action_flags::RaisedPlace)) && (f64)w->pos.z < 274.0) {
        // ? arena kind 4 (0x800B5D14), ring side 0: switching between the apron (0x10) and the 0x40
        // place by |x|.
        s32 off_axis = angle_diff(1024, w->facing);  // angle_diff
        if (abs_i(off_axis) < 22 || !(abs_i(off_axis) < 2026)) {
            if ((f64)absf(w->pos.x) < 140.0) {
                w->place_action_flags = (w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::RaisedPlace;
                return 0;
            }
            w->place_action_flags = (w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::OnApron;
            if (abs_i(off_axis) < 45)
                w->pose_flags &= (u16)~pose_flags::CounterClockwise;
            else
                w->pose_flags |= pose_flags::CounterClockwise;
            weapon_release(w);  // drops the weapon
        }
    }
    {
        // keep_in_bounds_self's result is used as 32 bits here (bits 0x1000000-0x8000000 and the high half).
        u32 hit = keep_in_bounds_self(w, 1.0f, 0, 2);
        if (hit && mode == 1) {
            u16 run_flags = w->run_flags;
            if (run_flags & run_flags::ToSide) {
                // A side run.
                if (run_flags & run_flags::Whipped) {
                    // Whipped.
                    u16 place = w->place_action_flags;
                    if (place & place_action_flags::RaisedPlace) {
                        if (hit & 1) {
                            w->dir = 2;
                            wrestler_set_state_now(w, state::RunningRopeRebound);  // rope rebound
                            return 1;
                        }
                        if (!(295.0 < (f64)w->point_120.z))
                            goto back_to_run;
                        if (hit & 0x8000000) {
                            w->hit_flags = (hit_flags::NoDamage | hit_flags::Reaction0 | hit_flags::FromBehind);
                            wrestler_set_state_now(w, state::KnockedBack);  // 0x38 (No Mercy's KnockedBack here)
                            return 1;
                        }
                        if ((u32)(abs_i(angle_diff(0, w->facing)) - 46) < 1957) {
                            if (hit & 0x1000000)
                                w->dir = 1;
                            if (hit & 0x2000000)
                                w->dir = 3;
                            wrestler_set_state_now(w, state::AgainstRopesOnRaisedPlace);  // 0xB1
                            return 1;
                        }
                        return 0;
                    }
                    if (place & place_action_flags::OnFloor) {
                        // Outside.
                        if (hit & 0xFFFF) {
                            // Into the ring's side: 0x17 near one of the ring's four outer corners
                            // (0x80153570, x / z +-280), else 0x15 with dir the side of the bits.
                            for (s32 i = 0; i < 4; i++) {
                                // ? y is left unset by the asm; vec_xz_within reads only x and z.
                                Vec3 base_corner = {mem_f32(0x80153570 + 8 * i), 0.0f, mem_f32(0x80153574 + 8 * i)};
                                if (vec_xz_within(&w->point_120, &base_corner, 55.0f, nullptr)) {
                                    wrestler_set_state_now(w, state::RunKnockoutFall);  // 0x17 (No Mercy's RunKnockoutFall here)
                                    return 1;
                                }
                            }
                            w->dir = (s16)dpad_to_side((u16)(hit & 0xFFFF));
                            wrestler_set_state_now(w, state::RunIntoWall);  // 0x15 (No Mercy's RunIntoWall here)
                            return 1;
                        }
                        u32 hit_high = hit >> 16;
                        w->dir = (s16)dpad_to_side((u16)hit_high);
                        if ((hit_high & 0x2000) && (hit_high & 0x800))
                            goto back_to_run;
                        if (!(hit_high & mem_u16(A_DIR8_BUTTONS + 2 * angle_dir8(w->facing))))  // the bits by octant
                            return 0;
                        s32 next_state = state::RunIntoBarrier;  // 0x16
                        if ((w->dir & 1) && (hit_high & 0xA))
                            next_state = state::RunIntoWall;  // 0x15
                        wrestler_set_state_now(w, next_state);
                        return 1;
                    }
                    if (!(hit & mem_u32(0x80153560 + 4 * (w->dir & 1))))  // the ropes' bits by axis
                        goto toward;
                    if (run_flags & run_flags::AfterHop) {
                        if (run_flags & run_flags::Hopping) {
                            // Still in the hop-over (state 0x1E): before frame 20 it can go over the top.
                            w->hit_flags = hit_flags::FromBehind;
                            if (w->anim_frame < 20 && knockdown_dir_from_zone(w, (u16)(hit & 0xFFFF))) {
                                wrestler_set_state_now(w, state::KnockedOverTopRope);  // 0x79 (No Mercy's KnockedOverTopRope here)
                                return 1;
                            }
                        }
                        wrestler_set_state_now(w, state::RunningRopeRebound);  // rope rebound
                        return 1;
                    }
                    wrestler_set_state_now(w, state::RunningRopeRebound);  // rope rebound
                    return 1;
                }
                // Not whipped.
                if ((w->place_action_flags & place_action_flags::RaisedPlace) && (hit & mem_u32(0x80153560 + 4 * (w->dir & 1))) && (hit & 1)) {
                    w->dir = 2;
                    wrestler_set_state_now(w, state::RunningRopeRebound);  // rope rebound
                    return 1;
                }
                if (w->run_flags & run_flags::OutsideDiagonal) {
                    // The diagonal run outside: the barrier (C-up) or the run goes on.
                    if (input_weapon_grab(ctx, hit >> 16))
                        return 1;
                    goto back_to_run;
                }
                if (!(hit & mem_u32(0x80153560 + 4 * (w->dir & 1))))
                    goto toward;
                u16 place = w->place_action_flags;
                if (place & place_action_flags::InRing) {
                    wrestler_set_state_now(w, state::RunningRopeRebound);  // rope rebound
                    return 1;
                }
                if (place & place_action_flags::OnApron) {
                    // Along the apron into its corner with C-down held: up onto the turnbuckle (state
                    // 0x0A) for the dive climb_check allows (move_num), facing the corner ahead.
                    s32 move = climb_check(w, ctx->rec_a);
                    if (!move)
                        goto back_to_run;
                    if (!(ctx->buttons & btn::CDown))
                        goto back_to_run;
                    s32 side = w->ring_zone;
                    w->pose_flags &= (u16)~pose_flags::CounterClockwise;
                    if (side_input_check(w, (u16)(hit & 0xFFFF)) != 1) {
                        w->dir = (s16)side;
                    } else {
                        w->pose_flags |= pose_flags::CounterClockwise;
                        w->dir = (s16)((side - 1) & 3);
                    }
                    if (!corner_free(w))
                        goto back_to_run;
                    w->move_num = (s16)move;
                    w->pose_flags |= pose_flags::RunningClimb;
                    wrestler_set_state_now(w, state::TurnbucklePerch);  // 0x0A (No Mercy's TurnbucklePerch here)
                    return 1;
                }
                if (place & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)) {
                    if (input_weapon_grab(ctx, hit >> 16))
                        return 1;
                    goto back_to_run;
                }
            }
        toward:
            // ? a 32-bit load of +0x58: only run_flags's bits are tested (a run toward the opponent).
            if ((((u32)w->scratch_flags << 16 | w->run_flags) &
                 (run_flags::ToSide | run_flags::AtOpponent | run_flags::ToCorner)) == run_flags::AtOpponent) {
                for (s32 i = 0; i < 2; i++) {
                    if (!(hit & mem_u32(0x80153560 + 4 * i)))
                        continue;
                    if (!((u32)(abs_i(angle_diff(w->facing, mem_s32(0x80153568 + 4 * i))) - 23) < 2003))
                        continue;
                    if ((w->place_action_flags & place_action_flags::RaisedPlace) && (hit & 1)) {
                        w->dir = 2;
                        wrestler_set_state_now(w, state::RunningRopeRebound);  // rope rebound
                        return 1;
                    }
                    if (input_weapon_grab(ctx, (hit >> 16) & 0xFFFF))
                        return 1;
                    goto back_to_run;
                }
            }
        }
    }
    // Running at a corner (run_flags 0x08), not whipped.
    if ((((u32)w->scratch_flags << 16 | w->run_flags) & (run_flags::Whipped | run_flags::ToCorner)) ==
        run_flags::ToCorner) {  // ? a 32-bit load of +0x58
        s32 corner = nearest_corner(w, nullptr, 2);  // No Mercy's nearest_corner(&point_120, 2)
        if (corner != -1 && corner == w->dir && corner_free(w)) {
            if (ctx->stick_pushed) {
                weapon_release(w);  // drops the weapon
                wrestler_set_state_now(w, state::CornerTaunt);  // 0x1C (No Mercy's CornerTaunt here)
                return 1;
            }
            if (ctx->buttons & btn::CDown) {
                s32 move = climb_check(w, ctx->rec_a);
                if (move) {
                    w->move_num = (s16)move;
                    wrestler_set_state_now(w, state::TurnbucklePerch);  // 0x0A (No Mercy's TurnbucklePerch here)
                    return 1;
                }
            }
        }
    }
    if (!(w->run_flags & run_flags::ToCorner))
        return 0;
    {
        s32 corner = nearest_corner(w, nullptr, 0);
        if (corner == -1)
            return 0;
        if (w->run_flags & (run_flags::Whipped | run_flags::AfterHop)) {
            w->dir = (s16)corner;
            u16 run_flags = w->run_flags;
            s32 next_state;
            if (run_flags & run_flags::CornerTurnReversal) {
                next_state = state::TurningInCorner;  // 0x19 (No Mercy's TurningInCorner place)
            } else if (run_flags & run_flags::CornerStrikeReversal) {
                next_state = state::CornerReboundStrike;  // 0x1A (No Mercy's CornerReboundStrike place)
            } else {
                if (!corner_free(w))
                    goto back_to_run;
                w->pose_flags &= (u16)~pose_flags::FaceDown;
                next_state = state::SlumpedInCorner;  // 0x18, slumped in the corner
            }
            wrestler_set_state_now(w, next_state);
            return 1;
        }
        if (corner == w->dir)
            goto back_to_run;
        return 0;
    }

back_to_run:
    wrestler_set_state_now(w, state::Running);  // run
    w->state_step = 3;
    return 1;
}

// N64 0x80124AA8: what a running wrestler runs into (wrestler_probe_contact).
// - Nothing: runner_slot -1, 0.
// - Another runner (place_action_flags 0x800): from the apron both knocked down (0x30 free, hit_flags 0x80400,
//   each the other's pair_other), except in arena kind 4 at ring side 0; else both drop their weapons
//   and bounce (0x05).
// - A blocker (0x4F / 0x50) facing it: runner 0x05, blocker 0x50 at step 2.
// - A whipped runner into one slumped in the corner (0x18): runner 0x05, it knocked down (0x30, hit
//   flags 4).
// - run_target_downed 1: the runner leaps over the downed wrestler (0xA1).
// - From the apron into one standing (not place_action_flags 0x81): both knocked down, except in arena kind 4 at
//   ring side 0.
// - Otherwise the run stops (state 3, step 3), or in mode 0 from the apron it stays put (reversal_flags 0x02,
//   step x / z 0) and returns 0.
// No Mercy: run_collide (0x801112F0).
// - No object branch (No Mercy handles ladders / objects at index 100+) and no store of the result to
//   a contact field; the slot is not checked before indexing.
// - The knock-downs use wrestler_set_state_free and do not clear strike_flags; the arena kind 4 /
//   side 0 exceptions are new.
// - In the whipped branch only the corner slump is tested (No Mercy also the frame_flags 0x10 over
//   the ropes and the ladder).
// - Weapons are dropped with weapon_release (No Mercy weapon_release(w, 0)), the leap too.
s32 run_collide(Wrestler *w, s32 mode, u16 held) {
    s32 hit = wrestler_probe_contact(w, nullptr, -1);
    if (hit == -1) {
        w->runner_slot = -1;
        return 0;
    }
    w->pose_flags &= (u16)~pose_flags::FromBehind;
    // The original does not check the slot.
    if ((u32)hit >= 4)
        VP_UNDECOMPILED("run_collide: pushed into a slot past the four wrestlers");
    Wrestler *o = &g_wrestlers[hit];
    o->pose_flags &= (u16)~pose_flags::FromBehind;
    u32 relation = relative_position(w, o);  // No Mercy's relative_position
    if (relation & 2)
        w->pose_flags |= pose_flags::FromBehind;
    if (relation & 8)
        o->pose_flags |= pose_flags::FromBehind;
    if (o->place_action_flags & place_action_flags::Running) {
        // Two runners.
        if (w->place_action_flags & place_action_flags::OnApron) {
            // ? 0x800B5D14 kind 4 at ring side 0 skips to the blocker test.
            if (mem_u8(A_ARENA_KIND_B5D14) != arena_kind::RaisedPlaceAtFar || w->ring_zone != ring_side::Far) {
                wrestler_set_state_free(w, state::KnockedDown);  // 0x30 (No Mercy's wrestler_set_state_free KnockedDown)
                wrestler_set_state_free(o, state::KnockedDown);
                w->hit_flags = (hit_flags::OffApron | hit_flags::NoDamage);
                o->hit_flags = (hit_flags::OffApron | hit_flags::NoDamage);
                w->pair_other = o->slot;
                o->pair_other = w->slot;
                return 1;
            }
        } else {
            weapon_release(w);  // drops the weapon
            weapon_release(o);
            wrestler_set_state(w, state::RunnerBump);  // the runner's bump
            wrestler_set_state(o, state::RunnerBump);
            return 1;
        }
    }
    if ((u32)((u16)o->state - state::Blocking) < 2 && !(o->pose_flags & pose_flags::FromBehind)) {
        // Into a blocker facing it (0x4F / 0x50).
        weapon_release(w);
        wrestler_set_state(w, state::RunnerBump);
        wrestler_set_state(o, state::BlockHit);  // 0x50 (No Mercy's BlockHit here)
        o->state_step = 2;
        return 1;
    }
    if ((w->run_flags & run_flags::Whipped) && o->state == state::SlumpedInCorner) {
        // A whipped runner into one slumped in the corner.
        wrestler_set_state(w, state::RunnerBump);
        wrestler_set_state_free(o, state::KnockedDown);  // 0x30 knocked down
        o->hit_flags = hit_flags::CornerKnockdown;
        return 1;
    }
    s32 downed = run_target_downed(w, o, held);
    if (downed != 0) {
        if (downed != 1)
            return 0;
        weapon_release(w);
        wrestler_set_state_now(w, state::RunningLeapOverDownedOpponent);  // 0xA1, the run over a downed wrestler
        return 1;
    }
    if ((w->run_flags & run_flags::AfterHop) && hit == w->pair_other && g_wrestlers[hit].state == state::DuckingRunner)
        return 0;  // 0x1D (No Mercy's DuckingRunner here)
    if (o->state == state::DuckingRunner &&(o->scratch_flags & 1))
        return 0;
    if (w->place_action_flags & place_action_flags::OnApron) {
        if (!(o->place_action_flags & (place_action_flags::Busy | place_action_flags::AtCornerPost)) &&
            (mem_u8(A_ARENA_KIND_B5D14) != arena_kind::RaisedPlaceAtFar || w->ring_zone != ring_side::Far)) {
            // From the apron into a standing wrestler: both go down.
            wrestler_set_state_free(w, state::KnockedDown);
            w->hit_flags = (hit_flags::ApronFall | hit_flags::NoDamage);
            wrestler_set_state_free(o, state::KnockedDown);
            o->hit_flags = (hit_flags::OffApron | hit_flags::NoDamage);
            o->pair_other = w->slot;
            return 1;
        }
        if (mode == 0) {
            w->step_vec.x = 0.0f;
            w->step_vec.z = 0.0f;
            w->reversal_flags |= reversal_flags::MoveReversal;
            return 0;
        }
    }
    wrestler_set_state_now(w, state::Running);  // run
    w->state_step = 3;
    return 1;
}

// N64 0x80124E2C: run_collide: a downed opponent in the running path as the target, with C-down held.
// - Needs: not whipped (run_flags 0x20), both in the ring or outside (place_action_flags 0x68), it down (0x200).
// - Returns 2 when it already is the runner_slot.
// - Returns 1 (runner_slot = its slot) when the angle to it is within 682 of the run direction (the
//   facing, or run_dir_copy when run_flags 0x8000), and with 0x8000 the facing becomes run_dir_copy.
// No Mercy: run_target_downed (0x801117E4). The angle comes from line_xz's fourth word (No Mercy
// angle_to).
s32 run_target_downed(Wrestler *w, Wrestler *o, u16 held) {
    if (w->run_flags & run_flags::Whipped)
        return 0;
    if (!(held & btn::CDown))
        return 0;
    if (!(w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
        return 0;
    if (!(o->place_action_flags & place_action_flags::Down))
        return 0;
    if (w->runner_slot == o->slot)
        return 2;
    Vec4 line;  // x dx, y the distance, z dz, w the angle (an s32)
    line_xz(&w->point_120, &o->point_120, &line);
    s32 angle;
    std::memcpy(&angle, &line.w, 4);
    s32 heading = (w->run_flags & run_flags::StartupTurn) ? w->run_dir_copy : w->facing;
    if (!(abs_i(angle_diff(angle, heading)) < 682))
        return 0;
    w->runner_slot = o->slot;
    if (w->run_flags & run_flags::StartupTurn)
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

// N64 0x80124F54: the stop near the ropes at the end of a run at side dir.
// - In the 0x40 place (place_action_flags): only toward dir 2, by point_120.z: mode 0 1 when 280 < z <= 330;
//   mode 1 when z <= 280 moved back by 280 - z in z (wrestler_translate_xyz) and 1.
// - Elsewhere by |x| (dir 1 / 3) or |z| (dir 0 / 2) of point_120: mode 0 1 when 130 <= it < 180;
//   mode 1 from 180 on moved back to 180 (+ for dir 0 / 1, - for 2 / 3) and 1.
// No Mercy: run_corner_stop (0x80111918).
// - The 0x40 place branch is new.
// - Mode 0 tests the absolute coordinate (No Mercy the signed one, 130..180 on dir 0 / 1 and
//   -180..-130 on 2 / 3).
// - The move is wrestler_translate_xyz (No Mercy wrestler_translate).
s32 run_corner_stop(Wrestler *w, s32 mode) {
    if (w->place_action_flags & place_action_flags::RaisedPlace) {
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
        Vec3 back;
        back.x = 0.0f;
        back.y = 0.0f;
        back.z = (f32)(280.0 - z);
        wrestler_translate_xyz(w, &back);
        return 1;
    }
    // ? for a dir outside 0-3 the asm uses f4 unset (whatever the caller left there); 0.0f here.
    f32 along = 0.0f;
    switch (w->dir) {
    case 0: case 2: along = absf(w->point_120.z); break;
    case 1: case 3: along = absf(w->point_120.x); break;
    default: break;
    }
    if (mode == 0) {
        f64 dist = (f64)along;
        if (!(130.0 <= dist))
            return 0;
        return (dist < 180.0) ? 1 : 0;
    }
    f64 dist = (f64)along;
    if (!(180.0 <= dist))
        return 0;
    Vec3 back = {0.0f, 0.0f, 0.0f};
    switch (w->dir) {
    case 0: back.z = (f32)(180.0 - dist); break;
    case 1: back.x = (f32)(180.0 - dist); break;
    case 2: back.z = (f32)(dist - 180.0); break;
    case 3: back.x = (f32)(dist - 180.0); break;
    default: break;
    }
    wrestler_translate_xyz(w, &back);
    return 1;
}

// N64 0x8012F980: states 0x0E / 0x10, shoved across a near edge by rec_a's whip: out or down (0x0E), or up
// into the ring or onto the 0x40 place (0x10).
// - Step 0 sets the place bits of place_action_flags (clears 0x78). In 0x0E: 0x40 with rec_a's +0x58 bit 0x01;
//   without it only sets the own +0x58 bit 0x04 (the place is kept).
// - Step 0 in 0x10: 0x40 with rec_a's +0x58 bit 0x10, else 0x08.
// - Step 0 then plays rec_a's animation + 1 (mode 2).
// - Step 1: place_action_flags 0x100; with +0x58 bit 0x04 from frame 35 the place becomes 0x20; pair_follow at
//   8.0 (+0x58 bit 0x04) or 4.0 with the wall mask 768 / 3072 by dir bit 0; the events 2643 (0x0E) /
//   2644 (0x10).
// No Mercy: state_0E_shoved (0x8011B934).
// - The place is chosen by the state and by the shover's +0x58 bits (No Mercy: by the own
//   scratch_flags, six places).
// - Step 1 sets place_action_flags 0x100 (No Mercy location 0x1000) and switches to 0x20 at frame 35.
// - pair_follow gets a wall mask (768 / 3072) and its scale from +0x58 bit 0x04 (No Mercy: 12.0 / 4.0
//   by 0x3FC, mask 0).
// - The events by state (2643 / 2644), not by grapple_flags 0x04, and the return value of move_event is not
//   used (no pose_flags 0x8000 landing).
void state_0E_shoved(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        if (w->state == state::ShoveAtWallDefender) {  // 0x0E
            if (ctx->rec_a->scratch_flags & 1) {  // ? +0x58 used as flag bits
                w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::RaisedPlace;
            } else {
                w->scratch_flags |= 4;  // ? +0x58 used as flag bits; the place is kept
            }
        } else {  // 0x10
            w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
            if (ctx->rec_a->scratch_flags & 0x10)
                ctx->self->place_action_flags |= place_action_flags::RaisedPlace;
            else
                ctx->self->place_action_flags |= place_action_flags::InRing;
        }
        wrestler_set_anim(ctx->self, ctx->rec_a->anim_id + 1, 2);
        ctx->self->state_step++;
        return;
    case 1: {
        w->place_action_flags |= place_action_flags::BetweenPlaces;
        Wrestler *self = ctx->self;
        if ((self->scratch_flags & 4) && !(self->anim_frame < 35)) {
            self->place_action_flags &= (u16)~place_action_flags::AnyPlace;
            ctx->self->place_action_flags |= place_action_flags::OnFloor;
            self = ctx->self;
        }
        u16 mask = (self->dir & 1) ? 3072 : 768;  // z or x: pushed only along the edge at side dir, so it can cross it
        f32 scale = (self->scratch_flags & 4) ? 8.0f : 4.0f;
        pair_follow(ctx->self, ctx->rec_a, nullptr, scale, mask, 0xFFFFE);
        move_event(ctx, ctx->self->state == state::ShoveAtWallDefender ? 2643 : 2644);
        return;
    }
    default:
        return;
    }
}

// N64 0x80132AA0: state 0x9B, rolling along the ring: to the ring side dir (ring_zone_of; with the
// byte 0x800B5D14 at 4, side 0 becomes 3 or 1 by the sign of pos.x).
// - Step 0: 7522 / 7524 (7523 / 7525 with pose_flags bit 0) by the angle to the side's facing (mode 6).
// - Step 1, kept in bounds (2.0), at its end: 7526 rolling to side dir + 1 (from 7522 / 7523) or 7527
//   to dir - 1 (from 7524 / 7525), its turn and its step to the 185 line spread over its length.
// - Step 2: the roll, kept in bounds, then its animation + 2.
// - Step 3: the events (0x200).
// No Mercy: state_99_roll (0x8011F590).
// - The 0x800B5D14 == 4 rewrite of side 0 is new; the side facings are at 0x80153C10.
// - Step 1 does not clear step_vec.y (wrestler_translate reads only x and z here).
// - Otherwise the same.
void state_9B_roll(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        ctx->self->dir = (s16)ring_zone_of(&w->pos);
        // ? a byte global (0x800B5D14) at 4: side 0 is not used, the roll goes to side 3 or 1
        if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar) {
            Wrestler *self = ctx->self;
            if (self->dir == ring_side::Far)
                self->dir = ((f64)self->pos.x < 0.0) ? ring_side::Left : ring_side::Right;
        }
        Wrestler *self = ctx->self;
        // the angle to the side's facing
        s32 to_side = angle_diff(self->facing, mem_s32(A_SIDE_ANGLES + 4 * (s32)self->dir));
        s32 anim;
        if (ctx->self->pose_flags & pose_flags::FaceDown)
            anim = to_side <= 0 ? 7525 : 7523;
        else
            anim = to_side <= 0 ? 7522 : 7524;
        wrestler_set_anim(ctx->self, anim, 6);
        ctx->self->state_step++;
        return;
    }
    case 1: {
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        Wrestler *self = ctx->self;
        if (self->anim_frames_left > 0)
            return;
        if (!(self->pose_flags & pose_flags::FaceDown))
            ctx->self->facing = angle_add(self->facing, 2048);
        anim_end_apply(ctx->self);
        self = ctx->self;
        s32 ended_anim = self->anim_id, anim, target_angle;
        if (ended_anim < 7522) {
            // ? the original passes stale registers (the caller's s1 / s2) as the animation and the target
            VP_UNDECOMPILED("state_9B_roll: an animation below 7522");
        } else if (ended_anim < 7524) {
            anim = 7526;
            target_angle = mem_s32(A_SIDE_ANGLES + 4 * (((s32)self->dir + 1) & 3));
        } else if (ended_anim < 7526) {
            anim = 7527;
            target_angle = mem_s32(A_SIDE_ANGLES + 4 * (((s32)self->dir - 1) & 3));
        } else {
            // ? the original passes stale registers (the caller's s1 / s2) as the animation and the target
            VP_UNDECOMPILED("state_9B_roll: an animation past 7525");
        }
        wrestler_set_anim(ctx->self, anim, 1);
        self = ctx->self;
        s32 n = self->anim_player[4];  // the animation's frame count
        // n == 0 traps (break) in the original
        ctx->self->turn_step = VP_DIV(angle_diff(target_angle, self->facing), n);
        self = ctx->self;
        switch (self->dir) {
        case ring_side::Far:
            self->step_vec.x = 0.0f;
            ctx->self->step_vec.z = (f32)((185.0 - (f64)ctx->self->point_120.z) / (f64)n);
            break;
        case ring_side::Right:
            self->step_vec.x = (f32)((185.0 - (f64)self->point_120.x) / (f64)n);
            ctx->self->step_vec.z = 0.0f;
            break;
        case ring_side::Near:
            self->step_vec.x = 0.0f;
            ctx->self->step_vec.z = (f32)((-185.0 - (f64)ctx->self->point_120.z) / (f64)n);
            break;
        case ring_side::Left:
            self->step_vec.x = (f32)((-185.0 - (f64)self->point_120.x) / (f64)n);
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
// the place bits of place_action_flags, not the state.
// - Step 0 from 0x08: with run_flags 0x4000 the scripted place and 6915 (mode 2, place 0x10, straight
//   to step 1 next frame); else a turn of a sixth of the angle to turn_step, aux_timer 0, and with
//   +0x58 bit 0x04 place 0x40 and 8217 / 8219 / 8221 / 8223 by the attrs traits (+0x30), else place
//   0x08 -> 0x30 and 6912.
// - Step 0 from 0x20: with run_flags 0x4000 the scripted place and 6917 (0x20 -> 0x10); else the turn,
//   and with +0x58 bit 0x01 place 0x40 and 8207, else 0x20 -> 0x18 and 6913.
// - Step 0 otherwise: the turn, and with +0x58 bit 0x08 place 0x08 and 8218 / 8220 / 8222 / 8224 by
//   the traits, else place 0x20 and 8208.
// - Step 1: place_action_flags 0x01; the slide (run_flags 0x4000) or 6 frames of the turn, then step 2, or step 3
//   when +0x58 is not 0.
// - Step 2: the helper 0x8013397C (scale 2.0) and the events.
// - Step 3: the push out of other bodies (4.0) and bounds, both along one axis, the events.
// No Mercy: state_9A_climb (0x8011FDE8). Different code throughout:
// - The branch is on the place bits (0x08 / 0x20) and run_flags 0x4000, not the state and scratch_flags
//   0x01.
// - No zone_info walls, no bounds_override sets, no weapon drop, no in-under-the-ropes place changes
//   by frame.
// - The turn adds a sixth of the angle 6 times (No Mercy spreads it over 3 frames).
// - A new step 3.
// - The move_event return value is not used (no pose_flags 0x8000 landing).
void state_9C_climb(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        u16 place = w->place_action_flags;
        s32 anim;
        if (place & place_action_flags::InRing) {
            if (w->run_flags & run_flags::RunToApron) {
                pair_scripted_place(w, nullptr, 0);
                ctx->self->place_action_flags &= (u16)~place_action_flags::InRing;
                ctx->self->place_action_flags |= place_action_flags::OnApron;
                wrestler_set_anim(ctx->self, 6915, 2);
                ctx->self->state_step++;
                return;  // step 1 runs from the next frame
            }
            ctx->self->turn_step = angle_diff(w->turn_step, w->facing) / 6;
            ctx->self->aux_timer = 0;
            Wrestler *self = ctx->self;
            if (self->scratch_flags & 4) {  // ? +0x58 used as flag bits
                self->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::RaisedPlace;
                u32 traits = mem_u32(ctx->self->attrs + offsetof(WrestlerAttrs, traits));  // the attribute record's trait bits
                if (traits & (trait::EntryJump | trait::EntryLeapFrog | trait::EntryFlipOver))
                    anim = 8219;
                else if (traits & trait::EntryOverTop)
                    anim = 8221;
                else
                    anim = (traits & trait::EntryWomen) ? 8223 : 8217;
            } else {
                anim = 6912;
                self->place_action_flags &= (u16)~place_action_flags::InRing;
                ctx->self->place_action_flags |= (place_action_flags::OnApron | place_action_flags::OnFloor);
            }
        } else if (place & place_action_flags::OnFloor) {
            if (w->run_flags & run_flags::RunToApron) {
                pair_scripted_place(w, nullptr, 0);
                ctx->self->place_action_flags &= (u16)~place_action_flags::OnFloor;
                ctx->self->place_action_flags |= place_action_flags::OnApron;
                anim = 6917;
            } else {
                ctx->self->turn_step = angle_diff(w->turn_step, w->facing) / 6;
                ctx->self->aux_timer = 0;
                Wrestler *self = ctx->self;
                if (self->scratch_flags & 1) {  // ? +0x58 used as flag bits
                    anim = 8207;
                    self->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                    ctx->self->place_action_flags |= place_action_flags::RaisedPlace;
                } else {
                    self->place_action_flags &= (u16)~place_action_flags::OnFloor;
                    anim = 6913;
                    ctx->self->place_action_flags |= (place_action_flags::InRing | place_action_flags::OnApron);
                }
            }
        } else {
            ctx->self->turn_step = angle_diff(w->turn_step, w->facing) / 6;
            ctx->self->aux_timer = 0;
            Wrestler *self = ctx->self;
            if (self->scratch_flags & 8) {  // ? +0x58 used as flag bits
                self->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::InRing;
                u32 traits = mem_u32(ctx->self->attrs + offsetof(WrestlerAttrs, traits));  // the attribute record's trait bits
                if (traits & (trait::EntryJump | trait::EntryLeapFrog | trait::EntryFlipOver))
                    anim = 8220;
                else if (traits & trait::EntryOverTop)
                    anim = 8222;
                else if (traits & trait::EntryWomen)
                    anim = 8224;
                else
                    anim = 8218;
            } else {
                anim = 8208;
                self->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::OnFloor;
            }
        }
        wrestler_set_anim(ctx->self, anim, 3);
        ctx->self->state_step++;
    }
        [[fallthrough]];
    case 1: {
        ctx->self->place_action_flags |= place_action_flags::Busy;
        Wrestler *self = ctx->self;
        if (self->run_flags & run_flags::RunToApron) {
            if (pair_slide_step(self, nullptr))
                ctx->self->state_step++;
            return;
        }
        ctx->self->facing = angle_add(self->facing, self->turn_step);
        self = ctx->self;
        self->aux_timer = (u16)(self->aux_timer + 1);
        if ((s16)self->aux_timer < 6)
            return;
        self = ctx->self;
        if (self->scratch_flags != 0)  // ? +0x58 compared whole
            self->state_step += 2;
        else
            self->state_step += 1;
        return;
    }
    case 2:
        wrestler_push_bounds_along_side(ctx, 2.0f);  // the push out of other bodies (4.0) and bounds at 2.0
        move_event(ctx, 0);
        return;
    case 3: {
        u16 mask = (w->dir & 1) ? 3072 : 768;  // one axis, z or x, by the side faced
        wrestler_move_step_b(w, mask, 4.0f);
        keep_in_bounds_self(ctx->self, 4.0f, mask, 2);
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x8013D764: state 0xA2, a running grapple: kept in bounds by the state table.
// - Step 0: style 1 or 3 by rear (grapple_flags 0x80) against the move (104 the other way); the move's
//   follow-up move (+4), if it has one, set to 73 for move 104 from behind or 30 for another move from
//   the front; pos moved to the pelvis; and the current animation + the style (mode 2).
// - Step 1: the events (0x480).
// No Mercy: state_A0_running_grapple_attacker (0x80129F04). The animation is anim_id + style (No
// Mercy: move_anim_id(w, style)); no move_table_break in step 1.
void state_A2_running_grapple_attacker(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 style;
        if (w->move_num == 104)
            style = (w->grapple_flags & grapple_flags::Rear) ? 3 : 1;
        else
            style = (w->grapple_flags & grapple_flags::Rear) ? 1 : 3;
        Wrestler *self = ctx->self;
        u32 move_rec = self->move;
        if (mem_s16(move_rec + 4) != 0) {
            if (self->move_num == 104) {
                if (self->grapple_flags & grapple_flags::Rear)
                    mem_w16(move_rec + 4, 73);
            } else if (!(self->grapple_flags & grapple_flags::Rear)) {
                mem_w16(move_rec + 4, 30);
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

// N64 0x8013D880: state 0xA3, taken by a running grapple: kept in bounds by the state table.
// - Step 0: the scripted place against rec_a and its animation + 1 (mode 2).
// - Step 1: the slide.
// - Step 2: the events (0x7A00).
// No Mercy: state_A1_running_grapple_defender (0x8012A034). No move_table_break in step 2.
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

// N64 0x8013E35C: the slot the wrestler would overlap after moving by delta (it is moved back).
// No Mercy: wrestler_probe_contact (0x8012BF50).
// - wrestler_push_apart here takes no `other` argument (w, 0.0, mask 0, exclude, mode 0).
// - The vector's y is not zeroed for a null delta nor negated for the move back, which changes nothing
//   since this game's wrestler_translate reads only x and z.
s32 wrestler_probe_contact(Wrestler *w, const Vec3 *delta, s32 exclude) {
    Vec3 step;
    if (delta) {
        step = *delta;  // ? the original copies 16 bytes (one word past the vector); only x and z are read
    } else {
        step.x = 0.0f;
        step.y = 0.0f;  // ? left unset on the stack in the original (not read)
        step.z = 0.0f;
    }
    wrestler_translate(w, &step);
    s32 hit = wrestler_push_apart(w, 0.0f, 0, exclude, 0);
    step.x = -step.x;
    step.z = -step.z;
    wrestler_translate(w, &step);
    return hit;
}

// N64 0x8013EA60: the walls the wrestler would touch after moving by delta (it is moved back).
// No Mercy: wrestler_probe_walls (0x8012C884). The move back negates only x and z (y is left
// unset on the stack); this game's wrestler_translate reads only x and z, so no difference in effect.
// Returns keep_in_bounds' 32 bits (No Mercy 16); run_start tests the high half.
u32 wrestler_probe_walls(Wrestler *w, u32 joints, const Vec3 *delta) {
    wrestler_translate(w, delta);
    u32 dirs = keep_in_bounds(w, nullptr, nullptr, 1.0f, nullptr, nullptr, nullptr, 0, joints, 0);
    Vec3 back;
    back.x = -delta->x;
    back.y = 0.0f;  // ? left unset on the stack in the original (not read)
    back.z = -delta->z;
    wrestler_translate(w, &back);
    return dirs;
}

// N64 0x80144304: the d-pad as a ring side (0 up, 1 right, 2 down, 3 left), or -1.
// No Mercy: dpad_to_side (0x80132EEC). No difference found.
s32 dpad_to_side(u16 buttons) {
    if (buttons & btn::DUp) return ring_side::Far;
    if (buttons & btn::DRight) return ring_side::Right;
    if (buttons & btn::DDown) return ring_side::Near;
    return (buttons & btn::DLeft) ? ring_side::Left : ring_side::None;
}

// N64 0x801443C8: the diagonal as a corner (0 up-right, 1 down-right, 2 down-left, 3 up-left), or -1.
// No Mercy: dpad_diagonal_quadrant (0x80132F90). No difference found (the same result, tested as a
// chain of compares).
s32 dpad_diagonal_quadrant(u16 buttons) {
    u16 pad = buttons & btn::DPad;
    if (pad == (btn::DUp | btn::DRight)) return ring_corner::FarRight;
    if (pad == (btn::DDown | btn::DRight)) return ring_corner::NearRight;
    if (pad == (btn::DDown | btn::DLeft)) return ring_corner::NearLeft;
    return pad != (btn::DUp | btn::DLeft) ? ring_corner::None : ring_corner::FarLeft;
}

// N64 0x8014A9FC: the dive w may make from the turnbuckle at `o` (0 for none), by w's trait bits
// (attrs +0x34):
// - At a wrestler in state 0x8B before step 3: 279 / 280 (traits 0x100000, 0x200000 when it has place
//   bit 0x20).
// - At one on the apron (0x10): 263 (traits 0x80).
// - At one with 0x40 when w may not act (wrestler_may_act) and faces side 1 or 2: 263.
// - In the ring (0x48): at a downed one 262 if allowed, else 261 (traits 0x40); at a standing one 257
//   if allowed, else 256 (traits 0x20).
// - At one with 0x20: 264 at a downed one (traits 0x100), else 263 (traits 0x80).
// No Mercy: climb_check (0x8013A738).
// - The traits are at attrs +0x34 (No Mercy +0x38).
// - A new 263 case for a target with place 0x40 while w may not act and faces side 1 / 2 (no trait
//   check).
// - The downed test (No Mercy's dive_target_down) is inline: +0x72 bits 0x03 (No Mercy action_flags 0xC0)
//   with states 71-72 / 96-97 down, 75-78 down unless the move's +0x1C bit 0x800000 (the own move
//   with +0x72 bit 0x01, else the opponent's), else place_action_flags 0x200 (No Mercy action_flags 0x08).
// - The "allowed" check is 0x800FB940 (No Mercy move_allowed).
s32 climb_check(Wrestler *w, Wrestler *o) {
    u32 traits = mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a));  // the attribute record's trait bits
    if (o->state == state::CarryDefender && o->state_step < 3) {  // 0x8B (No Mercy's CarryDefender here)
        u32 trait_bit = (o->place_action_flags & place_action_flags::OnFloor) ? 0x200000 : 0x100000;
        if (traits & trait_bit)
            return (trait_bit & 0x200000) ? 280 : 279;
    }
    if ((o->place_action_flags & place_action_flags::OnApron) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80))
        return 263;
    if ((o->place_action_flags & place_action_flags::RaisedPlace) && !wrestler_may_act(w) && (u32)((u16)w->dir - 1) < 2)
        return 263;
    if (o->place_action_flags & (place_action_flags::InRing | place_action_flags::RaisedPlace)) {
        s32 down = 0;
        if (o->hold_flags & hold_flags::InHold) {  // ? +0x72 (No Mercy's action_flags 0xC0 here)
            s32 hold_index = (s16)(u16)(o->state - state::PinAttacker);
            if ((u32)hold_index < 27) {
                switch (hold_index) {
                case 0: case 1: case 25: case 26:  // states 71, 72, 96, 97
                    down = 512;
                    break;
                case 4: case 5: case 6: case 7: {  // states 75-78: down unless the move says not
                    u32 move_rec;
                    if (o->hold_flags & hold_flags::Holding) {
                        move_rec = o->move;
                    } else {
                        // the original does not check the slot
                        if ((u32)o->opponent >= 4) VP_UNDECOMPILED("climb_check: opponent slot past the four wrestlers");
                        move_rec = g_wrestlers[o->opponent].move;
                    }
                    if (!(mem_u32(move_rec + 28) & 0x800000))
                        down = 512;
                    break;
                }
                default:
                    break;
                }
            }
        } else if (o->place_action_flags & place_action_flags::Down) {
            down = 512;
        }
        if (down) {
            if (move_allowed(w, o, 262))  // allowed (No Mercy's move_allowed)
                return 262;
            if (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x40)
                return 261;
        } else {
            if (move_allowed(w, o, 257))
                return 257;
            if (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x20)
                return 256;
        }
    }
    if (!(o->place_action_flags & place_action_flags::OnFloor))
        return 0;
    s32 down = 0;
    if (o->hold_flags & hold_flags::InHold) {
        s32 hold_index = (s16)(u16)(o->state - state::PinAttacker);
        if ((u32)hold_index < 27) {
            switch (hold_index) {
            case 0: case 1: case 25: case 26:
                down = 512;
                break;
            case 4: case 5: case 6: case 7: {
                u32 move_rec;
                if (o->hold_flags & hold_flags::Holding) {
                    move_rec = o->move;
                } else {
                    // the original does not check the slot
                    if ((u32)o->opponent >= 4) VP_UNDECOMPILED("climb_check: opponent slot past the four wrestlers");
                    move_rec = g_wrestlers[o->opponent].move;
                }
                if (!(mem_u32(move_rec + 28) & 0x800000))
                    down = 512;
                break;
            }
            default:
                break;
            }
        }
    } else if (o->place_action_flags & place_action_flags::Down) {
        down = 512;
    }
    if (down)
        return (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x100) ? 264 : 0;
    return (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80) ? 263 : 0;
}

// N64 0x8014F9D8: after a move (settle): clears update_flags 0x01, takes the ring zone from point_120,
// faces the zone's side-back angle (table 0x80153C20 by zone) and snaps to point_120's x/z, with the
// zone's side pinned to +-265 (zone 0: z = 265, 1: x = 265, 2: z = -265, 3: x = -265).
// No Mercy: apron_settle_on_side (0x8013F8E4). No difference found.
void apron_settle_on_side(Wrestler *w) {
    w->update_flags &= (u16)~update_flags::RunAgain;
    w->ring_zone = (s16)ring_zone_of(&w->point_120);
    // The facing index is the s16 of ring_zone_of's return (sll 16 / sra 14), the stored zone.
    w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone);  // No Mercy's side_back table
    w->pos.x = w->point_120.x;
    w->pos.z = w->point_120.z;
    switch (w->ring_zone) {  // re-read as s16 from +0x82
    case ring_side::Far: w->pos.z = 265.0f; break;     // 0x43848000
    case ring_side::Right: w->pos.x = 265.0f; break;
    case ring_side::Near: w->pos.z = -265.0f; break;   // 0xC3848000
    case ring_side::Left: w->pos.x = -265.0f; break;
    default: break;
    }
}

// N64 0x801214E0: states 0x15 / 0x16, whipped outside the ring into the ring's side (0x15; also the raised
// place's side) or the barrier (0x16) (7215), turning toward the facing of the side w->dir (the 0x80153C20
// table) over 5 frames.
// - A mash (A, B, L, R; one try, not when the opponent is in a finisher mode and w is not) rolls
//   chance_roll kind 3 to stay up.
// - At the animation's end: stayed up 7217 (0x15) / 7214 (0x16) into step 3, else 7216 (0x15) /
//   7213 (0x16) into step 2.
// - Step 2, the time down: move_event 0x24C, then the escape time and the mash count reset.
// - Step 3: move_event 0x45.
// No Mercy: state_15_run_into_wall (0x800E6424).
// - Handles two states, with animation ids by state.
// - The turn target is the table angle 0x80153C20[dir & 3] (No Mercy: the angle of the zone_info
//   vector) through angle_diff, divided by 5 and applied while count_timer < 6 (No Mercy / 6, < 7).
// - No landing sound at the animation's end; move_event bits 0x24C / 0x45 as No Mercy.
void state_15_run_into_wall(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 7215, 3);
        // ? dir is read as u16 here (lhu), types.h has s16; masked with 3 so the sign does not matter
        s32 turn = angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * ((u16)w->dir & 3)), w->facing);
        w->count_timer = 0;
        w->state_step++;
        w->turn_step = turn / 5;
        [[fallthrough]];
    }
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 6)
            w->facing = angle_add(w->facing, w->turn_step);
        if (!(w->run_flags & run_flags::AfterHop) &&
            ((w->meter_flags & meter_flags::FinisherMode) || !(ctx->rec_a->meter_flags & meter_flags::FinisherMode))) {
            // ? +0x58 (types.h: scratch_flags) is used as flag bits: 0x01 tried, 0x02 stayed up
            if (!(w->scratch_flags & 1) && (ctx->pressed & (btn::A | btn::B | btn::L | btn::R))) {
                w->scratch_flags |= 1;
                if (chance_roll(w, nullptr, 3))
                    w->scratch_flags |= 2;
            }
        }
        if (w->anim_frames_left > 0)
            return;
        {
            s32 anim;
            if (w->scratch_flags & 2) {
                anim = (w->state == state::RunIntoWall) ? 7217 : 7214;
                w->state_step = 3;
            } else {
                anim = (w->state == state::RunIntoWall) ? 7216 : 7213;
                w->state_step++;
            }
            wrestler_set_anim(w, anim, 3);
        }
        return;
    case 2:
        if (move_event(ctx, 0x24C)) {
            w->escape = (s16)escape_time(w, nullptr, 4);  // No Mercy's escape_time(w, nullptr, 4)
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

// N64 0x80123004: from run_start: running at side w->dir from close to it, facing away from it.
// - In the ring (place_action_flags 0x08): past 150 along dir (z for 0 / 2, x for 1 / 3) and within 967 of the
//   angle inward from that side (A_SIDE_IN_ANGLES 0x80153C20[dir]).
// - Otherwise, or failing that, in the 0x40 place (place_action_flags): only toward dir 2, with z < 310 and
//   within 967 of 0x80153C20[2].
// No Mercy: run_toward_ropes_check (0x80110308).
// - The ring test is place_action_flags 0x08 (No Mercy location 0x01).
// - A second test No Mercy does not have: in the 0x40 place, dir 2 and z < 310, against the table's
//   entry 2; a failed ring test falls through to it instead of returning 0.
s32 run_toward_ropes_check(Wrestler *w) {
    if (w->place_action_flags & place_action_flags::InRing) {
        s32 past_line = 0;
        switch (w->dir) {
        case ring_side::Far: past_line = 150.0 < (f64)w->pos.z; break;
        case ring_side::Right: past_line = 150.0 < (f64)w->pos.x; break;
        case ring_side::Near: past_line = (f64)w->pos.z < -150.0; break;
        case ring_side::Left: past_line = (f64)w->pos.x < -150.0; break;
        default: break;
        }
        if (past_line && abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * w->dir), w->facing)) < 967)
            return 1;
    }
    if (!(w->place_action_flags & place_action_flags::RaisedPlace))
        return 0;
    if (w->dir != ring_side::Near)
        return 0;
    if (!((f64)w->pos.z < 310.0))
        return 0;
    return abs_i(angle_diff(mem_s32(0x80153C28), w->facing)) < 967;
}

// N64 0x801375E4: state 0x08, a running weapon strike.
// - 7825 with generic move 42 when weapon_flags bit 0x02, else 7821 with move 41.
// - strike_hit_test kind 3, strike_land 0x400 on the one hit.
// - Slides (scale 2), strike_keep_in_bounds, move_event 0.
// No Mercy: state_08_run_weapon_strike (0x801240F4).
// - The animation and move come from weapon_flags 0x02 (two fixed pairs) where No Mercy plays 12492 + 5 x
//   weapon_anim_family with move 109.
// - The frame's movement is wrestler_slide(2.0) and strike_keep_in_bounds where No Mercy calls
//   strike_keep_in_bounds.
void state_08_run_weapon_strike(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 anim, move;
        if (ctx->self->weapon_flags & weapon_flags::WeaponKindBelow5) {  // ? +0x70 bit 0x02 (a weapon kind; bit 0x01 is holding one)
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
        s32 hit_slot = strike_hit_test(ctx->self, 3);
        if (hit_slot != -1) {
            ctx->self->state_step++;
            // the original does not check the slot
            if ((u32)hit_slot >= 4) VP_UNDECOMPILED("strike_hit_test slot out of range");
            strike_land(ctx->self, &g_wrestlers[hit_slot], 0x400);
        }
        [[fallthrough]];
    }
    case 2:
        wrestler_slide(ctx->self, 2.0f);
        strike_keep_in_bounds(ctx->self);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x801409B0: the common end of a move's animation (once anim_frames_left < 2), by `bits`:
// - 0x40: generic move 0x80154340[bits & 0x3F] and apply_damage(self, rec_a, self).
// - 0x2000: apply_damage on the opponent (or with 0x4000 on itself) and point_rule_deduct(.., 2) when
//   the move's attribute bit 0x04000000 is set and w is not in the 0x40 place.
// - 0x400: move_chain_check (a chain returns 1 at once).
// - 0x80: a statistic (kind bits & 0x3F; 0x100 for the opponent).
// - Then anim_end_apply and wrestler_unpair.
// - 0x200: wrestler_settle_pose (with 0x800 move_aftermath_check), else state 0x33 keeping +0x58 bit
//   0x200.
// - Returns 1 when the animation ended.
// No Mercy: move_event (0x8012F660).
// - 0x40 is one apply_damage(self, rec_a, self) where No Mercy calls hit_move_copy(w, w) and
//   apply_damage(rec_a, w).
// - 0x2000 is apply_damage(rec_a, rec_a, self) / apply_damage(self, self, rec_a) (No Mercy
//   hit_move_copy + apply_damage), followed by a point_rule_deduct(x, 2) No Mercy does not have, gated by
//   place_action_flags 0x40 and the move's +0x1C bit 0x04000000.
// - stats_count takes 2 arguments (No Mercy also passes the opponent record).
// - The flag kept across state 0x33 is +0x58 0x200 (No Mercy contact_flags 0x40).
// - The generic move table is 0x80154340 (No Mercy 0x8014DB00).
s32 move_event(WrestlerCtx *ctx, u32 bits) {
    Wrestler *w = ctx->self;
    if (!(w->anim_frames_left < 2))
        return 0;
    if (bits & 0x40) {
        wrestler_set_generic_move(w, mem_u8(0x80154340 + (bits & 0x3F)));
        apply_damage(ctx->self, ctx->rec_a, ctx->self);
    }
    if (bits & 0x2000) {
        if (bits & 0x4000) {
            apply_damage(ctx->rec_a, ctx->rec_a, ctx->self);
            // ? the place test is on self, the move attribute on rec_a's move
            if (!(ctx->self->place_action_flags & place_action_flags::RaisedPlace) && (mem_u32(ctx->rec_a->move + 0x1C) & 0x04000000))
                point_rule_deduct(ctx->self, 2);
        } else {
            apply_damage(ctx->self, ctx->self, ctx->rec_a);
            if (!(ctx->self->place_action_flags & place_action_flags::RaisedPlace) && (mem_u32(ctx->self->move + 0x1C) & 0x04000000))
                point_rule_deduct(ctx->rec_a, 2);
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
    // ? +0x58 (types.h: scratch_flags) as flag bits: 0x200 (a dodged striker) survives the settle
    if (w->scratch_flags & scratch_flags::StrikeDodged) {
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle
        ctx->self->scratch_flags |= scratch_flags::StrikeDodged;
        return 1;
    }
    wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle
    return 1;
}

// N64 0x8014133C: at the end of an animation: end_pose = the animation's end pose (anim_player +7),
// facing += its turn (the word at anim_player +0), then pose_lying_set_flags and anim_end_height.
// No Mercy: anim_end_apply (0x8012FFF0). No difference found (the turn is read straight from the
// anim player's first word where No Mercy calls anim_turn).
void anim_end_apply(Wrestler *w) {
    w->end_pose = w->anim_player[7];
    u32 turn = (u32)w->anim_player[0] << 24 | (u32)w->anim_player[1] << 16 |
               (u32)w->anim_player[2] << 8 | w->anim_player[3];
    w->facing = angle_add(w->facing, (s32)turn);
    pose_lying_set_flags(w);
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

// N64 0x80143B00: where a line from `from` at `angle` meets the rope square (x / z +-230): writes x
// and z to *out (when given) and returns that point's ring zone.
// No Mercy: side_point (0x80132700). The point's y is never set (No Mercy sets 90): only x and z are
// written to *out, and ring_zone_of reads only x and z.
s32 side_point(const Vec3 *from, s32 angle, Vec3 *out) {
    Vec3 hit;  // ? hit.y is left unset (stack), as the original; nothing reads it
    if (angle == 0) {
        hit.x = from->x;
        hit.z = 230.0f;
    } else if (angle == 1024) {
        hit.x = 230.0f;
        hit.z = from->z;
    } else if (angle == 2048 || angle == -2048) {
        hit.x = from->x;
        hit.z = -230.0f;
    } else if (angle == -1024) {
        hit.x = -230.0f;
        hit.z = from->z;
    } else {
        f32 zline = (u32)(angle + 1023) < 2047 ? 230.0f : -230.0f;
        f32 dist = absf(zline - from->z);
        dist = absf(dist / cosf_n64(angle_to_float(angle)));
        f32 x = dist * sinf_n64(angle_to_float(angle)) + from->x;
        if (-230.0 <= (f64)x && (f64)x <= 230.0) {
            hit.x = x;
            hit.z = zline;
        } else {
            f32 xline = angle < 0 ? -230.0f : 230.0f;
            dist = absf(xline - from->x);
            dist = absf(dist / sinf_n64(angle_to_float(angle)));
            f32 z = dist * cosf_n64(angle_to_float(angle)) + from->z;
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

// N64 0x8014BDFC: state 0x81, the running flying move (278) off a run at a side.
// - Step 0: runs (corner_run_step) until it takes off, starts move 278 with move_anim_id 0 (end place
//   forced to 7 in the 0x40 place).
// - Step 1: clears the slot's frame bit and tries special_move_kind (a hit counts a statistic and goes
//   to step 2).
// - Steps 1-2: past anim_player +9 a slide (scale by the frames left, lying sets pose_flags 0x6000),
//   aerial_step 1.
// - At the end: a hit (step 2) settles in 0x33; a miss (step 1) adds the move's spirit, a lying
//   landing hurts itself (generic move 35), wrestler_settle_pose.
// No Mercy: state_78_running_move (0x8013B9E0).
// - No dive_flags reset at the start; sets anim_player +6 = 7 in the 0x40 place.
// - The frame bit is cleared only in step 1 and unconditionally (No Mercy every frame of steps 1-2
//   unless dive_flags 8).
// - A hit is the step reached (No Mercy dive_flags 8) and always counts a statistic.
// - A slide past anim_player +9 replaces No Mercy's aerial_push_apart(w, 0).
// - The miss ending is inline (spirit, generic move 35 + apply_damage, settle pose) where No Mercy
//   calls special_move_land; stats_count takes 2 arguments.
void state_81_running_move(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0:
        if (corner_run_step(ctx)) {
            wrestler_start_move(ctx->self, ctx->slot, 278);
            wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 1);
            Wrestler *w = ctx->self;
            if (w->place_action_flags & place_action_flags::RaisedPlace)
                w->anim_player[6] = 7;  // the end place
            w->state_step++;
        }
        return;
    case 1:
        // 0x80174EF4: the frame bits (No Mercy's g_frame_bits); 0x801543BC: the per-slot bits
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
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
                w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        }
        aerial_step(ctx->self, ctx->rec_a, 1);
        if (ctx->self->anim_frames_left > 0)
            return;
        anim_end_apply(ctx->self);
        w = ctx->self;
        if (w->state_step == 1) {  // missed
            wrestler_add_spirit(w, mem_s8(w->move + 0x18));  // the move's spirit (record +0x18)
            if (pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);
            return;
        }
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle
        return;
    }
    default:
        return;
    }
}

// N64 0x8014C1B4: state 0x7A, a running move at a target off the side (move_num).
// - Step 0: 267 straight to step 4, else the take-off move_anim_id 0.
// - Step 1: then move_anim_id 1 (once the take-off ends).
// - Step 2: clears the slot's frame bit; from anim_player +8 place_action_flags 0x20 replaces 0x08;
//   special_move_kind (a hit counts a statistic, step 3); unless the end place (anim_player +6) is 2,
//   place_action_flags 0x08 replaces 0x20.
// - Steps 2-3: wrestlers_knock_off_apron(1, 0x400) every frame, pose_flags 0x40 until anim_player +9; from there
//   end place 2 slides (as state 0x81) and keeps in bounds with mask 0, else keeps in bounds with mask
//   3072 / 768 by +0x92 bit 0.
// - At the end: a hit (step 3) settles in 0x33; a miss (step 2) the move's spirit, a lying landing
//   hurts itself, wrestler_settle_pose.
// - Step 4 (move 267): the bounds unless end place 2, move_event 0x2000.
// No Mercy: state_71_running_target_move (0x8013BB78).
// - No dive_flags reset and no wall_push_dirs / bounds_override setup in step 0.
// - The frame bit is cleared in step 2 only and unconditionally.
// - The place flags are place_action_flags 0x08 / 0x20 (No Mercy location 0x01 / 0x04, set at its hit window
//   from AP_HIT_FROM, here anim_player +8).
// - A hit is the step reached (No Mercy dive_flags 8) and always counts a statistic.
// - Past anim_player +9 end place 2 slides instead of aerial_push_apart, and the other places call
//   keep_in_bounds_self(4.0, 3072 / 768, 0xFFFFE) alone where No Mercy moves along its wall_push_dirs
//   (wrestler_move_step_b) and then keeps in bounds with mask 0; step 4 likewise.
// - The miss ending is inline where No Mercy calls special_move_land; stats_count takes 2 arguments.
void state_7A_running_target_move(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0: {
        Wrestler *w = ctx->self;
        wrestler_start_move(w, ctx->slot, w->move_num);
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 1);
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
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 1), 1);
        ctx->self->state_step++;
        return;
    case 2: {
        // 0x80174EF4: the frame bits (No Mercy's g_frame_bits); 0x801543BC: the per-slot bits
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        Wrestler *w = ctx->self;
        if (!(w->anim_frame < (s32)w->anim_player[8])) {
            w->place_action_flags &= (u16)~place_action_flags::InRing;
            ctx->self->place_action_flags |= place_action_flags::OnFloor;
        }
        // ? a2 is not set: the kind is the caller's leftover register (special_move_kind replaces it
        // for the moves it knows)
        if (special_move_kind(ctx->self, ctx->rec_a, 1)) {
            stats_count(ctx->self, 0);
            ctx->self->state_step++;
        }
        w = ctx->self;
        if (w->anim_player[6] != 2) {
            w->place_action_flags &= (u16)~place_action_flags::OnFloor;
            ctx->self->place_action_flags |= place_action_flags::InRing;
        }
        [[fallthrough]];
    }
    case 3: {
        ctx->self->pose_flags |= pose_flags::Airborne;
        wrestlers_knock_off_apron(ctx->self, 1, 0x400);  // No Mercy: wrestlers_knock_off_apron(w, 0x400)
        Wrestler *w = ctx->self;
        if (!(w->anim_frame < (s32)w->anim_player[9])) {
            w->pose_flags &= (u16)~pose_flags::Airborne;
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
                        w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
                }
                keep_in_bounds_self(ctx->self, 4.0f, 0, 0xFFFFE);
            } else {
                // ? +0x92 bit 0 picks the bounds mask (No Mercy's run_target bit 0 picked wall_push_dirs)
                keep_in_bounds_self(w, 4.0f, ((u16)w->run_target & 1) ? 3072 : 768, 0xFFFFE);
            }
            w = ctx->self;
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w = ctx->self;
        if (w->state_step == 2) {  // missed
            wrestler_add_spirit(w, mem_s8(w->move + 0x18));  // the move's spirit (record +0x18)
            if (pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);
            return;
        }
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle
        return;
    }
    case 4: {
        Wrestler *w = ctx->self;
        if (w->anim_player[6] != 2)
            keep_in_bounds_self(w, 4.0f, ((u16)w->run_target & 1) ? 3072 : 768, 0xFFFFE);
        move_event(ctx, 0x2000);
        return;
    }
    default:
        return;
    }
}

// N64 0x800F50E0: state 0x1E, the runner going over someone ducking it at L (0x1D): 7124, run_flags
// 0x1A0, generic move 43 applied to the runner itself (apply_damage, the other as attacker), running
// on; at the animation's end back to the run (0x03 step 2), the rebound count kept if it had a run going.
// No Mercy: state_1E_run_hop_over (0x800E7658).
// - The first call is weapon_release(w) with no second argument (No Mercy weapon_release(w, 0)).
// - Animation 7124 (No Mercy 11978); generic move 43 (No Mercy 31).
// - One call apply_damage(w, rec_a, w) where No Mercy calls hit_move_copy(w, w) then
//   apply_damage(rec_a, w).
// - Otherwise the same.
void state_1E_run_hop_over(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        weapon_release(w);
        wrestler_set_anim(w, 7124, 2);
        w->run_flags |= (run_flags::Whipped | run_flags::AfterHop | run_flags::Hopping);
        wrestler_set_generic_move(w, 43);
        apply_damage(w, ctx->rec_a, w);  // move 43 on the runner itself (No Mercy's hit_move_copy + apply_damage)
        w->state_step++;
        [[fallthrough]];
    case 1:
        run_step(ctx, 1);
        if (w->anim_frames_left > 0)
            return;
        w->run_flags &= (u16)~run_flags::Hopping;
        if (w->hop_overs > 0)
            w->run_flags &= (u16)~run_flags::AfterHop;
        else
            w->rebound_count = 0;
        w->hop_overs = (s16)(w->hop_overs + 1);
        wrestler_set_state_now(w, state::Running);  // run
        w->state_step = 2;
        w->reversal_flags &= (u8)~reversal_flags::MoveReversal;
        return;
    default:
        return;
    }
}

// N64 0x8012F7C4: states 0x0D and 0x0F, the attacker's side of an Irish whip that becomes a shove across a near
// edge.
// - Step 0: the distance to the other (line_xz) kept by slot at 0x8015DBF0, and the animation by state and
//   +0x58: 0x0D 8229 (0x01) / 8225 (0x08) / 7207, 0x0F 8231 (0x02) / 8227 (0x10) / 7209, mode 2.
// - Step 1 (and step 0 on): while count_timer, counted down, stays >= 0 it moves by step_vec, turns by
//   turn_step, turns the other to face it and puts the other's x / z that distance ahead of it; then
//   pair_follow (4.0, mask 0xC00 with dir bit 0x01, else 0x300) and the events.
// - Other steps do nothing.
// No Mercy: state_0D_shove (0x8011B5B0). Much shorter:
// - No places, no bounds_override sets, no copying of scratch_flags / grapple_flags to the other, no
//   pair_scripted_place / pair_slide_step.
// - The distance is kept in a table by slot (No Mercy's hold_dist field).
// - The motion is a step_vec / turn_step slide with count_timer counted down (No Mercy slides with
//   pair_slide_step) and the other is placed with point_at_offset straight into its pos x / z (No Mercy a
//   vec_sub and wrestler_translate).
// - The pair_follow scale is always 4.0 with a mask 0xC00 / 0x300 by dir bit 0x01 (No Mercy 12.0 / 4.0 by
//   place, mask 0).
// - Steps other than 0 and 1 return at once (No Mercy step 2 follows and runs the events).
void state_0D_shove(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        // 0x8015DBF0: the hold distance by slot (No Mercy's hold_dist)
        mem_wf32(0x8015DBF0 + 4u * (u32)ctx->slot, line_xz(&w->pos, &ctx->rec_a->pos, nullptr));
        u16 counter = w->scratch_flags;
        s32 anim;
        if (w->state == state::ShoveAtWallAttacker) {  // 0x0D
            if (counter & 1)
                anim = 8229;
            else if (counter & 8)
                anim = 8225;
            else
                anim = 7207;
        } else {  // 0x0F
            if (counter & 2)
                anim = 8231;
            else if (counter & 0x10)
                anim = 8227;
            else
                anim = 7209;
        }
        wrestler_set_anim(w, anim, 2);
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
            Vec3 offset = {0.0f, 0.0f, mem_f32(0x8015DBF0 + 4u * (u32)ctx->slot)};
            point_at_offset(&w->pos, &offset, w->facing, &ctx->rec_a->pos);
        }
        pair_follow(w, ctx->rec_a, nullptr, 4.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x800F4F2C: state 0x1D, L at a runner.
// No Mercy: state_1D_l_vs_runner (0x800E7498) (the group file lists no counterpart; this is it, line for
// line).
// - Animations 7122 / 7121 (No Mercy 11976 / 11975); the attribute word is attrs +0x30 (No Mercy +52).
// - The pushed wrestler is not checked against 4 before indexing, and it is skipped when its state is 4
//   before the state 3 / step 2 test (No Mercy tests only state 3 step 2).
// - Plays 7122 (trait LeapRunner, or bit 0x400000 with a d-pad direction held) or 7121.
// - Within the strike window (anim_player[8] to [9]) it counts as dodging (scratch_flags 0x01), and a
//   runner it is pushed into that is in 0x03 step 2 goes over it (0x1E), paired to this wrestler.
// - After the window the slide; bounds; events.
void state_1D_l_vs_runner(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->scratch_flags &= 0xFFFE;
    if (w->state_step == 0) {
        u32 attr_bits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
        u32 alt_anim = (attr_bits & trait::LeapOrDropRunner) ? (u32)(ctx->buttons & btn::DPad) : (attr_bits & trait::LeapRunner);
        wrestler_set_anim(w, alt_anim ? 7122 : 7121, 3);
        w->state_step++;
        return;
    }
    if (w->state_step < 0 || w->state_step > 2)
        return;
    // anim_player[8] / [9]: the first / last frame of the strike window (No Mercy's AP_HIT_FROM / AP_HOLD_FRAME)
    if (w->state_step == 1 && !(w->anim_frame < w->anim_player[8]) && !(w->anim_player[9] < w->anim_frame)) {
        w->scratch_flags |= 1;
        s32 hit_slot = wrestler_probe_contact(w, nullptr, -1);
        if (hit_slot != -1) {
            // the original does not check hit_slot against the four wrestlers
            if ((u32)hit_slot >= 4)
                VP_UNDECOMPILED("state_1D_l_vs_runner: pushed into a slot past the four wrestlers");
            Wrestler *runner = &g_wrestlers[hit_slot];
            // ? the state is tested against 4 first, then state and step as one word against 0x00030002
            // (state 3, step 2): the first test can never decide anything the second does not
            if (runner->state != state::RunningRopeRebound && ((u32)(u16)runner->state << 16 | (u16)runner->state_step) == 0x00030002) {
                runner->opponent = w->slot;
                runner->pair_other = w->slot;
                wrestler_set_state_now(runner, state::RunnerHopOver);  // 0x1E, the runner hopping over
                w->state_step++;
            }
        }
    }
    if (w->anim_player[9] < w->anim_frame)
        wrestler_slide(w, 4.0f);
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    move_event(ctx, 0);
}

// N64 0x800F9E7C: the rope rebound animations' slide into the ropes (7105 / 7107) and, after sinking a
// little further, back off them (7106 / 7108), by per-frame tables (anim_frame),
// along w->dir (0 +z, 1 +x, 2 -z, 3 -x): anims 7105 / 7107 on the table at 0x80152420, 7106 / 7108
// on 0x80152438; wrestler_translate moves x and z.
void rope_rebound_slide(Wrestler *w) {
    u32 table;
    switch (w->anim_id) {
    case 7105: case 7107: table = 0x80152420; break;
    case 7106: case 7108: table = 0x80152438; break;
    default:
        // ? the original still calls wrestler_translate, with the vector left unset (stack leftovers)
        VP_UNDECOMPILED("another anim: wrestler_translate by an uninitialised vector");
    }
    Vec3 step = {0.0f, 0.0f, 0.0f};  // step.y is never written by the original; wrestler_translate reads x / z only
    switch (w->dir) {
    case ring_side::Far: step.x = 0.0f; step.z = mem_f32(table + 4u * (u32)(s32)w->anim_frame); break;
    case ring_side::Right: step.z = 0.0f; step.x = mem_f32(table + 4u * (u32)(s32)w->anim_frame); break;
    case ring_side::Near: step.x = 0.0f; step.z = -mem_f32(table + 4u * (u32)(s32)w->anim_frame); break;
    case ring_side::Left: step.z = 0.0f; step.x = -mem_f32(table + 4u * (u32)(s32)w->anim_frame); break;
    default:
        // ? the original still calls wrestler_translate, with the vector left unset (stack leftovers)
        VP_UNDECOMPILED("a direction out of range: wrestler_translate by an uninitialised vector");
    }
    wrestler_translate(w, &step);
}

// N64 0x8012396C: leaving or entering the ring, or getting on or off a raised place, while running at
// `angle`.
// - Clears run_flags 0x4000 first; nothing with run_flags 0x28.
// - By where the runner is (place_action_flags 0x08 / 0x20 / 0x40), C-up (buttons 0x08) or C-down (0x04) near
//   an edge sets state 0x9C (156) / 0x9D (157) and returns 1.
// - C-up onto the apron needs a directed run (run_flags 0x01) and sets run_flags 0x4000. It and C-down out of
//   the ring have no test of the edge's direction and leave dir; the others need `angle` within 682 of it
//   and set dir.
s32 run_exit_check(WrestlerCtx *ctx, s32 angle) {
    Wrestler *w = ctx->self;
    u16 flags_before = w->run_flags;
    w->run_flags = flags_before & (u16)~run_flags::RunToApron;
    if (flags_before & (run_flags::ToCorner | run_flags::Whipped))
        return 0;
    u16 where = w->place_action_flags;
    Vec3 edge_point;
    f32 dist = 0.0f;  // f20; set on every path that reads it
    if (where & place_action_flags::InRing) {
        if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && (ctx->buttons & (btn::CUp | btn::CDown)) &&
            (ctx->rec_a->place_action_flags & (place_action_flags::OnApron | place_action_flags::OnFloor | place_action_flags::RaisedPlace))) {
            if (side_point(&w->point_120, angle, &edge_point) == 0) {
                dist = line_xz(&w->point_120, &edge_point, 0);  // the distance to the side point
                if (80.0 <= (f64)dist && (f64)dist <= 95.0 && (f64)absf(edge_point.x) < 140.0) {
                    if (!(abs_i(angle_diff(angle, 0)) < 682))
                        return 0;
                    w->dir = ring_side::Far;
                    wrestler_set_state_now(w, state::RunOffEdge);  // 0x9C
                    w->scratch_flags |= 4;
                    return 1;
                }
            }
        }
        if ((ctx->buttons & btn::CUp) && (w->run_flags & run_flags::Directed)) {
            s16 dir = w->dir;
            if (dir == ring_side::Right || dir == ring_side::Left)
                dist = w->point_120.x;
            else if (dir == ring_side::Far || dir == ring_side::Near)
                dist = w->point_120.z;
            s32 ok = 0;
            dir = w->dir;
            if (dir >= 0) {
                if (dir < 2) {
                    if (185.0 <= (f64)dist && (f64)dist <= 200.0)
                        ok = 1;
                } else if (dir < 4) {
                    if ((f64)dist <= -185.0 && -200.0 <= (f64)dist)
                        ok = 1;
                }
            }
            if (ok) {
                w->run_flags |= run_flags::RunToApron;
                weapon_release(w);  // drops the weapon
                wrestler_set_state_now(w, state::RunOffEdge);  // 0x9C
                return 1;
            }
        }
        if (!(ctx->buttons & btn::CDown))
            return 0;
        if (!may_leave_ring(w))
            return 0;
        if (!(ctx->rec_a->place_action_flags & (place_action_flags::OnApron | place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
            return 0;
        side_point(&w->point_120, angle, &edge_point);  // (its result is not used here)
        f32 edge_dist = line_xz(&w->point_120, &edge_point, 0);
        if (!(80.0 <= (f64)edge_dist))
            return 0;
        if (!((f64)edge_dist <= 95.0))
            return 0;
        wrestler_set_state_now(w, state::RunOffEdge);  // 0x9C
        return 1;
    }
    if (where & place_action_flags::OnFloor) {
        if (ctx->buttons & btn::CUp) {
            if (illegal_check(w) || (g_match_type & match_type::Tag)) {
                u16 flags = w->run_flags;
                if ((flags & run_flags::Directed) && !(flags & run_flags::OutsideDiagonal)) {
                    s32 side = (ring_zone_of(&w->point_120) + 2) & 3;
                    if (side == w->dir) {
                        if (side == ring_side::Far || side == ring_side::Near)
                            dist = absf(w->point_120.z);
                        else if (side == ring_side::Right || side == ring_side::Left)
                            dist = absf(w->point_120.x);
                        if ((f64)dist < 335.0 && 280.0 < (f64)dist) {
                            s16 dir = w->dir;
                            if (dir == ring_side::Far || dir == ring_side::Near)
                                dist = absf(w->point_120.x);
                            else if (dir == ring_side::Right || dir == ring_side::Left)
                                dist = absf(w->point_120.z);
                            if ((f64)dist < 230.0) {
                                w->run_flags |= run_flags::RunToApron;
                                weapon_release(w);  // drops the weapon
                                wrestler_set_state_now(w, state::RunOntoRaisedPlace);  // 0x9D
                                return 1;
                            }
                        }
                    }
                }
            }
        }
        if (!(ctx->buttons & btn::CDown))
            return 0;
        if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && ctx->self->ring_zone == ring_side::Far) {
            f32 x = w->pos.x;
            s32 side = ring_side::None;
            if (-215.0 < (f64)x && (f64)x < -160.0)
                side = ring_side::Right;
            x = w->pos.x;
            if ((f64)x < 215.0 && 160.0 < (f64)x)
                side = ring_side::Left;
            if (side != ring_side::None) {
                if (abs_i(angle_diff(angle, mem_s32(A_SIDE_ANGLES + 4u * (u32)side))) < 682) {
                    w->dir = (s16)side;
                    wrestler_set_state_now(w, state::RunOntoRaisedPlace);  // 0x9D
                    w->scratch_flags |= 1;
                    return 1;
                }
            }
        }
        if (!illegal_check(w))
            return 0;
        s32 side = ring_side::None;
        f32 x = w->pos.x;
        if (-230.0 < (f64)x && (f64)x < 230.0) {
            f32 z = w->pos.z;
            if ((f64)z < 335.0 && 280.0 < (f64)z)
                side = ring_side::Far;
            z = w->pos.z;
            if (-335.0 < (f64)z && (f64)z < -280.0)
                side = ring_side::Near;
        }
        f32 z = w->pos.z;
        if (-230.0 < (f64)z && (f64)z < 230.0) {
            x = w->pos.x;
            if ((f64)x < 335.0 && 280.0 < (f64)x)
                side = ring_side::Right;
            x = w->pos.x;
            if (-335.0 < (f64)x && (f64)x < -280.0)
                side = ring_side::Left;
        }
        if (side == ring_side::None)
            return 0;
        if (!(abs_i(angle_diff(angle, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side))) < 682))
            return 0;
        w->dir = (s16)side;
        wrestler_set_state_now(w, state::RunOntoRaisedPlace);  // 0x9D
        return 1;
    }
    if (where & place_action_flags::RaisedPlace) {
        if (illegal_check(w) && (ctx->buttons & (btn::CUp | btn::CDown))) {
            f32 z = w->pos.z;
            if (310.0 < (f64)z && (f64)z < 325.0) {
                if (abs_i(angle_diff(angle, 2048)) < 682) {
                    w->dir = ring_side::Near;
                    wrestler_set_state_now(w, state::RunOffEdge);  // 0x9C
                    w->scratch_flags |= 8;
                    return 1;
                }
            }
        }
        if (!(ctx->buttons & btn::CDown))
            return 0;
        if (!may_leave_ring(w))
            return 0;
        f32 z = w->pos.z;
        if (!((f64)z < 528.0))
            return 0;
        if (!(274.0 < (f64)z))
            return 0;
        s32 side = ring_side::None;
        f32 x = w->pos.x;
        if ((f64)x < -75.0 && -130.0 < (f64)x)
            side = ring_side::Left;
        x = w->pos.x;
        if (75.0 < (f64)x && (f64)x < 130.0)
            side = ring_side::Right;
        if (side == ring_side::None)
            return 0;
        if (!(abs_i(angle_diff(angle, mem_s32(A_SIDE_ANGLES + 4u * (u32)side))) < 682))
            return 0;
        w->dir = (s16)side;
        wrestler_set_state_now(w, state::RunOffEdge);  // 0x9C
        w->scratch_flags |= 2;
        return 1;
    }
    return 0;
}

// N64 0x80133A34: 1 when w has role_flags bits 0x03 or end_flags 0x01, else whether the match rules have
// neither bit 0x400 nor 0x004.
s32 may_leave_ring(const Wrestler *w) {
    if (w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn))
        return 1;
    if (w->end_flags & end_flags::Out)
        return 1;
    return (g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)) == 0;
}

// N64 0x80134AA0: knocks the wrestlers standing near w over: every other wrestler in the match
// (record +0x18 not -1) with place_action_flags 0x10 and none of the place_action_flags bits in `skip`, whose point_120
// is within 66 of w's (x / z), is put in state 0x79 (No Mercy's over_ropes by the table, unchecked),
// with hit_flags = bits | 0x80000 and pair_other = w's slot.
void wrestlers_knock_off_apron(Wrestler *w, s32 skip, u32 bits) {
    u32 hit = bits | hit_flags::NoDamage;
    for (s32 i = 0; i < 4; i++) {
        if (i == w->slot)
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // ? +0x18: -1 for a record not in the match
            continue;
        u32 place = other->place_action_flags;
        if (!(place & place_action_flags::OnApron))
            continue;
        if ((u32)skip & place)
            continue;
        if (vec_xz_within(&w->point_120, &other->point_120, 66.0f, nullptr)) {
            wrestler_set_state_free(other, state::KnockedOverTopRope);  // state 0x79
            other->hit_flags = hit;
            other->pair_other = w->slot;
        }
    }
}

// N64 0x8013D954: state 0xA4, the attacker of a grapple move (paired with 0xA5).
// - Step 0: the grapple pose (grapple_anim_attacker), move 107 (grapple_flags 0x80) or 106, its style 0
//   (mode 2), on.
// - Step 1: until count_timer reaches slide_frames it moves by step_vec and turns by turn_step (with
//   grapple_flags 0x800 kept in bounds with the other, 16.0), counting up; then facing = lockup_facing,
//   count_timer the lock-up's time limit, on.
// - Step 2: the events (0x2400).
void state_A4_running_corner_grapple_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        grapple_anim_attacker(w, ctx->rec_a);
        wrestler_start_move(w, ctx->slot, (w->grapple_flags & grapple_flags::Rear) ? 107 : 106);  // 0x6B / 0x6A
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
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
        if (w->grapple_flags & grapple_flags::Lockup)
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

// N64 0x8013DAC4: state 0xA5, the defender of the 0xA4 grapple move.
// - Step 0: the defender's pose (grapple_defender_anim), count_timer 0, the attacker's style 1
//   (mode 2), on.
// - Step 1: counting up; past slide_frames facing = lockup_facing and on, else (with the other's
//   grapple_flags 0x400) moved by step_vec and turned by turn_step.
// - Step 2: the events (0x1A00).
void state_A5_running_corner_grapple_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        grapple_defender_anim(w, ctx->rec_a);
        w->count_timer = 0;
        wrestler_set_anim(w, move_anim_id(ctx->rec_a, 1), 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->count_timer++;
        if (w->slide_frames < (s16)w->count_timer) {
            w->facing = w->lockup_facing;
            w->state_step++;
            return;
        }
        if (ctx->rec_a->grapple_flags & grapple_flags::AttackerOnApron)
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

// N64 0x8013FCBC: how two wrestlers face each other, as bits:
// - 1 when a's facing is within a quarter turn (1024) of the direction from a to b (the joint at
//   +0xC8, point_120), else 2;
// - 4 when b's facing is within a quarter turn of the opposite direction (b toward a), else 8.
u32 relative_position(Wrestler *a, Wrestler *b) {
    XzSeg seg;
    xz_seg(b->point_120.x, b->point_120.z, a->point_120.x, a->point_120.z, &seg);
    u32 bits = 0;
    s32 diff = xz_angle_wrap(a->facing - seg.angle);
    if ((diff < 0 ? -diff : diff) < 1025)
        bits |= 1;  // a faces b
    else
        bits |= 2;
    s32 back = xz_angle_sext12(seg.angle + 2048);  // the direction from b to a
    diff = xz_angle_wrap(b->facing - back);
    if ((diff < 0 ? -diff : diff) < 1025)
        bits |= 4;  // b faces a
    else
        bits |= 8;
    return bits & 0xFFFF;
}

// N64 0x800F8C44: state 0xB1.
// - Every frame: from step 4 on, the move step (mask 3072, 4.0) and bounds (2.0, mask 3072); before it
//   the slide (4.0) and bounds (4.0, joints 2).
// - Step 0: 8234 with scratch_flags 0x01 when the wrestler faces within 1024 of its direction's angle
//   (0x80153C10 by dir), else 8233.
// - Steps 1 / 2: at each animation's end the animation two on.
// - Step 3: the events.
// - Step 4: the hit (apply_damage(rec_a, rec_a, w)), then 8240 / 8239 (hit_flags 0x2000) or 8242 / 8241
//   by scratch_flags 0x01, place_action_flags bits 0x78 cleared and 0x20 set.
// - Step 5: the events (0x200).
void state_B1_against_side_ropes(WrestlerCtx *ctx) {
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
        s32 facing_diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4 * (s32)w->dir), w->facing);  // an angle per direction
        s32 anim;
        if (abs_i(facing_diff) < 1024) {
            w->scratch_flags |= 1;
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
        apply_damage(ctx->rec_a, ctx->rec_a, w);
        s32 anim;
        if (w->hit_flags & hit_flags::RaisedRopesWeak)
            anim = (w->scratch_flags & 1) ? 8240 : 8239;
        else
            anim = (w->scratch_flags & 1) ? 8242 : 8241;
        wrestler_set_anim(w, anim, 3);
        w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::OnFloor);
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
}  // namespace vpw2
