// Declarations for nm_ovlc_12.cpp: ovl_c (the menus) 0x80113A30-0x80114798: the wrestler-select screen's info
// panels: the profile line under the preview (name, two numbers, attire number), tinted texture quads, the preview's
// badge and the match-layout panel. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void profile_stats_draw(u32 *dl, s32 roster, s32 attire, s32 alpha);   // 0x80113A30
s32 profile_field74_value(s32 v);                                        // 0x80113D90
void quad_vtx_alpha_set(u32 vtx, s32 alpha);                             // 0x80113D98
void tinted_quad_draw(u32 *dl, u32 vtx, s32 tex_id, s32 tlut, s32 x0, s32 y0, s32 x1, s32 y1, s32 color,
                      s32 alpha);                                        // 0x80113DB4
void tex_quad_draw(u32 *dl, s32 tex_id, s32 x0, s32 y0, s32 x1, s32 y1, s32 alpha);  // 0x80114294
void preview_badge_draw(u32 *dl, s32 scale, s32 roster);                 // 0x801144EC
void match_layout_panel_draw(u32 *dl);                                   // 0x80114798

// Not decompiled yet (main segment or another file):
s32 func_8003D7C0(u32 str);                // 0x8003D7C0: strlen (C library; not in nm_libultra.h)
// ovl_c (0x80106760 and up)
s32 ovlc_801091F0();                       // 0x801091F0: the game mode byte 0x800A9578 (s8)
void ovlc_80114CBC(u32 *dl, u32 vtx);      // 0x80114CBC: the match-layout boxes from the current screen's record
                                           //   (0x80158360 + 312 * 0x800457A4) and the rect tables at 0x80149058
void ovlc_80114FBC(u32 *dl, u32 vtx, s32 kind, s32 n, u32 rects0, u32 rects1, u32 rects2,
                   u32 rects3);            // 0x80114FBC: draws layout `kind` (s8, -1 / 0-7) of n slots, each from four
                                           //   16-byte rect tables {s32 x0, y0, x1, y1}

}  // namespace nm
