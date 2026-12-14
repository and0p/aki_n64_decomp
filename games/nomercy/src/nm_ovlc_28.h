// Declarations for nm_ovlc_28.cpp: ovl_c 0x80126624-0x801278DC (menus): the King of the Ring bracket and the
// two-team series pairing chart drawn by the tournament screens, the Pay Per View header's field texts, a text box
// item drawer and two small lookups. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void bracket_draw(u32* dl, u32 item);                    // 0x80126624
void series_pairings_draw(u32* dl, u32 item);            // 0x80126904
u32 two_char_number_text(s32 n);                         // 0x80127108
u32 ppv_field_text(s32 code);                            // 0x80127120
void menu_text_box_draw(u32* dl, u32 item, u32 tmpl, s32 x, s32 y, u32 text, s32 w, s32 width,
                        s32 flags);                      // 0x80127274
s32 ovlc_80127428(s32 code);                             // 0x80127428
s32 theme_list_text_id(s32 kind, s32 i);                 // 0x80127880

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 on)
void ovlc_8011CE80(u32* dl, u32 text, u32 xs, u32 ys, s32 a4, s32 width);  // 0x8011CE80: draws text bitmap `text`
                                                         // over the rect xs[0..1] x ys[0..1] (s32 pairs at N64
                                                         // addresses) (ovlc_20: text_bitmap_draw)
void ovlc_80122D88(u32* dl, s32 tex, u32 xs, u32 ys);    // 0x80122D88: texture `tex` as a quad over xs x ys
                                                         // (ovlc_24: menu_tex_quad_draw)
void ovlc_80126124(u32* dl, u32 item, s16* pt, s32 entrant, u32 flags);  // 0x80126124: one bracket name plate
                                                         // for `entrant` at point pt[0..1]; flags low byte the
                                                         // entrant count, 0x100 current, 0x200 lost, 0x400 match
                                                         // decided, 0x800 nothing drawn (from IDA; group ovlc_27)
void ovlc_80126418(u32* dl, u32 item, s16* pts, s16* out, u32 match, u32 flags);  // 0x80126418: the winner of
                                                         // `match` (8-byte record) moved toward the match point:
                                                         // out = a 3-point path, then ovlc_80126124 (group ovlc_27)
void ovlc_801264E8(u32* dl, u32 item, s32 cur, u32 flags);  // 0x801264E8: the semi-finals and final plates of a
                                                         // bracket with 9 or more entrants (group ovlc_27)
void ovlc_80146690(u32* dl, u32 vtx_pool, u32 desc);     // 0x80146690: the bracket's line art from descriptor
                                                         // `desc` (0x800A10F8), vertices from the pool word
                                                         // `vtx_pool` (0x80158328)
void ovlc_80147A20(u32 desc, s32 index, s16* out);       // 0x80147A20: bracket geometry of match `index` (desc
                                                         // 0x800A10F8): s16[6] = entrant A x, y, entrant B x, y,
                                                         // match x, y (as declared in nm_ovlc_08.h)

}  // namespace nm
