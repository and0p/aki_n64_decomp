// wm_run.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_run.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800F0BEC: state 0x33: after an animation, step 0 plays the end pose's idle, step 1 picks
// the next state from it.
// No Mercy: state_30_settle (0x800E7CA0). No ladder check at the top; the switch covers poses 0-12
// only (No Mercy's standing poses 13 / 49 fall to the default here, which plays 6257); poses 0 / 1
// play one standing idle (6257) with no pose-1 variant; step 1 has no contact_flags 0x40 look-around for
// the standing poses, pose 2 goes to state 0x51 at step 2 with no get-up choice and no count_timer,
// and the lying poses' get-up (0x52) sets no count_timer either.
// - The busy bit (+0x40 0x01) is set every frame.
// - Step 0: end_pose from the anim player (+0x42F). Poses 0 / 1: weapon anim_pick 1, on the apron
//   apron_settle_on_side and 5649, 6482 with +0x40 0x80, else 6257. Pose 2: 6002. Pose 3: state 0x36
//   at once. Pose 4: on the apron 6296 (after apron_settle_on_side), else 6257. Pose 9: 5925.
//   Pose 12: the opponent's misc_flags 0x200 and anim_pick 5. Poses 20-47: pose_flags 0x01 from the
//   pose's low bit and the 0x8014ED18 table; anything else 6257. Mode 0 on the apron, 9 with
//   +0x40 0x80, else 1.
// - Step 1: poses 0 / 1 state 0x01, 2 state 0x51 step 2, 3 state 0x36, 4 state 0x35, 9 state 0x0A
//   step 3 (count_timer and aux_timer cleared), 12 state 0xBA; poses 20-47 state 0x52 with pose_flags
//   0x10, else 0x51; anything else state 0x01. Then pose_flags 0x10 is cleared.
void state_33_settle_after_animation() {
    Wrestler *w = g_cur_wrestler;
    w->place_action_flags |= place_action_flags::Busy;  // ? +0x40 bit 0x01 here behaves as No Mercy's action_flags Busy
    if (w->state_step == 0) {
        u8 pose = w->anim_player[7];  // the anim player's end pose (No Mercy anim_player[AP_END_POSE])
        w->end_pose = pose;
        s8 signed_pose = (s8)pose;
        s32 anim;
        switch ((u32)(s32)signed_pose < 13 ? signed_pose : -1) {
        case 0: case 1:
            if (w->weapon_flags & weapon_flags::HoldingWeapon) {  // holding a weapon
                anim = anim_pick(A_CUR_SLOT, 1, 0);
            } else if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
                apron_settle_on_side(w);
                anim = 5649;
            } else if (w->place_action_flags & place_action_flags::CageWall) {  // ? No Mercy's CageWall test sits here
                anim = 6482;
            } else {
                anim = 6257;
            }
            break;
        case 2:
            anim = 6002;
            break;
        case 3:
            wrestler_set_state_now(w, state::OffBalance);
            return;
        case 4:
            if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
                apron_settle_on_side(w);
                anim = 6296;
            } else {
                anim = 6257;
            }
            break;
        case 9:
            anim = 5925;
            break;
        case 12:
            g_cur_opponent->misc_flags |= misc_flags::ForcedStayDown;
            anim = anim_pick(A_CUR_SLOT, 5, 0);
            break;
        default: {
            u8 lying_pose = w->end_pose;
            if ((u32)(lying_pose - 20) < 28) {
                if (lying_pose & 1)
                    w->pose_flags |= pose_flags::FaceDown;  // face down
                else
                    w->pose_flags &= (u16)~pose_flags::FaceDown;
                // lying idles by pose (u16 table at 0x8014ED18)
                anim = (s16)mem_u16(A_LYING_ANIMS + 2 * (s32)(s8)w->end_pose);
            } else {
                anim = 6257;
            }
            break;
        }
        }
        u16 place = w->place_action_flags;
        s32 mode = (place & place_action_flags::OnApron) ? 0 : (((place & place_action_flags::CageWall) ? 9 : 0) | 1);
        wrestler_set_anim(w, (s16)anim, mode);
        w->state_step++;
        return;
    }
    if (w->state_step != 1)
        return;
    s8 signed_pose = (s8)w->end_pose;
    switch ((u32)(s32)signed_pose < 13 ? signed_pose : -1) {
    case 0: case 1:
        wrestler_set_state_now(w, state::Standing);
        break;
    case 2:
        wrestler_set_state_now(w, state::CrouchAfterGetUp);
        w->state_step = 2;
        break;
    case 3:
        wrestler_set_state_now(w, state::OffBalance);
        break;
    case 4:
        wrestler_set_state_now(w, state::Dazed);
        break;
    case 9:
        wrestler_set_state_now(w, state::TurnbucklePerch);
        w->state_step = 3;
        w->count_timer = 0;
        w->aux_timer = 0;
        break;
    case 12:
        wrestler_set_state_now(w, state::RunToSidePoint);
        break;
    default:
        if ((u32)(w->end_pose - 20) < 28)
            wrestler_set_state_now(w, (w->pose_flags & pose_flags::SettleGetUp) ? state::GetUp : state::CrouchAfterGetUp);
        else
            wrestler_set_state_now(w, state::Standing);
        break;
    }
    w->pose_flags &= (u16)~pose_flags::SettleGetUp;
}

// N64 0x800F4678: state 0x9D: rolling to the nearest ring side. Only a wrapper: calls the roll's body
// (0x8012C8A4, named state_9D_roll_to_ring_side_body in the symbols) with the handler context block.
// No Mercy: state_99_roll (0x8011F590). The body is not here: this game's state handler passes the
// context block (0x801588F0) on to 0x8012C8A4, which is the function that lines up with No Mercy's.
void state_9D_roll_to_ring_side() {
    state_9D_roll_to_ring_side_body(A_CUR_SLOT);
}

// N64 0x800F4888: state 0xA3: a runner jumping over a downed wrestler in its path (5818). At the end
// with C-down held the run goes on (anim_pick 5, state 0x03 step 2), else anim_pick 6, sliding 12,
// the events.
// No Mercy: state_9F_run_dodge (0x800EAEDC). keep_in_bounds_self(1.0, 0, 2) comes first (and again in
// step 2 before move_event) instead of once at the end; the touched slot is not range-checked
// (No Mercy slides at once for a contact >= 4, an object). As there, one that is down (+0x40 0x200) gives no slide.
// - The running bit (+0x40 0x800) every frame, then keep_in_bounds_self.
// - Step 0: 5818; the downed wrestler (+0x41C) gets the animation's length (+0x42C) added to its
//   escape unless its scratch_flags 0x02 is set.
// - Step 1: slide 4 off a touched wrestler that is not down; at the end anim_end_apply, then with
//   C-down anim_pick 5 into state 0x03 step 2 (reversal_flags 0x02 cleared), else anim_pick 6, step 2.
// - Step 2: slide 12, keep in bounds, move_event 0.
void state_A3_running_leap_over_downed_opponent() {
    g_cur_wrestler->place_action_flags |= place_action_flags::Running;  // ? +0x40 bit 0x800 here behaves as No Mercy's action_flags Running
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    Wrestler *w = g_cur_wrestler;
    if (w->state_step == 0) {
        wrestler_set_anim(g_cur_wrestler, 5818, 3);
        w = g_cur_wrestler;
        s32 downed_slot = w->runner_slot;  // the downed wrestler being jumped (No Mercy leap_over_slot)
        // The original does not check the slot.
        if ((u32)downed_slot >= 4) WM_UNDECOMPILED("state_A3_running_leap_over_downed_opponent: downed slot out of range");
        Wrestler *downed = &g_wrestlers[downed_slot];
        if (!(downed->scratch_flags & 2))
            downed->escape = (s16)(u16)((u16)downed->escape + w->anim_player[4]);  // anim player frames
    } else if (w->state_step == 1) {
        s32 touched = (s8)wrestler_probe_contact(g_cur_wrestler, nullptr, -1);
        if (touched != -1) {
            // The original indexes the records with what the probe returns (100+ for an object)
            // without checking it.
            if ((u32)touched >= 4) WM_UNDECOMPILED("state_A3_running_leap_over_downed_opponent: touched slot out of range");
            if (!(g_wrestlers[touched].place_action_flags & place_action_flags::Down))  // ? +0x40 0x200: down
                wrestler_slide(g_cur_wrestler, 4.0f);
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_buttons & btn::CDown) {
            wrestler_set_anim(g_cur_wrestler, anim_pick(A_CUR_SLOT, 5, 0), 3);
            wrestler_set_state_now(g_cur_wrestler, state::Running);
            g_cur_wrestler->state_step = 2;
            g_cur_wrestler->reversal_flags &= 0xFD;
            return;
        }
        wrestler_set_anim(g_cur_wrestler, anim_pick(A_CUR_SLOT, 6, 0), 1);
    } else if (w->state_step == 2) {
        wrestler_slide(g_cur_wrestler, 12.0f);
        keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
        move_event(A_CUR_SLOT, 0);
        return;
    } else {
        return;
    }
    g_cur_wrestler->state_step++;
}

// N64 0x800F6270: the rebound animations' slide (per-frame tables) along w->dir, the side run at:
// 5807 / 5809 into the ropes (table 0x8014D010), 5808 / 5810 a little further, then back off them (0x8014D028).
// No Mercy: rope_rebound_slide (0x800EC2B0). Other animations do not return early: they reach the
// x/z translate (0x8013D9B0) with the step never written; the step's y is never written on any path
// (the translate reads only x and z).
void rope_rebound_slide(Wrestler *w) {
    u32 table;
    switch (w->anim_id) {
    case 5807: case 5809: table = 0x8014D010; break;
    case 5808: case 5810: table = 0x8014D028; break;
    default:
        // ? The original calls 0x8013D9B0 with x and z of an unwritten stack Vec3 (sp+16 / sp+24).
        WM_UNDECOMPILED("rope_rebound_slide: animation without a slide table");
    }
    f32 slide = mem_f32(table + 4 * (s32)w->anim_frame);
    Vec3 step;
    step.y = 0.0f;  // never written by the original; 0x8013D9B0 does not read it
    switch (w->dir) {
    case ring_side::Far: step.x = 0.0f; step.z = slide; break;
    case ring_side::Right: step.z = 0.0f; step.x = slide; break;
    case ring_side::Near: step.x = 0.0f; step.z = -slide; break;
    case ring_side::Left: step.z = 0.0f; step.x = -slide; break;
    default:
        // ? Any other dir reaches 0x8013D9B0 with x and z unwritten, as in No Mercy.
        WM_UNDECOMPILED("rope_rebound_slide: a direction out of range");
    }
    wrestler_translate_xz(w, &step);
}

// N64 0x8011DC20: sets the run's direction (written to *dir_addr, the slot's word at 0x801589B0)
// from the d-pad (a side, a corner, along the apron, or with no d-pad toward the opponent) and its
// step at walk_speed(0, 2). 0 when the run cannot start.
// No Mercy: run_start (0x8010FF78).
// - The diagonal d-pad makes a corner run only in the ring; on the floor it is a side run with run_flags 0x10.
// - The side run's place tests are separate ifs (floor with a diagonal: 0x8014E610 by the
//   quadrant, w->dir left as it was; ring or floor: dpad_to_side, then 0x8014BC98 when already at the
//   ropes; apron: along it).
// - The run at the opponent on the floor takes the angle without setting the side bit.
// - The corner's angle comes from 0x8013DD0C(w, dir).
// - The end has no zone_info wall normal test: a wall met on a side / at-opponent run fails on the
//   apron, and on the floor fails only with the high half of wrestler_probe_walls' result set.
// - run_flags cleared, pose_flags 0x04 and reversal_flags 0x02 cleared.
// - run_flags: no d-pad 0x04 (at the opponent); in the ring a diagonal that is not the nearest corner
//   0x09 (0 when it is); otherwise 0x03.
// - run_flags 0x02 (side): as above; run_flags 0x04 (at the opponent): ring by side_point / nearest
//   corner, apron round the ring by the opponent's angle, floor straight at it.
// - run_flags 0x08 (corner): the angle to the corner.
// - The step, then wrestler_probe_contact and wrestler_probe_walls.
s32 run_start(u32 ctx, u32 dir_addr) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    w->run_flags = 0;
    w->pose_flags &= (u16)~pose_flags::CounterClockwise;
    w->reversal_flags &= 0xFD;
    u16 held = g_cur_buttons;  // ctx +0x1C
    u16 run_flags;
    if (held & btn::DPad) {
        if (w->place_action_flags & place_action_flags::InRing) {  // in the ring
            s32 quadrant = dpad_diagonal_quadrant(held);
            w->dir = (s16)quadrant;
            if ((s16)quadrant != ring_corner::None) {
                s32 corner = nearest_corner(w, nullptr, 2);  // nearest corner (No Mercy nearest_corner)
                if (w->dir == (s16)corner)
                    return 0;
                run_flags = w->run_flags | (run_flags::ToCorner | run_flags::Directed);
            } else {
                run_flags = w->run_flags | (run_flags::ToSide | run_flags::Directed);
            }
        } else {
            run_flags = w->run_flags | (run_flags::ToSide | run_flags::Directed);
        }
    } else {
        run_flags = run_flags::AtOpponent;
    }
    w->run_flags = run_flags;
    if (w->run_flags & run_flags::ToSide) {  // to a side
        bool done = false;
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            s32 quadrant = (s16)dpad_diagonal_quadrant(g_cur_buttons);
            if (quadrant != ring_corner::None) {
                w->run_flags |= run_flags::OutsideDiagonal;
                mem_w32(dir_addr, mem_u32(A_CORNER_OUT_ANGLES + 4 * quadrant));  // corner-out angles
                done = true;
            }
        }
        if (!done) {
            if (w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)) {  // in the ring or on the floor
                w->dir = (s16)dpad_to_side(g_cur_buttons);
                mem_w32(dir_addr, mem_u32(A_SIDE_ANGLES + 4 * (s32)w->dir));
                if ((u8)run_toward_ropes_check(w)) {
                    w->run_flags |= run_flags::StartAtRopes;  // starts at the ropes
                    weapon_release(w);
                }
            }
            if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
                s32 along = (s16)side_input_check(w, g_cur_buttons);  // No Mercy side_input_check
                if (along == 0)
                    return 0;
                u32 side = w->ring_zone;  // lhu
                if (along == 1) {
                    side--;
                    w->pose_flags |= pose_flags::CounterClockwise;  // counter-clockwise
                } else {
                    side++;
                }
                w->dir = (s16)(side & 3);
                mem_w32(dir_addr, mem_u32(A_SIDE_ANGLES + 4 * (side & 3)));
            }
        }
    }
    if (w->run_flags & run_flags::AtOpponent) {  // at the opponent
        s32 to_opponent = mem_s32(ctx + 0x38);  // ctx +0x38: the angle to the opponent
        if (w->place_action_flags & place_action_flags::InRing) {  // in the ring
            Vec3 rope_point;
            side_point(&w->point_120, to_opponent, &rope_point);
            s32 corner = nearest_corner(w, &rope_point, 0);
            w->dir = (s16)corner;
            if ((s16)corner == ring_corner::None) {
                w->dir = (s16)ring_zone_of(&rope_point);
                mem_w32(dir_addr, (u32)mem_s32(ctx + 0x38));
                w->run_flags |= run_flags::ToSide;
            } else {
                w->run_flags |= run_flags::ToCorner;
            }
        }
        if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
            s32 side = w->ring_zone;  // lh
            // the side's back-facing angle (0x8014E600) against the angle to the opponent
            if (angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * side), mem_s32(ctx + 0x38)) >= 0) {
                side++;
            } else {
                side--;
                w->pose_flags |= pose_flags::CounterClockwise;  // counter-clockwise
            }
            w->dir = (s16)(side & 3);
            mem_w32(dir_addr, mem_u32(A_SIDE_ANGLES + 4 * (side & 3)));
            w->run_flags |= run_flags::ToSide;
        }
        if (w->place_action_flags & place_action_flags::OnFloor)  // on the floor
            mem_w32(dir_addr, (u32)mem_s32(ctx + 0x38));
    }
    if (w->run_flags & run_flags::ToCorner)  // into a corner
        mem_w32(dir_addr, (u32)angle_to_corner(w, w->dir));
    f32 speed = walk_speed(w, 0, 2);
    vec_from_angle(mem_s32(dir_addr), speed, &w->step_vec);
    if ((s8)wrestler_probe_contact(w, &w->step_vec, -1) != -1)
        return 0;
    u32 walls = wrestler_probe_walls(w, 2, &w->step_vec);
    if (walls == 0)
        return 1;
    if (!(w->run_flags & (run_flags::ToSide | run_flags::AtOpponent)))
        return 1;
    u16 place = w->place_action_flags;
    if (place & place_action_flags::OnApron)
        return 0;
    if (!(place & place_action_flags::OnFloor))
        return 1;
    if ((walls >> 16) == 0)
        return 1;
    return 0;
}

// N64 0x8011DFE4: running at side w->dir from close to it (past 150), facing away from it.
// No Mercy: run_toward_ropes_check (0x80110308). The position tested is point_120 (+0xAC / +0xB4), not
// pos; the side's back-facing angle is read inline from 0x8014E600.
s32 run_toward_ropes_check(Wrestler *w) {
    if (!(w->place_action_flags & place_action_flags::InRing))  // in the ring
        return 0;
    s32 near = 0;
    switch (w->dir) {
    case ring_side::Far: near = 150.0 < (f64)w->point_120.z; break;
    case ring_side::Right: near = 150.0 < (f64)w->point_120.x; break;
    case ring_side::Near: near = (f64)w->point_120.z < -150.0; break;
    case ring_side::Left: near = (f64)w->point_120.x < -150.0; break;
    default: break;
    }
    if (!near)
        return 0;
    return abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->dir), w->facing)) < 967;
}

// N64 0x8011E0F0: the buttons while running.
// No Mercy: run_inputs (0x80110410).
// - The rule test is g_match_rules 0x404 and the traits are attrs +0x34.
// - The reach test is 0x8013A43C's distance (at most the reach and within 12 of it).
// - The flying move off a run at a side goes by 0x8011FA68 (130-180 out toward the side).
// - The running break-up (B at an opponent pinning or holding someone, its +0x58 0x01 without 0x10, within
//   120) comes after run_attack_input and inside the ring / floor test.
// - The stick (stick_pushed) with one of the commands 104-107 (0x800F7C9C) starts a grapple attempt
//   step 8 (No Mercy's A + held_prev grab is gone).
// - B on the floor at an opponent on the apron at the same side, closer than 220 and with the way to it
//   within 1024 of straight in from that side, is state 0x2F, and the plain B (shoulder block) uses
//   0x800F4EC0 instead of the immediate set.
// - B with a weapon is state 0x08.
s32 run_inputs(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (w->run_flags & run_flags::Whipped) {  // whipped
        whip_run_inputs(w, g_cur_opponent, g_cur_pressed);
        return 0;
    }
    if (!(g_match_rules & (match_rules::OverTheTop | match_rules::InRingOnly))) {
        if ((w->place_action_flags & place_action_flags::OnApron) && (g_cur_opponent->place_action_flags & place_action_flags::OnFloor) && (g_cur_buttons & btn::A) &&
            (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x10000)) {
            wrestler_set_state_now(w, state::ApronDiveMove272);
            return 1;
        }
        if ((w->place_action_flags & place_action_flags::InRing) && (g_cur_opponent->place_action_flags & place_action_flags::OnFloor)) {
            s32 move = 0;
            if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x800) && ((g_cur_buttons & btn::A) || (s16)g_cur_stick_pushed != 0) &&
                (w->run_flags & run_flags::Directed) && !(w->run_flags & run_flags::ToCorner))
                move = 267;
            if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x200) && (g_cur_buttons & btn::A) && !(w->run_flags & run_flags::Directed))
                move = 265;
            if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x400) && (g_cur_buttons & btn::A) && (w->run_flags & run_flags::Directed))
                move = 266;
            if (move) {
                // In reach of the ropes ahead: 180, or 390 with the attrs' long-reach bit for the move.
                f32 reach;
                if (move == 267) {
                    reach = 180.0f;
                } else {
                    u32 long_reach = 0;  // ? unset in the original when move is neither (not reachable)
                    if (move == 266)
                        long_reach = 8;
                    if (move == 265)
                        long_reach = 4;
                    reach = 180.0f;
                    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & long_reach)
                        reach = 390.0f;
                }
                Vec3 rope_point;
                s32 side = side_point(&w->point_120, w->facing, &rope_point);
                w->run_target = (s16)side;  // No Mercy run_target
                f32 offset[4];  // dx, distance, dz, angle (s32 bits)
                if (!(u8)vec_xz_within(&w->point_120, &rope_point, reach, offset))
                    return 0;
                if ((f64)(reach - offset[1]) <= 12.0) {
                    w->move_num = (s16)move;
                    wrestler_set_state_now(w, state::RunningMoveOffTheSide);
                    return 1;
                }
                return 0;
            }
        }
    }
    if ((w->place_action_flags & g_cur_opponent->place_action_flags & place_action_flags::InRing) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80000) &&
        (w->run_flags & run_flags::Directed) && !(w->run_flags & run_flags::ToCorner) && (g_cur_pressed & btn::A) &&
        (u8)run_corner_stop(w, 0)) {
        wrestler_set_state(w, state::RunningFlyingMove);  // (No Mercy wrestler_set_state)
        return 1;
    }
    if ((u8)run_attack_input(ctx))
        return 1;
    if (!(w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor))) {  // in the ring or on the floor
        if (g_cur_pressed & btn::DPad)
            w->state_step = 3;
        return 0;
    }
    {
        Wrestler *o = g_cur_opponent;
        if ((w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)) && (g_cur_buttons & btn::B)) {
            u8 opp_hold = o->hold_flags;  // ? No Mercy's +0xF0 area
            if ((opp_hold & hold_flags::Holding) && !(opp_hold & hold_flags::RearHold)) {
                s32 angle;
                if ((u8)body_in_reach(w, g_cur_opponent, 120.0f, &angle, 1)) {
                    angle = abs_i(angle_diff(angle, w->facing));
                    if (angle < 512) {
                        wrestler_set_state_now(w, state::RunningBreakUpPinOrHold);
                        return 1;
                    }
                }
            }
        }
    }
    if ((s16)g_cur_stick_pushed != 0) {
        if ((u8)move_allowed(w, nullptr, 104) || (u8)move_allowed(w, nullptr, 105) || (u8)move_allowed(w, nullptr, 106) ||
            (u8)move_allowed(w, nullptr, 107)) {
            wrestler_set_state_now(w, state::GrappleAttempt);
            w->state_step = 8;
            return 1;
        }
    }
    u16 held = g_cur_buttons;
    if (held & btn::R) {
        wrestler_set_state_now(w, state::RunningRButtonMove);
        return 1;
    }
    if (held & btn::L) {
        w->state_step = 4;
        return 1;
    }
    if (held & btn::B) {
        if ((g_match_type & match_type::Cage) && (g_cur_opponent->place_action_flags & place_action_flags::CageWall)) {
            wrestler_set_state_now(w, state::RunAtCageClimber);
            return 1;
        }
        if (w->weapon_flags & weapon_flags::HoldingWeapon) {  // holding a weapon
            wrestler_set_state_now(w, state::RunningWeaponStrike);
            return 1;
        }
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            Wrestler *o = g_cur_opponent;
            if ((o->place_action_flags & place_action_flags::OnApron) && w->ring_zone == o->ring_zone && (f64)mem_f32(ctx + 0x30) < 220.0 &&
                abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone), mem_s32(ctx + 0x38))) < 1024) {
                // ctx +0x30: the distance to the opponent; +0x38: the angle to it
                wrestler_set_state_now(g_cur_wrestler, state::RunningFloorStrikeAtApronOpponent);
                return 1;
            }
        }
        wrestler_set_state(w, state::RunningShoulderBlock);  // (No Mercy wrestler_set_state)
        return 1;
    }
    if (g_cur_pressed & btn::DPad)
        w->state_step = 3;
    return 0;
}

// N64 0x8011E644: the whipped runner's reversal try (returns 0).
// No Mercy: whip_run_inputs (0x80110880). The trait is trait IrishWhip; the ring corner run at is an
// (x, z) pair from 0x8014E5B0 by dir and the distance is 0x8013A1A8's; the "tried" mark is run_flags
// 0x400 (set whether the roll succeeds or not) instead of scratch_flags 0x01; success adds 0x1000
// with A, 0x800 with the others.
// - It needs: in the ring, not role_flags 0x01, the trait, whipped (run_flags 0x20), in finisher mode or
//   against a whipper who is not, run_flags 0x08 without 0x80 or 0x400, a press of A / B / L / R, and
//   75.27-175.27 from that corner.
s32 whip_run_inputs(Wrestler *w, Wrestler *o, u16 pressed) {
    if (!(w->place_action_flags & place_action_flags::InRing))  // in the ring
        return 0;
    if (w->role_flags & role_flags::RingsideAlly)
        return 0;
    if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip))
        return 0;
    Vec3 side;
    side.x = mem_f32(A_RING_CORNERS + 8 * (s32)w->dir);
    side.y = 0.0f;  // never written by the original; 0x8013A1A8 reads only x and z
    side.z = mem_f32(A_RING_CORNERS_Z + 8 * (s32)w->dir);
    f32 dist = vec_xz_offset(&w->point_120, &side, nullptr);
    if (!(w->run_flags & run_flags::Whipped))
        return 0;
    if (!(w->meter_flags & meter_flags::FinisherMode) && (o->meter_flags & meter_flags::FinisherMode))  // finisher mode
        return 0;
    // The asm reads the word at +0x3C (scratch_flags and run_flags); the mask covers run_flags only.
    if ((((u32)w->scratch_flags << 16 | w->run_flags) &
         (run_flags::CornerReversalTried | run_flags::AfterHop | run_flags::ToCorner)) != run_flags::ToCorner)
        return 0;
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))  // A / B / L / R
        return 0;
    if (!(75.26911943162372 <= (f64)dist))
        return 0;
    if (!((f64)dist <= 175.26911943162372))
        return 0;
    u16 reversal_bits = run_flags::CornerReversalTried;
    if ((u8)chance_roll(w, nullptr, 3)) {
        if (pressed & btn::A)
            reversal_bits = (run_flags::CornerStrikeReversal | run_flags::CornerReversalTried);
        else
            reversal_bits = (run_flags::CornerTurnReversal | run_flags::CornerReversalTried);
    }
    w->run_flags |= reversal_bits;
    return 0;
}

// N64 0x8011E7AC: B at a downed opponent ahead: a running ground attack (0x6D).
// No Mercy: run_attack_input (0x801109D8). The place mask is 0x28 (ring / floor) and the down bit is
// +0x40 0x200; after the state change 0x8014BC98(w) is called.
s32 run_attack_input(u32 ctx) {
    (void)ctx;  // the context block: buttons +0x1C, self +0x08, opponent +0x0C
    Wrestler *w = g_cur_wrestler;
    if (!(g_cur_buttons & btn::B))
        return 0;
    Wrestler *o = g_cur_opponent;
    if (!(w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)))
        return 0;
    if (!(o->place_action_flags & place_action_flags::Down))  // ? down
        return 0;
    s32 angle;
    if (!(u8)body_in_reach(w, g_cur_opponent, 130.0f, &angle, 0))
        return 0;
    if (!(abs_i(angle_diff(angle, w->facing)) < 512))
        return 0;
    wrestler_set_state_now(w, state::RunningGroundAttack);
    weapon_release(w);
    return 1;
}

// N64 0x8011EFC0: one frame of the run: the step, what it meets, the ropes, the corners. 1 when the
// state changed.
// No Mercy: run_step (0x80110D7C). Much changed:
// - No start-position copy or area_change; run_collide comes before the interrupt check (0x800F7BD8).
// - keep_in_bounds_self's result is used as two halves (d-pad bits in both; low: ropes / ring sides, high: barrier).
// - The whipped runner on the floor hits a corner of the ring (0x8014DF70, within 55: 0x17) or a side (0x15, dir
//   from dpad_to_side), or by the high bits the barrier (0x16).
// - In the ring at the ropes a whipped runner rebounds (0x04), after a hop-over before frame 20 at a
//   side 0x8012D340 allows goes over the top (0x7B), or in the cage is knocked down (0x30,
//   hit_flags |= 0x420000) / back (0x38, hit_flags = 0x420000).
// - Unwhipped at the ropes: in the ring the rebound, on the apron the climb (with pose_flags 0x1000), on
//   the floor input_weapon_grab.
// - At an opponent run input_weapon_grab by facing.
// - The corner taunt needs only the stick (no weapon test) and calls 0x8014BC98.
// - The corner slump counts statistic 79 for the opponent and calls 0x800F6964 on it.
s32 run_step(u32 ctx, s32 mode) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    wrestler_translate_xz(w, &w->step_vec);  // x / z translate (No Mercy wrestler_translate)
    s32 run_mode = (s16)mode;
    if ((u8)run_collide(g_cur_wrestler, run_mode, g_cur_buttons))
        return 1;
    if ((u8)match_play_stopped())  // No Mercy match_play_stopped
        goto back_to_run;
    {
        u32 bounds = keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
        if (bounds == 0 || run_mode != 1)
            goto corner;
        w = g_cur_wrestler;
        u16 run_flags = w->run_flags;
        if (!(run_flags & run_flags::ToSide))  // not to a side
            goto at_opponent;
        if (run_flags & run_flags::Whipped) {  // whipped
            if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
                if (bounds & 0xFFFF) {
                    // Into a corner of the ring: within 55 of one of its four outer corners (x, z) at 0x8014DF70.
                    for (s32 i = 0; i < 4; i++) {
                        Vec3 corner;
                        corner.x = mem_f32(0x8014DF70 + 8 * i);
                        corner.y = 0.0f;  // never written by the original; 0x8013A43C reads only x and z
                        corner.z = mem_f32(0x8014DF74 + 8 * i);
                        if ((u8)vec_xz_within(&g_cur_wrestler->point_120, &corner, 55.0f, nullptr)) {
                            wrestler_set_state_now(g_cur_wrestler, state::RunKnockoutFall);
                            return 1;
                        }
                    }
                    g_cur_wrestler->dir = (s16)dpad_to_side((u16)bounds);
                    wrestler_set_state_now(g_cur_wrestler, state::RunIntoWall);
                    return 1;
                }
                u32 high_bits = bounds >> 16;
                g_cur_wrestler->dir = (s16)dpad_to_side((u16)high_bits);
                if ((high_bits & 0x2000) && (high_bits & 0x800))
                    goto back_to_run;
                s32 facing_dir8 = (s16)angle_dir8(g_cur_wrestler->facing);
                if (!(high_bits & mem_u16(A_DIR8_BUTTONS + 2 * facing_dir8)))
                    return 0;
                wrestler_set_state_now(g_cur_wrestler, state::RunIntoBarrier);
                return 1;
            }
            // In the ring or on the apron: the side bits for dir's axis (0x8014DF60[dir & 1]).
            if (!(bounds & mem_u32(0x8014DF60 + 4 * (w->dir & 1))))
                goto at_opponent;
            if (!(run_flags & run_flags::AfterHop) || !(run_flags & run_flags::Hopping)) {
                wrestler_set_state_now(g_cur_wrestler, state::RunningRopeRebound);
                return 1;
            }
            // Still in the hop-over: from behind; before frame 20 at a side it can go over.
            w->hit_flags = hit_flags::FromBehind;
            w = g_cur_wrestler;
            if (!(w->anim_frame < 20) || !(u8)knockdown_dir_from_zone(w, (u16)bounds)) {
                wrestler_set_state_now(g_cur_wrestler, state::RunningRopeRebound);
                return 1;
            }
            if (g_match_type & match_type::Cage) {  // cage
                if ((u8)chance_check(500)) {
                    g_cur_wrestler->hit_flags |= (hit_flags::IntoWall | hit_flags::NoDamage);
                    wrestler_set_state_now(g_cur_wrestler, state::KnockedDown);
                } else {
                    g_cur_wrestler->hit_flags = (hit_flags::IntoWall | hit_flags::NoDamage);
                    wrestler_set_state_now(g_cur_wrestler, state::KnockedBack);
                }
                return 1;
            }
            wrestler_set_state_now(g_cur_wrestler, state::KnockedOverTopRope);
            return 1;
        }
        if (run_flags & run_flags::OutsideDiagonal) {  // diagonal run outside the ring
            if ((u8)input_weapon_grab(ctx, (u16)(bounds >> 16)))
                return 1;
            goto back_to_run;
        }
        if (!(bounds & mem_u32(0x8014DF60 + 4 * (w->dir & 1))))
            goto at_opponent;
        {
            u16 place = w->place_action_flags;
            if (place & place_action_flags::InRing) {  // in the ring: the rebound
                wrestler_set_state_now(w, state::RunningRopeRebound);
                return 1;
            }
            if (place & place_action_flags::OnApron) {  // along the apron into its corner: up onto the turnbuckle with C-down
                s32 move = climb_check(w, g_cur_opponent);
                if ((s16)move == 0)
                    goto back_to_run;
                if (!(g_cur_buttons & btn::CDown))
                    goto back_to_run;
                g_cur_wrestler->pose_flags &= (u16)~pose_flags::CounterClockwise;
                u16 zone = g_cur_wrestler->ring_zone;  // lhu
                u16 new_dir = zone;
                if ((s16)side_input_check(g_cur_wrestler, (u16)bounds) == run_mode) {
                    new_dir = (u16)((zone - 1) & 3);
                    g_cur_wrestler->pose_flags |= pose_flags::CounterClockwise;  // counter-clockwise
                }
                g_cur_wrestler->dir = (s16)new_dir;
                if (!(u8)corner_free(g_cur_wrestler))
                    goto back_to_run;
                g_cur_wrestler->move_num = (s16)move;
                g_cur_wrestler->pose_flags |= pose_flags::RunningClimb;  // the climb comes from the run
                wrestler_set_state_now(g_cur_wrestler, state::TurnbucklePerch);
                return 1;
            }
            if (place & place_action_flags::OnFloor) {  // on the floor
                if ((u8)input_weapon_grab(ctx, (u16)(bounds >> 16)))
                    return 1;
                goto back_to_run;
            }
        }
    at_opponent:
        // A run at the opponent (run_flags 0x04 without 0x02 / 0x08) meeting a side while facing 23-2025
        // off the line along that side (sides 0x8014DF60, line angles 0x8014DF68, two axes): not parallel to it.
        // The asm reads the word at +0x3C (scratch_flags and run_flags); the mask covers run_flags only.
        if ((((u32)g_cur_wrestler->scratch_flags << 16 | g_cur_wrestler->run_flags) &
             (run_flags::ToCorner | run_flags::AtOpponent | run_flags::ToSide)) != run_flags::AtOpponent)
            goto corner;
        for (s32 i = 0; i < 2; i++) {
            if (!(bounds & mem_u32(0x8014DF60 + 4 * i)))
                continue;
            if ((u32)(abs_i(angle_diff(g_cur_wrestler->facing, mem_s32(0x8014DF68 + 4 * i))) - 23) < 2003) {
                if ((u8)input_weapon_grab(ctx, (u16)(bounds >> 16)))
                    return 1;
                goto back_to_run;
            }
        }
    }
corner:
    // The asm reads the word at +0x3C (scratch_flags and run_flags); the mask covers run_flags only.
    if ((((u32)g_cur_wrestler->scratch_flags << 16 | g_cur_wrestler->run_flags) &
         (run_flags::Whipped | run_flags::ToCorner)) == run_flags::ToCorner) {
        // Running (not whipped) at the corner ahead, free: the stick taunts, C-down climbs.
        s32 near_corner = (s16)nearest_corner(g_cur_wrestler, nullptr, 2);
        if (near_corner != ring_corner::None && near_corner == g_cur_wrestler->dir && (u8)corner_free(g_cur_wrestler)) {
            if ((s16)g_cur_stick_pushed != 0) {
                weapon_release(g_cur_wrestler);
                wrestler_set_state_now(g_cur_wrestler, state::CornerTaunt);
                return 1;
            }
            if (g_cur_buttons & btn::CDown) {
                s32 move = climb_check(g_cur_wrestler, g_cur_opponent);
                if ((s16)move != 0) {
                    g_cur_wrestler->move_num = (s16)move;
                    wrestler_set_state_now(g_cur_wrestler, state::TurnbucklePerch);
                    return 1;
                }
            }
        }
    }
    if (!(g_cur_wrestler->run_flags & run_flags::ToCorner))  // not into a corner
        return 0;
    {
        s32 corner_hit = nearest_corner(g_cur_wrestler, nullptr, 0);
        if ((s16)corner_hit == ring_corner::None)
            return 0;
        w = g_cur_wrestler;
        if (!(w->run_flags & (run_flags::AfterHop | run_flags::Whipped))) {  // neither whipped nor after a hop-over
            if ((s16)corner_hit == w->dir)
                goto back_to_run;
            return 0;
        }
        w->dir = (s16)corner_hit;
        s32 new_state;
        if (g_cur_wrestler->run_flags & run_flags::CornerTurnReversal) {
            new_state = state::TurningInCorner;
        } else if (g_cur_wrestler->run_flags & run_flags::CornerStrikeReversal) {
            new_state = state::CornerReboundStrike;
        } else {
            if (!(u8)corner_free(g_cur_wrestler))
                goto back_to_run;
            g_cur_wrestler->pose_flags &= (u16)~pose_flags::FaceDown;
            stats_slot_count(g_cur_opponent, 79);
            stats_count_landed(g_cur_opponent);
            new_state = state::SlumpedInCorner;
        }
        wrestler_set_state_now(g_cur_wrestler, new_state);
        return 1;
    }

back_to_run:
    wrestler_set_state_now(g_cur_wrestler, state::Running);
    g_cur_wrestler->state_step = 3;
    return 1;
}

// N64 0x8011F938: while running with C-down held, picks a downed wrestler ahead as the one to jump over:
// 1 when it becomes the target (+0x41C = its slot), 2 when it already is, 0 otherwise.
// No Mercy: run_target_downed (0x801117E4). The place test needs both in the ring or both on the floor
// (+0x40 & 0x28, no raised places); the down bit is +0x40 0x200; the startup-turn bit is run_flags 0x8000
// and its heading +0x80; the angle is 0x8013A1A8's (its fourth word).
s32 run_target_downed(Wrestler *w, Wrestler *o, u16 held) {
    if (w->run_flags & run_flags::Whipped)  // whipped
        return 0;
    if (!(held & btn::CDown))
        return 0;
    if (!(w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)))  // both in the ring (0x08) or both on the floor (0x20)
        return 0;
    if (!(o->place_action_flags & place_action_flags::Down))  // down
        return 0;
    if (w->runner_slot == o->slot)  // already the target (No Mercy's leap_over_slot)
        return 2;
    f32 offset[4];  // dx, distance, dz, then the angle as an s32
    vec_xz_offset(&w->point_120, &o->point_120, offset);
    s32 heading = (w->run_flags & run_flags::StartupTurn) ? w->run_dir_copy : w->facing;  // +0x80: the run direction
    s32 angle;
    std::memcpy(&angle, &offset[3], 4);
    if (!(abs_i(angle_diff(angle, heading)) < 682))
        return 0;
    w->runner_slot = o->slot;
    if (w->run_flags & run_flags::StartupTurn)
        w->facing = w->run_dir_copy;
    return 1;
}

// N64 0x8011FA20: run_step, and when it did not change the state the corner stop (0x8011FA68). 1 only
// when the corner stop stopped it: a state changed by run_step returns 0.
// No Mercy: corner_run_step (0x801118D8). No difference found.
s32 corner_run_step(u32 ctx) {
    if ((u8)run_step(ctx, 1))
        return 0;
    return (u8)run_corner_stop(g_cur_wrestler, 1) != 0;  // ctx +0x08; No Mercy's run_corner_stop
}

// N64 0x8012C8A4: rolling to the ring side `dir` (ring_zone_of), staying in the ring.
// No Mercy: state_99_roll (0x8011F590). Animations 5968-5973 (No Mercy's 12135-12140); step 1 leaves
// step_vec.y unwritten.
// - Step 0: 5968 / 5970 (5969 / 5971 with pose_flags 0x01) by the angle to the side, mode 6.
// - Step 1: keep_in_bounds_self; at its end (turned half round unless face down) anim_end_apply and the
//   roll toward the next side: 5972 rolling to dir + 1, 5973 to dir - 1, its step to the 185 line and
//   turn spread over its length.
// - Step 2: the turn, the step, keep_in_bounds_self; at its end its anim + 2.
// - Step 3: the events (0x200).
void state_9D_roll_to_ring_side_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        w->dir = (s16)ring_zone_of(&w->pos);
        s32 side_offset = angle_diff(w->facing, mem_s32(A_SIDE_ANGLES + 4 * (s32)w->dir));
        s32 anim;
        if (w->pose_flags & pose_flags::FaceDown)  // face down
            anim = (side_offset < 1 ? 0x1753 : 0) | 0x1751;
        else
            anim = (side_offset > 0 ? 0x1752 : 0) | 0x1750;
        wrestler_set_anim(w, (s16)anim, 6);
        w->state_step++;
        return;
    }
    case 1: {
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        if (!(w->pose_flags & pose_flags::FaceDown))
            w->facing = angle_add(w->facing, 2048);
        anim_end_apply(w);
        s32 cur_anim = w->anim_id;
        s32 anim, target_angle;
        if (cur_anim >= 5968 && cur_anim < 5970) {
            anim = 5972;
            target_angle = mem_s32(A_SIDE_ANGLES + 4 * ((w->dir + 1) & 3));
        } else if (cur_anim >= 5970 && cur_anim < 5972) {
            anim = 5973;
            target_angle = mem_s32(A_SIDE_ANGLES + 4 * ((w->dir - 1) & 3));
        } else {
            // ? Below 5968 (0x8012C9DC) or from 5972 (0x8012CA00) the original sets neither s0 (the
            // animation) nor s2 (the target angle): wrestler_set_anim and the turn get the caller's
            // registers. Not reached while step 0 always sets 5968-5971.
            WM_UNDECOMPILED("state_9D_roll_to_ring_side_body: an animation out of range");
        }
        wrestler_set_anim(w, (s16)anim, 1);
        s32 n = w->anim_player[4];  // the anim player's frame count (No Mercy anim_player[AP_FRAMES])
        // ? the original's div traps (break) when n is 0
        w->turn_step = WM_DIV(angle_diff(target_angle, w->facing), n);
        switch (w->dir) {
        case ring_side::Far:
            w->step_vec.x = 0.0f;
            w->step_vec.z = (f32)((185.0 - (f64)w->point_120.z) / (f64)n);
            break;
        case ring_side::Right:
            w->step_vec.x = (f32)((185.0 - (f64)w->point_120.x) / (f64)n);
            w->step_vec.z = 0.0f;
            break;
        case ring_side::Near:
            w->step_vec.x = 0.0f;
            w->step_vec.z = (f32)((-185.0 - (f64)w->point_120.z) / (f64)n);
            break;
        case ring_side::Left:
            w->step_vec.x = (f32)((-185.0 - (f64)w->point_120.x) / (f64)n);
            w->step_vec.z = 0.0f;
            break;
        default:
            break;
        }
        w->state_step++;
        return;
    }
    case 2:
        w->facing = angle_add(w->facing, w->turn_step);
        wrestler_translate_xz(w, &w->step_vec);
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (s16)(w->anim_id + 2), 1);
        w->state_step++;
        return;
    case 3:
        move_event(ctx, 0x200);
        return;
    default:
        return;
    }
}

// N64 0x80138900: probe: moves the wrestler by delta (or not at all), returns what wrestler_push_apart
// reports it overlaps (a slot, 100+ an object, -1 none, skipping `exclude`), then moves it back.
// No Mercy: wrestler_probe_contact (0x8012BF50). wrestler_push_apart takes five arguments here (no other
// record); the move is 0x8013D9B0, which reads only x and z, so only those are negated.
s32 wrestler_probe_contact(Wrestler *w, Vec3 *delta, s32 exclude) {
    Vec3 move;
    move.y = 0.0f;  // ? never written by the original when delta is null; 0x8013D9B0 reads only x and z
    if (delta == nullptr) {
        move.x = 0.0f;
        move.z = 0.0f;
    } else {
        move = *delta;  // the original copies four words (delta + 0x0C too); only x and z are used
    }
    wrestler_translate_xz(w, &move);
    s32 contact = wrestler_push_apart(w, 0.0f, 0, (s8)exclude, 0);
    move.x = -move.x;
    move.z = -move.z;
    wrestler_translate_xz(w, &move);
    return (s8)contact;
}

// N64 0x801391B8: probe: moves the wrestler by delta, returns keep_in_bounds' wall-direction bits for the
// given joints, then moves it back.
// No Mercy: wrestler_probe_walls (0x8012C884). The result is the whole word (No Mercy's u16); the move is
// 0x8013D9B0, which reads only x and z, and only those are negated.
u32 wrestler_probe_walls(Wrestler *w, s32 joints, Vec3 *delta) {
    wrestler_translate_xz(w, delta);
    u32 wall_dirs = keep_in_bounds(w, nullptr, nullptr, 1.0f, nullptr, nullptr, 0, 0, (u32)joints, 0);
    Vec3 back;
    back.x = -delta->x;
    back.y = 0.0f;  // ? never written by the original; 0x8013D9B0 reads only x and z
    back.z = -delta->z;
    wrestler_translate_xz(w, &back);
    return wall_dirs;
}

// N64 0x8013B5B0: the common end of a move's or state's animation (once anim_frames_left < 2): by
// `events` a generic move's damage, a statistic, the move's damage, a chain, then the end pose and the
// settle (state 0x33) or wrestler_settle_pose. Returns 1 when the animation ended.
// No Mercy: move_event (0x8012F660).
// - The statistic comes before the damage and the chain (No Mercy: after the chain) and takes a kind
//   from 0x8014EDA0 plus 0x800F6964.
// - apply_damage takes the move's owner, the attacker and the defender (No Mercy's hit_move_copy is
//   folded in).
// - No contact_flags StrikeDodged keep.
// By `events` bit:
// - 0x40: generic move 0x8014ED80[events & 0x3F] on itself, apply_damage(w, opponent, w).
// - 0x80: stats_slot_count on itself (on the opponent with 0x100), kind 0x8014EDA0[events & 0x3F],
//   0x800F6964.
// - 0x2000: apply_damage(w, w, opponent), or with 0x4000 apply_damage(opponent, opponent, w).
// - 0x400: move_chain_check; a chain returns 1 at once.
// - anim_end_apply, wrestler_unpair; 0x200: 0x800F76E8 and, with 0x800, move_aftermath_check (on the
//   opponent with 0x1000, else itself); otherwise state 0x33.
s32 move_event(u32 ctx, s32 events) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (!(w->anim_frames_left < 2))
        return 0;
    if (events & 0x40) {
        wrestler_set_generic_move(g_cur_wrestler, mem_u8(0x8014ED80 + (events & 0x3F)));  // No Mercy's wrestler_set_generic_move
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
    }
    if (events & 0x80) {
        Wrestler *who = (events & 0x100) ? g_cur_opponent : g_cur_wrestler;
        stats_slot_count(who, mem_u8(0x8014EDA0 + (events & 0x3F)));  // the statistic kind by events
        stats_count_landed(who);
    }
    if (events & 0x2000) {
        if (events & 0x4000)
            apply_damage(g_cur_opponent, g_cur_opponent, g_cur_wrestler);
        else
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
    }
    if ((events & 0x400) && (u8)move_chain_check(ctx))
        return 1;
    anim_end_apply(g_cur_wrestler);
    wrestler_unpair(g_cur_wrestler);
    if (events & 0x200) {
        wrestler_settle_pose(g_cur_wrestler);  // No Mercy's wrestler_settle_pose
        if (events & 0x800) {
            Wrestler *who = (events & 0x1000) ? g_cur_opponent : g_cur_wrestler;
            move_aftermath_check(who, g_cur_opponent, g_cur_wrestler, 2);
        }
        return 1;
    }
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
    return 1;
}

// N64 0x8013BF8C: at the end of an animation: end_pose from the anim player's end pose (+0x42F),
// facing += its turn (+0x428), pose_lying_set_flags, then anim_end_height.
// No Mercy: anim_end_apply (0x8012FFF0). No difference found.
void anim_end_apply(Wrestler *w) {
    w->end_pose = w->anim_player[7];
    w->facing = angle_add(w->facing, wf<s32>(w, 0x428));
    pose_lying_set_flags(w);
    anim_end_height(w);
}

// N64 0x8013BFD4: after an animation, by its end place (+0x42E): 2 -> y 0, 1 / 3 -> y 90, then
// anim_end_location.
// No Mercy: anim_end_height (0x80130038). Place 7 sets no height, and there is no place-0 height after
// anim_end_location.
void anim_end_height(Wrestler *w) {
    switch (w->anim_player[6]) {  // the anim player's end place (No Mercy AP_END_PLACE)
    case 2:
        w->pos.y = 0.0f;
        break;
    case 1:
    case 3:
        w->pos.y = 90.0f;
        break;
    default:
        break;
    }
    anim_end_location(w);
}

// N64 0x8013F204: the d-pad as a ring side (0 up, 1 right, 2 down, 3 left), or -1.
// No Mercy: dpad_to_side (0x80132EEC). No difference found.
s32 dpad_to_side(u16 held) {
    if (held & btn::DUp)
        return ring_side::Far;
    if (held & btn::DRight)
        return ring_side::Right;
    if (held & btn::DDown)
        return ring_side::Near;
    return (held & btn::DLeft) ? ring_side::Left : ring_side::None;
}

// N64 0x8013F2C8: the d-pad diagonal as a ring corner (0 up-right, 1 down-right, 2 down-left, 3 up-left),
// or -1 when not a diagonal.
// No Mercy: dpad_diagonal_quadrant (0x80132F90). No difference found.
s32 dpad_diagonal_quadrant(u16 held) {
    u16 dpad = held & btn::DPad;
    if (dpad == (btn::DUp | btn::DRight))
        return ring_corner::FarRight;
    if (dpad == (btn::DDown | btn::DRight))
        return ring_corner::NearRight;
    if (dpad == (btn::DDown | btn::DLeft))
        return ring_corner::NearLeft;
    return dpad != (btn::DUp | btn::DLeft) ? ring_corner::None : ring_corner::FarLeft;
}

// No N64 address of its own: inlined twice into climb_check (No Mercy's file keeps it static as
// dive_target_down). Whether o counts as down for a dive: not in a hold (+0x58 bits 0x3 clear), by
// place_action_flags bit 0x200; in a hold states 71-72 are down, 75-78 by the hold's move record (+0x1C bit
// 0x800000 clear: down), the rest standing.
static bool dive_target_down(Wrestler *o) {
    u8 hold_flags = o->hold_flags;  // ? No Mercy's action_flags InHold (0x3) / Holding (0x1) sit here
    if (!(hold_flags & hold_flags::InHold))
        return (o->place_action_flags & place_action_flags::Down) != 0;  // ? No Mercy's action_flags Down sits here
    s32 cur_state = o->state;
    if (cur_state < state::PinAttacker)
        return false;
    if (cur_state < state::GroundGrappleAttacker)
        return true;
    if (cur_state >= state::Blocking || cur_state < state::GroundHoldAttacker)
        return false;
    u32 move_rec;
    if (hold_flags & hold_flags::Holding) {  // the holder: its own move record
        move_rec = o->move;
    } else {
        // the one held: the holder's move record (the original does not check the slot)
        if ((u32)o->opponent >= 4) WM_UNDECOMPILED("dive_target_down: opponent slot out of range");
        move_rec = g_wrestlers[o->opponent].move;
    }
    return !(mem_u32(move_rec + 0x1C) & 0x800000);
}

// N64 0x80145624: the dive w may make from the turnbuckle at `o` (0 for none), by w's trait attrs
// +0x34.
// No Mercy: climb_check (0x8013A738). Traits are at attrs +0x34 (not +0x38); the carry and floor tests
// use place_action_flags 0x20 alone (No Mercy also takes its raised-place bit); the in-hold down states are 71-72
// and 75-78 and the hold move's flag word is +0x1C.
// - At a wrestler in state 141 (step below 3): 279 / 280 (traits 0x100000, 0x200000 when it is on
//   the floor).
// - On the apron or the cage wall (place_action_flags 0x90): 263 (traits 0x80).
// - In the ring: at a downed opponent 262 if allowed, else 261 (traits 0x40); at a standing one 257
//   if allowed, else 256 (traits 0x20); otherwise on to the floor test.
// - On the floor: 264 at a downed one (traits 0x100), else 263 (0x80).
s32 climb_check(Wrestler *w, Wrestler *o) {
    if (o->state == state::CarryDefender && o->state_step < 3) {  // 0x8D (No Mercy's CarryDefender is 0x82)
        u32 trait_bit = (o->place_action_flags & place_action_flags::OnFloor) ? 0x200000 : 0x100000;  // on the floor
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & trait_bit)
            return (trait_bit & 0x200000) ? 280 : 279;
    }
    if ((o->place_action_flags & (place_action_flags::CageWall | place_action_flags::OnApron)) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80))  // on the apron / cage wall
        return 263;
    if (o->place_action_flags & place_action_flags::InRing) {  // in the ring
        if (dive_target_down(o)) {
            if ((u8)move_allowed(w, o, 262))  // move_allowed
                return 262;
            if (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x40)
                return 261;
        } else {
            if ((u8)move_allowed(w, o, 257))  // move_allowed
                return 257;
            if (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x20)
                return 256;
        }
    }
    if (!(o->place_action_flags & place_action_flags::OnFloor))  // on the floor
        return 0;
    if (dive_target_down(o))
        return (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x100) ? 264 : 0;
    return (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80) ? 263 : 0;
}

// N64 0x8014A9EC: for a wrestler settling on the apron: clears update_flags bit 0x1, sets ring_zone from
// point_120, faces back in from that side (0x8014E600) and snaps x or z to the apron line (+-265) of
// that side.
// No Mercy: apron_settle_on_side (0x8013F8E4). The facing is read
// inline from the side table at 0x8014E600.
void apron_settle_on_side(Wrestler *w) {
    w->update_flags &= (u16)~update_flags::RunAgain;  // ? No Mercy's update_flags RunAgain
    w->ring_zone = (s16)ring_zone_of(&w->point_120);
    // the side's back-facing angle (No Mercy's side_back)
    w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone);
    w->pos.x = w->point_120.x;
    w->pos.z = w->point_120.z;
    switch (w->ring_zone) {
    case ring_side::Far: w->pos.z = 265.0f; break;
    case ring_side::Right: w->pos.x = 265.0f; break;
    case ring_side::Near: w->pos.z = -265.0f; break;
    case ring_side::Left: w->pos.x = -265.0f; break;
    default: break;
    }
}

// N64 0x800EF358: state 0x03, running: the handler only passes the context block (0x801588F0) to its worker
// (0x8011CD90, state_03_running_body).
// No Mercy: state_03_running (0x8010EFB0). The body is not here: it is in the worker, which takes the context block's
// address.
void state_03_running() {
    state_03_running_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF378: state 0x04, rebounding off the ropes while running: the handler only passes the context block
// (0x801588F0) to its worker (0x8011D2BC, state_04_running_rope_rebound_body).
// No Mercy: state_04_running_rope_rebound (0x8010F624). The body is not here: it is in the worker, which takes the
// context block's address.
void state_04_running_rope_rebound() {
    state_04_running_rope_rebound_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF398: state 0x05, the runner's bump: the handler only passes the context block (0x801588F0) to its worker
// (0x8011D7A8, state_05_runner_bump_body).
// No Mercy: state_05_runner_bump (0x8010FB2C). The body is not here: it is in the worker, which takes the context
// block's address.
void state_05_runner_bump() {
    state_05_runner_bump_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF3B8: state 0x06, a running R-button move: the handler only passes the context block (0x801588F0) to
// its worker (0x8011D964, state_06_running_r_button_move_body).
// No Mercy: state_06_running_r_button_move (0x8010FCDC). The body is not here: it is in the worker, which takes the
// context block's address.
void state_06_running_r_button_move() {
    state_06_running_r_button_move_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF544: states 0x0E and 0x10 (both in this game's table), being shoved: the handler only passes the
// context block (0x801588F0) to its worker (0x80129924, state_0E_shove_at_wall_defender_body).
// No Mercy: state_0E_shove_at_wall_defender (0x8011B934). The body is not here: it is in the worker, which takes the
// context block's address.
void state_0E_shove_at_wall_defender() {
    state_0E_shove_at_wall_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF5E4: states 0x15 and 0x16 (both in this game's table), run into a wall: the handler only passes
// the context block (0x801588F0) to its worker (0x8011C4E4, state_15_run_into_wall_body).
// No Mercy: state_15_run_into_wall (0x800E6424). The body is not here: it is in the worker, which takes the
// context block's address.
void state_15_run_into_wall() {
    state_15_run_into_wall_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF604: state 0x17, falling from a running knockout: the handler only passes the context block
// (0x801588F0) to its worker (0x8011C714, state_17_run_knockout_fall_body).
// No Mercy: state_16_run_knockout_fall (0x8010E9AC). The body is not here: it is in the worker, which takes the
// context block's address.
void state_17_run_knockout_fall() {
    state_17_run_knockout_fall_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF624: state 0x18, slumped in the corner: the handler only passes the context block (0x801588F0) to its
// worker (0x8011C77C, state_18_slumped_in_corner_body).
// No Mercy: state_18_slumped_in_corner (0x8010E9E8). The body is not here: it is in the worker, which takes the
// context block's address.
void state_18_slumped_in_corner() {
    state_18_slumped_in_corner_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF644: state 0x19, stopping and turning from a run: the handler only passes the context block
// (0x801588F0) to its worker (0x8011CB24, state_19_turning_in_corner_body).
// No Mercy: state_19_turning_in_corner (0x8010EC90). The body is not here: it is in the worker, which takes the
// context block's address.
void state_19_turning_in_corner() {
    state_19_turning_in_corner_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3A68: state 0x7C, a running move at a target: the handler only passes the context block (0x801588F0)
// to its worker (0x80146BB0, state_7C_running_move_off_the_side_body).
// No Mercy: state_71_running_target_move (0x8013BB78). The body is not here: it is in the worker, which takes the
// context block's address.
void state_7C_running_move_off_the_side() {
    state_7C_running_move_off_the_side_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3AE8: the running flying move: the whole handler is one call into the body at 0x801467F4 with the
// context block (A_CUR_SLOT), which runs corner_run_step, starts move 278 and its flight.
// No Mercy: state_78_running_move (0x8013B9E0). The body is not inline here: it is the separate function
// 0x801467F4 (its step 0 also calls stats_slot_count(w, 0) after wrestler_set_anim, which No Mercy's does not).
void state_83_running_flying_move() {
    state_83_running_flying_move_body(A_CUR_SLOT);
}

// N64 0x800F46F8: C-down leap over a downed wrestler ahead (slot at +0x41C).
// No Mercy: state_9E_leapfrog (0x800EAD70).
// - keep_in_bounds_self comes first, not last.
// - The step switch only runs steps 0 / 1 (step 0 falls into step 1).
// - No `touched < 4` check.
// - The downed test is place_action_flags 0x200 (No Mercy action_flags Down).
// - The animation is 5817.
// Steps:
// - Kept in bounds first.
// - Step 0: sets animation 5817, gives the downed one the jump's length (+0x42C) as escape unless its
//   scratch_flags 0x02, and faces turn_step.
// - Then (step 0 or 1): a contact slides it 4, or 8 from frame 14 when the wrestler touched has place_action_flags
//   0x200; the events.
void state_A2_leap_over_downed_opponent() {
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        wrestler_set_anim(g_cur_wrestler, 5817, 3);
        w = g_cur_wrestler;
        s8 downed = w->runner_slot;  // No Mercy leap_over_slot
        if ((u32)downed >= 4) WM_UNDECOMPILED("leapfrog: downed slot out of range");  // the original does not check
        if (!(g_wrestlers[downed].scratch_flags & 0x2))
            g_wrestlers[downed].escape = (s16)((u16)g_wrestlers[downed].escape + w->anim_player[4]);  // the jump's length
        g_cur_wrestler->facing = g_cur_wrestler->turn_step;
        g_cur_wrestler->state_step++;
    } else if (step != 1) {
        return;
    }
    s8 touched = (s8)wrestler_probe_contact(g_cur_wrestler, nullptr, -1);
    if (touched != -1) {
        if ((u32)touched >= 4) WM_UNDECOMPILED("leapfrog: contact slot out of range");  // the original does not check
        if (!(g_wrestlers[touched].place_action_flags & place_action_flags::Down))
            wrestler_slide(g_cur_wrestler, 4.0f);
        else if (!(g_cur_wrestler->anim_frame < 14))
            wrestler_slide(g_cur_wrestler, 8.0f);
    }
    move_event(A_CUR_SLOT, 0);
}

// N64 0x800F4B10: a running grapple: the whole handler is one call into 0x80138280 with the context block
// (A_CUR_SLOT). The body:
// - state_bounds;
// - then grapple_defender_anim and the opponent's style-1 animation;
// - count_timer (+0x16) counted up to slide_frames, turning by turn_step each frame;
// - move_event 6656 at step 2.
// No Mercy: state_A1_running_grapple_defender (0x8012A034), which plays the attacker's animation + 1, slides with
// pair_slide_step and runs events 0x7A00.
void state_A5_running_grapple_defender() {
    state_A5_running_grapple_defender_body(A_CUR_SLOT);
}

// N64 0x8011F5D4: what a running wrestler runs into (only wrestlers here). 1 when it took over.
// No Mercy: run_collide (0x801112F0).
// - No objects / ladders (the contact is always used as a wrestler slot); no +0x68 store of the contact.
// - +0x41C is set to -1 when nothing is touched.
// - No strike_flags clears.
// - The whipped run only has the corner-slump case (no draped-on-ropes, no ladder).
// - The apron collision tests place_action_flags 0x41 at once (No Mercy action_flags Busy, location AtCornerPost).
// Cases, in order:
// - Nothing touched: +0x41C = -1, 0.
// - pose_flags 0x02 (from behind) cleared on both, set from relative_position (No Mercy relative_position) bits 2 / 8.
// - Another runner (place_action_flags 0x800): from the apron (place_action_flags 0x10) both knocked down (0x30) with
//   hit_flags 0x20400, each the other's pair; else both drop weapons and bounce (0x05).
// - A blocker (state 0x4F / 0x50) not from behind: the runner drops its weapon and bounces (0x05), the blocker
//   0x50 at step 2.
// - Whipped (run_flags 0x20) into a corner slump (0x18): runner bounces, the slumped one knocked down, hit 4.
// - run_target_downed 1: weapon dropped, the leap over the downed one (0xA3); other nonzero: 0.
// - Ignored: the pair after a hop (run_flags 0x80) in 0x1D; anyone in 0x1D with scratch_flags 0x01.
// - Not on the apron: the run stops (0x03 step 3). From the apron into one without place_action_flags 0x41: both
//   knocked down; else mode != 0: the run stops; otherwise reversal_flags 0x02, step_vec x / z zeroed, 0.
s32 run_collide(Wrestler *w, s32 mode, u16 buttons) {
    s8 contact = (s8)wrestler_probe_contact(w, nullptr, -1);
    if (contact == -1) {
        w->runner_slot = -1;  // No Mercy leap_over_slot
        return 0;
    }
    w->pose_flags &= (u16)~pose_flags::FromBehind;
    if ((u32)contact >= 4) WM_UNDECOMPILED("run_collide: contact slot out of range");  // the original does not check
    Wrestler *o = &g_wrestlers[contact];
    o->pose_flags &= (u16)~pose_flags::FromBehind;
    u16 relative = relative_position(w, o);  // No Mercy relative_position
    if (relative & 0x2)
        w->pose_flags |= pose_flags::FromBehind;  // from behind
    if (relative & 0x8)
        o->pose_flags |= pose_flags::FromBehind;
    if (o->place_action_flags & place_action_flags::Running) {
        // Two runners.
        if (w->place_action_flags & place_action_flags::OnApron) {
            // From the apron: both go down.
            wrestler_set_state_free(w, state::KnockedDown);  // (No Mercy wrestler_set_state_free)
            wrestler_set_state_free(o, state::KnockedDown);
            w->hit_flags = (hit_flags::NoDamage | hit_flags::OffApron);
            o->hit_flags = (hit_flags::NoDamage | hit_flags::OffApron);
            w->pair_other = o->slot;
            o->pair_other = w->slot;
            return 1;
        }
        weapon_release(w);  // drop the weapon (No Mercy weapon_release)
        weapon_release(o);
        wrestler_set_state(w, state::RunnerBump);  // (No Mercy wrestler_set_state)
        wrestler_set_state(o, state::RunnerBump);
        return 1;
    }
    if ((u32)((u16)o->state - state::Blocking) < 2 && !(o->pose_flags & pose_flags::FromBehind)) {
        // Into a blocker (0x4F / 0x50) facing it.
        weapon_release(w);
        wrestler_set_state(w, state::RunnerBump);
        wrestler_set_state(o, state::BlockHit);
        o->state_step = 2;
        return 1;
    }
    if ((w->run_flags & run_flags::Whipped) && o->state == state::SlumpedInCorner) {
        // Whipped into one slumped in the corner (0x18).
        wrestler_set_state(w, state::RunnerBump);
        wrestler_set_state_free(o, state::KnockedDown);
        o->hit_flags = hit_flags::CornerKnockdown;
        return 1;
    }
    s16 target_downed = (s16)run_target_downed(w, o, buttons);
    if (target_downed != 0) {
        if (target_downed != 1)
            return 0;
        weapon_release(w);
        wrestler_set_state_now(w, state::RunningLeapOverDownedOpponent);  // the leap 0xA3
        return 1;
    }
    if ((w->run_flags & run_flags::AfterHop) && contact == w->pair_other && g_wrestlers[contact].state == state::DuckingRunner)
        return 0;
    if (o->state == state::DuckingRunner && (o->scratch_flags & 0x1))
        return 0;
    if (!(w->place_action_flags & place_action_flags::OnApron)) {
        wrestler_set_state_now(w, state::Running);
        w->state_step = 3;
        return 1;
    }
    if (!(o->place_action_flags & (place_action_flags::AtCornerPost | place_action_flags::Busy))) {
        // From the apron into a standing wrestler: both go down.
        wrestler_set_state_free(w, state::KnockedDown);
        w->hit_flags = (hit_flags::NoDamage | hit_flags::ApronFall);
        wrestler_set_state_free(o, state::KnockedDown);
        o->hit_flags = (hit_flags::NoDamage | hit_flags::OffApron);
        o->pair_other = w->slot;
        return 1;
    }
    if ((s16)mode != 0) {
        wrestler_set_state_now(w, state::Running);
        w->state_step = 3;
        return 1;
    }
    w->step_vec.x = 0.0f;
    w->step_vec.z = 0.0f;
    w->reversal_flags |= 0x2;
    return 0;
}

// N64 0x8013E898: where a ray from `from` at `angle` meets the rope square (x / z +-230): x and z written to out
// (when given); returns that point's ring zone (ring_zone_of, truncated to s16).
// No Mercy: side_point (0x80132700). No y: the point's y is never set and out->y is left as it was (No Mercy
// writes y 90 and the whole point); the zone is sign-extended from 16 bits.
s32 side_point(Vec3 *from, s32 angle, Vec3 *out) {
    Vec3 point;  // sp+0x10; only x / z are written (ring_zone_of reads only those)
    point.y = 0.0f;  // ? not in the original: its y is stack garbage, never read; set here only to avoid an
                     // uninitialized read
    if (angle == 0) {
        point.x = from->x;
        point.z = 230.0f;
    } else if (angle == 1024) {
        point.x = 230.0f;
        point.z = from->z;
    } else if (angle == 2048 || angle == -2048) {
        point.x = from->x;
        point.z = -230.0f;
    } else if (angle == -1024) {
        point.x = -230.0f;
        point.z = from->z;
    } else {
        f32 zline = -230.0f;
        if ((u32)(angle + 1023) < 2047)
            zline = 230.0f;
        f32 dist = absf(zline - from->z);
        dist = absf(dist / cosf_n64(angle_to_float(angle)));
        f32 x = dist * sinf_n64(angle_to_float(angle)) + from->x;
        if (-230.0 <= (f64)x && (f64)x <= 230.0) {
            point.x = x;
            point.z = zline;
        } else {
            f32 xline = -230.0f;
            if (!(angle < 0))
                xline = 230.0f;
            dist = absf(xline - from->x);
            dist = absf(dist / sinf_n64(angle_to_float(angle)));
            f32 z = dist * cosf_n64(angle_to_float(angle)) + from->z;
            point.x = xline;
            point.z = z;
        }
    }
    if (out) {
        out->x = point.x;
        out->z = point.z;
    }
    return (s16)ring_zone_of(&point);
}

// N64 0x800EF3F8: state 0x08: the handler only passes the context block (0x801588F0) to its worker
// (state_08_running_weapon_strike_body, 0x80131A54: anim 6252 / 6256 by weapon_flags 0x02, generic move 41 / 42,
// stats_slot_count 74, then the hit test).
// No Mercy: state_08_run_weapon_strike (0x801240F4).
void state_08_running_weapon_strike() {
    state_08_running_weapon_strike_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4AEC: state 0xA4: the handler only passes the context block (0x801588F0) to its worker
// (state_A4_running_grapple_attacker_body, 0x801380E4: the attacker's steps, with state_bounds and
// lockup_time_limit).
// No Mercy: state_A0_running_grapple_attacker (0x80129F04).
void state_A4_running_grapple_attacker() {
    // ? the original also sets a1 = 0 in the call's delay slot; the worker overwrites a1 (lw a1, 12(s0))
    // before ever reading it, so the 0 is dead and is not passed here.
    state_A4_running_grapple_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4B30: state 0xA6: the handler only passes the context block (0x801588F0) to its worker
// (0x801383C4, state_A6_running_corner_grapple_attacker_body; 0x801380E4's step
// machine without the state_bounds call).
void state_A6_running_corner_grapple_attacker() {
    state_A6_running_corner_grapple_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4B50: state 0xA7: the handler only passes the context block (0x801588F0) to its worker
// (0x8013854C, state_A7_running_corner_grapple_defender_body; a grapple-defender step machine).
void state_A7_running_corner_grapple_defender() {
    state_A7_running_corner_grapple_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x8011C4E4: the worker of states 0x15 / 0x16 (run into a ring side or the barrier); takes the context block.
// The hit (5841) turning to the side's angle over 5 frames; a press (one try, not against an opponent
// in meter_flags 0x04 unless itself in it) rolls chance_roll kind 3 to stay up.
// No Mercy: state_15_run_into_wall (0x800E6424).
// - Step 0: 5841 (mode 3); turn_step = the angle from facing to the side's angle (s32 table 0x8014E600 by
//   dir & 3) / 5; count_timer 0; step 1.
// - Step 1: the first 5 frames facing += turn_step. Without run_flags 0x80, with its own meter_flags 0x04 or the
//   opponent's clear, and scratch_flags 0x01 clear: a press of 0xC030 sets 0x01, and 0x02 on chance_roll kind 3.
//   At the animation's end: with 0x02 step 3 and 5843 (state 0x15) / 5840; else step 2 and 5842 / 5839.
// - Step 2: at the end of the move's events (969) the time down (escape_time kind 4) and mash_count.
// - Step 3: the events (194).
void state_15_run_into_wall_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 5841, 3);
        // 0x8014E600: s32 angles by side (No Mercy's A_SIDE_IN_ANGLES)
        s32 turn = angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(w->dir & 3)), w->facing);  // angle_diff
        w->count_timer = 0;
        w->state_step++;
        w->turn_step = turn / 5;
        [[fallthrough]];
    }
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 6)  // ? count_timer (u16) is tested as s16 here
            w->facing = angle_add(w->facing, w->turn_step);  // angle_add
        if (!(w->run_flags & run_flags::AfterHop) &&
            ((w->meter_flags & meter_flags::FinisherMode) || !(g_cur_opponent->meter_flags & meter_flags::FinisherMode))) {  // ctx +0x0C
            if (!(w->scratch_flags & 0x1) && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R))) {  // ctx +0x1E
                w->scratch_flags |= 0x1;
                if ((u8)chance_roll(w, nullptr, 3))
                    w->scratch_flags |= 0x2;  // stays up
            }
        }
        if (w->anim_frames_left <= 0) {
            s32 anim;
            if (w->scratch_flags & 0x2) {
                w->state_step = 3;
                anim = (w->state == state::RunIntoWall) ? 5843 : 5840;
            } else {
                anim = (w->state == state::RunIntoWall) ? 5842 : 5839;
                w->state_step++;
            }
            wrestler_set_anim(w, anim, 3);
        }
        return;
    case 2:
        if ((u8)move_event(ctx, 969)) {
            w->escape = escape_time(w, nullptr, 4);  // No Mercy escape_time
            mash_count(w, 0, 0);
        }
        return;
    case 3:
        move_event(ctx, 194);
        return;
    default:
        return;
    }
}

// N64 0x8011C714: the worker of state 0x17 (falling from a running knockout); takes the context block.
// No Mercy: state_16_run_knockout_fall (0x8010E9AC). No Mercy sets its animation every frame with no step;
// here it is set once at step 0 and the events run from step 1.
// - Step 0: 6344 (mode 3), step 1.
// - Step 1: the move's events (3018).
void state_17_run_knockout_fall_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 6344, 3);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        move_event(ctx, 3018);
        return;
    default:
        return;
    }
}

// N64 0x8011C77C: the worker of state 0x18 (slumped in the corner after a run into it); takes the context block.
// Animations are one higher with pose_flags 0x01.
// No Mercy: state_18_corner_slump (0x8010E9E8).
// - Step 0: placed at corner dir (f32 x / z pairs 0x8014DF20 with pose_flags 0x01, else 0x8014E5D0), 5877 / 5876
//   (mode 2), turning (341 a frame) to the corner's angle (s32 tables 0x8014E610 / 0x8014E620 by dir). Turned:
//   with pose_flags 0x01 clear and run_flags 0x40, 5886 and step 6; else 5879 / 5878 and step 1.
// - Step 1: frame_flags 0x01; at the animation's end the generic move 13 (wrestler_set_generic_move), apply_damage (w,
//   opponent, w) and wrestler_set_step(w, -1).
// - Step 2: the time down (escape_time kind 2), fall_chance 0, mash_count; step 3.
// - Step 3: placed again, facing set to the corner's angle, 5883 / 5882 (mode 0), fall_chance + 1; step 4.
// - Step 4: frame_flags 0x05; with the byte 0x8016ED2A 0x40 and end_flags 0x04, 5885 / 5884 (mode 2) and step 5;
//   else when recover_tick lets it up: with the input byte escape 0, otherwise 5885 / 5884 (mode 0) and step 5.
// - Step 5: frame_flags 0x03, kept in bounds (2.0), the events (0).
// - Step 6: misc_flags 0x40, the slide (4.0), the events (512).
void state_18_slumped_in_corner_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch ((u16)w->state_step) {  // the asm compares the s16 step unsigned (sltiu 7)
    case 0: {
        s32 anim;
        s32 angle;
        if (w->pose_flags & pose_flags::FaceDown) {
            // 0x8014DF20: f32 x / z by corner (No Mercy's corner_place, inline)
            w->pos.x = mem_f32(0x8014DF20 + 8u * (u32)(s32)w->dir);
            w->pos.z = mem_f32(0x8014DF20 + 8u * (u32)(s32)w->dir + 4);
            angle = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);  // corner angle table
            anim = 5877;
        } else {
            // 0x8014E5D0: f32 x / z by corner
            w->pos.x = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir);
            w->pos.z = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir + 4);
            angle = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);  // corner angle table
            anim = 5876;
        }
        wrestler_set_anim(w, anim, 2);
        if (!(u8)wrestler_turn_toward(w, angle, 341, 0))
            return;
        if (!(w->pose_flags & pose_flags::FaceDown) && (w->run_flags & run_flags::StrongWhip)) {
            wrestler_set_anim(w, 5886, 2);  // hit hard, stumbling out
            w->state_step = 6;
            return;
        }
        wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 5879 : 5878, 2);
        w->state_step++;
        return;
    }
    case 1:
        w->frame_flags |= frame_flags::CornerSlumped;
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 13);  // No Mercy wrestler_set_generic_move
        apply_damage(w, g_cur_opponent, w);  // ctx +0x0C
        wrestler_set_step(w, -1);  // -1: the next step
        return;
    case 2:
        w->escape = escape_time(w, nullptr, 2);  // No Mercy escape_time
        w->fall_chance = 0;
        mash_count(w, 0, 0);
        w->state_step++;
        [[fallthrough]];
    case 3: {
        s32 anim;
        if (w->pose_flags & pose_flags::FaceDown) {
            w->pos.x = mem_f32(0x8014DF20 + 8u * (u32)(s32)w->dir);
            w->pos.z = mem_f32(0x8014DF20 + 8u * (u32)(s32)w->dir + 4);
            w->facing = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);
            anim = 5883;
        } else {
            w->pos.x = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir);
            w->pos.z = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir + 4);
            w->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);
            anim = 5882;
        }
        wrestler_set_anim(w, anim, 0);
        w->fall_chance++;
        w->state_step++;
        [[fallthrough]];
    }
    case 4:
        w->frame_flags |= (frame_flags::CornerSlumped | frame_flags::CornerSlumpWaiting);
        // ? 0x8016ED2A: a flag byte (No Mercy tests g_match_flags[1] 0x40, match over, here)
        if ((mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver) && (w->end_flags & end_flags::WonFall)) {
            wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 5885 : 5884, 2);
            w->state_step++;
            return;
        }
        if (!(u8)recover_tick(w, g_cur_pressed))  // ctx +0x1E
            return;
        if ((s16)g_cur_stick_pushed != 0) {  // ctx +0x24 (lh)
            w->escape = 0;
            return;
        }
        wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 5885 : 5884, 0);
        w->state_step++;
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

// N64 0x8011CB24: the worker of state 0x19 (stopping and turning from a run); takes the context block.
// No Mercy: state_19_run_stop_turn (0x8010EC90). corner_place is inline (only the x / z, from 0x8014E5D0).
// - Step 0: placed at corner dir (f32 x / z pairs 0x8014E5D0), 5881 (mode 0), turning (341 a frame) to the
//   angle of the s32 table 0x8014E610 by dir; turned, step 1.
// - Step 1: the move's events (195).
void state_19_turning_in_corner_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        w->pos.x = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir);
        w->pos.z = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir + 4);
        wrestler_set_anim(w, 5881, 0);
        if ((u8)wrestler_turn_toward(w, mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir), 341, 0))
            w->state_step++;
        return;
    case 1:
        move_event(ctx, 195);
        return;
    default:
        return;
    }
}

// N64 0x8011CD90: a run's worker, given the handler context block (0x801588F0): starts the run (run_start
// writes the slot's run angle at 0x801589B0 + 4 x slot), turns into it, runs, and handles the rope / apron
// ends. The running bit (+0x40 0x800) and tag_reach_flags_update every frame.
// - Step 0: run_start fails: on the apron (+0x40 0x10) 5649 (mode 2) unless already 5684 / 5649;
//   0x800F4EC0(w, 1) and +0x40 0x01 cleared. Else rebounds_left -1; run_flags 0x2000 (at the ropes already):
//   state 4 and step 5. Else +0x80 = the run angle, anim_pick 4 (mode 2 on the apron, else 3), turn_step =
//   the turn to the run angle / anim_frames_left, step 1, and on into step 1.
// - Step 1: run_flags 0x8000. With the animation over: facing = the run angle; on the apron anim_pick 5
//   (mode 0), the step vector moved and keep_in_bounds_self; else update_flags 0x01; then step 2. Otherwise
//   in the ring or on the floor the turn goes on; run_step (0), then 0x8011E864 with the run angle
//   (turn_step = the run angle when it takes over).
// - Step 2: stand_flags_update -> step 3. Else anim_pick 5 (mode 0 on the apron, else 1); with run_flags
//   0x08 (into a corner) the facing to the corner and a new step vector; run_step (1); 0x8011E864 with
//   the facing; run_inputs (0x8014BC98 when it acted and the state is not 8); reversal_flags 0x02 -> step 3.
// - Step 3: slide 4, keep_in_bounds_self, anim_pick 6 (mode 1 off the apron, else 0), run_attack_input,
//   else move_event (0).
// - Step 4: 5721 (mode 3), step 5. Step 5: the step vector, slide 4, keep_in_bounds_self (mask 34);
//   frame 11 without L held: 5722 (mode 1) and step 6; at the animation's end step 2.
// - Step 6: slide 4, keep_in_bounds_self (mask 34), move_event (0).
// No Mercy: state_03_run (0x8010EFB0).
void state_03_running_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    w->place_action_flags |= place_action_flags::Running;  // running
    tag_reach_flags_update(w);
    switch (w->state_step) {
    case 0: {
        // 0x801589B0: the slots' run angles (u32 each), written by run_start
        if (!(s8)run_start(ctx, 0x801589B0u + 4u * (u32)(s32)g_cur_slot)) {
            if ((w->place_action_flags & place_action_flags::OnApron) && w->anim_id != 5684 && w->anim_id != 5649)  // on the apron
                wrestler_set_anim(w, 5649, 2);
            wrestler_set_state(w, state::Standing);
            w->place_action_flags &= (u16)~place_action_flags::Busy;
            return;
        }
        w->rebounds_left = -1;
        if (w->run_flags & run_flags::StartAtRopes) {  // starts at the ropes
            wrestler_set_state_now(w, state::RunningRopeRebound);
            w->state_step = 5;
            return;
        }
        s32 mode = (w->place_action_flags & place_action_flags::OnApron) ? 2 : 3;  // apron : (2 | 1)
        w->run_dir_copy = (s32)(mem_u32(0x801589B0u + 4u * (u32)(s32)g_cur_slot));  // the run angle
        s16 anim = anim_pick(ctx, 4, 0);
        wrestler_set_anim(w, anim, mode);
        s32 turn = angle_diff(mem_s32(0x801589B0u + 4u * (u32)(s32)g_cur_slot), w->facing);
        w->turn_step = WM_DIV(turn, (s32)w->anim_frames_left);  // the original traps on 0 frames left
        w->state_step++;
    }
        [[fallthrough]];
    case 1:
        w->run_flags |= run_flags::StartupTurn;
        if (w->anim_frames_left <= 0) {
            w->facing = mem_s32(0x801589B0u + 4u * (u32)(s32)g_cur_slot);  // the run angle
            if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
                s16 anim = anim_pick(ctx, 5, 0);
                wrestler_set_anim(w, anim, 0);
                wrestler_translate_xz(w, &w->step_vec);
                keep_in_bounds_self(w, 1.0f, 0, 2);
            } else {
                w->update_flags |= update_flags::RunAgain;
            }
            w->state_step++;
            return;
        }
        if (w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor))  // in the ring or on the floor: keep turning
            w->facing = angle_add(w->facing, w->turn_step);
        if ((s8)run_step(ctx, 0))
            return;
        if ((s8)run_exit_check(ctx, mem_s32(0x801589B0u + 4u * (u32)(s32)g_cur_slot)))
            w->turn_step = mem_s32(0x801589B0u + 4u * (u32)(s32)g_cur_slot);
        return;
    case 2: {
        if ((s8)stand_flags_update(w)) {
            w->state_step++;
            return;
        }
        s16 anim;
        if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
            anim = anim_pick(ctx, 5, 0);
            wrestler_set_anim(w, anim, 0);
        } else {
            anim = anim_pick(ctx, 5, 0);
            wrestler_set_anim(w, anim, 1);
        }
        if (w->run_flags & run_flags::ToCorner) {  // into a corner
            w->facing = angle_to_corner(w, w->dir);
            f32 speed = walk_speed(w, nullptr, 2);
            vec_from_angle(w->facing, speed, &w->step_vec);
        }
        if ((s8)run_step(ctx, 1))
            return;
        if ((s8)run_exit_check(ctx, w->facing)) {
            w->turn_step = w->facing;
            return;
        }
        // ? the asm also loads ctx +0x30 (the distance to the opponent) into a1; run_inputs reads it itself
        if ((s8)run_inputs(ctx) && w->state != state::RunningWeaponStrike)
            weapon_release(w);
        if (w->reversal_flags & 0x2)
            w->state_step++;
        return;
    }
    case 3: {
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 2);
        s32 mode = (w->place_action_flags & place_action_flags::OnApron) == 0;  // 1 off the apron
        s16 anim = anim_pick(ctx, 6, 0);
        wrestler_set_anim(w, anim, mode);
        if ((s8)run_attack_input(ctx))
            return;
        move_event(ctx, 0);
        return;
    }
    case 4:
        wrestler_set_anim(w, 5721, 3);
        w->state_step++;
        [[fallthrough]];
    case 5:
        wrestler_translate_xz(w, &w->step_vec);
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 34);
        if (w->anim_frame == 11 && !(g_cur_buttons & btn::L)) {  // ctx +0x1C
            wrestler_set_anim(w, 5722, 1);
            w->state_step++;
        }
        if (w->anim_frames_left <= 0)
            w->state_step = 2;
        return;
    case 6:
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 34);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011D2BC: the rope rebound's worker, given the handler context block (0x801588F0): off the ropes
// at the side in w->dir and back the other way, with a reversal-style press on the first rebound. Steps
// 5-7: a run that starts at the ropes (0x03 step 0, run_flags 0x2000) backs into them first.
// Every frame +0x41C = -1 and the running bit.
// - Step 0: 0x8014BC98, 5807 (mode 1), +0x1A (the rebound count) + 1, rebounds_left - 1, facing = the
//   side's angle (A_SIDE_ANGLES), step 1, and on into step 1.
// - Step 1: 0x8012E9DC(w, 65, 2048), rope_rebound_slide. Without role_flags 0x01, with trait IrishWhip,
//   run_flags 0x20 (whipped) and not 0x280, the first rebound, not both meter_flags 0x04, anim_frame below 3,
//   A / B / L / R pressed and chance_roll(w, 0, 3): stats 77, 0x800F6964; without A 5809 and step 3, with A
//   run_flags 0x200. At the animation's end facing = the side's back angle (0x8014E600), 5808, step 2.
// - Step 2: rope_rebound_slide; at the end dir ^= 2, a new step vector, run_flags 0x80 cleared; whipped
//   (run_flags 0x20 without 0x200): two rebounds or more -> state 1, else state 3 step 2; otherwise run_flags
//   = old & 0xFF5B | 3, rebounds_left kept at -1 or above, at 0 state 3 step 3, else state 3 step 2 (reversal_flags
//   0x02 cleared).
// - Step 3: rope_rebound_slide; at the end 5810, facing the back angle, step 4. Step 4: rope_rebound_slide
//   and move_event (65).
// - Step 5: 5812 (mode 3), the step vector along the side's angle, count_timer 0, turn_step = the turn
//   to the back angle / 6, step 6. Step 6: count_timer + 1, the turn for the first 6 frames, the step,
//   keep_in_bounds_self; on the side's rope (0x8014E630 bits) 5811, facing the back angle, +0x1A + 1, step 7.
// - Step 7: 0x8012E9DC(w, 65, 2048); at the end dir ^= 2, a new step vector, reversal_flags 0x02 cleared,
//   run_flags = & 0xFF7F | 3, state 3 step 2.
// No Mercy: state_04_run_rebound (0x8010F624).
void state_04_running_rope_rebound_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    w->runner_slot = -1;
    w->place_action_flags |= place_action_flags::Running;  // running
    switch (w->state_step) {
    case 0:
        weapon_release(w);
        wrestler_set_anim(w, 5807, 1);
        w->rebound_count++;  // the rebound count
        w->rebounds_left--;
        w->state_step++;
        w->facing = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        [[fallthrough]];
    case 1:
        wrestlers_knock_off_apron(w, (place_action_flags::Busy | place_action_flags::AtCornerPost), hit_flags::OffApronByRunner);
        rope_rebound_slide(w);
        if (!(w->role_flags & role_flags::RingsideAlly) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip)) {
            u16 run_flags = w->run_flags;
            if ((run_flags & run_flags::Whipped) && !(run_flags & (run_flags::AfterHop | run_flags::RopeReversal)) && w->rebound_count == 1 &&
                (!(w->meter_flags & meter_flags::FinisherMode) || !(g_cur_opponent->meter_flags & meter_flags::FinisherMode)) &&  // ctx +0x0C
                w->anim_frame < 3 && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R)) &&  // A / B / L / R (ctx +0x1E)
                (s8)chance_roll(w, nullptr, 3)) {
                stats_slot_count(w, 77);
                stats_count_landed(w);
                if (!(g_cur_pressed & btn::A)) {
                    wrestler_set_anim(w, 5809, 1);
                    w->state_step = 3;
                    return;
                }
                w->run_flags |= run_flags::RopeReversal;
            }
        }
        if (w->anim_frames_left > 0)
            return;
        // 0x8014E600: the sides' back angles
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir);
        wrestler_set_anim(w, 5808, 1);
        w->state_step++;
        return;
    case 2: {
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        w->dir = (s16)((u16)w->dir ^ 0x2);
        f32 speed = walk_speed(w, nullptr, 2);
        vec_from_angle(w->facing, speed, &w->step_vec);
        u16 old_flags = w->run_flags;
        w->run_flags = old_flags & (u16)~run_flags::AfterHop;
        // ? the asm reads the word at +0x3C (scratch_flags : run_flags); the mask covers run_flags only
        if ((w->run_flags & (run_flags::Whipped | run_flags::RopeReversal)) == run_flags::Whipped) {  // whipped without 0x200
            if (w->rebound_count >= 2) {
                wrestler_set_state_now(w, state::Standing);
                return;
            }
        } else {
            w->run_flags = (u16)((old_flags & (u16)~(run_flags::AtOpponent | run_flags::Whipped | run_flags::AfterHop)) | (run_flags::Directed | run_flags::ToSide));
            if (w->rebounds_left < 0)
                w->rebounds_left = -1;
            if (w->rebounds_left == 0) {
                wrestler_set_state_now(w, state::Running);
                w->state_step = 3;
                return;
            }
        }
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        w->reversal_flags &= 0xFD;
        return;
    }
    case 3:
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 5810, 1);
        w->state_step++;
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir);  // the side's back angle
        return;
    case 4:
        rope_rebound_slide(w);
        move_event(ctx, 65);
        return;
    case 5: {
        wrestler_set_anim(w, 5812, 3);
        f32 speed = walk_speed(w, nullptr, 2);
        vec_from_angle(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), speed, &w->step_vec);
        s32 turn = angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir), w->facing);
        w->count_timer = 0;
        w->state_step++;
        w->turn_step = turn / 6;
    }
        [[fallthrough]];
    case 6: {
        w->count_timer++;
        if ((s16)w->count_timer < 7)  // lh after the increment
            w->facing = angle_add(w->facing, w->turn_step);
        wrestler_translate_xz(w, &w->step_vec);
        u32 bounds_hit = keep_in_bounds_self(w, 1.0f, 0, 2);
        if ((bounds_hit & 0xFFFF) == 0)
            return;
        // 0x8014E630: the sides' d-pad / bounds bits (u16)
        if (!((u32)mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir) & bounds_hit))
            return;
        wrestler_set_anim(w, 5811, 3);
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir);
        w->rebound_count++;
        w->state_step++;
        return;
    }
    case 7: {
        wrestlers_knock_off_apron(w, (place_action_flags::Busy | place_action_flags::AtCornerPost), hit_flags::OffApronByRunner);
        if (w->anim_frames_left > 0)
            return;
        w->dir = (s16)((u16)w->dir ^ 0x2);
        f32 speed = walk_speed(w, nullptr, 2);
        vec_from_angle(w->facing, speed, &w->step_vec);
        w->reversal_flags &= 0xFD;
        w->run_flags = (u16)((w->run_flags & (u16)~run_flags::AfterHop) | (run_flags::Directed | run_flags::ToSide));
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        return;
    }
    default:
        return;
    }
}

// N64 0x8011D7A8: a worker given the handler context block (0x801588F0): the runner's stumble after a bump.
// keep_in_bounds_self (2.0, mask 0, 0xFFFFE) every frame.
// - Step 0: on the apron facing the zone's back angle (0x8014E600 by ring_zone) and 6581; with pose_flags
//   0x02, 5728; else a 30% chance: then 50%: hit_flags 0x40000, strike_reaction_anim (mode 3), step 2;
//   or hit_flags 0x64000 and state 56. Without the 30%: 5728 with trait WeightLight, else 5727. The plain
//   animations (mode 3) go to step 1.
// - Step 1: slide 4; at the end state 1. Step 2: pose_flags 0x2000, slide 4, move_event (512).
// No Mercy: state_05_runner_bump (0x8010FB2C).
void state_05_runner_bump_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    s32 anim;
    switch (w->state_step) {
    case 0:
        if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
            anim = 6581;
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone);  // the zone's back angle
        } else if (w->pose_flags & pose_flags::FromBehind) {
            anim = 5728;
        } else if ((s8)chance_check(300)) {
            if ((s8)chance_check(500)) {
                g_cur_wrestler->hit_flags = hit_flags::Reaction0;
                // ? a1 (the fallback) is whatever chance_check leaves; hit_flags 0x40000 always picks
                // strike_reaction_anim's own animation, so it is never used
                s16 reaction = strike_reaction_anim(g_cur_wrestler, 0);
                wrestler_set_anim(g_cur_wrestler, reaction, 3);
                g_cur_wrestler->state_step = 2;
                return;
            }
            g_cur_wrestler->hit_flags = (hit_flags::KnockedBack | hit_flags::NoDamage | hit_flags::Reaction0);
            wrestler_set_state_now(g_cur_wrestler, state::KnockedBack);
            return;
        } else {
            anim = (mem_u32(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightLight) ? 5728 : 5727;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        wrestler_slide(w, 4.0f);
        if (g_cur_wrestler->anim_frames_left <= 0)
            wrestler_set_state_now(g_cur_wrestler, state::Standing);
        return;
    case 2:
        w->pose_flags |= pose_flags::InMove;
        wrestler_slide(g_cur_wrestler, 4.0f);
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x8011D964: a worker given the handler context block (0x801588F0): step 0 sets move 208
// (0x800F653C with the slot), plays move_anim_id (w, 0) (mode 1), stats 0 and 0x800F6964; step 1
// keep_in_bounds_self (1.0, 0, 0xFFFFE) and move_event (0).
// No Mercy: state_06_run_r_move (0x8010FCDC).
void state_06_running_r_button_move_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        wrestler_start_move(w, g_cur_slot, 208);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        stats_slot_count(g_cur_wrestler, 0);
        stats_count_landed(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        keep_in_bounds_self(w, 1.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011E864: a running wrestler's ways through the ropes or onto the cage, given the handler context block
// (0x801588F0) and the run angle; returns 1 when it changed the state. run_flags 0x4000 is cleared first.
// - Match type 0x20000, in the ring, not whipped (run_flags 0x20), C-right held: the side point along the
//   angle; 60 < its distance < 75: dir = that side, state 171.
// - run_flags 0x28: 0. In the ring: C-up held and run_flags 0x01: with match type 0x20000 the coordinate
//   across the side in dir within 158..173 (sides 0 / 1) or -173..-158 (2 / 3): state 121; without it
//   185..200 / -200..-185: run_flags 0x4000, 0x8014BC98, state 158. Then (match type without 0x20000) C-down
//   held, 0x8012D588, the opponent on the apron or floor, the side point's distance 80..95: state 158.
// - On the floor: C-up held, illegal_check or match type 0x200, run_flags 0x01 without 0x10, facing the ring
//   zone's opposite side (dir), 280 < |the coordinate across| < 335 and |the one along| < 230: run_flags
//   0x4000, 0x8014BC98, state 159. Then C-down held and illegal_check: the side the wrestler is beside
//   (|along| < 230 and 280 < |across| < 335), within 682 of the angle (0x8014E600): dir = that side,
//   state 159.
// No Mercy: run_exit_check (0x80110A90).
s32 run_exit_check(u32 ctx, s32 angle) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    u16 old_flags = w->run_flags;
    w->run_flags = old_flags & (u16)~run_flags::RunToApron;
    f32 dist = 0.0f;  // f20 (callee-saved); every path that compares it sets it first
    if ((g_match_type & match_type::Cage) && (w->place_action_flags & place_action_flags::InRing) && !(old_flags & run_flags::Whipped) && (g_cur_buttons & btn::CRight)) {
        Vec3 point;
        s32 side = side_point(&w->point_120, angle, &point);
        dist = vec_xz_offset(&w->point_120, &point, nullptr);
        if (60.0 < (f64)dist && (f64)dist < 75.0) {
            w->dir = (s16)side;
            wrestler_set_state_now(w, state::CageShake);
            return 1;
        }
    }
    u16 run_flags = w->run_flags;
    if (run_flags & (run_flags::Whipped | run_flags::ToCorner))
        return 0;
    u16 location = w->place_action_flags;
    if (location & place_action_flags::InRing) {  // in the ring
        if ((g_cur_buttons & btn::CUp) && (run_flags & run_flags::Directed)) {
            switch (w->dir) {
            case ring_side::Far: case ring_side::Near: dist = w->point_120.z; break;
            case ring_side::Right: case ring_side::Left: dist = w->point_120.x; break;
            default: break;
            }
            s32 dir = w->dir;
            bool at_edge = false;
            if (g_match_type & match_type::Cage) {
                if (dir >= 0) {
                    if (dir < 2)
                        at_edge = 158.0 <= (f64)dist && (f64)dist <= 173.0;
                    else if (dir < 4)
                        at_edge = (f64)dist <= -158.0 && -173.0 <= (f64)dist;
                }
                if (at_edge) {
                    wrestler_set_state_now(g_cur_wrestler, state::DropDown);
                    return 1;
                }
            } else {
                if (dir >= 0) {
                    if (dir < 2)
                        at_edge = 185.0 <= (f64)dist && (f64)dist <= 200.0;
                    else if (dir < 4)
                        at_edge = (f64)dist <= -185.0 && -200.0 <= (f64)dist;
                }
                if (at_edge) {
                    w->run_flags |= run_flags::RunToApron;
                    weapon_release(w);
                    wrestler_set_state_now(w, state::ThroughRopesOutOfRing);
                    return 1;
                }
            }
        }
        if (g_match_type & match_type::Cage)
            return 0;
        if (!(g_cur_buttons & btn::CDown))
            return 0;
        if (!(s8)may_leave_ring(w))
            return 0;
        if (!(g_cur_opponent->place_action_flags & (place_action_flags::OnApron | place_action_flags::OnFloor)))  // the opponent on the apron or the floor (ctx +0x0C)
            return 0;
        Vec3 point;
        side_point(&w->point_120, angle, &point);
        f32 to_side = vec_xz_offset(&w->point_120, &point, nullptr);
        if (80.0 <= (f64)to_side && (f64)to_side <= 95.0) {
            wrestler_set_state_now(w, state::ThroughRopesOutOfRing);
            return 1;
        }
        return 0;
    }
    if (!(location & place_action_flags::OnFloor))  // not on the floor
        return 0;
    if ((g_cur_buttons & btn::CUp) && ((s8)illegal_check(w) || (g_match_type & match_type::Tag))) {
        run_flags = w->run_flags;
        if ((run_flags & run_flags::Directed) && !(run_flags & run_flags::OutsideDiagonal)) {
            s32 zone = (ring_zone_of(&w->point_120) + 2) & 3;  // the side facing the ring
            if (zone == w->dir) {
                switch (zone) {
                case ring_side::Far: case ring_side::Near: dist = absf(w->point_120.z); break;
                case ring_side::Right: case ring_side::Left: dist = absf(w->point_120.x); break;
                default: break;
                }
                if ((f64)dist < 335.0 && 280.0 < (f64)dist) {
                    switch (w->dir) {
                    case ring_side::Far: case ring_side::Near: dist = absf(w->point_120.x); break;
                    case ring_side::Right: case ring_side::Left: dist = absf(w->point_120.z); break;
                    default: break;
                    }
                    if ((f64)dist < 230.0) {
                        w->run_flags |= run_flags::RunToApron;
                        weapon_release(w);
                        wrestler_set_state_now(w, state::ThroughRopesIntoRing);
                        return 1;
                    }
                }
            }
        }
    }
    if (!(g_cur_buttons & btn::CDown))
        return 0;
    if (!(s8)illegal_check(w))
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
    if ((s16)side == ring_side::None)
        return 0;
    // 0x8014E600: the sides' back angles
    if (abs_i(angle_diff(angle, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(s16)side))) >= 682)
        return 0;
    w->dir = (s16)side;
    wrestler_set_state_now(w, state::ThroughRopesIntoRing);
    return 1;
}

// N64 0x8011FA68: tests the wrestler's distance out along the side in w->dir (0: +z, 1: +x, 2: -z,
// 3: -x).
// - With `push` 0: 1 when it is in 130..180 (180 excluded).
// - Otherwise: 0 below 180, else the wrestler is moved back by the excess along that axis
//   (wrestler_translate_xz) and 1.
// No Mercy: run_corner_stop (0x80111918).
s32 run_corner_stop(Wrestler *w, s32 push) {
    f32 out = 0.0f;  // ? f4 is left unset when dir is not 0..3 (the original then compares garbage)
    switch (w->dir) {
    case ring_side::Far: out = w->point_120.z; break;
    case ring_side::Right: out = w->point_120.x; break;
    case ring_side::Near: out = -w->point_120.z; break;
    case ring_side::Left: out = -w->point_120.x; break;
    default: break;
    }
    if ((s16)push == 0) {
        f64 out_dist = (f64)out;
        if (!(130.0 <= out_dist))
            return 0;
        if (!(out_dist < 180.0))
            return 0;
        return 1;
    }
    f64 out_dist = (f64)out;
    if (!(180.0 <= out_dist))
        return 0;
    Vec3 back;
    back.x = 0.0f;
    back.y = 0.0f;  // ? the original leaves +4 unset (stack); wrestler_translate_xz reads only x and z
    back.z = 0.0f;
    switch (w->dir) {
    case ring_side::Far: back.z = (f32)(180.0 - out_dist); break;
    case ring_side::Right: back.x = (f32)(180.0 - out_dist); break;
    case ring_side::Near: back.z = (f32)(out_dist - 180.0); break;
    case ring_side::Left: back.x = (f32)(out_dist - 180.0); break;
    default: break;
    }
    wrestler_translate_xz(w, &back);
    return 1;
}

// N64 0x80129924: the body of state 0x0E's handler (state_0E_shove_at_wall_defender, 0x800EF544), which passes
// the context block: the shoved wrestler plays the opponent's animation + 1 and follows it.
// No Mercy's state_0E_shoved (0x8011B934) has this shape (the place by scratch_flags, place_action_flags 0x1000, the
// event by place); the group pairs none.
// - Step 0: in state 0x10, place_action_flags loses 0x20 and gains 0x08 (floor to ring); animation opponent's + 1, mode
//   2.
// - Step 1: place_action_flags 0x100, pair_follow (2.0, 3072 / 768 by dir, 0xFFFFE), move_event 2641 in state 0x10,
// else 2640. No Mercy: state_0E_shoved (0x8011B934).
void state_0E_shove_at_wall_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    switch (w->state_step) {
    case 0:
        if (w->state == state::PutIntoRingDefender) {
            w->place_action_flags &= (u16)~place_action_flags::OnFloor;
            w->place_action_flags |= place_action_flags::InRing;
        }
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 2);
        w->state_step++;
        return;
    case 1:
        w->place_action_flags |= place_action_flags::BetweenPlaces;
        pair_follow(w, o, nullptr, 2.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        move_event(ctx, w->state == state::PutIntoRingDefender ? 2641 : 2640);  // 0xA51 / 0xA50
        return;
    default:
        return;
    }
}

// N64 0x8012D588: 1 when w's role_flags has 0x03, otherwise 1 when the match rules have neither 0x400 nor 0x04
// (a drop to the floor counts as legal).
// No Mercy: may_leave_ring (0x80120398).
s32 may_leave_ring(Wrestler *w) {
    if (w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn))
        return 1;
    return (g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)) == 0;
}

// No N64 address: accessors for strike_hit_test. A wrestler's body points are 16-byte entries from +0x9C (entry 1
// is point_120 at +0xAC, entry 5 at +0xEC); each slot's point radii are an f32 row of 25 at 0x8016EEF0 + 100 x slot.
const Vec3 *body_point_8012D8E0(Wrestler *w, s32 point) {
    return (const Vec3 *)((u8 *)w + 0x9C + 16 * point);
}
f32 body_radius_8012D8E0(s32 slot, s32 point) {
    return mem_f32(A_JOINT_RADIUS + 100 * slot + 4 * point);
}

// N64 0x8012E9DC: knocks over the ropes (state 0x7B) every loaded wrestler with place_action_flags 0x10 (OnApron) and
// none of `loc_mask` whose point_120 is within 66 of w's, with hit_flags `flags | 0x20000` and w as pair_other.
// No Mercy: wrestlers_knock_off_apron (0x801211F8).
void wrestlers_knock_off_apron(Wrestler *w, u32 loc_mask, u32 flags) {
    u32 hit_bits = flags | hit_flags::NoDamage;
    for (s16 i = 0; i < 4; i++) {
        if (i == w->slot)
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // not loaded
            continue;
        u16 place = other->place_action_flags;
        if (!(place & place_action_flags::OnApron))
            continue;
        if (loc_mask & place)
            continue;
        if (!(u8)vec_xz_within(&w->point_120, &other->point_120, 66.0f, nullptr))
            continue;
        wrestler_set_state_free(other, state::KnockedOverTopRope);
        other->hit_flags = hit_bits;
        other->pair_other = w->slot;
    }
}

// N64 0x80131A54: state 0x08's body: a fixed animation 6252 / 6256 (weapon_flags 0x02) in mode 1 with generic move
// 41 / 42 and stats_slot_count 74, then the hit test (kind 3) and the strike (strike flags 0x400).
// - Step 0: the animation, the generic move, stats_slot_count; on into 1.
// - Step 1: a kind-3 hit (no frame-bit clear) lands with strike flags 0x400 (step 2).
// - Steps 1-2: the slide (2.0), the bounds by place and state, move_event(0).
// No Mercy: state_08_run_weapon_strike (0x801240F4).
void state_08_running_weapon_strike_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s32 anim, generic_move;
        if (w->weapon_flags & weapon_flags::WeaponKindBelow17) {
            anim = 6256;
            generic_move = 42;
        } else {
            anim = 6252;
            generic_move = 41;
        }
        wrestler_set_anim(w, anim, 1);
        wrestler_set_generic_move(w, generic_move);  // No Mercy wrestler_set_generic_move
        stats_slot_count(w, 74);
        w->state_step++;
        [[fallthrough]];
    }
    case 1: {
        s8 hit_slot = (s8)strike_hit_test(w, 3);
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_08_running_weapon_strike_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 1024);
        }
        [[fallthrough]];
    }
    case 2: {
        wrestler_slide(w, 2.0f);
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152AE0, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x801380E4: the worker of state 0xA4 (state_A4_running_grapple_attacker passes the context block
// 0x801588F0, and a1 = 0, which is not read): a lock-up move's attacker.
// - Every frame first state_bounds(w, opponent).
// - Step 0: the pose (grapple_anim_attacker), the move (wrestler_start_move: 0x69 with grapple_flags 0x80, else 0x68),
//   the style animation (mode 2), stats_slot_count kind 0; on to step 1.
// - Step 1: the slide in (lockup_slide_in's body, inline); done, step 2.
// - Step 2: move_event 0x2400.
// No Mercy: state_A0_running_grapple_attacker (0x80129F04).
void state_A4_running_grapple_attacker_body(u32 ctx) {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // ctx +0x08, +0x0C
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        grapple_anim_attacker(w, g_cur_opponent);
        w = g_cur_wrestler;
        wrestler_start_move(w, g_cur_slot, (w->grapple_flags & grapple_flags::Rear) ? 0x69 : 0x68);  // ctx +0x00; 0x80: from behind
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 2);
        stats_slot_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
        w = g_cur_wrestler;
        [[fallthrough]];
    case 1:
        // lockup_slide_in (0x80135F58), inline
        if (!((s16)w->count_timer < w->slide_frames)) {  // lh
            w->facing = w->lockup_facing;
            g_cur_wrestler->count_timer = (u16)lockup_time_limit(g_cur_wrestler, g_cur_opponent);
            g_cur_wrestler->state_step++;
            return;
        }
        wrestler_translate_xz(w, &w->step_vec);  // translate
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);  // angle_add
        if (g_cur_wrestler->grapple_flags & grapple_flags::Lockup)  // lock-up
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 16.0f, 0xFFFFE);
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        return;
    case 2:
        move_event(ctx, 9216);  // 0x2400
        return;
    default:
        return;
    }
}

// N64 0x80138280: the worker of state 0xA5 (state_A5_running_grapple_defender passes the context block
// 0x801588F0): the defender's side of the running lock-up move.
// - Every frame first state_bounds(w, opponent).
// - Step 0: the pose (grapple_defender_anim), count_timer 0, the opponent's style 1 animation (mode 2); on
//   to step 1.
// - Step 1: count_timer + 1, the defender's slide (lockup_slide_in_defender's body, inline); done, step 2.
// - Step 2: move_event 0x1A00.
// No Mercy: state_A1_running_grapple_defender (0x8012A034).
void state_A5_running_grapple_defender_body(u32 ctx) {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // ctx +0x08, +0x0C
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        grapple_defender_anim(w, g_cur_opponent);
        g_cur_wrestler->count_timer = 0;
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_opponent, 1), 2);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        // lockup_slide_in_defender (0x80136454), inline
        w = g_cur_wrestler;
        if (w->slide_frames < (s16)w->count_timer) {  // lh
            w->facing = w->lockup_facing;
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_opponent->grapple_flags & grapple_flags::AttackerOnApron)  // the attacker on the apron
            wrestler_translate_xz(w, &w->step_vec);  // translate
        w->facing = angle_add(w->facing, w->turn_step);  // angle_add
        return;
    case 2:
        move_event(ctx, 6656);  // 0x1A00
        return;
    default:
        return;
    }
}

// N64 0x801383C4: the worker of state 0xA6 (state_A6_running_corner_grapple_attacker passes the context block
// 0x801588F0): a lock-up move's attacker, as state_A4_running_grapple_attacker_body without the state_bounds
// call and with moves 0x6B / 0x6A.
// - Step 0: the pose (grapple_anim_attacker), the move (wrestler_start_move: 0x6B with grapple_flags 0x80, else 0x6A),
//   the style animation (mode 2), stats_slot_count kind 0; on to step 1.
// - Step 1: the slide in (lockup_slide_in's body, inline); done, step 2.
// - Step 2: move_event 0x2400.
void state_A6_running_corner_grapple_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        grapple_anim_attacker(w, g_cur_opponent);  // ctx +0x0C
        w = g_cur_wrestler;
        wrestler_start_move(w, g_cur_slot, (w->grapple_flags & grapple_flags::Rear) ? 0x6B : 0x6A);  // ctx +0x00; 0x80: from behind
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 2);
        stats_slot_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
        w = g_cur_wrestler;
        [[fallthrough]];
    case 1:
        // lockup_slide_in (0x80135F58), inline
        if (!((s16)w->count_timer < w->slide_frames)) {  // lh
            w->facing = w->lockup_facing;
            g_cur_wrestler->count_timer = (u16)lockup_time_limit(g_cur_wrestler, g_cur_opponent);
            g_cur_wrestler->state_step++;
            return;
        }
        wrestler_translate_xz(w, &w->step_vec);  // translate
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);  // angle_add
        if (g_cur_wrestler->grapple_flags & grapple_flags::Lockup)  // lock-up
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 16.0f, 0xFFFFE);
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        return;
    case 2:
        move_event(ctx, 9216);  // 0x2400
        return;
    default:
        return;
    }
}

// N64 0x8013854C: a defender's side of a turning grapple (takes the context block: +0x08 the wrestler, +0x0C the
// opponent).
// - In short: step 0 takes the defender animation and the opponent's style animation; step 1 turns the facing
//   by turn_step (moving by step_vec while the opponent has grapple_flags 0x400) for slide_frames frames, then snaps
//   to lockup_facing; step 2 runs the move's events up to 0x1A00.
// - Step 0: grapple_defender_anim, count_timer 0, move_anim_id(opponent, 1) with mode 2, step 1, and on into step 1.
// - Step 1: count_timer + 1; past slide_frames the facing becomes lockup_facing and step 2; else (opponent
//   grapple_flags 0x400: wrestler_translate_xz with step_vec) the facing turns by turn_step (angle_add: angle add).
// - Step 2: move_event(ctx, 0x1A00).
void state_A7_running_corner_grapple_defender_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0:
        grapple_defender_anim(g_cur_wrestler, g_cur_opponent);  // ctx +0x0C
        g_cur_wrestler->count_timer = 0;
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_opponent, 1), 2);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1: {
        g_cur_wrestler->count_timer++;
        Wrestler *w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        s32 done;
        // count_timer is read signed (lh) here.
        if (w->slide_frames < (s16)w->count_timer) {
            w->facing = w->lockup_facing;
            done = 1;
        } else {
            if (o->grapple_flags & grapple_flags::AttackerOnApron)
                wrestler_translate_xz(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);  // facing + turn_step, wrapped to 12 bits
            done = 0;
        }
        if (done)
            g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        move_event(ctx, 0x1A00);
        return;
    default:
        return;
    }
}

// N64 0x8013A5E4: which way a and b face relative to each other, as bits: 0x01 when a faces b (a's facing
// within 1024 of the angle from a to b, point_120 to point_120 in x-z), else 0x02; 0x04 when b faces a
// (b's facing within 1024 of the reverse angle), else 0x08.
// - The x-z record from a to b is vec_xz_offset's, inlined; only its angle is used.
// No Mercy: relative_position (0x8012E2D8).
u16 relative_position(Wrestler *a, Wrestler *b) {
    f32 rec[4];
    f32 dx = b->point_120.x - a->point_120.x;
    rec[0] = dx;
    f32 dz = b->point_120.z - a->point_120.z;
    rec[2] = dz;
    rec[1] = sqrtf_n64(dx * dx + dz * dz);
    s32 angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);
    std::memcpy(&rec[3], &angle, 4);
    u32 bits = 0;
    // a's facing against the angle to b, folded into -2048 .. 2048
    s32 diff = a->facing - angle;
    s32 size = diff < 0 ? -diff : diff;
    if (!(size < 2049)) {
        if (diff >= 0)
            diff = diff - 4096;
        else
            diff = diff + 4096;
    }
    size = diff >= 0 ? diff : -diff;
    if (size < 1025)
        bits |= 0x1;
    else
        bits |= 0x2;
    // the reverse angle (angle + 2048, wrapped to a signed 12-bit value; angle_add inlined)
    s32 back = angle + 2048;
    s32 wrapped = back & 0xFFF;
    if (back & 0x800)
        wrapped |= (s32)0xFFFFF000;
    diff = b->facing - wrapped;
    size = diff >= 0 ? diff : -diff;
    if (!(size < 2049)) {
        if (diff >= 0)
            diff = diff - 4096;
        else
            diff = diff + 4096;
    }
    size = diff >= 0 ? diff : -diff;
    if (size < 1025)
        bits |= 0x4;
    else
        bits |= 0x8;
    return (u16)(bits & 0xFFFF);
}

// static: vec_xz_offset's x-z record ({dx, distance, dz, angle}) inlined in lying_body_axis (eight and two
// copies); no N64 address of its own. Same operations and order as the asm's inline copies.
void lying_seg_xz(f32 from_x, f32 from_z, f32 to_x, f32 to_z, f32 *rec) {
    f32 dx = to_x - from_x;
    rec[0] = dx;
    f32 dz = to_z - from_z;
    rec[2] = dz;
    rec[1] = sqrtf_n64(dx * dx + dz * dz);
    s32 angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);
    std::memcpy(&rec[3], &angle, 4);
}

// static: the 16-byte body-part records at +0x9C (part k at +0x9C + 16k: x +0, y +4, z +8; part 1 is
// point_120), as cage_wall_unfold_point and lying_body_axis index them. No N64 address of its own.
const Vec3 *lying_part(Wrestler *w, s32 k) {
    return (const Vec3 *)((u8 *)w + 0x9C + 16 * k);
}

// N64 0x801467F4: the body of state_83_running_flying_move (which passes the context block): the running flying
// move (278) off a run at a side.
// Close to No Mercy's state_78_running_move (0x8013B9E0), which the group does not pair: no dive_flags clear,
// stats_slot_count(w, 0) after the animation, the frame bit cleared in step 1 only before the test, no landed
// stat, the push-apart inline.
// - Step 0: corner_run_step until it takes off; then starts move 278, its animation (mode 1), counts a stat
//   (stats_slot_count), step 1.
// - Step 1: the slot's frame bit off, the landing test (special_move_kind; step 2 on a hit), on into step 2.
// - Steps 1-2 fly: the push-apart (from the +0x431 frame on), aerial_step(w, o, 1).
// - At the end a miss (still step 1) costs the move's spirit and may hurt w itself; a hit settles (51).
// No Mercy: state_78_running_move (0x8013B9E0).
void state_83_running_flying_move_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        if (!(u8)corner_run_step(ctx))
            return;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 278);  // start move 278 (No Mercy wrestler_start_move)
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 1);
        stats_slot_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        // ? a2 (kind) is not set: special_move_kind gets what the caller left in a2. Move 278 maps to
        // kind 9 there, so the value is not used for it.
        if ((u8)special_move_kind(g_cur_wrestler, g_cur_opponent, 0))
            g_cur_wrestler->state_step++;  // a hit
        [[fallthrough]];
    case 2: {
        w = g_cur_wrestler;
        // the push-apart (No Mercy aerial_push_apart(w, 0), inline): from the +0x431 frame on, slide by
        // frames_left / (+0x42C - +0x431) x 8 + 6 (its own copies of 8.0 / 6.0 at 0x80153C60 / 0x80153C68)
        if ((s32)w->anim_player[9] < w->anim_frame) {
            f32 scale = (f32)((f64)((f32)w->anim_frames_left /
                                    (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) *
                                  8.0 +
                              6.0);
            wrestler_slide(w, scale);
            if ((u8)pose_lying(w))
                w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        }
        aerial_step(g_cur_wrestler, g_cur_opponent, 1);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        if (w->state_step == 1) {
            // a miss (No Mercy special_move_land, inline)
            wrestler_add_spirit(w, mem_s8(w->move + 24));  // the move's spirit cost
            if ((u8)pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);  // generic move 35 (No Mercy wrestler_set_generic_move)
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);  // settle (No Mercy wrestler_settle_pose)
        } else {
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // settle (No Mercy wrestler_set_state_now)
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80146BB0: the worker of state 0x7C (state_7C_running_move_off_the_side passes the context block): a
// running move at a target off the side (move_num; 267 straight to step 4).
// Close to No Mercy's state_71_running_target_move (0x8013BB78), which the group does not pair: no dive_flags
// clear, no wall_push_dirs / bounds_override set-up (the side mask comes from +0x78 bit 0 at each use),
// stats_slot_count(w, 0) in step 0 (not for 267); the frame bit is cleared in step 2 only; the miss / hit is
// told by the step (2 at the end is a miss); no wrestler_move_step_b, keep_in_bounds_self takes the side
// mask instead; step 4's move_event (0x2000) counts a stat and calls stats_count_landed when it fires.
// - Step 0: the move, its animation (mode 1); 267 to step 4, else stats_slot_count and step 1.
// - Step 1: at the end of the run-up, anim style 1 (mode 1), step 2.
// - Step 2: the frame bit off; from the +0x430 frame on place_action_flags 0x08 -> 0x20; the landing test (step 3
//   on a hit); unless the end place (+0x42E) is 2, place_action_flags 0x20 -> 0x08. On into step 3.
// - Steps 2-3: pose_flags 0x40, wrestlers_knock_off_apron(w, 1, 0x400); from the +0x431 frame on pose_flags 0x40 off
//   and the push-apart (end place 2) or the bounds by side; at the end the miss (step 2) or the settle (51).
// - Step 4: the bounds by side (unless end place 2), then the events (0x2000).
// No Mercy: state_71_running_target_move (0x8013BB78).
void state_7C_running_move_off_the_side_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_start_move(g_cur_wrestler, g_cur_slot, g_cur_wrestler->move_num);  // start the move (No Mercy wrestler_start_move)
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 1);
        w = g_cur_wrestler;
        if (w->move_num == 267) {
            w->state_step = 4;
            return;
        }
        stats_slot_count(w, 0);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 1), 1);
        g_cur_wrestler->state_step++;
        return;
    case 2:
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        w = g_cur_wrestler;
        if (!(w->anim_frame < (s32)w->anim_player[8])) {  // from the hit window's first frame (No Mercy AP_HIT_FROM)
            w->place_action_flags &= (u16)~place_action_flags::InRing;            // out of the ring
            g_cur_wrestler->place_action_flags |= place_action_flags::OnFloor;    // on the floor
        }
        // ? a2 (kind) is not set: special_move_kind gets what the caller left in a2. Moves 265 / 266 map
        // to kind 12 there; any other move_num reaching here would use the left-over value.
        if ((u8)special_move_kind(g_cur_wrestler, g_cur_opponent, 0))
            g_cur_wrestler->state_step++;  // a hit
        w = g_cur_wrestler;
        if (w->anim_player[6] != 2) {  // end place (No Mercy anim_player[AP_END_PLACE])
            w->place_action_flags &= (u16)~place_action_flags::OnFloor;          // off the floor
            g_cur_wrestler->place_action_flags |= place_action_flags::InRing;    // in the ring
        }
        [[fallthrough]];
    case 3:
        g_cur_wrestler->pose_flags |= pose_flags::Airborne;  // in the air
        wrestlers_knock_off_apron(g_cur_wrestler, place_action_flags::Busy, hit_flags::OffApron);  // No Mercy wrestlers_knock_off_apron
        w = g_cur_wrestler;
        if (!(w->anim_frame < (s32)w->anim_player[9])) {  // past the hit window (No Mercy AP_HOLD_FRAME)
            w->pose_flags &= (u16)~pose_flags::Airborne;
            w = g_cur_wrestler;
            if (w->anim_player[6] == 2) {
                // the push-apart (No Mercy aerial_push_apart(w, 0), inline): from the +0x431 frame on, slide by
                // frames_left / (+0x42C - +0x431) x 8 + 6
                if ((s32)w->anim_player[9] < w->anim_frame) {
                    f32 scale = (f32)((f64)((f32)w->anim_frames_left /
                                            (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) *
                                          8.0 +
                                      6.0);
                    wrestler_slide(w, scale);
                    if ((u8)pose_lying(w))
                        w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
                }
                keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
            } else {
                // the side mask by +0x78 bit 0 (No Mercy run_target): z sides 0xC00, else x sides 0x300
                s32 sides = ((u16)w->run_target & 0x1) ? 3072 : 768;
                keep_in_bounds_self(w, 4.0f, sides, 0xFFFFE);
            }
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        if (w->state_step == 2) {
            // a miss (No Mercy special_move_land, inline)
            wrestler_add_spirit(w, mem_s8(w->move + 24));  // the move's spirit cost
            if ((u8)pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);  // generic move 35 (No Mercy wrestler_set_generic_move)
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);  // settle (No Mercy wrestler_settle_pose)
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // settle (No Mercy wrestler_set_state_now)
        }
        return;
    case 4:
        w = g_cur_wrestler;
        if (w->anim_player[6] != 2) {
            // the side mask by +0x78 bit 0 (No Mercy run_target): z sides 0xC00, else x sides 0x300
            s32 sides = ((u16)w->run_target & 0x1) ? 3072 : 768;
            keep_in_bounds_self(w, 4.0f, sides, 0xFFFFE);
        }
        if ((u8)move_event(ctx, 8192)) {
            stats_slot_count(g_cur_wrestler, 0);
            stats_count_landed(g_cur_wrestler);
        }
        return;
    default:
        return;
    }
}

// N64 0x800EF524: states 0x0D and 0x0F: the handler only passes the context block (0x801588F0) to its worker
// (state_0D_shove_at_wall_attacker_body, 0x801297B0: steps and turns by turn_step while count_timer runs down,
// the opponent held ahead and facing it; anim 0x16C9 in state 0x0D, 0x16CB in 0x0F).
// No Mercy: state_0D_shove (0x8011B5B0).
void state_0D_shove_at_wall_attacker() {
    state_0D_shove_at_wall_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F0268: state 0x1D: a move with a contact window. Step 0 sets anim 5813 (5814 with the d-pad
// held, buttons 0x0F00), counts stat 76 and steps on. Step 1, while the animation frame is inside the window
// the record gives at +0x430 / +0x431, marks scratch_flags bit 0 and probes for contact; a runner caught in
// state 3 step 2 gets this wrestler as opponent and pair, goes to state 30 (0x1E), and stat 76 counts as landed. Past
// the window the wrestler slides on at x4. Steps 1 and 2 keep in bounds and run the move's events.
// - scratch_flags bit 0 cleared every frame, before the step switch
// - step 0: anim, stats_slot_count(76), step 1, return
// - step 1: inside the window: bit 0 set, contact probe, catch -> step 2
// - steps 1 / 2: slide x4 past the window, keep_in_bounds_self(2.0), move_event(ctx, 0)
// - any other step: nothing more
// No Mercy: state_1D_l_vs_runner (0x800E7498).
void state_1D_ducking_runner() {
    Wrestler *w = g_cur_wrestler;
    u16 counter = w->scratch_flags & 0xFFFE;  // ? scratch_flags used as a bit word here (lhu / andi / sh)
    w->scratch_flags = counter;
    s16 step = w->state_step;
    if (step == 0) {
        s32 anim = 5813;
        if (g_cur_buttons & btn::DPad)
            anim = 5814;
        wrestler_set_anim(w, anim, 3);
        stats_slot_count(w, 76);
        w->state_step++;
        return;
    }
    if (step == 1) {
        s16 frame = w->anim_frame;
        // The asm jumps straight to the shared tail when the frame is before the window, and straight to the
        // slide when it is past it; the tail re-reads anim_frame unchanged, so this is the same.
        if (!(frame < (s16)w->anim_player[8]) && !((s16)w->anim_player[9] < frame)) {
            w->scratch_flags = counter | 0x1;
            s8 contact_slot = (s8)wrestler_probe_contact(w, nullptr, -1);
            if (contact_slot != -1) {
                if ((u32)contact_slot >= 4) WM_UNDECOMPILED("state_1D_ducking_runner: contact slot out of range");  // the original does not check
                Wrestler *o = &g_wrestlers[contact_slot];
                // ? the state 4 test is redundant with the state 3 test after it; kept as the asm has it
                if (o->state != state::RunningRopeRebound && o->state == state::Running && o->state_step == 2) {
                    o->opponent = w->slot;
                    o->pair_other = w->slot;  // +0x419
                    wrestler_set_state_now(o, state::RunnerHopOver);     // state 0x1E (No Mercy wrestler_set_state_now)
                    stats_count_landed(w);         // statistic 76 landed
                    w->state_step++;
                }
            }
        }
    } else if (step != 2) {
        return;
    }
    if ((s16)w->anim_player[9] < w->anim_frame)
        wrestler_slide(w, 4.0f);
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    move_event(A_CUR_SLOT, 0);
}

// N64 0x800F0414: state 0x1E: being caught by state 0x1D's move.
// - Step 0: drops the weapon, sets anim 5816, sets run_flags 0x1A0, starts generic move 43 and takes the damage
//   (the opponent as attacker), then falls into step 1.
// - Step 1: runs the animation; when it ends it clears run_flags 0x100, then either zeroes +0x1A
//   (hop_overs <= 0) or clears run_flags 0x80, counts hop_overs up, goes to state 3, sets step 2 and clears
//   reversal_flags 0x02.
// No Mercy: state_1E_run_hop_over (0x800E7658).
void state_1E_runner_hop_over() {
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        weapon_release(g_cur_wrestler);  // drop the weapon (No Mercy weapon_release)
        wrestler_set_anim(g_cur_wrestler, 5816, 2);
        g_cur_wrestler->run_flags |= (run_flags::Whipped | run_flags::AfterHop | run_flags::Hopping);
        wrestler_set_generic_move(g_cur_wrestler, 43);  // generic move 43 (No Mercy wrestler_set_generic_move)
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        g_cur_wrestler->state_step++;
    } else if (step != 1) {
        return;
    }
    run_step(A_CUR_SLOT, 1);
    Wrestler *w = g_cur_wrestler;
    if (w->anim_frames_left > 0)
        return;
    w->run_flags &= (u16)~run_flags::Hopping;
    if (w->hop_overs <= 0)
        w->rebound_count = 0;  // ? No Mercy's rebound_count (as wm_frame.cpp)
    else
        w->run_flags &= (u16)~run_flags::AfterHop;
    w->hop_overs++;
    wrestler_set_state_now(w, state::Running);  // state 3 (No Mercy wrestler_set_state_now)
    w->state_step = 2;
    w->reversal_flags &= (u8)~reversal_flags::MoveReversal;
}

// N64 0x801297B0: the body of state 0x0D's handler (0x800EF524), which passes the context block (0x801588F0):
// the attacker carries the opponent along its 15-frame step, keeping it at the distance it had at the start.
// No Mercy's state_0D_shove (0x8011B5B0) has this shape (hold_dist, the other turned to face, pair_follow,
// move_event 0); the group pairs none.
// - Step 0: the distance to the opponent (vec_xz_offset) to the slot's f32 at 0x80158A10; animation 5833 in
//   state 0x0D, else 5835.
// - Step 1 (and on from 0): while count_timer, counted down, stays >= 0: step by step_vec, turn by turn_step, the
//   opponent turned to face (facing + 2048) and put the distance ahead (point_at_offset, x / z only).
// - Then (still step 1): pair_follow (scale 2.0, mask 3072 for an odd dir else 768, joints 0xFFFFE) and
//   move_event(ctx, 0).
// No Mercy: state_0D_shove (0x8011B5B0).
void state_0D_shove_at_wall_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    u32 hold_dist_at = 0x80158A10 + 4u * (u32)(s32)g_cur_slot;  // f32[4] per slot: the hold distance (ctx +0x00 slot)
    switch (w->state_step) {
    case 0: {
        f32 dist = vec_xz_offset(&w->pos, &o->pos, nullptr);
        mem_wf32(hold_dist_at, dist);
        wrestler_set_anim(w, w->state != state::ShoveAtWallAttacker ? 5835 : 5833, 2);  // 0x16CB / 0x16C9
        w->state_step++;
        [[fallthrough]];
    }
    case 1: {
        w->count_timer--;
        if ((s16)w->count_timer >= 0) {
            wrestler_translate_xz(w, &w->step_vec);  // wrestler_translate
            w->facing = angle_add(w->facing, w->turn_step);  // angle_add
            o->facing = angle_add(w->facing, 2048);
            // ? The offset's y (sp+28) is never written; point_at_offset reads only x and z.
            Vec3 offset = {0.0f, 0.0f, mem_f32(hold_dist_at)};
            point_at_offset(&w->pos, &offset, w->facing, &o->pos);
        }
        pair_follow(w, o, nullptr, 2.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}
}  // namespace wm2000
