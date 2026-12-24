// vp_main_gfx_audio.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_gfx_audio.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x800032E0: clears the frame the gfx thread is to draw (0x800557BC). The original reads no arguments; a, b are
// kept from the declared prototype the overlay calls.
// No Mercy: gfx_frame_clear (0x80003044). No difference found.
void gfx_frame_clear(u32 a, u32 b) {
    (void)a;
    (void)b;
    mem_w32(0x800557BC, 0);  // u32: frame record for the gfx thread, 0 none (No Mercy A_GFX_FRAME)
}

// N64 0x800032EC: hands `frame` to the gfx thread (0x800557BC) and waits until the thread has built its draw groups
// (draw_groups_build).
// No Mercy: gfx_sync (0x80003050). No difference found.
void gfx_sync(u32 frame) {
    mem_w32(0x800557BC, frame);       // u32: frame record for the gfx thread (No Mercy A_GFX_FRAME)
    osSendMesg(0x80055780, 0, 1);     // OSMesgQueue: a frame is ready (No Mercy A_GFX_START_Q)
    osRecvMesg(0x800557A0, 0, 1);     // OSMesgQueue: its draw groups are built (No Mercy A_GFX_DONE_Q)
}

// N64 0x80003330: gfx_sync with no frame (0): the thread only runs its handshake. Same code as gfx_sync_reset.
// No Mercy: gfx_sync_none (0x80003094). No difference found.
void gfx_sync_none() {
    mem_w32(0x800557BC, 0);           // u32: frame record for the gfx thread (No Mercy A_GFX_FRAME)
    osSendMesg(0x80055780, 0, 1);     // OSMesgQueue: a frame is ready (No Mercy A_GFX_START_Q)
    osRecvMesg(0x800557A0, 0, 1);     // OSMesgQueue: the thread took it (No Mercy A_GFX_DONE_Q)
}

// N64 0x80003374: gfx_sync_reset wrapper.
// No Mercy: gfx_sync_end (0x800030D8). No difference found.
void gfx_sync_end() { gfx_sync_reset(); }

// N64 0x80003390: clears the frame to draw and syncs with the gfx thread (gfx_sync with no frame).
// No Mercy: gfx_sync_reset (0x800030F4). No difference found.
void gfx_sync_reset() {
    mem_w32(0x800557BC, 0);           // u32: frame record for the gfx thread (No Mercy A_GFX_FRAME)
    osSendMesg(0x80055780, 0, 1);     // OSMesgQueue: a frame is ready (No Mercy A_GFX_START_Q)
    osRecvMesg(0x800557A0, 0, 1);     // OSMesgQueue: the thread took it (No Mercy A_GFX_DONE_Q)
}

// N64 0x800039F4: 1 while any channel plays `handle` (func_80023F5C counts them, signed compare > 0), else 0.
// No Mercy: sfx_is_playing (0x80003734). No difference found.
s32 sfx_is_playing(u32 handle) { return func_80023F5C(handle) > 0; }

// N64 0x80003A14: when `song` (a song record) is non-zero, stops the current music, starts the song (func_80023944),
// stores its handle (0x8003C8C0) and music volume 128 (0x8003C8C4, a word). Returns the music handle word (the
// current one when song is 0).
// No Mercy: music_song_start (0x80003754). No audio-off check here (No Mercy returns 0 when its audio-off s16 is
// set); the volume is stored as a 32-bit word, not a halfword.
u32 music_song_start(u32 song) {
    if (song != 0) {
        music_stop(0);
        mem_w32(0x8003C8C0, func_80023944(song));  // u32: music handle, 0 none (No Mercy A_MUSIC_HANDLE)
        mem_w32(0x8003C8C4, 128);                  // ? music volume, written as a word (sw) (No Mercy A_MUSIC_VOL, s16 there)
    }
    return mem_u32(0x8003C8C0);
}

// N64 0x80003A64: stops the current music handle (0x8003C8C0) at `speed` (func_80023EA8, speed as s16) when there is
// one. The handle word is kept.
// No Mercy: music_stop (0x800037BC). No difference found.
void music_stop(s32 speed) {
    u32 handle = mem_u32(0x8003C8C0);  // u32: music handle (No Mercy A_MUSIC_HANDLE)
    if (handle != 0)
        func_80023EA8(handle, (s16)speed);
}

// N64 0x80003B9C: 1 while the music handle still plays (func_80023F5C non-zero); otherwise clears the handle and
// returns 0.
// No Mercy: music_is_playing (0x8000390C). No difference found.
s32 music_is_playing() {
    if (func_80023F5C(mem_u32(0x8003C8C0)) != 0)  // u32: music handle (No Mercy A_MUSIC_HANDLE)
        return 1;
    mem_w32(0x8003C8C0, 0);
    return 0;
}

// N64 0x80004008: LZSS unpacker (4096-byte window, matches of 3-18 bytes). src: u32 output size, then the stream:
// a flag byte per 8 items, bit set = a literal byte, clear = two bytes, a 12-bit window position (low byte, high
// nibble of the second byte; stored 18 behind) and length - 3 (low nibble). Window positions before the output start
// give 0. The first min(size, 4096) output bytes are zeroed first.
// No Mercy: lzss_decode (0x80003D64). Size and every loop bound compare unsigned here (sltiu / sltu), where No Mercy's
// compare signed; the match copy has no len < 0 guard before its first byte.
// - zero the first min(size, 4096) bytes of dst
// - until size bytes are out: refill the flag byte every 8 items; copy a literal or a window match
void lzss_decode(u32 src, u32 dst) {
    u32 size = mem_u32(src);
    src += 4;
    u32 n = size < 4096u ? size : 4096u;
    u32 flags = 0;
    if (n != 0) {
        u32 end = n + dst;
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
            mem_w8(w, mem_u8(src));
            src++;
            out++;
            w++;
        } else {
            s32 pos = mem_u8(src++);
            u32 b = mem_u8(src);
            pos |= (s32)((b & 0xF0) << 4);
            u32 len = (b & 0xF) + 2;  // copies len + 1 bytes
            s32 rel = (s32)(((u32)(pos + 18) & 0xFFF) - (out & 0xFFF));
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
            } while (!(len < k));
        }
    } while (out < size);
}

// N64 0x80003964: five-argument effect start in the music library (func_80023C44), every argument cut to s16 (the
// fifth from the low half of its stack word); returns the library's result.
// No Mercy: sfx_start_ex (0x8000367C). No audio-off check here: No Mercy returns 0 while its audio-off halfword is
// set; this one always calls the library.
u32 sfx_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio) {
    return func_80023C44((s16)n, (s16)vol, (s16)pan, (s16)restart, (s16)prio);
}

// N64 0x80003E88: reads archive file `id` into `dest`. The file's record (ROM start, end, unpacked size, packed
// length) is looked up as file_lookup does (the original inlines that code here); a packed file goes through a
// heap buffer of its packed length and lzss_decode (an allocation failure zeroes the record and reads nothing); a
// raw file is read straight to dest at its unpacked size. The record is copied to `info`, which is returned.
// No Mercy: file_read (0x80003C94). No difference found (the lookup is inlined, the same code as file_lookup).
u32 *file_read(u32 *info, u16 id, u32 dest) {
    u32 rec[4];
    file_lookup(rec, id);  // inlined in the original (0x80003EA0-0x80003F5C), same code and hang
    if ((s32)rec[3] > 0) {
        u32 buf = heap_alloc(rec[3]);
        if (buf == 0) {
            rec[0] = 0;
            rec[1] = 0;
            rec[2] = 0;
            rec[3] = 0;
        } else {
            rom_dma(rec[0], buf, (s32)rec[3]);
            lzss_decode(buf, dest);
            heap_free(buf);
        }
    } else {
        rom_dma(rec[0], dest, (s32)rec[2]);
    }
    info[0] = rec[0];
    info[1] = rec[1];
    info[2] = rec[2];
    info[3] = rec[3];
    return info;
}

// N64 0x80003944: starts sound `n` through the music library (func_80023BC4, n as s16) and returns its handle.
u32 sfx_start(s32 n) { return func_80023BC4((s16)n); }

// N64 0x80003AE8: starts music `n` on the music bank: stops the current music handle (0x8003C8C0) at speed 0 when
// there is one, selects the bank in 0x80056FCC (func_80024468), starts n with (vol, pan, restart, prio) (all s16,
// func_80023C44), and keeps the new handle in 0x8003C8C0 and vol (as a word) in 0x8003C8C4. Returns the handle
// (left in v0).
u32 music_effect_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio) {
    u32 handle = mem_u32(0x8003C8C0);  // u32: music handle, 0 none (No Mercy A_MUSIC_HANDLE)
    if (handle != 0)
        func_80023EA8(handle, 0);
    func_80024468(mem_u32(0x80056FCC));  // u32: the music / effects bank record (? what selects it)
    s16 vol16 = (s16)vol;
    u32 h = func_80023C44((s16)n, vol16, (s16)pan, (s16)restart, (s16)prio);
    mem_w32(0x8003C8C0, h);              // u32: music handle
    mem_w32(0x8003C8C4, (u32)(s32)vol16);  // s32: music volume (a word here)
    return h;
}

// N64 0x80003BD4: sets the music master volume: vol < 0 does nothing; otherwise the halfword 0x80056FD4 = vol << 8,
// | 0xFF when non-zero, and the library gets it (func_80023918(2, that as s16)).
void music_master_volume_set(s8 vol) {
    s32 v = vol;
    if (v < 0)
        return;
    v <<= 8;
    mem_w16(0x80056FD4, (u16)v);  // s16: music master volume << 8 (| 0xFF)
    if (v != 0)
        mem_w16(0x80056FD4, (u16)(v | 0xFF));
    func_80023918(2, mem_s16(0x80056FD4));
}

// N64 0x80003C34: sets the current music's volume: (s16)vol clamped to 0..256; when it differs from the word
// 0x8003C8C4 it is stored there and passed to func_80023FB4 with the music handle 0x8003C8C0.
void music_volume_set(s32 vol) {
    s32 v = vol;
    s16 v16 = (s16)vol;
    if (v16 < 0)
        v = 0;
    else if (!(v16 < 257))
        v = 256;
    s32 clamped = (s16)v;
    if (clamped == mem_s32(0x8003C8C4))  // s32: music volume
        return;
    mem_w32(0x8003C8C4, (u32)clamped);
    func_80023FB4(mem_u32(0x8003C8C0), (s16)clamped);  // u32: music handle
}
}  // namespace vpw2
