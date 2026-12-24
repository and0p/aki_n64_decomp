// rv_main_model_nodes.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_model_nodes.cpp;
// checked against the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x8000D5F8: sets up a slot's 20 limb-shadow nodes (`nodes`, 220 bytes each) and their part records (`parts`,
// 44 bytes each). Every node 1-19 gets the same flat quad (mesh 1114, texture 1115 / palette 1116); the limbs whose
// kind (0x80030894) is 0 are hidden.
// No Mercy: limb_shadows_init (0x80015388). Nodes are set up with node_sprite_init (node_init plus clearing the part),
// all 19 children are built whatever their kind (No Mercy skips kind-0 limbs), each one's parent is the root and its
// next sibling the following node (no 0x80048060 sibling table), the files are 1114 / 1115 / 1116, the material is
// material_dl_build_prim(part) with no alpha argument, the display record's +36 is 100.0, and kind-0 nodes are
// hidden after the build (+24 = 0x80). Parts are 44 bytes, the child link is +4 and the next link +8.
// - root: node_sprite_init(nodes, parts, kind 4, origin); its child (+4) = node 1;
// - nodes 1-19: node_sprite_init, node_setup_part(node, part, 0, 1114, parent = root, child = 0, next = node + 220),
//   texture_load_bind(part, 1115, 1116), material_dl_build_prim(part), display record +36 = 100.0, hidden when the
//   limb's kind is 0;
// - node 19's next link (+4188 = 19 x 220 + 8) cleared.
void limb_shadows_init(u32 nodes, u32 parts) {
    node_sprite_init(nodes, parts, 4, 0.0f, 0.0f, 0.0f);
    u32 node = nodes + 220;
    mem_w32(nodes + 4, node);  // the root's child: node 1
    u32 part = parts + 44;
    for (u32 i = 1; i < 20; i++) {
        node_sprite_init(node, part, 4, 0.0f, 0.0f, 0.0f);
        u32 next = node + 220;
        node_setup_part(node, part, 0, 1114, nodes, 0, next);
        texture_load_bind(part, 1115, 1116);
        material_dl_build_prim(part);
        mem_wf32(mem_u32(node + 20) + 36, 100.0f);  // the display record's +36
        if (mem_u8(0x80030894 + i) == 0)            // u8[20]: the limb's shadow kind (No Mercy's A_SHADOW_KIND)
            mem_w8(node + 24, 128);                 // hidden
        part += 44;
        node = next;
    }
    mem_w32(nodes + 4188, 0);  // node 19's next link
}

// N64 0x8000D718: frees the 20 limb-shadow nodes (0-19) and their part records (node_buffers_free).
// No Mercy: limb_shadows_free (0x800154E0). No texture_release_shared on the parts here (No Mercy releases the shared
// texture first); parts are 44 bytes.
void limb_shadows_free(u32 nodes, u32 parts) {
    for (u32 i = 0; i < 20; i++) {
        node_buffers_free(nodes, parts);
        parts += 44;
        nodes += 220;
    }
}

// N64 0x8000D770: places a slot's limb shadows for this frame (`y_a`, `y_b`: the two floor heights the caller passes).
// For node i = 1-19 and joint record i of the slot's model block (A_MODELS + 2852 x slot + 124 x i):
// No Mercy: limb_shadows_place (0x80015540). No hiding here (kind 0 is skipped and the node left as it is; no
// "shadows built" check); the height test is a box (|pt_a_world.x| and |pt_a_world.z| both under 280.0) instead of
// the model context / point_in_ring_area / arena floor choice; kinds and joint fields as No Mercy's.
// - kind (0x80030894[i]) 0: skipped;
// - the limb's far end (x, z), by kind: 2 joint i's pt_b_world (+0x6C, +0x74); 4 joint 3's; 3 / 1 a point of joint
//   i through model node i's world matrix (+92), x negated: 3 (pt_a.x, pt_a.y, +0x38), 1 (+0x30, pt_a.y, pt_a.z);
//   any other kind keeps the previous iteration's values (none occurs: the table holds 0, 2, 3, 4 only);
// - dx / dz from pt_a_world (+0x54, +0x5C); the angle atan2 (0x80003A3C) in degrees, the length
//   sqrt(dx^2 + dz^2) x 0x800308BC[i] truncated, at least the width 0x800308A8[i] (compared as bytes);
// - the height: y_b, or y_a when the joint is inside the 280-box and pt_a_world.y >= y_a - 20;
// - the node copies model node i's +24 flags; its matrix (+28) = scale(length / 64, 1, width / 64) x rotate-y(angle),
//   translated to (-pt_a_world.x, height, pt_a_world.z).
void limb_shadows_place(u32 nodes, s16 slot, f32 y_a, f32 y_b) {
    u32 model = A_MODELS + 2852u * (u32)(s32)slot;  // s5: the slot's model block (joint 0)
    u32 joint = model + 124;                          // s1: joint record i
    u32 mn = 0x8006527C + 5060u * (u32)(s32)slot;     // s3: model node i (A_MODEL_NODES + 220, 0x800651A0 + 220 x i)
    u32 sh = nodes + 220;                             // s4: shadow node i
    // sp152 / sp156: the far end (x, z), then dx / dz. A kind outside 1-4 reuses the leftovers (uninitialised on the
    // first node in the original, 0 here); the table has no such kind.
    f32 px = 0.0f, pz = 0.0f;
    for (u32 i = 1; i < 20; i++, joint += 124, mn += 220, sh += 220) {
        u8 kind = mem_u8(0x80030894 + i);  // u8[20]: the limb's shadow kind
        if (kind == 0)
            continue;
        if (kind == 2) {
            px = mem_f32(joint + 0x6C);  // pt_b_world.x
            pz = mem_f32(joint + 0x74);  // pt_b_world.z
        } else if (kind == 4) {
            px = mem_f32(model + 3 * 124 + 0x6C);  // joint 3's pt_b_world
            pz = mem_f32(model + 3 * 124 + 0x74);
        } else if (kind == 3) {
            mtx_mul_point_xz(mn + 92, mem_f32(joint + 0x48), mem_f32(joint + 0x4C), mem_f32(joint + 0x38), &px, &pz);
            px = -px;
        } else if (kind == 1) {
            mtx_mul_point_xz(mn + 92, mem_f32(joint + 0x30), mem_f32(joint + 0x4C), mem_f32(joint + 0x50), &px, &pz);
            px = -px;
        }
        f32 dz = pz - mem_f32(joint + 0x5C);  // pt_a_world.z
        f32 dx = px - mem_f32(joint + 0x54);  // pt_a_world.x
        pz = dz;
        px = dx;
        f32 ang = atan2f_n64(dz, dx);  // atan2 (No Mercy's atan2f_n64(dz, dx))
        f32 sq = dx * dx;
        f32 sum = sq + dz * dz;
        f32 deg = (f32)((f64)ang * 57.29577951308232);
        f32 len = sqrtf_n64(sum) * mem_f32(0x800308BC + 4 * i);  // f32[20]: the limb's length factor (1.87 mostly)
        u32 lenw;  // trunc.w.s with the compiler's 2^31 adjustment (f32 -> u32)
        if (2147483648.0f <= len)
            lenw = (u32)(s32)(len - 2147483648.0f) | 0x80000000u;
        else
            lenw = (u32)(s32)len;
        u8 width = mem_u8(0x800308A8 + i);  // u8[20]: the limb's shadow width
        if ((u8)lenw < width)
            lenw = width;

        // The 280.0 is the f64 at 0x8003B1E8 (unannotated in the asm; read from the ROM's data).
        f32 wz = mem_f32(joint + 0x5C);
        bool inside = false;
        if ((f64)absf_b(mem_f32(joint + 0x54)) < 280.0)
            inside = (f64)absf_b(wz) < 280.0;
        f32 y = y_b;
        if (inside) {
            if (y_a - 20.0f <= mem_f32(joint + 0x58))  // pt_a_world.y
                y = y_a;
        }

        mem_w8(sh + 24, mem_u8(mn + 24));  // the model node's flags
        f32 sx = (f32)((f64)(f32)(s32)(lenw & 0xFF) * 0.015625);
        f32 sz = (f32)((f64)(f32)(s32)mem_u8(0x800308A8 + i) * 0.015625);
        f32 sc[16], rot[16], m[16];
        mtx_scale(sc, sx, 1.0f, sz);  // guScaleF (No Mercy's mtx_scale)
        mtx_rotate_y(rot, deg);
        mtx_mul(sc, rot, m);  // the original's third argument is sh + 28 itself
        mtx_set_translation(m, -mem_f32(joint + 0x54), y, mem_f32(joint + 0x5C));
        for (u32 k = 0; k < 16; k++)
            mem_wf32(sh + 28 + 4 * k, m[k]);
    }
}

// N64 0x8000DD0C: runs one step of model loading for the first slot whose step (0x800566E8 + slot) is >= 0, then
// returns (one slot per call). It syncs with the graphics thread (gfx_sync_none) first, then:
//  0: clears the slot's name bank (A_SLOT_BANK);
//  1: looks up the profile (attire_record_get(model name 0x800566E0[slot], bank)) and loads the model from its bytes
//     +36..+40 (wrestler_model_reload);
//  2 / 3: model_load_parts(slot, 0) / (slot, 1);
//  then the step advances; any other step becomes -1 (loaded).
// No Mercy: wrestler_models_load_tick (0x80015B68). Only the first active slot is stepped per call (No Mercy steps
// all four); step 0 clears the bank instead of copying name / costume; step 1 is one call with the profile's bytes
// (No Mercy builds a 63-byte appearance and calls wrestler_model_build).
void wrestler_models_load_tick() {
    for (s32 slot = 0; slot < 4; slot++) {
        u32 step = 0x800566E8 + (u32)slot;  // s8[4]: each slot's model-load step, -1 when loaded
        if (mem_s8(step) < 0)
            continue;
        gfx_sync_none();
        switch (mem_s8(step)) {
        case 0:
            mem_w16(A_SLOT_BANK + 2u * (u32)slot, 0);
            break;
        case 1: {
            // 0x800566E0: s16[4], each slot's model name id
            u32 prof = attire_record_get(mem_s16(0x800566E0 + 2u * (u32)slot), mem_s16(A_SLOT_BANK + 2u * (u32)slot));
            wrestler_model_reload((s16)slot, mem_s16(0x800566E0 + 2u * (u32)slot), mem_u8(prof + 37), mem_u8(prof + 36),
                          mem_s8(prof + 38), mem_s8(prof + 39), mem_s8(prof + 40));
            break;
        }
        case 2:
            model_load_parts((s16)slot, 0);
            break;
        case 3:
            model_load_parts((s16)slot, 1);
            break;
        default:
            mem_w8(step, (u8)-1);
            return;
        }
        mem_w8(step, (u8)(mem_u8(step) + 1));
        return;
    }
}

// N64 0x8000BDD0: links wrestler `slot`'s render nodes 1-20 (A_MODEL_NODES + 5060 x slot) into its body tree and
// gives each its part (0x80073EB0 + 1012 x slot, 44 bytes each) and model file. Nodes 21 and 22 are not touched.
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
// No Mercy: model_nodes_build (0x80015D8C).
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
}  // namespace revenge
