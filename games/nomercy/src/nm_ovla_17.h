// Declarations for nm_ovla_17.cpp: ovl_a 0x800EBB68-0x800ECEF0 (shared menu / mode code, first overlay slot): the
// Championship mode's path map (8 paths of up to 10 levels of nodes, the node bits, % complete, the map scroll) and
// the set-up of a node's entrants (roster records / slots, attire bank, CPU level, pad, carried-over condition
// records). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 champ_step_set(s32 step);                                                   // 0x800EBB68
void champ_condition_records(s32 slot, s32 word, s32 save_back, s32 rec);       // 0x800EBC40
void champ_holder_set(s32 code, s32 code2);                                     // 0x800EBE0C
s32 champ_code_find(s32 code, s32 in_roster);                                   // 0x800EBE94
u16 champ_pair_lookup(u32 code, s32 in_roster);                                 // 0x800EBEF8
u16 champ_trio_pick(s32 idx);                                                   // 0x800EBF70
u16 champ_team_member(s32 code, u32 team);                                      // 0x800EBFDC
u16 champ_team_pick(s32 code);                                                  // 0x800EC168
s32 champ_code_in_use(s32 code);                                                // 0x800EC1C4
u16 champ_pool_pick(s32 code);                                                  // 0x800EC268
s32 champ_entrant_set(s32 e, s32 word, s32 pad, s32 level, s32 preset);         // 0x800EC354
s32 champ_entry_assign(s32 entry, s32 e);                                       // 0x800EC554
void champ_map_scroll_target();                                                 // 0x800EC6B4
void champ_map_scroll_update();                                                 // 0x800EC76C
void champ_map_build();                                                         // 0x800EC9EC
s32 champ_node_cell(s32 node);                                                  // 0x800ECC00
s32 champ_cell_node(s32 level, s32 row);                                        // 0x800ECC70
s32 champ_node_bit(s32 node);                                                   // 0x800ECCA0
s32 champ_node_bit_set(s32 node);                                               // 0x800ECCC4
s32 champ_path_percent(s32 path);                                               // 0x800ECCF4
s32 champ_node_locate(s32 node);                                                // 0x800ECDCC
s32 champ_saved_path();                                                         // 0x800ECE78
u8 champ_path_unlocked(s32 path);                                               // 0x800ECEC8

// Decompiled in other files (declared here because nm_ovla_01.h and nm_ovla_16.h clash when both are included):
u8 item_flag_test(s32 n);             // 0x800D9A5C (nm_ovla_01.cpp): 1 when save flag n (0-174) is set
u32 save_area_6D5C_ptr();             // 0x800E3934 (nm_ovla_09.cpp): the save image + 0x6D5C
void shuffle_bytes(u32 arr, s32 n);   // 0x800EBA98 (nm_ovla_16.cpp): n random swaps of n bytes at arr (rng_main)

// Not decompiled yet (main segment or another file):
// ovl_c (second slot, 0x80106760 and up)
void ovlc_80109238(u32 rec);          // 0x80109238: condition record reset: 255, then 50 x5, then 0, 0

} // namespace nm
