// wt_main_scene.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_scene.cpp; checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x80001CD4: sets the light (position = pos[0..2] at 0x80042C70, scale byte `a` at 0x80042C7C, ambient byte `b`
// at 0x80042C7D) and relights the node tree `nodes` (node_tree_light).
// No Mercy: light_set (0x80001AA4). Scale and ambient are stored as bytes here (No Mercy converts them to f32), and
// the position comes first in the record (0x80042C70; No Mercy's is at +8 after the two floats).
void light_set(u32 nodes, u32 pos, u8 a, u8 b) {
    mem_wf32(0x80042C70, mem_f32(pos));      // light position x (No Mercy's A_LIGHT_POS)
    mem_wf32(0x80042C74, mem_f32(pos + 4));  // y
    mem_wf32(0x80042C78, mem_f32(pos + 8));  // z
    mem_w8(0x80042C7C, a);                   // light scale (No Mercy's A_LIGHT_SCALE, an f32 there)
    mem_w8(0x80042C7D, b);                   // ambient (No Mercy's A_LIGHT_AMB, an f32 there)
    node_tree_light(nodes);
}

// N64 0x80001D2C: per-vertex lighting of a node tree into each vertex's alpha byte (+15).
// No Mercy: node_tree_light (0x80001B10). Scale and ambient are bytes (0x80042C7C / 0x80042C7D) converted per
// vertex; the unlit case stores the ambient byte directly; the clamp is on the truncated integer (>= 256 -> 255)
// instead of an f64 compare; the vertex count compare is signed.
// - for each sibling with a draw record (+20) and node +26 set: L = normalize(light position - the first record's
//   centre (+12 / +16 / +20) through the node's world matrix (+92))
// - for each record of the chain: O = its node's (+4) world origin; per vertex (count s16 +44, 16-byte vertices at
//   +48), N = normalize(the s8 normal (+12..+14) through the world matrix - O); alpha = ambient, or when L.N > 0
//   trunc(ambient + scale * L.N) clamped to 255
// - then the node's children (+4), recursively, whether lit or not
void node_tree_light(u32 node) {
    for (; node != 0; node = mem_u32(node + 8)) {
        u32 rec = mem_u32(node + 20);
        if (rec != 0 && mem_u8(node + 26) != 0) {
            f32 lx, ly, lz;
            mtx_mul_point(node + 92, mem_f32(rec + 12), mem_f32(rec + 16), mem_f32(rec + 20), &lx, &ly, &lz);
            lx = mem_f32(0x80042C70) - lx;  // light position
            ly = mem_f32(0x80042C74) - ly;
            lz = mem_f32(0x80042C78) - lz;
            func_80013B60(&lx, &ly, &lz);  // normalize
            do {
                f32 ox, oy, oz;
                mtx_mul_point(mem_u32(rec + 4) + 92, 0.0f, 0.0f, 0.0f, &ox, &oy, &oz);
                u32 v = mem_u32(rec + 48);
                if (mem_s16(rec + 44) > 0) {
                    s32 i = 0;
                    do {
                        f32 nx, ny, nz;
                        mtx_mul_point(mem_u32(rec + 4) + 92, (f32)mem_s8(v + 12), (f32)mem_s8(v + 13),
                                      (f32)mem_s8(v + 14), &nx, &ny, &nz);
                        nx = nx - ox;
                        ny = ny - oy;
                        nz = nz - oz;
                        func_80013B60(&nx, &ny, &nz);
                        f32 dx = lx * nx;
                        f32 dy = ly * ny;
                        f32 dz = lz * nz;
                        f32 d = dx + dy;
                        d = d + dz;
                        u8 ambient = mem_u8(0x80042C7D);
                        if (0.0f < d) {
                            u8 scale = mem_u8(0x80042C7C);
                            f32 c = (f32)(s32)ambient + (f32)(s32)scale * d;  // (lbu: the u32 fix-up never fires)
                            s32 alpha = (s32)c;  // trunc.w.s
                            if (alpha < 256)
                                mem_w8(v + 15, (u8)alpha);
                            else
                                mem_w8(v + 15, 255);
                        } else {
                            mem_w8(v + 15, ambient);
                        }
                        i++;
                        v += 16;
                    } while (i < mem_s16(rec + 44));
                }
                rec = mem_u32(rec + 8);
            } while (rec != 0);
        }
        u32 child = mem_u32(node + 4);
        if (child != 0)
            node_tree_light(child);
    }
}

// N64 0x80001948: sets a draw record's centre (f32 +12 / +16 / +20) to the mean of its node's vertices (node = rec +4;
// vertices at node +12, 16 bytes each with s16 x / y / z at +0 / +2 / +4; count = the s8 at node +27). No vertex
// pointer: nothing written. The sums are 64-bit integers, divided by the count with __ll_div (0x8001358C) and
// converted with __ll_to_f (0x800138CC). A count <= 0 sums nothing; a nonzero count still divides (0 / n = 0).
// No Mercy: draw_rec_centre (0x800017D0). Sums in s64 and divides as integers (the mean truncates toward zero
// before the conversion), where No Mercy sums in f32 and multiplies by (f32)(1.0 / count); the loop is signed
// (blez), not unsigned.
void draw_rec_centre(u32 rec) {
    u32 node = mem_u32(rec + 4);
    u32 verts = mem_u32(node + 12);
    if (verts == 0)
        return;
    s64 sum[3] = {0, 0, 0};  // x, y, z (sp+96, sp+88, sp+80)
    s32 count = mem_s8(node + 27);
    for (s32 i = 0; i < count; i++) {
        sum[0] += (s64)mem_s16(verts + 16u * (u32)i + 0);
        sum[1] += (s64)mem_s16(verts + 16u * (u32)i + 2);
        sum[2] += (s64)mem_s16(verts + 16u * (u32)i + 4);
    }
    if (count != 0) {
        for (s32 k = 0; k < 3; k++) {
            // __ll_div (0x8001358C): 64-bit signed divide by the sign-extended count.
            s64 divisor = (s64)count;
            if (divisor == 0) trap(__func__, "break 7: signed divide by zero");
            if (divisor == -1 && sum[k] == INT64_MIN) trap(__func__, "break 6: signed divide overflow");
            sum[k] = sum[k] / divisor;
        }
    }
    // __ll_to_f (0x800138CC) for each.
    mem_wf32(rec + 12, (f32)sum[0]);
    mem_wf32(rec + 16, (f32)sum[1]);
    mem_wf32(rec + 20, (f32)sum[2]);
}

// N64 0x80001C94: draw_rec_centre for every draw record in a node's chain (node +20, then record +8).
// No Mercy: node_recs_centre (0x800018A4). No difference found.
void node_recs_centre(u32 node) {
    for (u32 rec = mem_u32(node + 20); rec != 0; rec = mem_u32(rec + 8))
        draw_rec_centre(rec);
}

}  // namespace wt
