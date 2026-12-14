// Declarations for nm_main_mesh_tex.cpp: main-segment sprite texture overlay, model meshes (load / free / seam vertex
// split), CI texture files and their load display lists, the triple-buffered vertex ring, node binding, and
// camera_set_view (0x8000CEEC-0x8000E1D8). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void sprite_tex_overlay(u32 sprite, u16 tex_file, u16 pal_file, u8 base, u8 count, u8 first, u8 mode);
void sprite_flip_x(u32 sprite);
void disp_rec_set_verts(u32 rec, u32 verts, s16 count, s16 first);
void mesh_split_seam(u32 node, u32 part, u32 node_b, u32 node_a);
void node_buffer_set(u32 node, u32 buf);
void node_buffers_free(u32 node, u32 rec);
void mesh_load(u32 mesh, u32 pool, u16 file);
void mesh_free(u32 mesh);
void tex_file_load(u32 tex, u16 tex_file, u16 pal_file);
void tex_file_free(u32 tex);
void vtx_ring_init(u32 ring);
void vtx_ring_free(u32 ring);
void vtx_ring_draw(u32 ring, u32 node, u32 mesh, u32 tex);
void mesh_node_bind(u32 node, u32 rec, u32 mesh);
void camera_set_view(u32 cam, f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz);

}  // namespace nm
