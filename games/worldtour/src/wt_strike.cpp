// wt_strike.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_strike.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x8009FEEC: how two wrestlers face each other, as bits: 1 when a faces b (a's facing within a quarter
// turn of the angle from a to b, inclusive), else 2; 4 when b faces a (b's facing within a quarter
// turn of the angle from a to b turned half round, i.e. b faces a), else 8. The angle is between the two
// pelvis points (point_120).
// Revenge: relative_facing (0x800C4610). Not the same function: Revenge's clears and sets the defender's from-behind
// bits (flags_lo / hit_flags) from the attacker's facing (reversed for some moves) half way toward the defender; this
// one only measures and returns the bits (no flags written, no move test), with both tests inclusive of 1024 (Revenge:
// < 1024).
// - vec_xz_dist_angle from a's point_120 to b's into a stack record {dx, dist, dz, angle}.
// - |angle_diff(a->facing, angle)| <= 1024: bit 1, else bit 2.
// - |angle_diff(b->facing, angle + 2048)| <= 1024: bit 4, else bit 8.
// Revenge: relative_position (0x800D3CCC).
u16 relative_facing(Wrestler *a, Wrestler *b) {
    u16 bits = 0;
    struct {
        f32 dx;
        f32 dist;
        f32 dz;
        s32 angle;
    } toward;  // vec_xz_dist_angle's out record (sp+40; the angle at +0x0C)
    vec_xz_dist_angle(&a->point_120, &b->point_120, &toward);
    s32 diff = abs_i(angle_diff(a->facing, toward.angle));
    if (diff < 1025)
        bits |= 1;  // a faces b
    else
        bits |= 2;  // a faces away
    s32 back_angle = angle_add(toward.angle, 2048);
    diff = abs_i(angle_diff(b->facing, back_angle));
    if (diff < 1025)
        bits |= 4;  // b faces a
    else
        bits |= 8;  // b faces away from a (a is behind b)
    return bits;
}

// N64 0x800AB148: states 0x1A / 0x1B / 0x1C, a strike from the apron: a wrapper that calls the body
// (state_1A_apron_strike_into_ring_body, 0x800CCB44) and returns.
// Revenge: state_1B_apron_strike_into_ring (0x800A1550). No difference found (Revenge's states 0x1B-0x1D).
void state_1A_apron_strike_into_ring() {
    state_1A_apron_strike_into_ring_body();
}

// N64 0x800AB170: state 0x1D, the strike started with B (or with A by a wrestler who does not grapple): a wrapper
// that calls the body (state_1D_strike_body, 0x800CCE78) and returns.
// Revenge: state_1E_strike (0x800A156C). No difference found (Revenge's state 0x1E).
void state_1D_strike() {
    state_1D_strike_body();
}

// N64 0x800ACBD8: state 0x2A, recovering from a bent-over pose (pose class 2): animation 3093, then 3094,
// then the last frame applied and the settle state 0x27.
// Revenge: state_2E_off_balance (0x800A297C). What differs:
// - The push-apart is wrestler_push_apart(w, 0, -1, 2) where Revenge slides (wrestler_slide 4.0).
// - No timed press; animations 3093 / 3094 (not 3937 / 3938).
// - The end is anim_end_apply (Revenge's anim_end_apply) and state 0x27.
// - Every frame: wrestler_push_apart (0, -1, 2), the bounds (2.0, mask 0, joints 0xFFFFE).
// - Step 0: 3093 (mode 1).
// - Step 1: at the animation's end 3094 (mode 1).
// - Step 2: at the animation's end the last frame and the settle state 0x27.
void state_2A_off_balance() {
    wrestler_push_apart(g_cur_wrestler, 0, -1, 2);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    switch (g_cur_wrestler->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, 3093, 1);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        break;
    case 1:
        if (g_cur_wrestler->anim_frames_left <= 0) {
            wrestler_set_anim(g_cur_wrestler, 3094, 1);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        break;
    case 2:
        if (g_cur_wrestler->anim_frames_left <= 0) {
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27 recover
        }
        break;
    default:
        break;
    }
}

// N64 0x800ACD3C: state 0x2B, flipping a downed opponent over (the attacker's side; input_cup_opponent
// starts it): a wrapper that calls the body (state_2B_flip_downed_opponent_attacker_body, 0x800DAF50) and
// returns.
// Revenge: state_30_flip_downed_opponent_attacker (0x800A2CA8), which also only calls its body (0x800C8188). No
// difference found (Revenge's state 0x30).
void state_2B_flip_downed_opponent_attacker() {
    state_2B_flip_downed_opponent_attacker_body();
}

// N64 0x800ACF6C: state 0x39, blocking with R: the block pose, then turned toward the opponent each frame
// with flags_hi 0x400 set; count_timer counts the frames since the block began (cap 100). Once 5 frames are
// in and R is released, the release pose and count_timer 100; 6 frames later standing.
// Revenge: state_40_blocking (0x800A2E68). What differs:
// - wrestler_push_apart(w, 0, -1, 2) where Revenge slides; the step is read as u16 (switch on 0-4).
// - The release test is only R (no match_play_stopped / match_is_decided).
// - The pose animations are anim_pick (kind 2 with dist 0.0, kind 1 with A_OPP_DISTANCE); the caught dive is
//   2966; the hit at step 4 is wrestler_set_generic_move(w, 2) and apply_damage(w, w, w), then
//   anim_end_apply and 0x27.
// - The flag is flags_hi 0x400 (Revenge's HeadLook was 0x1000 there); on arrival the turn sets flags_lo
//   0x10000000 (u64 0x10000000).
// - Every frame: wrestler_push_apart (0, -1, 2), bounds (1.0, mask 0, joints 2).
// - Step 0: the block pose (base anim kind 2, mode 3), count_timer 0.
// - Step 1: flags_hi 0x400, turned toward the opponent (341), count_timer + 1; from 5 on it is capped at
//   100, and without R the release pose (kind 1, mode 3), count_timer 100, next step.
// - Step 2: flags_hi 0x400, turned, count_timer + 1; at 106 standing (state 1).
// - Step 3: 2966 (mode 3).
// - Step 4: at the animation's end the damage, the last frame and 0x27.
void state_39_blocking() {
    wrestler_push_apart(g_cur_wrestler, 0, -1, 2);
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    // The step is read with lhu (u16) and compared unsigned against 5 (jump table 0x800E8454).
    switch ((u16)g_cur_wrestler->state_step) {
    case 0: {
        s16 anim = anim_pick(g_cur_wrestler, 2, 0.0f);  // a2 = 0 (the bits of 0.0f)
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        break;
    }
    case 1:
        g_cur_wrestler->flags_hi |= flags_hi::HeadLook;  // the asm writes flags_lo back unchanged
        // 0x800F072C: s32, the facing toward the opponent (as in wt_down.cpp). flags_on_arrive: hi word 0,
        // lo word 0x10000000 (flags_lo 0x10000000).
        wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 341, 0x10000000ull);
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
        if (g_cur_wrestler->count_timer >= 5) {
            if (g_cur_wrestler->count_timer >= 100)
                g_cur_wrestler->count_timer = 100;
            if (!(g_cur_buttons & btn::R)) {  // R released
                // a2: A_OPP_DISTANCE's word (f32 in an integer register)
                s16 anim = anim_pick(g_cur_wrestler, 1, mem_f32(A_OPP_DISTANCE));
                wrestler_set_anim(g_cur_wrestler, anim, 3);
                g_cur_wrestler->count_timer = 100;
                g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            }
        }
        break;
    case 2:
        g_cur_wrestler->flags_hi |= flags_hi::HeadLook;  // flags_lo written back unchanged
        wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 341, 0x10000000ull);
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
        if (g_cur_wrestler->count_timer >= 106)
            wrestler_set_state_now(g_cur_wrestler, state::Standing);  // 1
        break;
    case 3:
        wrestler_set_anim(g_cur_wrestler, 2966, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        break;
    case 4:
        if (g_cur_wrestler->anim_frames_left <= 0) {
            wrestler_set_generic_move(g_cur_wrestler, 2);  // generic move 2
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27 recover
        }
        break;
    default:
        break;
    }
}

// N64 0x800AD2EC: state 0x3A, a strike taken on the block: the block-hit pose by the hit's height, then at
// its end the chip damage (generic move 3) and back to the block (0x39) at step 1 with count_timer 100.
// Revenge: state_41_block_hit (0x800A30FC). Same shape. Here:
// - The bits are hit_flags 0xE1 (light / heavy row) and 0x800000 / 0x1000000 / 0x2000000 (height; the last
//   set wins); the poses are anim_pick kinds 3-5 / 6-8 with dist 0.0.
// - The damage is wrestler_set_generic_move(w, 3) and apply_damage(w, w, w); the block pose is kind 2
//   (mode 3), then 0x39.
// - Steps 1 and 3 run the bounds (1.0, joints 2) only; no wrestler_push_apart.
// - Step 0: the hit pose (mode 1).
// - Step 1: bounds; at the animation's end the damage, the block pose, the block (0x39), count_timer 100,
//   step 1.
// - Step 2: the light high pose (kind 3, mode 1).
// - Step 3: bounds; at the animation's end the block pose and the block, without damage.
void state_3A_block_hit() {
    switch (g_cur_wrestler->state_step) {
    case 0: {
        s16 anim = 0;
        bool anim_set = false;
        if (g_cur_wrestler->hit_flags &
            // light strike bits
            (hit_flags::Weak | hit_flags::ApronIntoRing | hit_flags::ApronToFloor | hit_flags::ApronAlong)) {
            if (g_cur_wrestler->hit_flags & hit_flags::Reaction01) {
                anim = anim_pick(g_cur_wrestler, 3, 0.0f);
                anim_set = true;
            }
            if (g_cur_wrestler->hit_flags & hit_flags::Reaction2) {
                anim = anim_pick(g_cur_wrestler, 4, 0.0f);
                anim_set = true;
            }
            if (g_cur_wrestler->hit_flags & hit_flags::Reaction3) {
                anim = anim_pick(g_cur_wrestler, 5, 0.0f);
                anim_set = true;
            }
        } else {
            if (g_cur_wrestler->hit_flags & hit_flags::Reaction01) {
                anim = anim_pick(g_cur_wrestler, 6, 0.0f);
                anim_set = true;
            }
            if (g_cur_wrestler->hit_flags & hit_flags::Reaction2) {
                anim = anim_pick(g_cur_wrestler, 7, 0.0f);
                anim_set = true;
            }
            if (g_cur_wrestler->hit_flags & hit_flags::Reaction3) {
                anim = anim_pick(g_cur_wrestler, 8, 0.0f);
                anim_set = true;
            }
        }
        // ? With none of the three height bits the asm passes the uninitialised stack s16 at sp+46.
        if (!anim_set)
            WT_UNDECOMPILED("state_3A_block_hit: no height bit, the animation is stack contents");
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        break;
    }
    case 1:
        keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
        if (g_cur_wrestler->anim_frames_left <= 0) {
            wrestler_set_generic_move(g_cur_wrestler, 3);  // generic move 3: the block's chip damage
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
            s16 anim = anim_pick(g_cur_wrestler, 2, 0.0f);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            wrestler_set_state_now(g_cur_wrestler, state::Blocking);  // 0x39 block
            g_cur_wrestler->count_timer = 100;
            g_cur_wrestler->state_step = 1;
        }
        break;
    case 2: {
        s16 anim = anim_pick(g_cur_wrestler, 3, 0.0f);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        break;
    }
    case 3:
        keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
        if (g_cur_wrestler->anim_frames_left <= 0) {
            s16 anim = anim_pick(g_cur_wrestler, 2, 0.0f);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            wrestler_set_state_now(g_cur_wrestler, state::Blocking);  // 0x39 block
            g_cur_wrestler->count_timer = 100;
            g_cur_wrestler->state_step = 1;
        }
        break;
    default:
        break;
    }
}

// N64 0x800BADA4: C-up near the opponent: drops the weapon, then flips a downed opponent over (both into
// 0x2B / 0x2C) or, with the opponent dazed (0x29, step 0-1) and close, starts the turn-around (self 0x53 at
// step 2, the opponent 0x29 at step 3). Returns 1 when it started something, else 0. `rec` is an N64
// address: the record at 0x800F0720 (s32 angle +0, f32 distance +4 to the opponent).
// Revenge: input_flip_opponent (0x800E0590). Here:
// - The button is C-up (buttons 8); Revenge's is C-left.
// - The reach is body_radius_toward + 90 (Revenge + 100), and the weapon is dropped before any test.
// - The pair's flags and states are set by hand (Revenge: wrestler_pair_set_state_move, 0x30 / 0x31).
// - The turn of a dazed opponent is also here; Revenge has it in input_l (0x800E022C: the spin pair
//   0x83 / 0x84, the same 85.0 reach).
// (Until 2026-12-20 this was lined up with Revenge's B handler at 0x800DF99C, then named
// input_cup_opponent after this function and now input_b. That one's counterpart is input_strike.)
// - Without C-up: 0.
// - weapon_drop(w).
// - Opponent flags_lo 0x10000 (lying, face up or face down), the record's distance < body_radius_toward(o's
//   pos, w's point_120, o's facing) + 90.0, opponent without flags_hi 4, and both sharing flags_lo 4 or
//   0x10: w flags_hi 4 and flags_lo 0x6000000, o flags_hi 4 and flags_lo 0x2000000; w->pair_slot = o's
//   slot; w 0x2B, o 0x2C; o->opponent and o->pair_other = w's slot; 1.
// - Else opponent in 0x29 at step < 2, without flags_lo 8, the record's distance < 85.0: o->turn_step =
//   w's facing (turned half round when w faces within 1024 of o's facing); animation 3091 / 3092 by the
//   side of o->turn_step against o's facing (mode 3); both flags_hi 4 and flags_lo 0x2000000; o->opponent
//   and o->pair_other = w's slot; w 0x53 step 2, o 0x29 step 3; 1.
// - Else 0.
s32 input_cup_opponent(Wrestler *w, Wrestler *o, u16 buttons, u32 rec) {
    if (!(buttons & btn::CUp))
        return 0;
    weapon_drop(w);
    if (o->flags_lo & flags_lo::Down) {  // lying
        // 0x800E8620: f64 90.0
        if ((f64)mem_f32(rec + 4) < (f64)body_radius_toward(&o->pos, &w->point_120, o->facing) + 90.0) {
            if (!(o->flags_hi & flags_hi::Busy)) {  // the u64 test's flags_lo half is 0
                u32 shared_lo = w->flags_lo & o->flags_lo;
                if ((shared_lo & flags_lo::InRing) || (shared_lo & flags_lo::OnFloor)) {  // same place
                    w->flags_hi |= flags_hi::Busy;
                    w->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
                    o->flags_hi |= flags_hi::Busy;
                    o->flags_lo |= flags_lo::Updated;
                    w->pair_slot = o->slot;
                    wrestler_set_state(w, state::FlipDownedOpponentAttacker);  // 0x2B flip over (attacker)
                    wrestler_set_state(o, state::FlipDownedOpponentDefender);  // 0x2C flipped
                    o->opponent = w->slot;
                    o->pair_other = w->slot;
                    return 1;
                }
            }
        }
    }
    if (o->state == state::Dazed && o->state_step < 2) {  // 0x29
        if (!(o->flags_lo & flags_lo::OnApron)) {
            // 0x800E8628: f64 85.0
            if ((f64)mem_f32(rec + 4) < 85.0) {
                s32 target_facing = angle_diff(w->facing, o->facing);
                if (abs_i(target_facing) < 1024)
                    target_facing = angle_add(w->facing, 2048);
                else
                    target_facing = w->facing;
                o->turn_step = target_facing;  // +0x338 used as the target facing here
                s16 anim;
                if (angle_diff(o->turn_step, o->facing) < 0)
                    anim = 3091;
                else
                    anim = 3092;
                wrestler_set_anim(w, anim, 3);
                w->flags_hi |= flags_hi::Busy;
                w->flags_lo |= flags_lo::Updated;
                o->flags_hi |= flags_hi::Busy;
                o->flags_lo |= flags_lo::Updated;
                o->opponent = w->slot;
                o->pair_other = w->slot;
                wrestler_set_state(w, state::GrappleEvade);  // 0x53; enum name is from a 1.04 similarity line-up
                w->state_step = 2;
                wrestler_set_state(o, state::Dazed);  // 0x29
                o->state_step = 3;
                return 1;
            }
        }
    }
    return 0;
}

// N64 0x800CC3A4: the body of state 0x15, a strike off the corner: placed at the corner spot of dir and
// turned toward the corner's angle (3001), then 3002 and the counts, then move 126's animation, the hit
// test (kind 1) and strike_land; the recovery at the animation's last frame.
// Revenge: state_16_corner_rebound_strike_body (0x800C4A2C). Here:
// - Step 0 places the wrestler (table 0x800E7010, x, z by dir), plays 3001 (mode 2) and turns toward
//   0x800E7060[dir] every frame until it arrives; then 3002 (mode 2), move_stat_count 37 and 38 unless
//   flags_hi 0x100000, flags_hi 0x100000 cleared.
// - Step 1 waits for the animation, then wrestler_start_move(w, slot, 126) and move_anim_id(w, 0) (mode 3).
//   No frame-bit clear.
// - Step 2 falls through into step 3 always; step 3 runs wrestler_push_apart (0, -1, 1) and
//   strike_keep_in_bounds, then at anim_frames_left == 1 the last frame and 0x27 (no flags_hi for an
//   animation, no wrestler_to_recover).
// - Step 0: placed, 3001, turned (341); on arrival 3002, the counts, next step.
// - Step 1: at the animation's end move 126 and its animation, next step.
// - Step 2: the hit test (kind 1); on a hit next step and strike_land(w, target, 8); then as step 3.
// - Step 3: wrestler_push_apart, the bounds; with one frame left the last frame and 0x27.
void state_15_corner_rebound_strike_body() {
    // The original reads the second copy of the wrestler pointer (0x800F1670) throughout.
    switch (g_cur_wrestler->state_step) {
    case 0:
        // 0x800E7010: corner spots, f32 (x, z) per dir.
        g_cur_wrestler->pos.x = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)g_cur_wrestler->dir);
        g_cur_wrestler->pos.z = mem_f32(A_CORNER_SPOTS_Z + 8u * (u32)(s32)g_cur_wrestler->dir);
        wrestler_set_anim(g_cur_wrestler, 3001, 2);
        // 0x800E7060: s32 per dir, the corner's angle.
        if (wrestler_turn_toward(g_cur_wrestler, mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir), 341, 0) != 0) {
            wrestler_set_anim(g_cur_wrestler, 3002, 2);
            if (!(g_cur_wrestler->flags_hi & flags_hi::HitIntoCorner)) {  // whipped (the u64 test's flags_lo half is 0)
                move_stat_count(g_cur_wrestler, nullptr, 37);
                move_stat_count(g_cur_wrestler, nullptr, 38);
            }
            g_cur_wrestler->flags_hi &= ~(u32)flags_hi::HitIntoCorner;  // flags_lo and -1: unchanged
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        break;
    case 1:
        if (g_cur_wrestler->anim_frames_left <= 0) {
            wrestler_start_move(g_cur_wrestler, g_cur_wrestler->slot, 126);
            s16 anim = move_anim_id(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        break;
    case 2: {
        s8 target = (s8)strike_hit_test(g_cur_wrestler, 1);
        if (target != -1) {
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            // the original does not check
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("state_15_corner_rebound_strike_body: target slot out of range");
            strike_land(g_cur_wrestler, &g_wrestlers[target], 8);
        }
    }
        [[fallthrough]];  // step 2 always runs step 3's code
    case 3:
        wrestler_push_apart(g_cur_wrestler, 0, -1, 1);
        strike_keep_in_bounds(g_cur_wrestler);
        if (g_cur_wrestler->anim_frames_left == 1) {
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27 recover
        }
        break;
    default:
        break;
    }
}

// N64 0x8009DF20: lands the hit of the move whose parameters `w` holds (move_params) from attacker `att` on
// defender `d` (usually called as (self, self, opponent) by a move's attacker, or as (w, opponent, w) or
// (w, w, w) for a generic move w takes): the damage,
// the region conditions, the injured region, both spirits, the hit flags and the per-slot meters. Returns
// the damage (s16).
// Revenge: apply_damage (0x800B68A0). What differs:
// - SPECIAL (flags_lo 0x1000) multiplies by 1.2; the second factor (x2.0, f64) is for the defender's
//   header traits & 2 (Revenge: the defender's flags_lo 0x8).
// - The scale table is f32 0x800E6D3C indexed by the per-slot s32 at 0x80061858 (the product is
//   table * damage, f32).
// - wrestler_add_health always takes mode 0 (Revenge: mode 1 for the pin / hold defender states).
// - The +3 attacker spirit applies when the attacker is not in state 0x36 (GroundHoldDefender) and has
//   health below 49, as in Revenge; the header byte 3 bonus is for flags_lo 0x40000000 (BLEEDING).
// - The injured region goes to A_WEAKEST_REGION (0x800F05A0); the hit flag is flags_hi 0x100; the meters are
//   s16 per slot at 0x800F1CB0. spirit_update takes (d, 3) (no second wrestler).
// - Two switches on (u16)atk_part and (u16)target_region at the end with empty cases (dead code).
// - The three parts: (region condition + 50) x power / 100, (attacker header[5 + atk_part] - defender
//   header[10 + target_region]) x power / 10, and (spirit difference) / 20 when the power is not 0; each
//   floored at 0, summed (s16).
// - x1.2 for the attacker's SPECIAL (f64), x2.0 for the defender's traits & 2 (f64), x the slot's scale (f32).
// - Off health (mode 0), a quarter off health_max (floor 128).
// - The five region conditions down by dmg_head .. dmg_region4; unless target_region is 4, the injured region
//   when the target region is now the weakest.
// - The spirit to both, spirit_update(d, 3), flags_hi 0x100 on both, the per-slot meters.
s16 apply_damage(Wrestler *w, Wrestler *att, Wrestler *d) {
    s16 power = (s8)w->move_params[4];          // +0x37C MoveParams.power, read with lb
    s16 atk_part = (s8)w->move_params[9];       // +0x381 MoveParams.atk_part, lb
    s16 target_region = (s8)w->move_params[10];  // +0x382 MoveParams.target_region, lb
    s16 parts[3];                                // sp+36
    parts[0] = (s16)((wrestler_region_condition(att, atk_part) + 50) * power / 100);
    // attrs is an N64 pointer to the wrestler's move-set header (WrestlerAttrs).
    parts[1] = (s16)((mem_s8(att->attrs + (u32)(s32)atk_part + 5) - mem_s8(d->attrs + (u32)(s32)target_region + 10)) *
                     power / 10);
    if (power != 0)
        parts[2] = (s16)((att->spirit - d->spirit) / 20);
    else
        parts[2] = 0;
    s16 damage = 0;  // sp+34
    for (s16 i = 0; i < 3; i++) {
        if (parts[i] < 0)
            parts[i] = 0;
        damage = (s16)(damage + parts[i]);
    }
    if (att->flags_lo & flags_lo::Special)  // flags_hi & 0 is also tested
        damage = (s16)(s32)((f64)(f32)damage * 1.2);  // f64 0x800E7D90, truncated (cvt.w.d, round to zero)
    if (mem_u32(d->attrs + offsetof(WrestlerAttrs, traits)) & 2)  // the defender's WrestlerAttrs.traits bit 1
        damage = (s16)(s32)((f64)(f32)damage * 2.0);
    // 0x80061858: s32 per slot, an index into the f32 scale table at 0x800E6D3C (moves.md: 1-7 = 0.5 .. 1.33).
    s32 scale_index = mem_s32(0x80061858 + 4u * (u32)(s32)att->slot);
    damage = (s16)(s32)(mem_f32(0x800E6D3C + 4u * (u32)scale_index) * (f32)damage);
    wrestler_add_health(d, (s16)(-damage), 0);
    d->health_max = (s16)(d->health_max - damage / 4);
    if (d->health_max < 129)
        d->health_max = 128;
    for (s16 i = 0; i < 5; i++)
        region_add(d, i, (s8)(-(s32)(s8)w->move_params[16 + i]));  // +0x388 dmg_head .. dmg_region4, lb
    if (target_region != 4) {
        s16 weakest = 50;  // sp+28
        for (s16 i = 0; i < 4; i++) {
            if (!(weakest < d->region[i]))  // region read with lb
                weakest = d->region[i];
        }
        // The original does not check target_region (0-7 from the move record): +0x33C + target_region.
        if (!(weakest < wf<s8>(d, 0x33C + (s32)target_region)))
            mem_w8(A_WEAKEST_REGION + (u32)(s32)d->slot, (u8)target_region);
    }
    s16 spirit = (s8)w->move_params[5];  // +0x37D MoveParams.spirit_atk, lb; sp+30
    if (att->state != state::GroundHoldDefender && att->health < 49)
        spirit = (s16)(spirit + 3);
    if (att->flags_lo & flags_lo::Bled)  // flags_hi & 0 is also tested
        spirit = (s16)(spirit + mem_s8(att->attrs + offsetof(WrestlerAttrs, bled_spirit)));
    wrestler_add_spirit(att, spirit);
    wrestler_add_spirit(d, (s8)w->move_params[6]);  // +0x37E MoveParams.spirit_def, lb
    spirit_update(d, 3);
    att->flags_hi |= flags_hi::DamageExchanged;  // flags_lo | 0
    d->flags_hi |= flags_hi::DamageExchanged;
    // 0x800F1CB0: s16 per slot, a meter moved by meter_atk / meter_def and kept in 30..200 (Revenge's combo meter).
    u32 meter_addr = A_COMBO_METER + 2u * (u32)(s32)att->slot;
    mem_w16(meter_addr, (u16)(mem_s16(meter_addr) + (s8)w->move_params[28]));  // +0x394 MoveParams.meter_atk, lb
    if (mem_s16(meter_addr) < 30)
        mem_w16(meter_addr, 30);
    if (mem_s16(meter_addr) >= 201)
        mem_w16(meter_addr, 200);
    meter_addr = A_COMBO_METER + 2u * (u32)(s32)d->slot;
    mem_w16(meter_addr, (u16)(mem_s16(meter_addr) + (s8)w->move_params[29]));  // +0x395 MoveParams.meter_def, lb
    if (mem_s16(meter_addr) < 30)
        mem_w16(meter_addr, 30);
    if (mem_s16(meter_addr) >= 201)
        mem_w16(meter_addr, 200);
    // (unreachable in the original: switches on (u16)atk_part and (u16)target_region, jump tables 0x800E7D98
    // and 0x800E7DAC, whose five cases each do nothing)
    return damage;
}

// N64 0x8009EBF0: rolls a per-mille chance of `kind` (0-15) for w (against o) with chance_check and returns
// its result. The chance is an s16, capped at 1000.
// Revenge: chance_roll (0x800B71F8). Kinds 0-15 only, on this game's tables (0x800E6D60 - 0x800E6ED2); against
// Revenge's kinds:
// - 0, 3: spirit tables as Revenge's 0 / 3; 1 is a plain spirit table (no level difference or doubling).
// - 2, 8: return 0 while SPECIAL (flags_lo 0x1000); 9 as Revenge's; 7 the same shape
//   with a quarter of Revenge's chances (31.25 to 250).
// - 4: header byte 0 of o and bleed_class, the spirit of o's opponent / 30, as Revenge's.
// - 5: the f32 table by tko_class, then doubled (integer) while w is SPECIAL.
// - 6: 3 x (the slot's TKO staggers at 0x800F05B8 - 1) + s16 table 0x800E6E50 by header byte 27 (Revenge: 6 x,
//   u16 table, byte 28).
// - 10: header byte 16 as Revenge's. 11 is a spirit table Revenge does not have (the counter roll of a block); 12
//   is Revenge's 11 (1000 while SPECIAL, weight row from header byte 23, o's health); 13 is Revenge's 12 (spirit
//   table); 14 is Revenge's 13; 15 Revenge's 14 (escape). No fixed-chance kinds (Revenge's 15-18).
// - The level difference of kind 12 is not narrowed to s8 per side.
s32 chance_roll(Wrestler *w, Wrestler *o, u16 kind) {
    s16 health = wrestler_health_eff(w);  // sp+30
    s16 chance;                           // sp+28
    switch (kind) {
    case 0: {
        // (s16 spirit threshold, s16 chance) rows, walked while spirit is below the threshold.
        s16 i = 0;
        while (w->spirit < mem_s16(0x800E6D60 + 4 * (s32)i))
            i = (s16)(i + 1);
        chance = mem_s16(0x800E6D62 + 4 * (s32)i);
        break;
    }
    case 1: {
        s16 i = 0;
        while (w->spirit < mem_s16(0x800E6D78 + 4 * (s32)i))
            i = (s16)(i + 1);
        chance = mem_s16(0x800E6D7A + 4 * (s32)i);
        break;
    }
    case 2: {
        if (w->flags_lo & flags_lo::Special)  // flags_hi & 0 is also tested
            return 0;
        // (s16 health threshold, pad, f32 chance) rows of 8 bytes.
        s16 i = 0;
        while (health < mem_s16(0x800E6D90 + 8 * (s32)i))
            i = (s16)(i + 1);
        chance = (s16)(s32)mem_f32(0x800E6D94 + 8 * (s32)i);
        break;
    }
    case 3: {
        s16 i = 0;
        while (w->spirit < mem_s16(0x800E6DB8 + 4 * (s32)i))
            i = (s16)(i + 1);
        chance = mem_s16(0x800E6DBA + 4 * (s32)i);
        break;
    }
    case 4: {
        // The spirit of o's opponent (normally w); the original does not check the slot.
        s8 opp_of_o = o->opponent;
        if ((u32)opp_of_o >= 4) WT_UNDECOMPILED("chance_roll: kind 4, o's opponent slot out of range");
        s16 spirit = g_wrestlers[opp_of_o].spirit;
        // +0x37F MoveParams.bleed_class, lb
        chance = (s16)(-mem_s8(o->attrs + offsetof(WrestlerAttrs, bleed_tendency)) - (s8)w->move_params[7] - spirit / 30 + 15);
        chance = (s16)(s32)(1.0 / (f64)(f32)chance * 1000.0);  // f64 1000.0 at 0x800E7E20
        break;
    }
    case 5:
        // f32 table by MoveParams.tko_class (+0x380, lb); not checked.
        chance = (s16)(s32)mem_f32(0x800E6E38 + 4 * (s32)(s8)w->move_params[8]);
        if (w->flags_lo & flags_lo::Special)  // flags_hi & 0 is also tested
            chance = (s16)(chance << 1);
        break;
    case 6: {
        // 0x800F05B8: s16 per slot, the TKO staggers so far (state_25_technical_knockout_stagger adds 1);
        // 0x800E6E50: s16 per header byte 27 value.
        s32 staggers = mem_s16(A_TKO_KNOCKDOWNS + 2 * (s32)w->slot);
        s32 base = mem_s16(0x800E6E50 + 2 * (s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, tko_save)));
        chance = (s16)(staggers * 3 + base - 3);
        chance = (s16)(s32)(1.0 / (f64)(f32)chance * 1000.0);  // f64 1000.0 at 0x800E7E28
        break;
    }
    case 7: {
        s16 i = 0;
        while (health < mem_s16(0x800E6DD0 + 8 * (s32)i))
            i = (s16)(i + 1);
        chance = (s16)(s32)mem_f32(0x800E6DD4 + 8 * (s32)i);
        break;
    }
    case 8: {
        if (w->flags_lo & flags_lo::Special)  // flags_hi & 0 is also tested
            return 0;
        s16 i = 0;
        while (health < mem_s16(0x800E6DF0 + 8 * (s32)i))
            i = (s16)(i + 1);
        f32 ratio = (f32)((100 - w->spirit) / 40) / mem_f32(0x800E6DF4 + 8 * (s32)i);  // div.s
        chance = (s16)(s32)((f64)ratio * 1000.0);  // f64 1000.0 at 0x800E7E30
        break;
    }
    case 9: {
        s16 i = 0;
        while (w->spirit < mem_s16(0x800E6E00 + 8 * (s32)i))
            i = (s16)(i + 1);
        chance = (s16)(s32)mem_f32(0x800E6E04 + 8 * (s32)i);
        break;
    }
    case 10:
        // The divisor is an s32 here (not cut to s16 as in kinds 4, 6 and 14).
        chance = (s16)(s32)(1.0 / (f64)(f32)(3 - mem_s8(w->attrs + offsetof(WrestlerAttrs, weapon_luck))) * 1000.0);  // f64 1000.0 at 0x800E7E38
        break;
    case 11: {
        s16 i = 0;
        while (w->spirit < mem_s16(0x800E6E28 + 4 * (s32)i))
            i = (s16)(i + 1);
        chance = mem_s16(0x800E6E2A + 4 * (s32)i);
        break;
    }
    case 12: {
        if (w->flags_lo & flags_lo::Special) {  // flags_hi & 0 is also tested
            chance = 1000;
            break;
        }
        // The weight row: header byte 23 / 3, o's minus w's; below 0 row 0, else + 1.
        s16 row = (s16)(mem_s8(o->attrs + offsetof(WrestlerAttrs, weight_class)) / 3 - mem_s8(w->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);  // sp+24
        if (row < 0)
            row = 0;
        else
            row = (s16)(row + 1);
        health = wrestler_health_eff(o);
        // Rows of 20 bytes at 0x800E6E58 of (s16 health threshold, s16 chance).
        s16 i = 0;
        while (health < mem_s16(0x800E6E58 + 20 * (s32)row + 4 * (s32)i))
            i = (s16)(i + 1);
        chance = mem_s16(0x800E6E5A + 20 * (s32)row + 4 * (s32)i);
        break;
    }
    case 13: {
        s16 i = 0;
        while (w->spirit < mem_s16(0x800E6EBC + 4 * (s32)i))
            i = (s16)(i + 1);
        chance = mem_s16(0x800E6EBE + 4 * (s32)i);
        break;
    }
    case 14:
        chance = (s16)(health / 10 + w->spirit / 10 + 1);
        chance = (s16)(s32)(1.0 / (f64)(f32)chance * 1000.0);  // f64 1000.0 at 0x800E7E40
        break;
    case 15: {
        s16 i = 0;
        while (w->escape < mem_s16(0x800E6ED0 + 4 * (s32)i))
            i = (s16)(i + 1);
        chance = mem_s16(0x800E6ED2 + 4 * (s32)i);
        break;
    }
    default:
        // ? Any other kind leaves the chance (sp+28) unset: the original goes on with whatever the stack holds.
        WT_UNDECOMPILED("chance_roll: kind outside 0..15 uses an unset chance");
    }
    if (chance > 1000)
        chance = 1000;
    return chance_check(chance);
}

// N64 0x800A0544: adds `delta` to body region `region`'s condition byte (+0x33C + region), set to 0 when the
// result is negative as a signed byte.
// Revenge: region_add (0x800BF228). No difference found (the delta is an s8 argument here, s32 there; the byte
// is read with lb).
void region_add(Wrestler *w, s16 region, s8 delta) {
    // The original does not check region.
    s8 &condition = wf<s8>(w, (u32)(0x33C + (s32)region));
    condition = (s8)(condition + delta);
    if (condition < 0)
        condition = 0;
}

// N64 0x800A0594: the health recovery and reactions use: health_max while SPECIAL (flags_lo 0x1000), else
// health.
// Revenge: wrestler_health_eff (0x800BF2FC). The flag is flags_lo 0x1000 (Revenge 0x80000).
s16 wrestler_health_eff(Wrestler *w) {
    if (w->flags_lo & flags_lo::Special)  // flags_hi & 0 is also tested
        return w->health_max;
    return w->health;
}

// N64 0x800A0860: adds `delta` to spirit, kept in 0..100, unless flags_lo 0x1800 (SPIRIT_EMPTY | SPECIAL).
// Revenge: wrestler_add_spirit (0x800BF62C). The mask is flags_lo 0x1800 (Revenge 0xE0000), and reaching 100 or
// 0 only clamps: no SPECIAL / SPIRIT_EMPTY flag is set here (spirit_update does that) and no 99 case.
void wrestler_add_spirit(Wrestler *w, s16 delta) {
    if (w->flags_lo & flags_lo::SpiritMode)  // spirit frozen; flags_hi & 0 is also tested
        return;
    w->spirit = (s16)(w->spirit + delta);
    if (w->spirit >= 100)
        w->spirit = 100;
    if (w->spirit <= 0)
        w->spirit = 0;
}

// N64 0x800AB260: state 0x25, the TKO stagger (entered from move_aftermath_check): the stagger, a lying loop,
// then either saving yourself (back to the settle state 0x27) or losing by TKO (flags_lo 0x40).
// Revenge: state_29_technical_knockout_stagger (0x800A164C). What differs:
// - Seven steps, not eight: spirit is not zeroed; the second lying animation (3319 / 3320) starts at once in
//   step 3, which counts the stagger (0x800F05B8[g_cur_slot], s16) without a 500 chance or a count_timer.
// - Step 4 tests the save conditions every frame while the animation plays (Revenge: a 60-frame count):
//   flags_lo 0x110 (on the floor or already out), a team match (g_match_type 0x200) without LEGAL, or a press
//   of A / B / L / R and chance_roll kind 6. There is no match-decided test.
// - The loss path has no sound and sets flags_lo 0x40 at the animation's end, then wrestler_settle_pose.
// - Every frame: bounds (2.0, joints 0xFFFFE).
// - Step 0: with tko_flags 0x08 straight to step 2 (rerun); else 3318 (tko_flags 0x04), 3315 (flags_lo
//   0x800000, hit from behind) or 3314, mode 3.
// - Step 1: at the animation's end, its last frame, the lying check (result unused), rerun.
// - Step 2: flags_hi 0x4, the end pose's lying animation from the table at 0x800E7202 (mode 1).
// - Step 3: 3319 / 3320 (face down), mode 6; the slot's stagger count + 1.
// - Step 4: the save tests (tko_flags 0x10); at the animation's end, with tko_flags 0x30 3327 / 3328 and step 6,
//   else 3325 / 3326 and step 5.
// - Step 5: at the animation's end flags_lo 0x40 (TKO loss), its last frame, wrestler_settle_pose.
// - Step 6: at the animation's end, its last frame and the settle state 0x27.
void state_25_technical_knockout_stagger() {
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    Wrestler *w = g_cur_wrestler;
    s16 anim;  // sp+30
    switch ((u16)w->state_step) {
    case 0:
        if (w->tko_flags & tko_flags::FromLyingPose) {
            w->state_step = 2;
            w->flags_lo |= flags_lo::RunAgain;  // rerun the new step now; flags_hi | 0
            return;
        }
        if (w->tko_flags & tko_flags::FromSlump)
            anim = 3318;
        else if (w->flags_lo & flags_lo::FromBehind)  // flags_hi & 0 is also tested
            anim = 3315;
        else
            anim = 3314;
        wrestler_set_anim(w, anim, 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        pose_lying_set_flags(w);  // the result is not used
        w->state_step = (s16)(w->state_step + 1);
        w->flags_lo |= flags_lo::RunAgain;  // rerun; flags_hi | 0
        return;
    case 2:
        w->flags_hi |= flags_hi::Busy;  // flags_lo | 0
        // 0x800E7202: s16 lying animation per end pose; end_pose is read signed (lb).
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)(s32)w->end_pose), 1);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 3: {
        if (w->flags_lo & flags_lo::FaceDown)  // flags_hi & 0 is also tested
            anim = 3320;
        else
            anim = 3319;
        wrestler_set_anim(w, anim, 6);
        // 0x800F05B8: s16 per slot, the TKO staggers so far (chance_roll kind 6 reads it).
        u32 staggers_addr = A_TKO_KNOCKDOWNS + 2u * (u32)(s32)g_cur_slot;
        mem_w16(staggers_addr, (u16)(mem_s16(staggers_addr) + 1));
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 4:
        if (w->flags_lo & (flags_lo::OnFloor | flags_lo::Out))  // flags_hi & 0 is also tested
            w->tko_flags |= tko_flags::StayedIn;
        if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && !(w->flags_lo & flags_lo::Legal))  // two teams, not legal
            w->tko_flags |= tko_flags::StayedIn;
        if ((g_cur_pressed & (btn::A | btn::B | btn::L | btn::R)) && chance_roll(w, nullptr, 6))
            w->tko_flags |= tko_flags::StayedIn;
        if (w->anim_frames_left > 0)
            return;
        if (w->tko_flags & (tko_flags::StayedIn | tko_flags::FromPartner)) {
            if (w->flags_lo & flags_lo::FaceDown)
                anim = 3328;
            else
                anim = 3327;
            w->state_step = 6;
        } else {
            if (w->flags_lo & flags_lo::FaceDown)
                anim = 3326;
            else
                anim = 3325;
            w->state_step = (s16)(w->state_step + 1);
        }
        wrestler_set_anim(w, anim, 6);
        return;
    case 5:
        if (w->anim_frames_left > 0)
            return;
        w->flags_lo |= flags_lo::Tko;  // lost by TKO; flags_hi | 0
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    case 6:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27, state_27_settle_after_animation
        return;
    default:
        return;
    }
}

// N64 0x800C98B8: the wrestler slot a strike of `kind` reaches this frame, or -1. Only inside the move's
// active window (anim_player +8 to +9); the candidates come from hit_candidates.
// Revenge: strike_hit_test (0x800C2CDC). Differences:
// - Kinds 2 and 4 return the first candidate as it is (no opponent / same-place test for 2); kinds 1 and
//   5..16 test the limb; kind 3 the weapon; 17..21 (and anything outside 1..16) test nothing.
// - The place bits are flags_lo 0x4 / 0x8 / 0x10 (ring / apron / floor) with the masks 0xC / 0x1C / 0x10.
// - The second target point is joint 5 at +0x9C (joints[3]); the slot radii are A_JOINT_RADIUS +4 / +0x14.
// - No miss record: a miss returns -1 and writes nothing.
// - Steps: the window test; hit_candidates; for each candidate up to a -1: by kind, the same-place rule,
//   bodies (joint 1) within 180 in x/z, then for the three attacking joints (move parameter bytes
//   +0x383..+0x385) two points of the limb (a joint pair for joints 6, 7, 11-14, 16 and 19; the joint
//   itself twice otherwise) against the target's joint 1 and joint 5 with the summed radii.
s32 strike_hit_test(Wrestler *w, s16 kind) {
    if (!(w->anim_frame < w->anim_player[ap::HitStart]) && !(w->anim_player[ap::HitEnd] < w->anim_frame)) {
        s8 targets[4];  // sp+76: hit_candidates writes the list, ended by -1
        hit_candidates(w, kind, targets);
        Vec4 tip;   // sp+32: the attacking joint (or the weapon point)
        Vec4 base;  // sp+48: the other end of the limb
        bool points_set = false;
        for (s16 i = 0;; i = (s16)(i + 1)) {
            // ? The original reads on past the four entries until a -1.
            if (i >= 4) WT_UNDECOMPILED("strike_hit_test: no -1 in the four candidates");
            if (targets[i] == -1)
                break;
            s8 slot = targets[i];
            // The original does not check the slot.
            if ((u32)slot >= 4) WT_UNDECOMPILED("strike_hit_test: candidate slot out of range");
            Wrestler *target = &g_wrestlers[slot];
            switch (kind) {
            case 2:
            case 4:
                return target->slot;
            case 3: case 1: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13:
            case 14: case 15: case 16: {
                // In the ring (flags_lo 0x4) at one in the ring or on the apron (0xC); on the apron (0x8) at
                // one in the ring, on the apron or on the floor (0x1C); on the floor (0x10) at one on the
                // floor (0x10). (Each test also takes flags_hi with mask 0.)
                bool same_place = false;
                if ((w->flags_lo & flags_lo::InRing) && (target->flags_lo & (flags_lo::InRing | flags_lo::OnApron)))
                    same_place = true;
                else if ((w->flags_lo & flags_lo::OnApron) && (target->flags_lo & flags_lo::AnyPlace))
                    same_place = true;
                else if ((w->flags_lo & flags_lo::OnFloor) && (target->flags_lo & flags_lo::OnFloor))
                    same_place = true;
                if (!same_place)
                    continue;
                if (!xz_within(&w->point_120, &target->point_120, 180.0f, nullptr))
                    continue;
                if (kind == 3) {
                    // weapon_mid_point writes x, the reach (in y) and z of the weapon's point.
                    weapon_mid_point(w, (Vec3 *)&tip);
                    f32 reach = mem_f32(A_JOINT_RADIUS + 92 * (s32)target->slot + 4) + tip.y;
                    if (xz_within((Vec3 *)&tip, &target->point_120, reach, nullptr))
                        return target->slot;
                    reach = mem_f32(A_JOINT_RADIUS + 92 * (s32)target->slot + 20) + tip.y;
                    // +0x9C: the target's joint 5.
                    if (xz_within((Vec3 *)&tip, (Vec3 *)&target->joints[3], reach, nullptr))
                        return target->slot;
                    continue;
                }
                for (s16 row = 0; row < 3; row = (s16)(row + 1)) {
                    s16 joint = (s8)w->move_params[11 + row];  // +0x383 + row, read with lb
                    // Joint j's 16-byte record is at +0x4C + 16 * j (joint 1 is point_120).
                    if ((u32)(joint - 1) < 19) {
                        switch (joint) {
                        case 6: tip = w->joints_b[5]; base = w->joints_b[7]; break;    // +0x21C / +0x23C
                        case 7: tip = w->joints_b[6]; base = w->joints_b[5]; break;    // +0x22C / +0x21C
                        case 11: tip = w->joints_b[10]; base = w->joints_b[8]; break;  // +0x26C / +0x24C
                        case 12: tip = w->joints_b[11]; base = w->joints_b[10]; break; // +0x27C / +0x26C
                        case 13: tip = w->joints_b[12]; base = w->joints_b[14]; break; // +0x28C / +0x2AC
                        case 14: tip = w->joints_b[13]; base = w->joints_b[12]; break; // +0x29C / +0x28C
                        case 16: tip = w->joints_b[15]; base = w->joints_b[16]; break; // +0x2BC / +0x2CC
                        case 19: tip = w->joints_b[18]; base = w->joints_b[15]; break; // +0x2EC / +0x2BC
                        default:
                            tip = wf<Vec4>(w, (u32)(0x4C + 16 * (s32)joint));
                            base = wf<Vec4>(w, (u32)(0x4C + 16 * (s32)joint));
                            break;
                        }
                        points_set = true;
                    } else if (!points_set) {
                        // ? A joint byte outside 1..19 keeps the two points from before: on the first
                        // use they are stale stack.
                        WT_UNDECOMPILED("strike_hit_test: joint byte outside 1..19 with no points yet");
                    }
                    // A_JOINT_RADIUS: f32 per joint, 92 bytes a slot; the target's joint 1 plus the
                    // attacker's joint.
                    f32 reach = mem_f32(A_JOINT_RADIUS + 92 * (s32)target->slot + 4) +
                                mem_f32(A_JOINT_RADIUS + 92 * (s32)w->slot + 4 * (s32)joint);
                    if (xz_within((Vec3 *)&tip, &target->point_120, reach, nullptr))
                        return target->slot;
                    if (xz_within((Vec3 *)&base, &target->point_120, reach, nullptr))
                        return target->slot;
                    // The target's joint 5 (+0x9C) plus the attacker's joint.
                    reach = mem_f32(A_JOINT_RADIUS + 92 * (s32)target->slot + 20) +
                            mem_f32(A_JOINT_RADIUS + 92 * (s32)w->slot + 4 * (s32)joint);
                    if (xz_within((Vec3 *)&tip, (Vec3 *)&target->joints[3], reach, nullptr))
                        return target->slot;
                    if (xz_within((Vec3 *)&base, (Vec3 *)&target->joints[3], reach, nullptr))
                        return target->slot;
                }
                continue;
            }
            default:
                continue;
            }
        }
    }
    return -1;
}

// N64 0x800CBC94: after a move lands on `d`, whether the defender starts bleeding or takes a TKO stagger;
// on either, sets the aftermath bits in d->tko_flags and the state 0x26 (bleeding) or 0x25 (TKO). Returns
// 1 when it did, else 0.
// Revenge: move_aftermath_check (0x800C472C). Differences:
// - The bits are ORed straight into d->tko_flags (cleared first), no local; no +0x46 copy.
// - A debug path (g_debug_flags bit 0): the defender's controller holding Z replaces both chance rolls
//   (and for the TKO the health test and the partner bit).
// - Bleeding: defender not flags_lo 0x40000000, the move's +0x37F byte nonzero, chance_roll kind 4.
// - TKO: rule bit 0x01, defender not flags_lo 0x1008, wrestler_health_eff below 26, the move's +0x380
//   byte nonzero, chance_roll kind 5 with no opponent; the only extra bit is 0x20 (team match
//   g_match_type 0x200 and the attacker's partner is the defender): no 0x40 / 0x80.
// - Kind 2: the end pose at 7 or more adds 0x08 and clears flags_lo 0x8000 for an odd pose, sets it for
//   an even one. Kind 0 tests state 0x13 (corner slump).
// - The new state goes through wrestler_set_state_free_now.
s32 move_aftermath_check(Wrestler *att, Wrestler *d, s16 kind) {
    // The attacker's move parameter +0x37A (read with lh); move_params holds N64-order bytes.
    d->fall_move = (s16)(u16)(att->move_params[2] << 8 | att->move_params[3]);
    d->tko_flags = 0;
    // Bleeding (0x02).
    if (mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) {
        // Debug: the defender's controller (g_slot_pad: pad index + 1) holding Z (Pad.held at
        // 0x80047B18 + 12 * entry). The original does not check the entry (0 = no pad reads before g_pads).
        u32 pad_entry = mem_u32(A_SLOT_PAD + 4 * (s32)d->slot);
        if (mem_u16(A_PAD_HELD_BY_ID + 12 * pad_entry) & btn::Z) {
            // flags_lo Bled (flags_hi mask 0); +0x37F: the move's bleed byte (MoveParams.bleed_class, lb).
            if (!(d->flags_lo & flags_lo::Bled) && (s8)att->move_params[7] != 0)
                d->tko_flags = (u8)(d->tko_flags | tko_flags::Bleeding);
        }
    } else {
        if (!(d->flags_lo & flags_lo::Bled) && (s8)att->move_params[7] != 0) {
            if (chance_roll(att, d, 4))
                d->tko_flags = (u8)(d->tko_flags | tko_flags::Bleeding);
        }
    }
    // TKO (0x01): the rule bit 0x01 (TKO) of g_match_rules.
    if (mem_u16(A_MATCH_RULES) & match_rules::Tko) {
        if (mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) {
            u32 pad_entry = mem_u32(A_SLOT_PAD + 4 * (s32)d->slot);
            if (mem_u16(A_PAD_HELD_BY_ID + 12 * pad_entry) & btn::Z) {
                // flags_lo 0x1008 (flags_hi mask 0); +0x380: the move's TKO byte (MoveParams.tko_class, lb).
                if (!(d->flags_lo & (flags_lo::OnApron | flags_lo::Special)) && (s8)att->move_params[8] != 0)
                    d->tko_flags = (u8)(d->tko_flags | tko_flags::TkoRoll);
            }
        } else if (!(d->flags_lo & (flags_lo::OnApron | flags_lo::Special))) {
            if (wrestler_health_eff(d) < 26) {
                if ((s8)att->move_params[8] != 0) {
                    if (chance_roll(att, nullptr, 5)) {
                        d->tko_flags = (u8)(d->tko_flags | tko_flags::TkoRoll);
                        // A team match (0x200) and the attacker's partner is the defender.
                        if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && att->partner == d->slot)
                            d->tko_flags = (u8)(d->tko_flags | tko_flags::FromPartner);
                    }
                }
            }
        }
    }
    if (!(d->tko_flags & (tko_flags::TkoRoll | tko_flags::Bleeding)))
        return 0;
    switch (kind) {
    case 0:
        if (d->state == state::SlumpedInCorner)  // 0x13
            d->tko_flags = (u8)(d->tko_flags | tko_flags::FromSlump);
        break;
    case 1:
        d->tko_flags = (u8)(d->tko_flags | tko_flags::FromLyingPose);
        break;
    case 2:
        d->end_pose = d->anim_player[7];  // +0x35F (lbu): the end pose
        // end_pose is read back with lb.
        if (!(d->end_pose < 7)) {
            d->tko_flags = (u8)(d->tko_flags | tko_flags::FromLyingPose);
            if (d->end_pose & 1)
                d->flags_lo &= ~(u32)flags_lo::FaceDown;  // (flags_hi & -1: unchanged)
            else
                d->flags_lo |= flags_lo::FaceDown;
        }
        break;
    default:
        break;
    }
    if (d->tko_flags & tko_flags::Bleeding)
        wrestler_set_state_free_now(d, state::BleedingStagger);  // 0x26
    else
        wrestler_set_state_free_now(d, state::TechnicalKnockoutStagger);  // 0x25
    return 1;
}

// N64 0x800CCE78: the A / B strike (body of state 0x1D, state_1D_strike).
// Revenge: state_1E_strike_body (0x800C5440). Differences:
// - The hold counter is 0x800F06C8 (s16 per slot) and the d-pad record A_DPAD_WORD.
// - The "from taunt" bit is flags_hi 0x80, the A-strike bit flags_hi 0x200000, the weapon bit flags_hi
//   0x2000; the turn toward the opponent arrives with flags_lo 0x10000000.
// - Weapon: held 8 frames 0x22, else 0x21; strong strike 0x1E.
// - The runner test is only the opponent's flags_lo 0x4000 (no place or facing test) -> 0x1F; no corner
//   slump check.
// - Move 118 for B (0 for A), +2 beyond 95, +1 when a d-pad direction was seen; wrestler_start_move,
//   move_anim_id, move_stat_count(w, 0, 0).
// - Step 2: no frame-bit clearing.
// - Steps 2 / 3: wrestler_push_apart, strike_keep_in_bounds, then on the last animation frame
//   anim_end_apply and state 0x27 (instead of the slide, inline bounds and wrestler_to_recover).
// - Step 0: clears the slot's hold counter and d-pad record.
// - Step 1: flags_hi 0x80 is cleared once the animation is over; without it, walk_step and a turn toward
//   the opponent (341). Records the d-pad, then: the strike button held 8 frames: 0x22 (weapon) or 0x1E;
//   not held: 0x21 with a weapon, 0x1F at a running opponent, else the move and its animation (mode 3),
//   step 2.
// - Step 2: the hit test; on a hit step 3 and strike_land.
void state_1D_strike_body() {
    switch (g_cur_wrestler->state_step) {
    case 0:
        // Per-slot u16s: frames the strike button has been held (0x800F06C8) and the d-pad directions
        // seen (A_DPAD_WORD).
        mem_w16(A_STRIKE_HOLD_FRAMES + 2 * (s32)g_cur_slot, 0);
        mem_w16(A_DPAD_WORD + 2 * (s32)g_cur_slot, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1: {
        // flags_lo mask 0.
        if (g_cur_wrestler->flags_hi & flags_hi::FromTaunt) {
            if (!(g_cur_wrestler->anim_frames_left > 0))
                g_cur_wrestler->flags_hi &= ~(u32)flags_hi::FromTaunt;
        }
        if (!(g_cur_wrestler->flags_hi & flags_hi::FromTaunt)) {
            walk_step(g_cur_wrestler, g_cur_opponent, g_cur_buttons, 0, mem_f32(A_OPP_DISTANCE));
            // 0x800F072C: s32, the angle toward the opponent (Revenge's A_FACING_TO_OPPONENT); on arrival
            // flags_lo 0x10000000.
            wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 341, 0x10000000ull);
        }
        u32 dpad_seen_addr = A_DPAD_WORD + 2 * (s32)g_cur_slot;
        mem_w16(dpad_seen_addr, (u16)(mem_u16(dpad_seen_addr) | (g_cur_buttons & btn::DPad)));
        u16 strike_button = (g_cur_wrestler->flags_hi & flags_hi::StrikeFromA) ? btn::A : btn::B;
        if (g_cur_buttons & strike_button) {
            u32 hold_frames_addr = A_STRIKE_HOLD_FRAMES + 2 * (s32)g_cur_slot;
            mem_w16(hold_frames_addr, (u16)(mem_s16(hold_frames_addr) + 1));
            if (!(mem_s16(hold_frames_addr) < 8)) {
                if (g_cur_wrestler->flags_hi & flags_hi::HoldingWeapon)
                    wrestler_set_state_now(g_cur_wrestler, state::WeaponSwingHard);  // 0x22
                else
                    wrestler_set_state_now(g_cur_wrestler, state::StrongStrike);  // 0x1E
            }
            return;
        }
        if (g_cur_wrestler->flags_hi & flags_hi::HoldingWeapon) {
            wrestler_set_state_now(g_cur_wrestler, state::WeaponSwingLight);  // 0x21
            return;
        }
        // The opponent is running (flags_hi mask 0).
        if (g_cur_opponent->flags_lo & flags_lo::Running) {
            wrestler_set_state_now(g_cur_wrestler, state::StrikeAtRunner);  // 0x1F
            return;
        }
        s16 move_id = (g_cur_wrestler->flags_hi & flags_hi::StrikeFromA) ? 0 : 118;
        if (95.0 < (f64)mem_f32(A_OPP_DISTANCE))  // f64 at 0x800E8C10
            move_id = (s16)(move_id + 2);
        if (mem_u16(A_DPAD_WORD + 2 * (s32)g_cur_slot) != 0)
            move_id = (s16)(move_id + 1);
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move_id);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2: {
        s8 target = (s8)strike_hit_test(g_cur_wrestler, 1);
        if (target != -1) {
            g_cur_wrestler->state_step++;
            if ((u32)target >= 4) WT_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(g_cur_wrestler, &g_wrestlers[target], 1);
        }
    }
        [[fallthrough]];
    case 3:
        wrestler_push_apart(g_cur_wrestler, 0, -1, 1);
        strike_keep_in_bounds(g_cur_wrestler);
        if (g_cur_wrestler->anim_frames_left == 1) {
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        }
        return;
    default:
        return;
    }
}

// N64 0x800A2400: the animation id of part `part` of w's current move: the move's first animation index
// (s16 g_move_anim_first by move_num) plus part, looked up in w's move set's animation list
// (A_MOVE_ANIMS + 8, 0x4D0 bytes a set, the set being move_slot), plus 3458 (0xD82).
// Revenge: move_anim_id (0x800D5438). The index table is s16 here (u16 there), the list entry is read as s16
// (u16 there), the sets are 0x4D0 bytes at 0x800F1F68 (1536 at 0x8007C5B8) and the offset is 3458 (4363).
s16 move_anim_id(Wrestler *w, s16 part) {
    s16 index = (s16)(mem_s16(A_MOVE_ANIM_FIRST + 2 * (s32)w->move_num) + part);  // sp+4
    s8 moveset = w->move_slot;  // lb at +0x370
    s16 anim = (s16)(mem_s16(A_MOVE_ANIMS + 8 + 0x4D0 * (s32)moveset + 2 * (s32)index) + 3458);  // sp+6
    return anim;
}

// N64 0x800A63F8: sets w's current move: move_slot (+0x370) = slot and move_num (+0x372) = move, then unpacks
// the move's 24-byte record from the move sets (A_MOVESET_MOVES + 8 + move_slot * 5336 + move * 24) into
// move_params (+0x378) and move (+0x398).
// Revenge: wrestler_start_move (0x800A7C40). The records are the per-slot move-set file at 0x800F32A0 (5336 bytes
// per slot, records from +8); there is no favourite-move flag (Revenge sets flags_hi 0x40000000 from the move's
// flag 0x8000 for moves below 239): the function ends after the unpack.
void wrestler_start_move(Wrestler *w, s8 slot, s16 move) {
    w->move_slot = slot;  // sb +0x370
    w->move_num = move;   // sh +0x372
    // move_slot is read back with lb; the move from the argument (lh).
    move_record_unpack(w->move_params,
                       A_MOVESETS + (u32)((s32)w->move_slot * 5336 + (s32)move * 24) + 8u);
}

// N64 0x800A7018: puts the receiver def in the move statistics category of att's strike (att's move_num +0x372).
// - The category: slots 118-121 -> 33, 123/124 -> 34, 125/126/128 -> 35, anything else (122, 127, other moves)
//   -> 58 (none); stored in def's stat_category (+0x374).
// - For a tracked category, word 0 of it in g_move_stats[def's slot] counts one more unless it is -1.
void strike_stat_count(Wrestler *att, Wrestler *def) {
    s16 category;  // sp+6
    switch (att->move_num) {  // jump table 0x800E8214
    case 118:
    case 119:
    case 120:
    case 121:
        category = 33;
        break;
    case 123:
    case 124:
        category = 34;
        break;
    case 125:
    case 126:
    case 128:
        category = 35;
        break;
    default:  // 122, 127 and everything outside 118..128
        category = 58;
        break;
    }
    def->stat_category = category;  // sh +0x374
    if (category == 58)
        return;
    u32 counter = A_MOVE_STATS + 464u * (u32)(s32)def->slot + 8u * (u32)(s32)category;
    if (mem_u32(counter) != 0xFFFFFFFFu)  // sltiu -1
        mem_w32(counter, mem_u32(counter) + 1);
}

// N64 0x800A7944: after a move, puts the wrestler in the state its animation ends in.
// Revenge: wrestler_settle_pose (0x800A8D8C).
// - The pose is read unsigned and the table has 29 entries (0-28, Revenge 0-32).
// - The corner slump is a wrestler_set_state call (inlined in Revenge).
// - The bits are flags_hi 0x80000 (on g_cur_wrestler, as in Revenge) and flags_lo 0x8000 (face down).
// - Otherwise no difference found.
// Steps:
// - AnimPlayer byte 6 (location) 5: slumped in the corner (0x13) at step 2, done.
// - Otherwise copies the end pose (AnimPlayer byte 7) to end_pose and picks the state by it, run this frame:
// - Pose 0 / 1: g_cur_wrestler's flags_hi 0x80000 set, state 0x27; 2: 0x2A; 3: 0x29; 4 / 5: standing; 6 and
//   above 28: nothing.
// - Pose 7-28: lying (0x28); odd clears flags_lo 0x8000, even sets it.
void wrestler_settle_pose(Wrestler *w) {
    if (w->anim_player[6] == 5) {  // +0x35E, read with lbu
        wrestler_set_state(w, state::SlumpedInCorner);  // 0x13
        w->state_step = 2;
        return;
    }
    w->end_pose = w->anim_player[7];  // +0x35F: the end pose
    switch ((u8)w->end_pose) {  // lbu; jump table 0x800E8264, < 29 unsigned
    case 0:
    case 1:
        g_cur_wrestler->flags_hi |= flags_hi::SettleGetUp;  // (64-bit or: hi 0x80000, lo 0), read through 0x800F1670
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        break;
    case 2:
        wrestler_set_state_now(w, state::OffBalance);  // 0x2A
        break;
    case 3:
        wrestler_set_state_now(w, state::Dazed);  // 0x29
        break;
    case 4:
    case 5:
        wrestler_set_state_now(w, state::Standing);  // 0x01
        break;
    case 7: case 9: case 11: case 13: case 15: case 17: case 19: case 21: case 23: case 25: case 27:
        w->flags_lo &= (u32)~flags_lo::FaceDown;  // face down off (64-bit and: hi -1)
        wrestler_set_state_now(w, state::LyingDown);  // 0x28
        break;
    case 8: case 10: case 12: case 14: case 16: case 18: case 20: case 22: case 24: case 26: case 28:
        w->flags_lo |= flags_lo::FaceDown;  // (64-bit or: hi 0)
        wrestler_set_state_now(w, state::LyingDown);  // 0x28
        break;
    default:  // 6, and 29 and above
        break;
    }
}

// N64 0x800A9858: handler of state 0x07 (running attack): calls its body.
// Revenge: state_07_running_shoulder_block (0x8009F73C). No difference found.
void state_07_running_shoulder_block() {
    state_07_running_shoulder_block_body();
}

// N64 0x800AA5EC: handler of state 0x15 (corner counter after a whip): calls its body.
// Revenge: state_16_corner_rebound_strike (0x800A0194). No difference found.
void state_15_corner_rebound_strike() {
    state_15_corner_rebound_strike_body();
}

// N64 0x800AB198: handler of state 0x1E (strong strike): calls its body.
// Revenge: state_1F_strong_strike (0x800A1588). No difference found.
void state_1E_strong_strike() {
    state_1E_strong_strike_body();
}

// N64 0x800AB1C0: handler of state 0x1F (strike at a runner): calls its body.
// Revenge: state_20_strike_at_runner (0x800A15A4). No difference found.
void state_1F_strike_at_runner() {
    state_1F_strike_at_runner_body();
}

// N64 0x800AB238: handler of state 0x24 (hit reaction): calls its body.
// Revenge: state_28_knocked_down (0x800A1630). No difference found.
void state_24_knocked_down() {
    state_24_knocked_down_body();
}

// N64 0x800B9E44: the cover, on C-down from standing (input_run, no d-pad held) or from the crouch after getting up
// (state_3B_crouch_after_get_up_body, any d-pad). Revenge: cover_try (0x800E0420). With both in the ring
// and the opponent lying within its body_radius_toward + 90 of `distance`, and not busy, starts the cover pair
// (0x2F / 0x30). Returns 1 when it did.
// - Both have flags_lo 0x04 (ring).
// - `distance` < body_radius_toward(&o->pos, &w->point_120, o->facing) + 90.0 (f64).
// - o has flags_lo 0x10000 (? lying) and not flags_hi 0x04 (? busy).
// - w: flags_hi 0x01000000 off, flags_hi 0x04 and flags_lo 0x06000000 on; o: flags_hi 0x04 and flags_lo
//   0x02000000 on; states 0x2F / 0x30; w->pair_slot, o->pair_other and o->opponent link the pair.
// Revenge: cover_try (0x800E0420).
s32 cover_try(Wrestler *w, Wrestler *o, f32 distance) {
    // 64-bit flag tests throughout: the other half is masked with 0.
    if (!(w->flags_lo & o->flags_lo & flags_lo::InRing))  // both in the ring
        return 0;
    f32 body_dist = body_radius_toward(&o->pos, &w->point_120, o->facing);
    if (!((f64)distance < (f64)body_dist + 90.0))  // f64 at 0x800E8600
        return 0;
    if (!(o->flags_lo & flags_lo::Down))  // lying
        return 0;
    if (o->flags_hi & flags_hi::Busy)  // busy
        return 0;
    w->flags_hi &= ~(u32)flags_hi::FromCrouch;  // the original also ands flags_lo with -1
    w->flags_hi |= flags_hi::Busy;
    w->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
    o->flags_hi |= flags_hi::Busy;
    o->flags_lo |= flags_lo::Updated;
    wrestler_set_state(w, state::CoverFromStanding);  // 0x2F
    wrestler_set_state(o, state::PinStartDefender);   // 0x30
    w->pair_slot = o->slot;
    o->pair_other = w->slot;
    o->opponent = w->slot;
    return 1;
}

// N64 0x800BA448: B held from standing (1 when it acted). `toward` is the RDRAM record of the opponent at
// 0x800F0720 (distance at +4).
// Revenge: input_b (0x800DF99C). Here:
// - The ground attack needs only the reach, body_radius_toward + 90 from the opponent's point_120 (Revenge
//   + 100, then lying_anim_check and a facing within 341).
// - No break-up of a pin or hold (Revenge's 0x25).
// - The bit B clears (a strike started with A) is flags_hi 0x200000 (Revenge 0x1000000).
// - Always: flags_hi 0x80 cleared.
// - B held: flags_hi 0x200000 cleared. In the ring or on the floor (flags_lo 0x14): an opponent lying
//   (flags_lo 0x10000) within its body_radius_toward + 90 and sharing the ring (0x04) or the floor (0x10):
//   the weapon ground attack 0x23 with flags_hi 0x2000 (? weapon held), else the bare-handed one 0x4E.
//   Otherwise the strike 0x1D, with flags_hi 0x80 set when w was in state 0x16 / 0x17 (taunting).
// - On the apron (flags_lo 0x08): apron_strike_start.
s32 input_strike(Wrestler *w, Wrestler *o, u16 held, u32 toward) {
    w->flags_hi &= ~(u32)flags_hi::FromTaunt;  // the original also ands flags_lo with -1
    if (!(held & btn::B))
        return 0;
    w->flags_hi &= ~(u32)flags_hi::StrikeFromA;  // the original also ands flags_lo with -1
    // 64-bit flag tests throughout: the other half is masked with 0.
    if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) {  // in the ring or on the floor
        if (o->flags_lo & flags_lo::Down) {  // lying
            // from the opponent's point_120 here (not its pos)
            f32 body_dist = body_radius_toward(&o->point_120, &w->point_120, o->facing);
            if ((f64)mem_f32(toward + 4) < (f64)body_dist + 90.0) {  // f64 at 0x800E8610
                u32 shared = w->flags_lo & o->flags_lo;
                // both in the ring or both on the floor
                if ((shared & flags_lo::InRing) || (shared & flags_lo::OnFloor)) {
                    if (w->flags_hi & flags_hi::HoldingWeapon)  // holding a weapon
                        wrestler_set_state_now(w, state::WeaponGroundAttack);  // 0x23
                    else
                        wrestler_set_state_now(w, state::BareHandedGroundAttack);  // 0x4E
                    return 1;
                }
            }
        }
        if (w->state == state::Taunt || w->state == state::SpecialPose)  // 0x16 / 0x17
            w->flags_hi |= flags_hi::FromTaunt;  // struck out of a taunt; the original also ors 0 into flags_lo
        wrestler_set_state_now(w, state::Strike);  // 0x1D
        return 1;
    }
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        apron_strike_start(w, o, held, toward);
        return 1;
    }
    return 0;
}

// N64 0x800BA694: a strike at the opponent across the ropes from the apron: the state by the d-pad or by
// where the opponent is. `rec` is the RDRAM record 0x800F0720 (its +12: the angle toward the opponent).
// Revenge: apron_strike_start (0x800DFC8C). Numbers only: states 0x1A / 0x1B / 0x1C, places flags_lo
// 0x04 / 0x10 / 0x08, the turn bit flags_hi 0x20, tables 0x800E7078 / 0x800E7070.
// - The side's bit in 0x800E7078 in buttons: state 0x1A; its bit in 0x800E7070: state 0x1B.
// - Else the opponent in the ring: 0x1A; on the floor: 0x1B; on the apron: flags_hi 0x20 cleared, set
//   when angle_diff(facing, the angle toward the opponent) is not positive, and state 0x1C.
void apron_strike_start(Wrestler *w, Wrestler *o, u16 buttons, u32 rec) {
    // 0x800E7078 / 0x800E7070: u16 per side (ring_zone), the d-pad bits toward / away from the ring.
    if (mem_u16(A_SIDE_IN_DPAD + (u32)((s32)w->ring_zone * 2)) & buttons) {
        wrestler_set_state_now(w, state::ApronStrikeIntoRing);  // 0x1A
        return;
    }
    if (mem_u16(A_SIDE_DPAD + (u32)((s32)w->ring_zone * 2)) & buttons) {
        wrestler_set_state_now(w, state::ApronStrikeDownToFloor);  // 0x1B
        return;
    }
    // The original also tests flags_hi & 0 (never set) with each flags_lo test.
    if (o->flags_lo & flags_lo::InRing) {  // opponent in the ring
        wrestler_set_state_now(w, state::ApronStrikeIntoRing);  // 0x1A
        return;
    }
    if (o->flags_lo & flags_lo::OnFloor) {  // opponent on the floor
        wrestler_set_state_now(w, state::ApronStrikeDownToFloor);  // 0x1B
        return;
    }
    if (!(o->flags_lo & flags_lo::OnApron))  // opponent on the apron
        return;
    w->flags_hi &= ~(u32)flags_hi::CounterClockwise;  // the original also ands flags_lo with -1
    s32 turn = angle_diff(w->facing, mem_s32(rec + 12));  // sp+28
    if (turn <= 0)
        w->flags_hi |= flags_hi::CounterClockwise;  // the original also ors 0 into flags_lo
    wrestler_set_state_now(w, state::ApronStrikeAlongApron);  // 0x1C
}

// N64 0x800BAA0C: the ground grapple on a lying opponent within reach. Returns 1 when it starts.
// Revenge: input_stir (0x800E0088). What differs: no buttons argument, so no A+B side 16 while SPECIAL; the
// reach is body + 90.0 (Revenge 100.0) and comes before the busy test; the wrestler's header trait 0x2 always
// forbids it (Revenge: a noncombatant needs a d-pad direction); the pair's flags and links are set here
// (Revenge's wrestler_pair_set_state_move): states 0x33 / 0x34.
// - The opponent has flags_lo 0x10000 (? lying) and `distance` < body_radius_toward + 90.0.
// - Not o->flags_hi 0x04; both share flags_lo 0x04 (ring) or 0x10 (floor); not header trait 0x2.
// - w: flags_hi 0x01000000 off, flags_hi 0x04 and flags_lo 0x06000000 on; o: flags_hi 0x04 and
//   flags_lo 0x02000000 on; states 0x33 / 0x34; the pair links; ground_side 0.
s32 input_stir(Wrestler *w, Wrestler *o, f32 distance) {
    if (!(o->flags_lo & flags_lo::Down))  // (the flags_hi half is 0)
        return 0;
    f32 body_dist = body_radius_toward(&o->pos, &w->point_120, o->facing);
    if (!((f64)distance < (f64)body_dist + 90.0))  // 0x800E8618 = f64 90.0
        return 0;
    if (o->flags_hi & flags_hi::Busy)  // (the flags_lo half is 0)
        return 0;
    u32 shared_flags = w->flags_lo & o->flags_lo;
    // a place both share: ring or floor (the flags_hi half is 0)
    if (!(shared_flags & flags_lo::InRing) && !(shared_flags & flags_lo::OnFloor))
        return 0;
    // attrs holds the N64 address of the move-set header; its traits word at +0x1C
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x2)
        return 0;
    w->flags_hi &= ~(u32)flags_hi::FromCrouch;  // the original also ands flags_lo with -1
    w->flags_hi |= flags_hi::Busy;
    w->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
    o->flags_hi |= flags_hi::Busy;
    o->flags_lo |= flags_lo::Updated;
    wrestler_set_state(w, state::GroundGrappleAttacker);  // 0x33
    wrestler_set_state(o, state::GroundGrappleDefender);  // 0x34
    w->pair_slot = o->slot;
    o->opponent = w->slot;
    o->pair_other = w->slot;
    w->ground_side = 0;
    return 1;
}

// N64 0x800C0E10: whether a wrestler pushed into the ropes falls over them. `dpad` is not the held pad: it is the
// sides keep_in_bounds pushed him off, as d-pad bits. He must face that side when hit from behind, else have his
// back to it: then dir = that side and it returns 1, else 0 (dir untouched).
// Revenge: knockdown_dir_from_zone (0x800C2634). The near-facing test is hit_flags bit 0x800 (Revenge 0x1000);
// the side angles are at 0x800E7030; it returns s32. No other difference found.
// - A diagonal (dpad_diagonal_quadrant not -1): 0x900 / 0x500 / 0x600 / 0xA00 give sides 0-3, moved on to
//   the next side when |angle_diff(the side's angle, facing)| is 513..1535. Otherwise the straight
//   0x800 / 0x100 / 0x400 / 0x200 give sides 0-3.
// - With hit_flags 0x800 the side must be within 226 of the facing; without it, at least 1821 from it.
s32 knockdown_dir_from_zone(Wrestler *w, u16 dpad) {
    // ? The side is a stack local the original never initialises: a d-pad value matching none of the listed
    // ones uses whatever the stack held. The decomp starts at 0.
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
        // 0x800E7030: s32 angle per side
        s32 gap = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)side), w->facing));
        if (gap >= 513 && gap < 1536)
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
    s32 gap = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)side), w->facing));
    if (((w->hit_flags & hit_flags::FromBehind) && gap < 227) || (!(w->hit_flags & hit_flags::FromBehind) && !(gap < 1821))) {
        w->dir = side;
        return 1;
    }
    return 0;
}

// N64 0x800CA318: fills out[0..3] with the slots a strike or grab of `kind` can reach (-1 for none): every other
// filled slot that is in the kind's state, or whose flags_hi has none of the kind's exclude bits, flags_lo none of
// its exclude bits, and the flags have one of its require bits. Kind 0 (grapples) skips the tag partner in a
// two-team match. Then the opponent, when listed, is swapped to out[0].
// Revenge: hit_candidates (0x800C357C). Kinds run 0..16 (Revenge 0..21, with other numbers per mask set); the
// masks are this game's; kind 0's partner skip only applies when g_match_type has 0x200 (two teams); there is no
// kind with require bits in flags_hi (Revenge's 20).
// - Kind 0 by grapple_flags: 0x4 (catch runner): exclude hi 0x80C / lo 0x8 (apron), require lo 0x4000 (running);
//   0x2000 (apron reach): exclude 0x80C / 0x18 (apron, floor), require any lo; else exclude 0x80C /
//   (flags_lo 0x4 in ring ? 0x10 floor : 0), require any lo, or state 0x3F.
// - Kinds 5, 6, 7, 10 by anim_frame against the bytes +0x360 / +0x361: inside [+0x360, +0x361) as kind 1;
//   at +0x361 as kind 2; otherwise none (returns with out all -1).
void hit_candidates(Wrestler *w, s16 kind, s8 *out) {
    for (s8 i = 0; i < 4; i++)
        out[i] = -1;
    u32 need_hi;     // sp+0
    u32 need_lo;     // sp+4
    u32 excl_hi;     // sp+8
    u32 excl_lo;     // sp+12
    s16 want_state;  // sp+18
    switch (kind) {  // jump table 0x800E8A5C
    case 0:
        if (w->grapple_flags & grapple_flags::Grab) {  // catch runner
            excl_hi = 0x80C;  // InHold | 0x8 (unnamed) | Busy
            excl_lo = flags_lo::OnApron;
            need_hi = 0;
            need_lo = flags_lo::Running;
            want_state = -1;
        } else if (w->grapple_flags & grapple_flags::FromApron) {  // apron reach
            excl_hi = 0x80C;
            excl_lo = (flags_lo::OnApron | flags_lo::OnFloor);
            need_hi = 0;
            need_lo = 0xFFFFFFFFu;
            want_state = -1;
        } else {
            // The original also tests flags_hi & 0 (never set).
            if (w->flags_lo & flags_lo::InRing) {  // in the ring
                excl_hi = 0x80C;
                excl_lo = flags_lo::OnFloor;
                need_hi = 0;
                need_lo = 0xFFFFFFFFu;
                want_state = state::LockupDefender;  // 0x3F
            } else {
                excl_hi = 0x80C;
                excl_lo = 0;
                need_hi = 0;
                need_lo = 0xFFFFFFFFu;
                want_state = state::LockupDefender;  // 0x3F
            }
        }
        break;
    case 1:
    case 3:
    case 8:
    case 11:
        excl_hi = (flags_hi::Aerial | flags_hi::Busy);
        excl_lo = flags_lo::Down;  // lying
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 2:
    case 4:
    case 9:
    case 12:
        excl_hi = (flags_hi::Aerial | flags_hi::Busy);
        excl_lo = 0;
        need_hi = 0;
        need_lo = flags_lo::Down;  // lying
        want_state = -1;
        break;
    case 5:
    case 6:
    case 7:
    case 10:
        // +0x360 / +0x361: AnimPlayer.hit_start / hit_end (lbu), the strike's hit window.
        if (!(w->anim_frame < (s32)w->anim_player[ap::HitStart]) && w->anim_frame < (s32)w->anim_player[ap::HitEnd]) {
            excl_hi = (flags_hi::Aerial | flags_hi::Busy);
            excl_lo = flags_lo::Down;  // lying
            need_hi = 0;
            need_lo = 0xFFFFFFFFu;
            want_state = -1;
        } else if (w->anim_frame == (s32)w->anim_player[ap::HitEnd]) {
            excl_hi = (flags_hi::Aerial | flags_hi::Busy);
            excl_lo = 0;
            need_hi = 0;
            need_lo = flags_lo::Down;  // lying
            want_state = -1;
        } else {
            return;
        }
        break;
    case 13:
        excl_hi = (flags_hi::Aerial | flags_hi::Busy);
        excl_lo = 0;
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = state::CarryDefender;  // 0x67
        break;
    case 14:
        excl_hi = (flags_hi::Aerial | flags_hi::Busy);
        excl_lo = (flags_lo::OnApron | flags_lo::OnFloor);
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 15:
        excl_hi = (flags_hi::Aerial | flags_hi::Busy);
        excl_lo = (flags_lo::InRing | flags_lo::OnFloor);
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 16:
        excl_hi = (flags_hi::Aerial | flags_hi::Busy);
        excl_lo = (flags_lo::InRing | flags_lo::OnApron);
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    default:
        // ? kind outside 0..16: the original goes on with the masks and the state (stack slots) unset.
        WT_UNDECOMPILED("hit_candidates: kind outside 0..16 leaves the masks unset");
    }
    s8 n = 0;  // sp+22
    for (s8 j = 0; j < 4; j++) {  // sp+23
        if (j == w->slot)
            continue;
        Wrestler *other = &g_wrestlers[j];
        if (other->roster_id == -1)  // no wrestler in this slot
            continue;
        if (other->state != want_state) {
            u32 other_hi = other->flags_hi;
            u32 other_lo = other->flags_lo;
            if (other_hi & excl_hi)
                continue;
            if (other_lo & excl_lo)
                continue;
            if (!(other_hi & need_hi) && !(other_lo & need_lo))
                continue;
        }
        // Grapples skip the tag partner in a two-team match (g_match_type 0x200, lhu).
        if (kind == 0 && (mem_u16(A_MATCH_TYPE) & match_type::Tag) && j == w->partner)
            continue;
        out[n] = j;
        n++;
    }
    // The opponent to the front. At most three slots are listed (never w's own), so out[3] stops the scan.
    s8 i = 0;  // sp+23 again
    if (out[i] == -1)
        return;
    do {
        if (out[i] == w->opponent) {
            if (i != 0) {
                s8 first = out[0];  // sp+21
                out[0] = out[i];
                out[i] = first;
            }
            return;
        }
        i++;
    } while (out[i] != -1);
}

// N64 0x800CA9B0: applies a strike from att to def with hit bits `hit_bits` and picks def's reaction:
// breaks up a pin or hold def is in, lets a block / dazed def counter, keeps a blocker in the block-hit
// state, or sets reaction bits in def->hit_flags (from random rolls, or a weighted table by health band and
// hits in a row) and puts def in state 0x24 (hit reaction).
// Revenge: strike_land (0x800C3A78). Same job, different code:
// - No flags_hi hold test at the top (a switch on def's state 0x31-0x38 sets state_flags 0x10 on def or on
//   its opponent instead, ending the pin or hold).
// - att->hits_taken and def->pair_other are set first.
// - The opponent link is kept only in a two-team match (g_match_type 0x200).
// - No relative_facing (hit_side_check(def, att) instead); flags_lo 0x800000 adds hit_flags 0x800.
// - strike_stat_count (the receiver's statistics) is called before the state switch; Revenge has no such call.
//   It and move_use_count are skipped for hit_flags 0x200 (Revenge always counts the use).
// - State 0x66 has a case of its own. Of the states that can counter without blocking only 0x29 is left, through
//   chance_roll 15 + block_counter (Revenge's 0x2D-0x2F: a timed press).
// - The flags_lo 0x8 branch rolls rand_pool_next against 700 / 800 instead of chance_check.
// - The table pick has Revenge's five groups (hit_flags 0x40, flags_lo 0x4000, states 0x2A, 0x29, others) but
//   only sets bits 0x2000 / 0x4000 / 0x8000.
// - Every reaction ends in state 0x24 through wrestler_set_state_free_now.
// Steps:
// - att->hits_taken = 0; def->pair_other = att's slot.
// - def in 0x31 / 0x35 / 0x37: def->state_flags |= 0x10, done; in 0x32 / 0x36 / 0x38: the same on
//   g_wrestlers[def->opponent], done.
// - def->opponent = att's slot unless a two-team match where att's partner is def; def->hit_flags =
//   hit_bits; weapon_drop(def); hit_side_check(def, att); flags_lo 0x800000 adds hit_flags 0x800; att's
//   hit_reaction (move_params[0xF]) adds 0x800000 / 0x1000000 / 0x2000000.
// - Unless hit_flags 0x200: strike_stat_count(att, def).
// - By def's state: 0x66: state_flags |= 4, done. 0x13 at step 3: hit_flags 0x1000. 0x16: spirit -10.
//   0x29: may counter (done). 0x39: may counter (done), else state 0x3A (done) unless flags_lo 0x800000.
//   0x3A: done unless hit_flags 0x200 or flags_lo 0x800000.
// - Unless hit_flags 0x200: move_use_count(att).
// - flags_lo 0x8: reaction bits 0x80000 / 0x100000 / 0x200000 from hit_flags and two rolls; state 0x24.
// - Else move_aftermath_check(att, def, 0) may end it; def->hits_taken + 1 (4 at most);
//   hits_taken_decay(def, 0); derived bits 0x20000 / 0x10000 / 0x40000 / 0x8000, or a weighted pick of
//   0x2000 / 0x4000 / 0x8000 / none; state 0x24.
void strike_land(Wrestler *att, Wrestler *def, u32 hit_bits) {
    att->hits_taken = 0;
    def->pair_other = att->slot;  // lb
    switch (def->state) {  // lh
    case state::PinAttacker:          // 0x31
    case state::GroundHoldAttacker:   // 0x35
    case state::PinFromMoveAttacker:  // 0x37
        def->state_flags |= state_flags::BrokenUp;  // break the pin / hold up
        return;
    case state::PinDefender:          // 0x32
    case state::GroundHoldDefender:   // 0x36
    case state::PinFromMoveDefender:  // 0x38
        // The original does not check the index.
        if ((u32)def->opponent >= 4) WT_UNDECOMPILED("g_wrestlers[def->opponent] out of range");
        g_wrestlers[def->opponent].state_flags |= state_flags::BrokenUp;  // break the pin / hold up, on the attacker
        return;
    default:
        break;
    }
    if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag) || att->partner != def->slot)  // two teams
        def->opponent = att->slot;
    def->hit_flags = hit_bits;
    weapon_drop(def);
    hit_side_check(def, att);
    if (def->flags_lo & flags_lo::FromBehind)
        def->hit_flags |= hit_flags::FromBehind;
    switch (att->move_params[0xF]) {  // MoveParams.hit_reaction, lbu
    case 0:
    case 1:
        def->hit_flags |= hit_flags::Reaction01;
        break;
    case 2:
    case 5:
        def->hit_flags |= hit_flags::Reaction2;
        break;
    case 3:
    case 4:
        def->hit_flags |= hit_flags::Reaction3;
        break;
    default:
        break;
    }
    if (!(def->hit_flags & hit_flags::WeaponSwing))
        strike_stat_count(att, def);  // the receiver's move statistics
    s16 def_state = def->state;  // lh
    if (def_state >= 59) {
        if (def_state == state::CarryAttacker) {  // 0x66
            def->state_flags |= 4;  // ?
            return;
        }
    } else {
        switch (def_state) {
        case state::SlumpedInCorner:  // 0x13
            if (def->state_step == 3)
                def->hit_flags |= hit_flags::CornerSlumped;  // hit while slumped in the corner
            break;
        case state::Taunt:  // 0x16
            wrestler_add_spirit(def, -10);
            break;
        case state::Dazed:  // 0x29
            if (!(def->hit_flags & hit_flags::WeaponSwing) && (def->state_flags & 2) && chance_roll(def, nullptr, 15) &&
                block_counter(def, att))
                return;
            break;
        case state::Blocking:  // 0x39
            if (def->hit_flags & hit_flags::WeaponSwing)
                break;
            if (block_counter(def, att))
                return;
            if (def->flags_lo & flags_lo::FromBehind)
                break;
            wrestler_set_state_now(def, state::BlockHit);  // 0x3A
            return;
        case state::BlockHit:  // 0x3A
            if (def->hit_flags & hit_flags::WeaponSwing)
                break;
            if (def->flags_lo & flags_lo::FromBehind)
                break;
            return;
        default:
            break;
        }
    }
    if (!(def->hit_flags & hit_flags::WeaponSwing))
        move_use_count(att);
    s16 roll;
    if (def->flags_lo & flags_lo::OnApron) {  // Revenge's apron branch (its flags_lo 0x80)
        if (def->hit_flags & hit_flags::Weak) {
            roll = rand_pool_next();
            if (roll < 701)
                def->hit_flags |= hit_flags::ApronFall;
            else
                def->hit_flags |= hit_flags::OffApron;
        }
        if (def->hit_flags & (hit_flags::ApronIntoRing | hit_flags::ApronToFloor | hit_flags::ApronAlong)) {
            roll = rand_pool_next();
            if (roll < 801)
                def->hit_flags |= hit_flags::ApronFall;
            else
                def->hit_flags |= hit_flags::OffApronByRunner;
        }
        if (def->hit_flags & (hit_flags::Strong | hit_flags::AtRunner | hit_flags::WeaponSwing))
            def->hit_flags |= hit_flags::OffApron;
        if (def->hit_flags & (hit_flags::ShoulderBlock | hit_flags::RunningAtWhippedOrSlumped))
            def->hit_flags |= hit_flags::OffApronByRunner;
        if (def->hit_flags & hit_flags::GetupAttack)
            def->hit_flags |= hit_flags::OffApron;
        wrestler_set_state_free_now(def, state::KnockedDown);  // 0x24
        return;
    }
    if (move_aftermath_check(att, def, 0) != 0)
        return;
    def->hits_taken = (s8)(def->hits_taken + 1);
    if (def->hits_taken >= 5)  // lb
        def->hits_taken = 4;
    hits_taken_decay(def, 0);
    u32 hit_bits_now = def->hit_flags;
    if ((hit_bits_now & hit_flags::RunningAtWhippedOrSlumped) && (hit_bits_now & hit_flags::CornerSlumped))
        def->hit_flags |= hit_flags::CornerRunHit;
    hit_bits_now = def->hit_flags;
    if ((hit_bits_now & hit_flags::ShoulderBlock) && !(hit_bits_now & hit_flags::FromBehind))
        def->hit_flags |= hit_flags::RunningStrikeFront;
    if (def->hit_flags & hit_flags::CornerRunHit) {
        // (nothing more)
    } else if (def->hit_flags & hit_flags::CornerSlumped) {
        def->hit_flags |= hit_flags::CornerKnockdown;
    } else if (def->hit_flags & hit_flags::RunningStrikeFront) {
        // (nothing more)
    } else if (def->hit_flags & (hit_flags::ShoulderBlock | hit_flags::RunningAtWhippedOrSlumped | hit_flags::GetupAttack)) {
        def->hit_flags |= hit_flags::KnockedDown;
    } else {
        // def's health band: the first s16 threshold at 0x800E79B4 it is not below (4: none).
        s16 health = wrestler_health_eff(def);
        s16 band = 0;
        for (;;) {
            if (!(health < mem_s16(0x800E79B4u + 2u * (u32)(s32)band)))
                break;
            band = (s16)(band + 1);
            if (!(band < 4))
                break;
        }
        // The weight table: two s16 weights (picks 0 and 1) that add up to 1000, per band in most cases.
        u32 table;
        if (def->hit_flags & hit_flags::ApronToFloor) {
            table = 0x800E7A94u + 4u * (u32)(s32)band;
        } else if (def->flags_lo & flags_lo::Running) {
            if (def->hit_flags & (hit_flags::Strong | hit_flags::WeaponSwing))
                table = 0x800E7A24u + 4u * (u32)(s32)band;
            else if (def->hit_flags & hit_flags::AtRunner)
                table = 0x800E7A34u;
            else if (def->hit_flags & hit_flags::Weak)
                table = 0x800E7A14u + 4u * (u32)(s32)band;
            else
                table = 0x800E7A38u;
        } else if (def->state == state::OffBalance) {  // 0x2A
            if (def->hit_flags & (hit_flags::Strong | hit_flags::WeaponSwing))
                table = 0x800E7A4Cu + 4u * (u32)(s32)band;
            else if (def->hit_flags & hit_flags::AtRunner)
                table = 0x800E7A5Cu;
            else if (def->hit_flags & hit_flags::Weak)
                table = 0x800E7A3Cu + 4u * (u32)(s32)band;
            else
                table = 0x800E7A60u;
        } else if (def->state == state::Dazed) {  // 0x29
            if (def->hit_flags & (hit_flags::Strong | hit_flags::WeaponSwing))
                table = 0x800E7A7Cu + 4u * (u32)(s32)band;
            else if (def->hit_flags & hit_flags::AtRunner)
                table = 0x800E7A8Cu;
            else if (def->hit_flags & hit_flags::Weak)
                table = 0x800E7A64u + 6u * (u32)(s32)band;  // three weights a band here (picks 0-2)
            else
                table = 0x800E7A90u;
        } else {
            if (def->hit_flags & (hit_flags::Strong | hit_flags::WeaponSwing))
                table = 0x800E79FCu + 4u * (u32)(s32)band;
            else if (def->hit_flags & hit_flags::AtRunner)
                table = 0x800E7A0Cu;
            else if (def->hit_flags & hit_flags::Weak)  // tap strike: by hits in a row (1-4) and health band
                table = A_TAP_REACTION_WEIGHTS + (u32)((s32)def->hits_taken * 16 + (s32)band * 4 - 16);  // lb
            else
                table = 0x800E7A10u;
        }
        // Weighted pick: walk the weights (up to 4), taking each off the roll while it is below it.
        roll = rand_pool_next();
        s16 pick = 0;
        for (;;) {
            if (!(mem_s16(table + 2u * (u32)(s32)pick) < roll))
                break;
            roll = (s16)(roll - mem_s16(table + 2u * (u32)(s32)pick));
            pick = (s16)(pick + 1);
            if (!(pick < 4))
                break;
        }
        if (def->hit_flags & (hit_flags::Strong | hit_flags::AtRunner | hit_flags::WeaponSwing))
            pick = (s16)(pick + 1);
        switch (pick) {
        case 0:
            def->hit_flags |= hit_flags::MoveReaction;
            break;
        case 1:
            def->hit_flags |= hit_flags::KnockedBack;
            break;
        case 2:
            def->hit_flags |= hit_flags::KnockedDown;
            break;
        default:
            break;
        }
    }
    wrestler_set_state_free_now(def, state::KnockedDown);  // 0x24
}

// N64 0x800CB694: a strike by `att` caught by `blocker`'s block in time: when the block began no more than the
// window at 0x800E7950[header byte 0x18] frames ago (count_timer), both are paired and go to the strike
// counter states. Returns 1 when caught, else 0.
// - blocker hit from behind (flags_lo 0x800000): 0. counter_bits cleared. Two teams and att is blocker's
//   partner: 0.
// - att must be in state 7, 0x1B, 0x1E, or 0x1D without header trait bit 1.
// - The window index is header byte 0x18; for att's moves 120 / 121 (without att's trait bit 1) byte 0x19 and
//   counter_bits 0x1 (a far strike). counter_bits gets the bit of att's move: 123 4, 124 8, 125 0x10,
//   126 0x20, 128 0x40, 131 0x80, 5 0x100, 6 0x200.
// - Window: count_timer above it fails; exactly 3 needs chance_check(500).
// - The counter sound 279, move_use_count_strike_total; chance_roll(blocker, -, 11) won sets counter_bits 0x2 and, with
//   none of 0x17C, adds 1 to blocker's g_move_stats word at +0x124 unless it is -1.
// - Both get flags_hi 0x4 and UPDATED (blocker also 0x4000000), are paired, and go to 0x6B / 0x6C (slot 131,
//   blocker's grapple_flags = 0x804000) or 0x51 / 0x52.
// Revenge: strike_counter_check (0x800C41F0).
s32 block_counter(Wrestler *blocker, Wrestler *att) {
    // The original tests the 64-bit flags_hi:flags_lo against 0x800000 (flags_hi & 0 is never set).
    if (blocker->flags_lo & flags_lo::FromBehind)  // BACK_HIT: att is behind the blocker
        return 0;
    blocker->counter_bits = 0;
    if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && blocker->partner == att->slot)  // two teams: partners
        return 0;
    switch (att->state) {
    case state::RunningShoulderBlock:    // 0x07
    case state::ApronStrikeDownToFloor:  // 0x1B
    case state::StrongStrike:            // 0x1E
        break;
    case state::Strike:  // 0x1D
        if (mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & 0x2)  // att's header traits bit 1
            return 0;
        break;
    default:
        return 0;
    }
    s16 move = att->move_num;                // sp+44
    s8 window = mem_s8(blocker->attrs + offsetof(WrestlerAttrs, block_window));  // sp+47: blocker's header byte 0x18
    if (!(mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & 0x2)) {  // att's header traits bit 1
        switch (move) {
        case 120:
        case 121:
            window = mem_s8(blocker->attrs + offsetof(WrestlerAttrs, block_window_far));  // blocker's header byte 0x19
            blocker->counter_bits |= counter_bits::Kick;  // a far strike
            break;
        default:
            break;
        }
    }
    u16 move_bit;  // sp+42
    switch (move) {
    case 5: move_bit = counter_bits::StrongStrike5; break;
    case 6: move_bit = counter_bits::StrongStrike6; break;
    case 123: move_bit = counter_bits::StrongStrike123; break;
    case 124: move_bit = counter_bits::StrongStrike124; break;
    case 125: move_bit = counter_bits::RunningStrike125; break;
    case 126: move_bit = counter_bits::RunningStrike126; break;
    case 128: move_bit = counter_bits::RunningStrike128; break;
    case 131: move_bit = counter_bits::ApronStrike131; break;
    default: move_bit = 0; break;
    }
    blocker->counter_bits |= move_bit;
    // s16 per header byte 0x18 / 0x19 at 0x800E7950: the block's counter window (frames)
    if (mem_s16(A_COUNTER_WINDOWS + 2u * (u32)(s32)window) < blocker->count_timer)
        return 0;
    if (blocker->count_timer == 3 && !chance_check(500))  // the last frame: 50 %
        return 0;
    host_sfx_slot(blocker->slot, 279);  // the counter sound
    move_use_count_strike_total(blocker);
    if (chance_roll(blocker, nullptr, 11)) {
        blocker->counter_bits |= counter_bits::CounterRollWon;  // counter roll won
        if (!(blocker->counter_bits & counter_bits::StrikeBack)) {
            // g_move_stats[slot] (464 bytes per wrestler) +0x124: word 1 of category 36; -1 = not tracked
            u32 stat = A_MOVE_STATS + (u32)((s32)blocker->slot * 464) + 0x124;
            if (mem_u32(stat) < 0xFFFFFFFFu)
                mem_w32(stat, mem_u32(stat) + 1);
        }
    }
    // The original ORs the 64-bit pairs: blocker 0x4:06000000, att 0x4:02000000.
    blocker->flags_hi |= flags_hi::Busy;
    blocker->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);  // UPDATED | pair leader
    att->flags_hi |= flags_hi::Busy;
    att->flags_lo |= flags_lo::Updated;  // UPDATED
    blocker->pair_slot = att->slot;
    blocker->opponent = att->slot;
    att->opponent = blocker->slot;
    att->pair_other = blocker->slot;
    if (blocker->counter_bits & counter_bits::ApronStrike131) {  // slot 131
        // 0x6B (World Tour handler state_6B_grapple_from_floor_attacker)
        wrestler_set_state(blocker, state::GrappleFromFloorAttacker);
        wrestler_set_state(att, state::GrappleFromFloorDefender);      // 0x6C (state_6C_grapple_from_floor_defender)
        blocker->grapple_flags = (grapple_flags::CounterGrab | grapple_flags::FloorToApron);
    } else {
        wrestler_set_state(blocker, state::StrikeCounterAttacker);  // 0x51 (state_51_strike_counter_attacker)
        wrestler_set_state(att, state::StrikeCounterDefender);     // 0x52 (state_52_strike_counter_defender)
    }
    return 1;
}

// N64 0x800CBB88: sets w's side flags toward o (it does not turn).
// - Clears flags_hi 0x20 and flags_lo 0x800000 (BACK_HIT).
// - Sets BACK_HIT when the angle from w's facing to the line from w's joint 1 to o's is 1024 (90 degrees)
//   or more.
// - Sets flags_hi 0x20 when that angle is negative.
// Revenge: wrestler_from_behind_flags (0x800C4548).
void hit_side_check(Wrestler *w, Wrestler *o) {
    // The original ANDs the 64-bit pair with ~0x20:~0x800000.
    w->flags_hi &= ~(u32)flags_hi::CounterClockwise;
    w->flags_lo &= ~(u32)flags_lo::FromBehind;  // BACK_HIT
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;  // sp+48: the angle from w to o
    } toward;       // sp+36: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&w->point_120, &o->point_120, &toward);
    s32 apart = abs_i(angle_diff(w->facing, toward.angle));  // sp+52
    if (apart >= 1024)
        w->flags_lo |= flags_lo::FromBehind;  // BACK_HIT (the original ORs the 64-bit pair; flags_hi unchanged)
    apart = angle_diff(w->facing, toward.angle);
    if (apart < 0)
        w->flags_hi |= flags_hi::CounterClockwise;  // the original also ORs 0 into flags_lo
}

// N64 0x800CC204: keeps a striking wrestler inside its area, by state. Once anim_frame is past the anim player's
// hit_end byte the push back is divided by 4.0 (slower) and all joints count (0xFFFFE), else by 2.0 with joint bits 14.
// - flags_lo 0x10 (LOC_FLOOR): g_cur_wrestler with 2.0, joints 0xFFFFE.
// - States 7, 0x1E-0x20, 0x23, 0x4E, 0x4F: 4.0 / 0xFFFFE past hit_end, else 2.0 / 14.
// - State 0x15: 2.0 / 14 past hit_end only.
// - States 0x1D, 0x21, 0x22: g_cur_wrestler with 2.0 / 14.
void strike_keep_in_bounds(Wrestler *w) {
    // The original tests the 64-bit flags_hi:flags_lo against 0x10 (flags_hi & 0 is never set).
    if (w->flags_lo & flags_lo::OnFloor) {  // LOC_FLOOR
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);  // g_cur_wrestler2, not w
        return;
    }
    switch (w->state) {
    case state::RunningShoulderBlock:              // 0x07
    case state::StrongStrike:                      // 0x1E
    case state::StrikeAtRunner:    // 0x1F
    case state::GetUpAttack:                       // 0x20
    case state::WeaponGroundAttack:                // 0x23
    case state::BareHandedGroundAttack:            // 0x4E
    case state::RunningGroundAttack:               // 0x4F
        if ((s32)w->anim_player[ap::HitEnd] < (s32)w->anim_frame)  // AnimPlayer.hit_end (lbu) < anim_frame (lh)
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        else
            keep_in_bounds_self(w, 2.0f, 0, 14);
        break;
    case state::CornerReboundStrike:  // 0x15
        if ((s32)w->anim_player[ap::HitEnd] < (s32)w->anim_frame)  // AnimPlayer.hit_end
            keep_in_bounds_self(w, 2.0f, 0, 14);
        break;
    case state::Strike:            // 0x1D
    case state::WeaponSwingLight:  // 0x21
    case state::WeaponSwingHard:   // 0x22
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);  // g_cur_wrestler2, not w
        break;
    default:
        break;
    }
}

// N64 0x800CC6D8: body of state 7 (running attack): picks the move, plays it, tests the hit, keeps the runner
// in bounds and ends the state with the animation.
// Revenge: state_07_running_shoulder_block_body (0x800C4C60).
// - Only steps 0-2 (Revenge 0-4, with a step that takes the move from next_slot).
// - Step 0 sets the move and falls through instead of returning; the move goes to the record's own slot (+0x00).
// - The camera-flag test does not need both wrestlers legal.
// - Ends with wrestler_push_apart, strike_keep_in_bounds and state 0x27 at the end of the animation (Revenge's
//   slide / bounds / wrestler_to_recover).
// In order:
// - Step 0: move 128 when the opponent runs (flags_lo 0x4000) with run_flags 0x20 and 0x8, or is in state 0x13;
//   else 125 with run_flags 0x4, 126 without. Its animation (mode 1), move_stat_count. When no slot has flags_hi
//   0x40, flags_hi 0x40 for a runner sharing a place with the opponent (ring with ring / apron, or floor with
//   floor) within 200 and less than 114 off its facing. Step 1.
// - Step 1: ai_learn_strike_reach, strike_hit_test(1): a hit goes to step 2 and strike_land with 16 (move 128)
//   or 8.
// - Step 2 (and after 1): wrestler_push_apart, strike_keep_in_bounds; at the animation's end state 0x27 at once.
void state_07_running_shoulder_block_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        Wrestler *o = g_cur_opponent;
        s16 move;  // sp+68
        bool corner_move = false;
        // The original also tests flags_hi & 0 (never set).
        if (o->flags_lo & flags_lo::Running) {  // running
            u16 run_flags = o->run_flags;  // lhu, read once
            if ((run_flags & run_flags::Whipped) && (run_flags & run_flags::ToCorner))
                corner_move = true;
        }
        if (corner_move || o->state == state::SlumpedInCorner)  // 0x13
            move = 128;
        else if (w->run_flags & run_flags::AtOpponent)  // lhu
            move = 125;
        else
            move = 126;
        wrestler_start_move(w, w->slot, move);  // the slot from the record (lb +0x00), not g_cur_slot
        s16 anim = move_anim_id(w, 0);
        wrestler_set_anim(w, anim, 1);
        move_stat_count(w, nullptr, 0);
        s16 i;  // sp+66
        for (i = 0; i < 4; i = (s16)(i + 1)) {
            Wrestler *other = &g_wrestlers[i];
            if (other->roster_id == -1)  // no wrestler in this slot
                continue;
            if (other->flags_hi & flags_hi::RunStrikeCamera)  // the original also tests flags_lo & 0
                break;
        }
        if (i == 4) {
            bool same_place = false;
            // The original also tests flags_hi & 0 in each of these (never set).
            // w in the ring, o in the ring or on the apron
            if ((w->flags_lo & flags_lo::InRing) && (o->flags_lo & (flags_lo::InRing | flags_lo::OnApron)))
                same_place = true;
            else if ((w->flags_lo & flags_lo::OnFloor) && (o->flags_lo & flags_lo::OnFloor))  // both on the floor
                same_place = true;
            if (same_place) {
                struct {
                    f32 dx;
                    f32 distance;
                    f32 dz;
                    s32 angle;  // sp+52: the angle from the runner to the opponent
                } toward;       // sp+40
                if (xz_within(&w->point_120, &o->point_120, 200.0f, &toward)) {
                    s32 angle_gap = abs_i(angle_diff(w->facing, toward.angle));  // sp+60
                    if (angle_gap < 114)
                        w->flags_hi |= flags_hi::RunStrikeCamera;  // the original also ORs 0 into flags_lo
                }
            }
        }
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        ai_learn_strike_reach(w);
        s8 target = (s8)strike_hit_test(w, 1);  // sp+71
        if (target != -1) {
            w->state_step++;
            // sp+56
            u32 hit_bits = (w->move_num == 128) ? (u32)hit_flags::RunningAtWhippedOrSlumped : (u32)hit_flags::ShoulderBlock;
            // the original does not check
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("strike target slot out of range");
            strike_land(w, &g_wrestlers[target], hit_bits);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_push_apart(w, 0, -1, 1);
        strike_keep_in_bounds(w);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    default:
        return;
    }
}

// N64 0x800CCB44: body of states 0x1A, 0x1B and 0x1C (apron strikes): the move by state, its animation, the hit
// test, and the end of the state with the animation.
// Revenge: state_1B_apron_strike_into_ring_body (0x800C5190).
// - No move_stat_count; animation mode 0 (Revenge 2); no frame-bit clear.
// - Ends with wrestler_push_apart, keep_in_bounds_self(2.0, 0, 14) and state 0x27 at the animation's end
//   (Revenge's slide / bounds / wrestler_to_recover).
// Move, hit kind and hit bits by state as below.
// - Step 0: move 130 (state 0x1A), 131 (0x1B), 133 / 132 (0x1C, with / without flags_hi 0x20); its animation
//   (mode 0); step 1.
// - Step 1: strike_hit_test with 14 / 16 / 15 (states 0x1A / 0x1B / 0x1C); a hit goes to step 2 and strike_land
//   with 32 / 64 / 128.
// - Step 2 (and after 1): wrestler_push_apart, keep_in_bounds_self(2.0, 0, 14); at the animation's end
//   state 0x27 at once.
void state_1A_apron_strike_into_ring_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 move;  // sp+52
        switch (w->state) {
        case state::ApronStrikeIntoRing:  // 0x1A
            move = 130;
            break;
        case state::ApronStrikeDownToFloor:  // 0x1B
            move = 131;
            break;
        case state::ApronStrikeAlongApron:  // 0x1C
            // The original also tests flags_lo & 0 (never set).
            move = (w->flags_hi & flags_hi::CounterClockwise) ? 133 : 132;
            break;
        default:
            // ? The original passes the stack slot sp+52 unset for any other state.
            WT_UNDECOMPILED("state_1A_apron_strike_into_ring_body: move for a state other than 0x1A-0x1C (sp+52 not set)");
        }
        wrestler_start_move(w, g_cur_slot, move);
        s16 anim = move_anim_id(w, 0);
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        s16 kind;  // sp+50
        switch (w->state) {
        case state::ApronStrikeIntoRing:
            kind = 14;
            break;
        case state::ApronStrikeDownToFloor:
            kind = 16;
            break;
        case state::ApronStrikeAlongApron:
            kind = 15;
            break;
        default:
            // ? The original passes the stack slot sp+50 unset for any other state.
            WT_UNDECOMPILED("state_1A_apron_strike_into_ring_body: hit kind for a state other than 0x1A-0x1C (sp+50 not set)");
        }
        s8 target = (s8)strike_hit_test(w, kind);  // sp+55
        if (target != -1) {
            w->state_step++;
            u32 hit_bits;  // sp+44
            switch (w->state) {
            case state::ApronStrikeIntoRing:
                hit_bits = hit_flags::ApronIntoRing;
                break;
            case state::ApronStrikeDownToFloor:
                hit_bits = hit_flags::ApronToFloor;
                break;
            case state::ApronStrikeAlongApron:
                hit_bits = hit_flags::ApronAlong;
                break;
            default:
                // ? The original passes the stack slot sp+44 unset for any other state.
                WT_UNDECOMPILED("state_1A_apron_strike_into_ring_body: hit bits for a state other than 0x1A-0x1C (sp+44 not set)");
            }
            // the original does not check
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("strike target slot out of range");
            strike_land(w, &g_wrestlers[target], hit_bits);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_push_apart(w, 0, -1, 1);
        keep_in_bounds_self(w, 2.0f, 0, 14);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    default:
        return;
    }
}

// N64 0x800CD3D4: body of state 0x1E (strong strike): the move, its animation, the hit test, and the end of the
// state with the animation.
// Revenge: state_1F_strong_strike_body (0x800C5A28). What differs:
// - Moves 5 / 123 (+1 with a d-pad direction in A_DPAD_WORD) instead of 5/6 and 157/159.
// - The steps are a jump table on the step read with lhu; no frame-bit clear.
// - Ends with wrestler_push_apart, strike_keep_in_bounds and state 0x27 when one animation frame is left
//   (== 1, not <= 0) instead of Revenge's slide / bounds / wrestler_to_recover.
// - Step 0: move 5 with flags_hi 0x200000, else 123; +1 when A_DPAD_WORD[slot] has a d-pad bit (0xF00).
//   Then step 2 and flags_lo 0x1000000 (rerun the new state now); returns.
// - Step 1: the move from move_params byte 0x17 (next_slot, +0x38F); on to step 2.
// - Step 2: the animation (mode 3), move_stat_count, step 3.
// - Step 3: ai_learn_strike_reach, strike_hit_test(1): a hit goes to step 4 and strike_land with 2.
// - Step 4 (and after 3): wrestler_push_apart, strike_keep_in_bounds; with one animation frame left, state 0x27
//   at once.
void state_1E_strong_strike_body() {
    Wrestler *w = g_cur_wrestler;
    switch ((u16)w->state_step) {  // lhu, jump table 0x800E8C18 for 0..4
    case 0: {
        s16 move;  // sp+36
        // The original also tests flags_lo & 0 (never set).
        if (w->flags_hi & flags_hi::StrikeFromA)
            move = 5;
        else
            move = 123;
        // A_DPAD_WORD: u16 per slot (lhu), the slot read with lb.
        if (mem_u16(A_DPAD_WORD + 2 * (s32)g_cur_slot) & btn::DPad)  // a d-pad direction
            move = (s16)(move + 1);
        wrestler_start_move(w, g_cur_slot, move);
        w->state_step = 2;
        // rerun the new state now (the original also writes flags_hi back unchanged)
        w->flags_lo |= flags_lo::RunAgain;
        return;
    }
    case 1:
        wrestler_start_move(w, g_cur_slot, (s16)w->move_params[0x17]);  // +0x38F next_slot, lbu
        w->state_step++;
        [[fallthrough]];
    case 2: {
        s16 anim = move_anim_id(w, 0);
        wrestler_set_anim(w, anim, 3);
        move_stat_count(w, nullptr, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 3: {
        ai_learn_strike_reach(w);
        s8 target = (s8)strike_hit_test(w, 1);  // sp+39
        if (target != -1) {
            w->state_step++;
            // the original does not check
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("strike target slot out of range");
            strike_land(w, &g_wrestlers[target], hit_flags::Strong);
        }
    }
        [[fallthrough]];
    case 4:
        wrestler_push_apart(w, 0, -1, 1);
        strike_keep_in_bounds(w);
        if (w->anim_frames_left == 1) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    default:
        return;
    }
}

// N64 0x800CD688: body of state 0x1F (strike at a runner): the move, its animation, the hit test, and the end of
// the state with the animation.
// Revenge: state_20_strike_at_runner_body (0x800C5D48). Moves 4 / 122 (Revenge 4 / 172);
// ai_learn_strike_reach runs once, in step 0 (Revenge each frame of step 1); no frame-bit clear; ends with
// wrestler_push_apart, strike_keep_in_bounds and state 0x27 at the animation's end (Revenge's slide / bounds /
// wrestler_to_recover).
// - Step 0: move 4 with flags_hi 0x200000, else 122, for the record's own slot (+0x00); the animation (mode 3),
//   move_stat_count, ai_learn_strike_reach, step 1.
// - Step 1: strike_hit_test(1): a hit goes to step 2 and strike_land with 4.
// - Step 2 (and after 1): wrestler_push_apart, strike_keep_in_bounds; at the animation's end state 0x27 at once.
void state_1F_strike_at_runner_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        // The original also tests flags_lo & 0 (never set).
        s16 move = (w->flags_hi & flags_hi::StrikeFromA) ? 4 : 122;  // sp+44
        wrestler_start_move(w, w->slot, move);  // the slot from the record (lb +0x00), not g_cur_slot
        s16 anim = move_anim_id(w, 0);
        wrestler_set_anim(w, anim, 3);
        move_stat_count(w, nullptr, 0);
        ai_learn_strike_reach(w);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        s8 target = (s8)strike_hit_test(w, 1);  // sp+47
        if (target != -1) {
            w->state_step++;
            // the original does not check
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("strike target slot out of range");
            strike_land(w, &g_wrestlers[target], hit_flags::AtRunner);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_push_apart(w, 0, -1, 1);
        strike_keep_in_bounds(w);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    default:
        return;
    }
}

// N64 0x800CE4FC: body of state 0x24, the reaction to a hit: picks the reaction animation from the hit flags
// (+0x28) and the attacker's move (g_cur_rec_c, the record of pair_other), then slides into the ropes or the
// corner when pushed into them, and settles at the animation's end.
// - Step 0: unless hit_flags 0x4000000, apply_damage(attacker, attacker, w).
// - With hit_flags 0x400 (a dive), by the attacker's move_num: 166/170/175-178/180 set 0x8000 and 0x1000000
//   (attacker's move flags 0x80, animation 3312) or 0x800000 (3303); 167-169/171/179 set 0x804000 (3286);
//   172/173 set 0x1008000 (3312); 174/181/182 nothing. Then to the end of the step.
// - Otherwise, the animation by the hit_flags bits, in this order (later ones win):
//   - 0x2000: the attacker's move_params[15] (0-5: 3276 3278 3280 3282 3323 3284).
//   - 0x4000: 3286 / 3288 / 3290 by 0x800000 / 0x1000000 / 0x2000000.
//   - 0x8000: 3297 / 3299 / 3301 by the same bits, + 6 under 192 effective health.
//   - 0x10000: move_params[21] + 3309. 0x20000: 3006. 0x40000: 3004.
// - Then with 0x480000: the side's facing (A_SIDE_IN_ANGLES by ring_zone), 3380 with 0x80000, 3389
//   and count_timer = escape_time with 0x400000, mode 2.
// - Then with 0x300000: state 0x56 at once.
// - End of step 0: + 1 with 0x800 when no 0x4F0000 bit; unless 0x480000, the animation in mode 3; next step.
// - Step 1, unless 0x60000: kept in bounds (2.0, joints 0xFFFFE). Pushed off a side while in the ring
//   (flags_lo 0x4):
//   - with 0x4000 under frame 11, 0x8000 under 5 or 0x10000 under 5, falling toward those ropes
//     (knockdown_dir_from_zone): state 0x56 at once;
//   - with 0x4000 and his back to a near corner (nearest_corner; its inward angle within 768 of the facing):
//     dir = it, flags_hi 0x100000, state 0x13 at once.
// - Step 1, at the animation's end: its last frame, wrestler_settle_pose.
// Revenge: state_28_knocked_down_body (0x800C72DC).
void state_24_knocked_down_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {  // lh
    case 0: {
        // ? sp+46 (the animation) is not set on every path (a dive with move 174/181/182 or outside 166-182,
        // or no animation bit); the original then plays whatever the stack held. 0 stands in for it.
        s16 anim = 0;
        if (!(g_cur_wrestler->hit_flags & hit_flags::NoDamage))  // no damage
            apply_damage(g_cur_rec_c, g_cur_rec_c, g_cur_wrestler);
        if (g_cur_wrestler->hit_flags & hit_flags::Dive) {  // hit by a dive
            // lh move_num - 166, below 17 unsigned (jump table 0x800E8C68).
            switch (g_cur_rec_c->move_num) {
            case 166: case 170: case 175: case 176: case 177: case 178: case 180:
                g_cur_wrestler->hit_flags |= hit_flags::KnockedDown;
                if (g_cur_rec_c->move & move_flags::DiveReaction2) {  // the attacker's move flags (+0x398) 0x80
                    g_cur_wrestler->hit_flags |= hit_flags::Reaction2;
                    anim = 3312;
                } else {
                    g_cur_wrestler->hit_flags |= hit_flags::Reaction01;
                    anim = 3303;
                }
                break;
            case 167: case 168: case 169: case 171: case 179:
                g_cur_wrestler->hit_flags |= (hit_flags::Reaction01 | hit_flags::KnockedBack);
                anim = 3286;
                break;
            case 172: case 173:
                g_cur_wrestler->hit_flags |= (hit_flags::Reaction2 | hit_flags::KnockedDown);
                anim = 3312;
                break;
            default:  // 174, 181, 182 and the rest: nothing
                break;
            }
        } else {
            if (g_cur_wrestler->hit_flags & hit_flags::MoveReaction) {
                // The attacker's move_params[15] (+0x387, lbu); below 6 (jump table 0x800E8CAC).
                switch (g_cur_rec_c->move_params[0x0F]) {
                case 0: anim = 3276; break;
                case 1: anim = 3278; break;
                case 2: anim = 3280; break;
                case 3: anim = 3282; break;
                case 4: anim = 3323; break;
                case 5: anim = 3284; break;
                default: break;
                }
            }
            if (g_cur_wrestler->hit_flags & hit_flags::KnockedBack) {
                if (g_cur_wrestler->hit_flags & hit_flags::Reaction01)
                    anim = 3286;
                if (g_cur_wrestler->hit_flags & hit_flags::Reaction2)
                    anim = 3288;
                if (g_cur_wrestler->hit_flags & hit_flags::Reaction3)
                    anim = 3290;
            }
            if (g_cur_wrestler->hit_flags & hit_flags::KnockedDown) {
                if (g_cur_wrestler->hit_flags & hit_flags::Reaction01)
                    anim = 3297;
                if (g_cur_wrestler->hit_flags & hit_flags::Reaction2)
                    anim = 3299;
                if (g_cur_wrestler->hit_flags & hit_flags::Reaction3)
                    anim = 3301;
                if (wrestler_health_eff(g_cur_wrestler) < 192)  // hurt: the weaker version
                    anim = (s16)(anim + 6);
            }
            if (g_cur_wrestler->hit_flags & hit_flags::RunningStrikeFront)
                anim = (s16)((s8)g_cur_rec_c->move_params[0x15] + 3309);  // +0x38D, lb
            if (g_cur_wrestler->hit_flags & hit_flags::CornerRunHit)
                anim = 3006;
            if (g_cur_wrestler->hit_flags & hit_flags::CornerKnockdown)
                anim = 3004;
            if (g_cur_wrestler->hit_flags & 0x480000) {
                // Face the side's inward angle (ring_zone, lh).
                g_cur_wrestler->facing =
                    mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)g_cur_wrestler->ring_zone);
                if (g_cur_wrestler->hit_flags & hit_flags::ApronFall)
                    anim = 3380;
                if (g_cur_wrestler->hit_flags & 0x400000) {
                    anim = 3389;
                    g_cur_wrestler->count_timer = escape_time(g_cur_wrestler, nullptr, 0);  // sh +0x14
                }
                wrestler_set_anim(g_cur_wrestler, anim, 2);
            }
            if (g_cur_wrestler->hit_flags & (hit_flags::OffApron | hit_flags::OffApronByRunner)) {
                wrestler_set_state_now(g_cur_wrestler, state::KnockedOverTopRope);  // 0x56
                return;
            }
        }
        // from behind
        if (!(g_cur_wrestler->hit_flags & 0x4F0000) && (g_cur_wrestler->hit_flags & hit_flags::FromBehind))
            anim = (s16)(anim + 1);
        if (!(g_cur_wrestler->hit_flags & 0x480000))
            wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        if (!(g_cur_wrestler->hit_flags & (hit_flags::CornerRunHit | hit_flags::CornerKnockdown))) {
            u16 sides = (u16)keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0x000FFFFE);  // sh, read back lhu
            if (sides != 0) {
                // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
                if (g_cur_wrestler->flags_lo & flags_lo::InRing) {  // in the ring
                    if (g_cur_wrestler->hit_flags & (hit_flags::KnockedBack | hit_flags::KnockedDown |
                                                     hit_flags::RunningStrikeFront)) {
                        bool early = false;
                        if ((g_cur_wrestler->hit_flags & hit_flags::KnockedBack) && g_cur_wrestler->anim_frame < 11)
                            early = true;
                        else if ((g_cur_wrestler->hit_flags & hit_flags::KnockedDown) && g_cur_wrestler->anim_frame < 5)
                            early = true;
                        else if ((g_cur_wrestler->hit_flags & hit_flags::RunningStrikeFront) && g_cur_wrestler->anim_frame < 5)
                            early = true;
                        if (early && knockdown_dir_from_zone(g_cur_wrestler, sides) != 0) {
                            wrestler_set_state_now(g_cur_wrestler, state::KnockedOverTopRope);  // 0x56
                            return;
                        }
                    }
                    if (g_cur_wrestler->hit_flags & hit_flags::KnockedBack) {
                        s16 corner = nearest_corner(g_cur_wrestler, nullptr, 0);  // sp+44
                        if (corner != -1) {
                            // 0x800E7060: s32 per corner, the angle from it into the ring.
                            s32 facing_diff = angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)corner),
                                                         g_cur_wrestler->facing);
                            s32 apart = abs_i(facing_diff);  // sp+36
                            if (apart < 768) {
                                g_cur_wrestler->dir = corner;
                                // the original also ORs 0 into flags_lo
                                g_cur_wrestler->flags_hi |= flags_hi::HitIntoCorner;
                                wrestler_set_state_now(g_cur_wrestler, state::SlumpedInCorner);  // 0x13
                                return;
                            }
                        }
                    }
                }
            }
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    default:
        return;
    }
}

// N64 0x800D9C9C: empty function (jr ra). No callers found by the index.
void nullsub_20() {
}

// N64 0x800D9CAC: picks the strike combo's next move from the stored input word and sets it, then counts it
// (move_stat_count).
// Revenge: strike_combo_next_move (0x800AD2C4).
// - The A+B special is the opponent set's move 183 (Revenge 60).
// - The B branch keeps no per-slot copy of the move (Revenge's 0x800EB458) and tests the move's flag 0x100000
//   (Revenge 0x80000), setting grapple_flags 0x100000.
// - The A branch passes the opponent to move_stat_count.
// - grapple_flags 0x1 (SPECIAL) and 0x80000 (the finish called): grapple_flags 0x20000, the own set's move 58.
// - SPECIAL with A+B: grapple_flags 0x20000, the opponent set's move 183.
// - A: grapple_flags 0x20000; Up 23, else Down 28, else 18; the own set.
// - B: 33, Up 38, Down 43, Left 48, Right 53 (the last tested wins), set; a move with flag 0x100000 sets grapple_flags
//   0x100000 and stays; else on the last hit (hits_left 1) 2 is added and the move set again.
void strike_combo_next_move(Wrestler *w, Wrestler *o, u16 input, s16 hits_left) {
    if ((w->grapple_flags & grapple_flags::FinisherMode) && (w->grapple_flags & grapple_flags::FinisherCalled)) {
        w->grapple_flags |= grapple_flags::ExchangeFinish;
        wrestler_start_move(w, w->slot, 58);
        move_stat_count(w, nullptr, 0);  // the original passes 0
        return;
    }
    if ((w->grapple_flags & grapple_flags::FinisherMode) && (input & (btn::A | btn::B)) == (btn::A | btn::B)) {
        w->grapple_flags |= grapple_flags::ExchangeFinish;
        wrestler_start_move(w, o->slot, 183);
        move_stat_count(w, nullptr, 0);  // the original passes 0
        return;
    }
    if (input & btn::A) {
        w->grapple_flags |= grapple_flags::ExchangeFinish;
        s16 move;
        if (input & btn::DUp)
            move = 23;
        else if (input & btn::DDown)
            move = 28;
        else
            move = 18;
        wrestler_start_move(w, w->slot, move);
        move_stat_count(w, o, 0);
        return;
    }
    s16 move = 33;
    if (input & btn::DUp)
        move = 38;
    if (input & btn::DDown)
        move = 43;
    if (input & btn::DLeft)
        move = 48;
    if (input & btn::DRight)
        move = 53;
    wrestler_start_move(w, w->slot, move);
    if (w->move & move_flags::ExchangeLastBlow) {
        w->grapple_flags |= grapple_flags::ExchangeLastBlow;
    } else {
        if (hits_left == 1)
            move += 2;
        wrestler_start_move(w, w->slot, move);
    }
    move_stat_count(w, nullptr, 0);  // the original passes 0
}

// N64 0x800D9F68: the receiver's counter during a strike combo.
// - Needs: the two frames before the attacker's hit frame (anim_player[ap::HitEnd]) and a move with flag 0x01.
// - Debug (g_debug_flags bit 0): Z held on the receiver's pad (indexed by its slot) counts as R pressed.
// - Then R pressed, and a 250 chance against an attacker with grapple_flags 0x01.
// - Sets the receiver's state_flags 0x02 and the counter move, in the attacker's slot: the attacker's
//   move_num + 1 while hits are left (0x800F1CB8) or with his grapple_flags 0x100000, else move_anim_offset - 2.
// Revenge: strike_combo_counter (0x800AD454). What differs: three parameters (no held buttons); no test of
// the receiver's flags_lo; the debug Z press; the chance test is on the attacker's grapple_flags 0x01 (Revenge's
// grapple_flags FinisherMode) and the last-blow bit is grapple_flags 0x100000.
void strike_combo_counter(Wrestler *att, Wrestler *def, u16 pressed) {
    s32 hit_frame = att->anim_player[ap::HitEnd];  // +0x361, lbu
    if (att->anim_frame < hit_frame - 2)
        return;
    if (!(att->anim_frame < hit_frame))
        return;
    if (!(att->move & move_flags::Reversible))
        return;
    // Debug: Z held on the receiver's pad (g_pads[slot].held, the slot used as the pad index) presses R.
    if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (mem_u16(A_PADS + 12u * (u32)(s32)def->slot + 4) & btn::Z))
        pressed = btn::R;
    if (!(pressed & btn::R))
        return;
    if (att->grapple_flags & grapple_flags::FinisherMode) {  // SPECIAL at the attempt
        if (chance_check(250) == 0)
            return;
    }
    def->state_flags |= 0x2;
    // 0x800F1CB8: s16 per slot, the combo hits left (Revenge 0x800EB420).
    if (mem_s16(A_COMBO_HITS_LEFT + 2u * (u32)(s32)att->slot) != 0 || (att->grapple_flags & grapple_flags::ExchangeLastBlow)) {
        wrestler_start_move(def, att->slot, (s16)(att->move_num + 1));
        return;
    }
    s16 variant = move_anim_offset(att, def);
    wrestler_start_move(def, att->slot, (s16)(variant - 2));
}

// N64 0x800DA118: the receiver's reversal of the combo's last move.
// - Needs a move with flag 0x01, and not an attacker with flags_lo 0x1000 against a receiver without it.
// - Debug (g_debug_flags bit 0): Z held on the receiver's pad sets flags_lo 0x80000 and the reversal move,
//   without the other tests (they still run after it).
// - Once only (flags_lo 0x200000) and A / B / L / R pressed: chance_roll(kind 1) passing sets flags_lo
//   0x80000 and the reversal move in the attacker's slot; flags_lo 0x200000 is set after any try.
// Revenge: strike_combo_reversal (0x800AD574). What differs: no move 0x3A / 0x3C test and no test of the
// receiver's flags_lo noncombatant bits; the debug Z path; chance_roll gets no opponent (0).
void strike_combo_reversal(Wrestler *att, Wrestler *def, u16 pressed) {
    if (!(att->move & move_flags::Reversible))
        return;
    // 64-bit tests: the flags_hi halves are masked with 0.
    if (!(def->flags_lo & flags_lo::Special) && (att->flags_lo & flags_lo::Special))  // only the attacker SPECIAL
        return;
    if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (mem_u16(A_PADS + 12u * (u32)(s32)def->slot + 4) & btn::Z)) {
        def->flags_lo |= flags_lo::MoveReversal;  // (64-bit or: flags_hi | 0)
        s16 variant = move_anim_offset(att, def);
        wrestler_start_move(def, att->slot, variant);
    }
    if (def->flags_lo & flags_lo::ReversalTried)
        return;
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))  // 0xC030
        return;
    if (chance_roll(def, nullptr, 1) != 0) {
        def->flags_lo |= flags_lo::MoveReversal;  // (64-bit or: flags_hi | 0)
        s16 variant = move_anim_offset(att, def);
        wrestler_start_move(def, att->slot, variant);
    }
    def->flags_lo |= flags_lo::ReversalTried;  // (64-bit or: flags_hi | 0)
}

// N64 0x800AB210: handler of state 0x21 (weapon swing): calls its body.
// Revenge: state_22_weapon_swing_light (0x800A15DC). No difference found.
void state_21_weapon_swing_light() {
    state_21_weapon_swing_light_body();
}

// N64 0x800AB7EC: state 0x26, the bleeding aftermath of a landed move: starts the slot's blood, plays a
// fall (or, from a move's end pose, its lying animation and then 3321 / 3322), and at its end hands off to
// wrestler_settle_pose.
// Revenge: state_2A_bleeding_stagger (0x800A1B94). Same steps; animations 3316/3317 (fall) and 3321/3322
// (after the lying one) in place of 4188/4189 and 4193/4194, lying table at 0x800E7202, flag bits from this game.
// - Every frame: bounds (2.0, joints 0xFFFFE).
// - Step 0: flags_hi 0x4, flags_lo 0x40000000, blood_apply for the slot. tko_flags 0x04: fall 3317
//   (mode 3), step 2. tko_flags 0x08: the end pose's lying animation from the table at 0x800E7202 (mode 1),
//   step 1. Else fall 3317 (flags_lo 0x800000, hit from behind) or 3316 (mode 3), step 2.
// - Step 1: 3322 (flags_lo 0x8000) or 3321, mode 6, step + 1.
// - Step 2: at the animation's end, its last frame, then wrestler_settle_pose.
void state_26_bleeding_stagger() {
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    Wrestler *w = g_cur_wrestler;
    // The asm reloads g_cur_wrestler after each call; no callee here changes it.
    switch (w->state_step) {
    case 0: {
        w->flags_hi |= flags_hi::Busy;
        w->flags_lo |= flags_lo::Bled;
        blood_apply((s16)g_cur_slot);  // lb: the slot read signed
        s16 anim;
        if (w->tko_flags & tko_flags::FromSlump) {  // aftermath bit: from a slump
            anim = 3317;
        } else if (w->tko_flags & tko_flags::FromLyingPose) {  // aftermath bit: from a lying pose
            // 0x800E7202: s16 table of lying animations by end pose; end_pose read signed (lb).
            wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)(s32)w->end_pose), 1);
            w->state_step = (s16)(w->state_step + 1);  // lh + 1, sh: to step 1
            return;
        } else if (w->flags_lo & flags_lo::FromBehind) {  // hit from behind (flags_hi & 0 is also tested)
            anim = 3317;
        } else {
            anim = 3316;
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step = 2;
        return;
    }
    case 1:
        // flags_hi & 0 is also tested.
        wrestler_set_anim(w, (w->flags_lo & flags_lo::FaceDown) ? 3322 : 3321, 6);
        w->state_step = (s16)(w->state_step + 1);  // lh + 1, sh
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    default:
        return;
    }
}

// N64 0x800AE618: handler of state 0x23 (ground attack; also states 0x4E and 0x4F): only calls its body,
// state_23_weapon_ground_attack_body (0x800CDD70).
// Revenge: state_24_weapon_ground_attack (0x800A3ED4). No difference found.
void state_23_weapon_ground_attack() {
    state_23_weapon_ground_attack_body();
}

// N64 0x800CDD70: body of states 0x23, 0x4E and 0x4F (ground attacks): the strike at a downed opponent,
// and the AI's reach learning for the two ground-strike moves.
// Revenge: state_24_weapon_ground_attack_body (0x800C6418). What differs:
// - Animations 3259 / 3251 and moves 154-156 (Revenge 4113 / 4105, 175-177); in state 0x23 no move_stat_count.
// - On a hit the move's use is counted (move_use_count) only outside state 0x23 (Revenge always), and a target in a pin
//   or hold (states 0x31-0x38 but 0x33 / 0x34) has state_flags 0x10 set (on itself, or on its opponent for the
//   defender's states) instead of going to state 0x50.
// - No frame-bit clear; step 2 is strike_keep_in_bounds and state 0x27 at the animation's end (no contact
//   slide, no wrestler_to_recover).
// - Step 0, in state 0x23: animation 3259 (flags_hi 0x4000) or 3251 (mode 3), generic move 25 / 22, next step.
// - Step 0, other states: sets moves 154 and 155 in turn with their animations so ai_learn_strike_reach sees
//   both, then the move proper (156 in state 0x4F, else 155 with the opponent's flags_lo 0x8000 face down, else
//   154), its animation and move_stat_count, next step. Returns.
// - Step 1: strike_hit_test (kind 4 in state 0x23, else 2); a hit counts the use (not in 0x23), handles the
//   target by its state (above, else pair_other / opponent to this slot and state 0x50 at once), clears
//   hits_taken and goes to step 2 in the same frame.
// - Step 2 (and after 1): strike_keep_in_bounds; at the animation's end state 0x27 at once.
void state_23_weapon_ground_attack_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        if (w->state == state::WeaponGroundAttack) {  // 0x23 ground_attack
            s16 anim;   // sp+42
            s16 stamp;  // sp+44
            // flags_hi OneHandedWeapon; the original also tests flags_lo & 0 (never set).
            if (w->flags_hi & flags_hi::OneHandedWeapon) {
                anim = 3259;
                stamp = 25;
            } else {
                anim = 3251;
                stamp = 22;
            }
            wrestler_set_anim(w, anim, 3);
            wrestler_set_generic_move(w, stamp);
        } else {
            // Moves 154 and 155 are set once each so the AI learns both reaches.
            wrestler_start_move(w, g_cur_slot, 154);
            s16 anim = move_anim_id(w, 0);
            wrestler_set_anim(w, anim, 3);
            ai_learn_strike_reach(w);
            wrestler_start_move(w, g_cur_slot, 155);
            anim = move_anim_id(w, 0);
            wrestler_set_anim(w, anim, 3);
            ai_learn_strike_reach(w);
            s16 move;  // sp+44
            if (w->state == state::RunningGroundAttack) {  // 0x4F
                move = 156;
            } else {
                // The original also tests the opponent's flags_hi & 0 (never set).
                if (g_cur_opponent->flags_lo & flags_lo::FaceDown)
                    move = 155;
                else
                    move = 154;
            }
            wrestler_start_move(w, g_cur_slot, move);
            anim = move_anim_id(w, 0);
            wrestler_set_anim(w, anim, 3);
            move_stat_count(w, nullptr, 0);
        }
        w->state_step++;
        return;
    }
    case 1: {
        s16 kind = (w->state == state::WeaponGroundAttack) ? 4 : 2;  // sp+40
        s8 target = (s8)strike_hit_test(w, kind);  // sp+47
        if (target != -1) {
            if (w->state != state::WeaponGroundAttack)
                move_use_count(w);
            // the original does not check
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("strike target slot out of range");
            Wrestler *struck = &g_wrestlers[target];
            switch (struck->state) {  // state - 0x31, jump table 0x800E8C48
            case state::PinAttacker:          // 0x31
            case state::GroundHoldAttacker:   // 0x35
            case state::PinFromMoveAttacker:  // 0x37
                struck->state_flags |= state_flags::BrokenUp;  // as strike_land sets on a pin / hold it breaks up
                break;
            case state::PinDefender:          // 0x32
            case state::GroundHoldDefender:   // 0x36
            case state::PinFromMoveDefender:  // 0x38
                // The defender's opponent (the pinning / holding wrestler), lb +0x343.
                // the original does not check
                if ((u32)(s32)struck->opponent >= 4) WT_UNDECOMPILED("opponent slot out of range");
                g_wrestlers[struck->opponent].state_flags |= state_flags::BrokenUp;
                break;
            default:  // also 0x33 / 0x34
                struck->pair_other = g_cur_slot;
                struck->opponent = g_cur_slot;
                wrestler_set_state_now(struck, state::HitWhileDown);  // 0x50
                break;
            }
            w->hits_taken = 0;  // +0x39
            w->state_step++;
        }
    }
        [[fallthrough]];
    case 2:
        strike_keep_in_bounds(w);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    default:
        return;
    }
}

// N64 0x800CE280: body of the weapon swing (states 0x21 / 0x22): a swing whose hit goes through strike_land
// with hit bits 0x200, then the settle (0x27) at the end of the animation.
// Revenge: state_22_weapon_swing_light_body (0x800C6868). What differs:
// - The animations are 3255 (flags_hi 0x4000) or 3247, plus 1 in 0x22 (Revenge 4109 / 4101).
// - The generic moves by animation are 3247 -> 20, 3248 -> 21, 3255 -> 23, 3256 -> 24 through
//   wrestler_set_generic_move; no move_stat_count.
// - Step 2 is wrestler_push_apart (w, 0, -1, 1), strike_keep_in_bounds and, at the end of the animation,
//   anim_end_apply and state 0x27 (Revenge: wrestler_slide 2.0, the bounds by state inline,
//   wrestler_to_recover).
// - Step 0: the animation (mode 3), its generic move, next step.
// - Step 1: on a hit (strike_hit_test kind 3) next step, then strike_land(w, target, 0x200); step 2 runs in
//   the same frame either way.
// - Step 2: pushes apart, stays in bounds; at the end the frame and state 0x27.
void state_21_weapon_swing_light_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 anim;
        // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
        if (w->flags_hi & flags_hi::OneHandedWeapon)
            anim = 3255;
        else
            anim = 3247;
        if (g_cur_wrestler->state == state::WeaponSwingHard)  // 0x22
            anim = (s16)(anim + 1);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        // The stack slot is left uninitialised when anim_id is none of the four, but wrestler_set_anim stores
        // its a1 at +0x08 before any branch (0x800A0E84), so anim_id is one of them; the default is unreachable.
        s16 stamp = 0;
        switch (g_cur_wrestler->anim_id) {
        case 3247: stamp = 20; break;
        case 3248: stamp = 21; break;
        case 3255: stamp = 23; break;
        case 3256: stamp = 24; break;
        default: break;
        }
        wrestler_set_generic_move(g_cur_wrestler, stamp);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1: {
        s8 target = (s8)strike_hit_test(g_cur_wrestler, 3);
        if (target != -1) {
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            if ((u32)target >= 4) WT_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            strike_land(g_cur_wrestler, &g_wrestlers[target], 0x200);  // hit bits 0x200: weapon swing
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_push_apart(g_cur_wrestler, 0, -1, 1);  // return value not used
        strike_keep_in_bounds(g_cur_wrestler);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}
}  // namespace wt
