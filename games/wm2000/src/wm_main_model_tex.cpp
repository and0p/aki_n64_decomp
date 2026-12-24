// wm_main_model_tex.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_model_tex.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x8001AC78: unpacks a 21-byte bit-packed appearance at `packed` (N64 address) into the caller's stack copy
// `out` (bitstream_read, LSB first, 38 fields of 0-7 bits; two reads are 0 bits wide and store 0). Bytes not
// listed are left as they were.
// No Mercy: appearance_unpack (0x8001AC44). Differs: 21 bytes, not 23, and another field list (offsets, widths
// and order taken from this game's 38 calls).
void appearance_unpack(u32 packed, u8 *out) {
    // {offset in out, bits}, in stream order (the original is 38 unrolled calls)
    static const u8 kFields[38][2] = {
        {0, 3},  {1, 3},  {2, 1},  {3, 7},  {4, 5},  {5, 5},  {6, 6},  {7, 5},  {8, 5},  {27, 3},
        {28, 5}, {29, 5}, {30, 3}, {31, 5}, {33, 3}, {34, 5}, {36, 5}, {37, 0}, {39, 3}, {40, 5},
        {42, 5}, {43, 5}, {45, 5}, {46, 5}, {48, 5}, {49, 5}, {50, 5}, {51, 5}, {52, 5}, {53, 5},
        {10, 3}, {11, 0}, {9, 3},  {15, 4}, {12, 7}, {18, 7}, {21, 5}, {24, 5},
    };
    BitStream bs;  // sp+16
    bitstream_init(&bs, packed, 21);
    for (u32 i = 0; i < 38; i++)
        out[kFields[i][0]] = (u8)bitstream_read(&bs, kFields[i][1]);
}

// N64 0x8001BB10: starts the ring bounce for impact sound `id`: target 0x8007CE88 = 0x80047C04[id >> 1],
// current 0x8007CE8C = target * 0.5, step 0x8007CE90 = (target - current) / 3.
// No Mercy: ring_bounce_start (0x8001B018). No difference found.
void ring_bounce_start(u16 id) {
    const u32 e = 0x80047C04 + ((u32)(id >> 1) << 2);  // bounce depths (No Mercy A_BOUNCE_TABLE)
    const f32 t = mem_f32(e);
    mem_wf32(0x8007CE88, t);  // bounce target (No Mercy A_BOUNCE_TARGET)
    const f32 cur = (f32)((f64)mem_f32(e) * 0.5);  // 0x8004AD80
    const f32 d = t - cur;
    mem_wf32(0x8007CE8C, cur);  // bounce current (No Mercy A_BOUNCE_CUR)
    mem_wf32(0x8007CE90, (f32)((f64)d * 0.3333333333333333));  // 0x8004AD88; bounce step (No Mercy A_BOUNCE_VEL)
}

// N64 0x8001BB78: sets the wobble timer (s16 0x8007CE86).
// No Mercy: cage_shake_set (0x8001B080). No difference found.
void wobble_timer_set(s16 frames) {
    mem_w16(0x8007CE86, (u16)frames);  // wobble timer (No Mercy A_WOBBLE_TIMER)
}

// N64 0x8001430C: as blood_stamp_apply without the 0x8009E997 test, in the colour of object `index` (u16 at
// 0x800974B8 + 2 x index, the object's effect colour) instead of blood red.
// No Mercy: texture_stamp_by_class (0x8001A7B0).
void texture_stamp_by_class(s32 slot, s32 index) {
    const u32 off = 1300u * (u32)(s32)(s16)slot;                         // s0
    const u16 colour = mem_u16(0x800974B8 + 2u * (u32)(s32)(s16)index);  // s1: the object's effect colour
    texture_mask_stamp(0x8009B4E0 + off, 0x800415B0, colour);  // part 20
    texture_mask_stamp(0x8009B1A0 + off, 0x800416B0, colour);  // part 4
    if (mem_u8(mem_u32(0x8009B18C + off)) == 63)          // part 3's texture: width byte
        texture_mask_stamp(0x8009B16C + off, 0x800418B0, colour);
    else
        texture_mask_stamp(0x8009B16C + off, 0x800417B0, colour);
}

// N64 0x80019954: applies the appearance record `rec` (N64 address) to slot `slot`'s part textures and records the
// per-slot band results at 0x800747D0 + 60 slot.
// - tattoo_layers_stamp(rec+404, list 0x80047104, kind 8)
// - flags rec+580 bit 0x10: five layers_stamp passes (rec+472 lists 0x80047128 / 0x8004712C band 192, rec+500
//   0x80047120 / rec+508 0x80047124 band 128, rec+476 0x80047118 band 160) before the rest, else after it
// - a 17-entry stack list: rec+200 + 4 i, or rec+268 + 4 i where that file is 0; entries 0..2 replaced by
//   rec+336 + 4 i where nonzero; layers_stamp(list 0x80047104, band 64)
// - entry 2 / entry 1 nonzero: rec+412 / rec+408 cleared when part 3's / part 2's palette +22 is nonzero
// - tattoo_layers_stamp(rec+404, 0x80047104, kind 4)
// - entry 2 nonzero: sprite overlays on parts 3 and 2 (files 2665 / 2664, 2667 / 2666 when part 3's texture byte is
//   63, else rec+26 / +28 and rec+18 / +20), each skipped by a nonzero palette field
// - band_recolour with rec+584..+585 for the three parts of 0x80047140 whose rec + 8 part +2 is nonzero
// - rec+532 (0x80047138, band 192, row 43 when rec+580 bit 0x08), rec+516 (0x80047130) and rec+524 (0x80047134)
//   band 160
// - rec+580 bit 0x40: sprite_flip_x on parts 7 and 14
// - a second stack list (first halves zeroed, kind-8 parts from rec+336) through layers_stamp(band 224)
// - ten layer_palette_keys results into the bytes 0x800747D0.. + 60 slot (one cleared), their colours to 0x800747DC..
// No Mercy: model_build_textures (0x80019D88).
void model_build_textures(s16 slot, u32 rec) {
    const u32 parts = 1300 * (u32)(s32)slot;
    tattoo_layers_stamp(slot, rec + 404, 0x80047104, 8);
    if (mem_u32(rec + 580) & 0x10) {
        layers_stamp(slot, rec + 472, 0x80047128, 192, 0);
        layers_stamp(slot, rec + 472, 0x8004712C, 192, 0);
        layers_stamp(slot, rec + 500, 0x80047120, 128, 0);
        layers_stamp(slot, rec + 508, 0x80047124, 128, 0);
        layers_stamp(slot, rec + 476, 0x80047118, 160, 0);
    }
    u8 ents[68];  // sp+32: 17 entries of 4 bytes (kept across both uses below, as on the stack)
    for (u32 i = 0; i < 17; i++) {
        const u32 from = (mem_s16(rec + 200 + 4 * i) != 0) ? rec + 200 + 4 * i : rec + 268 + 4 * i;
        for (u32 k = 0; k < 4; k++)
            ents[4 * i + k] = mem_u8(from + k);
    }
    for (u32 i = 0; i < 3; i++) {
        if (mem_s16(rec + 336 + 4 * i) != 0)
            for (u32 k = 0; k < 4; k++)
                ents[4 * i + k] = mem_u8(rec + 336 + 4 * i + k);
    }
    layers_stamp(slot, ents, 0x80047104, 64, 0);
    const bool ent2 = (s16)(((u32)ents[8] << 8) | ents[9]) != 0;  // lh sp+40
    const bool ent1 = (s16)(((u32)ents[4] << 8) | ents[5]) != 0;  // lh sp+36
    if (ent2 && mem_u16(mem_u32(0x8009B190 + parts) + 22) != 0)  // part 3's palette (+36)
        mem_w16(rec + 412, 0);
    if (ent1 && mem_u16(mem_u32(0x8009B15C + parts) + 22) != 0)  // part 2's palette (+36)
        mem_w16(rec + 408, 0);
    tattoo_layers_stamp(slot, rec + 404, 0x80047104, 4);
    if ((s16)(((u32)ents[8] << 8) | ents[9]) != 0) {
        if (mem_u8(mem_u32(0x8009B18C + parts)) == 63) {  // part 3's texture (+32), byte 0
            if (mem_u16(mem_u32(0x8009B190 + parts) + 14) == 0)
                sprite_tex_overlay(0x8009B16C + parts, 2665, 2664, 7, 4, (u8)((u32)(s32)mem_s8(rec + 597) << 4), 0);
            if (mem_u16(mem_u32(0x8009B15C + parts) + 14) == 0)
                sprite_tex_overlay(0x8009B138 + parts, 2667, 2666, 7, 4, (u8)((u32)(s32)mem_s8(rec + 597) << 4), 0);
        } else {
            if (mem_u16(mem_u32(0x8009B190 + parts) + 10) == 0)
                sprite_tex_overlay(0x8009B16C + parts, (u16)mem_s16(rec + 26), (u16)mem_s16(rec + 28), 5, 10,
                                   (u8)((u32)(s32)mem_s8(rec + 597) << 4), 0);
            if (mem_u16(mem_u32(0x8009B15C + parts) + 8) == 0)
                sprite_tex_overlay(0x8009B138 + parts, (u16)mem_s16(rec + 18), (u16)mem_s16(rec + 20), 5, 10,
                                   (u8)((u32)(s32)mem_s8(rec + 597) << 4), 0);
        }
    }
    u8 cols[4] = {0, 0, 0, 0};  // sp+104: only +2 / +3 set (band_recolour reads those)
    for (u32 j = 0; j < 2; j++)
        cols[2 + j] = mem_u8(rec + 584 + j);
    for (u32 i = 0; i < 3; i++) {
        const s32 part = mem_s8(0x80047140 + i);
        if (mem_s16(rec + (u32)(part * 8) + 2) != 0)
            band_recolour(slot, cols, (s16)part, 0);
    }
    if (!(mem_u32(rec + 580) & 0x10)) {
        layers_stamp(slot, rec + 472, 0x80047128, 192, 0);
        layers_stamp(slot, rec + 472, 0x8004712C, 192, 0);
        layers_stamp(slot, rec + 500, 0x80047120, 128, 0);
        layers_stamp(slot, rec + 508, 0x80047124, 128, 0);
        layers_stamp(slot, rec + 476, 0x80047118, 160, 0);
    }
    layers_stamp(slot, rec + 532, 0x80047138, 192, (mem_u32(rec + 580) & 0x8) ? 0x2B : 0);
    layers_stamp(slot, rec + 516, 0x80047130, 160, 0);
    layers_stamp(slot, rec + 524, 0x80047134, 160, 0);
    if (mem_u32(rec + 580) & 0x40) {
        sprite_flip_x(0x8009B23C + parts);  // part 7
        sprite_flip_x(0x8009B3A8 + parts);  // part 14
    }
    for (u32 i = 0; i < 17; i++) {
        ents[4 * i] = 0;  // sh zero: only the file half; the colour bytes keep the first list's
        ents[4 * i + 1] = 0;
        const s32 part = mem_s8(0x80047104 + i);
        if (mem_s8(0x800470D4 + (u32)part) == 8)
            for (u32 k = 0; k < 4; k++)
                ents[4 * i + k] = mem_u8(rec + 336 + 4 * i + k);
    }
    layers_stamp(slot, ents, 0x80047104, 224, 0);
    const u32 blk = 60 * (u32)(s32)slot;  // per-slot block at 0x800747D0
    u8 r;
    r = (u8)layer_palette_keys(slot, rec + 200, 0x80047104, 64, 0x800747DC + blk);
    mem_w8(0x800747D0 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 268, 0x80047104, 64, 0x800747E0 + blk);
    mem_w8(0x800747D1 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 336, 0x80047104, 224, 0x80074808 + blk);
    mem_w8(0x800747DB + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 476, 0x80047118, 160, 0x800747E4 + blk);
    mem_w8(0x800747D2 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 500, 0x80047120, 128, 0x800747E8 + blk);
    mem_w8(0x800747D3 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 508, 0x80047124, 128, 0x800747EC + blk);
    mem_w8(0x800747D4 + blk, r);
    mem_w8(0x800747D5 + blk, 0);
    r = (u8)layer_palette_keys(slot, rec + 472, 0x8004712C, 192, 0x800747F4 + blk);
    mem_w8(0x800747D6 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 516, 0x80047130, 160, 0x800747F8 + blk);
    mem_w8(0x800747D7 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 524, 0x80047134, 160, 0x800747FC + blk);
    mem_w8(0x800747D8 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 532, 0x80047138, 192, 0x80074800 + blk);
    mem_w8(0x800747D9 + blk, r);
}

// N64 0x80013CBC: restores the slot's face part (part record 20, 0x8009B0D0 + 1300 x slot + 1040) from the second
// face the pointer pair 0x8006E2D0 + 8 x slot holds, when the slot has them (byte 0x80097496 + slot): the palette
// (pair +4) into the part's palette (+36), in 8-byte steps counted by the halfword 0x8006E2F0 + 2 x slot, then 257
// 8-byte steps (2056 bytes) of the texture (pair +0) into the part's texture (+32). Under the greyscale HUD flag the
// restored palette is greyed again (tlut_greyscale with that count).
// - The palette copy runs count x 8 bytes although the halfword holds the palette file's size in bytes
//   (model_load_parts stores file_lookup's +8 there).
void face_alt_apply(s16 slot) {
    const s32 s = slot;
    if (mem_s8(0x80097496 + (u32)s) == 0)  // s8[4]: the slot has a second face (never in this game)
        return;
    u32 src = mem_u32(0x8006E2D4 + 8u * (u32)s);         // the pair's palette copy (pair +4)
    u32 dst = mem_u32(0x8009B504 + 1300u * (u32)s);      // part 20's palette (+36)
    const u32 count = 0x8006E2F0 + 2u * (u32)s;          // s16[4]: the palette size (file_lookup +8)
    // ? count x 8 bytes are copied, eight times the palette's size in bytes; the count is re-read each step
    for (u32 i = 0; i < (u32)(s32)mem_s16(count); i++) {  // sltu against the sign-extended halfword
        u32 w0 = mem_u32(src + 0);
        u32 w1 = mem_u32(src + 4);
        src += 8;
        mem_w32(dst + 0, w0);
        mem_w32(dst + 4, w1);
        dst += 8;
    }
    dst = mem_u32(0x8009B500 + 1300u * (u32)s);  // part 20's texture (+32)
    src = mem_u32(0x8006E2D0 + 8u * (u32)s);     // the pair's texture copy (pair +0)
    for (u32 i = 0; i < 257; i++) {
        u32 w0 = mem_u32(src + 0);
        u32 w1 = mem_u32(src + 4);
        src += 8;
        mem_w32(dst + 0, w0);
        mem_w32(dst + 4, w1);
        dst += 8;
    }
    if (mem_u16(A_TLUT_GREYSCALE) == 1)
        tlut_greyscale(mem_u32(0x8009B504 + 1300u * (u32)s), mem_u16(0x8006E2F0 + 2u * (u32)s));
}

// N64 0x800197DC: for each part of the 0-ended list `list` whose kind (0x800470D4[part]) equals `kind` and whose
// entry (4 bytes at `entries` + 4 i: s16 file, s8 shade at +2) has a nonzero file: kind 8 stamps file + 1 / file
// at band 96 (32 rows) and copies the 32 palette bytes at +192 + 32 shade over +192 (the part's palette, +36);
// other kinds overlay the sprite with sprite_tex_overlay(file + 1, file, 11, 4, shade << 4, palette +14 != 0).
// No Mercy: tattoo_layers_stamp (0x80019C54). Medium confidence.
void tattoo_layers_stamp(s16 slot, u32 entries, u32 list, s8 kind) {
    const u32 parts = 0x8009B0D0 + 1300 * (u32)(s32)slot;  // s4: the slot's part records
    u32 shade = entries + 2;                              // s1: the entry's byte +2
    u32 ent = entries;                                    // s3
    for (u32 p = list; mem_s8(p) != 0; p++, ent += 4, shade += 4) {
        const s16 file = mem_s16(ent);
        if (file == 0)
            continue;
        const s32 part = mem_s8(p);
        const s8 pk = mem_s8(0x800470D4 + (u32)part);
        if (pk != kind)
            continue;
        const u32 t = parts + 52 * (u32)part;  // s0
        if (pk == 8) {
            texture_stamp_layer(t, (u16)(s16)(file + 1), (u16)file, 96, 32, 0, 0);
            const u32 pal = mem_u32(t + 36);
            mem_copy(pal + ((u32)(s32)mem_s8(shade) << 5) + 192, pal + 192, 32);
        } else {
            const u8 mode = mem_u16(mem_u32(t + 36) + 14) != 0 ? 1 : 0;
            sprite_tex_overlay(t, (u16)(s16)(file + 1), (u16)file, 11, 4, (u8)((u32)(s32)mem_s8(shade) << 4), mode);
        }
    }
}

}  // namespace wm2000
