// Declarations for nm_ovlc_07.cpp: ovl_c 0x8010DAF8-0x8010F0A4, the menus' item-action dispatcher (what choosing a
// menu item does, by its action code 1024-1124: entering the game modes, picking wrestlers, rules, Pay Per View,
// edit and option pages). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 menu_item_action(u32 menu, s32 action, u32 item);  // 0x8010DAF8

// Not decompiled yet (main segment or another file):
s32 func_8003D7C0(u32 str);                       // 0x8003D7C0: strlen (C library; not in nm_libultra.h)
s32 ovla_800ED0D8();                              // 0x800ED0D8: Championship entry; 23 makes the caller run ovlc_8012EC60(259)
s32 ovla_800ED28C();                              // 0x800ED28C: run after entrant 0 is set to roster word 3072 (1064)
s32 ovlc_801091F0();                              // 0x801091F0: the game mode byte 0x800A9578 (s8)
void ovlc_80109264();                             // 0x80109264: clears the 50 entrant slots (0x8010ABD8(i, -1, -1)), pick count 0x800BD948 = 0
s32 ovlc_8010958C(s32 a0);                        // 0x8010958C: (its v0 is used as the result for a0 = 1)
void ovlc_80109324(s32 a0);                       // 0x80109324: called with the word 0x80147F20
s32 ovlc_8010A19C();                              // 0x8010A19C: returns a screen / action code
s32 ovlc_8010A2E8();                              // 0x8010A2E8: returns a screen / action code
s32 ovlc_8010A89C(s32 word, s32 kind);            // 0x8010A89C: non-zero = the roster word cannot be picked (a guess)
s32 ovlc_8010A908(s32 word);                      // 0x8010A908: s16 result stored at 0x800A9588; negative = none
void ovlc_8010ABD8(s32 slot, s32 word, s32 kind); // 0x8010ABD8: sets entrant slot `slot` (roster word, kind & 3)
s32 ovlc_8010B05C();                              // 0x8010B05C
s32 ovlc_8010B63C(s32 back);                      // 0x8010B63C: the screen `back` entries down the history (0x80158218), or -1
s32 ovlc_8010B66C(u32 menu);                      // 0x8010B66C: pops the history and returns to that screen; returns it
s32 ovlc_8010C928();                              // 0x8010C928: returns a screen (26 / 27 tested by the caller)
void ovlc_8010CC24();                             // 0x8010CC24: ovlc_801091F0(), then ovlc_8010CC38
s32 ovlc_8010D44C(u32 menu, u32 item);            // 0x8010D44C
void ovlc_8010D874(s32 kind);                     // 0x8010D874: rules / match style for the game mode (0 = the defaults via 0x800E4420)
void ovlc_8012D2EC(s32 a0);                       // 0x8012D2EC
void ovlc_8012D918();                             // 0x8012D918: Royal Rumble items 34082-34084 set the category (match_rules.md)
s32 ovlc_8012DF98();                              // 0x8012DF98
s32 ovlc_8012E2D0(s32 value);                     // 0x8012E2D0
s32 ovlc_8012E2F4(s32 a0);                        // 0x8012E2F4
s32 ovlc_8012E670(s32 a0);                        // 0x8012E670
s32 ovlc_8012E934();                              // 0x8012E934
void ovlc_8012E9F0();                             // 0x8012E9F0
s32 ovlc_8012EB48(s32 a0);                        // 0x8012EB48
void ovlc_8012EC60(s32 a0);                       // 0x8012EC60
s32 ovlc_8012FABC(s32 action);                    // 0x8012FABC
void ovlc_80130718();                             // 0x80130718
s32 ovlc_801326E0(s32 code);                      // 0x801326E0
s32 ovlc_80133270(u32 rules);                     // 0x80133270: tested on the rule record 0x800AA044; non-zero -> prompt 1027
void ovlc_80133478(s32 a0);                       // 0x80133478
void ovlc_80134140(s32 a0);                       // 0x80134140
void ovlc_801353F8(s32 value);                    // 0x801353F8
void ovlc_80135534(s32 a0);                       // 0x80135534
void ovlc_80135728(s32 a0);                       // 0x80135728
void ovlc_80135EE8();                             // 0x80135EE8
void ovlc_80136784(s32 a0);                       // 0x80136784
s32 ovlc_801370A4();                              // 0x801370A4: non-zero -> ovlc_8013B5F8(26)
s32 ovlc_8013765C(s32 cursor, u32 menu);          // 0x8013765C: a new cursor (>= 0) or negative
void ovlc_801378B8(s32 screen);                   // 0x801378B8
void ovlc_80137C28(s32 screen);                   // 0x80137C28
s32 ovlc_801394BC(s32 cursor);                    // 0x801394BC
void ovlc_80139B48();                             // 0x80139B48
s32 ovlc_80139E90(s32 value);                     // 0x80139E90
s32 ovlc_8013A0A4(s32 value);                     // 0x8013A0A4
s32 ovlc_8013B5F8(s32 a0);                        // 0x8013B5F8
void ovlc_8013B988(s32 value);                    // 0x8013B988
s32 ovlc_8013BABC(s32 value);                     // 0x8013BABC: 1124 makes 1110 run ovlc_8010A2E8
s32 ovlc_8013C91C(s32 cursor);                    // 0x8013C91C
s32 ovlc_8013CDC0(s32 value);                     // 0x8013CDC0
void ovlc_80140D98(s32 a0);                       // 0x80140D98
s32 ovlc_8014110C();                              // 0x8014110C
s32 ovlc_8014130C();                              // 0x8014130C
void ovlc_801416A0();                             // 0x801416A0
s32 ovlc_8014194C(s32 text);                      // 0x8014194C: called with 20747, 20760 and item values (text ids?)
void ovlc_80142780(s32 a0);                       // 0x80142780
s32 ovlc_80142B48();                              // 0x80142B48
void ovlc_801430DC(s32 a0);                       // 0x801430DC
void ovlc_8014365C();                             // 0x8014365C
s32 ovlc_80143698(s32 action);                    // 0x80143698
void ovlc_801445CC(s32 action);                   // 0x801445CC
s32 ovlc_80144A38(s32 a0);                        // 0x80144A38
s32 ovlc_80144BB8();                              // 0x80144BB8: compared with the current screen 0x800457A4

}  // namespace nm
