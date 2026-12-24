// wm_main_scenery.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_scenery.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x8001AF10: loads arena 4's extra palettes and builds its six 4-part scenery objects (called from ring_build
// for ring index 4).
// - 2 x 4 files: file id = u16 entry j (+16) of the record that the word table 0x80047BF0[i] points to; each is
//   looked up (file_lookup), a buffer of its size allocated (heap_alloc, stored at 0x8007CE60 + 16 i + 4 j) and read
//   (file_read); with the greyscale flag (A_TLUT_GREYSCALE == 1) greyed as a palette of size / 2 colours
//   (tlut_greyscale).
// - 6 scenery objects: part tables 0x8007B870 + 936 k, files 0x8004773C, palettes 0x80047744 whose fourth entry
//   (0x8004774A) is set to 1689 + 2 k first, 4 parts; display lists to 0x8007B850 + 4 k.
// No Mercy: no counterpart known. arena_prop_build (0x8001D8EC) is another function: it builds one prop object on a
// node pair at z 1500; this builds no nodes, loads 8 files into heap buffers and makes six 4-part scenery objects.
void ring4_props_build() {
    for (u32 i = 0; i < 2; i++) {
        const u32 rec = mem_u32(0x80047BF0 + 4u * i);  // u32[2]: records whose u16[4] at +16 are file ids
        for (u32 j = 0; j < 4; j++) {
            const u16 file = mem_u16(rec + 16 + 2u * j);
            u32 info[4];  // file_lookup's record (sp+16); +8 the size
            file_lookup(info, file);
            const u32 bufp = 0x8007CE60 + 16u * i + 4u * j;  // u32[2][4]: the loaded buffers
            const u32 buf = heap_alloc(info[2]);
            mem_w32(bufp, buf);
            u32 info2[4];  // file_read's record (sp+32)
            file_read(info2, file, buf);
            if (mem_u16(A_TLUT_GREYSCALE) == 1)
                tlut_greyscale(mem_u32(bufp), (u16)((s32)info[2] / 2));  // srl 31 / addu / sra 1: rounds toward 0
        }
    }
    for (u32 k = 0; k < 6; k++) {
        mem_w16(0x8004774A, (u16)(1689 + 2 * k));  // palette entry 3 of the table 0x80047744
        mem_w32(0x8007B850 + 4u * k, scenery_object(0x8007B870 + 936u * k, 0x8004773C, 0x80047744, 4));
    }
}

}  // namespace wm2000
