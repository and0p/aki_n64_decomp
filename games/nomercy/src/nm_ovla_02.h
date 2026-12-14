// Declarations for nm_ovla_02.cpp: ovl_a's 2D image blitters (0x800DACD8-0x800DBE44), used by the menus, story and
// edit screens to draw a large texture as 64-texel-wide strips (texrects or screen-space quads, scaled and rotated).
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void img_blit_texrect(u32 *dl, u32 img, s32 siz, s32 x, s32 y, s32 stride, s32 rows, s32 cols, s32 draw_h);  // 0x800DACD8
void vtx_quad_emit(u32 *dl, s32 v, s32 x0, s32 y0, s32 x1, s32 y1, s32 s0, s32 t0, s32 s1, s32 t1);         // 0x800DB0D0
void img_draw_rotated(u32 *dl, u32 img, s32 siz, s32 cx, s32 cy, s32 cols, s32 rows, s32 draw_w, s32 draw_h,
                      s32 stride, s32 angle);                                                                 // 0x800DB2A4
void img_draw_scaled(u32 *dl, u32 img, s32 siz, s32 x, s32 y, s32 cols, s32 rows, s32 draw_w, s32 draw_h,
                     s32 stride);                                                                             // 0x800DB9E8

// Not decompiled yet (main segment or another file):
// ovl_a texture-tile loader: G_SETTIMG / G_SETTILE 7 / G_RDPLOADSYNC / G_LOADTILE / G_RDPPIPESYNC / G_SETTILE 0 /
// G_SETTILESIZE (56 bytes) for texels [uls, lrs] x [ult, lrt] of an image `width` texels wide; siz 1 = IA8,
// 2 = RGBA16, other = IA4 (loaded as IA8 of width / 2). `height` is not read. Its v0 is unused by these callers.
void ovla_800E1448(u32 *dl, u32 img, s32 siz, s32 width, s32 height, s32 uls, s32 ult, s32 lrs, s32 lrt);  // 0x800E1448

}  // namespace nm
