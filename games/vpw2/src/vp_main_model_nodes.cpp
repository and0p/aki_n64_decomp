// vp_main_model_nodes.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_model_nodes.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x8001533C: sets up a slot's 20 limb-shadow nodes (`nodes`, 220 bytes each; wrestler_model_load passes 0x8007AF70 +
// 4400 x slot) and their part records (`parts`, 52 bytes each; 0x80079F30 + 1040 x slot).
// No Mercy: limb_shadows_init (0x80015388). node_setup_part (mesh file 2331, next sibling node i + 0x8003FF38[i]) runs
// for every node 1-19 before the kind test (No Mercy only for shown ones, file 4332); textures 2332 / 2333 (No Mercy
// 4333 / 4340); material_dl_build_prim takes no alpha; the display record's +36 gets 100.0 (No Mercy 50.0).
// - node 0 is the root (kind 4 at the origin); its child (+4) is node 0x8003FF38[0];
// - nodes 1-19: node_sprite_init, node_setup_part; for 0x8003FF24[i] == 0 hidden (+24 = 0x80); else the shared
//   texture (texture_load_bind_shared 2332 / 2333), a primitive display list and 100.0 into the display record's +36;
// - node 19's next sibling cleared (+4188).
void limb_shadows_init(u32 nodes, u32 parts) {
    node_sprite_init(nodes, parts, 4, 0.0f, 0.0f, 0.0f);
    mem_w32(nodes + 4, nodes + 220u * mem_u8(0x8003FF38));  // u8[20]: per limb, the step to its next node (No Mercy A_SHADOW_NEXT)
    u32 node = nodes + 220;
    u32 part = parts + 52;
    for (u32 i = 1; i < 20; i++, node += 220, part += 52) {
        node_sprite_init(node, part, 4, 0.0f, 0.0f, 0.0f);
        node_setup_part(node, part, 0, 2331, 0, 0, node + 220u * mem_u8(0x8003FF38 + i));
        if (mem_u8(0x8003FF24 + i) == 0) {  // u8[20]: per limb, has a shadow (No Mercy A_SHADOW_KIND)
            mem_w8(node + 24, 0x80);
            continue;
        }
        texture_load_bind_shared(part, 2332, 2333);
        material_dl_build_prim(part);
        mem_wf32(mem_u32(node + 20) + 36, 100.0f);
    }
    mem_w32(nodes + 19 * 220 + 8, 0);  // +4188: node 19's next sibling
}

// N64 0x80015490: frees the 20 limb-shadow nodes (0-19): each part's shared texture (texture_release_shared), then the node
// and its part (node_buffers_free).
// No Mercy: limb_shadows_free (0x800154E0). No difference found (identical machine code; addresses differ).
void limb_shadows_free(u32 nodes, u32 parts) {
    for (u32 i = 0; i < 20; i++, nodes += 220, parts += 52) {
        texture_release_shared(parts);
        node_buffers_free(nodes, parts);
    }
}

// N64 0x800154F0: places a slot's limb shadows for this frame (y_a / y_b: the two heights the caller passes). For
// node i = 1-19 (render node i of `nodes`, joint record i of the slot's model block, model node i of A_MODEL_NODES):
// No Mercy: limb_shadows_place (0x80015540). The kind table is 0x8003FF24 and a kind of 0 leaves the node untouched
// (No Mercy sets its hide bit, and also hides all when the slot's shadows are not built: no such check here); the
// height is chosen by arena_variant_kind() == 4 and fixed ring bounds (|x| < 280, |z| < 280; a far-side strip z >= 280,
// |x| < 140 for arena kind 4) instead of No Mercy's model context / point_in_ring_area / arena_area_lookup.
// - kind (u8 0x8003FF24[i]) 0: skipped;
// - the limb's far end (x, z) by kind: 2 joint i's +0x6C / +0x74; 4 joint 3's +0x6C / +0x74; 1 / 3 a point of joint i
//   ((+0x30, +0x4C, +0x50) / (+0x48, +0x4C, +0x38)) through model node i's matrix (+92), x negated; any other kind
//   reuses the previous node's values;
// - from pt_a_world (joint +0x54 / +0x5C): dx, dz, the angle atan2f_n64(dz, dx) in degrees and the length
//   sqrt(dx^2 + dz^2) x f32 0x8003FF60[i], truncated, at least u8 0x8003FF4C[i] (the width);
// - the height y_b, or y_a when the joint is inside the ring (|x|, |z| < 280) and pt_a_world.y >= y_a - 20; for arena
//   kind 4 also y_a when z >= 280, |x| < 140 and pt_a_world.y >= y_a - 20;
// - the node copies model node i's +24 flags; its matrix (+28) = scale (length / 64, 1, width / 64) x rotate-y (angle),
//   translated to (-pt_a_world.x, height, pt_a_world.z).
void limb_shadows_place(u32 nodes, s16 slot, f32 y_a, f32 y_b) {
    const u32 block = 0x8009D620 + 2480u * (u32)(s32)slot;          // A_MODELS[slot] (s5)
    u32 joint = block + 124;                                         // joint record i (s1 = slot * 2480 + 124 * i)
    u32 mn = A_MODEL_NODES + 5500u * (u32)(s32)slot + 220;           // model node i (s3)
    u32 sh = nodes + 220;                                            // shadow node i (s4)
    // sp152 / sp156: the far end (x, z), overwritten with dx / dz below. A kind outside 1-4 reuses those leftovers
    // (the previous placed node's dx / dz; uninitialised stack on the first, modelled as 0).
    f32 px = 0.0f, pz = 0.0f;
    for (u32 i = 1; i < 20; i++, joint += 124, mn += 220, sh += 220) {
        u8 kind = mem_u8(0x8003FF24 + i);  // limb shadow kind per node (No Mercy A_SHADOW_KIND)
        if (kind == 0)
            continue;
        if (kind == 2) {
            px = mem_f32(joint + 0x6C);
            pz = mem_f32(joint + 0x74);
        } else if (kind == 4) {
            px = mem_f32(block + 0x1E0);  // joint 3's +0x6C
            pz = mem_f32(block + 0x1E8);  // joint 3's +0x74
        } else if (kind == 3 || kind == 1) {
            f32 x, y, z;
            if (kind == 3) {
                x = mem_f32(joint + 0x48);
                y = mem_f32(joint + 0x4C);
                z = mem_f32(joint + 0x38);
            } else {
                x = mem_f32(joint + 0x30);
                y = mem_f32(joint + 0x4C);
                z = mem_f32(joint + 0x50);
            }
            mtx_mul_point_xz(mn + 92, x, y, z, &px, &pz);
            px = -px;
        }
        f32 dz = pz - mem_f32(joint + 0x5C);  // pt_a_world.z
        f32 dx = px - mem_f32(joint + 0x54);  // pt_a_world.x
        pz = dz;
        px = dx;
        f32 ang = atan2f_n64(dz, dx);
        f32 dx2 = px * px;
        f32 dz2 = pz * pz;
        f32 deg = (f32)((f64)ang * 57.29577951308232);
        f32 len = sqrtf_n64(dx2 + dz2) * mem_f32(0x8003FF60 + 4 * i);  // length scale per node (No Mercy A_SHADOW_LEN)
        // trunc.w.s with the 2^31 adjustment (an unsigned conversion)
        u32 lenw;
        if (2147483648.0f <= len)
            lenw = (u32)(s32)(len - 2147483648.0f) | 0x80000000u;
        else
            lenw = (u32)(s32)len;
        u8 width = mem_u8(0x8003FF4C + i);  // width / minimum length per node (No Mercy A_SHADOW_WIDTH)
        if ((u8)lenw < width)
            lenw = width;

        f32 y;
        bool done = false;
        if (arena_variant_kind() == 4 && 280.0 <= (f64)mem_f32(joint + 0x5C) &&
            (f64)absf_b(mem_f32(joint + 0x54)) < 140.0 && y_a - 20.0f <= mem_f32(joint + 0x58)) {
            y = y_a;
            done = true;
        }
        if (!done) {
            f32 wz = mem_f32(joint + 0x5C);
            bool in_ring = false;
            if ((f64)absf_b(mem_f32(joint + 0x54)) < 280.0)
                in_ring = (f64)absf_b(wz) < 280.0;
            y = y_b;
            if (in_ring && y_a - 20.0f <= mem_f32(joint + 0x58))
                y = y_a;
        }

        mem_w8(sh + 24, mem_u8(mn + 24));
        f32 sx = (f32)((f64)(f32)(s32)(lenw & 0xFF) * 0.015625);
        f32 sz = (f32)((f64)(f32)(s32)mem_u8(0x8003FF4C + i) * 0.015625);
        f32 sc[16], rot[16], m[16];
        mtx_scale(sc, sx, 1.0f, sz);  // 0x800344C0 (guScaleF)
        mtx_rotate_y(rot, deg);
        mtx_mul(sc, rot, m);  // the original writes the product straight into the node's matrix (sh + 28)
        for (u32 k = 0; k < 16; k++)
            mem_wf32(sh + 28 + 4 * k, m[k]);
        mtx_set_translation(sh + 28, -mem_f32(joint + 0x54), y, mem_f32(joint + 0x5C));
    }
}

// No N64 address of its own: No Mercy's node_part_clear (0x80015D54), inlined in model_nodes_build here (three
// places, same code): hides the node (+24 = 0x80), clears its parent (+0) and, when it has a display record (+20),
// that record's +48, +44, +46 and +52. The record pointer is re-read for each store, as the asm does.
static void node_part_clear_inline(u32 node) {
    u32 rec = mem_u32(node + 20);
    mem_w8(node + 24, 0x80);
    mem_w32(node + 0, 0);
    if (rec != 0) {
        mem_w32(mem_u32(node + 20) + 48, 0);
        mem_w16(mem_u32(node + 20) + 44, 0);
        mem_w16(mem_u32(node + 20) + 46, 0);
        mem_w32(mem_u32(node + 20) + 52, 0);
    }
}

// No N64 address of its own (repeated inline in model_nodes_build): extra part k's node from field `field` of its
// code (s16 rec + 606 + 2k) through part_code_field, where 2 means node 1; 0 for none.
static u32 extra_part_node(u32 nodes, u32 rec, u32 k, s32 field) {
    s32 v = 0;
    if ((k & 0xFF) < 3) {
        v = part_code_field(field, mem_s16(rec + 606 + 2 * (k & 0xFF)));
        if ((s16)v == 2)
            v = 1;
    }
    s32 n = (s16)v;
    if (n == 0)
        return 0;
    return nodes + 220u * (u32)n;
}

// N64 0x800174B8: builds a slot's render nodes (A_MODEL_NODES + 5500 x slot, 220 bytes a node) from its model record
// `rec` (mesh s16 at +8 x part), with the part records at 0x800A0740 + 1300 x slot (52 bytes each) and the pool
// 0x80079EC8 + 16 x slot.
// No Mercy: model_nodes_build (0x80015D8C). Laid out differently: no parts 22-24 under nodes 1-3 and no fixed
// clear of nodes 25-27; the three extra parts are nodes / parts 22-24 (codes at +606, meshes at +176), parented by
// code field 0 and seamed unconditionally to fields 2 / 1 (part_code_field, a result of 2 read as 1); their record +36
// is part_code_top_x2(code) (not -20), and code +618's nibble k (extra_part_offset_node) names a node whose record +12/+16/+20 they
// copy. Fewer fixed seams (seven, different pairs), a head-offset set chosen by rec +584 bits (0x20, 0x200, 0x80,
// 0x100, 0x1), node 5's record +20 copied to node 3's, and no hand-record copy at the end.
// - node 0's first child is node 1; parts 1-19 with a mesh: parent node 0, next sibling node i + 1; node 19's next 0;
// - part 20 (face, +160) under node 5 and part 21 (+168) under node 20, each copying its parent's flags; a missing one
//   is cleared and its parent's child zeroed;
// - extra parts k = 0-2 (nodes / parts 22 + k): parent from code field 0; none: node cleared; else set up (mesh
//   +176 + 8k), inserted as the parent's first child, seamed (fields 2, 1), record +36 = part_code_top_x2(code), and
//   when extra_part_offset_node(k, s16 rec +618) names a node, that node's record +12 / +16 / +20 copied;
// - the seams: 2 (1, 3), 4 (3, 5), 7 (6, 1), 14 (13, 1), 11 (9, 12), 16 (17, 19), 1 (7, 14);
// - nudges: record +16 -= 5 on nodes 12 and 19; node 3's record +20 = node 5's; +36 = 0 on nodes 4 and 21; by
//   rec +584: 0x20: 20 0, 4 -4, 5 0; 0x200: 20 3, 5 -2; 0x80: 20 1, 5 2, 21 -4; 0x100: 20 0, 4 4, 5 3, 21 -1;
//   0x1: 20 0, 5 3, 21 -1; else 20 3, 5 -4; then +36 = -5 on 7, 14; -7 on 6, 13; 7 on 8, 15.
void model_nodes_build(u32 rec, s16 slot) {
    const u32 nodes = A_MODEL_NODES + 5500u * (u32)(s32)slot;  // s3
    const u32 parts = 0x800A0740 + 1300u * (u32)(s32)slot;    // s7: part records (No Mercy A_PARTS)
    const u32 pool = 0x80079EC8 + 16u * (u32)(s32)slot;       // No Mercy A_NODE_POOL
    auto N = [nodes](u32 k) { return nodes + 220u * k; };
    auto P = [parts](u32 k) { return parts + 52u * k; };

    mem_w32(N(0) + 4, N(1));
    for (u32 i = 1; i < 20; i++) {
        s16 mesh = mem_s16(rec + 8 * i);
        if (mesh != 0)
            node_setup_part(N(i), P(i), pool, mesh, N(0), 0, N(i + 1));
    }
    mem_w32(N(19) + 8, 0);

    if (mem_s16(rec + 160) != 0) {
        mem_w8(N(20) + 24, mem_u8(N(5) + 24));
        node_setup_part(N(20), P(20), pool, mem_s16(rec + 160), N(5), 0, 0);
        mem_w32(N(5) + 4, N(20));
    } else {
        node_part_clear_inline(N(20));
        mem_w32(N(5) + 4, 0);
    }
    if (mem_s16(rec + 168) != 0) {
        mem_w8(N(21) + 24, mem_u8(N(20) + 24));
        node_setup_part(N(21), P(21), pool, mem_s16(rec + 168), N(20), 0, 0);
        mem_w32(N(20) + 4, N(21));
    } else {
        node_part_clear_inline(N(21));
        mem_w32(N(20) + 4, 0);
    }

    for (u32 k = 0; k < 3; k++) {
        u32 node = N(22 + k);
        u32 part = P(22 + k);
        u32 parent = extra_part_node(nodes, rec, k, 0);
        if (parent == 0) {
            node_part_clear_inline(node);
            continue;
        }
        node_setup_part(node, part, pool, mem_s16(rec + 176 + 8 * k), parent, 0, 0);
        mem_w32(node + 8, mem_u32(parent + 4));
        mem_w32(parent + 4, node);
        u32 seam_a = extra_part_node(nodes, rec, k, 2);
        u32 seam_b = extra_part_node(nodes, rec, k, 1);
        mesh_split_seam(node, part, seam_a, seam_b);
        s32 off = (s16)part_code_top_x2(mem_s16(rec + 606 + 2 * k));
        mem_wf32(mem_u32(node + 20) + 36, (f32)off);
        s32 src = (s16)extra_part_offset_node((s32)(k & 0xFF), mem_s16(rec + 618));
        if (src != 0) {
            u32 sn = nodes + 220u * (u32)src;
            mem_wf32(mem_u32(node + 20) + 12, mem_f32(mem_u32(sn + 20) + 12));
            mem_wf32(mem_u32(node + 20) + 16, mem_f32(mem_u32(sn + 20) + 16));
            mem_wf32(mem_u32(node + 20) + 20, mem_f32(mem_u32(sn + 20) + 20));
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
    mem_wf32(mem_u32(N(3) + 20) + 20, mem_f32(mem_u32(N(5) + 20) + 20));
    mem_w32(mem_u32(N(4) + 20) + 36, 0);
    mem_w32(mem_u32(N(21) + 20) + 36, 0);

    u32 head = mem_u32(rec + 584);  // head-piece flags of the model record
    if (head & 0x20) {
        mem_w32(mem_u32(N(20) + 20) + 36, 0);
        mem_wf32(mem_u32(N(4) + 20) + 36, -4.0f);
        mem_w32(mem_u32(N(5) + 20) + 36, 0);
    } else if (head & 0x200) {
        mem_wf32(mem_u32(N(20) + 20) + 36, 3.0f);
        mem_wf32(mem_u32(N(5) + 20) + 36, -2.0f);
    } else if (head & 0x80) {
        mem_wf32(mem_u32(N(20) + 20) + 36, 1.0f);
        mem_wf32(mem_u32(N(5) + 20) + 36, 2.0f);
        mem_wf32(mem_u32(N(21) + 20) + 36, -4.0f);
    } else if (head & 0x100) {
        mem_w32(mem_u32(N(20) + 20) + 36, 0);
        mem_wf32(mem_u32(N(4) + 20) + 36, 4.0f);
        mem_wf32(mem_u32(N(5) + 20) + 36, 3.0f);
        mem_wf32(mem_u32(N(21) + 20) + 36, -1.0f);
    } else if (head & 0x1) {
        mem_w32(mem_u32(N(20) + 20) + 36, 0);
        mem_wf32(mem_u32(N(5) + 20) + 36, 3.0f);
        mem_wf32(mem_u32(N(21) + 20) + 36, -1.0f);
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

// N64 0x80015B60: one step of model loading for the first slot whose step byte (0x8007F698 + slot) is >= 0, then
// returns (one slot a call). It draws nothing. The slot first syncs with the graphics thread (gfx_sync_none), then
// by its step:
//  0: copies the model name (0x8007F690) to the roster name id (0x8007F430);
//  1: builds the appearance on the stack (appearance_unpack of profile_appearance(name, bank) for name > 0, else
//     appearance_fixed(name, bank, appearance)), clears its byte 54, and calls wrestler_model_build(slot, appearance,
//     (s16)profile_byte1(name));
//  2 / 3: model_load_parts(0x800A35D0 + 624 x slot, slot, 0) / (..., 1);
//  then the step advances; any other step becomes -1 (loaded).
// No Mercy: wrestler_models_load_tick (0x80015B68). Only one slot is stepped per call (No Mercy steps every active
// slot); step 0 writes no bank byte; step 1 clears appearance byte 54 (No Mercy byte 9) and writes no 0x800A8970
// counterpart.
void wrestler_models_load_tick() {
    for (s32 slot = 0; slot < 4; slot++) {
        u32 step = 0x8007F698 + (u32)slot;          // s8[4]: model load step, -1 loaded (No Mercy A_MODEL_LOAD_STEP)
        u32 name = 0x8007F690 + 2u * (u32)slot;     // s16[4]: model name (No Mercy A_MODEL_NAME)
        u32 bank = 0x80079EBC + 2u * (u32)slot;     // s16[4]: model bank / costume (No Mercy A_MODEL_COSTUME)
        if (mem_s8(step) < 0)
            continue;
        gfx_sync_none();
        s32 cur = mem_s8(step);
        if (cur == 1) {
            u8 app[64];  // sp+16
            s16 n = mem_s16(name);
            if (n > 0)
                appearance_unpack(profile_appearance(n, mem_s16(bank)), app);
            else
                appearance_fixed(n, mem_s16(bank), app);
            app[54] = 0;  // sb zero, 70(sp)
            s16 profile = profile_byte1(mem_s16(name));
            wrestler_model_build((s16)slot, app, profile);
        } else if (cur < 2) {
            if (cur != 0) {
                mem_w8(step, 0xFF);
                return;
            }
            mem_w16(0x8007F430 + 2u * (u32)slot, mem_u16(name));  // roster name id (No Mercy A_ROSTER_NAME)
        } else if (cur == 2) {
            model_load_parts(0x800A35D0 + 624u * (u32)slot, (s16)slot, 0);
        } else if (cur == 3) {
            model_load_parts(0x800A35D0 + 624u * (u32)slot, (s16)slot, 1);
        } else {
            mem_w8(step, 0xFF);
            return;
        }
        mem_w8(step, (u8)(mem_u8(step) + 1));
        return;
    }
}

// N64 0x80017C68: loads a slot's part textures from its 624-byte model record `rec` (0x800A35D0 + 624 x slot) into
// the part records (0x800A0740 + 1300 x slot, 52 bytes each). Called with which 0 then 1 (as No Mercy's
// model_load_parts, 0x80016464, whose code this resembles only loosely).
// which 0:
// - parts 1-19 with s8 0x8003FF0C[i] >= 0: part_texture_load(part, texture +8i+2, palette +8i+4, slot, i); then with
//   rec +584 bit 0x800 the part's palette (+36) gets 16 halfwords of 1, else for parts other than 1 with a skin tone
//   (s8 +591 > 0) the palette's first 32 bytes are replaced by the tone's (palette + 32 x tone).
// - parts 22-24 with a texture (+178 + 8k): part_texture_load(part, +178 + 8k, +180 + 8k, slot, 22 + k).
// - model_build_textures(slot, rec) and hand_skin_copy(slot).
// which != 0:
// - part 4: part_texture_load(part, +34, +36, slot, 4); part 5: texture_load(+42, +44).
// - +582 set: tex_pair_load(0x80079F08 + 8 x slot, +580, +582), the file's unpacked size into u16
//   0x80079F28[slot] and the byte 0x8009D5D5[slot] = 1; else that byte = 0.
// - part 20 from +162 / +164 and part 21 from +170 / +172, each when its palette word is set (texture_load).
// - model_build_head_textures(slot, rec).
void model_load_parts(u32 rec, s16 slot, s16 which) {
    s32 s = slot;                                // s1
    u32 parts = 0x800A0740 + 1300u * (u32)s;     // s5: the slot's part records (No Mercy A_PARTS)
    if (which == 0) {
        u32 e = rec + 8;           // s2
        u32 part = parts + 52;     // s0
        for (s32 i = 1; i < 20; i++, e += 8, part += 52) {
            if (mem_s8(0x8003FF0C + (u32)i) < 0)  // s8[20]: per part, < 0 = no texture of its own here
                continue;
            part_texture_load(part, mem_s16(e + 2), mem_s16(e + 4), slot, (s16)i);
            if (mem_u32(rec + 584) & 0x800) {
                u32 pal = mem_u32(part + 36);
                for (u32 k = 0; k < 16; k++)
                    mem_w16(pal + 2 * k, 1);
                continue;
            }
            s32 tone = mem_s8(rec + 591);
            if (tone > 0 && i != 1) {
                u32 pal = mem_u32(part + 36);
                mem_copy(pal + ((u32)tone << 5), pal, 32);
            }
        }
        for (u32 k = 0; k < 3; k++) {
            u32 x = rec + 8 * k;
            s16 tex = mem_s16(x + 178);
            if (tex != 0)
                part_texture_load(parts + 1144 + 52 * k, tex, mem_s16(x + 180), slot, (s16)(22 + k));
        }
        model_build_textures(slot, rec);
        hand_skin_copy(slot);
        return;
    }
    part_texture_load(parts + 208, mem_s16(rec + 34), mem_s16(rec + 36), slot, 4);
    texture_load(parts + 260, mem_s16(rec + 42), mem_s16(rec + 44));
    s16 pal = mem_s16(rec + 582);
    if (pal != 0) {
        tex_pair_load(0x80079F08 + 8u * (u32)s, mem_s16(rec + 580), pal);
        u32 info[4];  // sp+24
        file_lookup(info, mem_u16(rec + 582));
        mem_w8(0x8009D5D5 + (u32)s, 1);
        mem_w16(0x80079F28 + 2u * (u32)s, (u16)info[2]);  // the file's unpacked size
    } else {
        mem_w8(0x8009D5D5 + (u32)s, 0);
    }
    s16 p20 = mem_s16(rec + 164);
    if (p20 != 0)
        texture_load(parts + 1040, mem_s16(rec + 162), p20);
    s16 p21 = mem_s16(rec + 172);
    if (p21 != 0)
        texture_load(parts + 1092, mem_s16(rec + 170), p21);
    model_build_head_textures(slot, rec);
}

// N64 0x80014168: loads texture `tex` with palette `pal` into the sprite record `sprite` (texture_load), then, for
// a palette other than 0, keeps a private copy of the palette file in the per-node buffer of render node `node`
// of slot `slot` (word 0x8007F438 + 100 x slot + 4 x node, freed first if set) and its colour count (the file size
// / 2) in the halfword 0x8007F5C8 + 50 x slot + 2 x node.
// - The buffer is heap_alloc'd at file_lookup's unpacked size, at least 32 bytes, and filled with file_read.
// - `node` is the fifth argument (the caller's stack word +16).
void part_texture_load(u32 sprite, s16 tex, s16 pal, s16 slot, s16 node) {
    texture_load(sprite, tex, pal);
    if (pal == 0)
        return;
    u32 info[4];  // file_lookup's record (sp+16; info[2] the unpacked size)
    u32 rd[4];    // file_read's record (sp+32)
    file_lookup(info, (u16)pal);
    u32 buf_word = 0x8007F438 + 100 * slot + 4 * node;  // u32[4][25]: per render node, the palette copy
    if (mem_u32(buf_word) != 0) {
        heap_free(mem_u32(buf_word));
        mem_w32(buf_word, 0);
    }
    u32 size = info[2];
    if (size < 32)  // sltiu: unsigned
        size = 32;
    u32 buf = heap_alloc(size);
    mem_w32(buf_word, buf);
    file_read(rd, (u16)pal, buf);
    mem_w16(0x8007F5C8 + 50 * slot + 2 * node, (u16)(size >> 1));  // u16[4][25]: the copy's colour count
}

// N64 0x800186D0: one field of a 16-bit part code: for field (low byte) 0-2, s8 0x80046BAC[(code >> 4 x field) & 15]
// (an arithmetic shift of the s16 code); 0 for any other field.
s32 part_code_field(s32 field, s16 code) {
    u32 f = (u32)field & 0xFF;
    if (f >= 3)
        return 0;
    s32 nib = ((s32)code >> (f * 4)) & 0xF;
    return mem_s8(0x80046BAC + (u32)nib);  // s8[16]: part code nibble -> value
}

// N64 0x8001870C: the signed top nibble of a 16-bit part code, times 2.
s32 part_code_top_x2(s16 code) {
    return ((s32)code >> 12) << 1;
}

// N64 0x8001871C: reads nibble `field` (0-2) of the packed code `code` (a model record's +618) and maps it through
// the s8 table at 0x80046BAC (16 entries) to a model node number; field 3 and up gives 0 (no node).
s32 extra_part_offset_node(s32 field, s16 code) {
    u32 k = (u32)field & 0xFF;
    if (k >= 3)
        return 0;
    // srav: the s16 code sign-extended, shifted right arithmetically by 4 * field, low nibble kept
    s32 nib = ((s32)code >> (k * 4)) & 0xF;
    return (s32)mem_s8(0x80046BAC + (u32)nib);  // nibble -> node table (s8[16])
}

}  // namespace vpw2
