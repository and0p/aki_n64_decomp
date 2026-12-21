// Main segment 0x80017C64-0x80018A3C: the music player (stream tracks and the 4-voice sequence sets with their
// cross-fades), eight empty leftover stubs, the per-pad rumble patterns, the model-part code decoder and the
// appearance helpers appearance_build calls.
#include "nm_main_music.h"
#include "nm_libultra.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_hands_sfx.h"
#include "nm_main_pads.h"

namespace nm {

namespace {

enum : u32 {
    MUSIC_TIMER = 0x800484E8,    // s32: the wait before crowd sample 70 may play again (A_CROWD70_WAIT, set to 20 by
                                 // crowd_sfx_play); every music_update counts it down to -1
    MUSIC_STREAM = 0x80048500,   // u32: STREAM_BUF after a stream / effect track was picked, 0 after a voice set
    MUSIC_TRACK = 0x80048504,    // s16: the track playing (0 while a change is in progress, -1 after a stop)
    MUSIC_SET = 0x80048506,      // s16: the voice set playing (-1 none)
    MUSIC_FADE = 0x80048508,     // s16: frames left of the old music's fade-out (-1 done)
    MUSIC_XFADE = 0x8004850A,    // s8: cross-fade countdown between a set's voices (-1 idle)
    MUSIC_VOICES = 0x8004850B,   // u8: bit per voice of the set that is audible (bit 0 always)
    MUSIC_HANDLES = 0x8004850C,  // u32[4]: the set's song handles (voice 0-3)
    MUSIC_BANK = 0x800480D8,     // s16[80]: per track: -1 none, 0x4000 | set << 8 | voice a voice set, else a
                                 // file id (704+, streamed) or a music effect number (below 704)
    MUSIC_VOLS = 0x80048180,     // s16[80]: per track volume (-1 = the music volume option)
    MUSIC_OPT_VOLS = 0x80048178, // s16[4]: volume per music volume option (96, 128, 144, 0)
    MUSIC_OPT = 0x800A946E,      // u8: the music volume option (0-3)
    MUSIC_SETS = 0x80048230,     // u32[2]: per set, s16[4] voice file ids (723, 726, 725, 724 / 705, 708, 707, 706)
    SET_FILES = 0x80070CF0,      // u32[4]: where each voice file of the set was loaded (0 none)
    STREAM_BUF = 0x8006A270,     // (0x8006A27F >> 4) << 4: the music file buffer
    RUMBLE_PAT = 0x80076568,     // 4 bytes per pad: count (0x80 = motor-on phase), on frames, off frames, timer (s8)
    RUMBLE_PAUSED = 0x80070D00,  // s16: rumble_patterns_update's last argument
    LOW_HEALTH = A_SLOT_LOW_HEALTH,     // u8[4]: per slot (camera / hud low-health byte); read here with a pad number
    PART_FIELD0 = 0x8004FDE8,    // s8[16]: part code field 0 (low nibble)
    PART_FIELD12 = 0x8004FD18,   // u8[16]: part code fields 1 and 2 (nibbles 1 and 2)
    COLOUR_GROUP = 0x80049804,   // u8[72]: item -> colour group
    GROUP_CODES = 0x80049598,    // u32[]: per group, u16 part codes (top nibble = part slot - 25)
    GROUP_FILES = 0x8004955C,    // u32[]: per group, u32[variant] -> u16 mesh per part
    GROUP_COUNT = 0x8004958C,    // s8[]: per group, number of parts
    ITEM_PALS = 0x800496E4,      // u32[72]: per item, u16 palette file per part (texture = file + 1)
    BODY_SLOTS = 0x8004FD28,     // s8[20]: part slots 1, 22, 2, 23, 3, 24, 6-19
    TATTOO_LISTS = 0x8004FC48,   // u32[30]: per byte-51 value, s16 layer files (0 for value 0)
    TATTOO_SLOTS = 0x8004FD94,   // s8[]: 0-ended slot list 1, 22, 2, 23, 3, 24, 6, 7, 11-14, 16, 19
    HEAD_GROUP = 0x8004A040,     // u8[]: alt head index -> mesh table
    HEAD_COL_LO = 0x8004A04C,    // u8[]: by appearance byte 12, variant < 6
    HEAD_COL_HI = 0x8004A045,    // u8[]: by appearance byte 12, variant 6+
    HEAD_ROW_LO = 0x8004A058,    // u8[]: by appearance byte 18, variant < 6
    HEAD_ROW_HI = 0x8004A05A,    // u8[]: by appearance byte 18, variant 6+
    HEAD_MESHES = 0x8004A07C,    // u32[9]: per group, u32[col] -> u32[row] -> u16[3] meshes of slots 21, 5, 20
    HEAD_LAYERS = 0x8004A0A0,    // u32[10]: per alt head index, s16 layer files
    HEAD_SLOTS = 0x8004FD90,     // s8[]: 0-ended slot list 21, 5, 20
};

// Both voice-handle loops of music_update: a handle still playing is stopped over `fade` frames, a finished one is
// cleared; either way the fade-out counter restarts at 15 (and, for a stream / effect track, the track is -1 first).
void music_handles_stop(s16 fade, bool clear_track) {
    for (u32 i = 0; i < 4; i++) {
        u32 h = MUSIC_HANDLES + i * 4;
        if (mem_u32(h) == 0)
            continue;
        if (func_8002782C(mem_u32(h)) == 0)
            mem_w32(h, 0);
        else
            func_80027778(mem_u32(h), fade);
        if (clear_track)
            mem_w16(MUSIC_TRACK, 0xFFFF);
        mem_w16(MUSIC_FADE, 15);
    }
}

} // namespace

// N64 0x80017C64: the music player, called with the wanted track (0-79; level's low byte 0 means silence = track 0)
// and the fade-out frames (at least 2). Counts MUSIC_TIMER and MUSIC_FADE down to -1 first; tracks 80+ and the track
// already playing (MUSIC_TRACK) do nothing more. Then by the track's MUSIC_BANK entry:
// - 0x4000 | set << 8 | voice (tracks 14-21): MUSIC_TRACK = 0. When MUSIC_STREAM is 0 and the set is MUSIC_SET
//   already, cross-fades to `voice`: the first call arms MUSIC_XFADE = 15; later calls add the voice's bit to
//   MUSIC_VOICES and set voices 1-3: the target to vol x (16 - n) / 16, the other audible ones to vol x n / 16; when the
//   count passes 0, MUSIC_VOICES = 1 | the target's bit and MUSIC_TRACK = track. Otherwise starts the set: stops the
//   handles (MUSIC_FADE = 15), stops a playing song over `fade`, waits for MUSIC_FADE to run out, then music_stop(0),
//   loads the set's four voice files one after another at STREAM_BUF (16-aligned), starts each (func_80027214) at
//   volume 0, raises voice 0 to the track's volume; MUSIC_VOICES = 1, MUSIC_SET = set, MUSIC_STREAM = 0.
// - anything else: stops the handles (MUSIC_TRACK = -1, MUSIC_FADE = 15), stops a playing song over `fade`; else
//   MUSIC_TRACK = track; a -1 entry: MUSIC_SET = -1 and done. MUSIC_STREAM = STREAM_BUF; while MUSIC_FADE runs,
//   MUSIC_TRACK = 0 (retried next call). An entry below 704 starts that music effect (music_effect_start); 704+ reads
//   the file to STREAM_BUF, starts it as a song and sets the volume (MUSIC_VOLS, -1 = the volume option).
// The callers re-send the wanted track every frame, so the waits above resume on later calls.
void music_update(s32 track, s32 fade, s32 level) {
    s32 timer = mem_s32(MUSIC_TIMER);
    if (timer >= 0)
        mem_w32(MUSIC_TIMER, (u32)(timer - 1));
    s16 fading = mem_s16(MUSIC_FADE);
    if (fading >= 0)
        mem_w16(MUSIC_FADE, (u16)(fading - 1));
    if ((u16)track >= 80)
        return;
    u32 trk = (u32)track & (u32)-(s32)((u8)level != 0);  // s6
    if ((s16)fade < 2)
        fade = 2;
    s16 tr = (s16)trk;
    if (tr == mem_s16(MUSIC_TRACK))
        return;
    u32 entry_addr = MUSIC_BANK + (u32)(tr * 2);
    s16 entry = mem_s16(entry_addr);

    if (entry > 0 && (entry & 0x4000) != 0) {
        u16 e = mem_u16(entry_addr);
        mem_w16(MUSIC_TRACK, 0);
        s32 set = (s16)(e & 0xBFFF) >> 8;  // s5
        s32 voice = e & 3;                 // s4 (and s3 in the cross-fade)
        if (mem_u32(MUSIC_STREAM) == 0 && set == mem_s16(MUSIC_SET)) {
            // Cross-fade within the playing set.
            if (mem_s8(MUSIC_XFADE) < 0) {
                mem_w8(MUSIC_XFADE, 15);
                return;
            }
            u32 vol_addr = MUSIC_VOLS + (u32)(tr * 2);
            mem_w8(MUSIC_VOICES, (u8)(mem_u8(MUSIC_VOICES) | (1 << voice)));
            for (s32 i = 1; i < 4; i++) {
                u32 h = MUSIC_HANDLES + (u32)i * 4;
                if (i == voice) {
                    s32 v = mem_s16(vol_addr) * (16 - mem_s8(MUSIC_XFADE));
                    func_80027884(mem_u32(h), (s16)(v / 16));
                } else if ((mem_s8(MUSIC_VOICES) >> i) & 1) {
                    s32 v = mem_s16(vol_addr) * mem_s8(MUSIC_XFADE);
                    func_80027884(mem_u32(h), (s16)(v / 16));
                }
            }
            u8 n = (u8)(mem_u8(MUSIC_XFADE) - 1);
            mem_w8(MUSIC_XFADE, n);
            if ((s8)n >= 0)
                return;
            mem_w8(MUSIC_VOICES, (u8)((1 << voice) | 1));
            mem_w16(MUSIC_TRACK, (u16)trk);
            return;
        }
        // Start the set.
        mem_w16(MUSIC_SET, 0xFFFF);
        music_handles_stop((s16)fade, false);
        if ((s16)music_is_playing() != 0) {
            mem_w16(MUSIC_FADE, 15);
            music_stop((s16)fade);
            return;
        }
        if (mem_s16(MUSIC_FADE) >= 0)
            return;
        music_stop(0);
        u32 dest = STREAM_BUF;
        u32 ids = mem_u32(MUSIC_SETS + (u32)((s16)set * 4));
        for (u32 i = 0; i < 4; i++, ids += 2) {
            if (mem_s16(ids) > 0) {
                mem_w32(SET_FILES + i * 4, dest);
                u32 info[4];
                file_read(info, mem_u16(ids), dest);
                u32 rec[4];
                file_lookup(rec, mem_u16(ids));
                dest += (rec[2] + 15) & ~15u;  // the unpacked size, 16-aligned
            } else {
                mem_w32(SET_FILES + i * 4, 0);
            }
        }
        for (u32 i = 0; i < 4; i++) {
            u32 f = mem_u32(SET_FILES + i * 4);
            if (f != 0) {
                u32 h = func_80027214(f);
                mem_w32(MUSIC_HANDLES + i * 4, h);
                func_80027884(h, 0);
            }
        }
        func_80027884(mem_u32(MUSIC_HANDLES), mem_s16(MUSIC_VOLS + (u32)(tr * 2)));
        mem_w8(MUSIC_VOICES, 1);
        mem_w16(MUSIC_SET, (u16)set);
        mem_w32(MUSIC_STREAM, 0);
        return;
    }

    // A stream / effect track, or none.
    music_handles_stop((s16)fade, true);
    if ((s16)music_is_playing() != 0) {
        mem_w16(MUSIC_TRACK, 0xFFFF);
        mem_w16(MUSIC_FADE, 15);
        music_stop((s16)fade);
        return;
    }
    s16 e = mem_s16(entry_addr);
    mem_w16(MUSIC_TRACK, (u16)trk);
    if (e < 0) {
        mem_w16(MUSIC_SET, 0xFFFF);
        return;
    }
    mem_w32(MUSIC_STREAM, STREAM_BUF);
    if (mem_s16(MUSIC_FADE) >= 0) {
        mem_w16(MUSIC_TRACK, 0);
        return;
    }
    s16 id = mem_s16(entry_addr);
    if (id < 704) {
        music_effect_start(id);
        return;
    }
    u32 rec[4];
    file_lookup(rec, (u16)id);  // result unused
    u32 info[4];
    file_read(info, mem_u16(entry_addr), mem_u32(MUSIC_STREAM));
    music_song_start(mem_u32(MUSIC_STREAM));
    s32 vol = mem_s16(MUSIC_VOLS + (u32)(tr * 2));
    if (vol == -1)
        vol = music_option_volume();
    music_volume_set((s16)vol);
}

// N64 0x800181F4: the volume of the music volume option: MUSIC_OPT_VOLS[MUSIC_OPT] (96, 128, 144, 0).
s16 music_option_volume() {
    return mem_s16(MUSIC_OPT_VOLS + (u32)mem_u8(MUSIC_OPT) * 2);
}

// Main segment 0x80018210-0x80018250: eight empty leftovers (nothing in the image points at them). The nullsub at 0x80018230
// between them is not in this group.
// N64 0x80018210: returns 0.
s32 main_80018210() {
    return 0;
}

// N64 0x80018218: empty.
void nullsub_2() {}

// N64 0x80018220: returns -1.
s32 main_80018220() {
    return -1;
}

// N64 0x80018228: empty.
void nullsub_3() {}

// N64 0x80018238: returns -1.
s32 main_80018238() {
    return -1;
}

// N64 0x80018240: returns 0.
s32 main_80018240() {
    return 0;
}

// N64 0x80018248: empty.
void nullsub_4() {}

// N64 0x80018250: returns -1.
s32 main_80018250() {
    return -1;
}

// N64 0x80018258: clears the four pads' rumble patterns (RUMBLE_PAT), g_human_flags and the LOW_HEALTH bytes.
void rumble_patterns_clear() {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(RUMBLE_PAT + i * 4 + 0, 0);
        mem_w8(RUMBLE_PAT + i * 4 + 1, 0);
        mem_w8(RUMBLE_PAT + i * 4 + 2, 0);
        mem_w8(RUMBLE_PAT + i * 4 + 3, 0);
        g_human_flags[i] = 0;
        mem_w8(LOW_HEALTH + i, 0);
    }
}

// N64 0x800182C0: clears each pad's rumble pattern and stops its motor (rumble_stop).
void rumble_patterns_stop() {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(RUMBLE_PAT + i * 4 + 0, 0);
        mem_w8(RUMBLE_PAT + i * 4 + 1, 0);
        mem_w8(RUMBLE_PAT + i * 4 + 2, 0);
        mem_w8(RUMBLE_PAT + i * 4 + 3, 0);
        rumble_stop((s16)i);
    }
}

// N64 0x80018338: per frame. Paused (non-zero): on the first paused frame resets every pak (rumble_reset(1)).
// Otherwise runs each pad's pattern: with a count left and the timer run out, an on phase ends (flag cleared, timer =
// off frames, rumble_stop, count - 1) or an off phase ends (flag set, timer = on frames, rumble_start); a running
// timer counts down. Then the crowd ambience (crowd_loop_update). Keeps the argument in RUMBLE_PAUSED.
void rumble_patterns_update(s32 paused) {
    s16 p = (s16)paused;
    if (p != 0) {
        if (mem_s16(RUMBLE_PAUSED) != p)
            rumble_reset(1);
    } else {
        for (u32 i = 0; i < 4; i++) {
            u32 r = RUMBLE_PAT + i * 4;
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
        crowd_loop_update();
    }
    mem_w16(RUMBLE_PAUSED, (u16)paused);
}

// N64 0x80018480: sets a pad's rumble pattern (sfx_play_slot's event sounds, ids from 256, from tables 0x80048348 /
// 0x80048338 / 0x80048340): count (low 7 bits) pulses of `on` frames with `off` frames between. With LOW_HEALTH[pad]
// set, a count under 2 gets 2 more pulses, else one more pulse and one more frame on and off. A negative pad does
// nothing.
void rumble_pattern_set(s32 pad, s32 count, s32 on, s32 off) {
    s8 p = (s8)pad;
    if (p < 0)
        return;
    s32 c = count & 0x7F;
    s32 n = c;
    s32 o = on;
    s32 f = off;
    if (mem_u8(LOW_HEALTH + (u32)(s32)p) != 0) {
        if (c < 2) {
            n = c + 2;
        } else {
            n = c + 1;
            o = on + 1;
            f = off + 1;
        }
    }
    u32 r = RUMBLE_PAT + (u32)((s32)p * 4);
    mem_w8(r + 0, (u8)n);
    mem_w8(r + 1, (u8)o);
    mem_w8(r + 2, (u8)f);
    mem_w8(r + 3, 0);
}

// N64 0x80018510: one field of a 16-bit part code (model_nodes_build): 0 = PART_FIELD0[code & 15] (s8),
// 1 = PART_FIELD12[(code >> 4) & 15], 2 = PART_FIELD12[(code >> 8) & 15], 3 = the signed top nibble; else -1.
s32 part_code_field(u32 code, s32 field) {
    u16 f = (u16)field;
    if (f == 1)
        return mem_u8(PART_FIELD12 + ((code >> 4) & 0xF));
    if (f < 2) {
        if (f == 0)
            return mem_s8(PART_FIELD0 + (code & 0xF));
        return -1;
    }
    if (f == 2)
        return mem_u8(PART_FIELD12 + ((code >> 8) & 0xF));
    if (f == 3)
        return (s32)(s16)code >> 12;
    return -1;
}

// N64 0x8001858C: an item's parts (item 1-71; others do nothing): group = COLOUR_GROUP[item]; for each of the
// group's GROUP_COUNT parts, the part code goes to rec +602 + 2 x nibble (nibble = code's signed top 4 bits); unless
// record +596 bit 0x80 is set and the nibble is 0, part slot nibble + 25 (8 bytes at rec + 8 x slot) gets the mesh
// from GROUP_FILES[group][variant], the palette file ITEM_PALS[item] (+4), texture = file + 1 (+2) and the two
// colours (+6, +7).
void appearance_item_parts(u32 rec, const u8 *colours, s32 variant, s32 item) {
    u32 it = (u8)item;
    if (it == 0 || it >= 72)
        return;
    u8 group = mem_u8(COLOUR_GROUP + it);
    u32 codes = mem_u32(GROUP_CODES + (u32)group * 4);
    u32 meshes = mem_u32(mem_u32(GROUP_FILES + (u32)group * 4) + (u32)(u8)variant * 4);
    s8 n = mem_s8(GROUP_COUNT + group);
    u32 pals = mem_u32(ITEM_PALS + it * 4);
    for (s8 i = 0; i < n; i++) {
        u32 off = (u32)((s32)i * 2);
        u16 code = mem_u16(codes + off);
        s32 nib = (s32)(s16)code >> 12;
        mem_w16(rec + 602 + (u32)(nib * 2), code);
        if ((mem_u8(rec + 596) & 0x80) && nib == 0)
            continue;
        u32 part = rec + (u32)((nib + 25) * 8);
        mem_w16(part + 0, mem_u16(meshes + off));
        mem_w16(part + 4, mem_u16(pals + off));
        mem_w16(part + 2, (u16)(mem_u16(pals + off) + 1));
        for (s8 j = 0; j < 2; j++)
            mem_w8(part + 6 + (u32)(s32)j, colours[j]);
    }
}

// N64 0x800186D4: the body parts (appearance_build: meshes 0x80048A78[variant], palette files 0x80048AD4[...] by
// appearance byte 0) for the 20 BODY_SLOTS: a non-zero mesh goes to the slot's +0; a non-zero palette file to +4,
// its texture (file + 1) to +2 and appearance bytes 1 and 2 (the colours) to +6 / +7. Nothing without a record.
void appearance_body(const u8 *app, u32 rec, u32 meshes, u32 textures) {
    if (rec == 0)
        return;
    if (meshes != 0) {
        for (u32 i = 0; i < 20; i++, meshes += 2) {
            s16 m = mem_s16(meshes);
            if (m != 0)
                mem_w16(rec + (u32)(mem_s8(BODY_SLOTS + i) * 8), (u16)m);
        }
    }
    if (textures == 0)
        return;
    for (u32 s = BODY_SLOTS; s < BODY_SLOTS + 20; s++, textures += 2) {
        s16 t = mem_s16(textures);
        if (t == 0)
            continue;
        mem_w16(rec + (u32)(mem_s8(s) * 8) + 4, (u16)t);
        mem_w16(rec + (u32)(mem_s8(s) * 8) + 2, (u16)(mem_u16(textures) + 1));
        for (u32 j = 0; j < 2; j++)
            mem_w8(rec + (u32)(mem_s8(s) * 8) + j + 6, app[1 + j]);
    }
}

// N64 0x800187B0: writes a u16 mesh list into the record's part slots (+8 x slot) named by a 0-ended s8 slot list;
// zero meshes are skipped. Nothing without a record, a list, or with an empty slot list.
void appearance_meshes(u32 rec, u32 meshes, u32 slots) {
    if (rec == 0 || meshes == 0)
        return;
    if (mem_s8(slots) == 0)
        return;
    u8 s = mem_u8(slots);
    do {
        s16 m = mem_s16(meshes);
        if (m != 0)
            mem_w16(rec + (u32)((s32)(s8)s * 8), (u16)m);
        slots++;
        s = mem_u8(slots);
        meshes += 2;
    } while (mem_s8(slots) != 0);
}

// N64 0x80018808: writes a texture-layer list at dst, 4 bytes per entry of the 0-ended slot list (the slot values
// only count): a non-zero file gets u16 file + the item's two colours (item bytes 1, 2); a zero file writes 0 and
// leaves the colour bytes. Nothing without dst / list, or with an empty slot list.
void appearance_layers(const u8 *item, u32 dst, u32 list, u32 slots) {
    if (dst == 0 || list == 0)
        return;
    if (mem_s8(slots) == 0)
        return;
    do {
        s16 f = mem_s16(list);
        if (f != 0) {
            mem_w16(dst, (u16)f);
            for (s32 j = 0; j < 2; j++)
                mem_w8(dst + 2 + (u32)j, item[1 + j]);
        } else {
            mem_w16(dst, 0);
        }
        slots++;
        list += 2;
        dst += 4;
    } while (mem_s8(slots) != 0);
}

// N64 0x80018888: the tattoo / body-paint layers (appearance byte 51, 1-29; appearance_build checks the list): the
// list TATTOO_LISTS[byte 51] goes to rec +480, files only (4 bytes per TATTOO_SLOTS entry, colours untouched);
// model_build_textures stamps them in band 32 (tattoo_layers_stamp).
void appearance_tattoos(u32 rec, const u8 *app) {
    s8 t = (s8)app[51];
    u32 slots = TATTOO_SLOTS;
    u32 dst = rec + 480;
    u32 list = mem_u32(TATTOO_LISTS + (u32)((s32)t * 4));
    if (dst == 0 || list == 0)
        return;
    if (mem_s8(slots) == 0)
        return;
    do {
        s16 f = mem_s16(list);
        mem_w16(dst, f != 0 ? (u16)f : 0);
        slots++;
        list += 2;
        dst += 4;
    } while (mem_s8(slots) != 0);
}

// N64 0x800188FC: an alternative head (hoods, full masks, hats; appearance_build: appearance byte 54 - 1 when head
// wear sets record +596 bit 0x40, or head wear list +34 - 65): the meshes of slots 21, 5, 20 (record +168, +40,
// +160) come from HEAD_MESHES[HEAD_GROUP[index]][col][row], col by appearance byte 12 and row by byte 18 through the
// _LO tables for variant < 6, the _HI ones otherwise; then the layer list HEAD_LAYERS[index] goes to record +576
// (HEAD_SLOTS) with the colours of appearance bytes 55, 56 (bit 0x40 set) or 10, 11.
void appearance_alt_head(u32 rec, const u8 *app, s32 variant, s32 index) {
    s16 idx = (s16)index;
    u8 group = mem_u8(HEAD_GROUP + (u32)(s32)idx);
    u8 col, row;
    if ((s16)variant < 6) {
        col = mem_u8(HEAD_COL_LO + (u32)(s32)(s8)app[12]);
        row = mem_u8(HEAD_ROW_LO + (u32)(s32)(s8)app[18]);
    } else {
        col = mem_u8(HEAD_COL_HI + (u32)(s32)(s8)app[12]);
        row = mem_u8(HEAD_ROW_HI + (u32)(s32)(s8)app[18]);
    }
    // The original walks the three-level table again for each store (reads only).
    u32 grp = HEAD_MESHES + (u32)((s32)(s8)group * 4);
    auto entry = [&]() {
        return mem_u32(mem_u32(mem_u32(grp) + (u32)((s32)(s8)col * 4)) + (u32)((s32)(s8)row * 4));
    };
    mem_w16(rec + 168, mem_u16(entry() + 0));
    mem_w16(rec + 40, mem_u16(entry() + 2));
    mem_w16(rec + 160, mem_u16(entry() + 4));
    const u8 *item = (mem_u8(rec + 596) & 0x40) ? app + 54 : app + 9;
    appearance_layers(item, rec + 576, mem_u32(HEAD_LAYERS + (u32)((s32)idx * 4)), HEAD_SLOTS);
}

}  // namespace nm
