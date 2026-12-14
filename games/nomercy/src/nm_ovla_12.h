// Declarations for nm_ovla_12.cpp (shared menu overlay ovl_a, 0x800E6AB8-0x800E7C18): the wrestler-select preview
// models (per-slot 792-byte preview records), the move-list tables (files 104 / 105 / 495, the 176 move-set slots
// and their category lists) and the bit packers of the move set (176 slots) and of a 54-field profile record.
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void preview_slot_step(s32 slot);                                   // 0x800E6AB8
u32 preview_appearance(s32 slot);                                      // 0x800E6DDC: N64 address of rec +687
void preview_profile_set(s32 slot, s32 v);                             // 0x800E6E04
u32 preview_built_flag(s32 slot);                                      // 0x800E6E2C
s32 preview_model_ready(s32 slot);                                     // 0x800E6E58
void preview_frame(void);                                              // 0x800E6EBC
s32 ovla_800E7180(void);                                               // 0x800E7180: returns 0
s32 move_files_open(void);                                             // 0x800E7188
void move_tables_alloc(void);                                          // 0x800E7238
void move_tables_free(void);                                           // 0x800E7404
s32 move_list_position(s32 slot, s32 code);                            // 0x800E74B8 (stub func_800E74B8)
s32 move_list_entry(s32 slot, s32 idx);                                // 0x800E7558
s32 move_list_move(s32 slot, s32 idx);                                 // 0x800E75E0
s32 move_kind_of(s32 entry);                                           // 0x800E7610
u32 file112_entry(s32 i);                                              // 0x800E7644
s32 move_slot_allowed(s32 slot, s32 type, s32 a2);                     // 0x800E7698
void move_slot_lists_build(s32 type, s32 a1);                          // 0x800E76D0 (stub func_800E76D0)
void moveset_slots_bits(u32 set, u32 buf, s32 write);                        // 0x800E77D8
void moveset_slots_pack(u32 set, u32 buf);                                   // 0x800E78BC
void moveset_slots_unpack(u32 set, u32 buf);                                 // 0x800E7904
u32 moveset_slots_packed_get(u32 buf, s32 slot);                             // 0x800E7948
void profile_fields_bits(u32 rec, u32 buf, s32 write);                 // 0x800E79C0
void profile_fields_pack(u32 rec, u32 buf);                            // 0x800E7A5C
void profile_fields_unpack(u32 rec, u32 buf);                          // 0x800E7AA4
u32 profile_field_packed_get(u32 buf, s32 field);                      // 0x800E7AE8
void moveset_codes_build(u32 id_list, u32 out);                        // 0x800E7B54 (stub func_800E7B54)
s32 moveset_code_get(s32 slot, u32 buf);                               // 0x800E7BF8 (stub func_800E7BF8)

// Not decompiled yet (main segment or another file):
u32 ovla_800DF3BC(s32 id, u16 a1);          // 0x800DF3BC: opens (or finds) cached file `id`, bumps its use count; 0 none
s32 ovla_800E6540(u32 rec, s32 keep_byte9);  // 0x800E6540: counts bytes differing between rec +687 and +624
void ovla_800E65E8(u32 rec, s32 keep_byte9); // 0x800E65E8: copies the appearance rec +687 to +624
void ovla_800E6824(s32 slot);               // 0x800E6824
void ovla_800E7C18(u32 rec);                // 0x800E7C18: loads the preview's move set / attributes from the roster block
// Functions of the overlay in the 0x80106760 slot. The address is a function start only in the overlay named by
// the prefix (checked in the b / c / d images): ovl_a calls them only while that overlay is loaded.
void ovlb_8011E558(u32 rec);                // 0x8011E558 (ovl_b): re-reads the attire appearance, clears bytes 691-696
void ovlb_8011E5A4(u32 rec);                // 0x8011E5A4 (ovl_b)
void ovlb_80110340(u32 rec);                // 0x80110340 (ovl_b)
void ovlb_801104E8(void);                   // 0x801104E8 (ovl_b)
void ovlb_8010FD18(s32 slot, s32 roster, s32 costume);  // 0x8010FD18 (ovl_b)
void ovlb_80110200(s32 n);                  // 0x80110200 (ovl_b)
void ovlb_8011E988(s32 slot);               // 0x8011E988 (ovl_b)
void ovlc_8011B9E8(s32 slot, s32 roster, s32 costume);  // 0x8011B9E8 (ovl_c): sets rec +616 / +622, may update now
void ovld_8010684C(s32 slot);               // 0x8010684C (ovl_d)

}  // namespace nm
