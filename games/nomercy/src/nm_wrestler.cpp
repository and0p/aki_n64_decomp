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
    w->state_counter = 0;
    w->state_flags = 0;
    w->state_timer = 0;
    w->call_flags = 0;
    w->stay_flags = 0;
    w->bounds_override = 0;
    w->flags88 = (w->flags88 & ~flags88::RunAgain) | flags88::StateSet;
    w->flags8c &= (u16)~flags8c::RunStrikeCamera;
    w->flags8e &= ~(flags8e::UnderfootChecked | flags8e::StrikeDodged);
    w->flags_f7 &= ~flags_f7::ShakingClimber;
    w->flags80 |= flags80::Busy;
    w->flags8a &= (u16)~flags8a::PushingDazed;
    if (new_state == 0x01 || new_state == 0x31 || new_state == 0x18 || new_state == 0x32)
        w->flags8c &= (u16)~(flags8c::Fouled | flags8c::FoulVictim);
    if (new_state != 0x31)
        w->flags8c &= (u16)~flags8c::Beaten;
}

// N64 0x800EB6D4: also runs the new state again this frame.
void wrestler_set_state_now(Wrestler *w, s32 new_state) {
    wrestler_set_state(w, new_state);
    w->flags88 |= flags88::RunAgain;
}

// N64 0x800EB760
void wrestler_unpair(Wrestler *w) {
    w->pair_slot = -1;
    w->pair_slot2 = -1;
    w->flags88 &= ~flags88::PairLeader;
}

// N64 0x800EB704
void wrestler_set_state_free(Wrestler *w, s32 new_state) {
    wrestler_set_state(w, new_state);
    wrestler_unpair(w);
}

// N64 0x800EB730
void wrestler_set_state_free_now(Wrestler *w, s32 new_state) {
    wrestler_set_state_free(w, new_state);
    w->flags88 |= flags88::RunAgain;
}

// N64 0x800EBA84: turns the facing toward `angle` by at most `step`; on arrival sets `flag` in
// flags8a and returns 1.
s32 wrestler_turn_toward(Wrestler *w, s32 angle, s32 step, u16 flag) {
    s32 diff = angle_diff(angle, w->facing);
    if (abs_i(diff) < step) {
        w->facing = angle;
        w->flags8a |= flag;
        return 1;
    }
    w->facing = angle_add(w->facing, diff >= 0 ? step : -step);
    return 0;
}

// ---- animation end ----

// N64 0x80130170
s32 pose_lying(const Wrestler *w) { return (u32)(w->anim_player[AP_END_POSE] - 20) < 28; }

// N64 0x80130180: for an animation ending lying down (poses 20-47), the side (flags8a 0x01 on odd
// poses) and the slouch (flags80 0x10 for poses 44 / 45).
s32 pose_lying_set_flags(Wrestler *w) {
    u8 pose = w->anim_player[AP_END_POSE];
    if (!((u32)(pose - 20) < 28))
        return 0;
    if (pose & 1)
        w->flags8a |= flags8a::FaceDown;
    else
        w->flags8a &= (u16)~flags8a::FaceDown;
    if ((u32)(w->anim_player[AP_END_POSE] - 44) < 2)
        w->flags80 |= flags80::Sitting;
    else
        w->flags80 &= (u16)~flags80::Sitting;
    return 1;
}

// N64 0x801300F0: moves the wrestler to the animation's end place.
void anim_end_location(Wrestler *w) {
    switch (w->anim_player[AP_END_PLACE]) {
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

// N64 0x800EE3B0: the fall while flags8a 0x8000 (through a broken table).
void airborne_fall_step(Wrestler *w) {
    if (!(w->flags8a & flags8a::FallingThroughTable))
        return;
    if (w->anim_player[AP_END_PLACE] == 7) {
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
    if (w->flags8a & flags8a::Airborne)
        return;
    f32 y = w->pos.y + w->fall_vy;
    f32 vy = w->fall_vy + w->fall_accel;
    w->pos.y = y;
    w->fall_vy = vy;
    if ((f64)w->pos.y <= 0.0) {
        w->pos.y = 0.0f;
        w->flags8a &= (u16)~flags8a::FallingThroughTable;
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
        if (w->flags_ee & (flags_ee::SpiritEmpty | flags_ee::Special | flags_ee::FinisherMode))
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
        if (!(w->flags_ee & (flags_ee::SpiritEmpty | flags_ee::Special | flags_ee::FinisherMode)))
            return 0;
        if (--w->spirit_timer > 0) {
            if (!(w->flags_ee & flags_ee::Special) || w->spirit >= 100)
                return 0;
            w->spirit_timer = 120;
            w->flags_ee = 0;
            break;
        }
        if (w->flags_ee & flags_ee::SpiritEmpty)
            w->spirit = 40;
        if (w->flags_ee & flags_ee::Special)
            w->spirit = 70;
        if (w->flags_ee & flags_ee::FinisherMode)
            w->spirit = 60;
        w->spirit_timer = 120;
        w->flags_ee = 0;
        break;
    case 3:
        if (!(w->flags_ee & (flags_ee::Special | flags_ee::FinisherMode)))
            return 0;
        w->spirit_timer -= 60;
        break;
    case 4:
        w->spirit_timer = 300;
        w->spirit = 0;
        w->flags_ee = flags_ee::SpiritEmpty;
        break;
    case 5:
        if (!(w->flags_ee & flags_ee::Special))
            return 0;
        w->spirit_timer = 600;
        w->flags_ee = flags_ee::FinisherMode;
        return 1;
    case 7:
        w->spirit = 50;
        w->spirit_timer = 120;
        w->flags_ee = 0;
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
    if ((g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) && (w->flags_e9 & flags_e9::Legal))
        w->tag_state++;
}

// N64 0x8011CCF0: op 0 stops the flash, op 1 counts it down (flags_ee 0x20 while it runs).
void hit_flash(Wrestler *w, s32 op) {
    if (op == 0) {
        w->hit_flash_timer = 0;
        return;
    }
    if (op != 1)
        return;
    w->flags_ee &= ~flags_ee::HitFlash;
    if (--w->hit_flash_timer >= 0)
        w->flags_ee |= flags_ee::HitFlash;
    else
        w->hit_flash_timer = 0;
}

// N64 0x8011D7EC: a fresh run-in (flags_f1 0x02) is no longer fresh once it is hurt.
void run_in_fresh_clear(Wrestler *w) {
    if (!(w->flags_e9 & flags_e9::RunIn) || !(w->flags_f1 & flags_f1::FreshRunIn) || w->health_max >= 249)
        return;
    if ((g_match_type & match_type::Championship) && !(w->flags_e9 & flags_e9::CpuControlled))
        return;
    w->flags_f1 &= ~flags_f1::FreshRunIn;
}

// N64 0x8012C244: per-step automatic movement of a state (flags table 0x8014D3C0).
// - Only when the bit of the state step is in `flags`.
// - In the lock-up 0x51 / 0x52 (flags78 0x600 without 0x100): the mask 768 or 3072 by joint_zone bit 0 of
//   whoever is on the apron (flags78 0x200 the defender, else the attacker).
// - While the opponent is in state `step_from` and the animation is not past the player's byte 0x11: flags8a
//   0x2000 and no push.
// - Otherwise, unless flags 0x4000000: flags8a 0x2000 when lying or with flags 0x8000000; the push still runs.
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
        u32 lockup_flags = w->flags78;
        if (!(lockup_flags & flags78::CornerSlumped) && (lockup_flags & (flags78::DefenderOnApron | flags78::AttackerOnApron))) {
            s32 lead = (lockup_flags & flags78::DefenderOnApron) ? (ctx->rec_a->joint_zone & 1) : (w->joint_zone & 1);
            mask = lead ? 3072 : 768;
        }
    }
    if (w->state == state::LockupDefender) {
        u32 lockup_flags = ctx->rec_a->flags78;
        if (!(lockup_flags & flags78::CornerSlumped) && (lockup_flags & (flags78::DefenderOnApron | flags78::AttackerOnApron))) {
            s32 lead = (lockup_flags & flags78::DefenderOnApron) ? (w->joint_zone & 1) : (ctx->rec_a->joint_zone & 1);
            mask = lead ? 3072 : 768;
        }
    }
    if (ctx->rec_a->state == step_from && !(w->anim_player[AP_PAIR_FRAME] < w->anim_frame)) {
        w->flags8a |= flags8a::InMove;
        return;
    }
    if (!(flags & 0x4000000)) {
        if (pose_lying(w))
            w->flags8a |= flags8a::InMove;
        if (flags & 0x8000000)
            w->flags8a |= flags8a::InMove;
    }
    if (kind != -1)
        wrestler_push_apart(w, nullptr, mem_f32(0x8014D268 + 4u * (u32)kind), mask, -1, 1);
}

// N64 0x8012C164
void state_move_step_auto(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->flags8c & flags8c::ForcedStayDown)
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
        if (!(w->anim_player[AP_HOLD_FRAME] < w->anim_frame)) {
            kind = 1;
        } else {
            kind = 3;
            u8 pose = w->anim_player[AP_END_POSE];
            if ((u32)(pose - 20) < 28 || pose == 2)
                w->flags8a |= flags8a::InMove | flags8a::Sliding;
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
    ctx->slot_d = self->slot_d;
    ctx->self = self;
    ctx->rec_a = &g_wrestlers[0] + ctx->slot_a;
    ctx->rec_b = &g_wrestlers[0] + ctx->slot_b;
    ctx->rec_c = &g_wrestlers[0] + ctx->slot_c;
    ctx->rec_d = &g_wrestlers[0] + ctx->slot_d;
    InputSlot *in = &g_input[slot];
    ctx->buttons = in->held;
    ctx->pressed = in->pressed;
    ctx->in_0a = in->held2;
    ctx->in_0c = in->pressed2;
    ctx->in_0e = in->held_prev;
    ctx->in_s16_a = in->stick_x;
    ctx->in_s16_b = in->stick_y;
    ctx->in_byte = (s8)in->stick_pushed;
    self->partner_flags80 = g_wrestlers[self->partner].flags80;
    self->state_timer++;
    self->tag_place_flags &= (u8)~(tag_place_flags::TagReachSide | tag_place_flags::TagReachCorner);
    self->flags80 &= 0xF810;
    self->location &= (u16)~(location::AtCornerPost | location::BetweenPlaces);
    self->flags88 &= ~flags88::RunAgain;
    self->flags_ee &= ~flags_ee::DamageExchanged;
    self->flags86 &= (u16)~flags86::StartupTurn;
    self->flags_f7 &= ~(flags_f7::HangingOffCage | flags_f7::AtopCage);
    self->flags8a &= (u16)~(flags8a::HeadLook | flags8a::FaceOpponent | flags8a::ApronLine | flags8a::InMove | flags8a::Sliding);
    self->flags8c &= 0xFF97;
    self->flags8e &= ~(flags8e::ContactSfxOther | flags8e::ContactSfx47 | flags8e::ContactSfx40 | flags8e::ContactSilent | flags8e::ContactSfx55);
    self->frame_flags = 0;
    self->dpad_held = 0;
    self->act_flags = 0;
    self->contact = 0;
    self->_unk068 = -1;
    g_frame_bits |= mem_u32(A_SLOT_BITS + 4 * ctx->slot);
    if (ctx->buttons & btn::Z)
        self->flags8c |= flags8c::ZHeld;
    if (match_play_stopped()) {
        self->flags80 |= flags80::Busy;
        ctx->buttons = 0;
        ctx->pressed = 0;
        ctx->in_byte = 0;
    }
    if (self->flags_f1 & flags_f1::NextEntrantPending)
        self->flags80 |= flags80::Busy;
    airborne_fall_step(self);
    self->flags8a &= (u16)~flags8a::Airborne;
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
// flags88 0x01 asks), then the animation-end bookkeeping.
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
            if ((type & match_type::Singles) && !(mem_u16(A_CPU_TOGGLE_UNLOCK) & 1) && (!(w->flags_e9 & (flags_e9::RingsideAlly | flags_e9::RunIn)) || (type & match_type::Championship))) {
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
                if (w->flags_e9 & flags_e9::CpuControlled) {
                    w->flags_e9 &= ~flags_e9::CpuControlled;
                } else {
                    w->flags_e9 |= flags_e9::CpuControlled;
                    mem_w32(A_AI_BLOCKS + 176 * slot, 0);
                }
                if (g_match_type & match_type::Elimination)
                    mem_w8(A_FALL_TALLIES + 28 * slot + ((w->flags_e9 & flags_e9::CpuControlled) ? 1 : 0), 1);
            }
        }
    }
    if (w->flags_e9 & flags_e9::CpuControlled) {
        if (w->state == state::RunIn) {
            in->held = 0;
            in->pressed = 0;
            in->stick_x = 0;
            in->stick_y = 0;
        } else {
            do
                ai_update((s8)slot);
            while (w->flags88 & flags88::RunAgain);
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
    while (w->flags88 & flags88::RunAgain);

    s32 frame = w->anim_frame;
    if (frame == 0)
        frame = 1;
    u16 flags80_before = w->flags80;
    if (flags80_before & flags80::Busy) {
        if (!(frame < w->anim_player[AP_FRAMES_B]) && w->anim_id != 0x30E7 && w->anim_id != 0x31C9) {
            w->flags80 = flags80_before | flags80::Down;
            pose_lying_set_flags(w);
            anim_end_location(w);
        }
    } else {
        if (!(frame < w->anim_player[AP_FRAMES_B]) && w->anim_id != 0x30E7 && w->anim_id != 0x31C9) {
            w->flags80 = flags80_before | flags80::Down;
            pose_lying_set_flags(w);
            anim_end_location(w);
        }
        u16 flags80_now = w->flags80;
        if (!(flags80_now & flags80::Down) && !(frame < w->anim_player[AP_ACTIVE_FROM]) && !(w->anim_player[AP_ACTIVE_TO] < frame))
            w->flags80 = flags80_now | flags80::Busy;
    }
    w->flags88 |= flags88::Updated;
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
        g_wrestlers[i].flags88 &= ~(flags88::Updated | flags88::StateSet);
    wrestler_joints_update();
    // Pass 1: wrestlers in a paired move (flags88 0x04), each followed by its partners.
    s32 slot = g_update_first_slot;
    do {
        Wrestler *w = &g_wrestlers[slot];
        if ((w->flags88 & flags88::PairLeader) && !(w->flags88 & flags88::Updated)) {
            wrestler_tick(slot);
            for (s32 k = 0; k < 2; k++) {
                s32 pair = (&w->pair_slot)[k];
                if (pair != -1 && !(g_wrestlers[pair].flags88 & flags88::Updated))
                    wrestler_tick(pair);
            }
        }
        slot = (slot + 1) & 3;
    } while (slot != g_update_first_slot);
    // Pass 2: everyone not done yet.
    do {
        if (!(g_wrestlers[slot].flags88 & flags88::Updated))
            wrestler_tick(slot);
        slot = (slot + 1) & 3;
    } while (slot != g_update_first_slot);
    // Passes 3 and 4: wrestlers whose state asked to run again (flags88 0x01), around the objects.
    do {
        if (g_wrestlers[slot].flags88 & flags88::RunAgain)
            wrestler_tick(slot);
        slot = (slot + 1) & 3;
    } while (slot != g_update_first_slot);
    if (g_match_flags[0] & match_flags0::PlayStarted)
        objects_update();
    slot = g_update_first_slot;
    do {
        if (g_wrestlers[slot].flags88 & flags88::RunAgain)
            wrestler_tick(slot);
        slot = (slot + 1) & 3;
    } while (slot != g_update_first_slot);
    g_update_first_slot = (slot + 1) & 3;

    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->flags8a & flags8a::FaceOpponent)
            wrestler_turn_toward(w, angle_to(&w->point_120, &g_wrestlers[w->opponent].point_120), 341, 0);
    }
    objects_cleanup();
    objects_wrestler_contact();
    for (s32 i = 0; i < 4; i++)
        g_human_flags[i] = (g_wrestlers[i].flags_e9 & flags_e9::CpuControlled) ? 0 : 1;
    wrestlers_animate();
    replay_record();
    // The state history: each wrestler's last 16 states other than standing and 0x30.
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        s32 cur_state = w->state;
        if (cur_state == state::SettleAfterAnimation || cur_state == state::Standing)
            continue;
        if (cur_state == g_state_history[i][0] && !(w->flags88 & flags88::StateSet))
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

// N64 0x8013F7F0: with `bits` 0x2000 and the meter in finisher mode (flags_ee 0x04): the mode ends (0x04 cleared)
// and spirit goes back to 50. No caller or reference found.
void finisher_mode_end(Wrestler *w, u32 bits) {
    if (!(bits & 0x2000))
        return;
    if (!(w->flags_ee & flags_ee::FinisherMode))
        return;
    w->flags_ee &= ~flags_ee::FinisherMode;
    w->spirit = 50;
}

}  // namespace nm
