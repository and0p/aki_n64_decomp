// wm_main_ring.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_ring.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x8001DD50: shapes rope side `side`'s 84 vertices at `vtx` from its push records (0x8007D2B4 + 120 side + 40
// rope: f32 +0 push x, +4 dy, +8 dz). Per station k (x = 74k - 224) and rope r: ratio = (x + 224) / (px + 224) when
// x < px, else (224 - x) / (224 - px); y = dy * ratio + rope height (u8 0x80047C44[r]), z = dz * ratio; each
// cross-section vertex j gets y + (s8)0x80047C28[j] and z + (s8)0x80047C2C[j], truncated. The station's u16 at
// 0x8007D228 + 40 side + 2k is the third rope's dz * ratio as an unsigned conversion. Then the side's six segment
// records (u32 at 0x8007D210 + 40 side) get +20 = (f32) the larger of the two (s16) station values around them.
// No Mercy: rope_shape (0x80021B10). No difference found beyond addresses.
void rope_shape(u32 vtx, s32 side) {
    u32 v = vtx;
    const u32 sag = 0x8007D2B4 + (u32)side * 120;  // rope push records (No Mercy A_ROPE_SAG)
    for (s16 k = 0; k < 7; k++) {
        const f32 x = (f32)((s32)k * 74 - 224);
        f32 z = 0.0f;  // f4 after the rope loop: the third rope's
        for (u32 r = 0; r < 3; r++) {
            const u32 p = sag + 40 * r;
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
            y = y + (f32)(s32)mem_u8(0x80047C44 + r);  // rope heights
            u32 a = v + 4;
            for (u32 j = 0; j < 4; j++) {
                mem_w16(a - 2, (u16)(s32)(y + (f32)(s32)mem_s8(0x80047C28 + j)));  // cross-section dy
                mem_w16(a, (u16)(s32)(z + (f32)(s32)mem_s8(0x80047C2C + j)));      // cross-section dz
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
        mem_w16(0x8007D228 + (u32)side * 40 + 2 * (u32)(s32)k, (u16)h);  // station dz (No Mercy A_ROPE_TOP_DZ)
    }
    const u32 base = (u32)side * 40;
    for (u32 i = 0; i < 6; i++) {
        s16 a = mem_s16(0x8007D228 + base + 2 * i);
        const s16 b = mem_s16(0x8007D22A + base + 2 * i);
        if (a < b)
            a = b;
        mem_wf32(mem_u32(0x8007D210 + base + 4 * i) + 20, (f32)(s32)a);  // segment records (No Mercy A_ROPE_SIDES)
    }
}

// N64 0x8001DFA4: one rope segment's display list at `dl` (13 commands): no culling, the render mode, a combiner
// and cycle type by 0x800413A2 (one-cycle 0xFC45FE8B / 0xFFFFF9FC, or two-cycle 0xFC45FEA3 / 0xF00FF83F), then per
// rope r two G_TRI2: (4r+2, 4r+3, 4r+14), (4r+3, 4r+14, 4r+15) and (4r, 4r+1, 4r+12), (4r+1, 4r+12, 4r+13), a pipe
// sync, back-face culling on, G_ENDDL. Returns the address of the G_ENDDL.
// No Mercy: rope_dl (0x80021D64). No difference found beyond the flag's address.
u32 rope_dl(u32 dl) {
    u32 p = dl;
    mem_w32(p, 0xD9FFF9FF);  // G_GEOMETRYMODE: clear G_CULL_FRONT | G_CULL_BACK
    mem_w32(p + 4, 0);
    mem_w32(p + 8, 0xE200001C);  // G_SETOTHERMODE_L: render mode
    mem_w32(p + 12, 0x0F0A4000);
    p += 16;
    if (mem_u16(0x800413A2) == 0) {  // two-cycle flag (No Mercy A_RENDER_2CYCLE)
        mem_w32(p, 0xFC45FE8B);  // G_SETCOMBINE
        mem_w32(p + 4, 0xFFFFF9FC);
        mem_w32(p + 8, 0xE3000A01);  // G_SETOTHERMODE_H: G_CYC_1CYCLE
        mem_w32(p + 12, 0);
    } else {
        mem_w32(p, 0xFC45FEA3);  // G_SETCOMBINE
        mem_w32(p + 4, 0xF00FF83F);
        mem_w32(p + 8, 0xE3000A01);  // G_SETOTHERMODE_H: G_CYC_2CYCLE
        mem_w32(p + 12, 0x00100000);
    }
    p += 16;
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

}  // namespace wm2000
