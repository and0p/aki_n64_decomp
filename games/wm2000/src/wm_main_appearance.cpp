// wm_main_appearance.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_appearance.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x8001A124: stamps an attire record's layers into slot `slot`'s part textures (part records 0x8009B0D0 +
// 1300 slot, 52 bytes each). Nothing when the record's flag word (+580) has bit 0x01.
// No Mercy: layers_stamp (0x800199CC). A different function: No Mercy walks a 0-ended part list with a 4-byte layer
// list; here the layers are fixed fields of the record `rec` (an N64 address, the caller's a0), each pair of s16 at
// +548..+578 a (texture file, palette file) for texture_stamp_layer.
// - flags +580 bit 0x20: the 4 bytes at rec +344 are copied to the stack, and band_recolour(slot, them, part 5,
//   band 0) then (part 4, band 0).
// - part 5 (+260): (+548, +550) band 32, then (+568, +570) band 128.
// - part 4 (+208): (+572, +574) band 128, then (+552, +554) band 32 with 15 colours.
// - part 20 (+1040): (+560, +562) band 64, y offset (s8)(u8 +594 + 32); (+564, +566) band 96, y offset (s8)+595,
//   only when bit 0x02 of 0x80046808[(s16)(+564 - 4563)] is clear; (+576, +578) band 96, y offset (s8)+596;
//   (+556, +558) band 32 with 29 colours; then (+564, +566) band 96, y offset (s8)+595, when that bit is set.
void appearance_layers_stamp(s16 slot, u32 rec) {
    const u32 parts = 0x8009B0D0 + 1300 * (u32)(s32)slot;  // s3: the slot's part records
    const u32 flags = mem_u32(rec + 580);
    if (flags & 0x1)
        return;
    if (flags & 0x20) {
        u8 cols[4];  // sp+32: lwl / lwr copy of rec +344..+347
        for (u32 k = 0; k < 4; k++)
            cols[k] = mem_u8(rec + 344 + k);
        band_recolour(slot, cols, 5, 0);
        band_recolour(slot, cols, 4, 0);
    }
    u32 t = parts + 260;  // part 5
    texture_stamp_layer(t, (u16)mem_s16(rec + 548), (u16)mem_s16(rec + 550), 32, 32, 0, 0);
    texture_stamp_layer(t, (u16)mem_s16(rec + 568), (u16)mem_s16(rec + 570), 128, 32, 0, 0);
    t = parts + 208;  // part 4
    texture_stamp_layer(t, (u16)mem_s16(rec + 572), (u16)mem_s16(rec + 574), 128, 32, 0, 0);
    texture_stamp_layer(t, (u16)mem_s16(rec + 552), (u16)mem_s16(rec + 554), 32, 15, 0, 0);
    t = parts + 1040;  // part 20 (the face)
    texture_stamp_layer(t, (u16)mem_s16(rec + 560), (u16)mem_s16(rec + 562), 64, 32,
                        (s8)(u8)(mem_u8(rec + 594) + 32), 0);
    const u16 file = mem_u16(rec + 564);
    const s16 idx = (s16)(file - 4563);  // ? index into the per-file byte table 0x80046808 (bit 0x02: stamp last)
    if ((mem_u8(0x80046808 + (u32)(s32)idx) & 0x2) == 0)
        texture_stamp_layer(t, (u16)(s16)file, (u16)mem_s16(rec + 566), 96, 32, mem_s8(rec + 595), 0);
    texture_stamp_layer(t, (u16)mem_s16(rec + 576), (u16)mem_s16(rec + 578), 96, 32, mem_s8(rec + 596), 0);
    texture_stamp_layer(t, (u16)mem_s16(rec + 556), (u16)mem_s16(rec + 558), 32, 29, 0, 0);
    if ((mem_u8(0x80046808 + (u32)(s32)idx) & 0x2) != 0)
        texture_stamp_layer(t, (u16)mem_s16(rec + 564), (u16)mem_s16(rec + 566), 96, 32, mem_s8(rec + 595), 0);
}

// The body of band_recolour (0x8001A364) for both forms of its colour pointer: `cols` an N64 address, or `host` a
// host copy (the original's callers pass either an RDRAM record or a stack buffer). Not an N64 function of its own.
static void band_recolour_core(s16 slot, u32 cols, const u8 *host, s16 part, s32 band) {
    // the part record's palette (+36), part records 0x8009B0D0 + 1300 slot + 52 part
    const u32 pal = mem_u32(0x8009B0D0 + 36 + 1300 * (u32)(s32)slot + 52 * (u32)(s32)part);
    u32 info[4];  // sp+16
    file_read(info, 2659, 0x800743D0);  // the colour ramps (32 colours x 16 shades) into 0x800743D0
    u32 c = 0;  // s1 offset: advanced one byte per colour, so colour i is at +2 + i
    for (u32 i = 0; i < 2; i++) {
        s32 colour = host ? (s32)(s8)host[c + 2] : (s32)mem_s8(cols + c + 2);
        if (colour <= 0) {
            c++;
            continue;
        }
        u32 a3 = (u32)band & 0xFF;
        const u32 end = a3 + 16;
        if (!(a3 < end)) {  // never taken (a3 <= 255)
            c++;
            continue;
        }
        u32 at = pal + 2 * a3;  // t0
        do {
            const u16 key = mem_u16(at + 32);
            const u16 mask = mem_u16(0x80047154 + 2 * i);  // key field masks (No Mercy A_RAMP_MASK)
            if (((u32)key & ~(u32)mask) != 0) {
                a3++;
            } else {
                a3++;
                if (key >= 2) {
                    colour = host ? (s32)(s8)host[c + 2] : (s32)mem_s8(cols + c + 2);
                    if (colour < 32) {
                        const u32 shift = mem_u8(0x80047158 + i);  // field shifts (No Mercy A_RAMP_SHIFT)
                        const u32 v = (u32)((s32)((u32)mask & (u32)key) >> shift);
                        const u32 shade = 15 - (v >> 1);
                        mem_w16(at, mem_u16(0x800743D0 + 2 * ((u32)(colour << 4) + shade)));
                    }
                }
            }
            at += 2;
        } while (a3 < end);
        c++;
    }
}

// N64 0x8001A364: band_recolour with the colours in a host copy of the caller's stack buffer (appearance_layers_stamp,
// model_build_textures). Same code as above.
// No Mercy: band_recolour (0x80019550). As the N64-address form.
void band_recolour(s16 slot, const u8 *cols, s16 part, s32 band) {
    band_recolour_core(slot, 0, cols, part, band);
}

}  // namespace wm2000
