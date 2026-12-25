// vp_wrestler.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_wrestler.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F9494: turns the facing toward `angle` by at most `step`; on arrival sets `flag` in
// pose_flags and returns 1, else steps the facing by `step` the short way round and returns 0.
// No Mercy: wrestler_turn_toward (0x800EBA84). No difference found (the angle difference is
// angle_diff here, No Mercy's angle_diff).
s32 wrestler_turn_toward(Wrestler *w, s32 angle, s32 step, u16 flag) {
    s32 diff = angle_diff(angle, w->facing);  // signed difference angle - facing
    if (abs_i(diff) < step) {
        w->facing = angle;
        w->pose_flags |= flag;
        return 1;
    }
    w->facing = angle_add(w->facing, diff >= 0 ? step : -step);
    return 0;
}

// N64 0x8012A86C: the per-frame update of all four wrestlers (op 1), or its reset (op 0).
// - op 0: resets the update start slot (0x8015DB9C) and the four 16-entry state histories
//   (0x80175798, 32 bytes per slot).
// - op 1: clears update_flags 0x02 / 0x10 and copies the model joints in.
// - Then updates the four wrestlers in passes starting at the start slot: paired-move wrestlers
//   with their partners, everyone not done, those asking to run again.
// - Advances the start slot, turns the wrestlers with pose_flags 0x200 toward their opponents.
// - Runs objects_update and objects_cleanup, fills the per-slot "player controlled" bytes, then
//   wrestlers_animate and the replay record, and pushes each wrestler's state into its history.
// No Mercy: wrestlers_update_all (0x80117F28).
// - Only three update passes: no fourth "run again" pass.
// - The turn toward the opponent goes through wrestler_angle_dist_to (angle out of a pointer)
//   rather than angle_to on point_120.
// - After the turns: objects_update, always, then objects_cleanup (No Mercy: objects_update between passes 3 and 4
//   under g_match_flags 0x08, and here objects_cleanup then objects_wrestler_contact).
// - The CPU bit is role_flags 0x04 (No Mercy 0x08).
// - The states left out of the history are 0x33 (settle) and 1 (standing). Addresses are this game's.
void wrestlers_update_all(s32 op) {
    if (op == 0) {
        mem_w32(A_UPDATE_FIRST_SLOT, 0);  // g_update_first_slot
        for (s32 i = 0; i < 4; i++)
            for (s32 k = 15; k >= 0; k--)
                mem_w16(A_STATE_HISTORY + 32 * i + 2 * k, 0);  // g_state_history[i][k]
        return;
    }
    if (op != 1)
        return;
    for (s32 i = 0; i < 4; i++)
        g_wrestlers[i].update_flags &= (u16)~(update_flags::Updated | update_flags::StateSet);
    wrestler_joints_update();
    // Pass 1: wrestlers in a paired move (update_flags 0x04), each followed by its two pair slots.
    s32 slot = mem_s32(A_UPDATE_FIRST_SLOT);
    do {
        Wrestler *w = &g_wrestlers[slot];
        if ((w->update_flags & update_flags::PairLeader) && !(w->update_flags & update_flags::Updated)) {
            wrestler_tick(slot);
            for (s32 k = 0; k < 2; k++) {
                s32 pair = wf<s32>(w, 0x2BC + 4 * k);  // pair_slot, then the word after it (+0x2C0)
                // The original reads g_wrestlers[pair].update_flags before testing pair == -1 (a read before the
                // array when pair is -1, with no effect on what follows); the test is done first here.
                if (pair == -1)
                    continue;
                if ((u32)pair >= 4)
                    VP_UNDECOMPILED("pair slot out of range (the original does not check)");
                if (!(g_wrestlers[pair].update_flags & update_flags::Updated))
                    wrestler_tick(pair);
            }
        }
        slot = (slot + 1) & 3;
    } while (slot != mem_s32(A_UPDATE_FIRST_SLOT));
    // Pass 2: everyone not done yet.
    do {
        if (!(g_wrestlers[slot].update_flags & update_flags::Updated))
            wrestler_tick(slot);
        slot = (slot + 1) & 3;
    } while (slot != mem_s32(A_UPDATE_FIRST_SLOT));
    // Pass 3: wrestlers whose state asked to run again (update_flags 0x01).
    do {
        if (g_wrestlers[slot].update_flags & update_flags::RunAgain)
            wrestler_tick(slot);
        slot = (slot + 1) & 3;
    } while (slot != mem_s32(A_UPDATE_FIRST_SLOT));
    mem_w32(A_UPDATE_FIRST_SLOT, (u32)((slot + 1) & 3));

    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->pose_flags & pose_flags::FaceOpponent) {
            s32 opp = w->opponent;
            if ((u32)opp >= 4)
                VP_UNDECOMPILED("opponent slot out of range (the original does not check)");
            s32 angle;  // sp+0x10
            wrestler_angle_dist_to(w, &g_wrestlers[opp], &angle, nullptr);  // the angle from point_120 to the opponent's
            wrestler_turn_toward(w, angle, 341, 0);
        }
    }
    objects_update();
    objects_cleanup();
    for (s32 i = 0; i < 4; i++)
        mem_w8(0x8009B0CC + i, (g_wrestlers[i].role_flags & role_flags::CpuControlled) ? 0 : 1);  // 1: player controlled (No Mercy's g_human_flags)
    wrestlers_animate();
    replay_record();
    // The state history: each wrestler's last 16 states other than settle (0x33) and standing (1).
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        u32 history = A_STATE_HISTORY + 32 * i;
        s32 cur_state = w->state;
        if (cur_state == state::SettleAfterAnimation || cur_state == state::Standing)
            continue;
        if (cur_state == mem_s16(history) && !(w->update_flags & update_flags::StateSet))
            continue;
        for (s32 k = 15; k > 0; k--)
            mem_w16(history + 2 * k, mem_u16(history + 2 * (k - 1)));
        mem_w16(history, (u16)w->state);
    }
}

// N64 0x8012AC30: one slot's frame.
// - Unless the record's +0x18 is -1: copies the pad (0x8009B154 + 12 x pad, pad from 0x80175B58)
//   into the input entry (0x8016C058 + 56 x slot) through input_remap, and Z with a C button
//   toggles CPU control (role_flags 0x04, AI block word cleared) when the match type allows.
// - A CPU wrestler runs ai_update (again while update_flags 0x01) and takes its input from the AI block
//   (0x8016C1E0 + 152 x slot).
// - Then the stick flag, the input history, wrestler_update (again while update_flags 0x01), and the
//   animation-end bookkeeping in place_action_flags (0x200 ended, 0x01 in the active window).
// No Mercy: wrestler_tick (0x80118368).
// - The pad block is skipped on match type 0x8000 (No Mercy 0x2000000).
// - The CPU toggle is refused on match type 0x100 when role_flags & 3 is clear, on 0x10200, and on
//   0x400 together with 0x800 (No Mercy: 0x1000 / 0x8016B9CC / 0x400000, 0x3A000, 0x4000 with
//   0x600000 or rule 0x100000).
// - The CPU bit is role_flags 0x04 (No Mercy 0x08) and the per-slot byte is written on match type
//   0x400 (No Mercy 0x4000).
// - No run-in state check before ai_update (No Mercy zeroes the input in RunIn).
// - The animation end compares one id, 7826 (No Mercy 0x30E7 and 0x31C9). With place_action_flags 0x01 set it
//   only sets 0x200 (No Mercy also calls pose_lying_set_flags and anim_end_location there); with it
//   clear only anim_end_location is called (no pose_lying_set_flags).
// - The bits are place_action_flags 0x200 / 0x01 (No Mercy action_flags 0x08 / 0x01). AI block stride 152 (No Mercy
//   176).
void wrestler_tick(s32 slot) {
    Wrestler *w = &g_wrestlers[slot];
    if (w->roster_id == -1)  // No Mercy's roster_id: an empty slot
        return;
    u32 input = A_INPUT + 56 * slot;  // the input entry (No Mercy's g_input[slot], same layout)
    if (!(g_match_type & match_type::Demo)) {
        s32 pad = mem_s32(A_SLOT_PAD + 4 * slot);  // the controller this slot reads
        u32 pad_entry = 0x8009B154 + 12 * pad;      // the pad: +0 held, +2 pressed, +6 / +7 stick
        mem_w16(input + 0x28, mem_u16(pad_entry));
        mem_w16(input + 0x2A, mem_u16(pad_entry + 2));
        input_remap(pad, input + 0x28);
        input_remap(pad, input + 0x2A);
        mem_w16(input + 0x2C, (u16)(s16)mem_s8(pad_entry + 6));
        mem_w16(input + 0x2E, (u16)(s16)mem_s8(pad_entry + 7));
        // Z with a C button (raw pad): switch the slot between the player and the CPU.
        s32 toggle = (mem_u16(pad_entry + 2) & btn::Z) ? (mem_u16(pad_entry) & btn::CButtons) != 0 : 0;
        if (toggle) {
            u32 type = g_match_type;
            if ((type & match_type::Singles) && !(w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)))
                toggle = 0;
            if (type & (match_type::Tag | match_type::TripleThreat))
                toggle = 0;
            if ((type & match_type::Elimination) && (type & match_type::TimeLimitDecision))
                toggle = 0;
            if (toggle) {
                if (w->role_flags & role_flags::CpuControlled) {
                    w->role_flags &= (u8)~role_flags::CpuControlled;
                } else {
                    w->role_flags |= role_flags::CpuControlled;
                    mem_w32(A_AI_BLOCKS + 152 * slot, 0);  // the AI block's first word
                }
                if (g_match_type & match_type::Elimination) {
                    if (w->role_flags & role_flags::CpuControlled)
                        mem_w8(0x8009FCE1 + 28 * slot, 1);
                    else
                        mem_w8(A_FALL_TALLIES + 28 * slot, 1);
                }
            }
        }
    }
    if (w->role_flags & role_flags::CpuControlled) {  // CPU controlled
        do
            ai_update((s8)slot);
        while (w->update_flags & update_flags::RunAgain);
        u32 ai_block = A_AI_BLOCKS + 152 * slot;
        mem_w16(input + 0x28, mem_u16(ai_block + 0x0C));
        mem_w16(input + 0x2A, mem_u16(ai_block + 0x0E));
        mem_w16(input + 0x2C, (u16)(s16)mem_s8(ai_block + 0x12));
        mem_w16(input + 0x2E, (u16)(s16)mem_s8(ai_block + 0x13));
    }
    if (abs_i(mem_s16(input + 0x2C)) < 41 && abs_i(mem_s16(input + 0x2E)) < 41)
        mem_w8(input + 0x30, 0);  // stick_pushed
    else
        mem_w8(input + 0x30, 1);
    input_history_push(slot);
    do
        wrestler_update(slot);
    while (w->update_flags & update_flags::RunAgain);

    s32 frame = w->anim_frame;
    if (frame == 0)
        frame = 1;
    u16 flags = w->place_action_flags;
    if (flags & place_action_flags::Busy) {
        if (!(frame < w->anim_player[0x14]) && w->anim_id != 7826)
            w->place_action_flags = flags | place_action_flags::Down;  // the animation has ended
    } else {
        if (!(frame < w->anim_player[0x14]) && w->anim_id != 7826) {
            w->place_action_flags = flags | place_action_flags::Down;
            anim_end_location(w);
        }
        u16 flags_now = w->place_action_flags;
        if (!(flags_now & place_action_flags::Down) && !(frame < w->anim_player[0x0E]) && !(w->anim_player[0x0F] < frame))
            w->place_action_flags = flags_now | place_action_flags::Busy;  // inside the animation's active window
    }
    w->update_flags |= update_flags::Updated;  // updated this frame
}

// N64 0x801306C0: op 0 stops the hit flash, op 1 counts hit_flash_timer down, keeping meter_flags 0x20
// set while it is still >= 0 (and clamping it to 0 once it goes negative).
// No Mercy: hit_flash (0x8011CCF0). No difference found.
void hit_flash(Wrestler *w, s32 op) {
    if (op == 0) {
        w->hit_flash_timer = 0;
        return;
    }
    if (op != 1)
        return;
    w->meter_flags &= (u8)~meter_flags::HitFlash;
    if (--w->hit_flash_timer >= 0)
        w->meter_flags |= meter_flags::HitFlash;
    else
        w->hit_flash_timer = 0;
}

// N64 0x801309F4: the spirit meter, by op.
// - 0: restart the drift timer.
// - 1: every 120 frames drift toward 50 (+3 below 31, +2 below 50, -1 above 50), or -8 (to at
//   least 1) while place_action_flags 0x20 is set on w and clear on its opponent.
// - 2: the meter modes' countdown (expiry: empty -> 40, SPECIAL -> 70, finisher -> 60).
// - 3 (from the move damage, on the defender): SPECIAL or finisher mode (meter_flags 0x0E) loses 60 frames, not
//   the empty mode.
// - 4: empty for 300 frames.
// - 5: the taunt (SPECIAL -> finisher mode for 600 frames, returns 1).
// - 6: adds meter_flags 0x08 for 300 frames under conditions.
// No Mercy: spirit_update (0x8011D100).
// - op 1 skips on meter_flags & 0x0F (No Mercy & 7) and has no location 0x400 check; its "outside
//   while the opponent is inside" test is place_action_flags 0x20 set on w and clear on the opponent (No Mercy
//   location & 3 clear on w and set on the opponent).
// - op 3 tests meter_flags & 0x0E (No Mercy & 6).
// - op 6 is new (see below).
// - There is no op 7 (No Mercy: spirit 50); ops >= 7 do nothing.
s32 spirit_update(Wrestler *w, s32 op) {
    switch (op) {
    case 0:
        w->spirit_timer = 120;
        break;
    case 1:
        if (w->meter_flags & (meter_flags::SpiritEmpty | meter_flags::Special | meter_flags::FinisherMode | meter_flags::FinisherTauntBoost))
            return 0;
        if (--w->spirit_timer > 0)
            return 0;
        w->spirit_timer = 120;
        if (w->place_action_flags & place_action_flags::OnFloor) {
            if ((u32)w->opponent >= 4)
                VP_UNDECOMPILED("opponent slot out of range (the original does not check)");
            if (!(g_wrestlers[w->opponent].place_action_flags & place_action_flags::OnFloor)) {
                w->spirit -= 8;
                if (w->spirit > 0)
                    return 0;
                w->spirit = 1;
                break;
            }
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
        if (!(w->meter_flags & (meter_flags::Special | meter_flags::FinisherMode | meter_flags::FinisherTauntBoost)))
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
    case 6: {
        // ? Not in No Mercy: in finisher mode (meter_flags 4) without 0x08 yet, bonus_flags 0x04 clear,
        // the attrs record's halfword +0x38 & 0x0C set and place_action_flags & 0x68 set: add meter_flags 0x08,
        // 300 frames, and set bonus_flags 0x04 (once until wrestler_reset). Only the taunt (state 0x1B) asks for it.
        u8 meter_flags = w->meter_flags;
        if (meter_flags & meter_flags::FinisherTauntBoost)
            return 0;
        if (!(meter_flags & meter_flags::FinisherMode))
            return 0;
        if (w->bonus_flags & bonus_flags::FinisherTauntUsed)
            return 0;
        if (!(mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0xC))
            return 0;
        if (!(w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
            return 0;
        w->meter_flags = meter_flags | meter_flags::FinisherTauntBoost;
        w->spirit_timer = 300;
        w->bonus_flags |= bonus_flags::FinisherTauntUsed;
        break;
    }
    default:
        break;
    }
    return 0;
}

// N64 0x80135E28: op 0 holds the hit count for 60 frames (the per-slot timer at 0x8015DC10); op 1
// counts the timer down, and clears hits_taken once it has run out.
// No Mercy: hits_taken_decay (0x80122AB0). No difference found (timer table 0x8015DC10 here).
void hits_taken_decay(Wrestler *w, s32 op) {
    u32 timer_addr = 0x8015DC10 + 4 * w->slot;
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

// N64 0x80141248: for each of the four wrestlers, copies joints 1-19 of its model block
// (0x8009D620 + 2480 x slot, joint record j at + 124 x j) into the record.
// - The point at joint +0x54 (0x8009D674) goes into the 16-byte entries from +0xC8 (joint 1 lands in point_120).
// - The point at joint +0x6C goes into the array the record's +0x248 points to (entries 1-19, 16
//   bytes apart).
// No Mercy: wrestler_joints_update (0x8012FEDC).
// - Model blocks are 2480 bytes (No Mercy 2852) and joints are counted from 1 at block +124.
// - Each joint's second point (+0x6C) is also copied, through the pointer at +0x248.
// - point_120 is joint 1's point as copied, not averaged with node 22 and halved (no f64 math here).
// - Each point is stored x, z, y.
void wrestler_joints_update() {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        for (s32 j = 1; j < 20; j++) {
            u32 src = A_MODEL_JOINT_PT_A_WORLD + 2480 * i + 124 * j;
            wf<f32>(w, 0xB8 + 16 * j) = mem_f32(src);
            wf<f32>(w, 0xB8 + 16 * j + 8) = mem_f32(src + 8);
            wf<f32>(w, 0xB8 + 16 * j + 4) = mem_f32(src + 4);
            // ? +0x248 holds an N64 address, re-read before each store as the original does. If it
            // ever points into a wrestler record these stores must go to the host struct instead.
            mem_wf32(w->joint_pts2 + 16 * j, mem_f32(src + 0x18));
            mem_wf32(w->joint_pts2 + 16 * j + 8, mem_f32(src + 0x20));
            mem_wf32(w->joint_pts2 + 16 * j + 4, mem_f32(src + 0x1C));
        }
    }
}

// N64 0x80143D30: applies the slot's button configuration (9 bytes at 0x800A33C0 + 9 x pad) to one
// input word at N64 address `word`: each configured button found is replaced by the action it is
// set to (0x80154490 table); any other face / C button left over adds the 0x801544A0 action. Keeps
// only 0x1FC0 of the raw word.
// No Mercy: input_remap (0x80132940). No difference found (same jump-table mapping; config table
// 0x800A33C0, action tables 0x80154490 / 0x801544A0). The word is an N64 address here because the
// input entries stay in the RDRAM image (No Mercy passes a u16 * into g_input).
void input_remap(s32 pad, u32 word) {
    u16 out = mem_u16(word) & 0x1FC0;
    u16 seen = 0;
    // ? The original leaves the button register unset before the loop: a config byte >= 9 on the
    // first entry would use whatever the caller had in a2. Taken as 0 here.
    u16 bit = 0;
    for (s32 i = 0; i < 8; i++) {
        switch (mem_u8(0x800A33C0 + 9 * pad + i)) {
        case 0: bit = btn::A; break;
        case 1: bit = btn::B; break;
        case 2: bit = btn::L; break;
        case 3: bit = btn::R; break;
        case 4: bit = btn::CUp; break;
        case 5: bit = btn::CDown; break;
        case 6: bit = btn::CLeft; break;
        case 7: bit = btn::CRight; break;
        case 8: bit = btn::Z; break;
        default: break;  // keeps the previous button, as the original does
        }
        seen |= bit;
        u16 current = mem_u16(word);
        if (current & bit) {
            mem_w16(word, current & (u16)~bit);
            out |= mem_u16(0x80154490 + 2 * i);
        }
    }
    if (mem_u16(word) & (u16)~seen & (btn::A | btn::B | btn::Z | btn::L | btn::R | btn::CButtons))
        out |= mem_u16(0x801544A0);
    mem_w16(word, out);
}

// N64 0x80143E38: shifts the slot's 10-entry held / pressed histories (input entry 0x8016C058 +
// 56 x slot) and puts this frame's buttons first, then fills the "this or last frame" words
// (+0x32 held, +0x34 pressed) and last frame's held (+0x36).
// No Mercy: input_history_push (0x80132A48). No difference found (entries at 0x8016C058 here).
void input_history_push(s32 slot) {
    u32 input = A_INPUT + 56 * slot;
    for (s32 i = 8; i >= 0; i--) {
        mem_w16(input + 2 * (i + 1), mem_u16(input + 2 * i));                // held_hist
        mem_w16(input + 0x14 + 2 * (i + 1), mem_u16(input + 0x14 + 2 * i));  // pressed_hist
    }
    u16 prev_held = mem_u16(input + 0x02);
    u16 prev_held2 = mem_u16(input + 0x02);
    u16 prev_pressed = mem_u16(input + 0x16);
    mem_w16(input + 0x00, mem_u16(input + 0x28));  // held_hist[0] = held
    u16 cur_held = mem_u16(input + 0x00);
    mem_w16(input + 0x14, mem_u16(input + 0x2A));  // pressed_hist[0] = pressed
    u16 cur_pressed = mem_u16(input + 0x14);
    mem_w16(input + 0x36, prev_held);              // held_prev
    mem_w16(input + 0x32, cur_held | prev_held2);
    mem_w16(input + 0x34, cur_pressed | prev_pressed);
}

// N64 0x80148838: in tag matches (match type 0x200) without rule 0x40, a legal man (role_flags 0x08)
// counts tag_state up every frame (the tag timer).
// No Mercy: tag_rules_check (0x80137F84). Match-type bit 0x200 (No Mercy 0x2000) and legal-man bit
// role_flags 0x08 (No Mercy 0x10).
void tag_rules_check(Wrestler *w) {
    if ((g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) && (w->role_flags & role_flags::Legal))
        w->tag_state++;
}

// N64 0x800F3A00: one slot's update.
// - Fills the state context (0x8015D970) with the slot, its opponent / partner / pair slots and
//   their records, and this frame's input (0x8016C080 + 56 x slot).
// - Copies the partner's +0x72 flag byte, counts the state timer, clears the per-frame flag bits,
//   ORs the slot's bit into the frame bits.
// - With a match interruption (match_play_stopped) or entrant_flags 0x01 marks place_action_flags 0x01 (the input
//   is also dropped on an interruption).
// - Then the opponent angle / distance, the ring zone, the per-frame helpers, the automatic state
//   step and the state handler.
// No Mercy: wrestler_update (0x800E5890).
// - The input fields are copied the same way, but the partner's byte is +0x72 (u8, No Mercy the u16
//   action_flags).
// - The per-frame clears differ: +0x72 &= 0xC8 and place_action_flags &= 0xF478 (No Mercy action_flags &= 0xF810
//   and location &= 0xE7FF), run_flags &= 0x7FFF (No Mercy 0xDFFF), pose_flags &= 0x94BF in one go (No
//   Mercy 0x94FF, then 0xFFBF after airborne_fall_step); no cage_flags / contact_flags clears, no contact /
//   bumped_slot writes.
// - The interruption and entrant_flags marks are place_action_flags 0x01 (No Mercy action_flags 0x01).
// - No airborne_fall_step and no joint_zone.
// - The opponent angle and distance come from wrestler_angle_dist_to before the ring zone (No Mercy
//   dist_to / angle_to on point_120 after state_move_step_auto); the ring zone is of pos only.
void wrestler_update(s32 slot) {
    WrestlerCtx *ctx = &g_wrestler_ctx;  // N64 0x8015D970 (No Mercy's g_wrestler_ctx)
    Wrestler *w = &g_wrestlers[slot];
    ctx->slot = slot;
    ctx->slot_a = w->opponent;
    ctx->slot_b = w->partner;
    ctx->slot_c = w->pair_other;
    ctx->slot_d = w->third_slot;
    // The original forms the four record pointers without checking the slots (as No Mercy).
    ctx->rec_a = &g_wrestlers[0] + ctx->slot_a;
    ctx->self = w;
    ctx->rec_b = &g_wrestlers[0] + ctx->slot_b;
    ctx->rec_c = &g_wrestlers[0] + ctx->slot_c;
    ctx->rec_d = &g_wrestlers[0] + ctx->slot_d;
    // The input entry (as wrestler_tick: 0x8016C058 + 56 x slot, this part from +0x28).
    u32 input = A_INPUT + 56 * slot;
    ctx->buttons = mem_u16(input + 0x28);                 // held
    ctx->pressed = mem_u16(input + 0x2A);                 // pressed
    ctx->held2 = mem_u16(input + 0x32);
    ctx->pressed2 = mem_u16(input + 0x34);
    ctx->held_prev = mem_u16(input + 0x36);
    ctx->stick_x = mem_s16(input + 0x2C);
    ctx->stick_y = mem_s16(input + 0x2E);
    ctx->stick_pushed = mem_s8(input + 0x30);
    // The partner's flag byte (+0x72, No Mercy's action_flags): the original does not check the slot.
    if ((u32)w->partner >= 4)
        VP_UNDECOMPILED("partner slot out of range (the original does not check)");
    w->partner_hold_flags = g_wrestlers[w->partner].hold_flags;
    w->state_timer++;  // No Mercy's state_timer
    w->tag_place_flags &= (u8)~(tag_place_flags::TagReachSide | tag_place_flags::TagReachCorner);
    w->hold_flags &= (u8)~(hold_flags::Holding | hold_flags::Held | hold_flags::BreakUpTarget | hold_flags::RearHold | hold_flags::NoPartnerSave);
    w->place_action_flags &= 0xF478;
    w->update_flags &= (u16)~update_flags::RunAgain;
    w->meter_flags &= (u8)~meter_flags::DamageExchanged;
    w->run_flags &= (u16)~run_flags::StartupTurn;
    w->pose_flags &= (u16)~(pose_flags::Airborne | pose_flags::HeadLook | pose_flags::FaceOpponent | pose_flags::ApronLine | pose_flags::InMove | pose_flags::Sliding);
    w->misc_flags &= (u16)~(misc_flags::ZHeld | misc_flags::KnockdownCue | misc_flags::CornerStumble);
    w->frame_flags = 0;
    w->wall_dirs = 0;
    w->act_flags = 0;
    // 0x80174EF4: the frame bits (No Mercy's g_frame_bits); 0x801543BC: the per-slot bits.
    mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
    if (ctx->buttons & btn::Z)
        w->misc_flags |= misc_flags::ZHeld;
    if (match_play_stopped()) {  // No Mercy's match_play_stopped: no control this frame
        w->place_action_flags |= place_action_flags::Busy;
        ctx->buttons = 0;
        ctx->pressed = 0;
        ctx->stick_pushed = 0;
    }
    if (w->entrant_flags & entrant_flags::NextEntrantPending)
        w->place_action_flags |= place_action_flags::Busy;
    wrestler_angle_dist_to(ctx->self, ctx->rec_a, &ctx->facing_to_opponent, &ctx->opp_distance);
    ctx->self->ring_zone = (s16)ring_zone_of(&ctx->self->pos);
    hits_taken_decay(ctx->self, 1);
    spirit_update(ctx->self, 2);
    out_of_place_timer(ctx->self);  // No Mercy's out_of_place_timer
    tag_rules_check(ctx->self);
    hit_flash(ctx->self, 1);
    run_in_fresh_clear(ctx->self);  // No Mercy's run_in_fresh_clear
    timed_press_check(ctx->self, ctx->buttons, ctx->pressed, 0);
    state_move_step_auto(ctx);  // No Mercy's state_move_step_auto
    state_handler(ctx->self->state)(ctx);  // g_state_handlers (0x80152130)
}

// N64 0x800F8F34: sets the state and has it run again this frame (update_flags 0x01).
// - The body of wrestler_set_state (0x800F8EE0) is inlined: state, step, scratch_flags, state_flags
//   and the state timer (+0x24) zeroed; update_flags 0x01 cleared and 0x10 set, misc_flags 0x10 and pose_flags
//   0x20 cleared, place_action_flags 0x01 set.
// - Here the final update_flags write sets 0x11.
// No Mercy: wrestler_set_state_now (0x800EB6D4). No Mercy calls wrestler_set_state, whose body is
// longer (prev_state / prev_step kept, call_flags / stay_flags / bounds_override zeroed, contact_flags /
// cage_flags clears, the misc_flags 0x3000 / 0x800 clears by state); this game's inlined body has none
// of that, and its action_flags 0x01 is place_action_flags 0x01.
void wrestler_set_state_now(Wrestler *w, s32 new_state) {
    w->state = (s16)new_state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->state_timer = 0;  // No Mercy's state_timer
    w->update_flags &= (u16)~update_flags::RunAgain;
    w->misc_flags &= (u16)~misc_flags::RunStrikeCamera;
    w->place_action_flags |= place_action_flags::Busy;
    w->pose_flags &= (u16)~pose_flags::PushingDazed;
    w->update_flags |= (update_flags::RunAgain | update_flags::StateSet);  // 0x10 as wrestler_set_state, 0x01: run again this frame
}

// N64 0x800F8FF0: sets the state, unpairs, and has the state run again this frame. The body of
// wrestler_set_state (0x800F8EE0) is inlined, then wrestler_unpair, then update_flags 0x01.
// No Mercy: wrestler_set_state_free_now (0x800EB730). No Mercy goes through wrestler_set_state_free
// (wrestler_set_state + wrestler_unpair); here wrestler_set_state's body is inlined, with the same
// differences from No Mercy's wrestler_set_state as wrestler_set_state_now (shorter body, place_action_flags 0x01
// for action_flags 0x01).
void wrestler_set_state_free_now(Wrestler *w, s32 new_state) {
    w->state = (s16)new_state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    w->state_timer = 0;  // No Mercy's state_timer
    w->update_flags &= (u16)~update_flags::RunAgain;
    w->misc_flags &= (u16)~misc_flags::RunStrikeCamera;
    w->place_action_flags |= place_action_flags::Busy;
    w->pose_flags &= (u16)~pose_flags::PushingDazed;
    w->update_flags |= update_flags::StateSet;
    wrestler_unpair(w);
    w->update_flags |= update_flags::RunAgain;  // run again this frame
}

// N64 0x800F9074: ends a pairing: both pair slots (+0x2BC / +0x2C0) to -1, update_flags 0x04 cleared.
// No Mercy: wrestler_unpair (0x800EB760). No difference found.
void wrestler_unpair(Wrestler *w) {
    w->pair_slot = -1;
    w->pair_slot2 = -1;  // No Mercy's pair_slot2
    w->update_flags &= (u16)~update_flags::PairLeader;
}

// N64 0x8013E56C: per-step automatic movement of a state, when the bit of the state step is in the
// low 16 bits of `flags`.
// - pose_flags 0x2000 (no push) when the opponent is in state `step_from` and the animation is not past
//   the player's byte 0x11 (then nothing more), or when lying.
// - Then, for `kind` not -1, the push against the other bodies with the speed 0x80153CA0[kind] and
//   no mask.
// No Mercy: state_move_step (0x8012C244).
// - No lock-up (0x51 / 0x52) push mask: the mask is always 0.
// - The step-bit test keeps only the low 16 bits of flags.
// - No 0x4000000 gate on the lying test and no 0x8000000 flag.
// - The speed table is 0x80153CA0 (No Mercy 0x8014D268).
void state_move_step(WrestlerCtx *ctx, s32 step_from, s32 kind, u32 flags) {
    u32 bit = 1;
    for (s32 i = 0; i < ctx->self->state_step; i++)
        bit <<= 1;
    if (!(u16)(flags & bit))
        return;
    if (ctx->rec_a->state == step_from) {
        Wrestler *w = ctx->self;
        if (!((s32)w->anim_player[0x11] < w->anim_frame)) {
            w->pose_flags |= pose_flags::InMove;
            return;
        }
    }
    if (pose_lying(ctx->self))
        ctx->self->pose_flags |= pose_flags::InMove;
    if (kind != -1)
        wrestler_push_apart(ctx->self, mem_f32(A_PUSH_APART_SPEEDS + 4u * (u32)kind), 0, -1, 1);
}

// N64 0x801413FC: moves the wrestler to the animation's end place (anim_player byte 6): the
// place_action_flags place bits 0x78 become 0x08 (1), 0x20 (2), 0x10 (3) or 0x40 (7); other values leave them.
// No Mercy: anim_end_location (0x801300F0). The place is the place_action_flags bits 0x78 (No Mercy location bits
// 0x001 / 0x004 / 0x002 under 0xF800, 0x020 under 0xFBE0); places 1 / 2 / 3 / 7 set 0x08 / 0x20 / 0x10 /
// 0x40, all under the mask 0xFF87; no case 6 (No Mercy 0x400).
void anim_end_location(Wrestler *w) {
    switch (w->anim_player[6]) {
    case 1: w->place_action_flags = (w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::InRing; break;
    case 2: w->place_action_flags = (w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::OnFloor; break;
    case 3: w->place_action_flags = (w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::OnApron; break;
    case 7: w->place_action_flags = (w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::RaisedPlace; break;
    default: break;
    }
}

// N64 0x80141490: whether the animation's end pose (anim_player byte 7) is 20-47, a lying pose.
// No Mercy: pose_lying (0x80130170). No difference found.
s32 pose_lying(const Wrestler *w) { return (u32)(w->anim_player[7] - 20) < 28; }

// N64 0x801414A0: for an animation ending in poses 18-47: the side (pose_flags 0x01 on odd poses, cleared
// on even) and place_action_flags 0x400 for poses 44 / 45 (the slouched sit), cleared otherwise; returns 1.
// Other poses: returns 0 and changes nothing.
// No Mercy: pose_lying_set_flags (0x80130180). The range is 18-47 (No Mercy 20-47, as pose_lying); the 44 / 45
// bit is place_action_flags 0x400 (No Mercy action_flags 0x10).
s32 pose_lying_set_flags(Wrestler *w) {
    u8 pose = w->anim_player[7];
    if (!((u32)(pose - 18) < 30))
        return 0;
    if (pose & 1)
        w->pose_flags |= pose_flags::FaceDown;
    else
        w->pose_flags &= (u16)~pose_flags::FaceDown;
    if ((u32)(w->anim_player[7] - 44) < 2)
        w->place_action_flags |= place_action_flags::Sitting;
    else
        w->place_action_flags &= (u16)~place_action_flags::Sitting;
    return 1;
}

// N64 0x800F8EE0: the state change.
// - The new state; step, +0x24, scratch_flags and state_flags cleared.
// - update_flags bit 0x01 cleared and 0x10 set, misc_flags 0x10 and pose_flags 0x20 cleared, place_action_flags 0x01
// set. No Mercy: wrestler_set_state (0x800EB5E0).
// - No save of the previous state / step.
// - Nothing cleared beyond +0x24 (No Mercy's state_timer place, guess), scratch_flags and
//   state_flags (No Mercy also clears call_flags, stay_flags, bounds_override, contact_flags 0x41 and
//   cage_flags 0x01).
// - place_action_flags 0x01 is set where No Mercy sets action_flags 0x01.
// - No state-dependent misc_flags clears (No Mercy's 0x3000 for states 0x01 / 0x31 / 0x18 / 0x32 and
//   0x800 outside 0x31).
void wrestler_set_state(Wrestler *w, s32 new_state) {
    w->state = (s16)new_state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    wf<s16>(w, 0x24) = 0;  // ? No Mercy's state_timer by its place in the clears
    w->update_flags &= (u16)~update_flags::RunAgain;
    w->misc_flags &= (u16)~misc_flags::RunStrikeCamera;
    w->place_action_flags |= place_action_flags::Busy;
    w->pose_flags &= (u16)~pose_flags::PushingDazed;
    w->update_flags |= update_flags::StateSet;
}

// N64 0x800F8F88: puts the wrestler in `state` and frees it from its pair: wrestler_set_state's body, inline (state,
// step 0, +0x58 / +0x2BA / +0x24 cleared, update_flags bit 0x01 cleared and 0x10 set, misc_flags 0x10 and pose_flags
// 0x20 cleared, place_action_flags 0x01 set), then wrestler_unpair.
// No Mercy: wrestler_set_state_free (0x800EB704) (found by this decomp; the group gave no counterpart).
// - There it calls wrestler_set_state, which also saves the previous state and clears more fields.
// - Here the set-state body is this game's wrestler_set_state (0x800F8EE0), copied inline, with its own fields and
//   bits.
void wrestler_set_state_free(Wrestler *w, s32 new_state) {
    u16 old_update_flags = w->update_flags;
    u16 old_misc_flags = w->misc_flags;
    u16 old_place_action_flags = w->place_action_flags;
    w->state = (s16)new_state;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    wf<s16>(w, 0x24) = 0;  // ? No Mercy's state_timer, by its place in wrestler_set_state
    w->update_flags = old_update_flags & (u16)~update_flags::RunAgain;
    u16 old_pose_flags = w->pose_flags;
    u16 cleared_update_flags = w->update_flags;
    w->misc_flags = old_misc_flags & (u16)~misc_flags::RunStrikeCamera;
    w->place_action_flags = old_place_action_flags | place_action_flags::Busy;
    w->pose_flags = old_pose_flags & (u16)~pose_flags::PushingDazed;
    w->update_flags = cleared_update_flags | update_flags::StateSet;
    wrestler_unpair(w);
}

// N64 0x800FB8A8: 1 while play is stopped for everyone (No Mercy's
// match_play_stopped): the byte at 0x80175791 with 0x48, or the word at 0x80175848 with 0x200 while
// any wrestler slot is in use (+0x18 not -1).
s32 match_play_stopped(void) {
    if (mem_u8(0x80175791) & (match_flags1::NextRound | match_flags1::MatchOver))
        return 1;
    u16 arrived = mem_u16(A_RUNIN_FLAGS) & runin_flags::Arrived;
    for (s32 i = 0; i < 4; i++) {
        if (g_wrestlers[i].roster_id == -1)  // an empty slot
            continue;
        if (arrived)
            return 1;
    }
    return 0;
}

// N64 0x8013100C: with role_flags bit 0x02 and entrant_flags bit 0x02, clears entrant_flags 0x02 once the s16 at
// +0x28 is below 248.
void run_in_fresh_clear(Wrestler *w) {
    if (!(w->role_flags & role_flags::RunIn))
        return;
    u8 flags = w->entrant_flags;
    if (!(flags & entrant_flags::FreshRunIn))
        return;
    if (w->health_max < 248)
        w->entrant_flags = flags & (u8)~entrant_flags::FreshRunIn;
}

// N64 0x8013E660: the per-state step table at 0x80153CC8 (one u16 per state):
// - bits 0-11 name the steps it applies in;
// - 0x8000 / 0x4000 say the opponent's matching state is the one before / after;
// - 0x2000 a slide with the scale at 0x80153CA0[3], 0x1000 with [1].
// In a named step (and not misc_flags 0x200):
// - when the opponent is in the matching state and the animation frame has not passed
//   anim_player[17], or when w is lying, sets pose_flags 0x2000 (the first case ends there);
// - then the slide, if any (wrestler_push_apart, mask 0, nobody excluded, mode 1).
void state_move_step_auto(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->misc_flags & misc_flags::ForcedStayDown)
        return;
    s16 current = w->state;
    u16 entry = mem_u16(0x80153CC8 + 2 * current);
    s32 match = -1;
    if (entry & 0x8000)
        match = current - 1;
    if (entry & 0x4000)
        match = current + 1;
    s32 slide = (entry & 0x2000) ? 3 : -1;
    if (entry & 0x1000)
        slide = 1;
    u32 steps = entry & 0xFFF;
    u32 bit = 1;
    for (s32 i = 0; i < w->state_step; i++)
        bit <<= 1;
    if (!(bit & steps))
        return;
    if (ctx->rec_a->state == match) {
        Wrestler *self = ctx->self;
        if (!((s32)self->anim_player[17] < self->anim_frame)) {
            self->pose_flags |= pose_flags::InMove;
            return;
        }
    }
    if (pose_lying(ctx->self))
        ctx->self->pose_flags |= pose_flags::InMove;
    if (slide != -1)
        wrestler_push_apart(ctx->self, mem_f32(A_PUSH_APART_SPEEDS + 4 * slide), 0, -1, 1);
}

// N64 0x801487D8: counts frames while tag_place_flags 0x01 is set (+0x308); past the limit for the
// setting byte 0x800B62CA (s16 table 0x80154504) sets tag_place_flags 0x02. Bit 0x01 clear: clears 0x02
// and the count.
// No Mercy: out_of_place_timer (0x80137F24). No difference found beyond the numbers (count at +0x308, table
// 0x80154504 by the byte 0x800B62CA; No Mercy 0x8014DCA4 by 0x800BD929).
void out_of_place_timer(Wrestler *w) {
    if (!(w->tag_place_flags & tag_place_flags::OutOfPlace)) {
        w->tag_place_flags &= (u8)~tag_place_flags::OutOfPlaceTooLong;
        w->out_of_place_count = 0;
        return;
    }
    w->out_of_place_count++;
    // ? 0x800B62CA: a signed byte picking the limit (No Mercy reads 0x800BD929 here)
    if (mem_s16(0x80154504 + 2u * (u32)(s32)mem_s8(0x800B62CA)) < w->out_of_place_count)
        w->tag_place_flags |= tag_place_flags::OutOfPlaceTooLong;
}

// N64 0x8014F8E4: with mask 0x2000 and meter_flags 0x04 set: clears meter_flags 0x04 and sets +0x2A
// (spirit) to 50.
void finisher_mode_end(Wrestler *w, u32 mask) {
    if (!(mask & 0x2000))
        return;
    u8 flags = w->meter_flags;
    if (!(flags & meter_flags::FinisherMode))
        return;
    w->meter_flags = flags & (u8)~meter_flags::FinisherMode;
    w->spirit = 50;
}

// N64 0x801286C0: the word at +0x30C of the wrestler in `slot`, or -1 when the slot is not in the
// match (+0x18 == -1).
s32 wrestler_points(s32 slot) {
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("slot outside 0..3");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    if (w->roster_id == -1)  // the slot is empty (No Mercy's roster_id)
        return -1;
    return w->points;  // ? not named yet
}

// N64 0x80130D34: whether the wrestler in `slot` has meter_flags bit 0x08 (picks the HUD sprite set).
s32 is_special_alt_badge(s32 slot) {
    if ((u32)slot >= 4) VP_UNDECOMPILED("slot out of range");  // the original does not check
    return (g_wrestlers[slot].meter_flags & meter_flags::FinisherTauntBoost) != 0;
}

// N64 0x800F9320: the angle and the distance from a's point_120 to b's (line_xz), into
// angle_out / dist_out where they are not null.
void wrestler_angle_dist_to(Wrestler *a, Wrestler *b, s32 *angle_out, f32 *dist_out) {
    struct { f32 dx, dist, dz; s32 angle; } seg;
    line_xz(&a->point_120, &b->point_120, &seg);
    if (angle_out != nullptr)
        *angle_out = seg.angle;
    if (dist_out != nullptr)
        *dist_out = seg.dist;
}

}  // namespace vpw2
