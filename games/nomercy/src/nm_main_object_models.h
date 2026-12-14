// Declarations for nm_main_object_models.cpp (main segment 0x80023E9C-0x8002585C): the match's object models (build and free:
// the 29 scenery meshes, the objects' render nodes and records, the effect-sprite textures and quads, four vertex
// rings / meshes / textures / nodes of unknown use) and the ladder's hinge animation. Static decomp, not yet run
// against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void arena_props_build();                                              // 0x80023E9C
void arena_props_free();                                               // 0x80024AE4
void ladder_hinge_update();                                            // 0x800256D8

}  // namespace nm
