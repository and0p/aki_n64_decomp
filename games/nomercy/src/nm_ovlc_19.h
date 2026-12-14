// Declarations for nm_ovlc_19.cpp: ovl_c 0x8011BD60-0x8011CE80, the menu overlay's small drawing helpers (vertex
// builders for screen-space quads / points written into the vertex pool 0x80158328, primitive-colour commands, and
// the quad emitters that pair them with G_VTX / G_QUAD). Static decomp, not yet run against a recording.
// 0x8011BC40 is the tail of 0x8011B9E8 (group ovlc_18) and is not decompiled here.
#pragma once
#include "nm_funcs.h"

namespace nm {

void gfx_prim_gray(u32 gfx, s32 level, s32 alpha);                                          // 0x8011BD60
void gfx_prim_rgba(u32 gfx, s32 r, s32 g, s32 b, s32 a);                                    // 0x8011BD90
void vtx_quad_red(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1);                                 // 0x8011BDC4
void vtx_white(u32 vtx, s32 x, s32 y);                                                      // 0x8011BE40
void vtx_quad_white_green(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1);                         // 0x8011BE64
void vtx_quad_white_skew(u32 vtx, s32 x0, s32 x1, s32 y0, s32 y1, s32 y2, s32 y3);          // 0x8011BEE4
void vtx_pos_st(u32 vtx, s32 x, s32 y, s32 s, s32 t);                                       // 0x8011BF68
void vtx_quad_st(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 s0, s32 t0, s32 s1, s32 t1);  // 0x8011BF8C
void vtx_quad_st_spans(u32 vtx, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1);            // 0x8011C004
void vtx_quad_st_spans_rot(u32 vtx, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1);        // 0x8011C084
void vtx_gray(u32 vtx, s32 x, s32 y, s32 level);                                            // 0x8011C104
void vtx_quad_gray_diag(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 level_b, s32 level_a); // 0x8011C128
void vtx_rgb(u32 vtx, s32 x, s32 y, s32 r, s32 g, s32 b);                                   // 0x8011C1AC
void vtx_gray_alpha(u32 vtx, s32 x, s32 y, s32 level, s32 alpha);                           // 0x8011C1D8
void vtx_pair_gray_alpha(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 level, s32 alpha);    // 0x8011C1FC
void vtx_quad_gray_alpha_diag(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 level_a, s32 alpha_a,
                              s32 level_b, s32 alpha_b);                                    // 0x8011C244
void vtx_strip_glow(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 level_c, s32 alpha_c,
                    s32 level_e, s32 alpha_e);                                              // 0x8011C2CC
void vtx_pos_st_gray(u32 vtx, s32 x, s32 y, s32 s, s32 t, s32 level);                       // 0x8011C39C
void vtx_quad_st_spans_bw(u32 vtx, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1);         // 0x8011C3D8
void vtx_quad_rgba(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 r, s32 g, s32 b, s32 a);    // 0x8011C49C
void vtx_quad_rgba_fade(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 r, s32 g, s32 b, s32 a);  // 0x8011C524
void menu_8015B7D0_clear();                                                                 // 0x8011C5B0
s32 gfx_quad_from_corners(u32 *dl, u32 corners, u32 size_rec, u32 dx, u32 dy, s32 which, s32 pad_mode,
                          s32 carry_s3);                                                    // 0x8011C5D4
void gfx_quad_wobble(u32 *dl, u32 rec, u32 corners, u32 size_rec);                          // 0x8011C8C0
void gfx_tex_quad(u32 *dl, s32 x0, s32 y0, s32 x1, s32 y1, s32 s0, s32 t0, s32 s1, s32 t1); // 0x8011C948
void gfx_tex_quad_spans(u32 *dl, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1);           // 0x8011CA60
void gfx_fill_quad(u32 *dl, s32 x0, s32 y0, s32 x1, s32 y1, s32 r, s32 g, s32 b, s32 a, s32 fade);  // 0x8011CB64
s32 span_fit_center(u32 rec, u32 span, s32 n);                                              // 0x8011CD58
s32 span_fit_right(u32 rec, u32 span, s32 n);                                               // 0x8011CDF8

// Not decompiled yet (main segment or another file): none. Callees are virt_to_phys / mem_zero (nm_libultra.h) and
// tab16_offsets_get (nm_ovla_01.h, ovl_a 0x800DABC0).

}  // namespace nm
