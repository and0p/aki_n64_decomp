// wm_run.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_run.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800F0BEC: state 0x33: after an animation, step 0 plays the end pose's idle, step 1 picks
// the next state from it.
// No Mercy: state_30_settle (0x800E7CA0). No ladder check at the top; the switch covers poses 0-12
// only (No Mercy's standing poses 13 / 49 fall to the default here, which plays 6257); poses 0 / 1
// play one standing idle (6257) with no pose-1 variant; step 1 has no flags8e 0x40 look-around for
// the standing poses, pose 2 goes to state 0x51 at step 2 with no get-up choice and no count_timer,
// and the lying poses' get-up (0x52) sets no count_timer either.
// - The busy bit (+0x40 0x01) is set every frame.
// - Step 0: end_pose from the anim player (+0x42F). Poses 0 / 1: weapon anim_pick 1, on the apron
//   apron_settle_on_side and 5649, 6482 with +0x40 0x80, else 6257. Pose 2: 6002. Pose 3: state 0x36
//   at once. Pose 4: on the apron 6296 (after apron_settle_on_side), else 6257. Pose 9: 5925.
//   Pose 12: the opponent's flags8c 0x200 and anim_pick 5. Poses 20-47: flags8a 0x01 from the
//   pose's low bit and the 0x8014ED18 table; anything else 6257. Mode 0 on the apron, 9 with
//   +0x40 0x80, else 1.
// - Step 1: poses 0 / 1 state 0x01, 2 state 0x51 step 2, 3 state 0x36, 4 state 0x35, 9 state 0x0A
//   step 3 (count_timer and aux_timer cleared), 12 state 0xBA; poses 20-47 state 0x52 with flags8a
//   0x10, else 0x51; anything else state 0x01. Then flags8a 0x10 is cleared.
void state_33_settle_after_animation() {
    Wrestler *w = g_cur_wrestler;
    w->flags40 |= flags40::Busy;  // ? +0x40 bit 0x01 here behaves as No Mercy's flags80 Busy
    if (w->state_step == 0) {
        u8 pose = w->anim_player[7];  // the anim player's end pose (No Mercy anim_player[AP_END_POSE])
        w->end_pose = pose;
        s8 signed_pose = (s8)pose;
        s32 anim;
        switch ((u32)(s32)signed_pose < 13 ? signed_pose : -1) {
        case 0: case 1:
            if (w->flags_ef & flags_ef::HoldingWeapon) {  // holding a weapon
                anim = anim_pick(A_CUR_SLOT, 1, 0);
            } else if (w->flags40 & flags40::OnApron) {  // on the apron
                apron_settle_on_side(w);
                anim = 5649;
            } else if (w->flags40 & flags40::CageWall) {  // ? No Mercy's CageWall test sits here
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
            if (w->flags40 & flags40::OnApron) {  // on the apron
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
            g_cur_opponent->flags8c |= flags8c::ForcedStayDown;
            anim = anim_pick(A_CUR_SLOT, 5, 0);
            break;
        default: {
            u8 lying_pose = w->end_pose;
            if ((u32)(lying_pose - 20) < 28) {
                if (lying_pose & 1)
                    w->flags8a |= flags8a::FaceDown;  // face down
                else
                    w->flags8a &= (u16)~flags8a::FaceDown;
                // lying idles by pose (u16 table at 0x8014ED18)
                anim = (s16)mem_u16(A_LYING_ANIMS + 2 * (s32)(s8)w->end_pose);
            } else {
                anim = 6257;
            }
            break;
        }
        }
        u16 place = w->flags40;
        s32 mode = (place & flags40::OnApron) ? 0 : (((place & flags40::CageWall) ? 9 : 0) | 1);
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
            wrestler_set_state_now(w, (w->flags8a & flags8a::SettleGetUp) ? state::GetUp : state::CrouchAfterGetUp);
        else
            wrestler_set_state_now(w, state::Standing);
        break;
    }
    w->flags8a &= (u16)~flags8a::SettleGetUp;
}

// N64 0x800F4678: state 0x9D: rolling out of the ring or back. Only a wrapper: calls the roll's body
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
// step 2 before move_event) instead of once at the end; the touched wrestler is not range-checked
// (No Mercy skips slots >= 4) and the slide is skipped when its +0x40 0x200 (down) is set.
// - The running bit (+0x40 0x800) every frame, then keep_in_bounds_self.
// - Step 0: 5818; the downed wrestler (+0x41C) gets the animation's length (+0x42C) added to its
//   escape unless its state_counter 0x02 is set.
// - Step 1: slide 4 off a touched wrestler that is not down; at the end anim_end_apply, then with
//   C-down anim_pick 5 into state 0x03 step 2 (flags_f0 0x02 cleared), else anim_pick 6, step 2.
// - Step 2: slide 12, keep in bounds, move_event 0.
void state_A3_running_leap_over_downed_opponent() {
    g_cur_wrestler->flags40 |= flags40::Running;  // ? +0x40 bit 0x800 here behaves as No Mercy's flags80 Running
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    Wrestler *w = g_cur_wrestler;
    if (w->state_step == 0) {
        wrestler_set_anim(g_cur_wrestler, 5818, 3);
        w = g_cur_wrestler;
        s32 downed_slot = w->runner_slot;  // the downed wrestler being jumped (No Mercy runner_slot)
        // The original does not check the slot.
        if ((u32)downed_slot >= 4) WM_UNDECOMPILED("state_A3_running_leap_over_downed_opponent: downed slot out of range");
        Wrestler *downed = &g_wrestlers[downed_slot];
        if (!(downed->state_counter & 2))
            downed->escape = (s16)(u16)((u16)downed->escape + w->anim_player[4]);  // anim player frames
    } else if (w->state_step == 1) {
        s32 touched = (s8)wrestler_probe_contact(g_cur_wrestler, nullptr, -1);
        if (touched != -1) {
            // The original indexes the records with what the probe returns (100+ for an object)
            // without checking it.
            if ((u32)touched >= 4) WM_UNDECOMPILED("state_A3_running_leap_over_downed_opponent: touched slot out of range");
            if (!(g_wrestlers[touched].flags40 & flags40::Down))  // ? +0x40 0x200: down
                wrestler_slide(g_cur_wrestler, 4.0f);
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_buttons & btn::CDown) {
            wrestler_set_anim(g_cur_wrestler, anim_pick(A_CUR_SLOT, 5, 0), 3);
            wrestler_set_state_now(g_cur_wrestler, state::Running);
            g_cur_wrestler->state_step = 2;
            g_cur_wrestler->flags_f0 &= 0xFD;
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

// N64 0x800F6270: the rebound animations' slide off the ropes (per-frame tables), along w->dir:
// 5807 / 5809 on the table at 0x8014D010, 5808 / 5810 on 0x8014D028. The group file gives the size
// as 0x160 but the code runs on to 0x800F643C (the tail at 0x800F63D0 is listed as rope_rebound_slide_tail).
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
// - The diagonal d-pad is read only in the ring (elsewhere it is a side run).
// - The side run's place tests are separate ifs (floor with a diagonal: 0x8014E610 by the
//   quadrant, w->dir left as it was; ring or floor: dpad_to_side, then 0x8014BC98 when already at the
//   ropes; apron: along it).
// - The run at the opponent on the floor takes the angle without setting the side bit.
// - The corner's angle comes from 0x8013DD0C(w, dir).
// - The end has no zone_info wall normal test: a wall met on a side / at-opponent run fails on the
//   apron, and on the floor fails only with the high half of wrestler_probe_walls' result set.
// - flags86 cleared, flags8a 0x04 and flags_f0 0x02 cleared.
// - flags86: no d-pad 0x04 (at the opponent); in the ring a diagonal that is not the nearest corner
//   0x09 (0 when it is); otherwise 0x03.
// - flags86 0x02 (side): as above; flags86 0x04 (at the opponent): ring by side_point / nearest
//   corner, apron round the ring by the opponent's angle, floor straight at it.
// - flags86 0x08 (corner): the angle to the corner.
// - The step, then wrestler_probe_contact and wrestler_probe_walls.
s32 run_start(u32 ctx, u32 dir_addr) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    w->flags86 = 0;
    w->flags8a &= (u16)~flags8a::CounterClockwise;
    w->flags_f0 &= 0xFD;
    u16 held = g_cur_buttons;  // ctx +0x1C
    u16 run_flags;
    if (held & btn::DPad) {
        if (w->flags40 & flags40::InRing) {  // in the ring
            s32 quadrant = dpad_diagonal_quadrant(held);
            w->dir = (s16)quadrant;
            if ((s16)quadrant != ring_corner::None) {
                s32 corner = nearest_corner(w, nullptr, 2);  // nearest corner (No Mercy nearest_corner)
                if (w->dir == (s16)corner)
                    return 0;
                run_flags = w->flags86 | (flags86::ToCorner | flags86::Directed);
            } else {
                run_flags = w->flags86 | (flags86::ToSide | flags86::Directed);
            }
        } else {
            run_flags = w->flags86 | (flags86::ToSide | flags86::Directed);
        }
    } else {
        run_flags = flags86::AtOpponent;
    }
    w->flags86 = run_flags;
    if (w->flags86 & flags86::ToSide) {  // to a side
        bool done = false;
        if (w->flags40 & flags40::OnFloor) {  // on the floor
            s32 quadrant = (s16)dpad_diagonal_quadrant(g_cur_buttons);
            if (quadrant != ring_corner::None) {
                w->flags86 |= flags86::OutsideDiagonal;
                mem_w32(dir_addr, mem_u32(A_CORNER_OUT_ANGLES + 4 * quadrant));  // corner-out angles
                done = true;
            }
        }
        if (!done) {
            if (w->flags40 & (flags40::InRing | flags40::OnFloor)) {  // in the ring or on the floor
                w->dir = (s16)dpad_to_side(g_cur_buttons);
                mem_w32(dir_addr, mem_u32(A_SIDE_ANGLES + 4 * (s32)w->dir));
                if ((u8)run_toward_ropes_check(w)) {
                    w->flags86 |= flags86::StartAtRopes;  // starts at the ropes
                    weapon_release(w);
                }
            }
            if (w->flags40 & flags40::OnApron) {  // on the apron
                s32 along = (s16)side_input_check(w, g_cur_buttons);  // No Mercy side_input_check
                if (along == 0)
                    return 0;
                u32 side = w->ring_zone;  // lhu
                if (along == 1) {
                    side--;
                    w->flags8a |= flags8a::CounterClockwise;  // counter-clockwise
                } else {
                    side++;
                }
                w->dir = (s16)(side & 3);
                mem_w32(dir_addr, mem_u32(A_SIDE_ANGLES + 4 * (side & 3)));
            }
        }
    }
    if (w->flags86 & flags86::AtOpponent) {  // at the opponent
        s32 to_opponent = mem_s32(ctx + 0x38);  // ctx +0x38: the angle to the opponent
        if (w->flags40 & flags40::InRing) {  // in the ring
            Vec3 rope_point;
            side_point(&w->point_120, to_opponent, &rope_point);
            s32 corner = nearest_corner(w, &rope_point, 0);
            w->dir = (s16)corner;
            if ((s16)corner == ring_corner::None) {
                w->dir = (s16)ring_zone_of(&rope_point);
                mem_w32(dir_addr, (u32)mem_s32(ctx + 0x38));
                w->flags86 |= flags86::ToSide;
            } else {
                w->flags86 |= flags86::ToCorner;
            }
        }
        if (w->flags40 & flags40::OnApron) {  // on the apron
            s32 side = w->ring_zone;  // lh
            // the side's back-facing angle (0x8014E600) against the angle to the opponent
            if (angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * side), mem_s32(ctx + 0x38)) >= 0) {
                side++;
            } else {
                side--;
                w->flags8a |= flags8a::CounterClockwise;  // counter-clockwise
            }
            w->dir = (s16)(side & 3);
            mem_w32(dir_addr, mem_u32(A_SIDE_ANGLES + 4 * (side & 3)));
            w->flags86 |= flags86::ToSide;
        }
        if (w->flags40 & flags40::OnFloor)  // on the floor
            mem_w32(dir_addr, (u32)mem_s32(ctx + 0x38));
    }
    if (w->flags86 & flags86::ToCorner)  // into a corner
        mem_w32(dir_addr, (u32)angle_to_corner(w, w->dir));
    f32 speed = walk_speed(w, 0, 2);
    vec_from_angle(mem_s32(dir_addr), speed, &w->step_vec);
    if ((s8)wrestler_probe_contact(w, &w->step_vec, -1) != -1)
        return 0;
    u32 walls = wrestler_probe_walls(w, 2, &w->step_vec);
    if (walls == 0)
        return 1;
    if (!(w->flags86 & (flags86::ToSide | flags86::AtOpponent)))
        return 1;
    u16 place = w->flags40;
    if (place & flags40::OnApron)
        return 0;
    if (!(place & flags40::OnFloor))
        return 1;
    if ((walls >> 16) == 0)
        return 1;
    return 0;
}

// N64 0x8011DFE4: running at side w->dir from close to it (past 150), facing away from it.
// No Mercy: run_toward_ropes_check (0x80110308). The position tested is point_120 (+0xAC / +0xB4), not
// pos; the side's back-facing angle is read inline from 0x8014E600.
s32 run_toward_ropes_check(Wrestler *w) {
    if (!(w->flags40 & flags40::InRing))  // in the ring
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
// - The flying move at a corner goes by 0x8011FA68.
// - The running break-up (B at a down opponent, 120, its +0x58 0x01 without 0x10) comes after
//   run_attack_input and inside the ring / floor test.
// - The stick (in_byte) with one of the commands 104-107 (0x800F7C9C) starts a grapple attempt
//   step 8 (No Mercy's A + in_0e grab is gone).
// - B on the floor at an opponent on the apron at the same side, closer than 220 and facing it
//   within 1024, is state 0x2F, and the plain B (shoulder block) uses 0x800F4EC0 instead of the
//   immediate set.
// - B with a weapon is state 0x08.
s32 run_inputs(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (w->flags86 & flags86::Whipped) {  // whipped
        whip_run_inputs(w, g_cur_opponent, g_cur_pressed);
        return 0;
    }
    if (!(g_match_rules & (match_rules::OverTheTop | match_rules::InRingOnly))) {
        if ((w->flags40 & flags40::OnApron) && (g_cur_opponent->flags40 & flags40::OnFloor) && (g_cur_buttons & btn::A) &&
            (mem_u32(w->attrs + 0x34) & 0x10000)) {
            wrestler_set_state_now(w, state::ApronDiveMove272);
            return 1;
        }
        if ((w->flags40 & flags40::InRing) && (g_cur_opponent->flags40 & flags40::OnFloor)) {
            s32 move = 0;
            if ((mem_u32(w->attrs + 0x34) & 0x800) && ((g_cur_buttons & btn::A) || (s16)g_cur_in_byte != 0) &&
                (w->flags86 & flags86::Directed) && !(w->flags86 & flags86::ToCorner))
                move = 267;
            if ((mem_u32(w->attrs + 0x34) & 0x200) && (g_cur_buttons & btn::A) && !(w->flags86 & flags86::Directed))
                move = 265;
            if ((mem_u32(w->attrs + 0x34) & 0x400) && (g_cur_buttons & btn::A) && (w->flags86 & flags86::Directed))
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
                    if (mem_u32(w->attrs + 0x34) & long_reach)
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
    if ((w->flags40 & g_cur_opponent->flags40 & flags40::InRing) && (mem_u32(w->attrs + 0x34) & 0x80000) &&
        (w->flags86 & flags86::Directed) && !(w->flags86 & flags86::ToCorner) && (g_cur_pressed & btn::A) &&
        (u8)run_corner_stop(w, 0)) {
        wrestler_set_state(w, state::RunningFlyingMove);  // (No Mercy wrestler_set_state)
        return 1;
    }
    if ((u8)run_attack_input(ctx))
        return 1;
    if (!(w->flags40 & (flags40::InRing | flags40::OnFloor))) {  // in the ring or on the floor
        if (g_cur_pressed & btn::DPad)
            w->state_step = 3;
        return 0;
    }
    {
        Wrestler *o = g_cur_opponent;
        if ((w->flags40 & o->flags40 & (flags40::InRing | flags40::OnFloor)) && (g_cur_buttons & btn::B)) {
            u8 opp_hold = o->flags_58;  // ? No Mercy's +0xF0 area
            if ((opp_hold & flags_58::Holding) && !(opp_hold & flags_58::RearLift)) {
                s32 angle;
                if ((u8)running_ground_attack_check(w, g_cur_opponent, 120.0f, &angle, 1)) {
                    angle = abs_i(angle_diff(angle, w->facing));
                    if (angle < 512) {
                        wrestler_set_state_now(w, state::RunningBreakUpPinOrHold);
                        return 1;
                    }
                }
            }
        }
    }
    if ((s16)g_cur_in_byte != 0) {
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
        if ((g_match_type & match_type::Cage) && (g_cur_opponent->flags40 & flags40::CageWall)) {
            wrestler_set_state_now(w, state::RunAtCageClimber);
            return 1;
        }
        if (w->flags_ef & flags_ef::HoldingWeapon) {  // holding a weapon
            wrestler_set_state_now(w, state::RunningWeaponStrike);
            return 1;
        }
        if (w->flags40 & flags40::OnFloor) {  // on the floor
            Wrestler *o = g_cur_opponent;
            if ((o->flags40 & flags40::OnApron) && w->ring_zone == o->ring_zone && (f64)mem_f32(ctx + 0x30) < 220.0 &&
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
// No Mercy: whip_run_inputs (0x80110880). The trait is attrs +0x30 0x1000; the side point is an
// (x, z) pair from 0x8014E5B0 by dir and the distance is 0x8013A1A8's; the "tried" mark is flags86
// 0x400 (set whether the roll succeeds or not) instead of state_counter 0x01; success adds 0x1000
// with A, 0x800 with the others.
// - It needs: in the ring, not flags_e9 0x01, the trait, whipped (flags86 0x20), in finisher mode or
//   against a whipper who is not, flags86 0x08 without 0x80 or 0x400, a press of A / B / L / R, and
//   75.27-175.27 from the side point.
s32 whip_run_inputs(Wrestler *w, Wrestler *o, u16 pressed) {
    if (!(w->flags40 & flags40::InRing))  // in the ring
        return 0;
    if (w->flags_e9 & flags_e9::RingsideAlly)
        return 0;
    if (!(mem_u32(w->attrs + 0x30) & 0x1000))
        return 0;
    Vec3 side;
    side.x = mem_f32(A_RING_CORNERS + 8 * (s32)w->dir);
    side.y = 0.0f;  // never written by the original; 0x8013A1A8 reads only x and z
    side.z = mem_f32(A_RING_CORNERS_Z + 8 * (s32)w->dir);
    f32 dist = vec_xz_offset(&w->point_120, &side, nullptr);
    if (!(w->flags86 & flags86::Whipped))
        return 0;
    if (!(w->flags_ee & flags_ee::FinisherMode) && (o->flags_ee & flags_ee::FinisherMode))  // finisher mode
        return 0;
    // The asm reads the word at +0x3C (state_counter and flags86); the mask covers flags86 only.
    if ((((u32)w->state_counter << 16 | w->flags86) &
         (flags86::CornerReversalTried | flags86::AfterHop | flags86::ToCorner)) != flags86::ToCorner)
        return 0;
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))  // A / B / L / R
        return 0;
    if (!(75.26911943162372 <= (f64)dist))
        return 0;
    if (!((f64)dist <= 175.26911943162372))
        return 0;
    u16 reversal_bits = flags86::CornerReversalTried;
    if ((u8)chance_roll(w, nullptr, 3)) {
        if (pressed & btn::A)
            reversal_bits = (flags86::CornerStrikeReversal | flags86::CornerReversalTried);
        else
            reversal_bits = (flags86::CornerTurnReversal | flags86::CornerReversalTried);
    }
    w->flags86 |= reversal_bits;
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
    if (!(w->flags40 & o->flags40 & (flags40::InRing | flags40::OnFloor)))
        return 0;
    if (!(o->flags40 & flags40::Down))  // ? down
        return 0;
    s32 angle;
    if (!(u8)running_ground_attack_check(w, g_cur_opponent, 130.0f, &angle, 0))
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
// - keep_in_bounds_self's result is used as two halves (low: which rope sides, high: d-pad-like bits).
// - The whipped runner on the floor hits the steps (0x8014DF70, within 55: 0x17) or a side (0x15, dir
//   from dpad_to_side), or by the high bits a corner (0x16).
// - In the ring at the ropes a whipped runner rebounds (0x04), after a hop-over before frame 20 at a
//   side 0x8012D340 allows goes over the top (0x7B), or in the cage is knocked down (0x30,
//   hit_flags |= 0x420000) / back (0x38, hit_flags = 0x420000).
// - Unwhipped at the ropes: in the ring the rebound, on the apron the climb (with flags8a 0x1000), on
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
    if ((u8)match_can_interrupt())  // No Mercy match_can_interrupt
        goto back_to_run;
    {
        u32 bounds = keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
        if (bounds == 0 || run_mode != 1)
            goto corner;
        w = g_cur_wrestler;
        u16 run_flags = w->flags86;
        if (!(run_flags & flags86::ToSide))  // not to a side
            goto at_opponent;
        if (run_flags & flags86::Whipped) {  // whipped
            if (w->flags40 & flags40::OnFloor) {  // on the floor
                if (bounds & 0xFFFF) {
                    // Into the steps: within 55 of one of the four (x, z) points at 0x8014DF70.
                    for (s32 i = 0; i < 4; i++) {
                        Vec3 steps;
                        steps.x = mem_f32(0x8014DF70 + 8 * i);
                        steps.y = 0.0f;  // never written by the original; 0x8013A43C reads only x and z
                        steps.z = mem_f32(0x8014DF74 + 8 * i);
                        if ((u8)vec_xz_within(&g_cur_wrestler->point_120, &steps, 55.0f, nullptr)) {
                            wrestler_set_state_now(g_cur_wrestler, state::RunKnockoutFall);
                            return 1;
                        }
                    }
                    g_cur_wrestler->dir = (s16)dpad_to_side((u16)bounds);
                    wrestler_set_state_now(g_cur_wrestler, state::RunIntoCorner);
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
            if (!(run_flags & flags86::AfterHop) || !(run_flags & flags86::Hopping)) {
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
        if (run_flags & flags86::OutsideDiagonal) {  // diagonal run outside the ring
            if ((u8)input_weapon_grab(ctx, (u16)(bounds >> 16)))
                return 1;
            goto back_to_run;
        }
        if (!(bounds & mem_u32(0x8014DF60 + 4 * (w->dir & 1))))
            goto at_opponent;
        {
            u16 place = w->flags40;
            if (place & flags40::InRing) {  // in the ring: the rebound
                wrestler_set_state_now(w, state::RunningRopeRebound);
                return 1;
            }
            if (place & flags40::OnApron) {  // along the apron into its corner: up onto the turnbuckle with C-down
                s32 move = climb_check(w, g_cur_opponent);
                if ((s16)move == 0)
                    goto back_to_run;
                if (!(g_cur_buttons & btn::CDown))
                    goto back_to_run;
                g_cur_wrestler->flags8a &= (u16)~flags8a::CounterClockwise;
                u16 zone = g_cur_wrestler->ring_zone;  // lhu
                u16 new_dir = zone;
                if ((s16)side_input_check(g_cur_wrestler, (u16)bounds) == run_mode) {
                    new_dir = (u16)((zone - 1) & 3);
                    g_cur_wrestler->flags8a |= flags8a::CounterClockwise;  // counter-clockwise
                }
                g_cur_wrestler->dir = (s16)new_dir;
                if (!(u8)corner_free(g_cur_wrestler))
                    goto back_to_run;
                g_cur_wrestler->move_num = (s16)move;
                g_cur_wrestler->flags8a |= flags8a::RunningClimb;  // the climb comes from the run
                wrestler_set_state_now(g_cur_wrestler, state::TurnbucklePerch);
                return 1;
            }
            if (place & flags40::OnFloor) {  // on the floor
                if ((u8)input_weapon_grab(ctx, (u16)(bounds >> 16)))
                    return 1;
                goto back_to_run;
            }
        }
    at_opponent:
        // A run at the opponent (flags86 0x04 without 0x02 / 0x08) meeting a side within 23-2025 of
        // the side's angle (0x8014DF60 / 0x8014DF68, two axes).
        // The asm reads the word at +0x3C (state_counter and flags86); the mask covers flags86 only.
        if ((((u32)g_cur_wrestler->state_counter << 16 | g_cur_wrestler->flags86) &
             (flags86::ToCorner | flags86::AtOpponent | flags86::ToSide)) != flags86::AtOpponent)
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
    // The asm reads the word at +0x3C (state_counter and flags86); the mask covers flags86 only.
    if ((((u32)g_cur_wrestler->state_counter << 16 | g_cur_wrestler->flags86) &
         (flags86::Whipped | flags86::ToCorner)) == flags86::ToCorner) {
        // Running (not whipped) at the corner ahead, free: the stick taunts, C-down climbs.
        s32 near_corner = (s16)nearest_corner(g_cur_wrestler, nullptr, 2);
        if (near_corner != ring_corner::None && near_corner == g_cur_wrestler->dir && (u8)corner_free(g_cur_wrestler)) {
            if ((s16)g_cur_in_byte != 0) {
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
    if (!(g_cur_wrestler->flags86 & flags86::ToCorner))  // not into a corner
        return 0;
    {
        s32 corner_hit = nearest_corner(g_cur_wrestler, nullptr, 0);
        if ((s16)corner_hit == ring_corner::None)
            return 0;
        w = g_cur_wrestler;
        if (!(w->flags86 & (flags86::AfterHop | flags86::Whipped))) {  // neither whipped nor after a hop-over
            if ((s16)corner_hit == w->dir)
                goto back_to_run;
            return 0;
        }
        w->dir = (s16)corner_hit;
        s32 new_state;
        if (g_cur_wrestler->flags86 & flags86::CornerTurnReversal) {
            new_state = state::TurningInCorner;
        } else if (g_cur_wrestler->flags86 & flags86::CornerStrikeReversal) {
            new_state = state::CornerReboundStrike;
        } else {
            if (!(u8)corner_free(g_cur_wrestler))
                goto back_to_run;
            g_cur_wrestler->flags8a &= (u16)~flags8a::FaceDown;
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

// N64 0x8011F938: while running with C-down held, picks a downed wrestler ahead as the one to run over:
// 1 when it becomes the target (+0x41C = its slot), 2 when it already is, 0 otherwise.
// No Mercy: run_target_downed (0x801117E4). The place test needs both in the ring or both on the floor
// (+0x40 & 0x28, no raised places); the down bit is +0x40 0x200; the startup-turn bit is flags86 0x8000
// and its heading +0x80; the angle is 0x8013A1A8's (its fourth word).
s32 run_target_downed(Wrestler *w, Wrestler *o, u16 held) {
    if (w->flags86 & flags86::Whipped)  // whipped
        return 0;
    if (!(held & btn::CDown))
        return 0;
    if (!(w->flags40 & o->flags40 & (flags40::InRing | flags40::OnFloor)))  // both in the ring (0x08) or both on the floor (0x20)
        return 0;
    if (!(o->flags40 & flags40::Down))  // down
        return 0;
    if (w->runner_slot == o->slot)  // already the target (No Mercy's runner_slot)
        return 2;
    f32 offset[4];  // dx, distance, dz, then the angle as an s32
    vec_xz_offset(&w->point_120, &o->point_120, offset);
    s32 heading = (w->flags86 & flags86::StartupTurn) ? w->run_dir_copy : w->facing;  // +0x80: the run direction
    s32 angle;
    std::memcpy(&angle, &offset[3], 4);
    if (!(abs_i(angle_diff(angle, heading)) < 682))
        return 0;
    w->runner_slot = o->slot;
    if (w->flags86 & flags86::StartupTurn)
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

// N64 0x8012C8A4: rolling out of the ring or back, to the ring side `dir` (ring_zone_of).
// No Mercy: state_99_roll (0x8011F590). Animations 5968-5973 (No Mercy's 12135-12140); step 1 leaves
// step_vec.y unwritten.
// - Step 0: 5968 / 5970 (5969 / 5971 with flags8a 0x01) by the angle to the side, mode 6.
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
        if (w->flags8a & flags8a::FaceDown)  // face down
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
        if (!(w->flags8a & flags8a::FaceDown))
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
u32 wrestler_probe_walls(Wrestler *w, s32 mode, Vec3 *delta) {
    wrestler_translate_xz(w, delta);
    u32 wall_dirs = keep_in_bounds(w, nullptr, nullptr, 1.0f, nullptr, nullptr, 0, 0, (u32)mode, 0);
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
// - No flags8e StrikeDodged keep.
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
// flags40 bit 0x200; in a hold states 71-72 are down, 75-78 by the hold's move record (+0x1C bit
// 0x800000 clear: down), the rest standing.
static bool dive_target_down(Wrestler *o) {
    u8 hold_flags = o->flags_58;  // ? No Mercy's flags80 InHold (0x3) / Holding (0x1) sit here
    if (!(hold_flags & flags_58::InHold))
        return (o->flags40 & flags40::Down) != 0;  // ? No Mercy's flags80 Down sits here
    s32 cur_state = o->state;
    if (cur_state < state::PinAttacker)
        return false;
    if (cur_state < state::GroundGrappleAttacker)
        return true;
    if (cur_state >= state::Blocking || cur_state < state::GroundHoldAttacker)
        return false;
    u32 move_rec;
    if (hold_flags & flags_58::Holding) {  // the holder: its own move record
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
// use flags40 0x20 alone (No Mercy also takes its raised-place bit); the in-hold down states are 71-72
// and 75-78 and the hold move's flag word is +0x1C.
// - At a wrestler in state 141 (step below 3): 279 / 280 (traits 0x100000, 0x200000 when it is on
//   the floor).
// - On the apron or the cage wall (flags40 0x90): 263 (traits 0x80).
// - In the ring: at a downed opponent 262 if allowed, else 261 (traits 0x40); at a standing one 257
//   if allowed, else 256 (traits 0x20); otherwise on to the floor test.
// - On the floor: 264 at a downed one (traits 0x100), else 263 (0x80).
s32 climb_check(Wrestler *w, Wrestler *o) {
    if (o->state == state::CarryDefender && o->state_step < 3) {  // 0x8D (No Mercy's CarryDefender is 0x82)
        u32 trait_bit = (o->flags40 & flags40::OnFloor) ? 0x200000 : 0x100000;  // on the floor
        if (mem_u32(w->attrs + 0x34) & trait_bit)
            return (trait_bit & 0x200000) ? 280 : 279;
    }
    if ((o->flags40 & (flags40::CageWall | flags40::OnApron)) && (mem_u32(w->attrs + 0x34) & 0x80))  // on the apron / cage wall
        return 263;
    if (o->flags40 & flags40::InRing) {  // in the ring
        if (dive_target_down(o)) {
            if ((u8)move_allowed(w, o, 262))  // move_allowed
                return 262;
            if (mem_u32(w->attrs + 0x34) & 0x40)
                return 261;
        } else {
            if ((u8)move_allowed(w, o, 257))  // move_allowed
                return 257;
            if (mem_u32(w->attrs + 0x34) & 0x20)
                return 256;
        }
    }
    if (!(o->flags40 & flags40::OnFloor))  // on the floor
        return 0;
    if (dive_target_down(o))
        return (mem_u32(w->attrs + 0x34) & 0x100) ? 264 : 0;
    return (mem_u32(w->attrs + 0x34) & 0x80) ? 263 : 0;
}

// N64 0x8014A9EC: for a wrestler settling on the apron: clears flags88 bit 0x1, sets ring_zone from
// point_120, faces back in from that side (0x8014E600) and snaps x or z to the apron line (+-264) of
// that side.
// No Mercy: apron_settle_on_side (0x8013F8E4). The apron line is 264, not 265; the facing is read
// inline from the side table at 0x8014E600.
void apron_settle_on_side(Wrestler *w) {
    w->flags88 &= (u16)~flags88::RunAgain;  // ? No Mercy's flags88 RunAgain
    w->ring_zone = (s16)ring_zone_of(&w->point_120);
    // the side's back-facing angle (No Mercy's side_back)
    w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone);
    w->pos.x = w->point_120.x;
    w->pos.z = w->point_120.z;
    switch (w->ring_zone) {
    case ring_side::Far: w->pos.z = 264.0f; break;
    case ring_side::Right: w->pos.x = 264.0f; break;
    case ring_side::Near: w->pos.z = -264.0f; break;
    case ring_side::Left: w->pos.x = -264.0f; break;
    default: break;
    }
}

// N64 0x800EF358: state 0x03, running: the handler only passes the context block (0x801588F0) to its worker
// (0x8011CD90, still state_03_running_body in the symbols).
// No Mercy: state_03_running (0x8010EFB0). The body is not here: it is in the worker, which takes the context block's
// address.
void state_03_running() {
    state_03_running_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF378: state 0x04, rebounding off the ropes while running: the handler only passes the context block
// (0x801588F0) to its worker (0x8011D2BC, still state_04_running_rope_rebound_body in the symbols).
// No Mercy: state_04_running_rope_rebound (0x8010F624). The body is not here: it is in the worker, which takes the
// context block's address.
void state_04_running_rope_rebound() {
    state_04_running_rope_rebound_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF398: state 0x05, hit by a runner: the handler only passes the context block (0x801588F0) to its worker
// (0x8011D7A8, still state_05_hit_by_runner_body in the symbols).
// No Mercy: state_05_hit_by_runner (0x8010FB2C). The body is not here: it is in the worker, which takes the context
// block's address.
void state_05_hit_by_runner() {
    state_05_hit_by_runner_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF3B8: state 0x06, a running R-button move: the handler only passes the context block (0x801588F0) to
// its worker (0x8011D964, still state_06_running_r_button_move_body in the symbols).
// No Mercy: state_06_running_r_button_move (0x8010FCDC). The body is not here: it is in the worker, which takes the
// context block's address.
void state_06_running_r_button_move() {
    state_06_running_r_button_move_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF544: states 0x0E and 0x10 (both in this game's table), being shoved: the handler only passes the
// context block (0x801588F0) to its worker (0x80129924, still state_0E_shove_at_wall_defender_body in the symbols).
// No Mercy: state_0E_shove_at_wall_defender (0x8011B934). The body is not here: it is in the worker, which takes the
// context block's address.
void state_0E_shove_at_wall_defender() {
    state_0E_shove_at_wall_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF5E4: states 0x15 and 0x16 (both in this game's table), running into a corner: the handler only passes
// the context block (0x801588F0) to its worker (0x8011C4E4, still state_15_run_into_corner_body in the symbols).
// No Mercy: state_15_run_into_corner (0x800E6424). The body is not here: it is in the worker, which takes the
// context block's address.
void state_15_run_into_corner() {
    state_15_run_into_corner_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF604: state 0x17, falling from a running knockout: the handler only passes the context block
// (0x801588F0) to its worker (0x8011C714, still state_17_run_knockout_fall_body in the symbols).
// No Mercy: state_16_run_knockout_fall (0x8010E9AC). The body is not here: it is in the worker, which takes the
// context block's address.
void state_17_run_knockout_fall() {
    state_17_run_knockout_fall_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF624: state 0x18, slumped in the corner: the handler only passes the context block (0x801588F0) to its
// worker (0x8011C77C, still state_18_slumped_in_corner_body in the symbols).
// No Mercy: state_18_slumped_in_corner (0x8010E9E8). The body is not here: it is in the worker, which takes the
// context block's address.
void state_18_slumped_in_corner() {
    state_18_slumped_in_corner_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800EF644: state 0x19, stopping and turning from a run: the handler only passes the context block
// (0x801588F0) to its worker (0x8011CB24, still state_19_turning_in_corner_body in the symbols).
// No Mercy: state_19_turning_in_corner (0x8010EC90). The body is not here: it is in the worker, which takes the
// context block's address.
void state_19_turning_in_corner() {
    state_19_turning_in_corner_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3A68: state 0x7C, a running move at a target: the handler only passes the context block (0x801588F0)
// to its worker (0x80146BB0, still state_7C_running_move_off_the_side_body in the symbols).
// No Mercy: state_71_running_target_move (0x8013BB78). The body is not here: it is in the worker, which takes the
// context block's address.
void state_7C_running_move_off_the_side() {
    state_7C_running_move_off_the_side_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3AE8: the running flying move: the whole handler is one call into the body at 0x801467F4 with the
// context block (A_CUR_SLOT), which runs corner_run_step, starts move 278 and its flight.
// No Mercy: state_78_running_move (0x8013B9E0). The body is not inline here: it is the separate function
// 0x801467F4 (its step 0 also calls stats_count(w, 0) after wrestler_set_anim, which No Mercy's does not).
void state_83_running_flying_move() {
    state_83_running_flying_move_body(A_CUR_SLOT);
}

// N64 0x800F46F8: C-down leapfrog over a downed wrestler ahead (slot at +0x41C).
// No Mercy: state_9E_leapfrog (0x800EAD70).
// - keep_in_bounds_self comes first, not last.
// - The step switch only runs steps 0 / 1 (step 0 falls into step 1).
// - No `touched < 4` check.
// - The downed test is flags40 0x200 (No Mercy flags80 Down).
// - The animation is 5817.
// Steps:
// - Kept in bounds first.
// - Step 0: sets animation 5817, gives the downed one the jump's length (+0x42C) as escape unless its
//   state_counter 0x02, and faces turn_step.
// - Then (step 0 or 1): a contact slides it 4, or 8 from frame 14 when the wrestler touched has flags40 0x200;
//   the events.
void state_A2_leap_over_downed_opponent() {
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        wrestler_set_anim(g_cur_wrestler, 5817, 3);
        w = g_cur_wrestler;
        s8 downed = w->runner_slot;  // No Mercy runner_slot
        if ((u32)downed >= 4) WM_UNDECOMPILED("leapfrog: downed slot out of range");  // the original does not check
        if (!(g_wrestlers[downed].state_counter & 0x2))
            g_wrestlers[downed].escape = (s16)((u16)g_wrestlers[downed].escape + w->anim_player[4]);  // the jump's length
        g_cur_wrestler->facing = g_cur_wrestler->turn_step;
        g_cur_wrestler->state_step++;
    } else if (step != 1) {
        return;
    }
    s8 touched = (s8)wrestler_probe_contact(g_cur_wrestler, nullptr, -1);
    if (touched != -1) {
        if ((u32)touched >= 4) WM_UNDECOMPILED("leapfrog: contact slot out of range");  // the original does not check
        if (!(g_wrestlers[touched].flags40 & flags40::Down))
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
// - a timer at +0x16 against slide_frames, turning toward turn_step;
// - move_event 6656 at step 2.
// No Mercy: state_A0_running_grapple_attacker (0x80129F04). Not the same code:
// - no rear / front style choice or move damage patch;
// - the body is a shared function (0x80138280) with events 6656 (No Mercy 0x480).
void state_A5_running_grapple_defender() {
    state_A5_running_grapple_defender_body(A_CUR_SLOT);
}

// N64 0x8011F5D4: what a running wrestler runs into (only wrestlers here). 1 when it took over.
// No Mercy: run_collide (0x801112F0).
// - No objects / ladders (the contact is always used as a wrestler slot); no +0x68 store of the contact.
// - +0x41C is set to -1 when nothing is touched.
// - No strike_flags clears.
// - The whipped run only has the corner-slump case (no draped-on-ropes, no ladder).
// - The apron collision tests flags40 0x41 at once (No Mercy flags80 Busy, location AtCornerPost).
// Cases, in order:
// - Nothing touched: +0x41C = -1, 0.
// - flags8a 0x02 (from behind) cleared on both, set from relative_position (No Mercy relative_position) bits 2 / 8.
// - Another runner (flags40 0x800): from the apron (flags40 0x10) both knocked down (0x30) with hit_flags
//   0x20400, each the other's pair; else both drop weapons and bounce (0x05).
// - A blocker (state 0x4F / 0x50) not from behind: the runner drops its weapon and bounces (0x05), the blocker
//   0x50 at step 2.
// - Whipped (flags86 0x20) into a corner slump (0x18): runner bounces, the slumped one knocked down, hit 4.
// - run_target_downed 1: weapon dropped, the dodge (0xA3); other nonzero: 0.
// - Ignored: the pair after a hop (flags86 0x80) in 0x1D; anyone in 0x1D with state_counter 0x01.
// - Not on the apron: the run goes on (0x03 step 3). From the apron into one without flags40 0x41: both knocked
//   down; else mode != 0: the run goes on; otherwise flags_f0 0x02, step_vec x / z zeroed, 0.
s32 run_collide(Wrestler *w, s32 mode, u16 buttons) {
    s8 contact = (s8)wrestler_probe_contact(w, nullptr, -1);
    if (contact == -1) {
        w->runner_slot = -1;  // No Mercy runner_slot
        return 0;
    }
    w->flags8a &= (u16)~flags8a::FromBehind;
    if ((u32)contact >= 4) WM_UNDECOMPILED("run_collide: contact slot out of range");  // the original does not check
    Wrestler *o = &g_wrestlers[contact];
    o->flags8a &= (u16)~flags8a::FromBehind;
    u16 relative = relative_position(w, o);  // No Mercy relative_position
    if (relative & 0x2)
        w->flags8a |= flags8a::FromBehind;  // from behind
    if (relative & 0x8)
        o->flags8a |= flags8a::FromBehind;
    if (o->flags40 & flags40::Running) {
        // Two runners.
        if (w->flags40 & flags40::OnApron) {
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
        wrestler_set_state(w, state::HitByRunner);  // (No Mercy wrestler_set_state)
        wrestler_set_state(o, state::HitByRunner);
        return 1;
    }
    if ((u32)((u16)o->state - state::Blocking) < 2 && !(o->flags8a & flags8a::FromBehind)) {
        // Into a blocker (0x4F / 0x50) facing it.
        weapon_release(w);
        wrestler_set_state(w, state::HitByRunner);
        wrestler_set_state(o, state::BlockHit);
        o->state_step = 2;
        return 1;
    }
    if ((w->flags86 & flags86::Whipped) && o->state == state::SlumpedInCorner) {
        // Whipped into one slumped in the corner (0x18).
        wrestler_set_state(w, state::HitByRunner);
        wrestler_set_state_free(o, state::KnockedDown);
        o->hit_flags = hit_flags::CornerKnockdown;
        return 1;
    }
    s16 target_downed = (s16)run_target_downed(w, o, buttons);
    if (target_downed != 0) {
        if (target_downed != 1)
            return 0;
        weapon_release(w);
        wrestler_set_state_now(w, state::RunningLeapOverDownedOpponent);  // run dodge 0xA3 (No Mercy wrestler_set_state_now)
        return 1;
    }
    if ((w->flags86 & flags86::AfterHop) && contact == w->pair_other && g_wrestlers[contact].state == state::DuckingRunner)
        return 0;
    if (o->state == state::DuckingRunner && (o->state_counter & 0x1))
        return 0;
    if (!(w->flags40 & flags40::OnApron)) {
        wrestler_set_state_now(w, state::Running);
        w->state_step = 3;
        return 1;
    }
    if (!(o->flags40 & (flags40::AtCornerPost | flags40::Busy))) {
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
    w->flags_f0 |= 0x2;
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

}  // namespace wm2000
