// wm_ladder.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_ladder.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800F4C90: handler of state 0xB1 (cage hang hit): passes the context block (0x801588F0) to its worker
// (0x800F8B58, named state_B1_cage_hang_hit_body in the symbols).
// No Mercy: state_CA_cage_hang_hit (0x800EFB70). The body is not here: it is the worker 0x800F8B58.
void state_B1_cage_hang_hit() {
    state_B1_cage_hang_hit_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F8B58: hanging on the cage and being hit (worker of state 0xB1; takes the context block): 6537, its
// events, 6538, then hanging (6540) back in state 0xAC (cage hang) at step 1 with a mash count and an escape time.
// No Mercy: state_CA_cage_hang_hit (0x800EFB70). The escape time is escape_time kind 8 (No Mercy escape_time 10);
// otherwise only the animation and state numbers differ.
// - Step 0: 6537 (mode 14). Step 1: the move's events (move_event 0), which move it on.
// - Step 2: 6538 (mode 9). Step 3: at the animation's end mash_count, the escape time, 6540 (mode 9), state 0xAC
//   and step 1.
void state_B1_cage_hang_hit_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 6537, 14);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 1:
        move_event(ctx, 0);
        return;
    case 2:
        wrestler_set_anim(w, 6538, 9);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 3:
        if (w->anim_frames_left > 0)
            return;
        mash_count(w, 0, 0);
        g_cur_wrestler->escape = escape_time(g_cur_wrestler, nullptr, 8);  // the escape time (No Mercy escape_time)
        wrestler_set_anim(g_cur_wrestler, 6540, 9);
        wrestler_set_state_now(g_cur_wrestler, state::CageHang);  // 0xAC cage_hang (No Mercy wrestler_set_state_now)
        g_cur_wrestler->state_step = 1;
        return;
    default:
        return;
    }
}

// N64 0x800F9138: the worker of state 0xB6 (state_B6_cage_whip_attacker passes the context block 0x801588F0): a whip
// by the back of the head into the cage.
// No Mercy: state_C2_cage_whip (0x800EED7C).
// - Takes the context block's address (No Mercy's handler itself).
// - The side angle is read only at step 0; step 1 sets step_vec by a switch on dir (x / z = +-9.0, the other
//   cleared) instead of vec_from_angle.
// - Animations 6505 / 6507 / 6509 / 6511; events 0 / 603 (No Mercy 0 / 612).
// In short: 6505 turning both round, then the drag along the side the wrestler faces at 9 a frame (6507); past 149
// along that side it ends: 6509, or 6511 (stopped, hit and knocked down) with the other's flags_f0 0x04.
// - Step 0: 6505 (mode 2); turn_step = the turn from facing to the side angle + 2048, over the animation's
//   frames - 1.
// - Step 1: both turn by turn_step, w is put 73.5 in front of the other; at the last frame the drag vector
//   (9.0 toward the side) and 6507.
// - Step 2: the drag; past 149 along the side state_flags 0x01, and 6509, or 6511 and state_flags 0x02 (one
//   step further) when the other has flags_f0 0x04.
// - Steps 0-2 end with the pair bounds (steps 1 / 2); steps 3 / 4 follow the other from frames 14 / 45 and
//   run the move events.
void state_B6_cage_whip_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 6505, 2);
        // the side's angle (the table is in RDRAM; dir is not checked) turned round
        s32 goal = angle_add(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), 2048);  // angle_add
        s32 turn = angle_diff(goal, w->facing);                                      // angle_diff
        s32 frames = (s32)w->anim_player[4] - 1;  // the anim player's frame count (No Mercy anim_player[4]) - 1
        // ? div: the original traps (break) on a zero divisor and on INT_MIN / -1
        w->turn_step = WM_DIV(turn, frames);
        w->state_step++;
        return;
    }
    case 1: {
        w->facing = angle_add(w->facing, w->turn_step);  // angle_add
        o->facing = angle_add(o->facing, w->turn_step);
        Vec3 offset;
        offset.x = 0.0f;
        offset.y = 0.0f;  // ? not written by the original (stack garbage); point_at_offset reads x / z only
        offset.z = 73.5f;
        point_at_offset(&o->pos, &offset, o->facing, &w->pos);
        if (w->anim_frames_left == 1) {
            w->step_vec.x = 0.0f;
            w->step_vec.z = 0.0f;
            switch (w->dir) {
            case 0:
                w->step_vec.z = 9.0f;
                break;
            case 1:
                w->step_vec.x = 9.0f;
                break;
            case 2:
                w->step_vec.z = -9.0f;
                break;
            case 3:
                w->step_vec.x = -9.0f;
                break;
            default:
                break;
            }
            wrestler_set_anim(w, 6507, 0);
            w->state_step++;
        }
        break;
    }
    case 2: {
        wrestler_translate_xz(w, &w->step_vec);  // translate (No Mercy wrestler_translate)
        // ? for dir outside 0-3 the original leaves f20 as the caller left it (never set here)
        f32 along = 0.0f;
        switch (w->dir) {
        case 0:
        case 2:
            along = absf(w->point_120.z);
            break;
        case 1:
        case 3:
            along = absf(w->point_120.x);
            break;
        default:
            break;
        }
        if (149.0 < (f64)along) {
            w->state_flags |= 0x1;  // the whip ended (the defender reads it)
            s32 anim = 6509;
            if (o->flags_f0 & flags_f0::LockupReversal) {
                w->state_flags |= 0x2;  // stopped and knocked down
                anim = 6511;
                w->state_step++;
            }
            wrestler_set_anim(w, anim, 6);
            w->state_step++;
        }
        break;
    }
    case 3:
        if (w->anim_frame >= 14)
            pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    case 4:
        if (w->anim_frame >= 45)
            pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 603);
        return;
    default:
        return;
    }
    keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
}

// N64 0x800F94DC: the worker of state 0xB7 (state_B7_cage_whip_defender passes the context block): the
// defender of the cage whip: failing to grab (6506), carried along (6508), then the attacker's animation + 1
// and the bounds from frames 14 (with events) or 45.
// No Mercy: state_C3_cage_whip_defender (0x800EF0AC). Takes the context block's address; animations 6506 /
// 6508; events 602 / 0 (No Mercy 611 / 0). No other difference found.
// - Step 0: 6506 (mode 2).
// - Step 1: at its last frame 6508; the pair bounds.
// - Step 2: moved by the attacker's step_vec; when the attacker sets state_flags 0x01, its animation + 1
//   (mode 2), one step on, two with its state_flags 0x02; the pair bounds.
// - Steps 3 / 4: follow the attacker from frames 14 / 45, the move events.
void state_B7_cage_whip_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 6506, 2);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left == 1) {
            wrestler_set_anim(w, 6508, 0);
            w->state_step++;
        }
        keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        return;
    case 2:
        wrestler_translate_xz(w, &o->step_vec);  // translate by the attacker's drag (No Mercy wrestler_translate)
        if (o->state_flags & 0x1) {
            wrestler_set_anim(w, (s16)(o->anim_id + 1), 2);
            w->state_step++;
            if (o->state_flags & 0x2)
                w->state_step++;
        }
        keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        return;
    case 3:
        if (w->anim_frame >= 14)
            pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 602);
        return;
    case 4:
        if (w->anim_frame >= 45)
            pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800F4BD0: state 0xAB, into the cage wall: the handler only passes the context block (0x801588F0) to its
// worker (0x800F842C, still state_AB_cage_climb_start_body).
// No Mercy: state_C1_hit_cage_wall (0x800EB334). The body is not here: it is the worker 0x800F842C.
void state_AB_cage_climb_start() {
    state_AB_cage_climb_start_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4D70: state 0xB8, running at an opponent on the cage wall: the handler only passes the context block
// (0x801588F0) to its worker (0x800F9690, still state_B8_run_at_cage_climber_body).
// No Mercy: state_CB_run_at_cage_climber (0x800EFC6C). The body is not here: it is the worker 0x800F9690.
void state_B8_run_at_cage_climber() {
    state_B8_run_at_cage_climber_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

}  // namespace wm2000
