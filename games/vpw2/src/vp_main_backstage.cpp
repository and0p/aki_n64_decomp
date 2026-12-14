// vp_main_backstage.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_backstage.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x8001E93C: per-frame update of the 12 glare billboards (nodes 0x800805F0, 220 bytes each). Ring variant 2
// (0x800869D2) has none shown: when they are built (0x800812E0) all are hidden (mode 0x80). Otherwise, only while the
// camera looks up (eye y < target y): d = |atan2(eye - target) - atan2(eye)| (atan2f_n64, absf_b); with
// 0.2 - d >= 0 the alpha is ((0.2 - d) * 5)^2 * 128. Alpha > 0: the glare list's G_SETPRIMCOLOR (0x80047B18) gets
// black with that alpha and each billboard is shown (mode 5), aligned (func_80030A90, angle 0) along
// (-eye x, height - eye y, -eye z), placed at (0, height, 0) (heights 0x800812B0) and its tree updated; else all
// are hidden.
// No Mercy: glare_update (0x8001ED20). The ring-variant-2 early exit is new (No Mercy's caller checks the context
// instead); the rest is the same.
void glare_update() {
    u32 node = 0x800805F0;  // the glare nodes (No Mercy's 0x800771D0)
    if (mem_s16(0x800869D2) == 2) {
        if (mem_u32(0x800812E0) != 0) {  // built (No Mercy's 0x80077EC0)
            for (u32 i = 0; i < 12; i++) {
                mem_w8(node + 24, 128);
                node += 220;
            }
        }
        return;
    }
    f32 ex, ey, ez, tx, ty, tz;
    camera_eye_get(&ex, &ey, &ez);
    camera_target_get(&tx, &ty, &tz);
    u32 alpha = 0;  // s0 (left unset in the original on the paths that do not use it)
    f32 f4 = 0.0f;
    if (ey < ty) {
        const f32 a = atan2f_n64(ex - tx, ez - tz);
        const f32 b = atan2f_n64(ex, ez);
        const f32 d = absf_b(a - b);
        f4 = (f32)(0.2 - (f64)d);
        if (f4 < 0.0f) {
            f4 = 0.0f;
        } else {
            f4 = (f32)((f64)f4 * 5.0);
            f4 = f4 * f4;
            const f64 x = (f64)f4 * 128.0;
            // trunc to u32: values from 2^31 up go through x - 2^31 with the top bit set.
            if (2147483648.0 <= x)
                alpha = (u32)(s32)(x - 2147483648.0) | 0x80000000u;
            else
                alpha = (u32)(s32)x;
        }
    }
    if (0.0f < f4) {
        u32 hy = 0x800812B0;  // f32[12] billboard heights (No Mercy's 0x80077E90)
        mem_w32(0x80047B18, 0xFA000000);    // G_SETPRIMCOLOR in the glare list
        mem_w32(0x80047B1C, alpha & 0xFF);  // r = g = b = 0, a = alpha
        for (u32 i = 0; i < 12; i++) {
            mem_w8(node + 24, 5);
            f32 m[16];
            ram_mtx_load(node + 28, m);
            func_80030A90(m, 0.0f, -ex, mem_f32(hy) - ey, -ez);
            ram_mtx_store(node + 28, m);
            mtx_set_translation(node + 28, 0.0f, mem_f32(hy), 0.0f);
            hy += 4;
            node_tree_update(node);
            node += 220;
        }
    } else {
        for (u32 i = 0; i < 12; i++) {
            mem_w8(node + 24, 128);
            node += 220;
        }
    }
}

// N64 0x8001EBA4: when the glare billboards were built (0x800812E0 nonzero; not cleared here), node_buffers_free on
// each of the 12 nodes (0x800805F0) with its sprite record (0x80081040).
// No Mercy: glare_free (0x8001EF40). No difference found.
void glare_free() {
    if (mem_u32(0x800812E0) != 0) {
        u32 rec = 0x80081040;
        u32 node = 0x800805F0;
        for (u32 i = 0; i < 12; i++) {
            node_buffers_free(node, rec);
            rec += 52;
            node += 220;
        }
    }
}

}  // namespace vpw2
