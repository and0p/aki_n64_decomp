// Declarations for nm_ovlc_35.cpp: ovl_c (the menus) 0x8012E2F4-0x8012F518: the Royal Rumble line-up screen
// (screen 8), the entrant-count screen (screen 9), the options screen's enter / cancel and item labels (screen 18),
// and game mode 15's ranking tournament (stages, places 0x800A97F8, the entrant map 0x800A9808). Static decomp, not
// yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 lineup_screen_init(s32 edit);                                       // 0x8012E2F4
s32 lineup_screen_input();                                              // 0x8012E4D0
s32 lineup_counts_apply(s32 from_screen);                               // 0x8012E670
void entrant_count_item_init(u32 item, s32 count);                      // 0x8012E784
s32 entrant_count_screen_init();                                        // 0x8012E934
s32 entrant_count_apply();                                              // 0x8012E9F0
s32 options_screen_enter(s32 kind);                                     // 0x8012EB48
void options_backup_restore();                                          // 0x8012EC18
void option_items_label(s32 page);                                      // 0x8012EC60
void tourney_roster_snapshot();                                         // 0x8012ED50
s32 tourney_pair_slots_reset();                                         // 0x8012EE3C
s32 tourney_stage_next();                                               // 0x8012EEB4
void tourney_stage_entrants();                                          // 0x8012EF7C
void tourney_places_assign(s32 winner);                                 // 0x8012F344
void tourney_items_label(s32 page);                                     // 0x8012F47C

// Not decompiled yet (main segment or another file):
// ovl_a (0x800D9960-0x800F2940)
void ovla_800E2CAC();                                                   // 0x800E2CAC: packs the options and pads' button configurations into the save and writes it (nm_ovla_08)
void ovla_800E2E88();                                                   // 0x800E2E88: the reverse: options and button bytes from the save (nm_ovla_08)
// ovl_c (0x80106760 and up)
s32 ovlc_801091F0();                                                    // 0x801091F0: the game mode byte 0x800A9578 (s8)
void ovlc_80109264();                                                   // 0x80109264: empties the 50 selection slots (0x800A95A0, 12 bytes each)
void ovlc_8010ABD8(s32 slot, s32 roster, s32 attire);                   // 0x8010ABD8: selection slot `slot`: u16 0x800A95A0 + 12 slot = roster, u8 +2 = attire
void ovlc_8010AC34(s32 slot, s32 roster, s32 attire);                   // 0x8010AC34: a second copy of 0x8010ABD8
s32 ovlc_8010AD10(s32 entrant);                                         // 0x8010AD10: entrant's u8 +3 (0x800A95A3 + 12 entrant): its controller (0 CPU, else decomp + 1)
s32 ovlc_80130718();                                                    // 0x80130718: returns a screen
s32 ovlc_80130888();                                                    // 0x80130888: returns a screen
void ovlc_80135EE8();                                                   // 0x80135EE8: match_rules_build (match_rules.md)

}  // namespace nm
