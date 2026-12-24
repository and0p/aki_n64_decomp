// Host-boundary stub of the main segment that is not library code (No Mercy:
// games/nomercy/src/nm_main_undecompiled.cpp).
// It stops a run at RV_UNDECOMPILED, so nothing goes on with a made-up value. Not tagged `// N64`: it is not
// decompiled.
// A host links its own in its place.
#include "rv_funcs.h"

namespace revenge {

// Stop (the host has no N64 stack: rom_dma puts its message queue in its own frame).
u32 cur_frame_sp(u32 frame) {
    (void)frame;
    RV_UNDECOMPILED("cur_frame_sp: no N64 stack on the host");
    return 0;
}

}  // namespace revenge
