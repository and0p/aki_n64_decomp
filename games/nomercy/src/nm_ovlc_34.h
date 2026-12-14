// Declarations for nm_ovlc_34.cpp: ovl_c 0x8012CEE8-0x8012E2F4, the match set-up menus' backdrop and the screens
// that pick the match: the mode menu reset (screens 2-4), the arena list (screen 5), the match style list and the
// category word it sets (screen 7), and the controller layout list (screen 6) that writes the entrants' controller
// bytes. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void menu_backdrop_draw(u32 *dl);                                        // 0x8012CEE8
void menu_item_slide_start(u32 item, s32 kind, s32 set, s32 clear);      // 0x8012D2A0
void menu_setup_reset(s32 screen);                                       // 0x8012D2EC
s32 menu_titles_all_booked();                                            // 0x8012D5A4
void menu_arenas_fill();                                                 // 0x8012D614
void menu_styles_fill();                                                 // 0x8012D720
void menu_style_apply();                                                 // 0x8012D918
void menu_item_pair_index_set(u32 a, u32 b, s32 mode);                   // 0x8012DCA0
void menu_layouts_update(s32 screen, s32 restore);                       // 0x8012DD2C (+ fragment 0x8012DDD8)
void menu_layout_items_fill(u32 items, u32 list, s32 n);                 // 0x8012DE88
s32 menu_layouts_enter();                                                // 0x8012DF98
void layout_choose(s32 want);                                            // 0x8012E0A8
void layout_apply(s32 layout);                                           // 0x8012E218
s32 menu_style_next_screen();                                            // 0x8012E270
void layout_apply_confirm(s32 layout);                                   // 0x8012E2D0

// Not decompiled yet (main segment or another file):
s32 ovlc_801371EC(s32 group);   // 0x801371EC: non-zero when roster group `group` has a pickable wrestler
s32 ovlc_8012E934();            // 0x8012E934: returns a screen (the next screen after the style in King of the Ring
                                //   and modes 7 and up)
s32 func_8003D7C0(u32 str);     // 0x8003D7C0: strlen (C library; not in nm_libultra.h)

}  // namespace nm
