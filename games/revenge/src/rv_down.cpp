// rv_down.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_down.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800A2050: state 0x2C, lying down.
// No Mercy: state_31_down (0x800E7FC0). Same nine steps, but:
// - step 0 also zeroes a per-slot s16 at 0x800F9D08 and has no lost-fall time of 15, no forced
//   stay-down, and no toggle: with the roll (kind 8, not 7) it only sets the dazed
//   get-up (scratch_flags 0x01);
// - step 1 picks end pose 27 / 28 (not lying: pose outside 7..32);
// - step 3 outside the match-over branch has no taunt pause and no scratch_flags 0x02 wait, it skips
//   when flags_lo 0x10 (not the Out flag), and stick_pushed resets the time without a entrant_flags test;
// - steps 6 and 8 end at the animation's end (anim_end_apply, then wrestler_settle_pose / state 0x2B)
//   instead of move_event.
// Steps:
// - Step 0: hits_taken 0, the down count (+0x40) up one, the slot's s16 at 0x800F9D08 zeroed, the time
//   down (escape_time), the mash counter reset; unless the match is decided or flags_lo 0x10,
//   with down_count_allowed and chance_roll kind 8 the dazed get-up (scratch_flags 0x01).
// - Step 1: flags_hi 0x10 / flags_lo 0x400000 (busy, down); a pose outside 7..32 becomes 27 / 28 (28
//   face down, flags_lo 0x200000); the pose's lying animation (table 0x800E3262), mode 1; flags_lo
//   0x10000 after 0x8000.
// - Step 2: the dazed get-up goes to step 4; else poses 27 / 28 play 4036 / 4037 (mode 6); under rule
//   0x04000000 on the floor (flags_lo 0x100) and not 0x8000, flags_hi 0x10 / flags_lo 0x800 and stays.
// - Step 3: bounds (4.0); match over (0x800FADCF 0x40): flags_lo 0x4000 gets up (0x43) at once, then
//   unless 0x8000 the time counts down and gets up; else unless flags_lo 0x10 the time counts down and
//   gets up (0x43), or rolls out (0x85) with 0x8000 and 0x40. stick_pushed or wait_for_diver reset the time.
// - Steps 4-6 (the dazed get-up, no wait lying): lying_anim_settle; 3894 / 3895 (face down); bounds (2.0)
//   and at the animation's end wrestler_settle_pose (by its end pose, into 0x2D).
// - Steps 7-8: the roll away from an aerial attack (4096 face down; else 4094 / 4095 by the attacker's
//   move flag 0x10); bounds (2.0) and at its end the settle state 0x2B.
void state_2C_lying_down() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->hits_taken = 0;
        wf<u16>(w, 0x40) = (u16)((u16)w->down_count + 1);  // the down count (No Mercy's down_count)
        // s16 per slot at 0x800F9D08 (? No Mercy zeroes hop_overs here); the slot is not checked.
        mem_w16(A_HOP_COUNT + 2 * (s32)(s8)g_cur_slot, 0);
        w->escape = escape_time(w, nullptr, 0);
        mash_count(w, 0, 0);
        if (!match_play_stopped() && !(w->flags_lo & flags_lo::NextEntrantPending) && down_count_allowed(w) && chance_roll(w, nullptr, 8))
            w->scratch_flags |= 1;  // get up dazed at once
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1: {
        w->flags_hi |= flags_hi::Busy;
        w->flags_lo |= flags_lo::Down;  // down
        if (!((u32)(w->end_pose - 7) < 26))
            w->end_pose = (w->flags_lo & flags_lo::FaceDown) ? 28 : 27;  // face down : face up
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2 * (s32)(s8)w->end_pose), 1);  // the lying animations by end pose
        if (w->flags_lo & flags_lo::Out)
            w->flags_lo |= flags_lo::OutSettled;
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 2:
        w->flags_lo |= flags_lo::Down;  // down (flags_hi or 0)
        if (w->scratch_flags & 1) {
            w->state_step = 4;
            return;
        }
        if ((u32)(w->end_pose - 27) < 2)
            wrestler_set_anim(w, (s8)w->end_pose == 27 ? 4036 : 4037, 6);
        // lhu of g_match_rules' top halfword, bit 0x400 (0x04000000 of the word).
        if (((u16)(g_match_rules >> 16) & (match_rules::OverTheTop >> 16)) && (w->flags_lo & flags_lo::OnFloor) && !(w->flags_lo & flags_lo::Out)) {
            w->flags_hi |= flags_hi::Busy;
            w->flags_lo |= flags_lo::OverTheTop;
            return;
        }
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 3:
        w->flags_lo |= flags_lo::Down;  // down (flags_hi or 0)
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (mem_u8(0x800FADCF) & match_flags1::MatchOver) {  // the match is over (No Mercy's g_match_flags[1] 0x40)
            if (w->flags_lo & flags_lo::WonFall)
                wrestler_set_state_now(w, state::GetUp);
            if (w->flags_lo & flags_lo::Out)
                return;
            if (!recover_tick(w, g_cur_pressed))
                return;
            // 0x800FAF78: an s8 input byte (No Mercy's ctx->stick_pushed?)
            if (mem_s8(A_CUR_STICK_PUSHED) != 0 || wait_for_diver(w)) {
                w->escape = 0;
                return;
            }
            wrestler_set_state_now(w, state::GetUp);
            return;
        }
        if (w->flags_lo & flags_lo::NextEntrantPending)
            return;
        if (!recover_tick(w, g_cur_pressed))
            return;
        if (mem_s8(A_CUR_STICK_PUSHED) != 0 || wait_for_diver(w)) {
            w->escape = 0;
            return;
        }
        if (!(w->flags_lo & flags_lo::Out)) {
            wrestler_set_state_now(w, state::GetUp);
            return;
        }
        // in ring: to its side; else get up
        wrestler_set_state_now(w, (w->flags_lo & flags_lo::InRing) ? state::RollToRingSide : state::GetUp);
        return;
    case 4:
        lying_anim_settle(w);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 5:
        wrestler_set_anim(w, (w->flags_lo & flags_lo::FaceDown) ? 3895 : 3894, 6);  // face down : face up
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 6:
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    case 7: {
        s32 anim = 4096;  // face down
        if (!(w->flags_lo & flags_lo::FaceDown))
            anim = (g_cur_opponent->move & 0x10) ? 4094 : 4095;
        wrestler_set_anim(w, (s16)anim, 6);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    }
    case 8:
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800A2CC4: state 0x31, being flipped over: runs its body.
// No Mercy: state_37_flipped (0x80111DA8). The handler only calls the body
// (state_31_flip_downed_opponent_defender_body, 0x800C858C), which reads the context globals itself.
void state_31_flip_downed_opponent_defender() {
    state_31_flip_downed_opponent_defender_body();
}

// N64 0x800A2CE0: state 0x32, picking up a downed opponent: runs its body.
// No Mercy: state_38_pickup_attacker (0x80133CC0). The handler only calls the body (Revenge's
// state_32_pick_up_downed_opponent_attacker_body, 0x800C78F0).
void state_32_pick_up_downed_opponent_attacker() {
    state_32_pick_up_downed_opponent_attacker_body();
}

// N64 0x800A2CFC: state 0x33, being picked up: runs its body.
// No Mercy: state_39_pickup_defender (0x80134114). The handler only calls the body (Revenge's
// state_33_pick_up_downed_opponent_defender_body, 0x800C7E6C).
void state_33_pick_up_downed_opponent_defender() {
    state_33_pick_up_downed_opponent_defender_body();
}

// N64 0x800A2DA4: state 0x39, pinned: runs the pin defender body.
// No Mercy: state_45_pin_defender (0x80113860). The handler only calls the body (Revenge's
// state_39_pin_defender_body, 0x800CA758), which state 0x3F also calls.
void state_39_pin_defender() {
    state_39_pin_defender_body();
}

// N64 0x800A2DC0: state 0x3A, the ground grapple attacker: runs its body.
// No Mercy: state_46_ground_grapple_approach (0x80136240). The handler only calls the body (Revenge's
// state_3A_ground_grapple_attacker_body, 0x800CB054).
void state_3A_ground_grapple_attacker() {
    state_3A_ground_grapple_attacker_body();
}

// N64 0x800A2DDC: state 0x3B, ground grappled: runs its body.
// No Mercy: state_47_ground_grappled (0x80136AA8). The handler only calls the body (Revenge's
// state_3B_ground_grapple_defender_body, 0x800CB878).
void state_3B_ground_grapple_defender() {
    state_3B_ground_grapple_defender_body();
}

// N64 0x800A2E4C: state 0x3F, pinned after a move: runs the same pin defender body as state 0x39.
// No Mercy: state_45_pin_defender (0x80113860). The handler only calls the body (Revenge's
// state_39_pin_defender_body, 0x800CA758).
void state_3F_pin_from_move_defender() {
    state_39_pin_defender_body();
}

// N64 0x800A4EA0: state 0x62, knocked over the top rope: runs its body.
// No Mercy: state_70_over_ropes (0x8011E2F0). The handler only calls the body (Revenge's
// state_62_knocked_over_top_rope_body, 0x800C09C0).
void state_62_knocked_over_top_rope() {
    state_62_knocked_over_top_rope_body();
}

// N64 0x800A6108: state 0x84, the dazed one spun around.
// No Mercy: state_98_spun (0x800EAC40).
// - keep_in_bounds_self (1.0, 0, 2) every frame instead of state_bounds.
// - The animation after the slap-off comes from anim_pick (kind 1) as there; it is passed the word at 0x800F9B0C.
// Steps:
// - Turns by a twentieth of the way from facing to turn_step on each of 21 frames (one step past it).
// - A slap-off animation (3931) at its end goes to the base standing animation (kind 1).
// - After those 21 frames dazed (0x2D) if it was stumbling (3930), else standing.
void state_84_spin_dazed_opponent_defender() {
    Wrestler *w = g_cur_wrestler;
    keep_in_bounds_self(w, 1.0f, 0, 2);
    switch (w->state_step) {
    case 0:
        w->count_timer = 0;
        w->turn_step = angle_diff(w->turn_step, w->facing) / 20;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        w->facing = angle_add(w->facing, w->turn_step);
        if (w->anim_id == 3931 && !(w->anim_frames_left > 0)) {
            // ? anim_pick moves a2 into f20 (mtc1): its third argument is an f32. The asm loads
            // the word at 0x800F9B0C (an f32, the distance in rv_run.cpp) with lw and passes its bits;
            // with the s32 declaration the raw bits are passed here.
            wrestler_set_anim(w, anim_pick(w, 1, (s32)mem_u32(A_OPP_DISTANCE)), 2);
        }
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 21)
            return;
        wrestler_set_state_now(w, w->anim_id == 3930 ? state::Dazed : state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x800A9290: entry step of the lying-defender states.
// No Mercy: lying_anim_settle (0x8013026C).
// - The list test is written inline (No Mercy calls lying_anim_check).
// - The run-again bit is flags_lo 0x10000000 (No Mercy update_flags RunAgain).
// - The pose's animation comes from 0x800E3262 + 2 * end pose (No Mercy 0x8014DA98). 0x800E3262 + 2 * 7
//   is 0x800E3270, so the list tested first is this same table from pose 7 (the first lying pose) on.
// Cases:
// - The current animation is already one of the lying animations (the zero-ended s16 list at
//   0x800E3270): flags_lo 0x10000000 (run the state again this frame).
// - Otherwise: the animation's end (anim_end_apply) and, when the end pose is a lying one
//   (pose_lying_set_flags), that pose's lying animation at mode 1.
void lying_anim_settle(Wrestler *w) {
    // Is the animation in the zero-ended list at 0x800E3270?
    u8 found = 0;
    for (s16 i = 0;; i++) {
        s16 anim = mem_s16(A_LYING_ANIM_LIST + 2 * (s32)i);
        if (anim == 0)
            break;
        if (w->anim_id == anim) {
            found = 1;
            break;
        }
    }
    if (found) {
        w->flags_lo |= flags_lo::RunAgain;  // run the state again this frame (64-bit or: hi 0)
        return;
    }
    anim_end_apply(w);
    if (pose_lying_set_flags(w))
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)w->anim_player[7]), 1);  // +0x36F: the end pose
}

// N64 0x800A9348: whether a downed wrestler may get up dazed at once (0x2C step 0, 0x62 step 1): always,
// unless match type bit 0x04000000 and rule bit 0x04000000 are both set and the wrestler has flags_lo
// 0x200; then only without flags_lo 0x100.
// No Mercy: down_count_allowed (0x800ED954). No Mercy's two tests become one here: under type 0x400 /
// rule 0x400 (upper halfwords) with flags_lo 0x200 the answer is "not flags_lo 0x100"; there is no
// separate end_flags test.
u8 down_count_allowed(Wrestler *w) {
    // lhu of the upper halves of g_match_type (0x8007E280) and g_match_rules (0x8007F0A0).
    if (!((u16)(g_match_type >> 16) & (match_type::Elimination >> 16)))
        return 1;
    if (!((u16)(g_match_rules >> 16) & (match_rules::OverTheTop >> 16)))
        return 1;
    // (the flags_hi halves of the two 64-bit masks are 0)
    if (!(w->flags_lo & flags_lo::Legal))
        return 1;
    if (w->flags_lo & flags_lo::OnFloor)
        return 0;
    return 1;
}

// N64 0x800C09C0: knocked over the top rope, or off the apron to the floor.
// No Mercy: state_70_over_ropes (0x8011E2F0).
// - No cage escape.
// - Off the apron only 4268 / 4273 (no hit_flags 0x1000 / 0x400 choice, the middle is within 174, not
//   140).
// - From the ring pair_scripted_place comes after the 20% roll, and the animation by hit_flags 0x1000 is
//   taken in each branch.
// - Step 1 has no slide for the fall off the apron and no floor test before lying; the damage is
//   wrestler_set_generic_move + apply_damage (moves 18 / 34 / 33 / 17); the apron end is state 0x2B.
// - Step 2 only waits for the animation's end (no slide, bounds or move_event) and ends in
//   wrestler_settle_pose.
// Steps:
// - Step 0, on the apron (flags_lo 0x80): to the floor (0x100), facing the side's angle (0x800E3CA0 by
//   ring_zone), on the apron line; 4268 with hit_flags 0x01000000, else 4273, and 4273 on side 0 within
//   174 of the middle.
// - Step 0, from the ring: out of the ring (clears 0x40); 20% to the floor (0x100: 3881 / 3882 by
//   hit_flags 0x1000), else onto the apron (0x80: 3883 / 3884); then pair_scripted_place.
// - Step 1: over the ropes (3881-3884) the slide and the bounds by side (768 / 3072, in-ring 0x40 for
//   that call). At the end: on the apron move 18, the hit, state 0x2B with the recovery time and the
//   mash count reset; on the floor move 34 / 33 / 17 (4268 / 4273 / else) and the hit, then the dazed
//   get-up (3895 face down / 3894, step 2) below 25 health when down_count_allowed, else wrestler_settle_pose.
// - Step 2: at the end of the animation the recovery time, the mash count reset and wrestler_settle_pose.
void state_62_knocked_over_top_rope_body() {
    Wrestler *w = g_cur_wrestler;
    s32 anim;
    switch (w->state_step) {
    case 0:
        if (w->flags_lo & flags_lo::OnApron) {  // on the apron
            w->flags_lo = (w->flags_lo & (u32)~flags_lo::OnApron) | flags_lo::OnFloor;  // now on the floor
            // The facing out of the side (s32 per side at 0x800E3CA0; No Mercy's A_SIDE_IN_ANGLES).
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone);
            apron_line_pos(w);
            w = g_cur_wrestler;
            anim = 4273;
            if (w->hit_flags & hit_flags::OffApronByRunner)
                anim = 4268;
            if (w->ring_zone == ring_side::Far) {
                f64 x = (f64)w->pos.x;
                if (-174.0 < x && x < 174.0)
                    anim = 4273;
            }
        } else {
            w->flags_lo &= (u32)~flags_lo::InRing;  // out of the ring
            if (chance_check(200)) {
                w = g_cur_wrestler;
                w->flags_lo |= flags_lo::OnFloor;  // to the floor
                anim = (w->hit_flags & hit_flags::FromBehind) ? 3881 : 3882;
            } else {
                w = g_cur_wrestler;
                w->flags_lo |= flags_lo::OnApron;  // onto the apron
                anim = (w->hit_flags & hit_flags::FromBehind) ? 3883 : 3884;
            }
            pair_scripted_place(g_cur_wrestler, nullptr);
        }
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        if (w->anim_id < 3885 && w->anim_id >= 3881) {  // over the ropes
            pair_slide_step(w, nullptr);
            w = g_cur_wrestler;
            u16 side_mask = (w->dir & 1) ? 3072 : 768;
            w->flags_lo |= flags_lo::InRing;  // in the ring for the bounds
            keep_in_bounds_self(w, 2.0f, side_mask, 0xFFFFE);
            g_cur_wrestler->flags_lo &= (u32)~flags_lo::InRing;
        }
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w = g_cur_wrestler;
        if (w->flags_lo & flags_lo::OnApron) {  // landed on the apron
            wrestler_set_generic_move(w, 18);
            apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
            g_cur_wrestler->count_timer = (u16)escape_time(g_cur_wrestler, nullptr, 0);
            mash_count(g_cur_wrestler, 0, 0);
            return;
        }
        {
            s32 move;
            if (w->anim_id == 4268)
                move = 34;
            else if (w->anim_id == 4273)
                move = 33;
            else
                move = 17;
            wrestler_set_generic_move(g_cur_wrestler, move);
        }
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        if (wrestler_health_eff(g_cur_wrestler) < 25 && down_count_allowed(g_cur_wrestler)) {
            pose_lying_set_flags(g_cur_wrestler);  // sets or clears face down (flags_lo 0x200000); result unused
            anim = (g_cur_wrestler->flags_lo & flags_lo::FaceDown) ? 3895 : 3894;
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            g_cur_wrestler->state_step++;
            return;
        }
        wrestler_settle_pose(g_cur_wrestler);
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        g_cur_wrestler->count_timer = (u16)escape_time(g_cur_wrestler, nullptr, 0);
        mash_count(g_cur_wrestler, 0, 0);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    default:
        return;
    }
}

// N64 0x800C278C: stepping through the ropes.
// No Mercy: state_2F_bleeding (0x800E7AD4). Not the same function: this is a helper taking (w, margin),
// not a state handler (its old name ropes_step_through fits the code).
// - Pushes w out of the wrestlers it overlaps (each push divided by 4.0), only along x (direction mask 768,
//   0x300) or, with dir bit 0x01, along z (3072, 0xC00).
// - Then keeps in bounds with `margin` and that mask while counted as in the ring (flags_lo 0x40).
// - Both flag words are then put back as they were before the call.
void ropes_step_through(Wrestler *w, f32 margin) {
    u16 side_mask = (w->dir & 1) ? 3072 : 768;
    wrestler_move_step_b(w, side_mask, 4.0f);
    u32 saved_hi = w->flags_hi;
    u32 saved_lo = w->flags_lo;
    w->flags_hi = saved_hi;
    w->flags_lo = saved_lo | flags_lo::InRing;  // in the ring for the bounds
    keep_in_bounds_self(w, margin, side_mask, 0xFFFFE);
    // Both words restored from the copies taken before the call (what keep_in_bounds_self changed in
    // them is dropped).
    w->flags_hi = saved_hi;
    w->flags_lo = saved_lo;
}

// N64 0x800C78F0: picking a downed opponent up (paired with 0x800C7E6C, the one picked up).
// No Mercy: state_38_pickup_attacker (0x80133CC0). Six steps, not eight, and no animation row:
// - the spot is 90 out to the side (z 10, or 0 when the opponent lies face down);
// - no sitting case, no R-held test (step 3 goes on to + 4 unless reversed);
// - the reversal (state_flags 0x02) picks 3923-3929 by the start;
// - the end goes to 3726 (3927 / 3929), state 0x2B or wrestler_settle_pose, with pair_slot -1 and
//   flags_lo 0x40000000 cleared;
// - step 5 plays the opponent's move animation 1;
// - the walk plan and the facing to turn to are per-slot globals (0x800FACF8, 0x800EB520).
// Steps:
// - Step 0: flags_hi 0x10, anim_pick 0 (mode 3).
// - Step 1: the side the opponent is seen from (angle_diff of its facing and 0x800F9B14): x -90 /
//   +90, facing a quarter turn in (1024 / -1024); the walk plan to that spot (ground_approach_plan).
// - Step 2: walks and turns (56 a frame); both done: 3916 / 3906 (face down / up) from one side, 3914 /
//   3908 from the other (mode 2), state_flags 0x01 (the opponent follows).
// - Step 3: at its end the reversal animation (state_flags 0x02) or the animation + 4.
// - Step 4: at its end 3726 after 3927 / 3929; else below 3923 state 0x2B, otherwise wrestler_settle_pose;
//   both unpair.
// - Step 5: the opponent's move animation 1.
void state_32_pick_up_downed_opponent_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->flags_hi |= flags_hi::Busy;
        // The third argument is the word at 0x800F9B0C passed in a2; it is an f32 (anim_pick
        // moves a2 to f20 at 0x800D4D6C), but anim_pick is declared with an s32 there, so the
        // bits are passed unchanged.
        wrestler_set_anim(g_cur_wrestler, anim_pick(g_cur_wrestler, 0, (s32)mem_u32(A_OPP_DISTANCE)), 3);
        g_cur_wrestler->state_step++;
        return;
    case 1: {
        w->flags_hi |= flags_hi::Busy;
        Wrestler *o = g_cur_opponent;
        // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent).
        s32 side = angle_diff(o->facing, mem_s32(A_FACING_TO_OPPONENT));
        // offset.y is never written: point_at_offset reads x and z only.
        Vec3 offset = {0.0f, 0.0f, 0.0f};
        s32 turn;
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown) {  // lying face down
            if (side < 0) {
                offset.x = -90.0f;
                turn = 1024;
            } else {
                offset.x = 90.0f;
                turn = -1024;
            }
            offset.z = 0.0f;
        } else {
            if (side < 0) {
                offset.x = -90.0f;
                turn = 1024;
            } else {
                offset.x = 90.0f;
                turn = -1024;
            }
            offset.z = 10.0f;
        }
        // target.y is not written here (point_at_offset writes x and z only).
        Vec3 target = {0.0f, 0.0f, 0.0f};
        point_at_offset(&g_cur_opponent->point_120, &offset, g_cur_opponent->facing, &target);
        // The walk plan: 48 bytes per slot at 0x800FACF8 (No Mercy's approach_pts).
        ground_approach_plan(g_cur_opponent, g_cur_wrestler, &target, A_APPROACH_PTS + 48 * (s32)(s8)g_cur_slot);
        // The facing to turn to: s32 per slot at 0x800EB520 (No Mercy's lockup_facing).
        mem_w32(0x800EB520 + 4 * (s32)(s8)g_cur_slot, (u32)angle_add(g_cur_opponent->facing, turn));
        g_cur_wrestler->state_step++;
    }
        [[fallthrough]];
    case 2: {
        w = g_cur_wrestler;
        w->flags_hi |= flags_hi::Busy;
        u32 plan = A_APPROACH_PTS + 48 * (s32)(s8)g_cur_slot;
        keep_in_bounds_pair_c(w, g_cur_opponent, 2.0f, plan, 2);
        s32 done = (s8)ground_approach_step(g_cur_wrestler, A_APPROACH_PTS + 48 * (s32)(s8)g_cur_slot);
        done += (s8)wrestler_turn_toward(g_cur_wrestler, mem_s32(0x800EB520 + 4 * (s32)(s8)g_cur_slot), 56, 0);
        if ((s16)done != 2)
            return;
        s32 anim;
        if (angle_diff(g_cur_opponent->facing, mem_s32(A_FACING_TO_OPPONENT)) < 0)
            anim = (g_cur_opponent->flags_lo & flags_lo::FaceDown) ? 3916 : 3906;
        else
            anim = (g_cur_opponent->flags_lo & flags_lo::FaceDown) ? 3914 : 3908;
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 2);
        w = g_cur_wrestler;
        w->state_flags |= 1;  // tells the one picked up to follow
        w->state_step++;
        return;
    }
    case 3: {
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        if (!(w->state_flags & 2)) {
            wrestler_set_anim(w, (s16)(w->anim_id + 4), 0);
            g_cur_wrestler->state_step++;
            return;
        }
        // Reversed by the one picked up.
        s32 anim;
        switch (w->anim_id) {
        case 3908: anim = 3925; break;
        case 3906: anim = 3923; break;
        case 3914: anim = 3927; break;
        case 3916: anim = 3929; break;
        default:
            // ? the original leaves s0 as the caller left it (no animation chosen); step 2 only starts
            // these four.
            RV_UNDECOMPILED("state_32_pick_up_downed_opponent_attacker_body: reversal from an animation other than 3906/3908/3914/3916");
        }
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 1);
        g_cur_wrestler->state_step++;
        return;
    }
    case 4:
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w = g_cur_wrestler;
        if (w->anim_id == 3927 || w->anim_id == 3929) {
            wrestler_set_anim(w, 3726, 1);
            g_cur_wrestler->state_step++;
            return;
        }
        if (w->anim_id < 3923)
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        else
            wrestler_settle_pose(w);
        w = g_cur_wrestler;
        w->pair_slot = -1;
        w->flags_lo &= (u32)~flags_lo::PairLeader;
        return;
    case 5:
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_opponent, 1), 1);
        return;
    default:
        return;
    }
}

// N64 0x800C7E6C: being picked up (paired with 0x800C78F0).
// No Mercy: state_39_pickup_defender (0x80134114). Five steps, not seven:
// - no sitting case, no finisher-mode test (flags_lo 0x09 instead), chance_roll kind 12;
// - the reversal plays the attacker's animation - 1 and, after 3926 / 3928, sets move 0x44 (75%) or
//   0x45;
// - the end goes to 3727 (facing as the attacker) or wrestler_settle_pose / state 0x2B;
// - step 4 pairs into 0x53 / 0x54 with grapple_flags 0x440 (0x442 for move 69).
// Steps:
// - Step 0: lying_anim_settle.
// - Step 1: flags_hi 0x10; on the attacker's state_flags 0x01 its animation + 1 (mode 6); without
//   flags_lo 0x09 and below 129 health, chance_roll kind 12 reverses (state_flags 0x02 on the attacker).
// - Step 2: at its end, reversed: the attacker's animation - 1 and, for 3926 / 3928, the move; else the
//   animation + 4.
// - Step 3: at its end 3727 after 3926 / 3928 (facing the attacker's way); below 3922 wrestler_settle_pose,
//   else state 0x2B.
// - Step 4: own move animation 0, the pair into 0x53 / 0x54, grapple_flags to both.
void state_33_pick_up_downed_opponent_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1: {
        w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        w->flags_hi |= flags_hi::Busy;
        if (!(o->state_flags & 1))
            return;
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 6);
        w = g_cur_wrestler;
        if (!(w->flags_lo & flags_lo::Noncombatant) && wrestler_health_eff(w) < 129) {
            if (chance_roll(g_cur_wrestler, nullptr, 12))
                g_cur_opponent->state_flags |= 2;  // reversed
        }
        g_cur_wrestler->state_step++;
        return;
    }
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        Wrestler *o = g_cur_opponent;
        if (o->state_flags & 2) {
            wrestler_set_anim(w, (s16)(o->anim_id - 1), 1);
            s16 anim = g_cur_wrestler->anim_id;
            if (anim == 3926 || anim == 3928) {
                u8 roll = chance_check(750);
                wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, roll ? 0x44 : 0x45);
            }
        } else {
            wrestler_set_anim(w, (s16)(w->anim_id + 4), 0);
        }
        g_cur_wrestler->state_step++;
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w = g_cur_wrestler;
        if (w->anim_id == 3926 || w->anim_id == 3928) {
            wrestler_set_anim(w, 3727, 1);
            w = g_cur_wrestler;
            w->facing = g_cur_opponent->facing;
            w->state_step++;
            return;
        }
        if (w->anim_id < 3922)
            wrestler_settle_pose(w);
        else
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    case 4:
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 1);
        wrestler_pair_set_state_move(g_cur_wrestler, state::CarryMoveAttacker, g_cur_opponent, state::CarryMoveDefender);
        w = g_cur_wrestler;
        w->grapple_flags = grapple_flags::Lockup | grapple_flags::Rear;  // 0x440
        if (w->move_num == 69)
            w->grapple_flags = grapple_flags::Lockup | grapple_flags::Rear | grapple_flags::Strong;  // 0x442
        g_cur_opponent->grapple_flags = g_cur_wrestler->grapple_flags;
        return;
    default:
        return;
    }
}

// N64 0x800C8188: flipping a downed opponent over (paired with 0x31, by state_flags); no pin follows.
// No Mercy: state_36_flip_downed_opponent_attacker (0x80111AF0). Four steps, not five:
// - the walk is 4025;
// - the spot and the turn per side are written in the code (no table: (0, -130) / 0,
//   (-100, -25) / 1024, (0, 150) / 2048, (100, -25) / -1024);
// - after the walk it waits for the animation's end and plays 3947 + 2 * dir (3939 + 2 * dir face down)
//   with state_flags 0x01 (No Mercy crouches first, 12168, and picks the side again);
// - step 3 on the second-to-last frame unpairs (pair_slot -1, flags_lo 0x40000000) and goes to state
//   0x2B (No Mercy runs the move's events).
// Steps:
// - Step 0: 4025 (mode 3).
// - Step 1: the side (cover_side_pick -> dir), the spot beside the opponent turned by its facing, the
//   facing to turn to (per-slot 0x800EB530); face down: the spot negated and the facing + 2048; the
//   walk plan (per-slot 0x800FACF8).
// - Step 2: walks and turns (113 a frame); both done and the animation over: the flip's animation (mode
//   2), state_flags 0x01.
// - Step 3: bounds; with one frame left unpairs, anim_end_apply and state 0x2B.
void state_30_flip_downed_opponent_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 4025, 3);
        g_cur_wrestler->state_step++;
        return;
    case 1: {
        // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent).
        s16 dir = (s16)cover_side_pick(g_cur_opponent, mem_s32(A_FACING_TO_OPPONENT));
        g_cur_wrestler->dir = dir;
        // offset.y is never written: point_at_offset reads x and z only.
        Vec3 offset = {0.0f, 0.0f, 0.0f};
        s32 turn;
        switch (dir) {
        case 0:
            offset.x = 0.0f;
            offset.z = -130.0f;
            turn = 0;
            break;
        case 1:
            offset.x = -100.0f;
            offset.z = -25.0f;
            turn = 1024;
            break;
        case 2:
            offset.x = 0.0f;
            offset.z = 150.0f;
            turn = 2048;
            break;
        case 3:
            offset.x = 100.0f;
            offset.z = -25.0f;
            turn = -1024;
            break;
        default:
            // Unreachable: cover_side_pick only returns 0-3 (the original would leave s0 and the offset
            // as they were).
            RV_UNDECOMPILED("state_30_flip_downed_opponent_attacker_body: cover_side_pick outside 0-3");
        }
        // The facing to turn to: s32 per slot at 0x800EB530 (No Mercy's lockup_facing).
        u32 facing_addr = 0x800EB530 + 4 * (s32)(s8)g_cur_slot;
        mem_w32(facing_addr, (u32)angle_add(turn, g_cur_opponent->facing));
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown) {  // lying face down
            offset.x = -offset.x;
            offset.z = -offset.z;
            s32 facing = angle_add(mem_s32(facing_addr), 2048);
            mem_w32(0x800EB530 + 4 * (s32)(s8)g_cur_slot, (u32)facing);
        }
        // target.y is not written here (point_at_offset writes x and z only).
        Vec3 target = {0.0f, 0.0f, 0.0f};
        point_at_offset(&g_cur_opponent->pos, &offset, g_cur_opponent->facing, &target);
        // The walk plan: 48 bytes per slot at 0x800FACF8 (No Mercy's approach_pts).
        ground_approach_plan(g_cur_opponent, g_cur_wrestler, &target, A_APPROACH_PTS + 48 * (s32)(s8)g_cur_slot);
        g_cur_wrestler->state_step++;
    }
        [[fallthrough]];
    case 2: {
        keep_in_bounds_pair_c(g_cur_wrestler, g_cur_opponent, 2.0f, A_APPROACH_PTS + 48 * (s32)(s8)g_cur_slot, 2);
        s32 done = (s8)ground_approach_step(g_cur_wrestler, A_APPROACH_PTS + 48 * (s32)(s8)g_cur_slot);
        done += (s8)wrestler_turn_toward(g_cur_wrestler, mem_s32(0x800EB530 + 4 * (s32)(s8)g_cur_slot), 113, 0);
        if ((s16)done != 2)
            return;
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        s32 anim = (g_cur_opponent->flags_lo & flags_lo::FaceDown) ? 2 * w->dir + 3939 : 2 * w->dir + 3947;
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 2);
        w = g_cur_wrestler;
        w->state_flags |= 1;
        w->state_step++;
        return;
    }
    case 3:
        keep_in_bounds_pair(w, g_cur_opponent, 2.0f, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left != 1)
            return;
        w->pair_slot = -1;
        w->flags_lo &= (u32)~flags_lo::PairLeader;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800C858C: flipped over while lying.
// No Mercy: state_37_flipped (0x80111DA8).
// - Only flags_hi 0x10 is set (No Mercy action_flags Busy | Down); no bounds in step 2.
// - pose_lying_set_flags before the animation's end is applied; the lying state is 0x2C.
// Steps:
// - On the flipper's state_flags 0x01 its animation + 1 (mode 6).
// - 3 frames from the end lying again (state 0x2C, step 1).
void state_31_flip_downed_opponent_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1: {
        w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        w->flags_hi |= flags_hi::Busy;
        if (!(o->state_flags & 1))
            return;
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 6);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        w->flags_hi |= flags_hi::Busy;
        if (!(w->anim_frames_left < 3))
            return;
        pose_lying_set_flags(w);  // sets or clears face down (flags_lo 0x200000); result unused
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::LyingDown);
        g_cur_wrestler->state_step = 1;
        return;
    default:
        return;
    }
}

// N64 0x800C9AC0: which side of a lying wrestler `angle` (the approacher's facing to it) comes from: 0
// from behind (within 512 of its facing), 2 from in front (1537 or more off), else 3 / 1 by the sign; the
// sides swap by two for one lying face down (flags_lo 0x200000).
// No Mercy: cover_side_pick (0x800EBCA8). The face-down bit is flags_lo 0x200000 (No Mercy pose_flags
// 0x01); otherwise no difference found.
s32 cover_side_pick(Wrestler *lying, s32 angle) {
    s32 angle_off = angle_diff(lying->facing, angle);
    s32 side;
    if (abs_i(angle_off) < 1537) {
        if (abs_i(angle_off) < 512)
            side = 0;
        else
            side = (((~angle_off) >> 31) & 3) | 1;
    } else {
        side = 2;
    }
    if (lying->flags_lo & flags_lo::FaceDown)
        side = (side + 2) & 3;
    return side;
}

// N64 0x800CA758: states 0x39 (the pin) and 0x3F (the pin after a move, a hold form), the one pinned.
// No Mercy: state_45_pin_defender (0x80113860).
// - No state_bounds at the top.
// - Step 0 always sets +0x44 to -1 in 0x39 (no scratch_flags test), takes the escape time from
//   escape_time (5 without rule 0x20, 30 on the floor unless rule 0x100, 30000 on a chance_check(500) in
//   0x3F against one in finisher mode, at most 87 while this slot has kicked out fewer than 2 times and the
//   spirit gap is under 70 or it has health), counts pins per slot, and ends the step without falling
//   into step 1.
// - Step 1: mash results 1 / 3 take 1 / 2 more, the stick holds the time at 1 (not 0), the kick-out
//   stamps move 19 and calls apply_damage on the pinner (it changes the spirit of both too; No Mercy
//   exchanges spirit only), the hold damage comes at 31 frames, the
//   rope break has no guest-referee branch and shows the rope break (hud_rope_break_message), a kick-out
//   under rule 0x20 is counted per slot.
// - Step 2 follows the attacker (pair_follow), has no falls-counted branch and ends in 0x2B with
//   flags_hi 0x800000 or in wrestler_settle_pose.
// - Step 3 is 4038 with the diver's hit, no 1.25 factor and no flags.
// - Step 4 restarts at step 0 with the rerun bit, not scratch_flags 0x01.
// Steps:
// - Step 0: flags_hi 0x4000; the attacker's animation + 1 in 0x39, else its move animation 1; the hold
//   clock cleared; the escape time (at least 15 when rule 0x20 is on); flags_lo 0x400 when both have
//   flags_lo 0x200; the mash counter reset.
// - Step 1: flags_hi 0x4000; the mash and the count down; the kick-out (the attacker's state_flags
//   0x02); the hold's damage every 31 frames in 0x3F; the rope break (state_flags 0x04) under rule 0x02
//   off the floor; the attacker's end bits (0x20) start the end animation (mode 6).
// - Step 2: follows the attacker; at the end the settle (0x2B) or wrestler_settle_pose.
// - Step 3 (a dive landed on the pin): 4038, the diver's hit.
// - Step 4: turns a quarter from the attacker's facing, then step 0 again.
void state_39_pin_defender_body() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    switch (w->state_step) {
    case 0: {
        w->flags_hi |= flags_hi::Held;
        s32 anim;
        if (w->state == state::PinDefender) {
            anim = (u16)o->anim_id + 1;
            w->fall_move = -1;  // No Mercy's fall_move
        } else {
            anim = move_anim_id(o, 1);
        }
        wrestler_set_anim(w, (s16)anim, 1);
        u32 slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
        // ? lhu at 0x8007F0A0: the rule word is read as a halfword (the high half of the u32).
        u16 rules = (u16)(g_match_rules >> 16);
        mem_w16(0x800EB570 + slot_offset, 0);  // s16[4]: the hold's damage clock (No Mercy's A_PIN_HOLD_TICK)
        if (!(rules & (match_rules::Pin >> 16))) {
            w->escape = 5;
        } else {
            // on the floor, falls count in the ring only
            if ((w->flags_lo & flags_lo::OnFloor) && !(rules & (match_rules::FallsCountAnywhere >> 16))) {
                w->escape = 30;
            } else {
                u32 pins_addr = A_PINS_TAKEN + slot_offset;  // u16[4]: pins taken, per slot
                mem_w16(pins_addr, (u16)(mem_u16(pins_addr) + 1));
                w->escape = escape_time(w, o, 1);
                // the pinner in finisher mode
                if (w->state == state::PinFromMoveDefender && (o->flags_lo & flags_lo::FinisherMode) && chance_check(500))
                    w->escape = 30000;
                if (mem_s16(A_PIN_KICKOUTS + slot_offset) < 2) {  // s16[4]: kick-outs, per slot
                    if ((s32)o->spirit - (s32)w->spirit < 70 || (s16)wrestler_health_eff(w) > 0) {
                        if (w->escape >= 88)
                            w->escape = 87;
                    }
                }
                if (w->flags_lo & o->flags_lo & flags_lo::Legal)
                    w->flags_lo |= flags_lo::PinCount;
            }
            if (w->escape < 15)
                w->escape = 15;
        }
        mash_count(w, 0, 0);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        w->flags_hi |= flags_hi::Held;
        s16 mash = (s16)mash_count(w, g_cur_pressed, 1);
        if (mash != 0 && (mash == 1 || mash == 3)) {
            u16 escape = (u16)w->escape;
            w->escape = (s16)(escape - 1);
            if (mash == 3)
                w->escape = (s16)(escape - 2);
        }
        w->escape = (s16)((u16)w->escape - 1);
        // 0x800FAF78: an s8 input byte (No Mercy's ctx->stick_pushed, the stick).
        if (mem_s8(A_CUR_STICK_PUSHED) != 0)
            w->escape = 1;
        if (w->escape < 0) {
            u16 attacker_flags = o->state_flags;
            if (!(attacker_flags & state_flags::Outcome)) {  // kicked out
                o->state_flags = (u16)(attacker_flags | state_flags::Escaped);
                wrestler_set_generic_move(w, 19);
                apply_damage(w, w, o);
            }
        }
        if (w->state == state::PinFromMoveDefender) {  // the hold's damage
            u32 clock_addr = 0x800EB570 + 2u * (u32)(s32)(s8)g_cur_slot;
            u16 ticks = (u16)(mem_u16(clock_addr) + 1);
            mem_w16(clock_addr, ticks);
            if ((s16)ticks >= 31) {
                apply_damage(o, o, w);
                mem_w16(0x800EB570 + 2u * (u32)(s32)(s8)g_cur_slot, 0);
            }
        }
        if (keep_in_bounds_pair(w, o, 4.0f, 0xFFFFE)) {
            u16 attacker_flags = o->state_flags;
            if (!(attacker_flags & state_flags::Outcome) && ((u16)(g_match_rules >> 16) & (match_rules::RopeBreak >> 16)) && !(w->flags_lo & flags_lo::OnFloor)) {
                o->state_flags = (u16)(attacker_flags | state_flags::RopeBreak);  // rope break
                if (w->flags_lo & o->flags_lo & flags_lo::Legal)
                    hud_rope_break_message();
            }
        }
        if (o->state_flags & state_flags::Outcome)
            w->flags_lo &= (u32)~flags_lo::PinCount;
        u16 attacker_flags = o->state_flags;
        if (!(attacker_flags & state_flags::Ending))
            return;
        u16 rules = (u16)(g_match_rules >> 16);  // ? lhu at 0x8007F0A0, as in step 0
        if ((rules & (match_rules::Pin >> 16)) && (attacker_flags & state_flags::Escaped)) {
            if ((w->flags_lo & flags_lo::InRing) || ((w->flags_lo & flags_lo::OnFloor) && (rules & (match_rules::FallsCountAnywhere >> 16)))) {
                u32 kickouts_addr = 0x800F9B80 + 2u * (u32)(s32)(s8)g_cur_slot;
                mem_w16(kickouts_addr, (u16)(mem_u16(kickouts_addr) + 1));
            }
        }
        s32 anim;
        if (w->state == state::PinDefender) {
            anim = (u16)o->anim_id + 1;
        } else {
            u16 end_bits = o->state_flags;
            s32 end_offset;
            if (end_bits & state_flags::BrokenUp)
                end_offset = 7;
            else
                end_offset = (end_bits & state_flags::Defeated) ? 5 : 3;
            anim = move_anim_id(o, (s16)end_offset);
        }
        wrestler_set_anim(w, (s16)anim, 6);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 2:
        pair_follow(w, o, nullptr, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w = g_cur_wrestler;
        if (w->state == state::PinDefender) {
            if (w->flags_lo & flags_lo::Out) {
                wrestler_settle_pose(w);
                return;
            }
        } else if ((w->flags_lo & flags_lo::OnFloor) || (o->move & 4) || (w->state_flags & state_flags::Released) || (w->flags_lo & flags_lo::Out)) {
            wrestler_settle_pose(w);
            return;
        }
        w->flags_hi |= flags_hi::SettleGetUp;
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    case 3:
        wrestler_set_anim(w, 4038, 1);
        apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 4: {
        keep_in_bounds_pair(w, o, 4.0f, 0xFFFFE);
        s32 facing_diff = angle_diff(w->facing, o->facing);
        s32 target = angle_add(o->facing, facing_diff >= 0 ? 1024 : -1024);
        wrestler_turn_toward(w, target, 22, 0);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        if (g_cur_opponent->state_step == 3)
            return;
        w->state_step = 0;
        w->flags_lo |= flags_lo::RunAgain;  // rerun the state this frame
        return;
    }
    default:
        return;
    }
}

// N64 0x800CB054: state 0x3A, a ground grapple on a downed opponent (0x3B).
// No Mercy: state_46_ground_grapple_approach (0x80136240). Eight steps where No Mercy has nine, and a
// different order:
// - step 0 is 3898 / 4025 (flags_hi 0x2000000) with no anim_pick;
// - the place is 130 at its head or 150 at its feet (no sitting cases, no 80 / 110 / 140), along the
//   opponent's facing; the end is picked by the angle in 0x800F9B14 (facing to the opponent);
// - the walk turns toward that angle with flags_hi 0x01 on arrival and has no crouch animation;
// - at the place A with a d-pad direction (or flags_lo 0x09) starts the drag (step 5, the distance and
//   angle kept at 0x800EB578, 16 bytes a slot), else the move (step 3, ground_grapple_start: the
//   reversal or the move, with move_use_count);
// - there is no 0x36 / 0x37 flip and no move_event: step 4 follows to the end, hits on its last frame
//   and leaves through move_chain_check or the settle (0x2B);
// - the drag turns 11 a step with the d-pad 227-1820 off the facing, places the attacker straight on
//   the kept point and has no 2.0 push.
// Steps:
// - Step 0: the walk animation (3898 or 4025).
// - Step 1, the place: ground_side 0x02 when it lies face down (flags_lo 0x200000), 0x01 at its head;
//   130 or 150 along it; ground_approach_plan.
// - Step 2: walks there (ground_approach_step) and turns to it; at the end the drag (step 5) or step 3.
// - Step 3: ground_grapple_start: the reversal (state_flags 0x02) or the move (0x01), step 4.
// - Step 4: follows; the hit one frame from the end; at the end move_chain_check or the settle (0x2B).
// - Step 5, the lift: 4040 at its head or 4048 at its feet, + 16 face down; then + 2.
// - Step 6, the drag: A held keeps it, the d-pad turns the pair; the opponent escaping (0x10) or A
//   released (0x08) ends it (state_flags 0x20) with animation + 4.
// - Step 7: at the end the settle (0x2B).
void state_3A_ground_grapple_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    // 0x800FACF8: the approach plan of each slot, 48 bytes (three points 16 bytes apart; No Mercy keeps
    // them in the record, approach_pts). 0x800EB578: the drag's distance (+4) and angle (+0xC), 16 bytes a
    // slot (No Mercy's 0x80159460, 24 bytes).
    switch (w->state_step) {
    case 0: {
        s32 anim = (w->flags_hi & flags_hi::FromCrouch) ? 3898 : 4025;
        wrestler_set_anim(w, (s16)anim, 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        if (o->flags_lo & flags_lo::FaceDown)  // face down
            w->ground_side |= 2;
        // 0x800F9B14: an s32 angle (No Mercy's facing_to_opponent).
        s32 angle_gap = abs_i(angle_diff(o->facing, mem_s32(A_FACING_TO_OPPONENT)));
        if ((o->flags_lo & flags_lo::FaceDown) ? !(angle_gap < 1025) : angle_gap < 1024)
            w->ground_side |= 1;  // at its head
        f32 along = (w->ground_side & 1) ? -130.0f : 150.0f;
        if (o->flags_lo & flags_lo::FaceDown)
            along = -along;
        // ? offset.y is never written (stack contents in the original); point_at_offset reads x and z only.
        Vec3 offset = {0.0f, 0.0f, along};
        // ? point_at_offset writes x and z only; target.y is stack contents in the original.
        Vec3 target = {0.0f, 0.0f, 0.0f};
        point_at_offset(&o->pos, &offset, o->facing, &target);
        ground_approach_plan(o, w, &target, A_APPROACH_PTS + 48u * (u32)(s32)(s8)g_cur_slot);
        w->state_step = (s16)(w->state_step + 1);
    }
        [[fallthrough]];  // into the walk
    case 2: {
        u32 plan = A_APPROACH_PTS + 48u * (u32)(s32)(s8)g_cur_slot;
        keep_in_bounds_pair_c(w, o, 4.0f, plan, 0xFFFFE);
        s32 done = (s8)ground_approach_step(w, A_APPROACH_PTS + 48u * (u32)(s32)(s8)g_cur_slot);
        // flags_on_arrive: hi word 0x1, lo word 0 (flags_hi 0x01).
        done = (s16)(done + (s8)wrestler_turn_toward(w, mem_s32(A_FACING_TO_OPPONENT), 341, 0x100000000ull));
        if (done != 2)
            return;
        if (w->anim_frames_left > 0)
            return;
        w->flags_lo |= flags_lo::RunAgain;  // rerun the state this frame
        if ((w->flags_lo & flags_lo::Noncombatant) || ((g_cur_buttons & btn::A) && (g_cur_buttons & btn::DPad))) {
            // The drag: the distance and angle from the opponent to this wrestler, kept.
            u32 drag[4];  // the callee's 16-byte record, copied into the slot's entry at 0x800EB578
            vec_xz_dist_angle(&o->pos, &w->pos, drag);
            for (u32 i = 0; i < 4; i++)
                mem_w32(0x800EB578 + 16u * (u32)(s32)(s8)g_cur_slot + 4 * i, drag[i]);
            w->state_step = 5;
            return;
        }
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 3:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (ground_grapple_start(w, o)) {
            w->state_flags |= 2;  // reversed
            wrestler_set_anim(w, move_anim_id(o, 1), 2);
            return;
        }
        w->state_flags |= 1;
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        move_use_count(w);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 4:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left == 1)
            apply_damage(w, w, o);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        if (move_chain_check(w, g_cur_opponent))
            return;
        w = g_cur_wrestler;
        w->pair_slot = -1;
        w->flags_lo &= (u32)~flags_lo::PairLeader;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    case 5: {
        w->state_flags |= 4;
        u8 side = w->ground_side;
        s32 anim = (side & 1) ? 4040 : 4048;
        if (side & 2)
            anim += 16;
        wrestler_set_anim(w, (s16)anim, 0);
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (s16)((u16)w->anim_id + 2), 0);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 6: {
        u16 opponent_flags = o->state_flags;
        if (!(opponent_flags & 0x18)) {
            if (!(g_cur_buttons & btn::A)) {
                o->state_flags = (u16)(opponent_flags | 8);  // A released
            } else {
                u32 drag_rec = 0x800EB578 + 16u * (u32)(s32)(s8)g_cur_slot;
                s16 dpad = (s16)dpad_dir8(g_cur_buttons);
                if (dpad != 0) {
                    // 0x800E3CFC: s32 angles by d-pad direction 1-8 (No Mercy's A_DPAD_ANGLES).
                    s32 turn_gap = angle_diff(g_cur_wrestler->facing, mem_s32(A_DPAD_ANGLES + 4u * (u32)(s32)dpad));
                    if (!(abs_i(turn_gap) < 227) && abs_i(turn_gap) < 1821) {
                        s32 turn = turn_gap >= 0 ? 11 : -11;
                        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, turn);
                        g_cur_opponent->facing = angle_add(g_cur_opponent->facing, turn);
                        mem_w32(drag_rec + 0xC, (u32)angle_add(mem_s32(drag_rec + 0xC), turn));
                    }
                }
                // ? offset.y is never written (stack contents in the original); point_at_offset reads x and z only.
                Vec3 offset = {0.0f, 0.0f, mem_f32(drag_rec + 4)};
                // Writes the attacker's x and z straight onto the kept point.
                point_at_offset(&g_cur_opponent->pos, &offset, mem_s32(drag_rec + 0xC), &g_cur_wrestler->pos);
            }
        }
        w = g_cur_wrestler;
        if (!(w->anim_frames_left > 0)) {
            if (g_cur_opponent->state_flags & 0x18) {
                w->state_flags |= 0x20;
                wrestler_set_anim(w, (s16)((u16)w->anim_id + 4), 1);
                g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            } else {
                wrestler_restart_anim(w, w->anim_id, 1);
            }
        }
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 0xFFFFE);
        return;
    }
    case 7:
        keep_in_bounds_pair(w, o, 1.0f, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        w->pair_slot = -1;
        w->flags_lo &= (u32)~flags_lo::PairLeader;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800CB878: state 0x3B, taken in a ground grapple (paired with 0x3A).
// No Mercy: state_47_ground_grappled (0x80136AA8). What differs:
// - flags_hi 0x10 only in steps 0-1 (No Mercy sets its flags every frame).
// - The animations come from move_anim_id.
// - The reversal is wrestler_pair_set_state_move(0x3A, 0x3B) with steps 4 / 2, move_stat_count(w, 0) and
//   move_use_count (no stats_count).
// - Step 2 follows at 8.0 and at its end calls wrestler_settle_pose and move_aftermath_check (no
//   move_event).
// - Step 5 calls anim_end_apply, and lies down in 0x2C or settles in 0x2B (flags_hi
//   0x800000).
// Steps:
// - Step 0: lying_anim_settle.
// - Step 1: the one try (ground_grapple_defend), then by the attacker's state_flags: 0x01 its move
//   animation 1, step 2; 0x02 reversed, the pair the other way; 0x04 the drag, its animation + 1, step 3.
// - Step 2: follows; at the end the aftermath.
// - Step 3: the attacker's animation + 1.
// - Step 4, being dragged: recover_tick_ground gets it free (state_flags 0x10).
// - Step 5: at the end, state_flags 0x08 lying (0x2C step 1), else the settle (0x2B).
void state_3B_ground_grapple_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 1: {
        w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        w->flags_hi |= flags_hi::Busy;
        ground_grapple_defend(w, o, g_cur_pressed);
        o = g_cur_opponent;
        u16 attacker_flags = o->state_flags;
        if (attacker_flags & 1) {
            s16 anim = move_anim_id(o, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 6);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        } else if (attacker_flags & 2) {  // reversed
            wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 6);
            wrestler_pair_set_state_move(g_cur_wrestler, state::GroundGrappleAttacker, g_cur_opponent, state::GroundGrappleDefender);
            g_cur_wrestler->state_step = 4;
            g_cur_opponent->state_step = 2;
            move_stat_count(g_cur_wrestler, 0);
            move_use_count(g_cur_wrestler);
        } else if (attacker_flags & 4) {  // the drag
            wrestler_set_anim(g_cur_wrestler, (s16)((u16)o->anim_id + 1), 6);
            g_cur_wrestler->state_step = 3;
        }
        return;
    }
    case 2:
        pair_follow(w, g_cur_opponent, nullptr, 8.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(g_cur_wrestler);
        move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
        return;
    case 3:
        keep_in_bounds_pair(w, g_cur_opponent, 4.0f, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (s16)((u16)g_cur_opponent->anim_id + 1), 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 4:
        if (recover_tick_ground(w, g_cur_pressed, mem_s8(A_CUR_STICK_PUSHED)))  // 0x800FAF78: the s8 input byte
            g_cur_wrestler->state_flags |= 0x10;  // free
        w = g_cur_wrestler;
        if (!(w->anim_frames_left > 0)) {
            if (g_cur_opponent->state_flags & 0x20) {
                wrestler_set_anim(w, (s16)((u16)g_cur_opponent->anim_id + 1), 1);
                g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            } else {
                wrestler_restart_anim(w, w->anim_id, 1);
            }
        }
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        return;
    case 5:
        keep_in_bounds_pair(w, g_cur_opponent, 4.0f, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w = g_cur_wrestler;
        if (w->state_flags & 8) {
            wrestler_set_state_now(w, state::LyingDown);
            g_cur_wrestler->state_step = 1;
        } else {
            w->flags_hi |= flags_hi::SettleGetUp;
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        }
        return;
    default:
        return;
    }
}

// N64 0x800CBD5C: a press of A, B, L or R by the one being taken (not when only the attacker has
// flags_lo 0x80000, nor with flags_lo 0x09) gets one try, ground_side 0x04 on the attacker:
// chance_roll kind 0 is a reversal, 0x08.
// No Mercy: ground_grapple_defend (0x80136FBC). Same tests, on flags_lo 0x80000 (No Mercy's
// FinisherMode) and flags_lo 0x09 (No Mercy's role_flags 0x01); an addressed function here, not static.
void ground_grapple_defend(Wrestler *w, Wrestler *o, u16 pressed) {
    if (!(w->flags_lo & flags_lo::FinisherMode) && (o->flags_lo & flags_lo::FinisherMode))
        return;
    if (w->flags_lo & flags_lo::Noncombatant)
        return;
    u8 side = o->ground_side;
    if ((side & 4) || !(pressed & (btn::A | btn::B | btn::L | btn::R)))  // A, B, L, R
        return;
    o->ground_side = (u8)(side | 4);
    if (chance_roll(w, nullptr, 0))
        o->ground_side |= 8;
}

// N64 0x800D2C68: keep_in_bounds for a wrestler walking an approach curve: pts3 (the N64 address of
// its three control points, 16 bytes apart) are moved with it.
// No Mercy: keep_in_bounds_pair_c (0x8012CA34). No difference found (the points are an RDRAM plan
// here, not a record field).
u32 keep_in_bounds_pair_c(Wrestler *w, Wrestler *other, f32 scale, u32 pts3, u32 joints) {
    return keep_in_bounds(w, other, nullptr, scale, nullptr, pts3, 0, 0, joints, 1);
}

// N64 0x800D7690: the mash counter, per slot (s16 arrays: presses 0x800F9810, raw presses 0x800F9818,
// the cooldown 0x800F9820).
// No Mercy: mash_count (0x80132C30). What differs:
// - s16 arrays indexed by the s8 slot.
// - The pin states are 0x39 / 0x3F and the ground grapple 0x3B.
// - The pin's thresholds are 3 / 2 at the referee's count 0 / 1, at count 2 1 (or 0 once the count's
//   clock is 16), with no 4 return; a count outside 0-2 leaves the threshold in the caller's t1 (0 from
//   the pin defender, the only caller in those states).
// Ops:
// - op 0: resets.
// - op 1: counts a press of A / B / L / R once the cooldown is 2 or more, toward a threshold by state;
//   returns 2 below it, else 1 (3 at threshold 0) with the count reset.
// - op 2: counts raw presses (returns 2 on one).
// - op 3: returns them.
s32 mash_count(Wrestler *w, u16 pressed, s16 op) {
    s32 slot = (s8)w->slot;
    u32 count_at = 0x800F9810 + 2u * (u32)slot;
    u32 raw_at = 0x800F9818 + 2u * (u32)slot;
    u32 cooldown_at = 0x800F9820 + 2u * (u32)slot;
    if (op == 1) {
        s16 cooldown = mem_s16(cooldown_at);
        if (cooldown < 2) {
            mem_w16(cooldown_at, (u16)(cooldown + 1));
            return 0;
        }
        if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))  // A, B, L, R
            return 0;
        mem_w16(cooldown_at, 0);
        mem_w16(count_at, (u16)(mem_u16(count_at) + 1));
        s32 limit;
        s16 current_state = w->state;
        if (current_state == state::PinDefender || current_state == state::PinFromMoveDefender) {
            // 0x800FAF60: three s16 a slot (No Mercy's A_PIN_COUNTS): +2 the referee's count, +4 its clock.
            s16 ref_count = mem_s16(0x800FAF62 + 6u * (u32)slot);
            if (ref_count == 1)  // the original compares with op (1 here)
                limit = 2;
            else if (ref_count == 0)
                limit = 3;
            else if (ref_count == 2)
                limit = mem_s16(0x800FAF64 + 6u * (u32)slot) < 16 ? 1 : 0;
            else
                // The original leaves the threshold in t1 as the caller set it. The one op-1 caller in
                // 0x39 / 0x3F is state_39_pin_defender_body step 1 (0x800CAA70), which zeroes t1 (0x800CAA5C,
                // the high word of its flags_hi OR) just before the call: threshold 0, so return 3.
                limit = 0;
        } else if (current_state == state::GroundGrappleDefender) {
            limit = 8;
        } else {
            limit = 4;
        }
        if (mem_s16(count_at) < (s16)limit)
            return 2;
        mem_w16(count_at, 0);
        return (s16)limit == 0 ? 3 : 1;
    }
    if (op == 0) {
        mem_w16(count_at, 0);
        mem_w16(raw_at, 0);
        mem_w16(cooldown_at, 2);
        return 0;
    }
    if (op == 2) {
        if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))  // A, B, L, R
            return 0;
        mem_w16(raw_at, (u16)(mem_u16(raw_at) + 1));
        return 2;
    }
    if (op == 3)
        return mem_s16(raw_at);
    return 0;
}

// N64 0x800D7894: the time down (+0x18) counts down one, and one more when the mash counter reaches its
// threshold (every 4 counted presses in the states that call this). Returns 1 once it is below 0.
// No Mercy: recover_tick (0x80132E24). No difference found.
u8 recover_tick(Wrestler *w, u16 pressed) {
    w->escape = (s16)((u16)w->escape - 1);
    if ((s16)mash_count(w, pressed, 1) == 1)
        w->escape = (s16)((u16)w->escape - 1);
    return (u8)((u32)(s32)w->escape >> 31);
}

// N64 0x800DA8D0: 1 when another wrestler whose opponent this is dives at it: a dive state 0x6B-0x6D
// in its flight (step 2-3), dive_flags 0x02 and not 0x01; that diver gets dive_flags 0x10.
// No Mercy: wait_for_diver (0x80138E90). No difference found (the states are 107-109 here).
s32 wait_for_diver(Wrestler *w) {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)  // No Mercy's roster_id: an empty slot
            continue;
        if (o->opponent != (s8)w->slot)
            continue;
        // 0x6B-0x6D dive
        if (o->state >= state::TurnbuckleDiveMove279 || o->state < state::TurnbuckleDiveMoves256And257)
            continue;
        u8 dive_flags = o->dive_flags;
        if (!(dive_flags & dive_flags::DownedTargetDive))
            continue;
        if ((u32)((u32)(u16)o->state_step - 2) >= 2)
            continue;
        if (!(dive_flags & dive_flags::ReachCut)) {
            o->dive_flags = (u8)(dive_flags | dive_flags::TargetKeptDown);
            return 1;
        }
    }
    return 0;
}

// N64 0x800A26AC: state 0x2D, dazed on its feet: walkable (slowly) and timed-pressable in the ring;
// on the apron leaning on the ropes facing in. The time down ends it, then the shake-off animation
// runs out into state 0x2B.
// No Mercy: state_32_dazed (0x800E848C). What differs:
// - walk_step with flag 1 (an eighth of the step, no walk animation).
// - The match-over test reads flags_lo 0x4000 (won the fall).
// - Step 2 does not run move_event but waits for the animation to end (anim_frames_left <= 0), then
//   anim_end_apply and state 0x2B.
// - The apron is flags_lo 0x80.
// Steps:
// - Step 0: flags_hi 0x10; on the apron 3932 (mode 0) facing the side's inward angle, else the dazed
//   idle 3930 (mode 1).
// - Step 1: in the ring, walk_step and timed_press_check; match over (0x800FADCF 0x40) and won the
//   fall: the wake-up at once. Else recover_tick; with the input byte (0x800FAF78) set the time down
//   stays at 0; else the wake-up: 3933 (mode 0) on the apron, 3931 (mode 3) in the ring.
// - Step 2: in the ring timed_press_check; at the animation's end state 0x2B.
void state_2D_dazed() {
    wrestler_slide(g_cur_wrestler, 4.0f);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->flags_hi |= flags_hi::Busy;
        w->flags_lo |= 0;  // the asm writes flags_lo back unchanged (its 64-bit flag or)
        if (w->flags_lo & flags_lo::OnApron) {  // on the apron
            wrestler_set_anim(w, 3932, 0);
            w = g_cur_wrestler;
            // The facing in from the side (s32 per side at 0x800E3CA0; No Mercy's A_SIDE_IN_ANGLES).
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone);
        } else {
            wrestler_set_anim(w, 3930, 1);
        }
        g_cur_wrestler->state_step++;
        return;
    case 1:
        if (!(w->flags_lo & flags_lo::OnApron)) {  // not on the apron
            walk_step(w, g_cur_opponent, g_cur_buttons, 1, mem_s32(A_OPP_DISTANCE));
            timed_press_check(g_cur_wrestler, g_cur_buttons, g_cur_pressed, 1);
        }
        w = g_cur_wrestler;
        // 0x800FADCF bit 0x40: the match is over (No Mercy's g_match_flags[1] 0x40); flags_lo 0x4000: won
        // the fall.
        if ((mem_u8(0x800FADCF) & match_flags1::MatchOver) && (w->flags_lo & flags_lo::WonFall)) {
            if (w->flags_lo & flags_lo::OnApron)
                wrestler_set_anim(w, 3933, 0);
            else
                wrestler_set_anim(w, 3931, 3);
            g_cur_wrestler->state_step++;
            return;
        }
        if (!recover_tick(w, g_cur_pressed))
            return;
        // 0x800FAF78: an s8 input byte (No Mercy's ctx->stick_pushed): the time down stays at 0.
        if (mem_s8(A_CUR_STICK_PUSHED) != 0) {
            g_cur_wrestler->escape = 0;
            return;
        }
        w = g_cur_wrestler;
        if (w->flags_lo & flags_lo::OnApron)
            wrestler_set_anim(w, 3933, 0);
        else
            wrestler_set_anim(w, 3931, 3);
        g_cur_wrestler->state_step++;
        return;
    case 2:
        if (!(w->flags_lo & flags_lo::OnApron))
            timed_press_check(w, g_cur_buttons, g_cur_pressed, 1);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800A2D18: state 0x34, R at an opponent slumped in the corner, pulling it out (3844, the pair
// placed by pair_scripted_place): runs its body.
// No Mercy: state_3A_pull_down (0x8010E5C8). The handler only calls the body (Revenge's
// state_34_corner_pull_down_attacker_body, 0x800C9970), which does the same with one animation.
void state_34_corner_pull_down_attacker() {
    state_34_corner_pull_down_attacker_body();
}

// N64 0x800A2D34: state 0x35, the corner-slumped wrestler pulled out by 0x34 (3845): runs its body.
// No Mercy: state_3B_pair_receiver (0x8010E660). The handler only calls the body (Revenge's
// state_35_corner_pull_down_defender_body, 0x800C9A34), which has a fixed animation and no move events.
void state_35_corner_pull_down_defender() {
    state_35_corner_pull_down_defender_body();
}

// N64 0x800A2D50: state 0x36, the cover from standing: runs its body.
// No Mercy: state_42_cover_from_standing (0x80112FE0). The handler only calls the body (Revenge's
// state_36_cover_from_standing_body, 0x800C9B5C).
void state_36_cover_from_standing() {
    state_36_cover_from_standing_body();
}

// N64 0x800A2D88: state 0x38, the pin attacker: runs its body.
// No Mercy: state_44_pin_attacker (0x80113474). The handler only calls the body (Revenge's
// state_38_pin_attacker_body, 0x800CA2FC), which state 0x3E also calls.
void state_38_pin_attacker() {
    state_38_pin_attacker_body();
}

// N64 0x800A2E30: state 0x3E, the pin after a move: runs the pin attacker's body.
// No Mercy: state_44_pin_attacker (0x80113474), which No Mercy's 0x4A also runs. The handler only
// calls the body (Revenge's state_38_pin_attacker_body, 0x800CA2FC), as state 0x38 does.
void state_3E_pin_from_move_attacker() {
    state_38_pin_attacker_body();
}

// N64 0x800A3364: state 0x42, getting up: runs its body.
// No Mercy: state_4E (0x8013F9DC). The handler only calls the body (Revenge's
// state_42_crouch_after_get_up_body, 0x800E09DC).
void state_42_crouch_after_get_up() {
    state_42_crouch_after_get_up_body();
}

// N64 0x800A4D74: state 0x5F, the L evade: a backward dodge (3770), count_timer counting its frames;
// one frame before its end, state 0x2B. Step 2 (set from outside) plays 3771 the same way.
// No Mercy: state_6B_grapple_evade (0x800EA3CC). What differs:
// - Bounds at 1.0, not 2.0.
// - One animation (no trait bit choice).
// - No move_event: at anim_frames_left 1 anim_end_apply and state 0x2B.
// - A second pair of steps (2: 3771, 3: the same end), set by grapple_attempt_resolve when the evade
//   dodges a grapple attempt (No Mercy has the state 0x6C for that).
void state_5F_grapple_evade() {
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 3770, 3);
        w = g_cur_wrestler;
        w->count_timer = 0;
        w->state_step++;
        return;
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if (w->anim_frames_left != 1)
            return;
        break;
    case 2:
        // Set by grapple_attempt_resolve: a grapple attempt was dodged.
        wrestler_set_anim(w, 3771, 3);
        g_cur_wrestler->state_step++;
        return;
    case 3:
        if (w->anim_frames_left != 1)
            return;
        break;
    default:
        return;
    }
    anim_end_apply(w);
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
}

// N64 0x800A5F34: state 0x83, spinning a dazed opponent (L next to a dazed 0x2D): the opponent is
// given a facing to end on (away if it faces this wrestler, else toward it) and the way round picks
// 3934 / 3935; this wrestler turns to face it over 6 frames. One frame before the animation's end, or
// once the opponent has left 0x84, it unpairs and goes to 0x2B.
// No Mercy: state_97_spin_dazed (0x800EAAE4). What differs:
// - keep_in_bounds_self (1.0) instead of state_bounds.
// - No move_event: the end is anim_frames_left 1 or the opponent out of state 0x84, then pair_slot -1,
//   flags_lo 0x40000000 (grapple lead) cleared, anim_end_apply and state 0x2B.
void state_83_spin_dazed_opponent_attacker() {
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    switch (g_cur_wrestler->state_step) {
    case 0: {
        Wrestler *o = g_cur_opponent;
        // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent).
        s32 end_facing;
        if (abs_i(angle_diff(mem_s32(A_FACING_TO_OPPONENT), o->facing)) < 1024)
            end_facing = angle_add(mem_s32(A_FACING_TO_OPPONENT), 2048);
        else
            end_facing = mem_s32(A_FACING_TO_OPPONENT);
        o = g_cur_opponent;
        o->turn_step = end_facing;
        s32 turn_to_end = angle_diff(end_facing, o->facing);
        wrestler_set_anim(g_cur_wrestler, turn_to_end >= 0 ? 3935 : 3934, 3);
        Wrestler *w = g_cur_wrestler;
        s32 turn = angle_diff(mem_s32(A_FACING_TO_OPPONENT), w->facing) / 6;
        w = g_cur_wrestler;
        w->count_timer = 0;
        w->state_step++;
        w->turn_step = turn;
    }
        [[fallthrough]];
    case 1: {
        Wrestler *w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 7)
            g_cur_wrestler->facing = angle_add(w->facing, w->turn_step);
        w = g_cur_wrestler;
        if (w->anim_frames_left != 1 && g_cur_opponent->state == state::SpinDazedOpponentDefender)
            return;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFF;  // the asm writes flags_hi back unchanged (its 64-bit flag and)
        w->flags_lo &= (u32)~flags_lo::PairLeader;  // grapple lead
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    }
    default:
        return;
    }
}

// N64 0x800D7128: plans the walk to a spot beside a lying opponent as a quadratic curve (the planning
// half of No Mercy's ground_approach_plan; the advancing half is ground_approach_step, 0x800D732C).
// No Mercy: ground_approach_plan (0x80132374). What differs:
// - Planning only (no `advance` argument).
// - The opponent and the walker are passed, not a context.
// - The three points are 16 bytes apart in a per-slot record in RDRAM (`plan`, 0x800FACF8 + 48 * slot)
//   and get no y (No Mercy sets the walker's height).
// - t and the step are per-slot globals (0x800F97F0 / 0x800F9800); the speed table is 0x800E3E20.
// The plan:
// - With the opponent at O, the walker at W and the spot at T: B (plan +16) lies at the mean of |OW|
//   and |OT| from O along the angle half-way between them; A (plan +0) at |BW| beyond W along B -> W;
//   C (plan +32) at |BT| beyond T along B -> T.
// - The step per frame is 1 / ((|BW| + |BT|) * the factor for how far the walker must turn, per 113
//   units / 6); t starts at 0. Returns the number of frames.
s16 ground_approach_plan(Wrestler *o, Wrestler *w, Vec3 *target, u32 plan) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } seg;  // sp+16: vec_xz_dist_angle's out record
    // sp+16 is also the offset passed to point_at_offset: x 0, z set, y the distance left there
    // (point_at_offset reads x and z only).
    Vec3 offset;
    Vec3 point = {0.0f, 0.0f, 0.0f};  // host copy of a plan point: point_at_offset writes x and z only

    vec_xz_dist_angle(&o->pos, &w->pos, &seg);
    f32 walker_dist = seg.distance;
    s32 walker_angle = seg.angle;
    vec_xz_dist_angle(&o->pos, target, &seg);
    offset.x = 0.0f;
    offset.y = seg.distance;
    offset.z = (f32)((f64)(walker_dist + seg.distance) * 0.5);
    s32 half_turn = angle_diff(walker_angle, seg.angle) / 2;
    point_at_offset(&o->pos, &offset, angle_add(seg.angle, half_turn), &point);
    mem_wf32(plan + 16, point.x);  // B
    mem_wf32(plan + 24, point.z);

    Vec3 middle = {mem_f32(plan + 16), mem_f32(plan + 20), mem_f32(plan + 24)};
    vec_xz_dist_angle(&middle, &w->pos, &seg);
    f32 total = seg.distance;
    s32 back_angle = angle_add(seg.angle, 2048);
    offset.x = 0.0f;
    offset.y = seg.distance;
    offset.z = seg.distance;
    point_at_offset(&w->pos, &offset, seg.angle, &point);
    mem_wf32(plan + 0, point.x);  // A
    mem_wf32(plan + 8, point.z);

    // B again (unchanged since it was read).
    vec_xz_dist_angle(&middle, target, &seg);
    total = total + seg.distance;
    s32 turn_band = abs_i(angle_diff(back_angle, seg.angle)) / 113;
    offset.x = 0.0f;
    offset.y = seg.distance;
    offset.z = seg.distance;
    point_at_offset(target, &offset, seg.angle, &point);
    mem_wf32(plan + 32, point.x);  // C
    mem_wf32(plan + 40, point.z);

    // f32 per 113 units of turn at 0x800E3E20 (No Mercy's T_APPROACH_SPEED); the index is not checked.
    f32 duration = (f32)((f64)(total * mem_f32(0x800E3E20 + 4 * (s32)(s16)turn_band)) * 0.16666666666666666);
    f64 step = 1.0 / (f64)duration;
    f64 frames = (f64)duration + 1.0;
    s32 slot = (s8)g_cur_slot;
    mem_w32(A_APPROACH_T + 4 * slot, 0);  // t (No Mercy's approach_t), f32 0
    s16 frame_count = (s16)(s32)frames;
    mem_wf32(A_APPROACH_DT + 4 * slot, (f32)step);  // the step of t (No Mercy's approach_dt)
    return frame_count;
}

// N64 0x800D7984: one recovery tick for a wrestler held down: the time down (escape) counts down one,
// and one more when the mash counter reaches its threshold (every 8 counted presses in state 0x3B, the
// only caller); then 3 times in 4 (chance_check(750)) it gets one back. Returns 1 once it
// is out (escape 0 or below), unless stick_pushed holds it down: then escape is cleared and it returns 0.
// No Mercy: recover_tick_ground (0x80132E7C). The recover_tick step is inlined here (the same code as
// Revenge's recover_tick, 0x800D7894), not called; otherwise no difference found.
u8 recover_tick_ground(Wrestler *w, u16 pressed, s8 stick_pushed) {
    w->escape = (s16)((u16)w->escape - 1);
    if ((s16)mash_count(w, pressed, 1) == 1)
        w->escape = (s16)((u16)w->escape - 1);
    if (chance_check(750))
        w->escape = (s16)((u16)w->escape + 1);
    if (w->escape > 0)
        return 0;
    if (stick_pushed != 0) {
        w->escape = 0;
        return 0;
    }
    return 1;
}

// N64 0x800E13F8: picks the get-up (stance) animation and stores it in the slot's s16 at 0x800F98D8,
// which the turn code (0x800E1560) reads. Returns it.
// No Mercy: get_up_anim (0x8013FEF4). Ids, conditions and the output differ:
// - Revenge writes the id to a per-slot table (and returns it) where No Mercy only returns it.
// - Finisher mode (flags_lo 0x80000) picks 3901 / 3902 by flags_lo 0x200000, 2 less with attrs flag
//   +0x3C 0x800000; otherwise the variant goes by the slot's 0x800FAF50 value and health_eff, + 6 with
//   flags_lo 0x200000.
// - The state test is written the other way round, to the same effect: No Mercy computes the variant only
//   in 0x4F (get-up), here only state 66 (0x42, No Mercy's 0x4E crouch) skips it, so 0x43 gets it.
// The pick:
// - Finisher mode (flags_lo 0x80000): 3902 with flags_lo 0x200000, else 3901; 2 less when the attrs
//   record's flags (+0x3C) have 0x800000.
// - Otherwise heat = the slot's s16 at 0x800FAF50 (0 in state 66): 22 or more + 2, 15-21 + 1; below 15
//   by health_eff (255 in state 66): 128 or more + 0, 64-127 + 1, below 64 + 2. Base 3885, + 6 with
//   flags_lo 0x200000.
s16 get_up_anim(Wrestler *w) {
    s32 anim;
    // The asm also tests flags_hi with a mask of 0 (the high half of a 64-bit test); it never passes.
    if (w->flags_lo & flags_lo::FinisherMode) {
        anim = (w->flags_lo & flags_lo::FaceDown) ? 3902 : 3901;
        // attrs holds an N64 address; its 64-bit flags at +0x38 (high word tested with 0, never set)
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x800000)
            anim -= 2;
    } else {
        s32 variant;
        // s16 per slot at 0x800FAF50 (No Mercy's last_damage); the slot is not checked
        s16 heat = 0;
        if (w->state != state::CrouchAfterGetUp)  // 0x42 (No Mercy's 0x4E)
            heat = mem_s16(A_LAST_HEALTH_CHANGE + (u32)((s32)(s8)w->slot * 2));
        if (heat < 15) {
            s16 health = 255;
            if (w->state != state::CrouchAfterGetUp)
                health = wrestler_health_eff(w);
            if (!(health < 128))
                variant = 0;
            else if (health < 64)
                variant = 2;
            else
                variant = 1;
        } else if (heat < 22) {
            variant = 1;
        } else {
            variant = 2;
        }
        anim = variant + 3885;
        if (w->flags_lo & flags_lo::FaceDown)
            anim = variant + 3885 + 6;
    }
    // s16 per slot at 0x800F98D8: the stance animation; the slot is not checked
    mem_w16(A_STANCE_ANIM + (u32)((s32)(s8)w->slot * 2), (u16)anim);
    return (s16)anim;
}

// N64 0x800A15C0: state 0x21 (getup attack by name): calls its body, state_21_get_up_attack_body
// (0x800C61D8).
// No Mercy: state_25_getup_attack (0x80123A78).
void state_21_get_up_attack() {
    state_21_get_up_attack_body();
}

// N64 0x800A2CA8: handler of state 0x30, turning a downed opponent over; only calls its body,
// state_30_flip_downed_opponent_attacker_body (0x800C8188). No Mercy: state 0x36 (0x80111AF0).
// No Mercy: state_36_flip_downed_opponent_attacker (0x80111AF0).
void state_30_flip_downed_opponent_attacker() {
    state_30_flip_downed_opponent_attacker_body();
}

// N64 0x800A2D6C: handler of state 0x37; only calls its body, state_37_pin_start_defender_body.
// No Mercy: state_43_pin_start (0x80113308).
void state_37_pin_start_defender() {
    state_37_pin_start_defender_body();
}

// N64 0x800A3380: handler of state 0x43; only calls its body, state_43_get_up_body (0x800E0D60).
// No Mercy: state_4F_get_up (0x8013FBB8).
void state_43_get_up() {
    state_43_get_up_body();
}

// N64 0x800A6B2C: state 0x91, a pose chosen by the d-pad held (no setter found in the match code; most likely a
// leftover test).
// - Step 0: pos.x, pos.z and the facing zeroed; animation 6223, or 4932 (left 0x200), 4933 (right 0x100),
//   4191 (up 0x800), 4192 (down 0x400), the last of these held winning.
// - Step 1: at the animation's end, stand.
void state_91_unused_test_pose() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        u16 buttons = g_cur_buttons;
        s32 anim = 6223;
        w->pos.x = 0.0f;  // stored as the word 0
        w->pos.z = 0.0f;  // stored as the word 0
        w->facing = 0;
        if (buttons & btn::DLeft)
            anim = 4932;
        if (buttons & btn::DRight)
            anim = 4933;
        if (buttons & btn::DUp)
            anim = 4191;
        if (buttons & btn::DDown)
            anim = 4192;
        wrestler_set_anim(w, anim, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_state_now(w, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x800B6DEC: how long w takes to recover (frames), by kind, from health, spirit and the slot tables;
// never below 0. `o` is read by kinds 1, 3, 5 and 6.
// - Kind 0 (down): 0 with flags_lo 0x80000; else 180 + 3 x heat (0x800FAF50) - (health + spirit) / 2 -
//   80 x the +0x40 word; x 1.5 in match type 0x02000000 with flags_lo 0x100; x 0.65 with flags_lo 0x80.
// - Kind 1: (o's spirit / 4 + 110) + 3 x w's pins taken (0x800FADD2), as u16 halves, - (health_eff + spirit
//   / 2); 87 when that is 90 or more and w's spirit is 90 or more.
// - Kind 2: 0 with flags_lo 0x80000; else 100 - (spirit / 2 + health / 4).
// - Kind 3: 60 with flags_lo 0x80000; else the shared tail.
// - Kind 4: 0 with flags_lo 0x80000; else 180 - (spirit / 2 + health / 4), but 0 with count-outs on and
//   fewer than 6 counts left (0x800FACE8).
// - Kinds 5 and 6: 0 with flags_lo 0x80000; else the shared tail.
// - Shared tail: ((o's spirit / 2 + 300) - (health + w's spirit / 4)) / 2.
// No Mercy: escape_time (0x8011241C).
s16 escape_time(Wrestler *w, Wrestler *o, s32 kind) {
    s32 frames;  // a3
    switch ((s16)kind) {
    case 0: {
        if (w->flags_lo & flags_lo::FinisherMode)
            return 0;
        // s16 per slot at 0x800FAF50 (No Mercy's last_damage); the slot (lb) is not checked
        s32 base = mem_s16(A_LAST_HEALTH_CHANGE + 2u * (u32)(s32)(s8)w->slot) * 3 + 180;
        s32 vitality = ((s32)w->health + (s32)w->spirit) / 2;
        s32 down_penalty = (s32)w->down_count * 80;
        s32 value = base - vitality - down_penalty;  // a2
        frames = value;
        // lhu: 0x02000000 of the word
        if (((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) && (w->flags_lo & flags_lo::OnFloor))
            frames = (s32)((f64)(s32)(s16)value * 1.5);
        if (w->flags_lo & flags_lo::OnApron)
            frames = (s32)((f64)(s32)(s16)frames * 0.65);
        break;
    }
    case 1: {
        u16 opp_part = (u16)(o->spirit / 4 + 110);  // stored with sh, read back with lhu
        // u16 per slot at 0x800FADD2: pins taken; the slot (lb) is not checked
        u16 pins_part = (u16)(mem_s16(A_PINS_TAKEN + 2u * (u32)(s32)(s8)w->slot) * 3);
        s32 health_eff = wrestler_health_eff(w);
        s32 own_part = health_eff + w->spirit / 2;
        frames = (s32)opp_part + (s32)pins_part - own_part;
        if ((s16)frames < 90)
            break;
        if (w->spirit >= 90)
            frames = 87;
        break;
    }
    case 2:
        if (w->flags_lo & flags_lo::FinisherMode)
            return 0;
        frames = 100 - (w->spirit / 2 + w->health / 4);
        break;
    case 3:
        if (w->flags_lo & flags_lo::FinisherMode)
            return 60;
        goto shared_tail;
    case 4: {
        if (w->flags_lo & flags_lo::FinisherMode)
            return 0;
        frames = 180 - (w->spirit / 2 + w->health / 4);
        if (mem_s8(A_COUNTOUT_OPTION) != countout::Off)  // the count-out option (index into 0x800E3978)
            frames = (mem_s8(A_COUNTOUT_LEFT) < 6) ? 0 : frames;  // the counts left
        break;
    }
    case 5:
    case 6:
        if (w->flags_lo & flags_lo::FinisherMode)
            return 0;
        goto shared_tail;
    default:
        // ? kinds outside 0-6 (sltiu: negative too) return the a3 the caller left (a fourth argument no
        // caller passes).
        RV_UNDECOMPILED("escape_time: kind outside 0-6 returns an unset register");
    }
    goto done;
shared_tail: {
        s16 opp_part = (s16)(o->spirit / 2 + 300);              // sh at sp+16
        s16 own_part = (s16)((s32)(u16)w->health + w->spirit / 4);  // lhu health + spirit / 4, sh at sp+18
        s32 diff = (s32)opp_part - (s32)own_part;
        frames = (s32)((u32)(diff + (s32)((u32)diff >> 31)) >> 1);  // srl: the low 16 bits are kept
    }
done:
    return ((s16)frames >= 0) ? (s16)frames : 0;
}

// N64 0x800C61D8: body of state 33 (0x21, getup attack): move 180, its animation, the hit test and the bounds.
// - Step 0: move 180, the animation (mode 3), move_stat_count, step 1.
// - Step 1: the slot's frame bit cleared, strike_hit_test(1) (no ai_learn_strike_reach): a hit goes to step 2
//   and strike_land with 256.
// - Steps 1 and 2: slide 2.0, the bounds by state, wrestler_to_recover.
// No Mercy: state_25_getup_attack (0x80123A78).
void state_21_get_up_attack_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, (s8)g_cur_slot, 180);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        move_stat_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        s8 target = (s8)strike_hit_test(w, 1);
        if (target != -1) {
            w->state_step++;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_flags::GetupAttack);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_slide(w, 2.0f);
        if (w->flags_lo & flags_lo::OnFloor) {  // on the floor (the original also tests flags_hi & 0)
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                // anim_player[9] (+0x371, lbu): the end of the active window.
                if ((s32)w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if ((s32)w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(w);
        return;
    default:
        return;
    }
}

// N64 0x800C9970: pulling an opponent out of the corner (state 0x34, its handler only calls this): 3844
// (mode 2) placed against the opponent (pair_scripted_place), then slides each frame; when
// wrestler_to_recover ends it (state 0x2B), unpairs.
// No Mercy: state_3A_pull_down (0x8010E5C8).
void state_34_corner_pull_down_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 3844, 2);
        pair_scripted_place(w, g_cur_opponent);
        w->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(w, nullptr);
        if (wrestler_to_recover(w) != 0) {  // tested as a byte (sll 24)
            w->pair_slot = -1;
            w->flags_hi &= 0xFFFFFFFFu;
            w->flags_lo &= ~flags_lo::PairLeader;
        }
        return;
    default:
        return;
    }
}

// N64 0x800C9A34: the one pulled out of the corner (state 0x35, its handler only calls this): moves its
// position to the pelvis, 3845 (mode 2); on the last frame (anim_frames_left 1) the frame and wrestler_settle_pose.
// No Mercy: state_3B_pair_receiver (0x8010E660).
void state_35_corner_pull_down_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, 3845, 2);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left != 1)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    default:
        return;
    }
}

// N64 0x800C9B5C: the cover (state 0x36 cover_from_standing; World Tour's 0x2F): walks to one of four spots
// round the downed opponent and covers it; ends in the pin (state 0x38).
// - Step 0: 3898 (flags_hi 0x02000000) or 4025 (mode 3), step 1.
// - Step 1: the side the opponent is seen from (angle_diff of its facing and 0x800F9B14): head (|d| < 512)
//   0, the sides 1 / 3 (d < 0 / >= 0), feet (|d| >= 1537) 2; face down (opponent flags_lo 0x00200000) turns it
//   half round. dir = side. The spot (x, z) and the facing to turn to (angle_add(turn, opponent facing), per
//   slot at 0x800EB560): 0 (0, -130) turn 0; 1 (-100, -25) 1024; 2 (0, 150) 2048; 3 (100, -25) -1024; face
//   down negates the spot and adds half a turn. The walk plan (ground_approach_plan) to it; step 2.
// - Step 2: walks and turns (113 a frame); both done and the animation over: face down 3939 + 2 dir (mode 0),
//   the opponent's state_flags 0x01, step 3; else flags_lo 0x10000000, step 4.
// - Step 3: at the end flags_lo 0x10000000, step 4.
// - Step 4: the opponent's state_flags 0x02; 3955 + 10 dir, or 3995 / 4005 for sides 1 / 3 when the attributes
//   word +0x3C has 0x04000000 / 0x08000000 (mode 0), step 5.
// - Step 5: stays in bounds; at the end the opponent's state_flags 0x04 and state 0x38.
// No Mercy: state_42_cover_from_standing (0x80112FE0).
void state_36_cover_from_standing_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 anim = (w->flags_hi & flags_hi::FromCrouch) ? 3898 : 4025;
        wrestler_set_anim(w, (s16)anim, 3);
        w->state_step++;
        return;
    }
    case 1: {
        Wrestler *o = g_cur_opponent;
        // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent).
        s32 diff = angle_diff(o->facing, mem_s32(A_FACING_TO_OPPONENT));
        s32 side = 2;
        if (abs_i(diff) < 1537) {
            side = 0;
            if (abs_i(diff) >= 512)
                side = ((~diff >> 31) & 3) | 1;  // 3 when diff >= 0, 1 when below
        }
        if (o->flags_lo & flags_lo::FaceDown)  // lying face down
            side = (side + 2) & 3;
        w->dir = (s16)side;
        // offset.y is never written (sp+28 stays as the stack left it); point_at_offset reads x and z only.
        Vec3 offset = {0.0f, 0.0f, 0.0f};
        s32 turn = 0;
        switch (side) {
        case 0:
            turn = 0;
            offset.x = 0.0f;
            offset.z = -130.0f;
            break;
        case 1:
            turn = 1024;
            offset.x = -100.0f;
            offset.z = -25.0f;
            break;
        case 2:
            turn = 2048;
            offset.x = 0.0f;
            offset.z = 150.0f;
            break;
        case 3:
            turn = -1024;
            offset.x = 100.0f;
            offset.z = -25.0f;
            break;
        default:
            // ? unreachable (side is 0-3); the original leaves s1 and the offset as they were.
            break;
        }
        // 0x800EB560: s32 per slot, the facing to turn to (cf. 0x800EB520 in
        // state_32_pick_up_downed_opponent_attacker_body).
        u32 face_addr = 0x800EB560 + 4 * (s32)(s8)g_cur_slot;
        mem_w32(face_addr, (u32)angle_add(turn, g_cur_opponent->facing));
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown) {
            offset.x = -offset.x;
            offset.z = -offset.z;
            mem_w32(0x800EB560 + 4 * (s32)(s8)g_cur_slot, (u32)angle_add(mem_s32(face_addr), 2048));
        }
        // target.y is not written here (point_at_offset writes x and z only).
        Vec3 target = {0.0f, 0.0f, 0.0f};
        point_at_offset(&g_cur_opponent->pos, &offset, g_cur_opponent->facing, &target);
        // The walk plan: 48 bytes per slot at 0x800FACF8 (No Mercy's approach_pts).
        ground_approach_plan(g_cur_opponent, w, &target, A_APPROACH_PTS + 48 * (s32)(s8)g_cur_slot);
        w->state_step++;
    }
        [[fallthrough]];
    case 2: {
        Wrestler *o = g_cur_opponent;
        keep_in_bounds_pair_c(w, o, 4.0f, A_APPROACH_PTS + 48 * (s32)(s8)g_cur_slot, 0xFFFFE);
        s32 done = (s8)ground_approach_step(w, A_APPROACH_PTS + 48 * (s32)(s8)g_cur_slot);
        done += (s8)wrestler_turn_toward(w, mem_s32(0x800EB560 + 4 * (s32)(s8)g_cur_slot), 113, 0);
        if ((s16)done != 2)
            return;
        if (w->anim_frames_left > 0)
            return;
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown) {
            wrestler_set_anim(w, (s16)(w->dir * 2 + 3939), 0);
            g_cur_opponent->state_flags |= 0x1;
            w->state_step++;
            return;
        }
        w->state_step = 4;
        w->flags_hi |= 0;
        w->flags_lo |= flags_lo::RunAgain;
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        w->state_step++;
        w->flags_hi |= 0;
        w->flags_lo |= flags_lo::RunAgain;
        return;
    case 4: {
        g_cur_opponent->state_flags |= 0x2;
        s16 side = w->dir;
        s32 anim = side * 10 + 3955;
        if (side == 1) {
            // attrs: the N64 address of the wrestler's attribute record; its 64-bit flags at +0x38 / +0x3C.
            if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x04000000)
                anim = 3995;
        } else if (side == 3) {
            if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x08000000)
                anim = 4005;
        }
        wrestler_set_anim(w, (s16)anim, 0);
        w->state_step++;
        return;
    }
    case 5:
        keep_in_bounds_pair(w, g_cur_opponent, 4.0f, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        g_cur_opponent->state_flags |= 0x4;
        wrestler_set_state_now(w, state::PinAttacker);  // 0x38 pin_attacker
        return;
    default:
        return;
    }
}

// N64 0x800CA114: the one being covered from standing (state 0x37, its handler only calls this).
// - Step 0: lying_anim_settle, step 1.
// - Step 1: flags_hi 0x10; its own state_flags (+0x360, set by the coverer) 0x02, covered: flags_lo
//   0x10000000, step 3; 0x01, turned over: the opponent's animation + 1 (mode 6), step 2.
// - Step 2: flags_hi 0x10; at the end pose_lying_set_flags, the frame, flags_lo 0x10000000, step 3.
// - Step 3: state_flags 0x02: the opponent's animation + 1, mode 1 (with 0x01) or 6, step 4.
// - Step 4: state_flags 0x04: state 0x39.
// No Mercy: state_43_pin_start (0x80113308).
void state_37_pin_start_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        w->flags_hi |= flags_hi::Busy;
        w->flags_lo |= 0;
        u16 flags = w->state_flags;
        if (flags & 0x2) {
            w->state_step = 3;
            w->flags_hi |= 0;
            w->flags_lo |= flags_lo::RunAgain;
            return;
        }
        if (!(flags & 0x1))
            return;
        wrestler_set_anim(w, (s16)(g_cur_opponent->anim_id + 1), 6);
        w->state_step++;
        return;
    }
    case 2:
        w->flags_hi |= flags_hi::Busy;
        w->flags_lo |= 0;
        if (w->anim_frames_left > 0)
            return;
        pose_lying_set_flags(w);  // return value not used
        anim_end_apply(w);
        w->state_step++;
        w->flags_hi |= 0;
        w->flags_lo |= flags_lo::RunAgain;
        return;
    case 3: {
        u16 flags = w->state_flags;
        if (!(flags & 0x2))
            return;
        s32 mode = (flags & 0x1) ? 1 : 6;
        wrestler_set_anim(w, (s16)(g_cur_opponent->anim_id + 1), mode);
        w->state_step++;
        return;
    }
    case 4:
        if (w->state_flags & 0x4)
            wrestler_set_state_now(w, state::PinDefender);  // 0x39 pin_defender
        return;
    default:
        return;
    }
}

// N64 0x800CA2FC: the pin (state 0x38 pin_attacker; World Tour's 0x31), its handler only calls this.
// - Step 0: flags_hi 0x2000. From the cover (state 0x38 entered as 56): the animation + 2 (mode 0); else move
//   239 + move_params[27] of the move set, its animation 0 (mode 1); step 1.
// - Step 1: flags_hi 0x2000, stays in bounds. The opponent with flags_lo 0x8000 and not 0x10000: state_flags
//   0x08. No end flag yet (0x1F) and R (pressed 0x10) or the match decided: state_flags 0x01, the opponent's
//   0x40. Once the animation is over or 0x13 is set, and any of 0x1F: state_flags 0x20, offset 6 (0x10), 4
//   (0x08) or 2; the animation + offset (from the cover) or the move animation `offset` (mode 6), step 2.
// - Step 2: follows the opponent; at the end unpair, the frame, state 0x2B.
// - Step 3: slides by the difference of the opponent's and own +0x7C points; at the end the frame, 7140 turns
//   half round, dir 3 / 1 (angle_diff of the facings >= 0 / below), 4017 / 3967 (mode 1), flags_lo 0x10000000,
//   back to step 1.
// No Mercy: state_44_pin_attacker (0x80113474).
void state_38_pin_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->flags_hi |= flags_hi::Holding;
        w->flags_lo |= 0;
        if (w->state == state::PinAttacker) {  // 0x38
            wrestler_set_anim(w, (s16)(w->anim_id + 2), 0);
        } else {
            // The set is move_slot (+0x384, read with lb).
            wrestler_start_move(w, w->move_slot, (s16)((s8)w->move_params[27] + 239));
            wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 1);
        }
        g_cur_wrestler->state_step++;
        return;
    case 1: {
        w->flags_hi |= flags_hi::Holding;
        w->flags_lo |= 0;
        keep_in_bounds_pair(w, g_cur_opponent, 4.0f, 0xFFFFE);
        Wrestler *o = g_cur_opponent;
        if ((o->flags_lo & flags_lo::Out) && !(o->flags_lo & flags_lo::OutSettled))
            w->state_flags |= state_flags::Defeated;
        if (!(w->state_flags & state_flags::Outcome)) {
            if ((g_cur_pressed & btn::R) || match_play_stopped() != 0) {
                w->state_flags |= state_flags::LetGo;
                g_cur_opponent->state_flags |= state_flags::Released;
            }
        }
        if (w->anim_frames_left > 0 &&
            !(w->state_flags & (state_flags::LetGo | state_flags::Escaped | state_flags::BrokenUp)))
            return;
        u16 flags = w->state_flags;
        if (!(flags & state_flags::Outcome))
            return;
        flags |= state_flags::Ending;
        w->state_flags = flags;
        s32 offset;
        if (flags & state_flags::BrokenUp)
            offset = 6;
        else if (flags & state_flags::Defeated)
            offset = 4;
        else
            offset = 2;
        s32 anim;
        if (w->state == state::PinAttacker)  // 0x38: from the cover
            anim = offset + (u16)w->anim_id;
        else
            anim = move_anim_id(w, (s16)offset);
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 6);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        pair_follow(w, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFFu;
        w->flags_lo &= ~flags_lo::PairLeader;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        return;
    case 3: {
        Vec3 step;
        // +0x7C: joints[0] (Vec4), taken as a Vec3.
        vec_sub(&wf<Vec3>(w, 0x7C), &wf<Vec3>(g_cur_opponent, 0x7C), &step);
        wrestler_translate(w, &step);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->anim_id == 7140)
            w->facing = angle_add(w->facing, 2048);
        if (angle_diff(g_cur_opponent->facing, w->facing) < 0)
            w->dir = 1;
        else
            w->dir = 3;
        s32 anim;
        if (w->dir == 1) {
            anim = 3967;
        } else if (w->dir == 3) {
            anim = 4017;
        } else {
            // ? unreachable (dir was just set to 1 or 3); the original passes s0 as the caller left it.
            RV_UNDECOMPILED("state_38_pin_attacker_body: dir other than 1 / 3");
        }
        wrestler_set_anim(w, (s16)anim, 1);
        w->state_step = 1;
        w->flags_hi |= 0;
        w->flags_lo |= flags_lo::RunAgain;
        return;
    }
    default:
        return;
    }
}

// N64 0x800CBC4C: chooses the ground grapple move from w's ground_side bits and sets it.
// - The move: 196 / 198 (bit 0x01, bit 0x02 clear / set) or 200 / 202 (bit 0x01 clear).
// - The move set: the opponent's slot when bit 0x10 is set and the opponent has no flags_lo 0x09, else w's own.
// - With bit 0x08, or the opponent's state_flags 0x10, the opponent takes move_num + 1 of the same set and the
//   result is 1; else 0.
// No Mercy: ground_grapple_start (0x80136D90).
u8 ground_grapple_start(Wrestler *w, Wrestler *o) {
    u8 side_bits = w->ground_side;
    s32 move_id;
    if (side_bits & 0x1)
        move_id = (side_bits & 0x2) ? 0xC6 : 0xC4;
    else
        move_id = (side_bits & 0x2) ? 0xCA : 0xC8;
    s8 move_set;
    if ((w->ground_side & 0x10) && !(o->flags_lo & flags_lo::Noncombatant))
        move_set = (s8)o->slot;
    else
        move_set = (s8)w->slot;
    wrestler_start_move(w, move_set, (s16)move_id);
    move_stat_count(w, 0);
    if (!(w->ground_side & 0x8) && !(o->state_flags & 0x10))
        return 0;
    wrestler_start_move(o, move_set, (s16)(w->move_num + 1));
    return 1;
}

// N64 0x800D732C: one step of the current slot's ground approach: t (per slot, f32 at 0x800F97F0) is
// held at 1.0 at most, the B-spline weights of t blend the plan's three points (16 bytes apart; x at
// +0, z at +8) into w's pos.x / pos.z. Returns 1 when t has reached 1.0, else adds the slot's step
// (0x800F9800) to t and returns 0.
u8 ground_approach_step(Wrestler *w, u32 plan) {
    f32 weights[3];
    u32 t_addr = A_APPROACH_T + 4 * (s32)(s8)g_cur_slot;
    if (1.0 <= (f64)mem_f32(t_addr))
        mem_wf32(t_addr, 1.0f);
    quadratic_bspline_weights(mem_f32(A_APPROACH_T + 4 * (s32)(s8)g_cur_slot), weights);
    w->pos.x = weights[0] * mem_f32(plan + 0) + weights[1] * mem_f32(plan + 16) +
               weights[2] * mem_f32(plan + 32);
    w->pos.z = weights[0] * mem_f32(plan + 8) + weights[1] * mem_f32(plan + 24) +
               weights[2] * mem_f32(plan + 40);
    u32 slot_offset = 4 * (s32)(s8)g_cur_slot;
    f32 t = mem_f32(A_APPROACH_T + slot_offset);
    if (1.0 <= (f64)t)
        return 1;
    mem_wf32(A_APPROACH_T + slot_offset, t + mem_f32(A_APPROACH_DT + slot_offset));
    return 0;
}

// N64 0x800D78F4: as recover_tick (escape -= 1, once more when mash_count reaches its threshold), and returns
// 1 when escape has gone below 0; with `clamp` set it instead sets escape to 0 and returns 0.
u8 recover_tick_clamped(Wrestler *w, u16 pressed, s8 clamp) {
    w->escape = (s16)((u16)w->escape - 1);
    if ((s16)mash_count(w, pressed, 1) == 1)
        w->escape = (s16)((u16)w->escape - 1);
    if (w->escape >= 0)
        return 0;
    if (clamp != 0) {
        w->escape = 0;
        return 0;
    }
    return 1;
}

// N64 0x800E09DC: body of state_42_crouch_after_get_up (the handler only calls it): getting up from the ground, with
// the chance to grab the downed opponent on the way up.
// - Every frame: wrestler_slide 4.0 and keep_in_bounds_self 2.0.
// - Step 0: the get-up animation (get_up_anim, mode 6), step 1.
// - Step 1: on the last frame the animation's end, animation 3896 at mode 1, step 3.
// - Step 2: get_up_anim (result unused), step 3, and on into step 3.
// - Step 3: unless the match is decided, with button 0x8000 held: the ground grapple (states 0x3A /
//   0x3B) on a downed opponent within reach (flags_lo 0x09 needs a direction 0xF00 too); with
//   0xC000 held and flags_lo 0x80000 ground_side 16. Else with the input byte (0x800FAF78) state 0x17
//   at step 2. Else (and when the match is decided) stance_turn_anim toward the opponent and step 4.
// - Step 4: the turn of stance_turn_anim; at the end of the animation its end and state 0x2B.
// No Mercy: state_4E (0x8013F9DC).
void state_42_crouch_after_get_up_body() {
    wrestler_slide(g_cur_wrestler, 4.0f);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    switch (g_cur_wrestler->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, get_up_anim(g_cur_wrestler), 6);
        g_cur_wrestler->state_step++;
        break;
    case 1:
        if (g_cur_wrestler->anim_frames_left != 1)
            break;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_anim(g_cur_wrestler, 3896, 1);
        g_cur_wrestler->state_step = 3;
        break;
    case 2:
        get_up_anim(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        // fall through
    case 3:
        if (!match_play_stopped()) {
            u16 buttons = g_cur_buttons;
            if (buttons & btn::A) {
                Wrestler *o = g_cur_opponent;
                Wrestler *w = g_cur_wrestler;
                // 0x800F9B0C: f32, the distance to the opponent (+4 of the record at 0x800F9B08).
                f32 distance = mem_f32(A_OPP_DISTANCE);
                u8 grabbed = 0;
                if (!(o->flags_hi & flags_hi::Busy) && (o->flags_lo & flags_lo::Down)) {  // the opponent is down
                    f32 body = body_radius_toward(&o->pos, &w->point_120, o->facing);
                    if ((f64)distance < (f64)body + 100.0  // 0x800E76F8 = 100.0
                        && (w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))  // a place both share
                        && (!(w->flags_lo & flags_lo::Noncombatant) || (buttons & btn::DPad))) {
                        w->flags_hi &= (u32)~flags_hi::FromCrouch;
                        // ground_grapple_approach / ground_grappled (0x3A / 0x3B)
                        wrestler_pair_set_state_move(w, state::GroundGrappleAttacker, o, state::GroundGrappleDefender);
                        w->ground_side = 0;
                        if ((buttons & (btn::A | btn::B)) == (btn::A | btn::B) && (w->flags_lo & flags_lo::FinisherMode))
                            w->ground_side = 16;
                        grabbed = 1;
                    }
                }
                if (grabbed) {
                    g_cur_wrestler->flags_hi |= flags_hi::FromCrouch;
                    break;
                }
            }
            // 0x800FAF78: an s8 input byte (No Mercy's ctx->stick_pushed).
            if (mem_s8(A_CUR_STICK_PUSHED) != 0) {
                wrestler_set_state_now(g_cur_wrestler, state::Taunt);  // taunt (0x17)
                g_cur_wrestler->state_step = 2;
                break;
            }
        }
        // 0x800F9B14: s32, the facing toward the opponent.
        // ? The original leaves a2 (the fallback animation) unset for this call; 0 stands in for it.
        stance_turn_anim(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 0);
        g_cur_wrestler->state_step++;
        break;
    case 4:
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // settle (0x2B)
        break;
    default:
        break;
    }
}

// N64 0x800E0D60: body of the get-up state (World Tour's state_3C_get_up_body): up from the ground,
// with a getup attack, a grapple or a turn toward the opponent, while counting how long buttons
// 0x8000 / 0x4000 are held (per-slot s16 at 0x800FADBE / 0x800F9B70) and gathering the directions
// held with them (0x800FAF8E).
// - Every frame: wrestler_slide 4.0 and keep_in_bounds_self 2.0.
// - Step 0: the get-up animation (mode 6), the three per-slot counters cleared, count_timer 150,
//   flags_hi 0x01000000 off, step 1, and on into step 1.
// - Step 1: at the end of the animation its end; unless the match is decided, with button 0x10 and
//   (wrestler_may_act or flags_lo 0x100) animation 3896 and step 2; else step 3 with flags_lo
//   0x10000000 (run again).
// - Step 2: opponent_switch_nearest and the turn toward the opponent (113 per frame, flags_hi 0x01 on arrival).
//   - With the input byte: state 0x17 (step 2).
//   - Button 0x20 without flags_lo 0x01: animation 3897, step 5.
//   - count_timer counts down; without button 0x10 step 3.
//   - With it: when the time is out or (not wrestler_may_act and flags_lo 0x40) step 3; else button 0x8000
//     gives state 0x21 (flags_lo 0x09) or 0x44 (step 7), button 0x4000 state 0x21.
// - Step 3: stance_turn_anim toward the opponent, step 4.
// - Step 4: the turn; at the end of the animation step 6.
// - Step 5: at the end of the animation step 6.
// - After the steps (not after the ones that return): the held counters and directions.
// - Then at step 6: flags_hi 0x200 off, the animation's end, and when the wrestler may act (or flags_lo 0x100)
//   state 0x1E (0x8000 held with flags_lo 0x09: flags_hi 0x01000000 and the 0x4000 count takes the 0x8000
//   count; or 0x4000 held) or 0x44 (0x8000 held) at step 1; otherwise state 0x2B.
// No Mercy: state_4F_get_up (0x8013FBB8).
void state_43_get_up_body() {
    wrestler_slide(g_cur_wrestler, 4.0f);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    Wrestler *w;
    switch (g_cur_wrestler->state_step) {
    case 0: {
        wrestler_set_anim(g_cur_wrestler, get_up_anim(g_cur_wrestler), 6);
        u32 slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
        mem_w16(A_HELD_FRAMES_A + slot_offset, 0);  // frames 0x8000 held
        mem_w16(A_STRIKE_HOLD_FRAMES + slot_offset, 0);  // frames 0x4000 held
        mem_w16(A_DPAD_WORD + slot_offset, 0);  // directions held with them
        w = g_cur_wrestler;
        w->count_timer = 150;
        w->flags_hi &= (u32)~flags_hi::StrikeFromA;
        w->state_step++;
    }
        // fall through
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        anim_end_apply(g_cur_wrestler);
        if (!match_play_stopped() && (g_cur_buttons & btn::R)
            && (wrestler_may_act(g_cur_wrestler) || (g_cur_wrestler->flags_lo & flags_lo::OnFloor))) {
            wrestler_set_anim(g_cur_wrestler, 3896, 1);
            g_cur_wrestler->state_step++;
            break;
        }
        w = g_cur_wrestler;
        w->state_step = 3;
        w->flags_lo |= flags_lo::RunAgain;  // run the state again this frame (the flags_hi half is 0)
        break;
    case 2:
        opponent_switch_nearest(g_cur_wrestler, g_cur_pressed);
        // 0x800F9B14: s32, the facing toward the opponent.
        wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 113, 0x100000000ull);
        // 0x800FAF78: an s8 input byte (No Mercy's ctx->stick_pushed).
        if (mem_s8(A_CUR_STICK_PUSHED) != 0) {
            wrestler_set_state_now(g_cur_wrestler, state::Taunt);  // taunt (0x17)
            g_cur_wrestler->state_step = 2;
            return;
        }
        if ((g_cur_buttons & btn::L) && !(g_cur_wrestler->flags_lo & flags_lo::RingsideAlly)) {
            wrestler_set_anim(g_cur_wrestler, 3897, 1);
            g_cur_wrestler->state_step = 5;
            return;
        }
        w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer - 1);
        if (!(g_cur_buttons & btn::R)) {
            w->state_step++;
            break;
        }
        if ((s16)w->count_timer < 0
            || (!wrestler_may_act(w) && (g_cur_wrestler->flags_lo & flags_lo::InRing))) {
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_buttons & btn::A) {
            w = g_cur_wrestler;
            if (w->flags_lo & flags_lo::Noncombatant) {
                wrestler_set_state_now(w, state::GetUpAttack);  // getup_attack (0x21)
                return;
            }
            wrestler_set_state_now(w, state::GrappleAttempt);  // grapple_attempt (0x44)
            g_cur_wrestler->state_step = 7;
            return;
        }
        if (g_cur_buttons & btn::B) {
            wrestler_set_state_now(g_cur_wrestler, state::GetUpAttack);  // getup_attack (0x21)
            return;
        }
        break;
    case 3:
        // ? The original leaves a2 (the fallback animation) unset for this call; 0 stands in for it.
        stance_turn_anim(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 0);
        g_cur_wrestler->state_step++;
        break;
    case 4:
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
        w = g_cur_wrestler;
        if (w->anim_frames_left <= 0)
            w->state_step = 6;
        break;
    case 5:
        w = g_cur_wrestler;
        if (w->anim_frames_left <= 0)
            w->state_step = 6;
        break;
    default:
        break;
    }

    // The held counters: frames 0x8000 / 0x4000 are held (s16 per slot), and the directions (0xF00)
    // held while either runs.
    u32 slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
    if (g_cur_buttons & btn::A)
        mem_w16(A_HELD_FRAMES_A + slot_offset, (u16)(mem_u16(A_HELD_FRAMES_A + slot_offset) + 1));
    else
        mem_w16(A_HELD_FRAMES_A + slot_offset, 0);
    slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
    if (g_cur_buttons & btn::B)
        mem_w16(A_STRIKE_HOLD_FRAMES + slot_offset, (u16)(mem_u16(A_STRIKE_HOLD_FRAMES + slot_offset) + 1));
    else
        mem_w16(A_STRIKE_HOLD_FRAMES + slot_offset, 0);
    slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
    if (mem_u16(A_HELD_FRAMES_A + slot_offset) | mem_u16(A_STRIKE_HOLD_FRAMES + slot_offset))
        mem_w16(A_DPAD_WORD + slot_offset,
                (u16)(mem_u16(A_DPAD_WORD + slot_offset) | (g_cur_buttons & btn::DPad)));
    else
        mem_w16(A_DPAD_WORD + slot_offset, 0);

    w = g_cur_wrestler;
    if (w->state_step != 6)
        return;
    w->flags_hi &= ~(u32)flags_hi::FromTaunt;
    anim_end_apply(w);
    if (wrestler_may_act(g_cur_wrestler) || (g_cur_wrestler->flags_lo & flags_lo::OnFloor)) {
        slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
        s32 new_state;
        if (mem_s16(A_HELD_FRAMES_A + slot_offset) != 0) {
            w = g_cur_wrestler;
            if (w->flags_lo & flags_lo::Noncombatant) {
                w->flags_hi |= flags_hi::StrikeFromA;
                mem_w16(A_STRIKE_HOLD_FRAMES + slot_offset, mem_u16(A_HELD_FRAMES_A + slot_offset));
                new_state = state::Strike;  // strike (0x1E)
            } else {
                new_state = state::GrappleAttempt;  // grapple_attempt (0x44)
            }
        } else if (mem_s16(A_STRIKE_HOLD_FRAMES + slot_offset) != 0) {
            w = g_cur_wrestler;
            new_state = state::Strike;  // strike (0x1E)
        } else {
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // settle (0x2B)
            return;
        }
        wrestler_set_state_now(w, new_state);
        g_cur_wrestler->state_step = 1;
        return;
    }
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // settle (0x2B)
}

// N64 0x800A3EF0: hit while lying, by a ground attack or a dive (state 0x57).
// - step 0: settle the lying animation, next step.
// - step 1: play 4039 (flags_lo 0x200000 set) or 4038 in mode 6, apply the hit of rec_c's move, next step.
// - step 2: keep in bounds; when the animation ends, apply the last frame, go down (0x2C) at step 1 with
//   escape lowered by 15, and run the move's aftermath with rec_c as attacker.
// No Mercy: state_63_hit_while_down (0x800E97B8).
void state_57_hit_while_down()
{
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        g_cur_wrestler->state_step++;
        break;
    case 1: {
        // The original tests flags_hi & 0 (always clear) as well, a 64-bit flag test the compiler split.
        s32 anim = 4039;
        if ((w->flags_hi & 0) == 0 && (w->flags_lo & flags_lo::FaceDown) == 0) anim = 4038;
        wrestler_set_anim(g_cur_wrestler, anim, 6);
        apply_damage(g_cur_rec_c, g_cur_rec_c, g_cur_wrestler);
        g_cur_wrestler->state_step++;
        break;
    }
    case 2:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0) break;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::LyingDown);
        w = g_cur_wrestler;
        w->state_step = 1;
        w->escape = (s16)((u16)w->escape - 15);  // lhu / addiu / sh in the original
        move_aftermath_check(g_cur_rec_c, w, 1);
        break;
    }
}

// N64 0x800A6AD8: state 0x8E, a roll to one side along the mat before getting up: calls its body.
void state_8E_side_roll_get_up() {
    state_8E_side_roll_get_up_body();
}

// N64 0x800D4028: the three blend weights for a parameter t (used by ground_approach_step):
// out[0] = (1 - t)^2 / 2, out[1] = (1 - t) * t + 1/2, out[2] = t^2 / 2 (quadratic B-spline
// weights). Mostly f64: only t*t is squared in f32 before widening.
void quadratic_bspline_weights(f32 t, f32 *out) {
    f64 t_double = (f64)t;
    f64 rest = 1.0 - t_double;         // f64 at 0x800E6C00
    f64 rest_squared = rest * rest;
    f32 t_squared = t * t;             // mul.s
    f64 middle = rest * t_double;
    f64 last = (f64)t_squared * 0.5;   // f64 at 0x800E6C08
    rest_squared = rest_squared * 0.5;
    middle = middle + 0.5;
    out[0] = (f32)rest_squared;
    out[1] = (f32)middle;
    out[2] = (f32)last;
}

// N64 0x800E1634: body of state_8E_side_roll_get_up (the handler only calls it): a roll along the
// ground before getting up.
// - Step 0: without a direction (buttons 0x300) one is chosen from the side the opponent is on
//   (angle_diff of the facing and 0x800F9B14; flipped by flags_lo 0x200000) and written into
//   g_cur_buttons; the roll animation (3869 / 3871, or 3870 / 3872 with flags_lo 0x200000) at mode 6,
//   step 1.
// - Step 1: keep_in_bounds_self; at the end of the animation, without flags_lo 0x200000 the facing
//   turns by 2048; the animation's end; the next roll animation (3873 after 3869-3870, 3874 after
//   3871-3872) at mode 1 and a step of 4.5 along the facing -1024 / +1024 into step_vec; step 2.
// - Step 2: the move by step_vec, keep_in_bounds_self; at the end of the animation flags_lo 0x200000
//   and state 0x43.
void state_8E_side_roll_get_up_body() {
    Wrestler *w = g_cur_wrestler;
    s32 anim;
    s32 angle;
    switch (w->state_step) {
    case 0: {
        if (!(g_cur_buttons & (btn::DLeft | btn::DRight))) {
            s32 side = angle_diff(w->facing, mem_s32(A_FACING_TO_OPPONENT));  // 0x800F9B14: facing toward the opponent
            u8 dir_100;  // 1: direction bit 0x100, 0: 0x200
            if (g_cur_wrestler->flags_lo & flags_lo::FaceDown)  // (the flags_hi half is 0)
                dir_100 = side >= 0;
            else
                dir_100 = side < 0;
            if (dir_100)
                g_cur_buttons = g_cur_buttons | btn::DRight;
            else
                g_cur_buttons = g_cur_buttons | btn::DLeft;
        }
        if (g_cur_wrestler->flags_lo & flags_lo::FaceDown)
            anim = (g_cur_buttons & btn::DLeft) ? 3870 : 3872;
        else
            anim = (g_cur_buttons & btn::DLeft) ? 3869 : 3871;
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 6);
        g_cur_wrestler->state_step++;
        break;
    }
    case 1:
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        if (!(w->flags_lo & flags_lo::FaceDown))  // (the flags_hi half is 0)
            g_cur_wrestler->facing = angle_add(w->facing, 2048);
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        if (w->anim_id >= 3869 && w->anim_id < 3871) {
            anim = 3873;
            angle = angle_add(w->facing, -1024);
        } else if (w->anim_id >= 3871 && w->anim_id < 3873) {
            anim = 3874;
            angle = angle_add(w->facing, 1024);
        } else {
            // ? Any other animation leaves s0 / s1 (the animation and the angle) as the caller left
            // them: the original sets an animation from an unset register.
            RV_UNDECOMPILED("state_8E_side_roll_get_up_body: step 1 with an animation outside 3869-3872");
        }
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 1);
        vec_from_angle(angle, 4.5f, &g_cur_wrestler->step_vec);
        g_cur_wrestler->state_step++;
        break;
    case 2:
        wrestler_translate(w, &w->step_vec);
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        w->flags_lo |= flags_lo::FaceDown;  // (the flags_hi half is 0)
        wrestler_set_state_now(w, state::GetUp);  // get_up (0x43)
        break;
    default:
        break;
    }
}
}  // namespace revenge
