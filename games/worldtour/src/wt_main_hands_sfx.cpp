// wt_main_hands_sfx.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_hands_sfx.cpp; checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x8000D978: plays sound id on the next of three rotating sound-player voices at volume 100. Ids below 191
// are played as they are; 1025-1044 are remapped through the s16 table read at 0x8002D204 + 2 id; any other id, or
// a negative result, plays nothing.
// - The voice record is 0x80057460 + 4 + 12 * current voice (the current voice index is the word at 0x80057460).
// - voice_sound_release frees the voice's sound, voice_sound_alloc allocates sound n on it, sound_voice_setup sets it up with
//   the byte at 0x8002D7B0 + n and volume 100; voice byte +10 goes up by 2; voice_play starts it.
// - The index moves on ((index + 1) % 3) and voice_stop stops the voice it now points at (the oldest).
// No Mercy: sfx_play (0x800173C0). Not the same code: No Mercy maps 1025-1068 and plays samples 0-180 through
// libmus (sfx_start_ex, pan / volume 128) and returns a handle; World Tour plays 0-190 and remapped 1025-1044 on
// its own three libaudio voices and returns nothing.
void sfx_play(s16 id) {
    s32 n = -1;
    if (id < 191)
        n = id;
    else if (id >= 1025 && id < 1045)
        n = mem_s16(0x8002D204u + 2u * (u32)(s32)id);  // sound remap table (indexed by the raw id)
    if (n < 0)
        return;
    const u32 voices = 0x80057460;  // word: current voice; then 3 voice records of 12 bytes from +4
    voice_sound_release(voices + 12 * mem_u32(voices) + 4);
    voice_sound_alloc(voices + 12 * mem_u32(voices) + 4, n);
    sound_voice_setup(voices + 12 * mem_u32(voices) + 4, (s16)n, mem_u8(0x8002D7B0u + (u32)n), 100);
    const u32 rec = voices + 12 * mem_u32(voices);
    mem_w8(rec + 14, (u8)(mem_u8(rec + 14) + 2));  // voice record +10
    voice_play(voices + 12 * mem_u32(voices) + 4);
    const s32 next = (s32)mem_u32(voices) + 1;
    mem_w32(voices, (u32)next);  // stored, then overwritten with the remainder
    mem_w32(voices, (u32)(next % 3));
    voice_stop(voices + 12 * (u32)(next % 3) + 4);
}

}  // namespace wt
