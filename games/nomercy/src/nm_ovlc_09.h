// Declarations for nm_ovlc_09.cpp: ovl_c (the menus) 0x801104E8-0x80111158: the match set-up screens' hint line, a
// numeric spinner, the L / R page switch between set-up screens (Royal Rumble kind, title at stake, rules), the
// set-up screen's input handler, placing the title holders in the selection slots, and entering a roster-select
// screen. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

// 0x801104E8 is not a function: it is the tail of ovlc_801104A0 (ovlc_08's group), decompiled with it there.
s32 setup_hints_draw(u32 item);                                         // 0x80110504
s32 setup_value_spin(s32 value, s32 id, s32 clamp);                     // 0x801106C4
s32 setup_page_switch(u32 screen, s32 dir);                             // 0x80110788
s32 setup_screen_input(u32 screen, u32 item);                           // 0x80110C20
void title_holders_to_slots(s32 set_count);                             // 0x80110DF4
void roster_group_extra_build(s32 n);                                   // 0x80110F58
void roster_select_enter(s32 screen, s32 setup);                        // 0x80110FD0

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up)
s32 ovlc_801091F0();                                                    // 0x801091F0: the game mode byte 0x800A9578 (s8)
void ovlc_80109264();                                                   // 0x80109264: resets the 50 selection slots (0x800A95A0, 12 bytes each) and 0x800BD948 / 0x8015B9E4
void ovlc_80109324(s32 a0);                                             // 0x80109324
void ovlc_8010ABD8(s32 slot, s32 roster, s32 attire);                   // 0x8010ABD8: selection slot `slot`: u16 0x800A95A0 + 12 slot = roster, u8 +2 = attire
void ovlc_8010B5D4(s32 screen, s32 cursor);                             // 0x8010B5D4: pushes screen | cursor << 8 on the 64-entry screen history (depth 0x8015832C)
s32 ovlc_8010CE74(u32 screen);                                          // 0x8010CE74: the Start-button handler by screen; returns a target
s32 ovlc_8010D44C(u32 screen, u32 item);                                // 0x8010D44C: the B-button handler by screen; returns a target (512 = back)
void ovlc_8010D874(s32 a0);                                             // 0x8010D874
s32 ovlc_8010F0A8(s32 target, u32 screen, u32 item);                    // 0x8010F0A8: goes to target (0x200 class: history pop, sound 1027; 0x400: enter screen)
s32 ovlc_801104A0(u32 text, s32 unused, s32 x_flag);                    // 0x801104A0: hint text at (x_flag > 0 ? 360 : 440, 208); -1 on Z, 1 on C-left, else 0
void ovlc_8012D918();                                                   // 0x8012D918
s32 ovlc_8012DF98();                                                    // 0x8012DF98: returns a screen
void ovlc_8012E2D0(u32 id);                                             // 0x8012E2D0: uses the id's low byte; sets 0x8015B80C = 0
s32 ovlc_8012E934();                                                    // 0x8012E934: returns a screen (used at one call site only)
void ovlc_8012E9F0();                                                   // 0x8012E9F0
void ovlc_80134140(s32 preset);                                         // 0x80134140: copies the default rule record 0x80091CA8 to 0x800AA044 (preset 0: none)
void ovlc_80135EE8();                                                   // 0x80135EE8: match_rules_build (match_rules.md)
s32 ovlc_801370A4();                                                    // 0x801370A4: non-zero when ovla_800D9AB0(8, i, 0) holds for some i in 1-6 (a title available? guess)
s32 ovlc_801371EC(s32 group);                                           // 0x801371EC: non-zero when roster group `group` has a usable entry
void ovlc_80137714(s32 screen);                                         // 0x80137714: sets up menu screen `screen` (record 0x80158360 + 312 screen)
void ovlc_8013B5F8(s32 a0);                                             // 0x8013B5F8: returns at once in game mode 7
void ovlc_8013B988(u32 id);                                             // 0x8013B988: title at stake 0x800AA084 = id & 0xF (-1 for item 34063)
void ovlc_801450E4(u32 item, u32 text, s32 a2);                         // 0x801450E4: opens the help page `text` (transition step 100)

}  // namespace nm
