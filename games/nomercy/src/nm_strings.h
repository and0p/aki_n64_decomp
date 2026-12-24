// Wrestler names, sizes and theme tracks: lookups through the attire and roster tables in RAM (nm_strings.cpp).
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 roster_wrestler_index(s32 roster);
u32 attire_ptr(s32 wrestler, s32 attire);
u32 attire_get(s32 roster, s32 attire);
s32 roster_entry_index(s32 name, s32 bank);
u32 string_get(s32 name, s32 bank);
u32 string_get_a(s32 name, s32 bank);
s32 string_get_value(s32 name, s32 bank);
s32 roster_theme_track(s32 name, s32 bank);
s32 roster_name_id(s32 slot);
s32 roster_name_bank(s32 slot);
u32 str_copy(u32 to, u32 from);
s32 music_select(s32 name, s32 bank);

}  // namespace nm
