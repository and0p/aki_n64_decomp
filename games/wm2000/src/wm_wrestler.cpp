// wm_wrestler.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_wrestler.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x800EE5D0: one slot's frame: fills the handler context block (0x801588F0) from the record and the
// slot's input entry, clears the per-frame bits, runs the per-frame helpers and calls the state handler.
// No Mercy: wrestler_update (0x800E5890).
// - No context record is passed (the context is the globals block).
// - The opponent's distance and angle come from wrestler_angle_dist_to into the block's +0x30 / +0x38 instead
//   of dist_to / angle_to into the record.
// - No airborne_fall_step, no joint_zone, no contact_flags / contact clears or bumped_slot = -1.
// - The busy bit is +0x40 0x01; hit_flash takes no op; state_move_step_auto gets the block.
// Steps:
// - Context: slots, records, input words (entry 0x80166ED8 + 54 x slot).
// - partner_hold_flags from the partner's byte +0x58; state timer +0x0E counts up; per-frame bits cleared.
// - The slot's bit into the frame bits; Z held; busy while play is stopped or with entrant_flags 0x01.
// - The opponent's angle / distance, ring zone, hit count, spirit, out-of-place clock, tag rules, hit flash,
//   the run-in, timed presses, the state's move step, then the state handler.
void wrestler_update(s32 slot) {
    g_cur_slot = (s8)slot;
    s32 slot_index = (s8)slot;
    if ((u32)slot_index >= 4) WM_UNDECOMPILED("slot out of range");  // the original does not check the slot
    Wrestler *self = &g_wrestlers[slot_index];
    g_cur_opp_slot = self->opponent;
    g_cur_partner_slot = self->partner;
    g_cur_slot_c = self->pair_other;
    g_cur_slot_d = self->third_slot;
    // The records of the four slots (pointers only; nothing is read through them here).
    g_cur_opponent = &g_wrestlers[0] + g_cur_opp_slot;
    g_cur_partner = &g_wrestlers[0] + g_cur_partner_slot;
    g_cur_wrestler = self;
    g_cur_rec_c = &g_wrestlers[0] + g_cur_slot_c;
    g_cur_rec_d = &g_wrestlers[0] + g_cur_slot_d;
    // The slot's input entry (No Mercy's g_input), 54 bytes a slot.
    u32 input = A_INPUT_HELD + 54u * (u32)slot_index;
    g_cur_buttons = mem_u16(input + 0x00);
    g_cur_pressed = mem_u16(input + 0x02);
    g_cur_held2 = mem_u16(input + 0x0A);
    g_cur_pressed2 = mem_u16(input + 0x0C);
    g_cur_stick_x = (s16)mem_u16(input + 0x04);
    g_cur_stick_y = (s16)mem_u16(input + 0x06);
    g_cur_stick_pushed = (u16)(s16)mem_s8(input + 0x08);  // lbu, sign-extended, stored as a halfword
    s32 partner_slot = self->partner;
    if ((u32)partner_slot >= 4) WM_UNDECOMPILED("partner slot out of range");  // the original does not check the slot
    self->partner_hold_flags = g_wrestlers[partner_slot].hold_flags;  // the partner's +0x58 (No Mercy's action_flags)
    g_cur_wrestler->state_timer++;  // the state timer (No Mercy's state_timer)
    g_cur_wrestler->tag_place_flags &= (u8)~(tag_place_flags::TagReachSide | tag_place_flags::TagReachCorner);
    g_cur_wrestler->hold_flags &= (u8)~(hold_flags::InHold | hold_flags::BreakUpTarget | hold_flags::RearHold | hold_flags::NoPartnerSave);
    g_cur_wrestler->place_action_flags &= 0xF4B8;
    g_cur_wrestler->update_flags &= (u16)~update_flags::RunAgain;  // run again
    g_cur_wrestler->meter_flags &= (u8)~meter_flags::DamageExchanged;
    g_cur_wrestler->run_flags &= (u16)~run_flags::StartupTurn;
    g_cur_wrestler->pose_flags &= (u16)~(pose_flags::Airborne | pose_flags::HeadLook | pose_flags::FaceOpponent | pose_flags::ApronLine | pose_flags::InMove | pose_flags::Sliding);
    g_cur_wrestler->misc_flags &= (u16)~(misc_flags::ZHeld | misc_flags::KnockdownCue | misc_flags::CornerStumble);
    g_cur_wrestler->cage_flags &= (u16)~(cage_flags::HangingOffCage | cage_flags::AtopCage);
    g_cur_wrestler->frame_flags = 0;
    g_cur_wrestler->wall_dirs = 0;  // No Mercy's wall_dirs, cleared there too
    g_cur_wrestler->act_flags = 0;
    // The frame bits (No Mercy's g_frame_bits) take the slot's bit (table 0x8014EE38, No Mercy's A_SLOT_BITS).
    mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
    if (g_cur_buttons & btn::Z)
        g_cur_wrestler->misc_flags |= misc_flags::ZHeld;  // Z held
    // No Mercy's match_play_stopped: no control this frame.
    if ((u8)match_play_stopped()) {
        g_cur_wrestler->place_action_flags |= place_action_flags::Busy;  // busy
        g_cur_buttons = 0;
        g_cur_pressed = 0;
        g_cur_stick_pushed = 0;
    }
    if (g_cur_wrestler->entrant_flags & entrant_flags::NextEntrantPending)
        g_cur_wrestler->place_action_flags |= place_action_flags::Busy;  // busy
    // The angle and the distance to the opponent into the context block +0x38 / +0x30 (No Mercy's
    // facing_to_opponent / opp_distance); the callee takes host pointers, so through host temporaries.
    {
        s32 angle;
        f32 dist;
        wrestler_angle_dist_to(g_cur_wrestler, g_cur_opponent, &angle, &dist);
        mem_w32(A_CUR_SLOT + 0x38, (u32)angle);
        mem_wf32(A_CUR_SLOT + 0x30, dist);
    }
    g_cur_wrestler->ring_zone = (s16)ring_zone_of(&g_cur_wrestler->pos);
    hits_taken_decay(g_cur_wrestler, 1);
    spirit_update(g_cur_wrestler, 0, 2);  // No Mercy's spirit_update(self, 2)
    out_of_place_timer(g_cur_wrestler);        // No Mercy's out_of_place_timer
    tag_rules_check(g_cur_wrestler);
    hit_flash(g_cur_wrestler);
    run_in_fresh_clear(g_cur_wrestler);  // No Mercy's run_in_fresh_clear
    timed_press_check(g_cur_wrestler, g_cur_buttons, g_cur_pressed, 0);
    state_move_step_auto(A_CUR_SLOT);  // the context block
    state_handler(g_cur_wrestler->state)();  // g_state_handlers (A_STATE_HANDLERS), no argument
}

// N64 0x800F511C: ends a pairing: both pair slots -1, update_flags 0x04 (pair leader) cleared.
// No Mercy: wrestler_unpair (0x800EB760). The pair slots are bytes (+0x422 / +0x423, sb) where No Mercy's
// are words; otherwise no difference found.
void wrestler_unpair(Wrestler *w) {
    w->pair_slot = -1;
    w->pair_slot2 = -1;
    w->update_flags &= (u16)~update_flags::PairLeader;  // pair leader
}

// N64 0x800F5610: turns the facing toward `angle` by at most `step`; on arrival sets `flag` in pose_flags and
// returns 1, otherwise steps and returns 0.
// No Mercy: wrestler_turn_toward (0x800EBA84). No difference found.
s32 wrestler_turn_toward(Wrestler *w, s32 angle, s32 step, u16 flag) {
    s32 diff = angle_diff(angle, w->facing);  // angle_diff
    if (abs_i(diff) < step) {
        w->facing = angle;
        w->pose_flags |= flag;
        return 1;
    }
    w->facing = angle_add(w->facing, diff >= 0 ? step : -step);  // angle_add
    return 0;
}

// N64 0x801267E8: op 0 resets the update order and the state history; op 1 runs the frame's update passes,
// turns to face the opponent, the object passes, the CPU flags, the animation, the replay and the history.
// No Mercy: wrestlers_update_all (0x80117F28).
// - Only one run-again pass and no objects_update between passes (No Mercy runs two around it).
// - The face-opponent angle comes from wrestler_angle_dist_to.
// - The history skips states 0x33 (settle) and 0x01 (stand).
// Op 1's passes:
// - Pairs first (update_flags 0x04, each followed by its pair slots), then everyone not updated (0x02), then the
//   run-again pass (0x01); the first slot advances.
void wrestlers_update_all(s32 op) {
    // 0x801589D5: s8, the first slot of the passes (No Mercy's g_update_first_slot).
    // 0x8016ED30: s16[4][16], each wrestler's last states (No Mercy's g_state_history).
    s32 operation = (s16)op;
    if (operation == 0) {
        mem_w8(0x801589D5, 0);
        for (s32 i = 0; i < 4; i++)
            for (s32 k = 0; k < 16; k++)
                mem_w16(A_STATE_HISTORY + 32 * i + 2 * k, 0);
        return;
    }
    if (operation != 1)
        return;
    for (s32 i = 0; i < 4; i++)
        g_wrestlers[i].update_flags &= (u16)~(update_flags::Updated | update_flags::StateSet);  // updated, state set
    wrestler_joints_update();
    // Pass 1: wrestlers leading a paired move (update_flags 0x04), each followed by its pair slots.
    s32 slot = mem_s8(0x801589D5);
    do {
        Wrestler *w = &g_wrestlers[slot];
        if ((w->update_flags & update_flags::PairLeader) && !(w->update_flags & update_flags::Updated)) {
            wrestler_tick(slot);
            for (s32 k = 0; k < 2; k++) {
                s32 pair = (s8)(&w->pair_slot)[k];  // lb +0x422 / +0x423
                // The original reads the pair's update_flags before testing -1 (record -1 for no pair); the result
                // is not used then, so the decomp tests -1 first.
                if (pair == -1)
                    continue;
                if ((u32)pair >= 4) WM_UNDECOMPILED("pair slot out of range");  // the original does not check it
                if (!(g_wrestlers[pair].update_flags & update_flags::Updated))
                    wrestler_tick(pair);
            }
        }
        slot = (slot + 1) & 3;
    } while (slot != mem_s8(0x801589D5));
    // Pass 2: everyone not updated yet.
    slot = mem_s8(0x801589D5);
    do {
        if (!(g_wrestlers[slot].update_flags & update_flags::Updated))
            wrestler_tick(slot);
        slot = (slot + 1) & 3;
    } while (slot != mem_s8(0x801589D5));
    // Pass 3: wrestlers whose state asked to run again (update_flags 0x01).
    slot = mem_s8(0x801589D5);
    do {
        if (g_wrestlers[slot].update_flags & update_flags::RunAgain)
            wrestler_tick(slot);
        slot = (slot + 1) & 3;
    } while (slot != mem_s8(0x801589D5));
    mem_w8(0x801589D5, (u8)((mem_s8(0x801589D5) + 1) & 3));

    // Turn to face the opponent (pose_flags 0x200), 341 a frame.
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->pose_flags & pose_flags::FaceOpponent) {
            s32 opp_slot = w->opponent;
            if ((u32)opp_slot >= 4) WM_UNDECOMPILED("opponent slot out of range");  // the original does not check it
            s32 angle;  // only the angle is asked for (no distance)
            wrestler_angle_dist_to(w, &g_wrestlers[opp_slot], &angle, nullptr);
            wrestler_turn_toward(w, angle, 341, 0);
        }
    }
    objects_update();  // No Mercy runs it between the run-again passes
    objects_cleanup();  // No Mercy's objects_wrestler_contact is not called here
    // 0x80090298: u8[4], 1 for a human-controlled slot (No Mercy's g_human_flags).
    for (s32 i = 0; i < 4; i++) {
        if (g_wrestlers[i].role_flags & role_flags::CpuControlled)  // CPU controlled
            mem_w8(0x80090298 + i, 0);
        else
            mem_w8(0x80090298 + i, 1);
    }
    wrestlers_animate();
    replay_record();
    // The state history: each wrestler's last 16 states other than 0x33 (settle) and 0x01 (stand); a repeat
    // is recorded only when the state was set again this frame (update_flags 0x10).
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        s32 cur_state = w->state;
        if (!(cur_state != state::SettleAfterAnimation && cur_state != state::Standing))
            continue;
        u32 history = A_STATE_HISTORY + 32 * i;
        if (cur_state == mem_s16(history) && !(w->update_flags & update_flags::StateSet))
            continue;
        s32 k = 15;
        do {
            mem_w16(history + 2 * k, mem_u16(history + 2 * k - 2));
            k--;
        } while ((s16)k > 0);
        mem_w16(history, (u16)w->state);
    }
}

// N64 0x8012A6BC: counts the slot's hit-flash timer (0x80158A60 + 2 x slot) down every frame and keeps
// meter_flags 0x20 while it is still >= 0; below 0 it is held at 0.
// No Mercy: hit_flash (0x8011CCF0). No op argument: only the count-down (No Mercy's op 1); the timer is a
// per-slot s16 in a table instead of the record's hit_flash_timer.
void hit_flash(Wrestler *w) {
    w->meter_flags &= (u8)~meter_flags::HitFlash;  // hit flash
    u32 timer = A_HIT_FLASH_TIMER + 2 * (s32)w->slot;
    u16 left = (u16)(mem_u16(timer) - 1);
    mem_w16(timer, left);
    if ((s16)left < 0)
        mem_w16(A_HIT_FLASH_TIMER + 2 * (s32)w->slot, 0);
    else
        w->meter_flags |= meter_flags::HitFlash;  // hit flash
}

// N64 0x8012FDBC: the hit count's timer (0x80158A80 + 2 x slot): op 0 (a strike lands) sets it to 60; op 1
// (every frame) counts it down and clears hits_taken once it has run out.
// No Mercy: hits_taken_decay (0x80122AB0). The timer is s16 (No Mercy's s32 table) at 0x80158A80.
void hits_taken_decay(Wrestler *w, s32 op) {
    s32 operation = (s16)op;
    if (operation == 0) {
        mem_w16(0x80158A80 + 2 * (s32)w->slot, 60);
    } else if (operation == 1) {
        u32 timer = 0x80158A80 + 2 * (s32)w->slot;
        s32 left = mem_s16(timer);
        if (left > 0)
            mem_w16(timer, (u16)(left - 1));
        else
            w->hits_taken = 0;
    }
}

// N64 0x80138C28: the state's automatic move step (table 0x8014E6A8, a u16 per state).
// No Mercy: state_move_step_auto (0x8012C164), also skipped with misc_flags 0x200.
// - The table entries are u16 (No Mercy's u32), with no 0x4000000 (speed by the hold frame) / 0x8000000 bits.
// - The step itself is inlined (No Mercy calls state_move_step 0x8012C244, this game's 0x80138B14).
// - No lock-up push mask (the mask argument is 0); lying always sets pose_flags 0x2000; push speeds at 0x8014E680.
// The table entry:
// - The low 12 bits pick the state steps.
// - 0x8000 / 0x4000 name the state before / after this one as the opponent's paired state.
// - 0x2000 / 0x1000 pick the push speed 3 / 1 (none otherwise).
// Steps:
// - The bit of the state step must be in the table entry's low 12 bits.
// - The opponent in the paired state with the animation not past the player's byte +0x11: pose_flags 0x2000,
//   and nothing more (no push).
// - Otherwise, lying: pose_flags 0x2000; then the push against the other bodies when a speed is chosen.
void state_move_step_auto(u32 ctx) {
    (void)ctx;  // the context block: self +0x08 (g_cur_wrestler), opponent +0x0C (g_cur_opponent)
    Wrestler *w = g_cur_wrestler;
    if (w->misc_flags & misc_flags::ForcedStayDown)
        return;
    s32 cur_state = w->state;
    u16 entry = mem_u16(0x8014E6A8 + 2 * cur_state);
    s32 step_from = -1;
    if (entry & 0x8000)
        step_from = cur_state - 1;
    if (entry & 0x4000)
        step_from = cur_state + 1;
    s32 speed_index = (entry & 0x2000) ? 3 : -1;
    if (entry & 0x1000)
        speed_index = 1;
    u32 step_mask = entry & 0xFFF;
    u32 step_bit = 1;
    for (s32 i = 0; (s16)i < w->state_step; i++)
        step_bit <<= 1;
    if (!(step_bit & step_mask))
        return;
    if (g_cur_opponent->state == (s16)step_from) {
        Wrestler *self = g_cur_wrestler;
        // The player's byte +0x11 (+0x439; No Mercy's AP_PAIR_FRAME).
        if (!((s32)self->anim_player[17] < self->anim_frame)) {
            self->pose_flags |= pose_flags::InMove;  // in move
            return;
        }
    }
    if ((u8)pose_lying(g_cur_wrestler))
        g_cur_wrestler->pose_flags |= pose_flags::InMove;  // in move
    if ((s16)speed_index != -1)
        wrestler_push_apart(g_cur_wrestler, mem_f32(A_PUSH_SPEEDS + 4 * (s32)(s16)speed_index), 0, -1, 1);
}

// N64 0x8013BE5C: for each of the four wrestlers copies two posed points of each model joint 1-19 (the
// model block at A_MODELS, 2480 bytes; joint entries of 124 bytes) into the record.
// No Mercy: wrestler_joints_update (0x8012FEDC).
// - Copies a second point per joint into a second array, with 16-byte record entries.
// - No midpoint of joint 1 and node 22 into point_120 (joint 1's point stays there).
// The two points:
// - The point at entry +0x00 to +0x9C + 16 x joint (joint 1 lands in point_120).
// - The point at entry +0x18 to +0x22C + 16 x joint.
void wrestler_joints_update() {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        for (s32 j = 1; j < 20; j++) {
            u32 joint = A_MODEL_JOINTS_1BASED + 2480u * (u32)i + 124u * (u32)j;  // A_MODELS + 0x54 + ...
            u32 first_point = 0x9C + 16u * (u32)j;
            wf<f32>(w, first_point + 0) = mem_f32(joint + 0x00);
            wf<f32>(w, first_point + 8) = mem_f32(joint + 0x08);
            wf<f32>(w, first_point + 4) = mem_f32(joint + 0x04);
            u32 second_point = 0x22C + 16u * (u32)j;
            wf<f32>(w, second_point + 0) = mem_f32(joint + 0x18);
            wf<f32>(w, second_point + 8) = mem_f32(joint + 0x20);
            wf<f32>(w, second_point + 4) = mem_f32(joint + 0x1C);
        }
    }
}

// N64 0x8013C044: moves the wrestler to the animation's end place (the player's byte +6, +0x42E): 1 ring
// (+0x40 0x08), 2 floor (0x20), 3 apron (0x10), 6 (0x80); each clears the place bits 0xB8 first.
// No Mercy: anim_end_location (0x801300F0). No place 7 (the top); masks from this game's code.
void anim_end_location(Wrestler *w) {
    switch (w->anim_player[6]) {
    case 1: w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::InRing); break;  // in the ring
    case 2: w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::OnFloor); break;  // on the floor
    case 3: w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::OnApron); break;  // on the apron
    case 6: w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::CageWall); break;  // No Mercy's cage wall
    default: break;
    }
}

// N64 0x8013C0D8: the animation's end pose (the player's byte +7, +0x42F) is in 20-47: lying.
// No Mercy: pose_lying (0x80130170). No difference found.
s32 pose_lying(Wrestler *w) { return (u32)(w->anim_player[7] - 20) < 28; }

// N64 0x8013C0E8: for an animation ending lying down (end poses 18-47), sets the side and sitting flags.
// No Mercy: pose_lying_set_flags (0x80130180).
// - The lying range starts at pose 18 here (No Mercy's 20).
// - The sitting bit is 0x400 of the +0x40 word (No Mercy's action_flags 0x10).
// Steps:
// - Any other pose: returns 0 with the flags untouched.
// - The side: pose_flags 0x01 on odd poses, cleared on even.
// - The sitting bit: +0x40 0x400 for poses 44 / 45, cleared otherwise; then returns 1.
s32 pose_lying_set_flags(Wrestler *w) {
    u8 pose = w->anim_player[7];  // the anim player's end pose (No Mercy anim_player[AP_END_POSE])
    if (!((u32)(pose - 18) < 30))
        return 0;
    if (pose & 1)
        w->pose_flags |= pose_flags::FaceDown;  // face down
    else
        w->pose_flags &= (u16)~pose_flags::FaceDown;
    // ? +0x40 is place_action_flags; it carries No Mercy's action_flags Sitting (0x400 in this game)
    if ((u32)(w->anim_player[7] - 44) < 2)
        w->place_action_flags |= place_action_flags::Sitting;  // sitting
    else
        w->place_action_flags &= (u16)~place_action_flags::Sitting;
    return 1;
}

// N64 0x8013EBFC: shifts the slot's 10-frame held / pressed button histories by one, puts this
// frame's held / pressed words first, and sets held2 / pressed2 to this frame OR last frame.
// No Mercy: input_history_push (0x80132A48).
// - The input entries are 0x36 bytes apart (No Mercy's 0x38) from 0x80166EB0.
// - No held_prev (last frame's held) is written.
// - The slot is truncated to a signed byte.
void input_history_push(s32 slot) {
    slot = (s8)slot;
    u32 input = A_INPUT + (u32)(slot * 0x36);  // the slot's input entry (No Mercy's g_input[slot])
    // held_hist[10] at +0x00, pressed_hist[10] at +0x14, held +0x28, pressed +0x2A,
    // held2 +0x32, pressed2 +0x34
    s16 i = 8;
    do {
        u32 history_at = input + (u32)(i * 2);
        u16 held = mem_u16(history_at + 0x00);
        u16 pressed = mem_u16(history_at + 0x14);
        i = (s16)(i - 1);
        mem_w16(history_at + 0x02, held);      // held_hist[i + 1] = held_hist[i]
        mem_w16(history_at + 0x16, pressed);   // pressed_hist[i + 1] = pressed_hist[i]
    } while (i >= 0);
    u16 held_now = mem_u16(input + 0x28);
    u16 pressed_now = mem_u16(input + 0x2A);
    u16 held_last = mem_u16(input + 0x02);
    u16 pressed_last = mem_u16(input + 0x16);
    mem_w16(input + 0x00, held_now);
    mem_w16(input + 0x14, pressed_now);
    mem_w16(input + 0x32, (u16)(mem_u16(input + 0x00) | held_last));     // held2
    mem_w16(input + 0x34, (u16)(mem_u16(input + 0x14) | pressed_last));  // pressed2
}

// N64 0x8014343C: in tag matches (match type 0x200) without rule 0x40 (no tag rules), the legal
// man (role_flags 0x08) counts the tag timer (+0x7A) up by one every frame.
// No Mercy: tag_rules_check (0x80137F84). The tag match bit is 0x200 (No Mercy's 0x2000) and the
// legal-man bit is role_flags 0x08 (No Mercy's 0x10).
void tag_rules_check(Wrestler *w) {
    if ((g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) && (w->role_flags & role_flags::Legal))
        w->tag_state++;
}

// N64 0x80126D54: one slot's frame: its input (pad or CPU), the state handler (run again while update_flags 0x01
// asks), then the animation-end bookkeeping in +0x40.
// No Mercy: wrestler_tick (0x80118368).
// - The pad index table is s16 (0x8016F160).
// - The Z + C toggle's match-type test differs (type 0x100 needs role_flags 0x03, 0x30200 never, 0x400 only
//   without 0x800; no unlock word).
// - The CPU path has no run-in state check.
// - The animation-end check is on +0x40 bits 0x01 / 0x200 with frame bounds at +0x43C / +0x436 / +0x437, one
//   exempt animation (6257), and no pose_lying_set_flags call (and no anim_end_location call on the 0x01 path).
// Steps:
// - Pad input: held / pressed (remapped), stick into the input entry (0x80166ED8 + 54 x slot); Z with a C
//   button toggles CPU control (role_flags 0x04) when the match type allows.
// - CPU: ai_update until update_flags 0x01 clears, its buttons and stick into the input entry.
// - Stick pushed flag, input history, wrestler_update until update_flags 0x01 clears.
// - Animation end: +0x40 0x200 at the end frame; 0x01 inside the active window; update_flags 0x02.
void wrestler_tick(s32 slot) {
    s8 slot_index = (s8)slot;
    Wrestler *w = &g_wrestlers[slot_index];
    if (w->roster_id == -1)  // roster id: the slot is empty
        return;
    u32 entry = A_INPUT_HELD + 54u * (u32)slot_index;  // the slot's input entry (No Mercy's g_input)
    if (!(g_match_type & match_type::Demo)) {  // not a demo
        s16 pad = mem_s16(A_SLOT_PAD + 2u * (u32)slot_index);  // the slot's pad (No Mercy's A_SLOT_PAD)
        u32 pad_state = 0x80095184 + 12u * (u32)pad;  // No Mercy's g_pads
        mem_w16(entry + 0, mem_u16(pad_state + 0));  // held
        mem_w16(entry + 2, mem_u16(pad_state + 2));  // pressed
        // a2 is unset before the first call (0 here, as Revenge's decomp); the second call gets the first's
        // last button register.
        u32 last_button = input_remap(pad, entry + 0, 0);
        input_remap(pad, entry + 2, last_button);
        mem_w16(entry + 4, (u16)(s16)mem_s8(pad_state + 6));  // stick x
        mem_w16(entry + 6, (u16)(s16)mem_s8(pad_state + 7));  // stick y
        // Z with a C button: switch the slot between the player and the CPU.
        s32 toggle = 0;
        if (mem_u16(pad_state + 2) & btn::Z)
            toggle = (mem_u16(pad_state + 0) & btn::CButtons) != 0;
        if ((s8)toggle) {
            u32 type_bits = g_match_type;
            if (type_bits & match_type::Singles)
                toggle &= -(s32)((w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)) != 0);  // singles: only a run-in or ringside ally
            toggle &= -(s32)((type_bits & (match_type::Tag | match_type::TripleThreat | match_type::Cage)) == 0);
            if (type_bits & match_type::Elimination)
                toggle &= -(s32)((type_bits & match_type::TimeLimitDecision) == 0);
            if ((s8)toggle) {
                u8 flags = w->role_flags;
                if (flags & role_flags::CpuControlled) {
                    w->role_flags = (u8)(flags & (u8)~role_flags::CpuControlled);
                } else {
                    w->role_flags = (u8)(flags | role_flags::CpuControlled);
                    g_ai_blocks[slot_index].mode = ai_mode::Think;
                }
                if (g_match_type & match_type::Elimination) {  // elimination: the tally marks who played it
                    if (w->role_flags & role_flags::CpuControlled)
                        mem_w8(0x80099BB1 + 28u * (u32)slot_index, 1);  // No Mercy's A_FALL_TALLIES
                    else
                        mem_w8(A_FALL_TALLIES + 28u * (u32)slot_index, 1);
                }
            }
        }
    }
    if (w->role_flags & role_flags::CpuControlled) {  // CPU controlled
        do
            ai_update(slot_index);
        while (w->update_flags & update_flags::RunAgain);
        mem_w16(entry + 0, g_ai_blocks[slot_index].held);
        mem_w16(entry + 2, g_ai_blocks[slot_index].pressed);
        mem_w16(entry + 4, (u16)(s16)g_ai_blocks[slot_index].stick_x);
        mem_w16(entry + 6, (u16)(s16)g_ai_blocks[slot_index].stick_y);
    }
    if (abs_i(mem_s16(entry + 4)) < 41 && abs_i(mem_s16(entry + 6)) < 41)
        mem_w8(entry + 8, 0);  // stick pushed
    else
        mem_w8(entry + 8, 1);
    input_history_push(slot_index);
    do
        wrestler_update(slot_index);
    while (w->update_flags & update_flags::RunAgain);

    s16 frame = (s16)w->anim_frame;
    if (w->anim_frame == 0)
        frame = 1;
    u16 flags_before = w->place_action_flags;  // ? used here as No Mercy's action_flags (0x01 busy, 0x200 down)
    if (flags_before & place_action_flags::Busy) {
        if (!(frame < (s32)w->anim_player[20]) && w->anim_id != 6257)
            w->place_action_flags = (u16)(flags_before | place_action_flags::Down);
    } else {
        if (!(frame < (s32)w->anim_player[20]) && w->anim_id != 6257) {
            w->place_action_flags = (u16)(flags_before | place_action_flags::Down);
            anim_end_location(w);
        }
        u16 flags_now = w->place_action_flags;
        if (!(flags_now & place_action_flags::Down) && !(frame < (s32)w->anim_player[14]) && !((s32)w->anim_player[15] < frame))
            w->place_action_flags = (u16)(flags_now | place_action_flags::Busy);
    }
    w->update_flags |= update_flags::Updated;
}

// N64 0x8013EAD0: applies the pad's button configuration (9 bytes at 0x8009DD98 + 9 x pad) to one input word
// in RDRAM: each configured button found is replaced by the action bits it is set to.
// No Mercy: input_remap (0x80132940).
// - The pad is an s16; the input word is in RDRAM (an address here).
// - The configuration table is 0x8009DD98 and the action tables 0x8014EEF0 / 0x8014EF00.
// - The button register is not cleared before the loop.
// The original leaves the button register (a2) unset before the loop:
// - A configuration byte over 8 on the first button uses the caller's a2.
// - As in Revenge's decomp, it is passed in as `button` and the last button is returned so the caller can carry
//   it into the next call (wrestler_tick calls it twice in a row, a2 untouched).
u32 input_remap(s16 pad, u32 word, u32 button) {
    u32 config = 0x8009DD98 + (u32)(9 * (s32)pad);
    u16 remapped = mem_u16(word) & 0x1FC0;
    u32 configured = 0;
    for (s16 i = 0; i < 8; i++) {
        // Jump table 0x80153530 (cases from the pseudocode).
        switch (mem_u8(config + (u32)(s32)i)) {
        case 0: button = btn::A; break;
        case 1: button = btn::B; break;
        case 2: button = btn::L; break;  // L
        case 3: button = btn::R; break;  // R
        case 4: button = btn::CUp; break;  // C-up
        case 5: button = btn::CDown; break;  // C-down
        case 6: button = btn::CLeft; break;  // C-left
        case 7: button = btn::CRight; break;  // C-right
        case 8: button = btn::Z; break;
        default: break;  // keeps the previous button, as the original does
        }
        configured |= button;
        u16 current = mem_u16(word);
        if (current & button) {
            mem_w16(word, (u16)(current & ~button));
            remapped |= mem_u16(0x8014EEF0 + 2u * (u32)(s32)i);  // the action for configuration button i
        }
    }
    if (mem_u16(word) & ~configured & 0xFFFFE03F)
        remapped |= mem_u16(0x8014EF00);  // an unconfigured button pressed
    mem_w16(word, remapped);
    return button;
}

// N64 0x80149400: whether w, on the cage wall, can move round to the side in its dir without meeting its opponent.
// No Mercy: airborne_fall_step (0x800EE3B0). Not the same function: the pairing is wrong (this one neither
// moves y nor reads fall_vy; it compares w with its opponent).
// - Returns 0 when the opponent is on the cage wall (place_action_flags 0x80) on the side w is heading for (its
//   ring_zone equals w's dir), within 101.6 in height, and the two side points along w's ring_zone
//   (cage_wall_unfold_point, joint 1) are under 204 apart in x.
// - Returns 1 otherwise.
// - Its one caller (0x8014904C) sets w's dir just before and on a non-zero result puts w into state 2.
s32 cage_wall_corner_clear(Wrestler *w) {
    // The original does not check the opponent slot.
    if ((u32)w->opponent >= 4)
        WM_UNDECOMPILED("opponent slot out of range (the original does not check)");
    Wrestler *o = &g_wrestlers[w->opponent];
    if (!(o->place_action_flags & place_action_flags::CageWall))
        return 1;
    if (o->ring_zone != w->dir)
        return 1;
    if (!((f64)absf(w->pos.y - o->pos.y) < 0x1.9666666666667p+6))  // 0x80153E40: 101.6 + 1 ulp
        return 1;
    // ? The two points are on the N64 stack (sp+16 / sp+32); 0x807FF000 + 16 / + 32 stand in for them as No
    // Mercy's A_STACK does.
    cage_wall_unfold_point(w, w->ring_zone, 1, A_STACK + 16);
    cage_wall_unfold_point(o, w->ring_zone, 1, A_STACK + 32);
    if ((f64)absf(mem_f32(A_STACK + 16) - mem_f32(A_STACK + 32)) < 204.0)
        return 0;
    return 1;
}

// N64 0x800F4EC0: puts `w` in state `state` (low 16 bits): step, scratch_flags, state_flags and +0x0E cleared,
// input_apron_dpad(w, 0, 0, 0, 0), then update_flags bit 0 off and 0x10 on, misc_flags 0x10 off, +0x4C bit 0 off,
// place_action_flags bit 0 on, pose_flags 0x20 off. (The role of No Mercy's wrestler_set_state.)
// No Mercy: wrestler_set_state (0x800EB5E0).
void wrestler_set_state(Wrestler *w, s32 state) {
    w->state = (s16)state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->state_timer = 0;
    input_apron_dpad(w, 0, 0, 0, 0);
    // Stored in the asm's order (pose_flags and update_flags's second read come after the first store).
    w->update_flags = (u16)(w->update_flags & (u16)~update_flags::RunAgain);
    w->misc_flags = (u16)(w->misc_flags & (u16)~misc_flags::RunStrikeCamera);
    w->cage_flags = (u16)(w->cage_flags & (u16)~cage_flags::ShakingClimber);
    w->place_action_flags = (u16)(w->place_action_flags | place_action_flags::Busy);
    w->pose_flags = (u16)(w->pose_flags & (u16)~pose_flags::PushingDazed);
    w->update_flags = (u16)(w->update_flags | update_flags::StateSet);
}

// N64 0x800F4F50: sets a new state and runs it again this frame: the state, step, counter, state_flags and
// the state timer (+0x0E) cleared, input_apron_dpad(w, 0, 0, 0, 0), then update_flags 0x01 off and 0x11 on (state set,
// run again), misc_flags 0x10, cage_flags 0x01 and pose_flags 0x20 off, +0x40 0x01 on.
// No Mercy: wrestler_set_state_now (0x800EB6D4). Not paired by the group file; same job. The state change
// is inlined here (No Mercy calls wrestler_set_state): no prev_state / prev_step save, a call to
// input_apron_dpad, and no contact_flags / per-state misc_flags clears.
void wrestler_set_state_now(Wrestler *w, s32 state) {
    w->state = (s16)state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->state_timer = 0;  // the state timer (No Mercy's state_timer)
    input_apron_dpad(w, 0, 0, 0, 0);
    w->update_flags &= (u16)~update_flags::RunAgain;   // run again off
    w->misc_flags &= (u16)~misc_flags::RunStrikeCamera;   // No Mercy's RunStrikeCamera (0x10)
    w->cage_flags &= (u16)~cage_flags::ShakingClimber;
    w->place_action_flags |= place_action_flags::Busy;  // No Mercy's action_flags Busy (0x01)
    w->pose_flags &= (u16)~pose_flags::PushingDazed;   // No Mercy's PushingDazed (0x20)
    w->update_flags |= (update_flags::StateSet | update_flags::RunAgain);     // state set + run again
}

// N64 0x800F4FE0: sets a new state and frees the wrestler from any paired move: the inlined state change
// (as wrestler_set_state_now, but update_flags gets only 0x10) followed by wrestler_unpair.
// No Mercy: wrestler_set_state_free (0x800EB704). Not paired by the group file; same job, with the state
// change inlined as in wrestler_set_state_now.
void wrestler_set_state_free(Wrestler *w, s32 state) {
    w->state = (s16)state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->state_timer = 0;  // the state timer
    input_apron_dpad(w, 0, 0, 0, 0);
    w->update_flags &= (u16)~update_flags::RunAgain;   // run again off
    w->misc_flags &= (u16)~misc_flags::RunStrikeCamera;
    w->cage_flags &= (u16)~cage_flags::ShakingClimber;
    w->place_action_flags |= place_action_flags::Busy;  // ? No Mercy's action_flags Busy
    w->pose_flags &= (u16)~pose_flags::PushingDazed;
    w->update_flags |= update_flags::StateSet;     // state set
    wrestler_unpair(w);
}

// N64 0x800F5078: as wrestler_set_state_free (new state, unpaired), then runs the new state again this frame
// (update_flags 0x01).
// No Mercy: wrestler_set_state_free_now (0x800EB730). Not paired by the group file; same job, with the
// state change inlined.
void wrestler_set_state_free_now(Wrestler *w, s32 state) {
    w->state = (s16)state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->state_timer = 0;  // the state timer
    input_apron_dpad(w, 0, 0, 0, 0);
    w->update_flags &= (u16)~update_flags::RunAgain;
    w->misc_flags &= (u16)~misc_flags::RunStrikeCamera;
    w->cage_flags &= (u16)~cage_flags::ShakingClimber;
    w->place_action_flags |= place_action_flags::Busy;  // ? No Mercy's action_flags Busy
    w->pose_flags &= (u16)~pose_flags::PushingDazed;
    w->update_flags |= update_flags::StateSet;     // state set
    wrestler_unpair(w);
    w->update_flags |= update_flags::RunAgain;     // run again
}

// N64 0x800F7BD8: 1 while play is stopped for everyone: when match flag byte 0x8016ED2A has 0x40, or
// when A_RUNIN_FLAGS has 0x200 and any of the four slots is in use (roster_id not -1); else 0.
// No Mercy: match_play_stopped (0x800ED9C4).
s32 match_play_stopped() {
    if (mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver)  // match flag byte (No Mercy-like match flags at 0x8016ED2A)
        return 1;
    u16 runin = mem_u16(A_RUNIN_FLAGS) & runin_flags::Arrived;
    for (s16 i = 0; i < 4; i++) {
        // roster_id: -1 when the slot is empty
        if (g_wrestlers[i].roster_id != -1 && runin != 0)
            return 1;
    }
    return 0;
}

// N64 0x8012AA8C: the spirit meter, by mode (No Mercy's spirit_update, 0x8011D100, in shape; the group pairs
// none). The timers are s16[4] per slot in RDRAM, not in the record: drift 0x80158A38, the empty mode
// (meter_flags 0x01) 0x80158A40, the special (0x02) 0x80158A48, the finisher mode (0x04) 0x80158A50, or with 0x08
// 0x80158A58. Returns 0 except mode 4.
// - 0: drift 120, empty 300, special 600, finisher 600, finisher-0x08 300.
// - 1: (none of meter_flags 0x0F) the mode timers re-armed (300 / 600 / 600 / 300); unless place_action_flags 0x80, the
//   drift counts down; at 0 it restarts at 120 and the spirit moves: -8 (to at least 1) while w is on the floor
//   (place_action_flags 0x20) and `other` is not, else toward 50 (-1 above 50; +2 from 31 to 49; +3 below 31).
// - 2: each mode set counts down its timer, the others re-armed: special ends at 0 (spirit 70) or below 100
//   spirit; finisher (0x04, by 0x08 its timer) ends at 0 with spirit 60, clearing 0x0C / 0x04; empty ends at 0
//   with spirit 40.
// - 3: 60 off the special's timer, and the finisher's.
// - 4: returns the finisher's timer (0x08: 0x80158A58, else 0x80158A50).
// - 5: spirit 0, meter_flags 0x01, its timer 300.
// No Mercy: spirit_update (0x8011D100).
s32 spirit_update(Wrestler *w, Wrestler *other, s32 mode) {
    u32 slot_offset = 2u * (u32)(s32)(s8)w->slot;  // lbu, then (s8) x 2
    const u32 drift = 0x80158A38 + slot_offset, empty = 0x80158A40 + slot_offset,
              special = 0x80158A48 + slot_offset, finisher = 0x80158A50 + slot_offset,
              finisher_boost = 0x80158A58 + slot_offset;
    s16 op = (s16)mode;
    if ((u32)(s32)op >= 6)
        return 0;
    switch (op) {
    case 0:
        mem_w16(drift, 120);
        mem_w16(empty, 300);
        mem_w16(special, 600);
        mem_w16(finisher, 600);
        mem_w16(finisher_boost, 300);
        return 0;
    case 1: {
        if (w->meter_flags & (meter_flags::SpiritEmpty | meter_flags::Special | meter_flags::FinisherMode | meter_flags::FinisherTauntBoost))
            return 0;
        mem_w16(empty, 300);
        mem_w16(special, 600);
        mem_w16(finisher, 600);
        mem_w16(finisher_boost, 300);
        if (w->place_action_flags & place_action_flags::CageWall)
            return 0;
        u16 left = (u16)(mem_u16(drift) - 1);
        mem_w16(drift, left);
        if ((s16)left > 0)
            return 0;
        mem_w16(drift, 120);
        if ((w->place_action_flags & place_action_flags::OnFloor) && !(other->place_action_flags & place_action_flags::OnFloor)) {
            w->spirit = (s16)(w->spirit - 8);
            if (w->spirit > 0)
                return 0;
            w->spirit = 1;
            return 0;
        }
        s16 spirit = w->spirit;
        if (spirit >= 51)
            w->spirit = (s16)(spirit - 1);
        else if (spirit != 50)
            w->spirit = (s16)(spirit < 31 ? spirit + 3 : spirit + 2);
        return 0;
    }
    case 2: {
        if (w->meter_flags & meter_flags::Special) {
            mem_w16(finisher, 600);
            mem_w16(empty, 300);
            mem_w16(finisher_boost, 300);
            u16 left = (u16)(mem_u16(special) - 1);
            mem_w16(special, left);
            if ((s16)left <= 0) {
                w->spirit = 70;
                w->meter_flags &= (u8)~meter_flags::Special;
            } else if (w->spirit < 100) {
                w->meter_flags &= (u8)~meter_flags::Special;
            }
        }
        u8 modes = w->meter_flags;
        if (modes & meter_flags::FinisherMode) {
            if (modes & meter_flags::FinisherTauntBoost) {
                mem_w16(empty, 300);
                mem_w16(special, 600);
                mem_w16(finisher, 600);
                u16 left = (u16)(mem_u16(finisher_boost) - 1);
                mem_w16(finisher_boost, left);
                if ((s16)left <= 0) {
                    w->spirit = 60;
                    w->meter_flags &= (u8)~(meter_flags::FinisherMode | meter_flags::FinisherTauntBoost);
                }
            } else {
                mem_w16(special, 600);
                mem_w16(empty, 300);
                mem_w16(finisher_boost, 300);
                u16 left = (u16)(mem_u16(finisher) - 1);
                mem_w16(finisher, left);
                if ((s16)left <= 0) {
                    w->spirit = 60;
                    w->meter_flags &= (u8)~meter_flags::FinisherMode;
                }
            }
        }
        if (!(w->meter_flags & meter_flags::SpiritEmpty))
            return 0;
        mem_w16(special, 600);
        mem_w16(finisher, 600);
        mem_w16(finisher_boost, 300);
        u16 left = (u16)(mem_u16(empty) - 1);
        mem_w16(empty, left);
        if ((s16)left > 0)
            return 0;
        w->spirit = 40;
        w->meter_flags &= (u8)~meter_flags::SpiritEmpty;
        return 0;
    }
    case 3: {
        if (w->meter_flags & meter_flags::Special)
            mem_w16(special, (u16)(mem_u16(special) - 60));
        u8 modes = w->meter_flags;
        if (!(modes & meter_flags::FinisherMode))
            return 0;
        if (modes & meter_flags::FinisherTauntBoost)
            mem_w16(finisher_boost, (u16)(mem_u16(finisher_boost) - 60));
        else
            mem_w16(finisher, (u16)(mem_u16(finisher) - 60));
        return 0;
    }
    case 4:
        if (w->meter_flags & meter_flags::FinisherTauntBoost)
            return mem_s16(finisher_boost);
        return mem_s16(finisher);
    case 5:
        w->spirit = 0;
        w->meter_flags |= meter_flags::SpiritEmpty;
        mem_w16(empty, 300);
        return 0;
    default:
        return 0;
    }
}

// N64 0x8012B390: clears entrant_flags 0x02 when role_flags has 0x02, entrant_flags has 0x02 and health_max (+0x12) is
// below 248 (wrestler_update calls it on the wrestler being updated; No Mercy's run_in_fresh_clear).
// No Mercy: run_in_fresh_clear (0x8011D7EC).
void run_in_fresh_clear(Wrestler *w) {
    if (!(w->role_flags & role_flags::RunIn))
        return;
    u8 flags = w->entrant_flags;
    if (!(flags & entrant_flags::FreshRunIn))
        return;
    if (w->health_max < 248)
        w->entrant_flags = (u8)(flags & (u8)~entrant_flags::FreshRunIn);
}

// N64 0x80138B14: on the state steps whose bit is set in step_mask (bit 1 << state_step, low 16 bits). Takes the
// context block.
// - With the opponent in state opp_state and the wrestler's anim_frame not past its +0x439 frame: sets pose_flags
//   0x2000 and stops.
// - Otherwise: sets pose_flags 0x2000 when pose_lying, then (push_index != -1) pushes the wrestler apart from the
//   others with the scale from the f32 table at 0x8014E680 (mask 0, exclude -1, mode 1).
// No Mercy: state_move_step (0x8012C244).
void state_move_step(u32 ctx, s32 opp_state, s32 push_index, s32 step_mask) {
    (void)ctx;  // only its +0x08 / +0x0C (g_cur_wrestler / g_cur_opponent) are read
    s16 step = g_cur_wrestler->state_step;
    u32 bit = 1;
    for (s16 i = 0; i < step;) {  // bit = 1 << state_step
        i++;
        bit <<= 1;
    }
    if (((u32)step_mask & bit & 0xFFFF) == 0)
        return;
    if (g_cur_opponent->state == (s16)opp_state) {
        Wrestler *w = g_cur_wrestler;
        if (!((s32)w->anim_player[17] < (s32)w->anim_frame)) {  // +0x439: a u8 frame number
            w->pose_flags |= pose_flags::InMove;
            return;
        }
    }
    if ((s8)pose_lying(g_cur_wrestler) != 0)
        g_cur_wrestler->pose_flags |= pose_flags::InMove;
    if ((s16)push_index != -1)
        wrestler_push_apart(g_cur_wrestler, mem_f32(A_PUSH_SPEEDS + 4u * (u32)(s32)(s16)push_index), 0, -1, 1);  // push scales, [0] = 1.0
}

// N64 0x801433AC: the out-of-place clock (wrestler_update, each frame): while tag_place_flags 0x01, counts the slot's
// frames (u16 at 0x80166D60 + 2 * slot) and sets tag_place_flags 0x02 once past the limit (s16 table 0x8014EF68 by
// the s8 at 0x800B1360); otherwise clears 0x02 and the count.
// No Mercy: out_of_place_timer (0x80137F24).
void out_of_place_timer(Wrestler *w) {
    u8 flags = w->tag_place_flags;
    if (flags & tag_place_flags::OutOfPlace) {
        u32 clock = (u32)(0x80166D60 + (s32)w->slot * 2);  // the slot's frames out of place
        u16 frames = (u16)(mem_u16(clock) + 1);
        mem_w16(clock, frames);
        s8 setting = mem_s8(0x800B1360);  // ? a setting byte (indexes the limit table)
        s16 limit = mem_s16((u32)(0x8014EF68 + (s32)setting * 2));
        if (limit < (s16)frames)
            w->tag_place_flags |= tag_place_flags::OutOfPlaceTooLong;
    } else {
        w->tag_place_flags = (u8)(flags & (u8)~tag_place_flags::OutOfPlaceTooLong);
        mem_w16((u32)(0x80166D60 + (s32)w->slot * 2), 0);
    }
}

// N64 0x8014A89C: with Z in `buttons` and meter_flags 0x04 set: clears meter_flags 0x04 and sets spirit to 50.
// No caller in the overlay's direct calls (perhaps reached through a pointer, or unused).
// No Mercy: finisher_mode_end (0x8013F7F0).
void finisher_mode_end(Wrestler *w, u16 buttons) {
    if (!(buttons & btn::Z))
        return;
    u8 old_flags = w->meter_flags;
    if (!(old_flags & meter_flags::FinisherMode))
        return;
    w->meter_flags = (u8)(old_flags & (u8)~meter_flags::FinisherMode);
    w->spirit = 50;
}

// N64 0x800F7A8C: a slot's byte +0x63.
u8 wrestler_team_member(s16 slot) {
    // the original does not check the slot
    if ((u32)slot >= 4) WM_UNDECOMPILED("wrestler_team_member: slot out of range");
    return g_wrestlers[slot].team_member;
}

// N64 0x8012A6A4: clears the slot's s16 at 0x80158A60 (s16[4]).
void hit_flash_clear(s32 slot) {
    mem_w16(A_HIT_FLASH_TIMER + 2u * (u32)(s32)(s8)slot, 0);
}

// N64 0x8012B044: 1 when wrestler `slot` has meter_flags 0x08 (the finisher mode's second timer), for hud_panels_draw.
s32 is_finisher_mode_short(s32 slot) {
    s32 slot_index = (s8)slot;
    // The original does not check the slot.
    if ((u32)slot_index >= 4) WM_UNDECOMPILED("is_finisher_mode_short: slot out of range");
    return (g_wrestlers[slot_index].meter_flags & meter_flags::FinisherTauntBoost) != 0 ? 1 : 0;
}

// N64 0x800F51A8: puts two wrestlers into a paired move (wrestler_pair_set_state) and runs both again this frame
// (update_flags 0x01).
// No Mercy: wrestler_pair_set_state_now (0x800EB7DC). Not paired by the group file; no difference found.
void wrestler_pair_set_state_now(Wrestler *w, s32 state, Wrestler *o, s32 o_state) {
    wrestler_pair_set_state(w, (s16)state, o, (s16)o_state);
    w->update_flags |= update_flags::RunAgain;
    o->update_flags |= update_flags::RunAgain;
}

// N64 0x800F5494: the angle and the horizontal distance from w's centre (point_120) to o's: through
// vec_xz_offset's four-word record; either output may be null.
void wrestler_angle_dist_to(Wrestler *w, Wrestler *o, s32 *angle_out, f32 *dist_out) {
    f32 rel[4];  // sp+16: dx, distance, dz, then the angle as an s32
    vec_xz_offset(&w->point_120, &o->point_120, rel);  // the return value is dropped
    if (angle_out != nullptr) {
        s32 angle;
        std::memcpy(&angle, &rel[3], 4);  // lw sp+28
        *angle_out = angle;
    }
    if (dist_out != nullptr)
        *dist_out = rel[1];  // lwc1 sp+20
}

}  // namespace wm2000
