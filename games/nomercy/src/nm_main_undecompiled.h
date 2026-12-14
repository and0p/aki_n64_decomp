// Callees of the decompiled code that are not decompiled and are not libultra (nm_libultra.h): code in another overlay
// (loaded at the same addresses as the match overlay's) and stand-ins with no N64 code. nm_main_undecompiled.cpp stops
// at NM_UNDECOMPILED in each. The main-segment functions the overlay used to reach through stubs here are now decompiled in
// the nm_main_*.cpp files (2026-11-20 integration); the library ones went to nm_libultra.h.
#pragma once
#include "nm_funcs.h"

namespace nm {

// Stand-in with no N64 code: the running thread's sp inside the calling function after its prologue (frame
// `frame` bytes). Only rom_dma (nm_main_boot.cpp) needs it: its message queue lives in its own stack frame.
u32 cur_frame_sp(u32 frame);

// Entries of whatever overlay is loaded when these main-segment callers run (not the match overlay: there these
// addresses fall inside other functions).
u32 ovl_800D9AB0(s32 a0, s16 a1, s32 a2);                              // 0x800D9AB0: weapon_off_mask_build's option query
s32 func_800E74B8(s32 id, s32 value);                                  // 0x800E74B8: profile_block_decode (result stored as a u16)
void func_800E76D0(s32 a0, s32 a1);                                    // 0x800E76D0: profile_block_decode
void func_800E7B54(u32 id_list, u32 buf);                              // 0x800E7B54: profile_block_decode
s32 func_800E7BF8(s32 index, u32 buf);                                 // 0x800E7BF8: profile_block_decode

}  // namespace nm
