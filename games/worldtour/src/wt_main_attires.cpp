// wt_main_attires.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_attires.cpp; checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x80007AC0: loads a texture file and a palette file into heap buffers owned by obj: for a nonzero id, file_lookup
// gives the file's size (info +8), heap_alloc that much, store the buffer at obj +0 (texture) / +4 (palette), and
// file_read it there. file_lookup and file_read use separate 16-byte stack records (sp+64 / sp+48, and sp+32).
// No Mercy: texts_init (0x8000A4DC). Not the same function (that one loads No Mercy's glyph sets and text tables);
// decompiled from the asm alone.
void tex_pal_load(u32 obj, s16 tex_file, s16 pal_file) {
    u32 io[4];  // sp+32: file_read's record, shared by both loads
    if (tex_file != 0) {
        u32 info[4];  // sp+64
        file_lookup(info, (u16)tex_file);
        u32 buf = heap_alloc(info[2]);
        mem_w32(obj + 0, buf);
        file_read(io, (u16)tex_file, buf);
    }
    if (pal_file != 0) {
        u32 info[4];  // sp+48
        file_lookup(info, (u16)pal_file);
        u32 buf = heap_alloc(info[2]);
        mem_w32(obj + 4, buf);
        file_read(io, (u16)pal_file, buf);
    }
}

}  // namespace wt
