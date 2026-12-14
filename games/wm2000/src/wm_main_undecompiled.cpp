// Host-boundary stubs of the main segment that are not library code (No Mercy: games/nomercy/src/nm_main_undecompiled.cpp).
// Each stops a run at WM_UNDECOMPILED, so nothing goes on with a made-up value. Not tagged `// N64`: none of these is
// decompiled. Like wm_libultra.cpp, this file was left out of the former replay harness, which supplied its own
// (removed 2026-12-14); a host links its own in its place.
#include "wm_funcs.h"

namespace wm2000 {

// Stop (the host has no N64 stack: rom_dma puts its message queue in its own frame, text_create's number string is
// read from its frame at sp+16).
u32 cur_frame_sp(u32 frame) {
    WM_UNDECOMPILED("cur_frame_sp: no N64 stack on the host");
    return 0;
}

}  // namespace wm2000
