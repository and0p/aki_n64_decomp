// Declarations for nm_ovlc_04.cpp (ovl_c 0x8010A070-0x8010B49C): the menu overlay's entry (fresh start or return
// from a match: results, title changes, the next screen by game mode), the 50-entry selection table 0x800A95A0
// (roster word / attire per pick), the random wrestler pick, the four slots' names / pads / match outcome, the title
// winner, and the preview-model loader. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 pair_result_get(s32 a, s32 b);                          // 0x8010A070
s32 pair_result_set(s32 a, s32 b, s32 result);              // 0x8010A0B4
void menu_screen_save();                                    // 0x8010A158
s32 title_match_award();                                    // 0x8010A19C
s32 menu_after_match_screen();                              // 0x8010A2E8
void menu_enter();                                          // 0x8010A458
void menu_return_nop();                                     // 0x8010A894 (nullsub_14)
s32 entrant_taken(s32 roster, u32 attire);                  // 0x8010A89C
s32 entrant_free_attire(s32 roster);                        // 0x8010A908
s32 entrant_attire_cycle(s32 roster, s32 attire, s32 step); // 0x8010A960
s32 roster_pick_random();                                   // 0x8010A9E8
s32 entrants_count();                                       // 0x8010ABA0
void entrant_set(s32 i, s32 roster, s32 attire);            // 0x8010ABD8
void entrant_set_full(s32 i, s32 roster, s32 attire, s32 b3);  // 0x8010AC00
void entrant_set_b(s32 i, s32 roster, s32 attire);          // 0x8010AC34
void entrant_disable(s32 i);                                // 0x8010AC5C
u32 entrant_short_name(u32 i);                              // 0x8010AC98
u32 entrant_name(u32 i);                                    // 0x8010ACD4
u8 entrant_byte3(s32 i);                                    // 0x8010AD10
u8 side_byte3(s32 side);                                    // 0x8010AD2C
u32 side_name(s32 side);                                    // 0x8010AD64
s32 entrant_roster(u32 i);                                  // 0x8010ADC4
s32 entrant_attire(u32 i);                                  // 0x8010ADF4
s32 slot_name_id(s32 slot);                                 // 0x8010AE24
s32 slot_bank(s32 slot);                                    // 0x8010AE38
u32 slot_short_name(s32 slot);                              // 0x8010AE4C
u32 slot_name(s32 slot);                                    // 0x8010AE88
s32 slot_pad(s32 slot);                                     // 0x8010AEC4
s32 slot_match_outcome(u32 slot);                           // 0x8010AED8
s32 slot_step(s32 slot, s32 dir);                           // 0x8010AFD4
s32 title_winner_find();                                    // 0x8010B05C
s32 entrant_team_first(s32 i);                              // 0x8010B1C8
s32 preview_model_set(s32 slot, s32 roster, s32 flags, s32 a3);         // 0x8010B254
s32 preview_model_set_entrant(s32 slot, s32 i, s32 flags, s32 a3);      // 0x8010B428
s32 preview_model_set_slot(s32 slot, s32 player, s32 flags, s32 a3);    // 0x8010B468

// Not decompiled yet (main segment or another file):
void ovlc_80109FF4(u32 rec, s32 result);    // 0x80109FF4: fills an 8-byte match record (+0/+1 from 0x800A84B4, +2 result, +4 code)
s32 ovlc_801091F0();                        // 0x801091F0: the game mode byte 0x800A9578 (s8)
s32 ovlc_80138360();                        // 0x80138360: the match result code from the cause word 0x800A10EC
s32 ovlc_80139A44(s32 result);              // 0x80139A44: Pay Per View card screen set-up after a match; returns a screen
void ovlc_8012D2EC(s32 a0);                 // 0x8012D2EC: resets the match set-up (selection, category, roster group)
s32 ovlc_80130D54();                        // 0x80130D54: King of the Ring bracket screen set-up; returns screen 10
s32 ovlc_80109928(s32 a0);                  // 0x80109928: King of the Ring bracket advance; nonzero = call again
void ovlc_80110FD0(s32 a0, s32 a1);         // 0x80110FD0
s32 ovlc_8013977C(s32 had_result);          // 0x8013977C: Survival screen set-up after a match; returns a screen
void ovlc_8010D874(s32 a0);                 // 0x8010D874
void ovlc_80109264();                       // 0x80109264: clears the 50 selection entries and 0x800BD948 / 0x8015B9E4
void ovlc_801091FC();                       // 0x801091FC: clears 0x800457AC and the 101 roster name ids / banks
void ovlc_80135728(s32 a0);                 // 0x80135728
s32 ovlc_80109EF8(u32 cause);               // 0x80109EF8: the result text index (0-15) of a cause word
s32 ovlc_80140104(s32 title_changed);       // 0x80140104: results screen set-up (Royal Rumble); returns screen 28
s32 ovlc_8014000C(s32 unused);              // 0x8014000C: results screen set-up; returns screen 29 (ignores a0)
void ovlc_80144FF0();                       // 0x80144FF0
void ovlc_80146180();                       // 0x80146180
void ovlc_80146610(s32 a0);                 // 0x80146610
s32 ovlc_801371EC(s32 group);               // 0x801371EC: nonzero when roster group `group` has a pickable wrestler
s32 ovlc_801373E4(s32 roster);              // 0x801373E4: roster filter against the title at stake (0x800AA084)
s32 ovlc_801370FC(s32 roster);              // 0x801370FC: roster filter: the wrestler is unlocked (item table 0)
s32 ovlc_80137064(s32 roster);              // 0x80137064: roster filter used when 0x8015B80C == 1
s32 ovlc_80137318(s32 group, s32 roster);   // 0x80137318: the roster word's position among the group's shown wrestlers
u32 ovlc_8011298C(u32 a, u32 b);            // 0x8011298C: a text joining two names (a team's)
s32 ovlc_8010BDF0(s32 i);                   // 0x8010BDF0: entrant i's group by the counts 0x8009ED24[0..3]: start | group << 8
s32 ovla_800EEE28();                        // 0x800EEE28: Championship mode's next step; returns a screen

}  // namespace nm
