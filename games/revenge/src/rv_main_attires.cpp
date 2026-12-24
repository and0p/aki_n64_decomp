// rv_main_attires.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_attires.cpp; checked
// against the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x8002AA28: sets up text drawing: loads archive files 1 and 2 into buffers of their own size (pointers at
// 0x80064AD0 / 0x80064AD4: the small and large fonts glyph_width and glyph_draw read),
// allocates the 128 x 24-byte text records
// (3072 bytes, 0x8007FC34; +0 cleared, last record first) and the 40 x 72-byte string buffer pool (2880 bytes,
// 0x8007FC3C; +64 / +68 cleared), and clears the word 0x8007FC38.
// No Mercy: texts_init (0x8000A4DC). No argument; two files (1 and 2) read into heap buffers sized by file_lookup,
// where No Mercy reads four glyph files (18835, 17528, 17529, 17527) to fixed addresses; 24-byte text records with
// only +0 cleared (No Mercy 28 bytes, +0 and +4); a 72-byte pool record (No Mercy 88, keys +80 / +84).
void texts_init() {
    u32 info[4];   // sp+16: file_lookup's record (info[2] = size)
    u32 rd1[4];    // sp+32
    u32 rd2[4];    // sp+48
    file_lookup(info, 1);
    u32 buf = heap_alloc(info[2]);
    mem_w32(0x80064AD0, buf);  // the small font, 30 bytes a glyph
    file_read(rd1, 1, buf);
    file_lookup(info, 2);
    buf = heap_alloc(info[2]);
    mem_w32(0x80064AD4, buf);  // the large font, 72 bytes a glyph
    file_read(rd2, 2, buf);
    const u32 texts = heap_alloc(3072);
    mem_w32(0x8007FC34, texts);  // the text records
    for (s32 i = 127; i >= 0; i--)
        mem_w32(texts + 24u * (u32)i, 0);
    const u32 pool = heap_alloc(2880);
    mem_w32(0x8007FC3C, pool);  // the string buffer pool
    for (s32 i = 0; i < 40; i++) {
        mem_w32(pool + 72u * (u32)i + 64, 0);
        mem_w32(pool + 72u * (u32)i + 68, 0);
    }
    mem_w32(0x8007FC38, 0);
}

// N64 0x8000B3C4: wrestler `slot`'s roster word (0x8006A2A4 + 2 x slot).
// No Mercy: roster_name_id (0x80013F8C).
s16 roster_name_id(s16 slot) {
    return mem_s16(0x8006A2A4u + 2u * (u32)(s32)slot);
}

// N64 0x8002B7E0: the 42-byte attire record of roster word `name`, attire `bank` (0-3): finds the entry whose u16
// +0 is `name` in the 11 roster groups at 0x8003A4F8 (8 bytes each: +0 the address of a table of entry pointers,
// +4 u16 the count), else the default entry 0x8003A59C; its byte +2 is the wrestler index. Returns
// *0x8003A594 + 42 * (index * 4 + bank), or *0x8003A594 itself when the index is not 1-79 or bank not 0-3.
// - roster_wrestler_index (0x8002B5AC) and attire_ptr (0x8002B790) in rv_strings.cpp, written inline.
u32 attire_record_get(s16 name, s16 bank) {
    s32 found = -1;  // group << 8 | index
    for (s32 group = 0; group < 11; group++) {
        u32 grp = 0x8003A4F8 + 8u * (u32)group;  // the roster group records
        bool hit = false;
        for (s32 i = 0; i < (s32)mem_u16(grp + 4); i++) {
            // The u16 roster word against the sign-extended name.
            if ((s32)mem_u16(mem_u32(mem_u32(grp) + 4u * (u32)i)) == (s32)name) {
                found = (group << 8) + i;
                hit = true;
                break;
            }
        }
        if (hit)
            break;
    }
    u32 entry;
    if (found >= 0)
        entry = mem_u32(mem_u32(0x8003A4F8 + 8u * (u32)(found >> 8)) + 4u * (u32)(found & 0xFF));
    else
        entry = 0x8003A59C;  // the default entry
    u32 wrestler = mem_u8(entry + 2);
    if (wrestler - 1 < 79 && (u32)(s32)bank < 4)
        return mem_u32(0x8003A594) + 42u * (wrestler * 4 + (u32)(s32)bank);  // the attire records
    return mem_u32(0x8003A594);
}
}  // namespace revenge
