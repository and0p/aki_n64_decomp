// Declarations for nm_main_props.cpp: main segment 0x8001FFA8-0x80020B58, a backstage area's per-frame scenery
// animation (flipbook nodes, the arena 21 / arena 24 set pieces, the node tree updates) and the backstage area teardown.
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void arena_props_animate();
void arena_scene_free();

}  // namespace nm
