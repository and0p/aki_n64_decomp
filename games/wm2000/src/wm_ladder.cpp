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
// In short: 6505 turning both until side dir is behind w, then the drag toward that side at 9 a frame (6507); past 149
// along that side it ends: 6509, or 6511 (stopped, hit and knocked down) with the other's reversal_flags 0x04.
// - Step 0: 6505 (mode 2); turn_step = the turn from facing to the side angle + 2048, over the animation's
//   frames - 1.
// - Step 1: both turn by turn_step, w is put 73.5 in front of the other; at the last frame the drag vector
//   (9.0 toward the side) and 6507.
// - Step 2: the drag; past 149 along the side state_flags 0x01, and 6509, or 6511 and state_flags 0x02 (one
//   step further) when the other has reversal_flags 0x04.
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
            if (o->reversal_flags & reversal_flags::LockupReversal) {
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

// N64 0x800F4BD0: state 0xAB, shaking the cage wall: the handler only passes the context block (0x801588F0) to its
// worker (0x800F842C).
// No Mercy: state_C8_cage_shake (0x800EF950), which holds the body itself.
void state_AB_cage_shake() {
    state_AB_cage_shake_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4D70: state 0xB8, running at an opponent on the cage wall: the handler only passes the context block
// (0x801588F0) to its worker (0x800F9690, state_B8_run_at_cage_climber_body).
// No Mercy: state_CB_run_at_cage_climber (0x800EFC6C). The body is not here: it is the worker 0x800F9690.
void state_B8_run_at_cage_climber() {
    state_B8_run_at_cage_climber_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4D30: state 0xB6, the whip into the cage: the handler only passes the context block
// (0x801588F0) to its worker, state_B6_cage_whip_attacker_body (0x800F9138).
void state_B6_cage_whip_attacker() {
    state_B6_cage_whip_attacker_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4D50: state 0xB7, whipped into the cage: the handler only passes the context block (0x801588F0)
// to its worker, state_B7_cage_whip_defender_body (0x800F94DC).
void state_B7_cage_whip_defender() {
    state_B7_cage_whip_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F842C: body of state 0xAB: w alone shakes the cage wall at a climber by mashing (state_step 0-4).
// - 0: pair_scripted_place, anim 6534 (mode 2), aux_timer = (140 - spirit) / 8, slide_frames 0, then on to 1.
// - 1: pair_slide_step; when it reports done, step 2.
// - 2: on the last animation frame, anim 6535 (mode 1), step 3.
// - 3: slide 4.0 and keep in bounds; on the last animation frame with scratch_flags bit 0 clear, anim 6536
//   (mode 3) and step 4; with it set, clear it. Then each press of 0xC031 sets scratch_flags bit 0, counts
//   slide_frames; every second press, with the opponent in place_action_flags 0x80 at w's dir zone, +1 spirit to w and
//   -1 to the opponent; once slide_frames passes aux_timer, cage_flags 0x01 and slide_frames 0.
// - 4: slide 4.0, keep in bounds, move_event(ctx, 0).
// No Mercy: state_C8_cage_shake (0x800EF950).
void state_AB_cage_shake_body(u32 ctx) {
    Wrestler *w;
    switch ((u32)(s32)g_cur_wrestler->state_step) {  // sltiu: unsigned < 5
    case 0:
        pair_scripted_place(g_cur_wrestler, nullptr, 0);
        wrestler_set_anim(g_cur_wrestler, 6534, 2);
        w = g_cur_wrestler;
        w->aux_timer = (s16)((140 - (s32)w->spirit) / 8);  // signed division (bltzl +7, sra 3)
        g_cur_wrestler->slide_frames = 0;
        g_cur_wrestler->state_step++;
        // fall through
    case 1:
        if ((s8)pair_slide_step(g_cur_wrestler, nullptr) == 0)  // tests the low byte
            return;
        g_cur_wrestler->state_step++;
        return;
    case 2:
        w = g_cur_wrestler;
        if (w->anim_frames_left != 1)
            return;
        wrestler_set_anim(w, 6535, 1);
        g_cur_wrestler->state_step++;
        return;
    case 3:
        wrestler_slide(g_cur_wrestler, 4.0f);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left == 1) {
            u16 counter = w->scratch_flags;
            if (!(counter & 0x1)) {
                wrestler_set_anim(w, 6536, 3);
                g_cur_wrestler->state_step++;
                return;
            }
            w->scratch_flags = counter & 0xFFFE;
        }
        if (!(g_cur_pressed & (btn::A | btn::B | btn::L | btn::R | btn::CRight)))  // ctx +0x1E
            return;
        g_cur_wrestler->scratch_flags |= 0x1;
        g_cur_wrestler->slide_frames++;
        w = g_cur_wrestler;
        if (!(w->slide_frames & 0x1)) {
            Wrestler *o = g_cur_opponent;
            if ((o->place_action_flags & place_action_flags::CageWall) && o->ring_zone == w->dir) {
                wrestler_add_spirit(w, 1);
                wrestler_add_spirit(g_cur_opponent, -1);
                w = g_cur_wrestler;
            }
        }
        if (w->aux_timer < w->slide_frames) {  // lh: aux_timer read signed
            w->cage_flags |= cage_flags::ShakingClimber;
            g_cur_wrestler->slide_frames = 0;
        }
        return;
    case 4:
        wrestler_slide(g_cur_wrestler, 4.0f);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800F9690: body of state 0xB8: runs at the cage wall; touching it in the window shakes the climber (steps 0-1).
// - 0: anim 6533 (mode 3); dir = the ring side side_point finds ahead of point_120 by facing; step 1.
// - 1: slide 2.0.
//   - Up to the frame in +0x431: keep in bounds (4.0, joints 2); a wall met, scratch_flags bit 0 clear, and the
//     frame at least +0x430: past +0x431 releases, else with a wall bit of the side's d-pad bits (0x8014E630
//     by dir) cage_flags 0x01 and scratch_flags 0x01.
//   - Past +0x431: cage_flags 0x01 cleared and keep in bounds (4.0, 0xFFFFE).
//   - Then move_event(ctx, 0).
// No Mercy: state_CB_run_at_cage_climber (0x800EFC6C).
void state_B8_run_at_cage_climber_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 6533, 3);
        w = g_cur_wrestler;
        s32 side = side_point(&w->point_120, w->facing, nullptr);  // a2 = 0: no point out
        g_cur_wrestler->dir = (s16)side;
        g_cur_wrestler->state_step++;
        break;
    }
    case 1: {
        wrestler_slide(w, 2.0f);
        w = g_cur_wrestler;
        // +0x430 / +0x431: u8 frame numbers (the wall-touch window's first and last frames)
        s32 release = (s32)w->anim_player[9] < w->anim_frame;
        if (!release) {
            u32 walls = keep_in_bounds_self(w, 4.0f, 0, 2);
            if (walls != 0) {
                w = g_cur_wrestler;
                if (!(w->scratch_flags & 0x1)) {
                    s16 frame = w->anim_frame;
                    if (!(frame < (s32)w->anim_player[8])) {
                        if ((s32)w->anim_player[9] < frame) {
                            release = 1;
                        } else if (walls & mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir)) {
                            // 0x8014E630: the side d-pad bits by ring zone (u16)
                            w->cage_flags |= cage_flags::ShakingClimber;
                            g_cur_wrestler->scratch_flags |= 0x1;
                        }
                    }
                }
            }
            if (!release) {
                w = g_cur_wrestler;
                release = (s32)w->anim_player[9] < w->anim_frame;
            }
        }
        if (release) {
            w = g_cur_wrestler;
            w->cage_flags &= (u16)~cage_flags::ShakingClimber;
            keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        }
        move_event(ctx, 0);
        break;
    }
    }
}

// N64 0x80110ABC: AI modes 25 and 26, back into the ring from outside: step 0 (standing) clears the timer,
// may turn 26 into 25 (tag match type 0x200 without rule 0x40, no role_flags 0x08, wrestler_may_act false),
// then holds R when armed (weapon_flags 0x01) unless trait +38 is 3, else goes to step 1; step 1 holds the
// d-pad toward the ring centre (every 32 frames from its position's angle, turned round), with C-up pressed
// (25) or C-down held (26), until state 0x7A / 0x9F (step 2). Mode 0 on end_flags 0x01 or an unexpected
// state.
// - Step 0: block (0x4F): wait; not standing: mode 0. Standing: timer 0; end_flags 0x01: mode 0; the 26 to
//   25 switch (no return); armed with trait +38 not 3: held R; else step 1.
// - Step 1:
//   - the direction every 32 frames into pending; 25: pressed C-up, held pending; 26: held pending | C-down;
//   - running (3): nothing; standing (1): in the tag match, not legal, on the apron, mode 0;
//     0x7A / 0x9F: step 2; else mode 0;
//   - then end_flags 0x01: mode 0.
// - Step 2: mode 0 (the test is always true).
// No Mercy: ai_mode_33_apron (0x80102C4C).
void ai_mode_25_apron() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    if (step == 0) {
        Wrestler *self = g_ai_self;
        s16 own_state = self->state;
        if (own_state == state::Blocking)  // 0x4F block: wait
            return;
        if (own_state != state::Standing) {  // not standing
            set_mode(ai_mode::Think);  // think
            return;
        }
        block->mode_timer = 0;
        if (self->end_flags & end_flags::Out) {
            set_mode(ai_mode::Think);  // think
            return;
        }
        if (block->mode == ai_mode::HeadForRingAlternate && (g_match_type & match_type::Tag) &&
            !(g_match_rules & match_rules::NoTag) && !(self->role_flags & role_flags::Legal) &&
            !(u8)wrestler_may_act(self))
            set_mode(ai_mode::HeadForRing);  // and go on
        if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) != 3) {
            g_ai_cur_block->held = btn::R;  // 16
            return;
        }
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        block->mode_timer = (u16)(block->mode_timer - 1);
        if ((s16)block->mode_timer <= 0) {
            // The d-pad toward the ring centre: the angle of its position, turned round, as a direction.
            s32 angle = vec_xz_angle(g_ai_self->pos.x, g_ai_self->pos.z);
            s32 dir = angle_dir8_back(angle);
            block = g_ai_cur_block;
            block->pending = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);  // the d-pad by dir8
            block->mode_timer = 32;
        }
        block = g_ai_cur_block;
        if (block->mode == ai_mode::HeadForRing) {
            u16 pending = block->pending;
            block->pressed = btn::CUp;  // 8
            block->held = pending;
            block = g_ai_cur_block;
        }
        if (block->mode == ai_mode::HeadForRingAlternate)
            block->held = (u16)(block->pending | btn::CDown);
        Wrestler *self = g_ai_self;
        s16 own_state = self->state;
        if (own_state == state::Running) {
            // run: go on
        } else if (own_state == state::Standing) {  // stand
            if ((g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) &&
                !(self->role_flags & role_flags::Legal) && (self->place_action_flags & place_action_flags::OnApron))
                set_mode(ai_mode::Think);  // think
        } else if (own_state == state::ClimbOnto || own_state == state::ThroughRopesIntoRing) {  // 0x7A climb onto, 0x9F
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        } else {
            set_mode(ai_mode::Think);  // think
        }
        if (g_ai_self->end_flags & end_flags::Out)
            set_mode(ai_mode::Think);  // think
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        // ? the original tests (state != 0x7A) | (state != 0x9F), true for every state: mode 0 every time
        if ((own_state != state::ClimbOnto) | (own_state != state::ThroughRopesIntoRing))
            set_mode(ai_mode::Think);  // think
    }
}

// N64 0x800F4C50: state 0xAF: the handler only passes the context block (0x801588F0) to its worker
// (0x800F8A4C, state_AF_cage_yank_defender_body; animation 6529, next to the cage
// yank's 6528, likely the side being yanked).
// No Mercy: state_CE_cage_yanked (0x800EFE90).
void state_AF_cage_yank_defender() {
    state_AF_cage_yank_defender_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4CD0: state 0xB3: the handler only passes the context block (0x801588F0) to its worker
// (0x800F8C58, state_B3_cage_wall_turn_to_opponent_body; animations 6524 / 6525, then 6482).
void state_B3_cage_wall_turn_to_opponent() {
    state_B3_cage_wall_turn_to_opponent_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4CF0: state 0xB4: the handler only passes the context block (0x801588F0) to its worker
// (0x800F8D00, state_B4_cage_escape_body; animations 6489 / 6493, marks the opponent).
// No Mercy: state_C5_cage_escape (0x800EF4E0).
void state_B4_cage_escape() {
    state_B4_cage_escape_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F8A4C: a move that lifts the wrestler to height 308 over aux_timer frames (state_step 0-1).
// - 0: anim 6529 (mode 14), aux_timer 12, step 1.
// - 1: while aux_timer > 0, pos.y moves 1/aux_timer of the way to 308 (f64) and aux_timer counts down; past
//   the frame in +0x439, place_action_flags 0xB8 cleared and 0x08 set and keep in bounds; then move_event(ctx, 599).
// No Mercy: state_CE_cage_yanked (0x800EFE90).
void state_AF_cage_yank_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 6529, 14);
        g_cur_wrestler->aux_timer = 12;
        g_cur_wrestler->state_step++;
        break;
    case 1: {
        s16 frames_left = w->aux_timer;  // lh: read signed
        if (frames_left > 0) {
            f64 y = (f64)w->pos.y;
            w->pos.y = (f32)(y + (308.0 - y) / (f64)(s32)frames_left);
            g_cur_wrestler->aux_timer--;
        }
        w = g_cur_wrestler;
        // +0x439: a u8 frame number (the frame the wrestler is back in the ring)
        if ((s32)w->anim_player[17] < w->anim_frame) {
            w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
            g_cur_wrestler->place_action_flags |= place_action_flags::InRing;
            keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        }
        move_event(ctx, 599);
        break;
    }
    }
}

// N64 0x800F8C58: turn to one side (state_step 0-1): anim 6524 or 6525 (mode 14) by the sign of the angle
// from the wrestler's ring-zone side angle to the opponent; on the last animation frame anim 6482 (mode 14)
// and state 1.
void state_B3_cage_wall_turn_to_opponent_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        // ctx +0x38: the angle to the opponent; angle_diff: angle_diff
        s32 diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->ring_zone), mem_s32(ctx + 0x38));
        s32 anim = ((diff >> 31) & 0x197D) | 0x197C;  // 6525 when diff < 0, else 6524
        wrestler_set_anim(g_cur_wrestler, anim, 14);
        g_cur_wrestler->state_step++;
        break;
    }
    case 1:
        if (w->anim_frames_left != 1)
            break;
        wrestler_set_anim(w, 6482, 14);
        wrestler_set_state_now(g_cur_wrestler, state::Standing);
        break;
    }
}

// N64 0x800F8D00: body of state 0xB4: over the top of the cage and down the outside, the escape (state_step 0-3).
// - 0: anim 6489 (mode 9), step 1.
// - 1: on the last animation frame: the opponent's end_flags 0x100 and pair_other = this slot; facing the
//   ring (the inward angle of ring_zone, 0x8014E600), step_vec (0, -2.61, 0), anim 6493 (mode 9), step 2.
// - 2: on the last animation frame wrestler_restart_anim(6493, 8); otherwise translate by step_vec and, below
//   height 218, anim 6484 (mode 14), step 3.
// - 3: when the animation is over: anim_end_apply, place_action_flags 0xB8 cleared and 0x20 set (on the floor),
//   pos.y 0, state 51.
// No Mercy: state_C5_cage_escape (0x800EF4E0).
void state_B4_cage_escape_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 6489, 9);
        g_cur_wrestler->state_step++;
        break;
    case 1:
        if (w->anim_frames_left != 1)
            break;
        g_cur_opponent->end_flags |= end_flags::CageEscaped;
        g_cur_opponent->pair_other = (s8)(u8)g_cur_slot;  // lbu ctx +0x00, sb
        w = g_cur_wrestler;
        // 0x8014E600: s32 per side (No Mercy's A_SIDE_IN_ANGLES)
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone);
        g_cur_wrestler->step_vec.x = 0.0f;
        g_cur_wrestler->step_vec.z = 0.0f;
        g_cur_wrestler->step_vec.y = -2.61f;  // 0xC0270A3D
        wrestler_set_anim(g_cur_wrestler, 6493, 9);
        g_cur_wrestler->state_step++;
        break;
    case 2:
        if (w->anim_frames_left == 1) {
            wrestler_restart_anim(w, 6493, 8);
            break;
        }
        wrestler_translate(w, &w->step_vec);  // translate (No Mercy wrestler_translate)
        w = g_cur_wrestler;
        if (!((f64)w->pos.y < 218.0))
            break;
        wrestler_set_anim(w, 6484, 14);
        g_cur_wrestler->state_step++;
        break;
    case 3:
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        g_cur_wrestler->place_action_flags &= (u16)~place_action_flags::AnyPlace;
        g_cur_wrestler->place_action_flags |= place_action_flags::OnFloor;
        g_cur_wrestler->pos.y = 0.0f;  // sw zero
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        break;
    }
}

// N64 0x800F9BA8: a point of w on the cage walls laid flat: joint `kind` of w (the 16-byte joint records at +0x9C)
// turned by the side angle of w's own ring zone (A_SIDE_ANGLES), written to the RDRAM Vec3 at `out`.
// - Then out.z takes the joint's +4 word.
// - out.x is moved by the s8 table 0x8014D210[zone][w->ring_zone]: 2 pushes it 1120 toward the middle
//   (x < 0: +1120, else -1120), any other value adds value x 560.
void cage_wall_unfold_point(Wrestler *w, s16 zone, s16 kind, u32 out) {
    s32 side_angle = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->ring_zone);
    s32 angle = angle_diff(0, side_angle);
    const Vec3 *joint = (const Vec3 *)((u8 *)w + 0x9C + 16 * (s32)kind);  // x at +0, z at +8 of the record
    // out lives in RDRAM: copy it through a host Vec3 for point_at_offset (which writes x and z only).
    Vec3 point = {mem_f32(out), mem_f32(out + 4), mem_f32(out + 8)};
    point_at_offset(nullptr, joint, angle, &point);
    mem_wf32(out, point.x);
    mem_wf32(out + 8, point.z);
    // ? the joint record's +4 word (y) is stored over out.z (swc1 +8), replacing the turned z just written.
    mem_wf32(out + 8, wf<f32>(w, 0xA0 + 16 * (s32)kind));
    s8 push = mem_s8(0x8014D210 + 4u * (u32)(s32)zone + (u32)(s32)w->ring_zone);
    f64 new_x;
    if (push == 2) {
        f64 x = (f64)mem_f32(out);
        if (x < 0.0)
            new_x = 1120.0 + x;
        else
            new_x = x - 1120.0;
    } else {
        new_x = (f64)mem_f32(out) + (f64)(s32)push * 560.0;
    }
    mem_wf32(out, (f32)new_x);
}

// N64 0x801415E8: the spot inside the ring for dropping off the cage wall on side `dir` (pair_scripted_place).
// - First 170 out along the side: dir 0: z = 170; 1: x = 170; 2: z = -170; 3: x = -170 (other values: nothing).
// - When the other is on the cage wall (place_action_flags::CageWall, 0x80) on the same side, below y 400 and within 20
//   along the side: moved 20 past it (away from it).
// - Then pulled back 40 towards the middle when that puts it more than 185 along the side.
// - Along the side is z for an odd dir, x for an even one.
void cage_drop_down_target(Wrestler *w, Wrestler *other, Vec3 *target) {
    switch (w->dir) {
    case ring_side::Far: target->z = 170.0f; break;
    case ring_side::Right: target->x = 170.0f; break;
    case ring_side::Near: target->z = -170.0f; break;
    case ring_side::Left: target->x = -170.0f; break;
    default: break;
    }
    if (!(other->place_action_flags & place_action_flags::CageWall))
        return;
    s16 dir = w->dir;
    if (other->ring_zone != dir)
        return;
    if (!((f64)other->point_120.y < 400.0))
        return;
    f32 along;
    if (dir & 1)
        along = other->point_120.z - w->point_120.z;
    else
        along = other->point_120.x - w->point_120.x;
    if (!((f64)absf(along) < 20.0))
        return;
    f64 gap = (f64)along;
    if (w->dir & 1) {  // lhu
        if (gap < 0.0)
            target->z = (f32)((f64)target->z + (gap + 20.0));
        else
            target->z = (f32)((f64)target->z - (20.0 - gap));
    } else {
        if (gap < 0.0)
            target->x = (f32)((f64)target->x + (gap + 20.0));
        else
            target->x = (f32)((f64)target->x - (20.0 - gap));
    }
    if (w->dir & 1) {  // lhu
        if (185.0 < (f64)absf(target->z)) {
            f64 z = (f64)target->z;
            target->z = (z < 0.0) ? (f32)(z + 40.0) : (f32)(z - 40.0);
        }
    } else {
        if (185.0 < (f64)absf(target->x)) {
            f64 x = (f64)target->x;
            target->x = (x < 0.0) ? (f32)(x + 40.0) : (f32)(x - 40.0);
        }
    }
}
}  // namespace wm2000
