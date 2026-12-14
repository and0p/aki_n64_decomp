// Declarations for nm_ovla_20.cpp: ovl_a 0x800EF478-0x800F0748 (shared menu / mode code, first overlay slot): the
// attract-mode demo match set-up, the message box (text lookup, speech-bubble frame, typewriter text, choice list
// with a cursor), a 6-byte keyframe stepper and a 60-frame image loop. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 demo_match_setup(s32 n);                                                            // 0x800EF478
u32 msg_text_get(s32 id);                                                               // 0x800EF760
void dl_msg_bubble(u32 *dl, s32 x, s32 y, s32 w, s32 h, s32 open);                      // 0x800EF798
s32 dl_text_lines_reveal(u32 *dl, const u32 *slots, s32 x, s32 y, s32 n, s32 limit,
                         s32 center);                                                   // 0x800EFB5C
void dl_menu_lines(u32 *dl, u32 text, s32 x, s32 y, s32 sel, s32 center);              // 0x800EFCC4
void dl_text_lines_centered(u32 *dl, const u32 *slots, s32 n);                          // 0x800EFFD4
void msg_box_draw(u32 *dl);                                                             // 0x800F00C0
void keyframe_step(u32 out, u32 track, u32 st);                                         // 0x800F04B8
u32 image_loop_frame(s32 n, u32 *pixels, u32 *palette);                                 // 0x800F068C

// Not decompiled yet (main segment or another file):
// ovl_b (second slot; only loaded in the story / Championship mode)
u32 ovlb_8010CC38(s32 id);         // 0x8010CC38 (ovl_b): story text id -> string; searches the 8 six-byte ranges at
                                   // 0x80125CC4 for the bank 0x80106630; else returns 0x80125CF4
// ovl_c (second slot, 0x80106760 and up; the same addresses hold other code when ovl_b / ovl_d are loaded)
s32 ovlc_8012E670(s32 a0);         // 0x8012E670: entrant counts (0x800A9582, 0x8009ED24-27) from the category; returns 26
void ovlc_80135EE8();              // 0x80135EE8: builds g_match_type / rules from the category and rule options
                                   // (match_rules.md)
void ovlc_80136CC8(s32 a0);        // 0x80136CC8: clears the 11040-byte profile block 0x80097FE0 and fills the profiles

}  // namespace nm
