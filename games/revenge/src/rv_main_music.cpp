// rv_main_music.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_music.cpp; checked against
// the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x80003464: returns the signed high byte of the halfword at 0x800482D8 (lhu, then << 16 >> 24), i.e. the s8 at
// 0x800482D8 sign-extended. The pause menu saves it as the music volume to restore.
// No Mercy: music_master_volume_get (0x8000399C). No difference found.
s32 music_master_volume_get() {
    // 0x800482D8: the music volume byte (high byte of the halfword music_master_volume_set writes)
    return (s32)(s16)mem_u16(0x800482D8) >> 8;
}

// N64 0x8000E644: clears the four pads' Rumble Pak patterns (0x80075458, 4 bytes per pad), the per-slot
// 0x8006A2A0 bytes (No Mercy's g_human_flags) and the A_SLOT_LOW_HEALTH bytes; called at match start.
// No Mercy: rumble_patterns_clear (0x80018258). No difference found (the flags byte is in RDRAM here).
void rumble_patterns_clear() {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(0x80075458 + i * 4 + 0, 0);
        mem_w8(0x80075458 + i * 4 + 1, 0);
        mem_w8(0x80075458 + i * 4 + 2, 0);
        mem_w8(0x80075458 + i * 4 + 3, 0);
        mem_w8(0x8006A2A0 + i, 0);
        mem_w8(A_SLOT_LOW_HEALTH + i, 0);
    }
}

// N64 0x8000E6AC: clears each pad's rumble pattern (0x80075458) and stops its motor (rumble_stop); called at match
// end.
// No Mercy: rumble_patterns_stop (0x800182C0). No difference found.
void rumble_patterns_stop() {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(0x80075458 + i * 4 + 0, 0);
        mem_w8(0x80075458 + i * 4 + 1, 0);
        mem_w8(0x80075458 + i * 4 + 2, 0);
        mem_w8(0x80075458 + i * 4 + 3, 0);
        rumble_stop((s16)i);
    }
}

// N64 0x8000E724: per frame. Paused (non-zero): when the paused value changed (0x800507F0), resets every pak
// (rumble_reset(1)). Otherwise runs each pad's pattern (0x80075458: count | 0x80 while on, on frames, off frames,
// timer): with a count left and the timer run out, an on phase ends (flag cleared, timer = off frames, rumble_stop,
// count - 1) or an off phase ends (flag set, timer = on frames, rumble_start); a running timer counts down. Then,
// when effect 52 (the crowd loop, handle 0x80036738) is not started, starts it and clears the 151 sample handles
// (0x800566F0-0x80056948). Keeps the argument in 0x800507F0.
// No Mercy: rumble_patterns_update (0x80018338). The crowd part is this inline start of effect 52 (sfx_start)
// instead of a call to crowd_loop_update.
void rumble_patterns_update(s16 paused) {
    if (paused != 0) {
        if (mem_s16(0x800507F0) != paused)
            rumble_reset(1);
    } else {
        for (u32 i = 0; i < 4; i++) {
            u32 r = 0x80075458 + i * 4;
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
        if (mem_u32(0x80036738) == 0) {  // the crowd loop's handle
            mem_w32(0x80036738, sfx_start(52));
            u32 a = 0x80056948;  // the sample handles 0x800566F0[151], cleared from the top down
            for (s32 n = 150; n >= 0; n--, a -= 4)
                mem_w32(a, 0);
        }
    }
    mem_w16(0x800507F0, (u16)paused);
}

// N64 0x8000E8A0: sets a pad's rumble pattern (0x80075458 + 4 x pad): count (low 7 bits) pulses of `on` frames with
// `off` frames between, timer 0. With A_SLOT_LOW_HEALTH[pad] set, a count under 2 gets 2 more pulses, else one more
// pulse and one more frame on and off.
// No Mercy: rumble_pattern_set (0x80018480). No negative-pad check: a pad of -1 would write 0x80075454 and read
// A_SLOT_LOW_HEALTH - 1. sfx_play_slot skips a slot the CPU controls, so only a slot set up for the CPU
// (A_SLOT_PAD_IN 0) that a player has taken over since could pass it.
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
    u32 r = 0x80075458 + (u32)(p * 4);
    mem_w8(r + 0, (u8)n);
    mem_w8(r + 1, (u8)o);
    mem_w8(r + 2, (u8)f);
    mem_w8(r + 3, 0);
}

// N64 0x8000E55C: changes the music track. Tracks 22 and up are ignored; `enabled` false selects track 0. When the
// track differs from the current one (0x80036748): if the music library reports a song playing
// (music_songs_playing), the current song is stopped with speed max(fade, 2) and the current track set to 0; otherwise
// the current track is set and, when the track's file id (0x80030D0C[track]) is > 0, the song file is read to
// 0x800487F0 and started.
// No Mercy: music_update (0x80017C64).
void music_update(s32 track, s32 fade, s32 enabled) {
    if ((u32)(u16)track >= 22) return;
    s32 mask = ((u32)enabled << 24) != 0 ? -1 : 0;  // the enabled byte
    track &= mask;
    s32 speed = fade;
    if ((s32)(s16)fade < 2) speed = 2;
    s32 t = (s16)track;
    if (t == (s32)mem_s16(0x80036748)) return;  // s16: the current music track
    if ((s16)music_songs_playing() != 0) {
        mem_w16(0x80036748, 0);
        music_stop((s16)speed);
        return;
    }
    s16 file = mem_s16(0x80030D0Cu + 2u * (u32)t);  // s16[22]: each track's song file id
    mem_w16(0x80036748, (u16)track);
    if (file <= 0) return;
    u32 info[4];  // sp+16
    file_read(info, (u16)file, 0x800487F0u);  // 0x800487F0: the song file buffer
    music_song_start(0x800487F0u);
}
}  // namespace revenge
