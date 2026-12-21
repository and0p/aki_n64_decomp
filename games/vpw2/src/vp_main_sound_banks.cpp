// vp_main_sound_banks.cpp: the two extra sound banks VPW2 loads for a match (HUD and tag sounds, wrestler voices): load, free and play.
// No No Mercy counterpart file.
// See README.md. Checked against the machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x80016478: a voice id for slot `slot`'s wrestler from profile_voice_ids of its roster name (0x8007F430): kind 0
// the low byte (0 when >= 63), else the high byte + 63 (0 when the byte is 0 or >= 63).
s16 wrestler_voice_id(s16 slot, s16 kind) {
    u32 pair = profile_voice_ids(mem_s16(0x8007F430 + 2 * slot));  // s16[4]: roster name id
    u32 v;
    if (kind == 0) {
        v = pair & 0xFF;
        if (v >= 63)
            v = 0;
    } else {
        v = (pair >> 8) & 0xFF;
        if (v >= 63)
            v = 0;
        else if (v != 0)
            v += 63;
    }
    return (s16)v;
}

// N64 0x80016B54: loads the first extra sound bank once (s16 0x80040882 0 -> 1; nothing if already loaded): the
// pointer bank ROM 0x01E487B0-0x01E49FB0 (0x1800 bytes) into a heap buffer kept at 0x8007FA40, the effect bank ROM
// 0x01E47EF0-0x01E487B0 (0x8C0 bytes) into one kept at 0x8007FA3C; then the music library's effect bank init, the
// pointer bank init (wave bank at ROM 0x01E49FB0) and the link of the effect bank to its pointer bank.
// No heap_alloc result is checked.
void sfx_bank1_load() {
    if (mem_s16(0x80040882) != 0)  // s16: bank 1 loaded
        return;
    u32 len = 0x01E49FB0u - 0x01E487B0u;
    u32 buf = heap_alloc(len);
    mem_w32(0x8007FA40, buf);  // u32: bank 1 pointer bank
    rom_dma(0x01E487B0, buf, (s32)len);
    len = 0x01E487B0u - 0x01E47EF0u;
    buf = heap_alloc(len);
    mem_w32(0x8007FA3C, buf);  // u32: bank 1 effect bank
    rom_dma(0x01E47EF0, buf, (s32)len);
    func_800243D0(mem_u32(0x8007FA3C));
    func_80024208(mem_u32(0x8007FA40), 0x01E49FB0);
    func_80024480(mem_u32(0x8007FA3C), mem_u32(0x8007FA40));
    mem_w16(0x80040882, 1);
}

// N64 0x80016C2C: frees the first extra sound bank (s16 0x80040882 1 -> 0; nothing unless it is 1): stops its
// sound (sfx_bank1_play(0x6000)), frees both buffers and clears their words.
void sfx_bank1_free() {
    if (mem_s16(0x80040882) != 1)
        return;
    sfx_bank1_play(0x6000);
    heap_free(mem_u32(0x8007FA40));
    mem_w32(0x8007FA40, 0);
    heap_free(mem_u32(0x8007FA3C));
    mem_w32(0x8007FA3C, 0);
    mem_w16(0x80040882, 0);
}

// N64 0x80016C88: plays sound `id` (0-35) from the first extra sound bank, one at a time; returns the id playing
// (s16 0x800408A0, -1 none). Only while the bank is loaded (0x80040882 == 1).
// - A finished sound clears the id (-1) and the handle (0x8004089C).
// - id -1: nothing more.
// - id & 0x4000: the id becomes -1 (a stop request), else id &= 0x9FFF; with 0x2000 or 0x4000 set and the id not the
//   one playing, the playing one is stopped (func_80023EA8(handle, 0)) and cleared.
// - Nothing playing and the id below 36: id kept, the bank selected (func_80024468) and the effect started
//   (func_80023C44(id, 255, 128, 0, -1)); its handle kept.
s16 sfx_bank1_play(s16 id) {
    s32 n = id;  // s0
    if (mem_s16(0x80040882) == 1) {
        if (mem_s16(0x800408A0) != -1) {  // s16: the bank-1 sound playing
            if (func_80023F5C(mem_u32(0x8004089C)) == 0) {  // u32: its handle
                mem_w16(0x800408A0, 0xFFFF);
                mem_w32(0x8004089C, 0);
            }
        }
        if ((s16)n != -1) {
            u32 flags = (u32)n & 0x6000;
            if (n & 0x4000)
                n = -1;
            else
                n = (s32)((u32)n & 0x9FFF);
            if (flags != 0 && (s16)n != mem_s16(0x800408A0)) {
                func_80023EA8(mem_u32(0x8004089C), 0);
                mem_w16(0x800408A0, 0xFFFF);
                mem_w32(0x8004089C, 0);
            }
            s32 playing = mem_s16(0x800408A0);  // s1
            if (playing == -1 && (u16)n < 36) {
                u32 bank = mem_u32(0x8007FA3C);
                mem_w16(0x800408A0, (u16)n);
                func_80024468(bank);
                mem_w32(0x8004089C, func_80023C44((s16)n, 255, 128, 0, (s16)playing));
            }
        }
    }
    return mem_s16(0x800408A0);
}

// N64 0x80016DC4: loads the second and third extra sound banks once (s16 0x80040884 0 -> 1); returns 0x80040884.
// - Four heap buffers: pointer bank A (ROM 0x01E90700-0x01E930D0, 0x29D0 bytes) at 0x8007FA48, effect bank A
//   (0x01E90030-0x01E90700, 0x6D0) at 0x8007FA44, pointer bank B (0x01EDCAE0-0x01EDF4B0, 0x29D0) at 0x8007FA50,
//   effect bank B (0x01EDC410-0x01EDCAE0, 0x6D0) at 0x8007FA4C.
// - All four allocated: each read from ROM. Else voice_banks_free frees what was allocated (0x80040884 back to 0).
// - Still loaded: for A then B, the effect bank init, the pointer bank init (wave bank at ROM 0x01E930D0 /
//   0x01EDF4B0) and the link of the effect bank to its pointer bank.
s16 voice_banks_load() {
    if (mem_s16(0x80040884) != 0)  // s16: banks 2 / 3 loaded
        return mem_s16(0x80040884);
    const u32 rom_pa = 0x01E90700, len_pa = 0x01E930D0u - 0x01E90700u;  // s7, s3
    mem_w16(0x80040884, 1);
    mem_w32(0x8007FA48, heap_alloc(len_pa));  // u32: pointer bank A
    const u32 rom_fa = 0x01E90030, len_fa = 0x01E90700u - 0x01E90030u;  // s6, s2
    mem_w32(0x8007FA44, heap_alloc(len_fa));  // u32: effect bank A
    const u32 rom_pb = 0x01EDCAE0, len_pb = 0x01EDF4B0u - 0x01EDCAE0u;  // s5, s1
    mem_w32(0x8007FA50, heap_alloc(len_pb));  // u32: pointer bank B
    const u32 rom_fb = 0x01EDC410, len_fb = 0x01EDCAE0u - 0x01EDC410u;  // s4, s0
    u32 fb = heap_alloc(len_fb);
    mem_w32(0x8007FA4C, fb);  // u32: effect bank B
    u32 pa = mem_u32(0x8007FA48);
    if (pa != 0 && mem_u32(0x8007FA44) != 0 && mem_u32(0x8007FA50) != 0 && fb != 0) {
        rom_dma(rom_pa, pa, (s32)len_pa);
        rom_dma(rom_fa, mem_u32(0x8007FA44), (s32)len_fa);
        rom_dma(rom_pb, mem_u32(0x8007FA50), (s32)len_pb);
        rom_dma(rom_fb, mem_u32(0x8007FA4C), (s32)len_fb);
    } else {
        voice_banks_free();
    }
    if (mem_s16(0x80040884) == 0)
        return 0;
    func_800243D0(mem_u32(0x8007FA44));
    func_80024208(mem_u32(0x8007FA48), 0x01E930D0);
    func_80024480(mem_u32(0x8007FA44), mem_u32(0x8007FA48));
    func_800243D0(mem_u32(0x8007FA4C));
    func_80024208(mem_u32(0x8007FA50), 0x01EDF4B0);
    func_80024480(mem_u32(0x8007FA4C), mem_u32(0x8007FA50));
    return mem_s16(0x80040884);
}

// N64 0x80016FCC: frees the second and third extra sound banks (s16 0x80040884 -> 0; nothing while it is 0): stops
// their sound (voice_play(0x6000)), then frees each of the four buffers that is set (0x8007FA48, 0x8007FA44,
// 0x8007FA50, 0x8007FA4C) and clears its word.
void voice_banks_free() {
    if (mem_s16(0x80040884) == 0)
        return;
    voice_play(0x6000);
    if (mem_u32(0x8007FA48) != 0) {
        heap_free(mem_u32(0x8007FA48));
        mem_w32(0x8007FA48, 0);
    }
    if (mem_u32(0x8007FA44) != 0) {
        heap_free(mem_u32(0x8007FA44));
        mem_w32(0x8007FA44, 0);
    }
    if (mem_u32(0x8007FA50) != 0) {
        heap_free(mem_u32(0x8007FA50));
        mem_w32(0x8007FA50, 0);
    }
    if (mem_u32(0x8007FA4C) != 0) {
        heap_free(mem_u32(0x8007FA4C));
        mem_w32(0x8007FA4C, 0);
    }
    mem_w16(0x80040884, 0);
}

// N64 0x8001707C: plays voice `id` (1-179) from the second / third extra sound banks, one at a time; returns the
// voice playing (s16 0x800408A8, -1 none; kept as id - 1). Only while those banks are loaded (0x80040884).
// - A non-negative id is taken as id - 1.
// - A finished voice clears the number (-1) and the handle (0x800408A4).
// - -1: nothing more.
// - & 0x4000: the number becomes -1 (a stop request), else &= 0x9FFF; with 0x2000 or 0x4000 set and the number not
//   the one playing, the playing one is stopped (func_80023EA8(handle, 0)) and cleared.
// - Nothing playing and the number below 179: kept; numbers 0-62 from effect bank A (0x8007FA44), 63+ as number - 63
//   from effect bank B (0x8007FA4C): the bank selected (func_80024468) and the effect started
//   (func_80023C44(n, 128, 128, 0, -1)); its handle kept.
s16 voice_play(s16 id) {
    s32 n = id;  // s0
    if ((s16)id >= 0)
        n = id - 1;
    if (mem_s16(0x80040884) != 0) {
        if (mem_s16(0x800408A8) != -1) {  // s16: the bank-2/3 voice playing
            if (func_80023F5C(mem_u32(0x800408A4)) == 0) {  // u32: its handle
                mem_w16(0x800408A8, 0xFFFF);
                mem_w32(0x800408A4, 0);
            }
        }
        if ((s16)n != -1) {
            u32 flags = (u32)n & 0x6000;
            if (n & 0x4000)
                n = -1;
            else
                n = (s32)((u32)n & 0x9FFF);
            if (flags != 0 && (s16)n != mem_s16(0x800408A8)) {
                func_80023EA8(mem_u32(0x800408A4), 0);
                mem_w16(0x800408A8, 0xFFFF);
                mem_w32(0x800408A4, 0);
            }
            if (mem_s16(0x800408A8) == -1 && (u16)n < 179) {
                mem_w16(0x800408A8, (u16)n);
                u32 bank;
                if ((s16)n < 63) {
                    bank = mem_u32(0x8007FA44);  // effect bank A
                } else {
                    n = n - 63;
                    bank = mem_u32(0x8007FA4C);  // effect bank B
                }
                func_80024468(bank);
                mem_w32(0x800408A4, func_80023C44((s16)n, 128, 128, 0, -1));
            }
        }
    }
    return mem_s16(0x800408A8);
}
}  // namespace vpw2
