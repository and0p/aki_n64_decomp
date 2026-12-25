// The wrestler update: the update passes, the per-slot tick (input, CPU, state handler, animation
// end), wrestler_update and the small per-frame helpers it runs, and the state setters.
#include "nm_funcs.h"

namespace nm {

// ---- state setters ----

// N64 0x800EB5E0
void wrestler_set_state(Wrestler *w, s32 new_state) {
    if (w->state != state::SettleAfterAnimation) {
        w->prev_state = w->state;
        w->prev_step = w->state_step;
    }
    w->state = new_state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->state_timer = 0;
    w->call_flags = 0;
    w->stay_flags = 0;
    w->bounds_override = 0;
    w->update_flags = (w->update_flags & ~update_flags::RunAgain) | update_flags::StateSet;
    w->misc_flags &= (u16)~misc_flags::RunStrikeCamera;
    w->contact_flags &= ~(contact_flags::UnderfootChecked | contact_flags::StrikeDodged);
    w->cage_flags &= ~cage_flags::ShakingClimber;
    w->action_flags |= action_flags::Busy;
    w->pose_flags &= (u16)~pose_flags::PushingDazed;
    if (new_state == 0x01 || new_state == 0x31 || new_state == 0x18 || new_state == 0x32)
        w->misc_flags &= (u16)~(misc_flags::Fouled | misc_flags::FoulVictim);
    if (new_state != 0x31)
        w->misc_flags &= (u16)~misc_flags::Beaten;
}

// N64 0x800EB6D4: also runs the new state again this frame.
void wrestler_set_state_now(Wrestler *w, s32 new_state) {
    wrestler_set_state(w, new_state);
    w->update_flags |= update_flags::RunAgain;
}

// N64 0x800EB760
void wrestler_unpair(Wrestler *w) {
    w->pair_slot = -1;
    w->pair_slot2 = -1;
    w->update_flags &= ~update_flags::PairLeader;
}

// N64 0x800EB704
void wrestler_set_state_free(Wrestler *w, s32 new_state) {
    wrestler_set_state(w, new_state);
    wrestler_unpair(w);
}

// N64 0x800EB730
void wrestler_set_state_free_now(Wrestler *w, s32 new_state) {
    wrestler_set_state_free(w, new_state);
    w->update_flags |= update_flags::RunAgain;
}

// N64 0x800EBA84: turns the facing toward `angle` by at most `step`; on arrival sets `flag` in
// pose_flags and returns 1.
s32 wrestler_turn_toward(Wrestler *w, s32 angle, s32 step, u16 flag) {
    s32 diff = angle_diff(angle, w->facing);
    if (abs_i(diff) < step) {
        w->facing = angle;
        w->pose_flags |= flag;
        return 1;
    }
    w->facing = angle_add(w->facing, diff >= 0 ? step : -step);
    return 0;
}

// ---- animation end ----

// N64 0x80130170
s32 pose_lying(const Wrestler *w) { return (u32)(w->anim_player.pose_class - 20) < 28; }

// N64 0x80130180: for an animation ending lying down (poses 20-47), the side (pose_flags 0x01 on odd
// poses) and the slouch (action_flags 0x10 for poses 44 / 45).
s32 pose_lying_set_flags(Wrestler *w) {
    u8 pose = w->anim_player.pose_class;
    if (!((u32)(pose - 20) < 28))
        return 0;
    if (pose & 1)
        w->pose_flags |= pose_flags::FaceDown;
    else
        w->pose_flags &= (u16)~pose_flags::FaceDown;
    if ((u32)(w->anim_player.pose_class - 44) < 2)
        w->action_flags |= action_flags::Sitting;
    else
        w->action_flags &= (u16)~action_flags::Sitting;
    return 1;
}

// N64 0x801300F0: moves the wrestler to the animation's end place.
void anim_end_location(Wrestler *w) {
    switch (w->anim_player.location) {
    case 1: w->location = (w->location & (u16)~location::AnyPlace) | location::InRing; break;
    case 2: w->location = (w->location & (u16)~location::AnyPlace) | location::OnFloor; break;
    case 3: w->location = (w->location & (u16)~location::AnyPlace) | location::OnApron; break;
    case 6: w->location = (w->location & (u16)~location::AnyPlace) | location::CageWall; break;
    case 7: w->location = (w->location & (u16)~(location::InRing | location::OnApron | location::OnFloor | location::OnLadder | location::LadderTop | location::CageWall)) | location::OnTop; break;
    default: break;
    }
}

// ---- input ----

// N64 0x80132940: applies the slot's button configuration (9 bytes at 0x800A8760 + 9 * pad) to
// one input word: each configured button found is replaced by the action it is set to.
void input_remap(s32 pad, u16 *word) {
    u16 out = *word & 0x1FC0;
    u16 seen = 0;
    u16 bit = 0;
    for (s32 i = 0; i < 8; i++) {
        switch (mem_u8(0x800A8760 + 9 * pad + i)) {
        case 0: bit = 0x8000; break;
        case 1: bit = 0x4000; break;
        case 2: bit = 0x0020; break;
        case 3: bit = 0x0010; break;
        case 4: bit = 0x0008; break;
        case 5: bit = 0x0004; break;
        case 6: bit = 0x0002; break;
        case 7: bit = 0x0001; break;
        case 8: bit = 0x2000; break;
        default: break;  // keeps the previous button, as the original does
        }
        seen |= bit;
        if (*word & bit) {
            *word &= ~bit;
            out |= mem_u16(0x8014DC30 + 2 * i);
        }
    }
    if (*word & ~seen & 0xE03F)
        out |= mem_u16(0x8014DC40);
    *word = out;
}

// N64 0x80132A48: shifts the slot's button histories and fills the combined words.
void input_history_push(s32 slot) {
    InputSlot *in = &g_input[slot];
    for (s32 i = 8; i >= 0; i--) {
        in->held_hist[i + 1] = in->held_hist[i];
        in->pressed_hist[i + 1] = in->pressed_hist[i];
    }
    in->held_hist[0] = in->held;
    in->pressed_hist[0] = in->pressed;
    u16 prev_held = in->held_hist[1];
    u16 prev_pressed = in->pressed_hist[1];
    in->held_prev = prev_held;
    in->held2 = in->held_hist[0] | prev_held;
    in->pressed2 = in->pressed_hist[0] | prev_pressed;
}

// ---- small per-frame helpers ----

// N64 0x800ED9C4: 1 while play is stopped for everyone (the match is over, a cut-scene, a special
// state 0xBE / 0xD0 / 0xD1 under way).
s32 match_play_stopped() {
    if (g_match_flags[1] & match_flags1::MatchOver)
        return 1;
    if (g_match_flags[0] & match_flags0::AreaChange)
        return 1;
    if ((mem_u16(A_RUNIN_FLAGS) & runin_flags::Arrived) && !(g_match_type & (match_type::Singles | match_type::Handicap)))
        return 1;
    if (any_wrestler_leaving_area())
        return 1;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        if ((u32)(w->state - state::DragAttacker) < 2 || w->state == state::WalkInToStart)
            return 1;
    }
    return 0;
}

// N64 0x800EE3B0: the fall while pose_flags 0x8000 (through a broken table).
void airborne_fall_step(Wrestler *w) {
    if (!(w->pose_flags & pose_flags::FallingThroughTable))
        return;
    if (w->anim_player.location == 7) {
        f32 lowest_y = 10000.0f;
        for (s32 i = 1; i < 20; i++) {
            const Vec3 *joint = wrestler_joint(w, i - 1);
            if (joint->y < lowest_y)
                lowest_y = joint->y;
        }
        if (lowest_y < absf(w->fall_vy))
            w->pos.y = w->pos.y - lowest_y;
        else
            w->pos.y = w->pos.y + w->fall_vy;
        w->fall_vy = w->fall_vy + w->fall_accel;
        return;
    }
    if (w->pose_flags & pose_flags::Airborne)
        return;
    f32 y = w->pos.y + w->fall_vy;
    f32 vy = w->fall_vy + w->fall_accel;
    w->pos.y = y;
    w->fall_vy = vy;
    if ((f64)w->pos.y <= 0.0) {
        w->pos.y = 0.0f;
        w->pose_flags &= (u16)~pose_flags::FallingThroughTable;
    }
}

// N64 0x80122AB0: op 0 holds the hit count for 60 frames; op 1 counts down, then clears it.
void hits_taken_decay(Wrestler *w, s32 op) {
    u32 timer_addr = 0x80159270 + 4 * w->slot;
    if (op == 0) {
        mem_w32(timer_addr, 60);
    } else if (op == 1) {
        s32 timer = mem_s32(timer_addr);
        if (timer > 0)
            mem_w32(timer_addr, (u32)(timer - 1));
        else
            w->hits_taken = 0;
    }
}

// N64 0x8011D100: the attitude meter, by op.
// - 0: restart the drift.
// - 1: the 120-frame drift toward 50 (or -8 while hiding outside).
// - 2: the meter modes' countdown.
// - 3: shorten a mode.
// - 4: empty.
// - 5: the taunt (SPECIAL -> finisher mode; 1 when it happened).
// - 7: reset to 50.
s32 spirit_update(Wrestler *w, s32 op) {
    switch (op) {
    case 0:
        w->spirit_timer = 120;
        break;
    case 1:
        if (w->meter_flags & (meter_flags::SpiritEmpty | meter_flags::Special | meter_flags::FinisherMode))
            return 0;
        if (w->location & location::CageWall)
            return 0;
        if (--w->spirit_timer > 0)
            return 0;
        w->spirit_timer = 120;
        if (!(w->location & (location::InRing | location::OnApron)) && (g_wrestlers[w->opponent].location & (location::InRing | location::OnApron))) {
            w->spirit -= 8;
            if (w->spirit > 0)
                return 0;
            w->spirit = 1;
            break;
        }
        if (w->spirit >= 51)
            w->spirit = w->spirit - 1;
        else if (w->spirit != 50)
            w->spirit = w->spirit < 31 ? w->spirit + 3 : w->spirit + 2;
        break;
    case 2:
        if (!(w->meter_flags & (meter_flags::SpiritEmpty | meter_flags::Special | meter_flags::FinisherMode)))
            return 0;
        if (--w->spirit_timer > 0) {
            if (!(w->meter_flags & meter_flags::Special) || w->spirit >= 100)
                return 0;
            w->spirit_timer = 120;
            w->meter_flags = 0;
            break;
        }
        if (w->meter_flags & meter_flags::SpiritEmpty)
            w->spirit = 40;
        if (w->meter_flags & meter_flags::Special)
            w->spirit = 70;
        if (w->meter_flags & meter_flags::FinisherMode)
            w->spirit = 60;
        w->spirit_timer = 120;
        w->meter_flags = 0;
        break;
    case 3:
        if (!(w->meter_flags & (meter_flags::Special | meter_flags::FinisherMode)))
            return 0;
        w->spirit_timer -= 60;
        break;
    case 4:
        w->spirit_timer = 300;
        w->spirit = 0;
        w->meter_flags = meter_flags::SpiritEmpty;
        break;
    case 5:
        if (!(w->meter_flags & meter_flags::Special))
            return 0;
        w->spirit_timer = 600;
        w->meter_flags = meter_flags::FinisherMode;
        return 1;
    case 7:
        w->spirit = 50;
        w->spirit_timer = 120;
        w->meter_flags = 0;
        break;
    default:
        break;
    }
    return 0;
}

// N64 0x80137F24: counts frames while tag_place_flags 0x01 is set; past the limit sets 0x02.
void out_of_place_timer(Wrestler *w) {
    if (!(w->tag_place_flags & tag_place_flags::OutOfPlace)) {
        w->tag_place_flags &= (u8)~tag_place_flags::OutOfPlaceTooLong;
        w->out_of_place_count = 0;
        return;
    }
    w->out_of_place_count++;
    if (mem_s16(0x8014DCA4 + 2 * mem_s8(0x800BD929)) < w->out_of_place_count)
        w->tag_place_flags |= tag_place_flags::OutOfPlaceTooLong;
}

// N64 0x80137F84
void tag_rules_check(Wrestler *w) {
    if ((g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) && (w->role_flags & role_flags::Legal))
        w->tag_state++;
}

// N64 0x8011CCF0: op 0 stops the flash, op 1 counts it down (meter_flags 0x20 while it runs).
void hit_flash(Wrestler *w, s32 op) {
    if (op == 0) {
        w->hit_flash_timer = 0;
        return;
    }
    if (op != 1)
        return;
    w->meter_flags &= ~meter_flags::HitFlash;
    if (--w->hit_flash_timer >= 0)
        w->meter_flags |= meter_flags::HitFlash;
    else
        w->hit_flash_timer = 0;
}

// N64 0x8011D7EC: a fresh run-in (entrant_flags 0x02) is no longer fresh once it is hurt.
void run_in_fresh_clear(Wrestler *w) {
    if (!(w->role_flags & role_flags::RunIn) || !(w->entrant_flags & entrant_flags::FreshRunIn) || w->health_max >= 249)
        return;
    if ((g_match_type & match_type::Championship) && !(w->role_flags & role_flags::CpuControlled))
        return;
    w->entrant_flags &= ~entrant_flags::FreshRunIn;
}

// N64 0x8012C244: per-step automatic movement of a state (flags table 0x8014D3C0).
// - Only when the bit of the state step is in `flags`.
// - In the lock-up 0x51 / 0x52 (grapple_flags 0x600 without 0x100): the mask 768 or 3072 by joint_zone bit 0 of
//   whoever is on the apron (grapple_flags 0x200 the defender, else the attacker).
// - While the opponent is in state `step_from` and the animation is not past the player's byte 0x11: pose_flags
//   0x2000 and no push.
// - Otherwise, unless flags 0x4000000: pose_flags 0x2000 when lying or with flags 0x8000000; the push still runs.
// - The push against the other bodies with the speed 0x8014D268[kind] (none for kind -1).
void state_move_step(WrestlerCtx *ctx, s32 step_from, s32 kind, u32 flags) {
    Wrestler *w = ctx->self;
    u32 bit = 1;
    for (s32 i = 0; i < w->state_step; i++)
        bit <<= 1;
    if (!(flags & bit))
        return;
    u32 mask = 0;
    if (w->state == state::LockupAttacker) {
        u32 lockup_flags = w->grapple_flags;
        if (!(lockup_flags & grapple_flags::CornerSlumped) && (lockup_flags & (grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron))) {
            s32 lead = (lockup_flags & grapple_flags::DefenderOnApron) ? (ctx->rec_a->joint_zone & 1) : (w->joint_zone & 1);
            mask = lead ? 3072 : 768;
        }
    }
    if (w->state == state::LockupDefender) {
        u32 lockup_flags = ctx->rec_a->grapple_flags;
        if (!(lockup_flags & grapple_flags::CornerSlumped) && (lockup_flags & (grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron))) {
            s32 lead = (lockup_flags & grapple_flags::DefenderOnApron) ? (w->joint_zone & 1) : (ctx->rec_a->joint_zone & 1);
            mask = lead ? 3072 : 768;
        }
    }
    if (ctx->rec_a->state == step_from && !(w->anim_player.pair_free_frame < w->anim_frame)) {
        w->pose_flags |= pose_flags::InMove;
        return;
    }
    if (!(flags & 0x4000000)) {
        if (pose_lying(w))
            w->pose_flags |= pose_flags::InMove;
        if (flags & 0x8000000)
            w->pose_flags |= pose_flags::InMove;
    }
    if (kind != -1)
        wrestler_push_apart(w, nullptr, mem_f32(0x8014D268 + 4u * (u32)kind), mask, -1, 1);
}

// N64 0x8012C164
void state_move_step_auto(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->misc_flags & misc_flags::ForcedStayDown)
        return;
    s32 cur_state = w->state;
    u32 flags = mem_u32(0x8014D3C0 + 4 * cur_state);
    s32 step_from = (s32)flags < 0 ? cur_state - 1 : -1;
    if (flags & 0x40000000)
        step_from = cur_state + 1;
    s32 kind = (flags & 0x20000000) ? 3 : -1;
    if (flags & 0x10000000)
        kind = 1;
    if (flags & 0x04000000) {
        if (!(w->anim_player.hit_end < w->anim_frame)) {
            kind = 1;
        } else {
            kind = 3;
            u8 pose = w->anim_player.pose_class;
            if ((u32)(pose - 20) < 28 || pose == 2)
                w->pose_flags |= pose_flags::InMove | pose_flags::Sliding;
        }
    }
    state_move_step(ctx, step_from, kind, flags);
}

// ---- the update ----

// N64 0x800E5890: one slot's state handler, with the context and the per-frame clearing.
void wrestler_update(s32 slot) {
    WrestlerCtx *ctx = &g_wrestler_ctx;
    Wrestler *self = &g_wrestlers[slot];
    ctx->slot = slot;
    ctx->slot_a = self->opponent;
    ctx->slot_b = self->partner;
    ctx->slot_c = self->pair_other;
    ctx->slot_d = self->third_slot;
    ctx->self = self;
    ctx->rec_a = &g_wrestlers[0] + ctx->slot_a;
    ctx->rec_b = &g_wrestlers[0] + ctx->slot_b;
    ctx->rec_c = &g_wrestlers[0] + ctx->slot_c;
    ctx->rec_d = &g_wrestlers[0] + ctx->slot_d;
    InputSlot *in = &g_input[slot];
    ctx->buttons = in->held;
    ctx->pressed = in->pressed;
    ctx->held2 = in->held2;
    ctx->pressed2 = in->pressed2;
    ctx->held_prev = in->held_prev;
    ctx->stick_x = in->stick_x;
    ctx->stick_y = in->stick_y;
    ctx->stick_pushed = (s8)in->stick_pushed;
    self->partner_action_flags = g_wrestlers[self->partner].action_flags;
    self->state_timer++;
    self->tag_place_flags &= (u8)~(tag_place_flags::TagReachSide | tag_place_flags::TagReachCorner);
    self->action_flags &= 0xF810;
    self->location &= (u16)~(location::AtCornerPost | location::BetweenPlaces);
    self->update_flags &= ~update_flags::RunAgain;
    self->meter_flags &= ~meter_flags::DamageExchanged;
    self->run_flags &= (u16)~run_flags::StartupTurn;
    self->cage_flags &= ~(cage_flags::HangingOffCage | cage_flags::AtopCage);
    self->pose_flags &= (u16)~(pose_flags::HeadLook | pose_flags::FaceOpponent | pose_flags::ApronLine | pose_flags::InMove | pose_flags::Sliding);
    self->misc_flags &= (u16)~(misc_flags::ZHeld | misc_flags::KnockdownCue | misc_flags::CornerStumble);
    self->contact_flags &= ~(contact_flags::ContactSfxOther | contact_flags::ContactSfx47 | contact_flags::ContactSfx40 | contact_flags::ContactSilent | contact_flags::ContactSfx55);
    self->frame_flags = 0;
    self->wall_dirs = 0;
    self->act_flags = 0;
    self->contact = 0;
    self->bumped_slot = -1;
    g_frame_bits |= mem_u32(A_SLOT_BITS + 4 * ctx->slot);
    if (ctx->buttons & btn::Z)
        self->misc_flags |= misc_flags::ZHeld;
    if (match_play_stopped()) {
        self->action_flags |= action_flags::Busy;
        ctx->buttons = 0;
        ctx->pressed = 0;
        ctx->stick_pushed = 0;
    }
    if (self->entrant_flags & entrant_flags::NextEntrantPending)
        self->action_flags |= action_flags::Busy;
    airborne_fall_step(self);
    self->pose_flags &= (u16)~pose_flags::Airborne;
    self->ring_zone = ring_zone_of(&self->pos);
    self->joint_zone = ring_zone_of(&self->point_120);
    hits_taken_decay(self, 1);
    spirit_update(self, 2);
    out_of_place_timer(self);
    tag_rules_check(self);
    hit_flash(self, 1);
    run_in_fresh_clear(self);
    timed_press_check(self, ctx->buttons, ctx->pressed, 0);
    state_move_step_auto(ctx);
    self->opp_distance = dist_to(&self->point_120, &ctx->rec_a->point_120);
    self->facing_to_opponent = angle_to(&self->point_120, &ctx->rec_a->point_120);
    state_handler(self->state)(ctx);
}

// N64 0x80118368: one slot's frame: its input (pad or CPU), the state handler (run again while
// update_flags 0x01 asks), then the animation-end bookkeeping.
void wrestler_tick(s32 slot) {
    Wrestler *w = &g_wrestlers[slot];
    if (w->roster_id == -1)
        return;
    InputSlot *in = &g_input[slot];
    if (!(g_match_type & match_type::Demo)) {
        s32 pad = mem_s32(A_SLOT_PAD + 4 * slot);
        const Pad *pad_state = &g_pads[pad];
        in->held = pad_state->held;
        in->pressed = pad_state->pressed;
        input_remap(pad, &in->held);
        input_remap(pad, &in->pressed);
        in->stick_x = pad_state->stick_x;
        in->stick_y = pad_state->stick_y;
        // Z with a C button: switch the slot between the player and the CPU.
        s32 toggle = (pad_state->pressed & btn::Z) ? (pad_state->held & btn::CButtons) != 0 : 0;
        if (toggle) {
            u32 type = g_match_type;
            if ((type & match_type::Singles) && !(mem_u16(A_CPU_TOGGLE_UNLOCK) & 1) && (!(w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)) || (type & match_type::Championship))) {
                toggle = 0;
                type = g_match_type;
            }
            if (type & (match_type::Tag | match_type::TripleThreat | match_type::Cage | match_type::Handicap))
                toggle &= -(s32)(mem_u16(A_CPU_TOGGLE_UNLOCK) & 1);
            if ((type & match_type::Elimination) && !(mem_u16(A_CPU_TOGGLE_UNLOCK) & 1)) {
                if (type & (match_type::TimeLimitDecision | match_type::Championship))
                    toggle = 0;
                else if (g_match_rules & match_rules::Survival)
                    toggle = 0;
            }
            if (toggle) {
                if (w->role_flags & role_flags::CpuControlled) {
                    w->role_flags &= ~role_flags::CpuControlled;
                } else {
                    w->role_flags |= role_flags::CpuControlled;
                    mem_w32(A_AI_BLOCKS + 176 * slot, 0);
                }
                if (g_match_type & match_type::Elimination)
                    mem_w8(A_FALL_TALLIES + 28 * slot + ((w->role_flags & role_flags::CpuControlled) ? 1 : 0), 1);
            }
        }
    }
    if (w->role_flags & role_flags::CpuControlled) {
        if (w->state == state::RunIn) {
            in->held = 0;
            in->pressed = 0;
            in->stick_x = 0;
            in->stick_y = 0;
        } else {
            do
                ai_update((s8)slot);
            while (w->update_flags & update_flags::RunAgain);
            in->held = mem_u16(A_AI_BLOCKS + 176 * slot + 0x0C);
            in->pressed = mem_u16(A_AI_BLOCKS + 176 * slot + 0x0E);
            in->stick_x = mem_s8(A_AI_BLOCKS + 176 * slot + 0x12);
            in->stick_y = mem_s8(A_AI_BLOCKS + 176 * slot + 0x13);
        }
    }
    if (abs_i(in->stick_x) < 41 && abs_i(in->stick_y) < 41)
        in->stick_pushed = 0;
    else
        in->stick_pushed = 1;
    input_history_push(slot);
    do
        wrestler_update(slot);
    while (w->update_flags & update_flags::RunAgain);

    s32 frame = w->anim_frame;
    if (frame == 0)
        frame = 1;
    u16 action_flags_before = w->action_flags;
    if (action_flags_before & action_flags::Busy) {
        if (!(frame < w->anim_player.settled_frame) && w->anim_id != 0x30E7 && w->anim_id != 0x31C9) {
            w->action_flags = action_flags_before | action_flags::Down;
            pose_lying_set_flags(w);
            anim_end_location(w);
        }
    } else {
        if (!(frame < w->anim_player.settled_frame) && w->anim_id != 0x30E7 && w->anim_id != 0x31C9) {
            w->action_flags = action_flags_before | action_flags::Down;
            pose_lying_set_flags(w);
            anim_end_location(w);
        }
        u16 action_flags_now = w->action_flags;
        if (!(action_flags_now & action_flags::Down) && !(frame < w->anim_player.busy_start) && !(w->anim_player.busy_end < frame))
            w->action_flags = action_flags_now | action_flags::Busy;
    }
    w->update_flags |= update_flags::Updated;
}

// N64 0x80117F28: op 0 resets (start slot, state history); op 1 runs the frame's update passes.
void wrestlers_update_all(s32 op) {
    if (op == 0) {
        g_update_first_slot = 0;
        for (s32 i = 0; i < 4; i++)
            for (s32 k = 15; k >= 0; k--)
                g_state_history[i][k] = 0;
        return;
    }
    if (op != 1)
        return;
    for (s32 i = 0; i < 4; i++)
        g_wrestlers[i].update_flags &= ~(update_flags::Updated | update_flags::StateSet);
    wrestler_joints_update();
    // Pass 1: wrestlers in a paired move (update_flags 0x04), each followed by its partners.
    s32 slot = g_update_first_slot;
    do {
        Wrestler *w = &g_wrestlers[slot];
        if ((w->update_flags & update_flags::PairLeader) && !(w->update_flags & update_flags::Updated)) {
            wrestler_tick(slot);
            for (s32 k = 0; k < 2; k++) {
                s32 pair = (&w->pair_slot)[k];
                if (pair != -1 && !(g_wrestlers[pair].update_flags & update_flags::Updated))
                    wrestler_tick(pair);
            }
        }
        slot = (slot + 1) & 3;
    } while (slot != g_update_first_slot);
    // Pass 2: everyone not done yet.
    do {
        if (!(g_wrestlers[slot].update_flags & update_flags::Updated))
            wrestler_tick(slot);
        slot = (slot + 1) & 3;
    } while (slot != g_update_first_slot);
    // Passes 3 and 4: wrestlers whose state asked to run again (update_flags 0x01), around the objects.
    do {
        if (g_wrestlers[slot].update_flags & update_flags::RunAgain)
            wrestler_tick(slot);
        slot = (slot + 1) & 3;
    } while (slot != g_update_first_slot);
    if (g_match_flags[0] & match_flags0::PlayStarted)
        objects_update();
    slot = g_update_first_slot;
    do {
        if (g_wrestlers[slot].update_flags & update_flags::RunAgain)
            wrestler_tick(slot);
        slot = (slot + 1) & 3;
    } while (slot != g_update_first_slot);
    g_update_first_slot = (slot + 1) & 3;

    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->pose_flags & pose_flags::FaceOpponent)
            wrestler_turn_toward(w, angle_to(&w->point_120, &g_wrestlers[w->opponent].point_120), 341, 0);
    }
    objects_cleanup();
    objects_wrestler_contact();
    for (s32 i = 0; i < 4; i++)
        g_human_flags[i] = (g_wrestlers[i].role_flags & role_flags::CpuControlled) ? 0 : 1;
    wrestlers_animate();
    replay_record();
    // The state history: each wrestler's last 16 states other than standing and 0x30.
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        s32 cur_state = w->state;
        if (cur_state == state::SettleAfterAnimation || cur_state == state::Standing)
            continue;
        if (cur_state == g_state_history[i][0] && !(w->update_flags & update_flags::StateSet))
            continue;
        for (s32 k = 15; k > 0; k--)
            g_state_history[i][k] = g_state_history[i][k - 1];
        g_state_history[i][0] = (s16)w->state;
    }
}

// N64 0x8012FEDC: copies each wrestler's posed joints from its model block into the record, and
// point_120 as the midpoint of joint 1 and node 22.
void wrestler_joints_update() {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        const ModelBlock *model = &g_models[i];
        for (s32 j = 1; j < 20; j++)
            *wrestler_joint(w, j - 1) = model->joint[j - 1].pt_a_world;  // joint 1 lands in point_120, overwritten below
        const Vec3 *a = &model->joint[0].pt_a_world, *b = &model->joint[21].pt_a_world;  // joint 1 and node 22
        w->point_120.x = (f32)((f64)(a->x + b->x) * 0.5);
        w->point_120.y = (f32)((f64)(a->y + b->y) * 0.5);
        w->point_120.z = (f32)((f64)(a->z + b->z) * 0.5);
    }
}

// N64 0x8013F7F0: with `bits` 0x2000 and the meter in finisher mode (meter_flags 0x04): the mode ends (0x04 cleared)
// and spirit goes back to 50. No caller or reference found.
void finisher_mode_end(Wrestler *w, u32 bits) {
    if (!(bits & 0x2000))
        return;
    if (!(w->meter_flags & meter_flags::FinisherMode))
        return;
    w->meter_flags &= ~meter_flags::FinisherMode;
    w->spirit = 50;
}

}  // namespace nm
