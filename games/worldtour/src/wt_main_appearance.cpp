// wt_main_appearance.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_appearance.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800B07C0: loads the generic moves and each occupied slot's move-set files.
// - Clears the debug, match and phase flags.
// - Loads file 221 (the generic moves, to g_global_moves + 8).
// - For each occupied slot, the wrestler's four move-set files: base (header, to g_moveset_hdr[slot]), base + 1
//   (moves, g_moveset_moves[slot] + 8), base + 2 (animation lists, g_moveset_anims[slot] + 8) and base + 3
//   (the 0x60 block, g_moveset_x60[slot]).
// Revenge: match_load_movesets (0x800B7BC4). Differences:
// - World Tour also clears g_debug_flags, g_match_flags and g_match_phase and loads file 221 first.
// - The slot word is the u32 g_roster_slots (Revenge reads an s16).
// - The base file is an s16 from g_roster_movesets by group (bits 8-11) and index (low byte - 1).
// - Four files (Revenge three), all through one 16-byte info record on the stack.
void match_load_movesets() {
    mem_w16(A_DEBUG_FLAGS, 0);
    mem_w8(A_MATCH_FLAGS, 0);
    mem_w8(A_MATCH_PHASE, match_phase::Setup);
    u32 info[4];  // sp+24: file_read's returned FileInfo, shared by every load
    file_read(info, 221, A_GENERIC_MOVES + 8);
    for (s16 i = 0; i < 4; i++) {
        if (mem_u32(A_ROSTER_SLOTS + 4u * (u32)(s32)i) == 0xFFFFFFFFu)  // empty slot
            continue;
        s16 index = (s16)((mem_u32(A_ROSTER_SLOTS + 4u * (u32)(s32)i) & 0xFF) - 1);
        s16 group = (s16)((s32)(mem_u32(A_ROSTER_SLOTS + 4u * (u32)(s32)i) & 0xF00) >> 8);
        // Neither index (0 gives -1) nor group is checked by the original.
        s16 base = mem_s16(mem_u32(A_ROSTER_MOVESETS + 4u * (u32)(s32)group) + 2u * (u32)(s32)index);
        file_read(info, (u16)base, A_ATTRS + 0x20u * (u32)(s32)i);
        file_read(info, (u16)(base + 1), A_MOVESETS + 0x14D8u * (u32)(s32)i + 8);
        file_read(info, (u16)(base + 2), A_MOVE_ANIMS + 0x4D0u * (u32)(s32)i + 8);
        file_read(info, (u16)(base + 3), A_SLOT_MOVE_VARIANTS + 0x60u * (u32)(s32)i);
    }
}

}  // namespace wt
