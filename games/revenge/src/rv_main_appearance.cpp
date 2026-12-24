// rv_main_appearance.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_appearance.cpp;
// checked against the machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800B7BC4: loads each slot's three move-set files.
// - Only a slot whose roster entry (A_SLOT_ROSTER) is not -1.
// - The base file id is the u16 at table[(roster & 0xFF) - 1], the table pointer taken from 0x80038A64 by roster
//   bits 8-11.
// - file_read loads base (to 0x800705A0 + 64 x slot), base + 1 (to 0x80075478 + 6704 x slot) and base + 2 (to
//   0x8007C5B8 + 1536 x slot), each with its own 16-byte request record on the stack.
// No Mercy: match_load_wrestlers (0x80114348) does this job, unpacking each slot's roster record (slot_load_b,
// moveset_unpack) instead of reading three files.
void match_load_movesets() {
    for (s16 i = 0; i < 4; i++) {
        s16 roster = mem_s16(A_SLOT_ROSTER + 2 * (u32)(s32)i);
        if (roster == -1)
            continue;
        // 0x80038A64: u32 pointers to u16 file-id lists, by roster bits 8-11; the low byte is 1-based (0 is not
        // checked: it reads the u16 before the list).
        u32 list = mem_u32(A_ROSTER_FILE_LISTS + (((u32)roster & 0xF00) >> 6));
        u16 base = mem_u16(list + (u32)((s32)((u32)roster & 0xFF) - 1) * 2u);
        u32 header_info[4];  // sp+16
        file_read(header_info, base, A_ATTRS + 64u * (u32)(s32)i);
        u32 moves_info[4];   // sp+32
        file_read(moves_info, (u16)(base + 1), A_MOVESETS + 6704u * (u32)(s32)i);
        u32 anims_info[4];   // sp+48
        file_read(anims_info, (u16)(base + 2), A_MOVE_ANIMS + 1536u * (u32)(s32)i);
    }
}

}  // namespace revenge
