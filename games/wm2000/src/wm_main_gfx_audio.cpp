// wm_main_gfx_audio.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_gfx_audio.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x800032E0: clears the frame record handed to the graphics thread (0x800559DC), so the next sync sends no
// frame. The original reads no arguments; a, b are kept from the declared prototype the overlay calls.
// No Mercy: gfx_frame_clear (0x80003044). No difference found.
void gfx_frame_clear(u32 a, u32 b) {
    (void)a;
    (void)b;
    mem_w32(0x800559DC, 0);  // frame for the gfx thread (No Mercy: A_GFX_FRAME)
}

// N64 0x800032EC: hands `frame` to the graphics thread (0x800559DC) and waits until the thread has built the frame's
// draw groups (draw_groups_build).
// No Mercy: gfx_sync (0x80003050). No difference found.
void gfx_sync(u32 frame) {
    mem_w32(0x800559DC, frame);    // frame for the gfx thread (No Mercy: A_GFX_FRAME)
    osSendMesg(0x800559A0, 0, 1);  // gfx thread start queue (No Mercy: A_GFX_START_Q), OS_MESG_BLOCK
    osRecvMesg(0x800559C0, 0, 1);  // gfx thread done queue (No Mercy: A_GFX_DONE_Q), OS_MESG_BLOCK
}

// N64 0x80003330: gfx_sync with no frame (0): the thread only runs its handshake. Same code as gfx_sync_reset.
// No Mercy: gfx_sync_none (0x80003094). No difference found.
void gfx_sync_none() {
    mem_w32(0x800559DC, 0);        // frame for the gfx thread (No Mercy: A_GFX_FRAME)
    osSendMesg(0x800559A0, 0, 1);  // gfx thread start queue (No Mercy: A_GFX_START_Q)
    osRecvMesg(0x800559C0, 0, 1);  // gfx thread done queue (No Mercy: A_GFX_DONE_Q)
}

// N64 0x80003374: gfx_sync_reset wrapper.
// No Mercy: gfx_sync_end (0x800030D8). No difference found.
void gfx_sync_end() { gfx_sync_reset(); }

// N64 0x80003390: gfx_sync with no frame: clears 0x800559DC and does the start / done handshake, waiting until the
// graphics thread is idle.
// No Mercy: gfx_sync_reset (0x800030F4). No difference found.
void gfx_sync_reset() {
    mem_w32(0x800559DC, 0);        // frame for the gfx thread (No Mercy: A_GFX_FRAME)
    osSendMesg(0x800559A0, 0, 1);  // gfx thread start queue (No Mercy: A_GFX_START_Q)
    osRecvMesg(0x800559C0, 0, 1);  // gfx thread done queue (No Mercy: A_GFX_DONE_Q)
}

// N64 0x80003964: five-argument effect start through the music library (func_80022E74), every argument cut to s16
// (the fifth is read as the low halfword of its stack slot); returns the library's handle. Argument meanings are
// guessed from libmus MusStartEffect2.
// No Mercy: sfx_start_ex (0x8000367C). No audio-off check here: the library is always called.
u32 sfx_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio) {
    return func_80022E74((s16)n, (s16)vol, (s16)pan, (s16)restart, (s16)prio);
}

// N64 0x800039F4: 1 while any channel plays `handle` (func_8002318C count > 0), else 0.
// No Mercy: sfx_is_playing (0x80003734). No difference found.
s32 sfx_is_playing(u32 handle) { return func_8002318C(handle) > 0; }

// N64 0x80003A14: when given a song record, stops the current music, starts the song (func_80022B74) and stores
// its handle at 0x8003BAE0 and music volume 128 at 0x8003BAE4. Returns the music handle (the current one when
// song is 0).
// No Mercy: music_song_start (0x80003754). No audio-off check; the volume is stored as a word (sw), not a halfword.
u32 music_song_start(u32 song) {
    if (song != 0) {
        music_stop(0);
        mem_w32(0x8003BAE0, func_80022B74(song));  // music handle (No Mercy: A_MUSIC_HANDLE)
        mem_w32(0x8003BAE4, 128);                  // music volume (No Mercy: A_MUSIC_VOL), a 32-bit store here
    }
    return mem_u32(0x8003BAE0);  // music handle
}

// N64 0x80003A64: stops the current music handle (0x8003BAE0) at `speed` through func_800230D8 when there is one.
// The handle word is kept.
// No Mercy: music_stop (0x800037BC). No difference found.
void music_stop(s32 speed) {
    u32 handle = mem_u32(0x8003BAE0);  // music handle (No Mercy: A_MUSIC_HANDLE)
    if (handle != 0)
        func_800230D8(handle, (s16)speed);
}

// N64 0x80003B9C: 1 while the music handle still plays (any nonzero channel count); otherwise clears the handle
// (0x8003BAE0) and returns 0.
// No Mercy: music_is_playing (0x8000390C). No difference found.
s32 music_is_playing() {
    if (func_8002318C(mem_u32(0x8003BAE0)) != 0)  // music handle (No Mercy: A_MUSIC_HANDLE)
        return 1;
    mem_w32(0x8003BAE0, 0);
    return 0;
}

// N64 0x80004000: LZSS unpacker (4096-byte window, matches of 3-18 bytes). src: u32 output size, then the stream:
// a flag byte per 8 items, bit set = a literal byte, clear = two bytes, a 12-bit window position (low byte, high
// nibble of the second byte; stored 18 behind) and length - 3 (low nibble). Window positions before the output
// start give 0.
// No Mercy: lzss_decode (0x80003D64). The size and all loop compares are unsigned here (sltiu / sltu).
// - zero the first min(size, 4096) output bytes
// - per item: refill the flag byte when its marker bit 0x100 has shifted out, then copy a literal or a match
void lzss_decode(u32 src, u32 dst) {
    u32 size = mem_u32(src);
    src += 4;
    u32 clear = size < 4096u ? size : 4096u;
    u32 flags = 0;
    if (clear != 0) {
        u32 end = clear + dst;
        u32 q = dst;
        mem_w8(q, 0);
        for (q++; q < end; q++)
            mem_w8(q, 0);
        flags = 0;
    }
    if (size == 0)
        return;
    u32 out = 0;  // bytes written so far
    u32 w = dst;  // literal write pointer
    do {
        flags >>= 1;
        if (!(flags & 0x100))
            flags = mem_u8(src++) | 0xFF00;
        if (flags & 1) {
            u8 lit = mem_u8(src++);
            out++;
            mem_w8(w, lit);
            w++;
        } else {
            s32 pos = mem_u8(src++);
            u32 b = mem_u8(src);
            pos |= (s32)((b & 0xF0) << 4);
            u32 last = (b & 0xF) + 2;  // count - 1: the copy runs last + 1 times
            s32 rel = (s32)((pos + 18) & 0xFFF) - (s32)(out & 0xFFF);
            src++;
            if (rel >= 0)
                rel -= 4096;
            u32 k = 0;
            u32 q = out + dst;
            do {
                s32 at = (s32)(out + (u32)rel);
                if (at < 0)
                    mem_w8(q, 0);
                else
                    mem_w8(q, mem_u8(dst + (u32)at));
                q++;
                w++;
                k++;
                out++;
            } while (!(last < k));
        }
    } while (out < size);
}

// N64 0x80003E98: reads archive file `id` into `dest`. The look-up is inline: the file's start / end words come from
// the table at *0x80057200 and its unpacked size from *0x80057204 (entry id - 1); rec = (start & ~1, end & ~1, both
// + 0x144AA0 into ROM, size, packed length end - start when start's bit 0 is set, else 0). A packed file is read
// into a heap buffer of its packed length, lzss_decode'd into dest and the buffer freed; a raw file is read straight
// to dest at its unpacked size. The record is copied to `info`, which is returned.
// No Mercy: file_read (0x80003C94). What differs:
// - file_lookup is inline (the same steps; this game's tables 0x80057200 / 0x80057204, ROM base 0x144AA0, ids 1-10311).
// - No check of heap_alloc's result: the packed path DMAs into whatever it returned (No Mercy zeroes the record and
//   reads nothing on 0).
u32 *file_read(u32 *info, u16 id, u32 dest) {
    // ? Out of range (0, or 10312 up) the original spins on itself for good (0x80003ED0: j 0x80003ED0), hanging the
    // game; as No Mercy's file_lookup decomp, the hang is not reproduced.
    if (id == 0 || id >= 10312)
        WM_UNDECOMPILED("file_read: a file number out of range (the original hangs)");
    u32 off = 4u * (u32)(u16)(id - 1);
    u32 entry = mem_u32(0x80057200) + off;  // the file start table (No Mercy A_FILE_STARTS)
    u32 sizes = mem_u32(0x80057204);        // the unpacked size table (No Mercy A_FILE_SIZES)
    u32 start = mem_u32(entry);
    u32 rec[4];
    rec[0] = start;
    rec[1] = mem_u32(entry + 4);
    rec[0] &= 0xFFFFFFFE;
    rec[1] &= 0xFFFFFFFE;
    rec[0] += 0x144AA0;  // the archive's ROM offset
    rec[1] += 0x144AA0;
    rec[2] = mem_u32(off + sizes);
    if (start & 1)
        rec[3] = rec[1] - rec[0];
    else
        rec[3] = 0;
    if ((s32)rec[3] > 0) {
        u32 buf = heap_alloc(rec[3]);
        rom_dma(rec[0], buf, (s32)rec[3]);
        lzss_decode(buf, dest);
        heap_free(buf);  // heap free
    } else {
        rom_dma(rec[0], dest, (s32)rec[2]);
    }
    info[0] = rec[0];
    info[1] = rec[1];
    info[2] = rec[2];
    info[3] = rec[3];
    return info;
}

// N64 0x80003944: starts sound effect n (func_80022DF4, the music library) and returns its handle.
// No Mercy: sfx_start (0x80003644).
u32 sfx_start(s16 n) {
    return func_80022DF4((s16)n);
}

// N64 0x80003AE8: starts the music as a 5-argument effect: stops the current music handle (0x8003BAE0) at speed
// 0 when there is one, passes the word at 0x800571EC to func_80023698, starts effect (n, vol, pan, restart, prio)
// through func_80022E74 (each argument cut to s16), and keeps the handle in 0x8003BAE0 and (s16)vol as a word in
// 0x8003BAE4 (the music volume).
// No Mercy: music_effect_start_ex (0x80003848).
void music_effect_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio) {
    u32 handle = mem_u32(0x8003BAE0);  // music handle (No Mercy: A_MUSIC_HANDLE)
    if (handle != 0)
        func_800230D8(handle, 0);
    func_80023698((u32)mem_s32(0x800571EC));  // the effect bank handed to the music library (effect bank select)
    s32 vol16 = (s16)vol;
    u32 h = func_80022E74((s16)n, (s16)vol16, (s16)pan, (s16)restart, (s16)prio);
    mem_w32(0x8003BAE0, h);              // music handle
    mem_w32(0x8003BAE4, (u32)vol16);     // music volume (No Mercy: A_MUSIC_VOL), sign-extended, a 32-bit store
}

// N64 0x80003BD4: sets the songs' master volume: ignored when (s8)vol is negative; above 87 it is 87. Stores
// vol << 8 (low byte | 0xFF when nonzero) at s16 0x800571F4 and hands it to func_80022B48(2, ...).
// No Mercy: music_master_volume_set (0x80003944).
void music_master_volume_set(s32 vol) {
    s32 v = vol;
    s32 b = (s8)vol;
    if (b < 0)
        return;
    if (!(b < 88))
        v = 87;
    s32 w = (s32)((u32)v << 24) >> 16;  // (s8)v << 8
    mem_w16(0x800571F4, (u16)w);  // songs master volume (No Mercy's A_MUSIC_MASTER)
    if (w != 0)
        mem_w16(0x800571F4, (u16)(w | 0xFF));
    func_80022B48(2, mem_s16(0x800571F4));
}

// N64 0x80003C48: sets the music volume (word 0x8003BAE4) and the music handle's volume (func_800231E4) when it
// changes. (s16)vol below 0 is 0, above 256 is 256.
// No Mercy: music_volume_set (0x800039BC).
void music_volume_set(s32 vol) {
    s32 v = vol;
    s32 s = (s16)vol;
    if (s < 0)
        v = 0;
    else if (!(s < 257))
        v = 256;
    v = (s16)v;
    if (v == mem_s32(0x8003BAE4))  // music volume (No Mercy: A_MUSIC_VOL), a word here
        return;
    u32 handle = mem_u32(0x8003BAE0);  // music handle
    mem_w32(0x8003BAE4, (u32)v);       // stored in the jal delay slot: before the call
    func_800231E4(handle, (s16)v);
}
}  // namespace wm2000
