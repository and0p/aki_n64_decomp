// vp_main_arena_fx.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_arena_fx.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x8001E718: builds the twelve flare sprites, unless the ring variant (s16 0x800869D2) is 2, which only
// clears the built flag 0x800812E0. Otherwise 0x800812E0 = 1 and for each sprite i: node_sprite_init kind 5 at the
// origin (node 0x800805F0 + 220 i, part 0x80081040 + 52 i), mesh file 1564 + i (no chain), texture_load with
// palette 0x80047B00[i] + 1 / 0x80047B00[i]; the part's +24 display list overwritten with SETOTHERMODE_L render
// mode 0x00504240, SETOTHERMODE_H cycle type 1-cycle and a G_DL call to 0x80047B18; the node record's +0 = 0 and
// +36 = -3000.0; 0x800812B0[i] = the first vertex's y; every vertex's y set to its z and its z to 0; hidden
// (node +24 = 0x80). Then each record's +12 / +16 / +20 = 0 and node_tree_update(0x800805F0).
// No Mercy: flare_sprites_build (0x8001EB18). The ring-variant-2 early out (flag cleared, nothing built) is new;
// the texture goes through texture_load (0x8000C4F0, No Mercy's texture_load 0x8000C8CC) where No Mercy calls
// texture_load_bind; mesh files 1564-1575 (No Mercy 1959-1970); all addresses differ.
void flare_sprites_build() {
    if (mem_s16(0x800869D2) == 2) {  // the ring variant (vp_main_arena.cpp)
        mem_w32(0x800812E0, 0);      // the flares-built flag (No Mercy 0x80077EC0)
        return;
    }
    mem_w32(0x800812E0, 1);
    for (u32 i = 0; i < 12; i++) {
        const u32 node = 0x800805F0 + 220 * i;  // the flare render nodes (No Mercy 0x800771D0)
        const u32 part = 0x80081040 + 52 * i;   // their part records (No Mercy 0x80077C20)
        node_sprite_init(node, part, 5, 0.0f, 0.0f, 0.0f);
        node_setup_part(node, part, 0, (s16)(0x61C + i), 0, 0, 0);
        const u16 pal = mem_u16(0x80047B00 + 2 * i);  // u16 per flare: the palette file (No Mercy 0x80050860)
        texture_load(part, (s16)(pal + 1), (s16)pal);
        const u32 dl = mem_u32(part + 24);
        mem_w32(dl + 0, 0xE200001C);   // G_SETOTHERMODE_L: render mode (shift 3, 29 bits)
        mem_w32(dl + 4, 0x00504240);
        mem_w32(dl + 8, 0xE3000A01);   // G_SETOTHERMODE_H: cycle type (shift 20, 2 bits) = 1-cycle
        mem_w32(dl + 12, 0);
        mem_w32(dl + 16, 0xDE000000);  // G_DL (push)
        mem_w32(dl + 20, 0x00047B18);  // the physical address of the display list 0x80047B18 (No Mercy 0x80050878)
        mem_w32(mem_u32(node + 20) + 0, 0);
        mem_wf32(mem_u32(node + 20) + 36, -3000.0f);  // 0xC53B8000 (the asm note's -2992.0 is wrong)
        u32 v = mem_u32(part + 20);
        mem_wf32(0x800812B0 + 4 * i, (f32)(s32)mem_s16(v + 2));  // first vertex y (No Mercy 0x80077E90)
        if (mem_s8(part + 2) != 0) {
            // sltu against the sign-extended count, re-read each pass.
            for (u32 j = 0; j < (u32)(s32)mem_s8(part + 2); j++) {
                const u16 z = mem_u16(v + 4);
                mem_w16(v + 4, 0);
                mem_w16(v + 2, z);
                v += 16;
            }
        }
        mem_w8(node + 24, 128);
    }
    for (u32 i = 0; i < 12; i++) {
        const u32 rec = mem_u32(0x800805F0 + 220 * i + 20);
        mem_w32(rec + 12, 0);
        mem_w32(rec + 16, 0);
        mem_w32(rec + 20, 0);
    }
    node_tree_update(0x800805F0);
}

}  // namespace vpw2
