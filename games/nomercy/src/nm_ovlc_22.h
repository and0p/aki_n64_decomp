// Declarations for nm_ovlc_22.cpp: ovl_c 0x8011F60C-0x8012096C, menu item drawers (kinds 0x32 roster-group picker,
// 0x21 category panel, 0x24 nothing, 0x73 / 0x74 the post-match results table, 0x75 texture band, 0x79 empty) and a
// record-row drawer (name, date, rank, count). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void roster_group_picker_draw(u32 *dl, u32 item, s32 param);                       // 0x8011F60C: kind 0x32
void category_panel_draw(u32 *dl, u32 item);                                       // 0x8011FA20: kind 0x21
void menu_item_draw_none(u32 *dl, u32 item);                                       // 0x8011FADC: kind 0x24
void results_stat_cell_draw(u32 *dl, s32 value, s32 row, u32 verts);               // 0x8011FAF0
void results_slot_column_draw(u32 *dl, u32 item);                                  // 0x8011FD1C: kind 0x73
void results_row_labels_draw(u32 *dl, u32 item);                                  // 0x80120288: kind 0x74
void tex_band_quad_draw(u32 *dl, u32 item);                                        // 0x80120530: kind 0x75
void record_row_fields_draw(u32 *dl, u32 verts, u32 ys, u32 rec, s32 rank);        // 0x8012060C
void record_row_draw(u32 *dl, u32 item, u32 verts, u32 rec, s32 dy, s32 rank, s32 mark);  // 0x8012073C
void menu_item_draw_empty_list(u32 *dl, u32 item);                                 // 0x80120918: kind 0x79

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up). Coordinate arrays (xs, ys: two s32 words each) are N64 addresses.
void ovlc_8011BD60(u32 cmd, s32 gray, s32 alpha);                // 0x8011BD60: writes G_SETPRIMCOLOR (gray, gray, gray, alpha) at cmd
void ovlc_8011BF68(u32 vtx, s32 x, s32 y, s32 s, s32 t);         // 0x8011BF68: one Vtx: (x, y, 0), tex (s << 5, t << 5)
void ovlc_8011C128(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 c0, s32 c1);  // 0x8011C128: 4 Vtx (x0,y0) (x1,y0) (x0,y1) (x1,y1), grey c1 / c0 / c0 / c1, alpha 255
void ovlc_8011CA60(u32 *dl, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1);  // 0x8011CA60: G_VTX of 4 Vtx in the 0x80158328 pool (rect xs x ys, tex s0..s1, t0..t1) + quad
s32 ovlc_8011CD58(u32 slot, u32 xs, s32 w);                      // 0x8011CD58: centres xs on the text slot's width (s16 +16) if under w; returns the width used
void ovlc_8011CE80(u32 *dl, u32 slot, u32 xs, u32 ys, s32 mode, s32 max_w);   // 0x8011CE80: draws a text slot into rect xs x ys (width capped at max_w)
void ovlc_8011ECC0(u32 *dl, s32 a1, u32 xs, u32 ys);             // 0x8011ECC0: texture 0x80147F76 (0x458C) frame around xs x ys (cursor box)
void ovlc_8011F4AC(u32 *dl, u32 item, s32 unused, s32 group, s32 dx, s32 dy);  // 0x8011F4AC: roster group `group`'s name (0x800A9990 + 56 * group + 38) in model verts 4-5 + (dx, dy); a2 not read
void ovlc_8011649C(u32 *dl, s32 a1, s32 a2, s32 bright);         // 0x8011649C: the match-category panel (0x800A957C) at brightness `bright`
u32 ovlc_80112BD0(s32 id);                                       // 0x80112BD0: string of text_buf_get(id, 7) (0x8014A3E0 when none)
u32 ovlc_80112F1C(s32 n);                                        // 0x80112F1C: string of number n (0: 0x801488B8 empty, >= 100: 0x80148B80 "--")
u32 ovlc_8011298C(u32 a, u32 b);                                 // 0x8011298C: a text joining two names (a team's)
void ovlc_80122D88(u32 *dl, s32 tex, u32 xs, u32 ys);            // 0x80122D88: texture `tex` stretched over xs x ys (dl_load_tex_id + 0x8011CA60)

}  // namespace nm
