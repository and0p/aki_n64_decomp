// rv_main_arena_fx.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_arena_fx.cpp; checked against the
// machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x8000EDE0: frees the arena's nodes: node_buffers_free on each of the 0x80059D80 nodes at 0x80057030 (220
// bytes) with its part at 0x800583F8 (44 bytes); when the arena's table word 0x80036C74[arena 0x80059D82] is
// non-zero, scenery_object_free on the 6 entries at 0x800587F0 (list 0x800587EC); the 3 at 0x80058900 (0x800588F8) and
// the 3 at 0x80058988 (0x80058984), each list word then cleared; then arena_crowd_free.
// No Mercy: crowd_fx_free (0x8001E3A8). Different function: this is World Tour's arena_free (the earlier pairing);
// No Mercy's frees four panels and six group nodes behind a built flag.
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

}  // namespace revenge
