// Declarations for nm_ovlc_15.cpp (ovl_c 0x80117230-0x8011851C): the menu overlay's 2D item drawers: the per-frame
// pass over the fade-in table of item lists (0x80117A84) with its per-kind item drawer (0x80117714), a slot-name
// phrase builder, an icon strip, a standings row, a pulsing banner, a tiled full-screen picture with a diagonal
// wipe and the texture-17539 icon quads. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

u32 slot_phrase_text(u32 rec);                                           // 0x80117230
void item_kind70_nop(u32 *dl, s32 v, u32 item, s32 alpha, u32 flags);   // 0x8011733C (IDA nullsub_16)
void icon_strip_draw(u32 *dl, s32 row, s32 y, s32 unused);               // 0x80117344
void standings_row_draw(u32 *dl, s32 v, s32 y, s32 tflags);              // 0x8011750C
void blink_banner_draw(u32 *dl);                                         // 0x80117630
void item_list_draw(u32 *dl, u32 list, s32 alpha, u32 flags);            // 0x80117714
void menu_2d_draw(u32 *dl, s32 fade);                                    // 0x80117A84
void tiled_picture_draw(u32 *dl, s32 pic, s32 level, s32 reverse);       // 0x80117CCC
s32 ovlc_80118064();                                                     // 0x80118064
void icon_quads_draw(u32 *dl, u32 set);                                  // 0x80118070
void icon_quads_set_draw(u32 *dl, s32 index);                            // 0x80118424
void mode_params_draw(u32 *dl, s32 v);                                   // 0x8011846C

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up)
s32 ovlc_801091F0();                                          // 0x801091F0: the game mode byte 0x800A9578 (s8)
u32 ovlc_8010AD64(s32 side);                                  // 0x8010AD64: side `side`'s name text
void ovlc_80113A30(u32 *dl, s32 roster, s32 sel, s32 alpha);  // 0x80113A30: (roster word, (word >> 16) & 3, alpha)
void ovlc_80114294(u32 *dl, s32 file, s32 x0, s32 y0, s32 x1, s32 y1,
                   s32 alpha);                                // 0x80114294: texture `file` as a quad (x0,y0)-(x1,y1)
void ovlc_801144EC(u32 *dl, s32 alpha, s32 roster);           // 0x801144EC
void ovlc_8011649C(u32 *dl, s32 a1, s32 a2, s32 a3);          // 0x8011649C (called with 0, 255, 255)
void ovlc_80116A18(u32 *dl, s32 v, s32 y, s32 alpha);         // 0x80116A18
void ovlc_801171AC(u32 buf, u32 rec, u32 name, u32 name2);    // 0x801171AC: writes text rec[0], a full-width space,
                                                              // the name(s) (0x80112920) and text rec[1] into buf
void ovlc_8011851C(u32 *dl, s32 a, s32 b, s32 c);             // 0x8011851C (three s8 values)

}  // namespace nm
