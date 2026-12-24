// wm_main_appearance.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_appearance.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x8001A124: stamps an attire record's layers into slot `slot`'s part textures (part records 0x8009B0D0 +
// 1300 slot, 52 bytes each). Nothing when the record's flag word (+580) has bit 0x01.
// No Mercy: layers_stamp (0x800199CC). Not the same function: No Mercy walks a 0-ended part list with a 4-byte layer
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

// N64 0x800178FC: expands the appearance bytes `app` (an N64 address: triplets of item, colour 1, colour 2) into
// the 600-byte model record `rec` (an N64 address the caller has zeroed; part slot k at +8k: s16 mesh, texture,
// palette, two colour bytes; layer entries of 4 bytes: s16 file, two colour bytes; flags u32 +580). The item
// numbers are checked against the small "count" functions 0x8001A7C8-0x8001A8E4 (constants, or table lookups) and
// replaced by 0 when out of range. Writes app[37] (the colour byte of item 36) as a side effect.
// No Mercy's appearance_build (0x80018A3C) does the same job on another layout; not paired.
// - flags bit 0x01 from app[11]; +597 skin tone (app[1]) and +598 hair colour (app[10]), 0 when out of range;
// - items: body (app[0]), lower (app[3]), upper (app[6]), head wear (app[51]), face detail (app[24]);
// - base body meshes (0x80044020[body], 17 slots) and palettes (0x80044060[body], texture = palette + 1, colours
//   app[1..2]);
// - lower item meshes (0x80044D04[lower][body]), layers at +200 (0x80044E60[lower], colours app[4..5]), its three
//   extra parts (+35 kind: meshes at +176.., codes at +586.., +592), colours +584 = app[4..5]; flag 0x10 for two
//   lower mesh tables;
// - head wear: meshes (0x80045B64[head][body]), layers at +336 (0x80045BB8[head], app[52..53]) copied over +200
//   when set; when the lower item's layer list has +34 == 0: its extra parts, +584 = app[52..53], and the extra
//   meshes 4659-4716 shifted by a face-row step; then 0x80045C0C[head] (a face layer: +576 / +578 / +596, or for
//   head wear 2 without the 0x80046808 byte, it replaces the face detail item); head wear 18 sets flag 0x40;
// - upper item (only without head wear meshes): meshes (0x80045004[upper][body]), layers at +268, extra parts and
//   +584 = app[7..8] when the lower list's +34 == 0, flag 0x10 for three upper mesh tables;
// - the first nonzero layer of +344 / +276 / +208: its file (+1) is read into a heap buffer; when the file starts
//   with byte 63, the body meshes are replaced by 0x80044040[body] if part 3's mesh is still the base one, and
//   the "file ok" byte is set; the buffer is freed;
// - layers for items 27 (+ meshes), 30, 33, 36 (colour 1 from the skin tone, +412 when "file ok"), 39, 42, 45, 48
//   (+ meshes; for some lower mesh tables flag 0x08, else layer files +532 / +540 cleared by the lower mesh table);
// - head / neck / face meshes from 0x80046510 (by 0x80044014[body], the face row of app[15], app[9]);
// - flag 0x01 clear: skin palettes by tone, head textures 4431 (+ app[12]), 4400, 4399; face layers +548..+558 by
//   app[15]; +560 / +562 (app[21]: file 4532 + n, +594 row shift); face detail +564..+578 / +595; head wear 12
//   puts meshes 5450 / 5451 and textures 5335-5338 and sets flag 0x20;
// - flag 0x01 set: flag 0x02, and fixed meshes / textures (head wear 12: 4732, 5450, 5451, 4723, 4724, 5335-5338
//   and flag 0x20; otherwise 4727-4729, 4717-4722).
// No Mercy: appearance_build (0x80018A3C). Medium confidence.
void appearance_build(u32 app, u32 rec) {
    u8 file_ok = 0;  // sp+55: set when the layer file read below starts with byte 63

    // Mesh list: each part slot in the 0-ended s8 list `slots` takes the next s16 of `meshes` when nonzero.
    auto put_meshes = [rec](u32 meshes, u32 slots) {
        if (rec == 0 || meshes == 0)
            return;
        for (u32 p = slots; mem_s8(p) != 0; p++, meshes += 2) {
            s16 m = mem_s16(meshes);
            if (m != 0)
                mem_w16(rec + (u32)(8 * (s32)mem_s8(p)), (u16)m);
        }
    };
    // Layer list: one 4-byte entry at `dst` per slot of the 0-ended list `slots`; a nonzero s16 of `layers` is
    // written with the two colour bytes app[item + 1], app[item + 2] (`cols` = app + item).
    auto put_layers = [](u32 dst, u32 layers, u32 slots, u32 cols) {
        // ? the original tests dst (rec + offset) for zero, a null check of the record field's address
        if (dst == 0 || layers == 0)
            return;
        for (u32 p = slots; mem_s8(p) != 0; p++, layers += 2, dst += 4) {
            s16 v = mem_s16(layers);
            if (v != 0) {
                mem_w16(dst, (u16)v);
                for (u32 j = 0; j < 2; j++)
                    mem_w8(dst + j + 2, mem_u8(cols + j + 1));
            }
        }
    };

    if (mem_s8(app + 11) != 0)
        mem_w32(rec + 580, mem_u32(rec + 580) | 0x1);

    // Skin tone (+597) and hair colour (+598), 0 when not under their counts.
    mem_w8(rec + 597, mem_u8(app + 1));
    s8 tone_count = (s8)appearance_skin_tone_limit();
    if (!(mem_s8(rec + 597) < tone_count))
        mem_w8(rec + 597, 0);
    mem_w8(rec + 598, mem_u8(app + 10));
    s8 hair_count = (s8)appearance_hair_colour_limit();
    if (!(mem_s8(rec + 598) < hair_count))
        mem_w8(rec + 598, 0);

    // The items, each 0 when not under its count (signed compare: a negative item passes).
    s32 body = mem_s8(app + 0);  // s5
    if (!(body < (s8)appearance_body_limit()))
        body = 0;
    s32 lower = mem_s8(app + 3);  // s6
    if (!(lower < (s8)appearance_lower_limit()))  // the asm sets a0 = body; the callee does not read it
        lower = 0;
    s32 upper = mem_s8(app + 6);  // s7
    if (!(upper < (s8)appearance_upper_limit(body, lower)))
        upper = 0;
    s32 head = mem_s8(app + 51);  // fp
    if (!(head < (s8)appearance_headwear_limit(body, lower)))
        head = 0;
    s32 detail = mem_s8(app + 24);  // s2: face detail item
    if (!(detail < (s8)appearance_face_detail_limit()))  // a0/a1 = app[9], app[12] set up, not read
        detail = 0;

    // 0x80017A9C: base body meshes (17 slots of the list 0x80047104) and palettes (texture = palette + 1).
    u32 meshes = mem_u32(0x80044020 + (u32)(4 * body));    // u32[body]: s16[17] meshes
    u32 palettes = mem_u32(0x80044060 + (u32)(4 * body));  // u32[body]: s16[17] palettes
    if (rec != 0) {
        if (meshes != 0) {
            for (u32 i = 0; i < 17; i++) {
                s16 m = mem_s16(meshes + 2 * i);
                if (m != 0)
                    mem_w16(rec + (u32)(8 * (s32)mem_s8(0x80047104 + i)), (u16)m);
            }
        }
        if (palettes != 0) {
            for (u32 p = 0x80047104; p < 0x80047115; p++, palettes += 2) {
                s16 pal = mem_s16(palettes);
                if (pal != 0) {
                    u32 part = rec + (u32)(8 * (s32)mem_s8(p));
                    mem_w16(part + 4, (u16)pal);
                    mem_w16(part + 2, (u16)(mem_u16(palettes) + 1));
                    for (u32 j = 0; j < 2; j++)
                        mem_w8(rec + (u32)(8 * (s32)mem_s8(p)) + j + 6, mem_u8(app + j + 1));
                }
            }
        }
    }

    // Extra parts of an item's layer list `list` (u8 kind at +35): three meshes (+176 + 8t) with their codes
    // (+586 + 2t), the kind's code word +592; then the colour bytes +584 / +585 = app[c], app[c + 1].
    auto put_extras = [rec, app, body](u32 list, u32 c) {
        u32 kind = mem_u8(list + 35);
        if (kind != 0) {
            u32 codes = mem_u32(0x80043C68 + 4 * kind);  // t2: u32[kind] -> s16 codes
            u32 row = mem_u32(mem_u32(0x80043CE8 + 4 * kind) + 4 * ((u32)body & 0xFF));  // u32[kind] -> u32[body]
            mem_w16(rec + 592, mem_u16(row + 6));
            for (u32 t = 0; t < 3; t++) {
                u32 n = 22 + t;
                s16 code = mem_s16(codes + (u32)(2 * (s32)mem_s8(0x80041ECA + n)));  // s8 code index per extra part
                s8 pal_idx = (s8)mem_u8(0x80041ECE + n);                              // s8 palette index per extra part
                if (code != 0) {
                    mem_w16(rec + 586 + 2 * t, (u16)code);
                    u32 part = rec + 176 + 8 * t;
                    mem_w16(part + 0, mem_u16(row + 2 * t));
                    u32 pal_at = codes + (u32)(2 * (s32)pal_idx);
                    mem_w16(part + 2, (u16)(mem_u16(pal_at) + 1));
                    mem_w16(part + 4, mem_u16(pal_at));
                }
            }
        }
        for (u32 j = 0; j < 2; j++)
            mem_w8(rec + 584 + j, mem_u8(app + c + j));
    };

    // 0x80017B8C: lower item meshes.
    put_meshes(mem_u32(mem_u32(0x80044D04 + (u32)(4 * lower)) + (u32)(4 * body)), 0x80047104);
    // 0x80017C10: lower item layers at +200, colours app[4..5].
    put_layers(rec + 200, mem_u32(0x80044E60 + (u32)(4 * lower)), 0x80047104, app + 3);
    // 0x80017C94: its extra parts, colours +584 = app[4..5].
    put_extras(mem_u32(0x80044E60 + (u32)(4 * lower)), 4);
    {
        u32 tbl = mem_u32(0x80044D04 + (u32)(4 * lower));
        if (tbl == 0x800429E0 || tbl == 0x80042C28)
            mem_w32(rec + 580, mem_u32(rec + 580) | 0x10);
    }

    // 0x80017DD8: head wear.
    if (head != 0) {
        u32 tbl = mem_u32(0x80045B64 + (u32)(4 * head));  // u32[head] -> u32[body] mesh lists
        if (tbl != 0)
            put_meshes(mem_u32(tbl + (u32)(4 * body)), 0x80047104);
        u32 layers = mem_u32(0x80045BB8 + (u32)(4 * head));
        if (layers != 0) {
            put_layers(rec + 336, layers, 0x80047104, app + 51);
            if (mem_s16(rec + 336) != 0) {
                // lwl / lwr: the first head wear layer entry replaces the first lower item one
                for (u32 k = 0; k < 4; k++)
                    mem_w8(rec + 200 + k, mem_u8(rec + 336 + k));
            }
            if (mem_s16(mem_u32(0x80044E60 + (u32)(4 * lower)) + 34) == 0) {
                put_extras(mem_u32(0x80045BB8 + (u32)(4 * head)), 52);
                // 0x8001802C: extra-part meshes 4659-4716 are shifted by the face row step of app[15]
                u32 part = rec + 176;
                for (u32 n = 22; n < 25; n++, part += 8) {
                    u16 m = mem_u16(part);
                    if ((u32)(m - 4659) < 58) {
                        s8 row = mem_s8(0x80046790 + (u32)(s32)mem_s8(app + 15));  // s8[face]: face row
                        s8 step = (s8)mem_u8(0x8004655C + (u32)(s32)row);
                        mem_w16(part, (u16)(m + step));
                    }
                }
            }
        }

        // 0x80018084: the head wear's face layer.
        s32 face = mem_s8(0x80045C0C + (u32)head);  // s8[head]
        if (face != 0) {
            s8 det_flags = mem_s8(0x80046808 + (u32)detail);  // s8[detail]
            if (det_flags == 0 && head == 2) {
                detail = face;  // head wear 2: the face layer becomes the face detail item
            } else {
                mem_w16(rec + 576, (u16)(face + 4563));
                mem_w16(rec + 578, 4398);
                u8 a12 = mem_u8(app + 12);
                if ((u16)detail < 32 && a12 < 51) {
                    s8 shift = mem_s8(0x800467E8 + (u32)(s32)mem_s8(0x80045C0C + (u32)head));
                    if (shift >= 0)
                        mem_w8(rec + 596, (u8)(mem_u8(0x8004659C + (u32)(s32)(s8)a12) - shift));
                }
            }
        }
        if (head == 18)
            mem_w32(rec + 580, mem_u32(rec + 580) | 0x40);
    }

    // 0x80018150: upper item, only when the head wear has no mesh table.
    if (upper != 0 && mem_u32(0x80045B64 + (u32)(4 * head)) == 0) {
        put_meshes(mem_u32(mem_u32(0x80045004 + (u32)(4 * upper)) + (u32)(4 * body)), 0x80047104);
        put_layers(rec + 268, mem_u32(0x80045914 + (u32)(4 * upper)), 0x80047104, app + 6);
        if (mem_s16(mem_u32(0x80044E60 + (u32)(4 * lower)) + 34) == 0)
            put_extras(mem_u32(0x80045914 + (u32)(4 * upper)), 7);
        u32 tbl = mem_u32(0x80045004 + (u32)(4 * upper));
        if (tbl == 0x80042B04 || tbl == 0x80042DFC || tbl == 0x80043218)
            mem_w32(rec + 580, mem_u32(rec + 580) | 0x10);
    }

    // 0x800183E8: the first set layer of head wear (+344), upper (+276), lower (+208): its file + 1 is read.
    s16 layer = mem_s16(rec + 344);
    if (layer == 0)
        layer = mem_s16(rec + 276);
    if (layer == 0)
        layer = mem_s16(rec + 208);
    if (layer != 0) {
        u16 id = (u16)(layer + 1);
        u32 info[4];  // file_lookup's record (sp+16)
        file_lookup(info, id);
        u32 buf = heap_alloc(info[2]);
        u32 info2[4];  // file_read's record (sp+32)
        file_read(info2, id, buf);
        if (mem_u8(buf) == 63) {
            u32 base = mem_u32(0x80044020 + (u32)(4 * body));
            if (mem_s16(rec + (u32)(8 * (s32)mem_s8(0x80047106))) == mem_s16(base + 4)) {
                // part 3's mesh (list entry 2) is still the base body's: the alternative body meshes
                u32 alt = mem_u32(0x80044040 + (u32)(4 * body));  // u32[body]: s16[17] meshes
                if (rec != 0) {
                    if (alt != 0) {
                        for (u32 i = 0; i < 17; i++) {
                            s16 m = mem_s16(alt + 2 * i);
                            if (m != 0)
                                mem_w16(rec + (u32)(8 * (s32)mem_s8(0x80047104 + i)), (u16)m);
                        }
                    }
                    // ? the original then runs the palette loop of 0x80017B04 with its list pointer set to 0
                    // (0x80018490), so it never runs: no palettes here
                }
            }
            file_ok = 1;
        }
        heap_free(buf);  // heap free
    }

    // 0x8001856C: item 27: meshes and layers (+476).
    {
        s32 item = mem_s8(app + 27);
        if (item < (s8)appearance_item27_limit(body, lower, upper)) {
            put_meshes(mem_u32(mem_u32(0x80045CAC + (u32)(4 * item)) + (u32)(4 * body)), 0x80047118);
            put_layers(rec + 476, mem_u32(0x80045CC8 + (u32)(4 * mem_s8(app + 27))), 0x80047118, app + 27);
        }
    }
    // 0x80018694: item 30: layers (+500).
    {
        s32 item = mem_s8(app + 30);
        if (item < (s8)appearance_item30_limit(body, lower, upper))
            put_layers(rec + 500, mem_u32(0x80045CF8 + (u32)(4 * item)), 0x80047120, app + 30);
    }
    // 0x80018748: item 33: layers (+508), same table.
    {
        s32 item = mem_s8(app + 33);
        if (item < (s8)appearance_item30_limit(body, lower, upper))
            put_layers(rec + 508, mem_u32(0x80045CF8 + (u32)(4 * item)), 0x80047124, app + 33);
    }
    // 0x800187FC: item 36: layers (+404), colour 1 from the skin tone; +412 when the file read found byte 63.
    {
        s32 item = mem_s8(app + 36);
        if (item < (s8)appearance_item36_limit()) {
            if (mem_u32(0x80047060 + (u32)(4 * item)) != 0) {
                u8 col = mem_u8(0x800470CC + (u32)(s32)mem_s8(rec + 597));  // u8[tone]
                u32 list = mem_u32(0x80047060 + (u32)(4 * mem_s8(app + 36)));
                mem_w8(app + 37, col);
                put_layers(rec + 404, list, 0x80047104, app + 36);
                if (file_ok != 0)
                    mem_w16(rec + 412, mem_u16(mem_u32(0x80047060 + (u32)(4 * mem_s8(app + 36))) + 34));
                mem_w8(app + 37, 0);
            }
        }
    }
    // 0x80018900: item 39: layers (+472).
    {
        s32 item = mem_s8(app + 39);
        if (item < (s8)appearance_item39_limit(body, lower, upper))
            put_layers(rec + 472, mem_u32(0x80045D28 + (u32)(4 * item)), 0x80047128, app + 39);
    }
    // 0x800189B4: item 42: layers (+516).
    {
        s32 item = mem_s8(app + 42);
        if (item < (s8)appearance_item42_limit(body, lower, upper))
            put_layers(rec + 516, mem_u32(0x80045D8C + (u32)(4 * item)), 0x80047130, app + 42);
    }
    // 0x80018A68: item 45: layers (+524), same table.
    {
        s32 item = mem_s8(app + 45);
        if (item < (s8)appearance_item42_limit(body, lower, upper))
            put_layers(rec + 524, mem_u32(0x80045D8C + (u32)(4 * item)), 0x80047134, app + 45);
    }
    // 0x80018B1C: item 48: meshes and layers (+532); then by the lower item's mesh table: flag 0x08, or the
    // layer files +532 / +540 (parts 6 / 13) cleared where the lower item has a mesh for that part (entries 3 / 10).
    {
        s32 item = mem_s8(app + 48);
        if (item < (s8)appearance_item48_limit(body, lower, upper)) {
            put_meshes(mem_u32(0x80045EE8 + (u32)(4 * item)), 0x80047138);
            put_layers(rec + 532, mem_u32(0x80045F68 + (u32)(4 * mem_s8(app + 48))), 0x80047138, app + 48);
            u32 tbl_at = 0x80044D04 + (u32)(4 * lower);
            u32 tbl = mem_u32(tbl_at);
            if (tbl == 0x80042518 || tbl == 0x800425F0 || tbl == 0x80042224) {
                mem_w32(rec + 580, mem_u32(rec + 580) | 0x8);
            } else {
                if (mem_s16(mem_u32(tbl + (u32)(4 * body)) + 6) != 0)
                    mem_w16(rec + 532, 0);
                if (mem_s16(mem_u32(mem_u32(tbl_at) + (u32)(4 * body)) + 20) != 0)
                    mem_w16(rec + 540, 0);
            }
        }
    }

    // 0x80018CC0: neck (+32), head (+40) and face (+160) meshes.
    u8 head_set = mem_u8(0x80044014 + (u32)body);  // u8[body]
    u32 entry_at;
    s32 a9 = mem_s8(app + 9);
    if (a9 < (s8)appearance_item9_limit()) {
        u8 row = mem_u8(0x80046790 + (u32)(s32)mem_s8(app + 15));  // face row of app[15]
        if (row < 16) {
            u32 rows = mem_u32(0x80046510 + (u32)(4 * (s32)(s8)row));
            entry_at = mem_u32(rows + (u32)(4 * (s32)(s8)head_set)) + (u32)(4 * a9);
        } else {
            entry_at = mem_u32(mem_u32(0x80046510) + (u32)(4 * (s32)(s8)head_set));
        }
    } else {
        entry_at = mem_u32(mem_u32(0x80046510) + (u32)(4 * (s32)(s8)head_set));
    }
    u32 entry = mem_u32(entry_at);  // s16 head, neck, face meshes
    mem_w16(rec + 160, mem_u16(entry + 4));
    mem_w16(rec + 32, mem_u16(entry + 2));
    u32 flags = mem_u32(rec + 580);
    mem_w16(rec + 40, mem_u16(entry + 0));

    if ((flags & 0x1) == 0) {
        // 0x80018D7C: skin palettes and head textures by the skin tone.
        s32 tone = mem_s8(rec + 597);
        mem_w16(rec + 172, 0);
        mem_w16(rec + 170, 0);
        mem_w16(rec + 164, mem_u16(0x80046538 + (u32)(2 * tone)));
        mem_w16(rec + 36, mem_u16(0x80046550 + (u32)(2 * mem_s8(rec + 597))));
        u16 head_pal = mem_u16(0x80046544 + (u32)(2 * mem_s8(rec + 597)));
        mem_w16(rec + 162, 4431);
        mem_w16(rec + 44, head_pal);
        s32 a12 = mem_s8(app + 12);
        if (a12 < (s8)appearance_item12_limit(mem_s8(app + 9)))
            mem_w16(rec + 162, (u16)(mem_u16(rec + 162) + a12));
        mem_w16(rec + 34, 4400);
        mem_w16(rec + 42, 4399);

        // 0x80018E10: face layers +548..+558 by app[15].
        bool face_layers = false;
        if (mem_s8(app + 15) != 0) {
            s8 cnt = (s8)appearance_item15_limit(mem_s8(app + 9), mem_s8(app + 12));
            if (mem_s8(app + 15) < cnt)
                face_layers = true;
        }
        if (face_layers) {
            mem_w16(rec + 550, mem_u16(mem_u32(0x80046644 + (u32)(4 * mem_s8(rec + 597))) +
                                       (u32)(2 * mem_s8(rec + 598))));
            mem_w16(rec + 548, mem_u16(mem_u32(0x80046750 + (u32)(4 * mem_s8(app + 15)))));
            mem_w16(rec + 554, mem_u16(mem_u32(0x80046688 + (u32)(4 * mem_s8(rec + 597))) +
                                       (u32)(2 * mem_s8(rec + 598))));
            mem_w16(rec + 552, mem_u16(mem_u32(0x80046750 + (u32)(4 * mem_s8(app + 15))) + 2));
            mem_w16(rec + 558, mem_u16(mem_u32(0x80046600 + (u32)(4 * mem_s8(rec + 597))) +
                                       (u32)(2 * mem_s8(rec + 598))));
            s16 v = mem_s16(mem_u32(0x80046750 + (u32)(4 * mem_s8(app + 15))) + 4);
            if (v == 0) {
                mem_w16(rec + 556, 4482);
                s8 cnt = (s8)appearance_item18_limit(mem_s8(app + 9), mem_s8(app + 12), mem_s8(app + 15));
                s32 a18 = mem_s8(app + 18);
                if (a18 < cnt)
                    mem_w16(rec + 556, (u16)(mem_u16(rec + 556) + a18));
            } else if (v <= 0) {
                mem_w16(rec + 556, 0);
            } else {
                mem_w16(rec + 556, (u16)v);
            }
        } else {
            mem_w16(rec + 550, 0);
            mem_w16(rec + 548, 0);
            mem_w16(rec + 554, 0);
            mem_w16(rec + 552, 0);
            mem_w16(rec + 558, 0);
            mem_w16(rec + 556, 0);
        }

        // 0x80018F74: +560 / +562, app[21] (file 4532 + n, +594 row shift).
        u16 pal562 = mem_u16(mem_u32(0x800466BC + (u32)(4 * mem_s8(rec + 597))) + (u32)(2 * mem_s8(rec + 598)));
        mem_w16(rec + 560, 0);
        mem_w16(rec + 562, pal562);
        if (mem_s8(app + 21) > 0) {
            s8 cnt = (s8)appearance_item21_limit();  // a0/a1 = app[9], app[12] set up, not read
            s32 a21 = mem_s8(app + 21);
            if (a21 < cnt) {
                mem_w16(rec + 560, (u16)(a21 + 4532));
                u8 b12 = mem_u8(app + 12);
                if (b12 < 51) {
                    u8 b21 = mem_u8(app + 21);
                    if (b21 < 32)
                        mem_w8(rec + 594, (u8)(mem_u8(0x80046568 + (u32)(s32)(s8)b12) -
                                               mem_u8(0x800467A0 + (u32)(s32)(s8)b21)));
                }
            }
        }

        // 0x80019024: face detail (+564..+578, +595).
        if ((s16)detail > 0) {
            u16 file = (u16)(detail + 4563);
            mem_w16(rec + 564, file);
            s8 shift = mem_s8(0x800467E8 + (u32)(s32)(s16)detail);  // s8[detail]: row shift, or ~index
            if (shift >= 0) {
                s16 f = (s16)file;
                if (f == 4572)
                    mem_w16(rec + 572, 4427);
                else if (f != 4586)
                    mem_w16(rec + 572, 0);
                else
                    mem_w16(rec + 572, 4430);
                mem_w16(rec + 568, 0);
            } else {
                u32 pair = mem_u32(0x800467D4 + (u32)(4 * (s32)(s8)~shift));  // u32[~shift] -> s16 (+568, +572)
                mem_w16(rec + 568, mem_u16(pair));
                mem_w16(rec + 572, mem_u16(mem_u32(0x800467D4 + (u32)(4 * (s32)(s8)~shift)) + 2));
            }
            if (mem_s8(0x800467E8 + (u32)(s32)(s16)detail) != -1) {
                if (mem_s8(0x80046828 + (u32)(s32)mem_s8(app + 15)) == 0)
                    mem_w16(rec + 568, 0);
            }
            if (mem_s8(0x80046808 + (u32)(s32)(s16)detail) == 1)
                mem_w16(rec + 576, 0);
            mem_w16(rec + 566, 4398);
            mem_w16(rec + 570, 4398);
            mem_w16(rec + 574, 4398);
            u8 b12 = mem_u8(app + 12);
            if ((u16)detail < 32 && b12 < 51) {
                s8 s = mem_s8(0x800467E8 + (u32)(s32)(s16)detail);
                if (s >= 0)
                    mem_w8(rec + 595, (u8)(mem_u8(0x8004659C + (u32)(s32)(s8)b12) - s));
            }
        }

        // 0x8001915C: head wear 12.
        if ((s16)head == 12) {
            mem_w16(rec + 32, 5450);
            u32 f = mem_u32(rec + 580);
            mem_w16(rec + 40, 5451);
            mem_w16(rec + 36, 5337);
            mem_w16(rec + 34, 5338);
            mem_w16(rec + 44, 5335);
            mem_w16(rec + 42, 5336);
            mem_w32(rec + 580, f | 0x20);
        }
        return;
    }

    // 0x80019184: flag 0x01 set: flag 0x02 and fixed meshes / textures.
    mem_w32(rec + 580, flags | 0x2);
    if ((s16)head == 12) {
        u32 f = mem_u32(rec + 580);
        mem_w16(rec + 160, 4732);
        mem_w16(rec + 32, 5450);
        mem_w16(rec + 40, 5451);
        mem_w16(rec + 164, 4723);
        mem_w16(rec + 162, 4724);
        mem_w16(rec + 36, 5337);
        mem_w16(rec + 34, 5338);
        mem_w16(rec + 44, 5335);
        mem_w16(rec + 42, 5336);
        mem_w32(rec + 580, f | 0x20);
    } else {
        mem_w16(rec + 160, 4729);
        mem_w16(rec + 32, 4728);
        mem_w16(rec + 40, 4727);
        mem_w16(rec + 164, 4721);
        mem_w16(rec + 162, 4722);
        mem_w16(rec + 36, 4719);
        mem_w16(rec + 34, 4720);
        mem_w16(rec + 44, 4717);
        mem_w16(rec + 42, 4718);
    }
}

// N64 0x80019268: fills a 600-byte appearance record `rec` (the record appearance_layers_stamp reads; an N64 address) from
// the source record `src` (N64 address) by its kind byte src+3 (0 when it is not 0..11, compared unsigned).
// - rec+580 |= 0x04 (before the rec == 0 test)
// - rec != 0: the kind's table 0x80046AA8[kind] (17 s16 files): each nonzero file to rec + 8 * part (+0), the
//   part from the byte list 0x80047104; then the shared table at word 0x80044068 (17 s16 files): each nonzero file
//   to rec + 8 * part +4, file + 1 to +2, src+1..+2 to +6..+7
// - the kind's table 0x80046C88[kind] (s16 files, walked while the list 0x80047104 is nonzero): each nonzero file
//   to rec +200 + 4 i, src+4..+5 to the next two bytes
// - byte +35 of that same record, when nonzero, picks entries of 0x80043CE8 / 0x80043C68: rec+592 and up to three
//   (file, file + 1, file) triples at rec+176 + 8 i, their key at rec+586 + 2 i
// - src+4..+5 to rec+584..+585; nine u16 from the kind's record 0x800468C8[kind] to rec+32..+44 / +160..+164
// - kind 6: rec+516 = rec+524 = 4900, src+4..+5 after each
void appearance_build_preset(u32 src, u32 rec) {
    s32 kind = mem_s8(src + 3);  // t5
    if ((u32)kind >= 12)         // sltiu: negative kinds become 0 too
        kind = 0;
    mem_w32(rec + 580, mem_u32(rec + 580) | 0x4);
    const u32 k4 = (u32)(s32)(s16)kind * 4;
    u32 files_a = mem_u32(0x80046AA8 + k4);  // a2: the kind's 17-file table
    u32 files_b = mem_u32(0x80044068);       // a3: one shared 17-file table
    if (rec != 0) {
        if (files_a != 0) {
            for (u32 i = 0; i < 17; i++, files_a += 2) {
                const s16 file = mem_s16(files_a);
                if (file != 0) {
                    const s32 part = mem_s8(0x80047104 + i);  // the part list
                    mem_w16(rec + (u32)(part * 8), (u16)file);
                }
            }
        }
        if (files_b != 0) {
            for (u32 p = 0x80047104; p < 0x80047115; p++, files_b += 2) {
                const s16 file = mem_s16(files_b);
                if (file == 0)
                    continue;
                mem_w16(rec + (u32)(mem_s8(p) * 8) + 4, (u16)file);
                const u16 f = mem_u16(files_b);
                mem_w16(rec + (u32)(mem_s8(p) * 8) + 2, (u16)(f + 1));
                for (u32 j = 0; j < 2; j++)
                    mem_w8(rec + (u32)(mem_s8(p) * 8) + j + 6, mem_u8(src + j + 1));
            }
        }
    }
    u32 files_c = mem_u32(0x80046C88 + k4);  // t1: the kind's record (s16 files)
    if (rec + 200 != 0 && files_c != 0 && mem_s8(0x80047104) != 0) {  // ? rec + 200 == 0 tested literally
        u32 p = 0x80047104;
        u32 dst = rec + 200;
        do {
            const s16 file = mem_s16(files_c);
            if (file != 0) {
                mem_w16(dst, (u16)file);
                for (u32 j = 0; j < 2; j++)
                    mem_w8(dst + 2 + j, mem_u8(src + 3 + 1 + j));  // src+4..+5
            }
            p++;
            files_c += 2;
            dst += 4;
        } while (mem_s8(p) != 0);
    }
    const u32 n = mem_u8(mem_u32(0x80046C88 + k4) + 35);  // ? read with no check that the record is nonzero
    if (n != 0) {
        const u32 ent = mem_u32(0x80043CE8 + n * 4);
        const u32 keys = mem_u32(ent + 8);              // a3 / v1
        const u32 shorts = mem_u32(0x80043C68 + n * 4);  // t3
        mem_w16(rec + 592, mem_u16(keys + 6));
        for (u32 i = 0; i < 3; i++) {
            const s32 ia = mem_s8(0x80041EE0 + i);  // 0x80041ECA + 22 + i
            const s16 file = mem_s16(shorts + (u32)(ia * 2));
            const u8 ib = mem_u8(0x80041EE4 + i);   // 0x80041ECE + 22 + i
            if (file == 0)
                continue;
            mem_w16(rec + 586 + 2 * i, (u16)file);
            const u32 out = rec + 176 + 8 * i;
            const u32 q = shorts + (u32)((s32)(s8)ib * 2);
            mem_w16(out, mem_u16(keys + 2 * i));
            mem_w16(out + 2, (u16)(mem_u16(q) + 1));
            mem_w16(out + 4, mem_u16(q));
        }
    }
    for (u32 j = 0; j < 2; j++)
        mem_w8(rec + 584 + j, mem_u8(src + 4 + j));
    const s32 ks = (s16)kind;
    const u32 tbl = 0x800468C8 + (u32)(ks * 4);  // per-kind record pointers (each field re-read through it)
    mem_w16(rec + 160, mem_u16(mem_u32(tbl) + 4));
    mem_w16(rec + 32, mem_u16(mem_u32(tbl) + 2));
    mem_w16(rec + 40, mem_u16(mem_u32(tbl) + 0));
    mem_w16(rec + 164, mem_u16(mem_u32(tbl) + 10));
    mem_w16(rec + 36, mem_u16(mem_u32(tbl) + 8));
    mem_w16(rec + 44, mem_u16(mem_u32(tbl) + 6));
    mem_w16(rec + 162, (u16)(mem_u16(mem_u32(tbl) + 10) + 1));
    mem_w16(rec + 34, (u16)(mem_u16(mem_u32(tbl) + 8) + 1));
    mem_w16(rec + 42, (u16)(mem_u16(mem_u32(tbl) + 6) + 1));
    if (ks == 6) {
        mem_w16(rec + 516, 4900);
        for (u32 j = 0; j < 2; j++)
            mem_w8(rec + 518 + j, mem_u8(src + 4 + j));
        mem_w16(rec + 524, 4900);
        for (u32 j = 0; j < 2; j++)
            mem_w8(rec + 526 + j, mem_u8(src + 4 + j));
    }
}

// N64 0x800195FC: clears the 600-byte appearance record `rec` and fills it from `src`: with appearance_build when
// (s8)src+9 is below (s8)appearance_item9_limit() (5), else with appearance_build_preset (both N64 addresses).
void appearance_record_fill(u32 src, u32 rec) {
    mem_zero(rec, 600);
    const s32 limit = (s8)appearance_item9_limit();
    if (mem_s8(src + 9) < limit)
        appearance_build(src, rec);
    else
        appearance_build_preset(src, rec);
}

// appearance_record_fill (0x800195FC) on a host copy of the caller's stack buffer (wrestler_model_build's 63-byte appearance): the
// bytes go to the A_STACK stand-in, as the other stack buffers of this decomp, and the N64-address form reads them there.
void appearance_record_fill(const u8 *app, u32 rec) {
    const u32 src = A_STACK + 24;  // the appearance's place in the original caller's frame (sp+24)
    for (u32 k = 0; k < 63; k++)
        mem_w8(src + k, app[k]);
    appearance_record_fill(src, rec);
}

// N64 0x8001966C: empty.
void model_record_nullsub(u32 rec) { (void)rec; }

// The body of layers_stamp (0x80019674) for both forms of its entry list: `entries` an N64 address, or `host` a
// host copy (model_build_textures passes a stack buffer of 17 entries). Not an N64 function of its own.
static void func_80019674_core(s16 slot, u32 entries, const u8 *host, u32 list, u8 band, s32 row) {
    const u32 parts = 0x8009B0D0 + 1300 * (u32)(s32)slot;  // s4 + s5: the slot's part records (52 bytes each)
    const s32 row8 = (s8)row;                             // s6
    u32 i = 0;                                             // entry number (s1 steps 4 bytes per list byte)
    for (u32 p = list; mem_s8(p) != 0; p++, i++) {
        if (host && i >= 17)
            WM_UNDECOMPILED("layers_stamp: entry list longer than the 17-entry stack buffer");  // original does not check
        const s16 file = host ? (s16)(((u32)host[4 * i] << 8) | host[4 * i + 1]) : mem_s16(entries + 4 * i);
        if (file == 0)
            continue;
        const s32 part = mem_s8(p);
        const s8 kind = mem_s8(0x800470D4 + (u32)part);  // per-part texture kind
        if (kind == 0)
            continue;
        const u32 t = parts + 52 * (u32)part;
        u8 band_arg;
        if (kind == 8) {
            texture_stamp_layer(t, (u16)(s16)(file + 1), (u16)file, band, 32, 0, row8);
            band_arg = band;
        } else {
            texture_load_bind(t, (s32)(s16)(file + 1), (s32)file);
            band_arg = 0;
        }
        u8 cols[4];  // the entry's 4 bytes (band_recolour reads +2 / +3)
        for (u32 k = 0; k < 4; k++)
            cols[k] = host ? host[4 * i + k] : mem_u8(entries + 4 * i + k);
        band_recolour(slot, cols, (s16)mem_s8(p), (s32)band_arg);
    }
}

// N64 0x80019674 with the entries at an N64 address (the appearance record's lists). Same code as above.
// No Mercy: layers_stamp (0x800199CC). Medium confidence.
void layers_stamp(s16 slot, u32 entries, u32 list, u8 band, s32 row) {
    func_80019674_core(slot, entries, nullptr, list, band, row);
}

// N64 0x80019674 with the entries in a host copy of the caller's stack buffer (model_build_textures). Same code as above.
void layers_stamp(s16 slot, const u8 *entries, u32 list, u8 band, s32 row) {
    func_80019674_core(slot, 0, entries, list, band, row);
}

// N64 0x8001A4CC: scans the 16 palette keys of band `band` (u16 at pal + 2 ((band + 16) & 0xFF) + 2 k; the
// colour 32 bytes before it) for each of the two key fields (masks 0x80047154, shifts 0x80047158). A key with no bits
// outside the field and >= 2 sets result bit 1 << field. Field value < 16: the largest key so far (best[f], kept
// across calls) wins and its colour goes to out[f]. Field value >= 16: the smallest value is kept locally, and its
// colour goes to out[f] only when best[f] is still 0 after the band. Returns the field bits.
// `out` / `best`: the caller's stack arrays of two u16 (host).
// No Mercy: layer_palette_scan (0x800196F0).
u32 layer_palette_scan(u32 pal, s32 band, u16 *out, u16 *best) {
    u32 result = 0;      // a0
    u16 low_val[2];      // sp+0: the smallest field value >= 16 (starts 255)
    u16 low_colour[2];   // sp+8: its colour
    for (u32 f = 0; f < 2; f++) {
        u32 t4 = (u32)(band + 16) & 0xFF;
        const u32 end = t4 + 16;
        low_val[f] = 255;
        low_colour[f] = 0;
        if (t4 < end) {  // always (t4 <= 255)
            u32 at = pal + 2 * t4;  // t2
            do {
                const u16 key = mem_u16(at);
                const u16 mask = mem_u16(0x80047154 + 2 * f);
                if (((u32)key & ~(u32)mask) == 0 && key >= 2) {
                    const u32 shift = mem_u8(0x80047158 + f);
                    const u32 v = (u32)((s32)((u32)mask & (u32)key) >> shift);
                    const u16 val = (u16)v;
                    result |= 1u << f;
                    if (val < 16) {
                        if (best[f] < key) {
                            best[f] = key;
                            out[f] = mem_u16(at - 32);
                        }
                    } else if (val < low_val[f]) {
                        low_val[f] = (u16)v;
                        low_colour[f] = mem_u16(at - 32);
                    }
                }
                t4++;
                at += 2;
            } while (t4 < end);
        }
        if (best[f] == 0)
            out[f] = low_colour[f];
    }
    return result;
}

// N64 0x8001A65C: runs layer_palette_scan over the palettes (+36) of slot `slot`'s parts named by the 0-ended list
// `list` whose entry (s16 at `entries` + 4 i) is nonzero and whose kind (0x800470D4[part]) is nonzero: band
// `band` & 0xFF for kind 8, else 0. best / out start at 0 and are shared by all parts. Stores the two out colours
// at `dst` (N64 address) when nonzero; returns the OR of the field bits.
// No Mercy: layer_palette_keys (0x80019890).
u32 layer_palette_keys(s16 slot, u32 entries, u32 list, s32 band, u32 dst) {
    u16 best[2];  // sp+16
    u16 out[2];   // sp+24
    for (u32 f = 0; f < 2; f++) {
        best[f] = 0;
        out[f] = 0;
    }
    u32 bits = 0;  // s0
    const u32 parts = 1300 * (u32)(s32)slot;  // s3
    u32 ent = entries;
    for (u32 p = list; mem_s8(p) != 0; p++, ent += 4) {
        if (mem_s16(ent) == 0)
            continue;
        const s32 part = mem_s8(p);
        const s8 kind = mem_s8(0x800470D4 + (u32)part);
        if (kind == 0)
            continue;
        const u32 pal = mem_u32(0x8009B0F4 + 52 * (u32)part + parts);  // the part record's palette (+36)
        const s32 b = (kind == 8) ? (s32)((u32)band & 0xFF) : 0;
        bits |= layer_palette_scan(pal, b, out, best);
    }
    if (dst != 0)
        for (u32 f = 0; f < 2; f++)
            mem_w16(dst + 2 * f, out[f]);
    return bits;
}

// N64 0x8001A7C8: returns 5 (appearance_build's limit for src+1, stored at rec+597).
s32 appearance_skin_tone_limit() { return 5; }

// N64 0x8001A7D0: returns 7 (appearance_build's limit for src+10, stored at rec+598).
s32 appearance_hair_colour_limit() { return 7; }

// N64 0x8001A7D8: returns 8.
s32 appearance_body_limit() { return 8; }

// N64 0x8001A7E0: returns 87.
s32 appearance_lower_limit() { return 87; }

// N64 0x8001A7E8: option count for one appearance slot of the wrestler-appearance builder (called by appearance_build
// and the menu overlay). Reads the record that the pointer table 0x80044E60 holds for index `idx`: 0x3A (58) when the
// record's s16 words +4, +2 and +34 are all zero, else 0. appearance_build uses item 0 when its byte is not below this.
s32 appearance_upper_limit(s8 unused_a0, s8 idx) {
    (void)unused_a0;  // a0 is set up by the caller but never read
    u32 rec = mem_u32(0x80044E60 + (u32)((s32)idx * 4));  // pointer table 0x80044E60 (s8 index, not checked)
    if (mem_s16(rec + 4) != 0)
        return 0;
    if (mem_s16(rec + 2) != 0)
        return 0;
    return mem_s16(rec + 34) == 0 ? 0x3A : 0;  // sltiu / subu / andi 0x3A
}

// N64 0x8001A82C: option count for another appearance slot (caller appearance_build). Same record as appearance_upper_limit
// (pointer table 0x80044E60 at `idx`): 21 when its s16 words +4, +2 and +34 are all zero, else 10.
s32 appearance_headwear_limit(s8 unused_a0, s8 idx) {
    (void)unused_a0;  // a0 is set up by the caller but never read
    u32 rec = mem_u32(0x80044E60 + (u32)((s32)idx * 4));  // pointer table 0x80044E60 (s8 index, not checked)
    if (mem_s16(rec + 4) != 0)
        return 10;
    if (mem_s16(rec + 2) != 0)
        return 10;
    if (mem_s16(rec + 34) == 0)
        return 21;
    return 10;
}

// N64 0x8001A86C: constant option count (7) for an appearance slot (caller appearance_build passes three s8 values,
// not read).
s32 appearance_item27_limit(s8 a0, s8 a1, s8 a2) {
    (void)a0; (void)a1; (void)a2;
    return 7;
}

// N64 0x8001A874: constant option count (6) for an appearance slot (caller appearance_build passes three s8 values,
// not read).
s32 appearance_item30_limit(s8 a0, s8 a1, s8 a2) {
    (void)a0; (void)a1; (void)a2;
    return 6;
}

// N64 0x8001A87C: constant option count (7) for an appearance slot (caller appearance_build passes three s8 values,
// not read).
s32 appearance_item39_limit(s8 a0, s8 a1, s8 a2) {
    (void)a0; (void)a1; (void)a2;
    return 7;
}

// N64 0x8001A884: constant option count (19) for an appearance slot (caller appearance_build passes three s8 values,
// not read).
s32 appearance_item42_limit(s8 a0, s8 a1, s8 a2) {
    (void)a0; (void)a1; (void)a2;
    return 19;
}

// N64 0x8001A88C: constant option count (32) for an appearance slot (caller appearance_build passes three s8 values,
// not read).
s32 appearance_item48_limit(s8 a0, s8 a1, s8 a2) {
    (void)a0; (void)a1; (void)a2;
    return 32;
}

// N64 0x8001A894: constant option count (27) for an appearance slot (caller appearance_build, no arguments set up).
s32 appearance_item36_limit() {
    return 27;
}

// N64 0x8001A89C: constant option count (5) for an appearance slot (caller appearance_build, no arguments set up).
s32 appearance_item9_limit() {
    return 5;
}

// N64 0x8001A8A4: constant option count (51) for an appearance slot (caller appearance_build passes one s8, not read).
s32 appearance_item12_limit(s8 a0) {
    (void)a0;
    return 51;
}

// N64 0x8001A8AC: constant option count (16) for an appearance slot (caller appearance_build passes two s8 values,
// not read).
s32 appearance_item15_limit(s8 a0, s8 a1) {
    (void)a0; (void)a1;
    return 16;
}

// N64 0x8001A8B4: option count for an appearance slot (caller appearance_build). Reads the record that the pointer
// table 0x80046750 holds for index `idx` (the third argument): 0x33 (51) when its s16 word +4 is zero, else 0.
s32 appearance_item18_limit(s8 unused_a0, s8 unused_a1, s8 idx) {
    (void)unused_a0; (void)unused_a1;  // set up by the caller but never read
    u32 rec = mem_u32(0x80046750 + (u32)((s32)idx * 4));  // pointer table 0x80046750 (s8 index, not checked)
    return mem_s16(rec + 4) == 0 ? 0x33 : 0;  // sltiu / subu / andi 0x33
}

// N64 0x8001A8DC: returns 32.
s32 appearance_item21_limit() {
    return 32;
}

// N64 0x8001A8E4: returns 32.
s32 appearance_face_detail_limit() {
    return 32;
}

// Not in the original as a function (the asm inlines this loop twice in ring_tick): for each of the 5 part
// records (52 bytes) from `parts`, each of its vertices (count s8 at +2, 16-byte vertices from the pointer at +20):
// a vertex at y >= 91 gets y = 540 - prev when x * z < 0, else 540 + prev; a lower one gets y = -jitter when x is 0,
// else y = jitter when z is 0 (else it keeps its y). Every vertex's alpha byte (+15) is set to `alpha`.
void func_8001BB84_vtx_pass(u32 parts, s32 prev, s32 jitter, u8 alpha) {
    const s32 high = prev + 540;  // t4
    const s32 low = 540 - prev;   // t3
    const s32 neg = -jitter;      // t2
    for (u32 p = 0; p < 5; p++) {
        const u32 rec = parts + 52u * p;
        if (mem_s8(rec + 2) == 0)
            continue;
        u32 vtx = mem_u32(rec + 20);
        // The count is re-read every pass and compared unsigned (sltu) with the sign-extended byte.
        for (u32 i = 0; i < (u32)(s32)mem_s8(rec + 2); i++, vtx += 16) {
            if (!(mem_s16(vtx + 2) < 91)) {
                if ((s32)mem_s16(vtx + 0) * (s32)mem_s16(vtx + 4) < 0)
                    mem_w16(vtx + 2, (u16)low);
                else
                    mem_w16(vtx + 2, (u16)high);
            } else if (mem_s16(vtx + 0) == 0) {
                mem_w16(vtx + 2, (u16)neg);
            } else if (mem_s16(vtx + 4) == 0) {
                mem_w16(vtx + 2, (u16)jitter);
            }
            mem_w8(vtx + 15, alpha);
        }
    }
}
}  // namespace wm2000
