// vp_replay_rec.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_replay_rec.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80141E40: the instant-replay recorder, every frame.
// - Unless frame bits 0x04: each slot's pose goes into the 600-frame wrestler record (0x8015DD50, 7200
//   bytes a slot, 12 a frame: pos x / z / y x10, the facing word, the animation and its frame - 1 with the
//   slot's mode bit), the objects' through replay_record_objects (0x80164DD0, 48 bytes a frame), and the
//   frame index (+8 of the replay block 0x8016BE50) wraps at 600.
// - Then, unless someone is running in (0x80175848 & 0xF), the end-of-match replay is set up (frame bits
//   0x100) or the replay option is off (A_OPT_REPLAY_OFF, 0x800A4054, set): in match type 0x100 (or 0x10400
//   with fewer than 3 in play) a wrestler in
//   play whose opponent is in play and whose animation frame is its anim player's replay frame (+0x1A) + 15
//   while its slot bit is in the frame bits starts a replay (frame bits = slot bit | 1, 2 playings, back -15).
// - A started replay (bit 0x01) sets frame bits 0xFA, moves the start by +0x10 of the block (back 15 frames for a
//   move replay, 120 to 270 for the end replay as match_end_start sets it; wrapping) and, with
//   0x100, back to where the animation began; camera word = 0x801543CC[slot] | 0xDE.
// No Mercy: replay_record (0x8013092C).
// - The records are fixed arrays (No Mercy reads pointers at 0x801593E8 / 0x801593EC).
// - An empty slot writes only the animation -1 (No Mercy also clears +10).
// - Position stored x, z, y (No Mercy x, y, z); the facing word stored whole (No Mercy facing / 4 & 0x3FF
//   with contact_flags bits).
// - No slot-0 breakable-table bits; the objects are recorded by a callee (four of them).
// - The wrap at 600 does not set frame bits 0x80000.
// - The in-play bit is role_flags 0x08 (No Mercy 0x10); the match types are 0x100 / 0x10400 (No Mercy
//   0x1000 / 0xC000).
// - A start sets frame bits to slot bit | 1 only (No Mercy keeps 0x80000).
// - A started replay clears only bit 0x01 (No Mercy also 0x100000).
// - A negative start always wraps (No Mercy: to 0 unless 0x80000), and so does the rewind loop.
void replay_record() {
    const u32 frame_word = A_FRAME_BITS;   // the frame bits (No Mercy's g_frame_bits)
    const u32 block = A_REPLAY_BLOCK;    // the replay block (No Mercy's 0x801593F0: A_REPLAY_SLOT ...)
    // block + 0x00 slot, +0x04 opponent, +0x08 the frame being recorded, +0x0C playings left, +0x10 back,
    // +0x14 start, +0x18 from, +0x1C mark, +0x20 camera, +0x24 ticks per recorded frame, +0x28 time (No Mercy's order).
    if (!(mem_u32(frame_word) & frame_bits::RecordStopped)) {
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            u32 rec = A_REPLAY_WRESTLER_FRAMES + 7200u * (u32)i + 12u * (u32)mem_s32(block + 0x08);
            if (w->roster_id == -1) {  // an empty slot (No Mercy's roster_id)
                mem_w16(rec + 8, (u16)-1);
                continue;
            }
            mem_w16(rec + 8, (u16)w->anim_id);
            s32 frame = w->anim_frame - 1;
            mem_w16(rec + 10, (u16)((frame & ((s32)~frame >> 31)) & 0x3FF));  // max(frame - 1, 0)
            mem_w16(rec + 0, (u16)(s32)((f64)w->pos.x * 10.0));
            mem_w16(rec + 2, (u16)(s32)((f64)w->pos.z * 10.0));
            mem_w16(rec + 4, (u16)(s32)((f64)w->pos.y * 10.0));
            mem_w16(rec + 6, (u16)w->facing);  // the low 16 bits of the facing word
            // The slot's posing mode word (0x8015DD38[i], No Mercy's g_anim_mode); the cases are
            // Hex-Rays' reading of the jump table at 0x80157AA0 (the asm file does not list it).
            u16 mode_bit = 0;
            switch (mem_u32(A_ANIM_MODE + 4u * (u32)i)) {
            case 2: case 3: mode_bit = 0x8000; break;
            case 6: mode_bit = 0x4000; break;
            default: break;
            }
            mem_w16(rec + 10, (u16)(mem_u16(rec + 10) | mode_bit));
        }
        replay_record_objects(A_REPLAY_OBJECT_FRAMES + 48u * (u32)mem_s32(block + 0x08));  // the four objects' record
        s32 next_frame = mem_s32(block + 0x08) + 1;
        mem_w32(block + 0x08, (u32)next_frame);
        if (!(next_frame < 600))
            mem_w32(block + 0x08, 0);
    }

    if (mem_u16(A_RUNIN_FLAGS) & runin_flags::RunningIn)  // a run-in is under way (No Mercy's A_RUNIN_FLAGS)
        return;
    if (!(mem_u32(frame_word) & frame_bits::EndReplay) && !mem_u8(A_OPT_REPLAY_OFF)) {  // option byte (No Mercy's 0x800A946A)
        s32 count = 0;
        for (s32 i = 0; i < 4; i++)
            if (g_wrestlers[i].roster_id != -1)
                count += (g_wrestlers[i].role_flags & role_flags::Legal) != 0;
        u32 type = g_match_type;
        if ((type & match_type::Singles) || ((type & (match_type::TripleThreat | match_type::Elimination)) != 0 && count < 3)) {
            for (s32 i = 0; i < 4; i++) {
                Wrestler *w = &g_wrestlers[i];
                if (w->roster_id == -1 || !(w->role_flags & role_flags::Legal))
                    continue;
                s32 opponent = w->opponent;
                if ((u32)opponent >= 4)
                    VP_UNDECOMPILED("opponent outside 0..3");  // the original does not check
                if (!(g_wrestlers[opponent].role_flags & role_flags::Legal))
                    continue;
                if (w->anim_frame != (s32)w->anim_player[0x1A] + 15)  // the move's replay frame
                    continue;
                u32 slot_bit = mem_u32(A_SLOT_BITS + 4u * (u32)i);  // the slot's bit
                if (!(mem_u32(frame_word) & slot_bit))
                    continue;
                // A replay of this move: from 15 frames back, played twice at normal speed.
                mem_w32(block + 0x00, (u32)i);
                s32 o = w->opponent;
                u32 frame_index = mem_u32(block + 0x08);
                mem_w32(frame_word, slot_bit | frame_bits::ReplayRequest);
                mem_w32(block + 0x0C, 2);
                mem_w32(block + 0x10, (u32)-15);
                mem_w32(block + 0x24, 1);
                mem_w32(block + 0x04, (u32)o);
                mem_w32(block + 0x14, frame_index);
                mem_w32(block + 0x1C, frame_index);
                break;
            }
        }
    }
    if (mem_u16(A_RUNIN_FLAGS) & runin_flags::RunningIn)
        return;
    u32 current_bits = mem_u32(frame_word);
    if (!(current_bits & frame_bits::ReplayRequest))
        return;
    current_bits = (current_bits & ~frame_bits::ReplayRequest) | (frame_bits::Replaying | frame_bits::ReplayFirstFrame | frame_bits::AllSlotsReload);
    mem_w32(frame_word, current_bits);
    s32 start = mem_s32(block + 0x14) + mem_s32(block + 0x10);
    mem_w32(block + 0x14, (u32)start);
    if (!(start < 600))
        mem_w32(block + 0x14, (u32)(start - 600));
    if (mem_s32(block + 0x14) < 0)
        mem_w32(block + 0x14, (u32)(mem_s32(block + 0x14) + 600));
    if (current_bits & frame_bits::EndReplay) {
        // Back to where the move's animation started (a recorded frame number under 2).
        u32 slot_frames = A_REPLAY_WRESTLER_FRAMES + 7200u * (u32)mem_s32(block + 0x00);
        if (!((mem_u16(slot_frames + 12u * (u32)mem_s32(block + 0x14) + 10) & 0x3FF) < 2)) {
            do {
                s32 prev_start = mem_s32(block + 0x14);
                mem_w32(block + 0x14, (u32)(prev_start - 1));
                if (prev_start - 1 < 0)
                    mem_w32(block + 0x14, (u32)(prev_start + 599));
            } while (!((mem_u16(slot_frames + 12u * (u32)mem_s32(block + 0x14) + 10) & 0x3FF) < 2));
        }
    }
    u32 from = mem_u32(block + 0x14);
    s32 slot = mem_s32(block + 0x00);
    mem_w32(block + 0x28, 0);
    mem_w32(block + 0x20, 222);
    mem_w32(block + 0x18, from);
    mem_w32(block + 0x20, (u32)((s32)mem_s16(0x801543CC + 2u * (u32)slot) | 0xDE));  // camera by slot (No Mercy 0x8014DB70)
}

// N64 0x80150C28: packs the four object records (0x8016BF10, 64 bytes each) into the 12-byte
// per-object entries of a replay frame at rec: +0 the holder (+0x08) and +1 +0x04 as bytes, +2 / +4
// / +6 the position (+0x14..+0x1C) x 10 as s16, +8..+11 the four angles (+0x20..+0x2C, s32) / 16 as
// bytes (truncated). The inverse of the replay playback in vp_frame.cpp.
void replay_record_objects(u32 rec) {
    for (s32 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 64u * (u32)i;
        u32 entry = rec + 12u * (u32)i;
        mem_w8(entry + 0, (u8)mem_u32(obj + 0x08));
        mem_w8(entry + 1, (u8)mem_u32(obj + 0x04));
        mem_w16(entry + 2, (u16)(s32)((f64)mem_f32(obj + 0x14) * 10.0));
        mem_w16(entry + 4, (u16)(s32)((f64)mem_f32(obj + 0x18) * 10.0));
        mem_w16(entry + 6, (u16)(s32)((f64)mem_f32(obj + 0x1C) * 10.0));
        mem_w8(entry + 8, (u8)(s32)((f64)mem_s32(obj + 0x20) * 0.0625));
        mem_w8(entry + 9, (u8)(s32)((f64)mem_s32(obj + 0x24) * 0.0625));
        mem_w8(entry + 10, (u8)(s32)((f64)mem_s32(obj + 0x28) * 0.0625));
        mem_w8(entry + 11, (u8)(s32)((f64)mem_s32(obj + 0x2C) * 0.0625));
    }
}
}  // namespace vpw2
