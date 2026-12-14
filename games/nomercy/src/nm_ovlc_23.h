// Declarations for nm_ovlc_23.cpp: ovl_c (the menus) 0x8012096C-0x80121BA0: menu item drawers for kinds 0x31,
// 0x33, 0x34 (wrestler rows, the wrestler list, the Pay Per View card list), 0x7B (an icon panel), 0x7C (a six-line
// text panel with a cursor box) and 0x83, plus their helpers. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void item_tex_row_draw(u32 *dl, s32 kind, const s32 *xs, const s32 *ys);           // 0x8012096C
void list_row_rect(u32 pts, s32 *xs, s32 *ys, s32 row, s32 flags);                 // 0x80120B48
void icon_panel_draw(u32 *dl, u32 item);                                            // 0x80120C00 (kind 0x7B)
void text_setup_draw(u32 *dl, u32 item);                                            // 0x80120D18 (kind 0x83)
void wrestler_row_draw(u32 *dl, u32 item, s32 wrestler, s32 dy, s32 striped);       // 0x80120D98
void wrestler_one_draw(u32 *dl, u32 item);                                          // 0x80121080 (kind 0x31)
void wrestler_list_draw(u32 *dl, u32 item);                                         // 0x801210C4 (kind 0x33)
void card_list_draw(u32 *dl, u32 item);                                             // 0x801211D4 (kind 0x34)
void text_panel_draw(u32 *dl, u32 item);                                            // 0x801212D8 (kind 0x7C)

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up)
u32 ovlc_80112DD8(u32 rec, s32 variant);    // 0x80112DD8: the text buffer of a 10-byte wrestler record (key r[0] + 100 r[1]
                                            //   + 10000 r[2] + 1000000 (variant + 1), text_buf_get); fills it when empty
                                            //   (byte 0 = 255); 0x801488B8 when there is none
u32 ovlc_80113814(s32 kind, s32 a1);        // 0x80113814: builds the six 64-byte lines at 0x80156770 for list kind
                                            //   64-73 (a1 passed through); returns them, or 0 while a text is not ready
void ovlc_8011BD60(u32 cmd, s32 gray, s32 alpha);  // 0x8011BD60: writes G_SETPRIMCOLOR (gray, gray, gray, alpha) at cmd
void ovlc_8011BDC4(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1);  // 0x8011BDC4: 4 vertices (x0,y0) (x1,y0) (x0,y1) (x1,y1),
                                                               //   z 0, colour (255, 0, 0, 255), no s / t
void ovlc_8011BF8C(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 s_l, s32 t_t, s32 s_r, s32 t_b);  // 0x8011BF8C: the same
                                            //   quad with texture coordinates (<< 5), colour untouched
void ovlc_8011CA60(u32 *dl, const s32 *xs, const s32 *ys, s32 s_l, s32 t_t, s32 s_r, s32 t_b);  // 0x8011CA60: G_VTX of 4
                                            //   vertices from the pool 0x80158328 (filled by 0x8011C004) and a G_QUAD
void ovlc_8011D5C8(u32 *dl, u32 str, s32 a2, const s32 *xs, const s32 *ys, s32 flags, s32 a6);  // 0x8011D5C8: draws text
                                            //   `str` (0x800E0E04(str, a2)); flags 0x8000 / 0x4000 adjust a6 first
s32 ovlc_8011D894(u32 *dl, u32 vtx, s32 tex, s32 *w, s32 *h, s32 pal, s32 alpha, s32 color);  // 0x8011D894: loads
                                            //   texture `tex` as an IA mask (palette 0x800F39C0 + 32 pal), colours the
                                            //   quad at vtx (quad_vtx_rgb_set, colour 4 when color < 0); 1, or 0 if absent
void ovlc_8011E2B4(u32 *dl, s32 first, s32 visible, s32 total, const s32 *xs, const s32 *ys);  // 0x8011E2B4: a scroll
                                            //   bar (texture 17810); nothing when visible or total is 0
void ovlc_80122D88(u32 *dl, s32 tex, const s32 *xs, const s32 *ys);  // 0x80122D88: texture `tex` (dl_load_tex_id) on
                                            //   the box, s / t 0 to its width / height
void ovlc_8012C85C(u32 *dl, u32 item, s32 entry, s32 flags);  // 0x8012C85C: one Pay Per View card entry
                                            //   (0x800BD5A8 + 34 entry) of a kind-0x34 item

}  // namespace nm
