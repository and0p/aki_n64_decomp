// vp_main_music.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_music.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x80003C20: the music master volume music_master_volume_set last set: the signed high byte of the halfword 0x80056FD4
// (music_master_volume_set stores vol << 8, ORed with 0xFF when non-zero). The name is a misnomer: it is not a track id.
// No Mercy: music_option_volume (0x800181F4). Different code: No Mercy reads its option-volume table by the
// option byte; this reads back the volume halfword (lhu, then sll 16 / sra 24).
s16 music_master_volume_get() {
    return (s16)(s8)(u8)(mem_u16(0x80056FD4) >> 8);  // s16: music master volume << 8 (| 0xFF), music_master_volume_set's
}

// N64 0x800171DC: clears the four pads' rumble patterns (0x8007FA58, 4 bytes a pad), the bytes 0x8009B0CC[pad] and
// A_SLOT_LOW_HEALTH. Despite the name these are Rumble Pak patterns, not voices.
// No Mercy: rumble_patterns_clear (0x80018258). No difference found.
void rumble_patterns_clear() {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(0x8007FA58 + i * 4 + 0, 0);  // rumble pattern (No Mercy RUMBLE_PAT)
        mem_w8(0x8007FA58 + i * 4 + 1, 0);
        mem_w8(0x8007FA58 + i * 4 + 2, 0);
        mem_w8(0x8007FA58 + i * 4 + 3, 0);
        mem_w8(0x8009B0CC + i, 0);  // No Mercy's g_cpu_flags
        mem_w8(A_SLOT_LOW_HEALTH + i, 0);
    }
}

// N64 0x80017244: clears each pad's rumble pattern and stops its motor (rumble_stop).
// No Mercy: rumble_patterns_stop (0x800182C0). No difference found.
void rumble_patterns_stop() {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(0x8007FA58 + i * 4 + 0, 0);
        mem_w8(0x8007FA58 + i * 4 + 1, 0);
        mem_w8(0x8007FA58 + i * 4 + 2, 0);
        mem_w8(0x8007FA58 + i * 4 + 3, 0);
        rumble_stop((s16)i);
    }
}

// N64 0x800172BC: per frame. Paused (non-zero): on the first paused frame resets every pak (rumble_reset(1)).
// No Mercy: rumble_patterns_update (0x80018338). The crowd ambience after the patterns is an inline loop start
// (unless 0x80040878 is set: sfx_start(51) into it and the 227 handles 0x8007F6A0 cleared) instead of a call to
// crowd_loop_update (no volume follow-up).
// - Otherwise each pad's pattern (0x8007FA58 + 4 x pad: +0 count | 0x80 on, +1 on frames, +2 off frames, +3 timer):
//   with a count left and the timer run out, an on phase ends (flag cleared, timer = off frames, rumble_stop,
//   count - 1) or an off phase ends (flag set, timer = on frames, rumble_start); a running timer counts down.
// - Then the crowd loop start.
// - Keeps the argument in s16 0x80079EA4.
void rumble_patterns_update(s32 paused) {
    s16 p = (s16)paused;
    if (p != 0) {
        if (mem_s16(0x80079EA4) != p)  // last paused flag (No Mercy RUMBLE_PAUSED)
            rumble_reset(1);
    } else {
        for (u32 i = 0; i < 4; i++) {
            u32 r = 0x8007FA58 + i * 4;
            u8 b = mem_u8(r);
            u8 count = b & 0x7F;
            if (count == 0)
                continue;
            s8 timer = mem_s8(r + 3);
            if (timer > 0) {
                mem_w8(r + 3, (u8)(timer - 1));
                continue;
            }
            if (b & 0x80) {
                mem_w8(r, count);
                mem_w8(r + 3, mem_u8(r + 2));
                rumble_stop((s16)i);
                mem_w8(r, (u8)(mem_u8(r) - 1));
            } else {
                mem_w8(r, (u8)(b | 0x80));
                mem_w8(r + 3, mem_u8(r + 1));
                rumble_start((s16)i);
            }
        }
        if (mem_u32(0x80040878) == 0) {  // crowd loop handle (No Mercy A_CROWD_HANDLE)
            mem_w32(0x80040878, sfx_start(51));
            for (u32 i = 0; i < 227; i++)
                mem_w32(0x8007F6A0 + 4 * i, 0);  // sound handles (No Mercy A_SFX_HANDLES)
        }
    }
    mem_w16(0x80079EA4, (u16)paused);
}

}  // namespace vpw2
