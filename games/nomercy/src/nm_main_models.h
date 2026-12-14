// Declarations for nm_main_models.cpp: main-segment wrestler model set-up and teardown (wrestler_model_load, wrestler_model_build,
// wrestler_model_free), the stock-body face morph, the per-node draw-mode bytes (hide / side picks against the camera)
// and point_in_ring_area (0x80013FD4-0x80015384). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void texture_load_bind_s16(u32 sprite, s32 a1, s32 a2);               // 0x80013FD4
void model_morph_start(s32 slot, f32 rate, s32 frames);               // 0x80013FFC
void wrestler_model_load(s32 slot, s32 name, s32 bank);                        // 0x800140B4
void wrestler_model_update(s32 slot, f32 a1, f32 a2);                  // 0x80014494
void wrestler_model_free(s32 slot);                                    // 0x80014678
s32 point_in_ring_area(f32 x, f32 z);                                 // 0x800147DC
void wrestler_model_build(s32 slot, u8 *app, s32 profile_byte);        // 0x800148F0
void model_load_parts_slot(s32 slot, s32 which);                       // 0x80014D7C
void model_nodes_set_b26(s32 slot, s32 v);                             // 0x80014DC8
void wrestler_nodes_mode_set(s32 slot, u8 mode);                       // 0x80014E44
void wrestler_node_modes_pick(s32 slot);                                  // 0x80014F5C
void node_draw_mode_pick(u32 node, f32 x, f32 y, f32 z);                 // 0x800151A0
void model_draw_flag_set(s32 slot);                                    // 0x80015364
void model_draw_flag_clear(s32 slot);                                  // 0x80015378

}  // namespace nm
