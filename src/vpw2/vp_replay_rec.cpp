// vp_replay_rec.cpp: see README.md. Ported by difference from src/nomercy/nm_replay_rec.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80141E40: the instant-replay recorder, every frame. Unless frame bits 0x04: each slot's pose
// goes into the 600-frame wrestler record (0x8015DD50, 7200 bytes a slot, 12 a frame: pos x / z / y
// x10, the facing word, the animation and its frame - 1 with the slot's mode bit), the objects'
// through func_80150C28 (0x80164DD0, 48 bytes a frame), and the frame index (+8 of the replay block
// 0x8016BE50) wraps at 600. Then, unless a run-in is armed (0x80175848 & 0xF), a replay is under way
// (frame bits 0x100) or the option byte 0x800A4054 is set, in match type 0x100 (or 0x10400 with fewer
// than 3 in play) a wrestler in play whose opponent is in play and whose animation frame is its anim
// player's replay frame (+0x1A) + 15 while its slot bit is in the frame bits starts a replay (frame
// bits = slot bit | 1, speed 2, back -15). A started replay (bit 0x01) sets frame bits 0xFA, moves
// the start back 15 frames (wrapping) and, with 0x100, back to where the animation began; camera
// word = 0x801543CC[slot] | 0xDE.
// No Mercy: replay_record (0x8013092C). The records are fixed arrays (No Mercy reads pointers at
// 0x801593E8 / 0x801593EC); an empty slot writes only the animation -1 (No Mercy also clears +10);
// position stored x, z, y (No Mercy x, y, z); the facing word stored whole (No Mercy facing / 4 &
// 0x3FF with flags8e bits); no slot-0 breakable-table bits; the objects are recorded by a callee
// (four of them); the wrap at 600 does not set frame bits 0x80000; the in-play bit is flags_e9 0x08
// (No Mercy 0x10); the match types are 0x100 / 0x10400 (No Mercy 0x1000 / 0xC000); a start sets
// frame bits to slot bit | 1 only (No Mercy keeps 0x80000); a started replay clears only bit 0x01
// (No Mercy also 0x100000); a negative start always wraps (No Mercy: to 0 unless 0x80000), and so
// does the rewind loop.
void replay_record() {
    const u32 FB = 0x80174EF4;   // the frame bits (No Mercy's g_frame_bits)
    const u32 R = 0x8016BE50;    // the replay block (No Mercy's 0x801593F0: A_REPLAY_SLOT ...)
    // R + 0x00 slot, +0x04 opponent, +0x08 the frame being recorded, +0x0C speed, +0x10 back,
    // +0x14 start, +0x18 from, +0x1C mark, +0x20 camera, +0x24 on, +0x28 time (No Mercy's order).
    if (!(mem_u32(FB) & 4)) {
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            u32 rec = 0x8015DD50 + 7200u * (u32)i + 12u * (u32)mem_s32(R + 0x08);
            if (wf<s16>(w, 0x18) == -1) {  // an empty slot (No Mercy's roster_id)
                mem_w16(rec + 8, (u16)-1);
                continue;
            }
            mem_w16(rec + 8, (u16)w->anim_id);
            s32 f = w->anim_frame - 1;
            mem_w16(rec + 10, (u16)((f & ((s32)~f >> 31)) & 0x3FF));  // max(frame - 1, 0)
            mem_w16(rec + 0, (u16)(s32)((f64)w->pos.x * 10.0));
            mem_w16(rec + 2, (u16)(s32)((f64)w->pos.z * 10.0));
            mem_w16(rec + 4, (u16)(s32)((f64)w->pos.y * 10.0));
            mem_w16(rec + 6, (u16)w->facing);  // the low 16 bits of the facing word
            // The slot's posing mode word (0x8015DD38[i], No Mercy's g_anim_mode); the cases are
            // Hex-Rays' reading of the jump table at 0x80157AA0 (the asm file does not list it).
            u16 mode_bit = 0;
            switch (mem_u32(0x8015DD38 + 4u * (u32)i)) {
            case 2: case 3: mode_bit = 0x8000; break;
            case 6: mode_bit = 0x4000; break;
            default: break;
            }
            mem_w16(rec + 10, (u16)(mem_u16(rec + 10) | mode_bit));
        }
        func_80150C28(0x80164DD0 + 48u * (u32)mem_s32(R + 0x08));  // the four objects' record
        s32 next = mem_s32(R + 0x08) + 1;
        mem_w32(R + 0x08, (u32)next);
        if (!(next < 600))
            mem_w32(R + 0x08, 0);
    }

    if (mem_u16(0x80175848) & 0xF)  // a run-in is armed (No Mercy's A_RUNIN_FLAGS)
        return;
    if (!(mem_u32(FB) & 0x100) && !mem_u8(0x800A4054)) {  // option byte (No Mercy's 0x800A946A)
        s32 count = 0;
        for (s32 i = 0; i < 4; i++)
            if (wf<s16>(&g_wrestlers[i], 0x18) != -1)
                count += (g_wrestlers[i].flags_e9 & 8) != 0;
        u32 type = g_match_type;
        if ((type & 0x100) || ((type & 0x10400) != 0 && count < 3)) {
            for (s32 i = 0; i < 4; i++) {
                Wrestler *w = &g_wrestlers[i];
                if (wf<s16>(w, 0x18) == -1 || !(w->flags_e9 & 8))
                    continue;
                s32 opp = w->opponent;
                if ((u32)opp >= 4)
                    VP_UNPORTED("opponent outside 0..3");  // the original does not check
                if (!(g_wrestlers[opp].flags_e9 & 8))
                    continue;
                if (w->anim_frame != (s32)w->anim_player[0x1A] + 15)  // the move's replay frame
                    continue;
                u32 bits = mem_u32(0x801543BC + 4u * (u32)i);  // the slot's bit
                if (!(mem_u32(FB) & bits))
                    continue;
                // A replay of this move: from 15 frames back, at half speed.
                mem_w32(R + 0x00, (u32)i);
                s32 o = w->opponent;
                u32 pos = mem_u32(R + 0x08);
                mem_w32(FB, bits | 1);
                mem_w32(R + 0x0C, 2);
                mem_w32(R + 0x10, (u32)-15);
                mem_w32(R + 0x24, 1);
                mem_w32(R + 0x04, (u32)o);
                mem_w32(R + 0x14, pos);
                mem_w32(R + 0x1C, pos);
                break;
            }
        }
    }
    if (mem_u16(0x80175848) & 0xF)
        return;
    u32 fb = mem_u32(FB);
    if (!(fb & 1))
        return;
    fb = (fb & ~1u) | 0xFA;
    mem_w32(FB, fb);
    s32 start = mem_s32(R + 0x14) + mem_s32(R + 0x10);
    mem_w32(R + 0x14, (u32)start);
    if (!(start < 600))
        mem_w32(R + 0x14, (u32)(start - 600));
    if (mem_s32(R + 0x14) < 0)
        mem_w32(R + 0x14, (u32)(mem_s32(R + 0x14) + 600));
    if (fb & 0x100) {
        // Back to where the move's animation started (a recorded frame number under 2).
        u32 buf = 0x8015DD50 + 7200u * (u32)mem_s32(R + 0x00);
        if (!((mem_u16(buf + 12u * (u32)mem_s32(R + 0x14) + 10) & 0x3FF) < 2)) {
            do {
                s32 s = mem_s32(R + 0x14);
                mem_w32(R + 0x14, (u32)(s - 1));
                if (s - 1 < 0)
                    mem_w32(R + 0x14, (u32)(s + 599));
            } while (!((mem_u16(buf + 12u * (u32)mem_s32(R + 0x14) + 10) & 0x3FF) < 2));
        }
    }
    u32 from = mem_u32(R + 0x14);
    s32 slot = mem_s32(R + 0x00);
    mem_w32(R + 0x28, 0);
    mem_w32(R + 0x20, 222);
    mem_w32(R + 0x18, from);
    mem_w32(R + 0x20, (u32)((s32)mem_s16(0x801543CC + 2u * (u32)slot) | 0xDE));  // camera by slot (No Mercy 0x8014DB70)
}

}  // namespace vpw2
