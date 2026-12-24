// wt_main_scene.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_scene.cpp; checked against
// the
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

// N64 0x80002004: 4x4 f32 matrix product out = a x b (row i of out = row i of a times b). Each element is summed
// from 0.0f in the order a[i][0]*b[0][j] + a[i][1]*b[1][j] + a[i][2]*b[2][j] + a[i][3]*b[3][j] and stored straight
// into out, so (as in the original) it is not safe when out is a or b.
// Revenge: mtx_mul (0x80001C28).
void mtx_mul(const f32 *a, const f32 *b, f32 *out) {
    for (s32 i = 0; i < 4; i++) {
        const f32 *row = a + 4 * i;
        f32 *dst = out + 4 * i;
        for (s32 j = 0; j < 4; j++) {
            f32 sum = 0.0f;
            sum = sum + row[0] * b[j];
            sum = sum + row[1] * b[4 + j];
            sum = sum + row[2] * b[8 + j];
            sum = sum + row[3] * b[12 + j];
            dst[j] = sum;
        }
    }
}

// N64 0x800022EC: computes each display record's sort depth and sorts the record list. The list is the u32[] of
// display records at 0x80041060, s16 count at 0x80041862 (re-read every pass).
// - Per record: +40 = +36 x 1024. When its node (+4) is visible (node byte +25 == 0): node +156 = node +92 x the
//   view x projection matrix 0x80042C80 (mtx_mul), transforms the record's point (+12, +16, +20) through node +156 into
//   (+24, +28, +32) (mtx_mul_point), then +40 += +32 x 1024 and +40 += sqrt(+24^2 + +28^2).
// - mode != 0: a full insertion sort, largest +40 first.
// - mode == 0: one bubble pass, swapping neighbours whose later one has the larger +40.
// Revenge: scene_depth_sort (0x80001EA8).
void scene_depth_sort(s32 mode) {
    const u32 list = 0x80041060;   // u32[]: the display records to draw
    const u32 n_addr = 0x80041862; // s16: their count
    const u32 view = 0x80042C80;   // f32[4][4]: view x projection (camera_viewproj_set)
    s32 count = mem_s16(n_addr);
    for (s32 i = 0; i < count; i++) {
        u32 rec = mem_u32(list + 4u * (u32)i);
        u32 node = mem_u32(rec + 4);
        mem_wf32(rec + 40, mem_f32(rec + 36) * 1024.0f);
        if (mem_u8(node + 25) == 0) {
            // mtx_mul takes host matrices: copy node +92 and that matrix out, write the product to node +156
            f32 lhs[16], rhs[16], out[16];
            for (s32 k = 0; k < 16; k++) {
                lhs[k] = mem_f32(node + 92 + 4u * (u32)k);
                rhs[k] = mem_f32(view + 4u * (u32)k);
            }
            mtx_mul(lhs, rhs, out);
            for (s32 k = 0; k < 16; k++)
                mem_wf32(node + 156 + 4u * (u32)k, out[k]);
            mtx_mul_point(node + 156, mem_f32(rec + 12), mem_f32(rec + 16), mem_f32(rec + 20), rec + 24, rec + 28,
                          rec + 32);
            f32 x = mem_f32(rec + 24);
            f32 y = mem_f32(rec + 28);
            f32 zs = mem_f32(rec + 32) * 1024.0f;
            mem_wf32(rec + 40, mem_f32(rec + 40) + zs);
            f32 d = sqrtf_n64(x * x + y * y);
            mem_wf32(rec + 40, mem_f32(rec + 40) + d);
        }
        count = mem_s16(n_addr);
    }
    if ((s16)mode != 0) {
        if (count < 2)
            return;
        for (s32 i = 1; i < mem_s16(n_addr); i++) {
            u32 cur = mem_u32(list + 4u * (u32)i);
            s32 j = i;
            while (j > 0 && mem_f32(mem_u32(list + 4u * (u32)(j - 1)) + 40) < mem_f32(cur + 40)) {
                mem_w32(list + 4u * (u32)j, mem_u32(list + 4u * (u32)(j - 1)));
                j--;
            }
            mem_w32(list + 4u * (u32)j, cur);
        }
    } else {
        if (count < 2)
            return;
        for (s32 i = 1; i < count; i++) {
            u32 prev = mem_u32(list + 4u * (u32)(i - 1));
            u32 cur = mem_u32(list + 4u * (u32)i);
            if (mem_f32(prev + 40) < mem_f32(cur + 40)) {
                mem_w32(list + 4u * (u32)i, prev);
                mem_w32(list + 4u * (u32)(i - 1), cur);
                count = mem_s16(n_addr);  // the count is re-read only after a swap
            }
        }
    }
}
}  // namespace wt
