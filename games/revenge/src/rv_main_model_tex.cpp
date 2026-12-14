// rv_main_model_tex.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_model_tex.cpp; checked against the
// machine code only.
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
// No Mercy: arena_build (0x8001B220) by name only; the code matches No Mercy's ring_build (0x8001B548) in shape
// (scenery objects, node 0 kind 6, 4 sides x 3 kind-3 parts turned 90 degrees each), not ring_build.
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

}  // namespace revenge
