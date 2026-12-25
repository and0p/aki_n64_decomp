// wt_run.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_run.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800A3FA4: the d-pad as a ring side (0 up 0x800, 1 right 0x100, 2 down 0x400, 3 left 0x200),
// or -1; tested in that order.
// Revenge: dpad_to_side (0x800D7A2C). No difference found.
s32 dpad_to_side(u16 buttons) {
    if (buttons & btn::DUp) return 0;
    if (buttons & btn::DRight) return 1;
    if (buttons & btn::DDown) return 2;
    if (buttons & btn::DLeft) return 3;
    return -1;
}

// N64 0x800A40EC: the d-pad diagonal as a corner quadrant (0 up-right 0x900, 1 down-right 0x500,
// 2 down-left 0x600, 3 up-left 0xA00), or -1 (any other d-pad combination, or none).
// Revenge: dpad_diagonal_quadrant (0x800D7B08). No difference found.
s32 dpad_diagonal_quadrant(u16 buttons) {
    u16 dpad = (u16)(buttons & btn::DPad);
    if (dpad == (btn::DUp | btn::DRight)) return 0;
    if (dpad == (btn::DDown | btn::DRight)) return 1;
    if (dpad == (btn::DDown | btn::DLeft)) return 2;
    if (dpad == (btn::DUp | btn::DLeft)) return 3;
    return -1;
}

// N64 0x800A45A0: probe: moves the wrestler by `step`, returns the slot wrestler_push_apart reports it
// overlaps (-1 none), then moves it back by -x / -z.
// Revenge: wrestler_probe_contact (0x800D26A0). No null-offset case (the step is used directly) and no
// exclude parameter: wrestler_push_apart takes (w, mask 0 = its default 0xF00, exclude -1, mode 0), with no
// scale argument.
s8 wrestler_probe_contact(Wrestler *w, Vec3 *step) {
    wrestler_translate(w, step);
    s8 contact = wrestler_push_apart(w, 0, -1, 0);
    Vec3 back;
    back.x = -step->x;
    back.y = 0.0f;  // ? left unset by the original (sp+32); wrestler_translate reads only x and z
    back.z = -step->z;
    wrestler_translate(w, &back);
    return contact;
}

// N64 0x800A4638: probe: moves the wrestler by `step`, returns keep_in_bounds' wall bits for
// `joints`, then moves it back by -x / -z.
// Revenge: wrestler_probe_walls (0x800D2ACC). No difference found (same keep_in_bounds arguments:
// no others, scale 1.0, joints, apply 0; the full result word is returned).
u32 wrestler_probe_walls(Wrestler *w, u32 joints, Vec3 *step) {
    wrestler_translate(w, step);
    u32 walls = keep_in_bounds(w, nullptr, nullptr, 1.0f, nullptr, 0, 0, 0, joints, 0);
    Vec3 back;
    back.x = -step->x;
    back.y = 0.0f;  // ? left unset by the original (sp+56); wrestler_translate reads only x and z
    back.z = -step->z;
    wrestler_translate(w, &back);
    return walls;
}

// N64 0x800A5F00: the rope-rebound animations' slide (per-frame f32 tables indexed by anim_frame),
// along w->dir (0 +z, 1 +x, 2 -z, 3 -x):
// - 2995 / 2997 on the table at 0x800E7180.
// - 2996 / 3000 on the table at 0x800E7198.
// Revenge: rope_rebound_slide (0x800A7968). Animation ids and tables differ (Revenge 3829 / 3831 and
// 3830 / 3834).
void rope_rebound_slide(Wrestler *w) {
    // The original never writes the step's y (sp+44); wrestler_translate reads only x and z.
    Vec3 step = {0.0f, 0.0f, 0.0f};
    u32 table;
    switch (w->anim_id) {
    case 2995: case 2997: table = 0x800E7180; break;  // into the ropes (8.0 at frame 0)
    case 2996: case 3000: table = 0x800E7198; break;  // off the ropes (4.0 at frame 0)
    default:
        // ? jumps straight to the wrestler_translate at 0x800A61BC with the step (sp+40 / sp+48) never
        // written: uninitialised stack. Its callers (state_04_running_rope_rebound) use only these four animations.
        WT_UNDECOMPILED("rope_rebound_slide: an animation other than 2995-2997 / 3000");
    }
    f32 slide = mem_f32(table + 4 * w->anim_frame);
    switch (w->dir) {
    case ring_side::Far: step.x = 0.0f; step.z = slide; break;
    case ring_side::Right: step.x = slide; step.z = 0.0f; break;
    case ring_side::Near: step.x = 0.0f; step.z = -slide; break;
    case ring_side::Left: step.x = -slide; step.z = 0.0f; break;
    default:
        // ? any other dir calls wrestler_translate with x / z unset (uninitialised stack).
        WT_UNDECOMPILED("rope_rebound_slide: a direction out of range");
    }
    wrestler_translate(w, &step);
}

// N64 0x800A8F94: state 0x04, the rope rebound: into the ropes (2995), off them (2996), then running
// again; a whipped runner may hook the ropes on its first rebound (2997, 3000, then move 11 on itself).
// Revenge: state_04_running_rope_rebound (0x8009EDBC). What differs:
// - five steps instead of eight (no corner-bounce steps 5-7); no runner_slot store;
// - the every-frame flag is flags_lo 0x4000; the rebound count is the s16 per slot at 0x800F06D8;
// - a whipped runner counts stat 37 at step 0;
// - the knock-off-apron call is wrestlers_knock_off_apron with other masks;
// - the counter test has no non-combatant test, its run_flags mask is 0x140, the special-mode test is
//   flags_lo 0x1000, and success calls move_use_count (no move_stat_count 77);
// - A sets run_flags 0x100; B / L / R hook the ropes with 2997 (step 3);
// - step 2's whipped stop is at exactly 2 rebounds (Revenge: 2 or more) and the not-whipped run_flags
//   change is &~0x24 | 3;
// - step 4 ends in wrestler_set_generic_move 11 / apply_damage / state 0x27.
// Steps:
// - Every frame: flags_lo |= 0x4000 (? running; Revenge sets its Running bit here).
// - Step 0: 2995, facing the side's angle (0x800E7030), the rebound count + 1; whipped (run_flags 0x20):
//   move_stat_count 37. Falls into step 1.
// - Step 1: wrestlers_knock_off_apron, the slide; the counter roll; at its end 2996 facing back (0x800E7040).
// - Step 2: at its end dir ^= 2, the run step; whipped and not countered: standing after the second
//   rebound; else back to running (0x03) step 2.
// - Steps 3 / 4: hooked on the ropes: 2997, then 3000 ending in move 11 on itself, state 0x27.
void state_04_running_rope_rebound() {
    Wrestler *w = g_cur_wrestler;
    w->flags_lo |= flags_lo::Running;  // 64-bit or: hi 0, lo 0x4000
    // The rebound count of this slot: s16[4] at 0x800F06D8.
    u32 rebound_count_at = A_REBOUND_COUNT + 2 * (s32)g_cur_slot;
    switch ((u16)w->state_step) {
    case 0:
        wrestler_set_anim(w, 2995, 1);
        w->facing = mem_s32(A_SIDE_ANGLES + 4 * w->dir);  // the side's angle (toward the ropes)
        mem_w16(rebound_count_at, (u16)(mem_s16(rebound_count_at) + 1));
        if (w->run_flags & run_flags::Whipped)
            move_stat_count(w, nullptr, 37);
        w->state_step++;
        [[fallthrough]];
    case 1:
        // Knocks off the apron anyone there it runs into (skips flags_hi 0x40004), hit bits 0x200000.
        wrestlers_knock_off_apron(w, (u64)(flags_hi::Busy | flags_hi::AtCornerPost) << 32,
                                  hit_flags::OffApronByRunner);
        rope_rebound_slide(w);
        if ((w->run_flags & run_flags::Whipped) && !(w->run_flags & (run_flags::AfterHop | run_flags::RopeReversal)) &&
            mem_s16(rebound_count_at) == 1 &&
            ((w->flags_lo & flags_lo::Special) || !(g_cur_opponent->flags_lo & flags_lo::Special)) &&
            w->anim_frame < 3 && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R)))
        {
            if (chance_roll(w, nullptr, 3)) {
                move_use_count(w);
                if (!(g_cur_pressed & btn::A)) {  // B / L / R: hook the ropes
                    wrestler_set_anim(w, 2997, 1);
                    w->state_step = 3;
                    return;
                }
                w->run_flags |= run_flags::RopeReversal;  // A: regains control
            }
        }
        if (w->anim_frames_left > 0)
            return;
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * w->dir);
        wrestler_set_anim(w, 2996, 1);
        w->state_step++;
        return;
    case 2: {
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        w->dir = (s16)(w->dir ^ 2);
        f32 speed = walk_speed(w, nullptr, 2);
        vec_from_angle(w->facing, speed, &w->step_vec);
        w->run_flags = (u16)(w->run_flags & ~run_flags::AfterHop);
        if ((w->run_flags & run_flags::Whipped) && !(w->run_flags & run_flags::RopeReversal)) {  // not countered with A
            if (mem_s16(rebound_count_at) == 2) {
                wrestler_set_state_now(w, state::Standing);
                return;
            }
        } else {
            w->run_flags = (u16)(w->run_flags & ~(run_flags::AtOpponent | run_flags::Whipped));
            w->run_flags = (u16)(w->run_flags | (run_flags::Directed | run_flags::ToSide));
        }
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        w->flags_lo &= ~(u32)flags_lo::MoveReversal;  // 64-bit and: hi ~0, lo ~0x80000
        return;
    }
    case 3:
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 3000, 1);
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * w->dir);
        w->state_step++;
        return;
    case 4:
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 11);  // generic move 11
        apply_damage(w, w, w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800A9730: state 0x06, L or R while running: move slot 127, then back to recovery (0x27).
// Revenge: state_06_running_r_button_move (0x8009F654). What differs:
// - move slot 127 through wrestler_start_move / move_anim_id (Revenge: 174 through wrestler_start_move /
//   move_anim_id);
// - no move_stat_count / move_use_count at step 0;
// - the end applies anim_end_apply then state 0x27.
// Steps:
// - Step 0: starts move 127 and its first animation (mode 1).
// - Step 1: keeps it in bounds (1.0, joints 0xFFFFE); when anim_frames_left is exactly 1 applies the
//   frame and goes to state 0x27.
void state_06_running_r_button_move() {
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 127);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        g_cur_wrestler->state_step++;
        return;
    }
    if (step != 1)
        return;
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 0xFFFFE);
    if (g_cur_wrestler->anim_frames_left != 1)
        return;
    anim_end_apply(g_cur_wrestler);
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
}

// N64 0x800A9F84: state 0x13, whipped or knocked into the corner: placed in it (0x800E7010 x / z per dir), 3001
// turning to the corner's facing (0x800E7060), 3002, move 13 on itself from the opponent, slumped in
// 3003 for escape_time kind 2 frames (mashing shortens), then 3005 and state 0x27.
// Revenge: state_14_slumped_in_corner (0x8009FCBC). What differs:
// - no stumble-out case (no step 5, no run_flags StrongWhip test);
// - step 0 counts stats 37 and 38 unless flags_hi 0x100000 (knocked in by a hit), and clears it; no frame_flags;
// - the move is wrestler_set_generic_move 13 / apply_damage;
// - the won-the-fall test is g_match_flags 0x40 and flags_lo 0x80;
// - step 4 keeps in bounds and ends in anim_end_apply then state 0x27.
// Steps:
// - Step 0: placed in the corner, 3001; once turned (341 per frame): 3002, stats, step 1.
// - Step 1: at its end move 13 on itself from the opponent, rerun the state now.
// - Step 2: placed in the corner facing out, 3003, the escape count, mash_count reset.
// - Step 3: rises (3005) at once when the match is decided and it won; else when recover_tick lets
//   it, unless g_cur_far (then the escape count is zeroed).
// - Step 4: the rise; at its end state 0x27.
void state_13_slumped_in_corner() {
    Wrestler *w = g_cur_wrestler;
    switch ((u16)w->state_step) {
    case 0:
        w->pos.x = mem_f32(A_CORNER_SPOTS + 8 * w->dir);  // the corner's x (205.0 ...)
        w->pos.z = mem_f32(A_CORNER_SPOTS_Z + 8 * w->dir);  // the corner's z
        wrestler_set_anim(w, 3001, 2);
        if (wrestler_turn_toward(w, mem_s32(A_CORNER_IN_ANGLES + 4 * w->dir), 341, 0ull)) {  // the corner's facing
            wrestler_set_anim(w, 3002, 2);
            // N64: reads the flags through g_cur_wrestler2 (the same record).
            if (!(w->flags_hi & flags_hi::HitIntoCorner)) {  // 64-bit test: hi 0x100000, lo 0
                move_stat_count(w, nullptr, 37);
                move_stat_count(w, nullptr, 38);
            }
            w->flags_hi &= ~(u32)flags_hi::HitIntoCorner;  // 64-bit and: lo ~0
            w->state_step++;
        }
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 13);  // generic move 13
        apply_damage(w, g_cur_opponent, w);
        w->flags_lo |= flags_lo::RunAgain;  // rerun the new state now (64-bit or: hi 0, lo 0x1000000)
        w->state_step++;
        return;
    case 2:
        w->pos.x = mem_f32(A_CORNER_SPOTS + 8 * w->dir);
        w->pos.z = mem_f32(A_CORNER_SPOTS_Z + 8 * w->dir);
        w->facing = mem_s32(A_CORNER_IN_ANGLES + 4 * w->dir);
        wrestler_set_anim(w, 3003, 0);
        w->escape = escape_time(w, nullptr, 2);
        mash_count(w, 0, 0);
        w->state_step++;
        return;
    case 3:
        // g_match_flags 0x40: the winner is decided; flags_lo 0x80 (? this wrestler won). N64: through
        // g_cur_wrestler2.
        if ((mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver) && (w->flags_lo & flags_lo::WonFall)) {
            wrestler_set_anim(w, 3005, 0);
            w->state_step++;
            return;
        }
        if (!recover_tick(w, g_cur_pressed))
            return;
        if (g_cur_far) {
            w->escape = 0;
            return;
        }
        wrestler_set_anim(w, 3005, 0);
        w->state_step++;
        return;
    case 4:
        keep_in_bounds_self(w, 2.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800ABA58: state 0x27, back to a neutral state after an animation: step 0 plays the end pose's
// idle, step 1 picks the next state from it.
// Revenge: state_2B_settle_after_animation (0x800A1D34). What differs:
// - the pose switch covers 0-28 (Revenge 0-32);
// - pose 0 with flags_hi 0x2000 goes straight to standing (Revenge: the weapon idle);
// - the apron idles are 3335 (pose 0) and 3089 (pose 3) after apron_settle_on_side, the standing idle
//   3455, pose 1 3054, pose 2 plays 3455 (Revenge: off balance at once);
// - the lying idles come from 0x800E7202 + 2 * pose with flags_lo 0x8000 cleared (odd) / set (even);
// - the every-frame bit is flags_hi 4, the get-up bit flags_hi 0x80000, the apron bit flags_lo 8.
// Steps:
// - Every frame: flags_hi |= 4.
// - Step 0: end_pose from the animation player (+0x35F); the idle by pose; mode 0 on the apron, else 1.
// - Step 1: the next state by pose; then flags_hi 0x80000 cleared.
void state_27_settle_after_animation() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;  // 64-bit or: hi 4, lo 0
    s16 step = w->state_step;
    if (step == 0) {
        w->end_pose = w->anim_player[7];  // AnimPlayer.pose_class
        s16 anim;  // sp+38
        switch ((u8)w->end_pose) {  // lbu: the jump table (< 29 unsigned)
        case 0:
            if (w->flags_hi & flags_hi::HoldingWeapon) {  // 64-bit test: hi 0x2000, lo 0
                wrestler_set_state_now(w, state::Standing);
                return;
            }
            if (w->flags_lo & flags_lo::OnApron) {
                apron_settle_on_side(w);
                anim = 3335;
            } else {
                anim = 3455;
            }
            break;
        case 1:
            anim = 3054;
            break;
        case 2:
            anim = 3455;
            break;
        case 3:
            if (w->flags_lo & flags_lo::OnApron) {
                apron_settle_on_side(w);
                anim = 3089;
            } else {
                anim = 3455;
            }
            break;
        case 4: case 5:
            anim = 3455;
            break;
        case 7: case 9: case 11: case 13: case 15: case 17: case 19: case 21: case 23: case 25: case 27:
            w->flags_lo &= ~(u32)flags_lo::FaceDown;  // face up (64-bit and: hi ~0)
            // The lying idle by pose: s16 table, pose 7 at 0x800E7210 (end_pose read with lb here).
            anim = mem_s16(A_LYING_ANIMS + 2 * w->end_pose);
            break;
        case 8: case 10: case 12: case 14: case 16: case 18: case 20: case 22: case 24: case 26: case 28:
            w->flags_lo |= flags_lo::FaceDown;  // 64-bit or: hi 0, lo 0x8000
            anim = mem_s16(A_LYING_ANIMS + 2 * w->end_pose);
            break;
        default:
            // ? pose 6 and poses above 28 go to the set_anim with the animation (sp+38) never written:
            // uninitialised stack.
            WT_UNDECOMPILED("state_27_settle_after_animation: end pose 6 or above 28 (animation from an unset local)");
        }
        if (w->flags_lo & flags_lo::OnApron)
            wrestler_set_anim(w, anim, 0);
        else
            wrestler_set_anim(w, anim, 1);
        w->state_step++;
        return;
    }
    if (step != 1)
        return;
    switch ((u8)w->end_pose) {  // lbu: the jump table (< 29 unsigned)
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
    default:
        if ((u8)w->end_pose >= 7 && (u8)w->end_pose <= 28) {  // lying poses
            if (w->flags_hi & flags_hi::SettleGetUp)  // 64-bit test: hi 0x80000, lo 0
                wrestler_set_state_now(w, state::GetUp);
            else
                wrestler_set_state_now(w, state::CrouchAfterGetUp);
        }
        break;  // pose 6 and poses above 28: nothing
    }
    w->flags_hi &= ~(u32)flags_hi::SettleGetUp;  // 64-bit and: lo ~0
}

// N64 0x800B7430: sets up a run from the d-pad (`buttons`).
// - Picks the target: a corner in the ring with run_flags 8, a side's ropes / a fixed heading with 2,
//   toward the opponent with 4, a floor diagonal with 0x10, along the apron.
// - Stores the heading in *heading and the side or corner in w->dir, sets step_vec to walk_speed kind 2
//   along it and probes the first step.
// - Returns 1 when the run cannot start (already at that corner, no way along the apron, blocked by a
//   wrestler, or a wall on the floor / apron), else 0.
// Revenge: run_start (0x800B4690). What differs:
// - the result is the other way round (1 = blocked here, Revenge 1 = runs);
// - the cleared bits are flags_hi 0x20 (counter-clockwise) and flags_lo 0x80000;
// - the location bits are flags_lo 4 ring, 0x10 floor, 8 apron;
// - no run_toward_ropes_check / weapon release; the apron way is dpad_vs_zone;
// - the opponent's angle is the s32 at 0x800F072C;
// - the wall case blocks on the floor or apron whatever the wall bits (Revenge's floor: only the high half).
// Steps:
// - run_flags = 0; flags_hi 0x20 and flags_lo 0x80000 cleared.
// - D-pad: in the ring the diagonal quadrant (w->dir): the corner it is at -> 1, another -> run_flags 9;
//   none, or outside the ring -> 3. No d-pad: 4.
// - run_flags 2: on the floor a diagonal -> 0x10 and the 0x800E7050 angle; in the ring / on the floor the
//   d-pad's side (0x800E7030); on the apron the way along it (dpad_vs_zone: 0 -> 1; 1 counter-clockwise,
//   flags_hi 0x20).
// - run_flags 4: in the ring the rope point toward the opponent: a corner (8) or its side (2); on the
//   apron the way round toward it (2); on the floor straight at it.
// - run_flags 8: aim at the corner; then the step and the probes.
s32 run_start(Wrestler *w, u16 buttons, s32 *heading) {
    w->run_flags = 0;
    w->flags_hi &= ~(u32)flags_hi::CounterClockwise;
    w->flags_lo &= ~(u32)flags_lo::MoveReversal;  // one 64-bit and
    if (buttons & btn::DPad) {
        bool to_side = true;
        if (w->flags_lo & flags_lo::InRing) {
            s16 quadrant = (s16)dpad_diagonal_quadrant(buttons);
            w->dir = quadrant;
            if (quadrant != -1) {
                // Already at the corner the d-pad points at: no run.
                if (nearest_corner(w, nullptr, 2) == w->dir)
                    return 1;
                w->run_flags |= (run_flags::Directed | run_flags::ToCorner);
                to_side = false;
            }
        }
        if (to_side)
            w->run_flags |= (run_flags::Directed | run_flags::ToSide);
    } else {
        w->run_flags |= run_flags::AtOpponent;
    }

    if (w->run_flags & run_flags::ToSide) {
        bool done = false;
        if (w->flags_lo & flags_lo::OnFloor) {  // on the floor: a diagonal d-pad
            s16 diagonal = (s16)dpad_diagonal_quadrant(buttons);  // sp+68
            if (diagonal != -1) {
                w->run_flags |= run_flags::OutsideDiagonal;
                *heading = mem_s32(A_CORNER_OUT_ANGLES + 4 * diagonal);  // the diagonal's angle outside the ring
                done = true;
            }
        }
        if (!done) {
            if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) {  // the d-pad's side
                w->dir = (s16)dpad_to_side(buttons);
                *heading = mem_s32(A_SIDE_ANGLES + 4 * w->dir);  // the side's angle
            }
            if (w->flags_lo & flags_lo::OnApron) {  // along the apron
                s16 way = (s16)dpad_vs_zone(w, buttons);  // sp+68
                if (way == 0)
                    return 1;
                s16 side = w->ring_zone;  // sp+70
                if (way == 1) {
                    side = (s16)(side - 1);
                    w->flags_hi |= flags_hi::CounterClockwise;  // 64-bit or: hi 0x20, lo 0
                } else {
                    side = (s16)(side + 1);
                }
                w->dir = (s16)(side & 3);
                *heading = mem_s32(A_SIDE_ANGLES + 4 * w->dir);
            }
        }
    }

    if (w->run_flags & run_flags::AtOpponent) {
        if (w->flags_lo & flags_lo::InRing) {  // the rope point toward the opponent
            Vec3 point;  // sp+48
            // 0x800F072C: s32, ? the angle toward the opponent (Revenge's A_FACING_TO_OPPONENT here).
            side_point(&w->point_120, mem_s32(A_FACING_TO_OPPONENT), &point);
            s16 corner = nearest_corner(w, &point, 0);
            w->dir = corner;
            if (corner != -1) {
                w->run_flags |= run_flags::ToCorner;
            } else {
                w->dir = ring_zone_of(&point);
                *heading = mem_s32(A_FACING_TO_OPPONENT);
                w->run_flags |= run_flags::ToSide;
            }
        }
        if (w->flags_lo & flags_lo::OnApron) {  // the way round toward the opponent
            s16 side = w->ring_zone;  // sp+70
            s32 diff = angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * side), mem_s32(A_FACING_TO_OPPONENT));
            if (diff < 0) {
                side = (s16)(side - 1);
                w->flags_hi |= flags_hi::CounterClockwise;  // 64-bit or: hi 0x20, lo 0
            } else {
                side = (s16)(side + 1);
            }
            w->dir = (s16)(side & 3);
            *heading = mem_s32(A_SIDE_ANGLES + 4 * w->dir);
            w->run_flags |= run_flags::ToSide;
        }
        if (w->flags_lo & flags_lo::OnFloor)  // straight at the opponent
            *heading = mem_s32(A_FACING_TO_OPPONENT);
    }
    if (w->run_flags & run_flags::ToCorner)
        *heading = aim_at_corner(w, w->dir);
    f32 speed = walk_speed(w, nullptr, 2);
    vec_from_angle(*heading, speed, &w->step_vec);
    if (wrestler_probe_contact(w, &w->step_vec) != -1)
        return 1;  // a wrestler in the way
    if (wrestler_probe_walls(w, 2, &w->step_vec) != 0 && (w->run_flags & (run_flags::ToSide | run_flags::AtOpponent)) &&
        (w->flags_lo & (flags_lo::OnApron | flags_lo::OnFloor)))  // a wall, on the floor or the apron
        return 1;
    return 0;
}

// N64 0x800B7A60: one frame of the run: the step, what it runs into (run_collide), the walls
// keep_in_bounds pushes it off (the ropes: rebound 0x04; the floor's walls), the turnbuckle climb
// and the corners. 1 when the state changed.
// Revenge: run_step (0x800B4C60). What differs:
// - takes (w, buttons, running): no opponent record; run_collide takes (w, running);
// - the interrupt test is g_match_flags 0x40 (winner decided);
// - whipped on the floor: a wall pushed off (low half) gives 0x12 near one of four points (0x800E78A0)
//   else 0x10, no wall in the low half 0x11 (no open-side / arena cases, dir not set);
// - whipped into the ropes after the hop: hit_flags 0x800 and +0x14 (count_timer) under 20 with
//   knockdown_dir_from_zone -> 0x56;
// - not whipped on the apron: the climb needs SPECIAL (flags_lo 0x1000) or header trait 0x4000, and the
//   side comes from dpad_vs_zone == 1;
// - the C-down corner climb has no can_climb / corner-taunt fallback; the corner arrival (0x13) has no
//   corner_free test and no move statistics.
// Steps:
// - The step (step_vec), run_collide; winner decided: the stop.
// - Walls (keep_in_bounds_self 1.0, joints 2) while running (running 1), at a side (run_flags 0x2):
//   whipped (0x20) on the floor, whipped in the ring / on the apron, not whipped, as above.
// - run_flags 0x4 without 0x2 / 0x8: a wall on an axis with the facing 23-2025 off its angle: the stop.
// - run_flags 0x8 without 0x20: at the corner run at (nearest_corner kind 2) with C-down and
//   corner_free: the turnbuckle (0x09) step 1.
// - run_flags 0x8: at a corner (kind 0): whipped / after the hop (0x60): 0x14 (0x400), 0x15 (0x800) or
//   0x13; else at the corner run at: the stop.
// - The stop: running (0x03) step 3.
s32 run_step(Wrestler *w, u16 buttons, s16 running) {
    wrestler_translate(w, &w->step_vec);
    if (run_collide(w, running))
        return 1;
    if (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)  // winner decided
        goto stop;
    {
        u32 walls = keep_in_bounds_self(w, 1.0f, 0, 2);
        if (walls != 0 && running == 1) {
            if (w->run_flags & run_flags::ToSide) {  // running at a side
                if (w->run_flags & run_flags::Whipped) {
                    if (w->flags_lo & flags_lo::OnFloor) {  // 64-bit test, high mask 0
                        if (walls & 0xFFFF) {
                            // Near one of four points (f32 x / z pairs at 0x800E78A0, 280.0 first):
                            // 0x12, else 0x10.
                            for (s16 i = 0; i < 4; i++) {
                                Vec3 corner;  // sp+36
                                corner.x = mem_f32(0x800E78A0 + 8 * i);
                                // ? sp+40 (y) is never written; xz_within reads x and z only.
                                corner.y = 0.0f;
                                corner.z = mem_f32(0x800E78A4 + 8 * i);
                                if (xz_within(&w->point_120, &corner, 55.0f, nullptr)) {
                                    wrestler_set_state_now(w, state::RunKnockoutFall);  // 0x12
                                    return 1;
                                }
                            }
                            wrestler_set_state_now(w, state::RunIntoWall);  // 0x10
                        } else {
                            wrestler_set_state_now(w, state::RunIntoBarrier);  // 0x11
                        }
                        return 1;
                    }
                    // In the ring / on the apron: pushed off on the run's axis (u32 mask per axis at
                    // 0x800E7890).
                    if (mem_u32(0x800E7890 + 4 * (w->dir & 1)) & walls) {
                        if ((w->run_flags & run_flags::AfterHop) && (w->run_flags & run_flags::Hopping)) {  // after the hop
                            w->hit_flags = hit_flags::FromBehind;
                            // ? +0x14 read with lh (count_timer); Revenge tests anim_frame here.
                            if (w->count_timer < 20 && knockdown_dir_from_zone(w, (u16)walls)) {
                                wrestler_set_state_now(w, state::KnockedOverTopRope);  // 0x56
                                return 1;
                            }
                        }
                        wrestler_set_state_now(w, state::RunningRopeRebound);  // 0x04
                        return 1;
                    }
                    goto turned_into_wall;
                }
                // Not whipped.
                if (w->run_flags & run_flags::OutsideDiagonal)  // the floor diagonal
                    goto stop;
                if (!(mem_u32(0x800E7890 + 4 * (w->dir & 1)) & walls))
                    goto turned_into_wall;
                if (w->flags_lo & flags_lo::InRing) {  // the ropes
                    wrestler_set_state_now(w, state::RunningRopeRebound);  // 0x04
                    return 1;
                }
                if (w->flags_lo & flags_lo::OnApron) {  // into its corner
                    // SPECIAL, or trait 0x4000 of the move-set header (attrs holds its
                    // N64 address; traits at +0x1C).
                    if (((w->flags_lo & flags_lo::Special) || (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x4000)) &&
                        (buttons & btn::CDown)) {
                        // the climb's side (64-bit and: hi ~0x20, lo all)
                        w->flags_hi &= ~(u32)flags_hi::CounterClockwise;
                        s16 zone = w->ring_zone;
                        if (dpad_vs_zone(w, (u16)walls) == 1) {
                            w->flags_hi |= flags_hi::CounterClockwise;  // the other side (64-bit or: hi 0x20, lo 0)
                            zone = (s16)((zone - 1) & 3);
                        }
                        w->dir = zone;
                        if (corner_free(w)) {
                            wrestler_set_state_now(w, state::TurnbucklePerch);  // 0x09
                            return 1;
                        }
                    }
                    goto stop;
                }
                if (w->flags_lo & flags_lo::OnFloor)
                    goto stop;
            }
        turned_into_wall:
            if ((w->run_flags & run_flags::AtOpponent) && !(w->run_flags & (run_flags::ToSide | run_flags::ToCorner))) {
                // A wall on an axis (0x800E7890) with the facing 23-2025 off that axis's angle
                // (s32 at 0x800E7898) ends the run.
                for (s16 i = 0; i < 2; i++) {
                    if (!(mem_u32(0x800E7890 + 4 * i) & walls))
                        continue;
                    s32 facing_off = abs_i(angle_diff(w->facing, mem_s32(0x800E7898 + 4 * i)));
                    if (facing_off >= 23 && facing_off < 2026)
                        goto stop;
                }
            }
        }
    }
    if ((w->run_flags & run_flags::ToCorner) && !(w->run_flags & run_flags::Whipped)) {  // run at a corner
        s16 corner = nearest_corner(w, nullptr, 2);
        if (corner != -1 && corner == w->dir && (buttons & btn::CDown) && corner_free(w)) {
            wrestler_set_state_now(w, state::TurnbucklePerch);  // 0x09
            w->state_step = 1;
            return 1;
        }
    }
    if (w->run_flags & run_flags::ToCorner) {
        s16 corner = nearest_corner(w, nullptr, 0);
        if (corner != -1) {
            if (w->run_flags & (run_flags::Whipped | run_flags::AfterHop)) {
                w->dir = corner;
                s16 new_state;
                if (w->run_flags & run_flags::CornerTurnReversal)  // the B / L / R reversal whip_run_inputs set
                    new_state = state::TurningInCorner;  // 0x14
                else if (w->run_flags & run_flags::CornerStrikeReversal)  // the A reversal
                    new_state = state::CornerReboundStrike;  // 0x15
                else
                    new_state = state::SlumpedInCorner;  // 0x13
                wrestler_set_state_now(w, new_state);
                return 1;
            }
            if (corner == w->dir)
                goto stop;
        }
    }
    return 0;

stop:
    wrestler_set_state_now(w, state::Running);  // 0x03
    w->state_step = 3;  // the stop
    return 1;
}

// N64 0x800B8214: what the runner runs into (another wrestler, by wrestler_push_apart). 1 when it took over.
// Revenge: run_collide (0x800B5340). What differs:
// - takes (w, running): no run_target_downed (buttons) case and no store on no contact (Revenge sets runner_slot -1);
// - the from-behind bit is flags_lo 0x800000 (BACK_HIT) by relative_facing's bits 2 / 8;
// - two runners: on the apron both 0x24 by wrestler_set_state (not _free) with hit_flags 0x04100000 and
//   no pairing; else both 0x05 (no weapon drop);
// - into a blocker (0x39 / 0x3A) no weapon drop;
// - whipped into 0x13: o 0x24 by wrestler_set_state, hit_flags 0x40000;
// - after the hop (run_flags 0x40) into the pair_other slot: 0 with no state test;
// - from the apron into one without flags_hi 0x40004: w 0x24 by wrestler_set_state (hit_flags
//   0x04080000), o by wrestler_set_state_free (0x04100000), no pairing; not running: flags_lo 0x80000
//   (REVERSING?) and the step zeroed.
// Steps:
// - No contact: 0.
// - flags_lo 0x800000 cleared on both, set on w (relative bit 2) / o (bit 8).
// - o running (flags_lo 0x4000): both down (apron) or both 0x05.
// - o blocking (0x39 / 0x3A) not hit from behind: w 0x05, o 0x3A step 2.
// - Whipped (run_flags 0x20) into o slumped in the corner (0x13): w 0x05, o 0x24.
// - After the hop into its pair_other: 0.
// - On the apron (flags_lo 0x8): both down, or with running 0 the step stops (0); else the stop.
s32 run_collide(Wrestler *w, s16 running) {
    s8 contact = wrestler_push_apart(w, 0, -1, 0);
    if (contact == -1)
        return 0;
    w->flags_lo &= ~(u32)flags_lo::FromBehind;  // 64-bit and: hi all, lo ~0x800000
    if ((u32)contact >= 4)  // the original does not check the slot
        WT_UNDECOMPILED("run_collide: a contact slot outside 0-3");
    g_wrestlers[contact].flags_lo &= ~(u32)flags_lo::FromBehind;
    u16 relative = relative_facing(w, &g_wrestlers[contact]);
    if (relative & 2)
        w->flags_lo |= flags_lo::FromBehind;  // w was facing away
    if (relative & 8)
        g_wrestlers[contact].flags_lo |= flags_lo::FromBehind;  // o was facing away
    if (g_wrestlers[contact].flags_lo & flags_lo::Running) {  // o runs too (64-bit test, high mask 0)
        if (w->flags_lo & flags_lo::OnApron) {  // both go down
            wrestler_set_state(w, state::KnockedDown);  // 0x24
            w->hit_flags = (hit_flags::OffApron | hit_flags::NoDamage);
            wrestler_set_state(&g_wrestlers[contact], state::KnockedDown);  // 0x24
            g_wrestlers[contact].hit_flags = (hit_flags::OffApron | hit_flags::NoDamage);
        } else {
            wrestler_set_state(w, state::RunnerBump);  // 0x05
            wrestler_set_state(&g_wrestlers[contact], state::RunnerBump);  // 0x05
        }
        return 1;
    }
    // o blocking (0x39 / 0x3A, read with lh), not hit from behind (flags_lo 0x800000).
    if ((g_wrestlers[contact].state == state::Blocking || g_wrestlers[contact].state == state::BlockHit) &&
        !(g_wrestlers[contact].flags_lo & flags_lo::FromBehind)) {
        wrestler_set_state(w, state::RunnerBump);  // 0x05
        wrestler_set_state(&g_wrestlers[contact], state::BlockHit);  // 0x3A
        g_wrestlers[contact].state_step = 2;
        return 1;
    }
    // whipped into the corner (0x13)
    if ((w->run_flags & run_flags::Whipped) && g_wrestlers[contact].state == state::SlumpedInCorner) {
        wrestler_set_state(w, state::RunnerBump);  // 0x05
        wrestler_set_state(&g_wrestlers[contact], state::KnockedDown);  // 0x24: out of the corner
        g_wrestlers[contact].hit_flags = hit_flags::CornerKnockdown;
        return 1;
    }
    if ((w->run_flags & run_flags::AfterHop) && contact == w->pair_other)  // after the hop, over the one it is paired with
        return 0;
    if (!(w->flags_lo & flags_lo::OnApron))  // 64-bit test, high mask 0
        goto stop;
    // 64-bit mask: hi 0x00040004, lo 0
    if (!(g_wrestlers[contact].flags_hi & (flags_hi::Busy | flags_hi::AtCornerPost))) {
        // From the apron into it: both go down.
        wrestler_set_state(w, state::KnockedDown);  // 0x24
        w->hit_flags = (hit_flags::ApronFall | hit_flags::NoDamage);
        wrestler_set_state_free(&g_wrestlers[contact], state::KnockedDown);  // 0x24
        g_wrestlers[contact].hit_flags = (hit_flags::OffApron | hit_flags::NoDamage);
        return 1;
    }
    if (running != 0)
        goto stop;
    w->flags_lo |= flags_lo::MoveReversal;  // the step-local stop request (64-bit or: hi 0, lo 0x80000)
    w->step_vec.x = 0.0f;
    w->step_vec.z = 0.0f;
    return 0;

stop:
    wrestler_set_state_now(w, state::Running);  // 0x03
    w->state_step = 3;  // the stop
    return 1;
}

// N64 0x800B9058: the whipped runner's corner reversal try (returns 0).
// - When in the ring, whipped, heading for a corner and not tried yet, with A / B / L / R pressed
//   75.27-175.27 from the corner point: chance_roll kind 3 decides (A: run_flags 0x800, B / L / R: 0x400).
// - 0x200 marks the try either way.
// Revenge: whip_run_inputs (0x800B5F24). What differs:
// - no noncombatant test (Revenge flags_lo 0x9); the finisher-mode test is SPECIAL (flags_lo 0x1000);
// - the test is run_flags 0x8 set, 0x40 and 0x200 clear (Revenge 0x888 == 0x8);
// - the bits are 0x800 (A) / 0x400 and the try bit 0x200 is set in a separate read-modify-write after
//   them.
// Tests, in order:
// - Needs LOC_RING (flags_lo 0x4); the distance from point_120 to the corner point by dir (f32 x / z
//   pairs at 0x800E6FF0) is taken before the other tests.
// - Needs run_flags 0x20 (whipped); SPECIAL, or an opponent not SPECIAL; run_flags 0x8, not 0x40 / 0x200.
s32 whip_run_inputs(Wrestler *w, Wrestler *o, u16 pressed) {
    if (!(w->flags_lo & flags_lo::InRing))  // 64-bit test, high mask 0
        return 0;
    Vec3 corner;  // sp+28
    corner.x = mem_f32(A_RING_CORNERS + 8 * w->dir);  // 230.0 for dir 0
    // ? sp+32 (y) is never written; vec_xz_dist_angle reads x and z.
    corner.y = 0.0f;
    corner.z = mem_f32(A_RING_CORNERS_Z + 8 * w->dir);
    f32 dist = vec_xz_dist_angle(&w->point_120, &corner, nullptr);
    if (!(w->run_flags & run_flags::Whipped))
        return 0;
    if (!(w->flags_lo & flags_lo::Special) && (o->flags_lo & flags_lo::Special))  // 64-bit tests, high mask 0
        return 0;
    if (!(w->run_flags & run_flags::ToCorner))
        return 0;
    if (w->run_flags & run_flags::AfterHop)
        return 0;
    if (w->run_flags & run_flags::CornerReversalTried)
        return 0;
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))  // 0xC030
        return 0;
    if (!(75.26911943162372 <= (f64)dist))  // f64 at 0x800E85E0
        return 0;
    if (!((f64)dist <= 175.26911943162372))  // f64 at 0x800E85E8
        return 0;
    if (chance_roll(w, nullptr, 3)) {
        if (pressed & btn::A)
            w->run_flags |= run_flags::CornerStrikeReversal;  // A: the corner rebound strike (0x15) on arrival
        else
            w->run_flags |= run_flags::CornerTurnReversal;  // B / L / R: the turn in the corner (0x14) on arrival
    }
    w->run_flags |= run_flags::CornerReversalTried;
    return 0;
}

// N64 0x800BB2A8: recovering on the apron: clears the rerun bit, takes ring_zone from point_120, moves
// x / z to point_120, faces the zone's quadrant angle and snaps x or z to the apron line (+-265) of
// that side.
// Revenge: apron_settle_on_side (0x800E08C8). The rerun bit is flags_lo 0x1000000; the facing table is
// A_SIDE_IN_ANGLES (0x800E7040). Otherwise no difference found.
void apron_settle_on_side(Wrestler *w) {
    w->flags_lo &= ~(u32)flags_lo::RunAgain;  // 64-bit and: hi & -1 is a no-op
    w->ring_zone = ring_zone_of(&w->point_120);
    w->pos.x = w->point_120.x;
    w->pos.z = w->point_120.z;
    // The zone is not checked.
    w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * w->ring_zone);
    switch (w->ring_zone) {
    case ring_side::Far: w->pos.z = 265.0f; break;
    case ring_side::Right: w->pos.x = 265.0f; break;
    case ring_side::Near: w->pos.z = -265.0f; break;
    case ring_side::Left: w->pos.x = -265.0f; break;
    default: break;
    }
}

// N64 0x800C14FC: the body of state 0x54 (out through the ropes).
// - From the ring onto the apron (3021, or 3024 with header traits 0x1400 and health_eff >= 128), then
//   on down to the floor while C-up is held (not with match rule 0x04, ring-out count off) or with
//   flags_lo 0x100 (? eliminated).
// - From the apron straight down to the floor (3345).
// - Every case ends in state 0x27 at the animation's end.
// Revenge: state_60_drop_down_body (0x800C0E44). What differs:
// - the location bits are only ORed in (0x8 onto the apron, 0x10 on the floor; the old bit is not
//   cleared);
// - no scratch_flags, weapon release, may_leave_ring or illegal_check: the first animation is
//   anim_pick(1, A_OPP_DISTANCE);
// - the apron stance is chosen by traits 0x1400 and health_eff;
// - the steps through use wrestler_push_apart (mask by dir's axis, mode 2) and keep_in_bounds_self
//   (2.0, joints 0xFFFFE) instead of ropes_step_through;
// - the end is anim_end_apply and state 0x27 instead of wrestler_to_recover; six steps instead of four.
// Steps:
// - Step 0: on the apron (flags_lo 0x8): flags_lo |= 0x10, 3345, step 5. Else flags_lo |= 0x8, the
//   base animation (kind 1), pair_scripted_place, step 1, falling into it.
// - Step 1: flags_hi |= 0x4; at the slide's end (pair_slide_step) 3024 / 3021, step 2.
// - Step 2: the push and bounds; at the animation's end: down (anim + 2, step 3) or stay (anim + 1,
//   step 4).
// - Steps 3 / 4 / 5: the push (and bounds, steps 3 / 4; step 3 sets flags_lo 0x10); at the end
//   anim_end_apply, state 0x27.
void state_54_drop_down_body() {
    // Read from g_cur_wrestler2 (0x800F1670) throughout; the host keeps one pointer.
    Wrestler *w = g_cur_wrestler;
    switch ((u16)w->state_step) {  // lhu, jump table 0x800E88E0
    case 0:
        if (w->flags_lo & flags_lo::OnApron) {  // 64-bit test, high mask 0: down to the floor
            w->flags_lo |= flags_lo::OnFloor;  // 64-bit or: hi 0
            wrestler_set_anim(w, 3345, 2);
            w->state_step = 5;
            return;
        }
        w->flags_lo |= flags_lo::OnApron;  // 64-bit or: hi 0
        wrestler_set_anim(w, anim_pick(w, 1, mem_f32(A_OPP_DISTANCE)), 2);
        pair_scripted_place(w, nullptr);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        w->flags_hi |= flags_hi::Busy;  // 64-bit or: hi 0x4, lo 0
        if (!pair_slide_step(w, nullptr))
            return;
        // Header traits (+0x1C of the move-set header at attrs).
        s16 anim;
        if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x1400) && wrestler_health_eff(w) >= 128)
            anim = 3024;
        else
            anim = 3021;
        wrestler_set_anim(w, anim, 2);
        w->state_step++;
        return;
    }
    case 2: {
        u16 mask = (w->dir & 1) ? 3072 : 768;  // 0xC00 / 0x300 by the side's axis
        wrestler_push_apart(w, mask, -1, 2);
        keep_in_bounds_self(w, 2.0f, mask, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        s16 anim_step;
        // Out of the fall, or C-up held without match rule InRingOnly (ring-out count off).
        if ((w->flags_lo & flags_lo::Out) ||
            ((g_cur_buttons & btn::CUp) && !(mem_u16(A_MATCH_RULES) & match_rules::InRingOnly))) {
            anim_step = 2;  // on down to the floor
            w->state_step++;  // step 3
        } else {
            anim_step = 1;  // stays on the apron
            w->state_step = 4;
        }
        wrestler_set_anim(w, (s16)(w->anim_id + anim_step), 0);
        return;
    }
    case 3: {
        w->flags_lo |= flags_lo::OnFloor;  // 64-bit or: hi 0
        u16 mask = (w->dir & 1) ? 3072 : 768;
        wrestler_push_apart(w, mask, -1, 2);
        keep_in_bounds_self(w, 2.0f, mask, 0xFFFFE);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    }
    case 4: {
        u16 mask = (w->dir & 1) ? 3072 : 768;
        wrestler_push_apart(w, mask, -1, 2);
        keep_in_bounds_self(w, 2.0f, mask, 0xFFFFE);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    }
    case 5: {
        u16 mask = (w->dir & 1) ? 3072 : 768;
        wrestler_push_apart(w, mask, -1, 2);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x800A37F8: where a line from `from` at `angle` meets the rope square (x / z +-230): writes that
// point's x and z to `out` and returns its ring zone (ring_zone_of(out)).
// Revenge: side_point (0x800D746C). No difference found (same cases, constants, f64 range test and order
// of the float operations; the radians come from angle_to_float).
s16 side_point(const Vec3 *from, s32 angle, Vec3 *out) {
    switch (angle) {
    case -2048:
    case 2048:
        out->x = from->x;
        out->z = -230.0f;
        break;
    case -1024:
        out->x = -230.0f;
        out->z = from->z;
        break;
    case 0:
        out->x = from->x;
        out->z = 230.0f;
        break;
    case 1024:
        out->x = 230.0f;
        out->z = from->z;
        break;
    default: {
        f32 z_rope = (angle >= -1023 && angle < 1024) ? 230.0f : -230.0f;  // sp+68
        f32 dist = absf(z_rope - from->z);                                   // sp+64
        f32 along = absf(dist / cosf_n64(angle_to_float(angle)));          // sp+60
        along = sinf_n64(angle_to_float(angle)) * along + from->x;
        // f64 constants -230.0 (0x800E7F80) and 230.0 (0x800E7F88)
        if (-230.0 <= (f64)along && (f64)along <= 230.0) {
            out->x = along;
            out->z = z_rope;
        } else {
            f32 x_rope = (angle < 0) ? -230.0f : 230.0f;  // sp+68
            dist = absf(x_rope - from->x);
            along = absf(dist / sinf_n64(angle_to_float(angle)));
            out->z = cosf_n64(angle_to_float(angle)) * along + from->z;
            out->x = x_rope;
        }
        break;
    }
    }
    return ring_zone_of(out);
}

// N64 0x800A888C: state 0x03, the run (C-down via input_run; with no direction toward the opponent).
// Revenge: state_03_running (0x8009E624). What differs:
// - every frame only flags_lo |= 0x4000 (running); no tag_reach_flags_update;
// - step 0: run_start returns 1 when the run cannot start (Revenge: 1 = runs), then state 0x01 with no
//   apron animation; no rope-rebound start (run_flags 0x4000); the start-up animation is 3352 / 3353 on the
//   apron (by flags_hi 0x20, counter-clockwise; mode 0) or 2925 (mode 1), not anim_pick;
// - step 1: no exit check (run_exit_check / state 0x86); the apron run loop is 3350 / 3351 (mode 0);
// - step 2: stand_flags_update (Revenge's stand_flags_update) moves on to the stop; the loop is 3350 /
//   3351 on the apron (mode 0), else 2924 (mode 1); no exit check; run_inputs takes g_input_far and its
//   result is not used (no weapon release); flags_lo 0x80000 moves on to the stop;
// - step 3 (the stop): wrestler_push_apart(w, 0, -1, 2) instead of the slide; on the apron 3354 / 3355 (mode 0) and
//   state 0x27 at its end; else 2931 / 2926 by header traits 0x42 (mode 1), no run_attack_input, and at
//   its end anim_end_apply and state 0x27;
// - no L dodge (steps 4-6).
// Steps:
// - Step 0: run_start; blocked: standing (0x01). Else the start-up animation and its turn spread over
//   its frames; on to step 1.
// - Step 1: at the animation's end facing the run heading and, on the apron, the run loop and its first
//   step, else the rerun bit; step 2. Before that: the turn (in the ring / on the floor), run_step.
// - Step 2: running; run_step, run_inputs.
// - Step 3: the stop; state 0x27 at its end.
void state_03_running() {
    g_cur_wrestler->flags_lo |= flags_lo::Running;  // 64-bit or: hi 0, lo 0x4000
    // The run heading of this slot: s32 per slot at 0x800F16A0 (Revenge's 0x800EB3E0 run direction).
    switch (g_cur_wrestler->state_step) {
    case 0: {
        u32 heading_at = 0x800F16A0u + 4u * (u32)(s32)g_cur_slot;
        // run_start takes a host pointer here; the original passes the RDRAM slot itself, so copy
        // through a host temporary.
        s32 heading = mem_s32(heading_at);
        s32 blocked = run_start(g_cur_wrestler, g_cur_buttons, &heading);
        mem_w32(heading_at, (u32)heading);
        if (blocked) {
            wrestler_set_state(g_cur_wrestler, state::Standing);  // 0x01
            return;
        }
        if (g_cur_wrestler->flags_lo & flags_lo::OnApron) {  // 64-bit test, high mask 0
            // Running counter-clockwise (64-bit test, low mask 0).
            s16 anim = (g_cur_wrestler->flags_hi & flags_hi::CounterClockwise) ? 3352 : 3353;  // sp+62
            wrestler_set_anim(g_cur_wrestler, anim, 0);
        } else {
            wrestler_set_anim(g_cur_wrestler, 2925, 1);
        }
        s32 turn = angle_diff(mem_s32(0x800F16A0u + 4u * (u32)(s32)g_cur_slot), g_cur_wrestler->facing);
        Wrestler *w = g_cur_wrestler;
        // The div traps (break) on a zero divisor and on 0x80000000 / -1; angle_diff is a small angle,
        // so only the first can happen. The decomp cannot trap.
        if (w->anim_frames_left == 0)
            WT_UNDECOMPILED("state_03_running: a start-up animation of no frames (division by zero)");
        w->turn_step = WT_DIV(turn, w->anim_frames_left);
        g_cur_wrestler->state_step++;
    }
        [[fallthrough]];  // into the start-up
    case 1:
        if (g_cur_wrestler->anim_frames_left <= 0) {
            g_cur_wrestler->facing = mem_s32(0x800F16A0u + 4u * (u32)(s32)g_cur_slot);
            if (g_cur_wrestler->flags_lo & flags_lo::OnApron) {
                s16 anim = (g_cur_wrestler->flags_hi & flags_hi::CounterClockwise) ? 3350 : 3351;
                wrestler_set_anim(g_cur_wrestler, anim, 0);
                wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
                keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
            } else {
                g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the state this frame (64-bit or)
            }
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_wrestler->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))  // 64-bit test
            g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
        run_step(g_cur_wrestler, g_cur_buttons, 0);  // result unused
        return;
    case 2:
        if (stand_flags_update(g_cur_wrestler)) {
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_wrestler->flags_lo & flags_lo::OnApron) {
            s16 anim = (g_cur_wrestler->flags_hi & flags_hi::CounterClockwise) ? 3350 : 3351;
            wrestler_set_anim(g_cur_wrestler, anim, 0);
        } else {
            wrestler_set_anim(g_cur_wrestler, 2924, 1);
        }
        if (g_cur_wrestler->run_flags & run_flags::ToCorner) {  // running at a corner: keep aiming at it
            g_cur_wrestler->facing = aim_at_corner(g_cur_wrestler, g_cur_wrestler->dir);
            f32 speed = walk_speed(g_cur_wrestler, nullptr, 2);
            vec_from_angle(g_cur_wrestler->facing, speed, &g_cur_wrestler->step_vec);
        }
        if (run_step(g_cur_wrestler, g_cur_buttons, 1))
            return;
        run_inputs(g_cur_wrestler, g_cur_opponent, g_cur_buttons, g_cur_pressed, g_cur_far);
        if (g_cur_wrestler->flags_lo & flags_lo::MoveReversal)  // the stop request (cleared by run_start)
            g_cur_wrestler->state_step++;
        return;
    case 3:
        wrestler_push_apart(g_cur_wrestler, 0, -1, 2);  // result unused
        keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
        if (g_cur_wrestler->flags_lo & flags_lo::OnApron) {
            s16 anim = (g_cur_wrestler->flags_hi & flags_hi::CounterClockwise) ? 3354 : 3355;
            wrestler_set_anim(g_cur_wrestler, anim, 0);
            if (g_cur_wrestler->anim_frames_left <= 0)
                wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        } else {
            // The header's traits (attrs -> +0x1C): 0x42 picks 2931.
            s16 anim = (mem_u32(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, traits)) & 0x42) ? 2931 : 2926;
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            if (g_cur_wrestler->anim_frames_left <= 0) {
                anim_end_apply(g_cur_wrestler);
                wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
            }
        }
        return;
    default:
        return;
    }
}

// N64 0x800A9580: state 0x05, the bump of two runners (set on both by run_collide), or a runner into a
// blocking or cornered opponent: one animation, pushed apart and kept in bounds, then standing.
// Revenge: state_05_runner_bump (0x8009F468). What differs:
// - wrestler_push_apart(w, 0, -1, 2) and keep_in_bounds_self(2.0, 0, joints 2) in steps 0 / 1 only (Revenge slides
//   at 4.0 every frame, joints 0xFFFFE);
// - on the apron the facing comes from A_SIDE_IN_ANGLES by ring_zone, animation 3380;
// - flags_lo 0x800000: 3295; else 3295 / 3294 by header trait 0x40; no chance_check / hit reaction
//   (no step 2);
// - step 1 ends in standing with wrestler_set_state_now as in Revenge.
// - Step 0: the animation (mode 1), on to step 1.
// - Step 1: wrestler_push_apart, keep_in_bounds_self; at the animation's end standing (0x01).
void state_05_runner_bump() {
    switch (g_cur_wrestler->state_step) {
    case 0: {
        s16 anim;  // sp+38
        if (g_cur_wrestler->flags_lo & flags_lo::OnApron) {  // 64-bit test, high mask 0
            // The original does not check ring_zone (an RDRAM table, s32[4]).
            g_cur_wrestler->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)g_cur_wrestler->ring_zone);
            anim = 3380;
        } else if (g_cur_wrestler->flags_lo & flags_lo::FromBehind) {  // 64-bit test
            anim = 3295;
        } else if (mem_u32(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, traits)) & 0x40) {  // header trait 0x40
            anim = 3295;
        } else {
            anim = 3294;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        g_cur_wrestler->state_step++;
    }
        [[fallthrough]];
    case 1:
        wrestler_push_apart(g_cur_wrestler, 0, -1, 2);  // result unused
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
        if (g_cur_wrestler->anim_frames_left <= 0)
            wrestler_set_state_now(g_cur_wrestler, state::Standing);  // 0x01
        return;
    default:
        return;
    }
}

// N64 0x800A9A58: states 0x10 and 0x11, a runner into the ring's side or the barrier (3011, mode 3), turning
// toward the side's angle over 7 frames.
// - The press: unless run_flags 0x40, or the opponent has flags_lo 0x1000 and the wrestler does not, one press
//   of A / B / L / R (0xC030) rolls chance_roll kind 3.
// - Rolled true: 3010 and the hit of generic move 16 (stays up, state 0x27).
// - Else: 3009 and the hit of generic move 15 with a time down of escape_time kind 4.
// - Step 0: 3011 (mode 3), dir, turn_step, count_timer 0, on to step 1.
// - Step 1: the turn, the press; at the animation's end 3010 (step 3) or 3009 (step 2), mode 3.
// - Step 2: at the animation's end the hit and the time down.
// - Step 3: at the animation's end the hit and state 0x27.
// Revenge: state_11_run_into_wall (0x8009F8D0). What differs:
// - step 0 sets dir = ring_zone_of(&point_120); the angle is 0x800E7030[dir] for state 0x10, else
//   A_SIDE_IN_ANGLES[dir] (Revenge: 0x800E3CA0 by dir & 3 for both);
// - the turn is split over 7 frames (/7, while count_timer is under 7; Revenge /5, under 6), and
//   count_timer is counted after the turn (Revenge before);
// - the end animations are 3010 / 3009 for both states; no move_stat_count / move_use_count;
// - the press bits are state_flags (+0x350) 0x1 / 0x2 (Revenge's scratch_flags);
// - steps 2 / 3: wrestler_set_generic_move(w, 15 / 16) and apply_damage(w, o, w) (Revenge's
//   wrestler_set_generic_move and apply_damage); step 2 sets count_timer to escape_time(w, 0, 4),
//   mash_count, anim_end_apply and wrestler_settle_pose; step 3 anim_end_apply
//   and state 0x27.
void state_10_run_into_wall() {
    switch (g_cur_wrestler->state_step) {
    case 0: {
        wrestler_set_anim(g_cur_wrestler, 3011, 3);
        g_cur_wrestler->dir = ring_zone_of(&g_cur_wrestler->point_120);
        s32 wall_angle;  // sp+40; the original does not check dir (RDRAM tables, s32[4])
        if (g_cur_wrestler->state == state::RunIntoWall)  // 0x10
            wall_angle = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir);  // the side's angle
        else
            wall_angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir);
        s32 turn = angle_diff(wall_angle, g_cur_wrestler->facing);
        g_cur_wrestler->turn_step = turn / 7;
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step++;
    }
        [[fallthrough]];
    case 1: {
        if (g_cur_wrestler->count_timer < 7)
            g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
        g_cur_wrestler->count_timer++;
        // flags_hi & 0 is tested too (64-bit tests); it is always 0.
        if (!(g_cur_wrestler->run_flags & run_flags::AfterHop) &&
            ((g_cur_wrestler->flags_lo & flags_lo::Special) || !(g_cur_opponent->flags_lo & flags_lo::Special))) {
            if (!(g_cur_wrestler->state_flags & 0x1) && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R))) {
                g_cur_wrestler->state_flags |= 0x1;  // pressed once
                if (chance_roll(g_cur_wrestler, nullptr, 3))
                    g_cur_wrestler->state_flags |= 0x2;  // stays up
            }
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        s16 anim;  // sp+46
        if (g_cur_wrestler->state_flags & 0x2) {
            anim = 3010;
            g_cur_wrestler->state_step = 3;
        } else {
            anim = 3009;
            g_cur_wrestler->state_step++;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        return;
    }
    case 2:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 15);
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);  // result unused
        g_cur_wrestler->count_timer = escape_time(g_cur_wrestler, nullptr, 4);
        mash_count(g_cur_wrestler, 0, 0);
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    case 3:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 16);
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);  // result unused
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800B0300: state 0x74: calls its body, state_74_intro_pose_body (0x800E5AB0), which reads the wrestler from
// g_cur_wrestler2 itself (the intro pose: Start or A / B on any pad skips it).
// No Revenge counterpart: Revenge has no intro state.
void state_74_intro_pose() {
    state_74_intro_pose_body();
}

// N64 0x800B87DC: the buttons while running (no result).
// Revenge: run_inputs (0x800B5730). Takes (w, o, held, pressed, far) and returns nothing. What differs:
// - the rules test is g_match_rules (u16) bit 0x04;
// - from the apron, A and header trait 0x20000: state 0x5A;
// - from the ring at an opponent on the floor, header traits 0x300, the opponent within 512 of the facing
//   (vec_xz_dist_angle): with far and header trait 0x8000000, the facing within 170 of one of the four
//   side angles (0x800E7030), or else with A: the dive (0x57) when the rope point ahead is within reach
//   (390 with header trait 0x200, else 180) and at most 12 short; returns either way;
// - both-in-the-ring is not tested for the flying move (0x5C): the wrestler in the ring, header trait 0x80000,
//   run_flags 0x1 without 0x8, A pressed and run_corner_stop(w, 0): state 0x5C by wrestler_set_state;
// - no run_attack_input, no 0x44 / L dodge / weapon cases; in the ring or on the floor: B at an opponent
//   with flags_lo 0x10000 within 180 (A_OPP_DISTANCE) and 512 of the angle at 0x800F072C: 0x4F; B: 0x07;
//   L or R: 0x06;
// - a d-pad press: step 3.
void run_inputs(Wrestler *w, Wrestler *o, u16 held, u16 pressed, s8 far) {
    if (w->run_flags & run_flags::Whipped) {
        whip_run_inputs(w, o, pressed);  // result unused
        return;
    }
    if (!(mem_u16(A_MATCH_RULES) & match_rules::InRingOnly)) {  // rule 0x04 off: leaving the ring is allowed
        // From the apron with A and header trait 0x20000 (attrs -> +0x1C).
        if ((w->flags_lo & flags_lo::OnApron) && (held & btn::A) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x20000)) {
            wrestler_set_state_now(w, state::ApronDiveMove272);  // 0x5A
            return;
        }
        // From the ring, header traits 0x300, at an opponent on the floor (flags_lo 0x10).
        if ((w->flags_lo & flags_lo::InRing) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x300) && (o->flags_lo & flags_lo::OnFloor)) {
            struct {
                f32 dx;
                f32 distance;
                f32 dz;
                s32 angle;
            } toward;  // sp+52: vec_xz_dist_angle's out record
            vec_xz_dist_angle(&w->point_120, &o->point_120, &toward);  // result unused
            s32 gap = abs_i(angle_diff(w->facing, toward.angle));  // sp+72
            if (gap < 513 && ((held & btn::A) || far)) {
                bool by_side = false;
                if (far && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x8000000)) {
                    s16 i;  // sp+78
                    for (i = 0; i < 4; i++) {
                        // s32 per side at 0x800E7030: the side's angle
                        gap = abs_i(angle_diff(w->facing, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)i)));
                        if (gap < 171)
                            break;
                    }
                    by_side = (i != 4);
                }
                if (by_side || (held & btn::A)) {
                    f32 reach = (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x200) ? 390.0f : 180.0f;  // sp+68
                    // The original writes the rope point over the same sp+52 slot as `toward`; side_point
                    // writes x and z only, so its y is toward.distance (xz_within reads x and z).
                    Vec3 rope_point;
                    rope_point.y = toward.distance;
                    side_point(&w->point_120, w->facing, &rope_point);  // result unused
                    struct {
                        f32 dx;
                        f32 distance;
                        f32 dz;
                        s32 angle;
                    } ahead;  // sp+36: xz_within's out record
                    if (xz_within(&w->point_120, &rope_point, reach, &ahead)) {
                        // f64 12.0
                        if ((f64)(reach - ahead.distance) <= 12.0)
                            wrestler_set_state_now(w, state::RunningMoveOffTheSide);  // 0x57
                    }
                    return;
                }
            }
        }
    }
    // In the ring, header trait 0x80000, running at a side (run_flags 0x1 without 0x8), A pressed.
    if ((w->flags_lo & flags_lo::InRing) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x80000) && (w->run_flags & run_flags::Directed) &&
        !(w->run_flags & run_flags::ToCorner) && (pressed & btn::A)) {
        if (run_corner_stop(w, 0)) {
            wrestler_set_state(w, state::RunningFlyingMove);  // 0x5C
            return;
        }
    }
    if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) {
        if (held & btn::B) {
            // A lying opponent within 180 (f64 at 0x800E85A0) and 512 of the
            // angle at 0x800F072C (s32, ? toward the opponent; Revenge's A_FACING_TO_OPPONENT).
            if ((o->flags_lo & flags_lo::Down) &&(f64)mem_f32(A_OPP_DISTANCE) < 180.0 &&
                abs_i(angle_diff(mem_s32(A_FACING_TO_OPPONENT), w->facing)) < 512) {
                wrestler_set_state_now(w, state::RunningGroundAttack);  // 0x4F
                return;
            }
        }
        if (held & btn::B) {
            wrestler_set_state_now(w, state::RunningShoulderBlock);  // 0x07
            return;
        }
        if (held & (btn::L | btn::R)) {
            wrestler_set_state_now(w, state::RunningRButtonMove);  // 0x06
            return;
        }
    }
    if (pressed & btn::DPad)  // a d-pad press: the stop
        w->state_step = 3;
}

// N64 0x800B926C: run_step (buttons 0, running 1) and, when it did not change the state,
// run_corner_stop(w, 1). 1 only when run_corner_stop is true: a state changed by run_step returns 0.
// Revenge: corner_run_step (0x800B60C8). Takes w alone (run_step takes no opponent here); the corner stop
// is run_corner_stop (Revenge's run_corner_stop).
s32 corner_run_step(Wrestler *w) {
    if (run_step(w, 0, 1))
        return 0;
    if (run_corner_stop(w, 1))
        return 1;
    return 0;
}

// N64 0x800A1C98: this frame's animation side effects: end_pose from the animation player's pose class
// (+0x35F), the facing turned by the player's yaw delta (+0x358, s32), then the location change
// (anim_end_height).
// Revenge: anim_end_apply (0x800D4AD0). No difference found.
void anim_end_apply(Wrestler *w) {
    w->end_pose = w->anim_player[7];  // +0x35F: AnimPlayer.pose_class
    // lw of anim_player +0..3 (AnimPlayer.yaw_delta; a byte array kept in N64 order): big-endian word.
    u32 yaw_delta = (u32)w->anim_player[0] << 24 | (u32)w->anim_player[1] << 16 |
                    (u32)w->anim_player[2] << 8 | w->anim_player[3];
    w->facing = angle_add(w->facing, (s32)yaw_delta);
    anim_end_height(w);
}

// N64 0x800A1D00: applies the location the animation player asks for (+0x35E, AnimPlayer.location): clears
// flags_lo 0x1C and sets one of its bits with the matching height (pos.y). (flags_hi is read, ANDed with -1 and
// written back unchanged each time: the flags are handled as one 64-bit word.)
// Revenge: anim_end_height (0x800D4B10). Other masks (0x1C / 0x04 / 0x10 / 0x08 here); case 2 writes the flags
// before pos.y (Revenge writes pos.y first; no effect on the result).
// - 1: flags_lo 0x04 (in the ring), pos.y 90.
// - 2: flags_lo 0x10 (on the floor), pos.y 0.
// - 3: flags_lo 0x08 (on the apron?), pos.y 90.
// - Anything else: nothing.
void anim_end_height(Wrestler *w) {
    switch (w->anim_player[6]) {  // +0x35E, lbu
    case 1:
        w->flags_lo &= ~(u32)flags_lo::AnyPlace;  // -29: the location bits
        w->flags_lo |= flags_lo::InRing;
        w->pos.y = 90.0f;
        break;
    case 2:
        w->flags_lo &= ~(u32)flags_lo::AnyPlace;
        w->flags_lo |= flags_lo::OnFloor;
        w->pos.y = 0.0f;
        break;
    case 3:
        w->flags_lo &= ~(u32)flags_lo::AnyPlace;
        w->flags_lo |= flags_lo::OnApron;
        w->pos.y = 90.0f;
        break;
    default:
        break;
    }
}

// N64 0x800A5C08: the side (0..3) a d-pad direction points to.
// Revenge: dpad_to_side_any (0x800A76FC). No difference found.
// - A diagonal (dpad_diagonal_quadrant != -1) maps 0x900 / 0x500 / 0x600 / 0xA00 to 0 / 1 / 2 / 3, and moves
//   on to the next side ((side + 1) & 3) when angle_diff(that side's angle, w's facing) is below -512 or above
//   1536.
// - A straight direction maps 0x800 / 0x100 / 0x400 / 0x200 to 0 / 1 / 2 / 3.
s16 dpad_to_side_any(Wrestler *w, u16 dpad) {
    // ? sp+30 is not set before use: when dpad matches none of the listed values (another button held too)
    // the original reads and returns an uninitialised stack slot. The decomp starts at 0.
    s16 side = 0;
    if (dpad_diagonal_quadrant(dpad) != -1) {
        if (dpad == (btn::DUp | btn::DRight))
            side = 0;
        if (dpad == (btn::DDown | btn::DRight))
            side = 1;
        if (dpad == (btn::DDown | btn::DLeft))
            side = 2;
        if (dpad == (btn::DUp | btn::DLeft))
            side = 3;
        // 0x800E7030: s32[4], the four sides' facing angles
        s32 diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4 * (s32)side), w->facing);
        if (diff < -512 || diff >= 1537)
            side = (s16)((side + 1) & 3);
    } else {
        if (dpad == btn::DUp)
            side = 0;
        if (dpad == btn::DRight)
            side = 1;
        if (dpad == btn::DDown)
            side = 2;
        if (dpad == btn::DLeft)
            side = 3;
    }
    return side;
}

// N64 0x800A9ED0: state 0x12: running on the floor into a ring post. Plays animation 3314 (mode 3); at its end
// the generic move 10 is set, its hit lands on the wrestler with the opponent as attacker, the last frame is
// applied, the wrestler goes neutral by pose and the move's aftermath is checked with the opponent as attacker.
// Revenge: state_13_run_knockout_fall (0x8009FC0C). Animation 3314 (4199 there); no move statistics are counted
// for the opponent (Revenge's move_stat_count(opponent, 82) and move_use_count(opponent)).
void state_12_run_knockout_fall() {
    wrestler_set_anim(g_cur_wrestler, 3314, 3);
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    wrestler_set_generic_move(g_cur_wrestler, 10);  // generic move 10
    apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);  // result unused
    anim_end_apply(g_cur_wrestler);
    wrestler_settle_pose(g_cur_wrestler);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);  // result unused
}

// N64 0x800AECB8: handler of state 0x54 (through the ropes, C-up): only calls its body,
// state_54_drop_down_body (0x800C14FC).
// Revenge: state_60_drop_down (0x800A4E68). No difference found.
void state_54_drop_down() {
    state_54_drop_down_body();
}

// N64 0x800AED30: handler of state 0x57 (running dive to the outside): only calls its body,
// state_57_running_move_off_the_side_body (0x800BF81C).
// Revenge: state_63_running_move_off_the_side (0x800A4EBC). No difference found.
void state_57_running_move_off_the_side() {
    state_57_running_move_off_the_side_body();
}

// N64 0x800AED58: handler of state 0x58 (rope move from inside the ring): only calls its body,
// state_58_rope_taunt_body (0x800BEB8C).
// Revenge: state_64_rope_taunt (0x800A4ED8). No difference found.
void state_58_rope_taunt() {
    state_58_rope_taunt_body();
}

// N64 0x800AED80: handler of state 0x59 (a dive from the apron to the floor, move slot 176): only calls its
// body, state_59_apron_dive_move271_body (0x800BEFE0).
// Revenge: state_67_apron_dive_move271 (0x800A4F10). No difference found.
void state_59_apron_dive_move271() {
    state_59_apron_dive_move271_body();
}

// N64 0x800AEDA8: handler of state 0x5A (an apron move with slot 177, for wrestlers with header trait
// 0x20000): only calls its body, state_5A_apron_dive_move272_body (0x800BF268).
// Revenge: state_68_apron_dive_move272 (0x800A4F2C). No difference found.
void state_5A_apron_dive_move272() {
    state_5A_apron_dive_move272_body();
}

// N64 0x800AEDD0: state 0x5B, the slingshot from the apron: the whole state is state_5B_apron_to_ring_move_body.
// Revenge: state_69_apron_to_ring_move (0x800A4F48).
void state_5B_apron_to_ring_move() {
    state_5B_apron_to_ring_move_body();
}

// N64 0x800AEDF8: handler of state 0x5C (a run at a side ending in move slot 180, for wrestlers with header
// trait 0x80000): only calls its body, state_5C_running_flying_move_body (0x800BF43C).
// Revenge: state_6A_running_flying_move (0x800A4F64). No difference found.
void state_5C_running_flying_move() {
    state_5C_running_flying_move_body();
}

// N64 0x800AEE70: handler of state 0x63, rolling out of the ring: a 60-frame wait in one animation, then
// the roll animation, then a slide along the ring side's vector until out of bounds, then state 0x54.
// flags_hi 4 is set every frame; flags_lo 0x8000 picks the animation variant and is cleared at the roll.
// Revenge: state_71_roll_out_of_ring (0x800A4FB8). Same steps; the animations are World Tour's
// (3183/3182, 3049/3043), the base animation comes from anim_pick(w, 0, A_OPP_DISTANCE), the tables
// are at 0x800E741C / 0x800E742C, the slot's facing at 0x800F06EC, and the end state is 0x54.
// - Step 0: 3183 (flags_lo 0x8000) / 3182, mode 1; count_timer at 60; on into step 1.
// - Step 1: count_timer counts down; when it goes below 0: 3049 (0x8000) / 3043, mode 1, clear 0x8000.
// - Step 2: once the animation is over: anim_pick(0, A_OPP_DISTANCE), mode 1; the ring zone into dir;
//   step_vec x / z from the f32 pair table 0x800E742C by zone; the slot's facing (0x800F06EC + 16 * slot)
//   from the s32 table 0x800E741C by zone; flags_lo 0x1000000.
// - Step 3: turn toward that facing (341 a frame), move by step_vec, and once keep_in_bounds_self(1.0, 0, 2)
//   reports out, state 0x54.
void state_63_roll_out_of_ring() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;  // set every frame
    w->flags_lo |= 0;
    switch (w->state_step) {
    case 0: {
        // flags_lo FaceDown: the variant bit
        if (w->flags_lo & flags_lo::FaceDown)
            wrestler_set_anim(w, 3183, 1);
        else
            wrestler_set_anim(w, 3182, 1);
        w->count_timer = 60;
        w->state_step = (s16)(w->state_step + 1);
    }
        // fall through
    case 1:
        w->count_timer = (s16)(w->count_timer - 1);
        if (w->count_timer >= 0)
            return;
        if (w->flags_lo & flags_lo::FaceDown)
            wrestler_set_anim(w, 3049, 1);
        else
            wrestler_set_anim(w, 3043, 1);
        w->flags_hi &= 0xFFFFFFFFu;
        w->flags_lo &= ~(u32)flags_lo::FaceDown;  // clear the variant bit
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        s16 anim = anim_pick(w, 0, mem_f32(A_OPP_DISTANCE));  // a2: A_OPP_DISTANCE's word (f32 in an integer register)
        wrestler_set_anim(w, anim, 1);
        w->dir = ring_zone_of(&w->pos);
        // 0x800E742C: f32 pairs (x, z) by ring zone, the roll's slide vector
        w->step_vec.x = mem_f32(0x800E742Cu + 8u * (u32)(s32)w->dir);
        w->step_vec.z = mem_f32(0x800E7430u + 8u * (u32)(s32)w->dir);
        // 0x800E741C: s32 by ring zone, the facing to roll out at; into the slot's 16-byte record word at
        // 0x800F06EC (Revenge's A_SLOT_PLACE_FACING)
        mem_w32(A_SLOT_PLACE_FACING + 16u * (u32)(s32)g_cur_slot, mem_u32(0x800E741Cu + 4u * (u32)(s32)w->dir));
        w->flags_hi |= 0;
        w->flags_lo |= flags_lo::RunAgain;
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 3:
        wrestler_turn_toward(w, mem_s32(A_SLOT_PLACE_FACING + 16u * (u32)(s32)g_cur_slot), 341, 0);
        wrestler_translate(w, &w->step_vec);
        if ((u16)keep_in_bounds_self(w, 1.0f, 0, 2) != 0)
            wrestler_set_state(w, state::DropDown);
        return;
    default:
        return;
    }
}

// N64 0x800B8DD0: running: how far the runner's pelvis (point_120) is out along its facing quadrant (dir 0:
// z, 1: x, 2: -z, 3: -x).
// - `kind` 0: 1 when that is in [130, 180) (near the ropes), else 0.
// - Other kinds: at 180 or more, the wrestler is moved back to 180 on that axis (wrestler_translate) and 1 is
//   returned, else 0.
// Revenge: run_corner_stop (0x800B5DC4).
s32 run_corner_stop(Wrestler *w, s16 kind) {
    f32 distance_out;  // sp+52
    switch (w->dir) {
    case 0: distance_out = w->point_120.z; break;
    case 1: distance_out = w->point_120.x; break;
    case 2: distance_out = -w->point_120.z; break;
    case 3: distance_out = -w->point_120.x; break;
    default:
        distance_out = 0.0f;  // ? the original leaves the local unset for a dir outside 0-3
        break;
    }
    if (kind == 0) {
        // f64 130.0 at 0x800E85A8, 180.0 at 0x800E85B0
        if (130.0 <= (f64)distance_out && (f64)distance_out < 180.0)
            return 1;
        return 0;
    }
    if (!(180.0 <= (f64)distance_out))  // f64 at 0x800E85B8
        return 0;
    Vec3 step;  // sp+36
    step.x = 0.0f;
    step.y = 0.0f;  // the original leaves y (sp+40) unwritten; wrestler_translate reads only x and z
    step.z = 0.0f;
    switch (w->dir) {
    case 0: step.z = (f32)(180.0 - (f64)distance_out); break;  // f64 180.0 at 0x800E85C0
    case 1: step.x = (f32)(180.0 - (f64)distance_out); break;  // 0x800E85C8
    case 2: step.z = (f32)((f64)distance_out - 180.0); break;  // 0x800E85D0
    case 3: step.x = (f32)((f64)distance_out - 180.0); break;  // 0x800E85D8
    default: break;
    }
    wrestler_translate(w, &step);
    return 1;
}

// N64 0x800BF43C: the body of state 0x5C: a run at a side that ends in move slot 180, a dive at the opponent.
// Revenge: state_6A_running_flying_move_body (0x800DD188). corner_run_step takes only w; no frame-bit clear;
// the hit test is special_move_kind(w); the flight is aerial_step; a miss ends in dive_crash; settle is 0x27.
// - Step 0: corner_run_step each frame; once it returns non-zero: move slot 180, its animation (mode 1),
//   move_stat_count, dive_aim toward the opponent (result not used), step 1; done.
// - Step 1: special_move_kind: step 2.
// - Steps 1-2: aerial_step. At the end of the animation the last frame; still in step 1 (missed)
//   dive_crash, else state 0x27.
void state_5C_running_flying_move_body() {
    switch (g_cur_wrestler->state_step) {  // lh, compared with 0, 1, 2
    case 0:
        if (corner_run_step(g_cur_wrestler) != 0) {
            wrestler_start_move(g_cur_wrestler, g_cur_slot, 180);
            s16 anim = move_anim_id(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            move_stat_count(g_cur_wrestler, nullptr, 0);
            dive_aim(g_cur_wrestler, g_cur_opponent);  // result not used (state 0x5A stores it in facing)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        return;
    case 1:
        if (special_move_kind(g_cur_wrestler) != 0)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 2:
        aerial_step(g_cur_wrestler, g_cur_opponent);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_wrestler->state_step == 1)  // missed
            dive_crash(g_cur_wrestler);
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800BF618: the body of state 0x5B: a dive from the apron into the ring with move slot 178, or 179
// when the opponent is lying.
// - Step 0: move slot 179 if the opponent has flags_lo 0x10000 (lying), else 178; its animation (mode 3),
//   move_stat_count, dive_aim toward the opponent (result not used), step 1; done.
// - Step 1: special_move_kind: step 2.
// - Steps 1-2: aerial_step. At the end of the animation the last frame; still in step 1 (missed)
//   dive_crash, else state 0x27.
// (Same shape as state_5A_apron_dive_move272_body, which stores dive_aim's result in facing; this one does not.)
// Revenge: state_69_apron_to_ring_move_body (0x800DD370).
void state_5B_apron_to_ring_move_body() {
    switch (g_cur_wrestler->state_step) {  // lh, compared with 0, 1, 2
    case 0: {
        s16 move;
        // The original tests the 64-bit flags pair against 0x10000 (flags_hi mask 0).
        if (g_cur_opponent->flags_lo & flags_lo::Down)  // opponent lying
            move = 179;
        else
            move = 178;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, nullptr, 0);
        dive_aim(g_cur_wrestler, g_cur_opponent);  // result not used
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        if (special_move_kind(g_cur_wrestler) != 0)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 2:
        aerial_step(g_cur_wrestler, g_cur_opponent);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_wrestler->state_step == 1)  // missed
            dive_crash(g_cur_wrestler);
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800BF81C: body of state 0x57 (state_57_running_move_off_the_side): a running dive over the ropes onto
// the floor (move slot 172 / 173), or slot 174 instead.
// Revenge: state_63_running_move_off_the_side_body (0x800DD6B4). What differs:
// - The move is picked by the facing against the four side angles (0x800E7030, within 170 of one: not 172),
//   then g_input_far and the header trait 0x08000000 (174, else 173), not by run_flags / the input byte /
//   attrs +0x3C; no frame-bit clear.
// - The location switch is flags_lo 0x4 -> 0x10 with no switch back; the hit test is special_move_kind.
// - The knock-off call is wrestlers_knock_off_apron (flags_hi 0x4 skip, hit bits 0x100000).
// - A miss ends in dive_crash, a hit in 0x27 after anim_end_apply; step 4 has no stat counts.
// What it does:
// - Step 0: the first side (0-3) whose angle is within 170 of the facing; none: slot 172. Else with
//   g_input_far and the header trait 0x08000000: slot 174, its animation 0 (mode 1), step 4, done; else 173.
//   Slot 172 / 173: its animation 0 (mode 1), move_stat_count, the next step.
// - Step 1: at the animation's end, its animation 1 (mode 1), the next step.
// - Step 2: from hit_start on, flags_lo 0x4 (ring) -> 0x10 (floor); a hit by special_move_kind goes on to 3.
// - Steps 2 and 3: flags_hi 0x200 set, wrestlers_knock_off_apron; from hit_end on, flags_hi 0x200 cleared and, with
//   the anim location 2, keep_in_bounds_self (4.0, joints 0xFFFFE). At the animation's end,
//   anim_end_apply, then still in step 2 (a miss) dive_crash, else state 0x27.
// - Step 4: at the animation's end, the move's hit on the opponent, anim_end_apply, state 0x27.
void state_57_running_move_off_the_side_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {  // the original's jump table takes steps 0-4 (lhu, unsigned compare)
    case 0: {
        s16 side;
        s16 move;
        for (side = 0; side < 4; side++) {
            // 0x800E7030: s32 angle per side
            s32 gap = abs_i(angle_diff(w->facing, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)side)));
            if (gap < 171)
                break;
        }
        if (side == 4) {
            move = 172;  // facing none of the sides
        } else if (g_cur_far != 0 && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x08000000)) {  // header traits (+0x1C)
            wrestler_start_move(w, g_cur_slot, 174);
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            w->state_step = 4;
            return;
        } else {
            move = 173;
        }
        wrestler_start_move(w, g_cur_slot, move);
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        move_stat_count(w, nullptr, 0);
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
        // AnimPlayer.hit_start (+0x360, lbu).
        if (!(w->anim_frame < (s32)w->anim_player[ap::HitStart])) {
            // Out of the ring onto the floor; the original also ands flags_hi with -1.
            w->flags_lo &= ~(u32)flags_lo::InRing;
            w->flags_lo |= flags_lo::OnFloor;
        }
        if (special_move_kind(w))
            w->state_step++;
        [[fallthrough]];
    case 3:
        w->flags_hi |= flags_hi::Airborne;  // the original also ors 0 into flags_lo
        // Skip flags_hi Busy (a2 = 4, a3 = 0), hit bits OffApron.
        wrestlers_knock_off_apron(w, (u64)flags_hi::Busy << 32, hit_flags::OffApron);
        // AnimPlayer.hit_end (+0x361, lbu).
        if (!(w->anim_frame < (s32)w->anim_player[ap::HitEnd])) {
            w->flags_hi &= ~(u32)flags_hi::Airborne;  // the original also ands flags_lo with -1
            // anim_player[6] (+0x35E, lbu): the animation's location; 2 = floor
            if (w->anim_player[6] == 2)
                keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 2)
            dive_crash(w);  // missed
        else
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        return;
    case 4:
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, g_cur_opponent);
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800CA83C: a runner's or diver's collision with the others: every other filled slot on the apron (flags_lo
// 0x8) with none of the `skip_flags` bits (high word against flags_hi, low word against flags_lo) and within 66 of
// w (x/z, the point at +0x5C) gets `hit_bits | 0x04000000` as its hit flags and is put into state 0x56 (knocked
// over the top rope).
// Revenge: wrestlers_knock_off_apron (0x800C38FC). The hit flags are written before the state is set (Revenge
// sets the state first), and the victim's pair_other is not set to w here.
void wrestlers_knock_off_apron(Wrestler *w, u64 skip_flags, u32 hit_bits) {
    u32 skip_hi = (u32)(skip_flags >> 32);  // a2 (sp+40)
    u32 skip_lo = (u32)skip_flags;          // a3 (sp+44)
    for (s16 i = 0; i < 4; i = (s16)(i + 1)) {  // sp+30
        if (i == w->slot)  // lh against lb
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in this slot
            continue;
        // The original also tests flags_hi & 0 (never set).
        if (!(other->flags_lo & flags_lo::OnApron))  // on the apron
            continue;
        if (other->flags_hi & skip_hi)
            continue;
        if (other->flags_lo & skip_lo)
            continue;
        if (xz_within(&w->point_120, &other->point_120, 66.0f, nullptr)) {
            other->hit_flags = hit_bits | hit_flags::NoDamage;  // (Revenge's NoDamage is 0x80000000)
            wrestler_set_state_free(other, state::KnockedOverTopRope);  // 0x56
        }
    }
}

// N64 0x800E5AB0: state 0x74 (the intro pose), the body: the camera on this wrestler, move slot 147 with an intro
// text page, back to the slot-146 pose, then this slot's intro-done bit and state 0x00 step 1. Start (any pad)
// skips every intro; A or B skips this one.
// - Every frame: flags_hi 0x400000 (the AI skips its mode). For each of the 4 pads: pressed Start -> 0x800F16C2
//   |= 0x3C, count_timer 15, step 3; else pressed A or B -> count_timer 15, step 3. Then keep_in_bounds_self (8.0,
//   joints 0xFFFFE).
// - Step 0: count_timer 0; step 1.
// - Step 1: camera request 0x800F054C = table 0x800E7BB0[slot] | 0x21; after 31 frames: hud_names_show(slot),
//   move slot 147 and its animation (mode 3), the animation noted in 0x800F1D50[slot], count_timer 0, step 2.
// - Step 2: camera request = table | 0x22; after 91 frames, once the animation has changed from the one noted:
//   hud_names_show(-1), count_timer 0, step 3; otherwise, the animation run out (anim_frames_left <= 0): move
//   slot 146 and its animation again.
// - Step 3: camera request = table | 0x21; after 16 frames: 0x800F16C2 |= table 0x800E7BB8[slot] (intro done),
//   hud_names_show(-1), state 0x00 with state_step 1.
void state_74_intro_pose_body() {
    // A 64-bit OR of (flags_hi, flags_lo) with (0x400000, 0): flags_lo is written back unchanged.
    g_cur_wrestler->flags_lo = g_cur_wrestler->flags_lo | 0u;
    g_cur_wrestler->flags_hi = g_cur_wrestler->flags_hi | flags_hi::InIntro;  // the AI skips its mode
    for (s16 i = 0; i < 4; i++) {  // sp+46
        if (mem_u16(A_PADS + (u32)((s32)i * 12) + 6) & btn::Start) {  // pressed
            // all intros done
            mem_w16(A_MATCH_START_FLAGS, (u16)(mem_u16(A_MATCH_START_FLAGS) | match_start_flags::IntrosDone));
            g_cur_wrestler->count_timer = 15;
            g_cur_wrestler->state_step = 3;
        } else if (mem_u16(A_PADS + (u32)((s32)i * 12) + 6) & (btn::A | btn::B)) {  // 0xC000 pressed
            g_cur_wrestler->count_timer = 15;
            g_cur_wrestler->state_step = 3;
        }
    }
    keep_in_bounds_self(g_cur_wrestler, 8.0f, 0, 0xFFFFE);
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    if (step == 1) {
        // camera request (camera_update) from the per-slot s16 table at 0x800E7BB0 (read with lh)
        mem_w16(A_CAM_REQUEST, (u16)(mem_s16(A_CAM_REQUEST_SLOT_HI + (u32)((s32)g_cur_slot * 2)) | 0x21));
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
        if (g_cur_wrestler->count_timer >= 31) {
            hud_names_show(g_cur_slot);
            wrestler_start_move(g_cur_wrestler, g_cur_slot, 147);  // intro move
            s16 anim = move_anim_id(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            // s16[4]: the intro animation
            mem_w16(0x800F1D50 + (u32)((s32)g_cur_slot * 2), (u16)g_cur_wrestler->anim_id);
            g_cur_wrestler->count_timer = 0;
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        return;
    }
    if (step == 2) {
        // camera request
        mem_w16(A_CAM_REQUEST, (u16)(mem_s16(A_CAM_REQUEST_SLOT_HI + (u32)((s32)g_cur_slot * 2)) | 0x22));
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
        if (g_cur_wrestler->count_timer >= 91 &&
            mem_s16(0x800F1D50 + (u32)((s32)g_cur_slot * 2)) != g_cur_wrestler->anim_id) {
            hud_names_show(-1);
            g_cur_wrestler->count_timer = 0;
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        if (g_cur_wrestler->anim_frames_left <= 0) {
            wrestler_start_move(g_cur_wrestler, g_cur_slot, 146);  // back to the entrance pose
            s16 anim = move_anim_id(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
        }
        return;
    }
    if (step == 3) {
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
        // camera request
        mem_w16(A_CAM_REQUEST, (u16)(mem_s16(A_CAM_REQUEST_SLOT_HI + (u32)((s32)g_cur_slot * 2)) | 0x21));
        if (g_cur_wrestler->count_timer >= 16) {
            // match start flags: this slot's intro-done bit (u16 table at 0x800E7BB8)
            mem_w16(A_MATCH_START_FLAGS, (u16)(mem_u16(A_MATCH_START_FLAGS) | mem_u16(A_INTRO_DONE_BITS + (u32)((s32)g_cur_slot * 2))));
            hud_names_show(-1);
            wrestler_set_state(g_cur_wrestler, state::PreBell);  // 0x00
            g_cur_wrestler->state_step = 1;
        }
    }
}

// N64 0x800AAD54: state 0x18: L against a runner. Starts move 145 of the wrestler's own slot; inside the move's
// frame window, a running opponent (flags_lo 0x4000) whose point_120 is within 90 of the wrestler's and whose
// facing differs from the angle toward it by more than 256 hops over him: it goes to state 0x19 with flags_lo
// 0x2000000 and pair_other = this slot, and the wrestler gains the move's spirit. At the end of the animation
// (steps 1 and 2) the last frame is applied and the state goes to 0x27.
// Revenge: state_19_ducking_runner (0x800A110C). The same role, other code:
// - the move is set with wrestler_start_move(slot, 145) and its animation 0 (Revenge picks 3660-3662 by a
//   header byte or a roll);
// - the window is anim_player[ap::HitStart]..[9] as there;
// - the runner test is flags_lo 0x4000 alone (no state 3 / 4 checks);
// - the distance and angle come from xz_within on the two point_120s (not the context globals);
// - the angle test is abs > 256 (Revenge: abs - 256 >= 1537 unsigned);
// - no run_flags bit, no move counts;
// - the state ends by the animation end with anim_end_apply + state 0x27 (Revenge: wrestler_to_recover every
//   frame).
// - Step 0: wrestler_start_move(g_cur_slot, 145), animation move_anim_id(w, 0) (mode 3), step 1.
// - Step 1: the test above (step 2 when the runner hops over); then the end-of-animation check.
// - Step 2: the end-of-animation check.
void state_18_ducking_runner() {
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 145);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *w = g_cur_wrestler;
        // The move's window: anim_player +8 .. +9 (lbu, signed compare against the s16 frame)
        // The 64-bit test of 0x4000 (flags_hi & 0): the opponent is running
        if (!(w->anim_frame < (s32)w->anim_player[ap::HitStart]) && !((s32)w->anim_player[ap::HitEnd] < w->anim_frame) &&
            (g_cur_opponent->flags_lo & flags_lo::Running)) {
            struct {
                f32 dx;
                f32 distance;
                f32 dz;
                s32 angle;
            } rel;  // sp+44: vec_xz_dist_angle's out record, through xz_within
            if (xz_within(&g_cur_wrestler->point_120, &g_cur_opponent->point_120, 90.0f, &rel) != 0) {
                s32 diff = angle_diff(g_cur_opponent->facing, rel.angle);
                s32 abs_diff = abs_i(diff);
                // The original tests abs_diff > 256, then (when not) abs_diff > 1792, which cannot hold then.
                if (abs_diff >= 257 || abs_diff >= 1793) {
                    wrestler_set_state(g_cur_opponent, state::RunnerHopOver);  // 0x19: hops over the ducker
                    g_cur_opponent->flags_lo |= flags_lo::Updated;  // the 64-bit or (flags_hi | 0)
                    g_cur_opponent->pair_other = g_cur_slot;  // sb +0x341
                    wrestler_add_spirit(g_cur_wrestler, (s8)g_cur_wrestler->move_params[5]);  // +0x37D spirit_atk, lb
                    g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
                }
            }
        }
    } else if (step != 2) {
        return;
    }
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    anim_end_apply(g_cur_wrestler);
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
}

// N64 0x800BEB8C: the body of state 0x58: a slide into place, then, with header traits 0x8000, move slot 175
// from the ring over the ropes to the floor, with its hit test and flight; without it animation 2999 and generic
// move 14 on itself.
// Revenge: state_64_rope_taunt_body (0x800DC798). The trait is the header's traits word (+0x1C) bit 0x8000,
// not attribute word +60 0x40000; the other pose is anim_pick(0, A_OPP_DISTANCE); no frame-bit clear;
// the location bits are flags_lo 0x4 off, 0x10 on; the hit test is special_move_kind(w); steps 3-4 set flags_hi
// 0x200 and call wrestlers_knock_off_apron; a miss ends in dive_crash.
// - Step 0: animation 2998 with traits 0x8000, else anim_pick(w, 0, A_OPP_DISTANCE); mode 2;
//   pair_scripted_place alone; step 1, falling through.
// - Step 1: at the end of the slide: with traits 0x8000 step 2; else animation 2999 (mode 2), step 5.
// - Step 2: at the end of the animation move slot 175, its animation 0 (mode 1), move_stat_count, step 3.
// - Step 3: from anim_player +8 flags_lo 0x4 off, 0x10 on; special_move_kind: step 4. Falls through.
// - Steps 3-4: flags_hi 0x200, wrestlers_knock_off_apron; from anim_player +9 flags_hi 0x200 off and
//   keep_in_bounds_self(4.0, 0, 0xFFFFE). At the end of the animation the last frame; still at step 3
//   (missed) dive_crash, else state 0x27.
// - Step 5: at the end of the animation generic move 14 (wrestler_set_generic_move), self-hit, last frame, 0x27.
void state_58_rope_taunt_body() {
    switch (g_cur_wrestler->state_step) {  // lhu, unsigned < 6
    case 0: {
        s16 anim;  // sp+46
        if (mem_u32(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, traits)) & 0x8000)  // the header's traits (RDRAM)
            anim = 2998;
        else
            anim = anim_pick(g_cur_wrestler, 0, mem_f32(A_OPP_DISTANCE));
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 1:
        if (pair_slide_step(g_cur_wrestler, nullptr) == 0)
            return;
        if (mem_u32(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, traits)) & 0x8000) {
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        wrestler_set_anim(g_cur_wrestler, 2999, 2);
        g_cur_wrestler->state_step = 5;
        return;
    case 2: {
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 175);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        move_stat_count(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        // From anim_player +8 (lbu +0x360): out of the ring to the floor.
        if (!(g_cur_wrestler->anim_frame < (s32)g_cur_wrestler->anim_player[ap::HitStart])) {
            g_cur_wrestler->flags_lo &= ~(u32)flags_lo::InRing;
            g_cur_wrestler->flags_lo |= flags_lo::OnFloor;
        }
        if (special_move_kind(g_cur_wrestler) != 0)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 4:
        g_cur_wrestler->flags_hi |= flags_hi::Airborne;  // in flight
        wrestlers_knock_off_apron(g_cur_wrestler, (u64)flags_hi::Busy << 32, hit_flags::OffApron);
        // From anim_player +9 (lbu +0x361): flags_hi Airborne off, kept in bounds.
        if (!(g_cur_wrestler->anim_frame < (s32)g_cur_wrestler->anim_player[ap::HitEnd])) {
            g_cur_wrestler->flags_hi &= ~(u32)flags_hi::Airborne;
            keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_wrestler->state_step == 3)  // missed
            dive_crash(g_cur_wrestler);
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    case 5:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 14);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800BEFE0: the body of state 0x59: a dive from the apron to the floor with move slot 176.
// Revenge: state_67_apron_dive_move271_body (0x800DCD64). No frame-bit clear; the location bits are flags_lo
// 0x8 off, 0x10 on; the hit test is special_move_kind(w); a miss ends in dive_crash (Revenge inlines the same
// steps); settle is 0x27 here.
// - Step 0: move slot 176, its animation (mode 3), move_stat_count, step 1.
// - Step 1: from anim_player +8 off the apron (flags_lo 0x8) onto the floor (0x10); special_move_kind: step 2.
// - Steps 1-2: flags_hi 0x200, cleared from anim_player +9 on with keep_in_bounds_self(4.0, 0, 0xFFFFE). At
//   the end of the animation the last frame; still in step 1 (missed) dive_crash, else state 0x27.
void state_59_apron_dive_move271_body() {
    switch (g_cur_wrestler->state_step) {  // lh, compared with 0, 1, 2
    case 0: {
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 176);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 1:
        // From anim_player +8 (lbu +0x360): off the apron onto the floor.
        if (!(g_cur_wrestler->anim_frame < (s32)g_cur_wrestler->anim_player[ap::HitStart])) {
            g_cur_wrestler->flags_lo &= ~(u32)flags_lo::OnApron;
            g_cur_wrestler->flags_lo |= flags_lo::OnFloor;
        }
        if (special_move_kind(g_cur_wrestler) != 0)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 2:
        g_cur_wrestler->flags_hi |= flags_hi::Airborne;  // in flight
        // From anim_player +9 (lbu +0x361): flags_hi Airborne off, kept in bounds.
        if (!(g_cur_wrestler->anim_frame < (s32)g_cur_wrestler->anim_player[ap::HitEnd])) {
            g_cur_wrestler->flags_hi &= ~(u32)flags_hi::Airborne;
            keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_wrestler->state_step == 1)  // missed
            dive_crash(g_cur_wrestler);
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800BF268: the body of state 0x5A: a dive from the apron with move slot 177, aimed at the opponent.
// Revenge: state_68_apron_dive_move272_body (0x800DCFBC). No frame-bit clear; the hit test is
// special_move_kind(w); the flight is aerial_step (Revenge's aerial_step); a miss ends in dive_crash; settle
// is 0x27 here.
// - Step 0: move slot 177, its animation (mode 3), move_stat_count, facing = dive_aim toward the opponent,
//   step 1; done.
// - Step 1: special_move_kind: step 2.
// - Steps 1-2: aerial_step. At the end of the animation the last frame; still in step 1 (missed)
//   dive_crash, else state 0x27.
void state_5A_apron_dive_move272_body() {
    switch (g_cur_wrestler->state_step) {  // lh, compared with 0, 1, 2
    case 0: {
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 177);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, nullptr, 0);
        s32 facing = dive_aim(g_cur_wrestler, g_cur_opponent);
        g_cur_wrestler->facing = facing;
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        if (special_move_kind(g_cur_wrestler) != 0)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 2:
        aerial_step(g_cur_wrestler, g_cur_opponent);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_wrestler->state_step == 1)  // missed
            dive_crash(g_cur_wrestler);
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}
}  // namespace wt
