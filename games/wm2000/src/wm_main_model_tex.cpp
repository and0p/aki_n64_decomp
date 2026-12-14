// wm_main_model_tex.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_model_tex.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x8001AC78: unpacks a 21-byte bit-packed appearance at `packed` (N64 address) into the caller's stack copy
// `out` (bitstream_read, LSB first, 38 fields of 0-7 bits; two reads are 0 bits wide and store 0). Bytes not
// listed are left as they were.
// No Mercy: appearance_unpack (0x8001AC44). Differs: 21 bytes, not 23, and another field list (offsets, widths
// and order taken from this game's 38 calls).
void appearance_unpack(u32 packed, u8 *out) {
    // {offset in out, bits}, in stream order (the original is 38 unrolled calls)
    static const u8 kFields[38][2] = {
        {0, 3},  {1, 3},  {2, 1},  {3, 7},  {4, 5},  {5, 5},  {6, 6},  {7, 5},  {8, 5},  {27, 3},
        {28, 5}, {29, 5}, {30, 3}, {31, 5}, {33, 3}, {34, 5}, {36, 5}, {37, 0}, {39, 3}, {40, 5},
        {42, 5}, {43, 5}, {45, 5}, {46, 5}, {48, 5}, {49, 5}, {50, 5}, {51, 5}, {52, 5}, {53, 3},
        {10, 0}, {11, 3}, {9, 4},  {15, 7}, {12, 7}, {18, 5}, {21, 5}, {24, 5},
    };
    BitStream bs;  // sp+16
    bitstream_init(&bs, packed, 21);
    for (u32 i = 0; i < 38; i++)
        out[kFields[i][0]] = (u8)bitstream_read(&bs, kFields[i][1]);
}

// N64 0x8001BB10: starts the ring bounce for impact sound `id`: target 0x8007CE88 = 0x80047C04[id >> 1],
// current 0x8007CE8C = target * 0.5, step 0x8007CE90 = (target - current) / 3.
// No Mercy: ring_bounce_start (0x8001B018). No difference found.
void ring_bounce_start(u16 id) {
    const u32 e = 0x80047C04 + ((u32)(id >> 1) << 2);  // bounce depths (No Mercy A_BOUNCE_TABLE)
    const f32 t = mem_f32(e);
    mem_wf32(0x8007CE88, t);  // bounce target (No Mercy A_BOUNCE_TARGET)
    const f32 cur = (f32)((f64)mem_f32(e) * 0.5);  // 0x8004AD80
    const f32 d = t - cur;
    mem_wf32(0x8007CE8C, cur);  // bounce current (No Mercy A_BOUNCE_CUR)
    mem_wf32(0x8007CE90, (f32)((f64)d * 0.3333333333333333));  // 0x8004AD88; bounce step (No Mercy A_BOUNCE_VEL)
}

// N64 0x8001BB78: sets the wobble timer (s16 0x8007CE86).
// No Mercy: wobble_timer_set (0x8001B080). No difference found.
void wobble_timer_set(s16 frames) {
    mem_w16(0x8007CE86, (u16)frames);  // wobble timer (No Mercy A_WOBBLE_TIMER)
}

}  // namespace wm2000
