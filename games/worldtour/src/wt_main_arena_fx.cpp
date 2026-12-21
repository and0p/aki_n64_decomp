// wt_main_arena_fx.cpp: see README.md. Checked against the machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x800916D4: frees the arena: the scene nodes' buffers (0x800EB810 nodes), the ring list (when the arena has
// one), the 2-part list and the crowd lists.
// Revenge: crowd_fx_free (0x8000EDE0). Not decompiled in games/revenge/src; decompiled from the asm alone.
void arena_free() {
    for (s32 i = 0; i < mem_s16(A_ARENA_NODE_COUNT); i++)  // the count is reread every pass
        node_buffers_free(A_ARENA_NODES + (u32)i * 220, A_ARENA_PARTS + (u32)i * 40);
    if (mem_u32(A_RING_PALETTE_LISTS + 4 * (s32)mem_s16(A_ARENA)) != 0) {  // the arena has a ring list
        scenery_object_free(A_RING_LIST_PARTS, mem_u32(A_RING_LIST), 5);
        mem_w32(A_RING_LIST, 0);
    }
    scenery_object_free(A_SIDE_LIST_PARTS, mem_u32(A_SIDE_LIST), 2);
    mem_w32(A_SIDE_LIST, 0);
    crowd_lists_free();
}
}  // namespace wt
