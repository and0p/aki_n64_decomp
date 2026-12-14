// Declarations for nm_ovlc_29.cpp: ovl_c 0x801278DC-0x80128D2C, menu item drawers: the labelled value field
// (kind 0x51: a name / number / list choice in a box, with its open drop-down list), the Pay Per View card header
// rows as items (kind 0x88), and the option row (kind 0x55: label, value, side caps). Static decomp, not yet run
// against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void menu_field_list_draw(u32 *dl, u32 item, s32 open, s32 mode, s32 x_right, s32 width);  // 0x801278DC
void menu_field_draw(u32 *dl, u32 item);                                        // 0x80127DCC: kind 0x51
void ppv_header_row_draw(u32 *dl, u32 item);                                    // 0x80128384: kind 0x88
void option_letter_value_draw(u32 *dl, u32 item, u32 entry, s32 dy);            // 0x8012872C
void option_number_value_draw(u32 *dl, u32 item, s32 value, s32 dy);            // 0x80128800
u32 option_entry_find(u32 list, u32 key);                                       // 0x801288B4
void option_caps_draw(u32 *dl, u32 item);                                       // 0x801288F8
void menu_option_row_draw(u32 *dl, u32 item, s32 param);                        // 0x80128A3C: kind 0x55

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up). Pairs xs / ys are N64 addresses of two s32 each (the callers' stack locals).
u32 ovlc_80112FF4(s32 v);                               // 0x80112FF4: cached letter_number_format text of v
                                                        //   (nm_ovlc_11 letter_number_text); "" (0x801488B8) for 0
void ovlc_8011BD60(u32 cmd, s32 gray, s32 alpha);       // 0x8011BD60: writes G_SETPRIMCOLOR (gray, gray, gray, alpha)
                                                        //   at N64 address cmd (nm_ovlc_19 gfx_prim_gray)
void ovlc_8011CA60(u32 *dl, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1);  // 0x8011CA60: G_VTX + textured quad
                                                        //   xs[0..1] x ys[0..1] (nm_ovlc_19 gfx_tex_quad_spans)
void ovlc_8011CB64(u32 *dl, s32 x0, s32 y0, s32 x1, s32 y1, s32 r, s32 g, s32 b, s32 a, s32 fade);
                                                        // 0x8011CB64: untextured rectangle (nm_ovlc_19 gfx_fill_quad)
s32 ovlc_8011CD58(u32 res, u32 xs, s32 width);          // 0x8011CD58: centres a narrower text in xs; returns the
                                                        //   width used (nm_ovlc_19 span_fit_center)
s32 ovlc_8011CE80(u32 *dl, u32 res, u32 xs, u32 ys, s32 a4, s32 width);  // 0x8011CE80: draws text resource res in
                                                        //   the box (nm_ovlc_20 text_bitmap_draw); return unused here
void ovlc_8011E2B4(u32 *dl, s32 pos, s32 len, s32 total, u32 xs, u32 ys);  // 0x8011E2B4: vertical scroll bar
                                                        //   (nm_ovlc_21 menu_scrollbar_draw, which takes host arrays)
void ovlc_80122B40(u32 *dl, u32 item, u32 rect, s32 text_kind, s32 jitter);  // 0x80122B40: text of kind word
                                                        //   text_kind in rect (nm_ovlc_24 menu_text_kind_draw)
void ovlc_80122D88(u32 *dl, s32 tex_id, u32 xs, u32 ys);  // 0x80122D88: texture tex_id as a quad, full size
                                                        //   (nm_ovlc_24 menu_tex_quad_draw)
void ovlc_80122FBC(u32 *dl, u32 item, u32 rect);        // 0x80122FBC: pulsing marker in rect (counters 0x8014FCFC /
                                                        //   0x8014FD00)
u32 ovlc_80127120(s32 kind);                            // 0x80127120: the string a kind word 0x510D-0x5113 /
                                                        //   0x8800-0x8803 shows (Pay Per View header texts, a date,
                                                        //   a clock, an attendance figure); 0 for none
void ovlc_80127274(u32 *dl, u32 item, u32 rect, s32 dx, s32 dy, u32 res, s32 x_right, s32 width, s32 flags);
                                                        // 0x80127274: one list row: text res in rect +32..x_right
                                                        //   (+dx), rows +34..+42 (+dy). flags 0: panel 0x810F behind
                                                        //   (0x8011EBB0) and wobble; 1: grey-128 backing quad; 2: no
                                                        //   backing
void ovlc_80127478(u32 *dl, u32 item, s32 col, s32 row, s32 open, s32 x_right, s32 width, s32 flags);
                                                        // 0x80127478: one cell (col 0..1, row 0..7) of the 2 x 8
                                                        //   grid list (image key table 0x80106698)
s32 ovlc_80127880(s32 mode, s32 index);                 // 0x80127880: text id of list entry `index`: mode 2
                                                        //   0xF1FC + index, 3 0xF23C + index, else from 0x800F50D2
s32 ovlc_8013DD9C(s32 key);                             // 0x8013DD9C: u8 at 0x801502E8 + 3 * (key & 0x7F)

}  // namespace nm
