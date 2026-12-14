// Declarations for nm_ovlc_03.cpp: ovl_c 0x80108C54-0x8010A070: the menu overlay's per-frame update (display-list
// buffer swap, camera fly-in between screens, all 43 screens' items, the fade, the exit into game_thread's overlay
// flags), line-up / entrant resets, the wrestler-select roster-group carousel (screens 26 / 27), the scrolling of
// screen 10 (a two-cursor grid and a paged strip), and the last fall's result for the results screens.
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 menu_frame();                                           // 0x80108C54
s32 game_mode_get();                                        // 0x801091F0
void lineup_clear();                                        // 0x801091FC
void entrant_stats_default(u32 rec);                        // 0x80109238
void entrants_reset_all();                                  // 0x80109264
void entrants_reset_from_1();                               // 0x801092CC
void roster_pages_matrices(s32 sliding);                    // 0x80109324
void roster_pages_slide_step();                             // 0x801094B8
s32 roster_group_step(s32 dir);                             // 0x8010958C
s32 roster_pages_slide_to(s32 group);                       // 0x8010972C
void scroll_spring(s32 lo, s32 hi, u32 pos, u32 vel);       // 0x801097E8
void screen10_strip_place();                                // 0x80109878
s32 screen10_strip_scroll(s32 page);                        // 0x80109928
s32 screen10_grid_scroll();                                 // 0x801099A4
s32 fall_cause_code(u32 cause);                             // 0x80109EF8
void last_fall_result(u32 rec, s32 b2);                     // 0x80109FF4
s32 tournament_match_byte2(s32 match);                      // 0x8010A05C

// Not decompiled yet (main segment or another file):
// ovl_c (another group): an item's draw from its transform record (`xform`, 28 bytes filled by menu_item_animate),
// with its flags, its index in the screen and the screen's index (stack argument).
void ovlc_80107498(u32 item, u32 xform, u32 flags, s32 index, s32 screen_index);  // 0x80107498
void ovlc_80111158();                                       // 0x80111158: the menu loop (input, transition steps)
void ovlc_80117A84(u32 dl_ptr, s32 fade);                   // 0x80117A84: draws into the list at *dl_ptr (fade level)
void ovlc_8011A81C(u32 dl_ptr, s32 screen);                 // 0x8011A81C: draws into the list at *dl_ptr (screen)
void ovlc_8012D2EC(s32 a0);                                 // 0x8012D2EC: called with the screen to start on
s32 ovlc_801371EC(s32 group);                               // 0x801371EC: non-zero when roster group `group` has a
                                                            //   member that can be picked
void ovlc_801463F0();                                       // 0x801463F0: per-frame update during the camera fly-in
void ovlc_80146574();                                       // 0x80146574: frees the menu backdrop objects
void ovlc_80146610(s32 show);                               // 0x80146610: bit 0x80 of three node bytes (0 sets it)
void ovlc_8010ABD8(s32 entrant, s32 roster, s32 b2);        // 0x8010ABD8: entrant u16 +0 = roster, u8 +2 = b2

}  // namespace nm
