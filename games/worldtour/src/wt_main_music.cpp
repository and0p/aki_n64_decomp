// wt_main_music.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_music.cpp; checked against
// the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x80003E60: returns the current music volume, the signed byte 0x8002D2D4 (written by music_volume_set when its
// argument is not negative). The pause menu saves it and plays at half of it.
// Revenge: music_master_volume_get (0x80003464). A plain byte here; Revenge's is the high byte of a halfword.
s32 music_volume_get() {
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

// N64 0x8000E218: per-frame music change to track `track` (0-19, 0 = silence), fading the current one out over
// `fade` steps (at least 2).
// - Nothing for a track >= 20 or the track already playing (s16 0x80032B74).
// - On a new request (track != the pending one, s16 0x80032B78): the start volume (f32 0x8004B8B0) and current
//   volume (f32 0x8004B8B4) become music_volume_get(), the step (f32 0x8004B8B8) (volume - 20) / fade, at
//   least 1.0 (compared in f64); the track becomes the pending one.
// - While the sequence player is playing (music_seq_state nonzero): steps the volume down, sets it
//   (music_volume_set), and below 27.0 stops the sequence (music_stop).
// - Once stopped: sets the start volume, records the track as playing and starts sequence track - 1
//   (music_song_start) unless the track is 0.
// Revenge: music_update (0x8000E55C). Medium confidence.
void music_update(s16 track, s16 fade) {
    if (!(track < 20))
        return;
    if (fade < 2)
        fade = 2;
    if (track == mem_s16(0x80032B74))  // s16: track playing
        return;
    if (track != mem_s16(0x80032B78)) {  // s16: track pending
        f32 vol = (f32)music_volume_get();
        mem_wf32(0x8004B8B0, vol);  // f32: fade start volume
        mem_wf32(0x8004B8B4, vol);  // f32: fade current volume
        f32 step = (vol - 20.0f) / (f32)(s32)fade;
        mem_wf32(0x8004B8B8, step);  // f32: fade step
        if ((f64)step < 1.0) {
            step = 1.0f;
            mem_wf32(0x8004B8B8, step);
        }
        mem_w16(0x80032B78, (u16)track);
    }
    if (music_seq_state() != 0) {
        f32 cur = mem_f32(0x8004B8B4) - mem_f32(0x8004B8B8);
        mem_wf32(0x8004B8B4, cur);
        music_volume_set((s8)(s32)cur);  // trunc.w.s, low byte sign-extended
        if (mem_f32(0x8004B8B4) < 27.0f)
            music_stop();
        return;
    }
    music_volume_set((s8)(s32)mem_f32(0x8004B8B0));  // trunc.w.s, low byte sign-extended
    mem_w16(0x80032B74, (u16)track);
    if (track != 0)
        music_song_start(track - 1);
}

// N64 0x8000E3BC: zeroes the 20 bytes 0x80057658-0x8005766B (the four pads' 4-byte rumble patterns, which
// rumble_patterns_stop / _update use, then the four per-slot player-control bytes sfx_play_slot tests),
// in the original's order: each record's four bytes, then that index's byte at 0x80057668.
// Revenge: rumble_patterns_clear (0x8000E644).
void rumble_patterns_clear() {
    for (u32 k = 0; k < 4; k++) {
        mem_w8(0x80057658u + 4 * k + 0, 0);  // u8[4][4]
        mem_w8(0x80057658u + 4 * k + 1, 0);
        mem_w8(0x80057658u + 4 * k + 2, 0);
        mem_w8(0x80057658u + 4 * k + 3, 0);
        mem_w8(0x80057668u + k, 0);          // u8[4]
    }
}

// N64 0x8000E5A4: starts a rumble pattern on a controller: record pad (4 bytes at 0x80057658 + 4 * pad, which
// rumble_patterns_update runs) = pulse count (& 0x7F), on time, off time, timer 0.
// Revenge: rumble_pattern_set (0x8000E8A0).
void rumble_pattern_set(s8 pad, s8 count, s8 on_time, s8 off_time) {
    // The original does not check pad; a CPU slot would give -1 (sfx_play_slot only calls it for player slots).
    const u32 rec = 0x80057658u + 4u * (u32)(s32)pad;  // rumble pattern records, one per pad
    mem_w8(rec + 0, (u8)(count & 0x7F));
    mem_w8(rec + 1, (u8)on_time);
    mem_w8(rec + 2, (u8)off_time);
    mem_w8(rec + 3, 0);
}
}  // namespace wt
