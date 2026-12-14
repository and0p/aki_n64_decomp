// Declarations for nm_ovla_18.cpp: ovl_a 0x800ECEF0-0x800EE1F0 (as loaded beside ovl_c): the Championship mode's
// progress block 0x80097ED0 (load / save to the save image, the start of a title path), a scene's line-up set-up,
// and the branch conditions that pick the next stage from a match's result. Static decomp, not yet run against a
// recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

u16 champ_progress_load();                          // 0x800ECEF0
s32 champ_progress_save();                          // 0x800ECFFC
s32 champ_resume();                                 // 0x800ED0D8
void champ_stage_set(s32 stage);                    // 0x800ED130
s32 champ_title_holder_word(s32 path);              // 0x800ED15C
void champ_title_won();                             // 0x800ED210
s32 champ_start();                                  // 0x800ED28C
void champ_scene_setup(s32 scene);                  // 0x800ED628
s32 champ_player_slot();                            // 0x800ED820
s32 champ_result_for_player(s32 result);            // 0x800ED860
s32 champ_result_vs_opponent(s32 result);           // 0x800ED91C
s32 champ_cond_result(u32 mask, s32 result);        // 0x800ED958
s32 champ_cond_rumble(u32 mask);                    // 0x800EDD84
s32 champ_cond_stats(u32 mask);                     // 0x800EDE48
void champ_opponent_next(s32 carry_s3);             // 0x800EDFBC
s32 champ_rumble_order(u32 rec);                    // 0x800EE084

// Not decompiled yet (main segment or another file):
// ovl_a (0x800D9960-0x800F2940)
void ovla_800D9A10(s32 n);                          // 0x800D9A10: sets unlock flag n (< 175) of 0x800BD910 (nm_ovla_01: item_flag_set)
void ovla_800E2C44();                               // 0x800E2C44: stores 0x800BD910 (25 bytes) in the save and writes it
u32 ovla_800E3934();                                // 0x800E3934: save image pointer + 0x6D5C (the Championship progress record)
s32 ovla_800E3944();                                // 0x800E3944: flash_save_write; its result is returned
void ovla_800E665C(s32 title, s32 roster_a, s32 attire_a, s32 roster_b, s32 attire_b); // 0x800E665C: title holders (5th arg on the stack)
s32 ovla_800EBB68(s32 step);                        // 0x800EBB68: sets the step 0x80097ED6 and the screen's panels
void ovla_800EBE0C(s32 code, s32 code2);            // 0x800EBE0C: new opponent EF0 / EFE (old to EF4 / F00); partner EF2 / EFF on paths 1 and 6
u16 ovla_800EBEF8(u32 code, s32 in_roster);         // 0x800EBEF8: the paired wrestler of a roster word | attire << 12
u16 ovla_800EBF70(s32 path);                        // 0x800EBF70: a default title holder for the path
u16 ovla_800EBFDC(s32 kind, u32 rec);               // 0x800EBFDC: picks an opponent word from a 10-byte column record
void ovla_800EC554(s32 entry, s32 slot);            // 0x800EC554: slot `slot` from roster-set entry 0x800FBE68 + 12 * entry
void ovla_800EC9EC();                               // 0x800EC9EC: builds the branch map of the current path
s32 ovla_800ECCF4(s32 path);                        // 0x800ECCF4: the path's percent complete
s32 ovla_800ECDCC(s32 stage);                       // 0x800ECDCC: (path << 4) | column of a stage in 0x800F8E90, or 0
u8 ovla_800ECEC8(s32 path);                         // 0x800ECEC8: unlock flag 0x800F8DBC[path] set (0x800D9A5C)
s32 ovla_800EEE28();                                // 0x800EEE28: the Championship screen's next step (nm_ovla_19: champ_step_next)
// ovl_c (second slot, 0x80106760 and up)
void ovlc_80109238(u32 rec);                        // 0x80109238: results record reset: 255, then 50 x5, then 0, 0

} // namespace nm
