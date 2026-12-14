// vp_main_model_tex.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_model_tex.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x8001C770: unpacks a 21-byte bit-packed appearance at `packed` into the appearance bytes (fields 0-56;
// bytes not listed are left as they were). After the common fields a 1-bit flag (+11) picks one of two layouts of
// the rest: 0: +9, +15, +12, +18, +21, +24, +27 at 3, 4, 7, 7, 5, 5, 5 bits; 1: a 4-bit value v split into
// +9 = v / 5 and +18 = v % 5, then +15, +12, +21, +19, +20, +22, +23 at 2, 5, 5, 5, 5, 5, 5 bits.
// No Mercy: appearance_unpack (0x8001AC44). Different format: 21 bytes (not 23), its own field order and widths
// (two 0-bit reads into +2 and +40), and the flag-selected second half, where No Mercy reads one fixed list of 38.
void appearance_unpack(u32 packed, u8 *appearance) {
    BitStream bs;
    bitstream_init(&bs, packed, 21);
    appearance[0] = (u8)bitstream_read(&bs, 4);
    appearance[1] = (u8)bitstream_read(&bs, 2);
    appearance[2] = (u8)bitstream_read(&bs, 0);
    appearance[3] = (u8)bitstream_read(&bs, 7);
    appearance[4] = (u8)bitstream_read(&bs, 5);
    appearance[5] = (u8)bitstream_read(&bs, 5);
    appearance[6] = (u8)bitstream_read(&bs, 6);
    appearance[7] = (u8)bitstream_read(&bs, 5);
    appearance[8] = (u8)bitstream_read(&bs, 5);
    appearance[30] = (u8)bitstream_read(&bs, 3);
    appearance[31] = (u8)bitstream_read(&bs, 5);
    appearance[32] = (u8)bitstream_read(&bs, 5);
    appearance[33] = (u8)bitstream_read(&bs, 2);
    appearance[34] = (u8)bitstream_read(&bs, 5);
    appearance[36] = (u8)bitstream_read(&bs, 2);
    appearance[37] = (u8)bitstream_read(&bs, 5);
    appearance[39] = (u8)bitstream_read(&bs, 4);
    appearance[40] = (u8)bitstream_read(&bs, 0);
    appearance[42] = (u8)bitstream_read(&bs, 4);
    appearance[43] = (u8)bitstream_read(&bs, 5);
    appearance[45] = (u8)bitstream_read(&bs, 4);
    appearance[46] = (u8)bitstream_read(&bs, 5);
    appearance[48] = (u8)bitstream_read(&bs, 4);
    appearance[49] = (u8)bitstream_read(&bs, 5);
    appearance[51] = (u8)bitstream_read(&bs, 6);
    appearance[52] = (u8)bitstream_read(&bs, 5);
    appearance[53] = (u8)bitstream_read(&bs, 5);
    appearance[54] = (u8)bitstream_read(&bs, 5);
    appearance[55] = (u8)bitstream_read(&bs, 5);
    appearance[56] = (u8)bitstream_read(&bs, 5);
    appearance[10] = (u8)bitstream_read(&bs, 3);
    u32 flag = bitstream_read(&bs, 1);
    appearance[11] = (u8)flag;
    if ((u8)flag == 0) {
        appearance[9] = (u8)bitstream_read(&bs, 3);
        appearance[15] = (u8)bitstream_read(&bs, 4);
        appearance[12] = (u8)bitstream_read(&bs, 7);
        appearance[18] = (u8)bitstream_read(&bs, 7);
        appearance[21] = (u8)bitstream_read(&bs, 5);
        appearance[24] = (u8)bitstream_read(&bs, 5);
        appearance[27] = (u8)bitstream_read(&bs, 5);
    } else {
        u32 v = bitstream_read(&bs, 4);
        appearance[15] = (u8)bitstream_read(&bs, 2);
        appearance[12] = (u8)bitstream_read(&bs, 5);
        appearance[21] = (u8)bitstream_read(&bs, 5);
        appearance[19] = (u8)bitstream_read(&bs, 5);
        appearance[20] = (u8)bitstream_read(&bs, 5);
        appearance[22] = (u8)bitstream_read(&bs, 5);
        appearance[23] = (u8)bitstream_read(&bs, 5);
        appearance[9] = (u8)(v / 5);   // multu by 0xCCCCCCCD, >> 2: unsigned
        appearance[18] = (u8)(v % 5);
    }
}

// N64 0x8001D280: starts the ring bounce for impact sound `id` (0-5): target 0x800869D8 = 0x80047B40[id >> 1],
// current 0x800869DC = target * 0.5 (in double), step 0x800869E0 = (target - current) / 3 (times 1/3 in double).
// No Mercy: ring_bounce_start (0x8001B018). No difference found.
void ring_bounce_start(u16 id) {
    const u32 e = 0x80047B40 + ((u32)(id >> 1) << 2);  // f32[] bounce depths (-2, -4, -8)
    const f32 target = mem_f32(e);
    mem_wf32(0x800869D8, target);
    const f32 cur = (f32)((f64)mem_f32(e) * 0.5);
    const f32 diff = target - cur;
    mem_wf32(0x800869DC, cur);
    mem_wf32(0x800869E0, (f32)((f64)diff * 0.3333333333333333));
}

}  // namespace vpw2
