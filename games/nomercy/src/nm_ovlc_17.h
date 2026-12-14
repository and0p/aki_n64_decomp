// Declarations for nm_ovlc_17.cpp: ovl_c (the menus) 0x801196E8-0x8011A81C, display-list drawers of three menu
// screens' fixed parts: the Pay Per View card header and match strip (screen 15), the per-screen backdrop layers,
// and the Survival results page (screen 24). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void ppv_card_header_draw(u32 *dl);                           // 0x801196E8
void menu_backdrop_draw(u32 *dl, s32 kind, s32 screen);       // 0x80119F1C
void survival_results_draw(u32 *dl);                          // 0x8011A250

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up)
u32 ovlc_801131CC(s32 index);                                 // 0x801131CC: a name string's address: text_buf_get(index | 0x10000, 22)
                                                              //   (filled by ovlc_80113124 when its first byte is 0xFF), or 0x801488B8
void ovlc_80114294(u32 *dl, s32 image, s32 x0, s32 y0, s32 x1, s32 y1, s32 alpha);  // 0x80114294: image `image` (u16;
                                                              //   via ovla_800E06D8) as a screen quad (x0, y0)-(x1, y1) with prim
                                                              //   alpha (u8); swapped corners mirror it; image 17824 tints it
void ovlc_80118424(u32 *dl, s32 kind);                        // 0x80118424: ovlc_80118070(dl, 0x80149030 + 8 * kind)
void ovlc_8011846C(u32 *dl, s32 screen);                      // 0x8011846C
void ovlc_80118E4C(u32 *dl, s32 screen);                      // 0x80118E4C: by game mode (ovlc_801091F0)
void ovlc_801189A8(u32 *dl, s32 index);                       // 0x801189A8 (index -1 = none)

}  // namespace nm
