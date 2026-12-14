// Declarations for nm_ovla_13.cpp (ovl_a 0x800E7C18-0x800E8F74, the copy loaded beside ovl_c): the edit-mode
// moveset editor's helpers (decoding a wrestler into an edit record, the move pages and their slot lists, slot value
// lookups) and the Controller Pak save / load prompt screens. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void edit_wrestler_decode(u32 rec);                       // 0x800E7C18
s32 edit_page_slots_build(s32 page);                      // 0x800E7F70
s32 edit_group_pages_build(s32 group);                    // 0x800E801C
s32 edit_slot_entry_offset(s32 slot, s32 n);              // 0x800E80E0
void edit_slot_set(s32 slot, s32 idx);                    // 0x800E815C
s32 edit_choice_find(s32 value);                          // 0x800E834C
u32 edit_move_name(s32 slot, s32 pos);                    // 0x800E83A0
s32 edit_move_code(s32 slot, s32 pos);                    // 0x800E845C
s32 edit_code_class(s32 code, u32 carry_t2);              // 0x800E84CC
u32 edit_move_record(s32 slot, s32 pos);                  // 0x800E859C
u32 edit_move_flags(s32 slot, s32 pos);                   // 0x800E8608
s32 edit_entry_list_half(s32 entry);                      // 0x800E867C
s32 edit_slot_mark_mask(s32 slot);                        // 0x800E86EC
s32 ovla_ret0_800E8754();                                 // 0x800E8754
void edit_slot_marks_count();                             // 0x800E875C
s32 scroll_approach(s32 target, s32 step);                // 0x800E87E0
void msg_screen_draw(u32 screen);                         // 0x800E883C
s32 yes_no_prompt(u32 text, s32 row);                     // 0x800E88AC
s32 msg_screen_wait(u32 screen);                          // 0x800E8A14
s32 cpak_save_prompt();                                   // 0x800E8A60
s32 cpak_load_prompt();                                   // 0x800E8B14
s32 cpak_load_retry_wait();                               // 0x800E8BA0
s32 cpak_status_step();                                   // 0x800E8BBC

// Not decompiled yet (main segment or another file):
s32 ovla_800E7188();                                      // 0x800E7188: gets archive files 106-111 into 0x800F87EC-0x800F8800 (via 0x800DF3BC); 0 if one fails, else -1
s32 ovla_800E74B8(s32 slot, s32 value);                   // 0x800E74B8: position of `value` in the slot's move lists (0 when absent)
s32 ovla_800E7558(s32 slot, s32 pos);                     // 0x800E7558: the u16 list entry at position `pos` of the slot's move lists (0 past the end)
s32 ovla_800E75E0(s32 slot, s32 pos);                     // 0x800E75E0: u16 0x800F8804[ovla_800E7558(slot, pos)], the entry's move record
void ovla_800E76D0(s32 a0, s32 a1);                       // 0x800E76D0: rebuilds the 704-byte slot list table *0x8010644C
void ovla_800E7B54(u32 ids, u32 buf);                     // 0x800E7B54: per id byte (0-ended) buf[0x800F6850[id]] = 0x800F6EE4[record of its value]
u32 ovla_800DD5A4(u32 text, s32 x, s32 y, u32 attr, u32 flags);   // 0x800DD5A4: place a text item (id or string)
s32 ovla_800E52A0();                                      // 0x800E52A0: cpak_repair in nm_ovla_10.h
s32 ovla_800E543C(s32 channel);                           // 0x800E543C: cpak_open_locked in nm_ovla_10.h
s32 ovla_800E5660(s32 unused);                            // 0x800E5660: cpak_save in nm_ovla_10.h
s32 ovla_800E2C0C();                                      // 0x800E2C0C: runs 0x800E2E88, 0x800E2C7C, 0x800E451C, 0x800E30DC (unpacks the loaded save)

}  // namespace nm
