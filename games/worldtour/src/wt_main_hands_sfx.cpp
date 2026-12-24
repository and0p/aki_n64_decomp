// wt_main_hands_sfx.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_hands_sfx.cpp; checked
// against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x8000D978: plays sound id on the next of three rotating sound-player voices at pitch 100%. Ids below 191
// are played as they are; 1025-1044 are remapped through the s16 table read at 0x8002D204 + 2 id; any other id, or
// a negative result, plays nothing.
// - The voice record is 0x80057460 + 4 + 12 * current voice (the current voice index is the word at 0x80057460).
// - voice_sound_release frees the voice's sound, voice_sound_alloc allocates sound n on it, sound_voice_setup sets it
//   up with
//   volume % = the byte at 0x8002D7B0 + n and pitch 100%; voice byte +10 goes up by 2; voice_play starts it.
// - The index moves on ((index + 1) % 3) and voice_stop stops the voice it now points at (the oldest).
// No Mercy: sfx_play (0x800173C0). Not the same code: No Mercy maps 1025-1068 and plays samples 0-180 through
// libmus (sfx_start_ex, pan / volume 128) and returns a handle; World Tour plays 0-190 and remapped 1025-1044 on
// its own three libaudio voices and returns nothing.
// Revenge: sfx_play (0x8000DEE4). Medium confidence.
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

// N64 0x80004180: posts msg (sign-extended from s16) to the message queue at 0x80047798, blocking
// (osSendMesg(..., 1)); voice_sound_release hands a released sound id back through it.
void sound_release_send(s16 msg) {
    osSendMesg(0x80047798, (u32)(s32)msg, 1);  // read by the sound release thread (func_80004078)
}

// N64 0x800041B4: initialises a sound voice record (12 bytes, see voice_sound_release): no sound (+0 = -1), pitch 0.5
// (+4), pan 64 (+8), fx mix 0 (+9), volume = s16 0x8002D2D0 (+2). Priority (+10) is left alone.
void voice_init(u32 voice) {
    mem_w16(voice + 0, (u16)-1);
    mem_wf32(voice + 4, 0.5f);
    s16 vol = mem_s16(0x8002D2D0);
    mem_w8(voice + 8, 64);
    mem_w8(voice + 9, 0);
    mem_w16(voice + 2, (u16)vol);
}

// N64 0x800041E4: when sound is below the bank's sound count (word 0x80045130) and the voice has no sound (+0 ==
// -1), allocates it on the sound player 0x800450D8 (alSndpAllocate with the ALSound pointer at *0x8004512C + 16 +
// 4 x sound) and stores the id it gets (-1 when none is free) in +0.
void voice_sound_alloc(u32 voice, s32 sound) {
    if (!(sound < mem_s32(0x80045130)))  // the number of sounds
        return;
    if (mem_s16(voice + 0) != -1)
        return;
    u32 bank = mem_u32(0x8004512C);  // the sound bank / instrument: ALSound pointers from +16
    s16 id = func_80016880(0x800450D8, mem_u32(bank + 4u * (u32)sound + 16));
    mem_w16(voice + 0, (u16)id);
}

// N64 0x80004248: releases a sound voice's sound. A voice record (12 bytes, in RDRAM) holds: +0 s16 sound id
// (-1 = none), +2 s16 volume (bit 15 ignored), +4 f32 pitch, +8 u8 pan, +9 u8 fx mix, +10 u8 priority. With a
// sound, hands its id back (sound_release_send, which posts it to the message queue at 0x80047798) and marks the voice
// empty (+0 = -1).
void voice_sound_release(u32 voice) {
    s16 id = mem_s16(voice + 0);
    if (id != -1) {
        sound_release_send(id);
        mem_w16(voice + 0, (u16)-1);
    }
}

// N64 0x80004290: pushes a voice's settings into the sound player at 0x800450D8 (libaudio alSndp*): selects the
// voice's sound, then sets its priority (+10), fx mix (+9), pitch (+4, f32), pan (+8) and volume. The volume is
// (+2 & 0x7FFF) scaled by the master sound volume (s8 at 0x8002D2D8, set by sfx_master_volume_set) / 160. Nothing for
// an
// empty voice (+0 == -1).
void voice_params_apply(u32 voice) {
    const u32 sndp = 0x800450D8;  // the game's libaudio sound player (ALSndPlayer) in RDRAM
    s16 id = mem_s16(voice + 0);
    if (id == -1)
        return;
    func_800167A0(sndp, id);                                  // select the sound
    func_80016920(sndp, mem_s16(voice + 0), mem_u8(voice + 10)); // priority (re-reads +0)
    func_80016950(sndp, mem_u8(voice + 9));                   // fx mix
    func_800169B0(sndp, mem_f32(voice + 4));                  // pitch (passed by its bits in a1)
    func_80016A10(sndp, mem_u8(voice + 8));                   // pan
    u32 vol = (u32)(mem_s16(voice + 2) & 0x7FFF);
    s32 master = (s32)mem_s8(0x8002D2D8);  // s8: master sound volume
    // multu, low word; then signed div by the constant 160 (no divide checks in the asm)
    s32 scaled = (s32)(vol * (u32)master);
    func_80016A70(sndp, (s16)(scaled / 160));
}

// N64 0x80004348: applies a voice's settings (voice_params_apply) and, if it has a sound, starts it playing
// (func_80016AD0 on the sound player at 0x800450D8: alSndpPlay).
void voice_play(u32 voice) {
    voice_params_apply(voice);
    if (mem_s16(voice + 0) != -1)
        func_80016AD0(0x800450D8);  // sound player
}

// N64 0x80004388: stops a voice: with a sound (+0 != -1) selects it on the sound player at 0x800450D8 and stops it
// (func_800167E0: alSndpStop), then clears the voice's volume (+2 = 0).
void voice_stop(u32 voice) {
    s16 id = mem_s16(voice + 0);
    if (id != -1) {
        func_800167A0(0x800450D8, id);  // sound player: select the sound
        func_800167E0(0x800450D8);      // stop it
        mem_w16(voice + 2, 0);
    }
}

// N64 0x8000D66C: fills a 12-byte sound voice record in RDRAM for sound `sound`: volume percent `volume` and pitch
// percent `pitch` (sfx_play passes 100).
// - +2 s16 volume: volume / 100 (in f64, back to f32) x the base volume (audio_base_volume_get, s16 at
//   0x8002D2D0), capped at 32767.0 and truncated.
// - +4 f32 pitch: the sound's base pitch (f32 table 0x8002D4B4, by sound) x pitch / 100, in f64.
// - +8 byte 64 (pan centre), +9 byte 0, +10 byte 5.
void sound_voice_setup(u32 voice, s16 sound, u8 volume, u8 pitch) {
    // cvt.s.w of the byte (the original's unsigned-convert fix-up for a negative word never fires on a byte).
    f32 vol_pct = (f32)(s32)volume;
    f32 vol = (f32)((f64)vol_pct / 100.0);
    s16 master = audio_base_volume_get();
    vol = vol * (f32)(s32)master;
    if (32767.0f < vol)  // f32 at 0x80033FE0
        vol = 32767.0f;
    f32 pitch_pct = (f32)(s32)pitch;
    f64 pitch_scale = (f64)pitch_pct / 100.0;
    f32 base = mem_f32(0x8002D4B4u + 4u * (u32)(s32)sound);  // f32 per sound: base pitch; sound not checked
    mem_w8(voice + 8, 64);
    mem_w8(voice + 9, 0);
    mem_w8(voice + 10, 5);
    mem_w16(voice + 2, (u16)(s32)vol);  // trunc.w.s
    mem_wf32(voice + 4, (f32)((f64)base * pitch_scale));
}

// N64 0x8000DB2C: plays a sound on the crowd's own three rotating voices (index word 0x80057488, 12-byte voice
// records from 0x8005748C). Ids 0-190 play as themselves, 1025-1044 through the s16 table at 0x8002D204 (indexed by
// the raw id); anything else, or a negative result, plays nothing.
// - voice_sound_release frees the current voice's sound, voice_sound_alloc allocates sound n on it, sound_voice_setup
//   sets it up
//   with volume % = the byte at 0x8002D7B0 + n and pitch 100%.
// - Voice byte +8: 0 for sounds 187-188, 127 for 189 and up, unchanged below 187.
// - voice_play starts it; the index moves on ((index + 1) % 3) and voice_stop stops the voice it now points at.
void crowd_sfx_play(s16 id) {
    s32 n = -1;
    if (id < 191)
        n = id;
    else if (id >= 1025 && id < 1045)
        n = mem_s16(0x8002D204u + 2u * (u32)(s32)id);  // sound remap table
    if (n < 0)
        return;
    const u32 voices = 0x80057488;  // word: current voice; then 3 voice records of 12 bytes from +4
    voice_sound_release(voices + 12 * mem_u32(voices) + 4);
    voice_sound_alloc(voices + 12 * mem_u32(voices) + 4, n);
    const u32 param = 0x8002D7B0u + (u32)n;  // per-sound volume percent
    sound_voice_setup(voices + 12 * mem_u32(voices) + 4, (s16)n, mem_u8(param), 100);
    // The asm compares the table address (unsigned) with 0x8002D86B / 0x8002D86D, i.e. n with 187 / 189.
    if (param >= 0x8002D86Bu) {
        if (param < 0x8002D86Du)
            mem_w8(voices + 12 * mem_u32(voices) + 12, 0);    // voice record +8
        else
            mem_w8(voices + 12 * mem_u32(voices) + 12, 127);  // voice record +8
    }
    voice_play(voices + 12 * mem_u32(voices) + 4);
    const s32 next = (s32)mem_u32(voices) + 1;
    mem_w32(voices, (u32)next);  // stored, then overwritten with the remainder
    mem_w32(voices, (u32)(next % 3));
    voice_stop(voices + 12 * (u32)(next % 3) + 4);
}

// N64 0x8000DCBC: stops the most recently started of the three voices in the ring at 0x8005748C (12 bytes each;
// s32 next index at 0x80057488): from the entry before the next index, walking back with wrap 0 -> 2, the first
// whose +2 (volume) is nonzero; if the walk comes back to the next index, that entry is stopped whatever its +2.
// The argument is spilled and never read.
// Revenge: crowd_loop_stop (0x8000E09C). Medium confidence.
void crowd_sound_stop_last(s32 value) {
    (void)value;
    s32 next = mem_s32(0x80057488);  // s32: ring's next index
    s32 i = next - 1;
    u32 entry;
    for (;;) {
        if (i < 0)
            i = 2;
        entry = 0x80057488u + (u32)i * 12u;  // multu: voice i is entry + 4
        if (mem_s16(entry + 6) != 0)
            break;
        if (i == next)
            break;
        i--;
    }
    voice_stop(entry + 4);
}

// N64 0x8000DD24: initialises model slot `slot`'s three voice records (0x800573C0 + 40 * slot + 4, 12 bytes each)
// with voice_init, then zeroes the record's first word.
void slot_voices_init(s16 slot) {
    s32 s = slot;
    u32 voice = 0x800573C0u + 40u * (u32)s + 4;  // u8[4][40]: per-slot sound record, word + 3 voices
    for (s32 k = 0; k < 3; k++) {
        voice_init(voice);
        voice += 12;
    }
    mem_w32(0x800573C0u + 40u * (u32)s, 0);
}

// N64 0x8000DDAC: stops model slot `slot`'s three voices (0x800573C0 + 40 * slot + 4, 12 bytes each) with
// voice_sound_release.
void slot_voices_free(s16 slot) {
    s32 s = slot;
    u32 voice = 0x800573C0u + 40u * (u32)s + 4;
    for (s32 k = 0; k < 3; k++) {
        voice_sound_release(voice);
        voice += 12;
    }
}

// N64 0x8000DE1C: plays a sound for slot on its three rotating voices (index word 0x800573C0 + 40 * slot, 12-byte
// voice records from +4). code < 256 is a sound id (volume byte 0x8002D7B0 + id, pitch 100); code >= 256 is
// animation sound event e = code - 256:
// - Rumble: if the event's category (u8 0x8002D9B7 + e) is non-zero and the slot is player-controlled (u8
//   0x80057668 + slot), rumble_pattern_set starts rumble pattern (s8 0x8002D9B0 / 0x8002D9A0 / 0x8002D9A8 + category)
//   on the slot's pad (A_SLOT_PAD[slot] - 1).
// - When the model's root height (joint 0 +0x10, f32, compared as f64) is under 90: event 6 is dropped, events
//   24-27 become 8 and 28-29 become 9.
// - Events 45-63 are crowd reactions: dropped when the s16 0x80032B60 is 0; otherwise played with crowd_sfx_play
//   (s16 table 0x8002D86E + 2 e) unless the same event is still running (timer 0x80032B68 >= 60 and last event
//   0x80032B6C == e); a new one stores e, sets 0x80032B64 = 1 and the timer to 100. They never play on the voice.
// - Any other event e > 0: sound = s16 0x8002D86E + 2 e, volume byte 0x8002D907 + e, pitch byte 0x8002D953 + e.
// - Then, for a sound >= 0: as crowd_sfx_play's voice sequence (free, allocate, set up, start, rotate, stop the
//   next), without the voice byte +8 step.
// Revenge: sfx_play_slot (0x8000E0CC).
void sfx_play_slot(s16 slot, s16 code) {
    s16 sound = -1;  // sp42
    u8 volume = 0;   // sp40 (left unset on the N64 when no sound is chosen; not read then)
    u8 pitch = 0;    // sp41 (same)
    s16 e = code;
    if (code >= 256) {
        e = (s16)(code - 256);
        const u32 cat_at = 0x8002D9B8u + (u32)(s32)e;  // kept: the floor substitution compares it
        const u8 category = mem_u8(cat_at - 1);         // 0x8002D9B7 + e
        if (category != 0 && mem_u8(0x80057668u + (u32)(s32)slot) != 0) {  // u8[4]: 1 = player-controlled
            const s8 pad = (s8)(mem_s32(A_SLOT_PAD + 4u * (u32)(s32)slot) - 1);
            rumble_pattern_set(pad, mem_s8(0x8002D9B0u + category), mem_s8(0x8002D9A0u + category),
                           mem_s8(0x8002D9A8u + category));
        }
        const f32 root_y = mem_f32(A_MODEL_JOINTS + 0x10 + 2852u * (u32)(s32)slot);  // joint 0 position y
        if ((f64)root_y < 90.0) {
            if (e == 6)
                e = -1;
            else if (e >= 24 && e < 30)
                e = cat_at < 0x8002D9D4u ? 8 : 9;  // e < 28 -> 8, else 9
        }
        if (e >= 45 && e < 64) {
            if (mem_s16(0x80032B60) != 0) {  // crowd reactions on
                if (mem_s16(0x80032B68) < 60 || e != mem_s16(0x80032B6C)) {
                    mem_w16(0x80032B6C, (u16)e);    // last crowd event
                    mem_w16(0x80032B64, 1);
                    mem_w16(0x80032B68, 100);       // crowd event timer
                    crowd_sfx_play(mem_s16(0x8002D86Eu + 2u * (u32)(s32)e));
                }
            }
            e = -1;
        }
        if (e > 0) {
            sound = mem_s16(0x8002D86Eu + 2u * (u32)(s32)e);
            pitch = mem_u8(0x8002D953u + (u32)(s32)e);
            volume = mem_u8(0x8002D907u + (u32)(s32)e);
        }
    } else {
        sound = e;
        if (e >= 0) {
            volume = mem_u8(0x8002D7B0u + (u32)(s32)e);
            pitch = 100;
        }
    }
    if (sound < 0)
        return;
    const u32 voices = 0x800573C0u + 40u * (u32)(s32)slot;  // word: current voice; 3 voice records from +4
    voice_sound_release(voices + 12 * mem_u32(voices) + 4);
    voice_sound_alloc(voices + 12 * mem_u32(voices) + 4, sound);
    sound_voice_setup(voices + 12 * mem_u32(voices) + 4, sound, volume, pitch);
    voice_play(voices + 12 * mem_u32(voices) + 4);
    const s32 next = (s32)mem_u32(voices) + 1;
    mem_w32(voices, (u32)next);  // stored, then overwritten with the remainder
    mem_w32(voices, (u32)(next % 3));
    voice_stop(voices + 12 * (u32)(next % 3) + 4);
}

// N64 0x8000E180: counts down the s16 timer at 0x80032B68 when it is positive; when it reaches 0 it clears the s16
// at 0x80032B64. Returns the s16 at 0x80032B64.
s16 crowd_reaction_tick() {
    s16 t = mem_s16(0x80032B68);  // s16 countdown
    if (t > 0) {
        mem_w16(0x80032B68, (u16)(t - 1));
        if (mem_s16(0x80032B68) == 0)
            mem_w16(0x80032B64, 0);
    }
    return mem_s16(0x80032B64);  // s16 value held while the countdown runs
}

// N64 0x8000E1B8: the sound id of slot's wrestler's own call k (0 or 1): the roster entry loaded in the slot
// (A_MODEL_ROSTER, group << 8 | index + 1) picks the group's table (u32 pointers at 0x8002E670) and the entry
// ((roster - 1) & 0xF) of two s16 in it.
s16 wrestler_voice_sound(s16 slot, s16 k) {
    const s16 roster = mem_s16(A_MODEL_ROSTER + 2u * (u32)(s32)slot);
    const u32 table = mem_u32(0x8002E670u + 4u * (u32)((roster >> 8) & 0x1F));
    return mem_s16(table + 4u * (u32)((roster - 1) & 0xF) + 2u * (u32)(s32)k);
}
}  // namespace wt
