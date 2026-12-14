// Declarations for nm_ovla_14.cpp: ovl_a 0x800E8F74-0x800EA368 (shared menu / mode code in the first overlay slot,
// here as loaded beside ovl_c): the prompt-answer actions, the Controller Pak note screens, the move-preview set-up,
// the match-preview model loads and the results ranking list. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void prompt_answer_apply();                                            // 0x800E8F74
void prompt_start(s32 code, s32 param);                                // 0x800E91A0
void pak_notes_draw(s32 blink);                                        // 0x800E91D0
void pak_notes_screen();                                               // 0x800E947C
void pak_note_delete_screen();                                         // 0x800E9788
void save_reset_screen();                                              // 0x800E98A0
u32 move_preview_lookup(s32 move);                                     // 0x800E9908
void move_preview_setup(s32 move);                                     // 0x800E99D0
void move_preview_select(s32 index);                                   // 0x800E9C50
void move_preview_load_models();                                       // 0x800E9CA0
void match_preview_load_models();                                      // 0x800E9D48
void results_list_draw(s32 t, u32 title, u32 subtitle);                // 0x800E9EBC
void results_screen_draw();                                            // 0x800EA1F4
s32 results_reveal_step();                                             // 0x800EA24C

// Not decompiled yet (main segment or another file):
// ovl_a (0x800D9960-0x800F2940)
u32 ovla_800DD5A4(u32 text, s32 x, s32 y, u32 attr, u32 flags);       // 0x800DD5A4: place a text item (id, or a string pointer); 5th arg on the stack
u32 ovla_800DD634(u32 value, s32 x, s32 y, u32 attr, u32 flags);      // 0x800DD634: place a number item (value & 0x0FFFFFFF | 0xC0000000 through 0x800DD5A4)
void ovla_800E31C4(s32 roster);                                        // 0x800E31C4: copies a roster word's attires / profile block into the save image
void ovla_800E49B0();                                                  // 0x800E49B0: flash_format, then writes a fresh save (attires_load_all, flash_save_write)
void ovla_800E4BEC();                                                  // 0x800E4BEC: empty (IDA nullsub_11)
void ovla_800E4C60(s32 a0);                                            // 0x800E4C60: empty (IDA nullsub_12)
void ovla_800E4DD8();                                                  // 0x800E4DD8: Controller Pak maintenance (locks the pads, three pak calls, unlocks)
void ovla_800E4F80(s32 channel);                                       // 0x800E4F80: reads the pak's note list (80-byte records at the heap pointer 0x800F613C)
void ovla_800E511C();                                                  // 0x800E511C: frees the note list
u32 ovla_800E514C(s32 note);                                           // 0x800E514C: a note's name string (record +32), or the empty string 0x801032D0
s32 ovla_800E518C(s32 note);                                           // 0x800E518C: a note's size in bytes (record +0), 0 out of range
s32 ovla_800E51C8();                                                   // 0x800E51C8: number of notes on the pak (0x80104BDC)
s32 ovla_800E51D4();                                                   // 0x800E51D4: the pak's maximum note count (0x80104BE0)
s32 ovla_800E51E0();                                                   // 0x800E51E0: the pak's free bytes (0x80104BD8)
void ovla_800E522C(s32 note);                                          // 0x800E522C: deletes a note
s32 ovla_800E543C(s32 channel);                                        // 0x800E543C: probes the Controller Pak; its status (0 ok, libultra PFS errors, ...)
void ovla_800E61FC(s32 slot, s32 a1, s32 a2, s32 a3, s32 b4, s32 b5);  // 0x800E61FC: per model slot (792 bytes at 0x80106128; -1 = all 4): +784 b4, +785 b5, +786/+788/+790 a1-a3
u32 ovla_800E845C(s32 slot, s32 move);                                 // 0x800E845C: slot < 0: u16 0x800F6EE4[2 * table 0x800F8804[move]]
u32 ovla_800E84CC(s32 move);                                           // 0x800E84CC: a move's u16 preview flags (by its category, the id rounded down to 10); 0 for 0
u32 ovla_800E8608(s32 slot, s32 move);                                 // 0x800E8608: slot < 0: word +4 of the move's 8-byte record (0x800F880C), 0 when none
void ovla_800E883C(s32 page);                                          // 0x800E883C: draws text page `page` (table 0x800F8B28, < 26)
s32 ovla_800E88AC(u32 text, s32 row);                                  // 0x800E88AC: yes / no prompt at row; 1 yes, -1 no / B, 0 undecided
s32 ovla_800E8A14(s32 page);                                           // 0x800E8A14: optional page, then 1 = A/B pressed, -1 = Start, 0 = none
// ovl_c (0x80106760 and up)
s32 ovlc_801091F0();                                                   // 0x801091F0: the game mode byte 0x800A9578 (s8)
void ovlc_8010B254(s32 slot, s32 roster, s32 flags, s32 a3);           // 0x8010B254: loads a wrestler model into a preview slot
void ovlc_8010B428(s32 slot, s32 index, s32 flags, s32 a3);            // 0x8010B428: 0x8010B254 with a roster table entry's word / attire
void ovlc_8010B468(s32 slot, s32 player, s32 flags, s32 a3);           // 0x8010B468: 0x8010B254 with menu slot `player`'s roster word (0x800A4038) / attire (0x800A8958)
void ovlc_80110FD0(s32 a0, s32 a1);                                    // 0x80110FD0
s32 ovlc_8012E2F4(s32 a0);                                             // 0x8012E2F4: its v0 is stored as a halfword
void ovlc_80137714(s32 a0);                                            // 0x80137714
void ovlc_801392F0();                                                  // 0x801392F0
void ovlc_80139DCC();                                                  // 0x80139DCC: also sets the menu screen 0x8015B9E0 = 1043
void ovlc_8013BA38();                                                  // 0x8013BA38: also counts 0x8015832C down
void ovlc_8013CD50(s32 a0);                                            // 0x8013CD50
void ovlc_80141284(u32 list, s32 rows, s32 index);                     // 0x80141284: scrolls a menu list record (+76, +116, +118) to show `index`

}  // namespace nm
