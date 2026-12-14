// Declarations for nm_pause.cpp: the in-match pause menu (its node, triple-buffered display list, sprites and input).
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"
#include "nm_hud_draw.h"
#include "nm_camera.h"

namespace nm {

s32 pause_menu_backdrop(u32 *dl, s16 opening);
void pause_menu_item(u32 *dl, s16 image, s16 palette);
void pause_menu_cursor(u32 *dl, s16 at);
s32 pause_menu_sprites(u32 *dl, s16 draw);
void pause_menu_init();
void pause_menu_free();
s16 pause_menu_update(s32 player);

// Callees: the nm_main_*.h headers and nm_libultra.h (main segment; included by the .cpp), nm_hud_draw.h (dl_sprite), nm_camera.h (camera_mode_set / _get),
// nm_match.cpp (match_abort_draw).
void match_abort_draw();  // 0x80116328 (nm_match.cpp; nm_match.h includes this header)

}  // namespace nm
