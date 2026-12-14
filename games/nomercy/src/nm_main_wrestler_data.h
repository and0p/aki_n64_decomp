// Declarations for nm_main_wrestler_data.cpp: main-segment 0x80006B40-0x80007F94 (wrestler data <-> edit choices, the
// edit move-set unpack, and small text helpers).
#pragma once
#include <cstdint>
#include "nm_funcs.h"

namespace nm {

s32 wrestler_data_from_choices(u32 choices, u32 out);
void moveset_unpack_entries(u32 data, u32 out, u32 which);
void wrestler_data_to_choices(u32 data, u32 out);
s32 charset_index(s32 c);  // 0x80007E40 (renamed from font_char_index: the overlay's 0x800E161C has that name)
u32 str_to_font_codes(u32 out, u32 str, s32 max);
s32 sjis_char_len(u32 p);
u32 hex_digit_ptr(s32 v);

}  // namespace nm
