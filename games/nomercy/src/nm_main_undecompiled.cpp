// Bodies for nm_main_undecompiled.h: each stops a run at NM_UNDECOMPILED, so nothing goes on with a made-up value. Not tagged
// `// N64`: none of these is decompiled.
#include "nm_main_undecompiled.h"

namespace nm {

// Stop (the host has no N64 stack to place rom_dma's message queue on).
u32 cur_frame_sp(u32 frame) {
    NM_UNDECOMPILED("cur_frame_sp: no N64 stack on the host");
    return 0;
}

// Stop (code of another overlay).
u32 ovl_800D9AB0(s32 a0, s16 a1, s32 a2) {
    NM_UNDECOMPILED("ovl_800D9AB0: another overlay's 0x800D9AB0");
    return 0;
}

// Stop (code of another overlay).
s32 func_800E74B8(s32 id, s32 value) {
    NM_UNDECOMPILED("func_800E74B8: another overlay's 0x800E74B8");
    return 0;
}

// Stop (code of another overlay).
void func_800E76D0(s32 a0, s32 a1) {
    NM_UNDECOMPILED("func_800E76D0: another overlay's 0x800E76D0");
}

// Stop (code of another overlay).
void func_800E7B54(u32 id_list, u32 buf) {
    NM_UNDECOMPILED("func_800E7B54: another overlay's 0x800E7B54");
}

// Stop (code of another overlay).
s32 func_800E7BF8(s32 index, u32 buf) {
    NM_UNDECOMPILED("func_800E7BF8: another overlay's 0x800E7BF8");
    return 0;
}

}  // namespace nm
