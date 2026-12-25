// wm_replay_rec.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_replay_rec.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x8013CAA4: the instant-replay recorder, run every frame. Unless frame bit 0x04 (0x8016EA7C): each
// wrestler's pose goes into a 600-frame ring buffer (0x80158BC0, 7200 bytes a wrestler, 12 a frame) and the
// objects' into 0x8015FC40 (48 bytes a frame, replay_record_objects); the frame index 0x80166CC2 wraps at 600. Then a
// move whose animation reaches its replay frame + 15 starts a replay in singles, and a started replay (frame
// bit 0x01) sets up the playback words in the block at 0x80166CC0.
// No Mercy: replay_record (0x8013092C). What differs:
// - The buffer is a fixed array (No Mercy a pointer).
// - A frame is pos x / z / y x10 (z before y), the facing word's low half as is (No Mercy facing / 4 with the
//   contact_flags bits), the animation and frame - 1 with the posing mode's bit.
// - A wrestler slot with no wrestler (+0x02 == -1) stores only the animation -1 (no frame word, no mode bit).
// - No breakable-table bits; the objects are recorded by a callee; the wrap sets no frame bit 0x80000.
// - The replay words are bytes / s16 at 0x80166CC0 (No Mercy s32 at 0x801593F0).
// - The start test is match type 0x100, or 0x10400 with fewer than 3 legal, and the started replay sets the
//   frame bits to the slot bit | 1 (No Mercy keeps 0x80000).
// - The back step wraps without the 0x80000 test, and the 0x100 walk back always wraps.
// Steps:
// - Unless frame bit 0x04: each slot's pose at the index, then the objects (replay_record_objects), then the
//   index + 1, 0 at 600.
// - Unless someone is running in (A_RUNIN_FLAGS & 0xF): unless frame bit 0x100 or the replay option is off, in a
//   match of type 0x100 (or 0x10400 with fewer than 3 legal wrestlers) the first legal wrestler with a legal
//   opponent whose animation frame is its +0x442 byte + 15 while its slot bit (0x8014EE38) is in the frame bits
//   starts a replay of itself: from 15 frames before the current index up to it, played twice.
// - Unless someone is running in, with frame bit 0x01: frame bits 0xFA (0x01 cleared), the start moved back and
//   wrapped into 0..599; with 0x100 back further to where the animation began (a recorded frame under 2); the
//   start copied to 0x80166CCA, the camera word 0x80166CCE = 0x8014EE48[slot] | 0xDE.
void replay_record() {
    if (!(mem_u32(A_FRAME_BITS) & frame_bits::RecordStopped)) {  // frame bits (No Mercy's g_frame_bits): recording stopped
        for (s16 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            // The frame record: 0x80158BC0 + 7200 x slot + 12 x the index (0x80166CC2, s16).
            u32 frame_rec = A_REPLAY_WRESTLERS + 7200u * (u32)(s32)i + 12u * (u32)(s32)mem_s16(A_REPLAY_POS);
            if (w->roster_id == -1) {  // +0x02: no wrestler in this slot (No Mercy's roster_id)
                mem_w16(frame_rec + 8, (u16)-1);
                continue;
            }
            mem_w16(frame_rec + 8, (u16)w->anim_id);
            s32 frame = (s32)(u16)w->anim_frame - 1;
            mem_w16(frame_rec + 10, (u16)(frame & (~(s32)(s16)frame >> 31) & replay_frame_flags::Frame));  // frame - 1, 0 when negative
            mem_w16(frame_rec + 0, (u16)(s32)((f64)w->pos.x * 10.0));
            mem_w16(frame_rec + 2, (u16)(s32)((f64)w->pos.z * 10.0));
            mem_w16(frame_rec + 4, (u16)(s32)((f64)w->pos.y * 10.0));
            mem_w16(frame_rec + 6, (u16)w->facing);  // the facing word's low half
            u16 mode_bit = 0;
            // Jump table 0x801534A8 (cases from the pseudocode; targets 0x8013CCE4 / 0x8013CCEC / 0x8013CCF0).
            switch (mem_u32(A_ANIM_MODE + 4u * (u32)(s32)i)) {  // the slot's posing mode (No Mercy's g_anim_mode)
            case 2:
            case 3:
                mode_bit = replay_frame_flags::AnimMode2;
                break;
            case 6:
                mode_bit = replay_frame_flags::AnimMode6;
                break;
            default:
                break;
            }
            mem_w16(frame_rec + 10, mem_u16(frame_rec + 10) | mode_bit);
        }
        replay_record_objects(A_REPLAY_OBJECTS + 48u * (u32)(s32)mem_s16(A_REPLAY_POS));  // the objects' frame record
        u16 next = (u16)(mem_u16(A_REPLAY_POS) + 1);
        mem_w16(A_REPLAY_POS, next);
        if (!((s16)next < 600))
            mem_w16(A_REPLAY_POS, 0);
    }

    if (mem_u16(A_RUNIN_FLAGS) & runin_flags::RunningIn)
        return;
    if (!(mem_u32(A_FRAME_BITS) & frame_bits::EndReplay) && !mem_u8(A_OPT_REPLAY_OFF)) {
        s32 legal = 0;
        for (s16 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->roster_id != -1 && (w->role_flags & role_flags::Legal))
                legal++;
        }
        if ((g_match_type & match_type::Singles) || ((g_match_type & (match_type::Elimination | match_type::TripleThreat)) && (s16)legal < 3)) {
            for (s16 i = 0; i < 4; i++) {
                Wrestler *w = &g_wrestlers[i];
                if (w->roster_id == -1 || !(w->role_flags & role_flags::Legal))
                    continue;
                // The original does not check the opponent slot.
                if ((u32)w->opponent >= 4)
                    WM_UNDECOMPILED("opponent slot out of range (the original does not check)");
                if (!(g_wrestlers[w->opponent].role_flags & role_flags::Legal))
                    continue;
                if (w->anim_frame != w->anim_player[26] + 15)  // +0x442: the move's replay frame
                    continue;
                u32 bit = mem_u32(A_SLOT_BITS + 4u * (u32)(s32)i);  // the slot's frame bit
                if (!(mem_u32(A_FRAME_BITS) & bit))
                    continue;
                // A replay of this move: from 15 frames back, played twice.
                mem_w32(A_FRAME_BITS, bit | frame_bits::ReplayRequest);
                mem_w8(A_REPLAY_SLOT, (u8)i);                         // the wrestler followed
                u8 opponent = (u8)w->opponent;
                u16 replay_pos = mem_u16(A_REPLAY_POS);
                mem_w16(A_REPLAY_LOOPS, 2);                            // times it plays
                mem_w16(A_REPLAY_BACK, (u16)-15);                     // frames back
                mem_w16(A_REPLAY_SLOWMO, 1);
                mem_w8(A_REPLAY_OPPONENT, opponent);
                mem_w16(A_REPLAY_START, replay_pos);                   // start
                mem_w16(A_REPLAY_END, replay_pos);
                break;
            }
        }
    }

    if (mem_u16(A_RUNIN_FLAGS) & runin_flags::RunningIn)
        return;
    u32 bits = mem_u32(A_FRAME_BITS);
    if (!(bits & frame_bits::ReplayRequest))
        return;
    bits = (bits & ~(u32)frame_bits::ReplayRequest) | (frame_bits::Replaying | frame_bits::ReplayFirstFrame | frame_bits::AllSlotsReload);
    mem_w32(A_FRAME_BITS, bits);
    u16 start = (u16)(mem_u16(A_REPLAY_START) + mem_u16(A_REPLAY_BACK));
    mem_w16(A_REPLAY_START, start);
    if (!((s16)start < 600))
        mem_w16(A_REPLAY_START, (u16)(start - 600));
    if (mem_s16(A_REPLAY_START) < 0)
        mem_w16(A_REPLAY_START, (u16)(mem_s16(A_REPLAY_START) + 600));
    if (bits & frame_bits::EndReplay) {
        // Back to where the move's animation started (a recorded frame number under 2), wrapping.
        u32 frames = 0x80158BCA + (u32)(7200 * (s32)mem_s8(A_REPLAY_SLOT));  // the followed slot's frame words
        u16 frame_word = mem_u16(frames + 12u * (u32)(s32)mem_s16(A_REPLAY_START));
        while (!((frame_word & replay_frame_flags::Frame) < 2)) {
            u16 prev_start = mem_u16(A_REPLAY_START);
            mem_w16(A_REPLAY_START, (u16)(prev_start - 1));
            if ((s16)(prev_start - 1) < 0)
                mem_w16(A_REPLAY_START, (u16)(prev_start + 599));
            frame_word = mem_u16(frames + 12u * (u32)(s32)mem_s16(A_REPLAY_START));
        }
    }
    u16 first_frame = mem_u16(A_REPLAY_START);
    s8 slot = mem_s8(A_REPLAY_SLOT);
    mem_w16(A_REPLAY_SLOWMO_TICK, 0);
    mem_w16(A_REPLAY_CAMERA, 222);
    mem_w16(A_REPLAY_FRAME, first_frame);
    mem_w16(A_REPLAY_CAMERA, (u16)(mem_u16(0x8014EE48 + 2u * (u32)(s32)slot) | 0xDE));  // the camera word
}

// N64 0x8014BABC: the replay recorder's objects frame: four 12-byte entries at `rec`, one per object record
// (0x80166D90): the holder (+2) and kind (+1) bytes, the position x / y / z x 10 as s16, and the four angle
// words / 16 as bytes.
void replay_record_objects(u32 rec) {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        u32 out = rec + 12u * (u32)(s32)i;
        mem_w8(out + 0, mem_u8(obj + 2));
        mem_w8(out + 1, mem_u8(obj + 1));
        mem_w16(out + 2, (u16)(s32)((f64)mem_f32(obj + 0x04) * 10.0));  // trunc.w.d
        mem_w16(out + 4, (u16)(s32)((f64)mem_f32(obj + 0x08) * 10.0));
        mem_w16(out + 6, (u16)(s32)((f64)mem_f32(obj + 0x0C) * 10.0));
        mem_w8(out + 8, (u8)(s32)((f64)mem_s32(obj + 0x10) * 0.0625));  // cvt.d.w: the words are integers
        mem_w8(out + 9, (u8)(s32)((f64)mem_s32(obj + 0x14) * 0.0625));
        mem_w8(out + 10, (u8)(s32)((f64)mem_s32(obj + 0x18) * 0.0625));
        mem_w8(out + 11, (u8)(s32)((f64)mem_s32(obj + 0x1C) * 0.0625));
    }
}
}  // namespace wm2000
