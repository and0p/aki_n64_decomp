// Declarations for nm_ovlc_32.cpp: ovl_c (the menus) 0x8012AFB0-0x8012BBB0: menu item drawers for kinds 0x6A (a
// player's panel: "1P".."4P", Player / Computer, a count and a 5-column grid of entrant names) and 0x68 (the edit
// record's six text fields, or an empty placeholder), and two Pay Per View card-entry drawers (the result line and
// the wrestler names laid out by match kind). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void menu_item_draw_player_panel(u32 *dl, u32 item);              // 0x8012AFB0: kind 0x6A
void menu_item_draw_edit_fields(u32 *dl, u32 item);               // 0x8012B4F0: kind 0x68
void ppv_entry_result_draw(u32 *dl, u32 verts, u32 entry);        // 0x8012B894
void ppv_entry_names_draw(u32 *dl, u32 verts, u32 entry);         // 0x8012B9E8

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up). Spans `xs` / `ys` are N64 addresses of s32 pairs {lo, hi}.
s32 ovlc_8011CE80(u32 *dl, u32 text, u32 xs, u32 ys, s32 vbase, s32 width);   // 0x8011CE80: draws text bitmap
                                                     //   `text` (a res_acquire record) over the box xs x ys
                                                     //   (ovlc_20: text_bitmap_draw)
u32 ovlc_8011D5C8(u32 *dl, s32 key, s32 tflags, u32 xs, u32 ys, s32 align, s32 width);   // 0x8011D5C8: draws text
                                                     //   / string `key` (dl_load_text_bitmap, flags `tflags`) in
                                                     //   the box; align 0x8000 centres within `width`
                                                     //   (ovlc_20: text_draw_in_rect)
void ovlc_80122D88(u32 *dl, s32 tex, u32 xs, u32 ys);   // 0x80122D88: texture `tex` (dl_load_tex_id) as a quad
                                                     //   over the box, s / t 0 to its width / height (+4 / +6)
u32 ovlc_80127120(s32 field);                        // 0x80127120: the string of edit field `field`: 20749 /
                                                     //   0x8800 -> the name buffer 0x80158170, 20751 / 0x8802 ->
                                                     //   0x80158186, 20750 / 0x8801 -> extra_name_ptr(*0x8015819C)
                                                     //   when < 10, 20752 / 0x8803 -> 0x80127108(*0x8015819D)
                                                     //   when nonzero, 20753 -> 0x800DDAE4(*0x801581A2, 0),
                                                     //   20755 -> 0x800DDE18(*0x801581A0, 0), any other ->
                                                     //   0x800DDC50(*0x801581A4, 0); 0 when none

}  // namespace nm
