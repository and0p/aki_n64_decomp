// wm_main_model_nodes.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_model_nodes.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x80015250: sets up a slot's 20 limb-shadow nodes (`nodes`, 220 bytes each) and their part records (`parts`,
// 52 bytes each): a root plus one flat quad per limb, placed each frame by limb_shadows_place.
//  - node 0: node_sprite_init (kind 4 at the origin); its first child is node 0x80041538[0];
//  - nodes 1-19: node_sprite_init, then node_setup_part (mesh file 1999, next sibling node i + 0x80041538[i]) for
//    every node; a node whose kind 0x80041524[i] is 0 is hidden (+24 = 0x80); the others get texture 2000 /
//    palette 2001 (texture_load_bind_shared), the primitive display list (material_dl_build_prim) and 100.0 into the display
//    record's +36;
//  - node 19's next sibling cleared (+4188).
// No Mercy: limb_shadows_init (0x80015388). node_setup_part runs for every limb (No Mercy: only the kinds != 0);
// mesh 1999 / texture 2000 / palette 2001 (No Mercy 4332 / 4333 / 4340); material_dl_build_prim takes no alpha;
// the display record's +36 is 100.0 (No Mercy 50.0).
void limb_shadows_init(u32 nodes, u32 parts) {
    node_sprite_init(nodes, parts, 4, 0.0f, 0.0f, 0.0f);
    mem_w32(nodes + 4, nodes + 220u * mem_u8(0x80041538));  // first child: node next[0] (No Mercy A_SHADOW_NEXT)
    u32 node = nodes + 220;
    u32 part = parts + 52;
    for (u32 i = 1; i < 20; i++, node += 220, part += 52) {
        node_sprite_init(node, part, 4, 0.0f, 0.0f, 0.0f);
        node_setup_part(node, part, 0, 1999, 0, 0, node + 220u * mem_u8(0x80041538 + i));
        if (mem_u8(0x80041524 + i) == 0) {  // shadow kind
            mem_w8(node + 24, 128);
            continue;
        }
        texture_load_bind_shared(part, 2000, 2001);
        material_dl_build_prim(part);
        mem_wf32(mem_u32(node + 20) + 36, 100.0f);
    }
    mem_w32(nodes + 4188, 0);  // node 19's next sibling
}

// N64 0x800153A4: frees the 20 limb-shadow nodes (0-19): each part's shared texture (texture_release_shared), then the node
// and its part (node_buffers_free).
// No Mercy: limb_shadows_free (0x800154E0). No difference found.
void limb_shadows_free(u32 nodes, u32 parts) {
    for (u32 i = 0; i < 20; i++, nodes += 220, parts += 52) {
        texture_release_shared(parts);  // No Mercy texture_release_shared
        node_buffers_free(nodes, parts);
    }
}

// N64 0x80015404: places a slot's limb shadows for this frame. For node i = 1-19 and joint record i of the slot's
// model block (A_MODELS + 2480 x slot + 124 x i, the same layout as No Mercy's: +0x54 / +0x58 / +0x5C pt_a_world,
// +0x6C / +0x74 pt_b_world x / z):
//  - kind 0x80041524[i] 0: the node is left alone (limb_shadows_init hid it);
//  - the limb's far end (x, z), by kind: 2 joint i's pt_b_world; 4 joint 3's pt_b_world; 1 / 3 a point of joint i
//    (1: (+0x30, +0x4C, +0x50), 3: (+0x48, +0x4C, +0x38)) through model node i's world matrix (+92), x negated;
//    any other kind reuses the last values;
//  - from pt_a_world (x, z): the angle atan2f_n64(dz, dx) in degrees and the length sqrt(dx^2 + dz^2) x
//    0x80041560[i], truncated, its low byte at least 0x8004154C[i] (the width);
//  - the height: y_b, or y_a when pt_a_world is inside |x| < 280 and |z| < 280 and pt_a_world.y >= y_a - 20;
//  - the node copies model node i's +24 byte; its matrix (+28) = scale (length / 64, 1, width / 64) x rotate-y
//    (angle), translated to (-pt_a_world.x, height, pt_a_world.z).
// No Mercy: limb_shadows_place (0x80015540). Kind 0 does not hide the node and there is no shadows-built check
// (0x80076260); the height test is a plain |x|, |z| < 280 box (absf_b) instead of the model context /
// point_in_ring_area / arena floor choice.
void limb_shadows_place(u32 nodes, s16 slot, f32 y_a, f32 y_b) {
    u32 sh = nodes + 220;                                      // s4: shadow node i
    u32 mn = A_MODEL_NODES + 5500u * (u32)(s32)slot + 220;     // s3: model node i
    u32 base = A_MODELS + 2480u * (u32)(s32)slot;              // s5: the slot's model block
    // sp152 / sp156: the far end (x, z), overwritten with dx / dz. A kind outside 1-4 skips to the dx / dz step
    // and reuses those leftovers (uninitialised on the first pass, modelled as 0). The table holds only 0, 2, 3, 4.
    f32 px = 0.0f, pz = 0.0f;
    for (u32 i = 1; i < 20; i++, sh += 220, mn += 220) {
        u8 kind = mem_u8(0x80041524 + i);  // shadow kind (No Mercy A_SHADOW_KIND)
        if (kind == 0)
            continue;
        u32 jr = base + 124u * i;  // joint record i (s1 = A_MODEL_JOINTS_1BASED - 0x54 + ...)
        if (kind == 2) {
            px = mem_f32(jr + 0x6C);
            pz = mem_f32(jr + 0x74);
        } else if (kind == 4) {
            px = mem_f32(base + 124u * 3 + 0x6C);  // joint 3's pt_b_world
            pz = mem_f32(base + 124u * 3 + 0x74);
        } else if (kind == 1 || kind == 3) {
            f32 x, y, z;
            if (kind == 3) {
                x = mem_f32(jr + 0x48);
                y = mem_f32(jr + 0x4C);
                z = mem_f32(jr + 0x38);
            } else {
                x = mem_f32(jr + 0x30);
                y = mem_f32(jr + 0x4C);
                z = mem_f32(jr + 0x50);
            }
            mtx_mul_point_xz(mn + 92, x, y, z, &px, &pz);
            px = -px;
        }
        f32 dz = pz - mem_f32(jr + 0x5C);
        f32 dx = px - mem_f32(jr + 0x54);
        pz = dz;  // swc1 f12, 156(sp)
        px = dx;  // swc1 f14, 152(sp)
        f32 ang = atan2f_n64(dz, dx);  // atan2
        f32 sx2 = dx * dx;
        f32 sz2 = dz * dz;
        f32 deg = (f32)((f64)ang * 57.29577951308232);  // 0x8004AD58
        f32 len = sqrtf_n64(sx2 + sz2) * mem_f32(0x80041560 + 4u * i);  // length factor (No Mercy A_SHADOW_LEN)
        // f32 -> u32 (trunc.w.s, with the 2^31 split)
        u32 lenw;
        if (2147483648.0f <= len)
            lenw = (u32)(s32)(len - 2147483648.0f) | 0x80000000u;
        else
            lenw = (u32)(s32)len;
        u8 width = mem_u8(0x8004154C + i);  // width / minimum length (No Mercy A_SHADOW_WIDTH)
        if ((lenw & 0xFF) < width)
            lenw = width;

        f32 y = y_b;
        s32 inside = 0;
        f32 ax = mem_f32(jr + 0x54);
        f32 az = mem_f32(jr + 0x5C);
        if ((f64)absf_b(ax) < 280.0) {  // 0x8004AD60
            if ((f64)absf_b(az) < 280.0)
                inside = 1;
        }
        if (inside != 0) {
            if (y_a - 20.0f <= mem_f32(jr + 0x58))
                y = y_a;
        }

        u8 flags = mem_u8(mn + 24);
        f32 sx = (f32)((f64)(f32)(s32)(lenw & 0xFF) * 0.015625);  // 0x8004AD50
        mem_w8(sh + 24, flags);
        f32 sz = (f32)((f64)(f32)(s32)mem_u8(0x8004154C + i) * 0.015625);
        f32 sc[16], rot[16], m[16];
        mtx_scale(sc, sx, 1.0f, sz);
        mtx_rotate_y(rot, deg);
        // The original multiplies straight into the node's +28 and sets the translation there; here through a
        // host temporary copied into RDRAM afterwards.
        mtx_mul(sc, rot, m);
        mtx_set_translation(m, -mem_f32(jr + 0x54), y, mem_f32(jr + 0x5C));
        for (u32 k = 0; k < 16; k++)
            mem_wf32(sh + 28 + 4 * k, m[k]);
    }
}

// N64 0x800159EC: one step of model loading for the first slot whose step (0x80073A68 + slot, s8) is >= 0, then
// returns (one slot a call). It syncs with the graphics thread (gfx_sync_none), then by step:
//  0: copies the slot's model name (0x80073A60, s16) to 0x80073800;
//  1: builds the 63-byte appearance on the stack (appearance_unpack of profile_appearance(name, costume), costume the
//     s16 at 0x8006E288), clears its byte 51, and calls wrestler_model_build(slot, appearance, (s16)profile_byte1(name));
//  2 / 3: model_load_parts(0x8009DF90 + 600 x slot, slot, 0) / (..., 1);
//  then the step advances; any other step becomes -1 (loaded).
// No Mercy: wrestler_models_load_tick (0x80015B68). Returns after the first active slot (No Mercy runs all four);
// step 0 copies only the name (no bank byte); step 1 always goes through the profile (no name > 0 / fixed
// appearance split), clears byte 51 (No Mercy byte 9) and does not zero 0x800A8970; steps 2 / 3 pass the slot's
// 600-byte model record.
void wrestler_models_load_tick() {
    for (s32 slot = 0; slot < 4; slot++) {
        u32 step = 0x80073A68 + (u32)slot;      // load step (No Mercy A_MODEL_LOAD_STEP)
        u32 name = 0x80073A60 + 2u * (u32)slot;  // model name (No Mercy A_MODEL_NAME)
        if (mem_s8(step) < 0)
            continue;
        gfx_sync_none();
        switch (mem_s8(step)) {
        case 0:
            mem_w16(0x80073800 + 2u * (u32)slot, mem_u16(name));  // No Mercy A_ROSTER_NAME_ID
            break;
        case 1: {
            u8 app[64];  // sp+16: the 63-byte appearance
            u32 packed = profile_appearance(mem_s16(name), mem_s16(0x8006E288 + 2u * (u32)slot));  // costume
            appearance_unpack(packed, app);
            app[51] = 0;  // sb zero, 67(sp)
            s32 b = profile_byte1(mem_s16(name));
            wrestler_model_build((s16)slot, app, (s16)b);
            break;
        }
        case 2:
            model_load_parts(0x8009DF90 + 600u * (u32)slot, (s16)slot, 0);
            break;
        case 3:
            model_load_parts(0x8009DF90 + 600u * (u32)slot, (s16)slot, 1);
            break;
        default:
            mem_w8(step, 0xFF);  // -1: loaded
            return;
        }
        mem_w8(step, (u8)(mem_u8(step) + 1));
        return;
    }
}

// N64 0x800166B4: builds a slot's render nodes (A_MODEL_NODES + 5500 x slot, 220 bytes each) from its model record
// `rec` (mesh s16 at +8 x part), with the part records at 0x8009B0D0 + 1300 x slot (52 bytes each) and the pool
// 0x8006E290 + 16 x slot:
//  - node 0's first child is node 1; parts 1-19 with a mesh: parent node 0, next sibling node i + 1 (node 19 none);
//  - part 20 (the face, mesh +160) under node 5, copying its flags, as node 5's first child; without one node 20 is
//    cleared (flags 0x80, parent 0, its display record's +48 / +44 / +46 / +52 zeroed) and node 5's child zeroed;
//  - three extra parts k = 0-2 (code s16 at +586 + 2k, mesh +176 + 8k) on nodes 22-24: parent field 0 of the code
//    (part_code_field; 2 counts as 1, 0 is none). With a parent: set up, inserted as the parent's first child, seamed
//    to the nodes of fields 2 and 1, display record +36 = (f32)part_code_depth(code), and when part_code_field_copy(k, +592)
//    names a node, that node's record centre (+12 / +16 / +20) is copied. Without: cleared like node 20;
//  - the seams: 2 (1, 3), 4 (3, 5), 7 (6, 1), 14 (13, 1), 11 (9, 12), 16 (17, 19), 1 (7, 14);
//  - display record +16 -= 5 on nodes 12 and 19; node 3's +20 = node 5's +20; by the record's flags (+580): 0x20:
//    +36 of 20 / 4 / 5 = 0 / -4 / 0; else 0x04: 20 / 5 = -3 / 2; else 20 / 5 = 3 / -4; then +36 = -5 on 7 and 14,
//    -7 on 6 and 13, 7 on 8 and 15.
// No Mercy: model_nodes_build (0x80015D8C). 25 nodes a slot (No Mercy 28): no torso halves 22-24 or extra head
// piece 21; the extra parts are on nodes 22-24 by a 4-bit code table (No Mercy 25-27 via part_code_field), always
// seamed, with fields 2 / 1 as the seam's node_b / node_a and the depth and centre from the code; other seam pairs;
// the +36 nudges of 20 / 5 / 4 depend on the record's flags; no hand records copied.
void model_nodes_build(u32 rec, s16 slot) {
    u32 nodes = A_MODEL_NODES + 5500u * (u32)(s32)slot;
    u32 parts = 0x8009B0D0 + 1300u * (u32)(s32)slot;  // the slot's part records
    u32 pool = 0x8006E290 + 16u * (u32)(s32)slot;     // the slot's mesh pool (No Mercy A_NODE_POOL)
    auto N = [nodes](u32 k) { return nodes + 220u * k; };
    auto P = [parts](u32 k) { return parts + 52u * k; };

    mem_w32(N(0) + 4, N(1));
    for (u32 i = 1; i < 20; i++) {
        s16 mesh = mem_s16(rec + 8u * i);
        if (mesh != 0)
            node_setup_part(N(i), P(i), pool, mesh, N(0), 0, N(i + 1));
    }
    mem_w32(N(19) + 8, 0);  // +4188
    if (mem_s16(rec + 160) != 0) {
        mem_w8(N(20) + 24, mem_u8(N(5) + 24));
        node_setup_part(N(20), P(20), pool, mem_s16(rec + 160), N(5), 0, 0);
        mem_w32(N(5) + 4, N(20));
    } else {
        u32 r = mem_u32(N(20) + 20);
        mem_w8(N(20) + 24, 128);
        mem_w32(N(20) + 0, 0);
        if (r != 0) {
            mem_w32(r + 48, 0);
            mem_w16(mem_u32(N(20) + 20) + 44, 0);
            mem_w16(mem_u32(N(20) + 20) + 46, 0);
            mem_w32(mem_u32(N(20) + 20) + 52, 0);
        }
        mem_w32(N(5) + 4, 0);
    }

    for (u32 k = 0; k < 3; k++) {
        u32 code_at = rec + 586 + 2 * k;
        // The parent: field 0 of the code; 2 counts as 1, 0 is none.
        s32 v = part_code_field(0, mem_s16(code_at));  // (k & 0xFF) < 3 is always true here
        if ((s16)v == 2)
            v = 1;
        u32 parent = ((s16)v == 0) ? 0 : N((u32)(s32)(s16)v);
        u32 node = N(22 + k);
        u32 part = P(22 + k);
        if (parent != 0) {
            node_setup_part(node, part, pool, mem_s16(rec + 176 + 8 * k), parent, 0, 0);
            mem_w32(node + 8, mem_u32(parent + 4));
            mem_w32(parent + 4, node);
            s32 b = part_code_field(2, mem_s16(code_at));
            if ((s16)b == 2)
                b = 1;
            u32 nb = ((s16)b == 0) ? 0 : N((u32)(s32)(s16)b);
            s32 a = part_code_field(1, mem_s16(code_at));
            if ((s16)a == 2)
                a = 1;
            u32 na = ((s16)a == 0) ? 0 : N((u32)(s32)(s16)a);
            mesh_split_seam(node, part, nb, na);
            s32 depth = part_code_depth(mem_s16(code_at));
            mem_wf32(mem_u32(node + 20) + 36, (f32)(s32)(s16)depth);
            s32 src = (s16)part_code_field_copy((s32)k, mem_s16(rec + 592));
            if (src != 0) {
                // the source node's display-record centre, word by word
                mem_w32(mem_u32(node + 20) + 12, mem_u32(mem_u32(N((u32)src) + 20) + 12));
                mem_w32(mem_u32(node + 20) + 16, mem_u32(mem_u32(N((u32)src) + 20) + 16));
                mem_w32(mem_u32(node + 20) + 20, mem_u32(mem_u32(N((u32)src) + 20) + 20));
            }
        } else {
            u32 r = mem_u32(node + 20);
            mem_w8(node + 24, 128);
            mem_w32(node + 0, 0);
            if (r != 0) {
                mem_w32(r + 48, 0);
                mem_w16(mem_u32(node + 20) + 44, 0);
                mem_w16(mem_u32(node + 20) + 46, 0);
                mem_w32(mem_u32(node + 20) + 52, 0);
            }
        }
    }

    mesh_split_seam(N(2), P(2), N(1), N(3));
    mesh_split_seam(N(4), P(4), N(3), N(5));
    mesh_split_seam(N(7), P(7), N(6), N(1));
    mesh_split_seam(N(14), P(14), N(13), N(1));
    mesh_split_seam(N(11), P(11), N(9), N(12));
    mesh_split_seam(N(16), P(16), N(17), N(19));
    mesh_split_seam(N(1), P(1), N(7), N(14));

    u32 r = mem_u32(N(12) + 20);
    mem_wf32(r + 16, mem_f32(r + 16) - 5.0f);
    r = mem_u32(N(19) + 20);
    mem_wf32(r + 16, mem_f32(r + 16) - 5.0f);
    mem_w32(mem_u32(N(3) + 20) + 20, mem_u32(mem_u32(N(5) + 20) + 20));  // lwc1 / swc1 copy
    u32 flags = mem_u32(rec + 580);
    if (flags & 0x20) {
        mem_w32(mem_u32(N(20) + 20) + 36, 0);  // 0.0
        mem_wf32(mem_u32(N(4) + 20) + 36, -4.0f);
        mem_w32(mem_u32(N(5) + 20) + 36, 0);
    } else if (flags & 0x4) {
        mem_wf32(mem_u32(N(20) + 20) + 36, -3.0f);
        mem_wf32(mem_u32(N(5) + 20) + 36, 2.0f);
    } else {
        mem_wf32(mem_u32(N(20) + 20) + 36, 3.0f);
        mem_wf32(mem_u32(N(5) + 20) + 36, -4.0f);
    }
    mem_wf32(mem_u32(N(7) + 20) + 36, -5.0f);
    mem_wf32(mem_u32(N(14) + 20) + 36, -5.0f);
    mem_wf32(mem_u32(N(6) + 20) + 36, -7.0f);
    mem_wf32(mem_u32(N(13) + 20) + 36, -7.0f);
    mem_wf32(mem_u32(N(8) + 20) + 36, 7.0f);
    mem_wf32(mem_u32(N(15) + 20) + 36, 7.0f);
}

// N64 0x80016D0C: loads one half of the slot's textures from its 600-byte model record `rec` into the slot's part
// records (0x8009B0D0 + 1300 x slot, 52 bytes a part).
// - which 0: parts 1-19 whose kind (s8 0x8004150C[i]) is not negative get texture / palette (rec +8i +2 / +4)
//   through part_texture_load_save_palette (entry i); with rec +597 > 0 that palette row (x 32 bytes) is copied to the palette's
//   start. Parts 22-24 get (rec +178 / +180 + 8k) when the texture is not 0 (entry 22 + k). Then model_build_textures and
//   hand_skin_copy.
// - which != 0: part 4 from rec +34 / +36 (entry 4), part 5 from +42 / +44 (texture_load_bind). With a palette at +172
//   the second face pair 0x8006E2D0 + 8 x slot is loaded (+170 / +172), the flag 0x80097496 set and the palette's
//   size kept at 0x8006E2F0; else the flag is cleared. Part 20 from +162 / +164 when +164 is not 0; then
//   appearance_layers_stamp.
// No Mercy: model_load_parts (0x80016464).
void model_load_parts(u32 rec, s32 slot, s32 which) {
    const s32 s = (s16)slot;
    const u32 parts = 0x8009B0D0 + 1300u * (u32)s;  // s5
    if ((u16)which == 0) {
        u32 src = rec + 8;      // s2
        u32 part = parts + 52;  // s0
        for (u32 i = 1; i < 20; i++) {
            if (mem_s8(0x8004150C + i) >= 0) {  // s8[20]: the part's kind
                part_texture_load_save_palette(part, mem_s16(src + 2), mem_s16(src + 4), (s16)s, (s16)i);
                const s32 row = mem_s8(rec + 597);
                if (row > 0) {
                    const u32 pal = mem_u32(part + 36);
                    mem_copy(pal + ((u32)row << 5), pal, 32);
                }
            }
            src += 8;
            part += 52;
        }
        u32 e = rec;  // s0
        for (u32 k = 0; k < 3; k++) {
            const s32 tex = mem_s16(e + 178);
            if (tex != 0)
                part_texture_load_save_palette(parts + 1144 + 52 * k, tex, mem_s16(e + 180), (s16)s, (s16)(22 + k));
            e += 8;
        }
        model_build_textures((s16)s, rec);
        hand_skin_copy((s16)s);
        return;
    }
    part_texture_load_save_palette(parts + 208, mem_s16(rec + 34), mem_s16(rec + 36), s, 4);  // part 4
    texture_load_bind(parts + 260, mem_s16(rec + 42), mem_s16(rec + 44));        // part 5
    const s32 pal = mem_s16(rec + 172);
    if (pal != 0) {
        tex_pair_load(0x8006E2D0 + 8u * (u32)s, mem_s16(rec + 170), (s16)pal);  // the second face pair
        u32 info[4];  // sp+24: file_lookup's record (+8 the size)
        file_lookup(info, mem_u16(rec + 172));
        const u32 size = info[2];
        mem_w8(0x80097496 + (u32)s, 1);                // u8[4]: the slot has a second face pair
        mem_w16(0x8006E2F0 + 2u * (u32)s, (u16)size);  // s16[4]: its palette size
    } else {
        mem_w8(0x80097496 + (u32)s, 0);
    }
    const s32 face_pal = mem_s16(rec + 164);
    if (face_pal != 0)
        texture_load_bind(parts + 1040, mem_s16(rec + 162), face_pal);  // part 20
    appearance_layers_stamp((s16)slot, rec);
}

// N64 0x80013E20: loads a part record's texture `tex` and palette `pal` (texture_load_bind) and, when `pal` is not 0,
// keeps a clean heap copy of the palette file for slot `slot`, entry `index` (u32 0x80073808 + 100 x slot + 4 x
// index; any old copy is freed first) with its size / 2 in the halfword 0x80073998 + 50 x slot + 2 x index. The
// copy is allocated at least 32 bytes.
// No Mercy: texture_load_bind_s16 (0x80013FD4). Medium confidence.
void part_texture_load_save_palette(u32 part, s32 tex, s32 pal, s32 slot, s32 index) {
    const s32 p = (s16)pal;
    texture_load_bind(part, (s16)tex, p);
    if (p == 0)
        return;
    u32 info[4];  // sp+16: file_lookup's record (+8 the size)
    const u16 file = (u16)pal;
    file_lookup(info, file);
    const s32 row = 25 * (s32)(s16)slot;  // s3
    const s32 col = (s16)index;           // s2
    const u32 buf = 0x80073808 + 4u * (u32)row + 4u * (u32)col;  // u32[4][25]: clean palette copies
    if (mem_u32(buf) != 0) {
        heap_free(mem_u32(buf));  // heap free
        mem_w32(buf, 0);
    }
    u32 size = info[2];
    if (size < 32)
        size = 32;
    u32 rd[4];  // sp+32: file_read's record
    u32 copy = heap_alloc(size);
    mem_w32(buf, copy);
    file_read(rd, file, copy);
    mem_w16(0x80073998 + 2u * (u32)row + 2u * (u32)col, (u16)(size >> 1));  // s16[4][25]: the copy's size / 2
}

// N64 0x8001787C: the depth of the extra-part code `code`: its top nibble (signed, bits 12-15) times 2.
s32 part_code_depth(s16 code) {
    return ((s32)code >> 12) * 2;
}

// N64 0x8001788C: the same code as part_code_field (a second copy at its own address): field `field` (0-2) of the
// code `code`, its nibble mapped through the s8 table 0x80047144; 0 for field 3 and up.
s32 part_code_field_copy(s32 field, s16 code) {
    u32 f = (u32)field & 0xFF;
    if (f >= 3)
        return 0;
    u32 nibble = (u32)((s32)code >> (4 * f)) & 0xF;
    return mem_s8(0x80047144 + nibble);  // s8[16]: node per code nibble
}

// N64 0x80017840: field `field` (0-2) of the extra-part code `code`: the 4-bit nibble at bit 4 x field, mapped
// through the s8 table 0x80047144 (a node number, model_nodes_build's parent / seam nodes). Field 3 and up (of the
// low byte) gives 0.
// No Mercy: part_code_field (0x80018510). Medium confidence.
s32 part_code_field(s32 field, s16 code) {
    u32 f = (u32)field & 0xFF;
    if (f >= 3)
        return 0;
    u32 nibble = (u32)((s32)code >> (4 * f)) & 0xF;
    return mem_s8(0x80047144 + nibble);  // s8[16]: node per code nibble
}

}  // namespace wm2000
