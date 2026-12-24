// rv_main_gfx_audio.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_gfx_audio.cpp; checked
// against the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x80002BC0: hands the frame record `cam` to the graphics thread (0x800467FC), clears the wait flag
// (0x80046800: read only with no frame record, 1 = the thread waits for a retrace before it answers), then sends on
// the start queue and waits on the done queue until the thread has built the draw groups (draw_groups_build).
// No Mercy: gfx_sync (0x80003050). Revenge also clears a second word, 0x80046800 (the flag gfx_sync_reset sets to 1).
void gfx_sync(u32 cam) {
    mem_w32(0x800467FCu, cam);     // u32: frame record to draw (No Mercy A_GFX_FRAME)
    mem_w32(0x80046800u, 0);       // u32: wait flag (gfx_sync_reset sets 1), not read with a frame
    osSendMesg(0x800467C0u, 0, 1); // OSMesgQueue: a frame is ready (No Mercy A_GFX_START_Q)
    osRecvMesg(0x800467E0u, 0, 1); // OSMesgQueue: the thread took it (No Mercy A_GFX_DONE_Q)
}

// N64 0x80002C0C: gfx_sync with no frame record and the wait flag clear: the thread answers at once.
// No Mercy: gfx_sync_none (0x80003094). Also clears 0x80046800; unlike No Mercy it is not the same code as
// gfx_sync_reset (that one sets 0x80046800 to 1).
void gfx_sync_none() {
    mem_w32(0x800467FCu, 0);       // u32: frame record (none)
    mem_w32(0x80046800u, 0);       // u32: wait flag: do not wait for a retrace
    osSendMesg(0x800467C0u, 0, 1); // OSMesgQueue: start
    osRecvMesg(0x800467E0u, 0, 1); // OSMesgQueue: done
}

// N64 0x80002C58: calls gfx_sync_reset.
// No Mercy: gfx_sync_end (0x800030D8). No difference found.
void gfx_sync_end() { gfx_sync_reset(); }

// N64 0x80002C74: gfx_sync with no frame record and the wait flag (0x80046800) set to 1: the graphics thread waits
// for a retrace message (type 1 on its queue 0x80046768) before it answers.
// No Mercy: gfx_sync_reset (0x800030F4). Revenge also sets 0x80046800 = 1 (No Mercy writes only the frame word).
void gfx_sync_reset() {
    mem_w32(0x800467FCu, 0);       // u32: frame record (none)
    mem_w32(0x80046800u, 1);       // u32: wait flag set: answer after a retrace
    osSendMesg(0x800467C0u, 0, 1); // OSMesgQueue: start
    osRecvMesg(0x800467E0u, 0, 1); // OSMesgQueue: done
}

// N64 0x800032A4: five-argument effect start: the music library's effect start (func_80014140) on the effect bank
// at 0x800482D4, every argument cut to s16; returns its handle.
// No Mercy: sfx_start_ex (0x8000367C). No audio-off check here (No Mercy returns 0 while A_AUDIO_OFF is set), and
// the library call takes the effect bank first.
u32 sfx_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio) {
    u32 bank = mem_u32(0x800482D4u);   // u32: the effect bank (also passed by sfx_start to func_80014064)
    return func_80014140(bank, (s16)n, (s16)vol, (s16)pan, (s16)restart, (s16)prio);
}

// N64 0x8000335C: 1 while any channel plays `handle` (func_80013D58 counts them, result nonzero), else 0.
// No Mercy: sfx_is_playing (0x80003734). Tests count != 0 (sltu zero, v0) where No Mercy tests count > 0.
s32 sfx_is_playing(u32 handle) { return (u32)func_80013D58(handle) != 0u ? 1 : 0; }

// N64 0x800037F4: LZSS unpacker (4096-byte window, matches of 3-18 bytes). src: u32 output size, then the stream:
// a flag byte per 8 items, bit set = a literal byte, clear = two bytes, a 12-bit window position (low byte, high
// nibble of the second byte; stored 18 behind) and length - 3 (low nibble). Window positions before the output start
// give 0. The first min(size, 4096) output bytes are zeroed first.
// No Mercy: lzss_decode (0x80003D64). The size and loop compares are unsigned here (sltiu / sltu) where No Mercy's
// are signed; the match loop has no length < 0 pre-check.
// - zero the first min(size, 4096) bytes of dst
// - per item: refill the flag byte when its sentinel bit 0x100 is gone; copy a literal or a window match
// - stop once `size` bytes are out (a match can run past size: there is no check inside the match loop)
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
    }
    if (size == 0)
        return;
    u32 out = 0;   // bytes written so far
    u32 w = dst;   // literal write pointer (kept in step with out)
    do {
        flags >>= 1;
        if (!(flags & 0x100))
            flags = mem_u8(src++) | 0xFF00u;
        if (flags & 1) {
            mem_w8(w, mem_u8(src++));
            out++;
            w++;
        } else {
            s32 pos = mem_u8(src++);
            u32 b = mem_u8(src);
            pos |= (s32)((b & 0xF0) << 4);
            u32 len = (b & 0xF) + 2;    // copies len + 1 bytes
            s32 rel = ((pos + 18) & 0xFFF) - (s32)(out & 0xFFF);
            src++;
            if (rel >= 0)
                rel -= 4096;
            u32 q = out + dst;
            u32 k = 0;
            do {
                s32 at = (s32)out + rel;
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

// N64 0x80003684: reads archive file `id` into `dest`. The lookup (No Mercy's file_lookup) is inlined: id must be
// 1..7657, otherwise the game spins forever. Entry id-1 of the offset table (pointer at 0x800482E0) gives start and
// end (bit 0 of the start word: packed; both with bit 0 cleared, plus the archive base 0xDAC50), the size table
// (pointer at 0x800482E4) the unpacked size. A packed file (packed length end - start > 0) is read into a heap
// buffer of that length, decoded with lzss_decode into dest and the buffer freed; a raw file is read straight to
// dest at its unpacked size. The 16-byte record (start, end, size, packed length) is copied to `info`, which is
// returned.
// No Mercy: file_read (0x80003C94). The lookup is inlined instead of calling file_lookup; out-of-range ids hang
// here. No check of heap_alloc's result (No Mercy zeroes the record and reads nothing when it fails).
u32 *file_read(u32 *info, u16 id, u32 dest) {
    if (id == 0 || id >= 7658) {
        // ? the original loops on itself here (j 0x800036BC): the game hangs on a bad file id.
        RV_UNDECOMPILED("file_read: file id out of range (the original hangs)");
    }
    u32 off = 4u * (u16)(id - 1);
    u32 offsets = mem_u32(0x800482E0);  // u32: the archive's offset table (ROM offsets, bit 0 = packed)
    u32 sizes = mem_u32(0x800482E4);    // u32: the archive's unpacked-size table
    u32 start_word = mem_u32(offsets + off);
    u32 rec[4];
    rec[0] = (start_word & ~1u) + 0xDAC50;  // ROM start
    rec[1] = (mem_u32(offsets + off + 4) & ~1u) + 0xDAC50;  // ROM end
    rec[2] = mem_u32(sizes + off);  // unpacked size
    rec[3] = (start_word & 1) ? rec[1] - rec[0] : 0;  // packed length (0: stored raw)
    if ((s32)rec[3] > 0) {
        u32 buf = heap_alloc(rec[3]);
        rom_dma(rec[0], buf, (s32)rec[3]);
        lzss_decode(buf, dest);
        heap_free(buf);
    } else {
        rom_dma(rec[0], dest, (s32)rec[2]);
    }
    info[0] = rec[0];
    info[1] = rec[1];
    info[2] = rec[2];
    info[3] = rec[3];
    return info;
}

// N64 0x8000327C: starts sound effect n from the effect bank at 0x800482D4 (music library func_80014064); returns
// its handle.
// No Mercy: sfx_start (0x80003644).
u32 sfx_start(s16 n) {
    return func_80014064(mem_u32(0x800482D4), n);  // 0x800482D4: the effect bank
}

// N64 0x8000337C: when song is nonzero, stops the current song (music_stop(0)) and starts `song`
// (func_8001381C), keeping its handle at 0x8002EED0. Returns the handle at 0x8002EED0 either way.
// No Mercy: music_song_start (0x80003754).
u32 music_song_start(u32 song) {
    if (song != 0) {
        music_stop(0);
        mem_w32(0x8002EED0, func_8001381C(song));  // u32: the current song's handle
    }
    return mem_u32(0x8002EED0);
}

// N64 0x800033C0: stops the current song (handle at 0x8002EED0) with `speed` (cut to s16) and clears the handle;
// nothing when there is none.
// No Mercy: music_stop (0x800037BC).
void music_stop(s32 speed) {
    u32 handle = mem_u32(0x8002EED0);  // u32: the current song's handle
    if (handle != 0) {
        func_80013CA4(handle, (s16)speed);
        mem_w32(0x8002EED0, 0);
    }
}

// N64 0x800033F8: 1 while any song channel (mask bit 2; 1 = effects) is in use (func_80013C24(2) nonzero), else 0.
s32 music_songs_playing() {
    return func_80013C24(2) != 0 ? 1 : 0;
}

// N64 0x80003418: sets the music volume: a negative volume does nothing; otherwise the halfword at 0x800482D8 =
// volume << 8, or (volume << 8) | 0xFF when that is nonzero, and the library's group 2 volume is set to it
// (func_800137F0(2, ...), re-read as s16).
// No Mercy: music_master_volume_set (0x80003944).
void music_master_volume_set(s8 volume) {
    s32 v = volume;
    if (v < 0)
        return;
    s32 level = v << 8;
    mem_w16(0x800482D8, (u16)level);  // u16: music volume (high byte read back by 0x80003464)
    if (level != 0)
        mem_w16(0x800482D8, (u16)(level | 0xFF));
    func_800137F0(2, mem_s16(0x800482D8));
}
}  // namespace revenge
