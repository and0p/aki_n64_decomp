// Declarations for nm_ovlc_36.cpp: ovl_c 0x8012F518-0x80130887: screen 16 (the tournament's entrant / ranking
// table: layout, challenger pick and its actions 1116 / 1117) and the setup of screen 10's tournament views (the King
// of the Ring bracket and its fixed match schedules, the league table, the two-team series) and its next-match
// prompt. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 ranking_table_layout(s32 unused);                       // 0x8012F518
void ranking_table_reset_modes();                           // 0x8012F910
s32 ranking_challenge_targets(s32 rank);                    // 0x8012F9A8
s32 ranking_table_action(s32 action);                       // 0x8012FABC
void league_matches_init(s32 match);                        // 0x8012FCF8
s32 league_next_match();                                    // 0x8012FD8C
void league_table_layout();                                 // 0x8012FD9C
u32 bracket_schedule_rec(s32 entrants, s32 match);          // 0x80130004
void bracket_matches_init();                                // 0x80130028
u32 bracket_winner_dest(s32 match);                         // 0x801300F8
u32 bracket_match_round(s32 match);                         // 0x80130124
void bracket_table_layout(s32 keep_x);                      // 0x80130150
void series_desc_init();                                    // 0x8013035C
void series_table_layout();                                 // 0x801303B0
void tournament_extra_items_set();                          // 0x801305D4
s32 bracket_start();                                        // 0x80130718
void bracket_match_prompt();                                // 0x80130814

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 on)
void ovlc_8012D2A0(u32 item, s32 kind, s32 set, s32 clear); // 0x8012D2A0: item +72 / +79 from 0x801507D0[kind]; +74 = (+74 | set) & ~clear
void ovlc_8012EC60(s32 code);                               // 0x8012EC60: sets the three prompt-button items' texts from table 0x8014FE54 / 0x8014FEC0 (code & 0x80: screen 10's items 20-22)
s32 ovlc_8012EEB4();                                        // 0x8012EEB4: starts the tournament from screen 16 (ovlc_8012EF7C; 2 entrants: ovlc_8012F47C(4) or ovlc_80135EE8; 3+: bracket_start); returns a screen
void ovlc_8012F47C(s32 mode);                               // 0x8012F47C: screen 16's items 16 / 17 (buttons): texts from 0x8014FF70[mode & 0x7F] (0 = hidden); mode & 0x80 clears item 16's bit 0x8, else sets it
s32 ovlc_8014194C(s32 text);                                // 0x8014194C: returns a screen

}  // namespace nm
