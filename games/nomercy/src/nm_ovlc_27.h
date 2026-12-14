// Declarations for nm_ovlc_27.cpp: ovl_c 0x801252B0-0x80126620 (menus): the league results screen's grid display
// lists (screen 10: the cell grid with its result icons, the row headers with each entrant's points, the column
// header strip) and the tournament bracket's entrant tags and connector strips. Static decomp, not yet run against a
// recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void league_grid_draw(u32 *dl, u32 item);                                          // 0x801252B0
void league_row_headers_draw(u32 *dl, u32 item);                                   // 0x80125864
void league_col_headers_draw(u32 *dl, u32 item);                                   // 0x80125DF4
void bracket_entrant_draw(u32 *dl, u32 item, const s16 *pos, s32 entrant, s32 flags);  // 0x80126124
void bracket_strip_draw(u32 *dl, s32 xa, s32 ya, s32 xb, s32 yb);                  // 0x801262C4
void bracket_line_entrant_draw(u32 *dl, u32 item, const s16 *line, s16 *out, u32 match,
                               s32 flags);                                           // 0x80126418
void bracket_finalists_draw(u32 *dl, u32 item, s32 cur_match, s32 flags);          // 0x801264E8

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 on)
void ovlc_801250D0(u32 *dl, s32 pair_a, s32 pair_b, s32 col0, s32 row0);  // 0x801250D0: league grid overlay for the pair being decided (phase 0x800A1108 == 2); reads 0x800A110C
void ovlc_801249AC(u32 *dl, u32 item, u32 tmpl, s32 flags, s32 arg4, s32 arg5_unread, s32 x, s32 y,
                   s32 arg8);                                              // 0x801249AC: draws an entrant tag (template tmpl at x, y); reads stack args 4, 6, 7, 8 only
void ovlc_80147A20(u32 desc, s32 index, s16* out);                         // 0x80147A20: bracket geometry of match `index` (desc 0x800A10F8): s16[6] = entrant A x, y, entrant B x, y, match x, y

}  // namespace nm
