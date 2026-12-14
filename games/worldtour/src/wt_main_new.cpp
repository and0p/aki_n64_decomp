// wt_main_new.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_new.cpp; checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x80002004: 4x4 f32 matrix product out = a x b (row i of out = row i of a times b). Each element is summed
// from 0.0f in the order a[i][0]*b[0][j] + a[i][1]*b[1][j] + a[i][2]*b[2][j] + a[i][3]*b[3][j] and stored straight
// into out, so (as in the original) it is not safe when out is a or b.
void mtx_mul(const f32 *a, const f32 *b, f32 *out) {
    for (s32 i = 0; i < 4; i++) {
        const f32 *row = a + 4 * i;
        f32 *dst = out + 4 * i;
        for (s32 j = 0; j < 4; j++) {
            f32 sum = 0.0f;
            sum = sum + row[0] * b[j];
            sum = sum + row[1] * b[4 + j];
            sum = sum + row[2] * b[8 + j];
            sum = sum + row[3] * b[12 + j];
            dst[j] = sum;
        }
    }
}

// N64 0x80008BD0: rotation matrix from three Euler angles in degrees (ax, ay, az) into the host matrix m, the
// joint angle convention of the animations. Translation row 0, m[15] 1.
void mtx_rotate_joint(f32 *m, f32 ax, f32 ay, f32 az) {
    const f32 deg_to_rad = 0.01745329238474369f;  // f32 at 0x8002D390
    f32 rx = ax * deg_to_rad;  // sp+76
    f32 ry = ay * deg_to_rad;  // sp+80
    f32 rz = az * deg_to_rad;  // sp+84
    f32 sin_x = sinf_n64(rx);
    f32 cos_x = cosf_n64(rx);
    f32 sin_y = sinf_n64(ry);
    f32 cos_y = cosf_n64(ry);
    f32 sin_z = sinf_n64(rz);
    f32 cos_z = cosf_n64(rz);
    m[0] = cos_z * cos_y;
    m[3] = 0.0f;
    f32 cz_sy = cos_z * sin_y;
    m[1] = sin_z * cos_x + cz_sy * sin_x;
    m[2] = sin_z * sin_x - cz_sy * cos_x;
    m[4] = (-sin_z) * cos_y;
    m[7] = 0.0f;
    f32 sz_sy = sin_z * sin_y;
    m[5] = cos_z * cos_x - sz_sy * sin_x;
    m[6] = cos_z * sin_x + sz_sy * cos_x;
    m[11] = 0.0f;
    m[8] = sin_y;
    m[12] = 0.0f;
    m[9] = (-cos_y) * sin_x;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[10] = cos_y * cos_x;
    m[15] = 1.0f;
}

// N64 0x800095C0: reads the header word (first 4 bytes) of each of the 2598 animation files (file ids 2901-5498)
// into the g_anim_headers array (A_ANIM_HEADERS, allocated by models_init), through a 4-byte heap buffer.
void anim_headers_load() {
    u32 buf = heap_alloc(4);
    for (s32 i = 0; i < 2598; i++) {
        u32 info[4];  // sp+64: the FileInfo (+0 ROM address)
        file_lookup(info, (u16)(i + 2901));
        rom_dma(info[0], buf, 4);
        // Unaligned word copy (lwl / lwr, swl / swr); the array pointer is reloaded each time.
        mem_w32(mem_u32(A_ANIM_HEADERS) + 4u * (u32)i, mem_u32(buf));
    }
    heap_free(buf);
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
            tex_pal_load(0x80051630u + 8u * (u32)(s32)slot, mem_s16(head + 20), face_pal);  // u32[4][2]: face texture, palette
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

// N64 0x8000CB24: places slot's limb shadows on its render record (0x800524B0 + 5060 * slot) with the two heights,
// then updates the record's node tree.
void wrestler_model_update(s16 slot, f32 a, f32 b) {
    const u32 rec = 0x800524B0u + 5060u * (u32)(s32)slot;  // per-slot render record (node tree)
    limb_shadows_place(rec, slot, a, b);
    node_tree_update(rec);
}

// N64 0x8000DB2C: plays a sound on the crowd's own three rotating voices (index word 0x80057488, 12-byte voice
// records from 0x8005748C). Ids 0-190 play as themselves, 1025-1044 through the s16 table at 0x8002D204 (indexed by
// the raw id); anything else, or a negative result, plays nothing.
// - voice_sound_release frees the current voice's sound, voice_sound_alloc allocates sound n on it, sound_voice_setup sets it up
//   with the byte at 0x8002D7B0 + n and volume 100.
// - Voice byte +8: 0 for sounds 187-188, 127 for 189 and up, unchanged below 187.
// - voice_play starts it; the index moves on ((index + 1) % 3) and voice_stop stops the voice it now points at.
void crowd_sfx_play(s16 id) {
    s32 n = -1;
    if (id < 191)
        n = id;
    else if (id >= 1025 && id < 1045)
        n = mem_s16(0x8002D204u + 2u * (u32)(s32)id);  // sound remap table
    if (n < 0)
        return;
    const u32 voices = 0x80057488;  // word: current voice; then 3 voice records of 12 bytes from +4
    voice_sound_release(voices + 12 * mem_u32(voices) + 4);
    voice_sound_alloc(voices + 12 * mem_u32(voices) + 4, n);
    const u32 param = 0x8002D7B0u + (u32)n;  // per-sound byte
    sound_voice_setup(voices + 12 * mem_u32(voices) + 4, (s16)n, mem_u8(param), 100);
    // The asm compares the table address (unsigned) with 0x8002D86B / 0x8002D86D, i.e. n with 187 / 189.
    if (param >= 0x8002D86Bu) {
        if (param < 0x8002D86Du)
            mem_w8(voices + 12 * mem_u32(voices) + 12, 0);    // voice record +8
        else
            mem_w8(voices + 12 * mem_u32(voices) + 12, 127);  // voice record +8
    }
    voice_play(voices + 12 * mem_u32(voices) + 4);
    const s32 next = (s32)mem_u32(voices) + 1;
    mem_w32(voices, (u32)next);  // stored, then overwritten with the remainder
    mem_w32(voices, (u32)(next % 3));
    voice_stop(voices + 12 * (u32)(next % 3) + 4);
}

// N64 0x8000DE1C: plays a sound for slot on its three rotating voices (index word 0x800573C0 + 40 * slot, 12-byte
// voice records from +4). code < 256 is a sound id (setup byte 0x8002D7B0 + id, volume 100); code >= 256 is
// animation sound event e = code - 256:
// - Rumble: if the event's category (u8 0x8002D9B7 + e) is non-zero and the slot is player-controlled (u8
//   0x80057668 + slot), rumble_pattern_set starts rumble pattern (s8 0x8002D9B0 / 0x8002D9A0 / 0x8002D9A8 + category)
//   on the slot's pad (A_SLOT_PAD[slot] - 1).
// - When the model's root height (joint 0 +0x10, f32, compared as f64) is under 90: event 6 is dropped, events
//   24-27 become 8 and 28-29 become 9.
// - Events 45-63 are crowd reactions: dropped when the s16 0x80032B60 is 0; otherwise played with crowd_sfx_play
//   (s16 table 0x8002D86E + 2 e) unless the same event is still running (timer 0x80032B68 >= 60 and last event
//   0x80032B6C == e); a new one stores e, sets 0x80032B64 = 1 and the timer to 100. They never play on the voice.
// - Any other event e > 0: sound = s16 0x8002D86E + 2 e, setup byte 0x8002D907 + e, volume byte 0x8002D953 + e.
// - Then, for a sound >= 0: as crowd_sfx_play's voice sequence (free, allocate, set up, start, rotate, stop the
//   next), without the voice byte +8 step.
void sfx_play_slot(s16 slot, s16 code) {
    s16 sound = -1;  // sp42
    u8 setup = 0;    // sp40 (left unset on the N64 when no sound is chosen; not read then)
    u8 volume = 0;   // sp41 (same)
    s16 e = code;
    if (code >= 256) {
        e = (s16)(code - 256);
        const u32 cat_at = 0x8002D9B8u + (u32)(s32)e;  // kept: the floor substitution compares it
        const u8 category = mem_u8(cat_at - 1);         // 0x8002D9B7 + e
        if (category != 0 && mem_u8(0x80057668u + (u32)(s32)slot) != 0) {  // u8[4]: 1 = player-controlled
            const s8 pad = (s8)(mem_s32(A_SLOT_PAD + 4u * (u32)(s32)slot) - 1);
            rumble_pattern_set(pad, mem_s8(0x8002D9B0u + category), mem_s8(0x8002D9A0u + category),
                           mem_s8(0x8002D9A8u + category));
        }
        const f32 root_y = mem_f32(A_MODEL_JOINTS + 0x10 + 2852u * (u32)(s32)slot);  // joint 0 position y
        if ((f64)root_y < 90.0) {
            if (e == 6)
                e = -1;
            else if (e >= 24 && e < 30)
                e = cat_at < 0x8002D9D4u ? 8 : 9;  // e < 28 -> 8, else 9
        }
        if (e >= 45 && e < 64) {
            if (mem_s16(0x80032B60) != 0) {  // crowd reactions on
                if (mem_s16(0x80032B68) < 60 || e != mem_s16(0x80032B6C)) {
                    mem_w16(0x80032B6C, (u16)e);    // last crowd event
                    mem_w16(0x80032B64, 1);
                    mem_w16(0x80032B68, 100);       // crowd event timer
                    crowd_sfx_play(mem_s16(0x8002D86Eu + 2u * (u32)(s32)e));
                }
            }
            e = -1;
        }
        if (e > 0) {
            sound = mem_s16(0x8002D86Eu + 2u * (u32)(s32)e);
            volume = mem_u8(0x8002D953u + (u32)(s32)e);
            setup = mem_u8(0x8002D907u + (u32)(s32)e);
        }
    } else {
        sound = e;
        if (e >= 0) {
            setup = mem_u8(0x8002D7B0u + (u32)(s32)e);
            volume = 100;
        }
    }
    if (sound < 0)
        return;
    const u32 voices = 0x800573C0u + 40u * (u32)(s32)slot;  // word: current voice; 3 voice records from +4
    voice_sound_release(voices + 12 * mem_u32(voices) + 4);
    voice_sound_alloc(voices + 12 * mem_u32(voices) + 4, sound);
    sound_voice_setup(voices + 12 * mem_u32(voices) + 4, sound, setup, volume);
    voice_play(voices + 12 * mem_u32(voices) + 4);
    const s32 next = (s32)mem_u32(voices) + 1;
    mem_w32(voices, (u32)next);  // stored, then overwritten with the remainder
    mem_w32(voices, (u32)(next % 3));
    voice_stop(voices + 12 * (u32)(next % 3) + 4);
}

// N64 0x8000E1B8: the sound id of slot's wrestler's own call k (0 or 1): the roster entry loaded in the slot
// (A_MODEL_ROSTER, group << 8 | index + 1) picks the group's table (u32 pointers at 0x8002E670) and the entry
// ((roster - 1) & 0xF) of two s16 in it.
s16 wrestler_voice_sound(s16 slot, s16 k) {
    const s16 roster = mem_s16(A_MODEL_ROSTER + 2u * (u32)(s32)slot);
    const u32 table = mem_u32(0x8002E670u + 4u * (u32)((roster >> 8) & 0x1F));
    return mem_s16(table + 4u * (u32)((roster - 1) & 0xF) + 2u * (u32)(s32)k);
}

// N64 0x8000E5A4: starts a rumble pattern on a controller: record pad (4 bytes at 0x80057658 + 4 * pad, which
// rumble_patterns_update runs) = pulse count (& 0x7F), on time, off time, timer 0. The name is a misreading: it
// is not a voice sample.
void rumble_pattern_set(s8 pad, s8 count, s8 on_time, s8 off_time) {
    // The original does not check pad; a CPU slot would give -1 (sfx_play_slot only calls it for player slots).
    const u32 rec = 0x80057658u + 4u * (u32)(s32)pad;  // rumble pattern records, one per pad
    mem_w8(rec + 0, (u8)(count & 0x7F));
    mem_w8(rec + 1, (u8)on_time);
    mem_w8(rec + 2, (u8)off_time);
    mem_w8(rec + 3, 0);
}

}  // namespace wt
