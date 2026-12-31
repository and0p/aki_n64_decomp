// Down and getting up: the time down (escape_time), the mash counter, state 0x31 (lying down) and
// state 0x4F (the get-up, the crouch and the get-up attack).
#include "nm_funcs.h"

namespace nm {

namespace {

enum : u32 {
    A_MASH_COUNT = 0x80159420,    // s32[4]: presses counted toward the threshold (mash_count op 1)
    A_MASH_RAW = 0x80159430,      // s32[4]: raw presses (ops 2 / 3)
    A_MASH_COOLDOWN = 0x80159440, // s32[4]: frames since the last counted press
    A_DAMAGE_BANDS = 0x801461E4,    // s16 pairs: last_damage bands for the pin's escape time (op 1)
    A_PIN_HOLD_TICK = 0x801591D0, // s32[4]: frames in a pin from a move (0x4B) since its last damage tick
};

}  // namespace

// N64 0x8011241C: how long a wrestler stays down or pinned, by `op` (0 none in finisher mode):
// - op 0 (down): 180 + 3 x last_damage (set to 180 when Beaten, misc_flags 0x800) - (health + spirit) / 2,
//   minus 80 x down_count (down_count minus 2 under the opponent's misc_flags 0x04), x 1.5 on the floor in a tag match
//   (type 0x2000), x 0.65 on the apron.
// - op 1: the pin.
// - op 2 (0x56, 0x3F, the corner slump 0x18) / op 9 (draped over the ropes, 0x17: its only caller):
//   100 - spirit / 2 - health / 4.
// - op 3: the ground hold (60 in finisher mode, else op 6).
// - op 4: slumped at the wall it ran into on the floor (0x15: its only caller): 180 - spirit / 2 - health / 4.
// - op 5 / 6: the hold from behind and the carry: (200 or 300 + other.spirit / 2 - (spirit / 4 + health)) / 2.
// - op 7: held upside down.
// - op 8 (no caller): like ops 11+ returns the caller's leftover a3 (kept as stops).
// - op 10: hanging on the cage.
// Never below 0. Ops 3, 5, 6 and 7 agree with recorded calls; 4 and 10 are read from the code only.
s32 escape_time(Wrestler *w, Wrestler *other, s32 op) {
    s32 time = 0;
    switch (op) {
    case 0: {
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        if (w->misc_flags & misc_flags::Beaten)
            w->last_damage = 180;
        s32 base = 3 * w->last_damage + 180;
        s32 condition = (w->health + w->spirit) / 2;
        s32 downs = (other->misc_flags & misc_flags::GrappleFinisher) ? w->down_count - 2 : w->down_count;
        downs = downs * 80;
        time = base - condition - downs;
        if ((g_match_type & match_type::Tag) && (w->location & location::OnFloor))
            time = (s32)((f64)time * 1.5);
        if (w->location & location::OnApron)
            time = (s32)((f64)time * 0.65);
        break;
    }
    case 1: {
        // The pin: 95 plus the band of last_damage (0x801461E4 pairs) plus the pinner's spirit / 5,
        // plus 2 x pin_count, minus spirit / 3 and health / 2, plus the damage history ratio over 15;
        // with 90+ spirit a time of 90 or more is cut to 87.
        s32 damage = w->last_damage;
        s32 band = 0;
        if (mem_s16(A_DAMAGE_BANDS) < damage) {
            band = 1;
            u32 i = 4;
            while (mem_s16(A_DAMAGE_BANDS + i) < damage) {
                i += 4;
                band++;
            }
        }
        s32 bonus = mem_s16(A_DAMAGE_BANDS + 2 + 4u * (u32)band) + 95;
        s32 pinner_part = (s16)(other->spirit / 5) + bonus;
        s32 pin_part = w->pin_count * 2;
        s32 resist = (s16)(w->spirit / 3) + (s16)(w->health / 2);
        s32 hits, ratio;
        damage_history_ratio(w, &hits, &ratio);
        s32 history_part = ratio - 15;
        if (history_part < 0)
            history_part = 0;
        time = pinner_part + pin_part - resist + history_part;
        if (!(time < 90) && !(w->spirit < 90))
            time = 87;
        break;
    }
    case 2:
    case 9:
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        time = 100 - (w->spirit / 2 + w->health / 4);
        break;
    case 3:
        // The ground hold (0x49): a fixed 60 in finisher mode, else op 6's time.
        if (w->meter_flags & meter_flags::FinisherMode) {
            time = 60;
            break;
        }
        time = (300 + other->spirit / 2 - (w->spirit / 4 + w->health)) / 2;
        break;
    case 4:
        // Slumped at the wall it was whipped into on the floor (0x15, state_15_run_into_wall; not the ropes, which
        // are 0x17 and op 9): with count-outs on (g_countout bit 0) only while 6 or more counts are left, else 0.
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        time = 180 - (w->spirit / 2 + w->health / 4);
        if ((mem_u8(A_COUNTOUT) & countout_flags::Enabled) && mem_s32(A_COUNTOUT_LEFT) < 6)
            time = 0;
        break;
    case 5:
        // Escaping the hold from behind (0x80).
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        time = (200 + other->spirit / 2 - (w->spirit / 4 + w->health)) / 2;
        break;
    case 6:
        // The carry (0x82).
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        time = (300 + other->spirit / 2 - (w->spirit / 4 + w->health)) / 2;
        break;
    case 7:
        // Held upside down (0x34): x 8 against a strong hold (its own grapple_flags 0x04), else x 4.
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        time = 100 - (w->spirit / 2 + w->health / 4);
        time = (w->grapple_flags & grapple_flags::Strong) ? time * 8 : time * 4;
        break;
    case 8:
        // Op 8: jump table 0x80150938 entry 8 is 0x801128AC, the shared exit, so the original
        // returns max(0, a3) with a3 never written by this function: whatever the caller left in
        // it, which the decomp does not have. Not reached: the 15 calls (every jal 0x8011241C in
        // ovl_e, none by pointer) pass a constant op of 0-7, 9 or 10 in a2.
        NM_UNDECOMPILED("escape_time: op 8");
        break;
    case 10:
        // Hanging on the cage (0xC6, 0xCA).
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        time = (100 - (w->spirit / 2 + w->health / 4)) * 4;
        break;
    default:
        // Ops 11 and up (and negative ops, unsigned compare at 0x80112428): branch straight to the
        // exit 0x801128AC and return max(0, a3), the caller's leftover a3, which the decomp does not
        // have. Not reached: all 15 calls pass a constant op of 0-7, 9 or 10.
        NM_UNDECOMPILED("escape_time: an op above 10");
    }
    if (time < 0)
        time = 0;
    return time;
}

// N64 0x80111FE0: sums the damage history's 30 (hits, damage) pairs: *hits and the damage per hit
// (0 with no hits).
s32 damage_history_ratio(const Wrestler *w, s32 *hits, s32 *ratio) {
    s32 hit_sum = 0, damage_sum = 0;
    for (s32 i = 0; i < 30; i++) {
        hit_sum += mem_u8(w->damage_history + 2u * (u32)i);
        damage_sum += mem_u8(w->damage_history + 2u * (u32)i + 1);
    }
    *hits = hit_sum;
    if (hit_sum != 0) {
        *ratio = NM_DIV(damage_sum, hit_sum);
        return NM_DIV(damage_sum, hit_sum);
    }
    *ratio = 0;
    return 0;
}

// N64 0x80132C30: the mash counter (per slot: presses 0x80159420, raw presses 0x80159430, the
// cooldown 0x80159440).
// - op 0: resets.
// - op 1: counts a press of A / B / L / R once the cooldown is 2 or more (so presses at least 3
//   frames apart: the two frames after a counted one are ignored), toward a threshold by state (8 in
//   0x47; in the pin 0x45 / 0x4B by the referee's
//   count: 2 at 0, 1 at 1, and at 2 every press: threshold 0, or -1 once the count's clock is past
//   15), returning 2 below it, else 1 (3 at threshold 0, 4 at -1) with the count reset.
// - op 2: counts raw presses (returns 2 on one).
// - op 3: returns them.
s32 mash_count(Wrestler *w, u16 pressed, s32 op) {
    u32 slot = (u32)w->slot;
    if (op == 0) {
        mem_w32(A_MASH_COUNT + 4 * slot, 0);
        mem_w32(A_MASH_RAW + 4 * slot, 0);
        mem_w32(A_MASH_COOLDOWN + 4 * slot, 2);
        return 0;
    }
    if (op == 2) {
        if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))
            return 0;
        mem_w32(A_MASH_RAW + 4 * slot, (u32)(mem_s32(A_MASH_RAW + 4 * slot) + 1));
        return 2;
    }
    if (op == 3)
        return mem_s32(A_MASH_RAW + 4 * slot);
    if (op != 1)
        return 0;
    s32 cooldown = mem_s32(A_MASH_COOLDOWN + 4 * slot);
    if (cooldown < 2) {
        mem_w32(A_MASH_COOLDOWN + 4 * slot, (u32)(cooldown + 1));
        return 0;
    }
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))
        return 0;
    mem_w32(A_MASH_COOLDOWN + 4 * slot, 0);
    s32 count = mem_s32(A_MASH_COUNT + 4 * slot) + 1;
    mem_w32(A_MASH_COUNT + 4 * slot, (u32)count);
    s32 limit;
    s32 current_state = w->state;
    if (current_state == state::GroundGrappleDefender) {
        limit = 8;
    } else if (current_state == state::PinDefender || current_state == state::PinFromMoveDefender) {
        s32 ref_count = mem_s32(A_PIN_COUNTS + 12 * slot + 4);
        if (ref_count == 0)
            limit = 2;
        else if (ref_count == 1)
            limit = 1;
        else if (ref_count == 2)
            limit = (mem_s32(A_PIN_COUNTS + 12 * slot + 8) < 16) ? 0 : -1;
        else
            limit = 4;
    } else {
        limit = 4;
    }
    if (count < limit)
        return 2;
    mem_w32(A_MASH_COUNT + 4 * slot, 0);
    if (limit == 0)
        return 3;
    if (limit == -1)
        return 4;
    return 1;
}

// N64 0x80132E24: the time down counts down one, and one more when the mash counter reaches its
// threshold (every 4 counted presses, 8 in 0x47). Returns 1 once it is below 0.
s32 recover_tick(Wrestler *w, u16 pressed) {
    w->escape = (s16)(w->escape - 1);
    if (mash_count(w, pressed, 1) == 1)
        w->escape = (s16)(w->escape - 1);
    return w->escape < 0 ? 1 : 0;
}

// N64 0x800ED954: whether a downed wrestler may roll for the dazed get-up (kind 7): not for an
// eliminated-rules wrestler on the floor (type 0x4000, rule 0x400, role_flags 0x10); with end_flags 0x41 only when
// 0x02 is set.
s32 down_count_allowed(const Wrestler *w) {
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop) && (w->role_flags & role_flags::Legal) && (w->location & location::OnFloor))
        return 0;
    if (w->end_flags & (end_flags::Out | end_flags::Tko))
        return (w->end_flags & end_flags::OutSettled) != 0;
    return 1;
}

// N64 0x80138E90: 1 when another wrestler whose opponent this is is diving at it: a dive state
// 0x79-0x7B (state_79_dive) in its flight (step 2-3), a dive_flags 0x02 dive (261 / 262 / 264) not
// cut short (0x01); that diver gets dive_flags 0x10. (Named down_count_others until 2026-12-20; this
// is World Tour's name for the same function, 0x800BC460.)
s32 wait_for_diver(const Wrestler *w) {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1 || o->opponent != w->slot)
            continue;
        if (o->state >= state::TurnbuckleDiveMove279 || o->state < state::TurnbuckleDiveMoves256And257)
            continue;
        if (!(o->dive_flags & dive_flags::DownedTargetDive))
            continue;
        if ((u32)(o->state_step - 2) >= 2)
            continue;
        if (!(o->dive_flags & dive_flags::ReachCut)) {
            o->dive_flags |= dive_flags::TargetKeptDown;
            return 1;
        }
    }
    return 0;
}

// N64 0x8013026C: for a listed lying animation (lying_anim_check) update_flags 0x01 (run again); else the end
// bookkeeping and, lying (end pose 20-47), that pose's lying animation in posing mode 1 (0x8014DA98: poses 20-43 ->
// 12877-12900, 44 -> 12202, 45 -> 12227 (the slouched poses), 46 / 47 -> 12520 / 12521; untagged).
void lying_anim_settle(Wrestler *w) {
    if (lying_anim_check(w, nullptr)) {
        w->update_flags |= update_flags::RunAgain;
        return;
    }
    anim_end_apply(w);
    if (pose_lying_set_flags(w))
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)w->anim_player.pose_class), 1);
}

// N64 0x8013FEF4: the get-up animation.
// - Base: 12153 face up / 12158 face down (pose_flags 0x01); slouched (action_flags 0x10, end pose 44 / 45)
//   12220 / 12245.
// - In finisher mode: 12166 / 12167 (not slouched).
// - From state 0x4F (79): a variant by last_damage and health: + 2 (3 unslouched, so 12156 / 12161
//   have no slouched twin) at damage 30 or more, + 2 at 22-29, below 22: + 1 with damage 15 or more and
//   health 64 or more, else + 2 below 64 health, + 1 below 128, else + 0.
// All these ids are untagged.
s32 get_up_anim(const Wrestler *w) {
    s32 variant = 0;
    s32 base;
    if (w->action_flags & action_flags::Sitting)
        base = (w->pose_flags & pose_flags::FaceDown) ? 12245 : 12220;
    else
        base = (w->pose_flags & pose_flags::FaceDown) ? 12158 : 12153;
    if (w->meter_flags & meter_flags::FinisherMode) {
        if (!(w->action_flags & action_flags::Sitting))
            base = 0x2F86 | (w->pose_flags & pose_flags::FaceDown);
    } else if (w->state == state::GetUp) {
        s32 damage = w->last_damage;
        s32 health = w->health;
        if (!(damage < 30)) {
            variant = ((w->action_flags & action_flags::Sitting) == 0 ? 3 : 0) | 2;
        } else if (!(damage < 22)) {
            variant = 2;
        } else if (!(damage < 15) && !(health < 64)) {
            variant = 1;
        } else if (health < 128) {
            variant = (health < 64) ? 2 : 1;
        } else {
            variant = 0;
        }
    }
    return base + variant;
}

// N64 0x8013FE48: the end of the get-up: when the wrestler may act (or is on the floor), B held
// becomes the strike 0x22 at step 1 and A held the grapple attempt 0x50 at step 1 (the get-up
// attack); else the settle 0x30.
void get_up_finish(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags &= (u16)~pose_flags::FromTaunt;
    anim_end_apply(w);
    if (wrestler_may_act(w) || (w->location & location::OnFloor)) {
        if (ctx->buttons & btn::B) {
            wrestler_set_state_now(w, state::Strike);
            w->state_step = 1;
            return;
        }
        if (ctx->buttons & btn::A) {
            wrestler_set_state_now(w, state::GrappleAttempt);
            w->state_step = 1;
            return;
        }
    }
    wrestler_set_state_now(w, state::SettleAfterAnimation);
}

// N64 0x800E7FC0: lying down (state 0x31).
// - Step 0: counts the knockdown, sets the time down (escape_time op 0; 15 after a lost fall
//   without 0x02), misc_flags 0x200 turns into a stay-down (0x100, scratch_flags 0x02), resets the
//   mash counter, and unless staying, interrupted, eliminated with the
//   next entrant still to come (entrant_flags 0x01), slouched, or misc_flags 0x800,
//   with down_count_allowed a passed roll of kind 7 toggles misc_flags 0x100; turned on
//   (scratch_flags 0x01) the wrestler gets up dazed at once (steps 4-6).
// - Step 1: action_flags 0x09, the lying animation of the end pose (46 / 47 by the side when not
//   lying), end_flags 0x02 after 0x01.
// - Step 2: the dazed get-up (scratch_flags 0x01) goes to step 4; else the long lying animation
//   (12877 / 12878, mode 6) and under rule 0x400 on the floor the elimination (end_flags 0x10,
//   action_flags 0x01).
// - Step 3: bounds; with the match flag 0x40 (the end) end_flags 0x04 stands up at once, else the
//   time counts down (recover_tick) and stands (0x4F), or rolls out (0x99) after a lost fall in the
//   ring. It stays down, the time held at 0, while the stick is pushed (stick_pushed; not with entrant_flags
//   0x01) or while a dive at it is in the air (wait_for_diver: an opponent in 0x79-0x7B at step
//   2-3 with dive_flags 0x02). The count does not run at all while the opponent is in its special
//   taunt (0x1B with scratch_flags 0x10, move 230), nor under a forced stay-down (scratch_flags
//   0x02), which ends once the opponent is no longer running. There is no weapon test here: a
//   weapon ground attack reaches it only through 0x63 (strike_hit_test), and nothing in this state
//   reads a button to dodge or reverse one.
// - Steps 4-6 (the dazed get-up, also from taunt_stir_check): lying_anim_settle, then 12162 / 12163
//   (by pose_flags 0x01; both end in pose 4), bounds and move_event 512, which settles into 0x32, where
//   the time down counts on.
// - Steps 7-8: the prone roll to dodge an aerial attack (12107; 12108 the roll to the left with
//   pose_flags 0x01; 12106 when the attacker's move record has 0x10), bounds and move_event 129.
void state_31_down(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s16 downs = w->down_count;
        w->hits_taken = 0;
        w->hop_overs = 0;
        w->rebounds_left = -1;
        w->down_count = (s16)(downs + 1);
        w->escape = (s16)escape_time(w, ctx->rec_a, 0);
        if ((w->end_flags & (end_flags::Out | end_flags::Pinned | end_flags::OverTheTop | end_flags::Submitted | end_flags::Tko)) && !(w->end_flags & end_flags::OutSettled))
            w->escape = 15;
        if (w->misc_flags & misc_flags::ForcedStayDown) {
            w->misc_flags = (w->misc_flags & (u16)~(misc_flags::StayDown | misc_flags::ForcedStayDown)) | misc_flags::StayDown;
            w->scratch_flags |= 2;
        }
        mash_count(w, 0, 0);
        if (!(w->scratch_flags & 2) && !match_play_stopped() && !(w->entrant_flags & entrant_flags::NextEntrantPending) && !(w->action_flags & action_flags::Sitting) &&
            !(w->misc_flags & misc_flags::Beaten) && down_count_allowed(w) && chance_roll(w, nullptr, 7)) {
            if (w->misc_flags & misc_flags::StayDown) {
                w->misc_flags &= (u16)~misc_flags::StayDown;
            } else {
                w->misc_flags |= misc_flags::StayDown;
                w->scratch_flags |= 1;
            }
        }
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    }
    case 1: {
        s32 lying = (u32)(w->end_pose - 20) < 28;
        w->action_flags |= (action_flags::Busy | action_flags::Down);
        if (!lying)
            w->end_pose = (w->pose_flags & pose_flags::FaceDown) ? 47 : 46;
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)(s8)w->end_pose), 1);
        if (w->end_flags & end_flags::Out)
            w->end_flags |= end_flags::OutSettled;
        w->state_step = w->state_step + 1;
        return;
    }
    case 2: {
        s32 stay = w->scratch_flags & 1;
        w->action_flags |= action_flags::Down;
        if (stay) {
            w->state_step = 4;
            return;
        }
        if ((u32)(w->end_pose - 46) < 2)
            wrestler_set_anim(w, (s8)w->end_pose == 46 ? 12877 : 12878, 6);
        if ((g_match_rules & match_rules::OverTheTop) && (w->location & location::OnFloor) && !(w->end_flags & end_flags::Out)) {
            w->action_flags |= action_flags::Busy;
            w->end_flags |= end_flags::OverTheTop;
            return;
        }
        w->state_step = w->state_step + 1;
        return;
    }
    case 3: {
        w->action_flags |= action_flags::Down;
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (g_match_flags[1] & match_flags1::MatchOver) {
            if (w->end_flags & end_flags::WonFall)
                wrestler_set_state_now(w, state::GetUp);
            if (!(w->end_flags & end_flags::Out) && recover_tick(w, ctx->pressed)) {
                if (ctx->stick_pushed) {
                    w->escape = 0;
                    return;
                }
                if (wait_for_diver(w)) {
                    w->escape = 0;
                    return;
                }
                wrestler_set_state_now(w, state::GetUp);
            }
            return;
        }
        if (ctx->rec_a->state == state::Taunt && (ctx->rec_a->scratch_flags & 0x10))
            return;
        if (w->scratch_flags & 2) {
            if (!(ctx->rec_a->action_flags & action_flags::Running))
                w->scratch_flags &= 0xFFFD;
            return;
        }
        if (!recover_tick(w, ctx->pressed))
            return;
        if (ctx->stick_pushed && !(w->entrant_flags & entrant_flags::NextEntrantPending)) {
            w->escape = 0;
            return;
        }
        if (wait_for_diver(w)) {
            w->escape = 0;
            return;
        }
        if ((w->end_flags & end_flags::Out) && (w->location & location::InRing)) {
            wrestler_set_state_now(w, state::RollToRingSide);
            return;
        }
        wrestler_set_state_now(w, state::GetUp);
        return;
    }
    case 4:
        lying_anim_settle(w);
        w->state_step = w->state_step + 1;
        return;
    case 5:
        wrestler_set_anim(w, 0x2F82 | (w->pose_flags & pose_flags::FaceDown), 6);
        w->state_step = w->state_step + 1;
        return;
    case 6:
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        move_event(ctx, 512);
        return;
    case 7: {
        s32 anim = 12108;
        if (!(w->pose_flags & pose_flags::FaceDown))
            anim = 0x2F4A | ((mem_u32(ctx->rec_a->move + 0x20) & 0x10) ? 0 : 1);
        wrestler_set_anim(w, anim, 6);
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    }
    case 8:
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        move_event(ctx, 129);
        return;
    default:
        return;
    }
}

// N64 0x8013FBB8: getting up (state 0x4F).
// - Step 0: starts the get-up animation (mode 6) and a 60-frame crouch allowance.
// - Step 1: slides (8) with pose_flags 0x6000 until the animation ends, then R held (and no pause)
//   goes into the ready crouch (12171, step 2) else step 3.
// - Step 2 (the crouch): the opponent switch, turning toward the opponent (113 a frame), the stick
//   goes to the taunt state 27 (0x1B) step 2, L (not role_flags 0x01) the backward dodge roll out of the
//   crouch 12172 (step 5); while R is held the allowance counts down (past it, step 3), A starts
//   the grapple attempt 0x50 at step 7, B the get-up strike 0x25; releasing R goes to step 3.
// - Step 3: standing up from a crouch (12157) turning toward the opponent over the animation's
//   frames.
// - Step 4: turns by that.
// - Steps 4-5: slide (4) and at the end get_up_finish.
void state_4F_get_up(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, get_up_anim(w), 6);
        w->count_timer = 60;
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1:
        wrestler_slide(w, 8.0f);
        w->pose_flags |= pose_flags::InMove | pose_flags::Sliding;
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        if (!match_play_stopped() && (ctx->buttons & btn::R)) {
            wrestler_set_anim(w, 12171, 1);
            w->state_step = w->state_step + 1;
            break;
        }
        wrestler_set_step(w, 3);
        break;
    case 2: {
        opponent_switch_nearest(w, ctx->pressed);
        wrestler_turn_toward(w, w->facing_to_opponent, 113, pose_flags::FaceOpponent);
        if (ctx->stick_pushed) {
            wrestler_set_state_now(w, state::Taunt);
            w->state_step = 2;
            return;
        }
        if ((ctx->buttons & btn::L) && !(w->role_flags & role_flags::RingsideAlly)) {
            wrestler_set_anim(w, 12172, 1);
            w->state_step = 5;
            return;
        }
        s16 allowance_left = (s16)(w->count_timer - 1);
        w->count_timer = (u16)allowance_left;
        if (ctx->buttons & btn::R) {
            if (allowance_left < 0) {
                w->state_step = w->state_step + 1;
                return;
            }
            if (ctx->buttons & btn::A) {
                wrestler_set_state_now(w, state::GrappleAttempt);
                w->state_step = 7;
                return;
            }
            if (ctx->buttons & btn::B) {
                wrestler_set_state_now(w, state::GetUpAttack);
                return;
            }
        } else {
            w->state_step = w->state_step + 1;
        }
        break;
    }
    case 3:
        wrestler_set_anim(w, 12157, 1);
        w->turn_step = NM_DIV(angle_diff(w->facing_to_opponent, w->facing), w->anim_player.frame_count);
        w->state_step = w->state_step + 1;
        break;
    case 4:
        w->facing = angle_add(w->facing, w->turn_step);
        [[fallthrough]];
    case 5:
        wrestler_slide(w, 4.0f);
        if (w->anim_frames_left > 0)
            break;
        get_up_finish(ctx);
        break;
    default:
        break;
    }
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
}

// N64 0x80130898: the frame of the animation's event with code `kind` (its file 703 record's eight
// (frame, code) pairs), 0 for none. Both callers look for 2, which is a sound code (1-169 are sounds).
s32 anim_event_frame(s16 anim, s32 kind) {
    u32 event = mem_u32(A_ANIM_RECORDS) + 36 * (u32)(anim - 11737) + 20;
    for (s32 i = 0; i < 8; i++, event += 2) {
        u8 frame = mem_u8(event);
        if (frame == 0)
            continue;
        if (mem_u8(event + 1) == kind)
            return frame;
    }
    return 0;
}

// N64 0x800EB7DC: wrestler_pair_set_state, both run again this frame (update_flags 0x01).
void wrestler_pair_set_state_now(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b) {
    wrestler_pair_set_state(w, state_a, other, state_b);
    w->update_flags |= update_flags::RunAgain;
    other->update_flags |= update_flags::RunAgain;
}

// N64 0x80113474: holding a pin (states 0x44 and 0x4A).
// - Step 0: starts the cover: the pin move 292 plus the move's pin variant (0x800A5720 by slot and
//   move) with its style animation (state 68: the animation + 2).
// - Step 1: holds it (action_flags 0x140): after the first frame (state_flags 0x80) a lost fall (the
//   defender's end_flags 0x01 without 0x02) ends the count (state_flags 0x08, the defender's
//   cleared), R pressed or match_play_stopped lets go (0x01; the defender gets 0x40). With an outcome set
//   (bits 0x1F), at once when let go, kicked out or broken up (0x13), else (count done, rope break)
//   when the animation ends, the end animation: + 6 broken up (0x10 BrokenUp), + 4 the
//   count done (0x08 Defeated), + 2 otherwise (let go 0x01, kicked out 0x02, rope break 0x04),
//   mode 6 (state_flags 0x20, step 2).
// - Step 2: sfx 1 at the frame of the animation's sound code 2, move_table_break, then unpaired into the end pose
//   (broken up) or 0x30.
// - Step 3 (0x44 after a dive that lands in a pin, state_79_dive): follows the defender's joint 0 horizontally (y of
//   the delta zeroed), then faces back for a move with record flag 0x100000, picks the side (dir 3 / 1) and
//   plays 12298 / 12268 (on all fours, dazed; 12298 the offset variant) into step 1.
void state_44_pin_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *d = ctx->rec_a;
    state_bounds(w, d, nullptr, 0);
    s32 step = w->state_step;
    if (step == 0) {
        if (w->state == state::PinAttacker) {
            wrestler_set_anim(w, w->anim_id + 2, 0);
        } else {
            s32 slot = (s8)w->move_slot;
            wrestler_start_move(w, slot, mem_u8(A_MOVE_FOLLOWUP + 548u * (u32)slot + (u32)(s32)w->move_num) + 292);
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
        }
        w->state_step = w->state_step + 1;
        step = 1;
    }
    if (step == 1) {
        w->action_flags |= (action_flags::Holding | action_flags::BreakUpTarget);
        if (w->state_flags & state_flags::PinStarted) {
            u16 defender_end = d->end_flags;
            if ((defender_end & end_flags::Out) && !(defender_end & end_flags::OutSettled)) {
                w->state_flags = state_flags::Defeated;
                d->state_flags = 0;
            }
            if (!(w->state_flags & state_flags::Outcome) && ((ctx->pressed & btn::R) || match_play_stopped())) {
                w->state_flags |= state_flags::LetGo;
                d->state_flags |= state_flags::Released;
            }
        }
        w->state_flags |= state_flags::PinStarted;
        if (w->anim_frames_left <= 0 || (w->state_flags & (state_flags::LetGo | state_flags::Escaped | state_flags::BrokenUp))) {
            if (w->state_flags & state_flags::Outcome) {
                w->state_flags |= state_flags::Ending;
                s32 end_offset;
                if (w->state_flags & state_flags::BrokenUp)
                    end_offset = 6;
                else
                    end_offset = (w->state_flags & state_flags::Defeated) ? 4 : 2;
                s32 anim = (w->state == state::PinAttacker) ? end_offset + w->anim_id : move_anim_id(w, end_offset);
                wrestler_set_anim(w, anim, 6);
                w->state_step = w->state_step + 1;
            }
        }
        return;
    }
    if (step == 2) {
        if (w->anim_frame == anim_event_frame(w->anim_id, 2))
            host_sfx(1);
        move_table_break(w);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_unpair(w);
            if (w->state_flags & state_flags::BrokenUp)
                wrestler_settle_pose(w);
            else
                wrestler_set_state_now(w, state::SettleAfterAnimation);
        }
        return;
    }
    if (step == 3) {
        Vec3 delta;
        vec_sub(&w->joints[0], &d->joints[0], &delta);
        delta.y = 0.0f;
        wrestler_translate(w, &delta);
        move_table_break(w);
        if (w->anim_frames_left <= 0) {
            d->fall_move = (s16)mem_u16(A_MOVE_ANIMS + 1096u * (u32)(s8)w->move_slot + 2u * (u32)(s32)w->move_num);
            anim_end_apply(w);
            if (mem_u32(w->move + 0x20) & 0x100000)
                w->facing = angle_add(w->facing, 2048);
            w->dir = (angle_diff(d->facing, w->facing) >= 0) ? 3 : 1;
            wrestler_set_anim(w, w->dir == 1 ? 12268 : 12298, 1);
            wrestler_set_step(w, 1);
        }
    }
}

// N64 0x80113860: being pinned (states 0x45, 69, from a cover or a dive, and 0x4B, 75, from a move).
// - Step 0: action_flags 0x180, the attacker's style animation + 1 (in 69 its animation + 1 and
//   fall_move -1 unless scratch_flags 0x01), the hold's damage clock cleared, the escape time
//   (escape_time op 1, at least 15), pin_count + 1, pose_flags 0x400 under rule 0x20 for a legal pin,
//   the mash counter reset.
// - Step 1: mashing (mash_count: one, two or three frames off a press) and the count down; past it
//   the kick-out (held at 0 while stick_pushed, the stick, is set): the attacker's state_flags 0x02, the
//   generic move 19 copied in with its spirit exchange. In 0x4B (75, the pin from a move) damage every 31 frames.
//   When the pair's bounds hit a rope under rule 0x02 in the ring, the rope break: the attacker's
//   state_flags 0x100 under match type 0x80000, else 0x04, with the HUD message when both are in play. The attacker's
//   end bits (0x20) start the end animation (+ 7 broken up, + 5 counted, + 3 otherwise: let go, kicked
//   out, rope break; mode 6).
// - Step 2: move_table_break, then under rule 0x80000 straight to 0x30 (end_flags 0x03
//   cleared), else the end pose when out of the fall (end_flags 0x01) or, in 0x4B only, on the
//   floor or a raised place, after a move with record flag 0x04 or let go (state_flags 0x40); else
//   0x30 with pose_flags 0x10.
// - Step 3 (0x45, landed on by a dive that ends in a pin, state_79_dive): 12901, damage from the diver
//   (rec_c; x 1.25 with its dive_flags 0x80, a dive off a ladder).
// - Step 4: turns a quarter from the attacker's facing, then restarts at step 0 with
//   scratch_flags 0x01.
void state_45_pin_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *a = ctx->rec_a;
    u16 bounds = state_bounds(w, a, nullptr, 0);
    switch (w->state_step) {
    case 0: {
        w->action_flags |= (action_flags::Held | action_flags::BreakUpTarget);
        s32 anim;
        if (w->state == state::PinDefender) {
            anim = a->anim_id + 1;
            if (!(w->scratch_flags & 1))
                w->fall_move = -1;
        } else {
            anim = move_anim_id(a, 1);
        }
        wrestler_set_anim(w, anim, 1);
        mem_w32(A_PIN_HOLD_TICK + 4u * (u32)ctx->slot, 0);
        w->escape = (s16)escape_time(w, a, 1);
        w->pin_count = (s16)(w->pin_count + 1);
        if ((g_match_rules & match_rules::Pin) && ((g_match_rules & match_rules::FallsCountAnywhere) || (w->location & location::InRing)) &&
            (w->role_flags & a->role_flags & role_flags::Legal))
            w->pose_flags |= pose_flags::PinCount;
        if (w->escape < 15)
            w->escape = 15;
        mash_count(w, 0, 0);
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    }
    case 1: {
        w->action_flags |= (action_flags::Held | action_flags::BreakUpTarget);
        s32 mash = mash_count(w, ctx->pressed, 1);
        if (mash == 1)
            w->escape = (s16)(w->escape - 1);
        if (mash == 3)
            w->escape = (s16)(w->escape - 2);
        if (mash == 4)
            w->escape = (s16)(w->escape - 3);
        w->escape = (s16)(w->escape - 1);
        if (w->escape < 0) {
            if (ctx->stick_pushed)
                w->escape = 0;
            if (w->escape < 0 && !(a->state_flags & state_flags::Outcome)) {
                a->state_flags |= state_flags::Escaped;
                wrestler_set_generic_move(w, 19);
                hit_move_copy(w, w);
                spirit_exchange(a, w, w);
            }
        }
        if (w->state == state::PinFromMoveDefender) {
            u32 tick = A_PIN_HOLD_TICK + 4u * (u32)ctx->slot;
            mem_w32(tick, (u32)(mem_s32(tick) + 1));
            if (mem_s32(tick) > 30) {
                hit_move_copy(a, w);
                apply_damage(a, w);
                mem_w32(tick, 0);
            }
        }
        if (bounds && !(a->state_flags & state_flags::Outcome)) {
            if ((g_match_rules & match_rules::RopeBreak) && (w->location & location::InRing)) {
                if (g_match_type & match_type::GuestReferee) {
                    a->state_flags |= state_flags::PinRefRopeBreak;
                } else {
                    a->state_flags |= state_flags::RopeBreak;
                    if (w->role_flags & a->role_flags & role_flags::Legal)
                        host_hud("submission_message", 0, 0);
                }
            }
        }
        if (a->state_flags & state_flags::Outcome)
            w->pose_flags &= (u16)~pose_flags::PinCount;
        u16 attacker_flags = a->state_flags;
        if (attacker_flags & state_flags::Ending) {
            s32 anim;
            if (w->state == state::PinDefender) {
                anim = a->anim_id + 1;
            } else {
                s32 end_offset;
                if (attacker_flags & state_flags::BrokenUp)
                    end_offset = 7;
                else
                    end_offset = (attacker_flags & state_flags::Defeated) ? 5 : 3;
                anim = move_anim_id(a, end_offset);
            }
            wrestler_set_anim(w, anim, 6);
            w->state_step = w->state_step + 1;
        }
        return;
    }
    case 2:
        move_table_break(w);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (g_match_rules & match_rules::FallsCounted) {
            w->pose_flags |= pose_flags::SettleGetUp;
            wrestler_set_state_now(w, state::SettleAfterAnimation);
            w->end_flags &= (u16)~(end_flags::Out | end_flags::OutSettled);
            return;
        }
        if (w->state == state::PinDefender) {
            if (w->end_flags & end_flags::Out) {
                wrestler_settle_pose(w);
                return;
            }
        } else if ((w->location & (location::OnFloor | location::RaisedPlaces)) || (mem_u32(a->move + 0x20) & 4) || (w->state_flags & state_flags::Released) ||
                   (w->end_flags & end_flags::Out)) {
            wrestler_settle_pose(w);
            return;
        }
        w->pose_flags |= pose_flags::SettleGetUp;
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    case 3:
        w->action_flags |= (action_flags::Busy | action_flags::Down);
        wrestler_set_anim(w, 12901, 1);
        hit_move_copy(ctx->rec_c, w);
        if (ctx->rec_c->dive_flags & dive_flags::FromLadder)
            w->hit_move.damage = (u8)(s32)((f64)(s8)w->hit_move.damage * mem_f64(0x80150A50));
        apply_damage(ctx->rec_c, w);
        w->state_step = w->state_step + 1;
        return;
    case 4: {
        w->action_flags |= (action_flags::Busy | action_flags::Down);
        s32 facing_diff = angle_diff(w->facing, a->facing);
        s32 target = angle_add(a->facing, facing_diff < 0 ? -1024 : 1024);
        wrestler_turn_toward(w, target, 22, 0);
        if (w->anim_frames_left <= 0 && a->state_step != 3) {
            wrestler_set_step(w, 0);
            w->scratch_flags |= 1;
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8013F9DC: getting up after an animation that ends crouched or lying (state 0x4E, from
// state_30_settle without pose_flags 0x10): the attacker after a grapple move, a diver, one that dropped
// down for a runner to hop over.
// - Steps 0-1: the get-up animation (mode 6); at its last frame the ready crouch 12171 (idle
//   crouch) and step 3.
// - Step 3, a one-frame window: a pause stands at once; the ground grapple on the opponent
//   (input_stir, 0x46 / 0x47, pose_flags 0x08); the stick goes to the taunt state 27 (0x1B) step 2;
//   C-left the
//   referee's call (input_c_left); else standing up from the crouch (12157, turning toward the
//   opponent over the animation) and step 4 (move_event).
// - The slide (4) and bounds (2) every frame except when step 3 leaves early (the ground grapple, the
//   stick, C-left).
void state_4E(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, get_up_anim(w), 6);
        w->state_step = w->state_step + 1;
        break;
    case 1:
        if (w->anim_frames_left != 1)
            break;
        anim_end_apply(w);
        wrestler_set_anim(w, 12171, 1);
        w->state_step = 3;
        break;
    case 2:
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 3:
        if (!match_play_stopped()) {
            if (input_stir(w, ctx->rec_a, ctx->buttons)) {
                w->pose_flags |= pose_flags::FromCrouch;
                return;
            }
            if (ctx->stick_pushed) {
                wrestler_set_state_now(w, state::Taunt);
                w->state_step = 2;
                return;
            }
            if (input_c_left(ctx))
                return;
        }
        wrestler_set_anim(w, 12157, 1);
        w->turn_step = NM_DIV(angle_diff(w->facing_to_opponent, w->facing), w->anim_player.frame_count);
        w->state_step = w->state_step + 1;
        break;
    case 4:
        w->facing = angle_add(w->facing, w->turn_step);
        move_event(ctx, 0);
        break;
    default:
        break;
    }
    wrestler_slide(w, 4.0f);
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
}

// N64 0x800EA3CC: the L evade (state 0x6B): a backward dodge, 11878 (11877 with trait bit 0x01;
// the two look the same), mode 3, count_timer from 0 counting the frames (grapple_attempt_resolve
// deflects an attempt within 4), bounds (2), move_event.
void state_6B_grapple_evade(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    keep_in_bounds_self(w, 2.0f, 0, 2);
    if (w->state_step == 0) {
        wrestler_set_anim(w, (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleWrestling) ? 11877 : 11878, 3);
        w->count_timer = 0;
        w->state_step = w->state_step + 1;
        return;
    }
    if (w->state_step == 1) {
        w->count_timer = (u16)(w->count_timer + 1);
        move_event(ctx, 0);
    }
}

// ---- the cover from standing (L over a lying opponent: 0x42 / 0x43) ----

enum : u32 {
    T_COVER_OFFSETS = 0x80146330,   // f32[4][2]: (x, z) beside the lying opponent per side (cover_side_pick)
    T_DIR_ANGLES = A_SIDE_ANGLES,      // s32[4]: the facing per side (Wrestler.dir)
    T_APPROACH_SPEED = 0x8014DBE0,  // f32[]: the walk's speed factor per 113 units of turn
};

// N64 0x800EBCA8: which side of a lying wrestler `angle` (the approacher's facing to it) comes
// from: 0 from behind (within 512 of its facing), 2 from in front (1537 or more off), else 3 / 1 by
// the sign; the sides swap by two for a wrestler lying face down (pose_flags 0x01).
s32 cover_side_pick(const Wrestler *lying, s32 angle) {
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
    if (lying->pose_flags & pose_flags::FaceDown)
        side = (side + 2) & 3;
    return side;
}

// N64 0x8012CA34: keep_in_bounds for a wrestler walking an approach curve: pts3 are its three
// control points (moved with it).
u16 keep_in_bounds_pair_c(Wrestler *w, Wrestler *other, f32 scale, Vec3 *pts3, u32 joints) {
    return keep_in_bounds(w, other, nullptr, scale, nullptr, pts3, nullptr, 0, joints, 1);
}

// N64 0x80132374: the walk to a spot, round the opponent (rec_a), as a quadratic curve: beside a lying
// opponent (0x36, 0x38, 0x42, 0x46) or to the foot of the ladder (0xAA).
// - Planning (`advance` 0): with the opponent at O, the walker at W and the spot at T, the middle
//   control point B lies at the mean of |OW| and |OT| from O along the angle half-way between
//   them; the first A at |BW| beyond W along the B -> W direction, the last C at |BT| beyond T
//   along the B -> T direction (all at the walker's height). The step per frame is
//   1 / ((|BW| + |BT|) * a factor by how far the walker must turn (0x8014DBE0, per 113) / 6);
//   returns the number of frames.
// - Advancing (`advance` 1): moves the walker to (1-t)^2/2 * A + ((1-t) t + 1/2) * B + t^2/2 * C
//   and steps t; returns 1 once t has reached 1.
s32 ground_approach_plan(WrestlerCtx *ctx, const Vec3 *target, s32 advance) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    Vec3 *pts = w->approach_pts;
    if (advance) {
        if (1.0 <= (f64)w->approach_t)
            w->approach_t = 1.0f;
        f64 progress = (f64)w->approach_t;
        f32 weight_a = (f32)((1.0 - progress) * (1.0 - progress) * 0.5);
        f32 weight_b = (f32)((1.0 - progress) * progress + 0.5);
        f32 weight_c = (f32)((f64)(w->approach_t * w->approach_t) * 0.5);
        w->pos.x = weight_a * pts[0].x + weight_b * pts[1].x + weight_c * pts[2].x;
        w->pos.z = weight_a * pts[0].z + weight_b * pts[1].z + weight_c * pts[2].z;
        if (1.0 <= (f64)w->approach_t)
            return 1;
        w->approach_t = w->approach_t + w->approach_dt;
        return 0;
    }
    f32 seg[9];
    Vec3 offset = {0.0f, 0.0f, 0.0f};
    f32 walker_dist = segment_distance(&o->pos, &w->pos, seg);
    s32 walker_angle = (s32)seg[7];
    segment_distance(&o->pos, target, seg);
    offset.z = (f32)((f64)(walker_dist + seg[4]) * 0.5);
    s32 target_angle = (s32)seg[7];
    s32 half_turn = angle_diff(walker_angle, target_angle) / 2;
    point_at_offset(&o->pos, &offset, angle_add(target_angle, half_turn), &pts[1]);
    pts[1].y = w->pos.y;
    f32 total = segment_distance(&pts[1], &w->pos, seg);
    s32 back_angle = angle_add((s32)seg[7], 2048);
    offset.z = seg[4];
    point_at_offset(&w->pos, &offset, (s32)seg[7], &pts[0]);
    pts[0].y = w->pos.y;
    segment_distance(&pts[1], target, seg);
    total = total + seg[4];
    s32 turn_band = abs_i(angle_diff(back_angle, (s32)seg[7])) / 113;
    offset.z = seg[4];
    point_at_offset(target, &offset, (s32)seg[7], &pts[2]);
    pts[2].y = w->pos.y;
    f32 duration = (f32)((f64)(total * mem_f32(T_APPROACH_SPEED + 4u * (u32)turn_band)) * (1.0 / 6.0));
    f64 step = 1.0 / (f64)duration;
    w->approach_t = 0.0f;
    s32 frames = (s32)((f64)duration + 1.0);
    w->approach_dt = (f32)step;
    return (s16)frames;
}

// N64 0x80112FE0: the cover from standing (L over a lying opponent; paired with 0x43).
// - Step 0: the walk animation (anim_pick 0) with action_flags 0x01 and pose_flags 0x100, or under pose_flags
//   0x08 only 12173.
// - Step 1: picks the side (cover_side_pick -> dir), the spot beside the opponent (the (x, z) pair
//   at 0x80146330 per side, negated for one lying face down, turned by its facing) and the facing to
//   turn to (0x8014D1D8 per side plus the opponent's facing, + 2048 face down), and plans the walk
//   (ground_approach_plan).
// - Step 2: walks the curve and turns (113 per frame); when both are done, crouching down beside
//   the opponent (12168, posing mode 2) unless pose_flags 0x08.
// - Step 3: at the animation's end, a face-down opponent is first turned over (12358 + 2 * dir,
//   state_flags 0x01), else step 5.
// - Step 4: waits for the end, then wrestler_set_step -1.
// - Step 5: state_flags 0x02 on the opponent, 12256 + 10 * dir (the cover).
// - Step 6: bounds and move_table_break; on the animation's last frame state_flags 0x04 on the
//   opponent (which then pairs both into 0x44 / 0x45).
void state_42_cover_from_standing(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        if (w->pose_flags & pose_flags::FromCrouch) {
            wrestler_set_anim(w, 12173, 3);
        } else {
            w->action_flags |= action_flags::Busy;
            w->pose_flags |= pose_flags::HeadLook;
            wrestler_set_anim(w, anim_pick(ctx, 0, 0), 3);
        }
        w->state_step = w->state_step + 1;
        return;
    case 1: {
        w->dir = (s16)cover_side_pick(o, w->facing_to_opponent);
        Vec3 offset;
        offset.x = mem_f32(T_COVER_OFFSETS + 8u * (u32)w->dir);
        offset.y = 0.0f;
        offset.z = mem_f32(T_COVER_OFFSETS + 8u * (u32)w->dir + 4);
        w->lockup_facing = angle_add(mem_s32(T_DIR_ANGLES + 4u * (u32)w->dir), o->facing);
        if (o->pose_flags & pose_flags::FaceDown) {
            offset.x = -offset.x;
            offset.z = -offset.z;
            w->lockup_facing = angle_add(w->lockup_facing, 2048);
        }
        Vec3 target;
        point_at_offset(&o->pos, &offset, o->facing, &target);
        target.y = w->pos.y;
        ground_approach_plan(ctx, &target, 0);
        w->state_step = w->state_step + 1;
    }
        [[fallthrough]];
    case 2: {
        w->action_flags |= action_flags::Busy;
        if (!(w->pose_flags & pose_flags::FromCrouch))
            w->pose_flags |= pose_flags::HeadLook;
        keep_in_bounds_pair_c(w, o, 4.0f, w->approach_pts, 0xFFFFE);
        s32 done = ground_approach_plan(ctx, nullptr, 1);
        if (done + wrestler_turn_toward(w, w->lockup_facing, 113, 0) != 2)
            return;
        if (!(w->pose_flags & pose_flags::FromCrouch))
            wrestler_set_anim(w, 12168, 2);
        w->state_step = w->state_step + 1;
        return;
    }
    case 3:
        if (w->anim_frames_left > 0 && !(w->pose_flags & pose_flags::FromCrouch))
            return;
        if (o->pose_flags & pose_flags::FaceDown) {
            wrestler_set_anim(w, 2 * w->dir + 12358, 0);
            o->state_flags |= 1;
            w->state_step = w->state_step + 1;
        } else {
            wrestler_set_step(w, 5);
        }
        return;
    case 4:
        if (w->anim_frames_left <= 0)
            wrestler_set_step(w, -1);
        return;
    case 5:
        o->state_flags |= 2;
        wrestler_set_anim(w, 10 * w->dir + 12256, 0);
        w->state_step = w->state_step + 1;
        return;
    case 6:
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        move_table_break(w);
        if (w->anim_frames_left == 1)
            o->state_flags |= 4;
        return;
    default:
        return;
    }
}

// N64 0x80113308: the lying wrestler being covered from standing (paired with 0x42); action_flags 0x09
// every frame.
// - Step 0: lying_anim_settle.
// - Step 1: state_flags 0x02 (the cover starts) -> step 3; 0x01 (being turned over, it lies face
//   down) plays the attacker's animation + 1 (posing mode 6).
// - Step 2: at its end pose_lying_set_flags, anim_end_apply and wrestler_set_step -1.
// - Step 3: once the cover starts (0x02) plays the attacker's animation + 1 (posing mode 1 when
//   it was turned over first, 0x01, else 6).
// - Step 4: bounds, move_table_break; state_flags 0x04 pairs the attacker into 0x44 and itself
//   into 0x45 (the pin).
void state_43_pin_start(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    w->action_flags |= (action_flags::Busy | action_flags::Down);
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1:
        if (w->state_flags & 2) {
            wrestler_set_step(w, 3);
            return;
        }
        if (!(w->state_flags & 1))
            return;
        wrestler_set_anim(w, o->anim_id + 1, 6);
        w->state_step = w->state_step + 1;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        pose_lying_set_flags(w);
        anim_end_apply(w);
        wrestler_set_step(w, -1);
        return;
    case 3:
        if (!(w->state_flags & 2))
            return;
        wrestler_set_anim(w, o->anim_id + 1, (w->state_flags & 1) ? 1 : 6);
        w->state_step = w->state_step + 1;
        return;
    case 4:
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        move_table_break(w);
        if (w->state_flags & 4)
            wrestler_pair_set_state_move(o, state::PinAttacker, w, state::PinDefender);
        return;
    default:
        return;
    }
}
// N64 0x800E97B8: state 0x63, hit while lying (a ground attack: 0x61 bare-handed, 0x28 with a weapon,
// 0x62 running; or a dive): action_flags 0x09 every frame.
// - Step 0: the damage (apply_damage by rec_c) adds to down_damage, the damage total, and
//   down_hits, the number of hits, goes up by one.
// - Step 1: one sitting up or on all fours (action_flags 0x10) hit by an attacker in 0x61 (the
//   bare-handed ground attack; not 0x28 or 0x62) with fewer than 5 hits so far rolls the chance for
//   the damage total's band (0x80145048: s16 threshold, s16 chance) to stay sitting (scratch_flags
//   0x01). Unless staying, the total and the hit number are cleared.
// - Step 1, the animation: a ground attack knocks the seated wrestler flat (12204; 12229 from all
//   fours, pose_flags 0x01) or, staying, only rocks it (12218 head snaps back; 12243 on all fours);
//   +1 when facing away from the opponent (|angle_diff| >= 1025): 12205 slower fall back, 12230
//   more violent, 12219 light reaction from behind, 12244 hit hard on all fours. Else by the
//   blow's damage (last_damage: below 11, 11-30, above) 12901-12903 (12904-12906 with pose_flags 0x01).
// - Step 2: kept in bounds; when it ends, down again (0x31 at step 1): unless the aftermath took
//   over, the escape time anew with misc_flags 0x4000, else 15 less. One that stayed sitting too: the
//   scratch_flags 0x01 test here never holds, as wrestler_set_state_now has just cleared it.
void state_63_hit_while_down(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->action_flags |= (action_flags::Busy | action_flags::Down);
    switch (w->state_step) {
    case 0: {
        s32 damage = apply_damage(ctx->rec_c, w);
        w->down_damage = (u16)(w->down_damage + damage);
        w->down_hits = (u8)(w->down_hits + 1);
        lying_anim_settle(w);
        w->state_step++;
        return;
    }
    case 1: {
        if ((w->action_flags & action_flags::Sitting) && ctx->rec_a->state == state::BareHandedGroundAttack && (s8)w->down_hits < 5) {
            s32 band = 0;
            while (!(mem_s16(0x80145048 + 4u * (u32)band) >= (s16)w->down_damage))
                band++;
            if (chance_check(mem_s16(0x8014504A + 4u * (u32)band)))
                w->scratch_flags |= 1;
        }
        if (!(w->scratch_flags & 1)) {
            w->down_damage = 0;
            w->down_hits = 0;
        }
        s32 anim;
        if (w->action_flags & action_flags::Sitting) {
            if (w->scratch_flags & 1)
                anim = (w->pose_flags & pose_flags::FaceDown) ? 12243 : 12218;
            else
                anim = (w->pose_flags & pose_flags::FaceDown) ? 12229 : 12204;
            anim += abs_i(angle_diff(w->facing, w->facing_to_opponent)) >= 1025 ? 1 : 0;
        } else {
            s32 damage = w->last_damage;
            s32 damage_band = damage >= 31 ? 2 : (damage >= 11 ? 1 : 0);
            anim = damage_band + ((w->pose_flags & pose_flags::FaceDown) ? 12904 : 12901);
        }
        wrestler_set_anim(w, anim, 6);
        pose_lying_set_flags(w);
        w->state_step++;
        return;
    }
    case 2:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::LyingDown);
        w->state_step = 1;
        if (w->scratch_flags & 1)
            return;
        if (move_aftermath_check(ctx->rec_c, ctx->rec_c, w, 1))
            return;
        if (w->misc_flags & misc_flags::AltDamage)
            w->escape = (s16)escape_time(w, ctx->rec_a, 0);
        else
            w->escape = (s16)(w->escape - 15);
        return;
    default:
        return;
    }
}

// N64 0x800E6638: state 0x17, draped over the ropes.
// - Step 0: knocked back onto them (12147, pair_scripted_place, then the slide).
// - Step 1: until it ends, then step 2.
// - Step 2: the escape time anew (kind 9), fall_chance and the mash count cleared.
// - Step 3: the hang, dazed with the arms slung back over the top rope (12148, fall_chance + 1).
// - Step 4 (frame_flags 0x10): when the match has ended (match flag 0x40) with end_flags 0x04 straight
//   to step 5, else the recovery (recover_tick by the presses) to step 5, or, with the stay-down input
//   held (stick_pushed), the escape time zeroed.
// - Step 5: getting up off the ropes (12149) with the events.
// - Step 6: hit while hanging there (12150, the damage from rec_a), then step 7 until it ends, back
//   to step 3. The machine code passes the context's +48, rec_a, the wrestler's own opponent (0x800E6798), where
//   state_2D_knocked_down passes +56, rec_c, the one who struck. Only strike_land sends a wrestler here, and it makes
//   the striker both pair_other and, unless the striker's partner is the one hit, the opponent. So the two differ
//   when the wrestler is struck by its own tag partner (the damage is then worked out with its opponent as the
//   attacker) or when its opponent changes before this step runs.
void state_17_on_ropes(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        pair_scripted_place(w, nullptr);
        wrestler_set_anim(w, 12147, 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(ctx->self, nullptr);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_step(w, 2);
        return;
    case 2:
        w->escape = (s16)escape_time(w, nullptr, 9);
        w->fall_chance = 0;
        mash_count(w, 0, 0);
        w->state_step++;
        [[fallthrough]];
    case 3:
        wrestler_set_anim(w, 12148, 3);
        w->fall_chance = (u8)(w->fall_chance + 1);
        w->state_step++;
        [[fallthrough]];
    case 4:
        w->frame_flags |= frame_flags::DrapedOnRopes;
        if ((g_match_flags[1] & match_flags1::MatchOver) && (w->end_flags & end_flags::WonFall)) {
            w->state_step++;
            return;
        }
        if (!recover_tick(w, ctx->pressed))
            return;
        if (ctx->stick_pushed) {
            w->escape = 0;
            return;
        }
        w->state_step++;
        return;
    case 5:
        wrestler_set_anim(w, 12149, 3);
        move_event(ctx, 0);
        return;
    case 6:
        apply_damage(ctx->rec_a, w);
        wrestler_set_anim(w, 12150, 2);
        w->state_step++;
        return;
    case 7:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_step(w, 3);
        return;
    default:
        return;
    }
}



// N64 0x8011E2F0: state 0x70, knocked over the top rope.
// - Step 0, hit while draped over the ropes (scratch_flags 0x01, set with the state by strike_land,
//   dive_land_hit and run_collide): 12151 (12152 in the cage match). This fall does not change the place in step 0
//   as the other two do: the wrestler stays in the ring's place (and gets no slide or bounds in step 1) until the
//   animation ends, when anim_end_apply takes the record's end place. 12151's is the floor; 12152's is 0, keep the
//   place, so in the cage he ends in the ring and takes generic move 17's damage there.
// - Step 0, off the apron (location now 0x04, facing the side's angle, on the apron line): 12911 with
//   hit_flags 0x1000, 12908 with 0x400 or on side 0 within 140 of the middle, else 12909.
// - Step 0, from the ring, after the slide to the ropes (pair_scripted_place): 20% out to the floor
//   (0x04: 12143 / 12144 from behind or in front, hit_flags 0x2000000) or else onto the apron
//   (0x02: 12145 / 12146).
// - Step 1: the fall off the apron (12908-12911) slides (8.0, pose_flags 0x6000) from frame 22; the fall
//   over the ropes (12143-12146) the slide with bounds by the side (768 / 3072, location 0x01 for that
//   while).
// - Step 1, when it ends on the apron: the damage as generic move 18 and the settle (0x30, count_timer
//   the escape time, the mash count reset).
// - Step 1, when it ends anywhere else: generic move 23 / 24 / 17 (12908 / 12909 / else) and the
//   damage, then on the floor below 25 health, when down_count_allowed, the dazed get-up (12162 /
//   12163 face down, step 2; into 0x32), else wrestler_settle_pose.
// - hit_flags NoDamage (0x80000) is never read here (the machine code tests only 0x1000, 0x400 and 0x2000000), so
//   the landing damage is applied whatever the flag says.
// - Step 2: the slide (8.0), bounds, and at the end of the events (0x200) the escape time and mash
//   count.
void state_70_over_ropes(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 anim;
        if (w->scratch_flags & 1) {
            anim = (g_match_type & match_type::Cage) ? 12152 : 12151;
        } else if (w->location & location::OnApron) {
            w->location = (u16)((w->location & (u16)~location::AnyPlace) | location::OnFloor);
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)w->ring_zone);
            apron_line_pos(w, &w->pos);
            u32 hit_bits = w->hit_flags;
            if (hit_bits & hit_flags::OffApronByFloorStrike)
                anim = 12911;
            else if (hit_bits & hit_flags::OffApron)
                anim = 12908;
            else if (w->ring_zone != ring_side::Far)
                anim = 12909;
            else if (-140.0 < (f64)w->pos.x && (f64)w->pos.x < 140.0)
                anim = 12908;
            else
                anim = 12909;
        } else {
            pair_scripted_place(w, nullptr);
            bool from_behind = (w->hit_flags & hit_flags::FromBehind) != 0;
            if (chance_check(200)) {
                w->location = (u16)((w->location & (u16)~location::AnyPlace) | location::OnFloor);
                anim = from_behind ? 12143 : 12144;
            } else {
                w->location = (u16)((w->location & (u16)~location::AnyPlace) | location::OnApron);
                anim = from_behind ? 12145 : 12146;
            }
        }
        wrestler_set_anim(w, anim, 2);
        w->state_step++;
        return;
    }
    case 1: {
        s32 anim = w->anim_id;
        if (anim == 12911 || anim == 12908 || anim == 12909) {
            if (w->anim_frame >= 22) {
                w->pose_flags |= pose_flags::InMove | pose_flags::Sliding;
                wrestler_slide(w, 8.0f);
                keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
            }
        } else if (anim >= 12143 && anim < 12147) {
            pair_slide_step(w, nullptr);
            u32 side_mask = (w->dir & 1) ? 3072 : 768;
            w->location |= location::InRing;
            keep_in_bounds_self(w, 2.0f, side_mask, 0xFFFFE);
            w->location &= (u16)~location::InRing;
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->location & location::OnApron) {
            wrestler_set_generic_move(w, 18);
            hit_move_copy(w, w);
            apply_damage(ctx->rec_a, w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);
            w->count_timer = (u16)escape_time(w, ctx->rec_a, 0);
            mash_count(w, 0, 0);
            return;
        }
        anim = w->anim_id;
        wrestler_set_generic_move(w, anim == 12908 ? 23 : (anim == 12909 ? 24 : 17));
        hit_move_copy(w, w);
        apply_damage(ctx->rec_a, w);
        if ((w->location & location::OnFloor) && wrestler_health_eff(w) < 25 && down_count_allowed(w)) {
            pose_lying_set_flags(w);
            wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 12163 : 12162, 1);
            w->state_step++;
            return;
        }
        wrestler_settle_pose(w);
        return;
    }
    case 2:
        w->pose_flags |= pose_flags::InMove | pose_flags::Sliding;
        wrestler_slide(w, 8.0f);
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (move_event(ctx, 0x200)) {
            w->count_timer = (u16)escape_time(w, ctx->rec_a, 0);
            mash_count(w, 0, 0);
        }
        return;
    default:
        return;
    }
}



// N64 0x80133CC0: state 0x38, picking a downed opponent up (paired with 0x39; action_flags 0x01, pose_flags
// 0x100).
// - Step 0: anim_pick's walk over.
// - Step 1, the plan: to the side of it the wrestler already is on (80 out; 9 along, 0 for one sitting
//   not face down, -9 for one face down not sitting), facing a quarter turn in from it; pickup_anims the
//   row (0x8014DC50: start 12248/12250/12254/12252, lift, finish, finish with state_flags 0x02, let-go;
//   0x8014DC78 for one sitting: lift 12206/12208/12233/12231, finish, finish with 0x02; row = side + 2
//   when face down). 0x39 plays each one + 1.
// - Step 2: walks there (ground_approach_plan, 56 a frame) and starts the first animation (state_flags
//   0x01 tells 0x39; one sitting skips to step 4, state_flags 0x08).
// - Step 3: at its end with R still held goes on; otherwise step 7 (state_flags 0x04) with the row's
//   let-go animation.
// - Step 4: at its end the row's finish, or with state_flags 0x02 the one after it (and face down,
//   pose_flags 0x01, state_flags 0x10).
// - Step 5, at its end: state_flags 0x10 into the squatting rear grapple (11909; the face-down opponent
//   plays 11910), then step 6's wait; state_flags 0x02: settles (wrestler_settle_pose); else 0x30
//   (SettleAfterAnimation). Both unpair.
// - Step 6: the opponent's style 1 until 0x39 moves the pair on.
// - Step 7: the events.
void state_38_pickup_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    auto next_anim = [&](s32 mode) {
        s32 anim = mem_s16(w->pickup_anims);
        w->pickup_anims += 2;
        wrestler_set_anim(w, anim, mode);
    };
    switch (w->state_step) {
    case 0:
        w->action_flags |= action_flags::Busy;
        w->pose_flags |= pose_flags::HeadLook;
        wrestler_set_anim(w, anim_pick(ctx, 0, 0), 3);
        w->state_step++;
        return;
    case 1: {
        Vec3 offset, target;
        s32 turn, row;
        if (angle_diff(o->facing, w->facing_to_opponent) < 0) {
            offset.x = -80.0f;
            turn = 1024;
            row = 0;
        } else {
            offset.x = 80.0f;
            turn = -1024;
            row = 1;
        }
        offset.y = 0.0f;
        if (o->pose_flags & pose_flags::FaceDown) {
            row += 2;
            offset.z = (o->action_flags & action_flags::Sitting) ? 9.0f : -9.0f;
        } else {
            offset.z = (o->action_flags & action_flags::Sitting) ? 0.0f : 9.0f;
        }
        point_at_offset(&o->point_120, &offset, o->facing, &target);
        target.y = w->pos.y;
        ground_approach_plan(ctx, &target, 0);
        w->lockup_facing = angle_add(o->facing, turn);
        w->pickup_anims = (o->action_flags & action_flags::Sitting) ? 0x8014DC78u + 6u * (u32)row : 0x8014DC50u + 10u * (u32)row;
        w->state_step++;
        [[fallthrough]];
    }
    case 2: {
        w->action_flags |= action_flags::Busy;
        w->pose_flags |= pose_flags::HeadLook;
        keep_in_bounds_pair_c(w, o, 2.0f, ctx->self->approach_pts, 2);
        s32 done = ground_approach_plan(ctx, nullptr, 1);
        done += wrestler_turn_toward(w, w->lockup_facing, 56, 0);
        if (done != 2)
            return;
        if (o->action_flags & action_flags::Sitting) {
            w->state_step = 4;
            w->state_flags |= 8;
        } else {
            w->state_step++;
        }
        next_anim(2);
        w->state_flags |= 1;
        return;
    }
    case 3:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        if (ctx->buttons & btn::R) {
            w->state_step++;
        } else {
            w->state_step = 7;
            w->pickup_anims += 6;
            w->state_flags |= 4;
        }
        next_anim(0);
        return;
    case 4:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        if (w->state_flags & 2) {
            if (o->pose_flags & pose_flags::FaceDown)
                w->state_flags |= 0x10;
            w->pickup_anims += 2;
        }
        next_anim(0);
        w->state_step++;
        return;
    case 5:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_flags & 0x10) {
            wrestler_set_anim(w, 11909, 1);
            w->state_step++;
            return;
        }
        if (w->state_flags & 2)
            wrestler_settle_pose(w);
        else
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        wrestler_unpair(w);
        return;
    case 6:
        wrestler_set_anim(w, move_anim_id(o, 1), 1);
        return;
    case 7:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80134114: state 0x39, being picked up.
// - Step 0: lying_anim_settle.
// - Step 1 (action_flags 0x01): waits for 0x38's state_flags 0x01, then plays the animation one on from the
//   attacker's. Unless only the attacker is in finisher mode (meter_flags 0x04), or it has role_flags
//   0x01 itself, with health below 129, chance_roll kind 11 is the reversal (state_flags 0x02 on the
//   attacker). One sitting (the attacker's 0x08) goes to step 3.
// - Step 2: at its end the attacker's next + 1 (step 6 on its let-go, 0x04).
// - Step 3: at its end the same; on the attacker's 0x10 the move 0x54 (750 in 1000) or 0x55.
// - Step 4, at its end: on 0x10 held in the attacker's squatting rear grapple (11910, being grappled in
//   a squat; takes the attacker's facing); reversed 0x30 (SettleAfterAnimation); else settles by its
//   end pose (wrestler_settle_pose).
// - Step 5: own style 0, the pair goes to 0x5F / 0x60 (grapple_flags 0x880, 0x884 for move 85).
// - Step 6: at its end back to lying (0x31 step 1).
void state_39_pickup_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->action_flags |= action_flags::Busy;
        if (!(o->state_flags & 1))
            return;
        wrestler_set_anim(w, o->anim_id + 1, 6);
        if (((w->meter_flags & meter_flags::FinisherMode) || !(o->meter_flags & meter_flags::FinisherMode)) && !(w->role_flags & role_flags::RingsideAlly) && wrestler_health_eff(w) < 129 &&
            chance_roll(w, nullptr, 11))
            o->state_flags |= 2;
        w->state_step = (o->state_flags & 8) ? 3 : w->state_step + 1;
        return;
    case 2:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, o->anim_id + 1, 0);
        w->state_step = (o->state_flags & 4) ? 6 : w->state_step + 1;
        return;
    case 3:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, o->anim_id + 1, 0);
        if (o->state_flags & 0x10)
            wrestler_start_move(w, ctx->slot, chance_check(750) ? 0x54 : 0x55);
        w->state_step++;
        return;
    case 4:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (o->state_flags & 0x10) {
            wrestler_set_anim(w, 11910, 1);
            w->facing = o->facing;
            w->state_step++;
            return;
        }
        if (o->state_flags & 2)
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        else
            wrestler_settle_pose(w);
        return;
    case 5:
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        wrestler_pair_set_state_move(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);
        w->grapple_flags = (w->move_num == 85) ? (grapple_flags::Strong | grapple_flags::Rear | grapple_flags::Lockup) : (grapple_flags::Rear | grapple_flags::Lockup);
        o->grapple_flags = w->grapple_flags;
        return;
    case 6:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::LyingDown);
        w->state_step = 1;
        return;
    default:
        return;
    }
}

// N64 0x8001A6AC (main segment): a wrestler starts to show blood, under rule 0x800, except while the
// match is reloaded for an area change (A_AREA_RELOADING): the blood marks on its two textures (texture_stamp_layer:
// left to the host), the model's flag 0x20 and a mark timer of 7.
void blood_stamp_apply(s32 slot) {
    if (mem_s32(A_AREA_RELOADING) != 0 || !(g_match_rules & match_rules::Bleeding))
        return;
    host_hud("blood_stamp", slot, 0);
    u32 model_flags = 0x800A8BD4 + 624u * (u32)slot;
    mem_w8(model_flags, (u8)(mem_u8(model_flags) | 0x20));
    mem_w8(0x800A9458 + (u32)slot, 7);
}

// N64 0x800E7AD4: state 0x2F, a cut: staggering from a blow that made the wrestler bleed
// (move_aftermath_check, tko_flags 0x02).
// - Start: action_flags 0x01 and bonus_flags 0x02 (one cut a match, outside first blood), the blood marks.
// - The reaction: 12622 (hit hard from behind, falls forward and spins onto its back) at a slump
//   (tko_flags 0x04) or with pose_flags 0x02, else 12621 (touches its forehead, sees the blood, falls
//   backwards); from a move's end pose (0x08) its pose animation (0x8014DA98), then 12623 / 12624 (pose_flags
//   0x01), a reaction on the mat: the body stays down throughout, and they end lying again (poses 38 / 39).
// - Last step: with tko_flags 0x80 (first blood) the bell 2 frames before the end and on the last
//   frame end_flags 0xC0: the fall.
// - At the end under a guest referee (match type 0x80000 with rule 0x1000): misc_flags 0x800, which is
//   what the referee's call waits for.
// Was state_2F_ropes_step_through.
// (IDA's chunks at 0x800E7B54 and 0x800E7BF8 are part of this handler: checked, match.)
void state_2F_bleeding(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    switch (w->state_step) {
    case 0:
        w->action_flags |= action_flags::Busy;
        w->bonus_flags |= bonus_flags::Bled;
        blood_stamp_apply(ctx->slot);
        if (w->tko_flags & tko_flags::FromSlump) {
            wrestler_set_anim(w, 12622, 3);
        } else if (w->tko_flags & tko_flags::FromLyingPose) {
            wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)(s32)(s8)w->end_pose), 1);
            w->state_step++;
            return;
        } else {
            wrestler_set_anim(w, (w->pose_flags & pose_flags::FromBehind) ? 12622 : 12621, 3);
        }
        w->state_step = 2;
        return;
    case 1:
        wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 12624 : 12623, 6);
        w->state_step++;
        return;
    case 2:
        if (w->tko_flags & tko_flags::FirstBlood) {
            if (w->anim_frame == w->anim_player.frame_count - 2)
                host_sfx(1);
            if (w->anim_frames_left == 1)
                w->end_flags |= (end_flags::Tko | end_flags::FirstBlood);
        }
        if (move_event(ctx, 512) && (g_match_type & match_type::GuestReferee) && (g_match_rules & match_rules::FirstBlood))
            w->misc_flags |= misc_flags::Beaten;
        return;
    default:
        return;
    }
}

// N64 0x80136D90: which ground grapple the attacker's side, the victim's sitting and which way it lies give
// (0x8014DC90 by ground_side 0x01, action_flags 0x10, ground_side 0x02).
// - The table, s16 x8, index 4 * head side + 2 * sitting + face down: at the legs 240 / 242 (flat, face
//   up / down) and 248 / 250 (sitting up / on all fours); at the head 236 / 238 and 244 / 246.
// - It only picks the move. Whether that move ends in a hold (0x48 / 0x49) or a pin (0x4A / 0x4B) is the
//   move record's flags 0x400-0x1000 / 0x200 (move_chain_check), so it differs by move set: in the
//   emulator (2026-12-20) 246, at the head of one on all fours, went to the pin pair and the move at one
//   lying flat face down to the hold.
// - In finisher mode at one lying flat: the attacker's finisher for that move when its attrs +60 bit
//   allows (236 / 238 / 240 / 242 to 155-158).
// - With ground_side 0x10 (started with A+B held in finisher mode, input_stir): the attacker does the
//   opponent's own move for that place, or the opponent's finisher when the opponent's bit allows.
// - Returns 1 with the victim's answer (the move + 1) when it reversed (ground_side 0x08): 0x47 goes to 0x46's
//   counter. The victim's state_flags 0x10 is tested too, but only the drag (0x47 step 4) sets it, never before this.
static s32 ground_grapple_start(Wrestler *w, Wrestler *o) {
    u8 side_bits = w->ground_side;
    s32 table_index = ((side_bits & ground_side::AtHead) << 2) + ((o->action_flags & action_flags::Sitting) ? 2 : 0) + ((side_bits & ground_side::FaceDown) ? 1 : 0);
    s32 base = mem_s16(0x8014DC90 + 2u * (u32)table_index);
    auto finisher = [&](const Wrestler *who) {
        u16 bits = mem_u16(who->attrs + offsetof(WrestlerAttrs, has_move_b));
        switch (base) {
        case 236: return (bits & 0x1000) ? 155 : base;
        case 238: return (bits & 0x2000) ? 156 : base;
        case 240: return (bits & 0x4000) ? 157 : base;
        case 242: return (bits & 0x8000) ? 158 : base;
        default: return base;
        }
    };
    s32 move_id = base;
    if ((w->meter_flags & meter_flags::FinisherMode) && !(o->action_flags & action_flags::Sitting))
        move_id = finisher(w);
    if (side_bits & ground_side::FinisherGrab)
        wrestler_start_move(w, o->slot, finisher(o));
    else
        wrestler_start_move(w, w->slot, move_id);
    if ((side_bits & ground_side::Reversed) || (o->state_flags & 0x10)) {
        wrestler_start_move(o, o->slot, base + 1);
        return 1;
    }
    return 0;
}

// N64 0x80136FBC: a press of A, B, L or R by one being taken (not when only the attacker is in
// finisher mode, nor for a ringside ally, role_flags 0x01) gets one try, ground_side 0x04: chance_roll
// kind 0 is a reversal, 0x08.
static void ground_grapple_defend(Wrestler *w, Wrestler *o, u16 pressed) {
    if (!(w->meter_flags & meter_flags::FinisherMode) && (o->meter_flags & meter_flags::FinisherMode))
        return;
    if (w->role_flags & role_flags::RingsideAlly)
        return;
    if ((o->ground_side & ground_side::ReversalTried) || !(pressed & (btn::A | btn::B | btn::L | btn::R)))
        return;
    o->ground_side |= ground_side::ReversalTried;
    if (chance_roll(w, nullptr, 0))
        o->ground_side |= ground_side::Reversed;
}

// N64 0x80132E7C: recover_tick for one held down: 3 times in 4 the time down gets its frame back. Returns
// 1 once it is out, unless the stay-down input holds it at 0.
static s32 recover_tick_ground(Wrestler *w, u16 pressed, s32 stay) {
    recover_tick(w, pressed);
    if (chance_check(750))
        w->escape = (s16)(w->escape + 1);
    if (w->escape > 0)
        return 0;
    if (stay) {
        w->escape = 0;
        return 0;
    }
    return 1;
}

// N64 0x80136240: state 0x46, a ground grapple on a downed opponent (0x47). With pose_flags
// 0x08 (FromCrouch: straight from the get-up crouch, 0x4E) it is crouched already.
// - Step 0: the walk's animation (12173 with pose_flags 0x08).
// - Step 1, the place: ground_side 0x01 if at its head (upper body) side, 0x02 if it lies face down;
//   80, 110, 130, 140 or 150 along it (action_flags 0x10 sitting; ground_side 0x20 a drag). The head side
//   is behind its facing face up and ahead of it face down; ground_grapple_start's table and the RAM
//   check in pins_and_holds.md (236 the head move, 240 the leg move) fix which bit is which.
// - Step 2: walks there and crouches (12168) unless pose_flags 0x08.
// - Step 3 (ground_side 0x20: a drag): C-left held in the ring or on the floor drags it (step 6,
//   the distance and angle to keep in match_a +0x3E0, 24 bytes a slot); else 0x36 / 0x37 at step 3 / 1
//   (flipping it over). Otherwise step -1, the move.
// - Step 4: ground_grapple_start: the answer (state_flags 0x02) or the move (0x01).
// - Step 5: follow, events 9344.
// - Step 6, the lift by an arm: face up 12326 (ground_side 0x01, by the left arm) or 12334 (by the
//   right arm); face down (ground_side 0x02) 12342 (by the right arm) or 12350 (by the left arm); then
//   + 2.
// - Step 7, the drag: the opponent is pulled round by the d-pad, 14 a frame; releasing C-left, or it
//   escaping (0x10), ends it (state_flags 0x20) with animation + 4.
// - Step 8: the events.
void state_46_ground_grapple_approach(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    u32 drag_keep = 0x80159460 + 24u * (u32)ctx->slot;
    switch (w->state_step) {
    case 0: {
        s32 anim = 12173;
        if (!(w->pose_flags & pose_flags::FromCrouch)) {
            w->action_flags |= action_flags::Busy;
            w->pose_flags |= pose_flags::HeadLook;
            anim = anim_pick(ctx, 0, 0);
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step++;
        return;
    }
    case 1: {
        if (o->pose_flags & pose_flags::FaceDown)
            w->ground_side |= ground_side::FaceDown;
        Vec3 body_point;
        if (o->action_flags & action_flags::Sitting) {
            Body body;
            lying_body_axis(o, &body);
            body_point = body.center;
        } else {
            body_point = o->point_120;
        }
        s32 angle_gap = abs_i(angle_diff(o->facing, angle_to(&w->point_120, &body_point)));
        if ((o->pose_flags & pose_flags::FaceDown) ? !(angle_gap < 1025) : angle_gap < 1024)
            w->ground_side |= ground_side::AtHead;
        Vec3 offset = {0.0f, 0.0f, 0.0f};
        u8 side_bits = w->ground_side;
        bool plain = (side_bits & ground_side::Reposition) || !(o->action_flags & action_flags::Sitting);
        if (side_bits & ground_side::AtHead)
            offset.z = (plain || (o->pose_flags & pose_flags::FaceDown)) ? -130.0f : -80.0f;
        else
            offset.z = plain ? 150.0f : ((o->pose_flags & pose_flags::FaceDown) ? 110.0f : 140.0f);
        if (o->pose_flags & pose_flags::FaceDown)
            offset.z = -offset.z;
        Vec3 target;
        point_at_offset(&o->pos, &offset, o->facing, &target);
        target.y = w->pos.y;
        ground_approach_plan(ctx, &target, 0);
        w->state_step++;
        [[fallthrough]];
    }
    case 2: {
        w->action_flags |= action_flags::Busy;
        if (!(w->pose_flags & pose_flags::FromCrouch))
            w->pose_flags |= pose_flags::HeadLook;
        keep_in_bounds_pair_c(w, o, 4.0f, ctx->self->approach_pts, 0xFFFFE);
        s32 done = ground_approach_plan(ctx, nullptr, 1);
        done += wrestler_turn_toward(w, w->facing_to_opponent, 341, pose_flags::FaceOpponent);
        if (done != 2)
            return;
        if (!(w->pose_flags & pose_flags::FromCrouch))
            wrestler_set_anim(w, 12168, 2);
        w->state_step++;
        return;
    }
    case 3:
        if (w->anim_frames_left > 0 && !(w->pose_flags & pose_flags::FromCrouch))
            return;
        if (!(w->ground_side & ground_side::Reposition)) {
            wrestler_set_step(w, -1);
            return;
        }
        if ((ctx->buttons & btn::CLeft) && (w->location & (location::InRing | location::OnFloor))) {
            f32 segment[9];
            segment_distance(&o->pos, &w->pos, segment);
            mem_w32(drag_keep, 0);
            mem_w32(drag_keep + 4, 0);
            mem_wf32(drag_keep + 8, segment[4]);
            mem_w32(drag_keep + 0x10, (u32)(s32)segment[7]);
            wrestler_set_step(w, 6);
            return;
        }
        wrestler_pair_set_state_now(w, state::FlipDownedOpponentAttacker, o, state::FlipDownedOpponentDefender);
        w->state_step = 3;
        o->state_step = 1;
        return;
    case 4:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (ground_grapple_start(w, o)) {
            w->state_flags |= 2;
            wrestler_set_anim(w, move_anim_id(o, 1), 2);
            return;
        }
        w->state_flags |= 1;
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        w->state_step++;
        return;
    case 5:
        move_table_break(w);
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 9344);
        return;
    case 6: {
        w->state_flags |= 4;
        s32 anim = (w->ground_side & ground_side::AtHead) ? 0x3026 : 0x302E;
        if (w->ground_side & ground_side::FaceDown)
            anim += 16;
        wrestler_set_anim(w, anim, 0);
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, w->anim_id + 2, 0);
        w->state_step++;
        return;
    }
    case 7:
        if (!(o->state_flags & 0x10)) {
            s32 moved = 0;
            s32 dpad = dpad_dir8(ctx->buttons);
            if (dpad) {
                s32 turn_gap = angle_diff(w->facing, mem_s32(A_DPAD_ANGLES + 4u * (u32)dpad));
                if (abs_i(turn_gap) < 1536) {
                    s32 turn = turn_gap >= 0 ? 14 : -14;
                    w->facing = angle_add(w->facing, turn);
                    o->facing = angle_add(o->facing, turn);
                    mem_w32(drag_keep + 0x10, (u32)angle_add(mem_s32(drag_keep + 0x10), turn));
                    moved = 1;
                }
            }
            Vec3 offset = {mem_f32(drag_keep), mem_f32(drag_keep + 4), mem_f32(drag_keep + 8)}, target, step;
            point_at_offset(&o->pos, &offset, mem_s32(drag_keep + 0x10), &target);
            target.y = w->pos.y;
            vec_sub(&w->pos, &target, &step);
            wrestler_translate(w, &step);
            if (moved) {
                vec_from_angle(w->facing, 2.0f, &step);
                wrestler_translate(w, &step);
                wrestler_translate(o, &step);
            }
        }
        if (!(w->anim_frames_left > 0)) {
            if (!(ctx->buttons & btn::CLeft))
                o->state_flags |= 8;
            if (o->state_flags & 0x18) {
                w->state_flags |= 0x20;
                wrestler_set_anim(w, w->anim_id + 4, 1);
                w->state_step++;
            } else {
                wrestler_restart_anim(w, w->anim_id, 1);
            }
        }
        w->wall_dirs = keep_in_bounds_pair(w, o, nullptr, 1.0f, 0xFFFFE);
        return;
    case 8:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80136AA8: state 0x47, taken in a ground grapple (action_flags 0x09).
// - Step 1: the one try (ground_grapple_defend), then by the attacker's state_flags: 0x01 its
//   animation, step 2; 0x02 reversed, the pair goes the other way (70 / 71, step 5 / 2); 0x04 the drag,
//   step 3, its animation + 1 (12327 / 12335 / 12343 / 12351, untagged: partners of the attacker's arm
//   lifts 12326 / 12334 / 12342 / 12350).
// - Step 2: follows, events 6656.
// - Step 3: the attacker's animation + 1.
// - Step 4, being dragged: recover_tick_ground gets it free (state_flags 0x10).
// - Step 5, at the end: state_flags 0x08 lying (0x31 step 1), else 0x30 (SettleAfterAnimation)
//   with pose_flags 0x10 (SettleGetUp: from a lying pose it gets up).
void state_47_ground_grappled(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    w->action_flags |= (action_flags::Busy | action_flags::Down);
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        w->state_step++;
        [[fallthrough]];
    case 1:
        ground_grapple_defend(w, o, ctx->pressed);
        if (o->state_flags & 1) {
            wrestler_set_anim(w, move_anim_id(o, 1), 6);
            w->state_step++;
        } else if (o->state_flags & 2) {
            wrestler_set_anim(w, move_anim_id(w, 0), 6);
            wrestler_pair_set_state_move(w, state::GroundGrappleAttacker, o, state::GroundGrappleDefender);
            w->state_step = 5;
            o->state_step = 2;
            stats_count(w, o, hit_stat::Reversal);
        } else if (o->state_flags & 4) {
            wrestler_set_anim(w, o->anim_id + 1, 6);
            w->state_step = 3;
        }
        return;
    case 2:
        move_table_break(w);
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 6656);
        return;
    case 3:
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, o->anim_id + 1, 0);
        w->state_step++;
        return;
    case 4:
        if (recover_tick_ground(w, ctx->pressed, ctx->stick_pushed))
            w->state_flags |= 0x10;
        if (!(w->anim_frames_left > 0)) {
            if (o->state_flags & 0x20) {
                wrestler_set_anim(w, o->anim_id + 1, 1);
                w->state_step++;
            } else {
                wrestler_restart_anim(w, w->anim_id, 1);
            }
        }
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        return;
    case 5:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_flags & 8) {
            wrestler_set_state_now(w, state::LyingDown);
            w->state_step = 1;
        } else {
            w->pose_flags |= pose_flags::SettleGetUp;
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        }
        return;
    default:
        return;
    }
}

// N64 0x80111AF0: state 0x36, stepping to the side of a downed opponent to flip it (0x37).
// - Step 1: the side by cover_side_pick (0x80146190: offset x, z and the facing, mirrored if it lies
//   face down).
// - Step 2: walks there and crouches (12168).
// - Step 3: the flip, 12366 + 2 x side (12358 face down), state_flags 0x01.
// - Step 4: the events.
void state_36_flip_downed_opponent_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        w->action_flags |= action_flags::Busy;
        w->pose_flags |= pose_flags::HeadLook;
        wrestler_set_anim(w, anim_pick(ctx, 0, 0), 3);
        w->state_step++;
        return;
    case 1: {
        s32 side = cover_side_pick(o, w->facing_to_opponent);
        w->dir = (s16)side;
        u32 entry = 0x80146190 + 12u * (u32)side;
        Vec3 offset = {mem_f32(entry), 0.0f, mem_f32(entry + 4)}, target;
        w->lockup_facing = angle_add(mem_s32(entry + 8), o->facing);
        if (o->pose_flags & pose_flags::FaceDown) {
            offset.x = -offset.x;
            offset.z = -offset.z;
            w->lockup_facing = angle_add(w->lockup_facing, 2048);
        }
        point_at_offset(&o->pos, &offset, o->facing, &target);
        target.y = w->pos.y;
        ground_approach_plan(ctx, &target, 0);
        w->state_step++;
        [[fallthrough]];
    }
    case 2: {
        w->action_flags |= action_flags::Busy;
        w->pose_flags |= pose_flags::HeadLook;
        keep_in_bounds_pair_c(w, o, 2.0f, ctx->self->approach_pts, 2);
        s32 done = ground_approach_plan(ctx, nullptr, 1);
        done += wrestler_turn_toward(w, w->lockup_facing, 113, 0);
        if (done != 2)
            return;
        wrestler_set_anim(w, 12168, 2);
        w->state_step++;
        return;
    }
    case 3: {
        if (w->anim_frames_left > 0)
            return;
        s32 side = cover_side_pick(o, w->facing_to_opponent);
        w->dir = (s16)side;
        wrestler_set_anim(w, 2 * (s32)w->dir + ((o->pose_flags & pose_flags::FaceDown) ? 12358 : 12366), 0);
        w->state_flags |= 1;
        w->state_step++;
        return;
    }
    case 4:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80111DA8: state 0x37, flipped over by 0x36 (action_flags 0x09): on its state_flags 0x01 the attacker's
// animation + 1; 3 frames from the end lying again (0x31 step 1).
void state_37_flipped(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->action_flags |= (action_flags::Busy | action_flags::Down);
        if (!(o->state_flags & 1))
            return;
        wrestler_set_anim(w, o->anim_id + 1, 6);
        w->state_step++;
        return;
    case 2:
        w->action_flags |= action_flags::Busy;
        state_bounds(w, o, nullptr, 0);
        if (!(w->anim_frames_left < 3))
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::LyingDown);
        w->state_step = 1;
        return;
    default:
        return;
    }
}

// N64 0x80123A78: state 0x25, the get-up attack (move 217): turning to the opponent, 22 a frame for the
// first half of the time before it can hit, then 11; strike_hit_test kind 1, strike_land flags 0x100.
void state_25_getup_attack(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, ctx->slot, 217);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        s32 hit_from = w->anim_player.hit_start;
        if (w->anim_frame < hit_from >> 1)
            wrestler_turn_toward(w, w->facing_to_opponent, 22, 0);
        else if (w->anim_frame < hit_from)
            wrestler_turn_toward(w, w->facing_to_opponent, 11, 0);
        s32 target = strike_hit_test(w, 0, 1);
        if (target != -1) {
            w->state_step++;
            strike_land(w, target, strike_flags::GetupAttack);
        }
        break;
    }
    case 2:
        break;
    default:
        return;
    }
    wrestler_slide(w, 2.0f);
    strike_keep_in_bounds(w);
    move_event(ctx, 0);
}

// N64 0x800E848C: state 0x32, dazed on its feet after an animation that ends in pose 4 (the dazed get-up
// of 0x31 steps 4-6, lifted off the mat, a lock-up let go on the apron), walkable and timed-pressable.
// - On the apron (location 0x02): leaning forward on the ropes hurt (12558, facing in, no walking).
// - Else: the dazed idle (12556, walk_step at 4).
// - The time down (recover_tick; the stay-down input holds it at 0), or the match over with this
//   wrestler the winner (end_flags 0x04), ends it: the comical head smack shaking the daze off (12557), or on the apron
//   getting up off the ropes (12559).
// Was state_32_ropes_lean, the apron case only.
void state_32_dazed(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    wrestler_slide(w, 4.0f);
    keep_in_bounds_self(w, 2.0f, 0, 2);
    auto wake = [&]() {
        if (w->location & location::OnApron)
            wrestler_set_anim(w, 12559, 0);
        else
            wrestler_set_anim(w, 12557, 3);
        w->state_step++;
    };
    switch (w->state_step) {
    case 0:
        w->action_flags |= action_flags::Busy;
        if (w->location & location::OnApron) {
            wrestler_set_anim(w, 12558, 0);
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)w->ring_zone);
        } else {
            wrestler_set_anim(w, 12556, 1);
        }
        w->state_step++;
        return;
    case 1:
        if (!(w->location & location::OnApron)) {
            walk_step(ctx, ctx->buttons, 4);
            timed_press_check(w, ctx->buttons, ctx->pressed, 1);
        }
        if ((g_match_flags[1] & match_flags1::MatchOver) && (w->end_flags & end_flags::WonFall)) {
            wake();
            return;
        }
        if (!recover_tick(w, ctx->pressed))
            return;
        if (ctx->stick_pushed) {
            w->escape = 0;
            return;
        }
        wake();
        return;
    case 2:
        if (!(w->location & location::OnApron))
            timed_press_check(w, ctx->buttons, ctx->pressed, 1);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800EAAE4: state 0x97, spinning a dazed opponent (input_c_left_held within 85, L: input_l): it is
// given a facing to end on, away from the attacker if it faces the attacker, else toward it (a turn of a quarter to
// a half), and the way round picks 12560 / 12561. The attacker turns to face it over 6 frames, then the events.
void state_97_spin_dazed(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        o->turn_step = abs_i(angle_diff(w->facing_to_opponent, o->facing)) < 1024 ? angle_add(w->facing_to_opponent, 2048)
                                                                                   : w->facing_to_opponent;
        wrestler_set_anim(w, angle_diff(o->turn_step, o->facing) >= 0 ? 12561 : 12560, 3);
        w->turn_step = angle_diff(w->facing_to_opponent, w->facing) / 6;
        w->count_timer = 0;
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 7)
            w->facing = angle_add(w->facing, w->turn_step);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800EAC40: state 0x98, the dazed one spun: 1/20 of the turn to the facing 0x97 set each frame, for
// 21 frames, so it ends one step past it; if it was slapping the daze off (12557) to its end, anim_pick 1. After the
// 21 frames still dazed (0x32) if it was stumbling (12556), else standing.
void state_98_spun(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    state_bounds(w, ctx->rec_a, nullptr, 0);
    switch (w->state_step) {
    case 0:
        w->count_timer = 0;
        w->turn_step = angle_diff(w->turn_step, w->facing) / 20;
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->facing = angle_add(w->facing, w->turn_step);
        if (w->anim_id == 12557 && !(w->anim_frames_left > 0))
            wrestler_set_anim(w, anim_pick(ctx, 1, 0), 2);
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 21)
            return;
        wrestler_set_state_now(w, w->anim_id == 12556 ? state::Dazed : state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x8010E660: the receiver of the small paired moves 0x3A / 0x3C / 0x40: the attacker's animation + 1,
// then its events.
void state_3B_pair_receiver(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_set_anim(w, ctx->rec_a->anim_id + 1, 2);
        w->state_step++;
    } else if (w->state_step == 1) {
        move_event(ctx, 0x200);
    }
}

// The steps 0x3A, 0x3C and 0x40 share: anim, the scripted slide into place, then the slide and the move's events.
static void small_pair_attacker(WrestlerCtx *ctx, s32 anim) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_set_anim(w, anim, 2);
        pair_scripted_place(w, ctx->rec_a);
        w->state_step++;
    } else if (w->state_step != 1) {
        return;
    }
    pair_slide_step(w, nullptr);
    move_event(ctx, 0);
}

// N64 0x8010E5C8: R at an opponent slumped in the corner, pulling it out: pulling back from head level (12066), or
// with its pose_flags 0x01 pulling it down from head / chest level (12068).
void state_3A_pull_down(WrestlerCtx *ctx) {
    small_pair_attacker(ctx, (ctx->rec_a->pose_flags & pose_flags::FaceDown) ? 12068 : 12066);
}

// N64 0x8010E6D0: L at an opponent slumped in the corner, turning it round there (12070, or 12072 with its pose_flags
// 0x01). Its own animation ends in pose 8 (12071) or 7 (12073), so wrestler_settle_pose puts it back in the slump (0x18
// step 3) with pose_flags 0x01 set or cleared. Nobody goes up the turnbuckle.
void state_3C_corner_turn_round(WrestlerCtx *ctx) {
    small_pair_attacker(ctx, (ctx->rec_a->pose_flags & pose_flags::FaceDown) ? 12072 : 12070);
}

// N64 0x8010E928: yanking an opponent down from the turnbuckle at chest level and throwing it to the mat (12077).
void state_40_yank_down(WrestlerCtx *ctx) {
    small_pair_attacker(ctx, 12077);
}

// N64 0x8010E768: L in a front lock-up in the corner: the flip (12074); with the opponent's reversal_flags 0x06 it is
// flipped into the corner instead (12083, replayed at step 0 until the opponent's 0x3F reversal moves it to 0x3F).
void state_3E_corner_hang_flip(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        if (ctx->rec_a->reversal_flags & (reversal_flags::MoveReversal | reversal_flags::LockupReversal)) {
            wrestler_set_anim(w, 12083, 3);
            return;
        }
        wrestler_set_anim(w, 12074, 3);
        w->state_step++;
    } else if (w->state_step != 1) {
        return;
    }
    move_event(ctx, 0);
}

// N64 0x8010E7F4: the opponent's side of that flip.
// - Either the attacker's animation + 1 (12075), then at its end hung upside down in the corner (0x34).
// - Or, with its own reversal_flags 0x06, the reversal (12082, throwing the attacker into the corner instead):
//   the pair swap roles, it takes 0x3E at step 1 and the attacker this state at step 2 (the move's
//   events 0x25D, then time down, escape_time op 2).
void state_3F_corner_reversal(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        if (w->reversal_flags & (reversal_flags::MoveReversal | reversal_flags::LockupReversal)) {
            wrestler_set_anim(w, 12082, 3);
            wrestler_pair_set_state_move(w, state::LockupCornerHangFlipAttacker, o, state::LockupCornerHangFlipDefender);
            w->state_step = 1;
            o->state_step = 2;
        } else {
            wrestler_set_anim(w, o->anim_id + 1, 3);
            w->grapple_flags = o->grapple_flags;
            w->state_step++;
        }
        return;
    case 1:
        if (w->anim_frames_left == 1) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::HeldUpsideDown);
        }
        return;
    case 2:
        if (move_event(ctx, 0x25D)) {
            w->escape = escape_time(w, nullptr, 2);
            w->fall_chance = 0;
        }
        return;
    default:
        return;
    }
}

// N64 0x8010ED30: hung upside down in the corner (12076, placed by dir, frame_flags 0x08 every frame) until
// recover_tick, or once the match is over if it won the fall (end_flags 0x04); then dropped off, landing
// awkwardly (12081).
void state_34_held_upside_down(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        w->escape = escape_time(w, nullptr, 7);
        w->fall_chance = 0;
        mash_count(w, 0, 0);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        u32 spot = 0x801460D0 + 12u * (u32)(s32)w->dir;
        w->pos = {mem_f32(spot), mem_f32(spot + 4), mem_f32(spot + 8)};
        w->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);
        wrestler_set_anim(w, 12076, 0);
        w->fall_chance++;
        w->state_step++;
    }
        [[fallthrough]];
    case 2:
        w->frame_flags |= frame_flags::HeldUpsideDown;
        if ((g_match_flags[1] & match_flags1::MatchOver) && (w->end_flags & end_flags::WonFall)) {
            wrestler_set_anim(w, 12081, 2);
            w->state_step++;
        } else if (recover_tick(w, ctx->pressed)) {
            if (ctx->stick_pushed) {
                w->escape = 0;
            } else {
                wrestler_set_anim(w, 12081, 2);
                w->state_step++;
            }
        }
        return;
    case 3:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

}  // namespace nm


