// rv_main_model_tex.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_model_tex.cpp; checked
// against the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x8000E920: builds the ring of arena 0-5 (`arena` stored at 0x80059D82, 6 and up become 0; `count` is not
// read). Scenery objects: the ring (0x800587F0, 6 parts from A_ARENA_TABLES, the arena's palettes 0x80036C74[arena],
// only when that entry is nonzero; dl -> 0x800587EC), the side object (0x80058900, 3 parts 0x80036C8C, palettes
// 0x80036C94[arena]; dl -> 0x800588F8) and a second 3-part object (0x80058988, files 0x80036CFC, palettes
// 0x80036D04; dl -> 0x80058984). Render nodes are 220 bytes from 0x80057030, parts 44 bytes from 0x800583F8, node n
// with part n.
// - node 0: kind 6; bound to the ring object and put on the draw list when the arena has a ring palette entry;
//   +8 = node 1.
// - per side 0-3, with a matrix turned (90 x side) degrees about y: three kind-3 nodes (files 0x80036C50[k],
//   texture 0x80036C58[k] with palette 0x80036C60[k] when the texture is nonzero, each chained to the next by
//   node_setup_part), each node's matrix (+28) multiplied by the turn; a kind-0 node bound to the side object
//   (+0 = 0, +4 = the next node, +8 = the one after, matrix = the turn); for sides 1-3 also a kind-5 node bound to
//   the second object (+0 = the previous node, +4 = +8 = 0).
// - the node count + 1 (21) -> 0x80059D80, node_tree_update over the tree from node 0, arena_crowd_build.
// No Mercy: arena_build (0x8001B220). Not the same function (paired by name only): the code matches No Mercy's
// ring_build (0x8001B548) in shape (scenery objects, node 0 kind 6, 4 sides x 3 kind-3 parts turned 90 degrees each),
// not arena_build.
void ring_build(s16 count, u8 arena) {
    (void)count;  // a0 is never read
    const u32 kArena = 0x80059D82;   // s16: the ring arena being built
    const u32 kNodes = 0x80057030;   // the arena's 220-byte render nodes
    const u32 kParts = 0x800583F8;   // their 44-byte part records
    mem_w16(kArena, (u16)arena);
    if (!((s16)arena < 6))
        mem_w16(kArena, 0);
    const u32 ring_pals = 0x80036C74;  // A_ARENA_TABLES [6 + 2a]: the ring palette pointer per arena
    if (mem_u32(ring_pals + ((u32)(s32)mem_s16(kArena) << 2)) != 0)
        mem_w32(0x800587EC, scenery_object(0x800587F0, A_ARENA_TABLES,
                                           mem_u32(ring_pals + ((u32)(s32)mem_s16(kArena) << 2)), 6));
    mem_w32(0x800588F8, scenery_object(0x80058900, 0x80036C8C,
                                       mem_u32(0x80036C94 + ((u32)(s32)mem_s16(kArena) << 2)), 3));
    mem_w32(0x80058984, scenery_object(0x80058988, 0x80036CFC, 0x80036D04, 3));

    // Node 0: the ring.
    node_sprite_init(kNodes, kParts, 6, 0.0f, 0.0f, 0.0f);
    if (mem_u32(ring_pals + ((u32)(s32)mem_s16(kArena) << 2)) != 0) {
        node_bind_model(kNodes, 0x800587F0, mem_u32(0x800587EC), 0);
        draw_list_add_unique(kNodes);
    }
    mem_w32(kNodes + 8, kNodes + 220);

    u32 n = 1;  // s4: the next node / part index
    for (u32 side = 0; side < 4; side++) {
        f32 rot[16];  // sp+32
        // cvt.d.w with the unsigned fix-up (never taken), times 90.0 (double, 0x8003B228), to single.
        f64 d = (f64)(s32)side;
        if ((s32)side < 0)
            d = d + 4294967296.0;  // 0x8003B220
        mtx_rotate_y(rot, (f32)(d * 90.0));
        u32 files = 0x80036C50;  // fp: s16[3], the three pieces' files
        for (u32 k = 0; k < 3; k++) {
            const u32 node = kNodes + 220 * n;
            const u32 part = kParts + 44 * n;
            node_sprite_init(node, part, 3, 0.0f, 0.0f, 0.0f);
            node_setup_part(node, part, 0, mem_s16(files), 0, 0, kNodes + 220 * (n + 1));
            const u16 tex = mem_u16(0x80036C58 + 2 * k);  // u16[3]: the pieces' textures
            if (tex != 0)
                texture_load_bind(part, (s16)tex, mem_s16(0x80036C60 + 2 * k));  // s16[3]: their palettes
            // mtx_mul_obj(rot, node + 28, node + 28): the node matrix lives in RDRAM, so through host copies.
            f32 m[16], out[16];
            for (u32 i = 0; i < 16; i++)
                m[i] = mem_f32(node + 28 + 4 * i);
            mtx_mul_obj(rot, m, out);
            for (u32 i = 0; i < 16; i++)
                mem_wf32(node + 28 + 4 * i, out[i]);
            n++;
            files += 2;
        }
        // The side object's node.
        {
            const u32 node = kNodes + 220 * n;
            node_sprite_init(node, kParts + 44 * n, 0, 0.0f, 0.0f, 0.0f);
            node_bind_model(node, 0x80058900, mem_u32(0x800588F8), 0);
            draw_list_add_unique(node);
            mem_w32(node + 0, 0);
            mem_w32(node + 8, kNodes + 220 * (n + 2));
            mem_w32(node + 4, kNodes + 220 * (n + 1));
            // mem_copy(rot, node + 28, 64) (bcopy, 0x80021C40): the source is the stack matrix, so the host
            // stores its 16 floats into RDRAM directly.
            for (u32 i = 0; i < 16; i++)
                mem_wf32(node + 28 + 4 * i, rot[i]);
            n++;
        }
        if (side != 0) {
            // Sides 1-3: the second object's node, pointing back at the node before it.
            const u32 node = kNodes + 220 * n;
            node_sprite_init(node, kParts + 44 * n, 5, 0.0f, 0.0f, 0.0f);
            node_bind_model(node, 0x80058988, mem_u32(0x80058984), 0);
            draw_list_add_unique(node);
            n++;
            mem_w32(node + 8, 0);
            mem_w32(node + 4, 0);
            mem_w32(node + 0, kNodes + 220 * (n - 2));
        }
    }
    mem_w16(0x80059D80, (u16)(s16)((s32)(s8)n + 1));  // s16: the arena node count (sll 24 / sra 24, + 1)
    node_tree_update(kNodes);
    arena_crowd_build();
}

// N64 0x8000B710: wrestler `slot`'s torn-mask byte (0x800706A4 + slot).
s8 torn_mask_loaded(s16 slot) {
    return mem_s8(0x800706A4u + (u32)(s32)slot);
}

// N64 0x8000B728: when wrestler `slot`'s torn-mask byte (0x800706A4) is set, copies the saved texture pair
// (0x80070458 + 8 x slot: texture, palette) back into part record 5 (0x80073EB0 + 1012 x slot + 220): the palette,
// u16 count 0x80073E90[slot] x 8 bytes, into its +28 buffer and 257 x 8 bytes of texture into its +24 buffer; then
// greys the palette when A_TLUT_GREYSCALE is 1.
void torn_mask_apply(s16 slot) {
    const s32 s = slot;
    if (mem_s8(0x800706A4u + (u32)s) == 0)
        return;
    const u32 part5 = 0x80073F8Cu + 1012u * (u32)s;   // the slot's part record 5
    const u32 count = 0x80073E90u + 2u * (u32)s;      // s16: the palette file's size in bytes, used as 8-byte steps
    {
        u32 from = mem_u32(0x8007045Cu + 8u * (u32)s);  // the saved palette
        u32 to = mem_u32(part5 + 28);
        if (mem_s16(count) != 0) {
            u32 i = 0;
            do {
                u32 w0 = mem_u32(from + 0);
                u32 w1 = mem_u32(from + 4);
                from += 8;
                mem_w32(to + 0, w0);
                mem_w32(to + 4, w1);
                i++;
                to += 8;
            } while (i < (u32)(s32)mem_s16(count));
        }
    }
    {
        u32 to = mem_u32(part5 + 24);
        u32 from = mem_u32(0x80070458u + 8u * (u32)s);  // the saved texture
        for (u32 i = 0; i < 257; i++) {
            u32 w0 = mem_u32(from + 0);
            u32 w1 = mem_u32(from + 4);
            from += 8;
            mem_w32(to + 0, w0);
            mem_w32(to + 4, w1);
            to += 8;
        }
    }
    if (mem_u16(A_TLUT_GREYSCALE) == 1)
        tlut_greyscale(mem_u32(part5 + 28), mem_u16(count));
}

// N64 0x8000C1B8: loads the textures of wrestler `slot`'s parts, in two halves (`which` 0: parts 1-12, the
// neck (part 4), the head (part 5) and the torn-mask face pair; nonzero: parts 13-19 and the extra head mesh, part 20).
// - The body texture table: 0x800360F0[kind & 0x7F][0x8007DFBC[slot]], entry costume +22; per part k with
//   s8 0x80031088[k] = t >= 0: texture_load_bind_recolour(part k, table[t] +4, table[t] +2, slot, k).
// - which 0: texture_load_bind_recolour(part 4, costume +8, +6, slot, 4); texture_load_bind(part 5, costume +12, +10);
//   costume +18 nonzero: tex_pair_load(0x80070458 + 8 x slot, costume +20, +18), the slot's torn-mask byte
//   0x800706A4 = 1 and the u16 0x80073E90[slot] = the size of file costume +18; else the byte = 0.
// - which nonzero: parts 13-19 as above, and each but 15 whose texture file is below 2541 is mirrored
//   (sprite_flip_x); then costume +4 nonzero: texture_load_bind(part 20, costume +16, +14).
// No Mercy: model_load_parts (0x80016464). Medium confidence.
void model_load_parts(s16 slot, s16 which) {
    const s32 s = slot;
    const u32 name = mem_u16(0x8006A2A4 + 2 * (u32)s);
    const u32 bank4 = (name >> 6) & 0x7C;
    const u32 index = (name & 0x1F) - 1;
    const u32 kinds = mem_u32(0x80031998 + bank4);
    const u32 lists = mem_u32(0x80032B44 + bank4);
    const s32 sel36 = mem_s16(0x8007DFB0 + 2 * (u32)s);
    const u32 list = mem_u32(lists + 4 * index);
    const u32 kind = mem_u16(kinds + 2 * index) & 0x7F;
    const s32 sel37 = mem_s16(0x8007DFBC + 2 * (u32)s);
    const u32 table = mem_u32(0x800360F0 + 4 * kind);
    const u32 costume = mem_u32(list + 4 * (u32)sel36);
    const s32 skin = mem_s16(costume + 22);
    const u32 texs = mem_u32(mem_u32(table + 4 * (u32)sel37) + 4 * (u32)skin);  // (s16, s16) per index, from +2
    const u32 parts = 0x80073EB0 + 1012 * (u32)s;
    if (which == 0) {
        u32 part = parts + 44;
        for (u32 k = 1; k < 13; k++) {
            const s32 t = mem_s8(0x80031088 + k);
            if (t >= 0)
                texture_load_bind_recolour(part, mem_s16(texs + 4 * (u32)t + 4), mem_s16(texs + 4 * (u32)t + 2), slot, (s16)k);
            part += 44;
        }
        texture_load_bind_recolour(parts + 176, mem_s16(costume + 8), mem_s16(costume + 6), slot, 4);
        texture_load_bind(parts + 220, mem_s16(costume + 12), mem_s16(costume + 10));
        if (mem_s16(costume + 18) != 0) {
            tex_pair_load(0x80070458 + 8 * (u32)s, mem_s16(costume + 20), mem_s16(costume + 18));
            u32 info[4];  // sp+24
            file_lookup(info, mem_u16(costume + 18));
            mem_w8(0x800706A4 + (u32)s, 1);               // the slot's torn-mask byte
            mem_w16(0x80073E90 + 2 * (u32)s, (u16)info[2]);  // the file's size, low 16 bits
        } else {
            mem_w8(0x800706A4 + (u32)s, 0);
        }
    } else {
        u32 part = parts + 572;  // part 13
        u32 sel = 0x80031095;    // 0x80031088 + 13
        for (u32 k = 13; k < 20; k++) {
            if (mem_s8(sel) >= 0) {
                const s32 t = mem_s8(sel);
                texture_load_bind_recolour(part, mem_s16(texs + 4 * (u32)t + 4), mem_s16(texs + 4 * (u32)t + 2), slot, (s16)k);
                if (k != 15) {
                    const s32 t2 = mem_s8(sel);  // read again
                    if (mem_s16(texs + 4 * (u32)t2 + 4) < 2541)
                        sprite_flip_x(part);
                }
            }
            sel++;
            part += 44;
        }
        if (mem_s16(costume + 4) != 0)
            texture_load_bind(parts + 880, mem_s16(costume + 16), mem_s16(costume + 14));
    }
}

// N64 0x8000C474: paints a 1-bit mask onto a sprite's texture in palette colour `colour`: each clear bit of the
// mask's 32-bit rows sets its texel to the last palette entry, which gets `colour`.
// - 256-colour texture (tex +2 == 256): palette entry 255 = colour; 64 rows x 32 bits: texel (row, bit) = 255.
// - 16-colour (4-bit) texture: palette entry 15 = colour, then by the texture's size (tex +0 width x +1 height):
//   - up to 2048 texels: 64 rows of 16 bytes, texel (row, bit) |= 0xF (high nibble for even bits).
//   - wider than 64: two mask rows per texture row pair (32 x 2): each texel painted at (row, bit) and mirrored
//     at the end of the 16-byte row 4 x t1 + 3 - t0 (nibbles swapped).
//   - else: 64 rows, each painted mirrored into row t1 ^ 1 and into row 127 - t1, both from their end.
// - Then, while palettes are greyed (A_TLUT_GREYSCALE == 1), the palette is greyed (tlut_greyscale(palette +
//   2 x count - 2, 1)).
void tex_paint_mask(u32 sprite, u32 mask, u16 colour) {
    const u32 tex = mem_u32(sprite + 24);  // the texture header: +0 u8 width, +1 u8 height, +2 u16 colours
    const u32 texels = tex + 8;
    if (mem_u16(tex + 2) == 256) {
        mem_w16(mem_u32(sprite + 28) + 510, colour);
        for (u32 row = 0; row < 64; row++) {
            u32 bitmask = 0x80000000u;
            for (u32 bit = 0; bit < 32; bit++) {
                if ((mem_u32(mask) & bitmask) == 0)
                    mem_w8(texels + 32 * row + bit, 255);
                bitmask >>= 1;
            }
            mask += 4;
        }
    } else {
        mem_w16(mem_u32(sprite + 28) + 30, colour);
        const s32 w = mem_u8(tex + 0);
        const s32 h = mem_u8(tex + 1);
        if (w * h < 2049) {
            for (u32 row = 0; row < 64; row++) {
                u32 bitmask = 0x80000000u;
                for (u32 bit = 0; bit < 32; bit++) {
                    if ((mem_u32(mask) & bitmask) == 0) {
                        const u32 p = texels + 16 * row + (bit >> 1);
                        if ((bit & 1) == 0)
                            mem_w8(p, mem_u8(p) | 0xF0);
                        else
                            mem_w8(p, mem_u8(p) | 0x0F);
                    }
                    bitmask >>= 1;
                }
                mask += 4;
            }
        } else if (w >= 65) {
            u32 t6 = 3;
            for (u32 t1 = 0; t1 < 32; t1++) {
                for (u32 t0 = 0; t0 < 2; t0++) {
                    u32 bitmask = 0x80000000u;
                    const u32 word = mask + 4 * (2 * t1 + t0);
                    const u32 fwd = (4 * t1 + t0) << 4;
                    const u32 back = ((t6 - t0) << 4) + 15;
                    for (u32 bit = 0; bit < 32; bit++) {
                        if ((mem_u32(word) & bitmask) == 0) {
                            const u32 half = bit >> 1;
                            const u32 p1 = texels + fwd + half;
                            const u32 p2 = texels + back - half;
                            if ((bit & 1) == 0) {
                                mem_w8(p1, mem_u8(p1) | 0xF0);
                                mem_w8(p2, mem_u8(p2) | 0x0F);
                            } else {
                                mem_w8(p1, mem_u8(p1) | 0x0F);
                                mem_w8(p2, mem_u8(p2) | 0xF0);
                            }
                        }
                        bitmask >>= 1;
                    }
                }
                t6 += 4;
            }
        } else {
            for (u32 t1 = 0; t1 < 64; t1++) {
                u32 bitmask = 0x80000000u;
                const u32 end_a = ((t1 ^ 1) << 4) + 15;
                const u32 end_b = ((127 - t1) << 4) + 15;
                for (u32 bit = 0; bit < 32; bit++) {
                    if ((mem_u32(mask) & bitmask) == 0) {
                        const u32 half = bit >> 1;
                        const u32 p1 = texels + end_a - half;
                        const u32 p2 = texels + end_b - half;
                        if ((bit & 1) == 0) {
                            mem_w8(p1, mem_u8(p1) | 0xF0);
                            mem_w8(p2, mem_u8(p2) | 0xF0);
                        } else {
                            mem_w8(p1, mem_u8(p1) | 0x0F);
                            mem_w8(p2, mem_u8(p2) | 0x0F);
                        }
                    }
                    bitmask >>= 1;
                }
                mask += 4;
            }
        }
    }
    if (mem_u16(A_TLUT_GREYSCALE) == 1)
        tlut_greyscale(mem_u32(sprite + 28) + 2 * (u32)mem_u16(tex + 2) - 2, 1);
}

// N64 0x8000C784: paints the blood masks onto wrestler `slot`'s textures, unless blood is off (u8 0x8007EF30
// nonzero): part 5 with mask 0x8003090C, part 4 with 0x80030A0C, part 3 with 0x80030C0C when the slot's body
// byte 0x80070450 has bit 0x80, else 0x80030B0C; colour 0xF801 (red).
// No Mercy: blood_stamp_apply (0x8001A6AC). Medium confidence.
void blood_apply(s16 slot) {
    if (mem_u8(0x8007EF30) != 0)  // u8: blood off
        return;
    const s32 s = slot;
    const u32 parts = 0x80073EB0 + 1012 * (u32)s;  // the slot's part records, 44 bytes each
    tex_paint_mask(parts + 220, 0x8003090C, 0xF801);  // part 5
    tex_paint_mask(parts + 176, 0x80030A0C, 0xF801);  // part 4
    if (mem_u8(0x80070450 + (u32)s) & 0x80)
        tex_paint_mask(parts + 132, 0x80030C0C, 0xF801);  // part 3
    else
        tex_paint_mask(parts + 132, 0x80030B0C, 0xF801);
}

// N64 0x8000C848: paints colour `colour_index` (u16 0x80070B14[colour_index]) into the masks of wrestler `slot`'s
// part records 5, 4 and 3 (0x80073EB0 + 1012 x slot + 44 x part) with tex_paint_mask: masks 0x8003090C,
// 0x80030A0C, and for part 3 0x80030C0C when bit 0x80 of byte 0x80070450[slot] is set, else 0x80030B0C.
// No Mercy: texture_stamp_by_class (0x8001A7B0). Medium confidence.
void wrestler_masks_paint_colour(s16 slot, s16 colour_index) {
    const u32 colour = mem_u16(0x80070B14u + (u32)((s32)colour_index * 2));
    const u32 parts = 1012u * (u32)(s32)slot;
    tex_paint_mask(0x80073F8Cu + parts, 0x8003090Cu, (u16)colour);  // part 5
    tex_paint_mask(0x80073F60u + parts, 0x80030A0Cu, (u16)colour);  // part 4
    if (mem_u8(0x80070450u + (u32)(s32)slot) & 0x80)
        tex_paint_mask(0x80073F34u + parts, 0x80030C0Cu, (u16)colour);  // part 3
    else
        tex_paint_mask(0x80073F34u + parts, 0x80030B0Cu, (u16)colour);
}
}  // namespace revenge
