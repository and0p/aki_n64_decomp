// rv_main_ring.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_ring.cpp; checked against
// the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x8000F710: shapes rope side `side`'s 84 vertices at `vtx` from its push records (0x8005A1A4 + 120 side +
// 40 rope: f32 +0 push x, +4 dy, +8 dz). Per station k (x = 74k - 224) and rope r: the push falls off linearly
// toward the posts at -224 / 224, ratio = (x + 224) / (px + 224) on the near side (x < px) else (224 - x) /
// (224 - px); y = dy * ratio + rope height (u8 0x80036D2C[r]), z = dz * ratio; each cross-section vertex j gets
// y + (s8)0x80036D18[j] (+2) and z + (s8)0x80036D1C[j] (+4), truncated. The station's u16 at 0x8005A118 + 40 side +
// 2k is the third rope's dz * ratio as an unsigned conversion. Then the side's six segment records (u32 at
// 0x8005A100 + 40 side) get +20 = (f32) the larger of the two (s16) station values around them.
// No Mercy: rope_shape (0x80021B10). No difference found (addresses only).
void rope_shape(u32 vtx, s32 side) {
    u32 v = vtx;                                   // t1
    const u32 push = 0x8005A1A4 + (u32)side * 120;  // the side's three rope push records
    for (s16 k = 0; k < 7; k++) {
        const f32 x = (f32)((s32)k * 74 - 224);
        f32 z = 0.0f;  // f4 after the rope loop: the third rope's
        for (u32 r = 0; r < 3; r++) {
            const u32 p = push + 40 * r;
            const f32 px = mem_f32(p);
            f32 num, den;
            if (x < px) {
                num = x - (-224.0f);
                den = px - (-224.0f);
            } else {
                num = 224.0f - x;
                den = 224.0f - px;
            }
            const f32 ratio = num / den;
            f32 y = mem_f32(p + 4) * ratio;
            z = mem_f32(p + 8) * ratio;
            y = y + (f32)(s32)mem_u8(0x80036D2C + r);  // u8[3]: the rope heights
            u32 a = v + 4;
            for (u32 j = 0; j < 4; j++) {
                mem_w16(a - 2, (u16)(s32)(y + (f32)(s32)mem_s8(0x80036D18 + j)));  // s8[4]: cross-section dy
                mem_w16(a, (u16)(s32)(z + (f32)(s32)mem_s8(0x80036D1C + j)));      // s8[4]: cross-section dz
                v += 16;
                a += 16;
            }
        }
        // c.le.s 2^31 <= z: trunc(z - 2^31) | 0x80000000, else trunc(z); the halfword stored.
        u32 h;
        if (2147483648.0f <= z)
            h = (u32)(s32)(z - 2147483648.0f) | 0x80000000u;
        else
            h = (u32)(s32)z;
        mem_w16(0x8005A118 + (u32)side * 40 + 2 * (u32)(s32)k, (u16)h);  // s16[7]: the station tops
    }
    const u32 base = (u32)side * 40;
    for (u32 i = 0; i < 6; i++) {
        s16 a = mem_s16(0x8005A118 + base + 2 * i);
        const s16 b = mem_s16(0x8005A11A + base + 2 * i);
        if (a < b)
            a = b;
        mem_wf32(mem_u32(0x8005A100 + base + 4 * i) + 20, (f32)(s32)a);  // u32[6]: the side's segment records
    }
}

// N64 0x8000F964: one rope segment's display list at `dl`: no culling, the render mode, one fixed combiner, then
// per rope r two G_TRI2: vertices (4r+2, 4r+3, 4r+14), (4r+3, 4r+14, 4r+15) and (4r, 4r+1, 4r+12),
// (4r+1, 4r+12, 4r+13) (two crossed ribbons between the near and far station), a pipe sync, back-face culling on,
// G_ENDDL. Returns the address of the G_ENDDL.
// No Mercy: rope_dl (0x80021D64). One combiner (0xFCFFFFFF / 0xFFFE793C) and no G_SETOTHERMODE_H; No Mercy picks a
// one- or two-cycle combiner and cycle type by 0x80047EB2. The list is 12 commands (No Mercy 13).
u32 rope_dl(u32 dl) {
    u32 p = dl;
    mem_w32(p, 0xD9FFF9FF);  // G_GEOMETRYMODE: clear G_CULL_FRONT | G_CULL_BACK
    mem_w32(p + 4, 0);
    mem_w32(p + 8, 0xE200001C);  // G_SETOTHERMODE_L: render mode
    mem_w32(p + 12, 0x0F0A4000);
    mem_w32(p + 16, 0xFCFFFFFF);  // G_SETCOMBINE
    mem_w32(p + 20, 0xFFFE793C);
    p += 24;
    for (u32 r = 0; r < 3; r++) {
        const u32 b = 8 * r;  // vertex indices are doubled in G_TRI2
        const u32 i2 = (b + 4) & 0xFF, i3 = (b + 6) & 0xFF, i14 = (b + 28) & 0xFF, i15 = (b + 30) & 0xFF;
        mem_w32(p, 0x06000000 | (i2 << 16) | (i3 << 8) | i14);  // G_TRI2
        mem_w32(p + 4, (i3 << 16) | (i14 << 8) | i15);
        const u32 i0 = b & 0xFF, i1 = (b + 2) & 0xFF, i12 = (b + 24) & 0xFF, i13 = (b + 26) & 0xFF;
        mem_w32(p + 8, 0x06000000 | (i0 << 16) | (i1 << 8) | i12);  // G_TRI2
        mem_w32(p + 12, (i1 << 16) | (i12 << 8) | i13);
        p += 16;
    }
    mem_w32(p, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(p + 4, 0);
    mem_w32(p + 8, 0xD9FFFFFF);  // G_GEOMETRYMODE: set G_CULL_BACK
    mem_w32(p + 12, 0x00000400);
    mem_w32(p + 16, 0xDF000000);  // G_ENDDL
    mem_w32(p + 20, 0);
    return p + 16;
}

}  // namespace revenge
