// Declarations for nm_ovla_03.cpp: ovl_a (the code shared by the menus and modes, 0x800DBE48-0x800DD298) 2D
// drawing helpers: a wavy tiled image, sprite files, texts (numbers / strings) drawn plain, scaled, clipped to a box,
// partly revealed or with an appear effect, and the init of two ovl_a caches. Static decomp, not yet run against a
// recording; nothing calls these yet.
#pragma once
#include "nm_funcs.h"

namespace nm {

void image_draw_wave(u32 *dl, u32 img, s32 fmt, s32 phase, s32 x, s32 y, s32 tex_w, s32 tex_h, s32 draw_w,
                     s32 draw_h, s32 img_w, s32 amp_top, s32 amp_bottom, s32 freq);       // 0x800DBE48
void sprite_file_draw(u32 *dl, s32 file, s32 x, s32 y, s32 scale, s32 unused, u32 flags);  // 0x800DC3C0
void text_draw_stretch(u32 *dl, s32 key, s32 x, s32 y, s32 stretch, u32 tflags, u32 flags);  // 0x800DC6F0
void text_draw_scaled(u32 *dl, s32 key, s32 cx, s32 cy, s32 scale, u32 tflags, u32 flags);  // 0x800DC8B8
void text_draw_fit(u32 *dl, s32 key, s32 cx, s32 cy, s32 scale, u32 tflags, s32 max_w, s32 max_h);  // 0x800DCB14
void text_bitmap_draw_part(u32 *dl, u32 bitmap, s32 cx, s32 cy, s32 pitch, s32 rows, s32 ink, s32 part, u32 tflags,
                           u32 flags);                                                     // 0x800DCD28
void text_draw_part(u32 *dl, s32 key, s32 cx, s32 cy, s32 part, u32 tflags, u32 flags);  // 0x800DCF74
void text_draw_fx(u32 *dl, s32 key, s32 x, s32 y, s32 progress, s32 tflags, u32 flags);  // 0x800DD094
s32 ovla_caches_init();                                                                    // 0x800DD1EC

// Not decompiled yet (main segment or another file):
u32 ovla_800DF3BC(s32 key, u32 tflags);       // 0x800DF3BC: asset acquire; key >= 0 a file id, < 0 a text
                                              // (text_create(key, tflags)); returns its data (a text slot) or 0
u32 ovla_800E0680(s32 file, u32 *pixels, u32 *palette);  // 0x800E0680: ovla_800DF3BC(file, 0); sets *palette =
                                              // data + 16, *pixels = after the palette; returns the data or 0
void ovla_800DACD8(u32 *dl, u32 img, s32 is8, s32 x, s32 y, s32 tex_w, s32 tex_h, s32 draw_w,
                   s32 draw_h);               // 0x800DACD8: image drawer (used with perspective off)
void ovla_800DB9E8(u32 *dl, u32 img, s32 is8, s32 x, s32 y, s32 tex_w, s32 tex_h, s32 draw_w, s32 draw_h,
                   s32 line_w);               // 0x800DB9E8: scaled image drawer
void ovla_800DB0D0(u32 *dl, s32 vbase, s32 x0, s32 y0, s32 x1, s32 y1, s32 s0, s32 t0, s32 s1,
                   s32 t1);                   // 0x800DB0D0: G_MODIFYVTX the XY / ST of 4 vertices, then G_QUAD
void ovla_800E1448(u32 *dl, u32 img, s32 fmt, s32 img_w, s32 tex_h, s32 uls, s32 ult, s32 lrs,
                   s32 lrt);                  // 0x800E1448: texture tile load (fmt 1 / 2); tex_h is not read
s32 ovla_800F286C();                          // 0x800F286C: resets ovl_a globals; returns -1

}  // namespace nm
