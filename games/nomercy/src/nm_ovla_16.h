// ovl_a 0x800EA774-0x800EBB68 (shared menu / mode code, first overlay slot): the menu transition-step machine that the
// menu loop runs while 0x800A872C is non-zero, and two array shuffles. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void menu_transition_step(s32 step);                                   // 0x800EA774
void shuffle_words(u32 arr, s32 n);                                    // 0x800EB9C0
void shuffle_bytes(u32 arr, s32 n);                                    // 0x800EBA98

// Not decompiled yet (main segment or another file):
// ovl_a (0x800D9960-0x800F2940)
s32 ovla_800DD668(s32 a0, s32 a1, s32 a2);                             // 0x800DD668: empty, returns 0 (debug stub)
void ovla_800DD5A4(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4);            // 0x800DD5A4 (5th argument on the stack)
void ovla_800E2CAC();                                                  // 0x800E2CAC
void ovla_800E4F80(s32 a0);                                            // 0x800E4F80
void ovla_800E511C();                                                  // 0x800E511C
s32 ovla_800E51C8();                                                   // 0x800E51C8
s32 ovla_800E543C(s32 a0);                                             // 0x800E543C
s32 ovla_800E87E0(s32 target, s32 speed);                              // 0x800E87E0: moves the fade 0x801056D0 toward target; 0 once there
void ovla_800E883C(s32 page);                                          // 0x800E883C: draws text page `page` (table 0x800F8B28, < 26)
s32 ovla_800E8A14(s32 page);                                           // 0x800E8A14: prompt; 1 = A/B pressed, -1 = Start, 0 = none
s32 ovla_800E8BBC();                                                   // 0x800E8BBC
void ovla_800E8F74();                                                  // 0x800E8F74
void ovla_800E91D0(s32 a0);                                            // 0x800E91D0
void ovla_800E947C();                                                  // 0x800E947C
void ovla_800E9788();                                                  // 0x800E9788
void ovla_800E98A0();                                                  // 0x800E98A0
void ovla_800E99D0(s32 a0);                                            // 0x800E99D0
void ovla_800E9C50(s32 cursor);                                        // 0x800E9C50
void ovla_800E9CA0();                                                  // 0x800E9CA0
void ovla_800E9D48(s32 a0);                                            // 0x800E9D48
void ovla_800EA1F4();                                                  // 0x800EA1F4
s32 ovla_800EA24C();                                                   // 0x800EA24C
s32 ovla_800EA368();                                                   // 0x800EA368
void ovla_800EA46C();                                                  // 0x800EA46C: empty (IDA nullsub_13)
void ovla_800EA474();                                                  // 0x800EA474
void ovla_800EA5D0(s32 a0);                                            // 0x800EA5D0
s16 ovla_800EA5F0();                                                   // 0x800EA5F0: match-kind code (low byte kind, byte 1 style)
void ovla_800EF258();                                                  // 0x800EF258
void ovla_800F2860(s32 a0);                                            // 0x800F2860
// ovl_c (second slot, 0x80106760 and up; the same addresses hold other code when ovl_b / ovl_d are loaded)
s32 ovlc_801091F0();                                                   // 0x801091F0: returns the game mode byte 0x800A9578
void ovlc_801100B4();                                                  // 0x801100B4
s32 ovlc_80118064();                                                   // 0x80118064
void ovlc_8012D2EC(s32 a0);                                            // 0x8012D2EC
s16 ovlc_80130B38(s32 a0, u32 a1);                                     // 0x80130B38
void ovlc_801392F0();                                                  // 0x801392F0
s16 ovlc_8013B24C(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4);             // 0x8013B24C (5th argument on the stack)
void ovlc_801409E0(s32 a0, s32 a1, s32 a2);                            // 0x801409E0
void ovlc_8014419C(s32 a0);                                            // 0x8014419C
s16 ovlc_80144FE0(s32 a0);                                             // 0x80144FE0
void ovlc_801453D4();                                                  // 0x801453D4
void ovlc_80145FC4(u32 a0);                                            // 0x80145FC4

} // namespace nm
