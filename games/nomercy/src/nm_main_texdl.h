// Declarations for nm_main_texdl.cpp: main-segment texture-rectangle and HUD-quad display-list builders, the cached
// texture / palette loader, the sprite and node buffer frees, scenery mesh objects and node model binding
// (0x8000F3B0-0x800107FC). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void dl_textured_rect(u32 *dl, u32 tex, s32 fmt, s32 siz, s32 width, s32 height, s32 block_w, s32 block_h,
                      s32 s_start, s32 t_start, s32 s_end, s32 t_end, f32 x, f32 y);
void tex_pair_load(u32 dst, s16 file, s16 palette);
void hud_image_build(u32 node, u32 glyph, f32 x, f32 y);
void fade_quad_build(u32 node, s32 r, s32 g, s32 b, s32 alpha);
void node_free_buffers(u32 node);
void sprite_free(u32 sprite);
void ptr_pair_free(u32 pair);
void tex_mirror_x(u32 tex);
u32 scenery_object(u32 parts, u32 files, u32 palettes, s16 count);
void scenery_object_free(u32 parts, u32 dl, s16 count);
void node_bind_model(u32 node, u32 table, u32 dl, s16 index);
void node_bind_model_ex(u32 node, u32 table, u32 dl, s16 index);
void vtx_set_xy(u32 vtx, s32 x, s32 y, s32 s, s32 t, u8 r, u8 g, u8 b, u8 a);
void tlut_channel_ramp(u32 tlut, u8 channel);

}  // namespace nm
