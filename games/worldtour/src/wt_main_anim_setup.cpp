// wt_main_anim_setup.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_anim_setup.cpp;
// checked against the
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

// N64 0x80009B14: frees the animation data: the metadata (anim_table_free), the four slots' stream buffers and
// the animation header table, clearing the header pointer.
// Revenge: anim_system_free (0x80008AF0).
void anim_system_free() {
    anim_table_free();
    u32 p = A_ANIM_STREAM_BUF;
    do {
        heap_free(mem_u32(p));
        p += 4;
    } while (p != A_ANIM_STREAM);
    // ? The buffer pointers are not cleared; the one store after the loop lands one past the array, on
    //   g_anim_stream[0] +0x00 (0x80047BE8). Looks like a `buf[i] = NULL;` outside the loop's braces in the
    //   source. Kept literally.
    mem_w32(p, 0);
    heap_free(mem_u32(A_ANIM_HEADERS));
    mem_w32(A_ANIM_HEADERS, 0);
}

// N64 0x80009CA4: sets model slot `slot`'s animation stream scale matrix (g_anim_stream[slot] +0x18) to a
// uniform guScaleF by the slot's body scale (model_size_scale).
// Revenge: model_scale_apply (0x80008C94).
void model_scale_apply(s16 slot) {
    const f32 scale = model_size_scale(slot);
    // The original builds the matrix straight into RDRAM; mtx_scale takes a host matrix, so it is built
    // in a temporary and copied out (mtx_scale only stores: mtx_identity writes all 16 floats, then the
    // diagonal is set).
    f32 m[16];
    mtx_scale(m, scale, scale, scale);
    const u32 dst = A_ANIM_STREAM + 0x8Cu * (u32)(s32)slot + 0x18;
    for (u32 k = 0; k < 16; k++)
        mem_wf32(dst + 4 * k, m[k]);
}

// N64 0x8000B8B0: the body scale of the wrestler loaded in model slot `slot`: the roster entry
// (g_model_roster, group << 8 | index + 1) and costume (g_model_costume) pick the costume record in
// g_costume_tables; bits 12-14 of its first s16 index the f32 table at 0x8002E5B0 (1.0, 0.98, 1.02, 1.04, 1.03).
// Revenge: model_size_scale (0x8000B370).
f32 model_size_scale(s16 slot) {
    const s32 roster = mem_s16(A_MODEL_ROSTER + 2u * (u32)(s32)slot);
    const u32 group = (u32)(roster >> 8) & 0x1F;
    const u32 index = (u32)(roster - 1) & 0x1F;
    const u32 list = mem_u32(mem_u32(A_COSTUME_TABLES + 4 * group) + 4 * index);  // the wrestler's costume list
    const s32 costume = mem_s16(A_MODEL_COSTUME + 2u * (u32)(s32)slot);
    const u32 rec = mem_u32(list + 4u * (u32)costume);
    const s32 bits = mem_s16(rec);
    const u32 kind = (u32)(bits & 0x7000) >> 12;
    return mem_f32(0x8002E5B0u + 4 * kind);  // f32[5]: body scale by kind (only 5 entries are floats)
}

// N64 0x8009290C: rewrites a 16-entry palette (u16 RGBA5551 at `tlut`) as IA16 entries 0xFF00 | v, v being one
// channel of the colour as 8 bits (red for channel 0, green for 1, blue otherwise; (c & 0xF8) + 7, or 0).
// Revenge: tlut_channel_to_ia16_alpha (0x80007960).
void tlut_channel_to_ia16_alpha(u32 tlut, u8 channel) {
    for (s32 i = 0; i < 16; i++) {
        u32 entry = tlut + 2 * i;
        s32 value;
        if (channel == 0)
            value = (mem_u16(entry) >> 8) & 0xF8;  // red
        else if (channel == 1)
            value = (mem_u16(entry) >> 3) & 0xF8;  // green
        else
            value = (mem_u16(entry) << 2) & 0xF8;  // blue
        u16 level = (u16)value;
        if (value > 0)
            level = (u16)(value + 7);
        mem_w16(entry, (u16)(level | 0xFF00));
    }
}

// N64 0x800095C0: reads the header word (first 4 bytes) of each of the 2598 animation files (file ids 2901-5498)
// into the g_anim_headers array (A_ANIM_HEADERS, allocated by models_init), through a 4-byte heap buffer.
void anim_headers_load() {
    u32 buf = heap_alloc(4);
    for (s32 i = 0; i < 2598; i++) {
        u32 info[4];  // sp+64: the FileInfo (+0 ROM address)
        file_lookup(info, (u16)(i + 2901));
        rom_dma(info[0], buf, 4);
        // Unaligned word copy (lwl / lwr, swl / swr); the array pointer is reloaded each time.
        mem_w32(mem_u32(A_ANIM_HEADERS) + 4u * (u32)i, mem_u32(buf));
    }
    heap_free(buf);
}
}  // namespace wt
