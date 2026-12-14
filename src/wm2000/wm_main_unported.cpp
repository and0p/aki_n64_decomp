// Host-boundary stubs of the main segment that are not library code (No Mercy: src/nomercy/nm_main_unported.cpp).
// Each stops a run at WM_UNPORTED, so nothing goes on with a made-up value. Not tagged `// N64`: none of these is
// ported. Like wm_libultra.cpp, this file is left out of the replay harness, which supplies its own
// (src/tools/wm_replay_host.cpp; CMakeLists.txt, WM2000_BOUNDARY).
#include "wm_funcs.h"

namespace wm2000 {

// Stop (the host has no N64 stack: rom_dma puts its message queue in its own frame, text_create's number string is
// read from its frame at sp+16).
u32 cur_frame_sp(u32 frame) {
    WM_UNPORTED("cur_frame_sp: no N64 stack on the host");
    return 0;
}

}  // namespace wm2000
