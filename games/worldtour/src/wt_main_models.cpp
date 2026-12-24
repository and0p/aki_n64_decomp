// wt_main_models.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_models.cpp; checked
// against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x8000C854: loads wrestler model slot `slot` for roster entry `roster_entry`, costume `costume` and the
// variant `unused` (each clamped to 0 when out of range).
// No Mercy: wrestler_model_load (0x800140B4). A different function body: no appearance, blood or face buffers;
// World Tour inits each part record with node_sprite_init and builds the model from the roster tables here.
// - The first call (s32 0x80032B70 nonzero, cleared here) resets slots 0-3: roster, costume and variant -1,
//   byte 0x800574E0[k] 0, the 23 words at 0x800574E8 + 92 k and the three s16 at 0x800574B8 + 6 k zeroed.
// - Clamps costume to the roster entry's costume count (costume_count) and the variant to costume_variant_count's count
//   (always 0 in this build, so the variant is always 0); records the three.
// - model_load_nop (empty) with the three byte arguments; node_sprite_init on the slot's 23 nodes and part records
//   (type 4 at the origin); model_build_nodes, model_load_textures 0 and 1, model_part_bounds, model_scale_apply,
//   slot_voices_init; limb_shadows_init on the slot's secondary nodes (0x800524B0) and parts (0x80051650).
// Revenge: wrestler_model_load (0x8000C91C).
void wrestler_model_load(s16 slot, s16 roster_entry, s16 costume, s16 unused, s8 a4, s8 a5, s8 a6) {
    if (mem_s32(0x80032B70) != 0) {  // first call
        mem_w32(0x80032B70, 0);
        for (u32 k = 0; k < 4; k++) {
            mem_w16(A_MODEL_ROSTER + 2 * k, 0xFFFF);
            mem_w16(A_MODEL_COSTUME + 2 * k, 0xFFFF);
            mem_w16(0x800574D8 + 2 * k, 0xFFFF);  // s16[4] variant per slot
            mem_w8(0x800574E0 + k, 0);             // u8[4]
            for (u32 j = 0; j < 23; j++)
                mem_w32(0x800574E8 + 92 * k + 4 * j, 0);  // u32[4][23]
            for (u32 j = 0; j < 3; j++)
                mem_w16(0x800574B8 + 6 * k + 2 * j, 0);   // s16[4][3]
        }
    }
    if (!(costume < costume_count(roster_entry)))
        costume = 0;
    if (!(unused < costume_variant_count(roster_entry)))
        unused = 0;
    s32 s = slot;
    mem_w16(A_MODEL_ROSTER + 2 * (u32)s, (u16)roster_entry);
    mem_w16(A_MODEL_COSTUME + 2 * (u32)s, (u16)costume);
    mem_w16(0x800574D8 + 2 * (u32)s, (u16)unused);
    model_load_nop(slot, a4, a5, a6);
    u32 node = A_MODEL_NODES + 5060u * (u32)s;
    u32 part = A_MESH_PARTS + 920u * (u32)s;
    for (u32 k = 0; k < 23; k++) {
        node_sprite_init(node, part, 4, 0.0f, 0.0f, 0.0f);
        node += 220;
        part += 40;
    }
    model_build_nodes(slot);
    model_load_textures(slot, 0);
    model_load_textures(slot, 1);
    model_part_bounds(slot);
    model_scale_apply(slot);
    slot_voices_init(slot);
    limb_shadows_init(0x800524B0 + 5060u * (u32)s, 0x80051650 + 920u * (u32)s);  // secondary nodes / parts
}

// N64 0x8000CB8C: frees wrestler `slot`'s model: roster, costume and the s16 at 0x800574D8 set to -1, the slot's 23
// heap buffers (0x800574E8 + 92 x slot) freed and cleared, the render nodes (model_nodes_free), the three sound voices
// (slot_voices_free) and the 20 limb-shadow nodes (limb_shadows_free).
// No Mercy: wrestler_model_free (0x80014678). Here: no name bank byte; a loop of 23 heap buffers freed by pointer
// (No Mercy frees 2 face buffers last); the node loop is a call of its own (model_nodes_free) after the buffers;
// slot_voices_free releases sound voices where No Mercy frees its pool; the limb shadows are freed last.
void wrestler_model_free(s16 slot) {
    s32 s = slot;
    mem_w16(A_MODEL_ROSTER + 2u * (u32)s, 0xFFFF);
    mem_w16(A_MODEL_COSTUME + 2u * (u32)s, 0xFFFF);
    mem_w16(0x800574D8u + 2u * (u32)s, 0xFFFF);  // s16[4] right after g_model_costume
    u32 buf = 0x800574E8u + 92u * (u32)s;        // u32[4][23]: the slot's heap buffers
    for (u32 k = 0; k < 23; k++, buf += 4) {
        if (mem_u32(buf) != 0) {
            heap_free(mem_u32(buf));
            mem_w32(buf, 0);
        }
    }
    model_nodes_free((s16)s);
    slot_voices_free((s16)s);
    // the slot's limb-shadow nodes (0x800524B0, 5060 bytes a slot) and their parts (0x80051650, 920 bytes a slot)
    limb_shadows_free(0x800524B0u + 5060u * (u32)s, 0x80051650u + 920u * (u32)s);
}

// N64 0x8000992C: match start set-up of the model system.
// - g_anim_headers = heap_alloc(2598 * 4); anim_headers_load; anim_table_load (file 618).
// - Per slot 0-3: a 0x6880-byte stream buffer (A_ANIM_STREAM_BUF), the stream record (+0 1, +1 0, +2 / +0x14 /
//   +0x16 -1) and its one-message queue (+0x58, buffer +0x88); limbs 1-7 of the slot's rope tables (0x8004AAB0
//   rope -1, 0x8004AAD0 side 0; limb 0 is not touched).
// - Joints 1-19: the inverse bind matrix at 0x8004B0B0 + 64 * joint = translation by (-bind x, -bind y, 0) from
//   A_BIND_XY.
// - The PI handle from osDriveRomInit into 0x80047BD0 (used by anim_stream_next); animation sounds on (0x8004B89C).
void models_init() {
    mem_w32(A_ANIM_HEADERS, heap_alloc(10392));
    anim_headers_load();
    anim_table_load();
    for (s32 i = 0; i < 4; i++) {
        mem_w32(A_ANIM_STREAM_BUF + 4u * (u32)i, heap_alloc(26752));
        u32 stream = A_ANIM_STREAM + 140u * (u32)i;
        mem_w8(stream + 0, 1);
        mem_w8(stream + 1, 0);
        mem_w16(stream + 2, (u16)-1);
        mem_w16(stream + 20, (u16)-1);  // anim id
        mem_w16(stream + 22, (u16)-1);  // frame
        osCreateMesgQueue(stream + 0x58, stream + 0x88, 1);
        for (s32 limb = 1; limb < 8; limb++) {
            mem_w8(0x8004AAB0u + 8u * (u32)i + (u32)limb, (u8)-1);  // s8[4][8]: the limb's rope, -1 none
            mem_w8(0x8004AAD0u + 8u * (u32)i + (u32)limb, 0);       // s8[4][8]: the limb's ring side
        }
    }
    for (s32 j = 1; j < 20; j++) {
        u32 bind = A_BIND_XY + 2u * (u32)j;
        s32 bx = mem_s8(bind + 0);
        s32 by = mem_s8(bind + 1);
        // 0x8004B0B0: the inverse bind matrices (64 bytes a joint)
        mtx_translate(0x8004B0B0u + 64u * (u32)j, (f32)(0 - bx), (f32)(0 - by), 0.0f);
    }
    mem_w32(0x80047BD0, osDriveRomInit());  // u32: the cartridge PI handle
    mem_w16(0x8004B89C, 1);                 // s16: animation sounds on
}

// N64 0x8000BB54: binds a texture to a mesh part record: texture_load_bind(part, a1, a2). The fourth (s16) and fifth
// (stack) arguments model_load_textures passes are spilled and never read.
// Revenge: texture_load_bind_recolour (0x8000BC78). Medium confidence.
void texture_load_bind_s16(u32 part, s16 a1, s16 a2, s16 a3, s32 a4) {
    (void)a3;
    (void)a4;
    texture_load_bind(part, a1, a2);
}

// N64 0x8000BB8C: builds the render nodes of model `slot` (A_MODEL_NODES, 23 nodes of 220 bytes) from its costume.
// - Costume record = A_COSTUME_TABLES[group][index - 1][costume] (roster entry A_MODEL_ROSTER[slot] = group << 8 |
//   index + 1, costume A_MODEL_COSTUME[slot]); its first s16 is the body type, kept in 0x800574E4[slot] (bit 7
//   masked off for the body list), and bits 8-11 pick the head variant record in A_HEAD_TABLES.
// - Node 0's child is node 1. Bones 1-19: a bone with a body part (A_BONE_PART >= 0) gets the mesh from the body
//   type's list; bones 4 and 5 (the head) get head meshes 0 and 1; each is set up with parent node 0 and sibling
//   the next node; node 19 ends the sibling chain.
// - Node 20: head mesh 2 under node 5 (byte +24 copied from node 5), or empty (+0 = 0, +24 = 128) without one.
// - Nodes 21 / 22: body list entries 17 / 18 (the feet extras) under nodes 8 / 15.
// - Seam vertex splits between neighbouring parts; nodes 12 and 19's display records' f32 +16 lowered by 5.
void model_build_nodes(s16 slot) {
    s16 roster = mem_s16(A_MODEL_ROSTER + 2u * (u32)(s32)slot);
    u32 group4 = (u32)(((s32)roster >> 8) & 0x1F) * 4;
    u32 index4 = (u32)((roster - 1) & 0x1F) * 4;
    s16 costume = mem_s16(A_MODEL_COSTUME + 2u * (u32)(s32)slot);
    u32 costumes = mem_u32(mem_u32(A_COSTUME_TABLES + group4) + index4);
    u32 crec = mem_u32(costumes + 4u * (u32)(s32)costume);  // the costume record (s16s)
    u32 body_type_at = 0x800574E4u + (u32)(s32)slot;        // u8[4]: the slot's body type
    mem_w8(body_type_at, (u8)mem_s16(crec + 0));
    u32 heads = mem_u32(mem_u32(A_HEAD_TABLES + group4) + index4);
    u32 head = mem_u32(heads + 4u * (u32)((mem_s16(crec + 0) & 0xF00) >> 8));  // the head variant record (s16s)
    u32 body = mem_u32(A_BODY_PARTS + 4u * (u32)(mem_u8(body_type_at) & ~0x80u));  // the body type's mesh list
    u32 nodes = A_MODEL_NODES + 5060u * (u32)(s32)slot;
    u32 parts = A_MESH_PARTS + 920u * (u32)(s32)slot;
    u32 node1 = nodes + 220;  // sp+72
    mem_w32(nodes + 4, node1);  // node 0's first child
    u32 bone_part = A_BONE_PART;
    for (s32 i = 1; i < 20; i++, bone_part++) {
        s8 bp = mem_s8(bone_part);
        u32 node = nodes + 220u * (u32)i;
        if (bp >= 0) {
            node_setup_part(node, parts + 40u * (u32)i, mem_s16(body + 2u * (u32)(s32)bp), nodes, 0, node + 220);
        } else if (i == 4) {
            node_setup_part(node, parts + 40u * (u32)i, mem_s16(head + 0), nodes, 0, node + 220);
        } else if (i == 5) {
            node_setup_part(node, parts + 40u * (u32)i, mem_s16(head + 2), nodes, 0, node + 220);
        }
    }
    mem_w32(nodes + 4188, 0);  // node 19's sibling
    u32 node5 = nodes + 1100;
    if (mem_s16(head + 4) == 0) {
        mem_w8(nodes + 4424, 128);  // node 20 +24
        mem_w32(nodes + 4400, 0);   // node 20 +0
    } else {
        u32 node20 = nodes + 4400;
        mem_w8(nodes + 4424, mem_u8(nodes + 1124));  // node 20 +24 = node 5 +24
        node_setup_part(node20, parts + 800, mem_s16(head + 4), node5, 0, 0);
        mem_w32(nodes + 1104, node20);  // node 5's first child
    }
    u32 node21 = nodes + 4620;
    node_setup_part(node21, parts + 840, mem_s16(body + 34), nodes + 1760, 0, 0);  // under node 8
    mem_w32(nodes + 1764, node21);  // node 8's first child
    u32 node22 = nodes + 4840;
    node_setup_part(node22, parts + 880, mem_s16(body + 36), nodes + 3300, 0, 0);  // under node 15
    mem_w32(nodes + 3304, node22);  // node 15's first child
    u32 node3 = nodes + 660;
    mesh_split_seam(nodes + 440, parts + 80, node1, node3);          // node 2
    mesh_split_seam(nodes + 880, parts + 160, node3, node5);         // node 4
    u32 node7 = nodes + 1540;
    mesh_split_seam(node7, parts + 280, nodes + 1320, node1);        // node 7
    u32 node14 = nodes + 3080;
    mesh_split_seam(node14, parts + 560, nodes + 2860, node1);       // node 14
    mesh_split_seam(nodes + 2420, parts + 440, nodes + 1980, nodes + 2640);  // node 11 (9, 12)
    mesh_split_seam(nodes + 3520, parts + 640, nodes + 3740, nodes + 4180);  // node 16 (17, 19)
    mesh_split_seam(node1, parts + 40, node7, node14);               // node 1
    u32 rec12 = mem_u32(nodes + 2660);  // node 12's display record (+20)
    mem_wf32(rec12 + 16, mem_f32(rec12 + 16) - 5.0f);
    u32 rec19 = mem_u32(nodes + 4200);  // node 19's display record (+20)
    mem_wf32(rec19 + 16, mem_f32(rec19 + 16) - 5.0f);
}

// N64 0x8000BF70: loads the textures and palettes of model `slot`'s parts from its costume record (pairs of s16 at
// +2 / +4 per body part) and head variant record.
// - which 0: parts 1-12 (bones with a body part), the head's two texture / palette pairs on parts 4 and 5 (head
//   +8/+6, +12/+10), and the face texture (head +20/+18) into 0x80051630[slot] with flag 0x800574E0[slot] = 1, or
//   the flag 0 without one.
// - which != 0: parts 13-19 (mirrored with sprite_flip_x), part 20 from head +16/+14 when the head has a third
//   mesh, and parts 21 / 22 (the feet extras; 22 mirrored) from costume +72/+70; the last argument of those two
//   calls is 1 with a third head mesh, else 2.
void model_load_textures(s16 slot, s16 which) {
    s16 roster = mem_s16(A_MODEL_ROSTER + 2u * (u32)(s32)slot);
    u32 group4 = (u32)(((s32)roster >> 8) & 0x1F) * 4;
    u32 index4 = (u32)((roster - 1) & 0x1F) * 4;
    s16 costume = mem_s16(A_MODEL_COSTUME + 2u * (u32)(s32)slot);
    u32 costumes = mem_u32(mem_u32(A_COSTUME_TABLES + group4) + index4);
    u32 crec = mem_u32(costumes + 4u * (u32)(s32)costume);  // s5: the costume record
    u32 heads = mem_u32(mem_u32(A_HEAD_TABLES + group4) + index4);
    u32 head = mem_u32(heads + 4u * (u32)((mem_s16(crec + 0) & 0xF00) >> 8));  // s7: the head variant record
    u32 parts = A_MESH_PARTS + 920u * (u32)(s32)slot;  // s4
    s32 i = 13;
    if (which == 0) {
        u32 bone_part = A_BONE_PART;
        for (i = 1; i != 13; i++, bone_part++) {
            s8 bp = mem_s8(bone_part);
            if (bp < 0)
                continue;
            u32 pair = crec + 4u * (u32)(s32)bp;
            texture_load_bind_s16(parts + 40u * (u32)i, mem_s16(pair + 4), mem_s16(pair + 2), slot, (s16)i);
        }
        texture_load_bind(parts + 160, mem_s16(head + 8), mem_s16(head + 6));    // part 4
        texture_load_bind(parts + 200, mem_s16(head + 12), mem_s16(head + 10));  // part 5
        s16 face_pal = mem_s16(head + 18);
        if (face_pal != 0) {
            // u32[4][2]: face texture, palette
            tex_pal_load(0x80051630u + 8u * (u32)(s32)slot, mem_s16(head + 20), face_pal);
            mem_w8(0x800574E0u + (u32)(s32)slot, 1);  // u8[4]: the slot has a face texture
        } else {
            mem_w8(0x800574E0u + (u32)(s32)slot, 0);
        }
        return;
    }
    u32 bone_part = A_BONE_PART + 12;
    for (; i < 20; i++, bone_part++) {
        s8 bp = mem_s8(bone_part);
        if (bp < 0)
            continue;
        u32 pair = crec + 4u * (u32)(s32)bp;
        u32 part = parts + 40u * (u32)i;
        texture_load_bind_s16(part, mem_s16(pair + 4), mem_s16(pair + 2), slot, (s16)i);
        sprite_flip_x(part);
    }
    s16 extra = 2;
    if (mem_s16(head + 4) != 0) {
        texture_load_bind(parts + 800, mem_s16(head + 16), mem_s16(head + 14));  // part 20
        extra = 1;
    }
    texture_load_bind_s16(parts + 840, mem_s16(crec + 72), mem_s16(crec + 70), slot, extra);  // part 21
    u32 part22 = parts + 880;
    texture_load_bind_s16(part22, mem_s16(crec + 72), mem_s16(crec + 70), slot, extra);
    sprite_flip_x(part22);
}

// N64 0x8000C260: paints a 1-bit mask into a loaded part texture: every texel whose mask bit is clear becomes the
// palette's last index, and that palette entry becomes color. part is a mesh part record (+0x18 texture, +0x1C
// palette); the texture's header has width (u8 +0), height (u8 +1), palette size (u16 +2), texels from +8.
// - A 256-colour (CI8) texture: palette entry 255 = color; mask 64 rows x 32 bits, texel (x, row) at row * 32 + x
//   set to 0xFF.
// - Otherwise (CI4, 16 bytes a row): palette entry 15 = color, and the clear bits' nibbles are set to 0xF, one of
//   three layouts by the texture's size:
//   - width * height > 2048 and width >= 65: 32 mask rows of 64 bits (two words); bit x of word k of mask row r
//     paints texel x / 2 of byte row 4r + k, and mirrored (column 15 - x / 2, the other nibble) byte row
//     4r - k + 3.
//   - width * height > 2048 and width < 65: 64 mask rows of 32 bits; bit x of row r paints texel x of row r and
//     of row 127 - r (same nibble).
//   - width * height <= 2048: 64 mask rows of 32 bits; bit x of row r paints texel x of row r.
//   An even x is the high nibble, an odd x the low one.
void tex_paint_mask(u32 part, u32 mask, u16 color) {
    const u32 tex = mem_u32(part + 24);  // texture: header, then texels
    const u32 texels = tex + 8;
    if (mem_u16(tex + 2) == 256) {
        mem_w16(mem_u32(part + 28) + 510, color);  // palette entry 255
        u32 word = mask;
        for (s32 row = 0; row != 64; row++, word += 4) {
            u32 bit = 0x80000000u;
            for (s32 x = 0; x != 32; x++, bit >>= 1) {
                if ((mem_u32(word) & bit) == 0)
                    mem_w8(texels + (u32)x + (u32)(row << 5), 0xFF);
            }
        }
        return;
    }
    mem_w16(mem_u32(part + 28) + 30, color);  // palette entry 15
    const u32 width = mem_u8(tex + 0);
    const u32 height = mem_u8(tex + 1);
    if ((s32)(width * height) >= 2049) {  // slti on the product
        if ((s32)width >= 65) {
            // Mirrored layout: 32 mask rows of two words each.
            u32 row_mask = mask;
            for (s32 r = 0; r != 32; r++, row_mask += 8) {
                u32 word = row_mask;
                for (s32 k = 0; k != 2; k++, word += 4) {
                    u32 bit = 0x80000000u;
                    for (s32 x = 0; x != 32; x++, bit >>= 1) {
                        if ((mem_u32(word) & bit) != 0)
                            continue;
                        const s32 at = ((r * 4 + k) << 4);           // byte row 4r + k
                        const s32 mirror = ((r * 4 - k) << 4) + 48;  // byte row 4r - k + 3
                        const s32 half = x / 2;
                        const u32 a = texels + (u32)(half + at);
                        const u32 b = texels + (u32)((15 - half) + mirror);
                        if ((x & 1) == 0) {
                            mem_w8(a, (u8)(mem_u8(a) | 0xF0));
                            mem_w8(b, (u8)(mem_u8(b) | 0x0F));
                        } else {
                            mem_w8(a, (u8)(mem_u8(a) | 0x0F));
                            mem_w8(b, (u8)(mem_u8(b) | 0xF0));
                        }
                    }
                }
            }
            return;
        }
        // Vertically mirrored layout: row r and row 127 - r.
        u32 word = mask;
        for (s32 r = 0; r != 64; r++, word += 4) {
            u32 bit = 0x80000000u;
            for (s32 x = 0; x != 32; x++, bit >>= 1) {
                if ((mem_u32(word) & bit) != 0)
                    continue;
                const s32 row_off = r << 4;
                const s32 half = x / 2;
                const u32 a = texels + (u32)(half + row_off);
                const u32 b = texels + (u32)(half - row_off) + 2032;  // row 127 - r
                const u8 nib = (x & 1) == 0 ? 0xF0 : 0x0F;
                mem_w8(a, (u8)(mem_u8(a) | nib));
                mem_w8(b, (u8)(mem_u8(b) | nib));
            }
        }
        return;
    }
    // Plain layout (the asm unrolls this loop by two texels).
    u32 word = mask;
    for (s32 r = 0; r != 64; r++, word += 4) {
        u32 bit = 0x80000000u;
        for (s32 x = 0; x != 32; x++, bit >>= 1) {
            if ((mem_u32(word) & bit) != 0)
                continue;
            const u32 a = texels + (u32)(x / 2 + (r << 4));
            mem_w8(a, (u8)(mem_u8(a) | ((x & 1) == 0 ? 0xF0 : 0x0F)));
        }
    }
}

// N64 0x8000C6A0: bleeding: paints the blood masks into slot's head (part 5), neck (part 4) and chest (part 3)
// textures with red (RGBA16 0xF801). The chest mask is 0x8002DD30 when bit 0x80 of the slot's byte at 0x800574E4
// is set, else 0x8002DC30. Nothing when the option byte 0x80061FEF is set.
void blood_apply(s16 slot) {
    if (mem_u8(0x80061FEF) != 0)  // blood option off
        return;
    const u32 parts = A_MESH_PARTS + 920u * (u32)(s32)slot;  // 23 parts of 0x28 bytes
    tex_paint_mask(parts + 200, 0x8002DA30, 0xF801);  // part 5 (head)
    tex_paint_mask(parts + 160, 0x8002DB30, 0xF801);  // part 4
    if ((mem_u8(0x800574E4u + (u32)(s32)slot) & 0x80) != 0)  // per-slot model flags byte
        tex_paint_mask(parts + 120, 0x8002DD30, 0xF801);  // part 3, alternative mask
    else
        tex_paint_mask(parts + 120, 0x8002DC30, 0xF801);  // part 3
}

// N64 0x8000C770: frees model slot `slot`'s loaded parts: node_buffers_free on each of its 23 render nodes
// (g_model_nodes, 0xDC each) with its mesh part record (g_mesh_parts, 0x28 each); then, when the slot's byte
// 0x800574E0[slot] is 1, ptr_pair_free on its pointer pair at 0x80051630 + 8 * slot.
void model_nodes_free(s16 slot) {
    s32 s = slot;
    u32 node = A_MODEL_NODES + 5060u * (u32)s;
    u32 part = A_MESH_PARTS + 920u * (u32)s;
    for (s32 k = 0; k < 23; k++) {
        node_buffers_free(node, part);
        node += 220;
        part += 40;
    }
    if (mem_s8(0x800574E0u + (u32)s) == 1)        // s8[4] per slot (wrestler_model_load zeroes it)
        ptr_pair_free(0x80051630u + 8u * (u32)s);  // per-slot pointer pair
}

// N64 0x8000CB24: places slot's limb shadows on its render record (0x800524B0 + 5060 * slot) with the two heights,
// then updates the record's node tree.
void wrestler_model_update(s16 slot, f32 a, f32 b) {
    const u32 rec = 0x800524B0u + 5060u * (u32)(s32)slot;  // per-slot render record (node tree)
    limb_shadows_place(rec, slot, a, b);
    node_tree_update(rec);
}

// N64 0x8009BB00: sets the draw-mode byte of `slot`'s render nodes 1-19 (`nodes`, 0xDC each) from its joints 1-19
// (world position at +0x54, x negated) by node_draw_mode_pick, then copies node 5's, 8's and 15's to the extra nodes
// 20, 21 and 22.
void wrestler_node_modes_pick(u32 nodes, s32 slot) {
    u32 joints = A_MODEL_JOINTS + 2852 * (u32)slot;  // slot not checked
    for (u32 i = 1; i < 20; i++) {
        u32 joint = joints + 124 * i;
        node_draw_mode_pick(nodes + 220 * i, -mem_f32(joint + 84), mem_f32(joint + 88), mem_f32(joint + 92));
    }
    mem_w8(nodes + 4424, mem_u8(nodes + 1124));  // node 20 +0x18 = node 5 +0x18
    mem_w8(nodes + 4644, mem_u8(nodes + 1784));  // node 21 = node 8
    mem_w8(nodes + 4864, mem_u8(nodes + 3324));  // node 22 = node 15
}

// N64 0x8009BBC8: sets the byte +0x18 of render node `node` from the joint position (x, y, z) it is drawn at.
// - 4 inside the 224 square, or at y >= 90 inside the 230 square.
// - Otherwise a value from the u32 table 0x80058810 by the diagonal quadrant of (x, z) (bit 1: x + z < 0,
//   bit 0: x - z < 0).
// - At y >= 90 inside the 280 square (point_in_ring_area) that table value only picks 1 (zero) or 5 (nonzero).
void node_draw_mode_pick(u32 node, f32 x, f32 y, f32 z) {
    f32 abs_x = fabs_s(x);
    if (abs_x < 224.0f && fabs_s(z) < 224.0f) {
        mem_w8(node + 24, 4);
        return;
    }
    if (90.0 <= (f64)y && abs_x < 230.0f && fabs_s(z) < 230.0f) {  // 90.0: f64 0x800E6C30
        mem_w8(node + 24, 4);
        return;
    }
    if (90.0 <= (f64)y && point_in_ring_area(x, z) != 0) {
        s32 quadrant = ((f64)(x + z) < 0.0 ? 1 : 0) << 1 | ((f64)(x - z) < 0.0 ? 1 : 0);
        if (ring_side_draw_mode(quadrant) == 0)
            mem_w8(node + 24, 1);
        else
            mem_w8(node + 24, 5);
        return;
    }
    s32 quadrant = ((f64)(x + z) < 0.0 ? 1 : 0) << 1 | ((f64)(x - z) < 0.0 ? 1 : 0);
    mem_w8(node + 24, (u8)ring_side_draw_mode(quadrant));
}

// N64 0x8000B950: the number of costumes of roster entry `roster` (group << 8 | index + 1): the length of its
// 0-terminated list in g_costume_tables.
// Revenge: func_8000B41C (0x8000B41C). Medium confidence.
s16 costume_count(s32 roster) {
    const u32 group = (u32)(roster >> 8) & 0x1F;
    const u32 index = (u32)(roster - 1) & 0x1F;
    u32 p = mem_u32(mem_u32(A_COSTUME_TABLES + 4 * group) + 4 * index);
    s32 count = 0;
    if (mem_u32(p) != 0) {
        do {
            count++;
            p += 4;
        } while (mem_u32(p) != 0);
    }
    return (s16)count;
}

// N64 0x8000B9D0: returns 0 whatever it is given (an emptied-out function).
s32 costume_variant_count(s32 arg) {
    (void)arg;
    return 0;
}

// N64 0x8000BB24: does nothing: wrestler_model_load and model_reload pass it the slot and their three byte arguments,
// and it
// only spills them to the caller's argument area.
void model_load_nop(s16 slot, s8 a1, s8 a2, s8 a3) {
    (void)slot;
    (void)a1;
    (void)a2;
    (void)a3;
}

// N64 0x8000CD08: reloads model slot `slot` with roster entry `roster`, costume `costume` and variant `a3` into
// the nodes it already has: the same record keeping as wrestler_model_load, then frees and rebuilds the parts. The
// textures are not loaded here (model_reload_textures does that, one half per call).
// - Clamps the costume to costume_count's count and the variant to costume_variant_count's (always 0) and records the
//   three
//   (g_model_roster, g_model_costume, 0x800574D8).
// - model_load_nop (empty) with the three byte arguments.
// - Frees and clears the slot's 23 non-null heap words at 0x800574E8 + 92 * slot.
// - model_nodes_free (frees the parts), model_build_nodes, model_part_bounds, model_scale_apply.
// Revenge: wrestler_model_reload (0x8000CFD4).
void model_reload(s16 slot, s16 roster, s16 costume, s16 a3, s8 a4, s8 a5, s8 a6) {
    if (!(costume < costume_count(roster)))
        costume = 0;
    if (!(a3 < costume_variant_count(roster)))
        a3 = 0;
    s32 s = slot;
    mem_w16(A_MODEL_ROSTER + 2u * (u32)s, (u16)roster);
    mem_w16(A_MODEL_COSTUME + 2u * (u32)s, (u16)costume);
    mem_w16(0x800574D8u + 2u * (u32)s, (u16)a3);  // s16[4] variant per slot
    model_load_nop(slot, a4, a5, a6);
    u32 word = 0x800574E8u + 92u * (u32)s;  // u32[4][23] heap blocks per slot
    for (s32 k = 0; k < 23; k++) {
        u32 p = mem_u32(word);
        if (p != 0) {
            heap_free(p);
            mem_w32(word, 0);
        }
        word += 4;
    }
    model_nodes_free(slot);
    model_build_nodes(slot);
    model_part_bounds(slot);
    model_scale_apply(slot);
}

// N64 0x8000CE84: loads one half of model slot `slot`'s textures: model_load_textures(slot, half).
// Revenge: func_8000D210 (0x8000D210).
void model_reload_textures(s16 slot, s16 half) {
    model_load_textures(slot, half);
}
}  // namespace wt
