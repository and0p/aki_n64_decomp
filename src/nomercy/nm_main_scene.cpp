// The scene's draw records (main segment 0x800017D0-0x80002FA4): record centres, per-vertex lighting into the vertex
// alpha, the tint tables (prim / env colours), the depth key and sort, the grouping of records into RSP tasks, the
// display list of each task and its submission to the scheduler. Static port from the asm and IDA drafts, not yet run
// against a recording.
//
// A scene node (node_init 0x800015B4, 220 bytes): +4 first child, +8 next sibling, +12 its vertices (16 bytes each:
// s16 x, y, z at +0; s8 normal at +12-14; alpha at +15), +16 its display list, +20 its first draw record, +24 u8 kind
// (bit 0x80: hidden; such records get class 255 and are never grouped or emitted, though draw_groups_build still makes
// their Mtx; the crowd / arena code sets and clears it to hide and show nodes), +25 u8 (nonzero: no tint and no
// depth key), +26 u8 (lit when nonzero; low nibble the tint index), +27 u8 vertex count (centre), +28 local matrix, +92 world matrix, +156 world x
// the view-projection 0x80062BA8.
// A draw record (sub_8000176C; one chain per node, +8 next): +0 s32 kind (0 / 1 / ...; picks the microcode), +4 its
// node, +12 f32[3] centre (node space), +24 f32[3] centre through node +156, +36 f32 depth bias, +40 f32 sort key,
// +44 s16 vertex count, +46 s16 first vertex index (G_VTX v0), +48 vertices, +52 display list, +56 Mtx[2] (one per
// task buffer).
#include "nm_main_scene.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"

namespace nm {

namespace {

enum : u32 {
    A_GFX_BUF = 0x80043610,      // s16: the task buffer being built (0 / 1, flipped by gfx_task_submit)
    A_GFX_BUF_LO = 0x80043611,   // its low byte (tint_set_current passes it as the buffer)
    A_KIND_CLASS = 0x80043618,   // u8[8]: a kind-1 record's class by its node's kind (0,4,4,4,4,5,4,0)
    A_TASK_BUFS = 0x8005D8E0,    // u32[2]: the two 12120-byte task buffers (display list, then the OSScTask at +12000)
    A_DRAM_STACK = 0x8005D8F0,   // the RSP's DRAM stack (1024 bytes)
    A_YIELD_BUF = 0x8005DCF0,    // the RSP's yield buffer (3072 bytes)
    A_DRAW_RECS = 0x80060BA0,    // u32[]: the draw records in the scene (draw_list_add_unique 0x8000161C)
    A_DRAW_COUNT = 0x800619B2,   // s16: how many
    A_GROUP_COUNT = 0x800619B4,  // s16: groups collected (A_GROUPS)
    A_REC_CLASS = 0x800619B8,    // u8[]: each record's class while grouping (255: taken)
    A_GROUPS = 0x80061D40,       // u32[]: the first record of each group, in draw order
    A_LIGHT_SCALE = 0x80062B50,  // f32: diffuse scale (light_set's a2)
    A_LIGHT_AMB = 0x80062B54,    // f32: ambient (light_set's a3)
    A_LIGHT_POS = 0x80062B58,    // f32[3]: the light's position
    A_TINT_PRIM = 0x80062B68,    // u8[2][4][4]: prim colour per task buffer and tint index
    A_TINT_ENV = 0x80062B88,     // u8[2][4][4]: env colour, same layout
    A_VIEWPROJ = 0x80062BA8,     // f32[16]: the view-projection matrix (row vectors, translation in row 3)
    A_SEG1_BASE = 0x800BD94C,    // u32: the address segment 1 maps to (its +0x10 is the per-frame set-up list)
    A_UCODE_BOOT = 0x80040380,   // rspboot, 0xD0 bytes (to 0x80040450)
    A_UCODE_BOOT_END = 0x80040450,
    A_UCODE_0 = 0x800410B0,      // microcode text for kind-0 groups
    A_UCODE_0_DATA = 0x80054FD0,
    A_UCODE_1 = 0x80042450,      // microcode text for the other kinds
    A_UCODE_1_DATA = 0x800553F0,
};

// The compiler's f32 -> u32 conversion (c.le.s against 2^31; above it trunc.w.s of x - 2^31, ORed with 0x80000000).
u32 f32_to_u32(f32 x) {
    if (2147483648.0f <= x)
        return (u32)(s32)(x - 2147483648.0f) | 0x80000000u;
    return (u32)(s32)x;
}

// Appends one 8-byte display-list command at the cursor *dl.
void dl_put(u32 *dl, u32 w0, u32 w1) {
    u32 p = *dl;
    *dl = p + 8;
    mem_w32(p, w0);
    mem_w32(p + 4, w1);
}

}  // namespace

// N64 0x800017D0: a draw record's centre (+12/+16/+20) = the mean of its node's vertices (node +12, count the s8 at
// node +27, s16 x / y / z at +0 / +2 / +4 of each 16-byte vertex). No vertices pointer: nothing written; count 0:
// (0, 0, 0). The count is sign-extended but compared and converted unsigned (a negative byte would loop ~4G times).
void draw_rec_centre(u32 rec) {
    u32 node = mem_u32(rec + 4);
    u32 v = mem_u32(node + 12);
    if (v == 0)
        return;
    f32 x = 0.0f, y = 0.0f, z = 0.0f;
    s32 n = mem_s8(node + 27);
    if (n != 0) {
        for (u32 i = 0; i < (u32)n; i++) {
            x = x + (f32)mem_s16(v + 16 * i);
            y = y + (f32)mem_s16(v + 16 * i + 2);
            z = z + (f32)mem_s16(v + 16 * i + 4);
        }
        f64 d = (f64)n;
        if (n < 0)
            d = d + 4294967296.0;  // 0x80055800: cvt.d.w of an unsigned count
        f32 inv = (f32)(1.0 / d);  // 0x80055808
        x = x * inv;
        y = y * inv;
        z = z * inv;
    }
    mem_wf32(rec + 12, x);
    mem_wf32(rec + 16, y);
    mem_wf32(rec + 20, z);
}

// N64 0x800018A4: draw_rec_centre for each record of `node`'s chain (node +20, then +8). node_attach_display
// (0x80001684) calls it.
void node_recs_centre(u32 node) {
    for (u32 r = mem_u32(node + 20); r != 0; r = mem_u32(r + 8))
        draw_rec_centre(r);
}

// N64 0x800018E0: one tint channel `v` (low byte) as a prim / env pair for a lerp: v >= 0x80 -> env 255, prim
// (2v) & 0xFF; else env 0, prim ~(2v) & 0xFF (255 - 2v). Env is written first.
void tint_byte_split(u32 prim, u32 env, u32 v) {
    u32 d = (v & 0xFF) << 1;
    if (v & 0x80) {
        mem_w8(env, 255);
        mem_w8(prim, (u8)d);
    } else {
        mem_w8(env, 0);
        mem_w8(prim, (u8)~d);
    }
}

// N64 0x80001918: sets tint `idx` (0-3) from the four bytes rgba[0..3] (tint_byte_split per channel into
// 0x80062B68 / 0x80062B88). `buf` (0-1) is only range-checked: the colours go to the current task buffer
// (0x80043610, re-read per channel), whatever `buf` says. Out of range: nothing.
void tint_set(u32 buf, u32 idx, const u8 *rgba) {
    idx &= 0xFF;
    if (!(idx < 4 && (buf & 0xFF) < 2))
        return;
    for (u32 c = 0; c < 4; c++) {
        u32 off = ((u32)(s32)mem_s16(A_GFX_BUF) << 4) + idx * 4 + c;
        tint_byte_split(A_TINT_PRIM + off, A_TINT_ENV + off, rgba[c]);
    }
}

// N64 0x80001A04: every tint to (128, 128, 128, 255) (prim 0 / env 255 per channel: neutral), idx 0-3 outer, buf
// 0-1 inner. Since tint_set ignores `buf`, only the current buffer is written (twice). gfx_thread_init calls it.
void tints_reset() {
    u8 rgba[4] = {128, 128, 128, 255};
    for (u32 idx = 0; idx < 4; idx++) {
        for (u32 buf = 0; buf < 2; buf++)
            tint_set(buf, idx, rgba);
    }
}

// N64 0x80001A78: tint_set(the current buffer's low byte 0x80043611, idx, rgba). lights_init (0x8000E70C) calls it
// for tints 0-3 with (128, 128, 128, 255).
void tint_set_current(u32 idx, const u8 *rgba) {
    tint_set(mem_u8(A_GFX_BUF_LO), idx & 0xFF, rgba);
}

// N64 0x80001AA4: sets the light (scale = (f32)a2 low byte at 0x80062B50, ambient = (f32)a3 low byte at 0x80062B54,
// position = dir[0..2] at 0x80062B58) and relights the node tree `nodes` (node_tree_light). match_draw calls it for one
// wrestler's nodes a frame, with 0x8015900C and the bytes 0x80144CA6 / 0x80144CA7.
void light_set(u32 nodes, u32 dir, s32 a2, s32 a3) {
    f32 x = mem_f32(dir);
    f32 y = mem_f32(dir + 4);
    f32 z = mem_f32(dir + 8);
    mem_wf32(A_LIGHT_SCALE, (f32)(a2 & 0xFF));
    mem_wf32(A_LIGHT_AMB, (f32)(a3 & 0xFF));
    mem_wf32(A_LIGHT_POS, x);
    mem_wf32(A_LIGHT_POS + 4, y);
    mem_wf32(A_LIGHT_POS + 8, z);
    node_tree_light(nodes);
}

// N64 0x80001B10: per-vertex lighting of a node tree into each vertex's alpha byte (+15). For each sibling with a
// draw record and node +26 set: L = normalize(light position - the first record's centre through the node's world
// matrix). Then for each record of the chain, O = its node's world origin, and per vertex N = normalize(the s8
// normal through the world matrix - O); alpha = ambient, plus scale * (L . N) when that is positive, clamped to
// 255. Then the node's children (recursively), whether lit or not.
void node_tree_light(u32 node) {
    for (; node != 0; node = mem_u32(node + 8)) {
        u32 rec = mem_u32(node + 20);
        if (rec != 0 && mem_u8(node + 26) != 0) {
            f32 lx, ly, lz;
            mtx_mul_point(node + 92, mem_f32(rec + 12), mem_f32(rec + 16), mem_f32(rec + 20), &lx, &ly, &lz);
            lx = mem_f32(A_LIGHT_POS) - lx;
            ly = mem_f32(A_LIGHT_POS + 4) - ly;
            lz = mem_f32(A_LIGHT_POS + 8) - lz;
            func_80038A60(&lx, &ly, &lz);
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
                    func_80038A60(&nx, &ny, &nz);
                    f32 d = lx * nx;
                    f32 t = ly * ny;
                    f32 u = lz * nz;
                    d = d + t;
                    d = d + u;
                    f32 c = mem_f32(A_LIGHT_AMB);
                    if (0.0f < d) {
                        c = c + mem_f32(A_LIGHT_SCALE) * d;
                        if (255.0 < (f64)c)  // 0x80055810 (double)
                            c = 255.0f;
                    }
                    mem_w8(v + 15, (u8)f32_to_u32(c));
                }
            }
        }
        u32 child = mem_u32(node + 4);
        if (child != 0)
            node_tree_light(child);
    }
}

// N64 0x8000214C: 1 when point a projects left of point b through the view-projection 0x80062BA8: x / (w + 1000)
// for each, with x = a . column 0 + m12 and w = a . column 2 + m14 (sums in row order; the + 1000 in double,
// 0x80055818). barrier_update (0x800231A4) calls it. a, b: f32[3] in N64 RAM.
s32 view_x_less(u32 a, u32 b) {
    const u32 M = A_VIEWPROJ;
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

// N64 0x800022D8: each draw record's sort key (+40). Its node's kind bit 0x80 or node +25 set: key = bias (+36) *
// 1024. Otherwise node +156 = world x view-projection (0x80062BA8), the centre through it to +24/+28/+32, and key =
// (f32)((projected z + bias) * 1024.0) + sqrt(x^2 + y^2) (screen distance from the axis breaks ties). The name is
// the old guess: nothing here is about shadows (rename: scene_depth_update).
void shadows_update() {
    for (u32 i = 0; i < (u32)(s32)mem_s16(A_DRAW_COUNT); i++) {
        u32 rec = mem_u32(A_DRAW_RECS + 4 * i);
        u32 node = mem_u32(rec + 4);
        if ((mem_u32(node + 24) & 0x80FF0000u) == 0) {  // byte +24 bit 0x80, byte +25
            mtx_mul(node + 92, A_VIEWPROJ, node + 156);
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
            k = (f32)((f64)k * 1024.0);  // 0x80055820
            f32 s = x2 + y2;
            mem_wf32(rec + 40, k);
            f32 r = sqrtf_n64(s);
            mem_wf32(rec + 40, mem_f32(rec + 40) + r);
        } else {
            mem_wf32(rec + 40, (f32)((f64)mem_f32(rec + 36) * 1024.0));
        }
    }
}

// N64 0x80002400: sorts the draw records (0x80060BA0) by key (+40), largest first (far to near). a0's low 16 bits
// nonzero: a full insertion sort; zero: one bubble pass (adjacent swaps), so the order settles over frames. A key
// compare that fails (equal or NaN) leaves the pair. match_draw calls it with 1. Not a selection (rename:
// scene_nodes_sort).
void scene_nodes_select(s32 a0) {
    if ((a0 & 0xFFFF) != 0) {
        u32 n = (u32)(s32)mem_s16(A_DRAW_COUNT);
        for (u32 i = 1; i < n; i++) {
            u32 cur = mem_u32(A_DRAW_RECS + 4 * i);
            u32 j = i;
            while (j != 0) {
                u32 prev = mem_u32(A_DRAW_RECS + 4 * (j - 1));
                if (!(mem_f32(prev + 40) < mem_f32(cur + 40)))
                    break;
                mem_w32(A_DRAW_RECS + 4 * j, prev);
                j--;
            }
            mem_w32(A_DRAW_RECS + 4 * j, cur);
        }
    } else {
        u32 n = (u32)(s32)mem_s16(A_DRAW_COUNT);
        for (u32 i = 1; i < n; i++) {
            u32 prev = mem_u32(A_DRAW_RECS + 4 * (i - 1));
            u32 cur = mem_u32(A_DRAW_RECS + 4 * i);
            if (mem_f32(prev + 40) < mem_f32(cur + 40)) {
                mem_w32(A_DRAW_RECS + 4 * i, prev);
                mem_w32(A_DRAW_RECS + 4 * (i - 1), cur);
            }
        }
    }
}

// N64 0x800024F8: 1 when a record's projected centre (+24, +28, depth +32) is in front (depth + 150 > 0) and inside
// |x / (depth + 150)| <= 1.5 and |y / (depth + 150)| <= 1.5 (absf_b, compared in double against 0x80055828), else 0.
s32 draw_rec_in_view(u32 rec) {
    f32 w = mem_f32(rec + 32) + 150.0f;
    if (w <= 0.0f)
        return 0;
    if (1.5 < (f64)absf_b(mem_f32(rec + 24) / w))
        return 0;
    if (1.5 < (f64)absf_b(mem_f32(rec + 28) / w))
        return 0;
    return 1;
}

// N64 0x800025B0: collects the records of class `cls` (A_REC_CLASS) and kind `kind` (record +0, s8) as groups, in
// sort order: each is marked taken (255), stored at A_GROUPS[group count], and its chain's matrices (node +156) are
// converted into the record's Mtx for task buffer `buf` (+56 + 64 * buf, func_80038880). Kind 1 is culled first
// (draw_rec_in_view; out of view: stored but not counted, so overwritten). Other kinds also refresh each record's
// display list (+52) from its node (+16) when that is set. Then the group count goes up.
void draw_group_collect(s32 buf, u32 cls, s32 kind) {
    s32 k = (s8)kind;
    u32 off = ((u32)(s32)(s16)buf << 6) + 56;
    for (u32 i = 0; i < (u32)(s32)mem_s16(A_DRAW_COUNT); i++) {
        if (mem_u8(A_REC_CLASS + i) != (cls & 0xFF))
            continue;
        u32 rec = mem_u32(A_DRAW_RECS + 4 * i);
        s32 rk = mem_s32(rec);
        if (rk != k)
            continue;
        mem_w8(A_REC_CLASS + i, 255);
        mem_w32(A_GROUPS + ((u32)(s32)mem_s16(A_GROUP_COUNT) << 2), rec);
        if (rk == 1) {
            if ((draw_rec_in_view(rec) & 0xFFFF) == 0)
                continue;
            for (u32 r = rec; r != 0; r = mem_u32(r + 8))
                func_80038880(mem_u32(r + 4) + 156, r + off);
        } else {
            for (u32 r = rec; r != 0; r = mem_u32(r + 8)) {
                u32 dl = mem_u32(mem_u32(r + 4) + 16);
                if (dl != 0)
                    mem_w32(r + 52, dl);
                func_80038880(mem_u32(r + 4) + 156, r + off);
            }
        }
        mem_w16(A_GROUP_COUNT, (u16)(mem_u16(A_GROUP_COUNT) + 1));
    }
}

// N64 0x80002730: builds the draw groups for task buffer `buf` (graphics thread sub_80003138). Clears the group count;
// each record's class = its node's kind byte (+24); bit 0x80 set: class 255 (taken, never grouped) and its Mtx made
// now; a kind-1 record: class = 0x80043618[node kind]. Then the groups in draw order, (class, kind): (0,0) (0,1)
// (6,0) (3,0) (4,1) (4,0) (5,1) (5,0).
void draw_groups_build(s32 buf) {
    mem_w16(A_GROUP_COUNT, 0);
    u32 off = ((u32)(s32)(s16)buf << 6) + 56;
    for (u32 i = 0; i < (u32)(s32)mem_s16(A_DRAW_COUNT); i++) {
        u32 rec = mem_u32(A_DRAW_RECS + 4 * i);
        u8 b = mem_u8(mem_u32(rec + 4) + 24);
        mem_w8(A_REC_CLASS + i, b);
        if (b & 0x80) {
            mem_w8(A_REC_CLASS + i, 255);
            func_80038880(mem_u32(rec + 4) + 156, rec + off);
        } else if (mem_s32(rec) == 1) {
            mem_w8(A_REC_CLASS + i, mem_u8(A_KIND_CLASS + b));
        }
    }
    s32 sb = (s16)buf;
    draw_group_collect(sb, 0, 0);
    draw_group_collect(sb, 0, 1);
    draw_group_collect(sb, 6, 0);
    draw_group_collect(sb, 3, 0);
    draw_group_collect(sb, 4, 1);
    draw_group_collect(sb, 4, 0);
    draw_group_collect(sb, 5, 1);
    draw_group_collect(sb, 5, 0);
}

// N64 0x800028B4: emits groups `start`.. at the cursor *dl while they have the first group's kind (one microcode per
// task) and returns the first group not emitted. Per group, two passes over the record chain: (1) per record
// gSPForceMatrix (G_MOVEMEM 0xDC38000E of the record's Mtx for `buf`, G_MOVEWORD 0xDB0C0000 FORCEMTX 0x10000) and,
// when it has vertices, G_VTX loads of up to 32 (0x01...; 512 bytes each) from index +46 for +44 vertices; (2) per
// record with a display list: unless node +25, G_SETPRIMCOLOR / G_SETENVCOLOR from the current buffer's tint
// (node +26 low nibble), then G_DL to it. The group's first record kind is read before the null test (as the asm).
s16 draw_group_emit(u32 *dl, s32 buf, s32 start) {
    s32 g = (s16)start;
    u32 slot = A_GROUPS + ((u32)g << 2);
    s32 kind = mem_s32(mem_u32(slot));
    if ((u32)g < (u32)(s32)mem_s16(A_GROUP_COUNT)) {
        u32 off = ((u32)(s32)(s16)buf << 6) + 56;
        for (;;) {
            u32 rec = mem_u32(slot);
            if (mem_s32(rec) != kind)
                break;
            if (rec != 0) {
                for (u32 r = rec; r != 0; r = mem_u32(r + 8)) {
                    dl_put(dl, 0xDC38000E, r + off - 0x80000000u);  // G_MOVEMEM G_MV_MATRIX, 64 bytes
                    dl_put(dl, 0xDB0C0000, 0x00010000);             // G_MOVEWORD G_MW_FORCEMTX
                    u32 vtx = mem_u32(r + 48);
                    if (vtx != 0) {
                        u32 phys = virt_to_phys(vtx);
                        s32 n = mem_s16(r + 44);
                        s32 v0 = mem_s16(r + 46);
                        while (!((u32)n < 33)) {
                            v0 = v0 + 32;
                            n = n - 32;
                            dl_put(dl, (((u32)v0 & 0x7F) << 1) | 0x01020000, phys);  // G_VTX 32 vertices
                            phys += 512;
                        }
                        dl_put(dl, (((u32)n & 0xFF) << 12) | ((((u32)v0 + (u32)n) & 0x7F) << 1) | 0x01000000,
                               phys);  // G_VTX the rest
                    }
                }
                rec = mem_u32(slot);
            }
            for (u32 r = rec; r != 0; r = mem_u32(r + 8)) {
                if (mem_u32(r + 52) == 0)
                    continue;
                u32 node = mem_u32(r + 4);
                if (mem_u8(node + 25) == 0) {
                    u32 t = (u32)(mem_u8(node + 26) & 0xF) << 2;
                    u32 i = t + ((u32)(s32)mem_s16(A_GFX_BUF) << 4);
                    dl_put(dl, 0xFA000000,  // G_SETPRIMCOLOR
                           (u32)mem_u8(A_TINT_PRIM + i) << 24 | (u32)mem_u8(A_TINT_PRIM + i + 1) << 16 |
                               (u32)mem_u8(A_TINT_PRIM + i + 2) << 8 | mem_u8(A_TINT_PRIM + i + 3));
                    i = t + ((u32)(s32)mem_s16(A_GFX_BUF) << 4);
                    dl_put(dl, 0xFB000000,  // G_SETENVCOLOR
                           (u32)mem_u8(A_TINT_ENV + i) << 24 | (u32)mem_u8(A_TINT_ENV + i + 1) << 16 |
                               (u32)mem_u8(A_TINT_ENV + i + 2) << 8 | mem_u8(A_TINT_ENV + i + 3));
                }
                dl_put(dl, 0xDE000000, mem_u32(r + 52) - 0x80000000u);  // G_DL
            }
            g = g + 1;
            slot += 4;
            if (!((u32)g < (u32)(s32)mem_s16(A_GROUP_COUNT)))
                break;
        }
    }
    return (s16)g;
}

// N64 0x80002BB4: starts a task's display list at the current task buffer (0x8005D8E0[0x80043610]) and returns the
// cursor after it. `frame`: +0 the colour image (K0 address), +4 u16 the perspective normaliser. Segment 0 = 0,
// segment 1 = virt_to_phys(*0x800BD94C), G_MW_PERSPNORM, G_DL to segment 1 +0x10. With `clear` (low 16 bits; the
// first task of a frame): the colour image (480 wide, 16-bit), fill cycle, fill colour 0x00010001 and 80 fill
// rectangles of 3 lines (x 0-479, y 0-239), pipe sync. Then texture on, all geometry modes cleared, shade + cull back
// + smooth shading, 1-cycle, texture LUT RGBA16.
u32 dl_frame_begin(u32 frame, s32 clear) {
    u32 p = mem_u32(A_TASK_BUFS + ((u32)(s32)mem_s16(A_GFX_BUF) << 2));
    mem_w32(p, 0xDB060000);  // G_MOVEWORD G_MW_SEGMENT 0
    mem_w32(p + 4, 0);
    mem_w32(p + 8, 0xDB060004);  // G_MOVEWORD G_MW_SEGMENT 1
    mem_w32(p + 12, virt_to_phys(mem_u32(A_SEG1_BASE)));
    mem_w32(p + 16, 0xDB0E0000);  // G_MOVEWORD G_MW_PERSPNORM
    mem_w32(p + 20, mem_u16(frame + 4));
    mem_w32(p + 24, 0xDE000000);  // G_DL
    mem_w32(p + 28, 0x01000010);  // segment 1 + 0x10
    p += 32;
    if ((clear & 0xFFFF) != 0) {
        mem_w32(p, 0xFF1001DF);  // G_SETCIMG RGBA 16-bit, width 480
        mem_w32(p + 4, mem_u32(frame) - 0x80000000u);
        mem_w32(p + 8, 0xE3000A01);  // G_SETOTHERMODE_H cycle type
        mem_w32(p + 12, 0x00300000);  // G_CYC_FILL
        mem_w32(p + 16, 0xE200001C);  // G_SETOTHERMODE_L render mode
        mem_w32(p + 20, 0);
        mem_w32(p + 24, 0xF7000000);  // G_SETFILLCOLOR
        mem_w32(p + 28, 0x00010001);
        p += 32;
        for (u32 i = 0; i < 80; i++) {
            mem_w32(p, ((((i + 1) * 3 - 1) & 0x3FF) << 2) | 0xF677C000);  // G_FILLRECT lrx 479, lry 3i + 2
            mem_w32(p + 4, ((i * 3) & 0x3FF) << 2);                       // ulx 0, uly 3i
            p += 8;
        }
        mem_w32(p, 0xE7000000);  // G_RDPPIPESYNC
        mem_w32(p + 4, 0);
        p += 8;
    }
    mem_w32(p, 0xD7000002);  // G_TEXTURE scale 0xFFFF, on
    mem_w32(p + 4, 0xFFFFFFFF);
    mem_w32(p + 8, 0xD9C0F9FA);  // G_GEOMETRYMODE: clear all
    mem_w32(p + 12, 0);
    mem_w32(p + 16, 0xD9FFFFFF);  // G_GEOMETRYMODE: set G_SHADE | G_CULL_BACK | G_SHADING_SMOOTH
    mem_w32(p + 20, 0x00200404);
    mem_w32(p + 24, 0xE3000A01);  // G_SETOTHERMODE_H cycle type: 1-cycle
    mem_w32(p + 28, 0);
    mem_w32(p + 32, 0xE3001001);  // G_SETOTHERMODE_H texture LUT
    mem_w32(p + 36, 0x8000);      // G_TT_RGBA16
    return p + 40;
}

// N64 0x80002DE4: ends the display list at `dl` (G_FULLSYNC, G_ENDDL) and submits the current task buffer: the
// OSScTask at +12000 (next 0; flags 99 = SWAPBUFFER | LAST_TASK | NEEDS_RSP | NEEDS_RDP when `last`, else 3; the
// frame's colour image `frame` +0) and its OSTask at +12016 (M_GFXTASK, OS_TASK_DP_WAIT, rspboot 0x80040380, the
// microcode by `ucode` (the group kind; 0: 0x800410B0 / data 0x80054FD0, else 0x80042450 / 0x800553F0), stack
// 0x8005D8F0, yield 0x8005DCF0, data = the buffer, size (dl + 16 - buffer) rounded down to 8 through an s16). Then
// func_80034440 and sched_gfx_task_send (to the scheduler), and flips the buffer (0x80043610 = (s16)(it + 1) % 2).
// The write-back is given the address of the table entry 0x8005D8E0[buf], not the buffer (as the asm).
void gfx_task_submit(u32 frame, u32 dl, s32 last, s32 ucode) {
    u32 end = dl + 16;
    u32 fb = mem_u32(frame);
    u32 buf = mem_u32(A_TASK_BUFS + ((u32)(s32)mem_s16(A_GFX_BUF) << 2));
    mem_w32(dl, 0xE9000000);  // G_FULLSYNC
    mem_w32(dl + 4, 0);
    mem_w32(dl + 8, 0xDF000000);  // G_ENDDL
    mem_w32(dl + 12, 0);
    u32 sc = buf + 12000;  // OSScTask
    u32 t = buf + 12016;   // its OSTask
    mem_w32(t + 0, 1);     // type M_GFXTASK
    mem_w32(t + 4, 2);     // flags OS_TASK_DP_WAIT
    mem_w32(t + 12, A_UCODE_BOOT_END - A_UCODE_BOOT);  // ucode_boot_size
    mem_w32(t + 56, A_YIELD_BUF);                       // yield_data_ptr
    mem_w32(t + 8, A_UCODE_BOOT);                       // ucode_boot
    mem_w32(t + 40, 0);                                 // output_buff
    mem_w32(t + 44, 0);                                 // output_buff_size
    mem_w32(t + 60, 3072);                              // yield_data_size
    if ((ucode & 0xFFFF) == 0) {
        mem_w32(t + 16, A_UCODE_0);       // ucode
        mem_w32(t + 24, A_UCODE_0_DATA);  // ucode_data
    } else {
        mem_w32(t + 16, A_UCODE_1);
        mem_w32(t + 24, A_UCODE_1_DATA);
    }
    u32 entry = A_TASK_BUFS + ((u32)(s32)mem_s16(A_GFX_BUF) << 2);
    mem_w32(t + 20, 4096);          // ucode_size
    mem_w32(t + 28, 2048);          // ucode_data_size
    mem_w32(t + 32, A_DRAM_STACK);  // dram_stack
    mem_w32(t + 36, 1024);          // dram_stack_size
    mem_w32(t + 48, mem_u32(entry));  // data_ptr
    s32 size = (s32)((end - mem_u32(entry)) << 13) >> 16;
    mem_w32(t + 52, (u32)size << 3);  // data_size
    mem_w32(sc + 0, 0);               // next
    mem_w32(sc + 8, (last & 0xFFFF) != 0 ? 99 : 3);
    mem_w32(sc + 12, fb);             // framebuffer
    func_80034440(A_TASK_BUFS + ((u32)(s32)mem_s16(A_GFX_BUF) << 2), 12120);
    sched_gfx_task_send(sc);
    s32 x = (s16)(mem_u16(A_GFX_BUF) + 1);
    mem_w16(A_GFX_BUF, (u16)(x % 2));
}

}  // namespace nm
