// wt_main_text_objects.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_text_objects.cpp; checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x80028E90: makes (or finds) the text for (text, kind); returns its 24-byte slot, 0 when there is no slot or
// no memory. text & 0x40000000: a number (low 20 bits), formatted into a stack buffer while rendering.
// No Mercy: text_load (0x8000B354). Not the same function (that one builds the created wrestlers' attires): this
// is No Mercy's text_create (0x80009F6C), simpler: no 32767-byte budget, no margin, no scratch copy; kind bits
// 1 / 4 / 2 / 8 each run their own pass after rendering.
// - text_slot_find (text_slot_find): the slot; 0 -> return 0. A slot already made (+0 != 0) is returned as is.
// - +0 = the string (or the stack buffer, with number_format writing the number into it); +18 = kind.
// - text_measure measures it (+8 the bitmap size); +4 = heap_alloc(+8), cleared; none -> +0 = 0, return 0.
// - text_render renders it; +0 = the number word again for a number.
// - kind & 1: text_italic; & 4: text_bold; & 2: text_thicken; & 8: text_outline_pass.
u32 text_create(u32 text, u16 kind) {
    u32 slot = text_slot_find(text, kind);
    if (slot == 0)
        return 0;
    if (mem_u32(slot + 0) != 0)
        return slot;  // already made
    u32 number = text & 0x40000000;
    if (number != 0) {
        // ? the original's buffer is its own stack (sp+44, 44 bytes), which has no address here: a stand-in as No
        // Mercy's text_create uses (A_STK_NUMBUF 0x807FE500)
        const u32 numbuf = 0x807FE500;
        mem_w32(slot + 0, numbuf);
        number_format(numbuf, text & 0x000FFFFF, kind);
    } else {
        mem_w32(slot + 0, text);
    }
    mem_w16(slot + 18, kind);
    text_measure(slot, kind);
    u32 bitmap = heap_alloc(mem_u32(slot + 8));
    mem_w32(slot + 4, bitmap);
    if (bitmap == 0) {
        mem_w32(slot + 0, 0);
        return 0;
    }
    mem_zero(mem_u32(slot + 4), mem_u32(slot + 8));
    text_render(slot, kind);
    if (number != 0)
        mem_w32(slot + 0, text);  // the number word again, not the dead stack buffer
    if (kind & 1)
        text_italic(slot, kind);
    if (kind & 4)
        text_bold(slot);
    if (kind & 2)
        text_thicken(slot);
    if (kind & 8)
        text_outline_pass(slot);
    return slot;
}

// N64 0x80028FCC: frees a text: when its string is a buffer of the pool *0x80062078 (2176 bytes) that buffer is
// cleared too (text_buf_free); then the bitmap (+4) is freed and the string word cleared. Nothing for a free slot.
// No Mercy: text_release (0x8000A1BC). The pool is 2176 bytes (not 3520); the bitmap word +4 is freed but not
// cleared.
void text_release(u32 text) {
    u32 str = mem_u32(text + 0);
    if (str == 0)
        return;
    u32 pool = mem_u32(0x80062078);  // u32: the string buffer pool (No Mercy's A_STR_POOL)
    if (!(str < pool) && str < pool + 2176)
        text_buf_free(str);
    heap_free(mem_u32(text + 4));
    mem_w32(text + 0, 0);
}

}  // namespace wt
