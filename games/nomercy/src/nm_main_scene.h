// Declarations for nm_main_scene.cpp: main-segment 0x800017D0-0x80002FA4, the scene's draw records: their centres,
// per-vertex lighting, the tint (prim / env colour) tables, the depth sort, the grouping into RSP tasks, the display
// list each task carries and the task's submission. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void draw_rec_centre(u32 rec);                                  // 0x800017D0
void node_recs_centre(u32 node);                                // 0x800018A4
void tint_byte_split(u32 prim, u32 env, u32 v);                 // 0x800018E0
void tint_set(u32 buf, u32 idx, const u8 *rgba);                // 0x80001918
void tints_reset();                                             // 0x80001A04
void tint_set_current(u32 idx, const u8 *rgba);                 // 0x80001A78
void light_set(u32 nodes, u32 dir, s32 a2, s32 a3);             // 0x80001AA4
void node_tree_light(u32 node);                                 // 0x80001B10
s32 view_x_less(u32 a, u32 b);                                  // 0x8000214C: 1 when a projects left of b
void scene_depth_update();                                          // 0x800022D8
void scene_nodes_sort(s32 a0);                                // 0x80002400
s32 draw_rec_in_view(u32 rec);                                  // 0x800024F8: callers test the low 16 bits
void draw_group_collect(s32 buf, u32 cls, s32 kind);            // 0x800025B0
void draw_groups_build(s32 buf);                                // 0x80002730
s16 draw_group_emit(u32 *dl, s32 buf, s32 start);               // 0x800028B4: the first group not emitted
u32 dl_frame_begin(u32 frame, s32 clear);                       // 0x80002BB4: the cursor after the set-up
void gfx_task_submit(u32 frame, u32 dl, s32 last, s32 ucode);   // 0x80002DE4

}  // namespace nm
