// wt_main_model_tex.cpp: see README.md. Checked against the machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x80091100: builds the arena's scene nodes, stores the node count and builds the crowd (arena_crowd_build).
// Revenge: ring_build (0x8000E920). There: 6 arenas, a 6-part ring list, a 3-part side list, a second 3-part list on
// sides 1-3 in place of the barrier mesh, no overhead piece, and the wrestler count is not read.
// - Overview: the root (0x800E9938) with the ring display list of the arena when it has one, an extra flat piece
//   above the ring (mesh 991, textures 993 / 992, at y 500; the mat is at y 90) when exactly
//   2 wrestlers are in the match, then per side (turned 0,
//   90, 180, 270 degrees) three ring pieces (meshes and textures from per-arena tables), a node drawing the 2-part
//   list at 0x800EB168 and a barrier (mesh 985) with the arena's texture.
// - g_arena = arena, or 0 when it is 4 or more (not checked for negative values).
// - The ring list: scenery_object(0x800EB0A0, 0x800E62C4, palettes per arena at 0x800E6348, 5) when that table
//   entry is set; the 2-part list scenery_object(0x800EB170, 0x800E6358, palettes per arena at 0x800E6360, 2).
// - 0x800EB812 = 0 with exactly 2 wrestlers, else 1.
// - The root node (type 6), bound to the ring list (entry 2) when there is one, next node 1, turned 180 degrees.
// - With 2 wrestlers (0x800EB812 clear): node 1 is the root's child and the overhead piece; the sides start at node 2.
// - Per side: the rotation; 3 nodes (type 3) at y from the u8 table 0x800E6284 with meshes / textures from tables
//   picked by the byte 0x800E6288[arena], each multiplied by the side's rotation; a node (type 0) bound to the
//   2-part list, linked (+4 the next node, +8 the node after it), its matrix the side's rotation; a node (type 5)
//   with mesh 985 and the textures of the arena's palette table entry +2.
// - 0x800EB810 = the low byte of the node counter, sign-extended, + 1; node_tree_update(root); arena_crowd_build.
void arena_build(s16 wrestler_count, s16 arena) {
    mem_w16(A_ARENA, (u16)arena);
    if (!(mem_s16(A_ARENA) < 4))
        mem_w16(A_ARENA, arena_id::Wcw);
    // 0x800E6348: u32[4] per arena, the palette list of the ring's 5 parts (0: no ring list)
    if (mem_u32(A_RING_PALETTE_LISTS + 4 * (s32)mem_s16(A_ARENA)) != 0)
        mem_w32(A_RING_LIST, scenery_object(A_RING_LIST_PARTS, 0x800E62C4,  // the ring list and its 5 parts
                                           mem_u32(A_RING_PALETTE_LISTS + 4 * (s32)mem_s16(A_ARENA)), 5));
    mem_w32(A_SIDE_LIST, scenery_object(A_SIDE_LIST_PARTS, 0x800E6358,  // a 2-part list and its parts
                                       mem_u32(0x800E6360 + 4 * (s32)mem_s16(A_ARENA)), 2));
    if (wrestler_count == 2)
        mem_w16(A_ARENA_LOW_DETAIL, 0);  // s16: 0 with 2 wrestlers (overhead piece, full crowd), else 1
    else
        mem_w16(A_ARENA_LOW_DETAIL, 1);
    // The arena root node (0x800E9938, 220-byte nodes) and its part record (0x800EAD00, 40 bytes each).
    node_sprite_init(A_ARENA_NODES, A_ARENA_PARTS, 6, 0.0f, 0.0f, 0.0f);
    if (mem_u32(A_RING_PALETTE_LISTS + 4 * (s32)mem_s16(A_ARENA)) != 0) {
        node_bind_model(A_ARENA_NODES, A_RING_LIST_PARTS, mem_u32(A_RING_LIST), 2);
        draw_list_add_unique(A_ARENA_NODES);
    }
    mem_w32(0x800E9940, 0x800E9A14);  // root +8: the next node (node 1)
    {
        // mtx_rotate_y takes a host matrix: the root's local matrix (+0x1C) is copied out and back.
        f32 mtx[16];
        for (u32 k = 0; k < 16; k++)
            mtx[k] = mem_f32(0x800E9954 + 4 * k);
        mtx_rotate_y(mtx, 180.0f);
        for (u32 k = 0; k < 16; k++)
            mem_wf32(0x800E9954 + 4 * k, mtx[k]);
    }
    s32 node_index = 1;  // sp+132: the next node / part index
    if (mem_s16(A_ARENA_LOW_DETAIL) == 0) {
        mem_w32(0x800E9940, 0x800E9AF0);  // root +8: node 2
        mem_w32(0x800E993C, 0x800E9A14);  // root +4: node 1 (its child)
        node_sprite_init(0x800E9A14, 0x800EAD28, 0, 0.0f, 500.0f, 0.0f);
        node_setup_part(0x800E9A14, 0x800EAD28, 991, 0, 0, 0);
        texture_load_bind(0x800EAD28, 993, 992);
        mem_wf32(mem_u32(0x800E9A28) + 36, 3500.0f);  // node 1's display record (+0x14): +36 (f32 at 0x800E6820)
        mem_w32(mem_u32(0x800E9A28), 0);  // shown
        node_index = 2;
    }
    u32 node = A_ARENA_NODES + (u32)node_index * 220;  // s4
    u32 part = A_ARENA_PARTS + (u32)node_index * 40;   // s1
    u32 after_next = node + 440;              // sp+92: the node two after `node`
    u32 tex_row = 0x800E62AC;                 // sp+116: s16[4][3], the ring pieces' second texture per side
    for (s32 side = 0; side != 4; side++) {   // sp+140
        f32 side_rotation[16];  // sp+152
        mtx_rotate_y(side_rotation, (f32)((f64)side * 90.0));  // f64 90.0 at 0x800E6828
        for (u32 j = 0; j != 3; j++) {
            node_sprite_init(node, part, 3, 0.0f, (f32)mem_u8(0x800E6284 + j), 0.0f);  // u8[3]: y of the 3 pieces
            if (mem_u8(0x800E6288 + (s32)mem_s16(A_ARENA)) == 0) {  // u8[4] per arena: which mesh / texture set
                node_setup_part(node, part, mem_s16(0x800E628C + 2 * j), 0, 0, node + 220);
                texture_load_bind(part, mem_s16(0x800E629C + 2 * j), mem_s16(tex_row + 2 * j));
            } else {
                node_setup_part(node, part, mem_s16(0x800E6294 + 2 * j), 0, 0, node + 220);
                texture_load_bind(part, mem_s16(0x800E62A4 + 2 * j), mem_s16(tex_row + 2 * j));
            }
            // node matrix (+0x1C) = side_rotation x node matrix; mtx_mul_obj takes host matrices: copied out and back.
            f32 mtx[16];
            for (u32 k = 0; k < 16; k++)
                mtx[k] = mem_f32(node + 28 + 4 * k);
            mtx_mul_obj(side_rotation, mtx, mtx);
            for (u32 k = 0; k < 16; k++)
                mem_wf32(node + 28 + 4 * k, mtx[k]);
            node_index++;
            after_next += 220;
            part += 40;
            node += 220;
        }
        node_sprite_init(node, part, 0, 0.0f, 0.0f, 0.0f);
        node_bind_model(node, A_SIDE_LIST_PARTS, mem_u32(A_SIDE_LIST), 0);
        draw_list_add_unique(node);
        mem_w32(node + 0, 0);
        mem_w32(node + 4, node + 220);   // the barrier node
        mem_w32(node + 8, after_next);   // the next side's first node
        // mem_copy(side_rotation, node + 0x1C, 64): the node's matrix becomes the side's rotation.
        for (u32 k = 0; k < 16; k++)
            mem_wf32(node + 28 + 4 * k, side_rotation[k]);
        node_index++;
        after_next += 220;
        part += 40;
        node += 220;
        node_sprite_init(node, part, 5, 0.0f, 0.0f, 0.0f);
        node_setup_part(node, part, 985, node - 220, 0, 0);
        u16 palette = mem_u16(mem_u32(0x800E6360 + 4 * (s32)mem_s16(A_ARENA)) + 2);  // the 2-part list's 2nd palette
        texture_load_bind(part, (s16)(palette + 1), (s16)palette);
        mem_w32(mem_u32(node + 20), 0);  // display record (+0x14) word 0: shown
        tex_row += 6;
        node_index++;
        after_next += 220;
        part += 40;
        node += 220;
    }
    // ? The count is the counter's low byte (lb of the s32) plus 1: one more than the nodes built (22 or 23 for
    // 21 or 22), so arena_free also frees the node after the last one.
    mem_w16(A_ARENA_NODE_COUNT, (u16)(s16)((s8)node_index + 1));
    node_tree_update(A_ARENA_NODES);
    arena_crowd_build();
}

// N64 0x8000BA20: puts on model slot `slot`'s torn mask (for the two Stings: face paint rubbed off), when it has one
// loaded (s8 at 0x800574E0[slot]): copies the 0x200 bytes at 0x80051630[slot].+4 over mesh part 5's +0x1C
// buffer and the 0x808 bytes at 0x80051630[slot].+0 over its +0x18 texture, a word at a time.
// Revenge: torn_mask_apply (0x8000B728).
void torn_mask_apply(s16 slot) {
    if (mem_s8(0x800574E0u + (u32)(s32)slot) == 0)  // s8[4]: the slot has a second face
        return;
    const u32 alt = 0x80051630u + 8u * (u32)(s32)slot;            // u32[4][2]: second face texture, palette
    const u32 part = A_MESH_PARTS + 0x398u * (u32)(s32)slot;      // the slot's 23 mesh part records (0x28 each)
    u32 src = mem_u32(alt + 4);
    u32 dst = mem_u32(part + 0xE4);  // part 5 +0x1C
    for (u32 i = 0; i < 64; i++) {   // 64 x 8 bytes
        mem_w32(dst + 0, mem_u32(src + 0));
        mem_w32(dst + 4, mem_u32(src + 4));
        src += 8;
        dst += 8;
    }
    src = mem_u32(alt + 0);
    dst = mem_u32(part + 0xE0);  // part 5 +0x18 (texture)
    // 257 x 8 bytes: one, then 64 unrolled groups of four (the original's load / store order within a group
    // differs, which only matters if the two areas overlap).
    for (u32 i = 0; i < 257; i++) {
        mem_w32(dst + 0, mem_u32(src + 0));
        mem_w32(dst + 4, mem_u32(src + 4));
        src += 8;
        dst += 8;
    }
}
}  // namespace wt
