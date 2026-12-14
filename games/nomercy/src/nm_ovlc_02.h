// Declarations for nm_ovlc_02.cpp: ovl_c's menu-screen widget layer (0x801079B4-0x80108C54): per-item animation
// (fade, slide, scroll, bounce) into a transform record, the 43 screen records' set-up, the 96-slot pool of item
// render nodes, a screen's visibility / slide-in update, item highlight flags, and the menu overlay's init / teardown.
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void menu_item_animate(u32 item, u32 flags, u32 out, f32 scale, u32 screen, s32 list_index);  // 0x801079B4
void menu_screens_clear_word6();                                              // 0x80108550
void menu_screens_init();                                                     // 0x80108574
s32 menu_slots_count_free();                                                  // 0x80108630
u32 menu_slot_find_free();                                                    // 0x80108664
void menu_slot_set_bbox_quad(u32 item, u32 slot);                             // 0x8010869C
void menu_screen_nodes_alloc(u32 screen);                                     // 0x801087B8
void menu_screen_nodes_free(u32 screen);                                      // 0x8010895C
s32 menu_screen_update(u32 screen, u32 flags, s32 index);                     // 0x801089B0
void menu_ovl_init();                                                         // 0x80108B10
void menu_ovl_free();                                                         // 0x80108BB0
u32 menu_item_flags(s32 index, u32 item, u32 screen, u32 flags);              // 0x80108BF8

// Not decompiled yet (main segment or another file):
// ovl_c: an item's scroll position for list index `index` by its template type (u8 +15 & 0xF): types 1 / 5 ->
// index << 7, types 2 / 6 / 23 -> index, everything else (0, 3, 4, 7-22, 24+) -> index << 6 (jump table 0x80153EA0).
s32 ovlc_80107968(u32 item, s32 index);                                       // 0x80107968
void ovlc_801067B4();                                                         // 0x801067B4
u32 ovlc_8011388C(u32 node, u32 at);                                          // 0x8011388C: result kept at root +4
void ovlc_8010A458();                                                         // 0x8010A458
void ovlc_8011C5B0();                                                         // 0x8011C5B0

}  // namespace nm
