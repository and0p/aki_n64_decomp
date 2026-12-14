// Declarations for nm_ovlc_21.cpp: ovl_c 0x8011E2B4-0x8011F60C, menu item drawers: the scroll bar (kind 0x0C),
// the 9-slice panel box (its rect table, vertex grid and the kind 0x81 grow-in), the two-digit flip counter
// (kind 0x08), a pair of text lines (kind 0x09) and a roster group's name. Static decomp, not yet run against a
// recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

// Rect pairs (`xs`, `ys`, `rect`) are the callers' stack locals: host arrays of s32.
void menu_scrollbar_draw(u32 *dl, s32 pos, s32 len, s32 total, s32 *xs, s32 *ys);  // 0x8011E2B4 (+ 0x8011E404,
                                                                                    //  0x8011E558, 0x8011E5A4)
void menu_item_draw_scrollbar(u32 *dl, u32 item);                               // 0x8011E624: kind 0x0C, a scroll bar
void menu_panel_rect_meter(s32 index, s32 meter_id, s32 *rect);            // 0x8011E748
void menu_panel_rect(s32 index, s32 *rect);                                // 0x8011E804
void menu_panel_grid_vtx(u32 *dl, s32 *rect, s32 wobble);                  // 0x8011E83C (+ 0x8011E988)
void menu_item_draw_panel_grow(u32 *dl, u32 item);                               // 0x8011E9C0: kind 0x81, a growing panel
void menu_panel_draw(u32 *dl, s32 id, s32 meter_id, s32 wobble, s32 dx, s32 dy);  // 0x8011EBB0
void menu_panel_draw_at(u32 *dl, s32 wobble, s32 *xs, s32 *ys);            // 0x8011ECC0
void menu_item_draw_flip_counter(u32 *dl, u32 item, u32 word98);                         // 0x8011ED80: kind 0x08, flip counter
void menu_item_draw_text_pair(u32 *dl, u32 item);                               // 0x8011F304: kind 0x09, two text lines
void menu_group_name_draw(u32 *dl, u32 item, s32 a2, s32 group, s32 dx, s32 dy);  // 0x8011F4AC

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up)
void ovlc_8011BD60(u32 cmd, s32 gray, s32 alpha);       // 0x8011BD60: writes G_SETPRIMCOLOR (gray, gray, gray, alpha)
                                                        //   at N64 address `cmd` (8 bytes)
void ovlc_8011BF68(u32 vtx, s32 x, s32 y, s32 s, s32 t);  // 0x8011BF68: one 16-byte vertex (x, y, 0; s, t << 5)
void ovlc_8011BF8C(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 s0, s32 t0, s32 s1, s32 t1);
                                                        // 0x8011BF8C: four vertices (64 bytes) of a quad: (x0,y0)
                                                        //   (x1,y0) (x0,y1) (x1,y1), texels s0/s1 by column, t0/t1
                                                        //   by row (<< 5); y1 is stored from its low half
void ovlc_8011C004(u32 vtx, const s32 *xs, const s32 *ys, s32 s0, s32 t0, s32 s1, s32 t1);
                                                        // 0x8011C004: the same quad from xs[0..1] / ys[0..1] (low
                                                        //   halves)
s32 ovlc_8011CD58(u32 res, s32 *xs, s32 width);         // 0x8011CD58: if the text's width (res +16, s16) is under
                                                        //   `width`, centres xs on it; returns the width used (0
                                                        //   when `width` is 0)
void ovlc_8011CE80(u32 *dl, u32 res, s32 *xs, s32 *ys, s32 a4, s32 width);  // 0x8011CE80: draws text resource `res`
                                                                            //   in the box (1864-byte drawer)
s32 ovlc_8013DD9C(s32 key);                             // 0x8013DD9C: u8 at 0x801502E8 + 3 * (key & 0x7F)

}  // namespace nm
