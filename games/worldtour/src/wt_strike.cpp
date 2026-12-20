// wt_strike.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_strike.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x8009FEEC: how two wrestlers face each other, as bits: 1 when a faces b (a's facing within a quarter
// turn of the angle from a to b, inclusive), else 2; 4 when b faces a (b's facing within a quarter
// turn of the angle from a to b turned half round, i.e. b faces a), else 8. The angle is between the two
// pelvis points (point_120).
// Revenge: relative_facing (0x800C4610). A different function: Revenge's clears and sets the defender's
// from-behind bits (flags_lo / hit_flags) from the attacker's facing (reversed for some moves) half way
// toward the defender; this one only measures and returns the bits (no flags written, no move test), with
// both tests inclusive of 1024 (Revenge: < 1024).
// - vec_xz_dist_angle from a's point_120 to b's into a stack record {dx, dist, dz, angle}.
// - |angle_diff(a->facing, angle)| <= 1024: bit 1, else bit 2.
// - |angle_diff(b->facing, angle + 2048)| <= 1024: bit 4, else bit 8.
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

// N64 0x800AB170: state 0x1D, the strike started with B: a wrapper that calls the body
// (state_1D_strike_body, 0x800CCE78) and returns.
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
// Revenge: state_2F_knocked_back (0x800A2A70). Wrong pairing: Revenge's is the knocked-back body; this
// handler only calls state_2B_flip_downed_opponent_attacker_body, whose own pairing is Revenge's
// state_30_flip_downed_opponent_attacker_body (0x800C8188), so the counterpart is Revenge's state 0x30 wrapper.
void state_2B_flip_downed_opponent_attacker() {
    state_2B_flip_downed_opponent_attacker_body();
}

// N64 0x800ACF6C: state 0x39, blocking with R: the block pose, then turned toward the opponent each frame
// with flags_hi 0x400 set; count_timer counts the frames since the block began (cap 100). Once 5 frames are
// in and R is released, the release pose and count_timer 100; 6 frames later standing.
// Revenge: state_40_blocking (0x800A2E68). What differs:
// - wrestler_push_apart(w, 0, -1, 2) where Revenge slides; the step is read as u16 (switch on 0-4).
// - The release test is only R (no match_can_interrupt / match_is_decided).
// - The pose animations are anim_pick (kind 2 with dist 0.0, kind 1 with g_opp_dist); the caught kick is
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
                // a2: g_opp_dist's word (f32 in an integer register)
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
            (hit_flags::Weak | hit_flags::ApronIntoRing | hit_flags::ApronToFloor | hit_flags::ApronAlong)) {  // light strike bits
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
// - The reach is lying_body_dist + 90 (Revenge + 100), and the weapon is dropped before any test.
// - The pair's flags and states are set by hand (Revenge: wrestler_pair_set_state_move, 0x30 / 0x31).
// - The turn of a dazed opponent is also here; Revenge has it in input_l (0x800E022C: the spin pair
//   0x83 / 0x84, the same 85.0 reach).
// (Until 2026-12-20 this was lined up with Revenge's B handler at 0x800DF99C, then named
// input_cup_opponent after this function and now input_b. That one's counterpart is input_strike.)
// - Without C-up: 0.
// - weapon_drop(w).
// - Opponent flags_lo 0x10000 (? down, face up / flippable), the record's distance < lying_body_dist(o's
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
        if ((f64)mem_f32(rec + 4) < (f64)lying_body_dist(&o->pos, &w->point_120, o->facing) + 90.0) {
            if (!(o->flags_hi & flags_hi::Busy)) {  // the u64 test's flags_lo half is 0
                u32 shared_lo = w->flags_lo & o->flags_lo;
                if ((shared_lo & flags_lo::InRing) || (shared_lo & flags_lo::OnFloor)) {  // same place
                    w->flags_hi |= flags_hi::Busy;
                    w->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
                    o->flags_hi |= flags_hi::Busy;
                    o->flags_lo |= flags_lo::Updated;
                    w->pair_slot = o->slot;
                    wrestler_set_state(w, state::FlipDownedOpponentAttacker);  // 0x2B flip over (attacker); enum name is Revenge's 0x2F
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
// - Step 1 waits for the animation, then wrestler_start_move(w, slot, 126) and anim_style(w, 0) (mode 3).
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
            if (!(g_cur_wrestler->flags_hi & flags_hi::HitIntoCorner)) {  // not a whip (the u64 test's flags_lo half is 0)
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
            s16 anim = anim_style(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        break;
    case 2: {
        s8 target = (s8)strike_hit_test(g_cur_wrestler, 1);
        if (target != -1) {
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("state_15_corner_rebound_strike_body: target slot out of range");  // the original does not check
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
// defender `d` (called as apply_damage(self, self, opponent) when anim_frames_left reaches 1): the damage,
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
// - The injured region goes to g_injury_region (0x800F05A0); the hit flag is flags_hi 0x100; the meters are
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
    // attrs is an N64 pointer to the wrestler's move-set header (WrestlerHeader).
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
    if (mem_u32(d->attrs + 0x1C) & 2)  // the defender's WrestlerHeader.traits bit 1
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
        spirit = (s16)(spirit + mem_s8(att->attrs + 3));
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
// - 2, 8: return 0 while SPECIAL (flags_lo 0x1000); 7 and 9 as Revenge's.
// - 4: header byte 0 of o and f07, the spirit of o's opponent / 30, as Revenge's.
// - 5: the f32 table by f08, then doubled (integer) while w is SPECIAL.
// - 6: 3 x (the slot's TKO staggers at 0x800F05B8 - 1) + s16 table 0x800E6E50 by header byte 27 (Revenge: 6 x,
//   u16 table, byte 28).
// - 10: header byte 16 as Revenge's. 11 is Revenge's 12 (spirit table); 12 is Revenge's 11 (1000 while
//   SPECIAL, weight row from header byte 23, o's health); 13 a spirit table; 14 is Revenge's 13; 15 Revenge's
//   14 (escape). No fixed-chance kinds (Revenge's 15-18).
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
        chance = (s16)(-mem_s8(o->attrs + 0) - (s8)w->move_params[7] - spirit / 30 + 15);  // +0x37F MoveParams.f07, lb
        chance = (s16)(s32)(1.0 / (f64)(f32)chance * 1000.0);  // f64 1000.0 at 0x800E7E20
        break;
    }
    case 5:
        // f32 table by MoveParams.f08 (+0x380, lb); not checked.
        chance = (s16)(s32)mem_f32(0x800E6E38 + 4 * (s32)(s8)w->move_params[8]);
        if (w->flags_lo & flags_lo::Special)  // flags_hi & 0 is also tested
            chance = (s16)(chance << 1);
        break;
    case 6: {
        // 0x800F05B8: s16 per slot, the TKO staggers so far (state_25_technical_knockout_stagger adds 1);
        // 0x800E6E50: s16 per header byte 27 value.
        s32 staggers = mem_s16(A_TKO_KNOCKDOWNS + 2 * (s32)w->slot);
        s32 base = mem_s16(0x800E6E50 + 2 * (s32)mem_s8(w->attrs + 27));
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
        chance = (s16)(s32)(1.0 / (f64)(f32)(3 - mem_s8(w->attrs + 16)) * 1000.0);  // f64 1000.0 at 0x800E7E38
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
        s16 row = (s16)(mem_s8(o->attrs + 23) / 3 - mem_s8(w->attrs + 23) / 3);  // sp+24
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
// - The second target point is joint 5 at +0x9C (joints[3]); the slot radii are g_joint_radii +4 / +0x14.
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
                    // weapon_tip_point writes x, the reach (in y) and z of the weapon's point.
                    weapon_tip_point(w, (Vec3 *)&tip);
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
                    // g_joint_radii: f32 per joint, 92 bytes a slot; the target's joint 1 plus the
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
    d->move_link = (s16)(u16)(att->move_params[2] << 8 | att->move_params[3]);
    d->tko_flags = 0;
    // Bleeding (0x02).
    if (mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) {
        // Debug: the defender's controller (g_slot_pad: pad index + 1) holding Z (Pad.held at
        // 0x80047B18 + 12 * entry). The original does not check the entry (0 = no pad reads before g_pads).
        u32 pad_entry = mem_u32(A_SLOT_PAD + 4 * (s32)d->slot);
        if (mem_u16(A_PAD_HELD_BY_ID + 12 * pad_entry) & btn::Z) {
            // flags_lo Bled (flags_hi mask 0); +0x37F: the move's bleed byte (MoveParams.f07, lb).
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
                // flags_lo 0x1008 (flags_hi mask 0); +0x380: the move's TKO byte (MoveParams.f08, lb).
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
// - The hold counter is 0x800F06C8 (s16 per slot) and the d-pad record g_grapple_input.
// - The "from taunt" bit is flags_hi 0x80, the A-strike bit flags_hi 0x200000, the weapon bit flags_hi
//   0x2000; the turn toward the opponent arrives with flags_lo 0x10000000.
// - Weapon: held 8 frames 0x22, else 0x21; strong strike 0x1E.
// - The runner test is only the opponent's flags_lo 0x4000 (no place or facing test) -> 0x1F; no corner
//   slump check.
// - Move 118 for B (0 for A), +2 beyond 95, +1 when a d-pad direction was seen; wrestler_start_move,
//   anim_style, move_stat_count(w, 0, 0).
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
        // seen (g_grapple_input).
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
        s16 anim = anim_style(g_cur_wrestler, 0);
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

}  // namespace wt
