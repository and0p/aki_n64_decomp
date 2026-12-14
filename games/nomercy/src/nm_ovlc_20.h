// Declarations for nm_ovlc_20.cpp: ovl_c 0x8011CE80-0x8011E2B4, menu drawing helpers: a text bitmap drawn over a
// screen rectangle (split into vertical strips when wider than TMEM allows), the aligned-text wrapper, a shaded
// translucent box, a 4-bit mask texture drawn through an alpha-ramp palette, and the roster-portrait item (kind 0x30).
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 text_bitmap_draw(u32 *dl, u32 text, u32 xs, u32 ys, s32 vbase, s32 width);                  // 0x8011CE80
u32 text_draw_in_rect(u32 *dl, s32 key, s32 tflags, u32 xs, u32 ys, s32 align, s32 width);      // 0x8011D5C8
void rect_draw_shade(u32 *dl, u32 item, u32 xs, u32 ys, s32 vbase, s32 restore_prim);           // 0x8011D694
s32 tex_mask_load(u32 *dl, u32 vtx, s32 id, u32 *out_w, u32 *out_h, s32 ramp, s32 alpha,
                  s32 color);                                                                   // 0x8011D894
void menu_item_draw_portrait(u32 *dl, u32 item, s32 slot_base, s32 slot_param);                 // 0x8011DCC4
                                                                                                // (+ fragment 0x8011E028)

// Not decompiled yet (main segment or another file):
void ovlc_8011BD60(u32 gfx, s32 level, s32 alpha);   // 0x8011BD60: G_SETPRIMCOLOR (level, level, level, alpha)
                                                     // (ovlc_19: gfx_prim_gray)
void ovlc_8011BF68(u32 vtx, s32 x, s32 y, s32 s, s32 t);   // 0x8011BF68: one vertex: x, y, z 0, s << 5, t << 5
                                                           // (ovlc_19: vtx_pos_st)
void ovlc_8011C004(u32 vtx, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1);   // 0x8011C004: 4 vertices over the
                                                     // rect xs[0..1] x ys[0..1] (s32 pairs), texcoords (s0, t0) -
                                                     // (s1, t1) << 5; colours untouched (ovlc_19: vtx_quad_st_spans)
void ovlc_8011C128(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 level_b, s32 level_a);   // 0x8011C128: 4 grey
                                                     // vertices, corners (x0, y0) / (x1, y1) level_a, the other two
                                                     // level_b, alpha 255 (ovlc_19: vtx_quad_gray_diag)
void ovlc_8011CA60(u32 *dl, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1);   // 0x8011CA60: G_VTX of 4 pool
                                                     // vertices (ovlc_8011C004) + their two triangles
                                                     // (ovlc_19: gfx_tex_quad_spans)
s32 ovlc_8011CD58(u32 text, u32 xs, s32 width);      // 0x8011CD58: centres the text's ink width in xs; returns
                                                     // the width to draw over (ovlc_19: span_fit_center)
s32 ovlc_8011CDF8(u32 text, u32 xs, s32 width);      // 0x8011CDF8: the same, right-aligned (ovlc_19: span_fit_right)
s32 func_8003D7C0(u32 str);                          // 0x8003D7C0: strlen (C library; not in nm_libultra.h)

}  // namespace nm
