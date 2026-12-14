// Declarations for nm_ovlc_06.cpp: ovl_c (the menus) 0x8010C8D4-0x8010DAF8: the mode set-up menus' button handlers
// (Start / B on a menu screen), the "all entrants picked" check, applying the remembered set-up bytes (title, entrant
// count) before match_rules_build, the per-mode set-up presets and a style text id. Static decomp, not yet run
// against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void marker_slot_clear(u32 rec, s32 index);                                   // 0x8010C8D4
s32 entrants_confirm();                                                       // 0x8010C928
void match_setup_apply();                                                     // 0x8010CC24 (+ fragment 0x8010CC38)
s32 menu_on_start(u32 screen, s32 action);                                    // 0x8010CE74
s32 mode_style_text_id();                                                     // 0x8010D3B0
s32 menu_on_back(u32 screen, u32 item);                                       // 0x8010D44C
void setup_bytes_reset(s32 kind);                                             // 0x8010D874

// Not decompiled yet (main segment or another file):
s32 ovlc_801091F0();                                                          // 0x801091F0: the game mode byte 0x800A9578 (s8)
void ovlc_80109264();                                                         // 0x80109264
s32 ovlc_8010A19C();                                                          // 0x8010A19C: result is the next screen code
s32 ovlc_8010A2E8();                                                          // 0x8010A2E8: result is the next screen code
s32 ovlc_8010ABA0();                                                          // 0x8010ABA0: counts the 50 12-byte entrant records at 0x800A95A0 with s16 +0 > 0
s32 ovlc_8010B05C();                                                          // 0x8010B05C
s32 ovlc_8010B1C8(s32 counter);                                               // 0x8010B1C8: a preview choice from the counter (mode 14 / tag / category 0x10000 cases)
void ovlc_8010B5D4(s32 screen, s32 cursor);                                   // 0x8010B5D4
s32 ovlc_8010B63C(s32 a0);                                                    // 0x8010B63C: 18 tested
s32 ovlc_8010DAF8(u32 screen, s32 action, u32 item);                          // 0x8010DAF8: an item's A action (sets the game mode on entering a mode)
void ovlc_8012D2EC(s32 a0);                                                   // 0x8012D2EC: called with (s8)0x800A9460
void ovlc_8012D918();                                                         // 0x8012D918: sets the category word from the style item
void ovlc_8012E0A8(s32 a0);                                                   // 0x8012E0A8
void ovlc_8012E2D0(s32 a0);                                                   // 0x8012E2D0
s32 ovlc_8012E2F4(s32 a0);                                                    // 0x8012E2F4: its v0 is used as the next screen code
void ovlc_8012E670(s32 a0);                                                   // 0x8012E670
void ovlc_8012E9F0();                                                         // 0x8012E9F0
s32 ovlc_8012EB48(s32 a0);                                                    // 0x8012EB48
s32 ovlc_80130718();                                                          // 0x80130718
s32 ovlc_801326E0(s32 a0);                                                    // 0x801326E0: called with an item value or -1098 / -1099
s32 ovlc_80133270(u32 rules);                                                 // 0x80133270: called with the rule record 0x800AA044
void ovlc_801337A8(s32 a0);                                                   // 0x801337A8
void ovlc_80133DF8();                                                         // 0x80133DF8
void ovlc_80134140(s32 a0);                                                   // 0x80134140
void ovlc_801353F8(s32 a0);                                                   // 0x801353F8
void ovlc_80135534(s32 a0);                                                   // 0x80135534
void ovlc_80135728(s32 a0);                                                   // 0x80135728
void ovlc_80135EE8();                                                         // 0x80135EE8: match_rules_build (match_rules.md)
void ovlc_80136784(s32 a0);                                                   // 0x80136784
s32 ovlc_8013A0A4(s32 a0);                                                    // 0x8013A0A4
s32 ovlc_8013ABD0();                                                          // 0x8013ABD0: result stored as the s16 at 0x801581C0
void ovlc_8013B988(s32 a0);                                                   // 0x8013B988
s32 ovla_800ED28C();                                                          // 0x800ED28C: result is the next screen code

}  // namespace nm
