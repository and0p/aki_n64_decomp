// Declarations for nm_ovla_15.cpp: ovl_a 0x800EA368-0x800EA774 (as loaded beside ovl_c): helpers of the scene
// step machine at 0x800EA774 (results tie check, revealed text lines, the two side names, the match card kind
// code, the per-scene music pick). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 results_tie_check();                                    // 0x800EA368
void ovla_800EA46C();                                       // 0x800EA46C (empty)
void side_names_draw();                                     // 0x800EA474
void text_lines_reveal(u32 text, s32 x, s32 first_line);    // 0x800EA504
void text_lines_reveal_all(u32 text);                       // 0x800EA5D0
s32 match_card_kind_code();                                 // 0x800EA5F0
s32 scene_music_pick();                                     // 0x800EA6DC

// Callees: text_item_add / text_item_add_b / text_id_string (nm_ovla_04.h, 0x800DD5A4 / 0x800DD614 / 0x800DD740)
// and side_name (nm_ovlc_04.h, 0x8010AD64) are decompiled; nothing left undecompiled.

} // namespace nm
