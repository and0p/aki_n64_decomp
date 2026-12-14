// wm_main_backstage.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_backstage.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x8001DACC: per-frame update of the 12 glare billboards (220-byte nodes at 0x800748C0). Only while the camera
// looks up (eye y < target y): d = |atan2(eye - target) - atan2(eye)| (atan2f_n64 on x / z); with 0.2 - d >= 0
// the alpha is ((0.2 - d) * 5)^2 * 128 (f64 / f32 steps as the original). Visible (that value > 0): the glare
// display list's G_SETPRIMCOLOR (0x80047BD8) gets black with that alpha, and each billboard is shown (mode 5),
// aligned (func_8002FCC0, angle 0) along (-eye x, its height - eye y, -eye z), placed at (0, height, 0) (heights
// f32 at 0x80075580) and its tree updated. Otherwise all 12 are hidden (mode 0x80).
// No Mercy: glare_update (0x8001ED20). No difference found beyond addresses.
void glare_update() {
    f32 ex, ey, ez, tx, ty, tz;  // sp+24..+44
    camera_eye_get(&ex, &ey, &ez);
    camera_target_get(&tx, &ty, &tz);
    u32 node = 0x800748C0;  // glare nodes (No Mercy A_GLARE_NODES)
    u32 alpha = 0;          // s0 (not set when the value is 0; then unused)
    f32 f4;
    if (ey < ty) {
        const f32 a = atan2f_n64(ex - tx, ez - tz);  // atan2
        const f32 b = atan2f_n64(ex, ez);
        const f32 d = absf_b(a - b);
        f4 = (f32)(0.2 - (f64)d);  // 0x8004ADE8
        if (f4 < 0.0f) {
            f4 = 0.0f;
        } else {
            f4 = (f32)((f64)f4 * 5.0);  // 0x8004ADF0
            f4 = f4 * f4;
            const f64 v = (f64)f4 * 128.0;  // 0x8004ADF8
            // f64 -> u32 (0x8004AE00 = 2^31)
            if (2147483648.0 <= v)
                alpha = (u32)(s32)(v - 2147483648.0) | 0x80000000u;
            else
                alpha = (u32)(s32)v;
        }
    } else {
        f4 = 0.0f;
    }
    if (0.0f < f4) {
        const f32 zero = 0.0f;  // f20
        u32 hy = 0x80075580;    // billboard heights (No Mercy A_GLARE_Y)
        mem_w32(0x80047BD8, 0xFA000000);    // G_SETPRIMCOLOR (No Mercy A_GLARE_PRIM)
        mem_w32(0x80047BDC, alpha & 0xFF);  // r = g = b = 0, a = alpha
        for (u32 i = 0; i < 12; i++) {
            mem_w8(node + 24, 5);
            const u32 m = node + 28;  // the node's matrix in RDRAM
            f32 hm[16];
            // guAlignF-shaped builder: writes the whole host matrix, copied into the node after
            func_8002FCC0(hm, zero, -ex, mem_f32(hy) - ey, -ez);
            for (u32 k = 0; k < 16; k++)
                mem_wf32(m + 4 * k, hm[k]);
            // mtx_set_translation takes a host matrix: copied out of the node and back
            for (u32 k = 0; k < 16; k++)
                hm[k] = mem_f32(m + 4 * k);
            mtx_set_translation(hm, zero, mem_f32(hy), zero);  // a2 is the raw word at hy
            for (u32 k = 0; k < 16; k++)
                mem_wf32(m + 4 * k, hm[k]);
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

// N64 0x8001DCEC: frees the glare billboards' buffers: node_buffers_free on each of the 12 nodes (0x800748C0, 220
// bytes) with its sprite record (0x80075310, 52 bytes).
// No Mercy: glare_free (0x8001EF40). Differs: no "built" flag test; the 12 nodes are always freed.
void glare_free() {
    u32 part = 0x80075310;  // glare sprite records (No Mercy A_GLARE_PARTS)
    u32 node = 0x800748C0;  // glare nodes (No Mercy A_GLARE_NODES)
    for (u32 i = 0; i < 12; i++) {
        node_buffers_free(node, part);
        part += 52;
        node += 220;
    }
}

}  // namespace wm2000
