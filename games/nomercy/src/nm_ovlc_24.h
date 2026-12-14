// Declarations for nm_ovlc_24.cpp: ovl_c 0x80121BA0-0x80122FBC, menu item drawers: kind 0x7D (a cell bar with a
// blinking cursor), kind 0x64 (the controller button-assignment panel of one pad), kind 0x06 (a button: background
// texture plus caption) and the text-in-a-rectangle helpers. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void menu_cell_bar_draw(u32 *dl, u32 item);                                       // 0x80121BA0: kind 0x7D
void pad_config_panel_draw(u32 *dl, u32 item);                                    // 0x80122410: kind 0x64
void menu_text_rect_draw(u32 *dl, u32 item, u32 rect, u32 str, s32 tflags, s32 jitter);    // 0x80122978
void menu_text_id_draw(u32 *dl, u32 item, u32 rect, s32 text_id, s32 tflags, s32 jitter);  // 0x80122ABC
void menu_text_kind_draw(u32 *dl, u32 item, u32 rect, s32 text_kind, s32 jitter);          // 0x80122B40
void menu_button_caption_draw(u32 *dl, u32 item, u32 rect, s32 button, s32 jitter);        // 0x80122BA4
u32 menu_button_bg_draw(u32 *dl, u32 rect, s32 button, s32 jitter);               // 0x80122BF8
void menu_tex_quad_draw(u32 *dl, s32 tex_id, u32 xs, u32 ys);                     // 0x80122D88
void menu_button_draw(u32 *dl, u32 item, s32 button);                             // 0x80122E08: kind 0x06

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up)
void ovlc_8011BD60(u32 cmd, s32 gray, s32 alpha);       // 0x8011BD60: writes G_SETPRIMCOLOR (gray, gray, gray, alpha) at cmd
void ovlc_8011BDC4(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1);   // 0x8011BDC4: 4 untextured white vertices (x0..x1, y0..y1)
void ovlc_8011BE64(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1);   // 0x8011BE64: the same, a different colour pattern
void ovlc_8011C128(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 c_mid, s32 c_ends);  // 0x8011C128: 4 vertices, two greys
void ovlc_8011C39C(u32 vtx, s32 x, s32 y, s32 s, s32 t, s32 c);  // 0x8011C39C: one vertex (s, t << 5; grey c, alpha 255)
void ovlc_8011C3D8(u32 vtx, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1);  // 0x8011C3D8: textured quad vertices from
                                                        //   s32 pairs xs / ys (their low halves)
void ovlc_8011C5D4(u32 *dl, u32 rect, u32 tex, u32 xs, u32 ys, s32 a5, s32 a6);  // 0x8011C5D4
void ovlc_8011CA60(u32 *dl, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1);     // 0x8011CA60: G_VTX + textured quad
s32 ovlc_8011CD58(u32 tex, u32 xs, s32 width);          // 0x8011CD58: centres a narrower texture in xs; returns the width
s32 ovlc_8011CDF8(u32 tex, u32 xs, s32 width);          // 0x8011CDF8: right-aligns it the same way
s32 ovlc_8011CE80(u32 *dl, u32 tex, u32 xs, u32 ys, s32 a4, s32 width);          // 0x8011CE80: draws a text / texture
                                                        //   resource in the rectangle (return not used here)
void ovlc_8011D5C8(u32 *dl, u32 str, s32 a2, u32 xs, u32 ys, s32 flags, s32 width);  // 0x8011D5C8: draws string str
void ovlc_80122FBC(u32 *dl, u32 item, u32 rect);        // 0x80122FBC
s32 ovlc_8013DDB8(s32 kind);                            // 0x8013DDB8: byte +1 of 3-byte record (kind & 0x7F) at 0x801502E8
s32 ovlc_8013DDD4(s32 kind);                            // 0x8013DDD4: byte +2 of the same record

}  // namespace nm
