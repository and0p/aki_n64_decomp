// Declarations for nm_ovlc_13.cpp: ovl_c (the menus) 0x80114CBC-0x80115E0C: the wrestler-select screen's match card
// panel (the slot frames with portraits, names, player labels, title-holder marks and the match-style decorations,
// or the "n / total" pick counter), a fitted string drawer, a 32 x 16 icon drawer and the match title line.
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void match_card_pick_count_draw(u32 *dl, u32 vtx);                                         // 0x80114CBC
void match_card_slots_draw(u32 *dl, u32 vtx, s8 style, s8 count, u32 frames, u32 portraits, u32 names,
                           u32 labels);                                                    // 0x80114FBC
s32 menu_string_draw(u32 *dl, u32 str, s32 x, s32 y, s32 max_w, u32 flags);                // 0x801158A8
void menu_icon_draw(u32 *dl, s32 icon, s32 cx, s32 cy);                                    // 0x80115B34
void match_title_draw(u32 *dl, s32 x, s32 y);                                              // 0x80115C28

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up)
// Draws texture `tex` as an IA mask (scale 1/3, 1/2 for 17825) with TLUT 0x800F39C0 + 32 * tlut on the 4-vertex
// quad `vtx` (64 bytes; colour quad_vtx_rgb_set(vtx, color), alpha byte +15 of each vertex = alpha) placed at
// (x0, y0)-(x1, y1) with G_MODIFYVTX.
void ovlc_80113DB4(u32 *dl, u32 vtx, u16 tex, s32 tlut, s32 x0, s32 y0, s32 x1, s32 y1, s32 color,
                   u8 alpha);                                                              // 0x80113DB4
// Draws texture `tex` (ovla_800E06D8) stretched over (x0, y0)-(x1, y1) with prim alpha `alpha` (17824 also gets
// prim colour 0x275500): G_DL 0x800F3780, G_DL 0x800F3748, G_SETENVCOLOR 0xFF, then the quad.
void ovlc_80114294(u32 *dl, u16 tex, s32 x0, s32 y0, s32 x1, s32 y1, u8 alpha);            // 0x80114294
// key & 0xF00 == 0x200: the "<title> Finals" text id of title 0x800AA084 (u16 table 0x80148BC8); 0x400: the
// "<title>" text id (0x80148BB8); else u16 table 0x80148B94[key] (match style names). Returns text_id_string(id).
u32 ovlc_80113314(u32 key);                                                                // 0x80113314

}  // namespace nm
