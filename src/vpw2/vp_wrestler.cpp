// vp_wrestler.cpp: see README.md. Ported by difference from src/nomercy/nm_wrestler.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F9494: turns the facing toward `angle` by at most `step`; on arrival sets `flag` in
// flags8a and returns 1, else steps the facing by `step` the short way round and returns 0.
// No Mercy: wrestler_turn_toward (0x800EBA84). No difference found (the angle difference is
// func_8013F67C here, No Mercy's angle_diff).
s32 wrestler_turn_toward(Wrestler *w, s32 angle, s32 step, u16 flag) {
    s32 d = func_8013F67C(angle, w->facing);  // signed difference angle - facing
    if (abs_i(d) < step) {
        w->facing = angle;
        w->flags8a |= flag;
        return 1;
    }
    w->facing = angle_add(w->facing, d >= 0 ? step : -step);
    return 0;
}

// N64 0x8012A86C: op 0 resets the update start slot (0x8015DB9C) and the four 16-entry state
// histories (0x80175798, 32 bytes per slot). op 1 runs the frame: clears flags88 0x02 / 0x10,
// copies the model joints in, then updates the four wrestlers in passes starting at the start slot
// (paired-move wrestlers with their partners, everyone not done, those asking to run again),
// advances the start slot, turns the wrestlers with flags8a 0x200 toward their opponents, runs the
// object passes, fills the per-slot "player controlled" bytes, ground contact, the replay record,
// and pushes each wrestler's state into its history.
// No Mercy: wrestlers_update_all (0x80117F28). Only three update passes: no objects_update (No Mercy's
// g_match_flags 0x08 check) and no fourth "run again" pass after it; the turn toward the opponent
// goes through func_800F9320 (angle out of a pointer) rather than angle_to on point_120; the object
// calls are objects_wrestler_contact then object_pose_in_place (No Mercy objects_cleanup then
// objects_wrestler_contact); the CPU bit is flags_e9 0x04 (No Mercy 0x08); the states left out of
// the history are 0x33 (settle) and 1 (standing). Addresses are this game's.
void wrestlers_update_all(s32 op) {
    if (op == 0) {
        mem_w32(0x8015DB9C, 0);  // g_update_first_slot
        for (s32 i = 0; i < 4; i++)
            for (s32 k = 15; k >= 0; k--)
                mem_w16(0x80175798 + 32 * i + 2 * k, 0);  // g_state_history[i][k]
        return;
    }
    if (op != 1)
        return;
    for (s32 i = 0; i < 4; i++)
        g_wrestlers[i].flags88 &= 0xFFED;
    wrestler_joints_update();
    // Pass 1: wrestlers in a paired move (flags88 0x04), each followed by its two pair slots.
    s32 s = mem_s32(0x8015DB9C);
    do {
        Wrestler *w = &g_wrestlers[s];
        if ((w->flags88 & 4) && !(w->flags88 & 2)) {
            wrestler_tick(s);
            for (s32 k = 0; k < 2; k++) {
                s32 p = wf<s32>(w, 0x2BC + 4 * k);  // pair_slot, then the word after it (+0x2C0)
                // The original reads g_wrestlers[p].flags88 before testing p == -1 (a read before the
                // array when p is -1, with no effect on what follows); the test is done first here.
                if (p == -1)
                    continue;
                if ((u32)p >= 4)
                    VP_UNPORTED("pair slot out of range (the original does not check)");
                if (!(g_wrestlers[p].flags88 & 2))
                    wrestler_tick(p);
            }
        }
        s = (s + 1) & 3;
    } while (s != mem_s32(0x8015DB9C));
    // Pass 2: everyone not done yet.
    do {
        if (!(g_wrestlers[s].flags88 & 2))
            wrestler_tick(s);
        s = (s + 1) & 3;
    } while (s != mem_s32(0x8015DB9C));
    // Pass 3: wrestlers whose state asked to run again (flags88 0x01).
    do {
        if (g_wrestlers[s].flags88 & 1)
            wrestler_tick(s);
        s = (s + 1) & 3;
    } while (s != mem_s32(0x8015DB9C));
    mem_w32(0x8015DB9C, (u32)((s + 1) & 3));

    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->flags8a & 0x200) {
            s32 opp = w->opponent;
            if ((u32)opp >= 4)
                VP_UNPORTED("opponent slot out of range (the original does not check)");
            s32 angle;  // sp+0x10
            func_800F9320(w, &g_wrestlers[opp], &angle, nullptr);  // the angle from point_120 to the opponent's
            wrestler_turn_toward(w, angle, 341, 0);
        }
    }
    objects_wrestler_contact();
    object_pose_in_place();
    for (s32 i = 0; i < 4; i++)
        mem_w8(0x8009B0CC + i, (g_wrestlers[i].flags_e9 & 4) ? 0 : 1);  // 1: player controlled (No Mercy's g_cpu_flags)
    wrestlers_ground_contact();
    replay_record();
    // The state history: each wrestler's last 16 states other than settle (0x33) and standing (1).
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        u32 h = 0x80175798 + 32 * i;
        s32 st = w->state;
        if (st == 0x33 || st == 1)
            continue;
        if (st == mem_s16(h) && !(w->flags88 & 0x10))
            continue;
        for (s32 k = 15; k > 0; k--)
            mem_w16(h + 2 * k, mem_u16(h + 2 * (k - 1)));
        mem_w16(h, (u16)w->state);
    }
}

// N64 0x8012AC30: one slot's frame. Unless the record's +0x18 is -1: copies the pad (0x8009B154 +
// 12 x pad, pad from 0x80175B58) into the input entry (0x8016C058 + 56 x slot) through input_remap,
// and Z with a C button toggles CPU control (flags_e9 0x04, AI block word cleared) when the match
// type allows; a CPU wrestler runs ai_update (again while flags88 0x01) and takes its input from
// the AI block (0x8016C1E0 + 152 x slot); then the stick flag, the input history, wrestler_update
// (again while flags88 0x01), and the animation-end bookkeeping in flags5c (0x200 ended, 0x01 in
// the active window).
// No Mercy: wrestler_tick (0x80118368). The pad block is skipped on match type 0x8000 (No Mercy
// 0x2000000). The CPU toggle is refused on match type 0x100 when flags_e9 & 3 is clear, on 0x10200,
// and on 0x400 together with 0x800 (No Mercy: 0x1000 / 0x8016B9CC / 0x400000, 0x3A000, 0x4000 with
// 0x600000 or rule 0x100000); the CPU bit is flags_e9 0x04 (No Mercy 0x08) and the per-slot byte is
// written on match type 0x400 (No Mercy 0x4000). No run-in state check before ai_update (No Mercy
// zeroes the input in RunIn). The animation end compares one id, 7826 (No Mercy 0x30E7 and 0x31C9);
// with flags5c 0x01 set it only sets 0x200 (No Mercy also calls pose_is_lying and anim_end_location
// there); with it clear only anim_end_location is called (no pose_is_lying). The bits are flags5c
// 0x200 / 0x01 (No Mercy flags80 0x08 / 0x01). AI block stride 152 (No Mercy 176).
void wrestler_tick(s32 slot) {
    Wrestler *w = &g_wrestlers[slot];
    if (wf<s16>(w, 0x18) == -1)  // No Mercy's roster_id: an empty slot
        return;
    u32 in = 0x8016C058 + 56 * slot;  // the input entry (No Mercy's g_input[slot], same layout)
    if (!(g_match_type & 0x8000)) {
        s32 pad = mem_s32(0x80175B58 + 4 * slot);  // the controller this slot reads
        u32 p = 0x8009B154 + 12 * pad;              // the pad: +0 held, +2 pressed, +6 / +7 stick
        mem_w16(in + 0x28, mem_u16(p));
        mem_w16(in + 0x2A, mem_u16(p + 2));
        input_remap(pad, in + 0x28);
        input_remap(pad, in + 0x2A);
        mem_w16(in + 0x2C, (u16)(s16)mem_s8(p + 6));
        mem_w16(in + 0x2E, (u16)(s16)mem_s8(p + 7));
        // Z with a C button (raw pad): switch the slot between the player and the CPU.
        s32 toggle = (mem_u16(p + 2) & 0x2000) ? (mem_u16(p) & 0xF) != 0 : 0;
        if (toggle) {
            u32 type = g_match_type;
            if ((type & 0x100) && !(w->flags_e9 & 3))
                toggle = 0;
            if (type & 0x10200)
                toggle = 0;
            if ((type & 0x400) && (type & 0x800))
                toggle = 0;
            if (toggle) {
                if (w->flags_e9 & 4) {
                    w->flags_e9 &= 0xFB;
                } else {
                    w->flags_e9 |= 4;
                    mem_w32(0x8016C1E0 + 152 * slot, 0);  // the AI block's first word
                }
                if (g_match_type & 0x400) {
                    if (w->flags_e9 & 4)
                        mem_w8(0x8009FCE1 + 28 * slot, 1);
                    else
                        mem_w8(0x8009FCE0 + 28 * slot, 1);
                }
            }
        }
    }
    if (w->flags_e9 & 4) {  // CPU controlled
        do
            ai_update((s8)slot);
        while (w->flags88 & 1);
        u32 ai = 0x8016C1E0 + 152 * slot;
        mem_w16(in + 0x28, mem_u16(ai + 0x0C));
        mem_w16(in + 0x2A, mem_u16(ai + 0x0E));
        mem_w16(in + 0x2C, (u16)(s16)mem_s8(ai + 0x12));
        mem_w16(in + 0x2E, (u16)(s16)mem_s8(ai + 0x13));
    }
    if (abs_i(mem_s16(in + 0x2C)) < 41 && abs_i(mem_s16(in + 0x2E)) < 41)
        mem_w8(in + 0x30, 0);  // stick_pushed
    else
        mem_w8(in + 0x30, 1);
    input_history_push(slot);
    do
        wrestler_update(slot);
    while (w->flags88 & 1);

    s32 frame = w->anim_frame;
    if (frame == 0)
        frame = 1;
    u16 f = w->flags5c;
    if (f & 1) {
        if (!(frame < w->anim_player[0x14]) && w->anim_id != 7826)
            w->flags5c = f | 0x200;  // the animation has ended
    } else {
        if (!(frame < w->anim_player[0x14]) && w->anim_id != 7826) {
            w->flags5c = f | 0x200;
            anim_end_location(w);
        }
        u16 g = w->flags5c;
        if (!(g & 0x200) && !(frame < w->anim_player[0x0E]) && !(w->anim_player[0x0F] < frame))
            w->flags5c = g | 1;  // inside the animation's active window
    }
    w->flags88 |= 2;  // updated this frame
}

// N64 0x801306C0: op 0 stops the hit flash, op 1 counts hit_flash_timer down, keeping flags_ee 0x20
// set while it is still >= 0 (and clamping it to 0 once it goes negative).
// No Mercy: hit_flash (0x8011CCF0). No difference found.
void hit_flash(Wrestler *w, s32 op) {
    if (op == 0) {
        w->hit_flash_timer = 0;
        return;
    }
    if (op != 1)
        return;
    w->flags_ee &= 0xDF;
    if (--w->hit_flash_timer >= 0)
        w->flags_ee |= 0x20;
    else
        w->hit_flash_timer = 0;
}

// N64 0x801309F4: the spirit meter. 0 restart the drift timer; 1 every 120 frames drift toward 50
// (+3 below 31, +2 below 50, -1 above 50), or -8 (to at least 1) while flags5c 0x20 is set on w
// and clear on its opponent; 2 the meter modes' countdown (expiry: empty -> 40, SPECIAL -> 70,
// finisher -> 60); 3 a mode loses 60 frames; 4 empty for 300 frames; 5 the taunt (SPECIAL ->
// finisher mode for 600 frames, returns 1); 6 adds flags_ee 0x08 for 300 frames under conditions.
// No Mercy: spirit_update (0x8011D100). op 1 skips on flags_ee & 0x0F (No Mercy & 7) and has no
// location 0x400 check; its "outside while the opponent is inside" test is flags5c 0x20 set on w and
// clear on the opponent (No Mercy location & 3 clear on w and set on the opponent); op 3 tests
// flags_ee & 0x0E (No Mercy & 6); op 6 is new (see below); there is no op 7 (No Mercy: spirit 50),
// ops >= 7 do nothing.
s32 spirit_update(Wrestler *w, s32 op) {
    switch (op) {
    case 0:
        w->spirit_timer = 120;
        break;
    case 1:
        if (w->flags_ee & 0xF)
            return 0;
        if (--w->spirit_timer > 0)
            return 0;
        w->spirit_timer = 120;
        if (w->flags5c & 0x20) {
            if ((u32)w->opponent >= 4)
                VP_UNPORTED("opponent slot out of range (the original does not check)");
            if (!(g_wrestlers[w->opponent].flags5c & 0x20)) {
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
        if (!(w->flags_ee & 7))
            return 0;
        if (--w->spirit_timer > 0) {
            if (!(w->flags_ee & 2) || w->spirit >= 100)
                return 0;
            w->spirit_timer = 120;
            w->flags_ee = 0;
            break;
        }
        if (w->flags_ee & 1)
            w->spirit = 40;
        if (w->flags_ee & 2)
            w->spirit = 70;
        if (w->flags_ee & 4)
            w->spirit = 60;
        w->spirit_timer = 120;
        w->flags_ee = 0;
        break;
    case 3:
        if (!(w->flags_ee & 0xE))
            return 0;
        w->spirit_timer -= 60;
        break;
    case 4:
        w->spirit_timer = 300;
        w->spirit = 0;
        w->flags_ee = 1;
        break;
    case 5:
        if (!(w->flags_ee & 2))
            return 0;
        w->spirit_timer = 600;
        w->flags_ee = 4;
        return 1;
    case 6: {
        // ? Not in No Mercy: in finisher mode (flags_ee 4) without 0x08 yet, bonus_flags 0x04 clear,
        // the attrs record's halfword +0x38 & 0x0C set and flags5c & 0x68 set: add flags_ee 0x08,
        // 300 frames, and set bonus_flags 0x04 (once per match?). Meaning unknown.
        u8 ee = w->flags_ee;
        if (ee & 8)
            return 0;
        if (!(ee & 4))
            return 0;
        if (w->bonus_flags & 4)
            return 0;
        if (!(mem_u16(w->attrs + 0x38) & 0xC))
            return 0;
        if (!(w->flags5c & 0x68))
            return 0;
        w->flags_ee = ee | 8;
        w->spirit_timer = 300;
        w->bonus_flags |= 4;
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
    u32 a = 0x8015DC10 + 4 * w->slot;
    if (op == 0) {
        mem_w32(a, 60);
    } else if (op == 1) {
        s32 t = mem_s32(a);
        if (t > 0)
            mem_w32(a, (u32)(t - 1));
        else
            w->hits_taken = 0;
    }
}

// N64 0x80141248: for each of the four wrestlers, copies joints 1-19 of its model block
// (0x8009D674 + 2480 x slot, 124-byte joint records) into the record: the point at joint +0x00
// into the 16-byte entries from +0xC8 (joint 1 lands in point_120), and the point at joint +0x18
// into the array the record's +0x248 points to (entries 1-19, 16 bytes apart).
// No Mercy: wrestler_joints_update (0x8012FEDC). Model blocks are 2480 bytes (No Mercy 2852) and
// joints are counted from 1 at block +124; each joint's second point (+0x18) is also copied, through
// the pointer at +0x248; point_120 is joint 1's point as copied, not averaged with node 22 and halved
// (no f64 math here). Each point is stored x, z, y.
void wrestler_joints_update() {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        for (s32 j = 1; j < 20; j++) {
            u32 src = 0x8009D674 + 2480 * i + 124 * j;
            wf<f32>(w, 0xB8 + 16 * j) = mem_f32(src);
            wf<f32>(w, 0xB8 + 16 * j + 8) = mem_f32(src + 8);
            wf<f32>(w, 0xB8 + 16 * j + 4) = mem_f32(src + 4);
            // ? +0x248 holds an N64 address, re-read before each store as the original does. If it
            // ever points into a wrestler record these stores must go to the host struct instead.
            mem_wf32(wf<u32>(w, 0x248) + 16 * j, mem_f32(src + 0x18));
            mem_wf32(wf<u32>(w, 0x248) + 16 * j + 8, mem_f32(src + 0x20));
            mem_wf32(wf<u32>(w, 0x248) + 16 * j + 4, mem_f32(src + 0x1C));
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
        u16 cur = mem_u16(word);
        if (cur & bit) {
            mem_w16(word, cur & (u16)~bit);
            out |= mem_u16(0x80154490 + 2 * i);
        }
    }
    if (mem_u16(word) & (u16)~seen & 0xE03F)
        out |= mem_u16(0x801544A0);
    mem_w16(word, out);
}

// N64 0x80143E38: shifts the slot's 10-entry held / pressed histories (input entry 0x8016C058 +
// 56 x slot) and puts this frame's buttons first, then fills the "this or last frame" words
// (+0x32 held, +0x34 pressed) and last frame's held (+0x36).
// No Mercy: input_history_push (0x80132A48). No difference found (entries at 0x8016C058 here).
void input_history_push(s32 slot) {
    u32 in = 0x8016C058 + 56 * slot;
    for (s32 i = 8; i >= 0; i--) {
        mem_w16(in + 2 * (i + 1), mem_u16(in + 2 * i));                // held_hist
        mem_w16(in + 0x14 + 2 * (i + 1), mem_u16(in + 0x14 + 2 * i));  // pressed_hist
    }
    u16 prev_held = mem_u16(in + 0x02);
    u16 prev_held2 = mem_u16(in + 0x02);
    u16 prev_pressed = mem_u16(in + 0x16);
    mem_w16(in + 0x00, mem_u16(in + 0x28));  // held_hist[0] = held
    u16 cur_held = mem_u16(in + 0x00);
    mem_w16(in + 0x14, mem_u16(in + 0x2A));  // pressed_hist[0] = pressed
    u16 cur_pressed = mem_u16(in + 0x14);
    mem_w16(in + 0x36, prev_held);           // held_prev
    mem_w16(in + 0x32, cur_held | prev_held2);
    mem_w16(in + 0x34, cur_pressed | prev_pressed);
}

// N64 0x80148838: in tag matches (match type 0x200) without rule 0x40, a legal man (flags_e9 0x08)
// counts tag_state up every frame (the tag timer).
// No Mercy: tag_rules_check (0x80137F84). Match-type bit 0x200 (No Mercy 0x2000) and legal-man bit
// flags_e9 0x08 (No Mercy 0x10).
void tag_rules_check(Wrestler *w) {
    if ((g_match_type & 0x200) && !(g_match_rules & 0x40) && (w->flags_e9 & 8))
        w->tag_state++;
}

// A field of the state context that types.h does not name yet, by its offset (host order). Local
// helper with no N64 address of its own (the original writes the context at 0x8015D970 directly).
template <class T> static inline T &ctx_field(WrestlerCtx *ctx, u32 off) { return *(T *)((u8 *)ctx + off); }

// N64 0x800F3A00: one slot's update: fills the state context (0x8015D970) with the slot, its
// opponent / partner / pair slots and their records, and this frame's input (0x8016C080 + 56 x
// slot); copies the partner's +0x72 flag byte, counts the state timer, clears the per-frame flag
// bits, ORs the slot's bit into the frame bits; with a match interruption (func_800FB8A8) or
// flags_f1 0x01 marks flags5c 0x01 (the input is also dropped on an interruption); then the
// opponent angle / distance, the ring zone, the per-frame helpers, the automatic state step and
// the state handler.
// No Mercy: wrestler_update (0x800E5890). The input fields are copied the same way, but the
// partner's byte is +0x72 (u8, No Mercy the u16 flags80). The per-frame clears differ: +0x72 &=
// 0xC8 and flags5c &= 0xF478 (No Mercy flags80 &= 0xF810 and location &= 0xE7FF), flags86 &= 0x7FFF
// (No Mercy 0xDFFF), flags8a &= 0x94BF in one go (No Mercy 0x94FF, then 0xFFBF after
// airborne_fall_step); no flags_f7 / flags8e clears, no contact / _unk068 writes. The interruption
// and flags_f1 marks are flags5c 0x01 (No Mercy flags80 0x01). No airborne_fall_step and no
// joint_zone; the opponent angle and distance come from func_800F9320 before the ring zone (No
// Mercy dist_to / angle_to on point_120 after state_move_step_auto); the ring zone is of pos only.
void wrestler_update(s32 slot) {
    WrestlerCtx *c = &g_wrestler_ctx;  // N64 0x8015D970 (No Mercy's g_wrestler_ctx)
    Wrestler *self = &g_wrestlers[slot];
    c->slot = slot;
    c->slot_a = self->opponent;
    ctx_field<s32>(c, 0x08) = self->partner;     // No Mercy's slot_b
    ctx_field<s32>(c, 0x0C) = self->pair_other;  // No Mercy's slot_c
    ctx_field<s32>(c, 0x10) = self->slot_d;      // No Mercy's slot_d
    // The original forms the four record pointers without checking the slots (as No Mercy).
    c->rec_a = &g_wrestlers[0] + c->slot_a;
    c->self = self;
    c->rec_b = &g_wrestlers[0] + ctx_field<s32>(c, 0x08);
    c->rec_c = &g_wrestlers[0] + ctx_field<s32>(c, 0x0C);
    c->rec_d = &g_wrestlers[0] + ctx_field<s32>(c, 0x10);
    // The input entry (as wrestler_tick: 0x8016C058 + 56 x slot, this part from +0x28).
    u32 in = 0x8016C058 + 56 * slot;
    c->buttons = mem_u16(in + 0x28);                 // held
    c->pressed = mem_u16(in + 0x2A);                 // pressed
    c->in_0a = mem_u16(in + 0x32);                   // No Mercy's held2
    ctx_field<u16>(c, 0x26) = mem_u16(in + 0x34);    // No Mercy's in_0c (pressed2)
    ctx_field<u16>(c, 0x28) = mem_u16(in + 0x36);    // No Mercy's in_0e (held_prev)
    ctx_field<s32>(c, 0x18) = mem_s16(in + 0x2C);    // No Mercy's in_s16_a (stick x)
    c->in_s16_b = mem_s16(in + 0x2E);                // stick y
    c->in_byte = mem_s8(in + 0x30);                  // stick_pushed
    // The partner's flag byte (+0x72, No Mercy's flags80): the original does not check the slot.
    if ((u32)self->partner >= 4)
        VP_UNPORTED("partner slot out of range (the original does not check)");
    self->partner_flags80 = g_wrestlers[self->partner]._unk72[0];
    wf<u16>(self, 0x24)++;  // No Mercy's state_timer
    self->idle_flags &= 0xE7;
    self->_unk72[0] &= 0xC8;
    self->flags5c &= 0xF478;
    self->flags88 &= 0xFFFE;
    self->flags_ee &= 0xEF;
    self->flags86 &= 0x7FFF;
    self->flags8a &= 0x94BF;
    self->flags8c &= 0xFF97;
    self->frame_flags = 0;
    self->dpad_held = 0;
    self->act_flags = 0;
    // 0x80174EF4: the frame bits (No Mercy's g_frame_bits); 0x801543BC: the per-slot bits.
    mem_w32(0x80174EF4, mem_u32(0x80174EF4) | mem_u32(0x801543BC + 4u * (u32)c->slot));
    if (c->buttons & 0x2000)
        self->flags8c |= 0x08;
    if (func_800FB8A8()) {  // No Mercy's match_can_interrupt: no control this frame
        self->flags5c |= 0x01;
        c->buttons = 0;
        c->pressed = 0;
        c->in_byte = 0;
    }
    if (self->flags_f1 & 1)
        self->flags5c |= 0x01;
    func_800F9320(c->self, c->rec_a, &c->facing_to_opponent, &c->opp_distance);
    c->self->ring_zone = (s16)ring_zone_of(&c->self->pos);
    hits_taken_decay(c->self, 1);
    spirit_update(c->self, 2);
    func_801487D8(c->self);  // No Mercy's idle_timer
    tag_rules_check(c->self);
    hit_flash(c->self, 1);
    func_8013100C(c->self);  // No Mercy's run_in_fresh_clear
    timed_press_check(c->self, c->buttons, c->pressed, 0);
    func_8013E660(c);  // No Mercy's state_move_step_auto
    state_handler(c->self->state)(c);  // g_state_handlers (0x80152130)
}

// N64 0x800F8F34: sets the state and has it run again this frame (flags88 0x01). The body of
// wrestler_set_state (0x800F8EE0) is inlined: state, step, state_counter, state_flags and the state
// timer (+0x24) zeroed; flags88 0x01 cleared and 0x10 set, flags8c 0x10 and flags8a 0x20 cleared,
// flags5c 0x01 set; here the final flags88 write sets 0x11.
// No Mercy: wrestler_set_state_now (0x800EB6D4). No Mercy calls wrestler_set_state, whose body is
// longer (prev_state / prev_step kept, call_flags / stay_flags / bounds_override zeroed, flags8e /
// flags_f7 clears, the flags8c 0x3000 / 0x800 clears by state); this game's inlined body has none
// of that, and its flags80 0x01 is flags5c 0x01.
void wrestler_set_state_now(Wrestler *w, s32 state) {
    w->state = (s16)state;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    wf<u16>(w, 0x24) = 0;  // No Mercy's state_timer
    w->flags88 &= 0xFFFE;
    w->flags8c &= 0xFFEF;
    w->flags5c |= 0x01;
    w->flags8a &= 0xFFDF;
    w->flags88 |= 0x11;  // 0x10 as wrestler_set_state, 0x01: run again this frame
}

// N64 0x800F8FF0: sets the state, unpairs, and has the state run again this frame. The body of
// wrestler_set_state (0x800F8EE0) is inlined, then wrestler_unpair, then flags88 0x01.
// No Mercy: wrestler_set_state_free_now (0x800EB730). No Mercy goes through wrestler_set_state_free
// (wrestler_set_state + wrestler_unpair); here wrestler_set_state's body is inlined, with the same
// differences from No Mercy's wrestler_set_state as wrestler_set_state_now (shorter body, flags5c 0x01
// for flags80 0x01).
void wrestler_set_state_free_now(Wrestler *w, s32 state) {
    w->state = (s16)state;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    wf<u16>(w, 0x24) = 0;  // No Mercy's state_timer
    w->flags88 &= 0xFFFE;
    w->flags8c &= 0xFFEF;
    w->flags5c |= 0x01;
    w->flags8a &= 0xFFDF;
    w->flags88 |= 0x10;
    wrestler_unpair(w);
    w->flags88 |= 0x01;  // run again this frame
}

// N64 0x800F9074: ends a pairing: both pair slots (+0x2BC / +0x2C0) to -1, flags88 0x04 cleared.
// No Mercy: wrestler_unpair (0x800EB760). No difference found.
void wrestler_unpair(Wrestler *w) {
    w->pair_slot = -1;
    wf<s32>(w, 0x2C0) = -1;  // No Mercy's pair_slot2
    w->flags88 &= 0xFFFB;
}

// N64 0x8013E56C: per-step automatic movement of a state: when the bit of the state step is in the
// low 16 bits of `flags`, flags8a 0x2000 (no push) when the opponent is in state `step_from` and the
// animation is not past the player's byte 0x11 (then nothing more), or when lying; then, for `kind`
// not -1, the push against the other bodies with the speed 0x80153CA0[kind] and no mask.
// No Mercy: state_move_step (0x8012C244). No lock-up (0x51 / 0x52) push mask: the mask is always 0;
// the step-bit test keeps only the low 16 bits of flags; no 0x4000000 gate on the lying test and no
// 0x8000000 flag; the speed table is 0x80153CA0 (No Mercy 0x8014D268).
void state_move_step(WrestlerCtx *ctx, s32 step_from, s32 kind, u32 flags) {
    u32 bit = 1;
    for (s32 i = 0; i < ctx->self->state_step; i++)
        bit <<= 1;
    if (!(u16)(flags & bit))
        return;
    if (ctx->rec_a->state == step_from) {
        Wrestler *w = ctx->self;
        if (!((s32)w->anim_player[0x11] < w->anim_frame)) {
            w->flags8a |= 0x2000;
            return;
        }
    }
    if (pose_lying(ctx->self))
        ctx->self->flags8a |= 0x2000;
    if (kind != -1)
        wrestler_move_step(ctx->self, mem_f32(0x80153CA0 + 4u * (u32)kind), 0, -1, 1);
}

// N64 0x801413FC: moves the wrestler to the animation's end place (anim_player byte 6): the
// flags5c place bits 0x78 become 0x08 (1), 0x20 (2), 0x10 (3) or 0x40 (7); other values leave them.
// No Mercy: anim_end_location (0x801300F0). The place is the flags5c bits 0x78 (No Mercy location bits
// 0x001 / 0x004 / 0x002 under 0xF800, 0x020 under 0xFBE0); places 1 / 2 / 3 / 7 set 0x08 / 0x20 / 0x10 /
// 0x40, all under the mask 0xFF87; no case 6 (No Mercy 0x400).
void anim_end_location(Wrestler *w) {
    switch (w->anim_player[6]) {
    case 1: w->flags5c = (w->flags5c & 0xFF87) | 0x08; break;
    case 2: w->flags5c = (w->flags5c & 0xFF87) | 0x20; break;
    case 3: w->flags5c = (w->flags5c & 0xFF87) | 0x10; break;
    case 7: w->flags5c = (w->flags5c & 0xFF87) | 0x40; break;
    default: break;
    }
}

// N64 0x80141490: whether the animation's end pose (anim_player byte 7) is 20-47, a lying pose.
// No Mercy: pose_lying (0x80130170). No difference found.
s32 pose_lying(const Wrestler *w) { return (u32)(w->anim_player[7] - 20) < 28; }

// N64 0x801414A0: for an animation ending in poses 18-47: the side (flags8a 0x01 on odd poses, cleared
// on even) and flags5c 0x400 for poses 44 / 45 (the slouched sit), cleared otherwise; returns 1.
// Other poses: returns 0 and changes nothing.
// No Mercy: pose_is_lying (0x80130180). The range is 18-47 (No Mercy 20-47, as pose_lying); the 44 / 45
// bit is flags5c 0x400 (No Mercy flags80 0x10).
s32 pose_is_lying(Wrestler *w) {
    u8 pose = w->anim_player[7];
    if (!((u32)(pose - 18) < 30))
        return 0;
    if (pose & 1)
        w->flags8a |= 0x01;
    else
        w->flags8a &= 0xFFFE;
    if ((u32)(w->anim_player[7] - 44) < 2)
        w->flags5c |= 0x400;
    else
        w->flags5c &= 0xFBFF;
    return 1;
}

// N64 0x800F8EE0: the state change: the new state, step, +0x24, state_counter and state_flags cleared;
// flags88 bit 0x01 cleared and 0x10 set, flags8c 0x10 and flags8a 0x20 cleared, flags5c 0x01 set.
// No Mercy: wrestler_set_state (0x800EB5E0). No save of the previous state / step; nothing cleared
// beyond +0x24 (No Mercy's state_timer place, guess), state_counter and state_flags (No Mercy also clears
// call_flags, stay_flags, bounds_override, flags8e 0x41 and flags_f7 0x01); flags5c 0x01 is set where No
// Mercy sets flags80 0x01; no state-dependent flags8c clears (No Mercy's 0x3000 for states 0x01 / 0x31 /
// 0x18 / 0x32 and 0x800 outside 0x31).
void wrestler_set_state(Wrestler *w, s32 state) {
    w->state = (s16)state;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    wf<s16>(w, 0x24) = 0;  // ? No Mercy's state_timer by its place in the clears
    w->flags88 &= 0xFFFE;
    w->flags8c &= 0xFFEF;
    w->flags5c |= 1;
    w->flags8a &= 0xFFDF;
    w->flags88 |= 0x10;
}

}  // namespace vpw2
