// wm_main_scene.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_scene.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x8000195C: for each draw record of `node`'s chain (node +20, then rec +8), sets the record's centre
// (+12/+16/+20) to the mean of its own node's vertices (rec +4 = that node; vertices at node +12, count the s8 at
// node +27, s16 x / y / z at +0 / +2 / +4 of each 16-byte vertex). A node with no vertices pointer: that record is
// left alone; count 0: (0, 0, 0). The count is sign-extended but compared and converted unsigned.
// No Mercy: node_recs_centre (0x800018A4), here with draw_rec_centre (0x800017D0)
// inlined: the parameter is the node whose record chain is walked, not one record.
void node_recs_centre(u32 node) {
    for (u32 rec = mem_u32(node + 20); rec != 0; rec = mem_u32(rec + 8)) {
        u32 rnode = mem_u32(rec + 4);
        u32 v = mem_u32(rnode + 12);
        if (v == 0)
            continue;
        f32 x = 0.0f, y = 0.0f, z = 0.0f;
        s32 n = mem_s8(rnode + 27);
        if (n != 0) {
            for (u32 i = 0; i < (u32)n; i++) {
                x = x + (f32)mem_s16(v + 16 * i);
                y = y + (f32)mem_s16(v + 16 * i + 2);
                z = z + (f32)mem_s16(v + 16 * i + 4);
            }
            f64 d = (f64)n;
            if (n < 0)
                d = d + 4294967296.0;  // 0x8004A7E0: cvt.d.w of an unsigned count
            f32 inv = (f32)(1.0 / d);  // 0x8004A7E8
            x = x * inv;
            y = y * inv;
            z = z * inv;
        }
        mem_wf32(rec + 12, x);
        mem_wf32(rec + 16, y);
        mem_wf32(rec + 20, z);
    }
}

// N64 0x80001CE4: sets the light (scale = (f32)a2 low byte at 0x80057140, ambient = (f32)a3 low byte at
// 0x80057144, position = dir[0..2] at 0x80057148) and relights the node tree `nodes` (node_tree_light).
// match_draw calls it with A_MATCH_LIGHT_POS.
// No Mercy: light_set (0x80001AA4). No difference found.
void light_set(u32 nodes, u32 dir, s32 a2, s32 a3) {
    f32 x = mem_f32(dir);
    f32 y = mem_f32(dir + 4);
    f32 z = mem_f32(dir + 8);
    mem_wf32(0x80057140, (f32)(a2 & 0xFF));  // light scale (No Mercy A_LIGHT_SCALE)
    mem_wf32(0x80057144, (f32)(a3 & 0xFF));  // light ambient (No Mercy A_LIGHT_AMB)
    mem_wf32(0x80057148, x);                 // light position (No Mercy A_LIGHT_POS)
    mem_wf32(0x8005714C, y);
    mem_wf32(0x80057150, z);
    node_tree_light(nodes);
}

// N64 0x80001D50: per-vertex lighting of a node tree into each vertex's alpha byte (+15). For each sibling with a
// draw record and node +26 set: L = normalize(light position - the first record's centre through the node's world
// matrix). Then for each record of the chain, O = its node's world origin, and per vertex N = normalize(the s8
// normal through the world matrix - O); alpha = ambient, plus scale * (L . N) when that is positive, clamped to
// 255. Then the node's children (recursively), whether lit or not.
// No Mercy: node_tree_light (0x80001B10). No difference found.
void node_tree_light(u32 node) {
    for (; node != 0; node = mem_u32(node + 8)) {
        u32 rec = mem_u32(node + 20);
        if (rec != 0 && mem_u8(node + 26) != 0) {
            f32 lx, ly, lz;
            mtx_mul_point(node + 92, mem_f32(rec + 12), mem_f32(rec + 16), mem_f32(rec + 20), &lx, &ly, &lz);
            lx = mem_f32(0x80057148) - lx;  // light position
            ly = mem_f32(0x8005714C) - ly;
            lz = mem_f32(0x80057150) - lz;
            func_80033740(&lx, &ly, &lz);  // normalize
            for (; rec != 0; rec = mem_u32(rec + 8)) {
                f32 ox, oy, oz;
                mtx_mul_point(mem_u32(rec + 4) + 92, 0.0f, 0.0f, 0.0f, &ox, &oy, &oz);
                u32 vtx = mem_u32(rec + 48);
                // the count (lh) is re-read each pass and compared unsigned
                for (u32 i = 0; i < (u32)(s32)mem_s16(rec + 44); i++) {
                    u32 v = vtx + 16 * i;
                    f32 nx, ny, nz;
                    mtx_mul_point(mem_u32(rec + 4) + 92, (f32)mem_s8(v + 12), (f32)mem_s8(v + 13),
                                  (f32)mem_s8(v + 14), &nx, &ny, &nz);
                    nx = nx - ox;
                    ny = ny - oy;
                    nz = nz - oz;
                    func_80033740(&nx, &ny, &nz);  // normalize
                    f32 d = lx * nx;
                    f32 t = ly * ny;
                    f32 u = lz * nz;
                    d = d + t;
                    d = d + u;
                    f32 c = mem_f32(0x80057144);  // light ambient
                    if (0.0f < d) {
                        c = c + mem_f32(0x80057140) * d;  // light scale
                        if (255.0 < (f64)c)  // 0x8004A7F0 (double)
                            c = 255.0f;
                    }
                    // f32 -> u32 (trunc.w.s, with the 2^31 split), low byte stored
                    u32 a;
                    if (2147483648.0f <= c)
                        a = (u32)(s32)(c - 2147483648.0f) | 0x80000000u;
                    else
                        a = (u32)(s32)c;
                    mem_w8(v + 15, (u8)a);
                }
            }
        }
        u32 child = mem_u32(node + 4);
        if (child != 0)
            node_tree_light(child);
    }
}

// N64 0x8000244C: 1 when point a projects left of point b through the view-projection 0x80057198: x / (w + 1000)
// for each, with x = p . column 0 + m12 and w = p . column 2 + m14 (sums in row order; the + 1000 in double,
// 0x8004A7F8). barrier_update calls it. a, b: f32[3] in N64 RAM.
// No Mercy: view_x_less (0x8000214C). No difference found.
s32 view_x_less(u32 a, u32 b) {
    const u32 M = 0x80057198;  // view-projection matrix (No Mercy A_VIEWPROJ)
    f32 ax = mem_f32(a), ay = mem_f32(a + 4), az = mem_f32(a + 8);
    f32 bx = mem_f32(b), by = mem_f32(b + 4), bz = mem_f32(b + 8);
    f32 xa = mem_f32(M + 0) * ax;
    f32 xb = mem_f32(M + 0) * bx;
    f32 wa = mem_f32(M + 8) * ax;
    xa = xa + mem_f32(M + 16) * ay;
    xb = xb + mem_f32(M + 16) * by;
    wa = wa + mem_f32(M + 24) * ay;
    xa = xa + mem_f32(M + 32) * az;
    wa = wa + mem_f32(M + 40) * az;
    wa = wa + mem_f32(M + 56);
    xa = xa + mem_f32(M + 48);
    wa = (f32)((f64)wa + 1000.0);
    xa = xa / wa;
    f32 wb = mem_f32(M + 8) * bx;
    wb = wb + mem_f32(M + 24) * by;
    wb = wb + mem_f32(M + 40) * bz;
    wb = wb + mem_f32(M + 56);
    xb = xb + mem_f32(M + 32) * bz;
    xb = xb + mem_f32(M + 48);
    wb = (f32)((f64)wb + 1000.0);
    xb = xb / wb;
    return xa < xb ? 1 : 0;
}

// N64 0x800025D8: each draw record's sort key (+40). Its node's kind bit 0x80 or node +25 set: key = bias (+36) *
// 1024. Otherwise node +156 = world (node +92) x view-projection (0x80057198), the centre through it to
// +24/+28/+32, and key = (f32)((projected z + bias) * 1024.0) + sqrt(x^2 + y^2).
// No Mercy: scene_depth_update (0x800022D8). No difference found.
void scene_depth_update() {
    // 0x80056582: s16 draw-record count (No Mercy A_DRAW_COUNT); 0x80055C20: the record pointers (A_DRAW_RECS)
    for (u32 i = 0; i < (u32)(s32)mem_s16(0x80056582); i++) {
        u32 rec = mem_u32(0x80055C20 + 4 * i);
        u32 node = mem_u32(rec + 4);
        if ((mem_u32(node + 24) & 0x80FF0000u) == 0) {  // byte +24 bit 0x80, byte +25
            // mtx_mul takes host matrices: the world and view-projection matrices are copied out of RDRAM and
            // the product written back to node +156 (the original multiplies in place in RDRAM; no aliasing)
            f32 world[16], viewproj[16], product[16];
            for (u32 k = 0; k < 16; k++) {
                world[k] = mem_f32(node + 92 + 4 * k);
                viewproj[k] = mem_f32(0x80057198 + 4 * k);
            }
            mtx_mul(world, viewproj, product);
            for (u32 k = 0; k < 16; k++)
                mem_wf32(node + 156 + 4 * k, product[k]);
            f32 px, py, pz;
            mtx_mul_point(node + 156, mem_f32(rec + 12), mem_f32(rec + 16), mem_f32(rec + 20), &px, &py, &pz);
            mem_wf32(rec + 24, px);
            mem_wf32(rec + 28, py);
            mem_wf32(rec + 32, pz);
            f32 x2 = mem_f32(rec + 24);
            x2 = x2 * x2;
            f32 y2 = mem_f32(rec + 28);
            f32 k = mem_f32(rec + 36) + mem_f32(rec + 32);
            y2 = y2 * y2;
            k = (f32)((f64)k * 1024.0);  // 0x8004A800
            f32 s = x2 + y2;
            mem_wf32(rec + 40, k);
            f32 r = sqrtf_n64(s);
            mem_wf32(rec + 40, mem_f32(rec + 40) + r);
        } else {
            mem_wf32(rec + 40, (f32)((f64)mem_f32(rec + 36) * 1024.0));
        }
    }
}

// N64 0x80002700: sorts the draw records (0x80055C20) by key (+40), largest first (far to near). a0's low 16 bits
// nonzero: a full insertion sort; zero: one bubble pass (adjacent swaps). A key compare that fails (equal or NaN)
// leaves the pair. The count is read once.
// No Mercy: scene_nodes_sort (0x80002400). No difference found.
void scene_nodes_sort(s32 a0) {
    const u32 RECS = 0x80055C20;  // draw-record pointers (No Mercy A_DRAW_RECS)
    if ((a0 & 0xFFFF) != 0) {
        u32 n = (u32)(s32)mem_s16(0x80056582);  // draw-record count (No Mercy A_DRAW_COUNT)
        for (u32 i = 1; i < n; i++) {
            u32 cur = mem_u32(RECS + 4 * i);
            u32 j = i;
            while (j != 0) {
                u32 prev = mem_u32(RECS + 4 * (j - 1));
                if (!(mem_f32(prev + 40) < mem_f32(cur + 40)))
                    break;
                mem_w32(RECS + 4 * j, prev);
                j--;
            }
            mem_w32(RECS + 4 * j, cur);
        }
    } else {
        u32 n = (u32)(s32)mem_s16(0x80056582);  // draw-record count
        for (u32 i = 1; i < n; i++) {
            u32 prev = mem_u32(RECS + 4 * (i - 1));
            u32 cur = mem_u32(RECS + 4 * i);
            if (mem_f32(prev + 40) < mem_f32(cur + 40)) {
                mem_w32(RECS + 4 * i, prev);
                mem_w32(RECS + 4 * (i - 1), cur);
            }
        }
    }
}

// N64 0x80001A4C: every tint of both display buffers to neutral (128, 128, 128, 255) in its split form: env bytes
// (0x80057178) 255, prim bytes (0x80057158) 0, 0, 0, 254. Tints 0-3 outer (4 bytes each), buffers 0-1 inner (16
// bytes each). gfx init (wm_main_boot) calls it.
// No Mercy: tints_reset (0x80001A04).
void tints_reset() {
    for (u32 tint = 0; tint < 4; tint++) {
        u32 t3 = tint << 2;
        for (u32 buf_off = 0; buf_off < 32; buf_off += 16) {
            u32 i = buf_off + t3;
            mem_w8(0x80057178 + i, 255);      // env r (No Mercy's A_TINT_ENV)
            mem_w8(0x80057158 + i, 0);        // prim r (No Mercy's A_TINT_PRIM)
            mem_w8(0x80057179 + i, 255);      // env g
            mem_w8(0x80057159 + i, 0);        // prim g
            mem_w8(0x8005717A + i, 255);      // env b
            mem_w8(0x8005715A + i, 0);        // prim b
            mem_w8(0x8005717B + i, 255);      // env a
            mem_w8(0x8005715B + i, 254);      // prim a: (255 << 1) & 0xFF
        }
    }
}

// N64 0x80001B40: sets tint `idx` (0-3, ignored otherwise) of the current display buffer (s16 0x8003BAD0) to rgba,
// each channel c split into env / prim bytes: c with bit 7 set gives env 255, prim (c << 1); else env 0, prim
// ~(c << 1). The four channels are written in order r, g, b, a, the buffer index re-read for each.
// No Mercy: tint_set_current (0x80001A78).
void tint_set_current(u8 idx, const u8 *rgba) {
    u32 i = idx & 0xFF;
    if (!(i < 4))
        return;
    for (u32 c = 0; c < 4; c++) {
        s32 buf = mem_s16(0x8003BAD0);  // current display buffer (No Mercy's A_GFX_BUF)
        u32 off = ((u32)buf << 4) + (i << 2);
        u32 prim = 0x80057158 + c + off;  // tint prim bytes (No Mercy's A_TINT_PRIM)
        u32 env = 0x80057178 + c + off;   // tint env bytes (No Mercy's A_TINT_ENV)
        u32 v = rgba[c];
        u32 twice = v << 1;
        if (v & 0x80) {
            mem_w8(env, 255);
            mem_w8(prim, (u8)twice);
        } else {
            mem_w8(env, 0);
            mem_w8(prim, (u8)~twice);
        }
    }
}

}  // namespace wm2000
