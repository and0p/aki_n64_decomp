// Declarations for nm_main_attires.cpp: main segment 0x8000A4DC-0x8000BC08: the text-table and glyph loads, the
// roster groups (0x800A9990), the attire / profile-block tables built from archive files 1 and 2 (0x80047E90-
// 0x80047EA4) and the 276-byte profiles filled from them. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"
#include "nm_strings.h"        // roster_wrestler_index, attire_ptr, attire_get, roster_entry_index, string_get_*, str_copy

namespace nm {

void texts_init(s32 which);                                     // 0x8000A4DC
void texts_free();                                                // 0x8000A5C4
s32 texts_count_free(s32 which);                                  // 0x8000A638
s32 roster_group_find(s32 roster);                                // 0x8000A6DC
s32 roster_group_find_last(s32 roster);                           // 0x8000A758
s32 main_8000A7D0();                                              // 0x8000A7D0
u32 roster_group_entry(s32 group, s32 slot);                      // 0x8000A7D8
u32 attire_alias(s32 roster, s32 attire);                         // 0x8000A8E0
u32 profile_appearance(s32 name, s32 bank);                       // 0x8000A900
s32 attire_field74(s32 roster, s32 attire);                       // 0x8000A958
s32 field74_scale(s32 v);                                         // 0x8000A9A8
s32 profile_byte1(s32 name, s32 bank);                            // 0x8000AA24
u32 attire_theme_word(s32 roster, s32 attire);                    // 0x8000AB64
s32 attire_appearance_byte60(s32 roster, s32 attire);             // 0x8000AB9C
s32 profile_block_decode(u32 block, s32 lookup, s32 index);       // 0x8000ABC8
s32 roster_block_lookup(s32 roster, s32 index);                   // 0x8000AD94
s32 roster_block_decode(s32 roster, s32 index);                   // 0x8000ADC8
s32 roster_group_of(s32 code);                                    // 0x8000ADFC
s32 wrestler_roster_word(s32 wrestler);                           // 0x8000AE38
s32 roster_group_word(s32 group, s32 slot);                       // 0x8000AEC8
s32 roster_group_word_b(s32 group, s32 slot);                     // 0x8000AEE8
s32 roster_pair_lookup(s32 roster);                               // 0x8000AF08
s32 roster_list_position(s32 roster);                             // 0x8000AF68
s32 roster_word_not_0a00(s32 roster);                             // 0x8000AFC4
u32 names_string_copy(u32 dst, s32 index);                        // 0x8000AFD4
void roster_groups_build();                                       // 0x8000B004
void attire_files_load();                                         // 0x8000B168
void attire_files_free();                                         // 0x8000B1C4
void names_file_load();                                           // 0x8000B1FC
void names_file_free();                                           // 0x8000B250
void attires_alloc();                                             // 0x8000B280
void attires_free();                                              // 0x8000B314
void text_load();                                                 // 0x8000B354
void created_attires_free();                                      // 0x8000B468
u32 wrestler_blocks_ptr(s32 wrestler);                            // 0x8000B560
u32 roster_blocks_ptr(s32 roster);                                // 0x8000B5E8
void attire_record_unpack(u32 attire, u32 record);                // 0x8000B60C
void attire_names_load(u32 attire, s32 name_index);               // 0x8000B780
void attire_load(s32 roster, s32 attire, u32 dst);                // 0x8000B834
void wrestler_blocks_load(s32 roster, u32 block);                 // 0x8000B914
void attires_load_all();                                          // 0x8000B9B0
void attire_names_share(s32 roster);                              // 0x8000BA58
void profile_fill(s32 name, s32 attire, u32 dst);                 // 0x8000BAD8
s32 attire_byte76(s32 roster, s32 attire);                        // 0x8000BBD0
u32 extra_name_ptr(s32 index);                                    // 0x8000BBF0

}  // namespace nm
