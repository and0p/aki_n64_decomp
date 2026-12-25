// wt_down.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_down.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800A3390: plans the walk to a spot beside a lying opponent as a quadratic curve through three
// points kept 16 bytes apart in the per-slot RDRAM record `plan` (0x800F0730 + 48 * slot): A (+0),
// B (+16), C (+32), x and z only. Sets the curve's t to 0 and its step per frame; returns the frames.
// Revenge: ground_approach_plan (0x800D7128). What differs:
// - The step / t arrays are 0x800F06A0 / 0x800F0690 and the speed table 0x800E6EF0 (numbers only).
// - The mean distance is divided by 2.0 (div.d) where Revenge multiplies by 0.5 (same result).
// - The table value is the first factor of the product (table * total); the f64 constants are 2.0, 6.0
//   and 1.0 (the asm notes' "f32 2.375 / 1.875" are the high words of these f64 constants).
// - The step is stored before t (Revenge stores t first).
// The plan:
// - With the opponent at O, the walker at W and the spot at T: B lies at the mean of |OW| and |OT| from
//   O along the angle half-way between them; A at |BW| beyond W along B -> W; C at |BT| beyond T.
// - The out record of vec_xz_dist_angle ({dx, distance, dz, angle} at sp+56) doubles as the offset
//   passed to point_at_offset (x = dx set to 0, z = dz), as in Revenge.
s16 ground_approach_plan(Wrestler *o, Wrestler *w, Vec3 *target, u32 plan) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } seg;  // sp+56
    Vec3 point;  // host copy of a plan point: point_at_offset reads and writes x and z only

    vec_xz_dist_angle(&o->pos, &w->pos, &seg);
    f32 total = seg.distance;   // sp+44: |OW| first, then |BW| + |BT|
    s32 angle = seg.angle;      // sp+48: the walker's angle from O, then the half-way angle, then B -> W reversed
    vec_xz_dist_angle(&o->pos, target, &seg);
    seg.dx = 0.0f;
    seg.dz = (f32)((f64)(total + seg.distance) / 2.0);
    angle = angle_add(seg.angle, angle_diff(angle, seg.angle) / 2);
    point.x = mem_f32(plan + 16);
    point.y = mem_f32(plan + 20);
    point.z = mem_f32(plan + 24);
    point_at_offset(&o->pos, (Vec3 *)&seg, angle, &point);  // B
    mem_wf32(plan + 16, point.x);
    mem_wf32(plan + 24, point.z);

    Vec3 middle = {mem_f32(plan + 16), mem_f32(plan + 20), mem_f32(plan + 24)};  // B, read from the plan
    vec_xz_dist_angle(&middle, &w->pos, &seg);
    total = seg.distance;
    angle = angle_add(seg.angle, 2048);
    seg.dx = 0.0f;
    seg.dz = seg.distance;
    point.x = mem_f32(plan + 0);
    point.y = mem_f32(plan + 4);
    point.z = mem_f32(plan + 8);
    point_at_offset(&w->pos, (Vec3 *)&seg, seg.angle, &point);  // A
    mem_wf32(plan + 0, point.x);
    mem_wf32(plan + 8, point.z);

    // B again (point_at_offset above wrote only A).
    middle.x = mem_f32(plan + 16);
    middle.y = mem_f32(plan + 20);
    middle.z = mem_f32(plan + 24);
    vec_xz_dist_angle(&middle, target, &seg);
    total = total + seg.distance;
    s16 turn_band = (s16)(abs_i(angle_diff(angle, seg.angle)) / 113);  // sp+54
    seg.dx = 0.0f;
    seg.dz = seg.distance;
    point.x = mem_f32(plan + 32);
    point.y = mem_f32(plan + 36);
    point.z = mem_f32(plan + 40);
    point_at_offset(target, (Vec3 *)&seg, seg.angle, &point);  // C
    mem_wf32(plan + 32, point.x);
    mem_wf32(plan + 40, point.z);

    // f32 per 113 units of turn at 0x800E6EF0 (Revenge's approach speed table); the index is not checked.
    f32 duration = (f32)((f64)(mem_f32(0x800E6EF0 + 4 * (s32)turn_band) * total) / 6.0);  // sp+40
    s32 slot = (s8)g_cur_slot;
    mem_wf32(A_APPROACH_DT + 4 * slot, (f32)(1.0 / (f64)duration));  // the step of t (Revenge's approach_dt)
    mem_wf32(A_APPROACH_T + 4 * slot, 0.0f);                          // t (Revenge's approach_t)
    // cvt.w.d with the rounding mode set to toward zero.
    return (s16)(s32)((f64)duration + 1.0);
}

// N64 0x800A3B40: the mash counter, per slot (s16 arrays: presses 0x800F06B0, raw presses 0x800F06B8).
// Revenge: mash_count (0x800D7690). What differs:
// - No cooldown array: op 1 counts every press of A / B / L / R, and op 0 clears only the two counters.
// - The threshold is 4 by default and 8 in the ground grapple defender (0x34); in the pin defenders
//   (0x32, 0x38) it is 4 / 2 at the referee's count 0 / 1, at count 2 1 (0 once the count's ticks are
//   16 or more): Revenge's is 3 / 2 / 1-or-0.
// - World Tour also checks the state 0x38 the same way as 0x32 (Revenge 0x39 / 0x3F).
// Ops:
// - op 0: resets both counters, returns 0.
// - op 1: on A / B / L / R counts a press; returns 2 below the threshold, else resets the count and
//   returns 1 (3 at threshold 0). No press: 0.
// - op 2: on A / B / L / R counts a raw press and returns 2; else 0.
// - op 3: returns the raw presses.
s32 mash_count(Wrestler *w, u16 pressed, s16 op) {
    s8 slot = w->slot;
    s16 limit;  // sp+4
    switch (op) {
    case 0:
        mem_w16(0x800F06B0 + 2 * (s32)slot, 0);
        mem_w16(0x800F06B8 + 2 * (s32)slot, 0);
        return 0;
    case 1:
        if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))  // 0xC030
            return 0;
        mem_w16(0x800F06B0 + 2 * (s32)slot, (u16)(mem_s16(0x800F06B0 + 2 * (s32)slot) + 1));
        switch (w->state) {
        case state::PinDefender:          // 0x32
        case state::PinFromMoveDefender:  // 0x38
            // The referee's count (A_PIN_COUNTS[slot].seconds) and its ticks.
            switch (mem_s16(A_PIN_COUNTS + 6 * (s32)slot + 2)) {
            case 0:
                limit = 4;
                break;
            case 1:
                limit = 2;
                break;
            case 2:
                if (mem_s16(A_PIN_COUNTS + 6 * (s32)slot + 4) < 16)
                    limit = 1;
                else
                    limit = 0;
                break;
            default:
                // ? The original leaves the threshold (sp+4) unset here: a stale stack word from an
                // earlier call. 0 is written so the host is defined; it is not known what the game reads.
                limit = 0;
                break;
            }
            break;
        case state::GroundGrappleDefender:  // 0x34
            limit = 8;
            break;
        default:
            limit = 4;
            break;
        }
        if (mem_s16(0x800F06B0 + 2 * (s32)slot) < limit)
            return 2;
        mem_w16(0x800F06B0 + 2 * (s32)slot, 0);
        if (limit == 0)
            return 3;
        return 1;
    case 2:
        if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))  // 0xC030
            return 0;
        mem_w16(0x800F06B8 + 2 * (s32)slot, (u16)(mem_s16(0x800F06B8 + 2 * (s32)slot) + 1));
        return 2;
    case 3:
        return mem_s16(0x800F06B8 + 2 * (s32)slot);
    default:
        return 0;
    }
}

// N64 0x800A3EFC: one recovery tick for a wrestler held down: recover_tick (the time down counts down,
// faster when mashing), then 3 times in 4 (chance_check(750)) it gets one back. Returns 1 once it is out
// (escape 0 or below), unless hold is set: then escape is cleared and it returns 0.
// Revenge: recover_tick_ground (0x800D7984). The recover_tick step is called (its result ignored), not
// inlined; otherwise no difference found.
s32 recover_tick_ground(Wrestler *w, u16 pressed, s8 hold) {
    recover_tick(w, pressed);
    if (chance_check(750))
        w->escape++;
    if (w->escape <= 0) {
        if (hold != 0) {
            w->escape = 0;
            return 0;
        }
        return 1;
    }
    return 0;
}

// N64 0x800A4924: keep_in_bounds for a wrestler walking an approach curve: pts3 (the N64 address of its
// three control points, 16 bytes apart) are moved with it. Returns keep_in_bounds's result.
// Revenge: keep_in_bounds_pair_c (0x800D2C68). No difference found.
u32 keep_in_bounds_pair_c(Wrestler *w, Wrestler *other, f32 scale, u32 pts3, u32 joints) {
    return keep_in_bounds(w, other, nullptr, scale, nullptr, pts3, 0, 0, joints, 1);
}

// N64 0x800AC57C: state 0x29, dazed on its feet: walkable (slowly) in the ring, leaning on the ropes on
// the apron; the time down (recover_tick) ends it, then the shake-off animation runs out into state 0x27.
// Revenge: state_2D_dazed (0x800A26AC). What differs:
// - wrestler_push_apart(w, 0, -1, 2) where Revenge slides the wrestler (wrestler_slide 4.0).
// - Step 0 also zeroes count_timer; the apron is flags_lo 8; the animations are 3087-3090.
// - Step 1: walk_step takes A_OPP_DISTANCE (an f32); no timed_press_check: instead pressing A / R / L
//   (0x8030) zeroes count_timer and makes that button the only bit of state_flags (1 / 2 / 4), and
//   while that button is held count_timer counts up; with none of them held state_flags is cleared.
// - The match-over test is g_match_flags 0x40 and flags_lo 0x80; the input byte is g_cur_far.
// - Step 2 does no timed_press_check; at the animation's end anim_end_apply and state 0x27.
// - Steps 3 and 4 (no Revenge equivalent): turn by a twentieth of the angle from facing to turn_step
//   per frame for 20 frames, then back to step 0.
// Steps:
// - Step 0: flags_hi 4; on the apron 3089 (mode 0) facing A_SIDE_IN_ANGLES[ring_zone], else
//   3087 (mode 1); count_timer 0.
// - Step 1: in the ring walk_step and the press counting; match decided and flags_lo 0x80: the shake-off
//   at once. Else when recover_tick says out: with g_cur_far set escape stays at 0, else the shake-off:
//   3090 (mode 0) on the apron, 3088 (mode 3) in the ring.
// - Step 2: at the animation's end state 0x27.
void state_29_dazed() {
    wrestler_push_apart(g_cur_wrestler, 0, -1, 2);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
    // The step is read with lhu (u16) and compared unsigned against 5.
    switch ((u16)g_cur_wrestler->state_step) {
    case 0:
        g_cur_wrestler->flags_hi |= flags_hi::Busy;  // the asm writes flags_lo back unchanged
        if (g_cur_wrestler->flags_lo & flags_lo::OnApron) {  // 8: on the apron
            wrestler_set_anim(g_cur_wrestler, 3089, 0);
            // Facing in from the side: A_SIDE_IN_ANGLES indexed by ring_zone (+0x32).
            g_cur_wrestler->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)g_cur_wrestler->ring_zone);
        } else {
            wrestler_set_anim(g_cur_wrestler, 3087, 1);
        }
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step++;
        return;
    case 1:
        if (!(g_cur_wrestler->flags_lo & flags_lo::OnApron)) {  // not on the apron
            walk_step(g_cur_wrestler, g_cur_opponent, g_cur_buttons, 1, mem_f32(A_OPP_DISTANCE));
            if (g_cur_pressed & (btn::A | btn::R | btn::L)) {  // 0x8030
                g_cur_wrestler->count_timer = 0;
                if (g_cur_pressed & btn::A) {
                    g_cur_wrestler->state_flags = 0;
                    g_cur_wrestler->state_flags |= 1;  // 1: A was pressed last
                }
                if (g_cur_pressed & btn::R) {
                    g_cur_wrestler->state_flags = 0;
                    g_cur_wrestler->state_flags |= 2;  // 2: R was pressed last
                }
                if (g_cur_pressed & btn::L) {
                    g_cur_wrestler->state_flags = 0;
                    g_cur_wrestler->state_flags |= 4;  // 4: L was pressed last
                }
            }
            if (g_cur_buttons & (btn::A | btn::R | btn::L)) {  // 0x8030
                if ((g_cur_buttons & btn::A) && (g_cur_wrestler->state_flags & 1))
                    g_cur_wrestler->count_timer++;
                if ((g_cur_buttons & btn::R) && (g_cur_wrestler->state_flags & 2))
                    g_cur_wrestler->count_timer++;
                if ((g_cur_buttons & btn::L) && (g_cur_wrestler->state_flags & 4))
                    g_cur_wrestler->count_timer++;
            } else {
                g_cur_wrestler->state_flags = 0;
            }
        }
        // The winner is decided and this wrestler won the fall (flags_lo read through g_cur_wrestler2).
        if ((mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver) && (g_cur_wrestler->flags_lo & flags_lo::WonFall)) {
            if (g_cur_wrestler->flags_lo & flags_lo::OnApron)  // on the apron
                wrestler_set_anim(g_cur_wrestler, 3090, 0);
            else
                wrestler_set_anim(g_cur_wrestler, 3088, 3);
            g_cur_wrestler->state_step++;
            return;
        }
        if (!recover_tick(g_cur_wrestler, g_cur_pressed))
            return;
        if (g_cur_far != 0) {
            g_cur_wrestler->escape = 0;
            return;
        }
        if (g_cur_wrestler->flags_lo & flags_lo::OnApron)  // on the apron
            wrestler_set_anim(g_cur_wrestler, 3090, 0);
        else
            wrestler_set_anim(g_cur_wrestler, 3088, 3);
        g_cur_wrestler->state_step++;
        return;
    case 2:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        // Both calls take g_cur_wrestler2 (the same record).
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    case 3:
        g_cur_wrestler->count_timer = 0;
        // turn_step holds the angle to turn to on entry; it becomes a twentieth of the way per frame.
        g_cur_wrestler->turn_step = angle_diff(g_cur_wrestler->turn_step, g_cur_wrestler->facing) / 20;
        g_cur_wrestler->state_step++;
        // fall through
    case 4:
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
        g_cur_wrestler->count_timer++;
        if (g_cur_wrestler->count_timer >= 20)
            g_cur_wrestler->state_step = 0;
        return;
    default:
        return;
    }
}

// N64 0x800ACD64: state 0x2C, being flipped over: runs its body.
// Revenge: state_31_flip_downed_opponent_defender (0x800A2CC4). No difference found.
void state_2C_flip_downed_opponent_defender() {
    state_2C_flip_downed_opponent_defender_body();
}

// N64 0x800ACD8C: state 0x2D, picking up a downed opponent: runs its body.
// Revenge: state_32_pick_up_downed_opponent_attacker (0x800A2CE0). No difference found.
void state_2D_pick_up_downed_opponent_attacker() {
    state_2D_pick_up_downed_opponent_attacker_body();
}

// N64 0x800ACDB4: state 0x2E, being picked up: runs its body.
// Revenge: state_33_pick_up_downed_opponent_defender (0x800A2CFC). No difference found.
void state_2E_pick_up_downed_opponent_defender() {
    state_2E_pick_up_downed_opponent_defender_body();
}

// N64 0x800ACDDC: state 0x2F, going into a cover: runs its body.
// Revenge: state_36_cover_from_standing (0x800A2D50). No difference found.
void state_2F_cover_from_standing() {
    state_2F_cover_from_standing_body();
}

// N64 0x800ACE2C: state 0x31, the pin attacker: runs its body.
// Revenge: state_38_pin_attacker (0x800A2D88). No difference found.
void state_31_pin_attacker() {
    state_31_pin_attacker_body();
}

// N64 0x800ACE7C: state 0x33, grappling a downed opponent (the attacker): runs its body.
// Revenge: state_3A_ground_grapple_attacker (0x800A2DC0). No difference found (the body is World Tour's
// state_33_ground_grapple_attacker_body, 0x800D09BC).
void state_33_ground_grapple_attacker() {
    state_33_ground_grapple_attacker_body();
}

// N64 0x800ACEA4: state 0x34, ground grappled (the defender): runs its body.
// Revenge: state_3B_ground_grapple_defender (0x800A2DDC). No difference found (the body is World Tour's
// state_34_ground_grapple_defender_body, 0x800D1588).
void state_34_ground_grapple_defender() {
    state_34_ground_grapple_defender_body();
}

// N64 0x800ACF1C: state 0x37, the pin after a move that ends in a cover: runs the pin attacker's body,
// as state 0x31 does.
// Revenge: state_3E_pin_from_move_attacker (0x800A2E30). No difference found (the body is World Tour's
// state_31_pin_attacker_body, 0x800CF860).
void state_37_pin_from_move_attacker() {
    state_31_pin_attacker_body();
}

// N64 0x800ACF44: state 0x38, pinned after such a move: runs the same pin defender body as state 0x32.
// Revenge: state_3F_pin_from_move_defender (0x800A2E4C). No difference found.
void state_38_pin_from_move_defender() {
    state_32_pin_defender_body();
}

// N64 0x800AD6D4: state 0x3B, standing back up into the stance: runs its body.
// Revenge: state_42_crouch_after_get_up (0x800A3364). No difference found (the body is World Tour's
// state_3B_crouch_after_get_up_body, 0x800BB410).
void state_3B_crouch_after_get_up() {
    state_3B_crouch_after_get_up_body();
}

// N64 0x800AED08: state 0x56, knocked over the top rope or off the apron: runs its body.
// Revenge: state_62_knocked_over_top_rope (0x800A4EA0). No difference found.
void state_56_knocked_over_top_rope() {
    state_56_knocked_over_top_rope_body();
}

// N64 0x800BBFC4: picks the get-up animation and stores it in the slot's s16 at 0x800F1970 (the
// previous-animation entry the stance turn code reads). Returns it.
// - SPECIAL (flags_lo 0x1000): 3061 face down (flags_lo 0x8000), else 3060; 2 less when the move-set
//   header's traits (+0x1C) have 0x40000.
// - Otherwise the speed: the slot's A_LAST_HEALTH_CHANGE (0 in state 0x3B): 22 or more + 2, 15-21 + 1; below 15
//   by health_eff: 128 or more + 0, 64-127 + 1, below 64 + 2. Base 3043, + 6 face down.
// Revenge: get_up_anim (0x800E13F8). Ids, masks and tables differ (3060 / 3061 against 3901 / 3902, base
// 3043 against 3885, traits 0x40000 at header +0x1C against 0x800000 at attrs +0x3C). health_eff is called
// in every state when the damage is under 15 (Revenge uses 255 in its get-up state 0x42 without the call).
s16 get_up_anim(Wrestler *w) {
    s16 anim;
    // The asm also tests flags_hi with a mask of 0 (the high half of a 64-bit test); it never passes.
    if (w->flags_lo & flags_lo::Special) {
        if (w->flags_lo & flags_lo::FaceDown)  // face down
            anim = 3061;
        else
            anim = 3060;
        // attrs holds the N64 address of the move-set header; its traits word at +0x1C
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x40000)
            anim = (s16)(anim - 2);
    } else {
        s16 damage;
        if (w->state == state::CrouchAfterGetUp)  // 0x3B
            damage = 0;
        else
            damage = mem_s16(A_LAST_HEALTH_CHANGE + 2 * (s32)w->slot);  // the slot is not checked
        if (damage >= 15) {
            anim = 1;
            if (damage >= 22)
                anim = 2;
        } else {
            s16 health = wrestler_health_eff(w);
            if (!(health < 128))
                anim = 0;
            else if (!(health < 64))
                anim = 1;
            else
                anim = 2;
        }
        anim = (s16)(anim + 3043);
        // The asm also tests flags_hi with a mask of 0; it never passes.
        if (w->flags_lo & flags_lo::FaceDown)  // face down
            anim = (s16)(anim + 6);
    }
    // s16 per slot at 0x800F1970 (Revenge's stance animation table 0x800F98D8); the slot is not checked
    mem_w16(A_STANCE_ANIM + 2 * (s32)w->slot, (u16)anim);
    return anim;
}

// N64 0x800C1030: state 0x56, the body: knocked over the top rope (onto the apron or to the floor) or off the
// apron. Where it ends is set by the animation (anim_end_apply in step 1), not by step 0.
// - Step 0, on the apron (flags_lo 0x8): facing the side's angle (A_SIDE_IN_ANGLES[ring_zone]);
//   3388 with hit_flags 0x100000 (when 0x300000 has a bit), else 3381; animation mode 2.
// - Step 0, otherwise: 3041 / 3042 with hit_flags 0x4000 (stagger) by hit_flags 0x800 (from behind),
//   else 3038 / 3040 by 0x800; mode 2, then pair_scripted_place.
// - Step 1: off the apron the slide (pair_slide_step). At the animation's end: on the apron move 18, the
//   hit, state 0x27 with half the recovery time and the mash count reset; otherwise move 34 / 33 / 17
//   (by animation 3381 / 3388 / else), the hit, then under 25 health lying (3053 face down / 3052,
//   step 2), else wrestler_settle_pose.
// - Step 2: at the animation's end the recovery time, the mash count reset, the last frame applied and
//   wrestler_settle_pose.
// Revenge: state_62_knocked_over_top_rope_body (0x800C09C0). Rewritten here:
// - Step 0 changes no location flags and makes no chance roll: the apron case only faces the side
//   (A_SIDE_IN_ANGLES by ring_zone, no apron_line_pos) and picks 3388 / 3381 by hit_flags
//   0x300000 / 0x100000; the other case picks 3038-3042 by hit_flags 0x4000 / 0x800 and calls
//   pair_scripted_place (only there).
// - Step 1 slides with pair_slide_step whenever not on the apron (no animation range test, no
//   keep_in_bounds_self); the apron end is state 0x27 with escape_time / 2; the floor moves go by
//   3381 / 3388 (34 / 33); the lying test is health only (no down_count_allowed), with 3053 / 3052.
// - Step 2 applies the last frame (anim_end_apply) after the recovery time and mash reset.
void state_56_knocked_over_top_rope_body() {
    Wrestler *w = g_cur_wrestler;
    s16 anim;
    switch (w->state_step) {
    case 0:
        // The asm also tests flags_hi with a mask of 0 (the high half of a 64-bit test); it never passes.
        if (w->flags_lo & flags_lo::OnApron) {
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone);  // ring_zone is not checked
            if (w->hit_flags & (hit_flags::OffApron | hit_flags::OffApronByRunner)) {
                if (w->hit_flags & hit_flags::OffApron)
                    anim = 3388;
                else
                    anim = 3381;
            } else {
                anim = 3381;
            }
            wrestler_set_anim(w, anim, 2);
        } else {
            if (w->hit_flags & hit_flags::KnockedBack) {  // stagger reaction
                if (w->hit_flags & hit_flags::FromBehind)
                    anim = 3041;
                else
                    anim = 3042;
            } else {
                if (w->hit_flags & hit_flags::FromBehind)
                    anim = 3038;
                else
                    anim = 3040;
            }
            wrestler_set_anim(w, anim, 2);
            pair_scripted_place(w, nullptr);
        }
        w->state_step++;
        return;
    case 1:
        if (!(w->flags_lo & flags_lo::OnApron))
            pair_slide_step(w, nullptr);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->flags_lo & flags_lo::OnApron) {
            wrestler_set_generic_move(w, 18);
            apply_damage(w, g_cur_opponent, w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
            // Signed halving of the full return value (rounds toward zero).
            w->count_timer = (s16)((s32)escape_time(w, nullptr, 0) / 2);
            mash_count(w, 0, 0);
            return;
        }
        {
            s16 move;
            switch (w->anim_id) {
            case 3388: move = 33; break;
            case 3381: move = 34; break;
            default: move = 17; break;
            }
            wrestler_set_generic_move(w, move);
        }
        apply_damage(w, g_cur_opponent, w);
        if (wrestler_health_eff(w) < 25) {
            pose_lying_set_flags(w);  // sets or clears face down (flags_lo 0x8000) by the pose; result unused
            if (w->flags_lo & flags_lo::FaceDown)  // face down
                anim = 3053;
            else
                anim = 3052;
            wrestler_set_anim(w, anim, 1);
            w->state_step++;
            return;
        }
        wrestler_settle_pose(w);
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        w->count_timer = escape_time(w, nullptr, 0);
        mash_count(w, 0, 0);
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    default:
        return;
    }
}

// N64 0x800CEDD0: which side of a lying wrestler `angle` (the approacher's facing to it) comes from.
// - 2 from in front (1537 or more off).
// - 0 from behind (within 512 of its facing).
// - Else 3 / 1 by the sign.
// - The sides swap by two for one lying face down (flags_lo FaceDown, 0x8000).
// Revenge: cover_side_pick (0x800C9AC0). The face-down bit is flags_lo 0x8000 (Revenge 0x200000); the
// result is an s16.
s16 cover_side_pick(Wrestler *lying, s32 angle) {
    s32 angle_off = angle_diff(lying->facing, angle);
    s16 side;
    if (abs_i(angle_off) >= 1537)
        side = 2;
    else if (abs_i(angle_off) < 512)
        side = 0;
    else if (angle_off < 0)
        side = 1;
    else
        side = 3;
    // The asm also tests flags_hi with a mask of 0 (the high half of a 64-bit test); it never passes.
    if (lying->flags_lo & flags_lo::FaceDown)  // face down
        side = (s16)((side + 2) & 3);
    return side;
}

// N64 0x800CFE44: states 0x32 (the pin) and 0x38 (the pin after a move), the one pinned.
// - Step 0: flags_hi 0x800; the attacker's animation + 1 in 0x32 (and fall_move -1), else its move
//   animation 1; the two per-slot clocks at 0x800F1BB8 / 0x800F1BB0 cleared; with pins on (rule 0x20):
//   30 frames on the floor, else A_PINS_TAKEN + 1, escape_time(.., 1) capped at 87 while fewer
//   than 2 ring kick-outs, and flags_lo 0x400 (being counted) when singles or both are legal and this one
//   is not out; 5 frames with pins off; the mash counter reset.
// - Step 1: flags_hi 0x800; the mash and the count down (the stick or the debug Z holds it at 1); the
//   kick-out (attacker's state_flags 0x02, move 19 and its hit); the hold's damage every 31 frames in
//   0x38; the rope break (state_flags 0x04) under rule 0x02 off the floor; the counted flag cleared once
//   the attacker has an outcome; the attacker's ending bit (0x20) starts the end animation (mode 6) and a
//   kicked-out pin in the ring counts in A_PIN_KICKOUTS; once the animation is over the clock at
//   0x800F1BB0 counts up.
// - Step 2: follows the attacker; at the end wrestler_settle_pose (match decided and out) or state
//   0x27 with flags_hi 0x80000; in 0x38 also move_aftermath_check.
// - Step 3 (the start when a dive lands in the pin; the diver is the pinner): 3184, the diver's hit.
// - Step 4: turns a quarter from the attacker's facing, then step 0 again with the rerun bit.
// Revenge: state_39_pin_defender_body (0x800CA758).
// - Step 0 clears a second per-slot clock (0x800F1BB0), uses escape_time with no SPECIAL roll, the
//   87 cap has no spirit / health test, the counted flag needs singles (match type 0x200 clear) or both
//   legal, and not out (flags_lo 0x100); no minimum of 15.
// - Step 1: debug Z (g_debug_flags 1) holds the time at 1 like the stick; the kick-out stamps move 19
//   and calls apply_damage(w, w, o); the rope break calls hud_rope_break_message (no legal test); the counted
//   flag is cleared on any outcome; the ring kick-out count needs only LOC_RING and the kick-out bit (no
//   rule test); the step does not end after the end animation starts: the clock at 0x800F1BB0 counts
//   while the animation is over.
// - Step 2: in 0x32 the match-decided-and-out case (g_match_flags 0x40 and flags_lo 0x100) settles by
//   pose, else 0x27; in 0x38 also the attacker's move flags 4 and the floor, then move_aftermath_check
//   (attacker, self, 2).
// - Step 3 is 3184 with the diver's hit (g_cur_rec_c).
void state_32_pin_defender_body() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    switch ((u16)w->state_step) {
    case 0: {
        w->flags_hi |= flags_hi::InHold;  // held in a pin (64-bit or: hi 0x800, lo 0)
        s16 anim;
        if (w->state == state::PinDefender) {  // 0x32
            anim = (s16)(o->anim_id + 1);
            w->fall_move = -1;
        } else {
            anim = move_anim_id(o, 1);
        }
        wrestler_set_anim(w, anim, 1);
        // s16[4] at 0x800F1BB8: the hold's damage clock; s16[4] at 0x800F1BB0: frames step 1 goes on after its
        // animation is over (no reader found)
        mem_w16(0x800F1BB8 + 2 * (s32)g_cur_slot, 0);
        mem_w16(0x800F1BB0 + 2 * (s32)g_cur_slot, 0);
        if (mem_u16(A_MATCH_RULES) & match_rules::Pin) {  // pins on
            // The asm also tests flags_hi with a mask of 0 in each of these flag tests; it never passes.
            if (w->flags_lo & flags_lo::OnFloor) {  // never counted
                w->escape = 30;
            } else {
                u32 pins_taken = A_PINS_TAKEN + 2 * (s32)g_cur_slot;
                mem_w16(pins_taken, (u16)(mem_s16(pins_taken) + 1));
                w->escape = escape_time(w, o, 1);
                if (mem_s16(A_PIN_KICKOUTS + 2 * (s32)g_cur_slot) < 2 && w->escape >= 88)
                    w->escape = 87;
                // Singles (match type 0x200 clear), or both legal (flags_lo 0x2); and this one not out (0x100).
                if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag) || ((w->flags_lo & flags_lo::Legal) && (o->flags_lo & flags_lo::Legal))) {
                    if (!(w->flags_lo & flags_lo::Out))
                        w->flags_lo |= flags_lo::PinCount;  // being counted
                }
            }
        } else {
            w->escape = 5;
        }
        mash_count(w, 0, 0);
        w->state_step++;
        return;
    }
    case 1: {
        w->flags_hi |= flags_hi::InHold;  // held in a pin
        s16 mash = (s16)mash_count(w, g_cur_pressed, 1);
        if (mash != 0 && (mash == 1 || mash == 3)) {
            w->escape--;
            if (mash == 3)
                w->escape--;
        }
        w->escape--;
        if (g_cur_far != 0)
            w->escape = 1;
        if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (g_cur_buttons & btn::Z))  // debug: Z holds the pin
            w->escape = 1;
        // no outcome yet: kicked out
        if (w->escape < 0 && !(o->state_flags & (state_flags::Outcome | state_flags::Ending))) {
            o->state_flags |= state_flags::Escaped;
            wrestler_set_generic_move(w, 19);
            apply_damage(w, w, o);
        }
        if (w->state == state::PinFromMoveDefender) {  // 0x38: the hold's damage
            u32 hold_clock = 0x800F1BB8 + 2 * (s32)g_cur_slot;
            mem_w16(hold_clock, (u16)(mem_s16(hold_clock) + 1));
            if (mem_s16(0x800F1BB8 + 2 * (s32)g_cur_slot) >= 31) {
                apply_damage(o, o, w);
                mem_w16(0x800F1BB8 + 2 * (s32)g_cur_slot, 0);
            }
        }
        if (keep_in_bounds_pair(w, o, 4.0f, 0xFFFFE) != 0) {  // at the ropes
            if (!(o->state_flags & (state_flags::Outcome | state_flags::Ending)) && (mem_u16(A_MATCH_RULES) & match_rules::RopeBreak) && !(w->flags_lo & flags_lo::OnFloor)) {
                o->state_flags |= state_flags::RopeBreak;
                hud_rope_break_message();
            }
        }
        if (o->state_flags & (state_flags::Outcome | state_flags::Ending))
            w->flags_lo &= (u32)~flags_lo::PinCount;  // no longer counted (the asm also ands flags_hi with -1)
        if (o->state_flags & state_flags::Ending) {  // the attacker is ending the pin
            if ((w->flags_lo & flags_lo::InRing) && (o->state_flags & state_flags::Escaped)) {  // kicked out
                u32 kickouts = A_PIN_KICKOUTS + 2 * (s32)g_cur_slot;
                mem_w16(kickouts, (u16)(mem_s16(kickouts) + 1));
            }
            s16 anim;
            if (w->state == state::PinDefender) {  // 0x32
                anim = (s16)(o->anim_id + 1);
            } else {
                s16 end_offset;
                if (o->state_flags & state_flags::BrokenUp)
                    end_offset = 7;
                else if (o->state_flags & state_flags::Defeated)
                    end_offset = 5;
                else
                    end_offset = 3;
                anim = move_anim_id(o, end_offset);
            }
            wrestler_set_anim(w, anim, 6);
            w->state_step++;
        }
        if (w->anim_frames_left <= 0) {
            u32 after_end_clock = 0x800F1BB0 + 2 * (s32)g_cur_slot;
            mem_w16(after_end_clock, (u16)(mem_s16(after_end_clock) + 1));
        }
        return;
    }
    case 2:
        pair_follow(w, o, nullptr, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state == state::PinDefender) {  // 0x32
            // winner decided, this one out
            if ((mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver) && (w->flags_lo & flags_lo::Out)) {
                wrestler_settle_pose(w);
            } else {
                w->flags_hi |= flags_hi::SettleGetUp;  // settle / get up (64-bit or: hi 0x80000, lo 0)
                wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
            }
            return;
        }
        if ((w->flags_lo & flags_lo::OnFloor) || (o->move & move_flags::DefenderStaysDown) ||
            // floor, move flag 4, or decided and out
            ((mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver) && (w->flags_lo & flags_lo::Out))) {
            wrestler_settle_pose(w);
        } else {
            w->flags_hi |= flags_hi::SettleGetUp;  // settle / get up
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        move_aftermath_check(o, w, 2);
        return;
    case 3:
        wrestler_set_anim(w, 3184, 1);
        apply_damage(g_cur_rec_c, g_cur_rec_c, w);  // the diver's hit (World Tour's g_cur_partner)
        w->state_step++;
        return;
    case 4: {
        keep_in_bounds_pair(w, o, 4.0f, 0xFFFFE);
        s32 target_angle = angle_diff(w->facing, o->facing);
        if (target_angle < 0)
            target_angle = angle_add(o->facing, -1024);
        else
            target_angle = angle_add(o->facing, 1024);
        wrestler_turn_toward(w, target_angle, 22, 0);
        if (w->anim_frames_left > 0)
            return;
        if (o->state_step == 3)
            return;
        w->state_step = 0;
        w->flags_lo |= flags_lo::RunAgain;  // rerun the state this frame
        return;
    }
    default:
        return;
    }
}

// N64 0x800D09BC: state 0x33, a ground grapple on a downed opponent (the one taken is in 0x34): walks to
// its head or feet, then either the move (A) or the drag (L, or ground_side 0x10).
// Revenge: state_3A_ground_grapple_attacker_body (0x800CB054). What differs:
// - the step 0 animations are 3056 / 3181 (flags_hi 0x1000000);
// - the walk's turn sets flags_lo 0x10000000 on arrival (Revenge flags_hi 0x01);
// - at the place A held goes to the move (step 3) first; L held (not A + d-pad) or ground_side 0x10
//   (not flags_lo 0x09) starts the drag;
// - the move: ground_grapple_start, then move_use_count on the one whose move plays: the opponent when
//   reversed (Revenge counts that one in its defender body);
// - step 4 hits with apply_damage and leaves through move_chain_check, else clears flags_lo 0x4000000
//   before pair_slot;
// - the lift is 3190 (+ 8 at its legs, + 16 face down);
// - the drag is held with L, not A.
// Steps:
// - Step 0: the walk animation (3056 or 3181).
// - Step 1, the place: ground_side 0x02 when the opponent lies face down (flags_lo 0x8000), 0x01 at its
//   head; 130 from it at the head, 150 at the legs; ground_approach_plan.
// - Step 2: walks there and turns to it; at the end the move (A, step 3) or the drag (L or ground_side
//   0x10, step 5), else step 3.
// - Step 3: ground_grapple_start: the reversal (state_flags 0x02) or the move (0x01), step 4.
// - Step 4: follows; the hit one frame from the end; at the end move_chain_check or the settle (0x27).
// - Step 5, the lift: 3190 / 3198, + 16 face down; then + 2.
// - Step 6, the drag: L held keeps it, the d-pad turns the pair; the opponent escaping (0x10) or L
//   released (0x08) ends it (state_flags 0x20) with animation + 4.
// - Step 7: at the end the settle (0x27).
void state_33_ground_grapple_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    // 0x800F0730: the approach plan of each slot, 48 bytes (Revenge's 0x800FACF8). 0x800F1BC0: the drag's
    // record {dx, dist, dz, angle} from vec_xz_dist_angle, 16 bytes a slot (Revenge's 0x800EB578).
    switch (w->state_step) {
    case 0: {
        // The flags word pair is tested as one u64: hi 0x1000000, lo 0 (the lo test is always false).
        s16 anim;
        if (g_cur_wrestler->flags_hi & flags_hi::FromCrouch)
            anim = 3056;
        else
            anim = 3181;
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1: {
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown)  // lying face down
            g_cur_wrestler->ground_side |= 2;
        // the angle toward the opponent, as in Revenge
        s32 angle_gap = abs_i(angle_diff(g_cur_opponent->facing, mem_s32(A_FACING_TO_OPPONENT)));
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown) {
            if (!(angle_gap < 1025))
                g_cur_wrestler->ground_side |= 1;  // at its head
        } else {
            if (angle_gap < 1024)
                g_cur_wrestler->ground_side |= 1;  // at its head
        }
        // ? offset.y is never written (stack contents in the original); point_at_offset reads x and z only.
        Vec3 offset = {0.0f, 0.0f, 0.0f};
        offset.x = 0.0f;
        if (g_cur_wrestler->ground_side & 1)
            offset.z = -130.0f;
        else
            offset.z = 150.0f;
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown)
            offset.z = -offset.z;
        // ? point_at_offset writes x and z only; target.y is stack contents in the original.
        Vec3 target = {0.0f, 0.0f, 0.0f};
        point_at_offset(&g_cur_opponent->pos, &offset, g_cur_opponent->facing, &target);
        ground_approach_plan(g_cur_opponent, g_cur_wrestler, &target, A_APPROACH_PTS + 48u * (u32)(s32)g_cur_slot);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];  // into the walk
    case 2: {
        keep_in_bounds_pair_c(g_cur_wrestler, g_cur_opponent, 4.0f, A_APPROACH_PTS + 48u * (u32)(s32)g_cur_slot, 0xFFFFE);
        s16 done = (s16)ground_approach_step(g_cur_wrestler, A_APPROACH_PTS + 48u * (u32)(s32)g_cur_slot);
        // flags_on_arrive: hi word 0, lo word 0x10000000 (flags_lo 0x10000000).
        s8 turned = (s8)wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 341, 0x10000000ull);
        done = (s16)(done + turned);
        if (done != 2)
            return;
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new state now
        if (g_cur_buttons & btn::A) {
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);  // the move
        } else if (g_cur_buttons & btn::L) {
            // The drag: the distance and angle from the opponent to this wrestler, kept.
            u32 drag[4];  // the callee's 16-byte record, copied into the slot's entry at 0x800F1BC0
            vec_xz_dist_angle(&g_cur_opponent->pos, &g_cur_wrestler->pos, drag);
            for (u32 i = 0; i < 4; i++)
                mem_w32(0x800F1BC0u + 16u * (u32)(s32)g_cur_slot + 4 * i, drag[i]);
            g_cur_wrestler->state_step = 5;
        } else if (g_cur_wrestler->ground_side & 0x10) {
            u32 drag[4];  // as above
            vec_xz_dist_angle(&g_cur_opponent->pos, &g_cur_wrestler->pos, drag);
            for (u32 i = 0; i < 4; i++)
                mem_w32(0x800F1BC0u + 16u * (u32)(s32)g_cur_slot + 4 * i, drag[i]);
            g_cur_wrestler->state_step = 5;
        } else {
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        return;
    }
    case 3:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
        if (ground_grapple_start(g_cur_wrestler, g_cur_opponent)) {
            g_cur_wrestler->state_flags |= 2;  // reversed
            s16 anim = move_anim_id(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 2);
            move_use_count(g_cur_opponent);
            return;
        }
        {
            g_cur_wrestler->state_flags |= 1;
            s16 anim = move_anim_id(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 2);
            move_use_count(g_cur_wrestler);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        return;
    case 4:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left == 1)
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        if (move_chain_check(g_cur_wrestler, g_cur_opponent)) {
            // (unreachable in the original: a compare of the two anim players' frame_count bytes (+0x35C)
            // whose branch goes to the next instruction either way.)
            return;
        }
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // clear 0x4000000 (Revenge's PairLeader)
        g_cur_wrestler->pair_slot = -1;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    case 5: {
        g_cur_wrestler->state_flags |= 4;
        s16 anim = 3190;
        if (!(g_cur_wrestler->ground_side & 1))
            anim = (s16)(anim + 8);  // at its legs
        if (g_cur_wrestler->ground_side & 2)
            anim = (s16)(anim + 16);  // face down
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_wrestler->anim_id + 2), 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 6: {
        if (!(g_cur_opponent->state_flags & 0x18)) {
            if (g_cur_buttons & btn::L) {
                s16 dpad = (s16)dpad_dir8(g_cur_buttons);
                if (dpad != 0) {
                    s32 turn = angle_diff(g_cur_wrestler->facing, mem_s32(A_DPAD_ANGLES + 4u * (u32)(s32)dpad));
                    if (!(abs_i(turn) < 227) && abs_i(turn) < 1821) {
                        if (turn < 0)
                            turn = -11;
                        else
                            turn = 11;
                        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, turn);
                        g_cur_opponent->facing = angle_add(g_cur_opponent->facing, turn);
                        u32 drag_angle = 0x800F1BCCu + 16u * (u32)(s32)g_cur_slot;  // the kept angle (+0xC)
                        mem_w32(drag_angle, (u32)angle_add(mem_s32(drag_angle), turn));
                    }
                }
                // ? offset.y is never written (stack contents in the original); point_at_offset reads x and z only.
                Vec3 offset = {0.0f, 0.0f, 0.0f};
                offset.x = 0.0f;
                offset.z = mem_f32(0x800F1BC4u + 16u * (u32)(s32)g_cur_slot);  // the kept distance (+4)
                // Writes the attacker's x and z straight onto the kept point.
                point_at_offset(&g_cur_opponent->pos, &offset, mem_s32(0x800F1BCCu + 16u * (u32)(s32)g_cur_slot),
                                &g_cur_wrestler->pos);
            } else {
                g_cur_opponent->state_flags |= 8;  // L released
            }
        }
        if (!(g_cur_wrestler->anim_frames_left > 0)) {
            if (g_cur_opponent->state_flags & 0x18) {
                g_cur_wrestler->state_flags |= 0x20;
                wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_wrestler->anim_id + 4), 1);
                g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            } else {
                wrestler_restart_anim(g_cur_wrestler, g_cur_wrestler->anim_id, 1);
            }
        }
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 0xFFFFE);
        return;
    }
    case 7:
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // clear 0x4000000 (Revenge's PairLeader)
        g_cur_wrestler->pair_slot = -1;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800D1588: state 0x34, taken in a ground grapple (paired with 0x33).
// Revenge: state_3B_ground_grapple_defender_body (0x800CB878). What differs:
// - step 0 only steps on (no lying_anim_settle);
// - the reversal sets the pair by hand: wrestler_set_state 0x33 / 0x34, steps 4 / 2, flags_lo 0x4000000
//   moved to this wrestler, pair_slot this one -> the opponent, -1 on the opponent, and the opponent's
//   opponent and pair_other set to this slot (no move_stat_count / move_use_count);
// - step 4 has an empty test of the anim frames;
// - step 5's settle bit is flags_hi 0x80000 (Revenge's SettleGetUp has another value).
// Steps:
// - Step 0: on to step 1.
// - Step 1: the one try (ground_grapple_defend), then by the attacker's state_flags: 0x01 its move
//   animation 1, step 2; 0x02 reversed, the pair the other way; 0x04 the drag, its animation + 1, step 3.
// - Step 2: follows; at the end the aftermath.
// - Step 3: the attacker's animation + 1.
// - Step 4, being dragged: recover_tick_ground gets it free (state_flags 0x10).
// - Step 5: at the end, state_flags 0x08 lying (0x28 step 1), else the settle (0x27).
void state_34_ground_grapple_defender_body() {
    switch (g_cur_wrestler->state_step) {
    case 0:
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 1:
        g_cur_wrestler->flags_hi |= flags_hi::Busy;
        ground_grapple_defend(g_cur_wrestler, g_cur_opponent, g_cur_pressed);
        if (g_cur_opponent->state_flags & 1) {
            s16 anim = move_anim_id(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 6);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        } else if (g_cur_opponent->state_flags & 2) {  // reversed
            s16 anim = move_anim_id(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 6);
            wrestler_set_state(g_cur_wrestler, state::GroundGrappleAttacker);
            wrestler_set_state(g_cur_opponent, state::GroundGrappleDefender);
            g_cur_wrestler->state_step = 4;
            g_cur_opponent->state_step = 2;
            g_cur_wrestler->flags_lo |= flags_lo::PairLeader;
            g_cur_opponent->flags_lo &= (u32)~flags_lo::PairLeader;   // clear 0x4000000
            g_cur_wrestler->pair_slot = g_cur_opp_slot;
            g_cur_opponent->pair_slot = -1;
            g_cur_opponent->opponent = g_cur_slot;
            g_cur_opponent->pair_other = g_cur_slot;
        } else if (g_cur_opponent->state_flags & 4) {  // the drag
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 6);
            g_cur_wrestler->state_step = 3;
        }
        return;
    case 2:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 8.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
        return;
    case 3:
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 4:
        // (unreachable in the original: a test of anim_frame < 11, the opponent's anim_frame differing and
        // its state being 0x33, whose branches all go to the next statement; it only reads.)
        if (recover_tick_ground(g_cur_wrestler, g_cur_pressed, g_cur_far))
            g_cur_wrestler->state_flags |= 0x10;  // free
        if (!(g_cur_wrestler->anim_frames_left > 0)) {
            if (g_cur_opponent->state_flags & 0x20) {
                wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 1);
                g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            } else {
                wrestler_restart_anim(g_cur_wrestler, g_cur_wrestler->anim_id, 1);
            }
        }
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        return;
    case 5:
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_wrestler->state_flags & 8) {
            wrestler_set_state_now(g_cur_wrestler, state::LyingDown);
            g_cur_wrestler->state_step = 1;
        } else {
            g_cur_wrestler->flags_hi |= flags_hi::SettleGetUp;  // (Revenge's SettleGetUp)
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        }
        return;
    default:
        return;
    }
}

// N64 0x800D1CE8: the one taken in a ground grapple (w) gets one try: the first press of A, B, L or R
// sets ground_side 0x04 on the attacker (o), and chance_roll kind 0 succeeding sets 0x08 (the reversal).
// With debug flag 0x01, Z held on this wrestler's pad forces 0x08.
// Revenge: ground_grapple_defend (0x800CBD5C). No flags_lo tests (Revenge returns when only the attacker
// has its finisher bit, or for a noncombatant); the debug Z shortcut is new here.
void ground_grapple_defend(Wrestler *w, Wrestler *o, u16 pressed) {
    // pad held
    if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (mem_u16(A_PADS + 12u * (u32)(s32)w->slot + 4) & btn::Z))
        o->ground_side |= 8;
    if (!(o->ground_side & 4) && (pressed & (btn::A | btn::B | btn::L | btn::R))) {
        o->ground_side |= 4;
        if (chance_roll(w, nullptr, 0))
            o->ground_side |= 8;
    }
}

// N64 0x800DA440: picking a downed opponent up (the one picked up is in 0x2E).
// Revenge: state_32_pick_up_downed_opponent_attacker_body (0x800C78F0). What differs:
// - no flags_hi Busy in steps 0-2; step 0 plays 3062 (no anim_pick);
// - step 2 also waits for the animation to end before choosing;
// - the animations: 3073 / 3063 (face down / up) from one side, 3071 / 3065 from the other; the
//   reversals 3080-3086; the end 2940 after 3084 / 3086; below 3080 state 0x27, else
//   wrestler_settle_pose;
// - step 4 clears flags_lo 0x4000000 before pair_slot;
// - the per-slot globals are 0x800F0730 (walk plan) and 0x800F1CF0 (facing to turn to).
// Steps:
// - Step 0: 3062 (mode 3).
// - Step 1: the side the opponent is seen from (angle_diff of its facing and 0x800F072C): x -90 / +90,
//   facing a quarter turn in (1024 / -1024), z 0 face down or 10; the walk plan to that spot.
// - Step 2: walks and turns (56 a frame); both done and the animation over: the lift (mode 2),
//   state_flags 0x01 (the opponent follows).
// - Step 3: at its end the reversal animation (state_flags 0x02) or the animation + 4.
// - Step 4: at its end 2940 after 3084 / 3086; else the settle; both unpair.
// - Step 5: the opponent's move animation 1.
void state_2D_pick_up_downed_opponent_attacker_body() {
    switch (g_cur_wrestler->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, 3062, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 1: {
        // the angle toward the opponent, as in Revenge
        s32 turn = angle_diff(g_cur_opponent->facing, mem_s32(A_FACING_TO_OPPONENT));  // first the side, then the turn
        // ? offset.y is never written (stack contents in the original); point_at_offset reads x and z only.
        Vec3 offset = {0.0f, 0.0f, 0.0f};
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown) {  // lying face down
            if (turn < 0) {
                offset.x = -90.0f;
                turn = 1024;
            } else {
                offset.x = 90.0f;
                turn = -1024;
            }
            offset.z = 0.0f;
        } else {
            if (turn < 0) {
                offset.x = -90.0f;
                turn = 1024;
            } else {
                offset.x = 90.0f;
                turn = -1024;
            }
            offset.z = 10.0f;
        }
        // ? point_at_offset writes x and z only; target.y is stack contents in the original.
        Vec3 target = {0.0f, 0.0f, 0.0f};
        point_at_offset(&g_cur_opponent->point_120, &offset, g_cur_opponent->facing, &target);
        // The walk plan: 48 bytes per slot at 0x800F0730 (Revenge's 0x800FACF8).
        ground_approach_plan(g_cur_opponent, g_cur_wrestler, &target, A_APPROACH_PTS + 48u * (u32)(s32)g_cur_slot);
        // The facing to turn to: s32 per slot at 0x800F1CF0 (Revenge's 0x800EB520).
        mem_w32(0x800F1CF0u + 4u * (u32)(s32)g_cur_slot, (u32)angle_add(g_cur_opponent->facing, turn));
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 2: {
        keep_in_bounds_pair_c(g_cur_wrestler, g_cur_opponent, 2.0f, A_APPROACH_PTS + 48u * (u32)(s32)g_cur_slot, 2);
        s16 done = (s16)ground_approach_step(g_cur_wrestler, A_APPROACH_PTS + 48u * (u32)(s32)g_cur_slot);
        s8 turned = (s8)wrestler_turn_toward(g_cur_wrestler, mem_s32(0x800F1CF0u + 4u * (u32)(s32)g_cur_slot), 56, 0);
        done = (s16)(done + turned);
        if (done != 2)
            return;
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        s16 anim;
        if (angle_diff(g_cur_opponent->facing, mem_s32(A_FACING_TO_OPPONENT)) < 0)
            anim = (g_cur_opponent->flags_lo & flags_lo::FaceDown) ? 3073 : 3063;  // face down / up
        else
            anim = (g_cur_opponent->flags_lo & flags_lo::FaceDown) ? 3071 : 3065;
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        g_cur_wrestler->state_flags |= 1;  // tells the one picked up to follow
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        if (g_cur_wrestler->state_flags & 2) {  // reversed by the one picked up
            s16 anim;
            switch (g_cur_wrestler->anim_id) {
            case 3063: anim = 3080; break;
            case 3065: anim = 3082; break;
            case 3071: anim = 3084; break;
            case 3073: anim = 3086; break;
            default:
                // ? the original passes its uninitialised stack slot (no animation chosen); step 2 only
                // starts these four.
                WT_UNDECOMPILED("reversal from an animation other than 3063/3065/3071/3073");
            }
            wrestler_set_anim(g_cur_wrestler, anim, 1);
        } else {
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_wrestler->anim_id + 4), 0);
        }
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 4:
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_wrestler->anim_id == 3084 || g_cur_wrestler->anim_id == 3086) {
            wrestler_set_anim(g_cur_wrestler, 2940, 1);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        if (g_cur_wrestler->anim_id < 3080)
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        else
            wrestler_settle_pose(g_cur_wrestler);
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // clear 0x4000000 (Revenge's PairLeader)
        g_cur_wrestler->pair_slot = -1;
        return;
    case 5: {
        s16 anim = move_anim_id(g_cur_opponent, 1);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        return;
    }
    default:
        return;
    }
}

// N64 0x800DAAF0: being picked up off the mat (the defender's side of state 0x2E; the attacker's side
// sets state_flags 0x01 / reads 0x02 on this wrestler's opponent record).
// Revenge: state_33_pick_up_downed_opponent_defender_body (0x800C7E6C). Four steps, not five:
// - no lying_anim_settle step (World Tour's step 0 is Revenge's step 1);
// - step 0 has no flags_lo noncombatant test before the health check, chance_roll kind 13 (Revenge 12);
// - the reversal sets move 70 (50%) or 71 with wrestler_start_move after animations 3083 / 3085
//   (Revenge: 0x44 at 75% / 0x45 with wrestler_start_move after 3926 / 3928);
// - the end plays 2941 (facing as the attacker) or, below 3079, wrestler_settle_pose, else state 0x27;
// - step 3 sets both states, the pair-leader bit and the pair slots inline (Revenge:
//   wrestler_pair_set_state_move and grapple_flags 0x440 / 0x442 on both).
// Steps:
// - Step 0: flags_hi 0x4; on the attacker's state_flags 0x01 the attacker's animation + 1 (mode 6); at
//   128 health or less, chance_roll kind 13 reverses (state_flags 0x02 on the attacker); next step.
// - Step 1: at the animation's end, reversed: the attacker's animation - 1 and, for 3083 / 3085, move 70
//   or 71; else own animation + 4 (mode 0); next step.
// - Step 2: at the animation's end, anim_end_apply; after 3083 / 3085, 2941 with the
//   attacker's facing; below 3079 wrestler_settle_pose, else state 0x27.
// - Step 3: own move animation 0, states 0x4C / 0x4D, pair-leader bit and pair slots.
void state_2E_pick_up_downed_opponent_defender_body() {
    switch (g_cur_wrestler->state_step) {
    case 0:
        g_cur_wrestler->flags_hi |= flags_hi::Busy;  // the 64-bit OR leaves flags_lo as is
        if (!(g_cur_opponent->state_flags & 0x1))  // the attacker has started the pick-up
            return;
        wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 6);
        if (wrestler_health_eff(g_cur_wrestler) < 129) {
            if (chance_roll(g_cur_wrestler, nullptr, 13))
                g_cur_opponent->state_flags |= 0x2;  // reversed
        }
        g_cur_wrestler->state_step++;
        return;
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        if (g_cur_opponent->state_flags & 0x2) {
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id - 1), 1);
            switch (g_cur_wrestler->anim_id) {
            case 3083:
            case 3085: {
                s16 move;
                if (chance_check(500))
                    move = 70;
                else
                    move = 71;
                wrestler_start_move(g_cur_wrestler, g_cur_slot, move);
                break;
            }
            default:
                break;
            }
        } else {
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_wrestler->anim_id + 4), 0);
        }
        g_cur_wrestler->state_step++;
        return;
    case 2:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_wrestler->anim_id == 3083 || g_cur_wrestler->anim_id == 3085) {
            wrestler_set_anim(g_cur_wrestler, 2941, 1);
            g_cur_wrestler->facing = g_cur_opponent->facing;
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_wrestler->anim_id < 3079)
            wrestler_settle_pose(g_cur_wrestler);
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 39
        return;
    case 3: {
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        wrestler_set_state(g_cur_wrestler, state::CarryMoveAttacker);  // 76
        wrestler_set_state(g_cur_opponent, state::CarryMoveDefender);  // 77
        g_cur_wrestler->flags_lo |= flags_lo::PairLeader;
        g_cur_opponent->flags_lo &= (u32)~flags_lo::PairLeader;            // not pair leader (flags_hi & -1: unchanged)
        g_cur_wrestler->pair_slot = g_cur_opp_slot;
        g_cur_opponent->pair_slot = -1;
        g_cur_opponent->pair_other = g_cur_slot;
        g_cur_opponent->opponent = g_cur_slot;
        return;
    }
    default:
        return;
    }
}

// N64 0x800DAF50: flipping a downed opponent over (walks beside it and turns it over; no pin follows;
// the opponent reads this wrestler's state_flags 0x01).
// Revenge: state_30_flip_downed_opponent_attacker_body (0x800C8188). Same four steps and the same spots
// and turns per side; differs in:
// - the walk is 3181 (Revenge 4025); the flip is 3103 + 2 * dir (3095 + 2 * dir face down; Revenge
//   3947 / 3939);
// - cover_side_pick's angle is the s32 at 0x800F072C; the turn table is 0x800F1D00, the walk plan
//   0x800F0730 (48 bytes per slot);
// - step 3 calls anim_end_apply (Revenge anim_end_apply) and clears the pair-leader bit
//   0x04000000 before pair_slot.
// Steps:
// - Step 0: 3181 (mode 3).
// - Step 1: the side (cover_side_pick -> dir), the spot beside the opponent and the facing to turn to;
//   face down: the spot negated and the facing + 2048; the spot turned by the opponent's facing; the walk
//   plan.
// - Step 2: bounds, walks and turns (113 a frame); both done and the animation over: the flip animation
//   (mode 2), state_flags 0x01.
// - Step 3: bounds; with one frame left unpairs, anim_end_apply and state 0x27.
void state_2B_flip_downed_opponent_attacker_body() {
    switch (g_cur_wrestler->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, 3181, 3);
        g_cur_wrestler->state_step++;
        return;
    case 1: {
        // the angle toward the opponent, as in Revenge
        g_cur_wrestler->dir = cover_side_pick(g_cur_opponent, mem_s32(A_FACING_TO_OPPONENT));
        // offset.y is never written: point_at_offset reads x and z only.
        Vec3 offset = {0.0f, 0.0f, 0.0f};
        s32 turn = 0;
        switch (g_cur_wrestler->dir) {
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
            // Unreachable: cover_side_pick only returns 0-3 (the original would leave the offset and the
            // turn as they were on the stack).
            WT_UNDECOMPILED("state_2B_flip_downed_opponent_attacker_body: cover_side_pick outside 0-3");
            break;
        }
        // The facing to turn to: s32 per slot at 0x800F1D00 (Revenge's 0x800EB530 table).
        mem_w32(0x800F1D00 + 4 * (s32)g_cur_slot, (u32)angle_add(turn, g_cur_opponent->facing));
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown) {  // lying face down (64-bit test, flags_hi part 0)
            offset.x = -offset.x;
            offset.z = -offset.z;
            mem_w32(0x800F1D00 + 4 * (s32)g_cur_slot,
                    (u32)angle_add(mem_s32(0x800F1D00 + 4 * (s32)g_cur_slot), 2048));
        }
        // target.y is not written here (point_at_offset writes x and z only).
        Vec3 target = {0.0f, 0.0f, 0.0f};
        point_at_offset(&g_cur_opponent->pos, &offset, g_cur_opponent->facing, &target);
        // The walk plan: 48 bytes per slot at 0x800F0730 (Revenge's A_APPROACH_PTS).
        ground_approach_plan(g_cur_opponent, g_cur_wrestler, &target, A_APPROACH_PTS + 48 * (s32)g_cur_slot);
        g_cur_wrestler->state_step++;
    }
        [[fallthrough]];
    case 2: {
        keep_in_bounds_pair_c(g_cur_wrestler, g_cur_opponent, 2.0f, A_APPROACH_PTS + 48 * (s32)g_cur_slot, 2);
        s16 done = ground_approach_step(g_cur_wrestler, A_APPROACH_PTS + 48 * (s32)g_cur_slot);
        s8 turned = (s8)wrestler_turn_toward(g_cur_wrestler, mem_s32(0x800F1D00 + 4 * (s32)g_cur_slot), 113, 0);
        done = (s16)(done + turned);
        if (done != 2)
            return;
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        s16 anim = (s16)(g_cur_wrestler->dir * 2 + 3103);
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown)  // lying face down
            anim = (s16)(anim - 8);
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        g_cur_wrestler->state_flags |= 0x1;  // flipping: the opponent's side reads it
        g_cur_wrestler->state_step++;
        return;
    }
    case 3:
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 2);
        if (g_cur_wrestler->anim_frames_left != 1)
            return;
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // not pair leader (flags_hi & -1: unchanged)
        g_cur_wrestler->pair_slot = -1;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 39
        return;
    default:
        return;
    }
}

// N64 0x800A3DE8: the time down (escape, +0x16) counts down one, and one more when the mash counter
// reaches its threshold (every 4 counted presses, 8 in state 0x34). Returns 1 once it is below 0, else 0.
// Revenge: recover_tick (0x800D7894). No difference found (mash_count's result is compared as a full word).
s32 recover_tick(Wrestler *w, u16 pressed) {
    w->escape = (s16)(w->escape - 1);
    if (mash_count(w, pressed, 1) == 1)
        w->escape = (s16)(w->escape - 1);
    if (w->escape < 0)
        return 1;
    return 0;
}

// N64 0x800ABEB4: state 0x28, lying down. The time down comes from escape_time kind 0; mashing
// shortens it; at its end the wrestler gets up (0x3C) unless the stick is pushed or someone dives at him.
// Revenge: state_2C_lying_down (0x800A2050). What differs:
// - seven steps, not nine; no per-slot s16 zeroed, no match_play_stopped / down_count_allowed tests;
// - the dazed get-up is flags_hi 0x02000000 (Revenge's scratch_flags 0x01), rolled with chance_roll kind 8
//   unless the winner is decided (g_match_flags 0x40); step 2 plays its animation (3052 / 3053) and
//   goes to step 4 itself;
// - step 1 has no pose correction (an empty test is all that is left), and sets flags_lo 0x200 after 0x100;
// - step 2 has no over-the-top rule; poses 27 / 28 play 3182 / 3183;
// - step 3 gets up when the stick is not pushed (g_cur_far) and wait_for_diver is false, else zeroes the
//   time; once the winner is decided, flags_lo 0x80 gets up at once and flags_lo 0x100 stops the count;
//   there is no roll out of the ring;
// - step 4 waits for the animation's end and calls wrestler_settle_pose; steps 5-6 (the roll, set
//   from outside) pick 3242 / 3240 / 3241 and end in the settle state 0x27.
// Steps:
// - Step 0: hits_taken 0, down_count up one, the time down, the mash counter reset, the roll to get up dazed.
// - Step 1: flags_hi 0x4 / flags_lo 0x10000 (lying); the pose's lying animation (table 0x800E7202),
//   mode 1; flags_lo 0x200 after 0x100.
// - Step 2: the dazed get-up plays 3052 / 3053 (end pose 3) and goes to step 4; else poses 27 / 28 play 3182 / 3183.
// - Step 3: bounds (4.0); the time counts down and the wrestler gets up.
// - Step 4: bounds (2.0); at the animation's end the state by its end pose (0x29 after 3052 / 3053).
// - Steps 5-6: the roll away (3242 with flags_lo 0x8000; else 3240 / 3241 by the opponent's move flag
//   0x20); bounds (2.0) and at its end state 0x27.
void state_28_lying_down() {
    Wrestler *w = g_cur_wrestler;
    s16 anim;
    switch ((u16)w->state_step) {  // read with lhu
    case 0:
        w->hits_taken = 0;
        w->down_count = (s16)(w->down_count + 1);
        w->escape = escape_time(w, nullptr, 0);  // kind 0: knockdown
        mash_count(w, 0, 0);
        // the dazed get-up: rolled (kind 8) unless the winner is decided (g_match_flags 0x40)
        if (chance_roll(w, nullptr, 8) && !(mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver))
            w->flags_hi |= flags_hi::GetUpDazed;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        w->flags_hi |= flags_hi::Busy;
        w->flags_lo |= flags_lo::Down;  // lying
        // (no effect in the original: a test of end_pose against 7 and 29 whose body is empty; Revenge
        // corrects a pose outside the lying range here)
        // the lying animations by end pose (s16 table at 0x800E7202, Revenge's A_LYING_ANIMS); pose read with lb
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2 * (s32)w->end_pose), 1);
        if (w->flags_lo & flags_lo::Out)
            w->flags_lo |= flags_lo::OutSettled;
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 2:
        w->flags_lo |= flags_lo::Down;  // lying
        if ((w->flags_hi & flags_hi::GetUpDazed) && !(mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)) {
            w->flags_hi &= (u32)~flags_hi::GetUpDazed;  // the dazed get-up flag off
            if (w->flags_lo & flags_lo::FaceDown)
                anim = 3053;
            else
                anim = 3052;
            wrestler_set_anim(w, anim, 6);
            w->state_step = 4;
            return;
        }
        w->flags_hi &= (u32)~flags_hi::GetUpDazed;  // the dazed get-up flag off
        if (w->end_pose >= 27) {
            if (w->end_pose == 27)
                anim = 3182;
            else
                anim = 3183;
            wrestler_set_anim(w, anim, 6);
        }
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 3:
        w->flags_lo |= flags_lo::Down;  // lying
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (!(mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)) {  // the winner is not decided
            if (recover_tick(w, g_cur_pressed)) {
                if (g_cur_far != 0)
                    w->escape = 0;  // the stick is pushed: stays down
                else if (wait_for_diver(w))
                    w->escape = 0;  // someone is diving at him
                else
                    wrestler_set_state_now(w, state::GetUp);
            }
            return;
        }
        // the winner is decided (read through g_cur_wrestler2, the same record)
        if (w->flags_lo & flags_lo::WonFall)
            wrestler_set_state_now(w, state::GetUp);
        if (w->flags_lo & flags_lo::Out)
            return;
        if (recover_tick(w, g_cur_pressed)) {
            if (g_cur_far != 0)
                w->escape = 0;
            else if (wait_for_diver(w))
                w->escape = 0;
            else
                wrestler_set_state_now(w, state::GetUp);
        }
        return;
    case 4:
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_settle_pose(w);
        }
        return;
    case 5:
        if (w->flags_lo & flags_lo::FaceDown)
            anim = 3242;
        else if (g_cur_opponent->move & move_flags::DiveSelfDamage)  // the attacker's move flag 0x20
            anim = 3240;
        else
            anim = 3241;
        wrestler_set_anim(w, anim, 6);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 6:
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        }
        return;
    default:
        return;
    }
}

// N64 0x800ACE54: state 0x32, pinned: runs the pin defender body (0x38's handler runs it too).
// Revenge: state_39_pin_defender (0x800A2DA4). No difference found.
void state_32_pin_defender() {
    state_32_pin_defender_body();
}

// N64 0x800AEC90: state 0x53, the L evade: runs its body (2963, then 2964 from step 3, ending in 0x27).
// Revenge: state_5F_grapple_evade (0x800A4D74). Here the handler is only a wrapper; the evade itself is
// state_53_grapple_evade_body (0x800BC2C4).
void state_53_grapple_evade() {
    state_53_grapple_evade_body();
}

// N64 0x800DB46C: state 0x2C, flipped over while lying (the body its wrapper calls).
// Revenge: state_31_flip_downed_opponent_defender_body (0x800C858C). What differs:
// - two steps, no lying_anim_settle step; flags_hi 0x4 is set in step 0 only;
// - at 3 frames from the end pose_lying_set_flags (result unused), anim_end_apply and state 0x28, step 1.
void state_2C_flip_downed_opponent_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->flags_hi |= flags_hi::Busy;
        if (g_cur_opponent->state_flags & 1) {  // the flipper's cue
            wrestler_set_anim(w, (s16)(g_cur_opponent->anim_id + 1), 6);
            w->state_step = (s16)(w->state_step + 1);
        }
        return;
    case 1:
        if (w->anim_frames_left < 3) {
            pose_lying_set_flags(w);  // result unused
            anim_end_apply(w);
            wrestler_set_state_now(w, state::LyingDown);
            w->state_step = 1;
        }
        return;
    default:
        return;
    }
}

// N64 0x8009E6C4: how long w takes to recover / escape (frames), by kind, from health, spirit and the slot
// tables; never below 0. `o` is read by kinds 1, 3, 5 and 6. flags_lo 0x1000 (special) gives 0, or 60 for
// kind 3; kind 1 does not test it (the original also tests flags_hi & 0: never).
// Revenge: escape_time (0x800B6DEC). Kind 0 is 200 + 3 x last damage - (health + spirit) / 2 - 60 x
// down_count with no 1.5 / 0.65 scaling (Revenge: 180, x 80, scaled by match type and floor / apron flags);
// the parts are s16 throughout; kind 3's tail reads health with lh (lhu in Revenge).
// - Kind 0 (down): 200 + 3 x A_LAST_HEALTH_CHANGE[slot] - (health + spirit) / 2 - 60 x down_count.
// - Kind 1 (pinned): (o's spirit / 4 + 110) + 3 x A_PINS_TAKEN[slot] - (health_eff + spirit / 2); 87 when
//   that is 90 or more and w's spirit is 90 or more.
// - Kind 2: 100 - (spirit / 2 + health / 4).
// - Kinds 3, 5, 6: ((o's spirit / 2 + 300) - (spirit / 4 + health)) / 2.
// - Kind 4: 180 - (spirit / 2 + health / 4); 0 when count-outs are on and fewer than 6 counts are left.
s16 escape_time(Wrestler *w, Wrestler *o, u16 kind) {
    s16 frames;      // sp+30
    s16 parts[3];    // sp+24: the terms, each stored as s16
    switch (kind) {
    case 0:
        if (w->flags_lo & flags_lo::Special) {  // special
            frames = 0;
            break;
        }
        parts[0] = (s16)(mem_s16(A_LAST_HEALTH_CHANGE + 2 * (s32)w->slot) * 3 + 200);
        parts[1] = (s16)((w->health + w->spirit) / 2);
        parts[2] = (s16)(w->down_count * 60);
        frames = (s16)(parts[0] - parts[1] - parts[2]);
        break;
    case 1:
        parts[0] = (s16)(o->spirit / 4 + 110);
        parts[1] = (s16)(mem_s16(A_PINS_TAKEN + 2 * (s32)w->slot) * 3);
        parts[2] = (s16)(wrestler_health_eff(w) + w->spirit / 2);
        frames = (s16)(parts[0] + parts[1] - parts[2]);
        if (frames >= 90 && w->spirit >= 90)
            frames = 87;
        break;
    case 2:
        if (w->flags_lo & flags_lo::Special) {  // special
            frames = 0;
            break;
        }
        frames = (s16)(100 - (w->spirit / 2 + w->health / 4));
        break;
    case 3:
        if (w->flags_lo & flags_lo::Special) {  // special
            frames = 60;
            break;
        }
        parts[0] = (s16)(o->spirit / 2 + 300);
        parts[1] = (s16)(w->spirit / 4 + w->health);
        frames = (s16)((parts[0] - parts[1]) / 2);
        break;
    case 4:
        if (w->flags_lo & flags_lo::Special) {  // special
            frames = 0;
            break;
        }
        frames = (s16)(180 - (w->spirit / 2 + w->health / 4));
        if (mem_s8(A_COUNTOUT_SETTING) != countout::Off && mem_s8(A_COUNTOUT_LEFT) < 6)
            frames = 0;
        break;
    case 5:
    case 6:
        if (w->flags_lo & flags_lo::Special) {  // special
            frames = 0;
            break;
        }
        parts[0] = (s16)(o->spirit / 2 + 300);
        parts[1] = (s16)(w->spirit / 4 + w->health);
        frames = (s16)((parts[0] - parts[1]) / 2);
        break;
    default:
        // ? kinds 7 and up return the uninitialised stack slot sp+30 (clamped at 0).
        WT_UNDECOMPILED("escape_time: kind outside 0-6 returns an unset stack slot");
        frames = 0;  // host fallback if WT_UNDECOMPILED returns: the original's slot value is unknown
        break;
    }
    if (frames < 0)
        frames = 0;
    return frames;
}

// N64 0x800A365C: one step of the current slot's ground approach.
// - t (per slot, f32 at 0x800F0690) is held at 1.0 at most.
// - The weights of t (quadratic_bspline_weights) blend the plan's three points (16 bytes apart; x at +0, z at
//   +8) into w's pos.x / pos.z.
// - Returns 1 when t has reached 1.0, else adds the slot's step (0x800F06A0) to t and returns 0.
// Revenge: ground_approach_step (0x800D732C). Other addresses (t 0x800F0690, step 0x800F06A0); the weights
// come from quadratic_bspline_weights (Revenge's quadratic_bspline_weights); the slot is re-read for each access.
s32 ground_approach_step(Wrestler *w, u32 plan) {
    f32 weights[3];  // sp+28
    if (1.0 <= (f64)mem_f32(A_APPROACH_T + 4 * (s32)g_cur_slot))
        mem_wf32(A_APPROACH_T + 4 * (s32)g_cur_slot, 1.0f);
    quadratic_bspline_weights(mem_f32(A_APPROACH_T + 4 * (s32)g_cur_slot), weights);
    w->pos.x = weights[2] * mem_f32(plan + 32) +
               (weights[0] * mem_f32(plan + 0) + weights[1] * mem_f32(plan + 16));
    w->pos.z = weights[2] * mem_f32(plan + 40) +
               (weights[0] * mem_f32(plan + 8) + weights[1] * mem_f32(plan + 24));
    if (1.0 <= (f64)mem_f32(A_APPROACH_T + 4 * (s32)g_cur_slot))
        return 1;
    u32 t_addr = A_APPROACH_T + 4 * (s32)g_cur_slot;  // approach t of the slot
    mem_wf32(t_addr, mem_f32(t_addr) + mem_f32(A_APPROACH_DT + 4 * (s32)g_cur_slot));  // + the slot's step
    return 0;
}

// N64 0x800A3E8C: one tick of the time down (recover_tick). When it runs out: with `hold` set the time down
// (+0x16 escape) is zeroed and 0 returned; without it, 1 is returned. 0 while it has not run out.
// Revenge: recover_tick_clamped (0x800D78F4), with recover_tick inlined. No other difference found.
s32 recover_tick_zero(Wrestler *w, u16 pressed, s8 hold) {
    if (recover_tick(w, pressed) != 0) {
        if (hold != 0) {
            w->escape = 0;  // sh +0x16
            return 0;
        }
        return 1;
    }
    return 0;
}

// N64 0x800AB1E8: handler of state 0x20 (get-up attack): calls its body.
// Revenge: state_21_get_up_attack (0x800A15C0). No difference found.
void state_20_get_up_attack() {
    state_20_get_up_attack_body();
}

// N64 0x800ACE04: handler of state 0x30 (being covered); only calls its body, state_30_pin_start_defender_body
// (0x800CF584).
// Revenge: state_37_pin_start_defender (0x800A2D6C). No difference found.
void state_30_pin_start_defender() {
    state_30_pin_start_defender_body();
}

// N64 0x800AD6FC: handler of state 0x3C (get up): only calls its body, state_3C_get_up_body.
// Revenge: state_43_get_up (0x800A3380). No difference found.
void state_3C_get_up() {
    state_3C_get_up_body();
}

// N64 0x800B06A0: state 0x77, a pose picked by the d-pad: step 0 puts the wrestler at the ring centre facing +Z
// and plays animation 3226 (3227 with any d-pad direction held); step 1, at the animation's end, stands.
// Revenge: state_91_unused_test_pose (0x800A6B2C). One alternative animation (any d-pad, 3227) instead of one
// per direction; animation numbers are this game's.
void state_77_unused_test_pose() {
    switch (g_cur_wrestler->state_step) {  // lh
    case 0: {
        g_cur_wrestler->pos.x = 0.0f;
        g_cur_wrestler->pos.z = 0.0f;
        g_cur_wrestler->facing = 0;
        s16 anim = 3226;
        if (g_cur_buttons & btn::DPad)
            anim = 3227;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_state_now(g_cur_wrestler, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x800BB410: body of state_3B_crouch_after_get_up (the handler only calls it): getting up from the ground, with
// the chance to grab the downed opponent or cover it (C-down) on the way up.
// Revenge: state_42_crouch_after_get_up_body (0x800E09DC). What differs:
// - wrestler_push_apart(w, 0, -1, 2) where Revenge slides; keep_in_bounds_self joints 2; animation 3054.
// - The grab is a call to input_stir (A held, or L held with ground_side |= 0x10) and C-down runs
//   cover_try; each success sets flags_hi 0x01000000.
// - The "input" test reads g_cur_far (state 0x16); the end state is 0x27.
// What it does:
// - Every frame: wrestler_push_apart(w, 0, -1, 2) and keep_in_bounds_self(2.0, 0, 2).
// - Step 0: the get-up animation (mode 6), step 1.
// - Step 1: on the last frame the animation's end, animation 3054 at mode 1, step 3.
// - Step 2: get_up_anim (result unused), step 3, and on into step 3.
// - Step 3: unless the match is decided: A held and input_stir, or L held and input_stir
//   (ground_side |= 0x10), or C-down held and cover_try: flags_hi 0x01000000, done.
//   Else with g_cur_far state 0x16 at step 2. Else (and when the match is decided) stance_turn_anim toward
//   the opponent and step 4.
// - Step 4: the turn; at the end of the animation its end and state 0x27.
void state_3B_crouch_after_get_up_body() {
    wrestler_push_apart(g_cur_wrestler, 0, -1, 2);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
    switch ((u16)g_cur_wrestler->state_step) {  // lhu
    case 0:
        wrestler_set_anim(g_cur_wrestler, get_up_anim(g_cur_wrestler), 6);
        g_cur_wrestler->state_step++;
        break;
    case 1:
        if (g_cur_wrestler->anim_frames_left != 1)
            break;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_anim(g_cur_wrestler, 3054, 1);
        g_cur_wrestler->state_step = 3;
        break;
    case 2:
        get_up_anim(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        // fall through
    case 3:
        if (!(mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)) {  // winner decided
            if ((g_cur_buttons & btn::A)
                && input_stir(g_cur_wrestler, g_cur_opponent, mem_f32(A_OPP_DISTANCE))) {
                g_cur_wrestler->flags_hi |= flags_hi::FromCrouch;  // the original also ors 0 into flags_lo
                return;
            }
            if ((g_cur_buttons & btn::L)
                && input_stir(g_cur_wrestler, g_cur_opponent, mem_f32(A_OPP_DISTANCE))) {
                g_cur_wrestler->flags_hi |= flags_hi::FromCrouch;  // the original also ors 0 into flags_lo
                g_cur_wrestler->ground_side = (u8)(g_cur_wrestler->ground_side | 0x10);
                return;
            }
            if ((g_cur_buttons & btn::CDown)
                && cover_try(g_cur_wrestler, g_cur_opponent, mem_f32(A_OPP_DISTANCE))) {
                g_cur_wrestler->flags_hi |= flags_hi::FromCrouch;  // the original also ors 0 into flags_lo
                return;
            }
            if (g_cur_far != 0) {
                wrestler_set_state_now(g_cur_wrestler, state::Taunt);  // 0x16
                g_cur_wrestler->state_step = 2;
                return;
            }
        }
        // the angle toward the opponent, as in Revenge
        stance_turn_anim(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT));
        g_cur_wrestler->state_step++;
        break;
    case 4:
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        break;
    default:
        break;
    }
}

// N64 0x800BB7D8: body of state_3C_get_up: up from the ground, with a getup attack, a grapple or a turn
// toward the opponent, while counting how long A / B are held (s16 per slot at 0x800F06C0 / 0x800F06C8)
// and gathering the directions held with them (A_DPAD_WORD).
// Revenge: state_43_get_up_body (0x800E0D60). What differs:
// - wrestler_push_apart(w, 0, -1, 2) where Revenge slides; keep_in_bounds_self joints 2.
// - flags_hi 0x00200000 is the A-strike bit and flags_hi 0x80 the one cleared at the end; animations 3054 / 3055.
// - Step 1's fall-back sets flags_lo 0x01000000 (rerun); no opponent_switch_nearest.
// - The turn sets flags_lo 0x10000000 on arrival; the input test reads g_cur_far (state 0x16).
// - L gives animation 3055 without a flags_lo test; A or B with R both give state 0x20 (no grapple-attempt
//   branch, no step 7).
// - The end's A-held branch picks by header trait 0x2 (not flags_lo).
// What it does:
// - Every frame: wrestler_push_apart(w, 0, -1, 2) and keep_in_bounds_self(2.0, 0, 2).
// - Step 0: the get-up animation (mode 6), the three per-slot counters cleared, flags_hi 0x00200000 off,
//   count_timer 150, step 1, and on into step 1.
// - Step 1: at the end of the animation its end; unless the match is decided, with R held and
//   (wrestler_may_act or flags_lo 0x10) animation 3054 and step 2; else step 3 with flags_lo 0x01000000.
// - Step 2: the turn toward the opponent (113 per frame).
//   - With g_cur_far: state 0x16 (step 2), return.
//   - L held: animation 3055, step 5, return.
//   - count_timer counts down; without R step 3.
//   - With R: when the time is out, or (not wrestler_may_act and flags_lo 0x04): step 3, return; else A or
//     B held: state 0x20, return.
// - Step 3: stance_turn_anim toward the opponent, step 4.
// - Step 4: the turn; at the end of the animation step 6.
// - Step 5: at the end of the animation step 6.
// - After the steps (not after the ones that return): the held counters and directions.
// - Then at step 6: flags_hi 0x80 off, the animation's end, and when the wrestler may act (or flags_lo
//   0x10): A counted: with header trait 0x2 flags_hi 0x00200000, the B count takes the A count and state
//   0x1D, else state 0x3D; B counted: state 0x1D; each at step 1. Otherwise state 0x27.
void state_3C_get_up_body() {
    wrestler_push_apart(g_cur_wrestler, 0, -1, 2);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
    switch ((u16)g_cur_wrestler->state_step) {  // lhu
    case 0:
        wrestler_set_anim(g_cur_wrestler, get_up_anim(g_cur_wrestler), 6);
        // s16 per slot at 0x800F06C0 / 0x800F06C8: frames A / B held (Revenge's 0x800FADBE / 0x800F9B70)
        mem_w16(A_HELD_FRAMES_A + (u32)((s32)g_cur_slot * 2), 0);
        mem_w16(A_STRIKE_HOLD_FRAMES + (u32)((s32)g_cur_slot * 2), 0);
        mem_w16(A_DPAD_WORD + (u32)((s32)g_cur_slot * 2), 0);  // directions held with them
        g_cur_wrestler->flags_hi &= ~(u32)flags_hi::StrikeFromA;  // the original also ands flags_lo with -1
        g_cur_wrestler->count_timer = 150;
        g_cur_wrestler->state_step++;
        // fall through
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        anim_end_apply(g_cur_wrestler);
        if (!(mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver) && (g_cur_buttons & btn::R)  // winner decided
            && (wrestler_may_act(g_cur_wrestler) || (g_cur_wrestler->flags_lo & flags_lo::OnFloor))) {  // on the floor
            wrestler_set_anim(g_cur_wrestler, 3054, 1);
            g_cur_wrestler->state_step++;
            break;
        }
        g_cur_wrestler->state_step = 3;
        g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // run the state again this frame (the flags_hi half is 0)
        break;
    case 2:
        // the angle toward the opponent; flags_lo 0x10000000 on arrival.
        wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 113, (u64)flags_lo::FaceOpponent);
        if (g_cur_far != 0) {
            wrestler_set_state_now(g_cur_wrestler, state::Taunt);  // 0x16
            g_cur_wrestler->state_step = 2;
            return;
        }
        if (g_cur_buttons & btn::L) {
            wrestler_set_anim(g_cur_wrestler, 3055, 1);
            g_cur_wrestler->state_step = 5;
            return;
        }
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer - 1);
        if (!(g_cur_buttons & btn::R)) {
            g_cur_wrestler->state_step++;
            break;
        }
        if (g_cur_wrestler->count_timer < 0
            || (!wrestler_may_act(g_cur_wrestler) && (g_cur_wrestler->flags_lo & flags_lo::InRing))) {  // in the ring
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_buttons & (btn::A | btn::B)) {
            wrestler_set_state_now(g_cur_wrestler, state::GetUpAttack);  // 0x20
            return;
        }
        break;
    case 3:
        stance_turn_anim(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT));
        g_cur_wrestler->state_step++;
        break;
    case 4:
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
        if (g_cur_wrestler->anim_frames_left <= 0)
            g_cur_wrestler->state_step = 6;
        break;
    case 5:
        if (g_cur_wrestler->anim_frames_left <= 0)
            g_cur_wrestler->state_step = 6;
        break;
    default:
        break;
    }

    // The held counters: frames A / B are held (s16 per slot), and the directions (0xF00) held while
    // either runs.
    if (g_cur_buttons & btn::A) {
        u32 held_a_at = A_HELD_FRAMES_A + (u32)((s32)g_cur_slot * 2);
        mem_w16(held_a_at, (u16)(mem_s16(held_a_at) + 1));
    } else {
        mem_w16(A_HELD_FRAMES_A + (u32)((s32)g_cur_slot * 2), 0);
    }
    if (g_cur_buttons & btn::B) {
        u32 held_b_at = A_STRIKE_HOLD_FRAMES + (u32)((s32)g_cur_slot * 2);
        mem_w16(held_b_at, (u16)(mem_s16(held_b_at) + 1));
    } else {
        mem_w16(A_STRIKE_HOLD_FRAMES + (u32)((s32)g_cur_slot * 2), 0);
    }
    if (mem_s16(A_STRIKE_HOLD_FRAMES + (u32)((s32)g_cur_slot * 2)) | mem_s16(A_HELD_FRAMES_A + (u32)((s32)g_cur_slot * 2))) {
        u32 dirs_at = A_DPAD_WORD + (u32)((s32)g_cur_slot * 2);
        mem_w16(dirs_at, (u16)(mem_u16(dirs_at) | (g_cur_buttons & btn::DPad)));
    } else {
        mem_w16(A_DPAD_WORD + (u32)((s32)g_cur_slot * 2), 0);
    }

    if (g_cur_wrestler->state_step != 6)
        return;
    g_cur_wrestler->flags_hi &= ~(u32)flags_hi::FromTaunt;  // the original also ands flags_lo with -1
    anim_end_apply(g_cur_wrestler);
    if (wrestler_may_act(g_cur_wrestler) || (g_cur_wrestler->flags_lo & flags_lo::OnFloor)) {  // on the floor
        if (mem_s16(A_HELD_FRAMES_A + (u32)((s32)g_cur_slot * 2)) != 0) {
            // attrs holds the N64 address of the move-set header; its traits word at +0x1C
            if (mem_u32(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, traits)) & 0x2) {
                g_cur_wrestler->flags_hi |= flags_hi::StrikeFromA;  // the original also ors 0 into flags_lo
                mem_w16(A_STRIKE_HOLD_FRAMES + (u32)((s32)g_cur_slot * 2),
                        (u16)mem_s16(A_HELD_FRAMES_A + (u32)((s32)g_cur_slot * 2)));
                wrestler_set_state_now(g_cur_wrestler, state::Strike);  // 0x1D
                g_cur_wrestler->state_step = 1;
                return;
            }
            wrestler_set_state_now(g_cur_wrestler, state::GrappleAttempt);  // 0x3D
            g_cur_wrestler->state_step = 1;
            return;
        }
        if (mem_s16(A_STRIKE_HOLD_FRAMES + (u32)((s32)g_cur_slot * 2)) != 0) {
            wrestler_set_state_now(g_cur_wrestler, state::Strike);  // 0x1D
            g_cur_wrestler->state_step = 1;
            return;
        }
    }
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
}

// N64 0x800BC2C4: body of state 0x53 (state_53_grapple_evade only calls it), the L evade.
// - Every frame: keep_in_bounds_self(1.0, 0, 2).
// - Step 0: animation 2963 (mode 3), count_timer 0, step 1.
// - Step 1: count_timer up, then as step 2.
// - Step 2: on the last frame (anim_frames_left 1) the animation's end and state 0x27.
// - Step 3: animation 2964 (mode 3), step 4.
// - Step 4: on the last frame the animation's end and state 0x27.
void state_53_grapple_evade_body() {
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);  // result unused
    switch ((u16)g_cur_wrestler->state_step) {  // lhu, unsigned < 5
    case 0:
        wrestler_set_anim(g_cur_wrestler, 2963, 3);
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        break;
    case 1:
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
        [[fallthrough]];
    case 2:
        if (g_cur_wrestler->anim_frames_left == 1) {
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        }
        break;
    case 3:
        wrestler_set_anim(g_cur_wrestler, 2964, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        break;
    case 4:
        if (g_cur_wrestler->anim_frames_left == 1) {
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        }
        break;
    default:
        break;
    }
}

// N64 0x800BC460: 1 when a wrestler whose opponent is w is diving at it from the top rope: state 0x5D-0x5F,
// dive_flags 0x2 set, step 2 or 3, dive_flags 0x1 clear; that diver's dive_flags gets 0x10. Else 0.
// Revenge: wait_for_diver (0x800DA8D0). The same scan; the dive states are 0x6B-0x6D there.
// - Slots 0-3 in order; an empty slot (roster_id -1) is skipped; the first match ends the scan.
s32 wait_for_diver(Wrestler *w) {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *d = &g_wrestlers[i];
        if (d->roster_id == -1)  // empty slot
            continue;
        if (d->opponent != w->slot)
            continue;
        if (d->state != state::TurnbuckleDiveMoves256And257 &&     // 0x5D
            d->state != state::TurnbuckleDiveMoves263And264 &&     // 0x5E
            d->state != state::TurnbuckleDiveMoves261And262)       // 0x5F
            continue;
        if (!(d->dive_flags & dive_flags::DownedTargetDive))  // a dive at a lying target
            continue;
        if (d->state_step != 2 && d->state_step != 3)
            continue;
        if (d->dive_flags & dive_flags::ReachCut)
            continue;
        d->dive_flags = (u8)(d->dive_flags | dive_flags::TargetKeptDown);  // the target waits for it
        return 1;
    }
    return 0;
}

// N64 0x800CDBB0: body of state 0x20 (get-up attack): move 157, its animation, the hit test, and the end of the
// state with the animation.
// Revenge: state_21_get_up_attack_body (0x800C61D8). Move 157 (Revenge 180); no frame-bit clear; ends with
// wrestler_push_apart, strike_keep_in_bounds and state 0x27 at the animation's end (Revenge's slide / bounds /
// wrestler_to_recover).
// - Step 0: move 157, the animation (mode 3), move_stat_count, step 1.
// - Step 1: strike_hit_test(1) (no ai_learn_strike_reach): a hit goes to step 2 and strike_land with 256.
// - Step 2 (and after 1): wrestler_push_apart, strike_keep_in_bounds; at the animation's end state 0x27 at once.
void state_20_get_up_attack_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        wrestler_start_move(w, g_cur_slot, 157);
        s16 anim = move_anim_id(w, 0);
        wrestler_set_anim(w, anim, 3);
        move_stat_count(w, nullptr, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        s8 target = (s8)strike_hit_test(w, 1);  // sp+47
        if (target != -1) {
            w->state_step++;
            // the original does not check
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("strike target slot out of range");
            strike_land(w, &g_wrestlers[target], hit_flags::GetupAttack);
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

// N64 0x800CEEB8: the cover from standing (state 0x2F): walks to one of four spots round the downed opponent
// and covers it; ends in the pin (state 0x31).
// Revenge: state_36_cover_from_standing_body (0x800C9B5C). What differs:
// - The side comes from cover_side_pick (with the angle at 0x800F072C) instead of being worked out inline.
// - The animations are 3056 (flags_hi 0x1000000) / 3181, 3095 + 2 dir face down, 3111 + 10 dir, and
//   3151 / 3161 for sides 1 / 3 when the attribute record's traits (+0x1C) have 0x200000 / 0x400000
//   (Revenge 3898 / 4025, 3939, 3955, 3995 / 4005 from +0x3C 0x04000000 / 0x08000000).
// - Face down is flags_lo 0x8000.
// - The per-slot globals are 0x800F1BA0 (facing to turn to) and 0x800F0730 (walk plan).
// - ground_approach_step's result is kept as s16, not s8.
// - Step 0: 3056 or 3181 (mode 3), step 1.
// - Step 1: dir = cover_side_pick; the spot (x, z) and the turn by side: 0 (0, -130) 0; 1 (-100, -25) 1024;
//   2 (0, 150) 2048; 3 (100, -25) -1024; the facing to turn to is angle_add(turn, opponent facing); face down
//   negates the spot and adds half a turn. The walk plan to the spot; step 2 in the same frame.
// - Step 2: bounds, walks and turns (113 a frame); both done and the animation over: face down 3095 + 2 dir
//   (mode 0), the opponent's state_flags 0x01, step 3; else step 4 with the rerun bit.
// - Step 3: at the end the rerun bit, step 4.
// - Step 4: the opponent's state_flags 0x02; the cover animation (mode 0), step 5.
// - Step 5: bounds; at the end the opponent's state_flags 0x04 and state 0x31.
void state_2F_cover_from_standing_body() {
    Wrestler *w = g_cur_wrestler;
    switch ((u16)w->state_step) {
    case 0: {
        s16 anim;
        // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
        if (w->flags_hi & flags_hi::FromCrouch)
            anim = 3056;
        else
            anim = 3181;
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1: {
        // the angle toward the opponent, as in Revenge
        g_cur_wrestler->dir = cover_side_pick(g_cur_opponent, mem_s32(A_FACING_TO_OPPONENT));
        // ? offset.y (sp+68) is never written (stack contents); point_at_offset reads x and z only.
        Vec3 offset = {0.0f, 0.0f, 0.0f};
        s32 turn = 0;
        switch (g_cur_wrestler->dir) {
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
            // ? unreachable (cover_side_pick returns 0-3); the original leaves the offset and turn uninitialised.
            break;
        }
        // 0x800F1BA0: s32 per slot, the facing to turn to (Revenge's 0x800EB560).
        mem_w32(0x800F1BA0u + 4u * (u32)(s32)g_cur_slot, (u32)angle_add(turn, g_cur_opponent->facing));
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown) {  // lying face down
            offset.x = -offset.x;
            offset.z = -offset.z;
            mem_w32(0x800F1BA0u + 4u * (u32)(s32)g_cur_slot,
                    (u32)angle_add(mem_s32(0x800F1BA0u + 4u * (u32)(s32)g_cur_slot), 2048));
        }
        // ? target.y (sp+52) is not written here (point_at_offset writes x and z only).
        Vec3 target = {0.0f, 0.0f, 0.0f};
        point_at_offset(&g_cur_opponent->pos, &offset, g_cur_opponent->facing, &target);
        // The walk plan: 48 bytes per slot at 0x800F0730 (Revenge's 0x800FACF8).
        ground_approach_plan(g_cur_opponent, g_cur_wrestler, &target, A_APPROACH_PTS + 48u * (u32)(s32)g_cur_slot);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 2: {
        keep_in_bounds_pair_c(g_cur_wrestler, g_cur_opponent, 4.0f, A_APPROACH_PTS + 48u * (u32)(s32)g_cur_slot, 0xFFFFE);
        s16 done = (s16)ground_approach_step(g_cur_wrestler, A_APPROACH_PTS + 48u * (u32)(s32)g_cur_slot);
        s8 turned = (s8)wrestler_turn_toward(g_cur_wrestler, mem_s32(0x800F1BA0u + 4u * (u32)(s32)g_cur_slot), 113, 0);
        done = (s16)(done + turned);
        if (done != 2)
            return;
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown) {  // lying face down
            s16 anim = (s16)(g_cur_wrestler->dir * 2 + 3095);
            wrestler_set_anim(g_cur_wrestler, anim, 0);
            g_cur_opponent->state_flags |= 0x1;  // the one covered follows
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        g_cur_wrestler->state_step = 4;
        g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new step now (64-bit or: hi 0, lo 0x1000000)
        return;
    }
    case 3:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new step now (64-bit or: hi 0, lo 0x1000000)
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 4: {
        g_cur_opponent->state_flags |= 0x2;
        s16 anim = (s16)(g_cur_wrestler->dir * 10 + 3111);
        // attrs: the N64 address of the wrestler's attribute record (WrestlerAttrs); traits is its +0x1C.
        if (g_cur_wrestler->dir == 1) {
            if (mem_u32(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, traits)) & 0x200000)
                anim = 3151;
        } else if (g_cur_wrestler->dir == 3) {
            if (mem_u32(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, traits)) & 0x400000)
                anim = 3161;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 5:
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        g_cur_opponent->state_flags |= 0x4;
        wrestler_set_state_now(g_cur_wrestler, state::PinAttacker);  // 0x31
        return;
    default:
        return;
    }
}

// N64 0x800CF584: the one covered (state 0x30): follows the coverer's animations and goes into the pin
// (state 0x32).
// Revenge: state_37_pin_start_defender_body (0x800CA114). What differs: there is no lying_anim_settle step,
// so the steps are one lower; flags_hi 0x4 (Revenge's Busy 0x10) is set in step 0 only, not in the
// animation-end step; that step calls pose_lying_set_flags (result unused; Revenge pose_lying_set_flags) and
// anim_end_apply, then steps on before setting the rerun bit; step 2 compares the two
// wrestlers' anim_player frame_count bytes and does nothing with the result.
// - Step 0: flags_hi 0x4. Own state_flags 0x02: step 2 with the rerun bit; 0x01: the opponent's animation + 1
//   (mode 6), step 1.
// - Step 1: at the end pose_lying_set_flags, the frame, step 2 with the rerun bit.
// - Step 2: state_flags 0x02: the opponent's animation + 1, mode 1 (with 0x01) or 6, step 3.
// - Step 3: state_flags 0x04: state 0x32.
void state_30_pin_start_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->flags_hi |= flags_hi::Busy;  // (64-bit or: hi 0x4, lo 0)
        if (g_cur_wrestler->state_flags & 0x2) {
            g_cur_wrestler->state_step = 2;
            g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new step now (64-bit or: hi 0, lo 0x1000000)
            return;
        }
        if (g_cur_wrestler->state_flags & 0x1) {
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 6);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        return;
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        pose_lying_set_flags(g_cur_wrestler);  // return value not used
        anim_end_apply(g_cur_wrestler);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new step now (64-bit or: hi 0, lo 0x1000000)
        return;
    case 2:
        if (!(g_cur_wrestler->state_flags & 0x2))
            return;
        if (g_cur_wrestler->state_flags & 0x1)
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 1);
        else
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 6);
        // ? The original compares the opponent's and its own anim_player[4] (+0x35C, frame_count, lbu) and
        // branches to the next instruction either way: an empty if. No effect.
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 3:
        if (g_cur_wrestler->state_flags & 0x4)
            wrestler_set_state_now(g_cur_wrestler, state::PinDefender);  // 0x32
        return;
    default:
        return;
    }
}

// N64 0x800CF860: the pin (state 0x31, and the pins that moves start): holds the opponent down until an
// outcome, then the end animation and the settle (0x27).
// Revenge: state_38_pin_attacker_body (0x800CA2FC). What differs:
// - flags_hi 0x800 (Revenge Holding 0x2000).
// - A move pin starts move 190 + followup_190 with wrestler_start_move and move_anim_id (Revenge 239 +,
//   wrestler_start_move / move_anim_id).
// - The opponent "out" test is flags_lo 0x100 without 0x200; the debug Z (g_debug_flags 1 and Z pressed) sets
//   state_flags 0x10.
// - With no outcome yet (0x1E) the match decided (g_match_flags 0x40) or R pressed each set 0x01 (Revenge
//   calls match_play_stopped); the animation's end is skipped only by 0x10 (Revenge 0x13).
// - Step 2 clears flags_lo 0x4000000 before pair_slot and settles in 0x27.
// - Step 3 has no slide and no 7140 half turn, and its animations are 3123 / 3173 for dir 1 / 3.
// - Step 0: flags_hi 0x800. From the cover (state 0x31): the animation + 2 (mode 0); else move 190 +
//   followup_190 in the move slot, its animation 0 (mode 1); step 1.
// - Step 1: flags_hi 0x800, bounds; the outcome bits in state_flags; once the animation is over (or 0x10)
//   and any of 0x1F: state_flags 0x20, offset 6 (0x10), 4 (0x08) or 2; the animation + offset (from the
//   cover) or the move animation `offset` (mode 6), step 2.
// - Step 2: follows the opponent; at the end unpair, the frame, state 0x27.
// - Step 3: at the end the frame, dir 1 / 3 (angle_diff of the facings below 0 / not), 3123 / 3173
//   (mode 1), back to step 1 with the rerun bit.
void state_31_pin_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->flags_hi |= flags_hi::InHold;  // (64-bit or: hi 0x800, lo 0)
        if (g_cur_wrestler->state == state::PinAttacker) {  // 0x31: from the cover
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_wrestler->anim_id + 2), 0);
        } else {
            // move_slot (+0x370) and followup_190 (move_params[0x1B], +0x393) are read with lb.
            wrestler_start_move(g_cur_wrestler, g_cur_wrestler->move_slot,
                              (s16)((s8)g_cur_wrestler->move_params[0x1B] + 190));
            s16 anim = move_anim_id(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
        }
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 1: {
        w->flags_hi |= flags_hi::InHold;  // (64-bit or: hi 0x800, lo 0)
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        // The flag pair is tested as 64-bit masks; their flags_hi halves are 0.
        // the opponent out
        if ((g_cur_opponent->flags_lo & flags_lo::Out) && !(g_cur_opponent->flags_lo & flags_lo::OutSettled))
            g_cur_wrestler->state_flags |= state_flags::Defeated;
        if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (g_cur_pressed & btn::Z))  // debug: Z ends the pin
            g_cur_wrestler->state_flags |= state_flags::BrokenUp;
        // no outcome yet
        if (!(g_cur_wrestler->state_flags & (state_flags::Escaped | state_flags::RopeBreak | state_flags::Defeated |
                                             state_flags::BrokenUp))) {
            if (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)  // winner decided
                g_cur_wrestler->state_flags |= state_flags::LetGo;
            if (g_cur_pressed & btn::R)  // let go
                g_cur_wrestler->state_flags |= state_flags::LetGo;
        }
        if (g_cur_wrestler->anim_frames_left > 0 && !(g_cur_wrestler->state_flags & state_flags::BrokenUp))
            return;
        if (!(g_cur_wrestler->state_flags & state_flags::Outcome))
            return;
        g_cur_wrestler->state_flags |= state_flags::Ending;
        s16 anim;
        if (g_cur_wrestler->state_flags & state_flags::BrokenUp)
            anim = 6;
        else if (g_cur_wrestler->state_flags & state_flags::Defeated)
            anim = 4;
        else
            anim = 2;
        if (g_cur_wrestler->state == state::PinAttacker)  // 0x31: from the cover
            anim = (s16)(g_cur_wrestler->anim_id + anim);
        else
            anim = move_anim_id(g_cur_wrestler, anim);
        wrestler_set_anim(g_cur_wrestler, anim, 6);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 2:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // (the asm also ands flags_hi with -1)
        g_cur_wrestler->pair_slot = -1;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    case 3: {
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        s32 diff = angle_diff(g_cur_opponent->facing, g_cur_wrestler->facing);
        if (diff < 0)
            g_cur_wrestler->dir = 1;
        else
            g_cur_wrestler->dir = 3;
        s16 anim = 0;
        switch (g_cur_wrestler->dir) {
        case 1: anim = 3123; break;
        case 3: anim = 3173; break;
        default:
            // ? unreachable (dir was just set to 1 or 3); the original passes its uninitialised stack slot.
            break;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        g_cur_wrestler->state_step = 1;
        g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new step now (64-bit or: hi 0, lo 0x1000000)
        return;
    }
    default:
        return;
    }
}

// N64 0x800D1B80: ground grapple: sets w's move and, in some cases, the opponent's.
// - w's move from its ground_side bits (158, +1 with bit 0x02, +4 without bit 0x01), and counts it.
// - With ground_side bit 0x08 or the opponent's state_flags 0x10, the opponent takes its own set's move 160
//   (same bit offsets) and the result is 1, else 0.
// Revenge: ground_grapple_start (0x800CBC4C).
// - Moves 158 / 159 / 162 / 163 (Revenge 196-202).
// - Always w's own move set (no bit-0x10 switch to the opponent's set).
// - The opponent's move is 160-based from its own set, not move_num + 1 of w's.
// - move_stat_count is passed the opponent.
s32 ground_grapple_start(Wrestler *w, Wrestler *o) {
    s16 move = 158;
    if (w->ground_side & 0x2)
        move++;
    if (!(w->ground_side & 0x1))
        move += 4;
    wrestler_start_move(w, w->slot, move);
    move_stat_count(w, o, 0);
    if (!(w->ground_side & 0x8) && !(o->state_flags & 0x10))
        return 0;
    move = 160;
    if (w->ground_side & 0x2)
        move++;
    if (!(w->ground_side & 0x1))
        move += 4;
    wrestler_start_move(o, o->slot, move);
    return 1;
}

// N64 0x800A0220: the three blend weights for a parameter t (used by the path follower ground_approach_step):
// out[0] = (1 - t)^2 / 2, out[1] = (1 - t) * t + 1/2, out[2] = t^2 / 2 (quadratic B-spline weights).
// Mostly f64: only t*t is squared in f32 before widening. The constants 1.0 and 0.5 are built inline
// as f64 (the asm notes' "1.875" / "1.75" are the high halves read as f32).
// Revenge: quadratic_bspline_weights (0x800D4028). No difference found ((1 - t) is computed twice for out[0],
// the same value).
void quadratic_bspline_weights(f32 t, f32 *out) {
    out[0] = (f32)((1.0 - (f64)t) * (1.0 - (f64)t) * 0.5);
    out[1] = (f32)((1.0 - (f64)t) * (f64)t + 0.5);
    out[2] = (f32)((f64)(t * t) * 0.5);
}

// N64 0x800AE640: state 0x50, hit while lying by a ground attack or a dive: plays 3184 (3185 face down), takes the
// hit of rec_c's move, and at the end of the animation goes down (0x28) at step 1 with the time down
// lowered by 15, then runs the move's aftermath.
// Revenge: state_57_hit_while_down (0x800A3EF0). What differs:
// - flags_lo 0x10000 (lying) is set every frame, before the step switch;
// - two steps (0, 1), not three: no lying_anim_settle step first;
// - animations 3184 / 3185 (face down: flags_lo 0x8000), mode 6;
// - at the end, the time down (escape) is lowered before state_step is set to 1.
// - Step 0: the animation, apply_damage(rec_c, rec_c, self), step 1.
// - Step 1: kept in bounds (4.0); at the end of the animation its last frame, down (0x28) now, escape - 15,
//   step 1, move_aftermath_check(rec_c, self, 1).
void state_50_hit_while_down() {
    Wrestler *w = g_cur_wrestler;
    w->flags_lo |= flags_lo::Down;  // lying (a 64-bit OR with flags_hi unchanged in the original)
    switch (w->state_step) {
    case 0: {
        // The original also tests flags_hi & 0 (always clear): a 64-bit flag test split by the compiler.
        s16 anim;
        if ((w->flags_hi & 0) != 0 || (w->flags_lo & flags_lo::FaceDown) != 0)  // face down
            anim = 3185;
        else
            anim = 3184;
        wrestler_set_anim(w, anim, 6);
        apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 1:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::LyingDown);  // 0x28
        w->escape = (s16)(w->escape - 15);  // lh / addiu / sh
        w->state_step = 1;
        move_aftermath_check(g_cur_rec_c, w, 1);
        break;
    }
}
}  // namespace wt
