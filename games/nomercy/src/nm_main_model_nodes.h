// Declarations for nm_main_model_nodes.cpp (main segment 0x80015388-0x80016928): the 20 limb-shadow nodes of a wrestler
// (set-up, free, per-frame placement), the per-slot model loading steps, and the model's render nodes and part
// textures (model_nodes_build, model_load_parts). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void limb_shadows_init(u32 nodes, u32 parts);                          // 0x80015388
void limb_shadows_free(u32 nodes, u32 parts);                          // 0x800154E0
void limb_shadows_place(u32 nodes, s16 slot, f32 y_a, f32 y_b);        // 0x80015540
void wrestler_models_load_tick();                                           // 0x80015B68 (a loading step, not drawing)
void main_80015D2C(s32 a0);                                            // 0x80015D2C
void node_part_clear(u32 node);                                        // 0x80015D54
void model_nodes_build(u32 rec, s16 slot);                             // 0x80015D8C
void model_load_parts(u32 rec, s16 slot, s16 which);                   // 0x80016464

}  // namespace nm
