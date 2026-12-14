// Declarations for nm_ovla_22.cpp: ovl_a 0x800F1B90-0x800F2934 (shared menu / mode code, first overlay slot): the
// sliding info panels the Championship screen (and a prompt of nm_ovla_16) shows: the page request, the 13 panel
// records' fade / slide, each panel's contents, the branch-map panel, and the screen's overlay draw.
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void champ_tree_draw(u32 *dl, s32 x, s32 y, s32 alpha);   // 0x800F1B90
void info_panels_draw(u32 *dl, s32 unused);               // 0x800F2028
void info_panels_page_set(s32 page);                      // 0x800F2860
s32 info_panels_reset();                                  // 0x800F286C
void info_overlay_draw(u32 *dl);                          // 0x800F28CC

// Not decompiled yet (main segment or another file):
// ovl_a (0x800D9960-0x800F2940)
s32 ovla_800ECC70(s32 chapter, s32 index);   // 0x800ECC70: the stage id of a path level's index-th node (table 0x800F8E94)
s32 ovla_800ECCA0(s32 node);                 // 0x800ECCA0: nonzero when the node's bit in 0x80097F86 is set (done / seen)
void ovla_800EFCC4(u32 *dl, u32 str, s32 x, s32 y, s32 a4, s32 a5);  // 0x800EFCC4: multi-line text box (line count, res 0x8031)
void ovla_800F00C0(u32 *dl);                 // 0x800F00C0: an overlay layer drawn when u16 0x801066E0 != 0
void ovla_800F0748(u32 *dl);                 // 0x800F0748: an overlay layer drawn when s16 0x80106674 >= 0 (compares 0x80104C30)
void ovla_800F0EA0(u32 *dl, u32 key, s32 x, s32 y, s32 scale, u32 flags);  // 0x800F0EA0: text scaled by scale / 256
u32 ovla_800F117C(u32 id);                   // 0x800F117C: text_buf_get(id, 29) (filled by 0x800F1138), or "" at 0x80102B40
void ovla_800F11E0(u32 *dl, u32 key, s32 x, s32 y, u32 tflags, u32 flags); // 0x800F11E0: text_draw_stretch(.., (s16)x, (s16)y, 255, (u16)tflags, (u16)flags)
void ovla_800F1240(u32 *dl, u32 key, s32 x, s32 y, s32 right, u32 tflags, u32 flags); // 0x800F1240: text fitted to (right - x) px
void ovla_800F1760(u32 *dl, s32 x, s32 y, u32 flags);  // 0x800F1760: a textured box (texture 473)
void ovla_800F1B00(u32 *dl, s32 x, s32 y, u32 link, u32 counts); // 0x800F1B00: branch-map link line (via 0x800F13C4)

} // namespace nm
