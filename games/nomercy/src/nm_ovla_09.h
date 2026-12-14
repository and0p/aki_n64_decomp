// Declarations for nm_ovla_09.cpp: ovl_a 0x800E347C-0x800E459F, the menus' side of the game save (the save image
// pointed to by 0x800F6134): wrestler edits, rule presets, the Pay Per View card, the saved tournament, the seven
// 52-byte records at 0x800A3EB0, the 24 set-up presets (0x801582C8) and the money counter. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void save_wrestlers_load();                              // 0x800E347C
void save_rule_preset_load(s32 preset);                  // 0x800E3534
void save_rule_preset_store(s32 preset);                 // 0x800E3568
u32 record_slot_ptr(u32 rec, s32 slot);                  // 0x800E35A8
s32 title_record_use(s32 rec);                           // 0x800E35E4
void save_title_records_load();                          // 0x800E3664
void save_title_records_store();                         // 0x800E37D4
u32 save_area_6D5C_ptr();                                // 0x800E3934
s32 save_write();                                        // 0x800E3944
u8 save_tournament_header_load();                        // 0x800E3960
void save_tournament_rules_load();                       // 0x800E39C0
void tournament_entrants_unpack(u32 src);                // 0x800E39EC
void tournament_entrants_pack(u32 dst);                  // 0x800E3AD8
void tournament_matches_unpack(u32 src);                 // 0x800E3BC4
void tournament_matches_pack(u32 dst);                   // 0x800E3CE0
void save_tournament_load();                             // 0x800E3DD0
void save_tournament_store();                            // 0x800E3E64
void save_tournament_clear();                            // 0x800E3F28
void ppv_card_entry_unpack(u32 src, u32 entry);          // 0x800E3F64
void ppv_card_entry_pack(u32 dst, u32 entry);            // 0x800E40B8
void save_ppv_store(u32 ppv);                            // 0x800E4218
void save_ppv_load(u32 ppv);                             // 0x800E430C
void save_word_table_store(s32 i);                       // 0x800E43DC
void save_word_table_load();                             // 0x800E4420
void wrestler_order_alloc();                             // 0x800E4450
void wrestler_order_free();                              // 0x800E44C0
void nullsub_8();                                        // 0x800E4504
void nullsub_9(u32 buf);                                 // 0x800E450C
void nullsub_10();                                       // 0x800E4514
void save_money_load();                                  // 0x800E451C
s32 save_money_store();                                  // 0x800E4540

}  // namespace nm
