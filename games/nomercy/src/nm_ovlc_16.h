// Declarations for nm_ovlc_16.cpp: ovl_c (menus, match set-up) set-up screen header graphics, the three-card mode
// picker and the set-up tab bar (MATCH / PLAYER / ARENA / RULES / BELT ...) display lists (0x8011851C-0x801196E8).
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void setup_header_draw(u32 *dl, s8 title, s8 subtitle, s8 wide_subtitle);  // 0x8011851C
void mode_cards_draw(u32 *dl, s32 sel);                                     // 0x801189A8
void setup_tabs_draw(u32 *dl, s32 screen);                                  // 0x80118E4C
void setup_tabs_draw_page(u32 *dl, s32 screen, s32 page);                   // 0x80118F78

// Not decompiled yet (main segment or another file):
s32 ovlc_801370A4();  // 0x801370A4: 1 when any of item_table_check(8, i, 0) for i = 0..6 is non-zero (low byte), else 0

}  // namespace nm
