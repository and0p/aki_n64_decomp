// ovl_c 0x8011BD60-0x8011CE80 (menus, match set-up, edit mode): the menu overlay's small drawing helpers. Vertex
// builders write N64 Vtx records (16 bytes: s16 x, y, z at +0/+2/+4, flag +6 untouched, s16 s, t at +8/+10 in 10.5,
// u8 r, g, b, a at +12..+15) for screen-space quads and points; the gfx_* emitters put G_VTX / G_QUAD / colour
// commands in a display list and take their vertices from the vertex pool 0x80158328. Nothing here is read by the
// match. Static decomp from the asm (ovl_c IDA build), not yet run against a recording.
// 0x8011BC40 (IDA's func_8011BC40) is the tail of 0x8011B9E8 (group ovlc_18) and is not decompiled here.
#include "nm_ovlc_19.h"
#include "nm_libultra.h"   // virt_to_phys, mem_zero
#include "nm_ovla_01.h"    // tab16_offsets_get (0x800DABC0)

namespace nm {

namespace {

enum : u32 {
    // ovl_c bss
    A_DL2 = 0x80158328,         // u32: the vertex pool's write pointer (the second 20480-byte buffer, nm_ovlc_03)
    A_8015B7D0 = 0x8015B7D0,    // 56 bytes cleared by menu_8015B7D0_clear (meaning not known)
    // Stand-in for gfx_quad_wobble's stack buffers (sp+32, sp+40: two s32 pairs; tab16_offsets_get takes N64
    // addresses). Kept clear of the other stand-ins (0x807FF000, 0x807FF480-0x807FF7xx, 0x807FFA00-0x807FFA80,
    // 0x807FFC00, 0x807FFE00).
    A_STK_DX = 0x807FF900,      // s32[2]: x offsets of the two corners
    A_STK_DY = 0x807FF908,      // s32[2]: y offsets of the two corners
};

// Vertex field offsets.
enum : u32 { V_X = 0, V_Y = 2, V_Z = 4, V_S = 8, V_T = 10, V_R = 12, V_G = 13, V_B = 14, V_A = 15, V_SIZE = 16 };

// Display-list words.
constexpr u32 G_VTX_4 = 0x01004008;      // gSPVertex(addr, 4, 0) (F3DEX2)
constexpr u32 G_QUAD_W0 = 0x07000206;    // G_QUAD: triangles (0, 1, 3) and (0, 3, 2)
constexpr u32 G_QUAD_W1 = 0x00000604;
constexpr u32 G_RDPPIPESYNC = 0xE7000000;
constexpr u32 G_SETPRIMCOLOR = 0xFA000000;

inline void w16(u32 a, s32 v) { mem_w16(a, (u16)v); }
inline void w8(u32 a, s32 v) { mem_w8(a, (u8)v); }
inline void dl_put(u32 at, u32 w0, u32 w1) {
    mem_w32(at, w0);
    mem_w32(at + 4, w1);
}
// Vertex i of a block at vtx.
inline u32 vi(u32 vtx, u32 i) { return vtx + i * V_SIZE; }
inline void vtx_xy0(u32 v, s32 x, s32 y) {
    w16(v + V_X, x);
    w16(v + V_Y, y);
    w16(v + V_Z, 0);
}
inline void vtx_rgba(u32 v, s32 r, s32 g, s32 b, s32 a) {
    w8(v + V_R, r);
    w8(v + V_G, g);
    w8(v + V_B, b);
    w8(v + V_A, a);
}
// The common quad layout: v0 = (x0, y0), v1 = (x1, y0), v2 = (x0, y1), v3 = (x1, y1), z = 0 (top-left, top-right,
// bottom-left, bottom-right on screen).
inline void quad_xy(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1) {
    vtx_xy0(vi(vtx, 0), x0, y0);
    vtx_xy0(vi(vtx, 1), x1, y0);
    vtx_xy0(vi(vtx, 2), x0, y1);
    vtx_xy0(vi(vtx, 3), x1, y1);
}
// The same from two s32 pairs at N64 addresses: xs = {x0, x1}, ys = {y0, y1} (the original reads the low halves,
// lhu +2 / +6, and stores them as s16).
inline void quad_xy_spans(u32 vtx, u32 xs, u32 ys) {
    quad_xy(vtx, mem_u16(xs + 2), mem_u16(ys + 2), mem_u16(xs + 6), mem_u16(ys + 6));
}
// Texture coordinates as texels (shifted to 10.5): v0 (s0, t0), v1 (s1, t0), v2 (s0, t1), v3 (s1, t1).
inline void quad_st(u32 vtx, s32 s0, s32 t0, s32 s1, s32 t1) {
    w16(vi(vtx, 0) + V_S, (s32)((u32)s0 << 5));
    w16(vi(vtx, 0) + V_T, (s32)((u32)t0 << 5));
    w16(vi(vtx, 1) + V_S, (s32)((u32)s1 << 5));
    w16(vi(vtx, 1) + V_T, (s32)((u32)t0 << 5));
    w16(vi(vtx, 2) + V_S, (s32)((u32)s0 << 5));
    w16(vi(vtx, 2) + V_T, (s32)((u32)t1 << 5));
    w16(vi(vtx, 3) + V_S, (s32)((u32)s1 << 5));
    w16(vi(vtx, 3) + V_T, (s32)((u32)t1 << 5));
}

}  // namespace

// N64 0x8011BD60: writes G_SETPRIMCOLOR at gfx (does not advance a list): primitive colour (level, level, level,
// alpha), each byte = the low 8 bits of its argument; min LOD / LOD fraction 0. 33 call sites in ovl_c.
void gfx_prim_gray(u32 gfx, s32 level, s32 alpha) {
    u32 l = (u32)level & 0xFF;
    mem_w32(gfx + 0, G_SETPRIMCOLOR);
    mem_w32(gfx + 4, (l << 24) | (l << 16) | (l << 8) | ((u32)alpha & 0xFF));
}

// N64 0x8011BD90: writes G_SETPRIMCOLOR at gfx with primitive colour (r, g, b, a) (low 8 bits of each).
void gfx_prim_rgba(u32 gfx, s32 r, s32 g, s32 b, s32 a) {
    mem_w32(gfx + 0, G_SETPRIMCOLOR);
    mem_w32(gfx + 4, ((u32)r << 24) | (((u32)g & 0xFF) << 16) | (((u32)b & 0xFF) << 8) | ((u32)a & 0xFF));
}

// N64 0x8011BDC4: four vertices at vtx as the quad (x0, y0)-(x1, y1), all opaque red (255, 0, 0, 255); s / t not
// written.
void vtx_quad_red(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1) {
    quad_xy(vtx, x0, y0, x1, y1);
    for (u32 i = 0; i < 4; i++) vtx_rgba(vi(vtx, i), 255, 0, 0, 255);
}

// N64 0x8011BE40: one vertex at (x, y, 0), opaque white; s / t not written. (No call site found in ovl_c.)
void vtx_white(u32 vtx, s32 x, s32 y) {
    vtx_xy0(vtx, x, y);
    vtx_rgba(vtx, 255, 255, 255, 255);
}

// N64 0x8011BE64: four vertices as the quad (x0, y0)-(x1, y1) at half alpha (128): the top-left and bottom-right
// corners white, the top-right and bottom-left green (0, 255, 0), so it shades diagonally; s / t not written.
void vtx_quad_white_green(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1) {
    quad_xy(vtx, x0, y0, x1, y1);
    vtx_rgba(vi(vtx, 0), 255, 255, 255, 128);
    vtx_rgba(vi(vtx, 1), 0, 255, 0, 128);
    vtx_rgba(vi(vtx, 2), 0, 255, 0, 128);
    vtx_rgba(vi(vtx, 3), 255, 255, 255, 128);
}

// N64 0x8011BEE4: four opaque white vertices with their own y each: v0 (x0, y0), v1 (x1, y1), v2 (x0, y2),
// v3 (x1, y3) (a quad slanted top and bottom); s / t not written.
void vtx_quad_white_skew(u32 vtx, s32 x0, s32 x1, s32 y0, s32 y1, s32 y2, s32 y3) {
    vtx_xy0(vi(vtx, 0), x0, y0);
    vtx_xy0(vi(vtx, 1), x1, y1);
    vtx_xy0(vi(vtx, 2), x0, y2);
    vtx_xy0(vi(vtx, 3), x1, y3);
    for (u32 i = 0; i < 4; i++) vtx_rgba(vi(vtx, i), 255, 255, 255, 255);
}

// N64 0x8011BF68: one vertex at (x, y, 0) with texel coordinates (s, t) (stored << 5); colour not written.
void vtx_pos_st(u32 vtx, s32 x, s32 y, s32 s, s32 t) {
    vtx_xy0(vtx, x, y);
    w16(vtx + V_S, (s32)((u32)s << 5));
    w16(vtx + V_T, (s32)((u32)t << 5));
}

// N64 0x8011BF8C: four vertices as the textured quad (x0, y0)-(x1, y1) with texels (s0, t0) at the top-left to
// (s1, t1) at the bottom-right; colour not written.
void vtx_quad_st(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 s0, s32 t0, s32 s1, s32 t1) {
    quad_xy(vtx, x0, y0, x1, y1);
    quad_st(vtx, s0, t0, s1, t1);
}

// N64 0x8011C004: vtx_quad_st with the corners from two s32 pairs at N64 addresses, xs = {x0, x1}, ys = {y0, y1}.
void vtx_quad_st_spans(u32 vtx, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1) {
    quad_xy_spans(vtx, xs, ys);
    quad_st(vtx, s0, t0, s1, t1);
}

// N64 0x8011C084: as vtx_quad_st_spans but the texture turned a quarter: v0 (x0, y0) = (s1, t0), v1 (x1, y0) =
// (s1, t1), v2 (x0, y1) = (s0, t0), v3 (x1, y1) = (s0, t1) (t runs across, s runs up). No call site found in ovl_c.
void vtx_quad_st_spans_rot(u32 vtx, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1) {
    quad_xy_spans(vtx, xs, ys);
    w16(vi(vtx, 0) + V_S, (s32)((u32)s1 << 5));
    w16(vi(vtx, 1) + V_S, (s32)((u32)s1 << 5));
    w16(vi(vtx, 2) + V_S, (s32)((u32)s0 << 5));
    w16(vi(vtx, 3) + V_S, (s32)((u32)s0 << 5));
    w16(vi(vtx, 0) + V_T, (s32)((u32)t0 << 5));
    w16(vi(vtx, 2) + V_T, (s32)((u32)t0 << 5));
    w16(vi(vtx, 1) + V_T, (s32)((u32)t1 << 5));
    w16(vi(vtx, 3) + V_T, (s32)((u32)t1 << 5));
}

// N64 0x8011C104: one opaque vertex at (x, y, 0), grey (level, level, level). No call site found in ovl_c.
void vtx_gray(u32 vtx, s32 x, s32 y, s32 level) {
    vtx_xy0(vtx, x, y);
    vtx_rgba(vtx, level, level, level, 255);
}

// N64 0x8011C128: four opaque grey vertices as the quad (x0, y0)-(x1, y1): top-left and bottom-right grey
// level_a, top-right and bottom-left grey level_b (a diagonal shade); s / t not written.
void vtx_quad_gray_diag(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 level_b, s32 level_a) {
    quad_xy(vtx, x0, y0, x1, y1);
    vtx_rgba(vi(vtx, 0), level_a, level_a, level_a, 255);
    vtx_rgba(vi(vtx, 1), level_b, level_b, level_b, 255);
    vtx_rgba(vi(vtx, 2), level_b, level_b, level_b, 255);
    vtx_rgba(vi(vtx, 3), level_a, level_a, level_a, 255);
}

// N64 0x8011C1AC: one opaque vertex at (x, y, 0) coloured (r, g, b). No call site found in ovl_c.
void vtx_rgb(u32 vtx, s32 x, s32 y, s32 r, s32 g, s32 b) {
    vtx_xy0(vtx, x, y);
    vtx_rgba(vtx, r, g, b, 255);
}

// N64 0x8011C1D8: one vertex at (x, y, 0), grey level with the given alpha. No call site found in ovl_c.
void vtx_gray_alpha(u32 vtx, s32 x, s32 y, s32 level, s32 alpha) {
    vtx_xy0(vtx, x, y);
    vtx_rgba(vtx, level, level, level, alpha);
}

// N64 0x8011C1FC: two vertices (a line's ends) (x0, y0, 0) and (x1, y1, 0), both grey level with the given alpha.
void vtx_pair_gray_alpha(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 level, s32 alpha) {
    vtx_xy0(vi(vtx, 0), x0, y0);
    vtx_xy0(vi(vtx, 1), x1, y1);
    vtx_rgba(vi(vtx, 0), level, level, level, alpha);
    vtx_rgba(vi(vtx, 1), level, level, level, alpha);
}

// N64 0x8011C244: four vertices as the quad (x0, y0)-(x1, y1): top-left and bottom-right grey level_a / alpha_a,
// top-right and bottom-left grey level_b / alpha_b; s / t not written.
void vtx_quad_gray_alpha_diag(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 level_a, s32 alpha_a, s32 level_b,
                              s32 alpha_b) {
    quad_xy(vtx, x0, y0, x1, y1);
    vtx_rgba(vi(vtx, 0), level_a, level_a, level_a, alpha_a);
    vtx_rgba(vi(vtx, 1), level_b, level_b, level_b, alpha_b);
    vtx_rgba(vi(vtx, 2), level_b, level_b, level_b, alpha_b);
    vtx_rgba(vi(vtx, 3), level_a, level_a, level_a, alpha_a);
}

// N64 0x8011C2CC: six vertices (96 bytes) for a 6-pixel-thick line from (x0, y0) to (x1, y1), as three rows of
// two: v0 / v1 at y - 3, v2 / v3 on the line, v4 / v5 at y + 3 (even vertices at x0, odd at x1). The centre row
// gets grey level_c / alpha_c, the two edge rows level_e / alpha_e (a soft-edged glow when the edges are
// transparent); s / t not written.
void vtx_strip_glow(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 level_c, s32 alpha_c, s32 level_e,
                    s32 alpha_e) {
    vtx_xy0(vi(vtx, 0), x0, y0 - 3);
    vtx_xy0(vi(vtx, 1), x1, y1 - 3);
    vtx_xy0(vi(vtx, 2), x0, y0);
    vtx_xy0(vi(vtx, 3), x1, y1);
    vtx_xy0(vi(vtx, 4), x0, y0 + 3);
    vtx_xy0(vi(vtx, 5), x1, y1 + 3);
    vtx_rgba(vi(vtx, 0), level_e, level_e, level_e, alpha_e);
    vtx_rgba(vi(vtx, 1), level_e, level_e, level_e, alpha_e);
    vtx_rgba(vi(vtx, 2), level_c, level_c, level_c, alpha_c);
    vtx_rgba(vi(vtx, 3), level_c, level_c, level_c, alpha_c);
    vtx_rgba(vi(vtx, 4), level_e, level_e, level_e, alpha_e);
    vtx_rgba(vi(vtx, 5), level_e, level_e, level_e, alpha_e);
}

// N64 0x8011C39C: one opaque vertex at (x, y, 0) with texels (s, t) (<< 5), grey level.
void vtx_pos_st_gray(u32 vtx, s32 x, s32 y, s32 s, s32 t, s32 level) {
    vtx_pos_st(vtx, x, y, s, t);
    vtx_rgba(vtx, level, level, level, 255);
}

// N64 0x8011C3D8: vtx_quad_st_spans plus colour: top-left and bottom-right white, top-right and bottom-left black,
// all opaque (a diagonal shade over the texture).
void vtx_quad_st_spans_bw(u32 vtx, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1) {
    vtx_quad_st_spans(vtx, xs, ys, s0, t0, s1, t1);
    vtx_rgba(vi(vtx, 0), 255, 255, 255, 255);
    vtx_rgba(vi(vtx, 1), 0, 0, 0, 255);
    vtx_rgba(vi(vtx, 2), 0, 0, 0, 255);
    vtx_rgba(vi(vtx, 3), 255, 255, 255, 255);
}

// N64 0x8011C49C: four vertices as the quad (x0, y0)-(x1, y1), all coloured (r, g, b, a); s / t not written.
void vtx_quad_rgba(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 r, s32 g, s32 b, s32 a) {
    quad_xy(vtx, x0, y0, x1, y1);
    for (u32 i = 0; i < 4; i++) vtx_rgba(vi(vtx, i), r, g, b, a);
}

// N64 0x8011C524: as vtx_quad_rgba but only the top edge (v0, v1) is (r, g, b); the bottom edge (v2, v3) is white,
// so the quad fades from the colour at the top to white at the bottom; alpha a everywhere.
void vtx_quad_rgba_fade(u32 vtx, s32 x0, s32 y0, s32 x1, s32 y1, s32 r, s32 g, s32 b, s32 a) {
    quad_xy(vtx, x0, y0, x1, y1);
    vtx_rgba(vi(vtx, 0), r, g, b, a);
    vtx_rgba(vi(vtx, 1), r, g, b, a);
    vtx_rgba(vi(vtx, 2), 255, 255, 255, a);
    vtx_rgba(vi(vtx, 3), 255, 255, 255, a);
}

// N64 0x8011C5B0: clears the 56 bytes at 0x8015B7D0 (bzero). Called from 0x80108B10; what the block holds is not
// known.
void menu_8015B7D0_clear() {
    mem_zero(A_8015B7D0, 56);
}

// N64 0x8011C5D4: emits one textured quad: G_VTX (4 vertices from the pool 0x80158328) then the vertices; no
// triangle command (the caller adds it). `corners` points to 8-byte entries {s16 x, s16 y, u16 s, u16 t}; the quad
// spans entries [k] (top-left) and [k + 1] (bottom-right), k = 0 when (s8)which == 1, else 2. Each is pushed
// outward by a pad: (-3 pad, -pad) for the first, (+3 pad, +pad) for the second (in doubles, truncated; exact for
// these integers), with pad = 0 for pad_mode 0, 2 for pad_mode 1, and otherwise whatever the caller left in s3
// (carry_s3; the original never sets it on that path). The corners then get per-corner offsets: x + dx[0] / dx[1],
// y + dy[0] / dy[1] (dx, dy: s32 pairs at N64 addresses). With size_rec (non-zero), the texture runs from (0, 0) to
// its u16 +4 / +6 (texels); without, from the entries' own (s, t) >> 5 (signed). Returns size_rec != 0.
s32 gfx_quad_from_corners(u32 *dl, u32 corners, u32 size_rec, u32 dx, u32 dy, s32 which, s32 pad_mode,
                          s32 carry_s3) {
    u32 cur = *dl;
    u32 cmd = cur;
    cur += 8;
    mem_w32(cmd + 0, G_VTX_4);
    mem_w32(cmd + 4, virt_to_phys(mem_u32(A_DL2)));
    u32 k = ((s8)which != 1) ? 2u : 0u;
    s32 pad;
    if (pad_mode == 0)
        pad = 0;
    else if (pad_mode == 1)
        pad = 2;
    else
        pad = carry_s3;  // s3 untouched: the caller's register
    s16 loc[2][4];       // sp+40, sp+48: {x, y, s, t}
    for (u32 i = k; i < k + 2; i++) {
        u32 e = corners + i * 8;
        s16 *o = loc[i - k];
        f64 fp = (f64)pad;
        f64 f3 = fp * 3.0;  // 3.0 is the double at 0x80154DB0
        if (i == k) {
            o[0] = (s16)(s32)((f64)mem_s16(e + 0) - f3);
            o[1] = (s16)(s32)((f64)mem_s16(e + 2) - fp);
        } else {
            o[0] = (s16)(s32)((f64)mem_s16(e + 0) + f3);
            o[1] = (s16)(s32)((f64)mem_s16(e + 2) + fp);
        }
        o[2] = (s16)mem_u16(e + 4);
        o[3] = (s16)mem_u16(e + 6);
    }
    u32 vtx = mem_u32(A_DL2);
    s32 x0 = loc[0][0] + mem_s32(dx + 0);
    s32 y0 = loc[0][1] + mem_s32(dy + 0);
    s32 x1 = loc[1][0] + mem_s32(dx + 4);
    s32 y1 = loc[1][1] + mem_s32(dy + 4);
    mem_w32(A_DL2, vtx + 16);
    if (size_rec != 0) {
        vtx_quad_st(vtx, x0, y0, x1, y1, 0, 0, mem_u16(size_rec + 4), mem_u16(size_rec + 6));
    } else {
        vtx_quad_st(vtx, x0, y0, x1, y1, (s32)loc[0][2] >> 5, (s32)loc[0][3] >> 5, (s32)loc[1][2] >> 5,
                    (s32)loc[1][3] >> 5);
    }
    mem_w32(A_DL2, mem_u32(A_DL2) + 48);
    *dl = cur;
    return size_rec != 0;
}

// N64 0x8011C8C0: gfx_quad_from_corners with entries [2] / [3] of `corners`, no pad, and corner offsets from
// tab16_offsets_get((s16)rec +84): dx = {-T[i], T[i - 3]}, dy = {-T[i - 4], T[i - 7]} with T the 16-entry table
// at ovl_a 0x800DABC0's A_TABLE16, so the quad's corners move independently as rec +84 steps (a wobble / wave;
// what T holds is set at run time). Called from 0x80106B14.
void gfx_quad_wobble(u32 *dl, u32 rec, u32 corners, u32 size_rec) {
    u32 local = *dl;  // sp+48
    tab16_offsets_get(mem_s16(rec + 84), A_STK_DX, A_STK_DY);
    // pad_mode 0, so carry_s3 (this function's s3 = dl's address) is not read.
    gfx_quad_from_corners(&local, corners, size_rec, A_STK_DX, A_STK_DY, 2, 0, 0);
    *dl = local;
}

// N64 0x8011C948: emits a textured quad (x0, y0)-(x1, y1) with texels (s0, t0)-(s1, t1): G_VTX of 4 pool vertices
// (0x80158328, advanced by 64), vtx_quad_st, then G_QUAD (0, 1, 3) (0, 3, 2). 16 bytes of list.
void gfx_tex_quad(u32 *dl, s32 x0, s32 y0, s32 x1, s32 y1, s32 s0, s32 t0, s32 s1, s32 t1) {
    u32 cur = *dl;
    mem_w32(cur + 0, G_VTX_4);
    mem_w32(cur + 4, virt_to_phys(mem_u32(A_DL2)));
    cur += 8;
    u32 vtx = mem_u32(A_DL2);
    mem_w32(A_DL2, vtx + 16);
    vtx_quad_st(vtx, x0, y0, x1, y1, s0, t0, s1, t1);
    dl_put(cur, G_QUAD_W0, G_QUAD_W1);
    cur += 8;
    mem_w32(A_DL2, mem_u32(A_DL2) + 48);
    *dl = cur;
}

// N64 0x8011CA60: gfx_tex_quad with the corners from s32 pairs xs = {x0, x1}, ys = {y0, y1} (N64 addresses), via
// vtx_quad_st_spans. Used by 15 ovl_c functions (e.g. 0x8011CE80 for each strip of a wide image).
void gfx_tex_quad_spans(u32 *dl, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1) {
    u32 cur = *dl;
    mem_w32(cur + 0, G_VTX_4);
    mem_w32(cur + 4, virt_to_phys(mem_u32(A_DL2)));
    cur += 8;
    u32 vtx = mem_u32(A_DL2);
    mem_w32(A_DL2, vtx + 16);
    vtx_quad_st_spans(vtx, xs, ys, s0, t0, s1, t1);
    dl_put(cur, G_QUAD_W0, G_QUAD_W1);
    cur += 8;
    mem_w32(A_DL2, mem_u32(A_DL2) + 48);
    *dl = cur;
}

// N64 0x8011CB64: draws an untextured, shaded rectangle (x0, y0)-(x1, y1) in colour (r, g, b) at alpha a, then
// restores the menu's textured combiner. 56 bytes of list:
//   G_SETCOMBINE 0xFC51FEA3 0x44FE773B: colour (ENV - SHADE) * PRIM + SHADE (= the vertex colour, prim rgb being 0),
//     alpha PRIM alpha, both cycles;
//   G_SETOTHERMODE_L (render mode) 0xE200001C 0x00504240: CLR_IN * A_IN + CLR_MEM * (1 - A) blending, IM_RD,
//     CVG_DST_FULL, FORCE_BL, no Z (G_RM_XLU_SURF / XLU_SURF2);
//   G_SETPRIMCOLOR (0, 0, 0, a);
//   G_VTX of 4 pool vertices built by vtx_quad_rgba_fade (fade != 0: colour at the top fading to white at the
//     bottom) or vtx_quad_rgba (flat), pool advanced by 64;
//   G_QUAD (0, 1, 3) (0, 3, 2); G_RDPPIPESYNC;
//   G_SETCOMBINE 0xFC5196A3 0x112CFE7F: colour (ENV - TEXEL0) * PRIM + TEXEL0, alpha TEXEL0 * PRIM alpha.
// The vertices also carry alpha a, which the combiner ignores (it takes the prim alpha).
void gfx_fill_quad(u32 *dl, s32 x0, s32 y0, s32 x1, s32 y1, s32 r, s32 g, s32 b, s32 a, s32 fade) {
    u32 cur = *dl;
    dl_put(cur + 0, 0xFC51FEA3, 0x44FE773B);         // G_SETCOMBINE
    dl_put(cur + 8, 0xE200001C, 0x00504240);         // G_SETOTHERMODE_L: render mode
    dl_put(cur + 16, G_SETPRIMCOLOR, (u32)a & 0xFF); // prim colour (0, 0, 0, a)
    mem_w32(cur + 24, G_VTX_4);
    mem_w32(cur + 28, virt_to_phys(mem_u32(A_DL2)));
    cur += 32;
    u32 vtx = mem_u32(A_DL2);
    mem_w32(A_DL2, vtx + 16);
    if (fade != 0)
        vtx_quad_rgba_fade(vtx, x0, y0, x1, y1, r, g, b, a);
    else
        vtx_quad_rgba(vtx, x0, y0, x1, y1, r, g, b, a);
    mem_w32(A_DL2, mem_u32(A_DL2) + 48);
    dl_put(cur + 0, G_QUAD_W0, G_QUAD_W1);
    dl_put(cur + 8, G_RDPPIPESYNC, 0);
    dl_put(cur + 16, 0xFC5196A3, 0x112CFE7F);        // G_SETCOMBINE: the textured menu combiner
    *dl = cur + 24;
}

// N64 0x8011CD58: fits a span to a limit, centred. rec's s16 +16 is the limit w; span (N64 address) is an s32 pair
// {x0, x1}. n == 0: returns 0. n <= w: returns n, span untouched. n > w: the span shrinks to w / n of its length
// about its centre (d = len - len * w / n, x0 += d / 2, x1 -= d / 2, C division) and w is returned. (rec is the
// image record 0x8011CE80 reads: u32 pixels +4, s16 width +12, height +14; +16 looks like a used / visible width,
// a guess.)
s32 span_fit_center(u32 rec, u32 span, s32 n) {
    if (n == 0) return 0;
    s32 w = mem_s16(rec + 16);
    if (!(w < n)) return n;
    s32 x0 = mem_s32(span + 0);
    s32 len = mem_s32(span + 4) - x0;
    s32 d = len - (s32)((u32)len * (u32)w) / n;
    d /= 2;
    mem_w32(span + 0, (u32)(x0 + d));
    mem_w32(span + 4, (u32)(mem_s32(span + 4) - d));
    return mem_s16(rec + 16);
}

// N64 0x8011CDF8: as span_fit_center but the span keeps its right end: x0 += len - len * w / n.
s32 span_fit_right(u32 rec, u32 span, s32 n) {
    if (n == 0) return 0;
    s32 w = mem_s16(rec + 16);
    if (!(w < n)) return n;
    s32 x0 = mem_s32(span + 0);
    s32 len = mem_s32(span + 4) - x0;
    s32 d = len - (s32)((u32)len * (u32)w) / n;
    mem_w32(span + 0, (u32)(x0 + d));
    return mem_s16(rec + 16);
}

}  // namespace nm
