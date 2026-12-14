// rv_strike.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_strike.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800A156C: state 0x1E, the A / B action start: a wrapper that calls the body (state_1E_strike_body,
// 0x800C5440) and returns.
// No Mercy: state_22_strike (0x80123288). The No Mercy handler is the body itself; here the handler only
// calls the body, which is a separate function (not in this group).
void state_1E_strike() {
    state_1E_strike_body();
}

// N64 0x800A297C: state 0x2E, off balance after being countered.
// No Mercy: state_33_off_balance (0x800E866C). Animations 3937 / 3938 (not 12562 / 12563); step 2 applies
// the animation's last frame (anim_end_apply) before going to the settle state 0x2B (not
// standing). The original reads g_cur_wrestler again after each call (one host pointer here).
// - Every frame: the slide (4.0), bounds (2.0), the timed press (kind 1).
// - Step 0 plays 3937 (mode 1).
// - Step 1 waits for the countdown, then plays 3938 (mode 1).
// - Step 2 waits for the countdown, applies the last frame and settles (0x2B).
void state_2E_off_balance() {
    wrestler_slide(g_cur_wrestler, 4.0f);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    timed_press_check(g_cur_wrestler, g_cur_buttons, g_cur_pressed, 1);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 3937, 1);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 3938, 1);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // settle (0x2B)
        return;
    default:
        return;
    }
}

// N64 0x800A2E68: state 0x40, blocking with R.
// No Mercy: state_4C_block (0x800E8A70).
// - No ladder steps (5-7); the slide and bounds run every frame.
// - The head-look bit is flags_hi 0x1000 (HeadLook), set by steps 1 and 2 only (not cleared by 3 / 4).
// - The R test is buttons 0x10 with match_is_decided (No Mercy's match_can_interrupt).
// - Step 2 ends in state 1; step 3 plays 3776 (not 12105).
// - Step 4 waits for the animation's end, then wrestler_set_generic_move(w, 2), move_apply_hit(w, w, w),
//   wrestler_apply_anim_frame and the settle state 0x2B (No Mercy: move_event 71).
// - Every frame: the slide (4.0), bounds (1.0, joints 2).
// - Step 0: the block pose (anim_pick kind 2), count_timer 0.
// - Step 1: turns toward the opponent and counts up (cap 100); after 5 frames, releasing R (or the
//   match being decided) plays the release pose (kind 1), count_timer 100.
// - Step 2: turns and after 106 goes to state 1.
// - Step 3: the kick caught (3776).
// - Step 4: the hit taken through the block, at the animation's end.
void state_40_blocking() {
    wrestler_slide(g_cur_wrestler, 4.0f);
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, anim_pick(w, 2, 0), 3);
        w->count_timer = 0;
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 1:
        w->flags_hi |= flags_hi::HeadLook;  // head look (flags_lo or 0)
        // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent); on arrival
        // the u64 flags (flags_hi 0x1, flags_lo 0) are set.
        wrestler_turn_toward(w, mem_s32(A_FACING_TO_OPPONENT), 341, (u64)flags_hi::FaceOpponent << 32);
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 5)
            return;
        if (!((s16)w->count_timer < 100))
            w->count_timer = 100;
        if ((g_cur_buttons & btn::R) && (u8)match_can_interrupt() == 0)  // R held
            return;
        // ? anim_pick's third argument is the word at 0x800F9B0C (an f32 elsewhere), passed as raw
        // bits with lw, as in rv_down.cpp.
        wrestler_set_anim(w, anim_pick(w, 1, (s32)mem_u32(A_OPP_DISTANCE)), 3);
        w->count_timer = 100;
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 2:
        w->flags_hi |= flags_hi::HeadLook;  // head look
        wrestler_turn_toward(w, mem_s32(A_FACING_TO_OPPONENT), 341, (u64)flags_hi::FaceOpponent << 32);
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 106)
            return;
        wrestler_set_state_now(w, state::Standing);  // state 1 (No Mercy: standing)
        return;
    case 3:
        wrestler_set_anim(w, 3776, 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 4:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 2);
        apply_damage(w, w, w);
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // settle (0x2B)
        return;
    default:
        return;
    }
}

// N64 0x800A7364: puts the wrestler's position on the apron line (265 from the centre) of its ring side
// (ring_zone 0-3), starting from its body point (point_120) x / z.
// No Mercy: apron_line_pos (0x800EBBF4). Writes w->pos x / z itself (no out vector), and the side numbers
// are Revenge's ring_zone values: 0 -> z = 265, 1 -> x = 265, 2 -> z = -265, 3 -> x = -265.
void apron_line_pos(Wrestler *w) {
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

// N64 0x800A9208: whether w's animation is in the turn list at 0x800E3270 (s16, 0 ended).
// - When it is: *angle (if given) gets its facing plus the s32 at anim_player +0..3; returns 1.
// - Else: *angle (if given) gets its facing; returns 0.
// No Mercy: dazed_turn_target (0x801301F4). No difference found beyond the list's address (the s32 at
// +0x368 is anim_player[0..3], read as one word) and the s16 list index.
s32 dazed_turn_target(Wrestler *w, s32 *angle) {
    for (s16 i = 0;; i = (s16)(i + 1)) {
        s16 entry_anim = mem_s16(A_LYING_ANIM_LIST + 2 * (s32)i);
        if (entry_anim == 0) {
            if (angle)
                *angle = w->facing;
            return 0;
        }
        if (entry_anim == w->anim_id) {
            if (angle) {
                // lw of anim_player +0..3 (a byte array kept in N64 order): big-endian word.
                u32 turn = (u32)w->anim_player[0] << 24 | (u32)w->anim_player[1] << 16 |
                           (u32)w->anim_player[2] << 8 | w->anim_player[3];
                *angle = angle_add(w->facing, (s32)turn);
            }
            return 1;
        }
    }
}

// N64 0x800B71F8: rolls a per-mille chance of `kind` for w (against o) with chance_check.
// No Mercy: chance_roll (0x801128C8). Kinds 0-18 only, with Revenge's tables (0x800E37F0 ...); the
// chance is an s16, capped at 1000 but not floored at 0; no kind 19. Kind by kind against No Mercy:
// - 1 has no Strong / health doubling and no recursion into kind 8.
// - 2 / 8 / 11 test flags_lo 0x80000 (No Mercy's finisher mode).
// - 4 uses the spirit of o's opponent / 30 and the move parameter byte +0x393.
// - 5 has no health test.
// - 6 uses a u16 table by attrs +28 and a per-slot s16 at 0x800F9B68.
// - 7 is a plain health table (No Mercy's kind 2 shape) and 8 is No Mercy's kind 7.
// - 9 is a spirit table of f32; 10 is No Mercy's kind 9 (attrs +16); 11 is No Mercy's kind 10.
// - 12 a spirit table; 13 a health / spirit formula; 14 the escape table (No Mercy's 12).
// - 15-18 are 700 / 500 / 600 / 200.
// Revenge's kinds by shape:
// - Tables of (s16 threshold, s16 chance) walked down while the value is below the threshold: kind 0
//   (spirit, 0x800E37F0), 1 (spirit, 0x800E3808), 3 (spirit, 0x800E3848), 12 (spirit, 0x800E3938), 14
//   (escape, 0x800E394C), 11 (o's health, rows of 20 bytes at 0x800E38D4).
// - Tables of (s16 threshold, pad, f32 chance), 8 bytes: kind 2 (health, 0x800E3820), 7 (health,
//   0x800E3860), 9 (spirit, 0x800E3890); kind 8 divides (100 - spirit) / 40 by 0x800E3884's f32.
// - 1000 / divisor: kinds 4, 6, 10, 13.
s8 chance_roll(Wrestler *w, Wrestler *o, s16 kind) {
    s16 health = wrestler_health_eff(w);
    s16 chance;
    switch (kind) {
    case 0: {
        s16 i = 0;
        while (w->spirit < mem_s16(0x800E37F0 + 4 * (s32)i))
            i = (s16)(i + 1);
        chance = mem_s16(0x800E37F2 + 4 * (s32)i);
        break;
    }
    case 1: {
        // The level: attrs +24 / 3 (s8), own minus o's.
        s8 own_level = (s8)(mem_s8(w->attrs + 24) / 3);
        s8 opp_level = (s8)(mem_s8(o->attrs + 24) / 3);
        s16 diff = (s16)(own_level - opp_level);
        s16 i = 0;
        while (w->spirit < mem_s16(0x800E3808 + 4 * (s32)i))
            i = (s16)(i + 1);
        chance = mem_s16(0x800E380A + 4 * (s32)i);
        if (diff > 0)
            chance = (s16)(s32)((f64)chance + (f64)chance);  // doubled through f64
        break;
    }
    case 2: {
        if (w->flags_lo & flags_lo::FinisherMode)
            return 0;
        s16 i = 0;
        while (health < mem_s16(0x800E3820 + 8 * (s32)i))
            i = (s16)(i + 1);
        chance = (s16)(s32)mem_f32(0x800E3824 + 8 * (s32)i);
        break;
    }
    case 3: {
        s16 i = 0;
        while (w->spirit < mem_s16(0x800E3848 + 4 * (s32)i))
            i = (s16)(i + 1);
        chance = mem_s16(0x800E384A + 4 * (s32)i);
        break;
    }
    case 4: {
        // The spirit of o's opponent (normally w); the original does not check the slot.
        s8 opp_of_o = o->opponent;
        if ((u32)opp_of_o >= 4) RV_UNDECOMPILED("chance_roll: kind 4, o's opponent slot out of range");
        s16 spirit = g_wrestlers[opp_of_o].spirit;
        s32 divisor = 15 - mem_s8(o->attrs + 0) - (s8)w->move_params[7] - spirit / 30;
        chance = (s16)(s32)(1.0 / (f64)(f32)(s16)divisor * 1000.0);
        break;
    }
    case 5:
        chance = (s16)(s32)mem_f32(0x800E38B4 + 4 * (s32)(s8)w->move_params[8]);
        break;
    case 6: {
        // 0x800F9B68: s16 per slot (No Mercy's tko_count?); 0x800E38CC: u16 per attrs +28 value.
        s32 divisor = mem_u16(0x800E38CC + 2 * (s32)mem_s8(w->attrs + 28)) +
                      6 * (mem_s16(A_TKO_KNOCKDOWNS + 2 * (s32)(s8)w->slot) - 1);
        chance = (s16)(s32)(1.0 / (f64)(f32)(s16)divisor * 1000.0);
        break;
    }
    case 7: {
        s16 i = 0;
        while (health < mem_s16(0x800E3860 + 8 * (s32)i))
            i = (s16)(i + 1);
        chance = (s16)(s32)mem_f32(0x800E3864 + 8 * (s32)i);
        break;
    }
    case 8: {
        if (w->flags_lo & flags_lo::FinisherMode)
            return 0;
        s16 i = 0;
        while (health < mem_s16(0x800E3880 + 8 * (s32)i))
            i = (s16)(i + 1);
        f32 ratio = (f32)((100 - w->spirit) / 40);
        ratio = ratio / mem_f32(0x800E3884 + 8 * (s32)i);
        chance = (s16)(s32)((f64)ratio * 1000.0);
        break;
    }
    case 9: {
        s16 i = 0;
        while (w->spirit < mem_s16(0x800E3890 + 8 * (s32)i))
            i = (s16)(i + 1);
        chance = (s16)(s32)mem_f32(0x800E3894 + 8 * (s32)i);
        break;
    }
    case 10:
        // The divisor is not cut to s16 here (the other 1000 / x kinds cut it).
        chance = (s16)(s32)(1.0 / (f64)(f32)(3 - mem_s8(w->attrs + 16)) * 1000.0);
        break;
    case 11: {
        if (w->flags_lo & flags_lo::FinisherMode) {
            chance = 1000;
            break;
        }
        s8 opp_level = (s8)(mem_s8(o->attrs + 24) / 3);
        s8 own_level = (s8)(mem_s8(w->attrs + 24) / 3);
        s32 diff = opp_level - own_level;
        s16 row = (s16)diff >= 0 ? (s16)(diff + 1) : (s16)0;
        s16 opp_health = wrestler_health_eff(o);
        u32 table = 0x800E38D4 + 20 * (s32)row;
        s16 i = 0;
        while (opp_health < mem_s16(table + 4 * (s32)i))
            i = (s16)(i + 1);
        chance = mem_s16(table + 2 + 4 * (s32)i);
        break;
    }
    case 12: {
        s16 i = 0;
        while (w->spirit < mem_s16(0x800E3938 + 4 * (s32)i))
            i = (s16)(i + 1);
        chance = mem_s16(0x800E393A + 4 * (s32)i);
        break;
    }
    case 13: {
        s32 divisor = health / 10 + w->spirit / 10 + 1;
        chance = (s16)(s32)(1.0 / (f64)(f32)(s16)divisor * 1000.0);
        break;
    }
    case 14: {
        s16 i = 0;
        while (w->escape < mem_s16(0x800E394C + 4 * (s32)i))
            i = (s16)(i + 1);
        chance = mem_s16(0x800E394E + 4 * (s32)i);
        break;
    }
    case 15: chance = 700; break;
    case 16: chance = 500; break;
    case 17: chance = 600; break;
    case 18: chance = 200; break;
    default:
        // ? Any other kind leaves s1 (the chance) unset: the original goes on with the caller's s1.
        RV_UNDECOMPILED("chance_roll: kind outside 0..18 uses an unset chance");
    }
    if (chance > 1000)
        chance = 1000;
    return (s8)chance_check(chance);
}

// N64 0x800BF228: adds `delta` to a body region's condition byte (+0x34C + region), set to 0 when the
// result is negative as a signed byte.
// No Mercy: region_add (0x8011CCAC). Integer byte arithmetic (the sum is stored, then cleared when its
// bit 7 is set), not an f32 array.
void region_add(Wrestler *w, s16 region, s32 delta) {
    u8 &condition = wf<u8>(w, (u32)(0x34C + (s32)region));
    condition = (u8)(condition + delta);
    if ((s8)condition < 0)
        condition = 0;
}

// N64 0x800BF62C: adds to spirit unless flags_lo 0xE0000 (a fixed spirit mode).
// - 100 and above: 99 when flags_lo 0x01; else 100 and SPECIAL (flags_lo 0x40000).
// - 0 and below: 0 and the empty meter (flags_lo 0x20000).
// No Mercy: wrestler_add_spirit (0x8011D05C). One fixed mask (no cage-wall case) and no spirit timer
// (No Mercy sets 600 / 300 frames).
void wrestler_add_spirit(Wrestler *w, s32 n) {
    if (w->flags_lo & flags_lo::SpiritMode)
        return;
    w->spirit = (s16)(w->spirit + n);
    if (w->spirit >= 100) {
        if (w->flags_lo & flags_lo::RingsideAlly) {
            w->spirit = 99;
        } else {
            w->spirit = 100;
            w->flags_lo |= flags_lo::Special;  // SPECIAL
        }
    }
    if (w->spirit <= 0) {
        w->spirit = 0;
        w->flags_lo |= flags_lo::SpiritEmpty;  // empty
    }
}

// N64 0x800C2CDC: the wrestler slot a strike of `kind` reaches this frame, or -1.
// No Mercy: strike_hit_test (0x8012069C). Different shape:
// - No object targets and no height window.
// - The candidates (hit_candidates, an s8 list ended by -1) are tested by place and by point_in_reach
//   against the target's body point (joint 1, +0x6C) and joint 5 (+0xAC), with per-slot joint radii at
//   0x800FADE0 (92 bytes a slot).
// - On a miss it also saves the attacking joint (move parameter +0x397) to a per-slot 16-byte record at
//   0x800EB4D8.
// - Only inside the move's active window (anim_player +8 to +9).
// - Kind 2: the current opponent when both share a place bit (flags_lo 0x140); kinds 4 / 20: any
//   candidate; kinds outside 1..21: none.
// - Kind 3 (weapon): same place, bodies within 180, then weapon_tip_point's point (its y holds the
//   reach) against joints 1 and 5.
// - The others: same place, bodies within 180, then for the three attacking joints (move parameter
//   bytes +0x397..+0x399) two points of the limb (a joint pair for joints 6, 7, 11-14, 16 and 19; the
//   joint itself twice otherwise) against joints 1 and 5 with the summed radii.
s32 strike_hit_test(Wrestler *w, s16 kind) {
    if (!(w->anim_frame < w->anim_player[8]) && !(w->anim_player[9] < w->anim_frame)) {
        s8 targets[4];  // sp+16: hit_candidates writes four entries (-1 when unused)
        hit_candidates(w, kind, targets);
        Vec4 tip;   // sp+24: the attacking joint (or the weapon point)
        Vec4 base;  // sp+40: the other end of the limb
        bool points_set = false;
        for (s16 i = 0;; i = (s16)(i + 1)) {
            // ? The original reads on past the four entries until a -1.
            if (i >= 4) RV_UNDECOMPILED("strike_hit_test: no -1 in the four candidates");
            if (targets[i] == -1)
                break;
            s8 slot = targets[i];
            // The original does not check the slot.
            if ((u32)slot >= 4) RV_UNDECOMPILED("strike_hit_test: candidate slot out of range");
            Wrestler *target = &g_wrestlers[slot];
            switch (kind) {
            case 2:
                if ((s8)target->slot != w->opponent)
                    continue;
                if ((w->flags_lo & target->flags_lo) & (flags_lo::InRing | flags_lo::OnFloor))  // both in the same place (flags_hi mask 0)
                    return (s8)target->slot;
                continue;
            case 4:
            case 20:
                return (s8)target->slot;
            case 3:
            case 1: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14:
            case 15: case 16: case 17: case 18: case 19: case 21: {
                // In the ring (0x40) at one in the ring or on the apron (0xC0); on the apron (0x80) at one
                // in the ring, on the apron or on the floor (0x1C0); on the floor (0x100) at one on the floor.
                u32 own_place = w->flags_lo;
                bool same_place = false;
                if ((own_place & flags_lo::InRing) && (target->flags_lo & (flags_lo::InRing | flags_lo::OnApron)))
                    same_place = true;
                else if ((own_place & flags_lo::OnApron) && (target->flags_lo & flags_lo::AnyPlace))
                    same_place = true;
                else if ((own_place & flags_lo::OnFloor) && (target->flags_lo & flags_lo::OnFloor))
                    same_place = true;
                if (!same_place)
                    continue;
                if (!point_in_reach(&w->point_120, &target->point_120, 180.0f, nullptr))
                    continue;
                if (kind == 3) {
                    // weapon_tip_point writes x, the reach (in y) and z of the weapon's point.
                    weapon_tip_point(w, (Vec3 *)&tip);
                    f32 reach = tip.y + mem_f32(0x800FADE4 + 92 * (s32)(s8)target->slot);
                    if (point_in_reach((const Vec3 *)&tip, &target->point_120, reach, nullptr))
                        return (s8)target->slot;
                    reach = tip.y + mem_f32(0x800FADF4 + 92 * (s32)(s8)target->slot);
                    if (!point_in_reach((const Vec3 *)&tip, &wf<Vec3>(target, 0xAC), reach, nullptr))
                        continue;
                    return (s8)target->slot;
                }
                for (s16 row = 0; row < 3; row = (s16)(row + 1)) {
                    s8 joint = (s8)w->move_params[11 + row];  // +0x397 + row
                    // Joint j's 16-byte record is at +0x5C + 16 * j (joint 1 is point_120).
                    if ((u32)(s16)(joint - 1) < 19) {
                        switch (joint) {
                        case 6: tip = w->joints_b[5]; base = w->joints_b[7]; break;   // joints 29 / 31
                        case 7: tip = w->joints_b[6]; base = w->joints_b[5]; break;   // joints 30 / 29
                        case 11: tip = w->joints_b[10]; base = w->joints_b[8]; break;  // joints 34 / 32
                        case 12: tip = w->joints_b[11]; base = w->joints_b[10]; break;  // joints 35 / 34
                        case 13: tip = w->joints_b[12]; base = w->joints_b[14]; break;  // joints 36 / 38
                        case 14: tip = w->joints_b[13]; base = w->joints_b[12]; break;  // joints 37 / 36
                        case 16: tip = w->joints_b[15]; base = w->joints_b[16]; break;  // joints 39 / 40
                        case 19: tip = w->joints_b[18]; base = w->joints_b[15]; break;  // joints 42 / 39
                        default:
                            tip = wf<Vec4>(w, (u32)(0x5C + 16 * (s32)joint));
                            base = tip;
                            break;
                        }
                        points_set = true;
                    } else if (!points_set) {
                        // ? A joint byte outside 1..19 keeps the two points from before: on the first
                        // use they are stale stack.
                        RV_UNDECOMPILED("strike_hit_test: joint byte outside 1..19 with no points yet");
                    }
                    // The joint radii: f32 per joint, 92 bytes a slot (joint index * 4).
                    f32 reach = mem_f32(A_JOINT_RADIUS + 92 * (s32)(s8)w->slot + 4 * (s32)joint) +
                                mem_f32(0x800FADE4 + 92 * (s32)(s8)target->slot);
                    if (point_in_reach((const Vec3 *)&tip, &target->point_120, reach, nullptr))
                        return (s8)target->slot;
                    if (point_in_reach((const Vec3 *)&base, &target->point_120, reach, nullptr))
                        return (s8)target->slot;
                    reach = mem_f32(A_JOINT_RADIUS + 92 * (s32)(s8)w->slot + 4 * (s32)joint) +
                            mem_f32(0x800FADF4 + 92 * (s32)(s8)target->slot);
                    if (point_in_reach((const Vec3 *)&tip, &wf<Vec3>(target, 0xAC), reach, nullptr))
                        return (s8)target->slot;
                    if (point_in_reach((const Vec3 *)&base, &wf<Vec3>(target, 0xAC), reach, nullptr))
                        return (s8)target->slot;
                }
                continue;
            }
            default:
                continue;
            }
        }
    }
    // A miss: the attacking joint's record (+0x5C + 16 * byte +0x397) to the slot's entry at 0x800EB4D8.
    s8 joint = (s8)w->move_params[11];
    // ? The original does not check the joint byte (it can reach outside the record).
    if ((u32)(0x5C + 16 * (s32)joint) > sizeof(Wrestler) - 16) RV_UNDECOMPILED("strike_hit_test: joint byte outside the record");
    for (u32 k = 0; k < 4; k++)
        mem_w32(0x800EB4D8 + 16 * (s32)(s8)w->slot + 4 * k, wf<u32>(w, (u32)(0x5C + 16 * (s32)joint) + 4 * k));
    return -1;
}

// N64 0x800C4610: which side a strike comes from.
// - Clears d's flags_lo 0x08000000.
// - The attacker's facing (reversed for moves 182, 222-224 and 231) halfway toward the direction from
//   the attacker to d.
// - When d faces within a quarter turn of that (its back to the strike): flags_lo 0x08000000 and
//   hit_flags 0x1000.
// No Mercy: relative_facing (0x8012265C).
// - No from_behind parameter and no cage-wall or record-flag reversal; the reversed moves are 182,
//   222-224, 231.
// - The angle comes from vec_xz_dist_angle's out record; no strike_flags.
// - The bits are flags_lo 0x08000000 / hit_flags 0x1000.
void relative_facing(Wrestler *w, Wrestler *d) {
    d->flags_lo &= ~flags_lo::FromBehind;  // (flags_hi mask all ones: unchanged)
    s32 strike_facing = w->facing;
    s16 move_num = w->move_num;
    if (move_num == 182 || (move_num >= 222 && move_num < 225) || move_num == 231)
        strike_facing = angle_add(w->facing, 2048);
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } toward;  // vec_xz_dist_angle's out record (sp+16; the angle at +0x0C)
    vec_xz_dist_angle(&w->point_120, &d->point_120, &toward);
    s32 turn_to_defender = angle_diff(toward.angle, strike_facing);
    s32 mid_angle = angle_add(strike_facing, turn_to_defender / 2);
    if (abs_i(angle_diff(d->facing, mid_angle)) < 1024) {
        d->flags_lo |= flags_lo::FromBehind;  // hit from behind
        d->hit_flags |= hit_flags::FromBehind;
    }
}

// N64 0x800C472C: after a landed strike or move, whether the defender starts bleeding or takes a TKO
// stagger.
// No Mercy: move_aftermath_check (0x801227A4).
// - The move's parameters are inline in the attacker's record (move_params, +0x38C), not behind a
//   pointer, and the function takes (attacker, defender, how) with no third record.
// - Bleeding: no rule test, only the defender's flags_hi 0x04 and the move's bleed byte (+0x393),
//   chance_roll kind 4, no partner / self / first-blood / already-bled tests.
// - The TKO roll needs the rule bit g_match_rules 0x10000 and the move's byte +0x394, the defender not
//   flags_lo 0x80080 and its effective health below 25, chance_roll(att, null, 5); the extra bits are
//   0x20 (attacker's partner is the defender), 0x40 (attacker flags_lo 0x80000), 0x80 (attacker not
//   flags_lo 0x200).
// - Bleeding (2) picks state 0x2A over 0x29; how 2 tests the end pose against 7, not 20.
// Copies two of the attacker's move parameters into the defender, rolls both, and on either result sets
// the defender's aftermath bits (+0x35) and state 0x29 (knocked down) or 0x2A. Returns 1 when it did,
// else 0.
// - The defender's +0x44 = the move's u16 at +0x38E, +0x46 = the move's s8 at +0x3A4; +0x35 cleared.
// - Bleeding (bit 0x02): defender not flags_hi 0x04, the move's +0x393 nonzero, chance_roll kind 4.
// - TKO (bit 0x01): rule bit, the move's +0x394 nonzero, defender not flags_lo 0x80080, its
//   wrestler_health_eff below 25, chance_roll kind 5 with no opponent; then the bits 0x20 / 0x40 / 0x80.
// - Neither: 0. Else by `how`: 0 adds 0x04 when the defender is slumped in the corner (state 0x14);
//   1 adds 0x08; 2 copies the end pose (anim_player[7]) to end_pose and, at 7 or more, adds 0x08,
//   clears flags_lo 0x200000 for an odd pose and sets it for an even one.
// - ORs the bits into +0x35 and sets state 0x2A (bleeding) or 0x29.
s32 move_aftermath_check(Wrestler *att, Wrestler *d, s32 how) {
    // The attacker's move parameter +0x38E (u16, lhu); move_params holds N64-order bytes.
    d->move_link = (s16)(u16)(att->move_params[2] << 8 | att->move_params[3]);
    d->tko_flags = 0;
    // The attacker's move parameter +0x3A4, read with lbu and sign-extended, stored as a halfword.
    d->move_link_param = (s16)(s8)att->move_params[24];
    u32 bits = 0;
    if (!(d->flags_hi & flags_hi::Bled) && (s8)att->move_params[7] != 0) {  // +0x393: the move's bleed class
        bits = chance_roll(att, d, 4) ? (u32)tko_flags::Bleeding : 0;
    }
    // The rule word is read as its upper halfword (lhu 0x8007F0A0) & 1.
    if (((u16)(g_match_rules >> 16) & (match_rules::Tko >> 16)) && (s8)att->move_params[8] != 0 &&  // +0x394: the move's TKO class
        !(d->flags_lo & (flags_lo::FinisherMode | flags_lo::OnApron))) {
        if ((s16)wrestler_health_eff(d) < 25) {
            if (chance_roll(att, nullptr, 5)) {
                bits |= tko_flags::TkoRoll;
                if (att->partner == (s8)d->slot)
                    bits |= tko_flags::FromPartner;
                if (att->flags_lo & flags_lo::FinisherMode)
                    bits |= tko_flags::StayInByChance;
                if (!(att->flags_lo & flags_lo::Legal))
                    bits |= tko_flags::FromOutsider;
            }
        }
    }
    if (!(bits & (tko_flags::TkoRoll | tko_flags::Bleeding)))
        return 0;
    switch ((s16)how) {
    case 0:
        if (d->state == state::SlumpedInCorner)  // corner_slump
            bits |= tko_flags::FromSlump;
        break;
    case 1:
        bits |= tko_flags::FromLyingPose;
        break;
    case 2: {
        u8 pose = d->anim_player[7];  // +0x36F: the end pose
        d->end_pose = pose;
        if (!((s8)pose < 7)) {
            bits |= tko_flags::FromLyingPose;
            if (pose & 1)
                d->flags_lo &= ~flags_lo::FaceDown;
            else
                d->flags_lo |= flags_lo::FaceDown;
        }
        break;
    }
    default:
        break;
    }
    d->tko_flags = (u8)(d->tko_flags | bits);
    wrestler_set_state_free_now(d, (bits & tko_flags::Bleeding) ? state::BleedingStagger : state::TechnicalKnockoutStagger);  // 0x2A / 0x29
    return 1;
}

// N64 0x800C5440: the A / B strike start (body of Revenge's state 0x1E, state_1E_strike).
// No Mercy: state_22_strike (0x80123288). Much simpler:
// - No press-kind decoding, no grapple attempt, no apron, cage, weapon, raised-place or corner targets.
// - Holding the strike button (0x8000 with flags_hi 0x1000000, else 0x4000) for 8 frames goes to
//   0x23 / 0x1F; flags_hi 0x10000 goes to 0x22; a runner (opponent flags_lo 0x100000) sharing the place
//   and facing 1537+ apart gives 0x20; strike_corner_slump_check gives 0x27; else move 147 (0 with
//   flags_hi 0x1000000), + 2 beyond 95, + 1 when a d-pad direction was seen.
// - Step 2 has no turning; the hit goes to strike_land with the target's record.
// - Step 3 has an inline bounds switch by state instead of strike_keep_in_bounds, and
//   wrestler_to_recover instead of move_event.
// - Step 0: clears the per-slot held counter (0x800F9B70) and d-pad record (0x800FAF8E).
// - Step 1: flags_hi 0x200 is cleared once the animation is over; without it, walk_step and a turn
//   toward the opponent (341). Records the d-pad, then: the strike button held 8 frames: 0x23 (flags_hi
//   0x10000) or 0x1F; not held: 0x22 with flags_hi 0x10000, 0x20 at a returning runner, 0x27 on
//   strike_corner_slump_check, else the move and its animation (mode 3), step 2.
// - Step 2: clears the slot's frame bit (0x800FABD8), the hit test; on a hit step 3 and strike_land.
// - Steps 2 / 3: the slide (2.0), the bounds by place / state, wrestler_to_recover.
void state_1E_strike_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        // Per-slot u16s: frames the strike button has been held (0x800F9B70) and the d-pad directions
        // seen (0x800FAF8E) (No Mercy's input_history_clear).
        mem_w16(A_STRIKE_HOLD_FRAMES + 2 * (s32)(s8)g_cur_slot, 0);
        mem_w16(A_DPAD_WORD + 2 * (s32)(s8)g_cur_slot, 0);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        w = g_cur_wrestler;
        if (w->flags_hi & flags_hi::FromTaunt) {
            if (!(w->anim_frames_left > 0))
                w->flags_hi &= ~flags_hi::FromTaunt;
        }
        w = g_cur_wrestler;
        if (!(w->flags_hi & flags_hi::FromTaunt)) {
            // The fifth argument is the f32 at 0x800F9B0C (the distance), stored to the stack with
            // swc1; walk_step is declared with an s32 there, so its bits are passed unchanged.
            walk_step(w, g_cur_opponent, g_cur_buttons, 0, (s32)mem_u32(A_OPP_DISTANCE));
            // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent).
            wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 341, (u64)flags_hi::FaceOpponent << 32);
        }
        u32 dpad_seen_addr = A_DPAD_WORD + 2 * (s32)(s8)g_cur_slot;
        mem_w16(dpad_seen_addr, (u16)(mem_u16(dpad_seen_addr) | (g_cur_buttons & btn::DPad)));
        w = g_cur_wrestler;
        u16 strike_button = (w->flags_hi & flags_hi::StrikeFromA) ? btn::A : btn::B;
        if (strike_button & g_cur_buttons) {
            u32 hold_frames_addr = A_STRIKE_HOLD_FRAMES + 2 * (s32)(s8)g_cur_slot;
            u16 frames = (u16)(mem_u16(hold_frames_addr) + 1);
            mem_w16(hold_frames_addr, frames);
            if ((s16)frames < 8)
                return;
            w = g_cur_wrestler;
            if (w->flags_hi & flags_hi::HoldingWeapon)
                wrestler_set_state_now(w, state::WeaponSwingHard);  // 0x23 (state_22_weapon_swing_light handler)
            else
                wrestler_set_state_now(w, state::StrongStrike);  // 0x1F strong_strike
            return;
        }
        w = g_cur_wrestler;
        if (w->flags_hi & flags_hi::HoldingWeapon) {
            wrestler_set_state_now(w, state::WeaponSwingLight);  // 0x22
            return;
        }
        Wrestler *o = g_cur_opponent;
        if (o->flags_lo & flags_lo::Running) {
            u32 shared_place = w->flags_lo & o->flags_lo;
            if ((shared_place & flags_lo::InRing) || (shared_place & flags_lo::OnFloor)) {
                if (!(abs_i(angle_diff(g_cur_wrestler->facing, g_cur_opponent->facing)) < 1537)) {
                    wrestler_set_state_now(g_cur_wrestler, state::StrikeAtReturningWhippedRunner);  // 0x20 strike_runner
                    return;
                }
            }
        }
        // The third argument is the f32 at 0x800F9B0C (the distance), passed in a2 (lw).
        if (strike_corner_slump_check(g_cur_wrestler, g_cur_opponent, mem_f32(A_OPP_DISTANCE))) {
            wrestler_set_state_now(g_cur_wrestler, state::StrikeAtOpponentSlumpedInCorner);  // 0x27
            return;
        }
        s32 move_id = (g_cur_wrestler->flags_hi & flags_hi::StrikeFromA) ? 0 : 147;
        if (95.0 < (f64)mem_f32(A_OPP_DISTANCE))  // 0x800E5CC8
            move_id += 2;
        if (mem_u16(A_DPAD_WORD + 2 * (s32)(s8)g_cur_slot) != 0)
            move_id += 1;
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, (s16)move_id);
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_wrestler, 0), 3);
        move_stat_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2: {
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        s8 target = strike_hit_test(w, 1);
        if (target != -1) {
            w = g_cur_wrestler;
            w->state_step++;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], 1);  // strike land: a2 becomes the target's hit_flags
        }
    }
        [[fallthrough]];
    case 3:
        wrestler_slide(g_cur_wrestler, 2.0f);
        w = g_cur_wrestler;
        if (w->flags_lo & flags_lo::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtReturningWhippedRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                // anim_player[9] (+0x371): the end of the active window.
                if ((s32)w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if ((s32)w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    default:
        return;
    }
}

// N64 0x800C778C: the hit-reaction animation from the hit flags (+0x30): by the reaction bits
// 0x10000000 / 0x20000000 / 0x40000000 and the direction bit 0x1000 (4170 / 4172 / 4174 with it,
// 4171 / 4173 or a style animation without); `fallback` when no reaction bit is set.
// No Mercy: strike_reaction_anim (0x801250C4).
// - Three reaction bits (0x10000000 / 0x20000000 / 0x40000000), not five; the direction bit is 0x1000;
//   no + 14 for low health.
// - From the front, bit 0x10000000 overrides the others and picks 4219-4224 by the attrs record's strike
//   style byte (+0x1E) 1-6, else 4169. From behind: 4170 / 4172 / 4174.
// - Returns an s16.
// - hit_flags 0x1000: 0x10000000 -> 4170, 0x20000000 -> 4172, 0x40000000 -> 4174 (the later wins).
// - Else: 0x20000000 -> 4171, 0x40000000 -> 4173; then 0x10000000 overrides with the style animation.
s16 strike_reaction_anim(Wrestler *w, s32 fallback) {
    u32 hit_bits = w->hit_flags;
    s32 anim = fallback;
    if (hit_bits & hit_flags::FromBehind) {
        if (hit_bits & hit_flags::Reaction01)
            anim = 4170;
        if (hit_bits & hit_flags::Reaction2)
            anim = 4172;
        if (hit_bits & hit_flags::Reaction3)
            anim = 4174;
        return (s16)anim;
    }
    if (hit_bits & hit_flags::Reaction2)
        anim = 4171;
    if (hit_bits & hit_flags::Reaction3)
        anim = 4173;
    if (!(hit_bits & hit_flags::Reaction01))
        return (s16)anim;
    // attrs holds an N64 address: the wrestler's header record; +0x1E its strike style (u8).
    switch ((s8)(mem_u8(w->attrs + 30) - 1)) {
    case 0: anim = 4219; break;
    case 1: anim = 4220; break;
    case 2: anim = 4221; break;
    case 3: anim = 4222; break;
    case 4: anim = 4223; break;
    case 5: anim = 4224; break;
    default: anim = 4169; break;
    }
    return (s16)anim;
}

// N64 0x800D7B54: the timed press behind the counters. Per slot:
// - a u16 count of frames the recorded button has been held (0x800F9828);
// - u16 bits (0x800F9830): 0x08 R (0x10), 0x10 L (0x20), 0x04 A (0x8000) the button pressed last, 0x01
//   checked this frame, 0x20 / 0x40 / 0x80 / 0x100 in state 0x2D step 1 / 0x2D / 0x2F / 0x2E.
// No Mercy: timed_press_check (0x80132FFC). Same ops and table layout (other addresses).
// - The states are 0x2D / 0x2E / 0x2F (dazed, off_balance, knocked_back); the excluded wrestler is
//   flags_lo 0x09.
// - The chance_roll kinds are 14-17 (not 12-15), and with none of the state bits set the kind is the t2
//   register the caller left (never initialised here).
// - Op 0: clears bit 0x01. Op 1: a new press of R / L / A restarts the count with its bit; while the
//   recorded button stays held the count goes up; nothing held clears the bits; then 0x01 and the
//   state's bit. Both return 0.
// - Ops 2 / 3 / 4: R / L / A recorded and held under 3 frames; then not flags_lo 0x09, bit 0x01 set,
//   and chance_roll(w, null, kind) decides.
u8 timed_press_check(Wrestler *w, u16 held, u16 pressed, s16 kind) {
    s32 in_time = 0;
    switch (kind) {
    case 0: {
        u32 bits_addr = 0x800F9830 + 2 * (s32)(s8)w->slot;
        mem_w16(bits_addr, (u16)(mem_u16(bits_addr) & 0xFFFE));
        break;
    }
    case 1: {
        if (pressed & (btn::A | btn::L | btn::R)) {
            mem_w16(0x800F9828 + 2 * (s32)(s8)w->slot, 0);
            u16 new_bit;
            if (pressed & btn::R)
                new_bit = 8;
            else if (pressed & btn::L)
                new_bit = 16;
            else
                new_bit = 4;
            mem_w16(0x800F9830 + 2 * (s32)(s8)w->slot, new_bit);
        }
        if (held & (btn::A | btn::L | btn::R)) {
            s32 recorded_held = 0;
            if ((held & btn::R) && (mem_u16(0x800F9830 + 2 * (s32)(s8)w->slot) & 0x8))
                recorded_held = 1;
            else if ((held & btn::L) && (mem_u16(0x800F9830 + 2 * (s32)(s8)w->slot) & 0x10))
                recorded_held = 1;
            else if ((held & btn::A) && (mem_u16(0x800F9830 + 2 * (s32)(s8)w->slot) & 0x4))
                recorded_held = 1;
            if (recorded_held) {
                u32 count_addr = 0x800F9828 + 2 * (s32)(s8)w->slot;
                mem_w16(count_addr, (u16)(mem_u16(count_addr) + 1));
            }
        } else {
            mem_w16(0x800F9830 + 2 * (s32)(s8)w->slot, 0);
        }
        u32 bits_addr = 0x800F9830 + 2 * (s32)(s8)w->slot;
        mem_w16(bits_addr, (u16)(mem_u16(bits_addr) | 1));
        u16 state_bit = 0;
        if (w->state == state::OffBalance)  // 0x2E off_balance
            state_bit = 256;
        else if (w->state == state::Dazed)  // 0x2D dazed
            state_bit = (w->state_step == 1) ? 32 : 64;
        else if (w->state == state::KnockedBack)  // 0x2F knocked_back
            state_bit = 128;
        bits_addr = 0x800F9830 + 2 * (s32)(s8)w->slot;
        mem_w16(bits_addr, (u16)(mem_u16(bits_addr) | state_bit));
        break;
    }
    case 2:
        if ((mem_u16(0x800F9830 + 2 * (s32)(s8)w->slot) & 0x8) && mem_s16(0x800F9828 + 2 * (s32)(s8)w->slot) < 3)
            in_time = 2;
        break;
    case 3:
        if ((mem_u16(0x800F9830 + 2 * (s32)(s8)w->slot) & 0x10) && mem_s16(0x800F9828 + 2 * (s32)(s8)w->slot) < 3)
            in_time = 2;
        break;
    case 4:
        if ((mem_u16(0x800F9830 + 2 * (s32)(s8)w->slot) & 0x4) && mem_s16(0x800F9828 + 2 * (s32)(s8)w->slot) < 3)
            in_time = 2;
        break;
    default:
        break;
    }
    if (w->flags_lo & flags_lo::Noncombatant)
        return 0;
    if (in_time == 0)
        return 0;
    u16 press_bits = mem_u16(0x800F9830 + 2 * (s32)(s8)w->slot);
    if (!(press_bits & 1))
        return 0;
    // ? The roll's kind is register t2, set only by the state bits below; with none of them set the
    // original passes whatever t2 the caller left (no caller sets it). Not translatable.
    s32 roll_kind = -1;
    if (press_bits & 0x20)
        roll_kind = 14;
    if (press_bits & 0x40)
        roll_kind = 15;
    if (press_bits & 0x80)
        roll_kind = 16;
    if (press_bits & 0x100)
        roll_kind = 17;
    if (roll_kind == -1)
        RV_UNDECOMPILED("chance_roll kind from an uninitialised t2 (no state bit set)");
    return chance_roll(w, nullptr, (s16)roll_kind) ? 1 : 0;
}

// N64 0x800DF99C: B held from standing (or taunting) picks the strike: at a downed opponent close and
// faced 0x24 (0x55 without flags_hi 0x10000), at one pinning or holding (flags_hi 0x2000) close and
// faced 0x25 (break up), otherwise the strike 0x1E; on the apron apron_strike_start. Returns 1 when it
// started something. `rec` is an N64 address: the distance / angle record at 0x800F9B08 (f32 distance
// +4, s32 angle to the opponent +12).
// No Mercy: input_cup_opponent (0x8013E4C4).
// - Takes (w, o, buttons, rec), no context. Also clears flags_hi 0x1000000 on B.
// - The places are flags_lo 0x40 / 0x100 (no raised places, no cage).
// - The distances are the record's distance against lying_body_dist(o) + 100 / + 120 (no
//   running_ground_attack_check); the downed test is the opponent's flags_lo 0x400000; the facing is
//   compared with the record's angle.
// - The hold target is flags_hi 0x2000 without 0x4000000 (no stay_flags / flags80 pair).
// - The down attack is 36 with flags_hi 0x10000 else 85; break-up 37; the strike 30, with flags_hi 0x200
//   from the taunt (23). No cage-wall case.
// - Clears flags_hi 0x200; without B 0; clears flags_hi 0x1000000.
// - In the ring or on the floor (flags_lo 0x140), sharing the place: a downed opponent (flags_lo
//   0x400000) within lying_body_dist + 100: dazed_turn_target, then faced within 341: 0x24 / 0x55.
// - Sharing the place, an opponent with flags_hi 0x2000 and not 0x4000000 within + 120, faced within
//   512: 0x25.
// - Else 0x1E (flags_hi 0x200 when from the taunt 0x17).
// - Not there: on the apron (flags_lo 0x80) apron_strike_start, 1; else 0.
s32 input_cup_opponent(Wrestler *w, Wrestler *o, u16 buttons, u32 rec) {
    w->flags_hi &= ~flags_hi::FromTaunt;
    if (!(buttons & btn::B))
        return 0;
    w->flags_hi &= ~flags_hi::StrikeFromA;
    if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) {
        if ((w->flags_lo & o->flags_lo) & (flags_lo::InRing | flags_lo::OnFloor)) {
            f64 distance = (f64)mem_f32(rec + 4);
            if (distance < (f64)lying_body_dist(&o->point_120, &w->point_120, o->facing) + 100.0) {  // 0x800E76B0
                if (o->flags_lo & flags_lo::Down) {  // down
                    dazed_turn_target(o, nullptr);
                    if (abs_i(angle_diff(w->facing, mem_s32(rec + 12))) < 341) {
                        wrestler_set_state_now(w, (w->flags_hi & flags_hi::HoldingWeapon) ? state::WeaponGroundAttack : state::BareHandedGroundAttack);  // 0x24 / 0x55
                        return 1;
                    }
                }
            }
        }
        u32 shared_place = w->flags_lo & o->flags_lo;
        if ((shared_place & flags_lo::InRing) || (shared_place & flags_lo::OnFloor)) {
            if ((o->flags_hi & flags_hi::Holding) && !(o->flags_hi & flags_hi::RearLift)) {
                f64 distance = (f64)mem_f32(rec + 4);
                if (distance < (f64)lying_body_dist(&o->point_120, &w->point_120, o->facing) + 120.0) {  // 0x800E76B8
                    if (abs_i(angle_diff(mem_s32(rec + 12), w->facing)) < 512) {
                        wrestler_set_state_now(w, state::BreakUpPinOrHold);  // 0x25 break_up
                        return 1;
                    }
                }
            }
        }
        if (w->state == state::Taunt)  // 0x17 taunt
            w->flags_hi |= flags_hi::FromTaunt;
        wrestler_set_state_now(w, state::Strike);  // 0x1E strike
        return 1;
    }
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        apron_strike_start(w, o, buttons, rec);
        return 1;
    }
    return 0;
}

// N64 0x800A1550: states 0x1B / 0x1C / 0x1D, a strike from the apron: a wrapper that calls the body
// (state_1B_apron_strike_into_ring_body, 0x800C5190) and returns.
// No Mercy: state_1F_apron_strike (0x80123058). The No Mercy handler is the body itself; here the handler
// only calls the body, which is a separate function (not in this group).
void state_1B_apron_strike_into_ring() {
    state_1B_apron_strike_into_ring_body();
}

// N64 0x800A164C: state 0x29, knocked out on the mat: the fall, a lying count, and either getting up
// (to the settle state 0x2B) or staying down.
// No Mercy: state_2D_knocked_down (0x80124AE4). A different function: no damage, no hit_flags animation
// choice, eight steps of fixed animations (4186-4204) with a 60-frame count and mashing to get up. World
// Tour's match was state_25_tko_check, which fits this better.
// - Every frame: bounds (2.0, joints 0xFFFFE).
// - Step 0: spirit 0. With +0x35 bit 0x08 straight to step 2 (flags_lo 0x10000000); else the fall
//   4190 (+0x35 bit 0x04), 4187 (flags_lo 0x8000000) or 4186, mode 3.
// - Step 1: at the animation's end, its last frame, the lying check, flags_lo 0x10000000.
// - Step 2: flags_hi 0x10, the end pose's animation from the table at 0x800E3262 (mode 1).
// - Step 3: 4191 / 4192 (flags_lo 0x200000), mode 6.
// - Step 4: at the animation's end 4197 / 4198 (mode 6), the slot's counter at 0x800F9B68 + 1,
//   count_timer 0, state_counter bit 0 (with +0x35 bit 0x40 only on a 500 chance).
// - Step 5: with state_counter bit 0, a press of 0xC030 and chance_roll kind 6 sets +0x35 bit 0x10. After
//   60 frames: +0x35 bit 0x10 for flags_lo 0x100 without rule 0x1000000, without flags_lo 0x200, or when the
//   match is decided; then with +0x35 bits 0xB0 4203 / 4204 and step 7, else 4201 / 4202 and step 6.
// - Step 6: sound 2 at frame 41, flags_lo 0x2000 at the last frame, then wrestler_settle_pose at the end.
// - Step 7: at the animation's end, its last frame and the settle state 0x2B.
void state_29_technical_knockout_stagger() {
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        u8 tko_bits = w->tko_flags;
        w->spirit = 0;
        if (tko_bits & tko_flags::FromLyingPose) {
            w->state_step = 2;
            w->flags_lo |= flags_lo::RunAgain;  // flags_hi | 0
            return;
        }
        s32 anim;
        if (tko_bits & tko_flags::FromSlump)
            anim = 4190;
        else if (w->flags_lo & flags_lo::FromBehind)  // flags_hi & 0 is also tested
            anim = 4187;
        else
            anim = 4186;
        wrestler_set_anim(w, anim, 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        pose_lying_set_flags(w);  // the result is not used
        w->state_step = (s16)(w->state_step + 1);
        w->flags_lo |= flags_lo::RunAgain;  // flags_hi | 0
        return;
    case 2:
        w->flags_hi |= flags_hi::Busy;  // flags_lo | 0
        // 0x800E3262: s16 table of animations by end pose; the asm reads end_pose signed (lb).
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)(s32)(s8)w->end_pose), 1);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 3:
        wrestler_set_anim(w, (w->flags_lo & flags_lo::FaceDown) ? 4192 : 4191, 6);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 4: {
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (w->flags_lo & flags_lo::FaceDown) ? 4198 : 4197, 6);
        // 0x800F9B68: u16 per slot, a count of these knockdowns (indexed by g_cur_slot read signed).
        u32 knockdowns_addr = A_TKO_KNOCKDOWNS + 2u * (u32)(s32)(s8)g_cur_slot;
        mem_w16(knockdowns_addr, (u16)(mem_u16(knockdowns_addr) + 1));
        w->count_timer = 0;
        if (w->tko_flags & tko_flags::StayInByChance) {
            if (chance_check(500))
                w->state_counter |= 1;
        } else {
            w->state_counter |= 1;
        }
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 5: {
        if ((w->state_counter & 1) && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R)) && chance_roll(w, nullptr, 6))
            w->tko_flags |= tko_flags::StayedIn;
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 61)
            return;
        // The asm reads the high halfword of g_match_rules (lhu 0x8007F0A0) and tests 0x100.
        if ((w->flags_lo & flags_lo::OnFloor) && !(g_match_rules & match_rules::FallsCountAnywhere))
            w->tko_flags |= tko_flags::StayedIn;
        if (!(w->flags_lo & flags_lo::Legal))
            w->tko_flags |= tko_flags::StayedIn;
        if (match_can_interrupt())
            w->tko_flags |= tko_flags::StayedIn;
        s32 anim;
        if (w->tko_flags & (tko_flags::StayedIn | tko_flags::FromPartner | tko_flags::FromOutsider)) {
            anim = (w->flags_lo & flags_lo::FaceDown) ? 4204 : 4203;
            w->state_step = 7;
        } else {
            anim = (w->flags_lo & flags_lo::FaceDown) ? 4202 : 4201;
            w->state_step = (s16)(w->state_step + 1);
        }
        wrestler_set_anim(w, anim, 6);
        return;
    }
    case 6:
        if (w->anim_frame == 41)
            host_sfx_slot((s8)w->slot, 2);
        if (w->anim_frames_left == 1)
            w->flags_lo |= flags_lo::Tko;  // flags_hi | 0
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    case 7:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // settle (0x2B)
        return;
    default:
        return;
    }
}

// N64 0x800A2A70: state 0x2F, knocked back by a strike: the stagger animation, then the slide; against
// the ropes early on it goes over them (0x62), or into a free corner it slumps (0x14).
// No Mercy: state_35_knocked_back (0x800E873C).
// - The damage is move_apply_hit(rec_c, rec_c, w) when hit_flags bit 31 is clear.
// - The animation is 4158 / 4160 / 4162 by hit_flags 0x10000000 / 0x20000000 / 0x40000000 (the last set
//   wins), + 1 for hit_flags 0x1000.
// - No wall sound, no cage wall, no draping chance; the corner test is nearest_corner's side and the
//   angle table at 0x800E3CC0, within 768.
// - The end is anim_end_apply and wrestler_settle_pose instead of move_event.
// - Step 0: the damage and the stagger animation (mode 3).
// - Step 1: the timed press (kind 1), the slide (4.0), the bounds (2.0, joints 0xFFFFE). Against a wall
//   with flags_lo 0x40: within 11 frames with ropes ahead, over the ropes (0x62); else the side from
//   nearest_corner into dir, and facing within 768 of its angle at a free corner, the corner slump
//   (0x14) with flags86 0. Else at the animation's end its last frame and wrestler_settle_pose.
void state_2F_knocked_back() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        if ((s32)w->hit_flags >= 0)
            apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        u32 hit_bits = w->hit_flags;
        s32 anim = 0;
        bool anim_set = false;
        if (hit_bits & hit_flags::Reaction01) {
            anim = 4158;
            anim_set = true;
        }
        if (hit_bits & hit_flags::Reaction2) {
            anim = 4160;
            anim_set = true;
        }
        if (hit_bits & hit_flags::Reaction3) {
            anim = 4162;
            anim_set = true;
        }
        // ? With none of the three bits the asm uses s0 as the caller left it (never set here).
        if (!anim_set)
            RV_UNDECOMPILED("state_2F_knocked_back: no stagger bit, the animation is the caller's s0");
        if (hit_bits & hit_flags::FromBehind)
            anim = anim + 1;
        wrestler_set_anim(w, (s16)anim, 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        timed_press_check(w, g_cur_buttons, g_cur_pressed, 1);
        wrestler_slide(w, 4.0f);
        u16 walls = (u16)keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (walls != 0 && (w->flags_lo & flags_lo::InRing)) {  // flags_hi & 0 is also tested
            if (w->anim_frame < 11 && knockdown_dir_from_zone(w, walls)) {
                wrestler_set_state_now(w, state::KnockedOverTopRope);  // over the ropes (0x62)
                return;
            }
            w->dir = (s16)nearest_corner(w, nullptr, 0);
            if (w->dir != ring_corner::None) {
                // 0x800E3CC0: s32 angle per corner (No Mercy's corner-angle table).
                if (abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir), w->facing)) < 768 &&
                    corner_free(w)) {
                    w->flags86 = 0;
                    wrestler_set_state_now(w, state::SlumpedInCorner);  // corner slump (0x14)
                    return;
                }
            }
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    }
    default:
        return;
    }
}

// N64 0x800A30FC: state 0x41, a hit taken through the block: the hit pose, then at its end the damage
// (move 3) and back to the block (0x40, step 1, count_timer 100).
// No Mercy: state_4D_block_hit (0x800E8D28). No ladder step 4; the hit pose in step 0 is wrestler_base_anim
// kind 3 / 4 / 5 (hit_flags 0xE1 set) or 6 / 7 / 8 (clear) by hit_flags 0x10000000 / 0x20000000 /
// 0x40000000, the last set wins (No Mercy: anim_pick 3 always); the damage is move_texture_stamp(w, 3) and
// move_apply_hit(w, w, w) (No Mercy: generic move 3, hit_move_copy, spirit_exchange); steps 0 and 2 are
// separate code (step 2 uses kind 3 always).
// - Step 0: the hit pose (mode 1).
// - Step 1: bounds (1.0, joints 2); at the animation's end the damage, the block pose (kind 2, mode 3),
//   the block (0x40) with count_timer 100, step 1.
// - Step 2: the hit pose (kind 3, mode 1).
// - Step 3: bounds; at the animation's end the block pose and back to the block, without damage.
void state_41_block_hit() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 anim = 0;
        bool anim_set = false;
        if (w->hit_flags & (hit_flags::Weak | hit_flags::ApronIntoRing | hit_flags::ApronToFloor | hit_flags::ApronAlong)) {
            if (w->hit_flags & hit_flags::Reaction01) {
                anim = anim_pick(w, 3, 0);
                anim_set = true;
            }
            if (w->hit_flags & hit_flags::Reaction2) {
                anim = anim_pick(w, 4, 0);
                anim_set = true;
            }
            if (w->hit_flags & hit_flags::Reaction3) {
                anim = anim_pick(w, 5, 0);
                anim_set = true;
            }
        } else {
            if (w->hit_flags & hit_flags::Reaction01) {
                anim = anim_pick(w, 6, 0);
                anim_set = true;
            }
            if (w->hit_flags & hit_flags::Reaction2) {
                anim = anim_pick(w, 7, 0);
                anim_set = true;
            }
            if (w->hit_flags & hit_flags::Reaction3) {
                anim = anim_pick(w, 8, 0);
                anim_set = true;
            }
        }
        // ? With none of the three bits the asm passes a1 as the caller left it (never set here).
        if (!anim_set)
            RV_UNDECOMPILED("state_41_block_hit: no hit bit, the animation is the caller's a1");
        wrestler_set_anim(w, (s16)anim, 1);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1:
        keep_in_bounds_self(w, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 3);
        apply_damage(w, w, w);
        wrestler_set_anim(w, anim_pick(w, 2, 0), 3);
        wrestler_set_state_now(w, state::Blocking);  // block (0x40)
        w->count_timer = 100;
        w->state_step = 1;
        return;
    case 2:
        wrestler_set_anim(w, anim_pick(w, 3, 0), 1);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 3:
        keep_in_bounds_self(w, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, anim_pick(w, 2, 0), 3);
        wrestler_set_state_now(w, state::Blocking);  // block (0x40)
        w->count_timer = 100;
        w->state_step = 1;
        return;
    default:
        return;
    }
}

// N64 0x800B68A0: the damage of the move whose parameters `rec` holds (move_params), from attacker `att`
// to defender `d`. Returns the damage (s16).
// No Mercy: apply_damage (0x80112074). Three arguments (the parameters' record, attacker, defender) where
// No Mercy reads the defender's hit_move; no alternate damage; the strength / defence bytes come from the
// attrs pointer (+5 + region / +10 + hit kind); after the x1.2 (flags_lo 0x80000) a x2 for the defender's
// flags_lo 0x8, then a scale from the per-slot table (0x8007E838 -> f32 table 0x800E37CC); health mode 1
// for states 57 / 61 / 63; health_max loses a quarter always (floor 128, not 64); the weakest region goes
// to a per-slot byte table (0x800FADB9); the spirit to both is added here (+3 for a weak attacker,
// + the attrs byte 3 with flags_hi 0x4), then spirit_update; per-slot meters at 0x800F9B78
// change by bytes 28 / 29, kept in 30..200.
// - The three parts: (region condition + 50) x damage / 100, (attacker byte - defender byte) x damage
//   / 10, and (spirit difference) / 20 when the damage is not 0; each not below 0, summed (s16).
// - x1.2 for the attacker's flags_lo 0x80000 (f64), x2 for the defender's flags_lo 0x8 (f64), x the
//   slot's scale (f32).
// - Off health (mode 1 for states 57 / 61 / 63), a quarter off health_max (floor 128).
// - The five region conditions down by bytes 16-20; unless the hit kind is 4, the weakest region.
// - The spirit to both, spirit_update(d, 0, 3), flags_hi 0x400 on both, the per-slot meters.
s16 apply_damage(Wrestler *rec, Wrestler *att, Wrestler *d) {
    s16 damage = (s8)rec->move_params[4];     // +0x390
    s8 region = (s8)rec->move_params[9];      // +0x395
    s16 hit_kind = (s8)rec->move_params[10];  // +0x396
    s16 parts[3];
    s32 condition = (s16)wrestler_region_condition(att, region) + 50;
    parts[0] = (s16)(condition * damage / 100);
    // The attrs word is an N64 pointer to the wrestler's attribute bytes.
    s32 strength = mem_s8(att->attrs + (u32)(s32)region + 5);
    s32 defence = mem_s8(d->attrs + (u32)(s32)hit_kind + 10);
    parts[1] = (s16)((strength - defence) * damage / 10);
    if (damage != 0)
        parts[2] = (s16)((att->spirit - d->spirit) / 20);
    else
        parts[2] = 0;
    s32 sum = 0;
    for (s16 i = 0; i < 3; i++) {
        if (parts[i] < 0)
            parts[i] = 0;
        sum = sum + (u16)parts[i];
    }
    if (att->flags_lo & flags_lo::FinisherMode)  // flags_hi & 0 is also tested
        sum = (s32)((f64)(f32)(s16)sum * 1.2);  // 0x800E55C0
    if (d->flags_lo & flags_lo::NonWrestler) {  // flags_hi & 0 is also tested
        f64 sum_f64 = (f64)(f32)(s16)sum;
        sum = (s32)(sum_f64 + sum_f64);
    }
    // 0x8007E838: s32 per slot, an index into the f32 table at 0x800E37CC (a damage scale).
    s32 scale_index = mem_s32(0x8007E838 + 4u * (u32)(s32)(s8)att->slot);
    sum = (s32)((f32)(s16)sum * mem_f32(0x800E37CC + 4u * (u32)scale_index));
    s16 mode = (d->state == state::PinDefender || d->state == state::GroundHoldDefender || d->state == state::PinFromMoveDefender) ? 1 : 0;
    wrestler_add_health(d, (s16)(-sum), mode);
    d->health_max = (s16)(u16)(d->health_max - (s16)sum / 4);  // lhu / sh
    if (d->health_max < 129)
        d->health_max = 128;
    for (s16 i = 0; i < 5; i++)
        region_add(d, i, (s8)(-(s32)rec->move_params[16 + i]));  // +0x39C
    if (hit_kind != 4) {
        s16 weakest = 50;
        for (s16 i = 0; i < 4; i++) {
            s8 region_condition = d->region[i];
            if (!(weakest < region_condition))
                weakest = region_condition;
        }
        if (!(weakest < d->region[hit_kind])) {
            // 0x800FADB9: u8 per slot, the weakest region (No Mercy's weakest_region).
            mem_w8(A_WEAKEST_REGION + (u32)(s32)(s8)d->slot, (u8)hit_kind);
        }
    }
    s32 spirit_att = (s8)rec->move_params[5];  // +0x391
    if (att->state != state::GroundHoldDefender && att->health < 49)
        spirit_att += 3;
    if (att->flags_hi & flags_hi::Bled)  // flags_lo & 0 is also tested
        spirit_att += mem_s8(att->attrs + 3);
    wrestler_add_spirit(att, (s16)spirit_att);
    wrestler_add_spirit(d, (s8)rec->move_params[6]);  // +0x392
    spirit_update(d, nullptr, 3);
    att->flags_hi |= flags_hi::DamageExchanged;  // flags_lo | 0
    d->flags_hi |= flags_hi::DamageExchanged;    // flags_lo | 0
    // 0x800F9B78: s16 per slot, a meter moved by the move's bytes 28 / 29 and kept in 30..200.
    u32 meter = A_COMBO_METER + 2u * (u32)(s32)(s8)att->slot;
    mem_w16(meter, (u16)(mem_u16(meter) + (s8)rec->move_params[28]));  // +0x3A8
    if (mem_s16(meter) < 30)
        mem_w16(meter, 30);
    if (mem_s16(meter) >= 201)
        mem_w16(meter, 200);
    meter = A_COMBO_METER + 2u * (u32)(s32)(s8)d->slot;
    mem_w16(meter, (u16)(mem_u16(meter) + (s8)rec->move_params[29]));  // +0x3A9
    if (mem_s16(meter) < 30)
        mem_w16(meter, 30);
    if (mem_s16(meter) >= 201)
        mem_w16(meter, 200);
    return (s16)sum;
}

// N64 0x800BF2FC: the health recovery uses: health_max while flags_lo 0x80000 (special), else health.
// No Mercy: wrestler_health_eff (0x8011CD3C). The test is flags_lo 0x80000 (No Mercy: flags_ee
// FinisherMode); returns s16.
s16 wrestler_health_eff(Wrestler *w) {
    if (w->flags_lo & flags_lo::FinisherMode)  // flags_hi & 0 is also tested
        return w->health_max;
    return w->health;
}

// N64 0x800C4A2C: the body of state 0x16, a strike off the corner: placed at the corner, move 173, turned,
// then the hit test (kind 1) and the recovery check every frame after.
// No Mercy: state_1A_corner_rebound_strike (0x80122B6C). Move 173 (not 207), set with wrestler_set_move,
// anim_style(w, 0), move_stat_count(w, 0) and move_use_count; the position comes from the table at
// 0x800E3C70 (x, z by dir); the turn's angle table is picked by the animation (6223 / 6224: 0x800E3CB0,
// else 0x800E3CC0), not by a move flag; the hit is strike_land(w, target, 8); steps 2 and 3 end with
// flags_hi 0x800 for animation 6223 and wrestler_to_recover, not move_event.
// - Step 0: placed at corner dir, the move and its animation (mode 2).
// - Step 1: turned toward the corner's angle (341 a frame).
// - Step 2: the slot's frame bit cleared, the hit test; on a hit step 3 and strike_land.
// - Steps 2-3: flags_hi 0x800 while animation 6223, then wrestler_to_recover.
void state_16_corner_rebound_strike_body() {
    Wrestler *w = g_cur_wrestler;  // read from the second copy (0x800FAF5C)
    switch (w->state_step) {
    case 0:
        // 0x800E3C70: f32 (x, z) per corner.
        w->pos.x = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir);
        w->pos.z = mem_f32(A_CORNER_SPOTS_Z + 8u * (u32)(s32)w->dir);
        wrestler_start_move(w, (s8)w->slot, 173);
        wrestler_set_anim(w, anim_style(w, 0), 2);
        move_stat_count(w, 0);
        move_use_count(w);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 1: {
        // 0x800E3CB0 / 0x800E3CC0: s32 angle per corner (two tables).
        u32 angle_table = ((u32)(u16)w->anim_id - 6223u < 2) ? A_CORNER_OUT_ANGLES : A_CORNER_IN_ANGLES;
        if (wrestler_turn_toward(w, mem_s32(angle_table + 4u * (u32)(s32)w->dir), 341, 0))
            w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 2: {
        // 0x800FABD8: u32, the frame's bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot (A_SLOT_BITS).
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)(s32)(s8)g_cur_slot));
        s8 target = (s8)strike_hit_test(w, 1);
        if (target != -1) {
            w->state_step = (s16)(w->state_step + 1);
            if ((u32)(s32)target >= 4) RV_UNDECOMPILED("state_16_corner_rebound_strike_body: target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], 8);
        }
        break;
    }
    case 3:
        break;
    default:
        return;
    }
    if (w->anim_id == 6223)
        w->flags_hi |= flags_hi::Airborne;  // flags_lo | 0
    wrestler_to_recover(w);
}

}  // namespace revenge
