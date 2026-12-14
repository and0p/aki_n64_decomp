// Declarations for nm_main_textures.cpp (main segment 0x8000BC10-0x8000CEEC): the ref-counted file cache, mesh part
// loading (vertices and triangle display lists), sprite texture / palette loading, the greyscale colour pass and the
// CI4 layer stamp (blood marks). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

u32 palette_load(u16 id);                                              // 0x8000BC10
u32 file_load(u16 id);                                                 // 0x8000BD18
void file_release(u32 data);                                           // 0x8000BDF0
s32 file_cache_count();                                                // 0x8000BE8C
void mesh_tris_build(u32 part, u32 mesh);                              // 0x8000BEB0: display list at part +28
void mesh_tris_build_b(u32 rec, u32 mesh);                             // 0x8000C02C: display list at rec +8
void mesh_verts_build(u32 vtx, u32 mesh);                              // 0x8000C1A8
void mesh_part_alloc(u32 part, s16 verts, s16 tris, s16 cmds);                // 0x8000C314
void mesh_part_load(u32 part, u16 file);                               // 0x8000C398
void sprite_init(u32 sprite);                                          // 0x8000C4FC
void node_sprite_init(u32 node, u32 sprite, s8 kind, f32 x, f32 y, f32 z);  // 0x8000C548
void node_setup_part(u32 node, u32 part, u32 pool, s16 file, u32 w0, u32 w1, u32 w2);  // 0x8000C58C
void tlut_greyscale(u32 tlut, u16 count);                              // 0x8000C674
void vtx_greyscale(u32 vtx, s16 count);                                // 0x8000C7EC
void texture_load(u32 sprite, s16 tex, s16 pal);                       // 0x8000C8CC
void texture_load_bind(u32 sprite, s16 a1, s16 a2);                    // 0x8000CA18
void texture_load_bind_shared(u32 sprite, u16 tex, u16 pal);           // 0x8000CA58
void texture_release_shared(u32 sprite);                               // 0x8000CAA8
void texture_stamp_layer(u32 slot, u16 tex, u16 pal, u8 band, u8 count, s8 yoff, s8 row);  // 0x8000CAF8

}  // namespace nm
