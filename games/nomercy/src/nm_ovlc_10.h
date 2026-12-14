// Declarations for nm_ovlc_10.cpp: ovl_c 0x80111158, the menu overlay's per-frame screen loop (input on the current
// menu screen's items, the per-screen handlers, screen changes, the transition-step hand-off and the menu sound).
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void menu_screens_frame();                                    // 0x80111158

// Not decompiled yet (main segment or another file):
// ovl_a (0x800D9960-0x800F2940)
s32 ovla_800EF478(s32 a0);                                    // 0x800EF478: takes / returns the byte 0x800457AA (title-screen demo counter?)
void ovla_800EF258();                                         // 0x800EF258
// ovl_c (0x80106760 and up)
s32 ovlc_801091F0();                                          // 0x801091F0: returns the game mode byte 0x800A9578
void ovlc_801094B8();                                         // 0x801094B8: steps 0x800A9592 toward 0 by 6 through 0x800A9596
void ovlc_80109928(s32 a0);                                   // 0x80109928
s32 ovlc_8010958C(s32 dir);                                   // 0x8010958C (dir -1 / +1)
void ovlc_801099A4();                                         // 0x801099A4
s16 ovlc_8010A908(s32 roster);                                // 0x8010A908: an attire index for a roster word (< 0 none)
s16 ovlc_8010A960(s32 roster, s32 attire, s32 dir);           // 0x8010A960: next / previous attire of a roster word
s32 ovlc_8010A9E8();                                          // 0x8010A9E8
s32 ovlc_8010B254(s32 slot, s32 roster, s32 flags, s32 a3);   // 0x8010B254: loads a wrestler model into a preview slot
void ovlc_8010B428(s32 slot, s32 index, s32 flags, s32 a3);   // 0x8010B428: 0x8010B254 with roster table entry `index`
s32 ovlc_8010B66C(u32 screen);                                // 0x8010B66C
s32 ovlc_8010BE34(u32 screen, s32 pad);                       // 0x8010BE34: the screen's new cursor for the repeat pad word
s32 ovlc_8010BF54(u32 screen, s32 pad);                       // 0x8010BF54: the same for screens 26 / 27
void ovlc_8010C85C();                                         // 0x8010C85C
void ovlc_8010F194();                                         // 0x8010F194
void ovlc_8010F3FC();                                         // 0x8010F3FC
void ovlc_80110254();                                         // 0x80110254
s32 ovlc_80110504(u32 item);                                  // 0x80110504: 0 = stop this frame
s16 ovlc_801106C4(s32 v, s32 a1, s32 a2);                     // 0x801106C4
s32 ovlc_80110C20(u32 screen, u32 item);                      // 0x80110C20: the item's confirm action: a screen id or < 0
void ovlc_80110FD0(s32 screen, s32 a1);                       // 0x80110FD0
s32 ovlc_80118064();                                          // 0x80118064
void ovlc_8011290C();                                         // 0x8011290C: empty (IDA nullsub_15)
void ovlc_8012D2A0(u32 item, s32 a1, s32 a2, s32 a3);         // 0x8012D2A0
void ovlc_8012D2EC(s32 a0);                                   // 0x8012D2EC
void ovlc_8012D614();                                         // 0x8012D614
void ovlc_8012D720();                                         // 0x8012D720
void ovlc_8012DD2C(s32 screen, s32 a1);                       // 0x8012DD2C
s32 ovlc_8012E4D0();                                          // 0x8012E4D0
void ovlc_80132628();                                         // 0x80132628
void ovlc_80132EB4();                                         // 0x80132EB4
s32 ovlc_801320B0(s32 pad);                                   // 0x801320B0
s32 ovlc_80133170();                                          // 0x80133170
s32 ovlc_80133668(u32 item);                                  // 0x80133668
void ovlc_80133CD8();                                         // 0x80133CD8
void ovlc_80133DF8();                                         // 0x80133DF8
void ovlc_8013437C();                                         // 0x8013437C
s32 ovlc_801343D4();                                          // 0x801343D4
void ovlc_80135534(s32 a0);                                   // 0x80135534
void ovlc_80136CC8(s32 a0);                                   // 0x80136CC8 (a0 = 0 passed; the callee does not read it)
s32 ovlc_80137B34(s32 screen);                                // 0x80137B34
s32 ovlc_8013A8B0();                                          // 0x8013A8B0
s32 ovlc_8013CC1C();                                          // 0x8013CC1C: 512 unless byte +2 of *g_pads[0] is 1, then -1
void ovlc_8013CDC0(s32 a0);                                   // 0x8013CDC0
s32 ovlc_8013D5A0(s32 pad);                                   // 0x8013D5A0
void ovlc_8013DA18();                                         // 0x8013DA18
s32 ovlc_8013DAB4();                                          // 0x8013DAB4
s32 ovlc_8013F450();                                          // 0x8013F450
s32 ovlc_8013F584();                                          // 0x8013F584
s32 ovlc_8013F8C4();                                          // 0x8013F8C4
s32 ovlc_801404D8();                                          // 0x801404D8
s32 ovlc_80140590();                                          // 0x80140590
void ovlc_80140950(s32 dir);                                  // 0x80140950
s32 ovlc_8014175C();                                          // 0x8014175C
void ovlc_8014227C();                                         // 0x8014227C
void ovlc_80143390();                                         // 0x80143390
s32 ovlc_80143EA0();                                          // 0x80143EA0
s32 ovlc_8014434C();                                          // 0x8014434C
s32 ovlc_80144E74();                                          // 0x80144E74
void ovlc_801463F0();                                         // 0x801463F0
void ovlc_80146610(s32 a0);                                   // 0x80146610

}  // namespace nm
