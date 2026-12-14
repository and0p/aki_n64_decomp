// rv_main_attires.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_attires.cpp; checked against the
// machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x8002AA28: sets up text drawing: loads archive files 1 and 2 into buffers of their own size (pointers at
// 0x80064AD0 / 0x80064AD4: the glyph width tables text_measure reads), allocates the 128 x 24-byte text records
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
    mem_w32(0x80064AD0, buf);  // glyph width table A
    file_read(rd1, 1, buf);
    file_lookup(info, 2);
    buf = heap_alloc(info[2]);
    mem_w32(0x80064AD4, buf);  // glyph width table B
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

}  // namespace revenge
