// Declarations for nm_ovla_19.cpp: ovl_a 0x800EE1F0-0x800EF478 (as loaded beside ovl_c): the Championship mode's
// progress logic: picking the branch taken after a stage's match, setting up a stage's match (category, line-up,
// run-ins, title, arena, rules), the money count-up, the step machine of the Championship screen (menu screen 1036,
// game mode 8) and two slot helpers. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

u32 champ_branch_pick();                          // 0x800EE1F0
s32 champ_arena_variant(s32 base, s32 sel);       // 0x800EE3C4
s32 champ_rumble_lineup(s32 set);                 // 0x800EE3EC
u32 champ_runin_condition(s32 id);                // 0x800EE4FC
void slots_swap(s32 a, s32 b);                    // 0x800EE55C
void champ_match_setup();                         // 0x800EE640 (+ fragment 0x800EE69C)
s32 champ_stage_skip();                           // 0x800EEB0C
s32 champ_finish();                               // 0x800EEBAC
s32 champ_match_end();                            // 0x800EECE0
s32 champ_step_next();                            // 0x800EEE28
s32 champ_screen_event(u32 item);                 // 0x800EEFE0
s32 champ_money_tick();                           // 0x800EF190
s32 champ_help_id();                              // 0x800EF24C
void champ_screen_frame();                        // 0x800EF258
void slot_wrestler_set(s32 slot, s32 word);       // 0x800EF384

// Not decompiled yet (main segment or another file):
// ovl_a (0x800D9960-0x800F2940); nm_ovla_17.h (in progress) names several of them, given in brackets.
s32 ovla_800EBB68(s32 step);                       // 0x800EBB68 [story_screen_panels_set]: step 0x80097ED6 = step, the dialog's buttons
void ovla_800EBC40(s32 slot, s32 preset, s32 save_back, s32 saved); // 0x800EBC40 [results_records_prepare]: slots' 8-byte results (0x80097FB8)
s32 ovla_800EC354(s32 entrant, s32 code, s32 control, s32 cpu_level, s32 preset); // 0x800EC354 [entrant_assign]
void ovla_800EC554(s32 entry, s32 slot);           // 0x800EC554 [story_entrant_assign]: slot from line-up entry 0x800FBE68 + 12 * entry
void ovla_800EC6B4();                              // 0x800EC6B4 [story_tree_scroll_to_node]
void ovla_800EC76C();                              // 0x800EC76C [story_tree_scroll_update]
void ovla_800EC9EC();                              // 0x800EC9EC [story_tree_build]
s32 ovla_800ECC00(s32 stage);                      // 0x800ECC00 [story_tree_find_cell]: (column << 4) | row of a stage, or 255
s32 ovla_800ECC70(s32 col, s32 row);               // 0x800ECC70 [story_tree_cell_node]: the stage in a column / row
void ovla_800ECCC4(s32 stage);                     // 0x800ECCC4 [story_node_done_set]: the stage's bit in 0x80097F86
void ovla_800ECFFC(s32 a0);                        // 0x800ECFFC: copies the progress (0x80097ED4 on) into the save, writes it
u32 ovla_800ED130(s32 stage);                      // 0x800ED130: 0x80097ED4 = stage, descriptor 0x80097F14 = 0x800F8FA4 + 18 * stage
void ovla_800ED210();                              // 0x800ED210: end of a path (unlocks, the player's title record)
void ovla_800ED628(s32 scene);                     // 0x800ED628: clears the slots / roster and starts scene `scene`
s32 ovla_800ED958(u32 mask, s32 result);           // 0x800ED958: branch condition (other bit groups); -1 met, 1 not
s32 ovla_800EDD84(u32 mask);                       // 0x800EDD84: branch condition (bits 0x70); -1 met, 1 not
s32 ovla_800EDE48(u32 mask);                       // 0x800EDE48: branch condition (bits 0xF00); -1 met, 1 not
void ovla_800EDFBC();                              // 0x800EDFBC: the title change after a title match
s32 ovla_800EE084(u32 rec);                        // 0x800EE084: Royal Rumble: the history record's slots by fall time
void ovla_800F2860(s32 a0);                        // 0x800F2860: 0x8010660C = a0 (the help / text page shown)
// ovl_c (second slot, 0x80106760 and up)
void ovlc_80133FBC();                              // 0x80133FBC: calls 0x80133DF8 (starts the match, a guess)
void ovlc_80135728(s32 a0);                        // 0x80135728
s32 ovlc_80138360();                               // 0x80138360: the match result code from the cause word 0x800A10EC

} // namespace nm
