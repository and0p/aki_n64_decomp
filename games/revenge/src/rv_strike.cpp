// rv_strike.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_strike.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800A156C: state 0x1E, the A / B action start: a wrapper that calls the body (state_1E_strike_body,
// 0x800C5440) and returns.
// No Mercy: state_22_strike (0x80123288). The No Mercy handler is the body itself; here the handler only
// calls the body, which is a separate function (below).
void state_1E_strike() {
    state_1E_strike_body();
}

// N64 0x800A297C: state 0x2E, off balance after an animation that ends in end pose 2.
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
// - The R test is buttons 0x10 with match_play_stopped (No Mercy's match_play_stopped).
// - Step 2 ends in state 1; step 3 plays 3776 (not 12105).
// - Step 4 waits for the animation's end, then wrestler_set_generic_move(w, 2), apply_damage(w, w, w),
//   anim_end_apply and the settle state 0x2B (No Mercy: move_event 71).
// - Every frame: the slide (4.0), bounds (1.0, joints 2).
// - Step 0: the block pose (anim_pick kind 2), count_timer 0.
// - Step 1: turns toward the opponent and counts up (cap 100); after 5 frames, releasing R (or the
//   match being decided) plays the release pose (kind 1), count_timer 100.
// - Step 2: turns and after 106 goes to state 1.
// - Step 3: a dive caught (3776; set by dive_counter).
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
        if ((g_cur_buttons & btn::R) && (u8)match_play_stopped() == 0)  // R held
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

// N64 0x800A9208: whether w's animation is in the list of lying animations at 0x800E3270 (s16, 0 ended).
// - When it is: *angle (if given) gets its facing plus the s32 at anim_player +0..3; returns 1.
// - Else: *angle (if given) gets its facing; returns 0.
// No Mercy: lying_anim_check (0x801301F4). No difference found beyond the list's address (the s32 at
// +0x368 is anim_player[0..3], read as one word) and the s16 list index.
s32 lying_anim_check(Wrestler *w, s32 *angle) {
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
        s8 own_level = (s8)(mem_s8(w->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
        s8 opp_level = (s8)(mem_s8(o->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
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
        s32 divisor = 15 - mem_s8(o->attrs + offsetof(WrestlerAttrs, bleed_tendency)) - (s8)w->move_params[7] - spirit / 30;
        chance = (s16)(s32)(1.0 / (f64)(f32)(s16)divisor * 1000.0);
        break;
    }
    case 5:
        chance = (s16)(s32)mem_f32(0x800E38B4 + 4 * (s32)(s8)w->move_params[8]);
        break;
    case 6: {
        // 0x800F9B68: s16 per slot (No Mercy's tko_count?); 0x800E38CC: u16 per attrs +28 value.
        s32 divisor = mem_u16(0x800E38CC + 2 * (s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, tko_save))) +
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
        chance = (s16)(s32)(1.0 / (f64)(f32)(3 - mem_s8(w->attrs + offsetof(WrestlerAttrs, weapon_luck))) * 1000.0);
        break;
    case 11: {
        if (w->flags_lo & flags_lo::FinisherMode) {
            chance = 1000;
            break;
        }
        s8 opp_level = (s8)(mem_s8(o->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
        s8 own_level = (s8)(mem_s8(w->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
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
// - Kind 3 (weapon): same place, bodies within 180, then weapon_mid_point's point (its y holds the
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
                // both in the same place (flags_hi mask 0)
                if ((w->flags_lo & target->flags_lo) & (flags_lo::InRing | flags_lo::OnFloor))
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
                    // weapon_mid_point writes x, the reach (in y) and z of the weapon's point.
                    weapon_mid_point(w, (Vec3 *)&tip);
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
// - Bleeding: no rule test, only the defender's flags_hi 0x04 (already bled: not cut again) and the move's
//   bleed byte (+0x393), chance_roll kind 4, no partner / self / first-blood tests.
// - The TKO roll needs the rule bit g_match_rules 0x10000 and the move's byte +0x394, the defender not
//   flags_lo 0x80080 and its effective health below 25, chance_roll(att, null, 5); the extra bits are
//   0x20 (attacker's partner is the defender), 0x40 (attacker flags_lo 0x80000), 0x80 (attacker not
//   flags_lo 0x200).
// - Bleeding (2) picks state 0x2A over 0x29; how 2 tests the end pose against 7, not 20.
// Copies two of the attacker's move parameters into the defender, rolls both, and on either result sets
// the defender's aftermath bits (+0x35) and state 0x29 (TKO stagger) or 0x2A. Returns 1 when it did,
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
    d->fall_move = (s16)(u16)(att->move_params[2] << 8 | att->move_params[3]);
    d->tko_flags = 0;
    // The attacker's move parameter +0x3A4, read with lbu and sign-extended, stored as a halfword.
    d->fall_move_param = (s16)(s8)att->move_params[24];
    u32 bits = 0;
    if (!(d->flags_hi & flags_hi::Bled) && (s8)att->move_params[7] != 0) {  // +0x393: the move's bleed class
        bits = chance_roll(att, d, 4) ? (u32)tko_flags::Bleeding : 0;
    }
    // The rule word is read as its upper halfword (lhu 0x8007F0A0) & 1.
    // +0x394: the move's TKO class
    if (((u16)(g_match_rules >> 16) & (match_rules::Tko >> 16)) && (s8)att->move_params[8] != 0 &&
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
    // 0x2A / 0x29
    wrestler_set_state_free_now(d, (bits & tko_flags::Bleeding) ? state::BleedingStagger : state::TechnicalKnockoutStagger);
    return 1;
}

// N64 0x800C5440: the A / B strike start (body of Revenge's state 0x1E, state_1E_strike).
// No Mercy: state_22_strike (0x80123288). Much simpler:
// - No press-kind decoding, no grapple attempt, no apron, cage, raised-place or upside-down corner targets.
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
                    wrestler_set_state_now(g_cur_wrestler, state::StrikeAtRunner);  // 0x20 strike_runner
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
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 3);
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
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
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
// - From the front, bit 0x10000000 overrides the others and picks 4219-4224 by w's own hit reaction style
//   (attrs +0x1E) 1-6, else 4169. From behind: 4170 / 4172 / 4174.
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
    // attrs holds an N64 address: the wrestler's header record; +0x1E its hit reaction style (u8).
    switch ((s8)(mem_u8(w->attrs + offsetof(WrestlerAttrs, hit_anim_style)) - 1)) {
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
// No Mercy: input_b (0x8013E4C4).
// - Takes (w, o, buttons, rec), no context. Also clears flags_hi 0x1000000 on B.
// - The places are flags_lo 0x40 / 0x100 (no raised places, no cage).
// - The distances are the record's distance against body_radius_toward(o) + 100 / + 120 (no
//   body_in_reach); the downed test is the opponent's flags_lo 0x400000; the facing is
//   compared with the record's angle.
// - The hold target is flags_hi 0x2000 without 0x4000000 (no stay_flags / action_flags pair).
// - The down attack is 36 with flags_hi 0x10000 else 85; break-up 37; the strike 30, with flags_hi 0x200
//   from the taunt (23). No cage-wall case.
// - Clears flags_hi 0x200; without B 0; clears flags_hi 0x1000000.
// - In the ring or on the floor (flags_lo 0x140), sharing the place: a downed opponent (flags_lo
//   0x400000) within body_radius_toward + 100: lying_anim_check, then faced within 341: 0x24 / 0x55.
// - Sharing the place, an opponent with flags_hi 0x2000 and not 0x4000000 within + 120, faced within
//   512: 0x25.
// - Else 0x1E (flags_hi 0x200 when from the taunt 0x17).
// - Not there: on the apron (flags_lo 0x80) apron_strike_start, 1; else 0.
s32 input_b(Wrestler *w, Wrestler *o, u16 buttons, u32 rec) {
    w->flags_hi &= ~flags_hi::FromTaunt;
    if (!(buttons & btn::B))
        return 0;
    w->flags_hi &= ~flags_hi::StrikeFromA;
    if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) {
        if ((w->flags_lo & o->flags_lo) & (flags_lo::InRing | flags_lo::OnFloor)) {
            f64 distance = (f64)mem_f32(rec + 4);
            if (distance < (f64)body_radius_toward(&o->point_120, &w->point_120, o->facing) + 100.0) {  // 0x800E76B0
                if (o->flags_lo & flags_lo::Down) {  // down
                    lying_anim_check(o, nullptr);
                    if (abs_i(angle_diff(w->facing, mem_s32(rec + 12))) < 341) {
                        // 0x24 / 0x55
                        wrestler_set_state_now(w, (w->flags_hi & flags_hi::HoldingWeapon) ? state::WeaponGroundAttack : state::BareHandedGroundAttack);
                        return 1;
                    }
                }
            }
        }
        u32 shared_place = w->flags_lo & o->flags_lo;
        if ((shared_place & flags_lo::InRing) || (shared_place & flags_lo::OnFloor)) {
            if ((o->flags_hi & flags_hi::Holding) && !(o->flags_hi & flags_hi::RearHold)) {
                f64 distance = (f64)mem_f32(rec + 4);
                // 0x800E76B8
                if (distance < (f64)body_radius_toward(&o->point_120, &w->point_120, o->facing) + 120.0) {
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
// only calls the body, which is a separate function (below).
void state_1B_apron_strike_into_ring() {
    state_1B_apron_strike_into_ring_body();
}

// N64 0x800A164C: state 0x29, the TKO stagger: the fall, a lying count, and either getting up
// (to the settle state 0x2B) or staying down (the TKO).
// No Mercy: state_2E_tko_check (0x800E7778), the same eight steps. Here step 0 clears the spirit, the fall does not
// depend on the strike, and the floor / not legal / match decided cases all set +0x35 bit 0x10.
// World Tour: state_25_technical_knockout_stagger (0x800AB260).
// - Every frame: bounds (2.0, joints 0xFFFFE).
// - Step 0: spirit 0. With +0x35 bit 0x08 straight to step 2 (flags_lo 0x10000000); else the fall
//   4190 (+0x35 bit 0x04), 4187 (flags_lo 0x8000000) or 4186, mode 3.
// - Step 1: at the animation's end, its last frame, the lying check, flags_lo 0x10000000.
// - Step 2: flags_hi 0x10, the end pose's animation from the table at 0x800E3262 (mode 1).
// - Step 3: 4191 / 4192 (flags_lo 0x200000), mode 6.
// - Step 4: at the animation's end 4197 / 4198 (mode 6), the slot's counter at 0x800F9B68 + 1,
//   count_timer 0, scratch_flags bit 0 (with +0x35 bit 0x40 only on a 500 chance).
// - Step 5: with scratch_flags bit 0, a press of 0xC030 and chance_roll kind 6 sets +0x35 bit 0x10. After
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
                w->scratch_flags |= 1;
        } else {
            w->scratch_flags |= 1;
        }
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 5: {
        if ((w->scratch_flags & 1) && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R)) && chance_roll(w, nullptr, 6))
            w->tko_flags |= tko_flags::StayedIn;
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 61)
            return;
        // The asm reads the high halfword of g_match_rules (lhu 0x8007F0A0) and tests 0x100.
        if ((w->flags_lo & flags_lo::OnFloor) && !(g_match_rules & match_rules::FallsCountAnywhere))
            w->tko_flags |= tko_flags::StayedIn;
        if (!(w->flags_lo & flags_lo::Legal))
            w->tko_flags |= tko_flags::StayedIn;
        if (match_play_stopped())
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
// - The damage is apply_damage(rec_c, rec_c, w) when hit_flags bit 31 is clear.
// - The animation is 4158 / 4160 / 4162 by hit_flags 0x10000000 / 0x20000000 / 0x40000000 (the last set
//   wins), + 1 for hit_flags 0x1000.
// - No wall sound, no cage wall, no draping chance; the corner test is nearest_corner's side and the
//   angle table at 0x800E3CC0, within 768.
// - The end is anim_end_apply and wrestler_settle_pose instead of move_event.
// - Step 0: the damage and the stagger animation (mode 3).
// - Step 1: the timed press (kind 1), the slide (4.0), the bounds (2.0, joints 0xFFFFE). Against a wall
//   with flags_lo 0x40: within 11 frames, if knockdown_dir_from_zone passes, over the ropes (0x62); else the side from
//   nearest_corner into dir, and facing within 768 of its angle at a free corner, the corner slump
//   (0x14) with run_flags 0. Else at the animation's end its last frame and wrestler_settle_pose.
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
                    w->run_flags = 0;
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
// 0x40000000, the last set wins (No Mercy: anim_pick 3 always); the damage is wrestler_set_generic_move(w, 3) and
// apply_damage(w, w, w) (No Mercy: generic move 3, hit_move_copy, spirit_exchange); steps 0 and 2 are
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
        spirit_att += mem_s8(att->attrs + offsetof(WrestlerAttrs, bled_spirit));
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
// No Mercy: wrestler_health_eff (0x8011CD3C). The test is flags_lo 0x80000 (No Mercy: meter_flags
// FinisherMode); returns s16.
s16 wrestler_health_eff(Wrestler *w) {
    if (w->flags_lo & flags_lo::FinisherMode)  // flags_hi & 0 is also tested
        return w->health_max;
    return w->health;
}

// N64 0x800C4A2C: the body of state 0x16, a strike off the corner: placed at the corner, move 173, turned,
// then the hit test (kind 1) and the recovery check every frame after.
// No Mercy: state_1A_corner_rebound_strike (0x80122B6C). Move 173 (not 207), set with wrestler_start_move,
// move_anim_id(w, 0), move_stat_count(w, 0) and move_use_count; the position comes from the table at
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
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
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
            // the original does not check
            if ((u32)(s32)target >= 4) RV_UNDECOMPILED("state_16_corner_rebound_strike_body: target slot out of range");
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

// N64 0x8009F73C: handler of state 0x07 (running attack): calls its body.
// No Mercy: state_07_running_shoulder_block (0x80122D24).
void state_07_running_shoulder_block() {
    state_07_running_shoulder_block_body();
}

// N64 0x800A0194: state 0x16: calls its body, state_16_corner_rebound_strike_body (0x800C4A2C).
// No Mercy: state_1A_corner_rebound_strike (0x80122B6C).
void state_16_corner_rebound_strike() {
    state_16_corner_rebound_strike_body();
}

// N64 0x800A1588: state 0x1F (strong strike by name): calls its body, state_1F_strong_strike_body
// (0x800C5A28).
// No Mercy: state_23_strong_strike (0x801237A4).
void state_1F_strong_strike() {
    state_1F_strong_strike_body();
}

// N64 0x800A15A4: state 0x20 (strike a runner by name): calls its body, state_20_strike_at_runner_body
// (0x800C5D48).
// No Mercy: state_24 (0x8012394C).
void state_20_strike_at_runner() {
    state_20_strike_at_runner_body();
}

// N64 0x800A1614: handler of state 0x27; only calls its body, state_27_strike_at_opponent_slumped_in_corner_body.
// No Mercy: state_2B (0x801244C0).
void state_27_strike_at_opponent_slumped_in_corner() {
    state_27_strike_at_opponent_slumped_in_corner_body();
}

// N64 0x800A1630: handler of state 0x28; only calls its body, state_28_knocked_down_body.
// No Mercy: state_2D_knocked_down (0x80124AE4).
void state_28_knocked_down() {
    state_28_knocked_down_body();
}

// N64 0x800A6E44: puts `w` in `state_w` and `o` in `state_o` at once as a linked pair.
// - Both get step, counter and state_flags 0, flags_hi 0x108 cleared and 0x10 set, flags_lo 0x10000000 cleared,
//   input_apron_dpad(.., 0, 0, 0), pair_slot / pair_slot2 -1 and flags_lo 0x40000000 cleared.
// - pair_link_clear_others then unlinks any wrestler whose pair_slot / pair_slot2 named either of them.
// - Then the link: w flags_lo 0x60000000, o 0x20000000 (both flags_hi 0x10); w->pair_slot = o,
//   w->pair_other -1, the two opponents each other, o->pair_other = w.
// No Mercy: wrestler_pair_set_state_move (0x800EB77C).
void wrestler_pair_set_state_move(Wrestler *w, s32 state_w, Wrestler *o, s32 state_o) {
    w->state = (s16)state_w;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->flags_hi = (w->flags_hi & (u32)~(flags_hi::PushingDazed | flags_hi::RunStrikeCamera)) | flags_hi::Busy;
    w->flags_lo = (w->flags_lo & (u32)~flags_lo::RunAgain) | 0;
    input_apron_dpad(w, 0, 0, 0);
    w->pair_slot = -1;
    w->pair_slot2 = -1;
    w->flags_hi &= 0xFFFFFFFF;  // ? a 64-bit mask's high word: a no-op load/and/store
    w->flags_lo &= (u32)~flags_lo::PairLeader;

    o->state = (s16)state_o;
    o->state_step = 0;
    o->scratch_flags = 0;
    o->state_flags = 0;
    o->flags_hi = (o->flags_hi & (u32)~(flags_hi::PushingDazed | flags_hi::RunStrikeCamera)) | flags_hi::Busy;
    o->flags_lo = (o->flags_lo & (u32)~flags_lo::RunAgain) | 0;
    input_apron_dpad(o, 0, 0, 0);
    o->pair_slot = -1;
    o->pair_slot2 = -1;
    o->flags_hi &= 0xFFFFFFFF;  // ? a 64-bit mask's high word: a no-op load/and/store
    o->flags_lo &= (u32)~flags_lo::PairLeader;

    pair_link_clear_others(w);
    pair_link_clear_others(o);

    w->flags_hi |= flags_hi::Busy;
    w->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
    o->flags_hi |= flags_hi::Busy;
    o->flags_lo |= flags_lo::Updated;
    w->pair_slot = (s8)o->slot;
    w->pair_other = -1;
    w->opponent = (s8)o->slot;
    o->opponent = (s8)w->slot;
    o->pair_other = (s8)w->slot;
}

// N64 0x800A700C: unlinks w from every wrestler in the match: each record (s16 +0x02 not -1) whose pair_slot or
// pair_slot2 is w's slot gets it set to -1 and flags_lo bit 0x40000000 cleared (flags_hi is ANDed with all ones).
// No Mercy: pair_link_clear_others (0x800EB8B0).
void pair_link_clear_others(Wrestler *w) {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // ? the record is not in the match
            continue;
        if (other->pair_slot == (s8)w->slot) {
            u32 high_word = other->flags_hi;
            u32 low_word = other->flags_lo;
            other->pair_slot = -1;
            other->flags_hi = high_word & 0xFFFFFFFFu;
            other->flags_lo = low_word & (u32)~flags_lo::PairLeader;
        }
        if (other->pair_slot2 == (s8)w->slot) {
            u32 high_word = other->flags_hi;
            u32 low_word = other->flags_lo;
            other->pair_slot2 = -1;
            other->flags_hi = high_word & 0xFFFFFFFFu;
            other->flags_lo = low_word & (u32)~flags_lo::PairLeader;
        }
    }
}

// N64 0x800A7C40: sets w's current move: move_slot (+0x384) and move_num, unpacks the move's 24-byte
// record (0x80075478 + move_slot * 6704 + move * 24) into move_params / move, and for moves below 239 sets
// flags_hi 0x40000000 from the move's flag 0x8000 (clears it otherwise).
// No Mercy: wrestler_start_move (0x800EC698).
void wrestler_start_move(Wrestler *w, s8 slot, s16 move) {
    w->move_slot = slot;  // sb / lb
    s32 moveset = w->move_slot;
    w->move_num = move;
    // 0x80075478: the move records, 6704 bytes per moveset slot, 24 per move
    move_record_unpack(w->move_params, A_MOVESETS + (u32)(moveset * 6704) + (u32)((s32)move * 24));
    if (move < 239) {
        if (w->move & 0x8000)
            w->flags_hi = w->flags_hi | flags_hi::FavouriteMove;  // flags_lo | 0
        else
            w->flags_hi = w->flags_hi & (u32)~flags_hi::FavouriteMove;  // flags_lo & 0xFFFFFFFF
    }
}

// N64 0x800A8D8C: puts a wrestler down after a move: with +0x36E 5, state 20 (0x14) at step 2; otherwise
// copies the end pose (+0x36F) to end_pose and picks the down state by it, rerun this frame.
// - Pose 0 / 1: the current wrestler's flags_hi 0x800000 set, state 43 (0x2B).
// - Pose 2: state 46 (0x2E); 3: state 45 (0x2D); 4 / 5: state 1; 6 and above 32 (or negative): nothing.
// - Pose 7-32: lying; odd clears flags_lo 0x200000 (face down), even sets it; state 44 (0x2C).
// No Mercy: wrestler_settle_pose (0x800ED6E8).
void wrestler_settle_pose(Wrestler *w) {
    if (w->anim_player[6] == 5) {  // +0x36E
        wrestler_set_state(w, state::SlumpedInCorner);  // inlined in the original
        w->state_step = 2;
        return;
    }
    u8 pose = w->anim_player[7];  // +0x36F: the end pose
    w->end_pose = pose;
    s32 signed_pose = (s8)pose;
    if ((u32)signed_pose >= 33)
        return;
    switch (signed_pose) {  // jump table 0x800E4B60
        case 0:
        case 1:
            g_cur_wrestler->flags_hi |= flags_hi::SettleGetUp;  // read through 0x800FAF5C
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // inlined in the original
            break;
        case 2:
            wrestler_set_state_now(w, state::OffBalance);
            break;
        case 3:
            wrestler_set_state_now(w, state::Dazed);
            break;
        case 4:
        case 5:
            wrestler_set_state_now(w, state::Standing);
            break;
        case 6:
            break;
        default:  // 7 .. 32
            if (signed_pose & 1)
                w->flags_lo &= (u32)~flags_lo::FaceDown;  // face down off (high word and -1)
            else
                w->flags_lo |= flags_lo::FaceDown;  // face down
            wrestler_set_state_now(w, state::LyingDown);
            break;
    }
}

// N64 0x800AD2C4: picks the strike combo's next move from the stored input word and sets it (with
// move_stat_count(w, 0) after).
// - grapple_flags 0x200001 both (SPECIAL with the finish input): grapple_flags 0x80000, the own slot's move 58.
// - SPECIAL with A+B: grapple_flags 0x80000, the opponent slot's move 60.
// - A: grapple_flags 0x80000; Up (0x800) 23, else Down (0x400) 28, else 18; the own slot.
// - B: 33, Up 38, Down 43, 0x200 48, 0x100 53 (the last tested wins); kept at 0x800EB458 per slot and set; a
//   move with flag 0x80000 sets grapple_flags 0x400000 and stays; else on the last hit (hits_left 1) 2 is added and the
//   move set again.
void strike_combo_next_move(Wrestler *w, Wrestler *o, u16 input, s16 hits_left) {
    u32 flags = w->grapple_flags;
    if ((flags & (grapple_flags::FinisherCalled | grapple_flags::FinisherMode)) == (grapple_flags::FinisherCalled | grapple_flags::FinisherMode)) {
        w->grapple_flags = flags | grapple_flags::ExchangeFinish;
        wrestler_start_move(w, (s8)w->slot, 58);
        move_stat_count(w, 0);
        return;
    }
    if ((flags & grapple_flags::FinisherMode) && (input & (btn::A | btn::B)) == (btn::A | btn::B)) {
        w->grapple_flags = flags | grapple_flags::ExchangeFinish;
        wrestler_start_move(w, (s8)o->slot, 60);
        move_stat_count(w, 0);
        return;
    }
    s32 move;
    if (input & btn::A) {  // A: the finishing grapple
        w->grapple_flags |= grapple_flags::ExchangeFinish;
        if (input & btn::DUp)
            move = 23;
        else if (input & btn::DDown)
            move = 28;
        else
            move = 18;
    } else {  // B: the next hit
        move = 33;
        if (input & btn::DUp)
            move = 38;
        if (input & btn::DDown)
            move = 43;
        if (input & btn::DLeft)
            move = 48;
        if (input & btn::DRight)
            move = 53;
        mem_w16(0x800EB458u + (u32)((s32)(s8)w->slot * 2), (u16)move);
        wrestler_start_move(w, (s8)w->slot, (s16)move);
        if (w->move & 0x80000) {
            w->grapple_flags |= grapple_flags::ExchangeLastBlow;
            move_stat_count(w, 0);
            return;
        }
        if (hits_left == 1)
            move += 2;
    }
    wrestler_start_move(w, (s8)w->slot, (s16)move);
    move_stat_count(w, 0);
}

// N64 0x800AD454: the defender's counter during a strike combo.
// - Needs: the two frames before the attacker's hit frame (anim_player[9]), a move with flag 0x01, the defender
//   not a noncombatant (flags_lo 0x09 clear) pressing R (0x10), and a 250 chance against a SPECIAL attacker.
// - Then sets state_flags 0x02 and the counter move, both in the attacker's slot: the attacker's move_num + 1
//   while hits are left or with his grapple_flags 0x400000, else move_anim_offset - 2.
void strike_combo_counter(Wrestler *att, Wrestler *def, u16 buttons, u16 pressed) {
    (void)buttons;  // passed, not read
    s32 hit_frame = att->anim_player[9];  // +0x371, lbu
    s16 frame = att->anim_frame;
    if (frame < hit_frame - 2)
        return;
    if (!(frame < hit_frame))
        return;
    if (!(att->move & 0x1))
        return;
    // 64-bit flag test: the flags_hi half is masked with 0.
    if (def->flags_lo & flags_lo::Noncombatant)
        return;
    if (!(pressed & btn::R))
        return;
    if (att->grapple_flags & grapple_flags::FinisherMode) {
        if (chance_check(250) == 0)
            return;
    }
    def->state_flags |= 0x2;
    if (mem_s16(A_COMBO_HITS_LEFT + (u32)((s32)(s8)att->slot * 2)) != 0 || (att->grapple_flags & grapple_flags::ExchangeLastBlow)) {
        wrestler_start_move(def, (s8)att->slot, (s16)(att->move_num + 1));
        return;
    }
    s16 anim_offset = move_anim_offset(att, def);
    wrestler_start_move(def, (s8)att->slot, (s16)(anim_offset - 2));
}

// N64 0x800AD574: the defender's reversal of the combo's last move.
// - Needs: not moves 58 / 60, a move with flag 0x01, the defender not a noncombatant (flags_lo 0x09 clear), not a
//   attacker in finisher mode against a defender not in it (flags_lo 0x80000), once only (flags_lo 0x04000000), and
//   A / B / 0x30 pressed.
// - chance_roll(kind 1) passing sets flags_lo 0x01000000 and the reversal move in the attacker's slot.
// - flags_lo 0x04000000 is set after any try.
void strike_combo_reversal(Wrestler *att, Wrestler *def, u16 pressed) {
    s16 move = att->move_num;
    if (!((move != 0x3A) & (move != 0x3C)))
        return;
    if (!(att->move & 0x1))
        return;
    // 64-bit flag tests: the flags_hi halves are masked with 0.
    if (def->flags_lo & flags_lo::Noncombatant)
        return;
    if ((att->flags_lo & flags_lo::FinisherMode) && !(def->flags_lo & flags_lo::FinisherMode))
        return;
    if (def->flags_lo & flags_lo::ReversalTried)
        return;
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))
        return;
    if ((u8)chance_roll(def, att, 1) != 0) {
        def->flags_lo |= flags_lo::MoveReversal;
        wrestler_start_move(def, (s8)att->slot, move_anim_offset(att, def));
    }
    def->flags_lo |= flags_lo::ReversalTried;
}

// N64 0x800BF254: clears the slot's s16 countdown at 0x800EB4B8 (the one hit_flash_tick runs), by the
// signed slot byte.
// No Mercy: hit_flash (0x8011CCF0). Medium confidence.
void hit_flash_clear(s8 slot) {
    mem_w16(A_HIT_FLASH_TIMER + 2u * (u32)(s32)slot, 0);
}

// N64 0x800BF26C: clears flags_hi 0x10000000 and counts the slot's s16 at 0x800EB4B8 down by one; while it stays
// at 0 or above the bit is set again, and once it goes below 0 it is held at 0.
// No Mercy: hit_flash (0x8011CCF0).
void hit_flash_tick(Wrestler *w) {
    w->flags_hi &= ~(u32)flags_hi::HitFlash;
    u32 timer_addr = A_HIT_FLASH_TIMER + 2u * (u32)(s32)(s8)w->slot;  // s16 per slot
    u16 left = (u16)(mem_u16(timer_addr) - 1);
    mem_w16(timer_addr, left);
    if ((s16)left < 0)
        mem_w16(A_HIT_FLASH_TIMER + 2u * (u32)(s32)(s8)w->slot, 0);
    else
        w->flags_hi |= flags_hi::HitFlash;
}

// N64 0x800C2634: whether a wrestler knocked or whipped into the ropes goes over them. `dpad` is not the held pad:
// it is the sides keep_in_bounds pushed him off, as d-pad bits.
// - The side (0..3) comes as in dpad_to_side_any: a diagonal 0x900 / 0x500 / 0x600 / 0xA00, moved on to the next
//   side when |angle_diff(that side's angle, facing)| is 513..1535; a straight 0x800 / 0x100 / 0x400 / 0x200.
// - With hit_flags bit 0x1000 the side must be within 226 of the facing, without it at least 1821 from it.
// - On success dir = the side and it returns 1; else 0 (dir untouched).
// No Mercy: knockdown_dir_from_zone (0x801202F4).
u8 knockdown_dir_from_zone(Wrestler *w, u16 dpad) {
    // ? s1 is not set before use: when dpad matches none of the listed values the original uses the caller's s1
    // (only cleared on 0x900 / 0x800). The decomp starts at 0. Reachable: keep_in_bounds can tag the side bits
    // with 0x2000 (0x800D31FC), and run_step passes those bits on (its caller s1 is the wrestler pointer, so the
    // original would index 0x800E3C90 and store dir from the pointer's low half). Not reproduced.
    s32 side = 0;
    if ((s16)dpad_diagonal_quadrant(dpad) != -1) {
        if (dpad == (btn::DUp | btn::DRight))
            side = 0;
        if (dpad == (btn::DDown | btn::DRight))
            side = 1;
        if (dpad == (btn::DDown | btn::DLeft))
            side = 2;
        if (dpad == (btn::DUp | btn::DLeft))
            side = 3;
        // 0x800E3C90: s32 angle per side.
        s32 gap = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + (u32)((s32)(s16)side * 4)), w->facing));
        if ((u32)(gap - 513) < 1023u)
            side = (side + 1) & 3;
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
    s32 gap = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + (u32)((s32)(s16)side * 4)), w->facing));
    u32 need_near_facing = (w->hit_flags >> 12) & 1;
    if (need_near_facing & (u32)(gap < 227)) {
        w->dir = (s16)side;
        return 1;
    }
    if ((need_near_facing ^ 1) & (u32)!(gap < 1821)) {
        w->dir = (s16)side;
        return 1;
    }
    return 0;
}

// N64 0x800C2B8C: refreshes a wrestler's 19 joint radii (f32 at 0x800FADE0 + 92 x slot, entries 1-19): half the
// larger of the joint's x and z extents (model block 0x80070C40 + 2852 x slot, 124-byte joint records, +0x30 - +0x3C
// and +0x38 - +0x44), scaled by the f32 table at 0x800E3AC0.
// No Mercy: wrestler_bbox (0x80120560).
void wrestler_bbox(Wrestler *w) {
    s32 slot = (s8)w->slot;
    u32 radii = A_JOINT_RADIUS + 92u * (u32)slot;  // f32[23] per slot
    for (s16 j = 1; j < 20; j++) {
        u32 joint = A_MODELS + 2852u * (u32)slot + 124u * (u32)(s32)j;
        f32 extent_x = absf(mem_f32(joint + 0x30) - mem_f32(joint + 0x3C));
        f32 extent_z = absf(mem_f32(joint + 0x38) - mem_f32(joint + 0x44));
        f64 larger;
        if (extent_z < extent_x)  // c.lt.s
            larger = (f64)extent_x;
        else
            larger = (f64)extent_z;
        mem_wf32(radii + 4u * (u32)(s32)j, (f32)(larger * 0.5));  // f64 0.5 at 0x800E5920
        f32 scaled = mem_f32(radii + 4u * (u32)(s32)j) * mem_f32(0x800E3AC0u + 4u * (u32)(s32)j);
        mem_wf32(radii + 4u * (u32)(s32)j, scaled);
    }
}

// N64 0x800C357C: fills out[0..3] with the slots a strike of `kind` can target (-1 for none): each other slot
// with a wrestler (+0x02 != -1) that is in the kind's state, or whose flags_hi has none of the kind's exclude
// bits, flags_lo none of its exclude bits, and the flags have one of its require bits; kind 0 skips the partner.
// Then the opponent, when listed, is swapped to out[0].
// - Kind 0 by grapple_flags: 0x4: exclude hi 0x6030 / lo 0x80, require lo 0x100000; 0x10: exclude 0x30 / 0x180,
//   require any lo; else exclude 0x30 / (flags_lo 0x40 ? 0x100 : 0), require any lo, or state 70.
// - Kinds 5, 8, 9, 12 by anim_frame against the bytes +0x370 / +0x371: inside [+0x370, +0x371) as kind 1;
//   at +0x371 as kind 2; otherwise none (returns with out all -1).
// - Kind 20: exclude hi 0x04000050, require hi 0x6000.
// No Mercy: hit_candidates (0x80120D98).
void hit_candidates(Wrestler *w, s16 kind, s8 *out) {
    for (s8 i = 0; i < 4; i++)
        out[i] = -1;
    u32 excl_hi, excl_lo, need_hi, need_lo;
    s16 want_state;
    switch (kind) {
    case 0:
        if (w->grapple_flags & grapple_flags::Grab) {
            excl_hi = 0x6030;
            excl_lo = flags_lo::OnApron;
            need_hi = 0;
            need_lo = flags_lo::Running;
            want_state = -1;
        } else if (w->grapple_flags & grapple_flags::FromApron) {
            excl_hi = 0x30;
            excl_lo = flags_lo::OnApron | flags_lo::OnFloor;
            need_hi = 0;
            need_lo = 0xFFFFFFFFu;
            want_state = -1;
        } else {
            excl_hi = 0x30;
            if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::InRing))
                excl_lo = flags_lo::OnFloor;
            else
                excl_lo = 0;
            need_hi = 0;
            need_lo = 0xFFFFFFFFu;
            want_state = state::LockupDefender;
        }
        break;
    case 1:
    case 3:
    case 10:
    case 13:
    case 21:
        excl_hi = flags_hi::Busy | flags_hi::Aerial;
        excl_lo = flags_lo::Down;
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 2:
    case 4:
    case 6:
    case 7:
    case 11:
    case 14:
        excl_hi = flags_hi::Busy | flags_hi::Aerial;
        excl_lo = 0;
        need_hi = 0;
        need_lo = flags_lo::Down;
        want_state = -1;
        break;
    case 5:
    case 8:
    case 9:
    case 12: {
        s16 frame = w->anim_frame;
        // +0x370 / +0x371: u8 bytes inside anim_player (the strike's active frame window?).
        if (!(frame < (s32)w->anim_player[8]) && frame < (s32)w->anim_player[9]) {
            excl_hi = flags_hi::Busy | flags_hi::Aerial;
            excl_lo = flags_lo::Down;
            need_hi = 0;
            need_lo = 0xFFFFFFFFu;
            want_state = -1;
        } else {
            if (frame != (s32)w->anim_player[9])
                return;
            excl_hi = flags_hi::Busy | flags_hi::Aerial;
            excl_lo = 0;
            need_hi = 0;
            need_lo = flags_lo::Down;
            want_state = -1;
        }
        break;
    }
    case 15:
    case 16:
        excl_hi = flags_hi::Busy | flags_hi::Aerial;
        excl_lo = 0;
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = state::CarryDefender;
        break;
    case 17:
        excl_hi = flags_hi::Busy | flags_hi::Aerial;
        excl_lo = flags_lo::Down | flags_lo::OnApron | flags_lo::OnFloor;
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 18:
        excl_hi = flags_hi::Busy | flags_hi::Aerial;
        excl_lo = flags_lo::InRing | flags_lo::OnFloor;
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 19:
        excl_hi = flags_hi::Busy | flags_hi::Aerial;
        excl_lo = flags_lo::Down | flags_lo::InRing | flags_lo::OnApron;
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 20:
        excl_hi = flags_hi::RearHold | flags_hi::Aerial | flags_hi::Busy;
        excl_lo = 0;
        need_hi = flags_hi::InHold;
        need_lo = 0;
        want_state = -1;
        break;
    default:
        // ? kind outside 0..21: the original goes on with the mask registers (t0-t3) and the state (v1) unset.
        RV_UNDECOMPILED("hit_candidates: kind outside 0..21 leaves the masks unset");
    }
    s8 n = 0;
    for (s8 j = 0; j < 4; j++) {
        if (j == (s8)w->slot)
            continue;
        Wrestler *other = &g_wrestlers[j];
        if (other->roster_id == -1)  // no wrestler in this slot (the roster word)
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
        if (kind == 0 && j == w->partner)
            continue;
        out[n] = j;
        n++;
    }
    if (out[0] == -1)
        return;
    // The opponent to the front. At most three slots are listed (never w's own), so out[3] stops the scan.
    s8 i = 0;
    while (true) {
        s8 *entry = &out[i];
        if (*entry == w->opponent) {
            if (i != 0) {
                s8 first = out[0];
                out[0] = *entry;
                *entry = first;
            }
            return;
        }
        i++;
        if (out[i] == -1)
            return;
    }
}

// N64 0x800C3A78: applies a strike hit from w to defender d with hit bits `hit_bits` and picks d's reaction:
// blocks, counters and the hit-reaction state 0x28 (with reaction bits in hit_flags) or 0x2F (knocked back).
// - d with flags_hi 0x6000 and not 0x04000000: nothing.
// - w->hits_taken = 0; d->pair_other = w's slot; d->opponent = w's slot unless w's partner is d; d->hit_flags =
//   hit_bits; weapon_release(d); relative_facing(w, d); w's +0x39B (0-5) adds hit_flags 0x1/0x2/0x4 << 28.
// - By d's state:
//   - 0x14 (corner slump) with frame_flags 0x1: hit_flags 0x2000.
//   - 0x17 (taunt): spirit -10.
//   - 0x2D-0x2F: timed_press_check(d, 0, 0, 2) and strike_counter_check: done.
//   - 0x40 (block): unless flags_lo 0x9, count_timer < 3 and strike_counter_check: done; else unless hit_flags
//     0x600 or flags_lo 0x08000000: state 0x41 (block hit), done.
//   - 0x41: unless flags_lo 0x9, hit_flags 0x600 or flags_lo 0x08000000: done.
// - move_use_count(w).
// - d with flags_lo 0x80: picks a reaction bit (0x400000 / 0x800000 / 0x1000000) from hit_flags and chance_check,
//   then state 0x28.
// - Else move_aftermath_check(w, d, 0) ends it; d's hits_taken + 1 (to 4 at most); hits_taken_decay(d, 0); derived
//   hit_flags bits; then state 0x28, or a weighted random pick (tables at 0x800E3B14 .. 0x800E3BFC by hit_flags,
//   flags_lo 0x100000, state and d's effective health band from 0x800E3B1C) of a reaction: 0x8000, knocked back
//   (0x10000, state 0x2F), 0x20000 / 0x80000, or none, then state 0x28.
// No Mercy: strike_land (0x80121330).
void strike_land(Wrestler *w, Wrestler *d, u32 hit_bits) {
    if ((d->flags_hi & flags_hi::InHold) || (d->flags_lo & 0)) {
        if (!(d->flags_hi & flags_hi::RearHold) && !(d->flags_lo & 0))
            return;
    }
    w->hits_taken = 0;
    d->pair_other = (s8)w->slot;
    if (w->partner != (s8)d->slot)
        d->opponent = (s8)w->slot;
    d->hit_flags = hit_bits;
    weapon_release(d);
    relative_facing(w, d);
    switch ((u32)(s32)(s8)w->move_params[15]) {  // move_params[0xF]: the strike's height class?
    case 0:
    case 1:
        d->hit_flags |= hit_flags::Reaction01;
        break;
    case 2:
    case 5:
        d->hit_flags |= hit_flags::Reaction2;
        break;
    case 3:
    case 4:
        d->hit_flags |= hit_flags::Reaction3;
        break;
    default:
        break;
    }
    switch ((u32)(s32)(s16)(d->state - state::SlumpedInCorner)) {
    case state::SlumpedInCorner - state::SlumpedInCorner:  // 0x14: corner slump
        if (d->frame_flags & frame_flags::CornerSlumped)
            d->hit_flags |= hit_flags::CornerSlumped;
        break;
    case state::Taunt - state::SlumpedInCorner:  // 0x17: taunt
        wrestler_add_spirit(d, -10);
        break;
    case state::Dazed - state::SlumpedInCorner:  // 0x2D: dazed
    case state::OffBalance - state::SlumpedInCorner:  // 0x2E: off balance
    case state::KnockedBack - state::SlumpedInCorner:  // 0x2F: knocked back
        if (timed_press_check(d, 0, 0, 2)) {
            if ((u8)strike_counter_check(d, w) != 0)
                return;
        }
        break;
    case state::Blocking - state::SlumpedInCorner:  // 0x40: block
        if ((d->flags_hi & 0) || (d->flags_lo & flags_lo::Noncombatant))
            break;
        if ((s16)d->count_timer < 3) {  // lh
            if ((u8)strike_counter_check(d, w) != 0)
                return;
        }
        if (d->hit_flags & (hit_flags::WeaponSwing | hit_flags::RunningWeapon))
            break;
        if ((d->flags_hi & 0) || (d->flags_lo & flags_lo::FromBehind))
            break;
        wrestler_set_state_now(d, state::BlockHit);  // 0x41: block hit
        return;
    case state::BlockHit - state::SlumpedInCorner: {  // 0x41: block hit
        u32 defender_flags = d->flags_lo;
        if (defender_flags & flags_lo::Noncombatant)
            break;
        if (d->hit_flags & (hit_flags::WeaponSwing | hit_flags::RunningWeapon))
            break;
        if (!(defender_flags & flags_lo::FromBehind))
            return;
        break;
    }
    default:
        break;
    }
    move_use_count(w);
    if ((d->flags_hi & 0) || (d->flags_lo & flags_lo::OnApron)) {
        u32 reaction = 0;
        if (d->hit_flags & hit_flags::Weak)
            reaction = chance_check(700) ? hit_flags::ApronFall : hit_flags::OffApron;
        if (d->hit_flags & (hit_flags::ApronIntoRing | hit_flags::ApronToFloor | hit_flags::ApronAlong))
            reaction = chance_check(800) ? hit_flags::ApronFall : hit_flags::OffApron;
        u32 hit_now = d->hit_flags;
        if (hit_now & (hit_flags::Strong | hit_flags::AtRunner | hit_flags::WeaponSwing | hit_flags::RunningWeapon))
            reaction = hit_flags::OffApron;
        if (hit_now & (hit_flags::ShoulderBlock | hit_flags::RunningAtWhippedOrSlumped))
            reaction = hit_flags::OffApronByRunner;
        if (hit_now & hit_flags::GetupAttack)
            reaction = hit_flags::OffApron;
        if (reaction == 0)
            reaction = hit_flags::OffApron;
        d->hit_flags = hit_now | reaction;
        wrestler_set_state_free_now(d, state::KnockedDown);  // 0x28
        return;
    }
    if ((u8)move_aftermath_check(w, d, 0) != 0)
        return;
    d->hits_taken = (u8)(d->hits_taken + 1);
    if (!((s8)d->hits_taken < 5))
        d->hits_taken = 4;
    hits_taken_decay(d, 0);
    u32 hit_now = d->hit_flags;
    if ((hit_now & (hit_flags::CornerSlumped | hit_flags::RunningAtWhippedOrSlumped)) == (hit_flags::CornerSlumped | hit_flags::RunningAtWhippedOrSlumped)) {
        d->hit_flags |= hit_flags::CornerRunHit;
        hit_now = d->hit_flags;
    }
    if ((hit_now & (hit_flags::FromBehind | hit_flags::ShoulderBlock)) == hit_flags::ShoulderBlock)
        d->hit_flags = hit_now | hit_flags::RunningStrikeFront;
    hit_now = d->hit_flags;
    if (hit_now & hit_flags::AtCornerSlump) {
        if (d->frame_flags & frame_flags::CornerSlumped)
            d->hit_flags = hit_now | hit_flags::CornerStrike;
        else
            d->hit_flags = (hit_now & (u32)~hit_flags::AtCornerSlump) | hit_flags::Weak;
    }
    hit_now = d->hit_flags;
    if ((hit_now & (hit_flags::FromBehind | hit_flags::CornerSlumped | hit_flags::RunningWeapon)) == hit_flags::RunningWeapon) {
        d->hit_flags |= hit_flags::RunningWeaponFront;
        hit_now = d->hit_flags;
    }
    if (hit_now & (hit_flags::CornerStrike | hit_flags::CornerRunHit)) {
        wrestler_set_state_free_now(d, state::KnockedDown);  // 0x28
        return;
    }
    if (hit_now & hit_flags::CornerSlumped) {
        d->hit_flags = hit_now | hit_flags::CornerKnockdown;
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    if (hit_now & (hit_flags::RunningWeaponFront | hit_flags::RunningStrikeFront)) {
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    if (hit_now & (hit_flags::RunningWeapon | hit_flags::GetupAttack | hit_flags::ShoulderBlock | hit_flags::RunningAtWhippedOrSlumped)) {
        if ((hit_now & hit_flags::GetupAttack) && w->anim_id == 6533)
            d->hit_flags = hit_now | hit_flags::MoveReaction;
        else
            d->hit_flags = d->hit_flags | hit_flags::KnockedDown;
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    // d's effective health band: the first of the s16 thresholds at 0x800E3B1C it is not below (4: none).
    s16 health = wrestler_health_eff(d);
    s16 band = 0;
    while (health < mem_s16(0x800E3B1Cu + 2u * (u32)(s32)band)) {
        band = (s16)(band + 1);
        if (!(band < 4))
            break;
    }
    // The weight table (s16 weights for reaction 0, 1, 2, ...): picked by hit_flags, flags_lo 0x100000 and state.
    u32 table_hit = d->hit_flags;
    u32 table;
    if (table_hit & hit_flags::ApronToFloor) {
        table = 0x800E3BFCu + 4u * (u32)(s32)band;
    } else if ((d->flags_hi & 0) || (d->flags_lo & flags_lo::Running)) {
        if (table_hit & (hit_flags::Strong | hit_flags::WeaponSwing))
            table = 0x800E3B8Cu + 4u * (u32)(s32)band;
        else if (table_hit & hit_flags::AtRunner)
            table = 0x800E3B9Cu;
        else if (table_hit & hit_flags::Weak)
            table = 0x800E3B7Cu + 4u * (u32)(s32)band;
        else
            table = 0x800E3BA0u;
    } else if (d->state == state::OffBalance) {  // 0x2E: off balance
        if (table_hit & (hit_flags::Strong | hit_flags::WeaponSwing))
            table = 0x800E3BB4u + 4u * (u32)(s32)band;
        else if (table_hit & hit_flags::AtRunner)
            table = 0x800E3BC4u;
        else if (table_hit & hit_flags::Weak)
            table = 0x800E3BA4u + 4u * (u32)(s32)band;
        else
            table = 0x800E3BC8u;
    } else if (d->state == state::Dazed) {  // 0x2D: dazed
        if (table_hit & (hit_flags::Strong | hit_flags::WeaponSwing))
            table = 0x800E3BE4u + 4u * (u32)(s32)band;
        else if (table_hit & hit_flags::AtRunner)
            table = 0x800E3BF4u;
        else if (table_hit & hit_flags::Weak)
            table = 0x800E3BCCu + 6u * (u32)(s32)band;  // ? stride 6 here, 4 elsewhere
        else
            table = 0x800E3BF8u;
    } else {
        if (table_hit & (hit_flags::Strong | hit_flags::WeaponSwing))
            table = 0x800E3B64u + 4u * (u32)(s32)band;
        else if (table_hit & hit_flags::AtRunner)
            table = 0x800E3B74u;
        else if (table_hit & hit_flags::Weak)
            table = 0x800E3B14u + 4u * (u32)(s32)band + 16u * (u32)(s32)(s8)d->hits_taken;  // lb: by hits taken too
        else
            table = 0x800E3B78u;
    }
    // Weighted pick: walk the weights (up to 4), subtracting each from the roll while the weight is below it.
    s32 roll = rand_pool_next();
    s32 k = 0;
    for (;;) {
        s16 weight = mem_s16(table + 2u * (u32)(s32)(s16)k);
        if (!(weight < (s16)roll))
            break;
        k = k + 1;
        roll = roll - weight;
        if (!((s16)k < 4))
            break;
    }
    hit_now = d->hit_flags;
    if (hit_now & (hit_flags::Strong | hit_flags::AtRunner | hit_flags::WeaponSwing))
        k = k + 1;
    s16 pick = (s16)k;
    if (pick == 1) {
        d->hit_flags = hit_now | hit_flags::KnockedBack;
        wrestler_set_state_free_now(d, state::KnockedBack);  // 0x2F: knocked back
        return;
    }
    if (pick < 2) {
        if (pick == 0)
            d->hit_flags = hit_now | hit_flags::MoveReaction;
        wrestler_set_state_free_now(d, state::KnockedDown);  // 0x28
        return;
    }
    if (pick == 2) {
        if ((hit_now & (hit_flags::FromBehind | hit_flags::Strong)) != hit_flags::Strong)
            d->hit_flags = hit_now | hit_flags::KnockedDown;
        else
            d->hit_flags = hit_now | hit_flags::StrongStrikeFall;
    }
    wrestler_set_state_free_now(d, state::KnockedDown);  // 0x28
}

// N64 0x800C41F0: a strike by `o`, caught by `w`, turns into a counter by `w`, from the caught-strike record
// (+0x3A, counter_bits). Returns 1 when a counter started, 0 when not. Sound 300 on every counter.
// - `w`'s partner slot (+0x355) is `o`'s: no counter.
// - With flags_lo 0x8000000 (set by relative_facing in strike_land: `w`'s back is to the strike): not in state 64;
//   `o` in state 7, 28, 31, or 30 without flags_lo 0x9: sound 300 and state 92 (0x5C) for `w`.
// - Otherwise counter_bits is cleared; `o` in state 7, 8, 28, 31, 34, 35, or 30 without flags_lo 0x9: bit 0x1
//   when `o` is not in flags_lo 0x9 and its move is 149 / 150; one bit by `o`'s move (5 -> 0x80, 6 -> 0x100,
//   20 -> 0x200, 21 -> 0x400, 23 -> 0x800, 24 -> 0x1000, 41 -> 0x2000, 42 -> 0x4000, 157 -> 0x2, 159 -> 0x4,
//   161 -> 0x8, 163 -> 0x10, 165 -> 0x20, 182 -> 0x40); sound 300; then the pair states: any of 0x7E00 ->
//   90 / 91, 0x40 -> 121 / 122 (and grapple_flags = 0x02010000), 0x1 -> 93 / 94, else 88 / 89.
// No Mercy: strike_counter_check (0x8012201C).
s32 strike_counter_check(Wrestler *w, Wrestler *o) {
    if (w->partner == (s8)o->slot)
        return 0;
    // The original also tests flags_hi & 0 (never set).
    if (w->flags_lo & flags_lo::FromBehind) {
        if (w->state == state::Blocking)  // 0x40
            return 0;
        switch (o->state) {
        case state::RunningShoulderBlock:
        case state::ApronStrikeDownToFloor:
        case state::StrongStrike:
            break;
        case state::Strike:
            if (o->flags_lo & flags_lo::Noncombatant)  // the original also tests flags_hi & 0
                return 0;
            break;
        default:
            return 0;
        }
        host_sfx_slot((s8)w->slot, 300);
        wrestler_set_state_now(w, state::DiveDodge);  // 0x5C
        return 1;
    }
    w->counter_bits = 0;
    switch (o->state) {
    case state::Strike:
        if (o->flags_lo & flags_lo::Noncombatant)  // the original also tests flags_hi & 0
            return 0;
        break;
    case state::RunningShoulderBlock:
    case state::RunningWeaponStrike:
    case state::ApronStrikeDownToFloor:
    case state::StrongStrike:
    case state::WeaponSwingLight:
    case state::WeaponSwingHard:
        break;
    default:
        return 0;
    }
    // lhu move_num, - 149, unsigned < 2: the move is 149 or 150.
    if (!(o->flags_lo & flags_lo::Noncombatant) && (u32)((u16)o->move_num) - 149u < 2u)
        w->counter_bits |= counter_bits::Kick;
    u16 move_bit;
    switch (o->move_num) {
    case 5: move_bit = counter_bits::StrongStrike5; break;
    case 6: move_bit = counter_bits::StrongStrike6; break;
    case 20: move_bit = counter_bits::WeaponSwing20; break;
    case 21: move_bit = counter_bits::WeaponSwing21; break;
    case 23: move_bit = counter_bits::WeaponSwing23; break;
    case 24: move_bit = counter_bits::WeaponSwing24; break;
    case 41: move_bit = counter_bits::WeaponStrike41; break;
    case 42: move_bit = counter_bits::WeaponStrike42; break;
    case 157: move_bit = counter_bits::StrongStrike157; break;
    case 159: move_bit = counter_bits::StrongStrike159; break;
    case 161: move_bit = counter_bits::RunningStrike161; break;
    case 163: move_bit = counter_bits::RunningStrike163; break;
    case 165: move_bit = counter_bits::RunningStrike165; break;
    case 182: move_bit = counter_bits::ApronStrike182; break;
    default: move_bit = 0; break;
    }
    w->counter_bits |= move_bit;
    host_sfx_slot((s8)w->slot, 300);
    u16 counters = w->counter_bits;
    if (counters & counter_bits::WeaponSwing) {
        // 0x5A / 0x5B
        wrestler_pair_set_state_move(w, state::WeaponTakeAwayAttacker, o, state::WeaponTakeAwayDefender);
    } else if (counters & counter_bits::ApronStrike182) {
        // 0x79 / 0x7A
        wrestler_pair_set_state_move(w, state::GrappleFromFloorAttacker, o, state::GrappleFromFloorDefender);
        w->grapple_flags = grapple_flags::CounterGrab | grapple_flags::FloorToApron;
    } else if (counters & counter_bits::Kick) {
        wrestler_pair_set_state_move(w, state::CaughtLegHolder, o, state::CaughtLegHeld);  // 0x5D / 0x5E
    } else {
        wrestler_pair_set_state_move(w, state::StrikeCounterAttacker, o, state::StrikeCounterDefender);  // 0x58 / 0x59
    }
    return 1;
}

// N64 0x800C4548: sets `w`'s side flags toward `o` (it does not turn): flags_lo 0x8000000 while the angle from
// `w`'s facing to the line toward `o` is 1024 or more, flags_hi 0x80 while that angle
// is negative. Both are cleared first.
// No Mercy: relative_side (0x801225CC).
void wrestler_from_behind_flags(Wrestler *w, Wrestler *o) {
    w->flags_hi &= ~flags_hi::CounterClockwise;
    w->flags_lo &= ~flags_lo::FromBehind;
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;  // sp+28: the angle from `w` to `o`
    } toward;       // sp+16: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&w->point_120, &o->point_120, &toward);
    if (!(abs_i(angle_diff(w->facing, toward.angle)) < 1024))
        w->flags_lo |= flags_lo::FromBehind;  // the original also ORs 0 into flags_hi
    if (angle_diff(w->facing, toward.angle) < 0)
        w->flags_hi |= flags_hi::CounterClockwise;  // the original also ORs 0 into flags_lo
}

// N64 0x800C4C60: body of state 7 (running attack): picks the move, plays it, tests the hit and keeps the runner
// in bounds.
// - Step 0: the move: 165 when the opponent is in flags_lo 0x100000 with both bits 0x28 of run_flags (read as the
//   word at +0x28, mask 0x280000) or in state 20; else 161 with run_flags 0x4, 163 without. Then step 2 and
//   flags_lo 0x10000000.
// - Step 1: the move from move_params byte 0x17 (+0x3A3), facing from 0x800F9B14; on to step 2.
// - Step 2: the move's animation (mode 1), move_stat_count; when no slot has flags_hi 0x100, flags_hi 0x100 for a
//   runner sharing a place with the opponent (flags_lo 0x40 with the opponent's 0xC0, or both 0x100, and both
//   0x200) within 200 and less than 114 off its facing. On to step 3.
// - Step 3: the slot's frame bit cleared, ai_learn_strike_reach, strike_hit_test(1): a hit goes to step 4 and
//   strike_land with 16 (move 165) or 8.
// - Steps 3 and 4: slide 2.0, the bounds by state, wrestler_to_recover.
// No Mercy: state_07_running_shoulder_block (0x80122D24).
void state_07_running_shoulder_block_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        Wrestler *o = g_cur_opponent;
        s32 move_id;
        // The original also tests flags_hi & 0 (never set).
        u32 run_flags_word = (u32)o->run_flags << 16 | wf<u16>(o, 0x2A);  // lw +0x28: run_flags and the halfword after it
        if ((o->flags_lo & flags_lo::Running) && (run_flags_word & 0x280000) == 0x280000) {
            move_id = 165;
        } else if (o->state == state::SlumpedInCorner) {
            move_id = 165;
        } else {
            move_id = (w->run_flags & run_flags::AtOpponent) ? 161 : 163;
        }
        wrestler_start_move(w, (s8)g_cur_slot, (s16)move_id);
        w->state_step = 2;
        w->flags_lo |= flags_lo::RunAgain;
        return;
    }
    case 1:
        wrestler_start_move(w, (s8)g_cur_slot, (s16)w->move_params[0x17]);  // +0x3A3, lbu
        // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent).
        w->facing = mem_s32(A_FACING_TO_OPPONENT);
        w->state_step++;
        [[fallthrough]];
    case 2: {
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        move_stat_count(w, 0);
        s16 i;
        for (i = 0; i < 4; i = (s16)(i + 1)) {
            Wrestler *other = &g_wrestlers[i];
            if (other->roster_id == -1)  // no wrestler in this slot
                continue;
            if (other->flags_hi & flags_hi::RunStrikeCamera)  // the original also tests flags_lo & 0
                break;
        }
        if (i == 4) {
            Wrestler *o = g_cur_opponent;
            bool same_place = false;
            // The original also tests flags_hi & 0 in each of these (never set).
            if ((w->flags_lo & flags_lo::InRing) && (o->flags_lo & (flags_lo::InRing | flags_lo::OnApron)))
                same_place = true;
            else if ((w->flags_lo & flags_lo::OnFloor) && (o->flags_lo & flags_lo::OnFloor))
                same_place = true;
            if (same_place && ((w->flags_lo & o->flags_lo) & flags_lo::Legal)) {
                struct {
                    Vec3 offset;
                    s32 angle;  // sp+28: the angle from the runner to the opponent
                } toward;       // sp+16
                if (point_in_reach(&w->point_120, &o->point_120, 200.0f, &toward)) {
                    if (abs_i(angle_diff(w->facing, toward.angle)) < 114)
                        w->flags_hi |= flags_hi::RunStrikeCamera;  // the original also ORs 0 into flags_lo
                }
            }
        }
        w->state_step++;
    }
        [[fallthrough]];
    case 3: {
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        ai_learn_strike_reach(w);
        s8 target = (s8)strike_hit_test(w, 1);
        if (target != -1) {
            w->state_step++;
            u32 hit_bits = (w->move_num == 165) ? hit_flags::RunningAtWhippedOrSlumped : hit_flags::ShoulderBlock;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_bits);
        }
    }
        [[fallthrough]];
    case 4:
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

// N64 0x800C5190: body of state 27 (0x1B, apron strike), with cases for states 28 and 29 too: the move by state, its
// animation, the hit test and the bounds.
// - Step 0: move 181 (state 27), 182 (28), 184 / 183 (29, with / without flags_hi 0x80); animation mode 2,
//   move_stat_count, step 1.
// - Step 1: the slot's frame bit cleared; strike_hit_test with 17 / 19 / 18 (states 27 / 28 / 29); a hit goes to
//   step 2 and strike_land with 32 / 64 / 128.
// - Steps 1 and 2: slide 2.0, bounds (2.0, joints 14), wrestler_to_recover.
// No Mercy: state_1F_apron_strike (0x80123058).
void state_1B_apron_strike_into_ring_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 move;
        switch (w->state) {
        case state::ApronStrikeIntoRing: move = 181; break;
        case state::ApronStrikeDownToFloor: move = 182; break;
        case state::ApronStrikeAlongApron:
            // The original also tests flags_lo & 0 (never set).
            move = (w->flags_hi & flags_hi::CounterClockwise) ? 184 : 183;
            break;
        default:
            // ? The original passes whatever a2 holds on entry (its caller's value) for any other state.
            RV_UNDECOMPILED("apron strike move for a state other than 27-29 (a2 not set)");
        }
        wrestler_start_move(w, (s8)g_cur_slot, move);
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        move_stat_count(w, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        s16 kind;
        switch (w->state) {
        case state::ApronStrikeIntoRing: kind = 17; break;
        case state::ApronStrikeDownToFloor: kind = 19; break;
        case state::ApronStrikeAlongApron: kind = 18; break;
        default:
            // ? The original passes whatever s0 holds (its caller's value) for any other state.
            RV_UNDECOMPILED("apron strike hit kind for a state other than 27-29 (s0 not set)");
        }
        s8 target = (s8)strike_hit_test(w, kind);
        if (target != -1) {
            w->state_step++;
            u32 hit_bits;
            switch (w->state) {
            case state::ApronStrikeIntoRing: hit_bits = hit_flags::ApronIntoRing; break;
            case state::ApronStrikeDownToFloor: hit_bits = hit_flags::ApronToFloor; break;
            case state::ApronStrikeAlongApron: hit_bits = hit_flags::ApronAlong; break;
            default:
                // ? The original passes whatever s1 holds (its caller's value) for any other state.
                RV_UNDECOMPILED("apron strike hit bits for a state other than 27-29 (s1 not set)");
            }
            if ((u32)target >= 4) RV_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_bits);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_slide(w, 2.0f);
        keep_in_bounds_self(w, 2.0f, 0, 14);
        wrestler_to_recover(w);
        return;
    default:
        return;
    }
}

// N64 0x800C5A28: body of state 31 (0x1F, strong strike): the move, its animation, the hit test and the bounds.
// - Step 0: the move: with flags_hi 0x1000000, 6 (a d-pad direction seen during state 0x1E,
//   0x800FAF8E & 0xF00) or 5; without, 159 or 157 the same way. Then step 2 and flags_lo 0x10000000.
// - Step 1: the move from move_params byte 0x17 (+0x3A3); on to step 2.
// - Step 2: the animation (mode 3), move_stat_count, step 3.
// - Step 3: the slot's frame bit cleared, ai_learn_strike_reach, strike_hit_test(1): a hit goes to step 4 and
//   strike_land with 2.
// - Steps 3 and 4: slide 2.0, the bounds by state, wrestler_to_recover.
// No Mercy: state_23_strong_strike (0x801237A4).
void state_1F_strong_strike_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        // 0x800FAF8E: u16 per slot, the d-pad word (No Mercy's 0x80159250); the slot read with lb.
        u16 dpad = (u16)(mem_u16(A_DPAD_WORD + 2 * (s32)(s8)g_cur_slot) & btn::DPad);
        s16 move;
        // The original also tests flags_lo & 0 (never set).
        if (w->flags_hi & flags_hi::StrikeFromA)
            move = dpad ? 6 : 5;
        else
            move = dpad ? 159 : 157;
        wrestler_start_move(w, (s8)g_cur_slot, move);
        w->state_step = 2;
        w->flags_lo |= flags_lo::RunAgain;
        return;
    }
    case 1:
        wrestler_start_move(w, (s8)g_cur_slot, (s16)w->move_params[0x17]);  // +0x3A3, lbu
        w->state_step++;
        [[fallthrough]];
    case 2:
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        move_stat_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 3: {
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        ai_learn_strike_reach(w);
        s8 target = (s8)strike_hit_test(w, 1);
        if (target != -1) {
            w->state_step++;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_flags::Strong);
        }
    }
        [[fallthrough]];
    case 4:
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

// N64 0x800C5D48: body of state 32 (0x20, strike at a runner): the move, its animation, the hit test and the
// bounds.
// - Step 0: move 4 with flags_hi 0x1000000, else 172, for the wrestler's own slot (+0x00); the animation (mode
//   3), move_stat_count, step 1.
// - Step 1: the slot's frame bit cleared, ai_learn_strike_reach, strike_hit_test(1): a hit goes to step 2 and
//   strike_land with 4.
// - Steps 1 and 2: slide 2.0, the bounds by state, wrestler_to_recover.
// No Mercy: state_24 (0x8012394C).
void state_20_strike_at_runner_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        // The original also tests flags_lo & 0 (never set).
        s16 move = (w->flags_hi & flags_hi::StrikeFromA) ? 4 : 172;
        wrestler_start_move(w, (s8)w->slot, move);  // the slot from the record (lb +0x00), not g_cur_slot
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        move_stat_count(w, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        ai_learn_strike_reach(w);
        s8 target = (s8)strike_hit_test(w, 1);
        if (target != -1) {
            w->state_step++;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_flags::AtRunner);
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

// N64 0x800C707C: body of state 0x27: the special strike strike_corner_slump_check leads to, whose hit goes
// through strike_land with hit bits 0x4000.
// - Step 0: move 152 when this slot's d-pad word (0x800FAF8E) has a 0xF00 bit, else 151, with its
//   animation, move_stat_count(w, 0), next step; step 1 runs in the same frame.
// - Step 1: clears this slot's frame bit (0x800FABD8); on a hit (kind 21) next step, then
//   strike_land(w, target, 0x4000); step 2 runs in the same frame.
// - Step 2: slides 2.0, the ring bounds by state, then wrestler_to_recover.
// No Mercy: state_2B (0x801244C0).
void state_27_strike_at_opponent_slumped_in_corner_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s8 slot = (s8)g_cur_slot;
        // 0x800FAF8E: u16 per slot, the d-pad word.
        s16 move = (mem_u16(A_DPAD_WORD + 2u * (u32)(s32)slot) & btn::DPad) ? 152 : 151;
        wrestler_start_move(w, slot, move);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, 0);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
    }
        // fall through
    case 1: {
        // 0x800FABD8: the frame bits; 0x800E3F20: u32 per slot, this slot's bit.
        u32 slot_bit = mem_u32(A_SLOT_BITS + 4u * (u32)(s32)(s8)g_cur_slot);
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~slot_bit);
        s8 target = (s8)strike_hit_test(g_cur_wrestler, 21);
        if (target != -1) {
            w = g_cur_wrestler;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            w->state_step = (s16)((u16)w->state_step + 1);  // in the call's delay slot: before the call
            strike_land(w, &g_wrestlers[target], hit_flags::AtCornerSlump);
        }
    }
        // fall through
    case 2: {
        wrestler_slide(g_cur_wrestler, 2.0f);
        w = g_cur_wrestler;
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (w->flags_lo & flags_lo::OnFloor) {
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            // lhu state - 7, sign-extended, below 80 unsigned: states 7-86 (jump table 0x800E66F8).
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800C72DC: body of state 0x28: the reaction to a hit, picking the reaction animation from the hit
// flags (+0x30) and the attacker's move (g_cur_rec_c).
// - Step 0: unless hit_flags bit 31, apply_damage(attacker, attacker, w).
// - With hit_flags 0x800: by the attacker's move_num: 209/210/216/221/222/224-226/228/231-234 set 0x20000
//   and 0x20000000 (attacker's move flags 0x40, animation 4184) or 0x10000000 (4169); 213-215/217/227 set
//   0x90010000 and go to state 0x2F at once; 218/219 set 0x20020000 (4184); then + 1 with 0x1000, mode 3.
// - Otherwise the animation by the attacker's move_params[15] with 0x8000 (0-5: 4142 4144 4146 4148 4195
//   4150), strike_reaction_anim with 0x20000, move_params[21] + 4205 with 0x80000 (strike_reaction_anim
//   when it is 0), move_params[21] + 4181 with 0x40000, 3840 with 0x100000, 3838 with 0x200000, 3843 or
//   (chance_roll kind 18) 3838 with 0x4000000, 4182 with 0x8000000.
// - With 0x2400000: the side's facing (0x800E3CA0), 4274 with count_timer = escape_time when
//   0x2000000, else 4267, apron_line_pos, mode 2. With 0x1800000: state 0x62 at once. Otherwise + 1 with
//   0x1000 when no 0xE7E0000 bit; 3843 in mode 0, others mode 3.
// - Step 1: unless 0x4000000: slides 4.0 and keeps in the ring; touching ropes (flags_lo 0x40, hit
//   0x80E0000, anim_frame under 5, knockdown_dir_from_zone) goes to state 0x62 at once. At the animation's end:
//   anim_end_apply, wrestler_settle_pose.
// No Mercy: state_2D_knocked_down (0x80124AE4).
void state_28_knocked_down_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        // ? s0 (the animation) is not set on every path (the 0x800 branch with an unlisted move, the
        // other branch with no animation bit): the original then uses the caller's s0; 0 stands in for it.
        s32 anim = 0;
        // ? a1 is never set before the strike_reaction_anim calls: the original passes what apply_damage
        // (or this function's caller) left in it, used as the fallback when no reaction bit is set;
        // 0 stands in for it. After the first call a1 holds the animation it picked.
        s32 stale_a1 = 0;
        if ((s32)w->hit_flags >= 0)
            apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        w = g_cur_wrestler;
        u32 hit_bits = w->hit_flags;
        if (hit_bits & hit_flags::Dive) {
            // lhu move_num - 209, sign-extended, below 26 unsigned (jump table 0x800E6838).
            switch (g_cur_rec_c->move_num) {
            case 209: case 210: case 216: case 221: case 222: case 224: case 225: case 226:
            case 228: case 231: case 232: case 233: case 234: {
                u32 flags = w->hit_flags | hit_flags::KnockedDown;
                w->hit_flags = flags;
                if (g_cur_rec_c->move & 0x40) {  // +0x3AC
                    w->hit_flags = flags | hit_flags::Reaction2;
                    anim = 4184;
                } else {
                    w->hit_flags = flags | hit_flags::Reaction01;
                    anim = 4169;
                }
                break;
            }
            case 213: case 214: case 215: case 217: case 227:
                w->hit_flags |= hit_flags::NoDamage | hit_flags::Reaction01 | hit_flags::KnockedBack;
                wrestler_set_state_now(w, state::KnockedBack);  // 0x2F knocked_back
                return;
            case 218: case 219:
                anim = 4184;
                w->hit_flags |= hit_flags::Reaction2 | hit_flags::KnockedDown;
                break;
            default:
                break;
            }
            w = g_cur_wrestler;
            if (w->hit_flags & hit_flags::FromBehind)
                anim += 1;
            wrestler_set_anim(w, (s16)anim, 3);
            w = g_cur_wrestler;
            w->state_step = (s16)((u16)w->state_step + 1);
            return;
        }
        if (hit_bits & hit_flags::MoveReaction) {
            // move_params[15] (+0x39B), lb; below 6 unsigned (jump table 0x800E68A0).
            switch ((s8)g_cur_rec_c->move_params[15]) {
            case 0: anim = 4142; break;
            case 1: anim = 4144; break;
            case 2: anim = 4146; break;
            case 3: anim = 4148; break;
            case 4: anim = 4195; break;
            case 5: anim = 4150; break;
            default: break;
            }
        }
        w = g_cur_wrestler;
        if (w->hit_flags & hit_flags::KnockedDown) {
            anim = strike_reaction_anim(w, stale_a1);
            // a1 is the callee's working animation: the returned value, or unchanged when it returned a1.
            if (anim != (s16)stale_a1)
                stale_a1 = anim;
            w = g_cur_wrestler;
        }
        if (w->hit_flags & hit_flags::StrongStrikeFall) {
            s8 style = (s8)g_cur_rec_c->move_params[21];  // +0x3A1, lb
            anim = style + 4205;
            if (style == 0)
                anim = strike_reaction_anim(w, stale_a1);
        }
        w = g_cur_wrestler;
        hit_bits = w->hit_flags;
        if (hit_bits & hit_flags::RunningStrikeFront)
            anim = (s8)g_cur_rec_c->move_params[21] + 4181;  // +0x3A1, lbu then sign-extended
        if (hit_bits & hit_flags::CornerRunHit)
            anim = 3840;
        if (hit_bits & hit_flags::CornerKnockdown)
            anim = 3838;
        if (hit_bits & hit_flags::CornerStrike) {
            anim = 3843;
            if ((u8)chance_roll(w, nullptr, 18) != 0)
                anim = 3838;
        }
        w = g_cur_wrestler;
        hit_bits = w->hit_flags;
        if (hit_bits & hit_flags::RunningWeaponFront)
            anim = 4182;
        if (hit_bits & 0x2400000) {
            // The side's facing: s32 per side at 0x800E3CA0, by ring_zone (lh).
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone);
            if (w->hit_flags & 0x2000000) {
                s16 escape_timer = escape_time(w, nullptr, 0);
                g_cur_wrestler->count_timer = (u16)escape_timer;  // sh
                anim = 4274;
            } else {
                anim = 4267;
            }
            apron_line_pos(g_cur_wrestler);
            wrestler_set_anim(g_cur_wrestler, (s16)anim, 2);
            w = g_cur_wrestler;
            w->state_step = (s16)((u16)w->state_step + 1);
            return;
        }
        if (hit_bits & (hit_flags::OffApron | hit_flags::OffApronByRunner)) {
            wrestler_set_state_now(w, state::KnockedOverTopRope);  // 0x62 over_ropes
            return;
        }
        if (!(hit_bits & 0x0E7E0000) && (hit_bits & hit_flags::FromBehind))
            anim += 1;
        if ((s16)anim == 3843)
            wrestler_set_anim(g_cur_wrestler, 3843, 0);
        else
            wrestler_set_anim(g_cur_wrestler, (s16)anim, 3);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 1: {
        if (!(w->hit_flags & hit_flags::CornerStrike)) {
            wrestler_slide(w, 4.0f);
            w = g_cur_wrestler;
            if (!(w->hit_flags & hit_flags::CornerStrike)) {
                u16 bounds_hit = (u16)keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
                if (bounds_hit != 0) {
                    w = g_cur_wrestler;
                    // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
                    if ((w->flags_lo & flags_lo::InRing) &&
                        (w->hit_flags & (hit_flags::RunningWeaponFront | hit_flags::StrongStrikeFall |
                                         hit_flags::RunningStrikeFront | hit_flags::KnockedDown)) &&
                        w->anim_frame < 5 &&
                        knockdown_dir_from_zone(w, bounds_hit) != 0) {
                        wrestler_set_state_now(g_cur_wrestler, state::KnockedOverTopRope);  // 0x62 over_ropes
                        return;
                    }
                }
            }
        }
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800C7870: for state 0x1E: true when the opponent's frame_flags bit 0x01 is set, both wrestlers'
// flags_lo have 0x40, and `distance` is under 180.0 (the compare is done in f64); leads to state 0x27.
u8 strike_corner_slump_check(Wrestler *w, Wrestler *o, f32 distance) {
    if (!(o->frame_flags & frame_flags::CornerSlumped))
        return 0;
    // The two flag pairs are ANDed, then tested as one 64-bit mask whose flags_hi half is 0.
    if (!((w->flags_lo & o->flags_lo) & flags_lo::InRing))
        return 0;
    // 0x800E68D0: f64 180.0.
    if ((f64)distance < mem_f64(0x800E68D0))
        return 1;
    return 0;
}

// N64 0x800D5438: the animation id of part `part` of w's current move: the move's base index (u16 table
// 0x80030570 by move_num) plus part, looked up in w's move set (1536 bytes a set at 0x8007C5B8, the set
// being move_slot), plus 4363.
// No Mercy: move_anim_id (0x80130878).
s16 move_anim_id(Wrestler *w, s32 part) {
    u16 base = mem_u16(0x80030570 + 2 * (s32)w->move_num);
    s8 set = w->move_slot;  // lb at +0x384
    u32 entry = A_MOVE_ANIMS + 1536 * (s32)set + 2 * (s32)(s16)(base + part);
    return (s16)(mem_u16(entry) + 4363);
}

// N64 0x800DFC8C: a strike at the opponent across the ropes: the apron strike state by the d-pad or by where
// the opponent is. `rec` is the RDRAM record 0x800F9B08 (its +12: the facing toward the opponent).
// - The side's bit toward the ring (0x800E3CD8) in buttons: state 27 (0x1B apron_strike); its bit away from
//   the ring (0x800E3CD0): state 28.
// - Else the opponent in the ring (flags_lo 0x40): 27; on the floor (0x100): 28; on the apron (0x80):
//   flags_hi 0x80 set when angle_diff(facing, the facing toward the opponent) is not positive, cleared
//   otherwise, and state 29. Otherwise nothing.
void apron_strike_start(Wrestler *w, Wrestler *o, u16 buttons, u32 rec) {
    s32 side_offset = (s32)w->ring_zone * 2;  // lh
    // 0x800E3CD8 / 0x800E3CD0: u16 per side, the d-pad bits toward / away from the ring.
    if (mem_u16(A_SIDE_IN_DPAD + (u32)side_offset) & buttons) {
        wrestler_set_state_now(w, state::ApronStrikeIntoRing);  // 0x1B apron_strike
        return;
    }
    if (mem_u16(A_SIDE_DPAD + (u32)side_offset) & buttons) {
        wrestler_set_state_now(w, state::ApronStrikeDownToFloor);  // 0x1C
        return;
    }
    // The original also tests flags_hi & 0 (never set) with each flags_lo test.
    if (o->flags_lo & flags_lo::InRing) {
        wrestler_set_state_now(w, state::ApronStrikeIntoRing);  // 0x1B apron_strike
        return;
    }
    if (o->flags_lo & flags_lo::OnFloor) {
        wrestler_set_state_now(w, state::ApronStrikeDownToFloor);  // 0x1C
        return;
    }
    if (!(o->flags_lo & flags_lo::OnApron))
        return;
    w->flags_hi &= ~(u32)flags_hi::CounterClockwise;  // the original also ands flags_lo with -1
    if (angle_diff(w->facing, mem_s32(rec + 12)) <= 0)
        w->flags_hi |= flags_hi::CounterClockwise;  // the original also ors 0 into flags_lo
    wrestler_set_state_now(w, state::ApronStrikeAlongApron);  // 0x1D
}

// N64 0x800E0420: the cover of a downed opponent: starts states 0x36 / 0x37 (World Tour's cover_try).
// - Allowed with rule bit 0x01000000 (upper halfword 0x100) or with flags_lo 0x40 (in the ring); not with
//   flags_lo 0x03.
// - Both wrestlers must share a place bit of 0x140, the opponent must be down (flags_lo 0x400000) without
//   flags_hi 0x10, and `distance` must be below the distance to the opponent's body plus 100.
// - Then flags_hi 0x02000000 is cleared and the pair goes to states 0x36 / 0x37. Returns 1 when it starts.
u8 cover_try(Wrestler *w, Wrestler *o, f32 distance) {
    // lhu of g_match_rules' upper halfword, bit 0x100.
    // (the flags_hi half is 0)
    if (!((u16)(g_match_rules >> 16) & (u16)(match_rules::FallsCountAnywhere >> 16)) && !(w->flags_lo & flags_lo::InRing))
        return 0;
    if (w->flags_lo & flags_lo::Spare)  // (the flags_hi half is 0)
        return 0;
    // a place both share (the flags_hi half is 0)
    if (!(w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)))
        return 0;
    if (!(o->flags_lo & flags_lo::Down))  // the opponent is down
        return 0;
    if (o->flags_hi & flags_hi::Busy)
        return 0;
    f32 body = body_radius_toward(&o->pos, &w->point_120, o->facing);
    if (!((f64)distance < (f64)body + 100.0))  // 0x800E76D0 = 100.0
        return 0;
    w->flags_hi &= (u32)~flags_hi::FromCrouch;
    wrestler_pair_set_state_move(w, state::CoverFromStanding, o, state::PinStartDefender);  // 0x36 / 0x37
    return 1;
}

// N64 0x800E0590: C-Left (buttons bit 0x02) next to a downed opponent: flips the opponent over.
// - The opponent must be down (flags_lo 0x400000) without flags_hi 0x10.
// - Both must share flags_lo 0x40 or 0x100.
// - The distance in the record at `opp_rec` (+4, f32) must be below the distance to the opponent's body
//   plus 100.
// - Then weapon_release and the pair goes to states 0x30 / 0x31. Returns 1 when it starts.
// No Mercy: input_c_left_held (0x8013EE00). There the flip (0x36 / 0x37, reach by
// body_in_reach 100) is one case of C-left: before it the guest referee's calls and the
// weapon use, after it the spin of a dazed opponent (Revenge does that in input_l), the place-on-top at a
// slumped one, the guest referee's fouls and count, and a taunt.
u8 input_flip_opponent(Wrestler *w, Wrestler *o, u16 buttons, u32 opp_rec) {
    if (!(buttons & btn::CLeft))
        return 0;
    if (!(o->flags_lo & flags_lo::Down))  // the opponent is down (the flags_hi half is 0)
        return 0;
    if (o->flags_hi & flags_hi::Busy)
        return 0;
    u32 shared_flags = w->flags_lo & o->flags_lo;  // (the flags_hi halves of the masks are 0)
    if (!(shared_flags & flags_lo::InRing) && !(shared_flags & flags_lo::OnFloor))
        return 0;
    f32 distance = mem_f32(opp_rec + 4);
    f32 body = body_radius_toward(&o->pos, &w->point_120, o->facing);
    if (!((f64)distance < (f64)body + 100.0))  // 0x800E76D8 = 100.0
        return 0;
    weapon_release(w);
    wrestler_pair_set_state_move(w, state::FlipDownedOpponentAttacker, o, state::FlipDownedOpponentDefender);
    return 1;
}

// N64 0x800A15DC: states 0x22 and 0x23: calls their body, state_22_weapon_swing_light_body (0x800C6868).
// No Mercy: state_26_weapon_swing (0x80123FDC).
void state_22_weapon_swing_light() {
    state_22_weapon_swing_light_body();
}

// N64 0x800A15F8: handler of states 0x25 and 0x26; only calls its body, state_25_break_up_pin_or_hold_body.
// No Mercy: state_29_break_up (0x801241E0).
void state_25_break_up_pin_or_hold() {
    state_25_break_up_pin_or_hold_body();
}

// N64 0x800A1B94: state 0x2A, the bleeding aftermath of a landed move (move_aftermath_check picks 0x2A
// over 0x29 when its bleed roll hit): starts the slot's blood, plays a fall, then a lying animation, and
// at its end hands off to wrestler_settle_pose.
// - Every frame: bounds (2.0, joints 0xFFFFE).
// - Step 0: flags_hi 0x14, blood_apply for the slot. +0x35 bit 0x04: fall 4189 (mode 3), step 2. +0x35
//   bit 0x08: the end pose's lying animation from the table at 0x800E3262 (mode 1), step 1. Else fall
//   4189 (flags_lo 0x08000000, hit from behind) or 4188 (mode 3), step 2.
// - Step 1: 4194 (flags_lo 0x200000) or 4193, mode 6, step 2.
// - Step 2: at the animation's end, its last frame, then wrestler_settle_pose.
// No Mercy: state_2F_bleeding (0x800E7AD4).
void state_2A_bleeding_stagger() {
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    Wrestler *w = g_cur_wrestler;
    // The asm reloads g_cur_wrestler after each call; no callee here changes it.
    switch (w->state_step) {
    case 0: {
        w->flags_hi |= (flags_hi::Bled | flags_hi::Busy);  // flags_lo | 0
        blood_apply((s16)(s8)g_cur_slot);  // lb: the slot read signed
        u8 aftermath = w->tko_flags;  // the aftermath bits move_aftermath_check sets
        s32 anim;
        if (aftermath & tko_flags::FromSlump) {
            anim = 4189;
        } else if (aftermath & tko_flags::FromLyingPose) {
            // 0x800E3262: s16 table of lying animations by end pose; end_pose read signed (lb).
            wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)(s32)(s8)w->end_pose), 1);
            w->state_step = (s16)(w->state_step + 1);  // lhu + 1, sh: to step 1
            return;
        } else if (w->flags_lo & flags_lo::FromBehind) {  // hit from behind (flags_hi & 0 is also tested)
            anim = 4189;
        } else {
            anim = 4188;
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step = 2;
        return;
    }
    case 1:
        // flags_hi & 0 is also tested.
        wrestler_set_anim(w, (w->flags_lo & flags_lo::FaceDown) ? 4194 : 4193, 6);
        w->state_step = (s16)(w->state_step + 1);  // lhu + 1, sh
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

// N64 0x800A3ED4: handler of states 0x24, 0x55 and 0x56: runs state_24_weapon_ground_attack_body.
// No Mercy: state_28_weapon_ground_attack (0x80123BD4).
void state_24_weapon_ground_attack()
{
    state_24_weapon_ground_attack_body();
}

// N64 0x800C6418: body of state 0x24 (ground attack): the strike at a downed opponent, and the AI's
// reach learning for the two ground-strike moves.
// - Step 0, in state 0x24: animation 4113 (flags_hi 0x20000) or 4105, generic move 25 / 22,
//   move_stat_count(w, 73), next step.
// - Step 0, other states: sets moves 175 and 176 in turn with their animations so ai_learn_strike_reach
//   sees both, then the move proper (177 in state 0x56, else 176 with the opponent's flags_lo 0x200000,
//   else 175) and its animation, move_stat_count(w, 0), next step.
// - Step 1: clears this slot's frame bit (0x800FABD8), tests the hit (kind 4 in state 0x24, else 2); a hit
//   counts the move, points the target's pair_other / opponent at this slot, puts it in state 0x57 at once,
//   clears hits_taken and goes to step 2 in the same frame.
// - Step 2 (and after step 1): a touched wrestler without flags_lo 0x400000 is slid against (2.0), then
//   the ring bounds by state, then wrestler_to_recover.
// No Mercy: state_28_weapon_ground_attack (0x80123BD4).
void state_24_weapon_ground_attack_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        if (w->state == state::WeaponGroundAttack) {  // 0x24 ground_attack
            s32 anim;
            s32 stamp;
            // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
            if (w->flags_hi & flags_hi::OneHandedWeapon) {
                anim = 4113;
                stamp = 25;
            } else {
                anim = 4105;
                stamp = 22;
            }
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            wrestler_set_generic_move(g_cur_wrestler, stamp);
            move_stat_count(g_cur_wrestler, 73);
        } else {
            // Moves 175 and 176 are set once each so the AI learns both reaches.
            wrestler_start_move(w, (s8)g_cur_slot, 175);
            s16 anim = move_anim_id(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            ai_learn_strike_reach(g_cur_wrestler);
            wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, 176);
            anim = move_anim_id(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            ai_learn_strike_reach(g_cur_wrestler);
            s16 move;
            if (g_cur_wrestler->state == state::RunningGroundAttack) {  // 0x56
                move = 177;
            } else {
                // The opponent's flag pair is tested as one 64-bit mask; its flags_hi half is 0.
                if (g_cur_opponent->flags_lo & flags_lo::FaceDown)
                    move = 176;
                else
                    move = 175;
            }
            wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, move);
            anim = move_anim_id(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            move_stat_count(g_cur_wrestler, 0);
        }
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 1: {
        // 0x800FABD8: the frame bits; 0x800E3F20: u32 per slot, this slot's bit.
        u32 slot_bit = mem_u32(A_SLOT_BITS + 4u * (u32)(s32)(s8)g_cur_slot);
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~slot_bit);
        s8 target = (s8)strike_hit_test(w, w->state == state::WeaponGroundAttack ? 4 : 2);  // 0x24 ground_attack
        if (target != -1) {
            move_use_count(g_cur_wrestler);
            if ((u32)target >= 4) RV_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            g_wrestlers[target].pair_other = (s8)g_cur_slot;
            g_wrestlers[target].opponent = (s8)g_cur_slot;
            wrestler_set_state_now(&g_wrestlers[target], state::HitWhileDown);  // 0x57
            g_cur_wrestler->hits_taken = 0;
            w = g_cur_wrestler;
            w->state_step = (s16)((u16)w->state_step + 1);
        }
    }
        // fall through
    case 2: {
        s8 touched = wrestler_probe_contact(g_cur_wrestler, nullptr, -1);
        if (touched != -1) {
            if ((u32)touched >= 4)
                RV_UNDECOMPILED("wrestler_probe_contact slot out of range");  // the original does not check
            // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
            if (!(g_wrestlers[touched].flags_lo & flags_lo::Down))
                wrestler_slide_with(g_cur_wrestler, -1, 2.0f);  // ? the slot passed is -1, not touched
        }
        w = g_cur_wrestler;
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (w->flags_lo & flags_lo::OnFloor) {
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            // lhu state - 7, sign-extended, below 80 unsigned: states 7-86 (jump table 0x800E61F8).
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800C6868: body of state 0x22 (and 0x23): a strike whose hit goes through strike_land with hit
// bits 0x200.
// - Step 0: animation 4109 (flags_hi 0x20000) or 4101, plus 1 in state 0x23; the generic move by the
//   animation now set (4101 -> 20, 4102 -> 21, 4109 -> 23, 4110 -> 24); move_stat_count with 72 in state
//   0x23, else 71; next step.
// - Step 1: on a hit (kind 3) next step, then strike_land(w, target, 0x200); step 2 runs in the same frame.
// - Step 2: slides 2.0, the ring bounds by state, then wrestler_to_recover.
// No Mercy: state_26_weapon_swing (0x80123FDC).
void state_22_weapon_swing_light_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 anim;
        // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
        if (w->flags_hi & flags_hi::OneHandedWeapon)
            anim = 4109;
        else
            anim = 4101;
        s32 move = 71;
        if (g_cur_wrestler->state == state::WeaponSwingHard) {  // 0x23
            anim += 1;
            move = 72;
        }
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 3);
        // s0 would be left as the caller's value when anim_id is none of the four, but wrestler_set_anim
        // always stores its a1 at +0x08 (0x800D42B8), so anim_id is one of them; the default is unreachable.
        s32 stamp = 0;
        switch (g_cur_wrestler->anim_id) {
        case 4101: stamp = 20; break;
        case 4102: stamp = 21; break;
        case 4109: stamp = 23; break;
        case 4110: stamp = 24; break;
        default: break;
        }
        wrestler_set_generic_move(g_cur_wrestler, (s16)stamp);
        move_stat_count(g_cur_wrestler, move);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 1: {
        s8 target = (s8)strike_hit_test(w, 3);
        if (target != -1) {
            w = g_cur_wrestler;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            w->state_step = (s16)((u16)w->state_step + 1);  // in the call's delay slot: before the call
            strike_land(w, &g_wrestlers[target], hit_flags::WeaponSwing);
        }
    }
        // fall through
    case 2: {
        wrestler_slide(g_cur_wrestler, 2.0f);
        w = g_cur_wrestler;
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (w->flags_lo & flags_lo::OnFloor) {
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            // lhu state - 7, sign-extended, below 80 unsigned: states 7-86 (jump table 0x800E6338).
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800C6D54: body of state 0x25 (and 0x26) (break up): the strike that breaks up a pin or hold.
// - Step 0: weapon_release, move 186 in state 0x26 else 185 with its animation, move_stat_count(w, 0),
//   next step.
// - Step 1: clears this slot's frame bit (0x800FABD8) and tests the hit (kind 20). On a hit: counts the
//   move; a target with flags_hi 0x2000 gets state_flags 0x04 and pair_other = this wrestler when in
//   state 0x74, else state_flags 0x10; any other target's opponent gets state_flags 0x10. Then
//   hits_taken is cleared and the step goes to 2 in the same frame.
// - Step 2: the ring bounds by state, then wrestler_to_recover.
// No Mercy: state_29_break_up (0x801241E0).
void state_25_break_up_pin_or_hold_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        weapon_release(w);
        s16 move = g_cur_wrestler->state == state::RunningBreakUpPinOrHold ? 186 : 185;  // 0x26
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, move);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, 0);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 1: {
        // 0x800FABD8: the frame bits; 0x800E3F20: u32 per slot, this slot's bit.
        u32 slot_bit = mem_u32(A_SLOT_BITS + 4u * (u32)(s32)(s8)g_cur_slot);
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~slot_bit);
        s8 target_slot = (s8)strike_hit_test(w, 20);
        if (target_slot != -1) {
            move_use_count(g_cur_wrestler);
            if ((u32)target_slot >= 4)
                RV_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            Wrestler *target = &g_wrestlers[target_slot];
            // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
            if (target->flags_hi & flags_hi::Holding) {
                if (target->state == state::CarryAttacker) {  // 0x74 carry
                    target->state_flags = (u16)(target->state_flags | 0x4);
                    target->pair_other = (s8)g_cur_wrestler->slot;
                } else {
                    target->state_flags = (u16)(target->state_flags | state_flags::BrokenUp);
                }
            } else {
                s8 holder = target->opponent;  // lb
                if ((u32)holder >= 4) RV_UNDECOMPILED("opponent slot out of range");  // the original does not check
                g_wrestlers[holder].state_flags = (u16)(g_wrestlers[holder].state_flags | state_flags::BrokenUp);
            }
            g_cur_wrestler->hits_taken = 0;
            w = g_cur_wrestler;
            w->state_step = (s16)((u16)w->state_step + 1);
        }
    }
        // fall through
    case 2: {
        w = g_cur_wrestler;
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (w->flags_lo & flags_lo::OnFloor) {
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            // lhu state - 7, sign-extended, below 80 unsigned: states 7-86 (jump table 0x800E65B8).
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}
}  // namespace revenge
