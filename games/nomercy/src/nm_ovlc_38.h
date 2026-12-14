// Declarations for nm_ovlc_38.cpp: ovl_c 0x801318E0-0x801326DF (menus): screen 10's input when it shows a two-team
// series (the line-up order editor, each side on its own pad), the animated swap of two entrants on screen 10, the
// entrants' controller bytes from the screen's items, and saving the remembered set-up into its preset. Static decomp,
// not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 series_order_input(u32 pad);                         // 0x801318E0
void bracket_swap_finish(s32 a, s32 b);                  // 0x80131ED8
s32 bracket_screen_input(u32 pad);                       // 0x801320B0
void entrants_ctrl_from_items(s32 all_one, s32 value);   // 0x80132430
s32 bracket_entry_pick(s32 mode, s32 entry);             // 0x801324E8
void setup_preset_save();                                // 0x80132628

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up)
s32 ovlc_8013105C(s32 dir);                              // 0x8013105C: the next / previous match (dir +-1, wrapping
                                                         //   0-9 from 0x800A1114) whose two entrants (0x800A84FE /
                                                         //   0x800A84FF) are both set; -1 when dir is 0
s32 ovlc_801312C4(u32 pad);                              // 0x801312C4: screen 10 input for bracket kind 1 (returns -1)
s32 ovlc_801312CC(u32 pad);                              // 0x801312CC: screen 10 input for other bracket kinds
s32 ovlc_80131860(s32 start, s32 count, s32 picked, s32 step);  // 0x80131860: the next order-editor row from
                                                         //   start by step: rows 0..count-1 and 5 (done), wrapping
                                                         //   through -1 / 6; skips `picked` and 5 when picked >= 0
s32 ovlc_801326E0(s32 code);                             // 0x801326E0: a menu action (here 1602)
void ovlc_80134140(s32 a0);                              // 0x80134140

}  // namespace nm
