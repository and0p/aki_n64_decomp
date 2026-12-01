// Main segment 0x8001C62C-0x8001DA6C: ring-arena scenery. Switching the ring arena (the ring's models, the cage and
// the ladder by g_match_type), the backdrop node tree under 0x80077ED0 (built, palette-swapped on a frame counter,
// freed, rebuilt for another arena) and the single prop node under 0x8007B6E0. Static port from the asm, not yet run
// against a recording; nothing calls these yet.
#include "nm_funcs.h"
#include "nm_main_scenery.h"
#include "nm_main_arena_fx.h"
#include "nm_main_boot.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_mesh_tex.h"
#include "nm_main_model_tex.h"
#include "nm_main_texdl.h"
#include "nm_main_textures.h"

namespace nm {

namespace {

enum : u32 {
    NODE_SIZE = 220,   // render node (node_init): +0 parent, +4 child, +8 next, +16 dl, +20 display record,
                       // +24 u8 draw mode (0x80 hidden), +28 local matrix
    PART_SIZE = 52,    // mesh part record (scenery_object / node_setup_part)
    NODE_NEXT = 8,
    NODE_REC = 20,
    NODE_MODE = 24,
    REC_BIAS = 36,     // display record f32 depth bias (shadows_update's sort key, nm_main_scene.cpp)

    // The ring's render nodes: 25 of them chained by +8 from 0x800785B0 (3 objects, 10 parts, 4 x 3 parts).
    A_RING_NODES = 0x800785B0,
    A_SCENERY_PARTS = 0x80079BCC,   // 22 part records for the 10 + 12 single-part nodes (0x80079B30 + 3 records)
    A_RING_A_DL = 0x8007A044,    // u32: display list of object A (1 part at 0x8007A048)
    A_RING_A = 0x8007A048,
    A_RING_B_DL = 0x8007A07C,    // u32: object B (8 parts at 0x8007A080)
    A_RING_B = 0x8007A080,
    A_RING_C_DL = 0x8007A220,    // u32: object C (2 parts at 0x8007A228)
    A_RING_C = 0x8007A228,
    A_LADDER_NODE = 0x8007A290,  // the ladder-match object's node (g_match_type 0x100000)
    A_LADDER_DL = 0x8007A36C,    // u32
    A_LADDER = 0x8007A370,       // 1 part
    A_CAGE_NODES = 0x8007A3B0,   // 7 cage part nodes (g_match_type 0x10000), chained by +8
    A_CAGE_PARTS = 0x8007A9B8,   // their 7 part records
    A_CAGE_NODE = 0x8007AB28,    // the cage object's node
    A_CAGE_DL = 0x8007AC04,      // u32
    A_CAGE = 0x8007AC08,         // 1 part

    // File / palette id tables (ROM data, u16 unless noted).
    T_A_FILES = 0x80050040,      // {1373, 0}; cage 0x80050044 {1388, 0}; palettes 0x80050048 {2053, 0}
    T_A_FILES_CAGE = 0x80050044,
    T_A_PALS = 0x80050048,
    T_C_FILES = 0x80050064,      // {1371, 1372}; cage 0x80050068 {1386, 1387}; palettes 0x8005006C {2049, 2051}
    T_C_FILES_CAGE = 0x80050068,
    T_C_PALS = 0x8005006C,
    T_RING10_FILES = 0x80050070, // s16[10] 1358-1367
    T_RING10_PALS = 0x80050084,  // u16[10] all 2045 (texture pal + 1, palette pal)
    T_LADDER_FILES = 0x80050098, // {1368, 0}
    T_LADDER_PALS = 0x8005009C,  // {2047, 0}
    T_RING3_FILES = 0x800500A0,  // s16[3] {1355, 1356, 1357}; cage 0x800500A8 {1385, 1356, 1357}
    T_RING3_FILES_CAGE = 0x800500A8,
    T_RING3_PALS = 0x800500B0,   // u16[3] {2039, 2041, 2043}
    T_CAGE7_FILES = 0x80050338,  // s16[7] 1263-1269
    T_CAGE7_PALS = 0x8005034C,   // u16[7] all 2037
    T_CAGE_FILES = 0x80050348,   // {1262, 0}
    T_CAGE_PALS = 0x8005035C,    // {2037, 0}
    T_B_FILES = 0x800507B4,      // u16[8] 1381-1384, 1379, 1380, 1377, 1378; cage 0x800507C4 1393-1396, 1391, 1392,
    T_B_FILES_CAGE = 0x800507C4, //   1389, 1390
    T_B_PALS = 0x800507D4,       // u32 per arena: its palette id table for object B

    // The backdrop: a root node and 7 children chained by +8 (parent +0 = root).
    A_BD_ROOT = 0x80077ED0,
    A_BD_N1 = 0x80077FAC,        // common object (15 parts), bias 20000
    A_BD_N2 = 0x80078088,        // per-arena object, bias 40000
    A_BD_N3 = 0x80078164,        // per-arena 5-part object at y 330, bias 500
    A_BD_N4 = 0x80078240,        // two-frame object D (3 parts), bias 2500
    A_BD_N5 = 0x8007831C,        // two-frame object E (9 parts), bias 2000
    A_BD_N6 = 0x800783F8,        // two-frame object F (22 parts), bias 1500
    A_BD_N7 = 0x800784D4,        // two-frame object G (22 parts), bias 500
    A_BD5_DL = 0x8007BBAC, A_BD5 = 0x8007BBB0,      // 5 parts (node 3)
    A_BD15_DL = 0x8007BCB4, A_BD15 = 0x8007BCB8,    // 15 parts (node 1)
    A_BDA_DL = 0x8007BFC4, A_BDA = 0x8007BFC8,      // per-arena count (node 2)
    A_BDD_DL = 0x8007C098, A_BDD = 0x8007C0A0,      // u32[2] / 2 x 3 parts (156 bytes each)
    A_BDE_DL = 0x8007C1D8, A_BDE = 0x8007C1E0,      // u32[2] / 2 x 9 parts (468)
    A_BDF_DL = 0x8007C588, A_BDF = 0x8007C590,      // u32[2] / 2 x 22 parts (1144)
    A_BDG_DL = 0x8007CE80, A_BDG = 0x8007CE90,      // u32[2] / 2 x 22 parts (1144)
    T_BD5_FILES = 0x80050780,    // s16[5] {1374, 1375, 1376, 1370, 1369}
    T_BD5_PALS = 0x8005078C,     // u32 per arena: palette table
    T_BD15_FILES = 0x800500F8,   // 15 files 1336-1354
    T_BD15_PALS = 0x80050118,    // 15 palettes (2031-2035)
    T_BDA_FILES = 0x80050160,    // u32 per arena: file table
    T_BDA_PALS = 0x80050188,     // u32 per arena: palette table
    T_BDA_COUNT = 0x800501B0,    // u8 per arena: part count {2, 2, 1, 2, 4, 4, 4, 4, 4, 2}
    T_BDD_FILES = 0x800501BC,    // {1295, 1315, 1326}
    T_BDD_PALS = 0x800501D4,     // u32[2]: frame 0 {1995, 1991, 1995}, frame 1 {1997, 1993, 1997}
    T_BDE_FILES = 0x800501DC,    // 9 files 1292-1335
    T_BDE_PALS = 0x80050218,     // u32[2]
    T_BDF_FILES = 0x80050220,    // 22 files 1286-1334
    T_BDF_PALS = 0x800502A4,     // u32[2]
    T_BDG_FILES = 0x800502AC,    // 22 files 1280-1330
    T_BDG_PALS = 0x80050330,     // u32[2]

    // The prop: a root and one child at z 1500.
    A_PROP_ROOT = 0x8007B6E0,
    A_PROP_NODE = 0x8007B7BC,
    A_PROP_DL = 0x8007B898,      // u32
    A_PROP = 0x8007B8A0,         // parts (count per arena)
    T_PROP_FILES = 0x800507FC,   // u32 per arena: file table
    T_PROP_PALS = 0x80050824,    // u32 per arena: palette table
    T_PROP_COUNT = 0x8005084C,   // s16 per arena: part count {13, 12, 13, 15, 15, 11, 12, 9, 14, 14}

    A_ARENA_MAIN = 0x800A8968,   // s16: the arena (under 10 the rings)
    A_ARENA_SCENERY = 0x8007D798,  // s16: the arena the scenery was built for
    A_SCENERY_25 = 0x8007D790,   // s32: set to 25 by ring_arena_switch (unknown)
    A_SCENERY_FRAME = 0x8007D7A0,  // u32: frame counter for backdrop_animate (cleared by ring_arena_switch)
};

// The original runs mtx_rotate_y on a matrix in N64 RAM; it writes all 16 elements, so build it on the host and
// store it.
void ram_mtx_rotate_y(u32 m, f32 deg) {
    f32 t[16];
    mtx_rotate_y(t, deg);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(m + 4 * i, t[i]);
}

inline void rec_bias_set(u32 node, f32 bias) { mem_wf32(mem_u32(node + NODE_REC) + REC_BIAS, bias); }

}  // namespace

// N64 0x8001C62C: switches the ring arena to `arena` (from 0x8001B3E4 for arenas under 10). gfx_sync_reset; the
// ring nodes' first and third local matrices (0x800785CC, 0x80078784) get a zero y turn and the ring tree is updated;
// crowd_fx_reset; the prop (arena_scenery_load) and the backdrop (backdrop_rebuild) are rebuilt for `arena`. Then the ring
// tree 0x800785B0 is rebuilt, each scenery object freed and reloaded, the cage (g_match_type 0x10000) choosing other
// files:
//   node 0: object A (1 part); node 1: object B (8 parts, palettes per arena from 0x800507D4); node 2: object C
//   (2 parts); nodes 3-12: one part each (files 1358-1367); nodes 13-24: four groups of three parts (files
//   1355-1357, 1385 for the first in a cage); in a cage the third of each group is hidden (+24 bit 0x80). The last
//   node's next is cleared.
// Ladder matches (0x100000): the ladder object (1368) is (re)loaded on node 0x8007A290 with depth bias 0, else that
// node is hidden. The cage: its seven part nodes 0x8007A3B0 (1263-1269, bias 200) and the cage object 0x8007AB28
// (1262, display list patched by scenery_modes_dl) are freed and, in a cage match, reloaded and shown; otherwise each
// of the seven nodes gets node_attach_display(n, 0) (display record ensured, layer +27 = 0, record +8 = 0, record +52
// = node +16, i.e. whatever list the node still holds; nothing is cleared), goes on the draw list, is hidden (+24 =
// 0x80) and has next 0, and the cage node is hidden. Last: 0x8007D790 = 25, the
// backdrop frame counter 0x8007D7A0 = 0, and the arena stored at 0x800A8968 and 0x8007D798.
void ring_arena_switch(s16 arena) {
    gfx_sync_reset();
    ram_mtx_rotate_y(A_RING_NODES + 28, 0.0f);
    ram_mtx_rotate_y(A_RING_NODES + 2 * NODE_SIZE + 28, 0.0f);
    node_tree_update(A_RING_NODES);
    crowd_fx_reset();
    arena_scenery_load(arena);
    backdrop_rebuild(arena);

    const u32 arena4 = (u32)((s32)arena << 2);

    // Node 0: object A.
    u32 node = A_RING_NODES;
    scenery_object_free(A_RING_A, mem_u32(A_RING_A_DL), 1);
    mem_w32(A_RING_A_DL, scenery_object(A_RING_A, (g_match_type & 0x10000) ? T_A_FILES_CAGE : T_A_FILES, T_A_PALS, 1));
    node_bind_model(node, A_RING_A, mem_u32(A_RING_A_DL), 0);
    mem_w32(node + NODE_NEXT, node + NODE_SIZE);
    node += NODE_SIZE;

    // Node 1: object B, palettes per arena.
    scenery_object_free(A_RING_B, mem_u32(A_RING_B_DL), 8);
    mem_w32(A_RING_B_DL, scenery_object(A_RING_B, (g_match_type & 0x10000) ? T_B_FILES_CAGE : T_B_FILES,
                                        mem_u32(T_B_PALS + arena4), 8));
    node_bind_model(node, A_RING_B, mem_u32(A_RING_B_DL), 0);
    mem_w32(node + NODE_NEXT, node + NODE_SIZE);
    node += NODE_SIZE;

    // Node 2: object C.
    scenery_object_free(A_RING_C, mem_u32(A_RING_C_DL), 2);
    mem_w32(A_RING_C_DL, scenery_object(A_RING_C, (g_match_type & 0x10000) ? T_C_FILES_CAGE : T_C_FILES, T_C_PALS, 2));
    node_bind_model(node, A_RING_C, mem_u32(A_RING_C_DL), 0);
    mem_w32(node + NODE_NEXT, node + NODE_SIZE);
    node += NODE_SIZE;

    // Nodes 3-12: one part each, shown.
    u32 part = A_SCENERY_PARTS;
    for (u32 i = 0; i < 10; i++) {
        node_buffers_free(node, part);
        node_setup_part(node, part, 0, mem_s16(T_RING10_FILES + 2 * i), 0, 0, node + NODE_SIZE);
        const u16 pal = mem_u16(T_RING10_PALS + 2 * i);
        texture_load_bind(part, (s16)(pal + 1), (s16)pal);
        mem_w8(node + NODE_MODE, mem_u8(node + NODE_MODE) & 0x7F);
        part += PART_SIZE;
        node += NODE_SIZE;
    }

    // Nodes 13-24: four groups of three; in a cage the third of each is hidden.
    for (u32 g = 0; g < 4; g++) {
        for (u32 j = 0; j < 3; j++) {
            node_buffers_free(node, part);
            const s16 file = (g_match_type & 0x10000) ? mem_s16(T_RING3_FILES_CAGE + 2 * j) : mem_s16(T_RING3_FILES + 2 * j);
            node_setup_part(node, part, 0, file, 0, 0, node + NODE_SIZE);
            const u16 pal = mem_u16(T_RING3_PALS + 2 * j);
            texture_load_bind(part, (s16)(pal + 1), (s16)pal);
            // lhu of g_match_type's upper half & 1: bit 0x10000 (the cage).
            if ((g_match_type & 0x10000) && j == 2)
                mem_w8(node + NODE_MODE, mem_u8(node + NODE_MODE) | 0x80);
            else
                mem_w8(node + NODE_MODE, mem_u8(node + NODE_MODE) & 0x7F);
            node += NODE_SIZE;
            part += PART_SIZE;
        }
    }
    // The ladder dl is read first (8001CA1C), then the last ring node's next cleared (branch delay slot).
    const u32 ladder_dl = mem_u32(A_LADDER_DL);
    mem_w32(node - NODE_SIZE + NODE_NEXT, 0);

    // The ladder object.
    if (ladder_dl != 0) {
        scenery_object_free(A_LADDER, ladder_dl, 1);
        mem_w32(A_LADDER_DL, 0);
    }
    if (g_match_type & 0x100000) {
        const u32 dl = scenery_object(A_LADDER, T_LADDER_FILES, T_LADDER_PALS, 1);
        mem_w32(A_LADDER_DL, dl);
        node_bind_model(A_LADDER_NODE, A_LADDER, dl, 0);
        draw_list_add_unique(A_LADDER_NODE);
        mem_w32(mem_u32(A_LADDER_NODE + NODE_REC) + REC_BIAS, 0);  // f32 0.0
        mem_w32(A_LADDER_NODE + NODE_NEXT, 0);
    } else {
        mem_w32(A_LADDER_NODE + NODE_NEXT, 0);
        mem_w8(A_LADDER_NODE + NODE_MODE, 128);  // hidden
    }

    // The cage: free what is loaded.
    if (mem_u32(A_CAGE_DL) != 0) {
        for (u32 i = 0; i < 7; i++)
            node_buffers_free(A_CAGE_NODES + NODE_SIZE * i, A_CAGE_PARTS + PART_SIZE * i);
        scenery_object_free(A_CAGE, mem_u32(A_CAGE_DL), 1);
        mem_w32(A_CAGE_DL, 0);
    }

    if (g_match_type & 0x10000) {
        u32 n = A_CAGE_NODES;
        u32 p = A_CAGE_PARTS;
        for (u32 i = 0; i < 7; i++) {
            node_setup_part(n, p, 0, mem_s16(T_CAGE7_FILES + 2 * i), 0, 0, n + NODE_SIZE);
            const u16 pal = mem_u16(T_CAGE7_PALS + 2 * i);
            texture_load_bind(p, (s16)(pal + 1), (s16)pal);
            draw_list_add_unique(n);
            rec_bias_set(n, 200.0f);
            p += PART_SIZE;
            n += NODE_SIZE;
        }
        mem_w32(n - NODE_SIZE + NODE_NEXT, 0);
        const u32 dl = scenery_object(A_CAGE, T_CAGE_FILES, T_CAGE_PALS, 1);
        mem_w32(A_CAGE_DL, dl);
        scenery_modes_dl(dl);
        node_bind_model(A_CAGE_NODE, A_CAGE, mem_u32(A_CAGE_DL), 0);
        draw_list_add_unique(A_CAGE_NODE);
        mem_w32(A_CAGE_NODE + NODE_NEXT, 0);
        mem_w8(A_CAGE_NODE + NODE_MODE, mem_u8(A_CAGE_NODE + NODE_MODE) & 0x7F);
        node_tree_update(A_CAGE_NODES);
        node_tree_update(A_CAGE_NODE);
    } else {
        u32 n = A_CAGE_NODES;
        for (u32 i = 0; i < 7; i++) {
            node_attach_display(n, 0);
            draw_list_add_unique(n);
            mem_w8(n + NODE_MODE, 128);  // hidden
            mem_w32(n + NODE_NEXT, 0);
            n += NODE_SIZE;
        }
        mem_w32(A_CAGE_NODE + NODE_NEXT, 0);
        mem_w8(A_CAGE_NODE + NODE_MODE, mem_u8(A_CAGE_NODE + NODE_MODE) | 0x80);
    }

    mem_w32(A_SCENERY_25, 25);
    mem_w32(A_SCENERY_FRAME, 0);
    mem_w16(A_ARENA_MAIN, (u16)arena);
    mem_w16(A_ARENA_SCENERY, (u16)arena);
}

// N64 0x8001CD34: builds the backdrop for the arena in 0x8007D798 (from the ring-arena build 0x8001B548). Loads
// its scenery objects: 5 parts at 0x8007BBB0 (files 0x80050780, palettes per arena), 15 common parts at 0x8007BCB8,
// the per-arena object at 0x8007BFC8 (files, palettes and count from 0x80050160 / 0x80050188 / 0x800501B0), and for
// each of two frames k the objects D (3 parts), E (9), F (22) and G (22) with frame k's palettes (display lists in
// 0x8007C098 / 0x8007C1D8 / 0x8007C588 / 0x8007CE80 [k]). Then the tree: root 0x80077ED0 (node_init at the origin)
// with seven children chained by +8, each node_init'd, bound to frame 0 of its object, put on the draw list, given a
// depth bias (display record +36) and the root as parent: common 20000, per-arena 40000, the 5-part object (at y
// 330) 500, D 2500, E 2000, F 1500, G 500. node_tree_update(root).
void backdrop_build() {
    s32 arena = mem_s16(A_ARENA_SCENERY);
    mem_w32(A_BD5_DL, scenery_object(A_BD5, T_BD5_FILES, mem_u32(T_BD5_PALS + ((u32)arena << 2)), 5));
    mem_w32(A_BD15_DL, scenery_object(A_BD15, T_BD15_FILES, T_BD15_PALS, 15));
    arena = mem_s16(A_ARENA_SCENERY);
    mem_w32(A_BDA_DL, scenery_object(A_BDA, mem_u32(T_BDA_FILES + ((u32)arena << 2)),
                                     mem_u32(T_BDA_PALS + ((u32)arena << 2)), (s16)mem_u8(T_BDA_COUNT + (u32)arena)));
    for (u32 k = 0; k < 2; k++) {
        mem_w32(A_BDD_DL + 4 * k, scenery_object(A_BDD + 156 * k, T_BDD_FILES, mem_u32(T_BDD_PALS + 4 * k), 3));
        mem_w32(A_BDE_DL + 4 * k, scenery_object(A_BDE + 468 * k, T_BDE_FILES, mem_u32(T_BDE_PALS + 4 * k), 9));
        mem_w32(A_BDF_DL + 4 * k, scenery_object(A_BDF + 1144 * k, T_BDF_FILES, mem_u32(T_BDF_PALS + 4 * k), 22));
        mem_w32(A_BDG_DL + 4 * k, scenery_object(A_BDG + 1144 * k, T_BDG_FILES, mem_u32(T_BDG_PALS + 4 * k), 22));
    }

    node_init(A_BD_ROOT, 0, 0.0f, 0.0f, 0.0f);
    mem_w32(A_BD_ROOT + 4, A_BD_N1);  // root's child

    // Each child: bound, drawn, biased, linked to the next (the last: 0) with the root as parent.
    node_init(A_BD_N1, 0, 0.0f, 0.0f, 0.0f);
    node_bind_model(A_BD_N1, A_BD15, mem_u32(A_BD15_DL), 0);
    draw_list_add_unique(A_BD_N1);
    rec_bias_set(A_BD_N1, 20000.0f);  // 0x469C4000
    mem_w32(A_BD_N1 + NODE_NEXT, A_BD_N2);
    mem_w32(A_BD_N1 + 0, A_BD_ROOT);

    node_init(A_BD_N2, 0, 0.0f, 0.0f, 0.0f);
    node_bind_model(A_BD_N2, A_BDA, mem_u32(A_BDA_DL), 0);
    draw_list_add_unique(A_BD_N2);
    rec_bias_set(A_BD_N2, 40000.0f);  // 0x471C4000
    mem_w32(A_BD_N2 + NODE_NEXT, A_BD_N3);
    mem_w32(A_BD_N2 + 0, A_BD_ROOT);

    node_init(A_BD_N3, 0, 0.0f, 330.0f, 0.0f);
    node_bind_model(A_BD_N3, A_BD5, mem_u32(A_BD5_DL), 0);
    draw_list_add_unique(A_BD_N3);
    rec_bias_set(A_BD_N3, 500.0f);
    mem_w32(A_BD_N3 + NODE_NEXT, A_BD_N4);
    mem_w32(A_BD_N3 + 0, A_BD_ROOT);

    node_init(A_BD_N4, 0, 0.0f, 0.0f, 0.0f);
    node_bind_model(A_BD_N4, A_BDD, mem_u32(A_BDD_DL), 0);
    draw_list_add_unique(A_BD_N4);
    rec_bias_set(A_BD_N4, 2500.0f);  // 0x451C4000
    mem_w32(A_BD_N4 + NODE_NEXT, A_BD_N5);
    mem_w32(A_BD_N4 + 0, A_BD_ROOT);

    node_init(A_BD_N5, 0, 0.0f, 0.0f, 0.0f);
    node_bind_model(A_BD_N5, A_BDE, mem_u32(A_BDE_DL), 0);
    draw_list_add_unique(A_BD_N5);
    rec_bias_set(A_BD_N5, 2000.0f);
    mem_w32(A_BD_N5 + NODE_NEXT, A_BD_N6);
    mem_w32(A_BD_N5 + 0, A_BD_ROOT);

    node_init(A_BD_N6, 0, 0.0f, 0.0f, 0.0f);
    node_bind_model(A_BD_N6, A_BDF, mem_u32(A_BDF_DL), 0);
    draw_list_add_unique(A_BD_N6);
    rec_bias_set(A_BD_N6, 1500.0f);  // 0x44BB8000
    mem_w32(A_BD_N6 + NODE_NEXT, A_BD_N7);
    mem_w32(A_BD_N6 + 0, A_BD_ROOT);

    node_init(A_BD_N7, 0, 0.0f, 0.0f, 0.0f);
    node_bind_model(A_BD_N7, A_BDG, mem_u32(A_BDG_DL), 0);
    draw_list_add_unique(A_BD_N7);
    rec_bias_set(A_BD_N7, 500.0f);
    mem_w32(A_BD_N7 + NODE_NEXT, 0);
    mem_w32(A_BD_N7 + 0, A_BD_ROOT);

    node_tree_update(A_BD_ROOT);
}

// N64 0x8001D21C: the backdrop's two-frame palette animation (each frame from 0x8001BDDC). With the counter c
// (0x8007D7A0, unsigned): object D flips to frame (c / 15) & 1 when c % 15 == 0, E to (c / 12) & 1 when c % 12 == 0,
// F to (c / 10) & 1 when c % 10 == 0, G to (c / 8) & 1 when c % 8 == 0 (node_buffer_set: node +16 = that frame's
// display list). Then node_tree_update(root 0x80077ED0).
void backdrop_animate() {
    u32 c = mem_u32(A_SCENERY_FRAME);
    if (c == (c / 15) * 15)
        node_buffer_set(A_BD_N4, mem_u32(A_BDD_DL + (((c / 15) & 1) << 2)));
    c = mem_u32(A_SCENERY_FRAME);
    if (c == (c / 12) * 12) {
        node_buffer_set(A_BD_N5, mem_u32(A_BDE_DL + (((c / 12) & 1) << 2)));
        c = mem_u32(A_SCENERY_FRAME);
    }
    if (c == (c / 10) * 10)
        node_buffer_set(A_BD_N6, mem_u32(A_BDF_DL + (((c / 10) & 1) << 2)));
    c = mem_u32(A_SCENERY_FRAME);
    if ((c & 7) == 0)
        node_buffer_set(A_BD_N7, mem_u32(A_BDG_DL + ((c >> 1) & 4)));
    node_tree_update(A_BD_N7 - 1540);  // 0x80077ED0, the root
}

// N64 0x8001D354: frees the backdrop's scenery objects (from the ring-arena teardown 0x8001C484): the 5-part, the
// 15-part and the per-arena object (count by 0x8007D798), then both frames of D, E, F and G; each display-list
// word is cleared after its free.
void backdrop_free() {
    scenery_object_free(A_BD5, mem_u32(A_BD5_DL), 5);
    mem_w32(A_BD5_DL, 0);
    scenery_object_free(A_BD15, mem_u32(A_BD15_DL), 15);
    mem_w32(A_BD15_DL, 0);
    const s32 arena = mem_s16(A_ARENA_SCENERY);
    scenery_object_free(A_BDA, mem_u32(A_BDA_DL), (s16)mem_u8(T_BDA_COUNT + (u32)arena));
    mem_w32(A_BDA_DL, 0);
    for (u32 k = 0; k < 2; k++) {
        scenery_object_free(A_BDD + 156 * k, mem_u32(A_BDD_DL + 4 * k), 3);
        mem_w32(A_BDD_DL + 4 * k, 0);
        scenery_object_free(A_BDE + 468 * k, mem_u32(A_BDE_DL + 4 * k), 9);
        mem_w32(A_BDE_DL + 4 * k, 0);
        scenery_object_free(A_BDF + 1144 * k, mem_u32(A_BDF_DL + 4 * k), 22);
        mem_w32(A_BDF_DL + 4 * k, 0);
        scenery_object_free(A_BDG + 1144 * k, mem_u32(A_BDG_DL + 4 * k), 22);
        mem_w32(A_BDG_DL + 4 * k, 0);
    }
}

// N64 0x8001D4D4: reloads the backdrop for `arena` (from ring_arena_switch; 0x8007D798 still holds the old arena,
// used for the per-arena object's free count). Each object is freed and loaded again, the same files as
// backdrop_build but by `arena`, and its node rebound to it (frame 0 for D-G) and relinked (next, parent = root
// 0x80077ED0; the last next 0). No node_init, draw list or depth bias here. node_tree_update(root).
void backdrop_rebuild(s16 arena) {
    u32 dl;
    scenery_object_free(A_BD15, mem_u32(A_BD15_DL), 15);
    dl = scenery_object(A_BD15, T_BD15_FILES, T_BD15_PALS, 15);
    mem_w32(A_BD15_DL, dl);
    node_bind_model(A_BD_N1, A_BD15, dl, 0);
    const s32 old = mem_s16(A_ARENA_SCENERY);
    mem_w32(A_BD_N1 + NODE_NEXT, A_BD_N2);
    mem_w32(A_BD_N1 + 0, A_BD_ROOT);

    scenery_object_free(A_BDA, mem_u32(A_BDA_DL), (s16)mem_u8(T_BDA_COUNT + (u32)old));
    const u32 a = (u32)(s32)arena;
    dl = scenery_object(A_BDA, mem_u32(T_BDA_FILES + (a << 2)), mem_u32(T_BDA_PALS + (a << 2)),
                        (s16)mem_u8(T_BDA_COUNT + a));
    mem_w32(A_BDA_DL, dl);
    node_bind_model(A_BD_N2, A_BDA, dl, 0);
    mem_w32(A_BD_N2 + NODE_NEXT, A_BD_N3);
    mem_w32(A_BD_N2 + 0, A_BD_ROOT);

    scenery_object_free(A_BD5, mem_u32(A_BD5_DL), 5);
    dl = scenery_object(A_BD5, T_BD5_FILES, mem_u32(T_BD5_PALS + (a << 2)), 5);
    mem_w32(A_BD5_DL, dl);
    node_bind_model(A_BD_N3, A_BD5, dl, 0);
    mem_w32(A_BD_N3 + NODE_NEXT, A_BD_N4);
    mem_w32(A_BD_N3 + 0, A_BD_ROOT);

    for (u32 k = 0; k < 2; k++) {
        scenery_object_free(A_BDD + 156 * k, mem_u32(A_BDD_DL + 4 * k), 3);
        mem_w32(A_BDD_DL + 4 * k, scenery_object(A_BDD + 156 * k, T_BDD_FILES, mem_u32(T_BDD_PALS + 4 * k), 3));
    }
    node_bind_model(A_BD_N4, A_BDD, mem_u32(A_BDD_DL), 0);
    mem_w32(A_BD_N4 + NODE_NEXT, A_BD_N5);
    mem_w32(A_BD_N4 + 0, A_BD_ROOT);

    for (u32 k = 0; k < 2; k++) {
        scenery_object_free(A_BDE + 468 * k, mem_u32(A_BDE_DL + 4 * k), 9);
        mem_w32(A_BDE_DL + 4 * k, scenery_object(A_BDE + 468 * k, T_BDE_FILES, mem_u32(T_BDE_PALS + 4 * k), 9));
    }
    node_bind_model(A_BD_N5, A_BDE, mem_u32(A_BDE_DL), 0);
    mem_w32(A_BD_N5 + NODE_NEXT, A_BD_N6);
    mem_w32(A_BD_N5 + 0, A_BD_ROOT);

    for (u32 k = 0; k < 2; k++) {
        scenery_object_free(A_BDF + 1144 * k, mem_u32(A_BDF_DL + 4 * k), 22);
        mem_w32(A_BDF_DL + 4 * k, scenery_object(A_BDF + 1144 * k, T_BDF_FILES, mem_u32(T_BDF_PALS + 4 * k), 22));
    }
    node_bind_model(A_BD_N6, A_BDF, mem_u32(A_BDF_DL), 0);
    mem_w32(A_BD_N6 + NODE_NEXT, A_BD_N7);
    mem_w32(A_BD_N6 + 0, A_BD_ROOT);

    for (u32 k = 0; k < 2; k++) {
        scenery_object_free(A_BDG + 1144 * k, mem_u32(A_BDG_DL + 4 * k), 22);
        mem_w32(A_BDG_DL + 4 * k, scenery_object(A_BDG + 1144 * k, T_BDG_FILES, mem_u32(T_BDG_PALS + 4 * k), 22));
    }
    node_bind_model(A_BD_N7, A_BDG, mem_u32(A_BDG_DL), 0);
    mem_w32(A_BD_N7 + NODE_NEXT, 0);
    mem_w32(A_BD_N7 + 0, A_BD_ROOT);

    node_tree_update(A_BD_ROOT);
}

// N64 0x8001D8EC: builds the arena prop for the arena in 0x8007D798 (from 0x8001B548): its parts at 0x8007B8A0
// (files, palettes and s16 count per arena from 0x800507FC / 0x80050824 / 0x8005084C); root 0x8007B6E0 at the
// origin with one child 0x8007B7BC at z 1500, bound to it, drawn with depth bias 10000, next 0, parent the root.
// node_tree_update(root).
void arena_prop_build() {
    const u32 a = (u32)(s32)mem_s16(A_ARENA_SCENERY);
    mem_w32(A_PROP_DL, scenery_object(A_PROP, mem_u32(T_PROP_FILES + (a << 2)), mem_u32(T_PROP_PALS + (a << 2)),
                                      mem_s16(T_PROP_COUNT + (a << 1))));
    node_init(A_PROP_ROOT, 0, 0.0f, 0.0f, 0.0f);
    mem_w32(A_PROP_ROOT + 4, A_PROP_NODE);
    node_init(A_PROP_NODE, 0, 0.0f, 0.0f, 1500.0f);  // 0x44BB8000
    node_bind_model(A_PROP_NODE, A_PROP, mem_u32(A_PROP_DL), 0);
    draw_list_add_unique(A_PROP_NODE);
    rec_bias_set(A_PROP_NODE, 10000.0f);  // 0x461C4000
    mem_w32(A_PROP_NODE + NODE_NEXT, 0);
    mem_w32(A_PROP_NODE + 0, A_PROP_ROOT);
    node_tree_update(A_PROP_ROOT);
}

// N64 0x8001DA04: node_tree_update on the prop's root 0x8007B6E0 (each frame from 0x8001BDDC).
void arena_prop_update() {
    node_tree_update(A_PROP_ROOT);
}

// N64 0x8001DA24: frees the arena prop (count by the arena in 0x8007D798) and clears its display-list word.
void arena_prop_free() {
    const u32 a = (u32)(s32)mem_s16(A_ARENA_SCENERY);
    scenery_object_free(A_PROP, mem_u32(A_PROP_DL), mem_s16(T_PROP_COUNT + (a << 1)));
    mem_w32(A_PROP_DL, 0);
}

}  // namespace nm
