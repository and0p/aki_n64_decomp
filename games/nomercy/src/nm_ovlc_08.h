// Declarations for nm_ovlc_08.cpp: ovl_c 0x8010F0A8-0x801104FF: menu event codes, the pad and music the menus use,
// the winner's theme, and the tournament screens' result steps (King of the Ring bracket, the ranking table, a
// two-team series, a league): the result animation, bracket line geometry, advancing winners, the next match's
// line-up and saving the tournament. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 menu_event_resolve(s32 code, u32 item, s32 arg);    // 0x8010F0A8
s32 player_pad_port();                                  // 0x8010F170
void menu_pad_select();                                 // 0x8010F194
s32 winner_theme_track();                               // 0x8010F2E4
void menu_music_update();                               // 0x8010F3FC
s32 result_anim_tick(s32 hold);                         // 0x8010F558
s32 league_result_step(u32 rec);                        // 0x8010F5A0
void entrant_results_copy(s32 entrant, s32 slot);       // 0x8010F688
s32 series_result_step(u32 rec);                        // 0x8010F6CC
s32 ranking_result_step(u32 rec);                       // 0x8010F900
s32 bracket_line_get(s16* out);                         // 0x8010FBE4 (+ fragment 0x8010FD18)
void bracket_marker_move(const s16* line);              // 0x8010FD48
s32 bracket_result_step(u32 rec);                       // 0x8010FE8C
void tournament_lineup_set(s32 entrant);                // 0x801100B4 (+ fragment 0x80110200)
void tournament_screen_frame();                         // 0x80110254 (+ fragment 0x80110340)
s32 prompt_text_buttons(s32 text, s32 unused, s32 right); // 0x801104A0 (+ fragment 0x801104E8)

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 on)
s32 ovlc_801091F0();                                    // 0x801091F0: the game mode byte 0x800A9578 (s8)
s32 ovlc_8010DAF8(u32 item, s32 code, s32 arg);         // 0x8010DAF8: handles menu event code 1024-1124 (enters a screen, sets the game mode); returns the next code
s32 ovlc_8010AD10(s32 entrant);                         // 0x8010AD10: entrant's u8 +3 (0x800A95A3 + 12 * entrant): its controller (0 = CPU, else decomp + 1, as read here)
s32 ovlc_8010ADC4(u32 entrant);                         // 0x8010ADC4: entrant's s16 +0 (roster word), 0 for entrant >= 50
s32 ovlc_8010ADF4(u32 entrant);                         // 0x8010ADF4: entrant's u8 +2 (name bank), 0 for entrant >= 50
u32 ovlc_8010BDF0(s32 n);                               // 0x8010BDF0: walks the 4 counts at 0x8009ED24: (bucket & 3) << 8 | start of n's bucket
void ovlc_80109FF4(u32 rec, s32 result);                // 0x80109FF4: fills an 8-byte match record: +2 = result, +0 / +1 from 0x800A84B4, +4 = time + 240
s32 ovlc_8010A0B4(s32 a, s32 b, s32 result);            // 0x8010A0B4: league result of a vs b (1 / 2 swapped when b < a) into the record 0x800A84F0
s32 ovlc_8012FD8C();                                    // 0x8012FD8C: returns -1
void ovlc_80145620();                                   // 0x80145620: league standings: 0x800A97F8[i] = 2 per win, 1 per draw
u32 ovlc_80145E38();                                    // 0x80145E38: league tie / order bit mask (low 16 bits tested here)
void ovlc_8012F518(s32 a0);                             // 0x8012F518: lays out the ranking table's items
void ovlc_8012D2A0(u32 item, s32 kind, s32 set, s32 clear); // 0x8012D2A0: item +72 / +79 from 0x801507D0[kind]; +74 = (+74 | set) & ~clear
void ovlc_80147A20(u32 desc, s32 index, s16* out);      // 0x80147A20: bracket geometry of match `index` (desc 0x800A10F8): s16[6] = entrant A x, y, entrant B x, y, match x, y
u32 ovlc_801300F8(s32 match);                           // 0x801300F8: the bracket's "winner goes to" byte of a match (0 = final; | 0x80 = side B; & 0xF match)
void ovlc_80130E98(s32 dir);                            // 0x80130E98: moves the match cursor 0x800A1114 (2 = first undecided match, also loads its pair)
void ovlc_80130814();                                   // 0x80130814: the next-match prompt (ovlc_8012EC60 134 / 135)
s32 ovlc_8013B24C(s32 a0, s32 a1, s32 a2, s32 a3, s32 screen); // 0x8013B24C: leaves the menus for a match / screen; returns the new screen

}  // namespace nm
