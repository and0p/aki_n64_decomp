// vp_main_model_tex.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_model_tex.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x8001C770: unpacks a 21-byte bit-packed appearance at `packed` into the appearance bytes (fields 0-56;
// bytes not listed are left as they were). After the common fields a 1-bit flag (+11) picks one of two layouts of
// the rest: 0: +9, +15, +12, +18, +21, +24, +27 at 3, 4, 7, 7, 5, 5, 5 bits; 1: a 4-bit value v split into
// +9 = v / 5 and +18 = v % 5, then +15, +12, +21, +19, +20, +22, +23 at 2, 5, 5, 5, 5, 5, 5 bits.
// No Mercy: appearance_unpack (0x8001AC44). Different format: 21 bytes (not 23), its own field order and widths
// (two 0-bit reads into +2 and +40), and the flag-selected second half, where No Mercy reads one fixed list of 38.
void appearance_unpack(u32 packed, u8 *appearance) {
    BitStream bs;
    bitstream_init(&bs, packed, 21);
    appearance[0] = (u8)bitstream_read(&bs, 4);
    appearance[1] = (u8)bitstream_read(&bs, 2);
    appearance[2] = (u8)bitstream_read(&bs, 0);
    appearance[3] = (u8)bitstream_read(&bs, 7);
    appearance[4] = (u8)bitstream_read(&bs, 5);
    appearance[5] = (u8)bitstream_read(&bs, 5);
    appearance[6] = (u8)bitstream_read(&bs, 6);
    appearance[7] = (u8)bitstream_read(&bs, 5);
    appearance[8] = (u8)bitstream_read(&bs, 5);
    appearance[30] = (u8)bitstream_read(&bs, 3);
    appearance[31] = (u8)bitstream_read(&bs, 5);
    appearance[32] = (u8)bitstream_read(&bs, 5);
    appearance[33] = (u8)bitstream_read(&bs, 2);
    appearance[34] = (u8)bitstream_read(&bs, 5);
    appearance[36] = (u8)bitstream_read(&bs, 2);
    appearance[37] = (u8)bitstream_read(&bs, 5);
    appearance[39] = (u8)bitstream_read(&bs, 4);
    appearance[40] = (u8)bitstream_read(&bs, 0);
    appearance[42] = (u8)bitstream_read(&bs, 4);
    appearance[43] = (u8)bitstream_read(&bs, 5);
    appearance[45] = (u8)bitstream_read(&bs, 4);
    appearance[46] = (u8)bitstream_read(&bs, 5);
    appearance[48] = (u8)bitstream_read(&bs, 4);
    appearance[49] = (u8)bitstream_read(&bs, 5);
    appearance[51] = (u8)bitstream_read(&bs, 6);
    appearance[52] = (u8)bitstream_read(&bs, 5);
    appearance[53] = (u8)bitstream_read(&bs, 5);
    appearance[54] = (u8)bitstream_read(&bs, 5);
    appearance[55] = (u8)bitstream_read(&bs, 5);
    appearance[56] = (u8)bitstream_read(&bs, 5);
    appearance[10] = (u8)bitstream_read(&bs, 3);
    u32 flag = bitstream_read(&bs, 1);
    appearance[11] = (u8)flag;
    if ((u8)flag == 0) {
        appearance[9] = (u8)bitstream_read(&bs, 3);
        appearance[15] = (u8)bitstream_read(&bs, 4);
        appearance[12] = (u8)bitstream_read(&bs, 7);
        appearance[18] = (u8)bitstream_read(&bs, 7);
        appearance[21] = (u8)bitstream_read(&bs, 5);
        appearance[24] = (u8)bitstream_read(&bs, 5);
        appearance[27] = (u8)bitstream_read(&bs, 5);
    } else {
        u32 v = bitstream_read(&bs, 4);
        appearance[15] = (u8)bitstream_read(&bs, 2);
        appearance[12] = (u8)bitstream_read(&bs, 5);
        appearance[21] = (u8)bitstream_read(&bs, 5);
        appearance[19] = (u8)bitstream_read(&bs, 5);
        appearance[20] = (u8)bitstream_read(&bs, 5);
        appearance[22] = (u8)bitstream_read(&bs, 5);
        appearance[23] = (u8)bitstream_read(&bs, 5);
        appearance[9] = (u8)(v / 5);   // multu by 0xCCCCCCCD, >> 2: unsigned
        appearance[18] = (u8)(v % 5);
    }
}

// N64 0x8001D280: starts the ring bounce for impact sound `id` (0-5): target 0x800869D8 = 0x80047B40[id >> 1],
// current 0x800869DC = target * 0.5 (in double), step 0x800869E0 = (target - current) / 3 (times 1/3 in double).
// No Mercy: ring_bounce_start (0x8001B018). No difference found.
void ring_bounce_start(u16 id) {
    const u32 e = 0x80047B40 + ((u32)(id >> 1) << 2);  // f32[] bounce depths (-2, -4, -8)
    const f32 target = mem_f32(e);
    mem_wf32(0x800869D8, target);
    const f32 cur = (f32)((f64)mem_f32(e) * 0.5);
    const f32 diff = target - cur;
    mem_wf32(0x800869DC, cur);
    mem_wf32(0x800869E0, (f32)((f64)diff * 0.3333333333333333));
}

// N64 0x80014658: the same three stamps as blood_stamp_apply (parts 20, 4 and 3 of slot `slot`), unconditionally, in
// the colour of object `obj` (an object slot; u16 0x8009D5E0[slot], set by object_model_update).
void texture_stamp_by_class(s16 slot, s16 obj) {
    u32 off = 1300 * slot;
    u16 colour = mem_u16(0x8009D5E0 + 2 * obj);  // u16[]: each object's colour
    texture_stamp_mask(0x800A0B50 + off, 0x8003FFB0, colour);
    texture_stamp_mask(0x800A0810 + off, 0x800400B0, colour);
    if (mem_u8(mem_u32(0x800A07FC + off)) == 63)
        texture_stamp_mask(0x800A07DC + off, 0x800402B0, colour);
    else
        texture_stamp_mask(0x800A07DC + off, 0x800401B0, colour);
}

// N64 0x8001AB84: builds the slot's body textures from its 624-byte model record `rec` (0x800A35D0 + 624 x slot):
// layered skin / attire textures, recolour bands, the palette keys written to 0x800804F0 + 64 x slot, and the
// extra colour pairs. Called by model_load_parts.
// - tone_layers_stamp(slot, rec + 404, list 0x80046B5C, type 8).
// - flags (rec + 584) & 0x10: five layers_stamp layer passes (rec + 472 twice, + 500, + 508, + 476) first.
// - a 17-entry layer list on the stack (sp+32): rec + 200 entry k, or rec + 268 entry k when its file is 0; then
//   entries 0-2 replaced by rec + 336 entries 0-2 where those are non-zero; layers_stamp(list 0x80046B5C, band 64).
// - entry 2 / 1 of that list non-zero and part 3 / 2's palette u16 +22 non-zero: rec s16 +412 / +408 cleared.
// - tone_layers_stamp(slot, rec + 404, list 0x80046B5C, type 4).
// - entry 2 non-zero: overlays on parts 3 and 2 (sprite_tex_overlay): with part 3's +32 header byte 63, files
//   3666 / 3665 and 3668 / 3667 (base 7, count 4) where the part's palette u16 +14 is 0; otherwise the record's
//   files (rec +26 / +28 on part 3, +18 / +20 on part 2; base 5, count 10) where u16 +10 / +8 is 0. Flag 0x800
//   swaps the palette file for 5961 and the first entry for 0.
// - three recolours (band_recolour) for the part slots in 0x80046BA0 whose rec s16 +2 + 8 x part slot is non-zero,
//   with the colour pair rec + 612 + 2k.
// - flags & 0x10 clear: the five layer passes of step 2 here instead; then passes rec + 532 (row 43 with flag 8),
//   rec + 516, rec + 524.
// - flag 0x40: parts 7 and 14 flipped (sprite_flip_x).
// - a second stack list: entry k's file zeroed, then rec + 336 entry k where part slot 0x80046B5C[k] has type 8;
//   layers_stamp(list 0x80046B5C, band 224).
// - ten layer_palette_keys scans into 0x800804FC + 64 x slot (+0, +4, +48, +8, +12, +16, +24, +28, +32, +36), each
//   result byte to 0x800804F0 + 64 x slot (+0, +1, +11, +2, +3, +4, +6, +7, +8, +9; +5 cleared), some followed by
//   a ramp_colour_pair override under a flag bit.
// - flag 1: byte +10 = 15 and mask_colours_set; otherwise byte +10 = 0.
void model_build_textures(s16 slot, u32 rec) {
    const s32 s = slot;
    // ? sp+32 (17 four-byte layer entries) and sp+104 (a band_recolour layer entry whose colours are at sp+106) are
    // on the N64 stack, which has no address here; A_STACK + the same offsets stands in for them, as slot_load_a
    // does. The callees (layers_stamp, band_recolour) read them from RDRAM.
    const u32 list = A_STACK + 32;
    const u32 pair = A_STACK + 104;
    const u32 slot_parts = 0x800A0740 + 1300u * (u32)s;  // the slot's 25 part records of 52 bytes

    tone_layers_stamp((s16)s, rec + 404, 0x80046B5C, 8);
    if (mem_u32(rec + 584) & 0x10) {
        layers_stamp((s16)s, rec + 472, 0x80046B80, 192, 0);
        layers_stamp((s16)s, rec + 472, 0x80046B84, 192, 0);
        layers_stamp((s16)s, rec + 500, 0x80046B78, 128, 0);
        layers_stamp((s16)s, rec + 508, 0x80046B7C, 128, 0);
        layers_stamp((s16)s, rec + 476, 0x80046B70, 160, 0);
    }

    // The first layer list: rec + 200 entry k, or rec + 268 entry k when the first's file (its s16) is 0.
    for (u32 k = 0; k < 17; k++) {
        mem_w32(list + 4 * k, mem_u32(rec + 200 + 4 * k));
        if (mem_s16(list + 4 * k) == 0)
            mem_w32(list + 4 * k, mem_u32(rec + 268 + 4 * k));
    }
    for (u32 k = 0; k < 3; k++) {
        if (mem_s16(rec + 336 + 4 * k) != 0)
            mem_w32(list + 4 * k, mem_u32(rec + 336 + 4 * k));
    }
    layers_stamp((s16)s, list, 0x80046B5C, 64, 0);
    if (mem_s16(list + 8) != 0) {  // sp+40
        if (mem_u16(mem_u32(slot_parts + 3 * 52 + 36) + 22) != 0)  // 0x800A0800: part 3's palette
            mem_w16(rec + 412, 0);
    }
    if (mem_s16(list + 4) != 0) {  // sp+36
        if (mem_u16(mem_u32(slot_parts + 2 * 52 + 36) + 22) != 0)  // 0x800A07CC: part 2's palette
            mem_w16(rec + 408, 0);
    }
    tone_layers_stamp((s16)s, rec + 404, 0x80046B5C, 4);

    if (mem_s16(list + 8) != 0) {
        const u32 part3 = slot_parts + 3 * 52;  // 0x800A07DC
        const u32 part2 = slot_parts + 2 * 52;  // 0x800A07A8
        if (mem_u8(mem_u32(part3 + 32)) == 63) {  // 0x800A07FC: part 3's texture, header byte 0
            if (mem_u16(mem_u32(part3 + 36) + 14) == 0) {
                if (!(mem_u32(rec + 584) & 0x800))
                    sprite_tex_overlay(part3, 3666, 3665, 7, 4, (u8)((s32)mem_s8(rec + 591) << 4), 0);
                else
                    sprite_tex_overlay(part3, 3666, 5961, 7, 4, 0, 0);
            }
            if (mem_u16(mem_u32(part2 + 36) + 14) == 0) {
                if (!(mem_u32(rec + 584) & 0x800))
                    sprite_tex_overlay(part2, 3668, 3667, 7, 4, (u8)((s32)mem_s8(rec + 591) << 4), 0);
                else
                    sprite_tex_overlay(part2, 3668, 5961, 7, 4, 0, 0);
            }
        } else {
            if (mem_u16(mem_u32(part3 + 36) + 10) == 0) {
                if (!(mem_u32(rec + 584) & 0x800))
                    sprite_tex_overlay(part3, (u16)mem_s16(rec + 26), (u16)mem_s16(rec + 28), 5, 10,
                                       (u8)((s32)mem_s8(rec + 591) << 4), 0);
                else
                    sprite_tex_overlay(part3, (u16)mem_s16(rec + 26), 5961, 5, 10, 0, 0);
            }
            if (mem_u16(mem_u32(part2 + 36) + 8) == 0) {
                if (!(mem_u32(rec + 584) & 0x800))
                    sprite_tex_overlay(part2, (u16)mem_s16(rec + 18), (u16)mem_s16(rec + 20), 5, 10,
                                       (u8)((s32)mem_s8(rec + 591) << 4), 0);
                else
                    sprite_tex_overlay(part2, (u16)mem_s16(rec + 18), 5961, 5, 10, 0, 0);
            }
        }
    }

    // Three recolours: part slots from the s8 list 0x80046BA0, colours from rec + 612 + 2k.
    u32 ps_at = 0x80046BA0;
    for (u32 k = 0; k < 3; k++) {
        const s32 ps = mem_s8(ps_at);
        if (mem_s16(rec + (u32)(ps << 3) + 2) != 0) {
            for (u32 b = 0; b < 2; b++)
                mem_w8(pair + 2 + b, mem_u8(rec + 612 + 2 * k + b));
            band_recolour((s16)s, pair, (s16)mem_s8(ps_at), 0);
        }
        ps_at += 1;
    }

    if (!(mem_u32(rec + 584) & 0x10)) {
        layers_stamp((s16)s, rec + 472, 0x80046B80, 192, 0);
        layers_stamp((s16)s, rec + 472, 0x80046B84, 192, 0);
        layers_stamp((s16)s, rec + 500, 0x80046B78, 128, 0);
        layers_stamp((s16)s, rec + 508, 0x80046B7C, 128, 0);
        layers_stamp((s16)s, rec + 476, 0x80046B70, 160, 0);
    }
    layers_stamp((s16)s, rec + 532, 0x80046B90, 192, (mem_u32(rec + 584) & 0x8) ? (s8)0x2B : (s8)0);
    layers_stamp((s16)s, rec + 516, 0x80046B88, 160, 0);
    layers_stamp((s16)s, rec + 524, 0x80046B8C, 160, 0);
    if (mem_u32(rec + 584) & 0x40) {
        sprite_flip_x(slot_parts + 7 * 52);   // 0x800A08AC: part 7
        sprite_flip_x(slot_parts + 14 * 52);  // 0x800A0A18: part 14
    }

    // The second layer list: only the file halfword is cleared (the halfword after it keeps the first list's
    // value), then rec + 336 entry k where part slot 0x80046B5C[k] has type 8. k runs to 16 whatever the list's
    // terminator (the original reads 17 bytes of 0x80046B5C).
    for (u32 k = 0; k < 17; k++) {
        mem_w16(list + 4 * k, 0);
        const s32 ps = mem_s8(0x80046B5C + k);
        if (mem_s8(0x80046B2C + (u32)ps) == 8)
            mem_w32(list + 4 * k, mem_u32(rec + 336 + 4 * k));
    }
    layers_stamp((s16)s, list, 0x80046B5C, 224, 0);

    // Palette keys: colours to 0x800804FC + 64 x slot, scan bits to the bytes 0x800804F0 + 64 x slot.
    const u32 keys = 0x800804F0 + 64u * (u32)s;  // u8[12] per slot: layer_palette_keys channel bits
    const u32 cols = 0x800804FC + 64u * (u32)s;  // u16 pairs per slot: the key colours
    mem_w8(keys + 0, layer_palette_keys((s16)s, rec + 200, 0x80046B5C, cols + 0));
    if (mem_u32(rec + 584) & 0x1000)
        ramp_colour_pair(0x80043E40 + 2u * mem_u8(rec + 597), cols + 0);
    mem_w8(keys + 1, layer_palette_keys((s16)s, rec + 268, 0x80046B5C, cols + 4));
    if (mem_u32(rec + 584) & 0x2000)
        ramp_colour_pair(0x80044C7C + 2u * mem_u8(rec + 598), cols + 4);
    mem_w8(keys + 11, layer_palette_keys((s16)s, rec + 336, 0x80046B5C, cols + 48));
    if (mem_u32(rec + 584) & 0x4000)
        ramp_colour_pair(0x80045260 + 2u * mem_u8(rec + 599), cols + 48);
    mem_w8(keys + 2, layer_palette_keys((s16)s, rec + 476, 0x80046B70, cols + 8));
    mem_w8(keys + 3, layer_palette_keys((s16)s, rec + 500, 0x80046B78, cols + 12));
    mem_w8(keys + 4, layer_palette_keys((s16)s, rec + 508, 0x80046B7C, cols + 16));
    mem_w8(keys + 5, 0);
    mem_w8(keys + 6, layer_palette_keys((s16)s, rec + 472, 0x80046B84, cols + 24));
    if (mem_u32(rec + 584) & 0x8000)
        ramp_colour_pair(0x8004544C + 2u * mem_u8(rec + 600), cols + 24);
    mem_w8(keys + 7, layer_palette_keys((s16)s, rec + 516, 0x80046B88, cols + 28));
    if (mem_u32(rec + 584) & 0x20000)
        ramp_colour_pair(0x800454E4 + 2u * mem_u8(rec + 601), cols + 28);
    mem_w8(keys + 8, layer_palette_keys((s16)s, rec + 524, 0x80046B8C, cols + 32));
    if (mem_u32(rec + 584) & 0x40000)
        ramp_colour_pair(0x800454E4 + 2u * mem_u8(rec + 602), cols + 32);  // same table as the previous one
    mem_w8(keys + 9, layer_palette_keys((s16)s, rec + 532, 0x80046B90, cols + 36));
    if (mem_u32(rec + 584) & 0x10000)
        ramp_colour_pair(0x80045864 + 2u * mem_u8(rec + 603), cols + 36);
    if (!(mem_u32(rec + 584) & 0x1)) {
        mem_w8(keys + 10, 0);
    } else {
        mem_w8(keys + 10, 15);
        mask_colours_set((s16)s, rec);
    }
}

// N64 0x8001C210: clears the 62-byte appearance `appearance` (the stand-in when the roster name is <= 0). `name`
// and `bank` are not read.
void appearance_fixed(s16 name, s16 bank, u8 *appearance) {
    (void)name;
    (void)bank;
    // ? The appearance is a host array here (the callers' stack); bzero (the boundary) works on RDRAM, so the
    // clear runs on the stand-in A_STACK + 16 and is copied into the host array.
    mem_zero(A_STACK + 16, 62);  // bzero (boundary)
    for (u32 i = 0; i < 62; i++)
        appearance[i] = mem_u8(A_STACK + 16 + i);
}

// N64 0x800140FC: replaces the texture of slot `slot`'s render part 20 (the part record's image word +32, at
// 0x800A0B70 + 1300 x slot) from the slot's second face texture (word 0x80079F08 + 8 x slot): 2056 bytes (the
// 8-byte header and 2048 bytes of texels), when the slot's flag byte 0x8009D5D5[slot] is set. model_load_parts loads
// it from record files +580 / +582, set only for a masked head: files 6628-6649 by mask shape, the same masks torn
// open, where the normal face (+162) is 6606-6627.
void torn_mask_apply(s16 slot) {
    if (mem_s8(0x8009D5D5 + slot) != 0)  // s8[4]: set when the slot has a second face texture
        mem_copy(mem_u32(0x80079F08 + 8 * slot),        // u32 (stride 8): the slot's second face texture
                 mem_u32(0x800A0B70 + 1300 * slot),     // part record 20's image pointer (+32)
                 2056);
}

// N64 0x8001AA0C: for each part slot in the 0-ended s8 list `parts` (4-byte layer entries in `layers`: s16 file,
// then s8 band index at +2) whose file is non-zero and whose slot type byte (0x80046B2C[part slot]) equals `type`:
//  - type 8: texture_stamp_layer(part, file + 1, file, band 96, 32 colours, 0, 0), then the palette's 16 colours at
//    entry 96 + 16 x band index are copied over entries 96-111 (mem_copy of 32 bytes inside the part's palette +36);
//  - otherwise: sprite_tex_overlay(part, file + 1, file, base 11, count 4, first (band index << 4) & 0xFF, mode =
//    the part palette's u16 +14 != 0).
void tone_layers_stamp(s16 slot, u32 layers, u32 parts, s8 type) {
    const u32 slot_parts = 0x800A0740 + 1300u * (u32)(s32)slot;  // s4
    u32 e = layers;          // s3
    u32 band_at = layers + 2;  // s1: the entry's s8 at +2
    u32 p = parts;           // s2
    while (mem_s8(p) != 0) {
        const s16 file = mem_s16(e);
        if (file != 0) {
            const s32 ps = mem_s8(p);
            const s8 t = mem_s8(0x80046B2C + (u32)ps);  // s8 per part slot: the slot's texture type
            if (t == type) {
                const u32 part = slot_parts + 52u * (u32)ps;  // s0
                if (t == 8) {
                    texture_stamp_layer(part, (u16)(s16)(file + 1), (u16)file, 96, 32, 0, 0);
                    const u32 pal = mem_u32(part + 36);  // the part's palette
                    mem_copy(pal + (u32)(((s32)mem_s8(band_at) << 5) + 192), pal + 192, 32);  // bcopy (boundary)
                } else {
                    const u32 pal = mem_u32(part + 36);  // the part's palette (lw 36(s0), read before the call)
                    const u16 h14 = mem_u16(pal + 14);   // its colour 7: non-zero gives mode 1
                    sprite_tex_overlay(part, (u16)(s16)(file + 1), (u16)file, 11, 4,
                                       (u8)((s32)mem_s8(band_at) << 4), (u8)(h14 != 0));
                }
            }
        }
        band_at += 4;
        p += 1;
        e += 4;
    }
}

// N64 0x8001B5B4: builds the slot's head / face textures from its 624-byte model record `rec`. Called by
// model_load_parts.
// - flag 1 (rec + 584): head_ramps_apply (ramp palettes from files 6442 / 6443), then ramp_band_apply for the four ramp
//   indices rec s8 +593..596 into bands 2-5; with A_TLUT_GREYSCALE == 1 the palettes of the part slots in the
//   0-ended s8 list 0x80046B98 are greyed (tlut_greyscale, 256 colours). Done.
// - otherwise: flag 0x200 recolours parts 5 and 4 with the entry at rec + 344; then texture_stamp_layer passes on
//   parts 5, 4 and 20 from the record's file pairs (+548, +568, +572, +552, +560, +564, +576, +556), the +564 /
//   +576 layers before +556 unless their file's flag byte (0x80046118[file - 6378]) has 0x2, then after it.
void model_build_head_textures(s16 slot, u32 rec) {
    const s32 s = slot;
    const u32 slot_parts = 0x800A0740 + 1300u * (u32)s;  // s4
    const u32 flags = mem_u32(rec + 584);
    if (flags & 0x1) {
        head_ramps_apply((s16)s, rec);
        for (u32 k = 0; k < 4; k++)
            ramp_band_apply((s16)s, (s16)mem_s8(rec + 593 + k), (u8)(k + 2));
        if (mem_u16(A_TLUT_GREYSCALE) != 1)
            return;
        if (mem_s8(0x80046B98) == 0)  // s8[]: 0-ended part slot list (the ramp-coloured parts)
            return;
        u32 p = 0x80046B98;
        do {
            const s32 ps = mem_s8(p);
            const u32 pal = mem_u32(0x800A0764 + 1300u * (u32)s + 52u * (u32)ps);  // part record +36
            if (pal != 0)
                tlut_greyscale(pal, 256);
            p += 1;
        } while (mem_s8(p) != 0);
        return;
    }
    if (flags & 0x200) {
        // ? sp+32 holds the copied layer entry; A_STACK + 32 stands in for it (band_recolour reads it from RDRAM).
        const u32 entry = A_STACK + 32;
        mem_w32(entry, mem_u32(rec + 344));
        band_recolour((s16)s, entry, 5, 0);
        band_recolour((s16)s, entry, 4, 0);
    }
    const u32 part5 = slot_parts + 260;    // part 5
    const u32 part4 = slot_parts + 208;    // part 4
    const u32 part20 = slot_parts + 1040;  // part 20
    texture_stamp_layer(part5, (u16)mem_s16(rec + 548), (u16)mem_s16(rec + 550), 32, 32, 0, 0);
    texture_stamp_layer(part5, (u16)mem_s16(rec + 568), (u16)mem_s16(rec + 570), 128, 48, 0, 0);
    texture_stamp_layer(part4, (u16)mem_s16(rec + 572), (u16)mem_s16(rec + 574), 128, 48, 0, 0);
    texture_stamp_layer(part4, (u16)mem_s16(rec + 552), (u16)mem_s16(rec + 554), 32, 15, 0, 0);
    texture_stamp_layer(part20, (u16)mem_s16(rec + 560), (u16)mem_s16(rec + 562), 64, 32,
                        (s8)(mem_u8(rec + 588) + 32), 0);
    // u8 0x80046118[file - 6378]: per-file flags; 0x2 puts the layer after the +556 one.
    const u16 file_a = mem_u16(rec + 564);
    const s32 ia = (s16)(file_a - 6378);  // s3
    if (!(mem_u8(0x80046118 + (u32)ia) & 0x2))
        texture_stamp_layer(part20, file_a, (u16)mem_s16(rec + 566), 128, 48, mem_s8(rec + 589), 0);
    const u16 file_b = mem_u16(rec + 576);
    const s32 ib = (s16)(file_b - 6378);  // s1
    if (!(mem_u8(0x80046118 + (u32)ib) & 0x2))
        texture_stamp_layer(part20, file_b, (u16)mem_s16(rec + 578), 128, 48, mem_s8(rec + 590), 0);
    texture_stamp_layer(part20, (u16)mem_s16(rec + 556), (u16)mem_s16(rec + 558), 32, 29, 0, 0);
    if (mem_u8(0x80046118 + (u32)ia) & 0x2)
        texture_stamp_layer(part20, (u16)mem_s16(rec + 564), (u16)mem_s16(rec + 566), 128, 48, mem_s8(rec + 589), 0);
    if (mem_u8(0x80046118 + (u32)ib) & 0x2)
        texture_stamp_layer(part20, (u16)mem_s16(rec + 576), (u16)mem_s16(rec + 578), 128, 48, mem_s8(rec + 590), 0);
}

// N64 0x8001B93C: copies ramp `ramp` (16 colours, 32 bytes at 0x800800F0 + 32 x ramp) into band `band` (entries
// 16 x band..) of the palette of each part slot in the 0-ended s8 list 0x80046B98 that has one. Loads the ramps
// (file 3664) into 0x800800F0 first when 0x80046BC4 is set, and clears it.
void ramp_band_apply(s16 slot, s16 ramp, u8 band) {
    if (mem_u32(0x80046BC4) != 0) {  // ramps pending (No Mercy A_RAMP_PENDING)
        u32 info[4];  // sp+16: file_read's record
        file_read(info, 3664, 0x800800F0);
        mem_w32(0x80046BC4, 0);
    }
    if (mem_s8(0x80046B98) == 0)
        return;
    const s32 src_off = (s32)ramp << 5;   // s2
    const u32 dst_off = (u32)band << 5;   // s1
    u32 p = 0x80046B98;
    do {
        const s32 ps = mem_s8(p);
        const u32 pal = mem_u32(0x800A0764 + 1300u * (u32)(s32)slot + 52u * (u32)ps);  // part record +36
        if (pal != 0)
            mem_copy(0x800800F0 + (u32)src_off, pal + dst_off, 32);  // bcopy (boundary)
        p += 1;
    } while (mem_s8(p) != 0);
}

// N64 0x8001BA40: loads the two ramp files 6442 and 6443 into heap buffers in turn and copies one 16-colour ramp
// of each into the palettes of the part slots in the 0-ended s8 list 0x80046B98: file 6442's ramp rec s8 +592 into
// band 1 (palette +32), then file 6443's ramp rec s8 +591 into band 0. With flag 0x800 (rec + 584) both passes
// fill band 0 (palette +0..+31) with colour 0x0001 instead: the first pass's fill does not step to +32
// (0x8001BB30), so band 1 is left untouched. Each buffer is freed after its pass.
void head_ramps_apply(s16 slot, u32 rec) {
    const s32 ramp0 = mem_s8(rec + 591);  // s7
    const s32 ramp1 = mem_s8(rec + 592);  // s4
    u32 look[4];   // sp+16: file_lookup's record (look[2], sp+24, the unpacked size)
    u32 info1[4];  // sp+32: file_read's record
    u32 info2[4];  // sp+48
    file_lookup(look, 6442);
    u32 buf = heap_alloc(look[2]);
    file_read(info1, 6442, buf);
    if (mem_s8(0x80046B98) != 0) {
        const u32 src_off = (u32)((s32)(s16)ramp1 << 5);
        u32 p = 0x80046B98;
        do {
            const s32 ps = mem_s8(p);
            const u32 pal = mem_u32(0x800A0764 + 1300u * (u32)(s32)slot + 52u * (u32)ps);  // part record +36
            if (pal != 0) {
                if (mem_u32(rec + 584) & 0x800) {
                    for (u32 j = 0; j < 16; j++)
                        mem_w16(pal + 2 * j, 1);  // band 0, not band 1: the fill does not step to +32 (as the original)
                } else {
                    mem_copy(buf + src_off, pal + 32, 32);  // bcopy (boundary)
                }
            }
            p += 1;
        } while (mem_s8(p) != 0);
    }
    heap_free(buf);
    file_lookup(look, 6443);
    buf = heap_alloc(look[2]);
    file_read(info2, 6443, buf);
    if (mem_s8(0x80046B98) != 0) {
        const u32 src_off = (u32)((s32)(s16)ramp0 << 5);
        u32 p = 0x80046B98;
        do {
            const s32 ps = mem_s8(p);
            const u32 pal = mem_u32(0x800A0764 + 1300u * (u32)(s32)slot + 52u * (u32)ps);
            if (pal != 0) {
                if (mem_u32(rec + 584) & 0x800) {
                    for (u32 j = 0; j < 16; j++)
                        mem_w16(pal + 2 * j, 1);  // ? the same band 0 entries the copy below writes
                } else {
                    mem_copy(buf + src_off, pal, 32);  // bcopy (boundary)
                }
            }
            p += 1;
        } while (mem_s8(p) != 0);
    }
    heap_free(buf);
}

// N64 0x8001C0D4: writes two colours to `out` (u16[2]): for i 0, 1 the ramp colour at 0x80080104 + 32 x
// (s8 `pair`[i]) (shade 10 of that ramp in the ramp table at 0x800800F0). Loads the ramps (file 3664) first when
// 0x80046BC4 is set, and clears it.
void ramp_colour_pair(u32 pair, u32 out) {
    if (mem_u32(0x80046BC4) != 0) {  // ramps pending (No Mercy A_RAMP_PENDING)
        u32 info[4];  // sp+16
        file_read(info, 3664, 0x800800F0);
        mem_w32(0x80046BC4, 0);
    }
    for (u32 i = 0; i < 2; i++)
        mem_w16(out + 2 * i, mem_u16(0x80080104 + (u32)((s32)mem_s8(pair + i) << 5)));
}

// N64 0x8001C160: writes four colours to u16[4] 0x80080524 + 64 x slot: colour i is the ramp colour at
// 0x80080104 + 32 x s8 0x80046AD4[4 x (rec u8 +604) + i]. Loads the ramps (file 3664) first when 0x80046BC4 is set,
// and clears it.
void mask_colours_set(s16 slot, u32 rec) {
    if (mem_u32(0x80046BC4) != 0) {  // ramps pending (No Mercy A_RAMP_PENDING)
        u32 info[4];  // sp+16
        file_read(info, 3664, 0x800800F0);
        mem_w32(0x80046BC4, 0);
    }
    const u32 out = 0x80080524 + (u32)((s32)slot << 6);  // u16[4] per slot (64-byte stride)
    for (u32 i = 0; i < 4; i++) {
        const u32 idx = 4u * mem_u8(rec + 604) + i;
        const s32 ramp = mem_s8(0x80046AD4 + idx);  // s8[][4]: ramp indices per colour set
        mem_w16(out + 2 * i, mem_u16(0x80080104 + (u32)(ramp << 5)));
    }
}
}  // namespace vpw2
