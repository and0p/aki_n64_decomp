// Declarations for nm_ovlc_25.cpp: ovl_c (the menus) 0x80122FBC-0x8012412C: the pulsing cursor frame drawn around a
// selected menu item, the cursor sparkles (item kind 0x87), the item drawer for kinds 0x85xx (the Championship
// title screen: title icons, the chosen title's belt, progress bar and holders' portraits / names) and the lookup of
// the focused title item. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void menu_cursor_frame_draw(u32 *dl, u32 item, u32 corners);          // 0x80122FBC
void menu_sparkle_draw(u32 *dl, u32 item, s32 slot);                   // 0x801232A4
void champ_title_item_draw(u32 *dl, u32 item, s32 param);              // 0x80123588
s32 champ_focus_title_index();                                         // 0x801240AC

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up)
s32 ovlc_8011D894(u32 *dl, u32 vtx, s32 tex, u32 *w, u32 *h, s32 tlut, s32 alpha,
                  s32 mode);                 // 0x8011D894: loads 4-bit texture `tex` (ovla_800E0680) with TLUT `tlut`
                                             //   (0x800F39C0 + 32 * tlut), prim alpha and combiner `mode` (-1 = 4);
                                             //   *w / *h = its size; 0 (list untouched) when not ready
void ovlc_8011CE80(u32 *dl, u32 text, u32 xs, u32 ys, s32 flags,
                   s32 width);               // 0x8011CE80: draws text bitmap `text` (res_acquire record) over the
                                             //   spans xs {x0, x1} / ys {y0, y1}, `width` texels wide
void ovlc_8011D5C8(u32 *dl, s32 value, s32 tflags, u32 xs, u32 ys, s32 flags,
                   s32 width);               // 0x8011D5C8: draws text / number `value` (dl_load_text_bitmap) in the
                                             //   spans; flags 0x8000 centre (span_fit_center), 0x4000 right
void ovlc_80122D88(u32 *dl, s32 tex, u32 xs, u32 ys);  // 0x80122D88: texture `tex` (dl_load_tex_id) as a quad over the
                                                       //   spans xs / ys, S/T 0..w / 0..h (gfx_tex_quad_spans)

}  // namespace nm
