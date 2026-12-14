// Declarations for nm_ovlc_05.cpp: ovl_c 0x8010B4A0-0x8010C8D4 (menus): the entrant-table swap, the menu-screen
// history (push / peek / back), d-pad cursor movement on a screen's navigation table and on the 3 x 3 wrestler grid,
// line-up lookups, and the cursor sparkle pool. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void entrants_swap(s32 a, s32 b);                                    // 0x8010B4A0
void menu_history_clear();                                           // 0x8010B5A8
void menu_history_push(s32 screen, s32 cursor);                      // 0x8010B5D4
s32 menu_history_peek(s32 back);                                     // 0x8010B63C
s32 menu_history_back(u32 rec);                                      // 0x8010B66C
s32 lineup_slot_of(s32 index);                                       // 0x8010BDF0
s32 menu_cursor_move(u32 rec, u32 buttons);                          // 0x8010BE34
s32 entrant_code_full(s32 code);                                     // 0x8010BF14
s32 wrestler_grid_cursor_move(u32 rec, u32 buttons);                 // 0x8010BF54
s32 roster_group_count_selectable(s32 group);                        // 0x8010C650
void menu_sparkle_spawn(u32 rec, s32 item);                          // 0x8010C71C
void menu_sparkles_update();                                         // 0x8010C85C

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up)
s32 ovlc_801091F0();                                                 // 0x801091F0: returns the game mode byte 0x800A9578
void ovlc_80109264();                                                // 0x80109264: resets the 50 entrants, 0x800BD948 = 0, 0x8015B9E4 = 0
void ovlc_80109324(s32 a0);                                          // 0x80109324
s32 ovlc_8010972C(s32 group);                                        // 0x8010972C: sets 0x80147F20 = 1; returns a screen (26 / 27)
s32 ovlc_8010A908(s32 code);                                         // 0x8010A908: first i < 4 with 0x8010A89C(code, i), else -1
void ovlc_8010AC5C(s32 entrant);                                     // 0x8010AC5C: negates entrant's code (0x800A95A0) when > 0
s32 ovlc_8010B1C8(s32 entrant);                                      // 0x8010B1C8: the entrant's side / pad (by mode)
void ovlc_8010C8D4(u32 sparkle, s32 index);                          // 0x8010C8D4
void ovlc_80110DF4(s32 a0);                                          // 0x80110DF4
void ovlc_8012D2EC(s32 a0);                                          // 0x8012D2EC
s32 ovlc_8012E2F4(s32 a0);                                           // 0x8012E2F4 (result unused here)
void ovlc_8012FABC(s32 a0);                                          // 0x8012FABC
void ovlc_80132D88();                                                // 0x80132D88
void ovlc_80133478(s32 a0);                                          // 0x80133478
void ovlc_80135534(s32 a0);                                          // 0x80135534
void ovlc_80135728(s32 a0);                                          // 0x80135728
s32 ovlc_801370FC(s32 code);                                         // 0x801370FC
s32 ovlc_801371EC(s32 group);                                        // 0x801371EC: non-zero when the group has a selectable wrestler
s32 ovlc_80137318(s32 group, s32 code);                              // 0x80137318: code's position in the group
s32 ovlc_801373E4(s32 code);                                         // 0x801373E4
void ovlc_80137714(s32 screen);                                      // 0x80137714
s32 ovlc_8013BABC(s32 a0);                                           // 0x8013BABC: returns a screen
void ovlc_80140D08();                                                // 0x80140D08
void ovlc_801415C0();                                                // 0x801415C0
s32 ovlc_8014194C(s32 text);                                         // 0x8014194C: returns a screen
void ovlc_80142780(s32 a0);                                          // 0x80142780
void ovlc_801430DC(s32 a0);                                          // 0x801430DC
void ovlc_80143698(s32 a0);                                          // 0x80143698
void ovlc_801445CC(s32 a0);                                          // 0x801445CC

}  // namespace nm
