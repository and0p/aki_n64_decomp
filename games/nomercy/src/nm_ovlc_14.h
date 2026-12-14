// Declarations for nm_ovlc_14.cpp: ovl_c 0x80115E0C-0x8011722F: the versus card drawn before a match (the backing
// panel, the sides' names per match category, the VS sprite and the title belt) and one row of a match list / result
// line (two sides' names, end caps, WIN / LOSE words, the finish time and how it ended, or the controller icons).
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void vs_card_names_draw(u32 *dl, s32 x, s32 y);                                // 0x80115E0C
s32 vs_card_panel_draw(u32 *dl, s32 y, s32 alpha);                             // 0x80116194
void vs_card_draw(u32 *dl, s32 unused, s32 alpha, s32 scale);                  // 0x8011649C
void row_cap_tex_load(u32 *dl);                                                // 0x801166BC
void row_caps_draw(u32 *dl, s32 x, s32 y);                                     // 0x80116774
void result_word_draw(u32 *dl, s32 word, s32 pos, s32 y);                      // 0x801168C4
void result_words_layout(s32 *out, s32 code, s32 triple);                      // 0x80116950
void match_row_draw(u32 *dl, s32 match, s32 y, s32 alpha, s32 stale_icon_a,
                    s32 stale_icon_b);                                         // 0x80116A18
u32 name_with_texts_format(u32 out, u32 ids, u32 name, u32 suffix);            // 0x801171AC

// Not decompiled yet (main segment or another file):
// ovl_c (0x80106760 and up)
s32 ovlc_801091F0();                        // 0x801091F0: the game mode byte 0x800A9578 (s8)
u32 ovlc_8011298C(u32 a, u32 b);            // 0x8011298C: a text joining two names (a team's)
u32 ovlc_80112920(u32 out, u32 name, u32 suffix);  // 0x80112920: str_copy name, then (if suffix is non-empty) SJIS
                                                   // 0x8195 + suffix + 0x9167 (0x80154A50 / 0x80154A54); returns the end
u32 ovlc_80112C34(s32 code);                // 0x80112C34: result text: code < 240 -> "" (0x801488B8), else text id code + 0xF0BF
void ovlc_801158A8(u32 *dl, u32 text, s32 x, s32 y, s32 max_w, u32 flags);  // 0x801158A8: draws a text: flags 0x20 left at x,
                                            // 0x10 right-aligned to x, else centred; max_w clamps the width; 0x80 colour
void ovlc_80115B34(u32 *dl, s32 icon, s32 x, s32 y);   // 0x80115B34: an icon (ovla_800E0AF0(.., 16 * icon, 32, 103)) as a 32 x 16 G_TEXRECT centred on (x, y)
void ovlc_80115C28(u32 *dl, s32 x, s32 y);  // 0x80115C28: the versus card's heading (match kind / title text by category and mode)

}  // namespace nm
