// vp_main_scene.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_scene.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x80001A1C: for each draw record of `node`'s chain (node +20, then record +8): the record's centre
// (+12/+16/+20) = the mean of its node's vertices (record +4 = node, node +12 = vertices, count the s8 at node
// +27, s16 x / y / z at +0 / +2 / +4 of each 16-byte vertex). No vertices pointer: that record is left as is;
// count 0: (0, 0, 0). The count is sign-extended but compared and converted unsigned (a negative byte would
// loop ~4G times). node_attach_display (0x800018D4) calls it.
// No Mercy: node_recs_centre (0x800018A4) with draw_rec_centre (0x800017D0) inlined into its loop. The
// argument is the node, not one record.
void node_recs_centre(u32 node) {
    for (u32 rec = mem_u32(node + 20); rec != 0; rec = mem_u32(rec + 8)) {
        u32 rec_node = mem_u32(rec + 4);
        u32 v = mem_u32(rec_node + 12);
        if (v == 0)
            continue;
        f32 x = 0.0f, y = 0.0f, z = 0.0f;
        s32 n = mem_s8(rec_node + 27);
        if (n != 0) {
            for (u32 i = 0; i < (u32)n; i++) {
                x = x + (f32)mem_s16(v + 16 * i);
                y = y + (f32)mem_s16(v + 16 * i + 2);
                z = z + (f32)mem_s16(v + 16 * i + 4);
            }
            f64 d = (f64)n;
            if (n < 0)
                d = d + 4294967296.0;  // 0x8004A620: cvt.d.w of an unsigned count
            f32 inv = (f32)(1.0 / d);  // 0x8004A628
            x = x * inv;
            y = y * inv;
            z = z * inv;
        }
        mem_wf32(rec + 12, x);
        mem_wf32(rec + 16, y);
        mem_wf32(rec + 20, z);
    }
}

// N64 0x80001DA4: sets the light (scale = (f32)a2 low byte at 0x80056F20, ambient = (f32)a3 low byte at
// 0x80056F24, position = dir[0..2] at 0x80056F28) and relights the node tree `nodes` (node_tree_light).
// match_draw calls it for one wrestler's nodes a frame with the match light vector (A_MATCH_LIGHT_POS).
// No Mercy: light_set (0x80001AA4). No difference found.
void light_set(u32 nodes, u32 dir, s32 a2, s32 a3) {
    f32 x = mem_f32(dir);
    f32 y = mem_f32(dir + 4);
    f32 z = mem_f32(dir + 8);
    mem_wf32(0x80056F20, (f32)(a2 & 0xFF));  // light scale (No Mercy A_LIGHT_SCALE)
    mem_wf32(0x80056F24, (f32)(a3 & 0xFF));  // light ambient (No Mercy A_LIGHT_AMB)
    mem_wf32(0x80056F28, x);                 // light position x, y, z (No Mercy A_LIGHT_POS)
    mem_wf32(0x80056F2C, y);
    mem_wf32(0x80056F30, z);
    node_tree_light(nodes);
}

// N64 0x80001E10: per-vertex lighting of a node tree into each vertex's alpha byte (+15). For each sibling with a
// draw record and node +26 set: L = normalize(light position - the first record's centre through the node's world
// matrix, node +92). Then for each record of the chain, O = its node's world origin, and per vertex N =
// normalize(the s8 normal (+12/+13/+14) through the world matrix - O); alpha = ambient, plus scale * (L . N) when
// that is positive, clamped to 255. Then the node's children (node +4, recursively), whether lit or not.
// No Mercy: node_tree_light (0x80001B10). No difference found.
// mtx_mul_point takes a host matrix: the world matrix (node +92, in RDRAM) is copied to a host temporary
// before each call.
void node_tree_light(u32 node) {
    for (; node != 0; node = mem_u32(node + 8)) {
        u32 rec = mem_u32(node + 20);
        if (rec != 0 && mem_u8(node + 26) != 0) {
            f32 world[16];
            for (u32 k = 0; k < 16; k++)
                world[k] = mem_f32(node + 92 + 4 * k);
            f32 lx, ly, lz;
            mtx_mul_point(world, mem_f32(rec + 12), mem_f32(rec + 16), mem_f32(rec + 20), &lx, &ly, &lz);
            lx = mem_f32(0x80056F28) - lx;  // light position (set by light_set)
            ly = mem_f32(0x80056F2C) - ly;
            lz = mem_f32(0x80056F30) - lz;
            func_80034520(&lx, &ly, &lz);  // normalize
            for (; rec != 0; rec = mem_u32(rec + 8)) {
                u32 rec_node = mem_u32(rec + 4);
                for (u32 k = 0; k < 16; k++)
                    world[k] = mem_f32(rec_node + 92 + 4 * k);
                f32 ox, oy, oz;
                mtx_mul_point(world, 0.0f, 0.0f, 0.0f, &ox, &oy, &oz);
                u32 vtx = mem_u32(rec + 48);
                // the count (lh +44) is re-read each pass and compared unsigned
                for (u32 i = 0; i < (u32)(s32)mem_s16(rec + 44); i++) {
                    u32 v = vtx + 16 * i;
                    rec_node = mem_u32(rec + 4);  // re-read each vertex (lw a0, 4(s1))
                    for (u32 k = 0; k < 16; k++)
                        world[k] = mem_f32(rec_node + 92 + 4 * k);
                    f32 nx, ny, nz;
                    mtx_mul_point(world, (f32)mem_s8(v + 12), (f32)mem_s8(v + 13), (f32)mem_s8(v + 14), &nx, &ny,
                                  &nz);
                    nx = nx - ox;
                    ny = ny - oy;
                    nz = nz - oz;
                    func_80034520(&nx, &ny, &nz);  // normalize
                    f32 d = lx * nx;
                    f32 t = ly * ny;
                    f32 u = lz * nz;
                    d = d + t;
                    d = d + u;
                    f32 c = mem_f32(0x80056F24);  // light ambient
                    if (0.0f < d) {
                        c = c + mem_f32(0x80056F20) * d;  // light scale
                        if (255.0 < (f64)c)  // 0x8004A630 (double)
                            c = 255.0f;
                    }
                    // the compiler's f32 -> u32 conversion (against 2^31), stored as a byte
                    u32 alpha;
                    if (2147483648.0f <= c)
                        alpha = (u32)(s32)(c - 2147483648.0f) | 0x80000000u;
                    else
                        alpha = (u32)(s32)c;
                    mem_w8(v + 15, (u8)alpha);
                }
            }
        }
        u32 child = mem_u32(node + 4);
        if (child != 0)
            node_tree_light(child);
    }
}

// N64 0x8000244C: 1 when point a projects left of point b through the view-projection 0x80056F78: x / (w + 1000)
// for each, with x = a . column 0 + m12 and w = a . column 2 + m14 (sums in row order; the + 1000 in double,
// 0x8004A638). barrier_update calls it. a, b: f32[3] in N64 RAM.
// No Mercy: view_x_less (0x8000214C). No difference found.
s32 view_x_less(u32 a, u32 b) {
    const u32 M = 0x80056F78;  // view-projection matrix (No Mercy A_VIEWPROJ)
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

// N64 0x800025D8: each draw record's sort key (+40), over the draw list 0x80055A00 (count: s16 0x80056362). Its
// node's kind bit 0x80 (byte +24) or node +25 set: key = bias (+36) * 1024. Otherwise node +156 = world (node +92)
// x view-projection (0x80056F78), the centre (+12/+16/+20) through it to +24/+28/+32, and key = (f32)((projected z
// + bias) * 1024.0) + sqrt(x^2 + y^2) (screen distance from the axis breaks ties). The name is the old guess:
// nothing here is about shadows.
// No Mercy: scene_depth_update (0x800022D8). No difference found.
// mtx_mul and mtx_mul_point take host matrices: the original multiplies straight into node +156 in RDRAM, so the
// operands are copied to host temporaries, the product written back to node +156, and read again from there.
void scene_depth_update() {
    for (u32 i = 0; i < (u32)(s32)mem_s16(0x80056362); i++) {  // draw record count (No Mercy A_DRAW_COUNT)
        u32 rec = mem_u32(0x80055A00 + 4 * i);                  // draw record list (No Mercy A_DRAW_RECS)
        u32 node = mem_u32(rec + 4);
        if ((mem_u32(node + 24) & 0x80FF0000u) == 0) {  // byte +24 bit 0x80, byte +25
            f32 world[16], viewproj[16], product[16];
            for (u32 k = 0; k < 16; k++) {
                world[k] = mem_f32(node + 92 + 4 * k);
                viewproj[k] = mem_f32(0x80056F78 + 4 * k);  // view-projection matrix
            }
            mtx_mul(world, viewproj, product);
            for (u32 k = 0; k < 16; k++)
                mem_wf32(node + 156 + 4 * k, product[k]);
            f32 px, py, pz;
            mtx_mul_point(product, mem_f32(rec + 12), mem_f32(rec + 16), mem_f32(rec + 20), &px, &py, &pz);
            mem_wf32(rec + 24, px);
            mem_wf32(rec + 28, py);
            mem_wf32(rec + 32, pz);
            f32 x2 = mem_f32(rec + 24);
            x2 = x2 * x2;
            f32 y2 = mem_f32(rec + 28);
            f32 k = mem_f32(rec + 36) + mem_f32(rec + 32);
            y2 = y2 * y2;
            k = (f32)((f64)k * 1024.0);  // 0x8004A640
            f32 s = x2 + y2;
            mem_wf32(rec + 40, k);
            f32 r = sqrtf_n64(s);
            mem_wf32(rec + 40, mem_f32(rec + 40) + r);
        } else {
            mem_wf32(rec + 40, (f32)((f64)mem_f32(rec + 36) * 1024.0));
        }
    }
}

// N64 0x80002700: sorts the draw records (0x80055A00, count s16 0x80056362) by key (+40), largest first (far to
// near). a0's low 16 bits nonzero: a full insertion sort; zero: one bubble pass (adjacent swaps), so the order
// settles over frames. A key compare that fails (equal or NaN) leaves the pair. The count is read once. Not a
// selection, despite the name.
// No Mercy: scene_nodes_sort (0x80002400). No difference found.
void scene_nodes_sort(s32 a0) {
    const u32 RECS = 0x80055A00;  // draw record list (No Mercy A_DRAW_RECS)
    if ((a0 & 0xFFFF) != 0) {
        u32 n = (u32)(s32)mem_s16(0x80056362);  // draw record count (No Mercy A_DRAW_COUNT)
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
        u32 n = (u32)(s32)mem_s16(0x80056362);  // draw record count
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

// N64 0x80001B0C: resets the light colour tables: two rows (16 bytes each) of four lights x four bytes. Table
// 0x80056F38 gets (0, 0, 0, 254) per light and table 0x80056F58 (255, 255, 255, 255): the byte pair
// tint_set_current writes for colour (128, 128, 128, 255).
void tints_reset() {
    for (u32 light = 0; light < 4; light++) {
        u32 lofs = light << 2;
        for (u32 row = 0; row < 32; row += 16) {
            u32 o = row + lofs;
            mem_w8(0x80056F58 + o + 0, 255);  // u8: light colour high table (0x80056F58)
            mem_w8(0x80056F38 + o + 0, 0);    // u8: light colour low table (0x80056F38)
            mem_w8(0x80056F58 + o + 1, 255);
            mem_w8(0x80056F38 + o + 1, 0);
            mem_w8(0x80056F58 + o + 2, 255);
            mem_w8(0x80056F38 + o + 2, 0);
            mem_w8(0x80056F58 + o + 3, 255);
            mem_w8(0x80056F38 + o + 3, 254);
        }
    }
}

// N64 0x80001C00: sets light `idx` (< 4, else nothing) of the current row (s16 0x8003C8B0) to `rgba`: per byte v,
// table 0x80056F58 gets 255 and 0x80056F38 gets (u8)(v << 1) when v has bit 7, else 0 and (u8)~(v << 1).
// - the four channels in order r, g, b, a; each re-reads the row halfword; the 0x80056F58 byte is stored first
void tint_set_current(u8 idx, const u8 *rgba) {
    if (!(idx < 4))
        return;
    for (u32 c = 0; c < 4; c++) {
        s32 row = mem_s16(0x8003C8B0);  // s16: current light table row (0 / 1)
        u32 o = ((u32)row << 4) +((u32)idx << 2) + c;
        u32 v = rgba[c];
        u32 dbl = v << 1;
        if (v & 0x80) {
            mem_w8(0x80056F58 + o, 255);       // u8: light colour high table
            mem_w8(0x80056F38 + o, (u8)dbl);   // u8: light colour low table
        } else {
            mem_w8(0x80056F58 + o, 0);
            mem_w8(0x80056F38 + o, (u8)~dbl);
        }
    }
}

}  // namespace vpw2
