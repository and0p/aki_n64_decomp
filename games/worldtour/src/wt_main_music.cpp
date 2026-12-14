// wt_main_music.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_music.cpp; checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x80003E60: returns the current music volume, the signed byte 0x8002D2D4 (written by music_volume_set when its
// argument is not negative). The pause menu saves it and plays at half of it.
// No Mercy: music_option_volume (0x800181F4). World Tour reads the stored volume byte (s8) directly; No Mercy looks
// it up from the option table MUSIC_OPT_VOLS[MUSIC_OPT].
s32 music_option_volume() {
    return mem_s8(0x8002D2D4);
}

// N64 0x8000E430: clears each pad's rumble pattern (4 bytes at 0x80057658 + 4 x pad) and stops its motor
// (rumble_stop); called at match end.
// No Mercy: rumble_patterns_stop (0x800182C0). No difference found.
void rumble_patterns_stop() {
    for (s32 i = 0; i < 4; i++) {
        u32 r = 0x80057658u + 4u * (u32)i;  // u8[4][4]: the pads' rumble patterns (No Mercy's RUMBLE_PAT)
        mem_w8(r + 0, 0);
        mem_w8(r + 1, 0);
        mem_w8(r + 2, 0);
        mem_w8(r + 3, 0);
        rumble_stop((s16)i);
    }
}

// N64 0x8000E498: per frame. Paused (non-zero): on the first paused frame resets every pak (rumble_reset(1)).
// Otherwise runs each pad's pattern (0x80057658 + 4 x pad: +0 count | 0x80 on, +1 on frames, +2 off frames,
// +3 timer): with a count left and the timer run out, an on phase ends (flag cleared, timer = off frames,
// rumble_stop, count - 1) or an off phase ends (flag set, timer = on frames, rumble_start); a running timer counts
// down. Keeps the argument at 0x8004B8BC.
// No Mercy: rumble_patterns_update (0x80018338). Here: no crowd_loop_update after the patterns.
void rumble_patterns_update(s16 paused) {
    if (paused != 0) {
        if (mem_s16(0x8004B8BCu) != paused)  // s16: last frame's paused flag (No Mercy's RUMBLE_PAUSED)
            rumble_reset(1);
    } else {
        for (s32 i = 0; i < 4; i++) {
            u32 r = 0x80057658u + 4u * (u32)i;
            u8 b = mem_u8(r);
            if ((b & 0x7F) == 0)
                continue;
            s8 timer = mem_s8(r + 3);
            if (timer > 0) {
                mem_w8(r + 3, (u8)(timer - 1));
                continue;
            }
            if (b & 0x80) {
                mem_w8(r, (u8)(b & 0x7F));
                mem_w8(r + 3, (u8)mem_s8(r + 2));
                rumble_stop((s16)i);
                mem_w8(r, (u8)(mem_u8(r) - 1));
            } else {
                mem_w8(r, (u8)(b | 0x80));
                mem_w8(r + 3, (u8)mem_s8(r + 1));
                rumble_start((s16)i);
            }
        }
    }
    mem_w16(0x8004B8BCu, (u16)paused);
}

}  // namespace wt
