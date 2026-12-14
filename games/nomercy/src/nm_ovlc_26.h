// Declarations for nm_ovlc_26.cpp: ovl_c 0x8012412C-0x801252AF (the menu overlay): menu item drawers for an option
// row (kind 0x86), icons (kind 0x65), a tournament bracket's entrant box (kind 0x13) and the league table's result
// cells, with their shared helpers. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void menu_option_row_draw(u32 *dl, u32 item, s32 param);                       // 0x8012412C
void ovlc_80124688();                                                           // 0x80124688 (empty)
void menu_item_draw_empty(u32 *dl, u32 item);                                   // 0x80124690 (empty; kind 0x62)
void menu_icon_item_draw(u32 *dl, u32 item, s32 param);                         // 0x80124698
void wobble_offsets_apply(s32 i, u32 a, u32 b);                                 // 0x80124914
void entrant_box_draw(u32 *dl, u32 item, u32 r, u32 flags, s32 tex, s32 unused, s32 xo, s32 yo,
                      s32 alt_rows);                                            // 0x801249AC
void bracket_entrant_item_draw(u32 *dl, u32 item);                              // 0x80124E50
void league_result_cells_draw(u32 *dl, s32 a, s32 b, s32 col0, s32 row0);       // 0x801250D0

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up)
void ovlc_80122ABC(u32 *dl, u32 item, u32 tmpl_word4, s32 text_key, s32 tflags, s32 word84);  // 0x80122ABC: text in a rect
void ovlc_80122FBC(u32 *dl, u32 item, u32 rect);           // 0x80122FBC: pulsing highlight box (texture 17795) behind rect
void ovlc_80122D88(u32 *dl, s32 file, u32 xs, u32 ys);     // 0x80122D88: texture `file` as a quad over xs[2] x ys[2]
void ovlc_8011BD60(u32 cmd, s32 grey, s32 alpha);          // 0x8011BD60: writes G_SETPRIMCOLOR (grey, grey, grey, alpha) at cmd
void ovlc_8011BF8C(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 s0, s32 t0, s32 s1,
                   s32 t1);                                // 0x8011BF8C: four vertices of a rect, texcoords << 5
void ovlc_8011C004(u32 vtx, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1);  // 0x8011C004: the same from xs[2] / ys[2]
void ovlc_8011C5D4(u32 *dl, u32 rect, u32 tex, u32 xs, u32 ys, s32 a5, s32 a6);  // 0x8011C5D4: textured box from a
                                                           // template rect (+ offsets xs / ys); a5 s8 (1 tested), a6 0 / 1 / 2
void ovlc_8011CA60(u32 *dl, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1);  // 0x8011CA60: G_VTX + G_QUAD of a rect
s32 ovlc_8011CD58(u32 res, u32 xs, s32 width);             // 0x8011CD58: fits text `res` into width (centres xs); its width
s32 ovlc_8011CE80(u32 *dl, u32 res, u32 xs, u32 ys, s32 a4, s32 width);  // 0x8011CE80: draws text resource `res`
s32 ovlc_8011D894(u32 *dl, u32 vtx, s32 file, u32 out_w, u32 out_h, s32 a5, s32 alpha,
                  s32 a7);                                 // 0x8011D894: loads texture `file`; 1 ok (size to out_w / out_h)
void ovlc_8011EBB0(u32 *dl, s32 code, s32 a2, s32 frame, s32 a4, s32 a5);  // 0x8011EBB0: marker sprite (texture 17804)

}  // namespace nm
