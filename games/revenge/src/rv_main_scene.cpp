// rv_main_scene.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_scene.cpp; checked against the
// machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x80001888: draw_rec_centre for each draw record of `node`'s chain (node +20, then record +8).
// node_attach_display calls it.
// No Mercy: node_recs_centre (0x800018A4). No difference found.
void node_recs_centre(u32 node) {
    for (u32 rec = mem_u32(node + 20); rec != 0; rec = mem_u32(rec + 8))
        draw_rec_centre(rec);
}

// N64 0x800018C4: sets the light (scale = (f32) low byte of a2 at 0x80048270, ambient = (f32) low byte of a3 at
// 0x80048274, position = dir[0..2] at 0x80048278) and relights the node tree `nodes` (node_tree_light).
// No Mercy: light_set (0x80001AA4). No difference found (the light globals sit at 0x80048270 here).
void light_set(u32 nodes, u32 dir, s32 a2, s32 a3) {
    f32 x = mem_f32(dir);
    f32 y = mem_f32(dir + 4);
    f32 z = mem_f32(dir + 8);
    mem_wf32(0x80048270, (f32)(s32)(a2 & 0xFF));  // light scale (No Mercy LIGHT_SCALE)
    mem_wf32(0x80048274, (f32)(s32)(a3 & 0xFF));  // light ambient (No Mercy LIGHT_AMB)
    mem_wf32(0x80048278, x);                      // light position (No Mercy LIGHT_POS)
    mem_wf32(0x8004827C, y);
    mem_wf32(0x80048280, z);
    node_tree_light(nodes);
}

// Static helper (No Mercy's f32_to_u32): the compiler's f32 -> u32 conversion the original inlines (trunc.w.s;
// values from 2^31 up are converted less 2^31 with bit 31 set). No N64 address of its own.
static u32 light_f32_to_u32(f32 v) {
    if (2147483648.0f <= v)
        return (u32)(s32)(v - 2147483648.0f) | 0x80000000u;
    return (u32)(s32)v;
}

// N64 0x80001930: per-vertex lighting of a node tree into each vertex's alpha byte (+15). For each sibling with a
// draw record and node +26 set: L = normalize(light position - the first record's centre (+12..+20) through the
// node's world matrix (+92)). Then for each record of the chain, O = its node's (+4) world origin, and per vertex
// N = normalize(the s8 normal (+12..+14) through that world matrix - O); alpha = ambient, plus scale * (L . N) when
// that is positive, clamped to 255. Then the node's children (+4), recursively, whether lit or not.
// No Mercy: node_tree_light (0x80001B10). No difference found (light globals at 0x80048270, 255.0 at 0x8003B0A0).
void node_tree_light(u32 node) {
    for (; node != 0; node = mem_u32(node + 8)) {
        u32 rec = mem_u32(node + 20);
        if (rec != 0 && mem_u8(node + 26) != 0) {
            f32 lx, ly, lz;
            mtx_mul_point(node + 92, mem_f32(rec + 12), mem_f32(rec + 16), mem_f32(rec + 20), &lx, &ly, &lz);
            lx = mem_f32(0x80048278) - lx;  // light position
            ly = mem_f32(0x8004827C) - ly;
            lz = mem_f32(0x80048280) - lz;
            func_8001B4A0(&lx, &ly, &lz);  // guNormalize
            for (; rec != 0; rec = mem_u32(rec + 8)) {
                f32 ox, oy, oz;
                mtx_mul_point(mem_u32(rec + 4) + 92, 0.0f, 0.0f, 0.0f, &ox, &oy, &oz);
                u32 vtx = mem_u32(rec + 48);
                // the vertex count (lh +44) is re-read each pass and compared unsigned
                for (u32 i = 0; i < (u32)(s32)mem_s16(rec + 44); i++) {
                    u32 v = vtx + 16 * i;
                    f32 nx, ny, nz;
                    mtx_mul_point(mem_u32(rec + 4) + 92, (f32)(s32)mem_s8(v + 12), (f32)(s32)mem_s8(v + 13),
                                  (f32)(s32)mem_s8(v + 14), &nx, &ny, &nz);
                    nx = nx - ox;
                    ny = ny - oy;
                    nz = nz - oz;
                    func_8001B4A0(&nx, &ny, &nz);  // guNormalize
                    f32 d = lx * nx;
                    f32 t = ly * ny;
                    f32 u = lz * nz;
                    d = d + t;
                    d = d + u;
                    f32 c = mem_f32(0x80048274);  // light ambient
                    if (0.0f < d) {
                        c = c + mem_f32(0x80048270) * d;  // light scale
                        if (255.0 < (f64)c)  // 0x8003B0A0 (double 255.0)
                            c = 255.0f;
                    }
                    mem_w8(v + 15, (u8)light_f32_to_u32(c));
                }
            }
        }
        u32 child = mem_u32(node + 4);
        if (child != 0)
            node_tree_light(child);
    }
}

// N64 0x800016F4: a draw record's centre (+12/+16/+20) = the mean of its node's vertices (node at rec +4; vertices at
// node +12, count the s8 at node +27, s16 x / y / z at +0 / +2 / +4 of each 16-byte vertex). Sums and means are
// 64-bit integers: each sum is divided (__ll_div, truncating) by the count taken as an unsigned 32-bit value, then
// converted to f32 (__ll_to_f). No vertices pointer: nothing written; count 0: (0, 0, 0).
// No Mercy: draw_rec_centre (0x800017D0). Integer arithmetic: s64 sums, an s64 divide by the count, then one
// conversion to f32; No Mercy sums in f32 and multiplies by (f32)(1.0 / count). The means are therefore truncated
// to whole units here.
void draw_rec_centre(u32 rec) {
    u32 node = mem_u32(rec + 4);
    u32 v = mem_u32(node + 12);
    if (v == 0)
        return;
    s64 sx = 0, sy = 0, sz = 0;
    s32 n = mem_s8(node + 27);
    if (n != 0) {
        u32 i = 0;
        u32 p = v;
        do {  // the count is compared unsigned: a negative byte would loop ~4G times
            i++;
            sx += (s64)mem_s16(p);
            sy += (s64)mem_s16(p + 2);
            sz += (s64)mem_s16(p + 4);
            p += 16;
        } while (i < (u32)n);
    }
    if (n != 0) {
        s64 d = (s64)(u32)n;  // __ll_div's divisor: high word 0, low word the sign-extended count
        sx = sx / d;
        sy = sy / d;
        sz = sz / d;
    }
    mem_wf32(rec + 12, (f32)sx);  // __ll_to_f
    mem_wf32(rec + 16, (f32)sy);
    mem_wf32(rec + 20, (f32)sz);
}

// N64 0x80001C28: 4x4 f32 matrix product out = a x b (row-major, out[i][j] = sum over k of a[i][k] * b[k][j]).
// Each element is summed from 0.0f in k order (0 + p0 + p1 + p2 + p3) and stored as soon as it is done, row by row.
// No Mercy: mtx_mul (0x80001E08). Revenge sums from 0.0f (0 + p0 ..., so an all -0 sum is +0; No Mercy starts
// from p0) and re-reads a's row per element (No Mercy caches the row first, so out may alias a there, not here).
void mtx_mul(const f32 *a, const f32 *b, f32 *out) {
    for (u32 i = 0; i < 4; i++) {
        for (u32 j = 0; j < 4; j++) {
            f32 sum = 0.0f;
            for (u32 k = 0; k < 4; k++)
                sum = sum + a[i * 4 + k] * b[k * 4 + j];
            out[i * 4 + j] = sum;  // stored before the next element is read (matters only if out aliases a or b)
        }
    }
}

// N64 0x80001CA0: 1 when point a projects left of point b through the view-projection 0x80048288: x / (w + 1000)
// for each, with x = p . column 0 + m12 and w = p . column 2 + m14 (sums in row order). a, b: f32[3] in N64 RAM.
// No Mercy: view_x_less (0x8000214C). The + 1000 is an f32 add here (No Mercy adds 1000.0 in double); matrix at
// 0x80048288.
s32 view_x_less(u32 a, u32 b) {
    const u32 M = 0x80048288;  // the view-projection matrix (No Mercy A_VIEWPROJ), f32[16]
    f32 ax = mem_f32(a), ay = mem_f32(a + 4), az = mem_f32(a + 8);
    f32 bx = mem_f32(b), by = mem_f32(b + 4), bz = mem_f32(b + 8);
    f32 xa = mem_f32(M + 0) * ax;
    f32 ya = mem_f32(M + 16) * ay;
    f32 wa = mem_f32(M + 8) * ax;
    f32 wa_y = mem_f32(M + 24) * ay;
    f32 wa_z = mem_f32(M + 40) * az;
    f32 wb = mem_f32(M + 8) * bx;
    f32 wb_y = mem_f32(M + 24) * by;
    wa = wa + wa_y;
    f32 xa_z = mem_f32(M + 32) * az;
    xa = xa + ya;
    wb = wb + wb_y;
    f32 xb = mem_f32(M + 0) * bx;
    wa = wa + wa_z;
    xa = xa + xa_z;
    f32 xb_y = mem_f32(M + 16) * by;
    wa = wa + mem_f32(M + 56);
    xa = xa + mem_f32(M + 48);
    f32 wb_z = mem_f32(M + 40) * bz;
    wa = wa + 1000.0f;
    xb = xb + xb_y;
    f32 xb_z = mem_f32(M + 32) * bz;
    xa = xa / wa;
    wb = wb + wb_z;
    xb = xb + xb_z;
    wb = wb + mem_f32(M + 56);
    xb = xb + mem_f32(M + 48);
    wb = wb + 1000.0f;
    xb = xb / wb;
    return xa < xb ? 1 : 0;
}

// N64 0x80001DC4: updates the world matrices (+92) of a tree of render nodes: for `node` and each sibling (+8), a
// node with no parent (+0) copies its local matrix (+28) to +92 (mem_copy, 64 bytes); otherwise +92 = local (+28)
// x the parent's world matrix (parent +92). Then its children (+4), recursively.
// No Mercy: node_tree_update (0x80002268). No difference found.
void node_tree_update(u32 node) {
    for (; node != 0; node = mem_u32(node + 8)) {
        u32 parent = mem_u32(node + 0);
        if (parent == 0) {
            mem_copy(node + 28, node + 92, 64);
        } else {
            // the 4x4 product written inline (the same loop as mtx_mul), on RDRAM matrices
            u32 a = node + 28;     // local matrix
            u32 b = parent + 92;   // parent's world matrix
            u32 out = node + 92;   // world matrix
            for (u32 i = 0; i < 4; i++) {
                for (u32 j = 0; j < 4; j++) {
                    f32 sum = 0.0f;
                    for (u32 k = 0; k < 4; k++)
                        sum = sum + mem_f32(a + 16 * i + 4 * k) * mem_f32(b + 16 * k + 4 * j);
                    mem_wf32(out + 16 * i + 4 * j, sum);
                }
            }
        }
        u32 child = mem_u32(node + 4);
        if (child != 0)
            node_tree_update(child);
    }
}

// N64 0x80001EA8: each draw-list record's sort key (+40), then sorts the draw list 0x80046860 (s16 count
// 0x80047062) by key, largest first (far to near).
// No Mercy: scene_depth_update (0x800022D8) followed by scene_nodes_sort (0x80002400), one function here. The key
// is bias * 1024 + z * 1024 in f32 (No Mercy: (f32)((z + bias) * 1024.0) in double); only node byte +25 skips the
// projection (No Mercy also tests byte +24 bit 0x80); the key is first stored as bias * 1024 for every record.
// - For each record (count re-read each pass, compared unsigned): +40 = bias (+36) * 1024.0f. When its node
//   (+4) has byte +25 clear: node +156 = node world (+92) x view-projection (0x80048288), the record centre
//   (+12..+20) through it to +24/+28/+32 (mtx_mul_point), then +40 = +40 + z (+32) * 1024.0f, then
//   +40 += sqrt(x^2 + y^2).
// - a0's low 16 bits nonzero: a full insertion sort; zero: one bubble pass (adjacent swaps). A compare that fails
//   (equal or NaN) leaves the pair.
void scene_depth_sort(s32 a0) {
    const u32 LIST = 0x80046860;   // draw list, u32[] of record addresses
    const u32 COUNT = 0x80047062;  // draw list count, s16
    const u32 M = 0x80048288;      // the view-projection matrix
    if (mem_s16(COUNT) != 0) {
        u32 i = 0;
        do {
            u32 rec = mem_u32(LIST + 4 * i);
            f32 key = mem_f32(rec + 36) * 1024.0f;
            u32 node = mem_u32(rec + 4);
            mem_wf32(rec + 40, key);
            if (mem_u8(node + 25) == 0) {
                // node +156 = node +92 x view-projection, the 4x4 product written inline
                for (u32 r = 0; r < 4; r++) {
                    for (u32 c = 0; c < 4; c++) {
                        f32 sum = 0.0f;
                        for (u32 k = 0; k < 4; k++)
                            sum = sum + mem_f32(node + 92 + 16 * r + 4 * k) * mem_f32(M + 16 * k + 4 * c);
                        mem_wf32(node + 156 + 16 * r + 4 * c, sum);
                    }
                }
                // mtx_mul_point is declared with host outputs: write them to the record afterwards
                f32 px, py, pz;
                mtx_mul_point(node + 156, mem_f32(rec + 12), mem_f32(rec + 16), mem_f32(rec + 20), &px, &py, &pz);
                mem_wf32(rec + 24, px);
                mem_wf32(rec + 28, py);
                mem_wf32(rec + 32, pz);
                f32 z_key = mem_f32(rec + 32) * 1024.0f;
                f32 x2 = mem_f32(rec + 24);
                x2 = x2 * x2;
                f32 y2 = mem_f32(rec + 28);
                y2 = y2 * y2;
                f32 k2 = mem_f32(rec + 40) + z_key;
                f32 s = x2 + y2;
                mem_wf32(rec + 40, k2);
                f32 r = sqrtf_n64(s);
                mem_wf32(rec + 40, mem_f32(rec + 40) + r);
            }
            i++;
        } while (i < (u32)(s32)mem_s16(COUNT));
    }
    if ((a0 & 0xFFFF) != 0) {
        u32 n = (u32)(s32)mem_s16(COUNT);  // read once
        for (u32 i = 1; i < n; i++) {
            u32 cur = mem_u32(LIST + 4 * i);
            u32 j = i;
            while (j != 0) {
                u32 prev = mem_u32(LIST + 4 * (j - 1));
                if (!(mem_f32(prev + 40) < mem_f32(cur + 40)))
                    break;
                mem_w32(LIST + 4 * j, prev);
                j--;
            }
            mem_w32(LIST + 4 * j, cur);
        }
    } else {
        u32 n = (u32)(s32)mem_s16(COUNT);  // read once
        for (u32 i = 1; i < n; i++) {
            u32 prev = mem_u32(LIST + 4 * (i - 1));
            u32 cur = mem_u32(LIST + 4 * i);
            if (mem_f32(prev + 40) < mem_f32(cur + 40)) {
                mem_w32(LIST + 4 * i, prev);
                mem_w32(LIST + 4 * (i - 1), cur);
            }
        }
    }
}

}  // namespace revenge
