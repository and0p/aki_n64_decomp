// rv_main_new.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_new.cpp; checked against the
// machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x80008810: one-time setup of the model and animation system at boot. On the first call (u32 0x80030830
// nonzero, cleared here) reads the first four bytes of each of the 4017 animation files 3641-7657 into the u16
// pair table 0x800669CC + 4 x file (frame count at +2). Then loads the animation record file 527 (A_ANIM_RECORDS),
// sets up the four slots' 252-byte animation stream records (0x800706A8) with a 25088-byte stream buffer each,
// their three message queues and their rope bytes, builds 19 translation matrices from the byte pairs at
// 0x800307C2, opens the cartridge's PI handle and turns animation sounds on.
// - First call: a 4-byte buffer; for files 3641-7657: file_lookup, rom_dma 4 bytes from the file's ROM address,
//   its two u16s to 0x8006A2B0 + 4 x i / +2, anim_frame_count(file) (result unused); the buffer is freed.
// - File 527: heap_alloc(size) to A_ANIM_RECORDS, file_read into it.
// - Slots 0-3: stream buffer heap_alloc(25088) to 0x800485A0 + 4 x slot; the stream record's +0 = 1, +2 = 0,
//   +4 = -1, +0x18 = -1, +0x1A = -1; queues +0x5C (message +0x8C), +0x90 (message +0xF0), +0xA8 (message +0xF4),
//   one message each; +0xF8 = +0xFA = 0; A_LIMB_ROPE[slot][1..7] = -1 and A_LIMB_ROPE_SIDE[slot][1..7] = 0.
// - Matrices 0x80074EC0 + 64 x m (m 0-18): mtx_translate(-(f32)s8 [0x800307C2 + 2 m],
//   -(f32)s8 [0x800307C3 + 2 m], 0) (the s8 pairs at 0x800307C0, pair 0 unused).
// - osCartRomInit's handle to 0x8004859C; s16 0x8006E440 (No Mercy A_ANIM_SOUND_ON) = 1.
void anim_system_init() {
    if (mem_u32(0x80030830) != 0) {  // u32: the animation frame-count table still to be read
        const u32 buf = heap_alloc(4);
        for (u32 i = 0; i < 4017; i++) {
            u32 info[4];  // sp+16: file_lookup's record (info[0] the ROM address)
            file_lookup(info, (u16)(3641 + i));
            rom_dma(info[0], buf, 4);
            // 0x800669CC + 4 x file: per animation file, two u16 from its header (+2 the frame count)
            mem_w16(0x8006A2B0 + 4 * i, mem_u16(buf + 0));
            mem_w16(0x8006A2B2 + 4 * i, mem_u16(buf + 2));
            anim_frame_count((s16)(3641 + i));  // reads the entry back; result unused
        }
        heap_free(buf);
        mem_w32(0x80030830, 0);
    }
    u32 info[4];       // sp+32
    u32 read_info[4];  // sp+48
    file_lookup(info, 527);
    const u32 records = heap_alloc(info[2]);
    mem_w32(A_ANIM_RECORDS, records);
    file_read(read_info, 527, records);
    for (u32 slot = 0; slot < 4; slot++) {
        const u32 stream = 0x800706A8 + 252 * slot;  // the slot's animation stream record
        mem_w32(0x800485A0 + 4 * slot, heap_alloc(25088));  // the slot's stream data buffer
        mem_w16(stream + 0x00, 1);
        mem_w16(stream + 0x02, 0);
        mem_w16(stream + 0x04, 0xFFFF);
        mem_w16(stream + 0x18, 0xFFFF);
        mem_w16(stream + 0x1A, 0xFFFF);
        osCreateMesgQueue(stream + 0x5C, stream + 0x8C, 1);  // 0x80070704 / 0x80070734
        osCreateMesgQueue(stream + 0x90, stream + 0xF0, 1);  // 0x80070738 / 0x80070798
        osCreateMesgQueue(stream + 0xA8, stream + 0xF4, 1);  // 0x80070750 / 0x8007079C
        mem_w16(stream + 0xF8, 0);  // 0x800707A0
        mem_w16(stream + 0xFA, 0);  // 0x800707A2
        for (u32 j = 1; j < 8; j++) {
            mem_w8(A_LIMB_ROPE + 8 * slot + j, 0xFF);
            mem_w8(A_LIMB_ROPE_SIDE + 8 * slot + j, 0);
        }
    }
    for (u32 k = 1; k < 20; k++) {
        // 0x800307C0: s8 (x, y) pairs, pair k used for matrix k - 1; 0x80074EC0: 64-byte matrices
        const s32 px = mem_s8(0x800307C0 + 2 * k);
        const s32 py = mem_s8(0x800307C0 + 2 * k + 1);
        mtx_translate(0x80074EC0 + 64 * (k - 1), (f32)(-px), (f32)(-py), 0.0f);
    }
    mem_w32(0x8004859C, osCartRomInit());  // the cartridge's PI handle
    mem_w16(0x8006E440, 1);                // animation sounds on (No Mercy A_ANIM_SOUND_ON)
}

// N64 0x8000BDD0: links wrestler `slot`'s 23 render nodes (A_MODEL_NODES + 5060 x slot) into its body tree and
// gives each its part (0x80073EB0 + 1012 x slot, 44 bytes each) and model file.
// - The roster name (0x8006A2A4[slot]) gives the kind (u16 table 0x80031998[bank][index]) and the costume
//   record (list 0x80032B44[bank][index] at the selector 0x8007DFB0[slot]); the kind and the selector
//   0x8007DFBC[slot] pick a body record (0x800360F0[kind & 0x7F][sel]) whose first u16 is stored as a byte at
//   0x80070450[slot] and picks the s16 file table 0x800317F0[that & 0x7F].
// - Node 0's +4 = node 1; nodes 1-19 in a sibling chain under node 0: when s8 0x80031088[k] >= 0 the file is
//   the file table's entry at that index; else node 4 takes the costume's +0 file and node 5 its +2; any other
//   node is skipped. Node 19's +8 = 0.
// - Costume +4 nonzero: node 20 (mode byte from node 5) is set up under node 5 with that file and is node 5's
//   +4; else node 20 is hidden (mode 0x80, +0 = 0), its display record cleared, node 5's +4 = 0.
// - mesh_split_seam links seven groups of nodes, then nudges node 12's and 19's records (+16 -= 5), copies node
//   4's record +20 to node 3's, and sets +36 of nodes 7 / 14 (-5), 6 / 13 (-7), 8 / 15 (7).
void model_nodes_build(s16 slot) {
    const s32 s = slot;
    const u32 pool = 0x8007C3D0 + 16 * (u32)s;  // the slot's Vtx / Gfx pool
    const u32 name = mem_u16(0x8006A2A4 + 2 * (u32)s);
    const u32 bank4 = (name >> 6) & 0x7C;
    const u32 index = (name & 0x1F) - 1;
    const u32 kinds = mem_u32(0x80031998 + bank4);
    const u32 lists = mem_u32(0x80032B44 + bank4);
    const u32 kind = mem_u16(kinds + 2 * index) & 0x7F;
    const u32 parts = 0x80073EB0 + 1012 * (u32)s;
    const s32 sel37 = mem_s16(0x8007DFBC + 2 * (u32)s);
    const u32 body = mem_u32(mem_u32(mem_u32(0x800360F0 + 4 * kind) + 4 * (u32)sel37));
    const s32 sel36 = mem_s16(0x8007DFB0 + 2 * (u32)s);
    const u32 list = mem_u32(lists + 4 * index);
    const u32 body_kind = mem_u16(body + 0);
    const u32 costume = mem_u32(list + 4 * (u32)sel36);
    const u32 files = mem_u32(0x800317F0 + 4 * (body_kind & 0x7F));  // s16 file per node (sp+44)
    const u32 nodes = A_MODEL_NODES + 5060 * (u32)s;
    mem_w8(0x80070450 + (u32)s, (u8)body_kind);  // the whole u16's low byte (bit 0x80 read by blood_apply)
    mem_w32(nodes + 4, nodes + 220);              // node 0's child: node 1
    u32 node = nodes + 220;
    u32 part = parts + 44;
    for (u32 k = 1; k < 20; k++) {
        const s32 f = mem_s8(0x80031088 + k);  // s8 per node: index into the file table, -1 none
        if (f >= 0) {
            node_setup_part(node, part, pool, mem_s16(files + 2 * (u32)f), nodes, 0, nodes + 220 * (k + 1));
        } else if (k == 4) {
            node_setup_part(nodes + 880, parts + 176, pool, mem_s16(costume + 0), nodes, 0, nodes + 1100);
        } else if (k == 5) {
            node_setup_part(nodes + 1100, parts + 220, pool, mem_s16(costume + 2), nodes, 0, nodes + 1320);
        }
        part += 44;
        node += 220;
    }
    mem_w32(nodes + 4188, 0);  // node 19's +8: end of the sibling chain
    if (mem_s16(costume + 4) != 0) {
        const u32 n20 = nodes + 4400;
        mem_w8(n20 + 24, mem_u8(nodes + 1124));  // node 5's mode byte
        node_setup_part(n20, parts + 880, 0x8007C3D0 + 16 * (u32)(s32)slot, mem_s16(costume + 4), nodes + 1100,
                        0, 0);
        mem_w32(nodes + 1104, n20);  // node 5's child: node 20
    } else {
        const u32 rec = mem_u32(nodes + 4420);  // node 20 +20: its display record
        mem_w8(nodes + 4424, 128);
        mem_w32(nodes + 4400, 0);
        if (rec != 0) {
            mem_w32(rec + 48, 0);
            mem_w16(mem_u32(nodes + 4420) + 44, 0);
            mem_w16(mem_u32(nodes + 4420) + 46, 0);
            mem_w32(mem_u32(nodes + 4420) + 52, 0);
        }
        mem_w32(nodes + 1104, 0);
    }
    mesh_split_seam(nodes + 440, parts + 88, nodes + 220, nodes + 660);
    mesh_split_seam(nodes + 880, parts + 176, nodes + 660, nodes + 1100);
    mesh_split_seam(nodes + 1540, parts + 308, nodes + 1320, nodes + 220);
    mesh_split_seam(nodes + 3080, parts + 616, nodes + 2860, nodes + 220);
    mesh_split_seam(nodes + 2420, parts + 484, nodes + 1980, nodes + 2640);
    mesh_split_seam(nodes + 3520, parts + 704, nodes + 3740, nodes + 4180);
    mesh_split_seam(nodes + 220, parts + 44, nodes + 1540, nodes + 3080);
    u32 rec = mem_u32(nodes + 2660);  // node 12 +20
    mem_wf32(rec + 16, mem_f32(rec + 16) - 5.0f);
    rec = mem_u32(nodes + 4200);  // node 19 +20
    mem_wf32(rec + 16, mem_f32(rec + 16) - 5.0f);
    {
        const u32 from = mem_u32(nodes + 900);  // node 4 +20
        const u32 to = mem_u32(nodes + 680);    // node 3 +20
        mem_wf32(to + 20, mem_f32(from + 20));
    }
    mem_wf32(mem_u32(nodes + 1560) + 36, -5.0f);  // node 7
    mem_wf32(mem_u32(nodes + 3100) + 36, -5.0f);  // node 14
    mem_wf32(mem_u32(nodes + 1340) + 36, -7.0f);  // node 6
    mem_wf32(mem_u32(nodes + 2880) + 36, -7.0f);  // node 13
    mem_wf32(mem_u32(nodes + 1780) + 36, 7.0f);   // node 8
    mem_wf32(mem_u32(nodes + 3320) + 36, 7.0f);   // node 15
}

// N64 0x8000C1B8: loads the textures of wrestler `slot`'s parts, in two halves (`which` 0: parts 1-12, the
// head (part 4), part 5 and the alternate-look pair; nonzero: parts 13-19 and part 20).
// - The body texture table: 0x800360F0[kind & 0x7F][0x8007DFBC[slot]], entry costume +22; per part k with
//   s8 0x80031088[k] = t >= 0: texture_load_bind_recolour(part k, table[t] +4, table[t] +2, slot, k).
// - which 0: texture_load_bind_recolour(part 4, costume +8, +6, slot, 4); texture_load_bind(part 5, costume +12, +10); costume
//   +18 nonzero: tex_pair_load(0x80070458 + 8 x slot, costume +20, +18), the slot's alternate-look byte
//   0x800706A4 = 1 and the u16 0x80073E90[slot] = the size of file costume +18; else the byte = 0.
// - which nonzero: parts 13-19 as above, and each but 15 whose texture file is below 2541 is mirrored
//   (sprite_flip_x); then costume +4 nonzero: texture_load_bind(part 20, costume +16, +14).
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
            mem_w8(0x800706A4 + (u32)s, 1);               // the slot's alternate-look byte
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

// N64 0x8000E4FC: wrestler `slot`'s voice sound `n`: the roster name (0x8006A2A4[slot]) picks a row of s16
// voice indices (0x80031060[bank], two per wrestler), whose entry n indexes the s16 sound table 0x80030DD4.
s16 wrestler_voice_sound(s16 slot, s16 n) {
    const u32 name = mem_u16(0x8006A2A4 + 2 * (u32)(s32)slot);
    const u32 index = (name & 0x1F) - 1;
    const u32 bank4 = (name >> 6) & 0x7C;
    const u32 row = mem_u32(0x80031060 + bank4);
    const s32 v = mem_s16(row + 2 * (2 * index + (u32)(s32)n));
    return mem_s16(0x80030DD4 + 2 * (u32)v);
}

// N64 0x8000EDC4: sets up the arena's objects: calls arena_crowd_swap (which binds the crowd nodes' models,
// alternating the two palette sets each call).
void crowd_animate() {
    arena_crowd_swap();
}

// N64 0x8000EF90: builds the arena's crowd: six scenery objects (the arena's stage pair from the per-arena tables
// 0x80036CB4 / 0x80036CCC / 0x80036CE4 with count s8 0x80036CAC, both into their record and handle; then the
// shared stands from 0x80036768 (19 parts, palettes 0x80036790 / 0x800367B8) and 0x80036750 (3 parts, palettes
// 0x80036758 / 0x80036760)), and eight render nodes at 0x80056950 under node 0.
// - Nodes 1-4: kind 0, bound to the first stands object (node 4: the arena's first object), added to the draw
//   list, display record +36 = 2992, turned (k & 3) x 90 degrees about y.
// - Nodes 5-7: kind 5, bound to the first small object, turned (k & 3) x 90 degrees.
// - Node 7's +8 = 0; the tree is updated (node_tree_update).
void arena_crowd_build() {
    const u32 nodes = 0x80056950;  // the crowd's eight render nodes, 220 bytes each
    s32 arena = mem_s16(0x80059D82);  // s16: the arena
    mem_w32(0x80058A0C, scenery_object(0x80058A10, mem_u32(0x80036CB4 + 4 * (u32)arena),
                                       mem_u32(0x80036CCC + 4 * (u32)arena), mem_s8(0x80036CAC + (u32)arena)));
    arena = mem_s16(0x80059D82);
    mem_w32(0x80058F90, scenery_object(0x80058FA0, mem_u32(0x80036CB4 + 4 * (u32)arena),
                                       mem_u32(0x80036CE4 + 4 * (u32)arena), mem_s8(0x80036CAC + (u32)arena)));
    mem_w32(0x80059520, scenery_object(0x80059528, 0x80036768, 0x80036790, 19));
    mem_w32(0x80059898, scenery_object(0x800598A0, 0x80036768, 0x800367B8, 19));
    mem_w32(0x80059C10, scenery_object(0x80059C18, 0x80036750, 0x80036758, 3));
    mem_w32(0x80059CC8, scenery_object(0x80059CD0, 0x80036750, 0x80036760, 3));
    node_init(nodes, 0, 0.0f, 0.0f, 0.0f);
    mem_w32(nodes + 4, nodes + 220);  // node 0's child: node 1
    u32 k = 1;  // s1
    u32 node = nodes + 220;
    for (u32 i = 1; i < 5; i++) {
        node_init(node, 0, 0.0f, 0.0f, 0.0f);
        if (i == 4)
            node_bind_model(node, 0x80058A10, mem_u32(0x80058A0C), 0);
        else
            node_bind_model(node, 0x80059528, mem_u32(0x80059520), 0);
        draw_list_add_unique(node);
        mem_wf32(mem_u32(node + 20) + 36, 2992.0f);
        mem_w32(node + 0, nodes);
        mem_w32(node + 8, nodes + 220 * (k + 1));
        f32 m[16];
        mtx_rotate_y(m, (f32)((f64)(k & 3) * 90.0));  // 0x8003B238; into node +28 in the original
        for (u32 j = 0; j < 16; j++)
            mem_wf32(node + 28 + 4 * j, m[j]);
        node += 220;
        k++;
    }
    for (u32 i = 5; i < 8; i++) {
        node = nodes + 220 * k;
        node_init(node, 5, 0.0f, 0.0f, 0.0f);
        node_bind_model(node, 0x80059C18, mem_u32(0x80059C10), 0);
        draw_list_add_unique(node);
        mem_w32(node + 0, nodes);
        mem_w32(node + 8, nodes + 220 * (k + 1));
        f32 m[16];
        mtx_rotate_y(m, (f32)((f64)(k & 3) * 90.0));  // 0x8003B238 kept in f22; into node +28 in the original
        for (u32 j = 0; j < 16; j++)
            mem_wf32(node + 28 + 4 * j, m[j]);
        k++;
    }
    mem_w32(nodes + 220 * k - 212, 0);  // node 7's +8: end of the sibling chain
    node_tree_update(nodes);
}

// N64 0x80012CD0: per frame, places the four loose objects' render nodes (0x8005A3C0 + 220 x i) from their
// model records (A_OBJ_MODELS + 92 x i) and the four held-object nodes (0x8005A730 + 220 x i).
// - Record +3 (type) not -1: types below 11 get the rotation of the three s32 angles (+0x10 / +0x14 / +0x18,
//   x 0.087890625 degrees) times a y turn (+0x1C) into node +28; types 11 and up are drawn by object_fx_draw
//   and get func_8001A490(node +28, 0, pos - the camera point from camera_eye_get). Then the translation
//   (+4 / +8 / +0xC), the tree update, the world point of the origin into +0x20 and, with a probe count (+1),
//   the probe points (s8 tables 0x80036D30 / 0x80036D38 from index count) into +0x2C (12 bytes each); the
//   node's mode byte is the holder's (+2) node 17 mode byte.
// - Then, when s8 0x80070478[2 i] is not -1, node 0x8005A730 + 220 x i takes the mode byte of slot i's node
//   0x80070479[2 i] and its tree is updated.
void objects_draw() {
    const f64 k_deg = 0.087890625;  // 0x8003B310: 360 / 4096
    for (u32 i = 0; i < 4; i++) {
        const u32 rec = A_OBJ_MODELS + 92 * i;
        if (mem_s8(rec + 3) != -1) {
            const s32 type = mem_s8(rec + 3);
            const u32 node = 0x8005A3C0 + 220 * i;  // the object's render node
            const u32 m = node + 28;                // its local matrix
            f32 obj_m[16];
            if (type < 11) {
                f32 rot[16];  // sp+96
                f32 yaw[16];  // sp+32
                const f32 ax = (f32)((f64)mem_s32(rec + 0x10) * k_deg);
                const f32 ay = (f32)((f64)mem_s32(rec + 0x14) * k_deg);
                const f32 az = (f32)((f64)mem_s32(rec + 0x18) * k_deg);
                mtx_rotate_joint(rot, ax, ay, az);
                mtx_rotate_y(yaw, (f32)((f64)mem_s32(rec + 0x1C) * k_deg));
                mtx_mul(rot, yaw, obj_m);  // into node +28 in the original
            } else {
                object_fx_draw((s16)i);
                f32 cx, cy, cz;  // sp+160 / 164 / 168
                camera_eye_get(&cx, &cy, &cz);
                const f32 dx = mem_f32(rec + 0x4) - cx;
                const f32 dy = mem_f32(rec + 0x8) - cy;
                const f32 dz = mem_f32(rec + 0xC) - cz;
                for (u32 j = 0; j < 16; j++)
                    obj_m[j] = mem_f32(m + 4 * j);
                func_8001A490(obj_m, 0.0f, dx, dy, dz);  // a1 = 0 (integer zero, 0.0f)
            }
            // mtx_set_translation on node +28 in the original: done on the host copy, written back once
            mtx_set_translation(obj_m, mem_f32(rec + 0x4), mem_f32(rec + 0x8), mem_f32(rec + 0xC));
            for (u32 j = 0; j < 16; j++)
                mem_wf32(m + 4 * j, obj_m[j]);
            node_tree_update(node);
            {
                f32 ox, oy, oz;
                mtx_mul_point(node + 92, 0.0f, 0.0f, 0.0f, &ox, &oy, &oz);
                mem_wf32(rec + 0x20, ox);
                mem_wf32(rec + 0x24, oy);
                mem_wf32(rec + 0x28, oz);
            }
            if (mem_s8(rec + 3) != -1 && mem_s8(rec + 1) != 0) {
                u32 out = A_OBJ_MODELS + 0x2C + 92 * i;  // the probe points, 12 bytes each
                u32 p = 0;
                do {
                    const u32 at = (u32)(mem_s8(rec + 1) + (s32)p);  // indexed from the count
                    const f32 px = (f32)mem_s8(0x80036D30 + at);
                    const f32 pz = (f32)mem_s8(0x80036D38 + at);
                    f32 ox, oy, oz;
                    mtx_mul_point(node + 92, px, 0.0f, pz, &ox, &oy, &oz);
                    mem_wf32(out + 0, ox);
                    mem_wf32(out + 4, oy);
                    mem_wf32(out + 8, oz);
                    p++;
                    out += 12;
                } while (p < (u32)(s32)mem_s8(rec + 1));
            }
            // the holder's (+2) node 17 mode byte (A_MODEL_NODES + 5060 x holder + 220 x 17 + 24)
            mem_w8(node + 24, mem_u8(0x80066054 + 5060 * (u32)(s32)mem_s8(rec + 2)));
        }
        if (mem_s8(0x80070478 + 2 * i) != -1) {
            const s32 k = mem_s8(0x80070479 + 2 * i);  // the slot's node index
            const u32 node = 0x8005A730 + 220 * i;      // the held object's render node
            mem_w8(node + 24, mem_u8(0x800651B8 + 220 * (u32)k + 5060 * i));  // slot i's node k mode byte
            node_tree_update(node);
        }
    }
}

// N64 0x8002AAFC: frees the text system's buffers: first the bitmaps of the 128 text records (*0x8007FC34,
// 24 bytes each) whose string word is -1; then every record still in use: a string inside the 2880-byte
// string area (*0x8007FC3C) has its +64 / +68 words and first byte cleared, the bitmap (+4) is freed and the
// record emptied; then the two buffers 0x80064AD0 / 0x80064AD4, the string area and the table.
void texts_free() {
    u32 rec = mem_u32(0x8007FC34);  // the 128 text records
    for (s32 i = 0; i < 128; i++) {
        if (mem_s32(rec + 0) == -1) {
            heap_free(mem_u32(rec + 4));
            mem_w32(rec + 0, 0);
        }
        rec += 24;
    }
    for (s32 i = 0; i < 128; i++) {
        const u32 r = mem_u32(0x8007FC34) + 24 * (u32)i;
        const u32 str = mem_u32(r + 0);
        if (str != 0) {
            const u32 area = mem_u32(0x8007FC3C);  // the string area
            if (!(str < area) && str < area + 2880) {
                mem_w32(str + 64, 0);
                mem_w32(str + 68, 0);
                mem_w8(str + 0, 0);
            }
            heap_free(mem_u32(r + 4));
            mem_w32(r + 0, 0);
        }
    }
    heap_free(mem_u32(0x80064AD0));
    heap_free(mem_u32(0x80064AD4));
    heap_free(mem_u32(0x8007FC3C));
    heap_free(mem_u32(0x8007FC34));
}

}  // namespace revenge
