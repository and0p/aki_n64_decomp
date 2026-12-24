// wt_main_gfx_audio.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_gfx_audio.cpp; checked
// against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x800033A0: hands `frame` to the graphics thread (0x80040FFC) and waits until the thread has taken it.
// No Mercy: gfx_sync (0x80003050). No difference found.
void gfx_sync(u32 frame) {
    mem_w32(0x80040FFC, frame);           // the frame handed to the gfx thread (No Mercy's A_GFX_FRAME)
    osSendMesg(0x80040FC0, 0, 1);         // the gfx thread's start queue (OS_MESG_BLOCK)
    osRecvMesg(0x80040FE0, 0, 1);         // its done queue
}

// N64 0x800033E8: gfx_sync with no frame: clears 0x80040FFC and does the start / done handshake.
// No Mercy: gfx_sync_reset (0x800030F4). No difference found.
void gfx_sync_reset() {
    mem_w32(0x80040FFC, 0);
    osSendMesg(0x80040FC0, 0, 1);
    osRecvMesg(0x80040FE0, 0, 1);
}

// N64 0x80003430: gfx_sync_reset wrapper.
// No Mercy: gfx_sync_end (0x800030D8). No difference found.
void gfx_sync_end() {
    gfx_sync_reset();
}

// N64 0x80004E8C: LZSS unpacker (4096-byte window, matches of 3-18 bytes). src: u32 output size, then the stream:
// a flag byte per 8 items (LSB first), bit set = a literal byte, clear = two bytes: a 12-bit window position (low
// byte, high nibble of the second byte; stored 18 behind, i.e. the window starts at 0xFEE) and length - 3 (low
// nibble). Window positions before the output start give 0. The first min(size, 4096) output bytes are zeroed first.
// No Mercy: lzss_decode (0x80003D64). The size is unsigned here: min(size, 4096) and the end test (sltu) compare
// unsigned, where No Mercy's compare signed.
// Revenge: lzss_decode (0x800037F4).
void lzss_decode(u32 src, u32 dst) {
    u32 size = mem_u32(src);
    src += 4;
    u32 clear = size < 4096u ? size : 4096u;
    for (s32 i = 0; i < (s32)clear; i++)  // blez: signed
        mem_w8(dst + (u32)i, 0);
    if (size == 0)
        return;
    u32 out = 0;    // v1: bytes written
    u32 flags = 0;  // a3: u16 flag shifter, bit 8 set while flag bits remain
    do {
        flags = (flags >> 1) & 0xFFFF;
        if (!(flags & 0x100)) {
            flags = (mem_u8(src) | 0xFF00u) & 0xFFFF;
            src++;
        }
        if (flags & 1) {
            mem_w8(dst + out, mem_u8(src));
            src++;
            out++;
        } else {
            u32 lo = mem_u8(src);
            u32 hi = mem_u8(src + 1);
            src += 2;
            s32 pos = (s32)((lo | ((hi & 0xF0) << 4)) + 18);
            s32 rel = (s32)((u32)pos & 0xFFF) - (s32)(out & 0xFFF);
            s32 len = (s32)(hi & 0xF) + 2;  // copies len + 1 bytes
            if (!(rel < 0))
                rel -= 4096;
            if (!(len < 0)) {
                s32 at = (s32)out + rel;  // t3, tested signed
                for (s32 k = 0; k != len + 1; k++) {
                    if (at < 0)
                        mem_w8(dst + out, 0);
                    else
                        mem_w8(dst + out, mem_u8(dst + (u32)at));
                    out++;
                    at++;
                }
            }
        }
    } while (out < size);
}

// N64 0x80003BBC: returns the s16 at 0x8002D2D0 (the full volume that music_volume_apply scales by the music volume and
// voice_init gives a new voice).
s16 audio_base_volume_get() {
    return mem_s16(0x8002D2D0);
}

// N64 0x80003D00: starts song `song`: returns -1 when it is not below the song table's count, otherwise records it
// as the current song (0x8002D2C0) and returns it.
// - The song table is *0x80044F2C: +2 s16 count, then 8-byte entries from +4 (+0 ROM address, +4 length).
// - DMAs the song (length rounded up to even) to the sequence buffer *0x800450D0, makes it the compressed sequence
//   at 0x80044FD8 (alCSeqNew), sets it on the sequence player 0x80044F58 (alCSPSetSeq), applies the music volume
//   (music_volume_apply) and plays it (alCSPPlay).
// - When the last song (0x8002D378) is not -1, clears the word 0x8002D2E0; then the last song = this one.
// Revenge: music_song_start (0x8000337C). Medium confidence.
s32 music_song_start(s32 song) {
    u32 table = mem_u32(0x80044F2C);  // the song table
    if (!(song < (s32)mem_s16(table + 2)))
        return -1;
    mem_w32(0x8002D2C0, (u32)song);  // the current song
    u32 entry = table + 8u * (u32)song;
    s32 len = mem_s32(entry + 8);
    u32 rom = mem_u32(entry + 4);
    if (len & 1)
        len = len + 1;
    rom_dma(rom, mem_u32(0x800450D0), len);  // into the sequence buffer
    func_80015A3C(0x80044FD8, mem_u32(0x800450D0));  // alCSeqNew(sequence, buffer)
    func_80015FA0(0x80044F58, 0x80044FD8);           // alCSPSetSeq(sequence player, sequence)
    music_volume_apply();
    func_80015FE0(0x80044F58);  // alCSPPlay
    if (mem_s32(0x8002D378) != -1)  // the last song started
        mem_w32(0x8002D2E0, 0);     // count of audio output underruns (0x800048E4)
    s32 cur = mem_s32(0x8002D2C0);
    mem_w32(0x8002D378, (u32)cur);
    return cur;
}

// N64 0x80003DD0: stops the music: when the sequence player at 0x80044F58 is playing (alCSPGetState == 1), stops
// it (alCSPStop).
// Revenge: music_stop (0x800033C0). Medium confidence.
void music_stop() {
    if (func_80016010(0x80044F58) == 1)
        func_80016020(0x80044F58);
}

// N64 0x80003E08: returns the sequence player's state (alCSPGetState on 0x80044F58; 1 = playing).
// Revenge: music_songs_playing (0x800033F8). Medium confidence.
s32 music_seq_state() {
    return func_80016010(0x80044F58);
}

// N64 0x80003E2C: sets the music volume (s8 at 0x8002D2D4) when volume is not negative and applies it
// (music_volume_apply); a negative volume does nothing.
// Revenge: music_master_volume_set (0x80003418).
void music_volume_set(s8 volume) {
    if (volume >= 0) {
        mem_w8(0x8002D2D4, (u8)volume);  // s8: music volume
        music_volume_apply();
    }
}

// N64 0x8000441C: sets the master sound volume (s8 at 0x8002D2D8, read by voice_params_apply) when value is not
// negative.
// Revenge: nullsub_1 (0x80003478). Medium confidence.
void sfx_master_volume_set(s8 value) {
    if (value >= 0)
        mem_w8(0x8002D2D8, (u8)value);  // s8: master sound volume
}

// N64 0x80003E6C: applies the music volume: sets the sequence player 0x80044F58's volume (alCSPSetVol) to
// (s16 0x8002D2D0 & 0x7FFF) x music volume (s8 0x8002D2D4) / 160.
void music_volume_apply() {
    u32 full = (u32)(mem_s16(0x8002D2D0) & 0x7FFF);
    s32 vol = (s32)mem_s8(0x8002D2D4);  // music volume
    // multu, low word; then a signed div by the constant 160 (no divide checks in the asm)
    s32 scaled = (s32)(full * (u32)vol);
    func_80016050(0x80044F58, (s16)(scaled / 160));
}
}  // namespace wt
