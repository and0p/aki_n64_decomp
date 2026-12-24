// rv_main_arena_fx.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_arena_fx.cpp; checked
// against the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x8000EDE0: frees the arena's nodes: node_buffers_free on each of the 0x80059D80 nodes at 0x80057030 (220
// bytes) with its part at 0x800583F8 (44 bytes); when the arena's table word 0x80036C74[arena 0x80059D82] is
// non-zero, scenery_object_free on the 6 entries at 0x800587F0 (list 0x800587EC); the 3 at 0x80058900 (0x800588F8) and
// the 3 at 0x80058988 (0x80058984), each list word then cleared; then arena_crowd_free.
// No Mercy: ring_free (0x8001C484). The same loop over the ring nodes, then other objects: no prize or cage objects,
// and the crowd's lists in place of its backdrop, prop, ringside and glare frees. World Tour: arena_free (0x800916D4).
void ring_free() {
    // 0x80059D80: s16, the arena node count (re-read each pass, compared unsigned)
    if (mem_s16(0x80059D80) != 0) {
        u32 i = 0;
        u32 node = 0x80057030;
        u32 part = 0x800583F8;
        do {
            node_buffers_free(node, part);
            part += 44;
            i++;
            node += 220;
        } while (i < (u32)(s32)mem_s16(0x80059D80));
    }
    // 0x80036C74: u32 per arena (0x80059D82: s16, the arena)
    if (mem_u32(0x80036C74 + (u32)((s32)mem_s16(0x80059D82) * 4)) != 0) {
        scenery_object_free(0x800587F0, mem_u32(0x800587EC), 6);
        mem_w32(0x800587EC, 0);
    }
    scenery_object_free(0x80058900, mem_u32(0x800588F8), 3);
    mem_w32(0x800588F8, 0);
    scenery_object_free(0x80058988, mem_u32(0x80058984), 3);
    mem_w32(0x80058984, 0);
    arena_crowd_free();
}

// N64 0x8000EDC4: animates the crowd: calls arena_crowd_swap (which binds the crowd nodes' models, alternating the
// two palette sets each call). match_draw calls it every 16th drawn frame.
void crowd_animate() {
    arena_crowd_swap();
}

// N64 0x8000EF90: builds the arena's crowd: six scenery objects (the arena's stage pair from the per-arena tables
// 0x80036CB4 / 0x80036CCC / 0x80036CE4 with count s8 0x80036CAC, both into their record and handle; then the
// shared stands from 0x80036768 (19 parts, palettes 0x80036790 / 0x800367B8) and 0x80036750 (3 parts, palettes
// 0x80036758 / 0x80036760)), and eight render nodes at 0x80056950 under node 0.
// - Nodes 1-4: kind 0, bound to the first stands object (node 4: the arena's first object), added to the draw
//   list, display record +36 = 3000, turned (k & 3) x 90 degrees about y.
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
        mem_wf32(mem_u32(node + 20) + 36, 3000.0f);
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

// N64 0x8000F314: swaps the two sets of arena node pointers: node 4 of the arena node array 0x80056950 (220-byte
// nodes) takes the list 0x80058A0C or 0x80058F90, nodes 1-3 take 0x80059520 or 0x80059898, nodes 5-7 take
// 0x80059C10 or 0x80059CC8, chosen by the flag 0x80036D0A, which is then toggled.
void arena_crowd_swap() {
    const u32 nodes = 0x80056950u;  // arena render nodes, 220 bytes each
    u32 set_a, set_b;
    if (mem_u8(0x80036D0A) != 0) {  // u8: which arena list set is shown
        node_buffer_set(nodes + 880, mem_u32(0x80058A0C));
        set_a = mem_u32(0x80059520);
        set_b = mem_u32(0x80059C10);
    } else {
        node_buffer_set(nodes + 880, mem_u32(0x80058F90));
        set_a = mem_u32(0x80059898);
        set_b = mem_u32(0x80059CC8);
    }
    for (u32 k = 1; k < 4; k++)
        node_buffer_set(nodes + 220 * k, set_a);
    for (u32 k = 5; k < 8; k++)
        node_buffer_set(nodes + 220 * k, set_b);
    mem_w8(0x80036D0A, (u8)(mem_u8(0x80036D0A) ^ 1));
}

// N64 0x8000F408: frees the six arena node lists (their shared textures) through scenery_object_free and clears their
// pointers. The first two lists' counts come from the byte table 0x80036CAC indexed by the arena (0x80059D82),
// read again for the second call; the others have 19, 19, 3 and 3 entries.
void arena_crowd_free() {
    scenery_object_free(0x80058A10u, mem_u32(0x80058A0C), (s16)mem_s8(0x80036CACu + (u32)(s32)mem_s16(0x80059D82)));
    scenery_object_free(0x80058FA0u, mem_u32(0x80058F90), (s16)mem_s8(0x80036CACu + (u32)(s32)mem_s16(0x80059D82)));
    scenery_object_free(0x80059528u, mem_u32(0x80059520), 19);
    scenery_object_free(0x800598A0u, mem_u32(0x80059898), 19);
    scenery_object_free(0x80059C18u, mem_u32(0x80059C10), 3);
    scenery_object_free(0x80059CD0u, mem_u32(0x80059CC8), 3);
    mem_w32(0x80058A0C, 0);
    mem_w32(0x80058F90, 0);
    mem_w32(0x80059520, 0);
    mem_w32(0x80059898, 0);
    mem_w32(0x80059C10, 0);
    mem_w32(0x80059CC8, 0);
}
}  // namespace revenge
