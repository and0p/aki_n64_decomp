// vp_main_music.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_music.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x80003C20: the music master volume music_master_volume_set last set: the signed high byte of the halfword 0x80056FD4
// (music_master_volume_set stores vol << 8, ORed with 0xFF when non-zero).
// No Mercy: music_master_volume_get (0x8000399C), the same for its halfword 0x80062C04. (No Mercy's
// music_option_volume, 0x800181F4, is another function; music_update has that lookup inline here.)
s16 music_master_volume_get() {
    return (s16)(s8)(u8)(mem_u16(0x80056FD4) >> 8);  // s16: music master volume << 8 (| 0xFF), music_master_volume_set's
}

// N64 0x800171DC: clears the four pads' rumble patterns (0x8007FA58, 4 bytes a pad), and per wrestler slot the
// player-controlled bytes 0x8009B0CC and A_SLOT_LOW_HEALTH.
// No Mercy: rumble_patterns_clear (0x80018258). No difference found.
void rumble_patterns_clear() {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(0x8007FA58 + i * 4 + 0, 0);  // rumble pattern (No Mercy RUMBLE_PAT)
        mem_w8(0x8007FA58 + i * 4 + 1, 0);
        mem_w8(0x8007FA58 + i * 4 + 2, 0);
        mem_w8(0x8007FA58 + i * 4 + 3, 0);
        mem_w8(0x8009B0CC + i, 0);  // No Mercy's g_human_flags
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

// N64 0x800164FC: the music player, called with the wanted track (0-31; level's low byte 0 means silence = track
// 0) and the fade-out frames (at least 2). A simpler form of No Mercy's music_update (0x80017C64): no voice sets or
// cross-fades. The callers re-send the wanted track every frame, so the fade wait below resumes on later calls.
// - The fade counter (s16 0x80040892) counts down to -1 first.
// - Tracks 32+ return at once (without the timer step below).
// - The track already playing (s16 0x80040890) does nothing more.
// - Music still playing: track = -1, fade counter = 15, music_stop(fade). This repeats on every call until the old
//   music has ended, so the counter times a wait after the fade-out, not the fade-out itself.
// - Else track = the wanted one; by its bank entry (s16 0x800403B0[track]): negative nothing; below 844 started as a
//   music effect (music_effect_start_ex(entry, volume 0x800403F8[track], 128, 0, -1)); 844+ a file: while the fade
//   counter runs, track = 0 (retried next call); else the file is read to the stream buffer 0x80070820 (kept in
//   0x80079EA0), started as a song and its volume set (0x800403F8[track], -1 = the music volume option's).
// - Last, the s32 0x8004087C (the crowd sample-45 wait, crowd_sfx_play) counts down to -1.
void music_update(s32 track, s32 fade, s32 level) {
    s16 fading = mem_s16(0x80040892);  // s16: calls left of the wait after the old music (No Mercy MUSIC_FADE)
    if (fading >= 0)
        mem_w16(0x80040892, (u16)(fading - 1));
    if ((u16)track >= 32)
        return;
    u32 trk = (u32)track & (u32)-(s32)(((u32)level << 24) != 0);  // s2: track, or 0 when level's low byte is 0
    s32 fade_v = fade;                                             // s1
    if ((s16)fade < 2)
        fade_v = 2;
    s32 tr = (s16)trk;  // s0
    if (tr != mem_s16(0x80040890)) {  // s16: the track playing (No Mercy MUSIC_TRACK)
        if ((s16)music_is_playing() != 0) {
            mem_w16(0x80040890, 0xFFFF);
            mem_w16(0x80040892, 15);
            music_stop((s16)fade_v);
        } else {
            u32 entry_addr = 0x800403B0 + 2u * (u32)tr;  // s16[32]: per track, a music effect (< 844) or a file id
            s32 entry = mem_s16(entry_addr);
            mem_w16(0x80040890, (u16)trk);
            if (entry >= 0) {
                if (entry < 844) {
                    // s16[32] 0x800403F8: per track volume
                    music_effect_start_ex(entry, mem_s16(0x800403F8 + 2u * (u32)tr), 128, 0, -1);
                } else if (mem_s16(0x80040892) >= 0) {
                    mem_w16(0x80040890, 0);  // fade still running: retried on a later call
                } else {
                    const u32 stream = (0x8007082Fu >> 4) << 4;  // 0x80070820: the music file buffer, 16-aligned
                    mem_w32(0x80079EA0, stream);                  // u32: the stream buffer (No Mercy MUSIC_STREAM)
                    u32 info[4];                                  // sp+40
                    file_read(info, mem_u16(entry_addr), stream);
                    music_song_start(mem_u32(0x80079EA0));
                    s32 vol = mem_s16(0x800403F8 + 2u * (u32)tr);
                    u16 v;
                    if (vol != -1)
                        v = mem_u16(0x800403F8 + 2u * (u32)tr);
                    else
                        // u16[4] 0x800403F0: volume per music volume option; u8 0x800A4058: the option
                        v = mem_u16(0x800403F0 + 2u * (u32)mem_u8(0x800A4058));
                    music_volume_set((s16)v);
                }
            }
        }
    }
    s32 timer = mem_s32(0x8004087C);  // s32: crowd sample-45 wait (No Mercy MUSIC_TIMER / A_CROWD70_WAIT)
    if (timer >= 0)
        mem_w32(0x8004087C, (u32)(timer - 1));
}

// N64 0x8001743C: sets a pad's rumble pattern (4 bytes at 0x8007FA58 + 4 x pad): count (low 7 bits) pulses of `on`
// frames with `off` frames between, timer 0. With A_SLOT_LOW_HEALTH[pad] set (a per-slot table read by pad number, so
// the right wrestler only when his slot and pad numbers match), a count under 2 gets 2 more pulses, else one more
// pulse and one more frame on and off. Like No Mercy's rumble_pattern_set (0x80018480), but there is no check for a
// negative pad here.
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
    u32 r = 0x8007FA58 + (u32)(p * 4);  // u8[4][4]: rumble patterns (No Mercy RUMBLE_PAT)
    mem_w8(r + 0, (u8)n);
    mem_w8(r + 1, (u8)o);
    mem_w8(r + 2, (u8)f);
    mem_w8(r + 3, 0);
}
}  // namespace vpw2
