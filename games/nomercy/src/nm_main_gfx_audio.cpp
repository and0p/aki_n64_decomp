// Main segment 0x80002FA4-0x800044D8: the graphics thread and its frame handshake, the sound / music front end over
// the music library (0x80026F60+), the archive file table, file_read with its LZSS unpacker, and the Flash save pages.
#include "nm_funcs.h"
#include "nm_main_gfx_audio.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"
#include "nm_main_scene.h"

namespace nm {

namespace {

enum : u32 {
    // Graphics thread handshake.
    A_GFX_START_Q = 0x80060B00,     // OSMesgQueue: a frame is ready (gfx_sync -> gfx thread)
    A_GFX_DONE_Q = 0x80060B20,      // OSMesgQueue: the caller may go on (gfx thread -> gfx_sync)
    A_GFX_FRAME = 0x80060B3C,       // u32: the frame record to draw, 0 for none
    A_SCHED_Q = 0x80060AA8,         // OSMesgQueue: scheduler messages (s16 type at +0)
    A_GFX_PARTS = 0x800619B4,       // s16: number of draw groups (nm_main_scene.cpp A_GROUP_COUNT)
    A_GFX_PART_TBL = 0x80061D40,    // u32[]: per draw group, its first record (+0 the kind, for gfx_task_submit)
    A_PRE_NMI = 0x80043612,         // s16: set to 1 on the reset button (pre-NMI)
    A_FB_0 = 0x8038F800,            // framebuffer 0 (0x38400 bytes)
    A_FB_1 = 0x803C7C00,            // framebuffer 1 (0x38400 bytes, ends at 0x80400000)
    // gfx_thread_main's frame: osCreateThread gives the thread stack top 0x80060AA0 (nm_main_boot.cpp), sp = top - 16,
    // then the prologue takes 64; the scheduler message is received into sp+16.
    GFX_THREAD_SP = 0x80060AA0 - 16 - 64,   // 0x80060A50
    A_GFX_MSG_SLOT = GFX_THREAD_SP + 16,    // 0x80060A60: OSMesg slot (the message is a pointer to an s16 type)

    // Sound / music.
    A_SND_PTR_A = 0x80062BF0,       // heap copy of ROM 0x016F32A0-0x016F6F10 (the config's pointer bank)
    A_SND_FX_A = 0x80062BF4,        // heap copy of ROM 0x01855F90-0x01858030 (the config's default fx bank)
    A_SND_PTR_B = 0x80062BF8,       // heap copy of ROM 0x01858030-0x0185EDB0 (pointer bank, waves at 0x0185EDB0)
    A_SND_FX_B = 0x80062BFC,        // heap copy of ROM 0x01965C50-0x01967410 (the music fx bank)
    A_SND_PTR_C = 0x80062C00,       // heap copy of ROM 0x01967410-0x01969880 (pointer bank, waves at 0x01969880)
    A_MUSIC_MASTER = 0x80062C04,    // s16: songs master volume (0, or (0-127) << 8 | 0xFF)
    A_SFX_MASTER = 0x80062C06,      // s16: effects master volume, same form
    A_MUSIC_HANDLE = 0x80043620,    // u32: handle of the playing music, 0 for none
    A_MUSIC_VOL = 0x80043624,       // s16: music volume (128 on a song start, 0-256)
    A_AUDIO_OFF = 0x80043626,       // s16: 1 once audio_stop_all ran (reset); every start / volume call is skipped

    // Archive.
    A_FILE_TBL = 0x80062C10,        // u32: heap copy of the ROM offset table (19459 words, bit 0 = packed)
    A_FILE_SIZES = 0x80062C14,      // u32: heap table of 19458 unpacked sizes
    ROM_FILE_TBL = 0x016C31D8,      // ROM: the offset table
    ROM_FILE_BASE = 0x001BD150,     // ROM: offsets are relative to this

    // Flash save. A page is 128 bytes: +0 s16 link (next page), +2 s16 id (top nibble flags; 0x4000 the root),
    // +4 u32 checksum, +8 data.
    A_SAVE_ROOT = 0x80062CA8,       // 128 bytes: the newest root page found (+8/+12 a 64-bit serial, +28/+30 pages)
    A_SAVE_RD = 0x80062DA8,         // 128 bytes: page read buffer
    A_SAVE_WR = 0x80062EA8,         // 128 bytes: page write buffer
    A_FLASH_MB = 0x80062FA8,        // OSIoMesg
    A_FLASH_Q = 0x80062FC8,         // OSMesgQueue
    A_FLASH_MSG = 0x80062FE0,       // OSMesg the flash queue's message lands in
    A_SAVE_FIRST = 0x80062FE4,      // s16: first (oldest) page in use
    A_SAVE_LAST = 0x80062FE6,       // s16: last (newest) page in use
    A_SAVE_CURSOR = 0x80062FE8,     // s16: next page to write
    A_SAVE_INDEX = 0x80062FF0,      // s16[320]: per page id, the first page found holding it (-1 none)
    A_SAVE_MAGIC_A = 0x80043630,    // "WWF2 AKI"
    A_SAVE_MAGIC_B = 0x80043638,    // "NO MERCY"
};

// Scheduler message types (libultra sched.h).
enum : s16 { SC_RETRACE = 1, SC_DONE = 2, SC_PRE_NMI = 4 };

// The reset-button case of the gfx thread's message switch (inline twice in the original): flag it, set the VI
// Y scale to 1.0, black the screen, stop all audio, and add 64 to the in-flight count so no task is sent again.
void gfx_pre_nmi(u32 &in_flight) {
    mem_w16(A_PRE_NMI, 1);
    in_flight += 64;
    osViSetYScale(1.0f);
    osViBlack(1);
    audio_stop_all();
}

// One scheduler message for the gfx thread: done -> one task fewer in flight, retrace -> one more retrace seen,
// pre-NMI -> gfx_pre_nmi. Other types are ignored.
void gfx_sched_msg(u32 &in_flight, u32 &retraces) {
    osRecvMesg(A_SCHED_Q, A_GFX_MSG_SLOT, 1);
    s16 type = mem_s16(mem_u32(A_GFX_MSG_SLOT));
    if (type == SC_DONE)
        in_flight--;
    else if (type < 3) {
        if (type == SC_RETRACE)
            retraces++;
    } else if (type == SC_PRE_NMI)
        gfx_pre_nmi(in_flight);
}

}  // namespace

// N64 0x80002FA4: builds and sends one task of `frame` (framebuffer `fb`) from draw group `part` on:
// dl = dl_frame_begin(frame, part == 0), the group's kind (*(u32 *)0x80061D40[part], read first),
// draw_group_emit(&dl, fb, part) for the first group not emitted, then gfx_task_submit(frame, dl, next >= the group
// count 0x800619B4, kind). Returns that next group.
s16 gfx_part_submit(u32 frame, s16 fb, s16 part) {
    u32 dl = dl_frame_begin(frame, part == 0);
    u32 word = mem_u32(mem_u32(A_GFX_PART_TBL + 4u * (u32)(s32)part));
    s16 next = draw_group_emit(&dl, fb, part);
    gfx_task_submit(frame, dl, !(next < mem_s16(A_GFX_PARTS)), (s16)word);
    return next;
}

// N64 0x80003044: clears the frame to draw (0x80060B3C). The original reads no arguments; a, b are kept from the
// existing callers' prototype.
void gfx_frame_clear(u32 a, u32 b) {
    (void)a;
    (void)b;
    mem_w32(A_GFX_FRAME, 0);
}

// N64 0x80003050: hands `frame` to the gfx thread (0x80060B3C) and waits until the thread has built its draw groups.
void gfx_sync(u32 frame) {
    mem_w32(A_GFX_FRAME, frame);
    osSendMesg(A_GFX_START_Q, 0, 1);
    osRecvMesg(A_GFX_DONE_Q, 0, 1);
}

// N64 0x80003094: gfx_sync with no frame (the thread only runs its handshake). Same code as gfx_sync_reset.
void gfx_sync_none() {
    mem_w32(A_GFX_FRAME, 0);
    osSendMesg(A_GFX_START_Q, 0, 1);
    osRecvMesg(A_GFX_DONE_Q, 0, 1);
}

// N64 0x800030D8: gfx_sync_reset.
void gfx_sync_end() { gfx_sync_reset(); }

// N64 0x800030F4: gfx_sync with no frame.
void gfx_sync_reset() {
    mem_w32(A_GFX_FRAME, 0);
    osSendMesg(A_GFX_START_Q, 0, 1);
    osRecvMesg(A_GFX_DONE_Q, 0, 1);
}

// N64 0x80003138: the graphics thread (entry argument unused; never returns). Each round: wait for gfx_sync; with a
// frame, set the DMA chunk size (dma_chunk_set(0)), point the frame's first word at the framebuffer to draw
// (alternating 0x8038F800 / 0x803C7C00) and run draw_groups_build(fb); release gfx_sync; wait for two retraces since the
// last frame (scheduler queue 0x80060AA8); with a frame, write back the D-cache, then send its tasks
// (gfx_part_submit), at most two in flight, until all are sent and done; flip fb. A pre-NMI message blacks the
// screen and stops audio (gfx_pre_nmi).
void gfx_thread_main(u32 arg) {
    (void)arg;
    u32 fb_toggle = 0;   // s7: which framebuffer the frame record gets
    u32 retraces = 2;    // s2: retraces seen since the last frame was sent
    u32 in_flight = 0;   // s0: tasks sent and not done (compared unsigned)
    u32 fb = 0;          // s4: framebuffer index passed to the builders
    mem_w32(A_GFX_MSG_SLOT, 0);   // sw zero, 16(sp)
    for (;;) {
        osRecvMesg(A_GFX_START_Q, 0, 1);
        u32 frame = mem_u32(A_GFX_FRAME);
        if (frame != 0) {
            dma_chunk_set(0);
            if (fb_toggle & 1)
                mem_w32(frame, A_FB_1);
            else
                mem_w32(frame, A_FB_0);
            fb_toggle ^= 1;
            draw_groups_build((s16)fb);
        }
        osSendMesg(A_GFX_DONE_Q, 0, 1);
        while (retraces < 2)
            gfx_sched_msg(in_flight, retraces);
        if (frame == 0)
            continue;
        func_800344C0();
        retraces = 0;
        s16 part = 0;   // s1
        do {
            while (part < mem_s16(A_GFX_PARTS) && in_flight < 2) {
                part = gfx_part_submit(frame, (s16)fb, part);
                in_flight++;
            }
            gfx_sched_msg(in_flight, retraces);
        } while (part < mem_s16(A_GFX_PARTS) || in_flight != 0);
        fb ^= 1;
    }
}

// N64 0x80003388: the register-restore epilogue of gfx_thread_main, split off as its own function; unreachable since
// the loop never exits. Nothing to do in C.
void gfx_thread_main_tail() {}

// N64 0x800033B8: zeroes both framebuffers, 0xE100 words each (0x803C7C00 first, then 0x8038F800).
void framebuffers_clear() {
    u32 p = A_FB_1;
    for (u32 i = 0; i < 0xE100; i++, p += 4)
        mem_w32(p, 0);
    p = A_FB_0;
    for (u32 i = 0; i < 0xE100; i++, p += 4)
        mem_w32(p, 0);
}

// N64 0x80003420: sound start-up. Copies five ROM blocks to the heap (0x80062BF0, BF8, BF4, C00, BFC, in that order),
// starts the music library (func_80026F60, by its arguments musConfig-like: 24 channels, the scheduler, priority 80,
// heap 0x800BD960 of 0x1C000, pointer bank 0x80062BF0 with waves at ROM 0x016F6F10, default fx bank 0x80062BF4,
// 256 updates, 28800 Hz, 2048 RSP commands, retrace 1, 60 DMA buffers of 512), sets both master volumes to 127, and
// sets up the two other pointer banks (waves following each in ROM) and their fx banks.
void audio_init() {
    struct Blk { u32 start, end, var; };
    static const Blk blks[5] = {
        {0x016F32A0, 0x016F6F10, A_SND_PTR_A},
        {0x01858030, 0x0185EDB0, A_SND_PTR_B},
        {0x01855F90, 0x01858030, A_SND_FX_A},
        {0x01967410, 0x01969880, A_SND_PTR_C},
        {0x01965C50, 0x01967410, A_SND_FX_B},
    };
    for (const Blk &b : blks) {
        u32 size = b.end - b.start;
        u32 p = heap_alloc(size);
        mem_w32(b.var, p);
        rom_dma(b.start, p, (s32)size);
    }
    // The config record on the original's stack (sp+16..sp+80). Words 9 (sp+52) and 16 (sp+80) are never written
    // there, so they hold whatever the caller's earlier calls left on the stack, and func_80026F60 reads both: cfg+64
    // is stored to 0x8009FDE4 and cfg+36 is passed to func_80027E54 (the fifo length in a libmus musConfig). The real
    // values need a save state at 0x800035BC; 0 here.
    u32 cfg[17] = {};
    cfg[0] = 0;
    cfg[1] = 24;
    cfg[2] = sched_get();
    cfg[3] = 80;
    cfg[4] = 0x800BD960;
    cfg[5] = 0x0001C000;
    cfg[6] = mem_u32(A_SND_PTR_A);
    cfg[7] = 0x016F6F10;
    cfg[8] = mem_u32(A_SND_FX_A);
    cfg[10] = 256;
    cfg[11] = 28800;
    cfg[12] = 2048;
    cfg[13] = 1;
    cfg[14] = 60;
    cfg[15] = 512;
    func_80026F60(cfg);
    music_master_volume_set(127);
    sfx_master_volume_set(127);
    func_80027AD8(mem_u32(A_SND_PTR_B), 0x0185EDB0);
    func_80027D50(mem_u32(A_SND_FX_A), mem_u32(A_SND_PTR_B));
    func_80027CA0(mem_u32(A_SND_FX_B));
    func_80027AD8(mem_u32(A_SND_PTR_C), 0x01969880);
    func_80027D50(mem_u32(A_SND_FX_B), mem_u32(A_SND_PTR_C));
}

// N64 0x80003644: starts sound effect n from the current fx bank (func_80027494); its handle, 0 once audio is off.
u32 sfx_start(s32 n) {
    if (mem_s16(A_AUDIO_OFF) != 0)
        return 0;
    return func_80027494((s16)n);
}

// N64 0x8000367C: sfx_start with volume, pan and two more settings (func_80027514; the last is the stack argument).
// Argument meanings are guessed from the music library's five-argument effect start.
u32 sfx_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio) {
    if (mem_s16(A_AUDIO_OFF) != 0)
        return 0;
    return func_80027514((s16)n, (s16)vol, (s16)pan, (s16)restart, (s16)prio);
}

// N64 0x800036DC: stops every song and effect (audio_voices_set(3, 0)), waits until nothing plays
// (func_800276F8(3)), and sets 0x80043626 so later starts and volume changes are skipped. Called on pre-NMI.
void audio_stop_all() {
    audio_voices_set(3, 0);
    while (func_800276F8(3) != 0) {
    }
    mem_w16(A_AUDIO_OFF, 1);
}

// N64 0x80003714: func_80029CC4(low 16 bits of a0 == 0), which stores that flag at 0x80052E70 (the library's
// mono flag: while it is set every pan is sent as 64, the centre; so a0 0 = mono, nonzero = stereo).
void main_80003714(s32 a0) { func_80029CC4(((u32)a0 << 16) == 0); }

// N64 0x80003734: 1 while any channel plays `handle` (func_8002782C counts them), else 0.
s32 sfx_is_playing(u32 handle) { return func_8002782C(handle) > 0; }

// N64 0x80003754: starts song record `song` (func_80027214) after stopping the current music, sets the music volume
// to 128; returns the music handle (0x80043620; the current one when song is 0, 0 once audio is off).
u32 music_song_start(u32 song) {
    if (mem_s16(A_AUDIO_OFF) != 0)
        return 0;
    if (song != 0) {
        music_stop(0);
        mem_w32(A_MUSIC_HANDLE, func_80027214(song));
        mem_w16(A_MUSIC_VOL, 128);
    }
    return mem_u32(A_MUSIC_HANDLE);
}

// N64 0x800037BC: stops the current music handle at `speed` (func_80027778), when there is one. The handle is kept.
void music_stop(s32 speed) {
    u32 h = mem_u32(A_MUSIC_HANDLE);
    if (h != 0)
        func_80027778(h, (s16)speed);
}

// N64 0x800037EC: music played as effect n of the music fx bank (0x80062BFC selected by func_80027D38) after stopping
// the current music; the handle goes to 0x80043620 and is returned (0 once audio is off). The volume is not reset.
u32 music_effect_start(s32 n) {
    if (mem_s16(A_AUDIO_OFF) != 0)
        return 0;
    music_stop(0);
    func_80027D38(mem_u32(A_SND_FX_B));
    u32 h = func_80027494((s16)n);
    mem_w32(A_MUSIC_HANDLE, h);
    return h;
}

// N64 0x80003848: music_effect_start with the five-argument start (func_80027514); also stores vol as the music
// volume (0x80043624, low 16 bits).
u32 music_effect_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio) {
    if (mem_s16(A_AUDIO_OFF) != 0)
        return 0;
    music_stop(0);
    func_80027D38(mem_u32(A_SND_FX_B));
    u32 h = func_80027514((s16)n, (s16)vol, (s16)pan, (s16)restart, (s16)prio);
    mem_w32(A_MUSIC_HANDLE, h);
    mem_w16(A_MUSIC_VOL, (u16)vol);
    return h;
}

// N64 0x8000390C: 1 while the music handle still plays; otherwise clears the handle and returns 0.
s32 music_is_playing() {
    if (func_8002782C(mem_u32(A_MUSIC_HANDLE)) != 0)
        return 1;
    mem_w32(A_MUSIC_HANDLE, 0);
    return 0;
}

// N64 0x80003944: songs master volume from the low byte of v (signed; negative ignored): v << 8, | 0xFF unless 0,
// stored at 0x80062C04 and passed as func_800271E8(2, that). Skipped once audio is off.
void music_master_volume_set(s32 v) {
    if (mem_s16(A_AUDIO_OFF) != 0)
        return;
    s32 b = (s8)v;
    if (b < 0)
        return;
    s32 w = b << 8;
    mem_w16(A_MUSIC_MASTER, (u16)w);
    if (w != 0)
        mem_w16(A_MUSIC_MASTER, (u16)(w | 0xFF));
    func_800271E8(2, mem_s16(A_MUSIC_MASTER));
}

// N64 0x8000399C: the songs master volume as set (0x80062C04 >> 8, signed).
s32 music_master_volume_get() { return (s32)mem_s16(A_MUSIC_MASTER) >> 8; }

// N64 0x800039B0: the music volume (0x80043624).
s32 music_volume_get() { return mem_s16(A_MUSIC_VOL); }

// N64 0x800039BC: sets the music volume (0x80043624) and the handle's volume (func_80027884) when it changes. vol
// above 256 is 256. vol <= 0 first stores 256 and then sets 0, so the handle always gets the 0. Skipped once audio
// is off.
void music_volume_set(s32 vol) {
    if (mem_s16(A_AUDIO_OFF) != 0)
        return;
    s32 v = vol;
    if ((s16)vol <= 0) {
        mem_w16(A_MUSIC_VOL, 256);
        v = 0;
    } else if (!((s16)vol < 257)) {
        v = 256;
    }
    if ((s16)v == mem_s16(A_MUSIC_VOL))
        return;
    u32 h = mem_u32(A_MUSIC_HANDLE);
    mem_w16(A_MUSIC_VOL, (u16)v);
    func_80027884(h, (s16)v);
}

// N64 0x80003A38: the effects master volume, as music_master_volume_set (0x80062C06, func_800271E8(1, ...)).
void sfx_master_volume_set(s32 v) {
    if (mem_s16(A_AUDIO_OFF) != 0)
        return;
    s32 b = (s8)v;
    if (b < 0)
        return;
    s32 w = b << 8;
    mem_w16(A_SFX_MASTER, (u16)w);
    if (w != 0)
        mem_w16(A_SFX_MASTER, (u16)(w | 0xFF));
    func_800271E8(1, mem_s16(A_SFX_MASTER));
}

// N64 0x80003A90: the effects master volume as set (0x80062C06 >> 8, signed).
s32 sfx_master_volume_get() { return (s32)mem_s16(A_SFX_MASTER) >> 8; }

// N64 0x80003AB0: loads the archive offset table (ROM 0x016C31D8, 0x1300C bytes) to the heap (0x80062C10) and builds
// the unpacked-size table (0x80062C14, 19458 words): for each file, a packed one (bit 0 of its offset) reads its
// size from the first word of its data in ROM (through a 4-byte heap buffer), a raw one is the next offset minus
// its own. Offsets are relative to ROM 0x1BD150 with bit 0 cleared.
void file_table_init() {
    u32 tbl = heap_alloc(0x1300C);
    mem_w32(A_FILE_TBL, tbl);
    rom_dma(ROM_FILE_TBL, tbl, 0x1300C);
    mem_w32(A_FILE_SIZES, heap_alloc(0x13008));
    u32 tmp = heap_alloc(4);
    u32 p = mem_u32(A_FILE_TBL);
    u32 off = 0;
    for (u32 i = 0; i < 19458; i++, off += 4) {
        u32 a = mem_u32(p);
        p += 4;
        u32 b = mem_u32(p);
        u32 start = (a & ~1u) + ROM_FILE_BASE;
        u32 end = (b & ~1u) + ROM_FILE_BASE;
        u32 size;
        if (a & 1) {
            rom_dma(start, tmp, 4);
            size = mem_u32(tmp);
        } else {
            size = end - start;
        }
        mem_w32(off + mem_u32(A_FILE_SIZES), size);
    }
    heap_free(tmp);
}

// N64 0x80003C94: reads archive file `id` into `dest`. file_lookup gives (ROM start, end, unpacked size, packed
// length); a packed file goes through a heap buffer of its packed length and lzss_decode (an allocation failure
// zeroes the record and reads nothing); a raw file is read straight to dest at its unpacked size. The record is
// copied to `info` (the caller's stack in the original), which is returned.
u32 *file_read(u32 *info, u16 id, u32 dest) {
    u32 rec[4];
    file_lookup(rec, id);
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

// N64 0x80003D64: LZSS unpacker (4096-byte window, matches of 3-18 bytes). src: s32 output size, then the stream:
// a flag byte per 8 items, bit set = a literal byte, clear = two bytes, a 12-bit window position (low byte, high
// nibble of the second byte; stored 18 behind) and length - 3 (low nibble). Window positions before the output start
// give 0. The first min(size, 4096) output bytes are zeroed first.
void lzss_decode(u32 src, u32 dst) {
    s32 size = mem_s32(src);
    src += 4;
    s32 n = size < 4096 ? size : 4096;
    if (n > 0) {
        u32 end = n + dst;
        u32 q = dst;
        mem_w8(q, 0);
        for (q++; (s32)q < (s32)end; q++)
            mem_w8(q, 0);
    }
    u32 flags = 0;
    if (size <= 0)
        return;
    s32 out = 0;
    u32 w = dst;
    do {
        flags >>= 1;
        if (!(flags & 0x100))
            flags = mem_u8(src++) | 0xFF00;
        if (flags & 1) {
            mem_w8(w, mem_u8(src++));
            out++;
            w++;
        } else {
            s32 pos = mem_u8(src++);
            s32 b = mem_u8(src);
            pos |= (b & 0xF0) << 4;
            s32 len = (b & 0xF) + 2;
            s32 rel = ((pos + 18) & 0xFFF) - (out & 0xFFF);
            src++;
            if (rel >= 0)
                rel -= 4096;
            if (!(len < 0)) {
                u32 q = out + dst;
                s32 k = 0;
                do {
                    s32 at = out + rel;
                    if (at < 0)
                        mem_w8(q, 0);
                    else
                        mem_w8(q, mem_u8(dst + at));
                    q++;
                    w++;
                    k++;
                    out++;
                } while (!(len < k));
            }
        }
    } while (out < size);
}

// N64 0x80003E90: the Flash sector (0-7, 128 pages each) of a page: (page & 0x3FF) >> 7.
s32 save_page_sector(s16 page) { return (s32)(((u32)page & 0x3FF) >> 7); }

// N64 0x80003EA4: the first page of a sector: (sector & 7) << 7.
s32 save_sector_page(s16 sector) { return ((s32)sector & 7) << 7; }

// N64 0x80003EB0: sectors from from's to to's, counted forward around the 8 sectors (0-7).
s16 save_sector_distance(s16 from, s16 to) {
    s32 a = save_page_sector(from);
    s32 b = save_page_sector(to);
    if ((s16)b < (s16)a)
        b += 8;
    return (s16)(b - a);
}

// N64 0x80003F18: sets the first page in use (0x80062FE4).
void save_page_first_set(s16 page) { mem_w16(A_SAVE_FIRST, (u16)page); }

// N64 0x80003F24: sets the last page in use (0x80062FE6).
void save_page_last_set(s16 page) { mem_w16(A_SAVE_LAST, (u16)page); }

// N64 0x80003F30: sets the next page to write (0x80062FE8).
void save_page_cursor_set(s16 page) { mem_w16(A_SAVE_CURSOR, (u16)page); }

// N64 0x80003F3C: moves the write cursor to the start of the sector after the last page's (wrapping 7 -> 0);
// returns it.
s16 save_cursor_next_sector() {
    s32 s = save_page_sector(mem_s16(A_SAVE_LAST));
    s32 p = save_sector_page((s16)(s + 1));
    mem_w16(A_SAVE_CURSOR, (u16)p);
    return (s16)p;
}

// N64 0x80003F84: takes the next page to write and advances the cursor (back to 0 at 1022). -1 when the cursor
// is at the start of the sector holding the first page in use (writing on would overwrite it).
s16 save_page_next() {
    u16 c = mem_u16(A_SAVE_CURSOR);
    if ((c & 0x7F) == 0) {
        s32 a = save_page_sector((s16)c);
        s32 b = save_page_sector(mem_s16(A_SAVE_FIRST));
        if ((s16)a == (s16)b)
            return -1;
    }
    u16 cur = mem_u16(A_SAVE_CURSOR);
    u16 nxt = (u16)(cur + 1);
    mem_w16(A_SAVE_CURSOR, nxt);
    if (!((s16)nxt < 1022))
        mem_w16(A_SAVE_CURSOR, 0);
    return (s16)cur;
}

// N64 0x8000401C: a 128-byte page's checksum: ~0 xor its 32 words, with the checksum word (+4) taken as 0 (it is
// zeroed during the sum and put back).
u32 save_page_checksum(u32 page) {
    u32 keep = mem_u32(page + 4);
    u32 sum = 0xFFFFFFFF;
    mem_w32(page + 4, 0);
    u32 p = page;
    for (u32 i = 0; i < 32; i++, p += 4)
        sum ^= mem_u32(p);
    mem_w32(page + 4, keep);
    return sum;
}

// N64 0x80004054: writes the write buffer (0x80062EA8) to Flash page `page` (below 1022): checksum into +4, cache
// writeback, load the Flash buffer (retried until accepted), wait, program the page, then read it back
// (save_page_read) and compare all 128 bytes. 0 when it verified, -1 otherwise.
s32 save_page_write(s32 page) {
    s32 r = -1;
    if (!((u16)page < 1022))
        return r;
    mem_w32(A_SAVE_WR + 4, save_page_checksum(A_SAVE_WR));
    func_80034440(A_SAVE_WR, 128);
    while (osFlashWriteBuffer(A_FLASH_MB, 0, A_SAVE_WR, A_FLASH_Q) != 0) {
    }
    osRecvMesg(A_FLASH_Q, A_FLASH_MSG, 1);
    s16 pg = (s16)page;
    if (osFlashWriteArray((u32)(s32)pg) != 0)
        return r;
    if (save_page_read(pg) != 0)
        return r;
    s32 diff = func_80036600(A_SAVE_WR, A_SAVE_RD, 128);
    r &= -(s32)(diff != 0);
    return r;
}

// N64 0x80004148: reads Flash page `page` (below 1022) into the read buffer 0x80062DA8, up to 8 tries, until its
// checksum matches its +4 word: 0 then, -1 otherwise. Each try invalidates the cache, starts the read (retried until
// accepted) and waits.
s32 save_page_read(s32 page) {
    s32 r = -1;
    if (!((u16)page < 1022))
        return r;
    s16 tries = 0;
    do {
        func_80034310(A_SAVE_RD, 128);
        while (osFlashReadArray(A_FLASH_MB, 0, (u32)(s32)(s16)page, A_SAVE_RD, 1, A_FLASH_Q) != 0) {
        }
        osRecvMesg(A_FLASH_Q, A_FLASH_MSG, 1);
        if (save_page_checksum(A_SAVE_RD) == mem_u32(A_SAVE_RD + 4))
            return 0;
        tries++;
    } while (tries < 8);
    return r;
}

// N64 0x8000423C: from the root page (0x80062CA8): first page = root +28, last = root +30, cursor = last + 1; clears
// the page index (0x80062FF0, 320 s16 to -1). With a serial (root +8 / +12, 64-bit) of at least 2, walks the page
// chain from root +0: reads each page; stops at a read failure, a page whose id has any of bits 12-15, or a page
// linking to itself; records each page in index[id] if that is still free. Returns the last read's result (0 = the
// chain ended at a self link or at a page whose id has any of bits 12-15 set), -1 with no serial.
s32 save_index_build() {
    save_page_first_set(mem_s16(A_SAVE_ROOT + 28));
    save_page_last_set(mem_s16(A_SAVE_ROOT + 30));
    s32 r = -1;
    save_page_cursor_set((s16)(mem_u16(A_SAVE_ROOT + 30) + 1));
    for (u32 i = 0; i < 320; i++)
        mem_w16(A_SAVE_INDEX + 2 * i, 0xFFFF);
    if (mem_u32(A_SAVE_ROOT + 8) == 0 && mem_u32(A_SAVE_ROOT + 12) < 2)
        return r;
    u16 link = mem_u16(A_SAVE_ROOT);
    for (;;) {
        s16 pg = (s16)link;
        r = save_page_read(pg);
        s16 id = mem_s16(A_SAVE_RD + 2);
        if (id & 0xF000)
            return r;
        if (mem_s16(A_SAVE_RD) == pg)
            return r;
        // No bound check against the 320 entries beyond the 0xF000 test (ids up to 4095).
        u32 slot = A_SAVE_INDEX + (u32)((s32)id << 1);
        if (mem_s16(slot) < 0)
            mem_w16(slot, link);
        link = mem_u16(A_SAVE_RD);
        if (r != 0)
            return r;
    }
}

// N64 0x80004368: 0 when a page's header (hdr = page + 8) carries the game's mark: hdr+16 == 0x00080721, hdr+8..15
// == "WWF2 AKI" (0x80043630), hdr+24..31 == "NO MERCY" (0x80043638); else -1.
s32 save_header_check(u32 hdr) {
    if (mem_u32(hdr + 16) != 0x00080721)
        return -1;
    for (u32 i = 0; i < 8; i++) {
        if (mem_u8(hdr + 8 + i) != mem_u8(A_SAVE_MAGIC_A + i))
            return -1;
        if (mem_u8(hdr + 24 + i) != mem_u8(A_SAVE_MAGIC_B + i))
            return -1;
    }
    return 0;
}

// N64 0x800043D0: clears the root (0x80062CA8) and scans Flash pages 0-1021 for root pages (read OK, the game's
// header mark, id 0x4000), keeping the one with the highest 64-bit serial (+8 high, +12 low; unsigned) in the root.
// 0 when one was found, -1 otherwise.
s32 save_root_find() {
    s32 r = -1;
    mem_zero(A_SAVE_ROOT, 128u);
    for (s16 pg = 0; pg < 1022; pg++) {
        if (save_page_read(pg) != 0)
            continue;
        if (save_header_check(A_SAVE_RD + 8) != 0)
            continue;
        if (mem_s16(A_SAVE_RD + 2) != 0x4000)
            continue;
        u32 hi = mem_u32(A_SAVE_RD + 8);
        u32 cur_hi = mem_u32(A_SAVE_ROOT + 8);
        if (!(cur_hi < hi)) {
            if (hi != cur_hi)
                continue;
            if (!(mem_u32(A_SAVE_ROOT + 12) < mem_u32(A_SAVE_RD + 12)))
                continue;
        }
        mem_copy(A_SAVE_RD, A_SAVE_ROOT, 128u);
        r = 0;
    }
    return r;
}

}  // namespace nm
