// vp_main_appearance.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_appearance.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x8001BC88: recolours band `band` (16 colours) of part `part`'s palette (part record 0x800A0740 + 1300 x slot
// + 52 x part, +36 the palette) with the layer entry's two colours (`layer` +2 / +3, s8). Loads the ramps (file 3664)
// into 0x800800F0 first when 0x80046BC4 is set, and clears it. For colour i (0, 1) > 0: each band entry whose key
// (entry + 16) is >= 2 and lies only in mask u16 0x80046BBC[i] becomes ramp shade 15 - (((key & mask) >> shift) >> 1)
// of colour i (shift u8 0x80046BC0[i]), or 0x0001 when colour i >= 32.
// No Mercy: band_recolour (0x80019550). Ramp file 3664 (not 4341); the entry counter is not masked to a byte (the
// loop runs band & 0xFF .. + 15 as a plain count) and is pre-tested; only the N64-address entry point exists here.
void band_recolour(s16 slot, u32 layer, s16 part, u8 band) {
    const u32 pal = mem_u32(0x800A0764 + 1300 * (u32)(s32)slot + 52 * (u32)(s32)part);  // part record +36
    if (mem_u32(0x80046BC4) != 0) {  // ramps pending (No Mercy A_RAMP_PENDING)
        u32 info[4];
        file_read(info, 3664, 0x800800F0);
        mem_w32(0x80046BC4, 0);
    }
    for (u32 i = 0; i < 2; i++) {
        if (mem_s8(layer + 2 + i) <= 0)
            continue;
        u32 t1 = band & 0xFF;
        u32 end = t1 + 16;
        if (!(t1 < end))
            continue;
        u32 at = pal + 2 * t1;
        do {
            u16 key = mem_u16(at + 32);
            u16 mask = mem_u16(0x80046BBC + 2 * i);  // key masks (No Mercy A_RAMP_MASK)
            if ((key & ~(u32)mask) == 0 && key >= 2) {
                s32 colour = mem_s8(layer + 2 + i);
                if (colour < 32) {
                    u32 v = (u32)((s32)(mask & key) >> mem_u8(0x80046BC0 + i));  // shift (No Mercy A_RAMP_SHIFT)
                    u32 shade = 15 - (v >> 1);
                    mem_w16(at, mem_u16(0x800800F0 + 2 * ((u32)(colour << 4) + shade)));
                } else {
                    mem_w16(at, 1);
                }
            }
            t1++;
            at += 2;
        } while (t1 < end);
    }
}

// N64 0x8001BE10: scans a layer palette (`pal`, a loaded 32-colour palette file: colours 0-15, keys 16-31; `band`
// is 0 from the only caller) for the colour that each recolour channel would replace. For channel i (u16 masks
// 0x80046BBC, u8 shifts 0x80046BC0), over the keys >= 2 that lie only in mask i (each sets bit i of the return):
//  - shifted value < 16: the largest key seen so far (keys[i], kept across calls) wins, colours[i] = its colour;
//  - otherwise the smallest shifted value (from 255) wins into a local candidate;
// then, if keys[i] is still 0, colours[i] = the local candidate's colour (0 when none).
// No Mercy: layer_palette_scan (0x800196F0). The key index is not wrapped to 8 bits inside the loop (only its start,
// (band + 16) & 0xFF, is), and the return is the whole word (No Mercy u8); the tables are this game's.
s32 layer_palette_scan(u32 pal, u32 band, u16 *colours, u16 *keys) {
    u32 seen = 0;  // a0
    u16 best_v[2], best_c[2];  // sp+0 / sp+8
    for (u32 i = 0; i < 2; ++i) {
        u32 first = (band + 16) & 0xFF;
        u32 end = first + 16;
        best_v[i] = 255;
        best_c[i] = 0;
        if (first < end) {  // always
            const u16 mask = mem_u16(0x80046BBC + 2 * i);  // u16[2]: channel key masks
            const u32 bit = 1u << i;
            for (u32 t = first; t < end; t++) {
                const u32 at = pal + 2 * t;
                const u16 key = mem_u16(at);
                if ((key & (u16)~mask) != 0)
                    continue;
                if (key < 2)
                    continue;
                const u32 v = (u32)((s32)(u32)(mask & key) >> mem_u8(0x80046BC0 + i));  // u8[2]: channel shifts
                const u16 v16 = (u16)v;
                seen |= bit;
                if (v16 < 16) {
                    if (keys[i] < key) {
                        keys[i] = key;
                        colours[i] = mem_u16(at - 32);
                    }
                } else if (v16 < best_v[i]) {
                    best_v[i] = (u16)v;
                    best_c[i] = mem_u16(at - 32);
                }
            }
        }
        if (keys[i] == 0)
            colours[i] = best_c[i];
    }
    return (s32)seen;
}

// N64 0x8001BFA0: for each part slot in the 0-ended byte list `parts` whose slot texture byte (0x80046B2C[slot]) is
// nonzero and whose layer file in `list` (4-byte entries, s16 file first) is nonzero, loads the layer's palette
// file into a heap buffer and runs layer_palette_scan over it (keys and colours shared across the list); then,
// when `out` is not 0, copies the two colour words to `out`. Returns the OR of the scans' channel bits. `slot`
// (a0) is not read.
// No Mercy: layer_palette_keys (0x80019890). No count argument: a3 is `out` and the copy is always two u16 words,
// skipped when `out` is 0 (No Mercy copies `count` words, its fifth argument, with no null check). The slot table
// is 0x80046B2C (No Mercy 0x8004FCFC).
// - keys (sp+32) and colours (sp+40) zeroed, two u16 each;
// - per list entry: file_lookup for the size, heap_alloc, file_read, layer_palette_scan, heap_free;
// - the two colours copied out.
u8 layer_palette_keys(s16 slot, u32 list, u32 parts, u32 out) {
    (void)slot;
    u32 look[4];        // sp+16: file_lookup record (look[2] = size, sp+24)
    u16 keys[2] = {};   // sp+32
    u16 cols[2] = {};   // sp+40
    u32 info[4];        // sp+48: file_read record
    u32 seen = 0;       // s3
    u32 e = list, p = parts;
    while (mem_s8(p) != 0) {
        const s16 file = mem_s16(e);
        // 0x80046B2C: s8 per part slot, the slot's texture (No Mercy's slot depth table); indexed by the s8 slot.
        if (file != 0 && mem_s8(0x80046B2C + (u32)(s32)mem_s8(p)) != 0) {
            file_lookup(look, (u16)file);
            const u32 buf = heap_alloc(look[2]);
            file_read(info, mem_u16(e), buf);
            seen |= layer_palette_scan(buf, 0, cols, keys);
            heap_free(buf);
        }
        ++p;
        e += 4;
    }
    if (out != 0) {
        for (u32 i = 0; i < 2; ++i)
            mem_w16(out + 2 * i, cols[i]);
    }
    return (u8)seen;
}

}  // namespace vpw2
