// wm_main_music.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_music.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x80003C34: the music volume for the music-volume option: the signed high byte of the halfword at
// 0x800571F4 (lhu, then sll 16 / sra 24), sign-extended to s16.
// No Mercy: music_option_volume (0x800181F4). No table lookup here: No Mercy reads MUSIC_OPT_VOLS[MUSIC_OPT] (96,
// 128, 144, 0); this game returns the byte at 0x800571F4 (the high byte of the halfword) as a signed value.
s16 music_option_volume() {
    // ? 0x800571F4: what holds the volume byte (No Mercy's MUSIC_OPT is an index; here the value itself)
    return (s16)((s32)((u32)mem_u16(0x800571F4) << 16) >> 24);
}

// N64 0x800163DC: clears the four pads' rumble patterns (0x80073CC8, 4 bytes a pad), the per-slot flags 0x80090298
// and A_SLOT_LOW_HEALTH; called at match start.
// No Mercy: rumble_patterns_clear (0x80018258). No difference found.
void rumble_patterns_clear() {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(0x80073CC8 + i * 4 + 0, 0);  // rumble pattern (No Mercy RUMBLE_PAT)
        mem_w8(0x80073CC8 + i * 4 + 1, 0);
        mem_w8(0x80073CC8 + i * 4 + 2, 0);
        mem_w8(0x80073CC8 + i * 4 + 3, 0);
        mem_w8(0x80090298 + i, 0);  // per-slot flag (No Mercy g_cpu_flags)
        mem_w8(A_SLOT_LOW_HEALTH + i, 0);
    }
}

// N64 0x80016444: clears each pad's rumble pattern (0x80073CC8) and stops its motor (rumble_stop); called at match
// end.
// No Mercy: rumble_patterns_stop (0x800182C0). No difference found.
void rumble_patterns_stop() {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(0x80073CC8 + i * 4 + 0, 0);
        mem_w8(0x80073CC8 + i * 4 + 1, 0);
        mem_w8(0x80073CC8 + i * 4 + 2, 0);
        mem_w8(0x80073CC8 + i * 4 + 3, 0);
        rumble_stop((s16)i);
    }
}

// N64 0x800164BC: per frame. Paused (non-zero): when the stored value (0x8006E270) differs, resets every pak
// (rumble_reset(1)). Otherwise runs each pad's pattern (0x80073CC8: count | 0x80 on-flag, on frames, off frames,
// timer): with a count left and the timer run out, an on phase ends (flag cleared, timer = off frames, rumble_stop,
// count - 1) or an off phase ends (flag set, timer = on frames, rumble_start); a running timer counts down. Then,
// once (0x80041EC4 still 0), starts effect 51 (sfx_start), keeps its handle in 0x80041EC4 and clears the 150
// sample handles 0x80073A70. Keeps the argument in 0x8006E270.
// No Mercy: rumble_patterns_update (0x80018338). The crowd step is inline here (start effect 51 once, clear the
// handle table) where No Mercy calls crowd_loop_update.
void rumble_patterns_update(s32 paused) {
    s16 p = (s16)paused;
    if (p != 0) {
        if (mem_s16(0x8006E270) != p)  // last paused value (No Mercy RUMBLE_PAUSED)
            rumble_reset(1);
    } else {
        for (u32 i = 0; i < 4; i++) {
            u32 r = 0x80073CC8 + i * 4;  // rumble pattern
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
        if (mem_u32(0x80041EC4) == 0) {  // the effect-51 handle (crowd loop?)
            mem_w32(0x80041EC4, sfx_start(51));
            for (s32 k = 149; k >= 0; k--)
                mem_w32(0x80073A70 + 4u * (u32)k, 0);  // last handle per sample
        }
    }
    mem_w16(0x8006E270, (u16)paused);
}

// N64 0x80016638: sets a pad's rumble pattern (0x80073CC8 + 4 x pad): count (low 7 bits) pulses of `on` frames with
// `off` frames between, timer 0. With A_SLOT_LOW_HEALTH[pad] set, a count under 2 gets 2 more pulses, else one more
// pulse and one more frame on and off. Called from sfx_play_slot.
// No Mercy: rumble_pattern_set (0x80018480). No negative-pad check here: pad -1 writes 0x80073CC4..C7 and reads
// A_SLOT_LOW_HEALTH - 1.
void rumble_pattern_set(s32 pad, s32 count, s32 on, s32 off) {
    s32 p = (s8)pad;
    s32 c = count & 0x7F;
    s32 n = c;
    s32 o = on;
    s32 f = off;
    if (mem_u8(A_SLOT_LOW_HEALTH + (u32)p) != 0) {
        if (c < 2) {
            n = c + 2;
        } else {
            n = c + 1;
            o = on + 1;
            f = off + 1;
        }
    }
    u32 r = 0x80073CC8 + (u32)(p * 4);
    mem_w8(r + 0, (u8)n);
    mem_w8(r + 1, (u8)o);
    mem_w8(r + 2, (u8)f);
    mem_w8(r + 3, 0);
}

}  // namespace wm2000
