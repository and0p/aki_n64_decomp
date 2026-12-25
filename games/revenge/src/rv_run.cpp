// rv_run.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_run.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x8009E624: state 0x03, the run.
// No Mercy: state_03_running (0x8010EFB0). Same seven steps, but:
// - no run counter / run_dir copy, no action_flags Busy / HeadLook on a run that does not start;
// - the start-up animation, the run loop and the stop are anim_pick kinds 9 / 10 / 11 (No Mercy: 4 / 5 / 6);
// - step 1 off the apron sets the rerun bit (flags_lo 0x10000000) where No Mercy sets update_flags RunAgain;
// - step 2 has no object_underfoot; the to-corner aim (run_flags 0x8) is in aim_at_corner;
// - the exit check (run_exit_check) moves to state 0x86 itself;
// - step 3 ends in state 0x2B (settle) instead of move_event;
// - the L dodge (steps 4-5) has no strike-dodge test; step 6 ends in wrestler_to_recover.
// Steps:
// - Every frame: flags_lo 0x100000 (running), tag_reach_flags_update.
// - Step 0: run_start; not started: on the apron (flags_lo 0x80) 4225 (unless already 4237 / 4225),
//   standing (0x01). run_flags 0x4000: straight into the rope rebound (0x04) step 5. Else the start-up
//   animation (base 9; mode 2 on the apron, 3 off it) and its turn spread over its frames.
// - Step 1: the start-up turn (in ring / floor, flags_lo 0x140), run_step, the exit check; at its end
//   facing the run direction and, on the apron, the run loop (base 10) and its first step; off the
//   apron the rerun bit.
// - Step 2: running; stand_flags_update moves to step 3.
// - Step 3: the stop (base 11), run_attack_input; at its end state 0x2B.
// - Steps 4 / 5: the L dodge (3705), its finish 3712 at frame 11 with L released (step 6), back to
//   running (step 2) at its end.
// - Step 6: the finish's slide, then wrestler_to_recover.
void state_03_running() {
    Wrestler *w = g_cur_wrestler;
    w->flags_lo |= flags_lo::Running;  // running (64-bit or: hi 0, lo 0x100000)
    tag_reach_flags_update(w);
    w = g_cur_wrestler;
    // The run direction of this slot: s32 per slot at 0x800EB3E0 (No Mercy's A_RUN_DIR).
    u32 run_dir = 0x800EB3E0 + 4 * (s32)(s8)g_cur_slot;
    switch (w->state_step) {
    case 0: {
        s32 dir = mem_s32(run_dir);
        u8 started = run_start(w, g_cur_buttons, &dir);
        mem_w32(run_dir, (u32)dir);
        if (!started) {
            // On the apron, unless already 4237 / 4225, back to 4225.
            if ((w->flags_lo & flags_lo::OnApron) && w->anim_id != 4237 && w->anim_id != 4225)
                wrestler_set_anim(w, 4225, 2);
            wrestler_set_state(w, state::Standing);
            return;
        }
        if (w->run_flags & run_flags::StartAtRopes) {
            wrestler_set_state_now(w, state::RunningRopeRebound);
            w->state_step = 5;
            return;
        }
        s32 mode = (w->flags_lo & flags_lo::OnApron) ? 2 : 3;
        wrestler_set_anim(w, anim_pick(w, 9, 0), mode);
        s32 turn = angle_diff(mem_s32(run_dir), w->facing);
        // div at 0x8009E7E4 with the compiler's break trap when anim_frames_left is 0, as RV_DIV does
        // (the -1 / 0x80000000 trap cannot fire: angle_diff is a small angle).
        turn = RV_DIV(turn, w->anim_frames_left);
        w->state_step++;
        w->turn_step = turn;
    }
        [[fallthrough]];  // into the start-up
    case 1:
        if (w->anim_frames_left <= 0) {
            w->facing = mem_s32(run_dir);
            if (w->flags_lo & flags_lo::OnApron) {
                wrestler_set_anim(w, anim_pick(w, 10, 0), 0);
                wrestler_translate(w, &w->step_vec);
                keep_in_bounds_self(w, 1.0f, 0, 2);
            } else {
                w->flags_lo |= flags_lo::RunAgain;  // rerun the state this frame
            }
            w->state_step++;
            return;
        }
        if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))  // in the ring or on the floor
            w->facing = angle_add(w->facing, w->turn_step);
        if (run_step(w, g_cur_opponent, g_cur_buttons, 0))
            return;
        if (run_exit_check(w, g_cur_opponent, g_cur_buttons, mem_s32(run_dir))) {
            w->turn_step = mem_s32(run_dir);
            wrestler_set_state_now(w, state::RunOffOrOntoEdge);
        }
        return;
    case 2:
        if (stand_flags_update(w)) {
            w->state_step++;
            return;
        }
        if (w->flags_lo & flags_lo::OnApron)
            wrestler_set_anim(w, anim_pick(w, 10, 0), 0);
        else
            wrestler_set_anim(w, anim_pick(w, 10, 0), 1);
        if (w->run_flags & run_flags::ToCorner) {
            w->facing = aim_at_corner(w, w->dir);
            f32 speed = walk_speed(w, 0, 2);
            vec_from_angle(w->facing, speed, &w->step_vec);
        }
        if (run_step(w, g_cur_opponent, g_cur_buttons, 1))
            return;
        if (run_exit_check(w, g_cur_opponent, g_cur_buttons, w->facing)) {
            w->turn_step = w->facing;
            wrestler_set_state_now(w, state::RunOffOrOntoEdge);
            return;
        }
        // 0x800FAF78: an s8 input byte (No Mercy's ctx->stick_pushed?); 0x800F9B0C: an f32 (? the distance
        // to the opponent).
        if (run_inputs(w, g_cur_opponent, g_cur_buttons, g_cur_pressed, (u8)mem_s8(A_CUR_STICK_PUSHED), mem_f32(A_OPP_DISTANCE))) {
            if (w->state != state::RunningWeaponStrike)
                weapon_release(w);
        }
        if (w->flags_lo & flags_lo::MoveReversal)
            w->state_step++;
        return;
    case 3: {
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 2);
        s32 mode = (w->flags_lo & flags_lo::OnApron) ? 0 : 1;
        wrestler_set_anim(w, anim_pick(w, 11, 0), mode);
        if (run_attack_input(w, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE)))
            return;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    }
    case 4:
        wrestler_set_anim(w, 3705, 3);
        w->state_step++;
        [[fallthrough]];  // into the dodge
    case 5:
        wrestler_translate(w, &w->step_vec);
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 34);
        if (w->anim_frame == 11 && !(g_cur_buttons & btn::L)) {  // L released
            wrestler_set_anim(w, 3712, 1);
            w->state_step++;
        }
        if (w->anim_frames_left <= 0)
            w->state_step = 2;
        return;
    case 6:
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 34);
        wrestler_to_recover(w);
        return;
    default:
        return;
    }
}

// N64 0x8009EDBC: state 0x04, the rope rebound.
// No Mercy: state_04_running_rope_rebound (0x8010F624). Same eight steps, but:
// - no weapon variants (the weapon flags are cleared at step 0 instead);
// - the rebound count is a per-slot s16 global at 0x800FADC6, not a record field;
// - the knock-off-apron call is wrestlers_knock_off_apron;
// - the rebound-reversal test has no RingsideAlly / weapon / attrs test (flags_lo 0x9 instead) and on
//   success also calls move_stat_count(w, 77) and move_use_count;
// - step 2 has no run counter and its directed-run flags differ;
// - step 4 applies move 11 to itself directly (wrestler_set_generic_move / apply_damage / state 0x2B)
//   instead of move_event 0x44.
// Steps:
// - Every frame: +0x354 = -1 (No Mercy's leap_over_slot), flags_lo 0x100000 (running).
// - Step 0: into the ropes (3829) facing the side's angle (0x800E3C90), the rebound count + 1.
// - Step 1: wrestlers_knock_off_apron, the slide; B / L / R / A pressed in the first 3 frames of the first
//   rebound (whipped, run_flags 0x20; not 0x480) and chance_roll(3): 3831 (step 3), or with A run_flags
//   0x400. At its end off the ropes (3830) facing back (0x800E3CA0).
// - Step 2: at its end the relaunch: dir ^= 2, the run step; whipped past the second rebound standing,
//   else back to running (0x03) step 2.
// - Steps 3 / 4: the running rope rebound 3831, then 3834 ending in move 11 on itself, state 0x2B.
// - Steps 5-7: the rebound of a run started at the ropes, facing away from them (run_flags 0x4000): 3711, on the
//   bounds hit 3700, then running again (0x03 step 2).
void state_04_running_rope_rebound() {
    Wrestler *w = g_cur_wrestler;
    w->runner_slot = -1;  // No Mercy's leap_over_slot
    w->flags_lo |= flags_lo::Running;  // running (64-bit or: hi 0, lo 0x100000)
    // The rebound count of this slot: s16 per slot at 0x800FADC6 (No Mercy's rebound_count field).
    u32 rebounds = A_REBOUND_COUNT + 2 * (s32)(s8)g_cur_slot;
    switch (w->state_step) {
    case 0:
        weapon_release(w);
        wrestler_set_anim(w, 3829, 1);
        w->facing = mem_s32(A_SIDE_ANGLES + 4 * w->dir);  // the side's angle (No Mercy's A_SIDE_ANGLES)
        mem_w16(rebounds, (u16)(mem_u16(rebounds) + 1));
        w->state_step++;
        [[fallthrough]];  // into the slide off the ropes
    case 1:
        // a1 is not set by the caller (padding before the 64-bit mask in a2:a3).
        wrestlers_knock_off_apron(w, 0x0040001000000000ull, hit_flags::OffApronByRunner);
        rope_rebound_slide(w);
        if (!(w->flags_lo & flags_lo::Noncombatant) && (w->run_flags & run_flags::Whipped) &&
            !(w->run_flags & (run_flags::AfterHop | run_flags::RopeReversal)) && mem_s16(rebounds) == 1 &&
            ((w->flags_lo & flags_lo::FinisherMode) || !(g_cur_opponent->flags_lo & flags_lo::FinisherMode)) &&
            w->anim_frame < 3 && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R)))  // A / B / L / R
        {
            if (chance_roll(w, nullptr, 3)) {
                move_stat_count(w, 77);
                move_use_count(w);
                if (!(g_cur_pressed & btn::A)) {  // not A
                    wrestler_set_anim(w, 3831, 1);
                    w->state_step = 3;
                    return;
                }
                w->run_flags |= run_flags::RopeReversal;
            }
        }
        if (w->anim_frames_left > 0)
            return;
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * w->dir);  // the side's inward angle (No Mercy's A_SIDE_IN_ANGLES)
        wrestler_set_anim(w, 3830, 1);
        w->state_step++;
        return;
    case 2: {
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        w->dir = (s16)((u16)w->dir ^ 2);
        f32 speed = walk_speed(w, 0, 2);
        vec_from_angle(w->facing, speed, &w->step_vec);
        u16 old_run_flags = w->run_flags;
        w->run_flags = old_run_flags & (u16)~run_flags::AfterHop;
        // The test is a 32-bit lw at +0x28 masked 0x04200000 == 0x00200000: run_flags 0x420 == 0x20.
        if ((w->run_flags & (run_flags::RopeReversal | run_flags::Whipped)) == run_flags::Whipped) {
            if (!(mem_s16(rebounds) < 2)) {
                wrestler_set_state_now(w, state::Standing);
                return;
            }
        } else {
            w->run_flags = (u16)((old_run_flags & (u16)~(run_flags::AfterHop | run_flags::Whipped | run_flags::AtOpponent)) |
                               (run_flags::Directed | run_flags::ToSide));
        }
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        w->flags_lo &= (u32)~flags_lo::MoveReversal;
        return;
    }
    case 3:
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 3834, 1);
        w->state_step++;
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * w->dir);
        return;
    case 4:
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 11);
        apply_damage(w, w, w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    case 5: {
        wrestler_set_anim(w, 3711, 3);
        f32 speed = walk_speed(w, 0, 2);
        vec_from_angle(mem_s32(A_SIDE_ANGLES + 4 * w->dir), speed, &w->step_vec);
        s32 turn = angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * w->dir), w->facing) / 6;
        w->count_timer = 0;
        w->state_step++;
        w->turn_step = turn;
    }
        [[fallthrough]];
    case 6: {
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 7)
            w->facing = angle_add(w->facing, w->turn_step);
        wrestler_translate(w, &w->step_vec);
        u16 walls = keep_in_bounds_self(w, 1.0f, 0, 2);
        if (walls && (mem_u16(A_SIDE_DPAD + 2 * w->dir) & walls)) {  // the side's wall bits (No Mercy's A_SIDE_DPAD)
            wrestler_set_anim(w, 3700, 3);
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * w->dir);
            mem_w16(rebounds, (u16)(mem_u16(rebounds) + 1));
            w->state_step++;
        }
        return;
    }
    case 7: {
        wrestlers_knock_off_apron(w, 0x0040001000000000ull, hit_flags::OffApronByRunner);
        if (w->anim_frames_left > 0)
            return;
        w->dir = (s16)((u16)w->dir ^ 2);
        f32 speed = walk_speed(w, 0, 2);
        vec_from_angle(w->facing, speed, &w->step_vec);
        w->flags_lo &= (u32)~flags_lo::MoveReversal;
        w->run_flags = (u16)((w->run_flags & (u16)~run_flags::AfterHop) | (run_flags::Directed | run_flags::ToSide));
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        return;
    }
    default:
        return;
    }
}

// N64 0x8009F468: state 0x05, the runner's own bump: slid at 4.0 and kept in bounds every frame.
// No Mercy: state_05_runner_bump (0x8010FB2C). The slide is every frame (No Mercy: steps 1 / 2);
// chance_check(300) true is always the fall (No Mercy: a second roll, the fall or a knock-back to another
// state); the header bit of the stagger is attrs +0x38/+0x3C lo 0x200;
// mode 1 instead of 3; step 2 ends in anim_end_apply and wrestler_settle_pose instead of move_event.
// - Step 0: on the apron facing its side's inward angle (0x800E3CA0, by ring_zone) with 4267;
//   flags_lo 0x08000000 4167; chance_check(300) the hit reaction (hit_flags 0x10000000, step 2); else
//   4167 / 4166 by the header bit.
// - Step 1: at the animation's end standing.
// - Step 2: at the animation's end anim_end_apply and wrestler_settle_pose.
void state_05_runner_bump() {
    Wrestler *w = g_cur_wrestler;
    wrestler_slide(w, 4.0f);
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    switch (w->state_step) {
    case 0: {
        s32 anim;
        if (w->flags_lo & flags_lo::OnApron) {  // on the apron
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * w->ring_zone);
            anim = 4267;
        } else if (w->flags_lo & flags_lo::FromBehind) {
            anim = 4167;
        } else if (chance_check(300)) {
            w->hit_flags = (w->hit_flags & (u32)~(hit_flags::FromBehind | hit_flags::Reaction01 | hit_flags::Reaction2 |
                                                  hit_flags::Reaction3)) |
                           hit_flags::Reaction01;
            // a1 is not set here: chance_check leaves rng_match's 0x000FFFFF in it (0x800D4214). With
            // hit_flags 0x1000 clear and 0x10000000 set, strike_reaction_anim always picks (4219-4224 by
            // attrs byte +0x1E, else 4169), so a1 is never returned.
            wrestler_set_anim(w, strike_reaction_anim(w, 0x000FFFFF), 1);
            w->state_step = 2;
            return;
        } else {
            // The header's flags (attrs +0x38 / +0x3C as one 64-bit word): lo 0x200.
            anim = (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x200) ? 4167 : 4166;
        }
        wrestler_set_anim(w, anim, 1);
        w->state_step++;
        return;
    }
    case 1:
        if (w->anim_frames_left <= 0)
            wrestler_set_state_now(w, state::Standing);
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);  // N64: the 0x800FAF5C copy
        wrestler_settle_pose(g_cur_wrestler);
        return;
    default:
        return;
    }
}

// N64 0x8009FCBC: state 0x14, slumped in a corner after being run into it.
// No Mercy: state_18_corner_slump (0x8010E9E8). No face-down variants (no pose_flags bit 0 ids); the
// corner is placed straight from the 0x800E3C70 table (pos x / z) instead of corner_place; the
// stumble-out case is run_flags 0x40 alone (No Mercy: StrongWhip with face_down clear); step 1 applies
// move 13 with the opponent as attacker and sets the rerun bit instead of wrestler_set_step; steps 2-4
// are one step shorter (no fall_chance); step 4 ends in state 0x2B and step 5 in wrestler_settle_pose instead
// of move_event.
// - Step 0: placed in the corner, 3835 turning to the corner's facing (0x800E3CC0); then 3836 (step 1)
//   or with run_flags 0x40 3840 (step 5).
// - Step 1: frame_flags 0x01; at its end move 13 on itself from the opponent, rerun.
// - Step 2: placed in the corner facing out, 3837, the escape count (escape_time), mash_count.
// - Step 3: held until recover_tick lets it stand in 3839 (mode 0), or at once once the match flag
//   0x40 (0x800FADCF) is up and it won the fall (flags_lo 0x4000).
// - Step 4: the rise; at its end state 0x2B.
// - Step 5: the stumble out at 4.0; at its end wrestler_settle_pose.
void state_14_slumped_in_corner() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->pos.x = mem_f32(A_CORNER_SPOTS + 8 * w->dir);  // the corner's x / z (205.0 ...)
        w->pos.z = mem_f32(A_CORNER_SPOTS_Z + 8 * w->dir);
        wrestler_set_anim(w, 3835, 2);
        if (wrestler_turn_toward(w, mem_s32(A_CORNER_IN_ANGLES + 4 * w->dir), 341, 0ull)) {
            if (w->run_flags & run_flags::StrongWhip) {
                wrestler_set_anim(w, 3840, 2);
                w->state_step = 5;
            } else {
                wrestler_set_anim(w, 3836, 2);
                w->state_step++;
            }
        }
        return;
    case 1:
        w->frame_flags |= frame_flags::CornerSlumped;
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 13);
        apply_damage(w, g_cur_opponent, w);
        w->flags_lo |= flags_lo::RunAgain;  // rerun the state this frame
        w->state_step++;
        return;
    case 2:
        w->frame_flags |= frame_flags::CornerSlumped;
        w->pos.x = mem_f32(A_CORNER_SPOTS + 8 * w->dir);
        w->pos.z = mem_f32(A_CORNER_SPOTS_Z + 8 * w->dir);
        w->facing = mem_s32(A_CORNER_IN_ANGLES + 4 * w->dir);
        wrestler_set_anim(w, 3837, 0);
        w->escape = escape_time(w, 0, 2);
        mash_count(w, 0, 0);
        w->state_step++;
        return;
    case 3:
        w->frame_flags |= frame_flags::CornerSlumped;
        // 0x800FADCF: a match flag byte, 0x40 (? No Mercy's g_match_flags[1] MatchOver).
        if ((mem_u8(0x800FADCF) & match_flags1::MatchOver) && (w->flags_lo & flags_lo::WonFall)) {  // won the fall
            wrestler_set_anim(w, 3839, 0);
            w->state_step++;
            return;
        }
        if (!recover_tick(w, g_cur_pressed))
            return;
        if (mem_s8(A_CUR_STICK_PUSHED)) {  // ? No Mercy's ctx->stick_pushed
            w->escape = 0;
            return;
        }
        wrestler_set_anim(w, 3839, 0);
        w->state_step++;
        return;
    case 4:
        w->frame_flags |= frame_flags::CornerSlumped;
        keep_in_bounds_self(w, 2.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    case 5:
        wrestler_slide(g_cur_wrestler, 4.0f);  // N64: the 0x800FAF5C copy
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    default:
        return;
    }
}

// N64 0x800A1D34: state 0x2B: after an animation, step 0 plays the end pose's idle, step 1 picks the
// next state from it.
// No Mercy: state_30_settle (0x800E7CA0). No ladder case; the pose switch covers 0-32 only (poses 7-32
// all lying, odd ones clearing and even ones setting flags_lo 0x200000, where No Mercy uses 20-47);
// poses 1 / 2 / 3 are No Mercy's 2 / 3 / 4: the crouch (3896, then 0x42 step 2), off balance (0x2E), dazed
// (3932 on the apron, else 4351); poses 4 / 5 are 4351 then standing;
// no case 9 / 12 / 13 / 49; a pose outside 0-32 (and pose 6) leaves the animation in a3 unset.
// - Every frame: flags_hi 0x10.
// - Step 0: end_pose from the animation player (+0x36F); the idle by pose (weapon: base 1; apron
//   4225; else 4351); mode 0 on the apron, else 1.
// - Step 1: the next state; then flags_hi 0x800000 cleared.
void state_2B_settle_after_animation() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;  // 64-bit or: hi 0x10, lo 0
    if (w->state_step == 0) {
        w->end_pose = w->anim_player[7];
        s8 pose = (s8)w->end_pose;
        s32 anim;
        switch ((u32)(s32)pose < 33 ? pose : -1) {
        case 0:
            if (w->flags_hi & flags_hi::HoldingWeapon) {  // holding a weapon
                anim = anim_pick(w, 1, 0);
            } else if (w->flags_lo & flags_lo::OnApron) {  // on the apron
                apron_settle_on_side(w);
                anim = 4225;
            } else {
                anim = 4351;
            }
            break;
        case 1:
            anim = 3896;
            break;
        case 2:
            wrestler_set_state_now(w, state::OffBalance);
            return;
        case 3:
            if (w->flags_lo & flags_lo::OnApron) {
                apron_settle_on_side(w);
                anim = 3932;
            } else {
                anim = 4351;
            }
            break;
        case 4: case 5:
            anim = 4351;
            break;
        case 7: case 9: case 11: case 13: case 15: case 17: case 19: case 21: case 23: case 25: case 27:
        case 29: case 31:
            w->flags_lo &= (u32)~flags_lo::FaceDown;
            anim = (s16)mem_u16(A_LYING_ANIMS + 2 * (s8)w->end_pose);  // lying idles by pose
            break;
        case 8: case 10: case 12: case 14: case 16: case 18: case 20: case 22: case 24: case 26: case 28:
        case 30: case 32:
            w->flags_lo |= flags_lo::FaceDown;
            anim = (s16)mem_u16(A_LYING_ANIMS + 2 * (s8)w->end_pose);
            break;
        default:
            // ? pose 6 and poses outside 0-32 jump to the set_anim at 0x800A1EEC with a3 (the
            // animation) never set in this function: whatever the caller left in a3.
            RV_UNDECOMPILED("state_2B_settle_after_animation: end pose 6 or outside 0-32 (animation from an unset a3)");
        }
        s32 mode = (w->flags_lo & flags_lo::OnApron) ? 0 : 1;
        wrestler_set_anim(w, (s16)anim, mode);
        w->state_step++;
        return;
    }
    if (w->state_step != 1)
        return;
    s8 pose = (s8)w->end_pose;
    switch ((u32)(s32)pose < 33 ? pose : -1) {
    case 0:
        wrestler_set_state_now(w, state::Standing);
        break;
    case 1:
        wrestler_set_state_now(w, state::CrouchAfterGetUp);
        w->state_step = 2;
        break;
    case 2:
        wrestler_set_state_now(w, state::OffBalance);
        break;
    case 3:
        wrestler_set_state_now(w, state::Dazed);
        break;
    case 4: case 5:
        wrestler_set_state_now(w, state::Standing);
        break;
    case 6:
        break;
    default:
        if ((u32)(s32)pose < 33)  // poses 7-32
            wrestler_set_state_now(w, (w->flags_hi & flags_hi::SettleGetUp) ? state::GetUp : state::CrouchAfterGetUp);
        break;
    }
    w->flags_hi &= (u32)~flags_hi::SettleGetUp;
}

// N64 0x800A6244: state 0x85, rolling to the ring side, still inside: calls the body, state_85_roll_to_ring_side_body
// (0x800C1A24), which reads the wrestler from g_cur_wrestler itself.
// No Mercy: state_99_roll (0x8011F590). Revenge splits the handler from its body; the body is the
// counterpart (state_85_roll_to_ring_side_body at 0x800C1A24, below).
void state_85_roll_to_ring_side() {
    state_85_roll_to_ring_side_body();
}

// N64 0x800A65E8: state 0x8A, a runner's jump over a downed wrestler in its path (3707), kept in bounds every frame; at
// its end back to running with C-down (0x4) held (base 10, 0x03 step 2), else the stop (base 11, 0x03 step 3).
// No Mercy: state_9F_run_dodge (0x800EAEDC). No running flag, no downed wrestler's escape bump; kept in
// bounds first, not last; the contact slide is wrestler_slide_with(-1, 2.0) when the touched wrestler
// lacks flags_lo 0x400000 (No Mercy: wrestler_slide 4.0, also for touched >= 4);
// the stop goes into the run's step 3 instead of a step of its own; no 12.0 slide / move_event step.
void state_8A_running_leap_over_downed_opponent() {
    Wrestler *w = g_cur_wrestler;
    keep_in_bounds_self(w, 1.0f, 0, 2);
    if (w->state_step == 0) {
        wrestler_set_anim(w, 3707, 3);
        w->state_step++;
        return;
    }
    if (w->state_step != 1)
        return;
    s8 touched = wrestler_probe_contact(g_cur_wrestler, nullptr, -1);  // N64: the 0x800FAF5C copy
    if (touched != -1) {
        if ((u32)touched >= 4)  // the original does not check the slot
            RV_UNDECOMPILED("state_8A_running_leap_over_downed_opponent: a touched slot outside 0-3");
        if (!(g_wrestlers[touched].flags_lo & flags_lo::Down))
            wrestler_slide_with(g_cur_wrestler, -1, 2.0f);
    }
    if (w->anim_frames_left > 0)
        return;
    anim_end_apply(w);
    wrestler_set_state_now(w, state::Running);
    if (g_cur_buttons & btn::CDown) {
        wrestler_set_anim(w, anim_pick(w, 10, 0), 3);
        w->state_step = 2;
        w->flags_lo &= (u32)~flags_lo::MoveReversal;
    } else {
        wrestler_set_anim(w, anim_pick(w, 11, 0), 3);
        w->state_step = 3;
    }
}

// N64 0x800A7968: the rebound animations' slide into the ropes and off them (per-frame tables), along w->dir:
// - 3829 / 3831 on the table at 0x800E32AC.
// - 3830 / 3834 on 0x800E32C4.
// No Mercy: rope_rebound_slide (0x800EC2B0). Animation ids and tables differ; for any other
// animation the original still calls wrestler_translate (with an unset step) instead of returning.
void rope_rebound_slide(Wrestler *w) {
    u32 table;
    switch (w->anim_id) {
    case 3829: case 3831: table = 0x800E32AC; break;
    case 3830: case 3834: table = 0x800E32C4; break;
    default:
        // ? jumps to the wrestler_translate at 0x800A7B24 with the step's x / z (sp+16 / sp+24) never
        // written: uninitialised stack. Only state_04_running_rope_rebound calls it, with these four animations.
        RV_UNDECOMPILED("rope_rebound_slide: an animation outside 3829-3831 / 3834");
    }
    f32 slide = mem_f32(table + 4 * w->anim_frame);
    // The original never writes the step's y (sp+20); wrestler_translate reads only x and z.
    Vec3 step = {0.0f, 0.0f, 0.0f};
    switch (w->dir) {
    case ring_side::Far: step.x = 0.0f; step.z = slide; break;
    case ring_side::Right: step.z = 0.0f; step.x = slide; break;
    case ring_side::Near: step.x = 0.0f; step.z = -slide; break;
    case ring_side::Left: step.z = 0.0f; step.x = -slide; break;
    default:
        // ? any other dir calls wrestler_translate with x / z unset (uninitialised stack).
        RV_UNDECOMPILED("rope_rebound_slide: a direction out of range");
    }
    wrestler_translate(w, &step);
}

// N64 0x800B4690: sets the run's direction in *dir and its step (walk_speed kind 2) from the d-pad: a
// side, a corner (in the ring), a corner diagonal (on the floor), along the apron; with no d-pad toward
// the opponent (0x800F9B14). 0 when the run cannot start (blocked, or the corner it is already at).
// No Mercy: run_start (0x8010FF78).
// - Takes (w, buttons, dir) instead of the context; clears flags_hi 0x80 (counter-clockwise) and
//   flags_lo 0x01000000 instead of pose_flags / reversal_flags.
// - The corner test is nearest_corner(w, none, 2) instead of nearest_corner(&point_120, 2).
// - The diagonal / side cases are picked by flags_lo (floor 0x100: the diagonal table 0x800E3CB0 when the
//   d-pad is diagonal; ring or floor 0x140: dpad_to_side; apron 0x80: side_input_check) one after
//   another, not by run_flags.
// - A run at the ropes (run_flags 0x4000) also clears the weapon flags; toward the opponent on the floor
//   sets no run_flags bit.
// - The corner aim is aim_at_corner instead of angle_to a corner table; walk_speed kind 2, not 8.
// - The wall test ends on the floor in the high half of wrestler_probe_walls (no wall record / normal /
//   cosine test), in the ring with 1 and on the apron with 0.
// Steps:
// - run_flags = 0; flags_hi 0x80 and flags_lo 0x01000000 cleared.
// - D-pad: in the ring the diagonal quadrant (w->dir): none -> 0x3, the corner it is at -> 0, else 0x9;
//   outside the ring 0x3. No d-pad: 0x4.
// - run_flags 0x2: on the floor a diagonal d-pad -> 0x10 and the 0x800E3CB0 angle; else in the ring / on
//   the floor the d-pad's side (0x800E3C90), with run_toward_ropes_check 0x4000; on the apron the way along
//   it (side_input_check: 0 -> 0; 1 counter-clockwise, flags_hi 0x80).
// - run_flags 0x4: in the ring the rope point toward the opponent: a corner (0x8) or the side (0x2); on the
//   apron the way round toward it (0x2); on the floor straight at it.
// - run_flags 0x8: aim at the corner; the step; contact -> 0; the wall probe.
u8 run_start(Wrestler *w, u16 buttons, s32 *dir) {
    w->run_flags = 0;
    w->flags_hi &= (u32)~flags_hi::CounterClockwise;  // 64-bit and: hi ~0x80, lo ~0x01000000
    w->flags_lo &= (u32)~flags_lo::MoveReversal;
    if (buttons & btn::DPad) {  // the d-pad
        u16 run_flags;
        if (w->flags_lo & flags_lo::InRing) {  // in the ring
            w->dir = (s16)dpad_diagonal_quadrant(buttons);
            if (w->dir == ring_corner::None) {
                run_flags = (u16)(w->run_flags | (run_flags::Directed | run_flags::ToSide));
            } else {
                // Already at the corner the d-pad points at: no run.
                if (w->dir == (s16)nearest_corner(w, nullptr, 2))
                    return 0;
                run_flags = (u16)(w->run_flags | (run_flags::Directed | run_flags::ToCorner));
            }
        } else {
            run_flags = (u16)(w->run_flags | (run_flags::Directed | run_flags::ToSide));
        }
        w->run_flags = run_flags;
    } else {
        w->run_flags = run_flags::AtOpponent;  // toward the opponent
    }

    if (w->run_flags & run_flags::ToSide) {
        if (w->flags_lo & flags_lo::OnFloor) {  // on the floor: a diagonal d-pad runs at the 0x800E3CB0 angle
            s16 diagonal = (s16)dpad_diagonal_quadrant(buttons);
            if (diagonal != ring_corner::None) {
                w->run_flags |= run_flags::OutsideDiagonal;
                *dir = mem_s32(A_CORNER_OUT_ANGLES + 4 * diagonal);  // No Mercy's A_CORNER_OUT_ANGLES
                goto at_opponent;
            }
        }
        if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) {  // in the ring or on the floor: the d-pad's side
            w->dir = (s16)dpad_to_side(buttons);
            *dir = mem_s32(A_SIDE_ANGLES + 4 * w->dir);  // the side's angle (No Mercy's A_SIDE_ANGLES)
            if (run_toward_ropes_check(w)) {
                w->run_flags |= run_flags::StartAtRopes;  // starts at the ropes
                weapon_release(w);
            }
        }
        if (w->flags_lo & flags_lo::OnApron) {  // on the apron: along it
            s16 along = (s16)side_input_check(w, buttons);
            if (along == 0)
                return 0;
            u16 side = (u16)w->ring_zone;
            if (along == 1) {
                w->flags_hi |= flags_hi::CounterClockwise;  // counter-clockwise (64-bit or: hi 0x80, lo 0)
                side--;
            } else {
                side++;
            }
            w->dir = (s16)(side & 3);
            *dir = mem_s32(A_SIDE_ANGLES + 4 * (side & 3));
        }
    }
at_opponent:
    if (w->run_flags & run_flags::AtOpponent) {
        if (w->flags_lo & flags_lo::InRing) {  // in the ring: the rope point toward the opponent
            Vec3 rope_point;  // sp+16
            // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent).
            side_point(&w->point_120, mem_s32(A_FACING_TO_OPPONENT), &rope_point);
            w->dir = (s16)nearest_corner(w, &rope_point, 0);
            if (w->dir == ring_corner::None) {
                w->dir = (s16)ring_zone_of(&rope_point);
                *dir = mem_s32(A_FACING_TO_OPPONENT);
                w->run_flags |= run_flags::ToSide;
            } else {
                w->run_flags |= run_flags::ToCorner;  // a corner
            }
        }
        if (w->flags_lo & flags_lo::OnApron) {  // on the apron: the way round toward the opponent
            s16 side = w->ring_zone;
            if (angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * side), mem_s32(A_FACING_TO_OPPONENT)) >= 0) {
                side++;
            } else {
                w->flags_hi |= flags_hi::CounterClockwise;  // counter-clockwise
                side--;
            }
            w->dir = (s16)(side & 3);
            *dir = mem_s32(A_SIDE_ANGLES + 4 * (side & 3));
            w->run_flags |= run_flags::ToSide;
        }
        if (w->flags_lo & flags_lo::OnFloor)  // on the floor: straight at the opponent (no run_flags bit)
            *dir = mem_s32(A_FACING_TO_OPPONENT);
    }
    if (w->run_flags & run_flags::ToCorner)
        *dir = aim_at_corner(w, w->dir);
    f32 speed = walk_speed(w, nullptr, 2);
    vec_from_angle(*dir, speed, &w->step_vec);
    if (wrestler_probe_contact(w, &w->step_vec, -1) != -1)
        return 0;
    u32 walls = wrestler_probe_walls(w, 2, &w->step_vec);
    if (walls == 0)
        return 1;
    if (!(w->run_flags & (run_flags::ToSide | run_flags::AtOpponent)))
        return 1;
    if (w->flags_lo & flags_lo::OnApron)  // on the apron
        return 0;
    if (!(w->flags_lo & flags_lo::OnFloor))  // in the ring: runs into the ropes
        return 1;
    if ((walls >> 16) == 0)  // on the floor: not into the barrier (the ring's side does not stop it)
        return 1;
    return 0;
}

// N64 0x800B4B3C: in the ring, running at side w->dir from close to it (point_120 past 150 along the side's
// axis) while facing away from it (within 967 of the side's inward angle 0x800E3CA0).
// No Mercy: run_toward_ropes_check (0x80110308). Reads point_120, not pos; the inward angle is the
// 0x800E3CA0 table directly. Otherwise no difference found.
u8 run_toward_ropes_check(Wrestler *w) {
    if (!(w->flags_lo & flags_lo::InRing))  // in the ring
        return 0;
    u8 near_side = 0;
    switch (w->dir) {
    case ring_side::Far: near_side = 150.0 < (f64)w->point_120.z; break;
    case ring_side::Right: near_side = 150.0 < (f64)w->point_120.x; break;
    case ring_side::Near: near_side = (f64)w->point_120.z < -150.0; break;
    case ring_side::Left: near_side = (f64)w->point_120.x < -150.0; break;
    default: break;
    }
    if (!near_side)
        return 0;
    return abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * w->dir), w->facing)) < 967;
}

// N64 0x800B4C60: one frame of the run: the step, what it meets (run_collide), the walls it is pushed off
// (the ropes: rebound 0x04; the floor's walls and steps), the corners. 1 when the state changed.
// No Mercy: run_step (0x80110D7C).
// - Takes (w, o, buttons, running) instead of the context; run_collide before match_play_stopped (No Mercy: after).
// - The walls come from keep_in_bounds' direction bits (on the floor low half: the ring, high half: the barrier)
//   against per-axis masks (0x800E37A0), not wall records and normals; no area_change, cage, barrier or
//   weapon-grab cases.
// - Whipped on the floor: near an outer ring corner (0x800E37B0) state 0x13, else 0x11; the barrier straight
//   ahead state 0x8D (by the byte 0x8007FC10 and point_120 x) or 0x12.
// - Whipped into the ropes: 0x04, or 0x62 (over the top, hit_flags 0x1000) via knockdown_dir_from_zone.
// - Not whipped: 0x04 in the ring; on the apron into the corner with C-down (can_climb_turnbuckle on the
//   opponent record +0x353) state 0x0A, with no move number.
// - A turn into a wall at 23-2025 from the axis ends the run.
// - The corner: C-down state 0x0A step 1 or, without flags_lo 0x01, the taunt 0x18 (no stick_pushed);
//   whipped or after the hop (0xA0) 0x15 / 0x16 by run_flags 0x1000 / 0x2000, else 0x14 with
//   move_stat_count(o, 79) and move_use_count(o).
// Steps:
// - The step, run_collide, match_play_stopped (back to the run's stop).
// - Walls, while running (running 1), at a side (run_flags 0x2): whipped (0x20) or not, as above.
// - run_flags 0xE == 0x4 (toward the opponent, no side / corner): a wall turned 23-2025 off -> the stop.
// - run_flags 0x28 == 0x08: at the corner run at, C-down and corner_free: 0x0A step 1, or 0x18.
// - run_flags 0x8: at a corner: 0xA0 the slump / reversal states; else at the corner run at the stop.
u8 run_step(Wrestler *w, Wrestler *o, u16 buttons, s32 running) {
    wrestler_translate(w, &w->step_vec);
    s16 run = (s16)running;
    if (run_collide(w, run, buttons))
        return 1;
    if (match_play_stopped())
        goto back_to_run;
    {
        // keep_in_bounds_self(w, 1.0, 0, 2) (0x800D2B64), written as the keep_in_bounds call it makes:
        // the high half of its u32 (on the floor, the barrier's sides) is read here.
        u32 walls = keep_in_bounds(w, nullptr, nullptr, 1.0f, nullptr, 0, 0, 0, 2, 1);
        if (walls != 0 && run == 1) {
            u16 run_flags = w->run_flags;
            if (run_flags & run_flags::ToSide) {  // at a side
                if (run_flags & run_flags::Whipped) {  // whipped
                    if (w->flags_lo & flags_lo::OnFloor) {  // on the floor
                        if (walls & 0xFFFF) {
                            // Into the ring's side: near one of the four ring corners (f32 x / z pairs at
                            // 0x800E37B0) state 0x13, else 0x11 at the side the walls give.
                            for (s16 i = 0; i < 4; i++) {
                                Vec3 corner;  // sp+16
                                corner.x = mem_f32(0x800E37B0 + 8 * i);
                                // ? sp+20 (y) is never written; point_in_reach reads x and z only.
                                corner.y = 0.0f;
                                corner.z = mem_f32(0x800E37B4 + 8 * i);
                                if (point_in_reach(&w->point_120, &corner, 55.0f, nullptr)) {
                                    wrestler_set_state_now(w, state::RunKnockoutFall);
                                    return 1;
                                }
                            }
                            w->dir = (s16)dpad_to_side((u16)walls);
                            wrestler_set_state_now(w, state::RunIntoWall);
                            return 1;
                        }
                        // Into the barrier (the high half).
                        u32 open_sides = walls >> 16;
                        w->dir = (s16)dpad_to_side((u16)open_sides);
                        if ((open_sides & 0x2000) && (open_sides & 0xF00) == 0x800 && abs_i(angle_diff(0, w->facing)) < 682) {
                            // 0x8007FC10: ? a u8 global (an arena kind?): 2 with |x| under 114, 0 with |x|
                            // under 44 -> state 0x8D.
                            if (mem_u8(A_MATCH_ARENA) == arena_id::SuperBrawl && -114.0 < (f64)w->point_120.x && (f64)w->point_120.x < 114.0) {
                                wrestler_set_state_now(w, state::FetchWeaponOffScreen);
                                return 1;
                            }
                            if (mem_u8(A_MATCH_ARENA) == arena_id::Nitro && -44.0 < (f64)w->point_120.x && (f64)w->point_120.x < 44.0) {
                                wrestler_set_state_now(w, state::FetchWeaponOffScreen);
                                return 1;
                            }
                        }
                        // The barrier's sides against the facing's eighth's mask (u16 per eighth at 0x800E3CF0).
                        if (open_sides & mem_u16(A_DIR8_BUTTONS + 2 * (s16)angle_dir8(w->facing))) {
                            wrestler_set_state_now(w, state::RunIntoBarrier);  // runs state_11_run_into_wall
                            return 1;
                        }
                        return 0;
                    }
                    // In the ring / on the apron: pushed off on the run's axis (u32 mask per axis at
                    // 0x800E37A0).
                    if (!(walls & mem_u32(0x800E37A0 + 4 * ((u16)w->dir & 1))))
                        goto turned_into_wall;
                    if ((run_flags & run_flags::AfterHop) && (run_flags & run_flags::Hopping)) {
                        w->hit_flags = hit_flags::FromBehind;
                        if (w->anim_frame < 20 && knockdown_dir_from_zone(w, (u16)walls)) {
                            wrestler_set_state_now(w, state::KnockedOverTopRope);
                            return 1;
                        }
                    }
                    wrestler_set_state_now(w, state::RunningRopeRebound);
                    return 1;
                }
                // Not whipped.
                if (run_flags & run_flags::OutsideDiagonal)  // the floor diagonal
                    goto back_to_run;
                if (!(walls & mem_u32(0x800E37A0 + 4 * ((u16)w->dir & 1))))
                    goto turned_into_wall;
                if (w->flags_lo & flags_lo::InRing) {  // in the ring: the ropes
                    wrestler_set_state_now(w, state::RunningRopeRebound);
                    return 1;
                }
                if (w->flags_lo & flags_lo::OnApron) {  // on the apron: into its corner
                    s8 opp_slot = w->opponent;
                    if ((u32)opp_slot >= 4)  // the original does not check the slot
                        RV_UNDECOMPILED("run_step: an opponent slot outside 0-3");
                    if (!can_climb_turnbuckle(w, &g_wrestlers[opp_slot]) || !(buttons & btn::CDown))  // C-down
                        goto back_to_run;
                    u16 zone = (u16)w->ring_zone;
                    w->flags_hi &= (u32)~flags_hi::CounterClockwise;  // 64-bit and: hi ~0x80, lo all
                    if ((s16)side_input_check(w, (u16)walls) != run) {
                        w->dir = (s16)zone;
                    } else {
                        zone = (u16)((zone - 1) & 3);
                        w->flags_hi |= flags_hi::CounterClockwise;  // counter-clockwise
                        w->dir = (s16)zone;
                    }
                    if (!corner_free(w))
                        goto back_to_run;
                    wrestler_set_state_now(w, state::TurnbucklePerch);
                    return 1;
                }
                if (w->flags_lo & flags_lo::OnFloor)  // on the floor
                    goto back_to_run;
            }
        turned_into_wall:
            // The test is a 32-bit lw at +0x28 masked 0x000E0000 == 0x00040000: run_flags 0xE == 0x4.
            if ((w->run_flags & (run_flags::ToSide | run_flags::AtOpponent | run_flags::ToCorner)) == run_flags::AtOpponent) {
                // Toward the opponent: a wall on an axis (0x800E37A0) with the facing 23-2025 off that
                // axis's angle (0x800E37A8) ends the run.
                for (s16 i = 0; i < 2; i++) {
                    if (!(walls & mem_u32(0x800E37A0 + 4 * i)))
                        continue;
                    if ((u32)(abs_i(angle_diff(w->facing, mem_s32(0x800E37A8 + 4 * i))) - 23) < 2003)
                        goto back_to_run;
                }
            }
        }
    }
    // The test is a 32-bit lw at +0x28 masked 0x00280000 == 0x00080000: run_flags 0x28 == 0x08.
    if ((w->run_flags & (run_flags::Whipped | run_flags::ToCorner)) == run_flags::ToCorner) {
        // Run at a corner, not whipped: at it with C-down.
        s16 corner = (s16)nearest_corner(w, nullptr, 2);
        if (corner != ring_corner::None && corner == w->dir && (buttons & btn::CDown) && corner_free(w)) {
            if (can_climb_turnbuckle(w, o)) {
                wrestler_set_state_now(w, state::TurnbucklePerch);
                w->state_step = 1;
                return 1;
            }
            if (!(w->flags_lo & flags_lo::RingsideAlly)) {
                wrestler_set_state_now(w, state::CornerTaunt);
                return 1;
            }
        }
    }
    if (!(w->run_flags & run_flags::ToCorner))
        return 0;
    {
        s32 near_corner = nearest_corner(w, nullptr, 0);
        if ((s16)near_corner == ring_corner::None)
            return 0;
        if (w->run_flags & (run_flags::Whipped | run_flags::AfterHop)) {  // whipped or after the hop
            w->dir = (s16)near_corner;
            s32 new_state;
            if (w->run_flags & run_flags::CornerTurnReversal) {
                new_state = state::TurningInCorner;  // the reversal whip_run_inputs set
            } else if (w->run_flags & run_flags::CornerStrikeReversal) {
                new_state = state::CornerReboundStrike;  // the A reversal
            } else {
                if (!corner_free(w))
                    goto back_to_run;
                new_state = state::SlumpedInCorner;
                move_stat_count(o, 79);
                move_use_count(o);
            }
            wrestler_set_state_now(w, new_state);
            return 1;
        }
        if ((s16)near_corner == w->dir)
            goto back_to_run;
        return 0;
    }

back_to_run:
    wrestler_set_state_now(w, state::Running);
    w->state_step = 3;             // the stop
    return 1;
}

// N64 0x800B5340: what the runner runs into (another wrestler). 1 when it took over; +0x354 is the slot of
// a downed wrestler being run over (-1 with no contact).
// No Mercy: run_collide (0x801112F0).
// - No objects (contact >= 100) or ladder cases; the from-behind bit is flags_lo 0x08000000 via
//   relative_position.
// - Two runners on the apron get hit_flags 0x80800000; into a blocker (0x40 / 0x41) only w drops its
//   weapon.
// - A whipped runner only knocks a corner-slumped wrestler (0x14: knocked down 0x28, hit_flags
//   0x00200000), no draped-on-ropes case.
// - The duck test is state 0x19 after run_flags 0x80 on pair_other, with no second scratch_flags test.
// - From the apron into a wrestler without flags_hi 0x00400010 both go down (0x80400000 / 0x80800000).
// Cases:
// - No contact: +0x354 = -1, 0.
// - Both: flags_lo 0x08000000 cleared, then set by relative_position's bits 2 (w) / 8 (o).
// - o running (flags_lo 0x100000): on the apron both knocked down (0x28) and paired; else both 0x05.
// - o blocking (0x40 / 0x41) facing it: w 0x05, o 0x41 step 2.
// - Whipped into a slumped o (0x14); run_target_downed (1: 0x8A, 2: 0); o ducking it (0x19): 0.
// - Not on the apron: the stop. On the apron: both down, or with running 0 the step stops (flags_lo
//   0x01000000), else the stop.
u8 run_collide(Wrestler *w, s16 running, u16 buttons) {
    s8 contact = wrestler_probe_contact(w, nullptr, -1);
    if (contact == -1) {
        w->runner_slot = -1;  // No Mercy's leap_over_slot
        return 0;
    }
    w->flags_lo &= (u32)~flags_lo::FromBehind;  // 64-bit and: hi all, lo ~0x08000000
    if ((u32)contact >= 4)  // the original does not check the slot
        RV_UNDECOMPILED("run_collide: a contact slot outside 0-3");
    Wrestler *o = &g_wrestlers[contact];
    o->flags_lo &= (u32)~flags_lo::FromBehind;
    u16 relative = relative_position(w, o);
    if (relative & 2)
        w->flags_lo |= flags_lo::FromBehind;  // from behind
    if (relative & 8)
        o->flags_lo |= flags_lo::FromBehind;
    if (o->flags_lo & flags_lo::Running) {  // o is running too
        if (w->flags_lo & flags_lo::OnApron) {  // on the apron
            wrestler_set_state_free(w, state::KnockedDown);
            wrestler_set_state_free(o, state::KnockedDown);
            w->hit_flags = hit_flags::NoDamage | hit_flags::OffApron;
            o->hit_flags = hit_flags::NoDamage | hit_flags::OffApron;
            w->pair_other = (s8)o->slot;
            o->pair_other = (s8)w->slot;
            return 1;
        }
        weapon_release(w);
        weapon_release(o);
        wrestler_set_state(w, state::RunnerBump);  // both bump
        wrestler_set_state(o, state::RunnerBump);
        return 1;
    }
    // lhu of state: 0x40 / 0x41 (block, block_hit), not hit from behind.
    if ((u32)((u16)o->state - state::Blocking) < 2 && !(o->flags_lo & flags_lo::FromBehind)) {
        weapon_release(w);
        wrestler_set_state(w, state::RunnerBump);   // run_collide_hit
        wrestler_set_state(o, state::BlockHit);
        o->state_step = 2;
        return 1;
    }
    // whipped into a wrestler slumped in the corner
    if ((w->run_flags & run_flags::Whipped) && o->state == state::SlumpedInCorner) {
        wrestler_set_state(w, state::RunnerBump);         // run_collide_hit
        wrestler_set_state_free(o, state::KnockedDown);
        o->hit_flags = hit_flags::CornerKnockdown;
        return 1;
    }
    {
        s16 down = run_target_downed(w, o, buttons);
        if (down != 0) {
            if (down != 1)
                return 0;
            weapon_release(w);
            wrestler_set_state_now(w, state::RunningLeapOverDownedOpponent);
            return 1;
        }
    }
    // After the hop over the wrestler it was paired with, who is ducking it (0x19).
    if ((w->run_flags & run_flags::AfterHop) && contact == w->pair_other && g_wrestlers[contact].state == state::DuckingRunner)
        return 0;
    if (!(w->flags_lo & flags_lo::OnApron))  // not on the apron
        goto stop;
    if (!(o->flags_hi & (flags_hi::AtCornerPost | flags_hi::Busy))) {  // 64-bit mask: hi 0x00400010, lo 0
        // From the apron into it: both go down.
        wrestler_set_state_free(w, state::KnockedDown);
        // (written in the second call's delay slot, before it)
        w->hit_flags = hit_flags::NoDamage | hit_flags::ApronFall;
        wrestler_set_state_free(o, state::KnockedDown);
        o->hit_flags = hit_flags::NoDamage | hit_flags::OffApron;
        o->pair_other = (s8)w->slot;
        return 1;
    }
    if (running != 0)
        goto stop;
    w->step_vec.x = 0.0f;
    w->step_vec.z = 0.0f;
    w->flags_lo |= flags_lo::MoveReversal;  // 64-bit or: hi 0, lo 0x01000000
    return 0;

stop:
    wrestler_set_state_now(w, state::Running);
    w->state_step = 3;             // the stop
    return 1;
}

// N64 0x800B5730: the buttons while running. 1 when it started something.
// No Mercy: run_inputs (0x80110410). Takes (w, o, buttons, pressed, stick_pushed, distance) instead of the
// context.
// - The rules test is the top half of g_match_rules & 0x404.
// - From the apron at an opponent on the floor with A and header bit 0x200000: state 0x68.
// - From the ring at one on the floor, header bits 0x1800: A (or stick_pushed with header bit 0x80000000 and
//   run_flags 0x9 == 0x1) and the ropes ahead within 180 (390 with header bit 0x1000) and at most 12
//   short: state 0x63, with no move number.
// - Both in the ring, header bit 0x01000000, run_flags 0x9 == 0x1 and A pressed: run_corner_stop(w, 0)
//   -> 0x6A.
// - B at an opponent pinning or holding someone (flags_hi 0x2000 without 0x04000000) within body_radius_toward
//   + 120 and 512 of 0x800F9B14: 0x26 (before run_attack_input in No Mercy, after it here).
// - After run_attack_input, in the ring or on the floor: stick_pushed with move_allowed(w, o, 88) -> 0x44
//   step 8; R 0x06; L step 4; B 0x07, or 0x08 holding a weapon; no cage or A-grapple case.
// - A d-pad press without the rest: step 3.
u8 run_inputs(Wrestler *w, Wrestler *o, u16 buttons, u16 pressed, u8 stick_pushed, f32 distance) {
    if (w->run_flags & run_flags::Whipped) {  // whipped
        whip_run_inputs(w, o, pressed);
        return 0;
    }
    // lhu of g_match_rules' top halfword: bits 0x404.
    if (!((u16)(g_match_rules >> 16) & ((match_rules::InRingOnly | match_rules::OverTheTop) >> 16))) {
        // From the apron at an opponent on the floor, A, header bit 0x200000 (attrs +0x38 / +0x3C as one
        // 64-bit word: lo).
        if ((w->flags_lo & flags_lo::OnApron) && (o->flags_lo & flags_lo::OnFloor) && (buttons & btn::A) &&
            (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x00200000)) {
            wrestler_set_state_now(w, state::ApronDiveMove272);
            return 1;
        }
        // From the ring at an opponent on the floor, header bits 0x1800: the dive through the ropes.
        if ((w->flags_lo & flags_lo::InRing) && (o->flags_lo & flags_lo::OnFloor)) {
            u32 traits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
            if (traits & 0x1800) {
                u8 dive;
                if (stick_pushed && (traits & 0x80000000) && (w->run_flags & run_flags::Directed) && !(w->run_flags & run_flags::ToCorner))
                    dive = 1;
                else
                    dive = (buttons & btn::A) != 0;  // A
                if (dive) {
                    f32 reach = (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x1000) ? 390.0f : 180.0f;
                    Vec3 rope_point;  // sp+16
                    side_point(&w->point_120, w->facing, &rope_point);
                    struct {
                        f32 dx;
                        f32 distance;
                        f32 dz;
                        s32 angle;
                    } toward;  // point_in_reach's out record (sp+32)
                    if (!point_in_reach(&w->point_120, &rope_point, reach, &toward))
                        return 0;
                    if ((f64)(reach - toward.distance) <= 12.0) {
                        wrestler_set_state_now(w, state::RunningMoveOffTheSide);
                        return 1;
                    }
                    return 0;
                }
            }
        }
    }
    // Both in the ring, header bit 0x01000000, run at a side (run_flags 0x1 without 0x8) and A pressed.
    if ((w->flags_lo & o->flags_lo & flags_lo::InRing) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x01000000) &&
        (w->run_flags & run_flags::Directed) && !(w->run_flags & run_flags::ToCorner) && (pressed & btn::A)) {
        if (run_corner_stop(w, 0)) {
            wrestler_set_state(w, state::RunningFlyingMove);
            return 1;
        }
    }
    if (run_attack_input(w, o, buttons, distance))
        return 1;
    if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) {  // in the ring or on the floor
        // B at an opponent pinning or holding someone (flags_hi 0x2000, not 0x04000000), same place, ahead.
        if ((w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) && (buttons & btn::B) &&
            (o->flags_hi & flags_hi::Holding) && !(o->flags_hi & flags_hi::RearHold)) {
            f32 body_dist = body_radius_toward(&o->point_120, &w->point_120, o->facing);
            if ((f64)distance < (f64)body_dist + 120.0) {
                if ((w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) && abs_i(angle_diff(mem_s32(A_FACING_TO_OPPONENT), w->facing)) < 512) {
                    wrestler_set_state_now(w, state::RunningBreakUpPinOrHold);  // runs state_25_break_up_pin_or_hold
                    return 1;
                }
            }
        }
        if (stick_pushed) {
            if (move_allowed(w, o, 88)) {
                wrestler_set_state_now(g_cur_wrestler, state::GrappleAttempt);  // N64: the 0x800FAF5C copy
                g_cur_wrestler->state_step = 8;
                return 1;
            }
        }
        if (buttons & btn::R) {  // R
            wrestler_set_state_now(w, state::RunningRButtonMove);
            return 1;
        }
        if (buttons & btn::L) {  // L: the dodge
            w->state_step = 4;
            return 1;
        }
        if (buttons & btn::B) {  // B
            // flags_hi 0x10000: holding a weapon.
            wrestler_set_state_now(w, (w->flags_hi & flags_hi::HoldingWeapon) ? state::RunningWeaponStrike : state::RunningShoulderBlock);
            return 1;
        }
    }
    if (pressed & btn::DPad)  // a d-pad press: the stop
        w->state_step = 3;
    return 0;
}

// N64 0x800B5CA0: B with both wrestlers in the ring or on the floor and the opponent down (flags_lo
// 0x400000), the distance under body_radius_toward + 130 and 0x800F9B14 within 512 of the facing: state 0x56
// (the running ground attack) and the weapon flags cleared.
// No Mercy: run_attack_input (0x801109D8). What differs:
// - Takes (w, o, buttons, distance) instead of the context.
// - The reach test is the caller's distance against body_radius_toward(o->pos, w->point_120, o->facing) + 130
//   instead of body_in_reach; the angle is the global 0x800F9B14.
// - No raised places; weapon_release after the state change.
u8 run_attack_input(Wrestler *w, Wrestler *o, u16 buttons, f32 distance) {
    if (!(buttons & btn::B))  // B
        return 0;
    if (!(w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)))  // both in the ring or both on the floor
        return 0;
    if (!(o->flags_lo & flags_lo::Down))  // the opponent is down
        return 0;
    f32 body_dist = body_radius_toward(&o->pos, &w->point_120, o->facing);
    if (!((f64)distance < (f64)body_dist + 130.0))
        return 0;
    if (!(abs_i(angle_diff(mem_s32(A_FACING_TO_OPPONENT), w->facing)) < 512))
        return 0;
    wrestler_set_state_now(w, state::RunningGroundAttack);  // runs state_24_weapon_ground_attack
    weapon_release(w);
    return 1;
}

// N64 0x800B5F24: the whipped runner's reversal try (returns 0).
// No Mercy: whip_run_inputs (0x80110880). What differs:
// - Flags from flags_lo / run_flags instead of role_flags / meter_flags; no header trait test.
// - The corner point is an x / z pair (0x800E3C50, 8 bytes per corner).
// - The try is run_flags 0x800 rather than scratch_flags 0x01 (set only when the roll fails);
//   the reversal bits are 0x2000 / 0x1000.
// What it does:
// - Needs: in the ring, not flags_lo 0x9, whipped (run_flags 0x20), in finisher mode (flags_lo 0x80000) or
//   against a whipper who is not, at a corner and not tried yet (run_flags 0x888 == 0x8), A / B / L / R
//   pressed 75.27-175.27 from the corner point (0x800E3C50 by dir).
// - Then sets run_flags 0x800 (tried), and with chance_roll(3) 0x2000 (A) or 0x1000 instead.
u8 whip_run_inputs(Wrestler *w, Wrestler *o, u16 pressed) {
    if (!(w->flags_lo & flags_lo::InRing))  // in the ring
        return 0;
    if (w->flags_lo & flags_lo::Noncombatant)
        return 0;
    Vec3 corner;  // sp+16
    corner.x = mem_f32(A_RING_CORNERS + 8 * w->dir);
    // ? sp+20 (y) is never written; vec_xz_dist_angle reads x and z.
    corner.y = 0.0f;
    corner.z = mem_f32(A_RING_CORNERS_Z + 8 * w->dir);
    f32 dist = vec_xz_dist_angle(&w->point_120, &corner, nullptr);
    if (!(w->run_flags & run_flags::Whipped))  // whipped
        return 0;
    if (!(w->flags_lo & flags_lo::FinisherMode) && (o->flags_lo & flags_lo::FinisherMode))  // finisher mode
        return 0;
    // The test is a 32-bit lw at +0x28 masked 0x08880000 == 0x00080000: run_flags 0x888 == 0x8.
    if ((w->run_flags & (run_flags::CornerReversalTried | run_flags::AfterHop | run_flags::ToCorner)) != run_flags::ToCorner)
        return 0;
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))  // A / B / L / R
        return 0;
    if (!(75.26911943162372 <= (f64)dist))
        return 0;
    if (!((f64)dist <= 175.26911943162372))
        return 0;
    u16 reversal_bits = run_flags::CornerReversalTried;  // tried
    if (chance_roll(w, nullptr, 3))
        reversal_bits = (pressed & btn::A) ? run_flags::CornerStrikeReversal : run_flags::CornerTurnReversal;
    w->run_flags |= reversal_bits;
    return 0;
}

// N64 0x800B60C8: run_step (buttons 0, running 1) and, when it did not change the state, run_corner_stop(w, 1).
// 1 only when run_corner_stop is true: a state changed by run_step returns 0.
// No Mercy: corner_run_step (0x801118D8). Takes (w, o): the original leaves its own a1 for run_step's
// opponent, so the caller's second argument passes through; the buttons are 0 (No Mercy: ctx->buttons).
u8 corner_run_step(Wrestler *w, Wrestler *o) {
    if (run_step(w, o, 0, 1))
        return 0;
    return run_corner_stop(w, 1) != 0;
}

// N64 0x800B678C: with C-down held, a downed opponent (flags_lo 0x400000) in the same place (ring or floor)
// ahead of the runner: 1 (it becomes +0x354) when within 682 of the facing, 2 when it already is +0x354.
// No Mercy: run_target_downed (0x801117E4). Takes (w, o, buttons); no raised places; the heading is always
// the facing (no run_flags 0x2000 run_dir_copy); the runner slot is +0x354.
s16 run_target_downed(Wrestler *w, Wrestler *o, u16 buttons) {
    if (w->run_flags & run_flags::Whipped)  // whipped
        return 0;
    if (!(buttons & btn::CDown))  // C-down
        return 0;
    if (!(w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)))  // both in the ring or both on the floor
        return 0;
    if (!(o->flags_lo & flags_lo::Down))  // down
        return 0;
    if (w->runner_slot == (s8)o->slot)
        return 2;
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } toward;  // vec_xz_dist_angle's out record (sp+16; the angle at +0x0C)
    vec_xz_dist_angle(&w->point_120, &o->point_120, &toward);
    if (!(abs_i(angle_diff(toward.angle, w->facing)) < 682))
        return 0;
    w->runner_slot = (s8)o->slot;
    return 1;
}

// N64 0x800C0E44: the body of state 0x60 (state_60_drop_down only calls it): climbing out of the ring
// through the ropes onto the apron and, from there, down to the floor (or from the apron straight
// down). flags_lo 0x40 / 0x80 / 0x100 are the wrestler's place (0x80 on the apron; 0x40 / 0x100 by
// the code below: in the ring / on the floor).
// No Mercy: state_6E_drop_down (0x8011E748), not state_9A_climb (the run off an edge). Steps 0-3 line up; no cage
// match, raised places or corner steps here, and in step 0 one out of the fall, or a ringside ally / run-in not
// allowed in the ring, keeps its weapon too. World Tour: state_54_drop_down_body (0x800C14FC). From the asm alone.
// - Step 0: on the apron (flags_lo 0x80): to the floor (0x100), 4232, dir from point_120, step 3.
//   Otherwise onto the apron (0x40 off, 0x80 on); scratch_flags 0x01 (go on down to the floor) with
//   flags_lo 0x8000, may_leave_ring, or (not illegal_check and flags_lo 0x3), else the
//   weapon flags are cleared; the climb animation (anim_pick 1), pair_scripted_place.
// - Step 1: flags_hi 0x10, the slide (pair_slide_step); at its end: flags_hi 0x10000 with
//   scratch_flags 0x01: 4133 and step 3; else the apron stance 3877 (attrs +60 bit 0x4000), 3860
//   (effective health under 128), 3863 (attrs +60 bits 0xE000) or 3860.
// - Step 2: ropes_step_through (2.0); at the animation's end down to the floor (anim + 2, flags_lo
//   0x80 -> 0x100) with flags_lo 0x8000, may_leave_ring and button 0x8 held, or (not
//   illegal_check and flags_lo 0x3); else anim + 1.
// - Step 3: ropes_step_through (2.0), wrestler_to_recover.
void state_60_drop_down_body() {
    Wrestler *w = g_cur_wrestler;  // read from 0x800FAF5C (the second copy)
    switch (w->state_step) {
    case 0:
        // flags_hi & 0 is tested too (64-bit test); it is always 0.
        if (w->flags_lo & flags_lo::OnApron) {  // on the apron: down to the floor
            w->flags_lo = (w->flags_lo & (u32)~flags_lo::OnApron) | flags_lo::OnFloor;
            wrestler_set_anim(w, 4232, 2);
            w->dir = (s16)ring_zone_of(&w->point_120);
            w->state_step = 3;
            return;
        }
        w->flags_lo = (w->flags_lo & (u32)~flags_lo::InRing) | flags_lo::OnApron;  // onto the apron
        if ((w->flags_lo & flags_lo::Out) || may_leave_ring(w) ||
            (!illegal_check(w) && (w->flags_lo & flags_lo::Spare)))
            w->scratch_flags |= 1;  // go on down to the floor
        else
            weapon_release(w);
        // ? the third argument is the word at 0x800F9B0C passed in a2; anim_pick moves a2
        // into f20 (0x800D4D6C), so it is an f32 (as p1_down_01 / p1_down_02 pass it).
        wrestler_set_anim(w, anim_pick(w, 1, (s32)mem_u32(A_OPP_DISTANCE)), 2);
        pair_scripted_place(w, nullptr);
        w->state_step++;
        [[fallthrough]];  // into the slide
    case 1: {
        w->flags_hi |= flags_hi::Busy;
        if (!pair_slide_step(w, nullptr))
            return;
        if ((w->flags_hi & flags_hi::HoldingWeapon) && (w->scratch_flags & 1)) {
            wrestler_set_anim(w, 4133, 2);
            w->state_step = 3;
            return;
        }
        // The attribute record's 64-bit trait word at attrs +56 / +60 (attrs holds an N64 address);
        // the high word is read and masked with 0, adding nothing.
        s32 anim;
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x4000)
            anim = 3877;
        else if (wrestler_health_eff(w) < 128)
            anim = 3860;
        else if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0xE000)
            anim = 3863;
        else
            anim = 3860;
        wrestler_set_anim(w, anim, 2);
        w->state_step++;
        return;
    }
    case 2: {
        ropes_step_through(w, 2.0f);
        if (w->anim_frames_left > 0)
            return;
        s32 anim_step = 1;  // the animation after this one: anim + 1 stays, anim + 2 goes down
        if ((w->flags_lo & flags_lo::Out) ||
            (may_leave_ring(w) && (g_cur_buttons & btn::CUp)) ||
            (!illegal_check(w) && (w->flags_lo & flags_lo::Spare))) {
            w->flags_lo = (w->flags_lo & (u32)~flags_lo::OnApron) | flags_lo::OnFloor;  // off the apron, to the floor
            anim_step = 2;
        }
        wrestler_set_anim(w, (s16)(w->anim_id + anim_step), 0);
        w->state_step++;
        return;
    }
    case 3:
        ropes_step_through(w, 2.0f);
        wrestler_to_recover(w);
        return;
    default:
        return;
    }
}

// N64 0x800C1A24: a roll that stays inside the ring (the body of state 0x85, state_85_roll_to_ring_side): to the
// ring side `dir` (ring_zone_of).
// No Mercy: state_99_roll (0x8011F590). Same four steps, but: animations 3869-3874 (No Mercy
// 12135-12142); face-down is flags_lo 0x200000; the side-angle table is 0x800E3C90; step 1 does not
// clear step_vec.y; step 3 waits for the animation's end and calls anim_end_apply and
// wrestler_settle_pose instead of move_event 0x200.
// - Step 0: 3869 / 3871 (3872 / 3870 face down) by the angle to the side, mode 6.
// - Step 1: at its end (turned 2048 unless face down) the roll 3873 toward side dir + 1 or 3874
//   toward dir - 1, the turn spread over its length (anim_player[4]) and the step to the 185 line.
// - Step 2: the roll, then its animation + 2.
// - Step 3: at the animation's end anim_end_apply, wrestler_settle_pose.
void state_85_roll_to_ring_side_body() {
    Wrestler *w = g_cur_wrestler;  // read from 0x800FAF5C (the second copy)
    switch (w->state_step) {
    case 0: {
        s32 zone = ring_zone_of(&w->pos);
        w->dir = (s16)zone;
        // The angle of each ring side: s32[4] at 0x800E3C90 (No Mercy's A_SIDE_ANGLES).
        s32 side_offset = angle_diff(w->facing, mem_s32(A_SIDE_ANGLES + 4 * (s32)(s16)zone));
        s32 anim;
        // flags_hi & 0 is tested too (64-bit test); it is always 0.
        if (w->flags_lo & flags_lo::FaceDown)  // face down
            anim = side_offset > 0 ? 3870 : 3872;
        else
            anim = side_offset > 0 ? 3871 : 3869;
        wrestler_set_anim(w, (s16)anim, 6);
        w->state_step++;
        return;
    }
    case 1: {
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        if (!(w->flags_lo & flags_lo::FaceDown))  // not face down
            w->facing = angle_add(w->facing, 2048);
        anim_end_apply(w);
        s32 anim_id = w->anim_id;
        s32 anim, target_angle;
        if (anim_id >= 3869 && anim_id < 3871) {
            anim = 3873;
            target_angle = mem_s32(A_SIDE_ANGLES + 4 * ((w->dir + 1) & 3));
        } else if (anim_id >= 3871 && anim_id < 3873) {
            anim = 3874;
            target_angle = mem_s32(A_SIDE_ANGLES + 4 * ((w->dir - 1) & 3));
        } else {
            // ? Any other animation: the branches at 0x800C1B94 / 0x800C1BB8 skip setting s0 (the
            // animation) and s1 (the target angle), so wrestler_set_anim gets the caller's s0 and the
            // turn uses the caller's s1. The decomp cannot reproduce them. Step 0 always sets 3869-3872.
            RV_UNDECOMPILED("state_85_roll_to_ring_side_body: an animation out of range");
        }
        wrestler_set_anim(w, (s16)anim, 1);
        s32 frames = w->anim_player[4];  // the animation's length (lbu +0x36C)
        s32 turn = angle_diff(target_angle, w->facing);
        // div at 0x800C1C10 with the compiler's break trap when frames is 0, as RV_DIV does (the -1 trap
        // cannot fire: frames is 0-255).
        w->turn_step = RV_DIV(turn, frames);
        switch (w->dir) {
        case ring_side::Far:
            w->step_vec.x = 0.0f;
            w->step_vec.z = (f32)((185.0 - (f64)w->point_120.z) / (f64)frames);
            break;
        case ring_side::Right:
            w->step_vec.z = 0.0f;
            w->step_vec.x = (f32)((185.0 - (f64)w->point_120.x) / (f64)frames);
            break;
        case ring_side::Near:
            w->step_vec.x = 0.0f;
            w->step_vec.z = (f32)((-185.0 - (f64)w->point_120.z) / (f64)frames);
            break;
        case ring_side::Left:
            w->step_vec.z = 0.0f;
            w->step_vec.x = (f32)((-185.0 - (f64)w->point_120.x) / (f64)frames);
            break;
        default:
            break;
        }
        w->state_step++;
        return;
    }
    case 2:
        w->facing = angle_add(w->facing, w->turn_step);
        wrestler_translate(w, &w->step_vec);
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (s16)(w->anim_id + 2), 1);
        w->state_step++;
        return;
    case 3:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    default:
        return;
    }
}

// N64 0x800D26A0: probe: moves the wrestler by `offset` (or not at all when it is null), returns what
// wrestler_push_apart reports it overlaps (skipping `exclude`), then moves it back.
// No Mercy: wrestler_probe_contact (0x8012BF50). No difference found beyond the push_apart arguments
// (scale 0.0, mask 0, exclude, mode 0) and the move back negating x and z only (wrestler_translate
// reads only x and z).
s8 wrestler_probe_contact(Wrestler *w, const void *offset, s32 exclude) {
    Vec3 move;
    if (!offset) {
        move.x = 0.0f;
        move.z = 0.0f;
        move.y = 0.0f;  // ? left unset by the original (sp+28); wrestler_translate does not read it
    } else {
        // The original copies four words (16 bytes) from offset; the fourth is never read.
        move = *(const Vec3 *)offset;
    }
    wrestler_translate(w, &move);
    s8 contact = wrestler_push_apart(w, 0.0f, 0, (s8)exclude, 0);
    move.x = -move.x;
    move.z = -move.z;
    wrestler_translate(w, &move);
    return contact;
}

// N64 0x800D2ACC: probe: moves the wrestler by `offset`, returns keep_in_bounds' wall-direction bits
// for `joints`, then moves it back.
// No Mercy: wrestler_probe_walls (0x8012C884). No difference found; the result is returned as the
// full word keep_in_bounds gives (No Mercy: u16).
u32 wrestler_probe_walls(Wrestler *w, u32 joints, Vec3 *offset) {
    wrestler_translate(w, offset);
    u32 dirs = keep_in_bounds(w, nullptr, nullptr, 1.0f, nullptr, 0, 0, 0, joints, 0);
    Vec3 back;
    back.x = -offset->x;
    back.y = 0.0f;  // ? left unset by the original (sp+44); wrestler_translate does not read it
    back.z = -offset->z;
    wrestler_translate(w, &back);
    return dirs;
}

// N64 0x800D7A2C: the d-pad as a ring side (0 up 0x800, 1 right 0x100, 2 down 0x400, 3 left 0x200),
// or -1.
// No Mercy: dpad_to_side (0x80132EEC). No difference found.
s32 dpad_to_side(u16 buttons) {
    if (buttons & btn::DUp) return ring_side::Far;
    if (buttons & btn::DRight) return ring_side::Right;
    if (buttons & btn::DDown) return ring_side::Near;
    return (buttons & btn::DLeft) ? ring_side::Left : ring_side::None;
}

// N64 0x800D7B08: the d-pad diagonal as a corner (0 up-right 0x900, 1 down-right 0x500, 2 down-left
// 0x600, 3 up-left 0xA00), or -1.
// No Mercy: dpad_diagonal_quadrant (0x80132F90). No difference found.
s32 dpad_diagonal_quadrant(u16 buttons) {
    u16 dpad = buttons & btn::DPad;
    if (dpad == (btn::DUp | btn::DRight)) return ring_corner::FarRight;
    if (dpad == (btn::DDown | btn::DRight)) return ring_corner::NearRight;
    if (dpad == (btn::DDown | btn::DLeft)) return ring_corner::NearLeft;
    return dpad == (btn::DUp | btn::DLeft) ? ring_corner::FarLeft : ring_corner::None;
}

// N64 0x800E08C8: for a wrestler settling on the apron: clears the rerun bit (flags_lo 0x10000000),
// sets ring_zone from point_120, moves x / z to point_120, faces the side's angle and snaps x or z to
// the apron line (+-265) of that side.
// No Mercy: apron_settle_on_side (0x8013F8E4). The apron line is 265 (as No Mercy); the facing comes
// from the s32 table at 0x800E3CA0; the flag is flags_lo 0x10000000 (No Mercy update_flags RunAgain).
void apron_settle_on_side(Wrestler *w) {
    w->flags_lo &= (u32)~flags_lo::RunAgain;  // the rerun bit (64-bit and: hi & -1 is a no-op)
    w->ring_zone = (s16)ring_zone_of(&w->point_120);
    w->pos.x = w->point_120.x;
    w->pos.z = w->point_120.z;
    // The facing back in from each side: s32[4] at 0x800E3CA0 (No Mercy's side_back); the zone
    // is not checked.
    w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone);
    switch (w->ring_zone) {
    case ring_side::Far: w->pos.z = 265.0f; break;
    case ring_side::Right: w->pos.x = 265.0f; break;
    case ring_side::Near: w->pos.z = -265.0f; break;
    case ring_side::Left: w->pos.x = -265.0f; break;
    default: break;
    }
}

// N64 0x8009F654: state 0x06, R while running.
// No Mercy: state_06_run_r_move (0x8010FCDC). What differs:
// - Move 174, its animation by move_anim_id (No Mercy: move 208, move_anim_id).
// - Step 0 also calls move_stat_count(w, 0) and move_use_count.
// - Step 1 has no move_event: when anim_frames_left is exactly 1 it applies the frame and goes to state 0x2B.
// What it does:
// - Step 0 starts the running move 174 (its animation from move_anim_id, speed 1) and counts its use.
// - Step 1 keeps it in bounds (1.0) and, on the animation's last frame, settles (0x2B).
void state_06_running_r_button_move() {
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, 174);
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 1);
        move_stat_count(g_cur_wrestler, 0);
        move_use_count(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        return;
    }
    if (step != 1)
        return;
    keep_in_bounds_self(w, 1.0f, 0, 0xFFFFE);
    w = g_cur_wrestler;
    if (w->anim_frames_left != 1)  // the asm compares with the step value (1)
        return;
    anim_end_apply(w);
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
}

// N64 0x8009F8D0: states 0x11 (the ring) and 0x12 (the barrier), a crash (3848), turning toward the side's inward
// angle over 5 frames. Unless the wrestler is in run_flags 0x80, or the opponent has flags_lo 0x80000 and
// the wrestler does not, one press of A / B / L / R (0xC030) rolls chance_roll kind 3 to stay up.
// No Mercy: state_15_run_into_wall (0x800E6424). What differs:
// - The wall angle is the table 0x800E3CA0 by dir & 3 (No Mercy: vec_xz_angle of the zone record).
// - The turn is split over 5 frames (/5, while the count is under 6; No Mercy /6, under 7).
// - The end animation depends on the state (0x11: 3850 / 3849, 0x12: 3847 / 3846).
// - Staying up calls move_stat_count(w, 77) and move_use_count(w), being knocked down calls them for the
//   opponent with 78; no landing sound.
// - Steps 2 / 3 run at the animation's end and do wrestler_set_generic_move 15 / 16 and apply_damage
//   instead of move_event; step 2 sets count_timer (+0x16) to escape_time (No Mercy: escape), then
//   mash_count, anim_end_apply and wrestler_settle_pose; step 3 ends in state 0x2B.
// What it does:
// - Step 0: 3848 (mode 3), count_timer 0, turn_step = angle_diff(inward angle, facing) / 5, on to step 1.
// - Step 1: the turn, the mash; at the animation's end the stay-up (step 3) or knock-down (step 2).
// - Step 2: at the animation's end the time down and the hit.
// - Step 3: at the animation's end the hit and the settle (0x2B).
void state_11_run_into_wall() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 3848, 3);
        w = g_cur_wrestler;
        // The side's inward angle (0x800E3CA0, s32[4]) by dir & 3.
        s32 diff = angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * ((u16)w->dir & 3)), w->facing);
        w = g_cur_wrestler;
        w->count_timer = 0;
        w->state_step++;
        w->turn_step = diff / 5;
        [[fallthrough]];
    }
    case 1: {
        w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 6)
            g_cur_wrestler->facing = angle_add(w->facing, w->turn_step);
        w = g_cur_wrestler;
        // flags_hi & 0 is tested too (64-bit test); it is always 0.
        if (!(w->run_flags & run_flags::AfterHop) &&
            ((w->flags_lo & flags_lo::FinisherMode) || !(g_cur_opponent->flags_lo & flags_lo::FinisherMode))) {
            if (!(w->scratch_flags & 0x1) && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R))) {
                w->scratch_flags |= 0x1;
                if (chance_roll(w, nullptr, 3))
                    g_cur_wrestler->scratch_flags |= 0x2;
            }
        }
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        s32 anim;
        if (w->scratch_flags & 0x2) {  // stays up
            anim = (w->state == state::RunIntoWall) ? 3850 : 3847;
            move_stat_count(w, 77);
            move_use_count(g_cur_wrestler);
            g_cur_wrestler->state_step = 3;
        } else {  // knocked down
            anim = (w->state == state::RunIntoWall) ? 3849 : 3846;
            move_stat_count(g_cur_opponent, 78);
            move_use_count(g_cur_opponent);
            g_cur_wrestler->state_step++;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        return;
    }
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 15);
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        {
            s16 time_down = escape_time(g_cur_wrestler, nullptr, 4);
            g_cur_wrestler->count_timer = (u16)time_down;  // stored in mash_count's delay slot
        }
        mash_count(g_cur_wrestler, 0, 0);
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    case 3:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 16);
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800A6260: state 0x86: calls its body, state_86_run_off_or_onto_edge_body (0x800C2368), which reads the
// wrestler from the 0x800FAF5C copy of g_cur_wrestler itself (the run over the ring
// edge: out to the floor 3708, in from the floor 3709, onto the apron 3710 / 3713).
// No Mercy: state_9A_climb (0x8011FDE8), the same run over an edge. Revenge splits the handler from its body.
void state_86_run_off_or_onto_edge() {
    state_86_run_off_or_onto_edge_body();
}

// N64 0x800A64CC: state 0x89, the C-down leap from standing over a downed wrestler ahead (3706; set by input_run).
// No Mercy: state_9E_leapfrog (0x800EAD70). What differs:
// - Animation 3706 (No Mercy 11979); no time added to the downed wrestler's escape, no turn to turn_step.
// - Kept in bounds first (1.0, 0, 2), not last.
// - The contact slide is wrestler_slide_with(-1, 2.0) when the touched wrestler lacks flags_lo 0x400000,
//   with no frame-14 8.0 slide.
// - No move_event: at the animation's end anim_end_apply and state 0x2B.
// What it does:
// - Kept in bounds every frame.
// - Slid back (wrestler_slide_with -1, 2.0) while touching a wrestler without flags_lo 0x400000.
// - At the animation's end it settles (0x2B).
// Same code shape as state_8A_running_leap_over_downed_opponent (0x800A65E8) up to its end.
void state_89_leap_over_downed_opponent() {
    Wrestler *w = g_cur_wrestler;
    keep_in_bounds_self(w, 1.0f, 0, 2);
    w = g_cur_wrestler;
    if (w->state_step == 0) {
        wrestler_set_anim(w, 3706, 3);
        g_cur_wrestler->state_step++;
        return;
    }
    if (w->state_step != 1)
        return;
    s8 touched = wrestler_probe_contact(g_cur_wrestler, nullptr, -1);  // N64: the 0x800FAF5C copy
    if (touched != -1) {
        if ((u32)(s32)touched >= 4)  // the original does not check the slot
            RV_UNDECOMPILED("state_89_leap_over_downed_opponent: a touched slot outside 0-3");
        // flags_hi & 0 is tested too (64-bit test); it is always 0.
        if (!(g_wrestlers[touched].flags_lo & flags_lo::Down))
            wrestler_slide_with(g_cur_wrestler, -1, 2.0f);  // N64: the 0x800FAF5C copy
    }
    w = g_cur_wrestler;
    if (w->anim_frames_left > 0)
        return;
    anim_end_apply(w);
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
}

// N64 0x800D746C: where a line from `from` at `angle` meets the rope square (x / z +-230): writes that
// point's x and z to `out` and returns its ring zone (ring_zone_of(out), as s16).
// No Mercy: side_point (0x80132700). Writes x and z straight into `out` (no local point, out->y is not
// written, no null check on out) and returns ring_zone_of(out); the math, constants and comparisons
// are the same.
s32 side_point(const Vec3 *from, s32 angle, Vec3 *out) {
    if (angle == 0) {
        out->x = from->x;
        out->z = 230.0f;
    } else if (angle == 1024) {
        out->x = 230.0f;
        out->z = from->z;
    } else if (angle == 2048 || angle == -2048) {
        out->x = from->x;
        out->z = -230.0f;
    } else if (angle == -1024) {
        out->x = -230.0f;
        out->z = from->z;
    } else {
        f32 zline = ((u32)(angle + 1023) < 2047u) ? 230.0f : -230.0f;
        f32 dist = absf(zline - from->z);
        dist = absf(dist / cosf_n64(angle_to_float(angle)));
        f32 x = dist * sinf_n64(angle_to_float(angle)) + from->x;
        if (-230.0 <= (f64)x && (f64)x <= 230.0) {  // f64 constants 0x800E6DA0 / 0x800E6DA8
            out->x = x;
            out->z = zline;
        } else {
            f32 xline = (angle < 0) ? -230.0f : 230.0f;
            dist = absf(xline - from->x);
            dist = absf(dist / sinf_n64(angle_to_float(angle)));
            f32 z = dist * cosf_n64(angle_to_float(angle)) + from->z;
            out->x = xline;
            out->z = z;
        }
    }
    return (s16)ring_zone_of(out);
}

// N64 0x8009F758: handler of state 0x08 (running attack with a weapon): calls its body.
// No Mercy: state_08_run_weapon_strike (0x801240F4).
void state_08_running_weapon_strike() {
    state_08_running_weapon_strike_body();
}

// N64 0x8009FC0C: state 0x13: plays animation 4199; when it ends, the opponent's move (82) is counted,
// generic move 10's hit lands on this wrestler and the aftermath is checked, both with the opponent as attacker.
// - Every frame: wrestler_set_anim(4199, mode 3).
// - While frames are left: nothing more.
// - At the end: move_stat_count(opponent, 82), move_use_count(opponent), wrestler_set_generic_move(self, 10),
//   apply_damage(self, opponent, self), anim_end_apply, wrestler_settle_pose(self),
//   move_aftermath_check(opponent, self, 2).
// No Mercy: state_16_run_knockout_fall (0x8010E9AC).
void state_13_run_knockout_fall() {
    wrestler_set_anim(g_cur_wrestler, 4199, 3);
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    move_stat_count(g_cur_opponent, 82);
    move_use_count(g_cur_opponent);
    wrestler_set_generic_move(g_cur_wrestler, 10);
    apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
    anim_end_apply(g_cur_wrestler);
    wrestler_settle_pose(g_cur_wrestler);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
}

// N64 0x800A4E68: handler of state 0x60 (getting out of the ring or off the apron): runs state_60_drop_down_body.
// No Mercy: state_6E_drop_down (0x8011E748).
void state_60_drop_down()
{
    state_60_drop_down_body();
}

// N64 0x800A4EBC: handler of state 0x63 (dive to the outside): runs state_63_running_move_off_the_side_body.
// No Mercy: state_71_running_target_move (0x8013BB78).
void state_63_running_move_off_the_side()
{
    state_63_running_move_off_the_side_body();
}

// N64 0x800A4ED8: handler of state 0x64: runs state_64_rope_taunt_body.
// No Mercy: state_72_rope_taunt (0x8013B0B4).
void state_64_rope_taunt()
{
    state_64_rope_taunt_body();
}

// N64 0x800A4EF4: handler of states 0x65 and 0x66: runs state_65_ropes_aerial_body.
// No Mercy: state_73_ropes_aerial (0x8013B34C).
void state_65_ropes_aerial()
{
    state_65_ropes_aerial_body();
}

// N64 0x800A4F10: handler of state 0x67: runs state_67_apron_dive_move271_body.
// No Mercy: state_75_apron_dive (0x8013B538).
void state_67_apron_dive_move271()
{
    state_67_apron_dive_move271_body();
}

// N64 0x800A4F2C: handler of state 0x68 (running on the apron + A): only calls its body,
// state_68_apron_dive_move272_body (0x800DCFBC).
// No Mercy: state_75_apron_dive (0x8013B538).
void state_68_apron_dive_move272() {
    state_68_apron_dive_move272_body();
}

// N64 0x800A4F48: handler of state 0x69: only calls its body, state_69_apron_to_ring_move_body (0x800DD370).
// No Mercy: state_77_apron_to_ring_move (0x8013B704).
void state_69_apron_to_ring_move() {
    state_69_apron_to_ring_move_body();
}

// N64 0x800A4F64: handler of state 0x6A: only calls its body, state_6A_running_flying_move_body (0x800DD188).
// No Mercy: state_78_running_move (0x8013B9E0).
void state_6A_running_flying_move() {
    state_6A_running_flying_move_body();
}

// N64 0x800A4FB8: state 0x71, rolling out of the ring: a 60-frame wait in one animation, then the roll
// animation, then a slide out along the ring side's vector until out of bounds, then state 0x60.
// flags_hi 0x10 is set every frame; flags_lo 0x200000 picks the animation variant and is cleared at the roll.
// - Step 0: 4037 (flags_lo 0x200000) / 4036, mode 1; the timer (+0x16) at 60; on into step 1.
// - Step 1: the timer counts down; when it goes below 0: 3891 (0x200000) / 3885, mode 1, clear 0x200000.
// - Step 2: once the animation is over: anim_pick(0, word 0x800F9B0C), mode 1; the ring zone into
//   dir; step_vec x / z from the f32 pair table 0x800E3248 by zone; the slot's facing (0x800F9B18 record
//   +12) from the s32 table 0x800E3238 by zone; flags_lo 0x10000000.
// - Step 3: turn toward that facing (341 a frame), move by step_vec, and once keep_in_bounds_self(1.0, 0, 2)
//   reports out, state 0x60.
void state_71_roll_out_of_ring() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;
    w->flags_lo |= 0;
    switch (w->state_step) {
    case 0: {
        s32 anim = (w->flags_lo & flags_lo::FaceDown) ? 4037 : 4036;
        wrestler_set_anim(w, anim, 1);
        w = g_cur_wrestler;
        w->count_timer = 60;
        w->state_step = (s16)(w->state_step + 1);
    }
    // fall through
    case 1: {
        w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer >= 0)
            return;
        s32 anim = (w->flags_lo & flags_lo::FaceDown) ? 3891 : 3885;
        wrestler_set_anim(w, anim, 1);
        w = g_cur_wrestler;
        s16 step = w->state_step;
        w->flags_hi &= 0xFFFFFFFFu;
        w->flags_lo &= (u32)~flags_lo::FaceDown;
        w->state_step = (s16)(step + 1);
        return;
    }
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        // 0x800F9B0C: its word passed as anim_pick's third argument (as in rv_down.cpp).
        s16 anim = anim_pick(w, 0, (s32)mem_u32(A_OPP_DISTANCE));
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        s32 zone = ring_zone_of(&g_cur_wrestler->pos);
        w = g_cur_wrestler;
        w->dir = (s16)zone;
        // 0x800E3248: f32 pairs (x, z) by ring zone, the roll's slide vector
        w->step_vec.x = mem_f32(0x800E3248u + 8u * (u32)(s32)w->dir);
        w->step_vec.z = mem_f32(0x800E324Cu + 8u * (u32)(s32)w->dir);
        // 0x800E3238: s32 by ring zone, the facing to roll out at; into the slot's record at 0x800F9B18 (+12)
        mem_w32(A_SLOT_PLACE_FACING + 16u * (u32)(s32)(s8)g_cur_slot, mem_u32(0x800E3238u + 4u * (u32)(s32)w->dir));
        s16 step = w->state_step;
        w->flags_hi |= 0;
        w->flags_lo |= flags_lo::RunAgain;
        w->state_step = (s16)(step + 1);
        return;
    }
    case 3:
        wrestler_turn_toward(w, mem_s32(A_SLOT_PLACE_FACING + 16u * (u32)(s32)(s8)g_cur_slot), 341, 0);
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        if ((u16)keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2) != 0)
            wrestler_set_state(g_cur_wrestler, state::DropDown);
        return;
    default:
        return;
    }
}

// N64 0x800A67B0: state 0x8B, the attacker of the running grapple pair 0x8B / 0x8C: calls its body.
// No Mercy: state_A0_running_grapple_attacker (0x80129F04).
void state_8B_running_grapple_attacker() {
    state_8B_running_grapple_attacker_body();
}

// N64 0x800A67CC: state 0x8C, the defender of the running grapple pair 0x8B / 0x8C: calls its body.
// No Mercy: state_A1_running_grapple_defender (0x8012A034).
void state_8C_running_grapple_defender() {
    state_8C_running_grapple_defender_body();
}

// N64 0x800A76FC: the side (0..3) a d-pad direction points to.
// - A diagonal (dpad_diagonal_quadrant != -1) maps 0x900 / 0x500 / 0x600 / 0xA00 to 0 / 1 / 2 / 3, and moves
//   on to the next side ((side + 1) & 3) unless angle_diff(that side's angle, w's facing) is within [-512, 1536].
// - A straight direction maps 0x800 / 0x100 / 0x400 / 0x200 to 0 / 1 / 2 / 3.
s16 dpad_to_side_any(Wrestler *w, u16 dpad) {
    // ? s1 is not set before use: when dpad matches none of the listed values the original returns the
    // caller's s1 (only cleared on 0x900 / 0x800). The decomp starts at 0.
    s32 side = ring_side::Far;
    if ((s16)dpad_diagonal_quadrant(dpad) != ring_corner::None) {
        if (dpad == (btn::DUp | btn::DRight))
            side = ring_side::Far;
        if (dpad == (btn::DDown | btn::DRight))
            side = ring_side::Right;
        if (dpad == (btn::DDown | btn::DLeft))
            side = ring_side::Near;
        if (dpad == (btn::DUp | btn::DLeft))
            side = ring_side::Left;
        // 0x800E3C90: the four sides' facing angles (s32)
        s32 diff = angle_diff(mem_s32(A_SIDE_ANGLES + (u32)((s32)(s16)side * 4)), w->facing);
        if ((u32)(diff + 512) >= 2049u)
            side = (side + 1) & 3;
    } else {
        if (dpad == btn::DUp)
            side = ring_side::Far;
        if (dpad == btn::DRight)
            side = ring_side::Right;
        if (dpad == btn::DDown)
            side = ring_side::Near;
        if (dpad == btn::DLeft)
            side = ring_side::Left;
    }
    return (s16)side;
}

// N64 0x800B5DC4: measures the wrestler's point (point_120) along its side `dir` (0: +z, 1: +x, 2: -z,
// 3: -x).
// - Mode 0: returns whether it is in [130, 180).
// - Otherwise: at 180 or beyond, moves the wrestler back to 180 along that axis (wrestler_translate) and
//   returns 1; else 0.
// No Mercy: run_corner_stop (0x80111918).
u8 run_corner_stop(Wrestler *w, s16 mode) {
    f32 along;
    switch (w->dir) {
    case ring_side::Far: along = w->point_120.z; break;
    case ring_side::Right: along = w->point_120.x; break;
    case ring_side::Near: along = -w->point_120.z; break;
    case ring_side::Left: along = -w->point_120.x; break;
    default:
        // ? the original leaves f4 unset for a dir outside 0..3 and goes on with whatever it holds.
        RV_UNDECOMPILED("dir outside 0..3: f4 left unset");
    }
    if (mode == 0) {
        f64 distance = (f64)along;
        if (!(130.0 <= distance))
            return 0;
        return distance < 180.0 ? 1 : 0;
    }
    f64 distance = (f64)along;
    if (!(180.0 <= distance))
        return 0;
    // ? the step's y (sp+20) is not written; wrestler_translate reads only x and z.
    Vec3 step;
    step.x = 0.0f;
    step.y = 0.0f;
    step.z = 0.0f;
    switch (w->dir) {
    case ring_side::Far: step.z = (f32)(180.0 - distance); break;
    case ring_side::Right: step.x = (f32)(180.0 - distance); break;
    case ring_side::Near: step.z = (f32)(distance - 180.0); break;
    case ring_side::Left: step.x = (f32)(distance - 180.0); break;
    default: break;
    }
    wrestler_translate(w, &step);
    return 1;
}

// N64 0x800B61EC: whether the wrestler starts a ring-edge action with these buttons (8 / 4) and run
// angle; clears run_flags bit 0x8000 first and refuses with run_flags 0x28.
// - flags_lo 0x40 (in the ring): button 8 with run_flags 0x01 and the point 185..200 out along its side
//   (dir) sets run_flags 0x8000, clears the weapon flags and returns 1. Else button 4, may_leave_ring
//   and the opponent at flags_lo 0x180: 1 when the side point of `angle` lies 80..95 from the point.
// - flags_lo 0x100: button 8, with illegal_check or a tag match (0x200), run_flags 0x01 without 0x10, on the
//   side opposite its ring zone (= dir), 280..335 out and within 230 along: run_flags 0x8000 as above.
// - Then button 4 with illegal_check: within 230 across and 280..335 out of a side (0: +z, 1: +x, 2: -z,
//   3: -x, later tests win), with `angle` within 682 of that side's inward angle (0x800E3CA0): dir = side,
//   returns 1.
// No Mercy: run_exit_check (0x80110A90).
u8 run_exit_check(Wrestler *w, Wrestler *o, u16 buttons, s32 angle) {
    u16 old_flags = w->run_flags;
    w->run_flags = old_flags & (u16)~run_flags::RunToApron;
    if (old_flags & (run_flags::Whipped | run_flags::ToCorner))
        return 0;
    f32 along;  // f20
    // flags_hi & 0 / flags_lo & 0x40.
    if (w->flags_lo & flags_lo::InRing) {
        if ((buttons & btn::CUp) && (old_flags & run_flags::Directed)) {
            s16 facing_side = w->dir;
            switch (facing_side) {
            case ring_side::Far: case ring_side::Near: along = w->point_120.z; break;
            case ring_side::Right: case ring_side::Left: along = w->point_120.x; break;
            default: break;  // along is not read below for these
            }
            bool at_edge = false;
            if (facing_side >= 0) {
                if (facing_side < 2) {
                    f64 along_dist = (f64)along;
                    if (185.0 <= along_dist)
                        at_edge = along_dist <= 200.0;
                } else if (facing_side < 4) {
                    f64 along_dist = (f64)along;
                    if (along_dist <= -185.0)
                        at_edge = -200.0 <= along_dist;
                }
            }
            if (at_edge) {
                w->run_flags = w->run_flags | run_flags::RunToApron;
                weapon_release(w);
                return 1;
            }
        }
        if (!(buttons & btn::CDown))
            return 0;
        if (!may_leave_ring(w))
            return 0;
        // flags_hi & 0 / flags_lo & 0x180 of the second argument.
        if (!(o->flags_lo & (flags_lo::OnApron | flags_lo::OnFloor)))
            return 0;
        Vec3 point;
        side_point(&w->point_120, angle, &point);
        f32 distance = vec_xz_dist_angle(&w->point_120, &point, nullptr);
        f64 dist = (f64)distance;
        if (!(80.0 <= dist))
            return 0;
        if (!(dist <= 95.0))
            return 0;
        return 1;
    }
    // flags_hi & 0 / flags_lo & 0x100.
    if (!(w->flags_lo & flags_lo::OnFloor))
        return 0;
    if (buttons & btn::CUp) {
        if (illegal_check(w) || ((u16)(g_match_type >> 16) & (match_type::Tag >> 16))) {  // tag (lhu of the high half)
            u16 cur_flags = w->run_flags;
            if ((cur_flags & run_flags::Directed) && !(cur_flags & run_flags::OutsideDiagonal)) {
                s32 side = (ring_zone_of(&w->point_120) + 2) & 3;
                if (side == w->dir) {
                    switch (side) {
                    case ring_side::Far: case ring_side::Near: along = absf(w->point_120.z); break;
                    case ring_side::Right: case ring_side::Left: along = absf(w->point_120.x); break;
                    }
                    f64 out_dist = (f64)along;
                    if (out_dist < 335.0 && 280.0 < out_dist) {
                        switch (w->dir) {
                        case ring_side::Far: case ring_side::Near: along = absf(w->point_120.x); break;
                        case ring_side::Right: case ring_side::Left: along = absf(w->point_120.z); break;
                        default: break;  // not reached: dir equals side here
                        }
                        if ((f64)along < 230.0) {
                            w->run_flags = w->run_flags | run_flags::RunToApron;
                            weapon_release(w);
                            return 1;
                        }
                    }
                }
            }
        }
    }
    if (!(buttons & btn::CDown))
        return 0;
    if (!illegal_check(w))
        return 0;
    s32 side = ring_side::None;
    f64 x = (f64)w->point_120.x;
    if (-230.0 < x && x < 230.0) {
        f64 z = (f64)w->point_120.z;
        if (z < 335.0 && 280.0 < z)
            side = ring_side::Far;
        z = (f64)w->point_120.z;
        if (-335.0 < z && z < -280.0)
            side = ring_side::Near;
    }
    f64 z = (f64)w->point_120.z;
    if (-230.0 < z && z < 230.0) {
        x = (f64)w->point_120.x;
        if (x < 335.0 && 280.0 < x)
            side = ring_side::Right;
        x = (f64)w->point_120.x;
        if (-335.0 < x && x < -280.0)
            side = ring_side::Left;
    }
    s16 side_index = (s16)side;
    if (side_index == ring_side::None)
        return 0;
    // the side's inward angle (s32 per side at 0x800E3CA0)
    if (abs_i(angle_diff(angle, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)side_index))) < 682) {
        w->dir = (s16)side;
        return 1;
    }
    return 0;
}

// N64 0x800C2368: body of state 0x86 (the run over the ring edge, out or back in): step 0 picks the animation, step 1
// turns into it, step 2 plays it out and settles.
// - Step 0, flags_lo 0x40: run_flags 0x8000: pair_scripted_place, flags_lo 0x40 -> 0x80, anim 3710; else turn_step
//   = angle_diff(turn_step, facing) / 6, count_timer 0, flags_lo 0x40 -> 0x180, anim 3708.
// - Step 0 otherwise: run_flags 0x8000: pair_scripted_place, flags_lo 0x100 -> 0x80, anim 3713; else as above with
//   flags_lo 0x100 -> 0xC0 and anim 3709. All with mode 3, then on into step 1.
// - Step 1: flags_hi |= 0x10; run_flags 0x8000: the next step when pair_slide_step is done; else facing +=
//   turn_step for six frames (count_timer), then the next step.
// - Step 2: ropes_step_through 2.0; at the animation's end anim_end_apply and settle (0x2B).
// No Mercy: state_9A_climb (0x8011FDE8).
void state_86_run_off_or_onto_edge_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 anim;
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::InRing)) {
            if (w->run_flags & run_flags::RunToApron) {
                pair_scripted_place(w, nullptr);
                w = g_cur_wrestler;
                anim = 3710;
                w->flags_lo = (w->flags_lo & ~flags_lo::InRing) | flags_lo::OnApron;
            } else {
                s32 diff = angle_diff(w->turn_step, w->facing);
                w = g_cur_wrestler;
                anim = 3708;
                w->count_timer = 0;  // used as a frame counter here
                w->flags_lo = (w->flags_lo & ~flags_lo::InRing) | (flags_lo::OnApron | flags_lo::OnFloor);
                w->turn_step = diff / 6;  // mult by 0x2AAAAAAB: signed division, truncated
            }
        } else {
            if (w->run_flags & run_flags::RunToApron) {
                pair_scripted_place(w, nullptr);
                w = g_cur_wrestler;
                anim = 3713;
                w->flags_lo = (w->flags_lo & ~flags_lo::OnFloor) | flags_lo::OnApron;
            } else {
                s32 diff = angle_diff(w->turn_step, w->facing);
                w = g_cur_wrestler;
                anim = 3709;
                w->count_timer = 0;  // used as a frame counter here
                w->flags_lo = (w->flags_lo & ~flags_lo::OnFloor) | (flags_lo::InRing | flags_lo::OnApron);
                w->turn_step = diff / 6;  // mult by 0x2AAAAAAB: signed division, truncated
            }
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        // fall through
    case 1:
        w = g_cur_wrestler;
        w->flags_hi |= flags_hi::Busy;
        if (w->run_flags & run_flags::RunToApron) {
            if (!(u8)pair_slide_step(w, nullptr))
                return;
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        {
            s32 facing = angle_add(w->facing, w->turn_step);
            w = g_cur_wrestler;
            w->facing = facing;
            w->count_timer = (u16)(w->count_timer + 1);
            if ((s16)w->count_timer < 6)
                return;
            w->state_step = (s16)(w->state_step + 1);
        }
        return;
    case 2:
        ropes_step_through(w, 2.0f);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B: settle
        return;
    default:
        return;
    }
}

// N64 0x800C2830: 1 when the wrestler has flags_lo 0x3 (a run-in or ringside ally), else 1 only when the match
// rules' upper half has neither 0x400 nor 0x4.
// No Mercy: may_leave_ring (0x80120398).
u8 may_leave_ring(Wrestler *w) {
    if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::Spare))
        return 1;
    // lhu of the upper half of g_match_rules
    return (u8)((g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)) == 0);
}

// N64 0x800C38FC: a rebounding or diving wrestler's collision with the others: every other filled slot that is on the
// apron (flags_lo 0x80) and has none of the `skip_mask` bits (high word against flags_hi, low word against flags_lo)
// and whose point is within 66 of `w`'s is put into state 98 (0x62) with `hit_bits | 0x80000000` as its hit flags
// and `w` as its pair_other.
void wrestlers_knock_off_apron(Wrestler *w, u64 skip_mask, u32 hit_bits) {
    u32 skip_hi = (u32)(skip_mask >> 32);  // a2
    u32 skip_lo = (u32)skip_mask;          // a3
    u32 new_hit_flags = hit_bits | hit_flags::NoDamage;  // the fifth argument (sp+16 of the caller)
    for (s16 i = 0; i < 4; i = (s16)(i + 1)) {
        if (i == (s8)w->slot)
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in this slot (the roster word)
            continue;
        // The original also tests flags_hi & 0 (never set).
        if (!(other->flags_lo & flags_lo::OnApron))
            continue;
        if ((other->flags_hi & skip_hi) || (other->flags_lo & skip_lo))
            continue;
        if (point_in_reach(&w->point_120, &other->point_120, 66.0f, nullptr)) {
            wrestler_set_state_free(other, state::KnockedOverTopRope);  // 0x62
            other->hit_flags = new_hit_flags;
            other->pair_other = (s8)w->slot;  // lbu / sb
        }
    }
}

// N64 0x800C6B1C: body of state 0x08 (running weapon attack): the swing, whose hit goes through
// strike_land with hit bits 0x400.
// - Step 0: animation 4137 (flags_hi 0x20000) or 4141 (mode 1), generic move 42 / 41,
//   move_stat_count(w, 74), next step; step 1 runs in the same frame.
// - Step 1: on a hit (kind 3) next step, then strike_land(w, target, 0x400); step 2 runs in the same frame.
// - Step 2: slides 2.0, the ring bounds by state, then wrestler_to_recover.
// No Mercy: state_08_run_weapon_strike (0x801240F4).
void state_08_running_weapon_strike_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 anim;
        s32 stamp;
        // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
        if (w->flags_hi & flags_hi::OneHandedWeapon) {
            anim = 4137;
            stamp = 42;
        } else {
            anim = 4141;
            stamp = 41;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        wrestler_set_generic_move(g_cur_wrestler, stamp);
        move_stat_count(g_cur_wrestler, 74);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
    }
        // fall through
    case 1: {
        s8 target = (s8)strike_hit_test(g_cur_wrestler, 3);
        if (target != -1) {
            w = g_cur_wrestler;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            w->state_step = (s16)((u16)w->state_step + 1);  // in the call's delay slot: before the call
            strike_land(w, &g_wrestlers[target], hit_flags::RunningWeapon);
        }
    }
        // fall through
    case 2: {
        wrestler_slide(g_cur_wrestler, 2.0f);
        w = g_cur_wrestler;
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (w->flags_lo & flags_lo::OnFloor) {
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            // lhu state - 7, sign-extended, below 80 unsigned: states 7-86 (jump table 0x800E6478).
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800D1F50: the attacker's side of the running grapple: move 0x58 (0x59 with grapple_flags 0x40), its
// animation, the turn into place over the per-slot frame count, then the move and its hit; when the move
// ends without move_chain_check, the pair link and flags_lo 0x40000000 are cleared and the state is 43 at once.
// - Step 0: grapple_anim_attacker, wrestler_start_move, animation move_anim_id(self, 0) (mode 2),
//   move_stat_count(self, 0).
// - Step 1: until count_timer reaches the s16 per slot at 0x800EB620: step by step_vec, turn by turn_step,
//   keep_in_bounds_pair(4.0, 0xFFFFE) with grapple_flags 0x400, count_timer + 1. Then the facing becomes the s32 per
//   slot at 0x800EB600 and either step 7 (grapple_flags 0x100000; the step increment then makes it 8) or count_timer
//   = grapple_struggle_frames; step + 1.
// - Step 2: pair_follow; apply_damage on the last frame; at the end the release unless move_chain_check.
// No Mercy: state_A0_running_grapple_attacker (0x80129F04).
void state_8B_running_grapple_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        grapple_anim_attacker(w, g_cur_opponent);
        Wrestler *self = g_cur_wrestler;
        wrestler_start_move(self, (s8)g_cur_slot, (s16)((self->grapple_flags & grapple_flags::Rear) != 0 ? 0x59 : 0x58));
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 2);
        move_stat_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
    }
        // fall through
    case 1: {
        Wrestler *self = g_cur_wrestler;
        s8 slot = (s8)self->slot;
        Wrestler *o = g_cur_opponent;
        s32 advance;
        if ((s16)self->count_timer < mem_s16(A_LOCKUP_ATT_TURN_FRAMES + 2u * (u32)(s32)slot)) {  // turn frames per slot
            wrestler_translate(self, &self->step_vec);
            self->facing = angle_add(self->facing, self->turn_step);
            if ((self->grapple_flags & grapple_flags::Lockup) != 0)
                keep_in_bounds_pair(self, o, 4.0f, 0xFFFFE);
            self->count_timer++;
            advance = 0;
        } else {
            self->facing = mem_s32(A_LOCKUP_ATT_FACING + 4u * (u32)(s32)slot);  // the lock-up facing per slot
            if ((self->grapple_flags & grapple_flags::Clash) != 0)
                self->state_step = 7;  // ? then incremented below: the step becomes 8
            else
                self->count_timer = (u16)grapple_struggle_frames(self, o);
            advance = 1;
        }
        if (advance != 0)
            g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left == 1)
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        if ((u8)move_chain_check(g_cur_wrestler, g_cur_opponent) != 0)
            return;
        g_cur_wrestler->pair_slot = -1;  // +0x362
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // flags_hi &= 0xFFFFFFFF (no change)
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B
        return;
    default:
        return;
    }
}

// N64 0x800D21E0: the defender's side of the running grapple (state_8B_running_grapple_attacker_body): the
// opponent's move animation, the turn into place, then the attacker's move to its end and the aftermath.
// - Step 0: grapple_defender_anim, count_timer = 0, animation move_anim_id(opponent, 1) (mode 2).
// - Step 1: count_timer + 1; past the s16 per slot at 0x800EB628 the facing becomes the s32 per slot at
//   0x800EB610 and the step goes on (to 8 when the opponent's grapple_flags has 0x100000: set to 7, then + 1);
//   before that it steps by step_vec (opponent grapple_flags 0x200 only) and turns by turn_step.
// - Step 2: pair_follow; at the end anim_end_apply, wrestler_settle_pose, move_aftermath_check(opponent,
//   self, 2).
// No Mercy: state_A1_running_grapple_defender (0x8012A034).
void state_8C_running_grapple_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        grapple_defender_anim(w, g_cur_opponent);
        g_cur_wrestler->count_timer = 0;
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_opponent, 1), 2);
        g_cur_wrestler->state_step++;
        // fall through
    case 1: {
        Wrestler *self = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        u16 frames = (u16)(self->count_timer + 1);
        s8 slot = (s8)self->slot;
        self->count_timer = frames;
        s32 advance;
        if (mem_s16(A_LOCKUP_DEF_TURN_FRAMES + 2u * (u32)(s32)slot) < (s16)frames) {  // turn frames per slot
            self->facing = mem_s32(A_LOCKUP_DEF_FACING + 4u * (u32)(s32)slot);  // the defender's facing per slot
            if ((o->grapple_flags & grapple_flags::Clash) != 0)
                self->state_step = 7;  // ? then incremented below: the step becomes 8
            advance = 1;
        } else {
            if ((o->grapple_flags & grapple_flags::AttackerOnApron) != 0)
                wrestler_translate(self, &self->step_vec);
            self->facing = angle_add(self->facing, self->turn_step);
            advance = 0;
        }
        if (advance != 0)
            g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
        return;
    default:
        return;
    }
}

// N64 0x800D3CCC: how a and b face each other. The angle from a to b (from the xz offset of their
// point_120, atan2f_n64 scaled by 4096 / 2pi) against a's facing gives bit 1 (within 1024) or 2;
// the opposite angle against b's facing gives bit 4 (within 1024) or 8.
// - The xz distance is computed (sqrtf) and stored in a stack record with dx, dz and the angle, but
//   only the angle is read back.
// No Mercy: relative_position (0x8012E2D8).
u16 relative_position(Wrestler *a, Wrestler *b) {
    f32 dx = b->point_120.x - a->point_120.x;
    f32 dz = b->point_120.z - a->point_120.z;
    f32 dist = sqrtf_n64(dx * dx + dz * dz);  // stored at sp+36, never read
    (void)dist;
    s32 angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);  // trunc.w.d
    u16 bits = 0;
    // a's facing against the angle to b, wrapped into -2048..2048
    s32 diff = a->facing - angle;
    s32 magnitude = diff < 0 ? -diff : diff;
    if (!(magnitude < 2049)) {
        if (diff >= 0)
            diff -= 4096;
        else
            diff += 4096;
    }
    magnitude = diff < 0 ? -diff : diff;
    if (magnitude < 1025)
        bits |= 0x1;
    else
        bits |= 0x2;
    // the opposite angle (angle + 2048 as a signed 12-bit value) against b's facing
    s32 back_angle = angle + 2048;
    s32 back_wrapped = back_angle & 0xFFF;
    if (back_angle & 0x800)
        back_wrapped |= -4096;
    diff = b->facing - back_wrapped;
    magnitude = diff < 0 ? -diff : diff;
    if (!(magnitude < 2049)) {
        if (diff >= 0)
            diff -= 4096;
        else
            diff += 4096;
    }
    magnitude = diff < 0 ? -diff : diff;
    if (magnitude < 1025)
        bits |= 0x4;
    else
        bits |= 0x8;
    return (u16)(bits & 0xFFFF);
}

// N64 0x800D4AD0: this frame's animation side effects: end_pose from the animation player (+0x36F), the
// facing turned by the player's yaw delta (+0x368, s32), then the location change
// (anim_end_height).
// No Mercy: anim_end_apply (0x8012FFF0).
void anim_end_apply(Wrestler *w) {
    w->end_pose = w->anim_player[7];  // +0x36F
    // lw of anim_player +0..3 (a byte array kept in N64 order): big-endian word.
    u32 turn = (u32)w->anim_player[0] << 24 | (u32)w->anim_player[1] << 16 |
               (u32)w->anim_player[2] << 8 | w->anim_player[3];
    w->facing = angle_add(w->facing, (s32)turn);
    anim_end_height(w);
}

// N64 0x800D4B10: applies the location the animation player asks for (+0x36E): clears flags_lo 0x1C0 and
// sets one of its bits with the matching height (pos.y).
// - 1: flags_lo 0x40, pos.y 90.
// - 2: flags_lo 0x100, pos.y 0.
// - 3: flags_lo 0x80, pos.y 90.
// - Anything else: nothing. (flags_hi is read, ANDed with -1, ORed with 0 and written back unchanged:
//   the flags are handled as one 64-bit word.)
// No Mercy: anim_end_height (0x80130038).
void anim_end_height(Wrestler *w) {
    switch (w->anim_player[6]) {  // +0x36E
    case 1:
        w->flags_lo = (w->flags_lo & ~(u32)flags_lo::AnyPlace) | flags_lo::InRing;
        w->pos.y = 90.0f;
        break;
    case 2:
        w->pos.y = 0.0f;
        w->flags_lo = (w->flags_lo & ~(u32)flags_lo::AnyPlace) | flags_lo::OnFloor;
        break;
    case 3:
        w->flags_lo = (w->flags_lo & ~(u32)flags_lo::AnyPlace) | flags_lo::OnApron;
        w->pos.y = 90.0f;
        break;
    default:
        break;
    }
}

// N64 0x800DD188: body of state 0x6A (state_6A_running_flying_move): a run at a side that ends in move 231.
// - Step 0: corner_run_step each frame; once it returns non-zero: move 231, its animation (mode 1),
//   move_stat_count, dive_aim toward the opponent (result not used), step 1; done.
// - Step 1: clears this slot's frame bit; a hit by special_move_kind goes to step 2.
// - Steps 1 and 2: aerial_step. At the animation's end: still in step 1 (a miss) the move lands on the
//   wrestler himself (wrestler_set_generic_move 35, apply_damage, spirit when lying, wrestler_settle_pose); otherwise
//   state 43 (0x2B).
// No Mercy: state_78_running_move (0x8013B9E0).
void state_6A_running_flying_move_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        if (corner_run_step(w, g_cur_opponent)) {
            wrestler_start_move(w, (s8)g_cur_slot, 231);
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            move_stat_count(w, 0);
            dive_aim(w, g_cur_opponent);  // result not used here (state 0x68 stores it in facing)
            w->state_step++;
        }
        return;
    case 1:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        if (special_move_kind(w, g_cur_opponent))
            w->state_step++;
        [[fallthrough]];
    case 2:
        aerial_step(w, g_cur_opponent);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 1) {
            // Missed: the move's crash lands on the wrestler himself.
            wrestler_set_generic_move(w, 35);
            apply_damage(w, w, w);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // +0x3A2, lb
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        }
        return;
    default:
        return;
    }
}

// N64 0x800DD370: body of state 0x69 (state_69_apron_to_ring_move): an attack from the apron whose move goes
// by what the opponent is doing.
// - Step 0: the move: with the opponent's flags_hi 0x6000, by the opponent's state: 0x38 / 0x39 -> 227;
//   0x3C-0x3F -> 226 when the move of the wrestler the opponent is tied to (the opponent's own with flags_hi
//   0x2000, else its +0x353 slot's) has flag 0x800000, else 227; 0x72 / 0x73 -> 226; 0x75 -> 234 while its
//   step is below 3 and its flags_lo has 0x40, else 226; others 226. Without flags_hi 0x6000:
//   move_allowed(w, o, 228) non-zero -> 228, else 227 with the opponent's flags_lo 0x400000, else 226.
//   Then the move, its animation (mode 3), move_stat_count, dive_aim (result not used), step 1; done.
// - Step 1: clears this slot's frame bit; a hit by special_move_kind goes to step 2.
// - Steps 1 and 2: aerial_step. At the animation's end: still in step 1 (a miss) the move lands on the
//   wrestler himself (wrestler_set_generic_move 35, apply_damage, spirit when lying, wrestler_settle_pose); otherwise
//   state 43 (0x2B).
// No Mercy: state_77_apron_to_ring_move (0x8013B704).
void state_69_apron_to_ring_move_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        Wrestler *o = g_cur_opponent;
        s16 move;
        // The original also tests flags_lo & 0 (never set).
        if (o->flags_hi & flags_hi::InHold) {
            move = 226;
            // the original switches on (s16)(state - 0x38), unsigned < 62
            switch ((s16)(o->state - state::PinAttacker)) {
            case 0:   // 0x38 pin_attacker
            case 1:   // 0x39 pin_defender
                move = 227;
                break;
            case 4:   // 0x3C hold
            case 5:   // 0x3D held
            case 6:   // 0x3E pin_attacker
            case 7: { // 0x3F pin_defender
                u32 their_move;
                // The original also tests flags_lo & 0 (never set).
                if (o->flags_hi & flags_hi::Holding) {
                    their_move = o->move;
                } else {
                    // the original does not check
                    if ((u32)(s32)o->opponent >= 4) RV_UNDECOMPILED("opponent slot out of range");
                    their_move = g_wrestlers[o->opponent].move;
                }
                // As the original computes it: (-(flag clear) & 0xE3) | 0xE2, i.e. 227 when clear, 226 when set.
                move = (s16)((((their_move & 0x800000) == 0) ? 0xE3 : 0) | 0xE2);
                break;
            }
            case 58:  // 0x72 hold_for_partner
            case 59:  // 0x73 rear hold defender
                move = 226;
                break;
            case 61:  // 0x75 carry_carried
                // The original also tests flags_hi & 0 (never set).
                if (o->state_step < 3 && (o->flags_lo & flags_lo::InRing))
                    move = 234;
                break;
            default:
                break;
            }
        } else if (move_allowed(w, o, 228)) {
            move = 228;
        } else {
            // The original also tests flags_hi & 0 (never set).
            move = (g_cur_opponent->flags_lo & flags_lo::Down) ? 227 : 226;
        }
        wrestler_start_move(w, (s8)g_cur_slot, move);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        move_stat_count(w, 0);
        dive_aim(w, g_cur_opponent);  // result not used here
        w->state_step++;
        return;
    }
    case 1:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        if (special_move_kind(w, g_cur_opponent))
            w->state_step++;
        [[fallthrough]];
    case 2:
        aerial_step(w, g_cur_opponent);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 1) {
            // Missed: the move's crash lands on the wrestler himself.
            wrestler_set_generic_move(w, 35);
            apply_damage(w, w, w);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // +0x3A2, lb
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        }
        return;
    default:
        return;
    }
}

// N64 0x800DD6B4: body of state 0x63 (state_63_running_move_off_the_side): a dive from the ring to the floor (moves 218
// / 219), or move 220 instead.
// - Step 0: with run_flags bit 0, the input byte 0x800FAF78 non-zero, the header trait (attrs +0x3C) 0x80000000
//   and run_flags bit 3 clear: move 220, its animation (mode 1), step 4; done. Otherwise move 218 (no run_flags
//   bit 0) or 219, its animation (mode 1), move_stat_count, step 1.
// - Step 1: at the animation's end, the move's second animation (mode 1), step 2.
// - Step 2: clears this slot's frame bit; from anim_player[8] on, flags_lo 0x40 (in the ring) -> 0x100 (floor);
//   a hit by special_move_kind goes to step 3; while anim_player[6] is not 2, flags_lo back to 0x40.
// - Steps 2 and 3: flags_hi 0x800 set, wrestlers_knock_off_apron (skip flags_hi 0x10, hit bits 0x800000); from
//   anim_player[9] on, flags_hi 0x800 cleared and, with anim_player[6] 2, the bounds (4.0, joints 0xFFFFE).
//   At the animation's end: still in step 2 (a miss) the move lands on the wrestler himself
//   (wrestler_set_generic_move 35, apply_damage, spirit when lying, wrestler_settle_pose); otherwise state 43 (0x2B).
// - Step 4: at the animation's end, apply_damage(w, w, o), the last frame, state 43, move_stat_count,
//   move_use_count.
// No Mercy: state_71_running_target_move (0x8013BB78).
void state_63_running_move_off_the_side_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {  // the original's jump table takes steps 0-4 (unsigned compare)
    case 0: {
        s16 move;
        u16 run_bits = w->run_flags;  // +0x28, lhu
        if (!(run_bits & run_flags::Directed)) {
            move = 218;
        } else if (mem_s8(A_CUR_STICK_PUSHED) == 0) {  // 0x800FAF78: an s8 input byte (No Mercy's ctx->stick_pushed?)
            move = 219;
        } else if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x80000000u)) {
            // attrs holds an N64 address: the header's 64-bit traits at +0x38 (high word tested with 0, never set).
            move = 219;
        } else if (run_bits & run_flags::ToCorner) {
            move = 219;
        } else {
            wrestler_start_move(w, (s8)g_cur_slot, 220);
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            w->state_step = 4;
            return;
        }
        wrestler_start_move(w, (s8)g_cur_slot, move);
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        move_stat_count(w, 0);
        w->state_step++;
        return;
    }
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, move_anim_id(w, 1), 1);
        w->state_step++;
        return;
    case 2:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        // anim_player[8] (+0x370, lbu): the start of the active window.
        if (!(w->anim_frame < (s32)w->anim_player[8])) {
            // Out of the ring (0x40) onto the floor (0x100); the original also ands flags_hi with -1 and ors 0.
            w->flags_lo = (w->flags_lo & ~(u32)flags_lo::InRing) | flags_lo::OnFloor;
        }
        if (special_move_kind(w, g_cur_opponent))
            w->state_step++;
        // anim_player[6] (+0x36E, lbu): ? 2 once the dive has left the ring.
        if (w->anim_player[6] != 2) {
            // Back in the ring; the original also ands flags_hi with -1 and ors 0.
            w->flags_lo = (w->flags_lo & ~(u32)flags_lo::OnFloor) | flags_lo::InRing;
        }
        [[fallthrough]];
    case 3:
        w->flags_hi |= flags_hi::Airborne;  // the original also ors 0 into flags_lo
        // a1 is not set by the original (the u64 goes in a2 / a3); the fifth argument is 0x800000.
        wrestlers_knock_off_apron(w, 0x0000001000000000ull, hit_flags::OffApron);
        // anim_player[9] (+0x371, lbu): the end of the active window.
        if (!(w->anim_frame < (s32)w->anim_player[9])) {
            w->flags_hi &= ~(u32)flags_hi::Airborne;  // the original also ands flags_lo with -1
            if (w->anim_player[6] == 2)
                keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 2) {
            // Missed: the move's crash lands on the wrestler himself.
            wrestler_set_generic_move(w, 35);
            apply_damage(w, w, w);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // +0x3A2, lb
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        }
        return;
    case 4:
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, g_cur_opponent);
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        move_stat_count(w, 0);
        move_use_count(w);
        return;
    default:
        return;
    }
}

// N64 0x800A110C: state 0x19, ducking a runner: picks a duck animation by a header byte of the
// wrestler (attrs +15) or an even roll, kept per slot at 0x800EB400; in the animation's hit window, a running
// opponent (flags_lo 0x100000) that is close (< 90.0) and heading nearly at it or straight away hops over (0x1A).
// - Step 0: kind = header byte +15 (s8), 0 when it is 2; at 3 or more, kind = 1 when chance_check(500)
//   fails, else 0. kind is stored at 0x800EB400 + 2 x slot; animation 3660 / 3661 / 3662 for kind 0 / 1 /
//   2 (mode 3), move_stat_count(self, 76), step 1. Kind 2 cannot come out of this code.
// - Step 1: outside the frame window anim_player[8] .. [9]: recover. Otherwise, when the opponent runs
//   (flags_lo 0x100000), its state is not 4 (run rebound) nor 3 (run) at step 2, the distance
//   (0x800F9B0C) is below 90.0 and abs(angle_diff(opponent facing, 0x800F9B14)) - 256 is 1537 or more
//   (unsigned): with kind 2 the opponent's run_flags 0x200 is set; the opponent's pair_other = this slot,
//   spirit by move_params +5, opponent to 0x1A (the hop over) with flags_lo 0x20000000, move_use_count, step 2.
//   Recover in every case.
// - Step 2: recover.
// No Mercy: state_1D_l_vs_runner (0x800E7498).
void state_19_ducking_runner() {
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        // The wrestler's 64-byte header (attrs), byte +15.
        s32 header_kind = (s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, duck_kind));
        s32 kind = header_kind & -(s32)(header_kind != 2);
        if ((s16)kind >= 3)
            kind = (u8)chance_check(500) == 0 ? 1 : 0;
        // s16 per slot at 0x800EB400: the duck kind (read again in step 1); the slot is not checked.
        mem_w16(0x800EB400u + 2u * (u32)(s32)(s8)g_cur_slot, (u16)kind);
        s16 anim;
        switch ((s16)kind) {
        case 0: anim = 3660; break;
        case 1: anim = 3661; break;
        case 2: anim = 3662; break;
        default:
            // ? A negative header byte leaves s0 (the animation) unset in the original.
            RV_UNDECOMPILED("duck kind out of range: s0 uninitialized");
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, 76);
        g_cur_wrestler->state_step = (s16)((u16)g_cur_wrestler->state_step + 1);
        return;
    }
    if (step == 1) {
        if (w->anim_frame < w->anim_player[8])  // +0x370
            goto recover;
        if (w->anim_player[9] < w->anim_frame)  // +0x371
            goto recover;
        {
            Wrestler *o = g_cur_opponent;
            if (!(o->flags_lo & flags_lo::Running))  // the 64-bit test 0x00100000 (flags_hi & 0)
                goto recover;
            if (o->state == state::RunningRopeRebound)
                goto recover;
            if (o->state == state::Running && o->state_step == 2)
                goto recover;
            // 0x800F9B0C: f32, the distance to the opponent; compared as f64.
            if (!((f64)mem_f32(A_OPP_DISTANCE) < 90.0))
                goto recover;
            // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent).
            if ((u32)(abs_i(angle_diff(o->facing, mem_s32(A_FACING_TO_OPPONENT))) - 256) < 1537u)
                goto recover;
            if (mem_s16(0x800EB400u + 2u * (u32)(s32)(s8)g_cur_slot) == 2)
                g_cur_opponent->run_flags |= run_flags::DuckKind2;
            g_cur_opponent->pair_other = (s8)g_cur_slot;
            wrestler_add_spirit(g_cur_wrestler, (s8)g_cur_wrestler->move_params[5]);  // +0x391, lb
            wrestler_set_state(g_cur_opponent, state::RunnerHopOver);
            g_cur_opponent->flags_lo |= flags_lo::Updated;  // the 64-bit or of 0x20000000 (flags_hi | 0)
            move_use_count(g_cur_wrestler);
            g_cur_wrestler->state_step = (s16)((u16)g_cur_wrestler->state_step + 1);
        }
        goto recover;
    }
    if (step == 2)
        goto recover;
    return;
recover:
    wrestler_to_recover(g_cur_wrestler);
}

// N64 0x800A13DC: state 0x1A, the runner hopping over a ducking wrestler (0x19): base animation 10 with
// run_flags 0x200, else 3697, running along by run_step; when the animation ends it goes to running (3) now, at step 2.
// - Step 0: run_flags 0x200: anim_pick(10, 0) (mode 1); else animation 3697 (mode 2). run_flags |=
//   0x1A0, step 1; then step 1 at once.
// - Step 1: run_step(self, opponent, buttons, 1). At the end of the animation: run_flags &= 0xFCFF when the
//   slot's s16 at 0x800F9D08 is 0 or less, and the slot's s16 at 0x800FADC6 zeroed; run_flags &= 0xFC7F
//   when it is above 0. The slot's s16 at 0x800F9D08 up one, state 3 (run) now, step 2, flags_lo
//   0x01000000 cleared.
// No Mercy: state_1E_run_hop_over (0x800E7658).
void state_1A_runner_hop_over() {
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        if (w->run_flags & run_flags::DuckKind2)
            wrestler_set_anim(g_cur_wrestler, anim_pick(w, 10, 0), 1);
        else
            wrestler_set_anim(w, 3697, 2);
        g_cur_wrestler->run_flags |= (run_flags::Whipped | run_flags::AfterHop | run_flags::Hopping);
        g_cur_wrestler->state_step = (s16)((u16)g_cur_wrestler->state_step + 1);
    } else if (step != 1) {
        return;
    }
    run_step(g_cur_wrestler, g_cur_opponent, g_cur_buttons, 1);
    w = g_cur_wrestler;
    if (w->anim_frames_left > 0)
        return;
    u16 old_run_flags = w->run_flags;
    s32 slot = (s32)(s8)g_cur_slot;
    w->run_flags = old_run_flags & (u16)~(run_flags::Hopping | run_flags::DuckKind2);
    // s16 per slot at 0x800F9D08 (zeroed by the down state, rv_down.cpp); the slot is not checked.
    if (mem_s16(A_HOP_COUNT + 2u * (u32)slot) > 0)
        w->run_flags = old_run_flags & (u16)~(run_flags::AfterHop | run_flags::Hopping | run_flags::DuckKind2);
    else
        mem_w16(A_REBOUND_COUNT + 2u * (u32)slot, 0);  // ? s16 per slot at 0x800FADC6
    slot = (s32)(s8)g_cur_slot;
    mem_w16(A_HOP_COUNT + 2u * (u32)slot, (u16)(mem_u16(A_HOP_COUNT + 2u * (u32)slot) + 1));
    wrestler_set_state_now(g_cur_wrestler, state::Running);
    g_cur_wrestler->state_step = 2;
    g_cur_wrestler->flags_lo &= (u32)~flags_lo::MoveReversal;  // the 64-bit and of ~0x01000000 (flags_hi & -1)
}

// N64 0x800DC798: the body of state_64_rope_taunt: a slide into place, then, when the attribute word +60 has 0x40000,
// move 221 from the ring over the ropes to the floor, with its hit test and flight;
// without it animation 3833 and a self-hit.
// - Step 0: animation 3832 when the attribute word +60 has 0x40000, else anim_pick(0, word at
//   0x800F9B0C); mode 2; pair_scripted_place alone; step 1, falling through.
// - Step 1: at the end of the slide: with attribute 0x40000 step 2; else animation 3833 (mode 2), step 5.
// - Step 2: at the end of the animation move 221, its animation 0 (mode 1), move_stat_count(w, 0), step 3.
// - Step 3: the slot's frame bit cleared (0x800FABD8 &= ~0x800E3F20[slot]); from anim_player +8 flags_lo
//   0x40 off, 0x100 on; special_move_kind on the opponent: step 4. Falls through.
// - Steps 3-4: flags_hi 0x800, wrestlers_knock_off_apron; from anim_player +9 flags_hi 0x800 off and
//   keep_in_bounds_self(4.0, 0, 0xFFFFE). At the end of the animation the last frame; still at step 3
//   (missed): wrestler_set_generic_move(35), self-hit, spirit by move_params +0x16 when lying, wrestler_settle_pose;
//   at step 4: settle (0x2B).
// - Step 5: at the end of the animation wrestler_set_generic_move(14), self-hit, last frame, settle (0x2B).
// No Mercy: state_72_rope_taunt (0x8013B0B4).
void state_64_rope_taunt_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {  // unsigned < 6
    case 0: {
        u32 attrs = g_cur_wrestler->attrs;  // the attribute record (RDRAM)
        s32 anim = 3832;
        if (!((mem_u32(attrs + offsetof(WrestlerAttrs, traits_hi)) & 0) || (mem_u32(attrs + offsetof(WrestlerAttrs, traits)) & 0x40000)))
            // 0x800F9B0C: its word (as in rv_down.cpp)
            anim = anim_pick(g_cur_wrestler, 0, (s32)mem_u32(A_OPP_DISTANCE));
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 2);
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 1: {
        if (!(u8)pair_slide_step(g_cur_wrestler, nullptr))
            return;
        w = g_cur_wrestler;
        u32 attrs = w->attrs;
        if ((mem_u32(attrs + offsetof(WrestlerAttrs, traits_hi)) & 0) || (mem_u32(attrs + offsetof(WrestlerAttrs, traits)) & 0x40000)) {
            w->state_step = (s16)(w->state_step + 1);
            return;
        }
        wrestler_set_anim(w, 3833, 2);
        g_cur_wrestler->state_step = 5;
        return;
    }
    case 2: {
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, 221);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        move_stat_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)(s32)(s8)g_cur_slot));
        w = g_cur_wrestler;
        if (!(w->anim_frame < (s32)w->anim_player[8])) {
            w->flags_hi = (w->flags_hi & 0xFFFFFFFFu) | 0;
            w->flags_lo = (w->flags_lo & ~(u32)flags_lo::InRing) | flags_lo::OnFloor;  // out of the ring, to the floor
        }
        if (special_move_kind(g_cur_wrestler, g_cur_opponent))
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 4:
        w = g_cur_wrestler;
        w->flags_hi |= flags_hi::Airborne;
        w->flags_lo |= 0;
        wrestlers_knock_off_apron(w, 0x0000001000000000ull, hit_flags::OffApron);
        w = g_cur_wrestler;
        if (!(w->anim_frame < (s32)w->anim_player[9])) {
            w->flags_hi &= ~(u32)flags_hi::Airborne;
            w->flags_lo &= 0xFFFFFFFFu;
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
            w = g_cur_wrestler;
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w = g_cur_wrestler;
        if (w->state_step == 3) {  // missed
            wrestler_set_generic_move(w, 35);
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // lb +0x3A2
            wrestler_settle_pose(w);
            return;
        }
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        return;
    case 5:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 14);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B settle
        return;
    default:
        return;
    }
}

// N64 0x800DCB54: the body of state_65_ropes_aerial (and 0x66): a dive off the ropes or corner:
// move 222 (state 0x65) or 223, aimed with dive_aim, a slide into place, the hit test each frame, the flight,
// then the landing.
// - Step 0: wrestler_start_move(222 in 0x65, else 223), its animation 0 (mode 3), move_stat_count(w, 0),
//   dive_aim on the opponent, pair_scripted_place alone, step 1.
// - Step 1: at the end of the slide step 2.
// - Step 2: the slot's frame bit cleared; special_move_kind on the opponent: step 3. Falls through.
// - Steps 2-3: aerial_step; at the end of the animation the last frame; still at step 2 (missed):
//   wrestler_set_generic_move(35), self-hit, spirit by move_params +0x16 when lying, wrestler_settle_pose; at step 3:
//   settle (0x2B).
// No Mercy: state_73_ropes_aerial (0x8013B34C).
void state_65_ropes_aerial_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 move = (w->state == state::RopesAerial) ? 222 : 223;  // (state != 0x65 ? -1 : 0) & 0xDF | 0xDE
        wrestler_start_move(w, (s8)g_cur_slot, move);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, 0);
        dive_aim(g_cur_wrestler, g_cur_opponent);
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        if (!(u8)pair_slide_step(w, nullptr))
            return;
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 2:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)(s32)(s8)g_cur_slot));
        if (special_move_kind(w, g_cur_opponent))
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 3:
        aerial_step(g_cur_wrestler, g_cur_opponent);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w = g_cur_wrestler;
        if (w->state_step == 2) {  // missed
            wrestler_set_generic_move(w, 35);
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // lb +0x3A2
            wrestler_settle_pose(w);
            return;
        }
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        return;
    default:
        return;
    }
}

// N64 0x800DCD64: body of state 0x67 (state_67_apron_dive_move271): an attack from the apron down to the floor with
// move 224.
// - Step 0: move 224, its animation (mode 3), move_stat_count, step 1.
// - Step 1: clears this slot's frame bit; from anim_player[8] on, the location moves from the apron (flags_lo
//   0x80) to the floor (0x100); a hit by special_move_kind goes to step 2.
// - Steps 1 and 2: flags_hi 0x800 set, cleared again from anim_player[9] on together with the bounds (4.0,
//   joints 0xFFFFE). At the animation's end: still in step 1 (a miss) the move lands on the wrestler himself
//   (wrestler_set_generic_move 35, apply_damage, spirit when lying, wrestler_settle_pose); otherwise state 43 (0x2B).
// No Mercy: state_75_apron_dive (0x8013B538).
void state_67_apron_dive_move271_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, (s8)g_cur_slot, 224);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        move_stat_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 1:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        // anim_player[8] (+0x370, lbu): the start of the active window.
        if (!(w->anim_frame < (s32)w->anim_player[8])) {
            // Off the apron (0x80) onto the floor (0x100); the original also ands flags_hi with -1 and ors 0.
            w->flags_lo = (w->flags_lo & ~(u32)flags_lo::OnApron) | flags_lo::OnFloor;
        }
        if (special_move_kind(w, g_cur_opponent))
            w->state_step++;
        [[fallthrough]];
    case 2:
        w->flags_hi |= flags_hi::Airborne;  // the original also ors 0 into flags_lo
        // anim_player[9] (+0x371, lbu): the end of the active window.
        if (!(w->anim_frame < (s32)w->anim_player[9])) {
            w->flags_hi &= ~(u32)flags_hi::Airborne;  // the original also ands flags_lo with -1
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 1) {
            // Missed: the move's crash lands on the wrestler himself.
            wrestler_set_generic_move(w, 35);
            apply_damage(w, w, w);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // +0x3A2, lb
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        }
        return;
    default:
        return;
    }
}

// N64 0x800DCFBC: body of state 0x68 (state_68_apron_dive_move272): a running attack from the apron with move 225.
// - Step 0: move 225, its animation (mode 3), move_stat_count, facing = dive_aim toward the opponent, step 1; done.
// - Step 1: clears this slot's frame bit; a hit by special_move_kind goes to step 2.
// - Steps 1 and 2: aerial_step. At the animation's end: still in step 1 (a miss) the move lands on the
//   wrestler himself (wrestler_set_generic_move 35, apply_damage, spirit when lying, wrestler_settle_pose); otherwise
//   state 43 (0x2B).
// No Mercy: state_75_apron_dive (0x8013B538).
void state_68_apron_dive_move272_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, (s8)g_cur_slot, 225);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        move_stat_count(w, 0);
        w->facing = dive_aim(w, g_cur_opponent);
        w->state_step++;
        return;
    case 1:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        if (special_move_kind(w, g_cur_opponent))
            w->state_step++;
        [[fallthrough]];
    case 2:
        aerial_step(w, g_cur_opponent);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 1) {
            // Missed: the move's crash lands on the wrestler himself.
            wrestler_set_generic_move(w, 35);
            apply_damage(w, w, w);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // +0x3A2, lb
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        }
        return;
    default:
        return;
    }
}
}  // namespace revenge
