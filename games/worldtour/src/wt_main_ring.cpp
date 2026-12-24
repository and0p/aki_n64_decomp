// wt_main_ring.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_ring.cpp; checked against
// the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x8000F790: fills one rope side's 84 vertices (Vtx array at node +12): 7 stations at x = -224 + 74 k, 3
// ropes each, 4 cross-section vertices per rope. Per vertex: x, s = (x + rng_main() % 8 + 224) * 32 (a 0-7 jitter;
// rng_main is never negative), t = (s8)0x80032B90[j] * 32, r = g = b = (s8)0x80032B94[j] (grey),
// alpha 255. y / z are left to rope_shape. 84 rng_main draws.
// No Mercy: rope_vertices_init (0x80021980). No colour style argument: the colour is one grey byte per cross-
// section vertex (No Mercy picks r, g, b from a colour set by style).
void rope_vertices_init(u32 node) {
    u32 v = mem_u32(node + 12);
    for (s32 x = -224; x != 294; x += 74) {
        const s16 xs = (s16)x;
        for (s32 r = 0; r != 3; r++) {
            for (u32 j = 0; j != 4; j++) {
                mem_w16(v + 0, (u16)xs);
                const s32 rnd = (s32)rng_main();
                const s32 jit = rnd % 8;  // andi 7; the minus 8 for a negative draw is never reached
                mem_w16(v + 8, (u16)((u32)(jit + xs + 224) << 5));
                mem_w16(v + 10, (u16)((u32)(s32)mem_s8(0x80032B90u + j) << 5));  // t per cross-section vertex
                const u32 shade = 0x80032B94u + j;  // grey per cross-section vertex
                mem_w8(v + 12, (u8)mem_s8(shade));
                mem_w8(v + 13, (u8)mem_s8(shade));
                mem_w8(v + 15, 255);
                mem_w8(v + 14, (u8)mem_s8(shade));
                v += 16;
            }
        }
    }
}

// f32 to u32 the way the compiler's unsigned conversion does in rope_shape (FCSR set to round toward zero, the
// flags tested with mask 0x78): an in-range value truncates, and a negative result gives 0xFFFFFFFF; an
// out-of-range one (invalid) is retried as value - 2^31 with the top bit set, or 0xFFFFFFFF when that fails too.
// No N64 address of its own; static to this file.
static u32 rope_f32_to_u32(f32 f) {
    // cvt.w.s is invalid for NaN and for values whose truncation does not fit in s32.
    if (f >= -2147483648.0f && f < 2147483648.0f) {
        const s32 t = (s32)f;
        return t < 0 ? 0xFFFFFFFFu : (u32)t;
    }
    const f32 g = f - 2147483648.0f;
    if (g >= -2147483648.0f && g < 2147483648.0f)
        return (u32)(s32)g | 0x80000000u;
    return 0xFFFFFFFFu;
}

// N64 0x8000F8A4: shapes rope side `side`'s 84 vertices at `vtx` from its deflection records (A_ROPE_STATE + 120
// side + 40 rope: f32 +4 push position along the side, +8 vertical offset, +12 outward offset). Per station k
// (x = 74 k - 224) and rope r: the push falls off linearly toward the posts at -224 / 224, ratio = (x + 224) /
// (px + 224) when x < px, else (224 - x) / (224 - px); y = rope height (A_ROPE_HEIGHTS) + dy * ratio, z = dz *
// ratio; cross-section vertex j gets y + (s8)0x80032B88[j] and z + (s8)0x80032B8C[j], truncated.
// - The station's halfword at 0x80058578 + 40 side + 2 k is the third rope's dz * ratio converted to unsigned
//   (a negative value gives 0xFFFF).
// - Then the side's six segment draw records (u32 at 0x80058560 + 40 side) get +20 = (f32) the larger of the two
//   (s16) station halfwords around them.
// No Mercy: rope_shape (0x80021B10). The deflection fields are at +4 / +8 / +12 (No Mercy +0 / +4 / +8); the
// unsigned conversion turns a negative value into 0xFFFF (No Mercy keeps the truncated value's low half).
void rope_shape(u32 vtx, s32 side) {
    u32 v = vtx;
    const u32 ropes = A_ROPE_STATE + (u32)(side * 120);
    const u32 tops = 0x80058560u + (u32)(side * 40);  // 6 segment record pointers, then 7 station halfwords at +24
    for (s32 xi = -224; xi < 294; xi += 74) {
        const f32 x = (f32)xi;
        f32 dz = 0.0f;  // f14 after the rope loop: the third rope's
        u32 rec = ropes;
        for (u32 r = 0; r != 3; r++) {
            const f32 px = mem_f32(rec + 4);
            f32 ratio;
            if (x < px)
                ratio = (x - -224.0f) / (px - -224.0f);
            else
                ratio = (224.0f - x) / (224.0f - px);
            const f32 h = (f32)(s32)mem_u8(A_ROPE_HEIGHTS + r);
            const f32 dy = mem_f32(rec + 8) * ratio;
            dz = mem_f32(rec + 12) * ratio;
            const f32 y = h + dy;
            for (u32 j = 0; j != 4; j++) {
                mem_w16(v + 16 * j + 2, (u16)(s32)((f32)(s32)mem_s8(0x80032B88u + j) + y));   // trunc.w.s
                mem_w16(v + 16 * j + 4, (u16)(s32)((f32)(s32)mem_s8(0x80032B8Cu + j) + dz));  // trunc.w.s
            }
            v += 64;
            rec += 40;
        }
        const u32 k = (u32)((xi + 224) / 74);
        mem_w16(tops + 24 + 2 * k, (u16)rope_f32_to_u32(dz));
    }
    for (u32 i = 0; i != 6; i++) {
        const s16 a = mem_s16(tops + 24 + 2 * i);
        const s16 b = mem_s16(tops + 24 + 2 * i + 2);
        const u32 seg = mem_u32(tops + 4 * i);
        if (b < a)
            mem_wf32(seg + 20, (f32)(s32)a);
        else
            mem_wf32(seg + 20, (f32)(s32)b);
    }
}

// N64 0x8000FBF0: one rope segment's display list at `dl` (12 F3DEX commands): clear culling, the render mode, a
// combiner, then per rope r two G_TRI2: vertices (4r+2, 4r+3, 4r+14), (4r+3, 4r+14, 4r+15) and (4r, 4r+1, 4r+12),
// (4r+1, 4r+12, 4r+13) (the near station's 12 vertices then the far one's: two crossed ribbons), a pipe sync,
// back-face culling on, G_ENDDL.
// No Mercy: rope_dl (0x80021D64). Older microcode opcodes (0xB6 / 0xB9 / 0xB1 / 0xB7 / 0xB8 against F3DEX2's 0xD9 /
// 0xE2 / 0x06 / 0xDF), one fixed combiner with no one- / two-cycle choice and no G_SETOTHERMODE_H; returns nothing
// used (v0 is left at the pipe sync's address).
// Revenge: rope_dl (0x8000F964).
void rope_dl(u32 dl) {
    u32 p = dl;
    mem_w32(p + 4, 0x00003000);  // G_CLEARGEOMETRYMODE: G_CULL_BOTH
    mem_w32(p + 0, 0xB6000000);
    p += 8;
    mem_w32(p + 0, 0xB900031D);  // G_SETOTHERMODE_L: render mode
    mem_w32(p + 4, 0x0F0A4000);
    p += 8;
    mem_w32(p + 0, 0xFCFFFFFF);  // G_SETCOMBINE
    mem_w32(p + 4, 0xFFFE793C);
    p += 8;
    for (u32 r = 0; r != 3; r++) {
        const u32 b = 8 * r;  // vertex indices are doubled in G_TRI2
        const u32 i2 = (b + 4) & 0xFF, i3 = (b + 6) & 0xFF, i14 = (b + 28) & 0xFF, i15 = (b + 30) & 0xFF;
        mem_w32(p + 0, 0xB1000000 | (i2 << 16) | (i3 << 8) | i14);  // G_TRI2
        mem_w32(p + 4, (i3 << 16) | (i14 << 8) | i15);
        p += 8;
        const u32 i0 = b & 0xFF, i1 = (b + 2) & 0xFF, i12 = (b + 24) & 0xFF, i13 = (b + 26) & 0xFF;
        mem_w32(p + 0, 0xB1000000 | (i0 << 16) | (i1 << 8) | i12);  // G_TRI2
        mem_w32(p + 4, (i1 << 16) | (i12 << 8) | i13);
        p += 8;
    }
    mem_w32(p + 0, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(p + 4, 0);
    p += 8;
    mem_w32(p + 4, 0x00002000);  // G_SETGEOMETRYMODE: G_CULL_BACK
    mem_w32(p + 0, 0xB7000000);
    p += 8;
    mem_w32(p + 0, 0xB8000000);  // G_ENDDL
    mem_w32(p + 4, 0);
}

}  // namespace wt
