// wm_main_object_models.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_object_models.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x80020460: builds the match's object models (called once at match start). In order:
//  - 21 object models, one per object type 0-20 (scenery_object, display lists to the slots 0x8007D840-0x8007D890), unconditionally;
//  - one display-list pool 0x8007F9B0 (628 Vtx / 356 commands); four vertex rings 0x8007FD30 (36 bytes);
//    18 meshes 0x8007FDC0 (16 bytes) of files 5595-5612 from that pool; 16 textures 0x8007FEE0 (20 bytes) of files
//    5614 + 2i with palettes 5613 + 2i;
//  - the effect sprite's quad at 0x8007F890: 80 x 80 (x, y -40..40), s 16..1007, t 1008..15, colour (0, 0, 0, 255);
//  - its 26 frames into 0x8007F8D0 (tex_pair_load): texture files 1823 + i with palettes 1810 + i for i < 12,
//    palette 1822 for the rest; each palette turned into IA16 from its green channel (tlut_channel_to_ia16 1);
//  - objects 0-3: render nodes 0x8007D4D0 + 220 i drawing the first scenery model (kind 3 at the origin, added to
//    the draw list, record flag 0x80); each object's model record (A_OBJ_MODELS, 92 bytes) cleared (+0 0, +2 / +3 -1,
//    +0x10..+0x18 0, +4..+0xC 0.0f), the byte 0x8007F9A0 + i and the effect state's buffer byte 0x8007E670 + 1544 i
//    zeroed;
//  - four more nodes 0x8007F9C0 + 220 i drawing the same model (record flag 0x80), each with s8 0x8007F9A4 + 2 i
//    = -1;
//  - a 56 x 52 quad at 0x800807A0 (x -28..28, y -26..26, s / t 7..487), two texture pairs at 0x80080390 (files
//    1279 / 1278, 1281 / 1280) and their display lists at 0x800803A0 / 0x800805A0 drawing it;
//  - four nodes 0x80080020 + 220 i drawing that quad with the first list (record flag 0x80, record f32 +36 =
//    -2000.0), each with s8 0x800807E1 + 2 i = -1.
// No Mercy: arena_props_build (0x80023E9C). Much simpler model set-up: one fixed list of 21 models in its own order
// (No Mercy: 12 normal / alternative models chosen by player 2 holding Start in context 1, 13 common ones, 4 more in
// contexts 2 / 3); one pool of 628 / 356 for 18 meshes (No Mercy four pools of 36 / 22, four meshes of file 28);
// 16 textures (No Mercy 4); the 4 rings come before the meshes, and all of that before the effect quad (No Mercy
// after the object nodes); the object loop runs 4 times with no node limit or ladder skip (No Mercy 7) and clears no
// +0x20..+0x28; the second group of four nodes draws the objects' model, not a separate one; the last group's
// display record is filled inline (No Mercy node_set_vtx_dl) before draw_list_add_unique.
void arena_props_build() {
    for (u32 i = 0; i < 21; i++) {
        const PropModel &m = k_prop_models[i];
        mem_w32(m.slot, scenery_object(m.parts, m.files, m.palettes, m.count));
    }

    gfx_pool_alloc(0x8007F9B0, 628, 356);                    // the meshes' display-list pool
    for (u32 i = 0; i < 4; i++)
        vtx_ring_init(0x8007FD30 + 36 * i);                  // four vertex rings
    for (u32 i = 0; i < 18; i++)                             // file ids built as (0x15DB0000 + i << 16) >> 16
        mesh_load(0x8007FDC0 + 16 * i, 0x8007F9B0, (s16)(0x15DB + i));
    for (u32 i = 0; i < 16; i++)
        tex_file_load(0x8007FEE0 + 20 * i, (s16)(0x15EE + 2 * i), (s16)(0x15ED + 2 * i));

    // The effect sprite's quad (object_fx_draw).
    vtx_set_xy(0x8007F890 + 0, -40, -40, 16, 1008, 0, 0, 0, 255);
    vtx_set_xy(0x8007F890 + 16, 40, -40, 1007, 1008, 0, 0, 0, 255);
    vtx_set_xy(0x8007F890 + 32, -40, 40, 16, 15, 0, 0, 0, 255);
    vtx_set_xy(0x8007F890 + 48, 40, 40, 1007, 15, 0, 0, 0, 255);

    // Its 26 frames (file ids built as (0x071F0000 + i << 16) >> 16, arithmetic).
    for (u32 i = 0; i < 26; i++) {
        const s16 file = (s16)(0x71F + i);
        const s16 pal = (i < 12) ? (s16)(0x712 + i) : (s16)1822;
        tex_pair_load(0x8007F8D0 + 8 * i, file, pal);
        tlut_channel_to_ia16(mem_u32(0x8007F8D4 + 8 * i), 1);  // the pair's palette
    }

    // The objects' nodes and records.
    for (u32 i = 0; i < 4; i++) {
        const u32 node = 0x8007D4D0 + 220 * i;               // the objects' render nodes
        node_init(node, 3, 0.0f, 0.0f, 0.0f);
        node_bind_model_ex(node, 0x8007D8A0, mem_u32(0x8007D880), 0);  // bind the first scenery model's part 0
        draw_list_add_unique(node);
        const u32 rec = mem_u32(node + 20);
        mem_w32(rec, mem_u32(rec) | 0x80);
        const u32 m = A_OBJ_MODELS + 92 * i;
        mem_w8(m + 0x0, 0);
        mem_w8(m + 0x3, 0xFF);
        mem_w8(m + 0x2, 0xFF);
        mem_w32(m + 0x10, 0);
        mem_w32(m + 0x14, 0);
        mem_w32(m + 0x18, 0);
        mem_wf32(m + 0x4, 0.0f);
        mem_wf32(m + 0x8, 0.0f);
        mem_wf32(m + 0xC, 0.0f);
        mem_w8(0x8007F9A0 + i, 0);                           // u8 per object (No Mercy A_OBJ_DEBRIS by place)
        mem_w8(0x8007E670 + 1544 * i, 0);                    // the effect state's buffer index
    }

    for (u32 i = 0; i < 4; i++) {
        const u32 node = 0x8007F9C0 + 220 * i;               // four nodes (No Mercy A_Q_NODES by place)
        node_init(node, 3, 0.0f, 0.0f, 0.0f);
        node_bind_model_ex(node, 0x8007D8A0, mem_u32(0x8007D880), 0);
        draw_list_add_unique(node);
        const u32 rec = mem_u32(node + 20);
        mem_w32(rec, mem_u32(rec) | 0x80);
        mem_w8(0x8007F9A4 + 2 * i, 0xFF);                    // s8, 2 apart: the slot wearing node i's prop, -1 none
    }

    // The small quad.
    vtx_set_xy(0x800807A0 + 0, -28, -26, 7, 487, 0, 0, 0, 255);
    vtx_set_xy(0x800807A0 + 16, 28, -26, 487, 487, 0, 0, 0, 255);
    vtx_set_xy(0x800807A0 + 32, -28, 26, 7, 7, 0, 0, 0, 255);
    vtx_set_xy(0x800807A0 + 48, 28, 26, 487, 7, 0, 0, 0, 255);
    tex_pair_load(0x80080390, 1279, 1278);
    tex_pair_load(0x80080398, 1281, 1280);
    dl_textured_quad(0x80080390, 0x800803A0, 0x800807A0);
    dl_textured_quad(0x80080398, 0x800803A0 + 512, 0x800807A0);

    for (u32 i = 0; i < 4; i++) {
        const u32 node = 0x80080020 + 220 * i;               // four nodes drawing the small quad (No Mercy A_R_NODES)
        node_init(node, 3, 0.0f, 0.0f, 0.0f);
        mem_w8(node + 26, 0);
        mem_w32(node + 12, 0x800807A0);
        node_attach_display(node, 4);
        const u32 d = mem_u32(node + 20);
        mem_w32(d + 0, 1);
        mem_w16(d + 44, 4);
        mem_w16(d + 46, 0);
        mem_w32(d + 48, 0x800807A0);
        mem_w32(d + 52, 0x800803A0);                         // the first list
        draw_list_add_unique(node);
        const u32 rec = mem_u32(node + 20);
        mem_w32(rec, mem_u32(rec) | 0x80);
        mem_wf32(mem_u32(node + 20) + 36, -2000.0f);         // 0xC4FA0000
        mem_w8(0x800807E1 + 2 * i, 0xFF);                    // s8, 2 apart: 0 billboard i shown, -1 hidden
    }
}

// N64 0x80020D2C: frees what arena_props_build built (called at match end): the 21 scenery models in build order
// (scenery_object_free, each display-list slot zeroed after), the four vertex rings, the 18 meshes, the 16 textures, the
// mesh pool 0x8007F9B0, the 26 effect textures 0x8007F8D0 (ptr_pair_free) and the texture pair 0x80080390. The
// render nodes are left alone.
// No Mercy: arena_props_free (0x80024AE4). The model list is WrestleMania 2000's 21 (no context test); one pool,
// freed after the meshes and textures (No Mercy four, freed with each mesh); the effect textures are freed last but
// one; and only the first small-quad texture pair 0x80080390 is freed: 0x80080398 (files 1281 / 1280) is not.
void arena_props_free() {
    for (u32 i = 0; i < 21; i++) {
        const PropModel &m = k_prop_models[i];
        scenery_object_free(m.parts, mem_u32(m.slot), m.count);    // No Mercy scenery_object_free
        mem_w32(m.slot, 0);
    }
    for (u32 i = 0; i < 4; i++)
        vtx_ring_free(0x8007FD30 + 36 * i);
    for (u32 i = 0; i < 18; i++)
        mesh_free(0x8007FDC0 + 16 * i);
    for (u32 i = 0; i < 16; i++)
        tex_file_free(0x8007FEE0 + 20 * i);
    gfx_pool_free(0x8007F9B0);
    for (u32 i = 0; i < 26; i++)
        ptr_pair_free(0x8007F8D0 + 8 * i);
    ptr_pair_free(0x80080390);
    // ? 0x80080398 (the second pair tex_pair_load filled) is not freed here, as the asm has it.
}

}  // namespace wm2000
