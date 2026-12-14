// wt_main_anim_setup.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_anim_setup.cpp; checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x800090C8: (x, y, z, 1) x M with row vectors (M a 4x4 f32 matrix in RDRAM), writing only the x and z of
// the result.
// No Mercy: mtx_mul_point_xz (0x800111F4). No difference found in the arithmetic; the matrix is an RDRAM address
// here (its one caller, limb_shadows_place, passes a node's matrix, node + 92).
void mtx_mul_point_xz(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oz) {
    f32 a = mem_f32(m + 0) * x;
    f32 b = mem_f32(m + 16) * y;
    f32 c = mem_f32(m + 32) * z;
    a = a + b;
    a = a + c;
    *ox = mem_f32(m + 48) + a;
    a = mem_f32(m + 8) * x;
    b = mem_f32(m + 24) * y;
    a = a + b;
    c = mem_f32(m + 40) * z;
    a = a + c;
    *oz = mem_f32(m + 56) + a;
}

// N64 0x80009224: the centre and bounds of a render node's vertices (s8 count at node +27, Vtx array pointer at
// +12; positions s16 at +0 / +2 / +4 of each 16-byte Vtx), kept in 64-bit integers. The centre is each sum
// divided by the count as a 64-bit integer division (__ll_div), then converted to f32 (__ll_to_f). x and y keep
// true max / min; the z bounds are compared against the running y ones (a slip in the original): max.z takes a
// vertex z greater than the running max.y, min.z one below the running min.y, starting from vertex 0's z. A count
// of 0 or less writes nothing. center / max / min are RDRAM addresses of 3 f32.
// No Mercy: vtx_bounds (0x80011554). The centre is an integer quotient (sum / count, truncated, then to f32) where
// No Mercy multiplies (f32)sum by an f32 1 / count; a negative count returns at once (No Mercy only tests 0).
void vtx_bounds(u32 node, u32 center, u32 max, u32 min) {
    const s32 n = mem_s8(node + 27);
    const u32 v = mem_u32(node + 12);
    s64 sx = 0, sy = 0, sz = 0;
    if (n <= 0)
        return;
    s64 max_x = mem_s16(v), max_y = mem_s16(v + 2), max_z = mem_s16(v + 4);  // sp+112, sp+104, sp+96
    s64 min_x = max_x, min_y = max_y, min_z = max_z;                          // sp+88, sp+80, sp+72
    u32 p = v;
    for (s32 i = 0; i != n; i++) {
        sx += mem_s16(p);
        sy += mem_s16(p + 2);
        sz += mem_s16(p + 4);
        const s64 x = mem_s16(p);
        if (max_x < x)
            max_x = x;
        if (x < min_x)
            min_x = x;
        const s64 y = mem_s16(p + 2);
        if (max_y < y)
            max_y = y;
        if (y < min_y)
            min_y = y;
        const s64 z = mem_s16(p + 4);
        if (max_y < z)  // sic: against max_y
            max_z = z;
        if (z < min_y)  // sic: against min_y
            min_z = z;
        p += 16;
    }
    mem_wf32(center + 0, (f32)vtx_bounds_ll_div(sx, (s64)n));  // __ll_div, then __ll_to_f
    mem_wf32(center + 4, (f32)vtx_bounds_ll_div(sy, (s64)n));
    mem_wf32(center + 8, (f32)vtx_bounds_ll_div(sz, (s64)n));
    mem_wf32(max + 0, (f32)max_x);  // __ll_to_f
    mem_wf32(max + 4, (f32)max_y);
    mem_wf32(max + 8, (f32)max_z);
    mem_wf32(min + 0, (f32)min_x);
    mem_wf32(min + 4, (f32)min_y);
    mem_wf32(min + 8, (f32)min_z);
}

// N64 0x80009B78: after the model's render tree is built, the bounds of each part's mesh: for joints 1-22 except
// 20, vtx_bounds of render node j (A_MODEL_NODES + 5060 slot + 220 j) into joint record j (A_MODEL_JOINTS + 2852
// slot + 124 j): centre at +0x48, max at +0x30, min at +0x3C; then +0x60 = (centre.x, max.y, centre.z), the top of
// the part above its centre. A node with no vertices leaves +0x30..+0x50 as they were, and +0x60 is still written
// from them.
// No Mercy: model_part_bounds (0x80011FB8). Joint 21 is measured here (No Mercy skips 20 and 21); the joint record
// is indexed by j (not j - 1), all in RDRAM.
void model_part_bounds(s16 slot) {
    for (s32 j = 1; j != 23; j++) {
        if (j == 20)
            continue;
        const u32 node = A_MODEL_NODES + (u32)((s32)slot * 5060) + (u32)(j * 220);
        const u32 jt = A_MODEL_JOINTS + (u32)((s32)slot * 2852) + (u32)(j * 124);
        vtx_bounds(node, jt + 72, jt + 48, jt + 60);
        const f32 cx = mem_f32(jt + 72);
        const f32 top = mem_f32(jt + 52);
        const f32 cz = mem_f32(jt + 80);
        mem_wf32(jt + 96, cx);
        mem_wf32(jt + 100, top);
        mem_wf32(jt + 104, cz);
    }
}

// N64 0x80009158: wraps an angle in degrees into (-180, 180]: subtracts 360 while above 180, adds 360 while at
// or below -180, each step in f64 and rounded back to f32.
f32 angle_wrap_deg(f32 deg) {
    f64 d = (f64)deg;
    if (0.0 <= d) {
        if (180.0 < d) {  // 0x80033F80
            do {
                deg = (f32)(d - 360.0);  // 0x80033F88
                d = (f64)deg;
            } while (180.0 < d);
        }
        return deg;
    }
    if (d <= -180.0) {  // 0x80033F90
        do {
            deg = (f32)(d + 360.0);  // 0x80033F98
            d = (f64)deg;
        } while (d <= -180.0);
    }
    return deg;
}

// N64 0x800091FC: the angle from `a` to `b` in degrees, wrapped into (-180, 180]: angle_wrap_deg(b - a).
f32 angle_diff_deg(f32 a, f32 b) {
    return angle_wrap_deg(b - a);
}

}  // namespace wt
