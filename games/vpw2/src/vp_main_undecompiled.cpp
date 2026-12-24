// Host-boundary functions that are not library code (No Mercy: games/nomercy/src/nm_main_undecompiled.cpp). Not tagged
// `// N64`: neither is decompiled.
#include "vp_funcs.h"

namespace vpw2 {

// Stop (the host has no N64 stack: rom_dma puts its message queue in its own frame). A host links its own in its place.
u32 cur_frame_sp(u32 frame) {
    (void)frame;
    VP_UNDECOMPILED("cur_frame_sp: no N64 stack on the host");
    return 0;
}

// The host record an N64 pointer into the wrestler records (A_WRESTLERS, 788 bytes each) names; the CPU's pointer
// globals (A_AI_SELF, A_AI_OPP, ...) hold such addresses. Null for any other address.
Wrestler *wrestler_ptr(u32 n64_addr) {
    u32 off = n64_addr - A_WRESTLERS;
    if (off >= 4u * 788u || off % 788u != 0)
        return nullptr;
    return &g_wrestlers[off / 788u];
}

}  // namespace vpw2
