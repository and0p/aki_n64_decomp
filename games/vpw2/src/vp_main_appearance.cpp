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

// N64 0x800188AC: expands the 62-byte appearance `appearance` (host: the caller's stack copy) into the 624-byte model
// record `rec` (0x800A35D0 + 624 x slot; model_record_build zeroes it first): body meshes, outfit / head-wear / accessory
// meshes and texture layers with their colours, the head, face, hair and face-detail files, and the flag word +584.
// Every appearance byte is range-checked against a small constant-returning function (appearance_tone_limit ...) and
// replaced by 0 when out of range; zero colour bytes are filled from default-colour tables.
// - Copies the appearance to the stack (62 bytes). Byte 11 non-zero sets flag 0x1 (the masked-head path at the end).
// - +591 skin tone = byte 1 (< 4; 32 sets flag 0x800; else 0), +592 hair colour = byte 10 (< 8, else 0).
// - Body = byte 0 (< 9), lower = byte 3 (< 121), upper = byte 6 (< appearance_upper_limit), head wear = byte 54 (<
//   appearance_head_wear_limit). Each item's two colour bytes (4/5, 7/8, 55/56) default from 0x80043E40 / 0x80044C7C /
//   0x80045260 [2 item + i]; a non-zero default stores the item at +597 / +598 / +599 and sets flag 0x1000 / 0x2000
//   / 0x4000. Bytes 43/44, 46/47, 49/50, 52/53 likewise from bytes 42, 45, 48, 51 (0x8004544C, 0x800454E4 twice,
//   0x80045864): flags 0x8000 / 0x20000 / 0x40000 / 0x10000 and +600 - +603.
// - Face detail = byte 24 (1 - 31, s16 on the stack), byte 27's index = byte 27 + 31 (byte 27 1 - 31).
// - Base body meshes and palettes (0x80042CD0 / 0x80042D18 [body]); lower meshes (0x80043F7C [lower][body], or row 0
//   and no extra parts when head wear is 29 or more or its mesh table is one of three special ones),
//   appearance_item_parts for the lower item's extra parts, lower layers at +200; flag 0x10 from the lower row's
//   entry 0.
// - Head wear (byte 54): meshes, layers at +336 (copied to +200 when the first is set), appearance_item_parts, face detail
//   override 0x80045240, flag 0x40 for head wear 14, 15, 25.
// - Upper (byte 6) when head wear has no meshes: meshes, layers at +268, appearance_item_parts, flag 0x10.
// - Third layer file (+344, +276 or +208) + 1 is loaded; a first byte of 63 sets the retexture flag (and, when slot
//   tbl[2]'s mesh is the base one, puts the base meshes of 0x80042CF4 [body] in).
// - Items: byte 30 (meshes + layers +476, 7 sets flag 0x400), 33 (+500), 36 (+508), 39 (+404; colour 1 from the
//   tone table 0x800463C4; with the retexture flag +412 from the list's +34; byte 40 cleared), 42 (+472), 45 (+516),
//   48 (+524), 51 (meshes + layers +532; +536 / +544 files >= 5219 step by 2 x tone; 0x80043F7C tests).
// - Head: build = 0x80042CC4[body]; head meshes (+160, +32, +40) from 0x80045D70 [0x80046048[byte 15]][build][byte
//   9]. Then either the masked-head path (flag 0x1, see below) or: palettes, face (+162), face files (+548 - +558),
//   byte 21, probably facial hair (+560 - +562, +588), detail (+564 - +574, +589), byte 27 (+576 - +578, +590), head
//   wear 31 / 29 overrides.
// - Masked-head path: bytes 9, 12, 15, 18, 21 re-read and checked, meshes from 0x80046764, extra head piece from
//   0x80046AC8, palettes 6441, 0x80046828 / 0x80046880, the four mask colours +593 - +596 (default 0x80046AD4),
//   +604, flag 0x100 for byte 18 == 3.
void appearance_build(const u8 *appearance, u32 rec) {
    // mem_copy(appearance, sp+32, 62): the stack copy; callees get pointers into it.
    u8 app[62];
    for (u32 i = 0; i < 62; i++)
        app[i] = appearance[i];
    const u32 slots = 0x80046B5C;  // s8[]: the 0-ended part slot list (17 entries before the 0)

    u8 retex = 0;  // fp: set when the loaded layer file starts with 63
    if ((s8)app[11] != 0)
        rec_flags_or(rec, 0x1);

    // Skin tone (+591): byte 1, < appearance_tone_limit (4); 32 sets flag 0x800; out of range -> 0.
    mem_w8(rec + 591, app[1]);
    bool tone_ok = false;
    if ((s8)app[1] >= 0) {
        s8 lim = (s8)appearance_tone_limit();
        if (mem_s8(rec + 591) < lim)
            tone_ok = true;
    }
    if (!tone_ok) {
        if (mem_s8(rec + 591) == 32)
            rec_flags_or(rec, 0x800);
        mem_w8(rec + 591, 0);
    }
    // Hair colour (+592): byte 10, < appearance_hair_colour_limit (8), else 0.
    mem_w8(rec + 592, app[10]);
    if ((s8)app[10] < 0) {
        mem_w8(rec + 592, 0);
    } else {
        s8 lim = (s8)appearance_hair_colour_limit();
        if (!(mem_s8(rec + 592) < lim))
            mem_w8(rec + 592, 0);
    }

    // Body (byte 0, < 9).
    s32 body = (s8)app[0];  // s3
    if (body < 0 || !(body < (s8)appearance_body_limit()))
        body = 0;
    // Lower item (byte 3, < 121) and its default colours (bytes 4, 5).
    s32 lower = (s8)app[3];  // s4
    if (lower < 0 || !(lower < (s8)appearance_lower_limit((s8)body)))
        lower = 0;
    for (u32 i = 0; i < 2; i++) {
        u32 t = 0x80043E40 + (u32)((s32)(s16)lower * 2) + i;  // u8[lower][2]: default colours
        if ((s8)app[4 + i] == 0)
            app[4 + i] = mem_u8(t);
        if (mem_s8(t) != 0) {
            mem_w8(rec + 597, (u8)lower);
            rec_flags_or(rec, 0x1000);
        }
    }
    // Upper item (byte 6) and its default colours (bytes 7, 8).
    s32 upper = (s8)app[6];  // s5
    if (upper < 0 || !(upper < (s8)appearance_upper_limit((s8)body, (s8)lower)))
        upper = 0;
    for (u32 i = 0; i < 2; i++) {
        u32 t = 0x80044C7C + (u32)((s32)(s16)upper * 2) + i;  // u8[upper][2]: default colours
        if ((s8)app[7 + i] == 0)
            app[7 + i] = mem_u8(t);
        if (mem_s8(t) != 0) {
            mem_w8(rec + 598, (u8)upper);
            rec_flags_or(rec, 0x2000);
        }
    }
    // Head wear (byte 54) and its default colours (bytes 55, 56).
    s32 head = (s8)app[54];  // s6
    if (head < 0 || !(head < (s8)appearance_head_wear_limit((s8)app[11], (s8)lower)))
        head = 0;
    for (u32 i = 0; i < 2; i++) {
        u32 t = 0x80045260 + (u32)((s32)(s16)head * 2) + i;  // u8[head wear][2]: default colours
        if ((s8)app[55 + i] == 0)
            app[55 + i] = mem_u8(t);
        if (mem_s8(t) != 0) {
            mem_w8(rec + 599, (u8)head);
            rec_flags_or(rec, 0x4000);
        }
    }
    // Default colours of the items in bytes 42, 45, 48, 51 (colour bytes item + 1, item + 2).
    for (u32 i = 0; i < 2; i++) {
        u32 t = 0x8004544C + (u32)((s32)(s8)app[42] * 2) + i;  // u8[][2]
        if ((s8)app[43 + i] == 0)
            app[43 + i] = mem_u8(t);
        if (mem_s8(0x8004544C + (u32)((s32)(s8)app[42] * 2) + i) != 0) {
            rec_flags_or(rec, 0x8000);
            mem_w8(rec + 600, app[42]);
        }
        t = 0x800454E4 + (u32)((s32)(s8)app[45] * 2) + i;  // u8[][2]
        if ((s8)app[46 + i] == 0)
            app[46 + i] = mem_u8(t);
        if (mem_s8(0x800454E4 + (u32)((s32)(s8)app[45] * 2) + i) != 0) {
            rec_flags_or(rec, 0x20000);
            mem_w8(rec + 601, app[45]);
        }
        t = 0x800454E4 + (u32)((s32)(s8)app[48] * 2) + i;  // the same table as byte 45's
        if ((s8)app[49 + i] == 0)
            app[49 + i] = mem_u8(t);
        if (mem_s8(0x800454E4 + (u32)((s32)(s8)app[48] * 2) + i) != 0) {
            rec_flags_or(rec, 0x40000);
            mem_w8(rec + 602, app[48]);
        }
        t = 0x80045864 + (u32)((s32)(s8)app[51] * 2) + i;  // u8[][2]
        if ((s8)app[52 + i] == 0)
            app[52 + i] = mem_u8(t);
        if (mem_s8(0x80045864 + (u32)((s32)(s8)app[51] * 2) + i) != 0) {
            rec_flags_or(rec, 0x10000);
            mem_w8(rec + 603, app[51]);
        }
    }

    // Face detail (byte 24, 1 - appearance_face_detail_limit (32)); kept on the stack as an s16 (sp+118).
    s16 detail = (s16)(s8)app[24];
    {
        s32 d = (s8)app[24];
        if (d <= 0 || !(d < (s8)appearance_face_detail_limit((s8)app[9], (s8)app[12])))
            detail = 0;
    }
    // Byte 27 (1 - appearance_face_detail2_limit (32)): its index is byte 27 + 31.
    s32 b27 = (s8)app[27];  // s7
    if (b27 <= 0 || !(b27 < (s8)appearance_face_detail2_limit((s8)app[9], (s8)app[12])))
        b27 = 0;
    else
        b27 += 31;

    // Base body meshes / palettes.
    appearance_base_inl(rec, mem_u32(0x80042CD0 + 4u * (u32)(s16)body),  // u32[body]: 17 base meshes
                        mem_u32(0x80042D18 + 4u * (u32)(s16)body), app);  // u32[body]: 17 base palettes

    // Lower item meshes: row 0 of 0x80043F7C (and no extra parts) for head wear 29 and up, or when head wear's mesh
    // table is one of three special tables.
    bool lower_full = false;
    if ((u32)(u16)head < 29) {
        u32 hm = mem_u32(0x80045140 + 4u * (u32)(s16)head);  // u32[head wear]: head wear mesh table
        if (hm != 0x80041EDC && hm != 0x80040E7C && hm != 0x800424C4)
            lower_full = true;
    }
    if (lower_full) {
        appearance_meshes_inl(rec, mem_u32(mem_u32(0x80043F7C + 4u * (u32)(s16)lower) + 4u * (u32)(s16)body),
                              slots);  // u32[lower] -> u32[body]: lower meshes
        appearance_item_parts(rec, app + 4, (u8)body, mem_u8(mem_u32(0x80044160 + 4u * (u32)(s16)lower) + 35));
    } else {
        appearance_meshes_inl(rec, mem_u32(mem_u32(0x80043F7C) + 4u * (u32)(s16)body), slots);
    }
    // Lower item layers (+200).
    appearance_layers_inl(rec + 200, mem_u32(0x80044160 + 4u * (u32)(s16)lower), app + 3, slots);  // u32[lower]
    {
        u32 e0 = mem_u32(mem_u32(0x80043F7C + 4u * (u32)(s16)lower));  // the lower row's entry 0
        if (mem_s16(e0 + 18) != 0 || mem_s16(e0 + 16) != 0 || mem_s16(e0 + 32) != 0 || mem_s16(e0 + 26) != 0)
            rec_flags_or(rec, 0x10);
    }

    // Head wear (byte 54).
    if ((s16)head != 0) {
        u32 hm = mem_u32(0x80045140 + 4u * (u32)(s16)head);
        if (hm != 0)
            appearance_meshes_inl(rec, mem_u32(hm + 4u * (u32)(s16)body), slots);
        u32 hl = mem_u32(0x800451C0 + 4u * (u32)(s16)head);  // u32[head wear]: layer list (+35 u8: parts set)
        if (hl != 0) {
            appearance_layers_inl(rec + 336, hl, app + 54, slots);
            if (mem_s16(rec + 336) != 0) {
                for (u32 k = 0; k < 4; k++)  // lwl / lwr, swl / swr: the first layer entry over the lower's
                    mem_w8(rec + 200 + k, mem_u8(rec + 336 + k));
            }
            appearance_item_parts(rec, app + 55, (u8)body, mem_u8(mem_u32(0x800451C0 + 4u * (u32)(s16)head) + 35));
        }
        s8 d = mem_s8(0x80045240 + (u32)(s32)(s16)head);  // s8[head wear]: face detail override
        if (d != 0)
            detail = d;
        if ((u16)(head - 14) < 2 || (s16)head == 25)
            rec_flags_or(rec, 0x40);
    }

    // Upper item (byte 6), only when head wear has no mesh table.
    if ((s16)upper != 0 && mem_u32(0x80045140 + 4u * (u32)(s16)head) == 0) {
        appearance_meshes_inl(rec, mem_u32(mem_u32(0x8004438C + 4u * (u32)(s16)upper) + 4u * (u32)(s16)body),
                              slots);  // u32[upper] -> u32[body]: upper meshes
        appearance_layers_inl(rec + 268, mem_u32(0x80044BAC + 4u * (u32)(s16)upper), app + 6, slots);
        appearance_item_parts(rec, app + 7, (u8)body, mem_u8(mem_u32(0x80044BAC + 4u * (u32)(s16)upper) + 35));
        u32 e0 = mem_u32(mem_u32(0x8004438C + 4u * (u32)(s16)upper));  // the upper row's entry 0
        if (mem_s16(e0 + 18) != 0 || mem_s16(e0 + 16) != 0 || mem_s16(e0 + 32) != 0 || mem_s16(e0 + 26) != 0)
            rec_flags_or(rec, 0x10);
    }

    // The third layer file of head wear (+344), else upper (+276), else lower (+208): file + 1 is loaded into a
    // heap buffer; a first byte of 63 sets the retexture flag.
    s16 probe = mem_s16(rec + 344);
    if (probe == 0)
        probe = mem_s16(rec + 276);
    if (probe == 0)
        probe = mem_s16(rec + 208);
    if (probe != 0) {
        u16 id = (u16)(probe + 1);
        u32 info[4];  // sp+16
        file_lookup(info, id);
        u32 buf = heap_alloc(info[2]);
        u32 info2[4];  // sp+96
        file_read(info2, id, buf);
        if (mem_u8(buf) == 63) {
            u32 base = mem_u32(0x80042CD0 + 4u * (u32)(s16)body);
            if (mem_s16(rec + (u32)((s32)mem_s8(0x80046B5E) * 8)) != mem_s16(base + 4)) {
                retex = 1;  // slot tbl[2]'s mesh is not the base one
            } else {
                // The second base mesh set (0x80042CF4 [body]); the palette list is 0 (the copy's palette loop is
                // dead code).
                appearance_base_inl(rec, mem_u32(0x80042CF4 + 4u * (u32)(s16)body), 0, app);
                retex = 1;
            }
        }
        heap_free(buf);
    }

    // Byte 30 (< appearance_byte30_limit (8)): meshes and layers (+476) on slot list 0x80046B70; 7 sets flag 0x400.
    if ((s8)app[30] > 0) {
        s8 lim = (s8)appearance_byte30_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[30] < lim) {
            s32 it = (s8)app[30];
            appearance_meshes_inl(rec, mem_u32(mem_u32(0x80045384 + 4u * (u32)it) + 4u * (u32)(s16)body),
                                  0x80046B70);
            appearance_layers_inl(rec + 476, mem_u32(0x800453A4 + 4u * (u32)(s32)(s8)app[30]), app + 30, 0x80046B70);
            if ((s8)app[30] == 7)
                rec_flags_or(rec, 0x400);
        }
    }
    // Bytes 33 and 36 (< appearance_byte33_limit (4)): layers +500 / +508 (slot lists 0x80046B78 / 0x80046B7C).
    if ((s8)app[33] > 0) {
        s8 lim = (s8)appearance_byte33_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[33] < lim)
            appearance_layers_inl(rec + 500, mem_u32(0x800453D0 + 4u * (u32)(s32)(s8)app[33]), app + 33, 0x80046B78);
    }
    if ((s8)app[36] > 0) {
        s8 lim = (s8)appearance_byte33_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[36] < lim)
            appearance_layers_inl(rec + 508, mem_u32(0x800453D0 + 4u * (u32)(s32)(s8)app[36]), app + 36, 0x80046B7C);
    }
    // Byte 39 (< appearance_byte39_limit (16)) with a list: colour 1 (byte 40) from the skin tone, layers +404; with the
    // retexture flag +412 = the list's u16 +34. Byte 40 is cleared again either way.
    if ((s8)app[39] > 0) {
        s8 lim = (s8)appearance_byte39_limit();
        if ((s8)app[39] < lim && mem_u32(0x80046384 + 4u * (u32)(s32)(s8)app[39]) != 0) {
            app[40] = mem_u8(0x800463C4 + (u32)(s32)mem_s8(rec + 591));  // u8[tone]
            appearance_layers_inl(rec + 404, mem_u32(0x80046384 + 4u * (u32)(s32)(s8)app[39]), app + 39, slots);
            if (retex != 0)
                mem_w16(rec + 412, mem_u16(mem_u32(0x80046384 + 4u * (u32)(s32)(s8)app[39]) + 34));
            app[40] = 0;
        }
    }
    // Byte 42 (< appearance_byte42_limit (14)): layers +472 (0x80046B80).
    if ((s8)app[42] > 0) {
        s8 lim = (s8)appearance_byte42_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[42] < lim)
            appearance_layers_inl(rec + 472, mem_u32(0x80045414 + 4u * (u32)(s32)(s8)app[42]), app + 42, 0x80046B80);
    }
    // Bytes 45 and 48 (< appearance_byte45_limit (16)): layers +516 / +524 (0x80046B88 / 0x80046B8C), one list table.
    if ((s8)app[45] > 0) {
        s8 lim = (s8)appearance_byte45_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[45] < lim)
            appearance_layers_inl(rec + 516, mem_u32(0x800454A4 + 4u * (u32)(s32)(s8)app[45]), app + 45, 0x80046B88);
    }
    if ((s8)app[48] > 0) {
        s8 lim = (s8)appearance_byte45_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[48] < lim)
            appearance_layers_inl(rec + 524, mem_u32(0x800454A4 + 4u * (u32)(s32)(s8)app[48]), app + 48, 0x80046B8C);
    }
    // Byte 51 (0 - appearance_byte51_limit (52); 0 included): meshes (a direct list) and layers +532 on 0x80046B90.
    if ((s8)app[51] >= 0) {
        s8 lim = (s8)appearance_byte51_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[51] < lim) {
            appearance_meshes_inl(rec, mem_u32(0x800456C4 + 4u * (u32)(s32)(s8)app[51]), 0x80046B90);
            appearance_layers_inl(rec + 532, mem_u32(0x80045794 + 4u * (u32)(s32)(s8)app[51]), app + 51, 0x80046B90);
            // Layer files from 5219 up step by 2 x skin tone.
            s16 f = mem_s16(rec + 536);
            if (!(f < 5219))
                mem_w16(rec + 536, (u16)(f + mem_s8(rec + 591) * 2));
            f = mem_s16(rec + 544);
            if (!(f < 5219))
                mem_w16(rec + 544, (u16)(f + mem_s8(rec + 591) * 2));
            u32 lrow = mem_u32(0x80043F7C + 4u * (u32)(s16)lower);
            if (lrow == 0x80040B88) {
                rec_flags_or(rec, 0x8);
            } else {
                if (mem_s16(mem_u32(lrow + 4u * (u32)(s16)body) + 6) != 0)
                    mem_w16(rec + 532, 0);
                if (mem_s16(mem_u32(mem_u32(0x80043F7C + 4u * (u32)(s16)lower) + 4u * (u32)(s16)body) + 20) != 0)
                    mem_w16(rec + 540, 0);
            }
        }
    }

    // Head meshes: build = 0x80042CC4[body]; entry = 0x80045D70 [face kind][build][byte 9], face kind =
    // 0x80046048[byte 15] (< 16); head wear 29 / 31 with face kind 1 or 8 use face kind 0x80046048[0]; byte 9 or
    // the face kind out of range -> 0x80045D70 [0][build][0].
    u8 build = mem_u8(0x80042CC4 + (u32)(s32)(s16)body);  // fp from here on (u8[body])
    u32 entry = 0;
    bool by_face = false;
    if ((s8)app[9] >= 0) {
        s8 lim = (s8)appearance_head_style_limit();
        s32 style = (s8)app[9];
        if (style < lim) {
            u8 kind = mem_u8(0x80046048 + (u32)(s32)(s8)app[15]);  // u8[byte 15]: face kind
            if (kind < 16) {
                s32 fk = (s8)kind;
                u32 bo = (u32)((s32)(s8)build * 4);
                u32 so = (u32)(style * 4);
                entry = mem_u32(so + mem_u32(bo + mem_u32(0x80045D70 + 4u * (u32)fk)));
                by_face = true;
                if (((s16)head == 29 || (s16)head == 31) && (fk == 1 || fk == 8))
                    entry = mem_u32(so + mem_u32(bo + mem_u32(0x80045D70 + 4u * (u32)(s32)mem_s8(0x80046048))));
            }
        }
    }
    if (!by_face)
        entry = mem_u32(mem_u32((u32)((s32)(s8)build * 4) + mem_u32(0x80045D70)));
    mem_w16(rec + 160, mem_u16(entry + 4));
    mem_w16(rec + 32, mem_u16(entry + 2));
    mem_w16(rec + 40, mem_u16(entry + 0));

    if ((mem_u32(rec + 584) & 0x1) == 0) {
        // Palettes: 5961 for tone 32 (flag 0x800), else from the tone tables.
        mem_w16(rec + 172, 0);
        mem_w16(rec + 170, 0);
        u16 pal44;
        if (mem_u32(rec + 584) & 0x800) {
            mem_w16(rec + 164, 5961);
            mem_w16(rec + 36, 5961);
            pal44 = 5961;
        } else {
            mem_w16(rec + 164, mem_u16(0x80045D94 + 2u * (u32)(s32)mem_s8(rec + 591)));  // u16[tone]
            mem_w16(rec + 36, mem_u16(0x80045DA4 + 2u * (u32)(s32)mem_s8(rec + 591)));   // u16[tone]
            pal44 = mem_u16(0x80045D9C + 2u * (u32)(s32)mem_s8(rec + 591));              // u16[tone]
        }
        mem_w16(rec + 44, pal44);
        // Face (+162): 6128 + byte 12 when byte 12 < appearance_face_limit (110).
        mem_w16(rec + 162, 6128);
        if ((s8)app[12] >= 0) {
            s8 lim = (s8)appearance_face_limit((s8)app[9]);
            s32 b12 = (s8)app[12];
            if (b12 < lim)
                mem_w16(rec + 162, (u16)(mem_u16(rec + 162) + b12));
        }
        mem_w16(rec + 34, 5993);
        mem_w16(rec + 42, 5992);

        // Byte 15 (1 - appearance_face_kind_limit (16)): the face / hair files +548 - +558 from tone and hair colour.
        bool face_ok = false;
        if ((s8)app[15] > 0) {
            s8 lim = (s8)appearance_face_kind_limit((s8)app[9], (s8)app[12]);
            if ((s8)app[15] < lim)
                face_ok = true;
        }
        if (face_ok) {
            mem_w16(rec + 550, mem_u16(mem_u32(0x80045F08 + 4u * (u32)(s32)mem_s8(rec + 591)) +
                                       2u * (u32)(s32)mem_s8(rec + 592)));  // u32[tone] -> u16[hair colour]
            mem_w16(rec + 548, mem_u16(mem_u32(0x80046008 + 4u * (u32)(s32)(s8)app[15])));  // u32[byte 15]
            mem_w16(rec + 554, mem_u16(mem_u32(0x80045F48 + 4u * (u32)(s32)mem_s8(rec + 591)) +
                                       2u * (u32)(s32)mem_s8(rec + 592)));
            mem_w16(rec + 552, mem_u16(mem_u32(0x80046008 + 4u * (u32)(s32)(s8)app[15]) + 2));
            mem_w16(rec + 558, mem_u16(mem_u32(0x80045EC8 + 4u * (u32)(s32)mem_s8(rec + 591)) +
                                       2u * (u32)(s32)mem_s8(rec + 592)));
            s16 v = mem_s16(mem_u32(0x80046008 + 4u * (u32)(s32)(s8)app[15]) + 4);
            if (v == 0) {
                mem_w16(rec + 556, 6238);
                s8 lim = (s8)appearance_byte18_limit((s8)app[9], (s8)app[12], (s8)app[15]);
                s32 b18 = (s8)app[18];
                if (b18 < lim)
                    mem_w16(rec + 556, (u16)(mem_u16(rec + 556) + b18));
            } else if (v <= 0) {
                mem_w16(rec + 556, 0);
            } else {
                mem_w16(rec + 556, (u16)v);
            }
            if ((s16)head == 29 || (s16)head == 31) {
                mem_w16(rec + 554, 0);
                mem_w16(rec + 552, 0);
            }
        } else {
            mem_w16(rec + 550, 0);
            mem_w16(rec + 548, 0);
            mem_w16(rec + 554, 0);
            mem_w16(rec + 552, 0);
            mem_w16(rec + 558, 0);
            mem_w16(rec + 556, 0);
        }

        // +562 from tone and hair colour; byte 21 (1 - appearance_facial_hair_limit (32)): +560 = 6347 + byte 21
        // and the row shift +588 = 0x80045DB8[byte 12] - 0x80046058[byte 21] (byte 12 < 110, byte 21 < 32).
        u16 v562 = mem_u16(mem_u32(0x80045F78 + 4u * (u32)(s32)mem_s8(rec + 591)) + 2u * (u32)(s32)mem_s8(rec + 592));
        mem_w16(rec + 560, 0);
        mem_w16(rec + 562, v562);
        if ((s8)app[21] > 0) {
            s8 lim = (s8)appearance_facial_hair_limit((s8)app[9], (s8)app[12]);
            s32 b21 = (s8)app[21];
            if (b21 < lim) {
                mem_w16(rec + 560, (u16)(b21 + 6347));
                u8 u12 = app[12];
                if (u12 < 110) {
                    u8 u21 = app[21];
                    if (u21 < 32)
                        mem_w8(rec + 588, (u8)(mem_u8(0x80045DB8 + (u32)(s32)(s8)u12) -
                                               mem_u8(0x80046058 + (u32)(s32)(s8)u21)));
                }
            }
        }

        // Face detail (stack s16): +564 = 6378 + detail; a negative row 0x800460D8[detail] (and byte 15 != 7) takes
        // +568 / +572 from 0x800460A8[~row] when 0x80046118[detail] & 2 or 0x80046158[byte 15] == 1, else clears
        // them; +566 / +570 / +574 = 5991; the row shift +589.
        if ((s16)detail > 0) {
            s32 di = (s16)detail;
            mem_w16(rec + 564, (u16)((u16)detail + 6378));
            s32 row = mem_s8(0x800460D8 + (u32)di);  // s8[detail index]: row (negative: ~ index into 0x800460A8)
            if (row < 0) {
                s32 face = (s8)app[15];
                if (face != 7) {
                    bool take = false;
                    if (mem_u8(0x80046118 + (u32)di) & 0x2)  // u8[detail index]: flags
                        take = true;
                    else if (mem_s8(0x80046158 + (u32)face) == 1)  // s8[byte 15]
                        take = true;
                    if (take) {
                        u32 p = 0x800460A8 + 4u * (u32)(~row);  // u32[]: -> {u16, u16}
                        mem_w16(rec + 568, mem_u16(mem_u32(p)));
                        mem_w16(rec + 572, mem_u16(mem_u32(p) + 2));
                    } else {
                        mem_w16(rec + 568, 0);
                        mem_w16(rec + 572, 0);
                    }
                }
            }
            mem_w16(rec + 566, 5991);
            mem_w16(rec + 570, 5991);
            mem_w16(rec + 574, 5991);
            s32 b12 = (s8)app[12];
            if (b12 >= 0 && (u32)b12 < 110 && (u16)detail < 63) {
                s32 d2 = (s16)detail;
                s32 r2 = mem_s8(0x800460D8 + (u32)d2);
                if (r2 >= 0) {
                    u8 base;
                    if (mem_u8(0x80046118 + (u32)d2) & 0x4)
                        base = mem_u8(0x80045DB8 + (u32)b12);  // u8[byte 12]
                    else
                        base = mem_u8(0x80045E28 + (u32)b12);  // u8[byte 12]
                    mem_w8(rec + 589, (u8)(base - r2));
                }
            }
        }

        // Byte 27 (index = byte 27 + 31): +576 = 6378 + index; +568 / +572 only overwritten by non-zero values;
        // +578 / +570 / +574 = 5991; the row shift +590.
        if ((s16)b27 > 0) {
            s32 bi = (s16)b27;
            mem_w16(rec + 576, (u16)(b27 + 6378));
            s32 row = mem_s8(0x800460D8 + (u32)bi);
            if (row < 0) {
                s32 face = (s8)app[15];
                if (face != 7) {
                    bool take = false;
                    if (mem_u8(0x80046118 + (u32)bi) & 0x2)
                        take = true;
                    else if (mem_s8(0x80046158 + (u32)face) == 1)
                        take = true;
                    if (take) {
                        u32 p = 0x800460A8 + 4u * (u32)(~row);
                        s16 h = mem_s16(mem_u32(p));
                        if (h != 0)
                            mem_w16(rec + 568, (u16)h);
                        h = mem_s16(mem_u32(p) + 2);
                        if (h != 0)
                            mem_w16(rec + 572, (u16)h);
                    }
                }
            }
            mem_w16(rec + 578, 5991);
            mem_w16(rec + 570, 5991);
            mem_w16(rec + 574, 5991);
            s32 b12 = (s8)app[12];
            if (b12 >= 0 && (u32)b12 < 110 && (u16)b27 < 63) {
                s32 d2 = (s16)b27;
                s32 r2 = mem_s8(0x800460D8 + (u32)d2);
                if (r2 >= 0) {
                    u8 base;
                    if (mem_u8(0x80046118 + (u32)d2) & 0x4)
                        base = mem_u8(0x80045DB8 + (u32)b12);
                    else
                        base = mem_u8(0x80045E28 + (u32)b12);
                    mem_w8(rec + 590, (u8)(base - r2));
                }
            }
        }

        // Head wear 31 / 29: fixed head meshes (by build 2 or not) and palettes; flags 0x220 / 0x200.
        if ((s16)head == 31) {
            u16 m40;
            if ((s8)build == 2) {
                mem_w16(rec + 32, 3195);
                m40 = 3204;
            } else {
                mem_w16(rec + 32, 3346);
                m40 = 3355;
            }
            mem_w16(rec + 40, m40);
            mem_w16(rec + 36, 5563);
            mem_w16(rec + 34, 5564);
            mem_w16(rec + 44, 5561);
            mem_w16(rec + 42, 5562);
            rec_flags_or(rec, 0x220);
        }
        if ((s16)head == 29) {
            u16 m40;
            if ((s8)build == 2) {
                mem_w16(rec + 32, 2640);
                m40 = 2641;
            } else {
                mem_w16(rec + 32, 2982);
                m40 = 2983;
            }
            mem_w16(rec + 40, m40);
            mem_w16(rec + 36, 5529);
            mem_w16(rec + 34, 5530);
            mem_w16(rec + 44, 5527);
            mem_w16(rec + 42, 5528);
            rec_flags_or(rec, 0x200);
        }
        return;
    }

    // Masked-head path (flag 0x1, byte 11): bytes 9, 12, 15, 18, 21 re-checked (< 3, 22, 4, 5, 12).
    s32 m_style = (s8)app[9];  // s5
    if (m_style < 0 || !(m_style < (s8)appearance_mask_style_limit()))
        m_style = 0;
    s32 m_shape = (s8)app[12];  // s6
    if (m_shape < 0 || !(m_shape < (s8)appearance_mask_shape_limit()))
        m_shape = 0;
    s32 m_face = (s8)app[15];  // s3
    if (m_face < 0 || !(m_face < (s8)appearance_mask_face_limit()))
        m_face = 0;
    s32 m_kind = (s8)app[18];  // s7
    if (m_kind < 0 || !(m_kind < (s8)appearance_mask_kind_limit()))
        m_kind = 0;
    s32 m_extra = (s8)app[21];  // s4
    if (m_extra < 0 || !(m_extra < (s8)appearance_mask_piece_limit()))
        m_extra = 0;

    u32 bo = (u32)((s32)(s8)build * 4);  // a2
    u32 so = 4u * (u32)(s16)m_style;      // a3
    u32 fo = 4u * (u32)(s16)m_face;       // a0
    // 0x80046764 [byte 18][byte 15][build][byte 9] -> {u16 +160, u16 +32, u16 +40}.
    u32 mrow = mem_u32(fo + mem_u32(0x80046764 + 4u * (u32)(s16)m_kind));
    u32 ment = mem_u32(so + mem_u32(bo + mrow));
    u32 fpal = 0x800468CC + fo;  // u32[byte 15] -> {?, u16 +34, u16 +42}
    mem_w16(rec + 34, mem_u16(mem_u32(fpal) + 2));
    mem_w16(rec + 42, mem_u16(mem_u32(fpal) + 4));
    mem_w16(rec + 160, mem_u16(ment + 0));
    mem_w16(rec + 32, mem_u16(ment + 2));
    mem_w16(rec + 40, mem_u16(ment + 4));
    if ((s16)m_extra != 0) {
        // 0x80046AC8 [byte 9][build][byte 21] -> {u16 mesh, u16 extra}: the extra head piece (slot 21) with
        // palette 6441, or a replacement +160 mesh when its second halfword is 0.
        u32 xp = 0x80046AC8 + so;
        u32 xe = mem_u32(4u * (u32)(s16)m_extra + mem_u32(bo + mem_u32(xp)));
        u16 h = mem_u16(xe + 2);
        mem_w16(rec + 170, h);
        if (h != 0) {
            u16 m = mem_u16(mem_u32(4u * (u32)(s16)m_extra + mem_u32(bo + mem_u32(xp))));
            mem_w16(rec + 172, 6441);
            mem_w16(rec + 168, m);
        } else {
            mem_w16(rec + 160, mem_u16(mem_u32(4u * (u32)(s16)m_extra + mem_u32(bo + mem_u32(xp)))));
        }
        if ((s16)m_extra == 7 || (s16)m_extra == 11)
            rec_flags_or(rec, 0x80);
    }
    mem_w16(rec + 164, 6441);
    mem_w16(rec + 36, 6441);
    mem_w16(rec + 44, 6441);
    {
        u32 sp = 0x80046828 + 4u * (u32)(s16)m_shape;  // u32[byte 12] -> {u16 +162, s16 +34, u16 +42}
        s16 cur42 = mem_s16(rec + 42);
        mem_w16(rec + 162, mem_u16(mem_u32(sp)));
        if (cur42 == 0) {
            mem_w16(rec + 42, mem_u16(mem_u32(sp) + 4));
            s16 h = mem_s16(mem_u32(sp) + 2);
            if (h != 0)
                mem_w16(rec + 34, (u16)h);
        }
    }
    mem_w16(rec + 582, 6441);
    mem_w16(rec + 580, mem_u16(0x80046880 + 2u * (u32)(s32)(s16)m_shape));  // u16[byte 12]
    // The four mask colours +593 - +596: bytes 19, 20, 22, 23 unless flag 0x800; 32 and up -> 0; 0 -> default
    // 0x80046AD4 [byte 12][i].
    if ((mem_u32(rec + 584) & 0x800) == 0) {
        mem_w8(rec + 593, app[19]);
        mem_w8(rec + 594, app[20]);
        mem_w8(rec + 595, app[22]);
        mem_w8(rec + 596, app[23]);
    }
    for (u32 i = 0; i < 4; i++) {
        u32 a = rec + 593 + i;
        if (!(mem_u8(a) < 32))
            mem_w8(a, 0);
        if (mem_s8(a) == 0)
            mem_w8(a, mem_u8(0x80046AD4 + (u32)((s32)(s16)m_shape * 4) + i));
    }
    mem_w8(rec + 604, (u8)m_shape);
    if ((s16)m_kind == 3)
        rec_flags_or(rec, 0x100);
}

// N64 0x8001A858: clears the slot's 624-byte model record `rec` (0x800A35D0 + 624 x slot) and fills it from the
// 62-byte appearance `app` (appearance_build). Called by wrestler_model_build and by 0x80018878, which first unpacks
// a packed appearance (appearance_unpack) into a stack copy.
void model_record_build(u8 *app, u32 rec) {
    mem_zero(rec, 624);  // bzero (boundary)
    appearance_build(app, rec);
}

// N64 0x8001A8A4: for each part slot in the 0-ended s8 list `parts` (4-byte layer entries in `layers`, s16 file
// first) whose file is non-zero and whose slot type byte (s8 0x80046B2C[part slot]) is non-zero, loads layer file
// `file + 1` / palette `file` onto the part's sprite (part record 0x800A0740 + 1300 x slot + 52 x part slot), then
// recolours the band with the entry's colours (band_recolour):
//  - type 8: texture_stamp_layer(part, file + 1, file, band, 32 colours, yoff 0, row `row`), recolour at `band`;
//  - any other: texture_load(part, file + 1, file), recolour at band 0.
void layers_stamp(s16 slot, u32 layers, u32 parts, u8 band, s8 row) {
    const u32 slot_parts = 0x800A0740 + 1300u * (u32)(s32)slot;  // the slot's 25 part records of 52 bytes
    u32 e = layers;  // s1
    u32 p = parts;   // s0
    while (mem_s8(p) != 0) {
        const s16 file = mem_s16(e);
        if (file != 0) {
            const s32 ps = mem_s8(p);
            const s8 type = mem_s8(0x80046B2C + (u32)ps);  // s8 per part slot: the slot's texture type
            if (type != 0) {
                const u32 part = slot_parts + 52u * (u32)ps;
                if (type == 8) {
                    texture_stamp_layer(part, (u16)(s16)(file + 1), (u16)file, band, 32, 0, row);
                    band_recolour(slot, e, (s16)mem_s8(p), band);
                } else {
                    texture_load(part, (s16)(file + 1), file);
                    band_recolour(slot, e, (s16)mem_s8(p), 0);
                }
            }
        }
        p += 1;
        e += 4;
    }
}

// N64 0x8001C230: returns 4 (appearance_build's upper bound for the record's s8 +591).
s32 appearance_tone_limit() {
    return 4;
}

// N64 0x8001C238: returns the constant 8: appearance_build's upper bound for the hair colour (byte 10, record +592).
// Takes no arguments.
s32 appearance_hair_colour_limit() {
    return 8;
}

// N64 0x8001C240: returns the constant 9 (a constant getter like appearance_hair_colour_limit).
s32 appearance_body_limit() {
    return 9;
}

// N64 0x8001C248: returns the constant 121 (a constant getter like appearance_hair_colour_limit).
s32 appearance_lower_limit(s32 /*body*/) {
    return 121;
}

// N64 0x8001C250: looks up record pointer `idx` (sign-extended byte) in the word table at 0x80044160 and returns 1
// when either its s16 at +4 or its s16 at +2 is non-zero, else 52. The first argument (a0) is not read.
s32 appearance_upper_limit(s8, s8 idx) {  // a0 (body) not read
    // ? the original does not check idx; the table 0x80044160 holds N64 pointers to records with s16 fields +2 / +4
    u32 rec = mem_u32(0x80044160u + (u32)((s32)idx * 4));
    if (mem_s16(rec + 4) != 0)
        return 1;
    if (mem_s16(rec + 2) == 0)
        return 52;
    return 1;
}

// N64 0x8001C284: as appearance_upper_limit (record `idx` from the table at 0x80044160; 1 when its s16 +4 or +2 is
// non-zero), but when both are zero it returns 29 if the low byte of `flag` is non-zero, else 32.
s32 appearance_head_wear_limit(s8 flag, s8 idx) {
    // ? the original does not check idx; the table 0x80044160 holds N64 pointers to records with s16 fields +2 / +4
    u32 rec = mem_u32(0x80044160u + (u32)((s32)idx * 4));
    if (mem_s16(rec + 4) != 0)
        return 1;
    if (mem_s16(rec + 2) != 0)
        return 1;
    if (flag != 0)  // sll a0, 24: only the low byte is tested
        return 29;
    return 32;
}

// N64 0x8001C2C8: returns the constant 8 (a constant getter like appearance_hair_colour_limit).
s32 appearance_byte30_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/) {
    return 8;
}

// N64 0x8001C2D0: returns the constant 4 (a constant getter like appearance_hair_colour_limit).
s32 appearance_byte33_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/) {
    return 4;
}

// N64 0x8001C2D8: returns the constant 14 (a constant getter like appearance_hair_colour_limit).
s32 appearance_byte42_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/) {
    return 14;
}

// N64 0x8001C2E0: returns the constant 16 (a constant getter like appearance_hair_colour_limit).
s32 appearance_byte45_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/) {
    return 16;
}

// N64 0x8001C2E8: returns the constant 52 (a constant getter like appearance_hair_colour_limit).
s32 appearance_byte51_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/) {
    return 52;
}

// N64 0x8001C2F0: returns the constant 16 (a constant getter like appearance_hair_colour_limit).
s32 appearance_byte39_limit() {
    return 16;
}

// N64 0x8001C2F8: returns the constant 5 (a constant getter like appearance_hair_colour_limit).
s32 appearance_head_style_limit() {
    return 5;
}

// N64 0x8001C300: the option count 110 for one appearance field (wrestler model build, appearance_build at
// 0x80019F20, called with the appearance's s8 +9 and compared as s8 against its +12). Takes no argument it reads.
s32 appearance_face_limit(s32 /*style*/) {
    return 110;
}

// N64 0x8001C308: the option count 16 for one appearance field (appearance_build at 0x80019F6C).
s32 appearance_face_kind_limit(s32 /*style*/, s32 /*shape*/) {
    return 16;
}

// N64 0x8001C310: the option count for an appearance field that depends on the part chosen by `part` (the
// appearance's s8 +15): 1 when that part's record (pointer table 0x80046008[part]) has a non-zero s16 at +4, else
// 110 (appearance_build at 0x8001A06C, which only calls it when that s16 is 0). `a0` / `a1` (the appearance's +9 / +12)
// are passed but not read.
s32 appearance_byte18_limit(s32 a0, s32 a1, s32 part) {
    (void)a0;
    (void)a1;
    const s32 idx = (s32)(s8)part;  // sll 24 / sra 22: the low byte, sign-extended, times 4
    const u32 rec = mem_u32(0x80046008 + 4 * (u32)idx);  // u32[]: part record pointers (also read by appearance_build)
    if (mem_s16(rec + 4) != 0)
        return 1;
    return 110;
}

// N64 0x8001C33C: the option count 32 for one appearance field (appearance_build at 0x8001A128).
s32 appearance_facial_hair_limit(s32 /*style*/, s32 /*shape*/) {
    return 32;
}

// N64 0x8001C344: the option count 32 for one appearance field (appearance_build at 0x80018D18).
s32 appearance_face_detail_limit(s32 /*style*/, s32 /*shape*/) {
    return 32;
}

// N64 0x8001C34C: the option count 32 for one appearance field (appearance_build at 0x80018D50).
s32 appearance_face_detail2_limit(s32 /*style*/, s32 /*shape*/) {
    return 32;
}

// N64 0x8001C354: the option count 3 for one appearance field (appearance_build at 0x8001A4F0).
s32 appearance_mask_style_limit() {
    return 3;
}

// N64 0x8001C35C: the option count 22 for one appearance field (appearance_build at 0x8001A524).
s32 appearance_mask_shape_limit() {
    return 22;
}

// N64 0x8001C364: the option count 4 for one appearance field (appearance_build at 0x8001A558).
s32 appearance_mask_face_limit() {
    return 4;
}

// N64 0x8001C36C: the option count 5 for one appearance field (appearance_build at 0x8001A58C).
s32 appearance_mask_kind_limit() {
    return 5;
}

// N64 0x8001C374: the option count 12 for one appearance field (appearance_build at 0x8001A5C0).
s32 appearance_mask_piece_limit() {
    return 12;
}

// N64 0x80018758: sets up a model record's three extra parts (nodes / parts 22-24) for model set `set` and variant
// `variant`: for each part i whose code (from set table 0x8004287C) is non-zero, stores the code at +606 + 2i,
// ORs the variant's flag word with the part's mask into +618, copies two bytes from `src` to +612 + 2i, and fills
// the part's mesh entry at +176 + 8i (variant's mesh i, then two codes from the same set table). `set` 0 does
// nothing.
// - set table s = 0x8004287C[set] (an s16 table), variant entry v = (0x80042914[set])[variant] (u16 mesh[3], u16
//   flags);
// - for i = 0-2: code = s[(s8)0x800408B0[i]]; non-zero: +606 + 2i = code, +618 |= v.flags & 0x80046BA4[i],
//   +612 + 2i .. +613 + 2i = src[0..1] (src: a host pointer into the caller's appearance copy), +176 + 8i = v.mesh[i], +178 + 8i = s[(s8)0x800408B4[i]] + 1,
//   +180 + 8i = s[(s8)0x800408B4[i]].
void appearance_item_parts(u32 rec, const u8 *src, u8 variant, u8 set) {
    if (set == 0)
        return;
    u32 codes = mem_u32(0x8004287C + 4u * set);                       // per-set s16 code table
    u32 entry = mem_u32(mem_u32(0x80042914 + 4u * set) + 4u * variant); // per-set table of variant entries
    for (u32 i = 0; i < 3; i++) {
        s32 code_idx = (s32)mem_s8(0x800408B0 + i);   // 0x8004089A + 22 + i: index into the code table
        u8 seq_idx = mem_u8(0x800408B4 + i);          // 0x8004089E + 22 + i: second index (used as s8)
        s16 code = mem_s16(codes + (u32)(code_idx * 2));
        if (code == 0)
            continue;
        mem_w16(rec + 606 + 2 * i, (u16)code);
        // flags: the entry's +6 word (the same entry word every pass) masked by this part's mask
        u16 mask = mem_u16(0x80046BA4 + 2 * i);  // per-part flag masks (u16[3])
        mem_w16(rec + 618, (u16)(mem_u16(rec + 618) | (mem_u16(entry + 6) & mask)));
        // two bytes from src, byte by byte (src: appearance_build's appearance copy, a stack buffer in the original)
        u32 d = rec + 612 + 2 * i;
        const u8 *s = src;
        do {
            mem_w8(d, *s);
            d++;
            s++;
        } while (d < rec + 614 + 2 * i);
        u32 mesh = rec + 176 + 8 * i;
        u32 seq = codes + (u32)((s32)(s8)seq_idx * 2);
        mem_w16(mesh + 0, mem_u16(entry + 2 * i));
        mem_w16(mesh + 2, (u16)(mem_u16(seq) + 1));
        mem_w16(mesh + 4, mem_u16(seq));
    }
}

// Inlined in the original (appearance_build holds several copies; No Mercy keeps it as appearance_meshes): for each
// slot k of the 0-ended s8 slot list `slots`, the next s16 of `list` is the mesh of the 624-byte model record
// `rec`'s part slot k (rec + 8k) when non-zero. Nothing happens when rec or list is 0 (the copies test both).
void appearance_meshes_inl(u32 rec, u32 list, u32 slots) {
    if (rec == 0 || list == 0)
        return;
    for (u32 p = slots; mem_s8(p) != 0; p++, list += 2) {
        s16 mesh = mem_s16(list);
        if (mesh != 0)
            mem_w16(rec + (u32)((s32)mem_s8(p) * 8), (u16)mesh);
    }
}

// Inlined in the original (No Mercy's appearance_layers): one 4-byte layer entry at `dst` + 4i per slot of the
// 0-ended s8 slot list `slots` (only the count is used): when the i-th s16 of `list` is non-zero, the entry gets
// that file and the item's two colours (item[1], item[2]: `item` points at the item byte of the stack appearance).
// Nothing happens when dst or list is 0 (the copies test both).
void appearance_layers_inl(u32 dst, u32 list, const u8 *item, u32 slots) {
    if (dst == 0 || list == 0)
        return;
    for (u32 p = slots; mem_s8(p) != 0; p++, list += 2, dst += 4) {
        s16 file = mem_s16(list);
        if (file != 0) {
            mem_w16(dst, (u16)file);
            for (u32 k = 0; k < 2; k++)
                mem_w8(dst + 2 + k, item[1 + k]);
        }
    }
}

// Inlined in the original (twice): the base body. For each of the 17 part slots in the s8 table 0x80046B5C: the
// non-zero s16 mesh from `meshes` (rec + 8 slot); then the non-zero s16 palette p from `palettes`: +4 = p, +2 = p + 1
// (the texture), +6 / +7 = the appearance's skin colours (bytes 1, 2). Nothing at all when rec is 0; each list is
// skipped when 0.
void appearance_base_inl(u32 rec, u32 meshes, u32 palettes, const u8 *app) {
    if (rec == 0)
        return;
    if (meshes != 0) {
        for (u32 i = 0; i < 17; i++) {
            s16 mesh = mem_s16(meshes + 2 * i);
            if (mesh != 0)
                mem_w16(rec + (u32)((s32)mem_s8(0x80046B5C + i) * 8), (u16)mesh);  // s8[17]: part slot list
        }
    }
    if (palettes != 0) {
        for (u32 i = 0; i < 17; i++) {
            s16 pal = mem_s16(palettes + 2 * i);
            if (pal == 0)
                continue;
            u32 e = rec + (u32)((s32)mem_s8(0x80046B5C + i) * 8);
            mem_w16(e + 4, (u16)pal);
            mem_w16(e + 2, (u16)(mem_u16(palettes + 2 * i) + 1));
            for (u32 k = 0; k < 2; k++)
                mem_w8(e + 6 + k, app[1 + k]);
        }
    }
}

// The model record's flag word (+584).
void rec_flags_or(u32 rec, u32 mask) { mem_w32(rec + 584, mem_u32(rec + 584) | mask); }

}  // namespace vpw2
