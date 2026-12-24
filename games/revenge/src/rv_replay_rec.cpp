// rv_replay_rec.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_replay_rec.cpp; checked against
// the machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800D54A0: the instant-replay recorder, run every frame.
// No Mercy: replay_record (0x8013092C). What differs:
// - The records are fixed arrays (wrestlers at 0x800EB6D0, 7200 bytes a slot, 12 a frame) and the
//   replay words are s16 (No Mercy reads pointers and keeps s32 words).
// - A frame's record: pos x / z / y x10 at +0 / +2 / +4 (No Mercy x / y / z), the facing word's low half
//   whole at +6 (No Mercy facing / 4 with contact-sound bits), the animation +8, frame - 1 (not below 0,
//   10 bits) with the posing mode's bit at +10. An empty slot writes only -1 at +8 (+10 is kept).
// - No breakable tables in slot 0's record; the objects are recorded by replay_record_objects (0x800F2750,
//   48 bytes a frame).
// - The index wraps at 600 without setting a "wrapped" bit; the start walks back with +600 / +599
//   wraps always (No Mercy stops at 0 before the record has wrapped).
// - A replay is started by the battle-royal test (type 0x400 with fewer than 3 legal) or singles
//   (0x100); the legal bit is flags_lo 0x200. The start sets the frame bits to the slot's bit | 1 only,
//   the countdown 2, back -15, 1 frame per recorded frame, start and end the index.
// - Starting a replay: frame bits 0x01 cleared and 0xFA set; with 0x100 (the end replay) back to where
//   the move's animation began.
// - Frame bits 0x04: recording stopped. 0x01: a replay requested. 0x100: the end replay.
void replay_record() {
    const u32 kSlotCam = 0x800E3F30;      // u16[4]: each slot's replay camera bits (No Mercy's 0x8014DB70)

    if (!(mem_u32(A_FRAME_BITS) & frame_bits::RecordStopped)) {
        for (s16 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            u32 rec = A_REPLAY_WRESTLERS + 7200u * (u32)(s32)i;
            if (w->roster_id == -1) {  // empty slot (No Mercy's roster_id)
                mem_w16(rec + 12u * (u32)(s32)mem_s16(A_REPLAY_POS) + 8, (u16)-1);
                continue;
            }
            mem_w16(rec + 12u * (u32)(s32)mem_s16(A_REPLAY_POS) + 8, (u16)w->anim_id);
            s32 frame = w->anim_frame - 1;
            frame &= ~(s32)(s16)frame >> 31;  // not below 0
            mem_w16(rec + 12u * (u32)(s32)mem_s16(A_REPLAY_POS) + 10, (u16)(frame & 0x3FF));
            mem_w16(rec + 12u * (u32)(s32)mem_s16(A_REPLAY_POS) + 0, (u16)(s32)((f64)w->pos.x * 10.0));
            mem_w16(rec + 12u * (u32)(s32)mem_s16(A_REPLAY_POS) + 2, (u16)(s32)((f64)w->pos.z * 10.0));
            mem_w16(rec + 12u * (u32)(s32)mem_s16(A_REPLAY_POS) + 4, (u16)(s32)((f64)w->pos.y * 10.0));
            mem_w16(rec + 12u * (u32)(s32)mem_s16(A_REPLAY_POS) + 6, (u16)w->facing);
            u16 mode_bit = 0;
            switch (mem_u32(A_ANIM_MODE + 4u * (u32)(s32)i)) {  // jump table 0x800E6D28
            case 2: case 3: mode_bit = 0x8000; break;
            case 6: mode_bit = 0x4000; break;
            default: break;
            }
            u32 mode_word = A_REPLAY_WRESTLERS + 12u * (u32)(s32)mem_s16(A_REPLAY_POS) + 7200u * (u32)(s32)i + 10;
            mem_w16(mode_word, mem_u16(mode_word) | mode_bit);
        }
        replay_record_objects(A_REPLAY_OBJECTS + 48u * (u32)(s32)mem_s16(A_REPLAY_POS));
        u16 next_pos = (u16)(mem_u16(A_REPLAY_POS) + 1);
        mem_w16(A_REPLAY_POS, next_pos);
        if (!((s16)next_pos < 600))
            mem_w16(A_REPLAY_POS, 0);
    }

    if (mem_u16(A_RUNIN_FLAGS) & runin_flags::RunningIn)  // a run-in is armed
        return;
    if (!(mem_u32(A_FRAME_BITS) & frame_bits::EndReplay) && !mem_u8(A_OPT_REPLAY_OFF)) {
        s32 legal = 0;
        for (s16 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->roster_id == -1)
                continue;
            if (w->flags_lo & flags_lo::Legal)  // legal
                legal++;
        }
        u16 type_hi = (u16)(g_match_type >> 16);  // lhu of the upper half
        // singles, or battle royal with under 3
        if ((type_hi & (match_type::Singles >> 16)) || (((type_hi >> 10) & 1) & ((s16)legal < 3))) {
            for (s16 i = 0; i < 4; i++) {
                Wrestler *w = &g_wrestlers[i];
                if (w->roster_id == -1)
                    continue;
                if (!(w->flags_lo & flags_lo::Legal))
                    continue;
                s8 opp_slot = w->opponent;
                // the original does not check the slot
                if ((u32)(s32)opp_slot >= 4) RV_UNDECOMPILED("replay_record: opponent slot out of range");
                if (!(g_wrestlers[opp_slot].flags_lo & flags_lo::Legal))
                    continue;
                if (w->anim_frame != (s32)w->anim_player[0x1A] + 15)  // the move's replay frame + 15
                    continue;
                u32 slot_bit = mem_u32(A_SLOT_BITS + 4u * (u32)(s32)i);
                if (!(mem_u32(A_FRAME_BITS) & slot_bit))
                    continue;
                // A replay of this move, from 15 frames back, shown twice.
                mem_w32(A_FRAME_BITS, slot_bit | frame_bits::ReplayRequest);
                mem_w8(A_REPLAY_SLOT, (u8)i);
                u16 pos = mem_u16(A_REPLAY_POS);
                mem_w16(A_REPLAY_COUNTDOWN, 2);
                mem_w16(A_REPLAY_BACK, (u16)-15);
                mem_w16(A_REPLAY_SLOW_STEPS, 1);
                mem_w8(A_REPLAY_OPPONENT, (u8)w->opponent);
                mem_w16(A_REPLAY_START, pos);
                mem_w16(A_REPLAY_END, pos);
                break;
            }
        }
    }

    if (mem_u16(A_RUNIN_FLAGS) & runin_flags::RunningIn)
        return;
    u32 bits = mem_u32(A_FRAME_BITS);
    if (!(bits & frame_bits::ReplayRequest))
        return;
    u16 start = mem_u16(A_REPLAY_START);
    u16 back = mem_u16(A_REPLAY_BACK);
    mem_w32(A_FRAME_BITS, (bits & ~(u32)frame_bits::ReplayRequest) |
                              (frame_bits::AllSlotsReload | frame_bits::ReplayFirstFrame | frame_bits::Replaying));
    u16 first = (u16)(start + back);
    mem_w16(A_REPLAY_START, first);
    if (!((s16)first < 600))
        mem_w16(A_REPLAY_START, (u16)(first - 600));
    s16 now = mem_s16(A_REPLAY_START);
    if (now < 0)
        mem_w16(A_REPLAY_START, (u16)(now + 600));
    if (bits & frame_bits::EndReplay) {
        // The end replay: back to where the move's animation began (a recorded frame under 2).
        u32 slot_rec = A_REPLAY_WRESTLERS + 7200u * (u32)(s32)mem_s8(A_REPLAY_SLOT);
        u16 frame_word = mem_u16(slot_rec + 12u * (u32)(s32)mem_s16(A_REPLAY_START) + 10);
        for (;;) {
            u16 start_pos = mem_u16(A_REPLAY_START);
            if ((frame_word & 0x3FF) < 2)
                break;
            u16 prev = (u16)(start_pos - 1);
            mem_w16(A_REPLAY_START, prev);
            if ((s16)prev < 0)
                mem_w16(A_REPLAY_START, (u16)(start_pos + 599));
            frame_word = mem_u16(slot_rec + 12u * (u32)(s32)mem_s16(A_REPLAY_START) + 10);
        }
    }
    u16 first_frame = mem_u16(A_REPLAY_START);
    s8 slot = mem_s8(A_REPLAY_SLOT);
    mem_w16(A_REPLAY_SLOW_COUNT, 0);
    mem_w16(A_REPLAY_CAMERA, 222);
    mem_w16(A_REPLAY_FRAME, first_frame);
    mem_w16(A_REPLAY_CAMERA, (u16)(mem_u16(kSlotCam + 2u * (u32)(s32)slot) | 0xDE));
}

// N64 0x800E1F1C: packs the four weapon objects into 12-byte replay records at rec (N64 address):
// +0 the object's +2, +1 its +1, +2 / +4 / +6 x / y / z * 10 (s16), +8 .. +11 the four angles / 16 (s8).
// The replay player (rv_frame.cpp) unpacks the same layout.
void replay_record_objects(u32 rec) {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        u32 out = rec + 12u * (u32)(s32)i;
        mem_w8(out + 0, mem_u8(obj + 2));
        mem_w8(out + 1, mem_u8(obj + 1));
        mem_w16(out + 2, (u16)(s32)((f64)mem_f32(obj + 4) * 10.0));    // trunc.w.d
        mem_w16(out + 4, (u16)(s32)((f64)mem_f32(obj + 8) * 10.0));
        mem_w16(out + 6, (u16)(s32)((f64)mem_f32(obj + 0xC) * 10.0));
        mem_w8(out + 8, (u8)(s32)((f64)mem_s32(obj + 0x10) * 0.0625));  // cvt.d.w, trunc.w.d
        mem_w8(out + 9, (u8)(s32)((f64)mem_s32(obj + 0x14) * 0.0625));
        mem_w8(out + 10, (u8)(s32)((f64)mem_s32(obj + 0x18) * 0.0625));
        mem_w8(out + 11, (u8)(s32)((f64)mem_s32(obj + 0x1C) * 0.0625));
    }
}
}  // namespace revenge
