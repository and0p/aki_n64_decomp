// wm_main_arena_fx.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_arena_fx.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x8001D8D0: builds twelve hidden sprite nodes at 0x800748C0 (part records 0x80075310): for each i,
// node_sprite_init kind 5 at the origin, mesh file 1449 + i (no chain), texture 0x80047BBC[i] + 1 / palette
// 0x80047BBC[i]; the part's +24 display list overwritten with SETOTHERMODE_L render mode 0x00504240, SETOTHERMODE_H
// 1-cycle and a G_DL call to 0x80047BD8; the record's +0 = 0 and +36 = -2992.0; 0x80075580[i] = the first vertex's
// y; every vertex's y set to its z and its z to 0; hidden (+24 = 0x80). Then each record's +12 / +16 / +20 = 0 and
// node_tree_update(0x800748C0).
// No Mercy: flare_sprites_build (0x8001EB18). No built flag is set (No Mercy's 0x80077EC0 = 1); the record's +36 is
// -2992.0 (No Mercy -3000.0); mesh files from 1449 (No Mercy 1959).
void flare_sprites_build() {
    for (u32 i = 0; i < 12; i++) {
        const u32 node = 0x800748C0 + 220u * i;  // No Mercy's A_FLARE_SPRITES
        const u32 part = 0x80075310 + 52u * i;   // No Mercy's A_FLARE_PARTS
        node_sprite_init(node, part, 5, 0.0f, 0.0f, 0.0f);
        node_setup_part(node, part, 0, (s16)(0x05A9 + i), 0, 0, 0);
        const u16 tex = mem_u16(0x80047BBC + 2u * i);  // u16[12]: texture files (No Mercy's A_FLARE_TEX)
        texture_load_bind(part, (s16)(tex + 1), (s16)tex);
        const u32 dl = mem_u32(part + 24);
        mem_w32(dl + 0, 0xE200001C);   // G_SETOTHERMODE_L: render mode
        mem_w32(dl + 4, 0x00504240);
        mem_w32(dl + 8, 0xE3000A01);   // G_SETOTHERMODE_H: cycle type = 1-cycle
        mem_w32(dl + 12, 0);
        mem_w32(dl + 16, 0xDE000000);  // G_DL (push)
        mem_w32(dl + 20, 0x00047BD8);  // physical address of the list at 0x80047BD8
        mem_w32(mem_u32(node + 20) + 0, 0);
        mem_wf32(mem_u32(node + 20) + 36, -2992.0f);  // 0xC53B8000
        u32 v = mem_u32(part + 20);
        mem_wf32(0x80075580 + 4u * i, (f32)(s32)mem_s16(v + 2));  // f32[12]: first vertex y (No Mercy's A_FLARE_Y)
        if (mem_s8(part + 2) != 0) {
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
        const u32 node = 0x800748C0 + 220u * i;
        mem_w32(mem_u32(node + 20) + 12, 0);
        mem_w32(mem_u32(node + 20) + 16, 0);
        mem_w32(mem_u32(node + 20) + 20, 0);
    }
    node_tree_update(0x800748C0);
}

}  // namespace wm2000
