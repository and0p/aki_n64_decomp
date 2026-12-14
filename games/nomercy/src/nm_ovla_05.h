// ovl_a 0x800DE4D4-0x800DF938 (shared menu / mode code): a fill-and-two-quads logo draw, quad vertex colours, a
// texel-to-alpha-mask converter, the menu's three render nodes, a cubic spline (set-up and evaluation), a 12-bit
// atan2, and the resource cache (archive files and texts, reference-aged per frame, loaded in a batch).
// Static decomp from the asm, not yet run against a recording; nothing calls these yet.
#pragma once
#include "nm_funcs.h"

namespace nm {

void logo_quads_draw(u32 *dl, s32 tex_idx, s32 cx, s32 cy, s32 fade);  // 0x800DE4D4
void quad_vtx_rgb_set(u32 vtx, s32 color);                             // 0x800DE8F8
u32 texels_to_ia_mask(u32 tex, s32 write, f32 scale);                  // 0x800DE954
void menu_nodes_update();                                              // 0x800DEA70
void menu_nodes_init();                                                // 0x800DEAAC
void ovla_800DEC5C();                                                  // 0x800DEC5C (nullsub_7)
void ovla_800DEC64(s32 frame_count);                                   // 0x800DEC64
void ovla_800DEC8C(s32 depth, s16 a1);                                 // 0x800DEC8C
void spline_setup(u32 pts, s32 n, u32 out);                            // 0x800DECC0
f32 spline_eval(s32 x, u32 pts, s32 n, u32 m);                         // 0x800DEF28
s32 angle_from_xy(s32 x, s32 y);                                       // 0x800DF040
void res_cache_init();                                                 // 0x800DF1F0
u32 res_cache_find(s32 key);                                           // 0x800DF28C
u32 res_file_entry(s32 id);                                            // 0x800DF2C8
u32 res_text_entry(u32 str, s32 flags);                                // 0x800DF344
u32 res_acquire(s32 key, s32 flags);                                   // 0x800DF3BC
u32 res_slot_file(s32 id, s32 slot);                                   // 0x800DF42C
u32 res_acquire_number(s32 n, s32 flags);                              // 0x800DF4D0 (flags: the caller's a1, passed through)
u32 res_text_adopt(u32 text);                                          // 0x800DF4F0
void res_entry_release(u32 entry);                                     // 0x800DF570
void res_release(s32 key);                                             // 0x800DF5DC
void res_cache_clear(s32 free_pools);                                  // 0x800DF608
void res_cache_age();                                                  // 0x800DF694
void res_cache_load();                                                 // 0x800DF744

// Not decompiled yet (main segment or another file):
void ovla_800DDFA4(u32 *dl, s32 r, s32 g, s32 b, s32 a);                // 0x800DDFA4: full-screen G_FILLRECT-style quad in prim colour (r, g, b, a)
u32 ovla_800E0890(u32 *dl, s32 file, s32 a2, s32 a3, s32 a4, s32 a5);   // 0x800E0890: loads texture `file` (res_acquire) into the list; 0 if not ready
u32 ovla_800E06D8(u32 *dl, s32 file);                                  // 0x800E06D8: loads texture `file` (res_acquire) into the list; 0 if not ready
void ovlb_8011BC40();                                                  // 0x8011BC40 (ovl_b: story mode's menu-node update)
void ovlb_8011E028(s32 frame_count);                                   // 0x8011E028 (ovl_b; uses a0)
void ovlb_8011E404(s32 depth);                                         // 0x8011E404 (ovl_b; flags nodes by depth < a0)

}  // namespace nm
