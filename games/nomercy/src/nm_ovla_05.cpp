// ovl_a 0x800DE4D4-0x800DF938 (shared menu / mode code): a fill-and-two-quads logo draw, quad vertex colours, a
// texel-to-alpha-mask converter, the menu's three render nodes, a cubic spline (set-up and evaluation), a 12-bit
// atan2, and the resource cache (archive files and texts, reference-aged per frame, loaded in a batch).
// Static decomp from the asm, not yet run against a recording; nothing calls these yet.
#include "nm_ovla_05.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_text_objects.h"

#include <cstring>

namespace nm {

namespace {

enum : u32 {
    // Display lists in ovl_a's data, referenced by G_DL with a segment-0 (physical) address.
    A_DL_LOGO_SETUP = 0x000F36C8,   // G_DL target: pipe sync, othermodes, combiner set-up
    A_DL_LOGO_MODE = 0x000F3780,    // G_DL target: combiner / othermode for the textured quads
    A_DL_LOGO_VTX = 0x000F3748,     // G_DL target: G_VTX 4 vertices from 0x800F3688, G_MODIFYVTX Z = 0 for each
    A_SCROLL = 0x800F2950,          // u32 (ovl_a): its low 5 bits scroll the first quad's texture (a frame counter, guess)
    A_COLORS = 0x800F3B20,          // 4-byte colours (byte 0 unused, then R, G, B): 7 entries, red (CE 08 15),
                                    // green (08 CE 15), near-black (06 06 06), pink (FF 20 60), lime (91 FF 20),
                                    // gold (D0 A3 20), cyan (29 FF F9); zeros after
    A_QUAD_VTX = 0x800F3BC0,        // the menu nodes' vertex buffer (node +12)
    A_QUAD_DL = 0x800F3DA0,         // the menu nodes' display list (node +16)
    A_MENU_ROOT = 0x801055C0,       // render node: the root of the menu nodes (kind 6)
    A_MENU_NODES = 0x80105B80,      // 3 render nodes of 220 bytes, parented to A_MENU_ROOT
    A_56CC = 0x801056CC,            // s32: set to -1 by menu_nodes_init (meaning unknown)
    A_56D4 = 0x801056D4,            // 4 x s16 (+0, +2, +4, +6): set to 128 by menu_nodes_init (meaning unknown)
    A_56EC = 0x801056EC,            // u32: cleared by menu_nodes_init (meaning unknown)
    A_612C = 0x8010612C,            // s32: set to 255 by menu_nodes_init (an alpha, guess)
    A_6470 = 0x80106470,            // u32: cleared by menu_nodes_init (meaning unknown)
    A_OVL_HOOKS = 0x8010648C,       // s16: nonzero = ovl_b (story mode) is loaded: call its hooks 0x8011BC40 / E028 / E404
    // The resource cache.
    A_RES = 0x80104D30,             // 128 entries of 16 bytes (see RES_* below): files by number, texts by string
    A_RES_B = 0x80105EA8,           // 40 slot entries of 16 bytes, data in the pool A_POOL_B
    A_RES_C = 0x801056F0,           // 18 slot entries of 16 bytes, data in the pool A_POOL_C
    A_POOL_B = 0x80106140,          // u32: heap block of 0x9620 bytes: slot 0 at +0, slot i at +32 + 960 * i
    A_POOL_C = 0x80105B70,          // u32: heap block of 0x9360 bytes: slot i at +2096 * i
    A_TEXT_BYTES = 0x80045978,      // u32 (main segment): text_create's bitmap byte budget, reset every frame here
};

// Resource entry (16 bytes). key: an archive file number (1-19458), a text's string address (0x8xxxxxxx, so
// negative) or -1 = free. data: the loaded file's heap block or the text slot. life: frames left (see
// res_cache_age). flags: 1 = file not loaded yet, 2 = a text.
enum : u32 { RES_KEY = 0, RES_DATA = 4, RES_LIFE = 8, RES_FLAGS = 12, RES_SIZE = 16 };
enum : s32 { RES_N = 128, RES_B_N = 40, RES_C_N = 18 };

// Render node offsets (220 bytes): +0 parent, +8 next sibling, +12 vertex buffer, +16 display list, +20 display
// record (rec +36: an f32 the arena code also sets per record, a draw-order bias, guess).
enum : u32 { NODE_PARENT = 0, NODE_NEXT = 8, NODE_VERTS = 12, NODE_DL = 16, NODE_REC = 20, NODE_SIZE = 220 };

inline void mem_wf64(u32 a, f64 d) {
    uint64_t v;
    std::memcpy(&v, &d, 8);
    mem_w32(a, (u32)(v >> 32));
    mem_w32(a + 4, (u32)v);
}

inline void dl_put(u32 at, u32 w0, u32 w1) {
    mem_w32(at, w0);
    mem_w32(at + 4, w1);
}

// G_MODIFYVTX G_MWO_POINT_XYSCREEN value: x * 4 in the high half, y * 4 in the low half (sll 18 / srl 16).
inline u32 xy_screen(s32 x, s32 y) { return ((u32)y << 18 >> 16) | ((u32)x << 18); }

// A spline point (4 bytes): +0 s16 y, +2 s16 x (its low bit is masked off, as a u16: (x & 0xFFFE)).
inline s32 pt_x(u32 pts, s32 i) { return mem_s16(pts + 4u * (u32)i + 2) & 0xFFFE; }
inline s32 pt_y(u32 pts, s32 i) { return mem_s16(pts + 4u * (u32)i); }

}  // namespace

// N64 0x800DE4D4: draws a logo zoom at (cx, cy). Appends G_DL 0x000F36C8, a full-screen fill in black at alpha
// `fade` (0x800DDFA4), G_DL 0x000F3780 and G_DL 0x000F3748 (the quad's 4 vertices). The quad is
// w = ((511 - fade) / 2) * 480 / 320 by h = (511 - fade) / 8 either side of the centre (C division), so it shrinks
// as fade grows. Then, if texture file 196 is ready (0x800E0890, 5, 5), G_MODIFYVTX the 4 vertices' XY
// ((x0,y0) (x1,y0) (x0,y1) (x1,y1)) and ST (S 32..160 minus *0x800F2950 & 31: a scrolling strip; T 0..32) and a
// G_QUAD (0,1,3) (0,3,2); then, if texture file 192 + tex_idx is ready (0x800E06D8), the same quad with S 0..128.
// Callers pass tex_idx & 15.
void logo_quads_draw(u32 *dl, s32 tex_idx, s32 cx, s32 cy, s32 fade) {
    u32 cur = *dl;                                 // sp+40, the local cursor the callees advance
    dl_put(cur, 0xDE000000u, A_DL_LOGO_SETUP);     // G_DL
    cur += 8;
    ovla_800DDFA4(&cur, 0, 0, 0, fade);
    const s32 size = 511 - fade;
    const s32 w = ((size / 2) * 480) / 320;
    const s32 h = size / 8;
    const u32 a0 = cur;
    dl_put(a0, 0xDE000000u, A_DL_LOGO_MODE);       // G_DL
    dl_put(a0 + 8, 0xDE000000u, A_DL_LOGO_VTX);    // G_DL
    cur = a0 + 16;
    const s32 x0 = cx - w;   // sp+24
    const s32 x1 = cx + w;   // sp+28
    const s32 y0 = cy - h;   // sp+32
    const s32 y1 = cy + h;   // sp+36

    if (ovla_800E0890(&cur, 196, 0, 0, 5, 5) != 0) {
        const u32 p = cur;
        const u32 s = mem_u32(A_SCROLL) & 0x1F;
        const u32 s_lo = (32u - s) << 21;           // S = 32 - s texels (10.5)
        const u32 s_hi = (160u - s) << 21;          // S = 160 - s
        dl_put(p + 0, 0x02180000u, xy_screen(x0, y0));   // G_MODIFYVTX vtx 0 XY
        dl_put(p + 8, 0x02180002u, xy_screen(x1, y0));   // vtx 1
        dl_put(p + 16, 0x02180004u, xy_screen(x0, y1));  // vtx 2
        dl_put(p + 24, 0x02180006u, xy_screen(x1, y1));  // vtx 3
        dl_put(p + 32, 0x02140000u, s_lo);               // G_MODIFYVTX vtx 0 ST
        dl_put(p + 40, 0x02140002u, s_hi);
        dl_put(p + 48, 0x02140004u, s_lo | 0x400);       // T = 32
        dl_put(p + 56, 0x02140006u, s_hi | 0x400);
        dl_put(p + 64, 0x07000206u, 0x00000604u);        // G_QUAD (0,1,3) (0,3,2)
        cur = p + 72;
    }
    if (ovla_800E06D8(&cur, tex_idx + 192) != 0) {
        const u32 p = cur;
        dl_put(p + 0, 0x02180000u, xy_screen(x0, y0));
        dl_put(p + 8, 0x02180002u, xy_screen(x1, y0));
        dl_put(p + 16, 0x02180004u, xy_screen(x0, y1));
        dl_put(p + 24, 0x02180006u, xy_screen(x1, y1));
        dl_put(p + 32, 0x02140000u, 0);                  // ST (0, 0)
        dl_put(p + 40, 0x02140002u, 0x10000000u);        // (128, 0)
        dl_put(p + 48, 0x02140004u, 0x400);              // (0, 32)
        dl_put(p + 56, 0x02140006u, 0x10000400u);        // (128, 32)
        dl_put(p + 64, 0x07000206u, 0x00000604u);        // G_QUAD
        cur = p + 72;
    }
    *dl = cur;
}

// N64 0x800DE8F8: sets the colour bytes R, G, B (+12..+14) of the 4 vertices (16 bytes each) at vtx from entry
// `color` of the table 0x800F3B20 (bytes +1, +2, +3; no bound check). Alpha (+15) is kept.
void quad_vtx_rgb_set(u32 vtx, s32 color) {
    const u32 e = A_COLORS + ((u32)color << 2);
    const u8 r = mem_u8(e + 1);
    const u8 g = mem_u8(e + 2);
    const u8 b = (u8)mem_u32(e);   // lw, stored with sb: byte +3
    u32 p = vtx + 14;
    for (s32 i = 0; i < 4; i++, p += 16) {
        mem_w8(p - 2, r);
        mem_w8(p - 1, g);
        mem_w8(p, b);
    }
}

// N64 0x800DE954: reads 16 RGBA5551 texels at tex. Each one's brightness ((r + g * 0.7f) + b * 0.4f) * scale * 8
// (single precision, truncated) becomes, when `write` is nonzero, an IA16 texel 0xFF00 | (value & 0xFF): white with
// that alpha. Returns 0xFF000000 | max_r * 8 << 16 | max_g * 8 << 8 | max_b * 8 (each 5-bit maximum over the 16).
// `scale` arrives in a2 as raw float bits.
u32 texels_to_ia_mask(u32 tex, s32 write, f32 scale) {
    s32 max_r = 0, max_g = 0, max_b = 0;
    for (s32 i = 0; i < 16; i++) {
        const u32 a = tex + 2u * (u32)i;
        const u32 v = (u32)mem_u16(a) << 16;
        const s32 r = (s32)(v >> 27);
        const s32 g = ((s32)v >> 22) & 0x1F;
        const s32 b = ((s32)v >> 17) & 0x1F;
        if (max_r < r) max_r = r;
        if (max_g < g) max_g = g;
        if (max_b < b) max_b = b;
        f32 f = (f32)r + (f32)g * 0.7f;   // 0x3F333333
        f = f + (f32)b * 0.4f;            // 0x3ECCCCCD
        f = f * scale;
        f = f * 8.0f;
        const u32 out = (u32)(s32)f | 0xFFFFFF00u;   // trunc.w.s
        if (write != 0)
            mem_w16(a, (u16)out);
    }
    return ((u32)max_r << 19) | (((u32)max_g << 11) | 0xFF000000u) | ((u32)max_b << 3);
}

// N64 0x800DEA70: per-frame update of the menu nodes: node_tree_update from the root 0x801055C0 (the root has no
// child link, so only the root's own matrix is refreshed), then ovl_b's hook 0x8011BC40 (story mode's menu-node
// update; only ovl_b has a function entry there) when *0x8010648C != 0.
void menu_nodes_update() {
    node_tree_update(A_MENU_ROOT);
    if (mem_s16(A_OVL_HOOKS) != 0)
        ovlb_8011BC40();
}

// N64 0x800DEAAC: builds the menu's render nodes: the root 0x801055C0 (kind 6) and three nodes at 0x80105B80
// (kinds 0, 0, 6), each with the vertex buffer 0x800F3BC0 and display list 0x800F3DA0, a display record on layer 1
// added to the draw list, record +36 = 32640.0 (node 1: -32640.0), parent = the root, and nodes 0 / 1 linked to
// the next as siblings. Then *0x801056CC = -1, *0x8010612C = 255, the four s16 at 0x801056D4 = 128,
// *0x80106470 = *0x801056EC = 0 and the hook flag 0x8010648C = 0.
void menu_nodes_init() {
    node_init(A_MENU_ROOT, 6, 0.0f, 0.0f, 0.0f);
    u32 n = A_MENU_NODES;
    for (s32 i = 0; i < 3; i++, n += NODE_SIZE) {
        node_init(n, (i < 2) ? 0 : 6, 0.0f, 0.0f, 0.0f);
        mem_w32(n + NODE_VERTS, A_QUAD_VTX);
        mem_w32(n + NODE_DL, A_QUAD_DL);
        node_attach_display(n, 1);
        draw_list_add_unique(n);
        mem_wf32(mem_u32(n + NODE_REC) + 36, (i == 1) ? -32640.0f : 32640.0f);   // 0xC6FFFE00 / 0x46FFFE00
        mem_w32(n + NODE_PARENT, A_MENU_ROOT);
        if (i < 2)
            mem_w32(n + NODE_NEXT, n + NODE_SIZE);
    }
    mem_w32(A_56CC, (u32)-1);
    mem_w32(A_612C, 255);
    mem_w16(A_56D4 + 6, 128);
    mem_w16(A_56D4 + 4, 128);
    mem_w16(A_56D4 + 2, 128);
    mem_w16(A_56D4 + 0, 128);
    mem_w32(A_6470, 0);
    mem_w32(A_56EC, 0);
    mem_w16(A_OVL_HOOKS, 0);
}

// N64 0x800DEC5C (nullsub_7): returns.
void ovla_800DEC5C() {}

// N64 0x800DEC64: calls ovl_b's hook 0x8011E028 when *0x8010648C != 0. The asm never touches a0, so the caller's
// first argument (the frame count, nm_ovla_01.cpp) reaches the hook, which uses it (passed on to 0x8011DAFC / 0x8011DCD8).
void ovla_800DEC64(s32 frame_count) {
    if (mem_s16(A_OVL_HOOKS) != 0)
        ovlb_8011E028(frame_count);
}

// N64 0x800DEC8C: calls ovl_b's hook 0x8011E404 when *0x8010648C != 0. a0 / a1 pass through untouched: the hook
// compares each node's trunc(rec+40) against a0 (below = flag 5, else 0); it overwrites a1 before reading it.
void ovla_800DEC8C(s32 depth, s16 a1) {
    (void)a1;   // passed through in a1; ovl_b's 0x8011E404 overwrites it before any read
    if (mem_s16(A_OVL_HOOKS) != 0)
        ovlb_8011E404(depth);
}

// N64 0x800DECC0: cubic spline set-up over the n points at pts (4 bytes: s16 y, s16 x & 0xFFFE), filling the 32
// doubles at out (cleared first) with the coefficients spline_eval reads. A tridiagonal solve, with quirks kept as
// the asm has them: out[0] and out[n-2] are pinned to 0; the stack arrays h[i] = x[i+1] - x[i] and
// slope[i] = (f32)dy / (f32)h (single divide, stored as double) are filled for i < n-2 only; the diagonal reuses
// the slope array in place (d[0] = 2 (x[2] - x[0])); the multiplier m = (f32)(h[i] / d[i-1]); the forward pass runs
// i = 1 .. n-4; the first back step does not divide (out[n-2] is never written after being zeroed, so that step and
// the matching term of the back loop subtract 0). Needs n >= 4 for every value read to have been written (out[1]
// reads slope[1]); the original reads stack garbage below that (zero here).
void spline_setup(u32 pts, s32 n, u32 out) {
    s32 h[36] = {};    // sp+16
    f64 s[32] = {};    // sp+160: slope[i], overwritten by the diagonal d[i]
    auto o = [out](s32 i) { return out + (u32)(i * 8); };
    mem_zero(out, 256);
    const s32 last = n - 1;   // t4
    mem_w32(o(0), 0);
    mem_w32(o(0) + 4, 0);
    mem_w32(o(last - 1), 0);      // out[n-2] (the words at out + 8 (n-1) - 8)
    mem_w32(o(last - 1) + 4, 0);
    for (s32 i = 0; i < n - 2; i++) {
        h[i] = pt_x(pts, i + 1) - pt_x(pts, i);
        const f32 q = (f32)(pt_y(pts, i + 1) - pt_y(pts, i)) / (f32)h[i];
        s[i] = (f64)q;
    }
    {
        const f64 t = (f64)h[0] * mem_f64(o(0));
        mem_wf64(o(1), (s[1] - s[0]) - t);
    }
    s[0] = (f64)((pt_x(pts, 2) - pt_x(pts, 0)) * 2);   // sll 1
    const s32 end = last - 2;   // t3 = n-3
    for (s32 i = 1; i < end; i++) {
        const f32 m = (f32)((f64)h[i] / s[i - 1]);
        const f64 t = mem_f64(o(i)) * (f64)m;
        mem_wf64(o(i + 1), (s[i + 1] - s[i]) - t);
        const f32 hm = (f32)h[i] * m;
        const f32 d = (f32)((pt_x(pts, i + 2) - pt_x(pts, i)) * 2) - hm;   // sll 1
        s[i] = (f64)d;
    }
    {
        const f64 t = (f64)h[last - 2] * mem_f64(o(last - 1));
        mem_wf64(o(last - 2), mem_f64(o(last - 2)) - t);
    }
    for (s32 j = last - 2; j > 0; j--) {
        const f64 t = (f64)h[j] * mem_f64(o(j + 1));
        mem_wf64(o(j), (mem_f64(o(j)) - t) / s[j - 1]);
    }
}

// N64 0x800DEF28: evaluates the spline of n points at pts (coefficients m from spline_setup) at x. Binary search for
// the first point with x[i] >= x (lo = mid + 1 while x[mid] < x), then steps back one (unless at 0) to segment lo:
// with t = x - x0, h = x1 - x0, M0 = m[lo], M1 = m[lo+1]:
// ((((M1 - M0) t / h + 3 M0) t + (dy / h - (2 M0 + M1) h)) t + y0, in doubles (3.0 is the double at 0x80103290;
// dy and y0 go through f32 first), returned as f32.
f32 spline_eval(s32 x, u32 pts, s32 n, u32 m) {
    s32 lo = 0;
    s32 hi = n - 1;
    if (hi > 0) {
        do {
            const s32 mid = (lo + hi) / 2;
            if (pt_x(pts, mid) < x)
                lo = mid + 1;
            else
                hi = mid;
        } while (lo < hi);
    }
    if (lo > 0)
        lo--;
    const f64 m1 = mem_f64(m + 8u * (u32)lo + 8);
    const f64 m0 = mem_f64(m + 8u * (u32)lo);
    const s32 x0 = pt_x(pts, lo);
    const f64 t = (f64)(x - x0);
    const f64 hd = (f64)(pt_x(pts, lo + 1) - x0);
    f64 a = ((m1 - m0) * t) / hd;
    const s32 y0 = pt_y(pts, lo);
    f64 b = (f64)(f32)(pt_y(pts, lo + 1) - y0) / hd;
    const f64 c = ((m0 + m0) + m1) * hd;
    a = (a + m0 * 3.0) * t;
    b = b - c;
    a = (a + b) * t;
    a = a + (f64)(f32)y0;
    return (f32)a;
}

// N64 0x800DF040: the direction of (x, y) in 4096ths of a turn, 0 along +y, 1024 along +x, 2048 along -y, 3072
// along -x; -1 for (0, 0). |y / x| is folded to <= 1 and atan taken by a 20-term continued fraction
// (k^2 r^2 / ((2k+1) + ...)), r / (1 + that); folded values use pi/2 = 1.570795 (the doubles at 0x80103298 /
// 0x801032A0). The angle * -4096 (single) * 1/(2 pi) (the double 0x801032A8), truncated, +1024 for x >= 0 else
// -1024, & 0xFFF.
s32 angle_from_xy(s32 x, s32 y) {
    if (x == 0 && y == 0)
        return -1;
    if (x == 0)
        return (y < 1) << 11;
    if (y == 0)
        return ((x >> 31) & 0xC00) | 0x400;
    f32 r = (f32)((f64)y / (f64)x);
    s32 side;
    if (1.0f < r) {
        side = 1;
        r = 1.0f / r;
    } else if (r < -1.0f) {
        side = -1;
        r = 1.0f / r;
    } else {
        side = 0;
    }
    f32 acc = 0.0f;
    s32 k = 20;
    s32 odd = 41;
    do {
        const f32 num = ((f32)(k * k) * r) * r;
        const f32 den = (f32)odd + acc;
        odd -= 2;
        k--;
        acc = num / den;
    } while (k > 0);
    f32 ang;
    if (side > 0) {
        const f32 q = r / (acc + 1.0f);
        ang = (f32)(0x1.921f9f01b866ep+0 - (f64)q);    // 1.570795
    } else if (side < 0) {
        const f32 q = r / (acc + 1.0f);
        ang = (f32)(-0x1.921f9f01b866ep+0 - (f64)q);   // -1.570795
    } else {
        ang = r / (acc + 1.0f);
    }
    const f32 u = ang * -4096.0f;
    s32 v = (s32)((f64)u * 0x1.45f318e7adaf5p-3);      // 0.15915507752443828, trunc.w.d
    if (x >= 0)
        v += 1024;
    else
        v -= 1024;
    return v & 0xFFF;
}

// N64 0x800DF1F0: resets the resource cache: the 128 entries at 0x80104D30 and the 40 slot entries at 0x80105EA8 to
// key -1, data 0, flags 0 (life untouched), then allocates the slot pools: 0x9620 bytes to *0x80106140 and 0x9360
// bytes to *0x80105B70 (the 18 entries at 0x801056F0 are not reset here).
void res_cache_init() {
    u32 e = A_RES;
    for (s32 i = 0; i < RES_N; i++, e += RES_SIZE) {
        mem_w32(e + RES_KEY, (u32)-1);
        mem_w32(e + RES_FLAGS, 0);
        mem_w32(e + RES_DATA, 0);
    }
    e = A_RES_B;
    for (s32 i = 0; i < RES_B_N; i++, e += RES_SIZE) {
        mem_w32(e + RES_KEY, (u32)-1);
        mem_w32(e + RES_FLAGS, 0);
        mem_w32(e + RES_DATA, 0);
    }
    mem_w32(A_POOL_B, heap_alloc(0x9620));
    mem_w32(A_POOL_C, heap_alloc(0x9360));
}

// N64 0x800DF28C: the cache entry (0x80104D30) whose key is `key`, or 0. With key -1: the first free entry.
u32 res_cache_find(s32 key) {
    u32 e = A_RES;
    for (s32 i = 0; i < RES_N; i++, e += RES_SIZE) {
        if (mem_s32(e + RES_KEY) == key)
            return e;
    }
    return 0;
}

// N64 0x800DF2C8: the cache entry for archive file `id`: 0 when id is 0 or >= 19459 (unsigned), the existing entry
// if any (unchanged), else a free entry claimed with key = id, life 2, flags |= 1 (load pending: res_cache_load
// reads it); 0 when the cache is full.
u32 res_file_entry(s32 id) {
    if ((u32)id == 0 || (u32)id >= 19459)
        return 0;
    if (id == -1)   // cannot happen after the range check
        return 0;
    const u32 found = res_cache_find(id);
    if (found != 0)
        return found;
    const u32 e = res_cache_find(-1);
    if (e == 0)
        return 0;
    mem_w32(e + RES_KEY, (u32)id);
    mem_w32(e + RES_LIFE, 2);
    mem_w32(e + RES_FLAGS, mem_u32(e + RES_FLAGS) | 1);
    return e;
}

// N64 0x800DF344: the cache entry for a text: text_create(str, flags & 0xFFFF) (0 -> 0); the entry already keyed by
// that text slot if any, else a free entry claimed with key = data = the text, life 2, flags |= 2. With the cache
// full the text is released and 0 returned.
u32 res_text_entry(u32 str, s32 flags) {
    const u32 t = text_create(str, flags & 0xFFFF);
    if (t == 0)
        return 0;
    const u32 found = res_cache_find((s32)t);
    if (found != 0)
        return found;
    const u32 e = res_cache_find(-1);
    if (e == 0) {
        text_release(t);
        return 0;
    }
    mem_w32(e + RES_KEY, t);
    mem_w32(e + RES_DATA, t);
    mem_w32(e + RES_LIFE, 2);
    mem_w32(e + RES_FLAGS, mem_u32(e + RES_FLAGS) | 2);
    return e;
}

// N64 0x800DF3BC: acquires a resource for this frame: key -1 -> 0; key < 0 (a string address, or a number text
// 0xC0000000 | n) -> res_text_entry(key, flags), else res_file_entry(key). Returns 0 while the entry is missing or
// its file is still pending (flags & 1; res_cache_load reads it later), else bumps life and returns the data (the
// file's heap block, or the text slot).
u32 res_acquire(s32 key, s32 flags) {
    if (key == -1)
        return 0;
    u32 e;
    if (key < 0)
        e = res_text_entry((u32)key, flags & 0xFFFF);
    else
        e = res_file_entry(key);
    if (e == 0)
        return 0;
    if (mem_u32(e + RES_FLAGS) & 1)
        return 0;
    const u32 life = mem_u32(e + RES_LIFE);
    const u32 data = mem_u32(e + RES_DATA);
    mem_w32(e + RES_LIFE, life + 1);
    return data;
}

// N64 0x800DF42C: slot `slot` of the 40 fixed slots (0x80105EA8, pool *0x80106140): key -1 -> 0. If the slot holds
// another file, it is re-keyed to `id` with flags |= 1 (res_cache_load reads it into the slot's pool space) and 0
// returned; else the slot's data is set to its pool address (slot 0: the pool; slot i: pool + 992 + 960 (i - 1))
// and returned (whether or not the read has finished: the flag is not checked).
u32 res_slot_file(s32 id, s32 slot) {
    if (id == -1)
        return 0;
    const u32 e = A_RES_B + ((u32)slot << 4);
    if (mem_s32(e + RES_KEY) != id) {
        const u32 fl = mem_u32(e + RES_FLAGS);
        mem_w32(e + RES_KEY, (u32)id);
        mem_w32(e + RES_FLAGS, fl | 1);
        return 0;
    }
    const u32 pool = mem_u32(A_POOL_B);
    mem_w32(e + RES_DATA, pool);
    if (slot != 0)
        mem_w32(e + RES_DATA, pool + (u32)(slot - 1) * 960 + 992);
    return mem_u32(e + RES_DATA);
}

// N64 0x800DF4D0: res_acquire(n | 0xC0000000, flags): the text of the number n (text_create's 0x40000000 form; the
// 0x80000000 bit makes the key negative). flags is not set here: it is the caller's a1, passed through.
u32 res_acquire_number(s32 n, s32 flags) {
    return res_acquire((s32)((u32)n | 0xC0000000u), flags);
}

// N64 0x800DF4F0: puts an already-made text slot under the cache: an entry keyed by it gets life + 1; else a free
// entry gets key = data = text, life 2, flags |= 2 (with the cache full the text is released and 0 returned).
// Returns the entry's data (the text).
u32 res_text_adopt(u32 text) {
    u32 e = res_cache_find((s32)text);
    if (e != 0) {
        mem_w32(e + RES_LIFE, mem_u32(e + RES_LIFE) + 1);
        return mem_u32(e + RES_DATA);
    }
    e = res_cache_find(-1);
    if (e == 0) {
        text_release(text);
        return 0;
    }
    mem_w32(e + RES_KEY, text);
    mem_w32(e + RES_DATA, text);
    mem_w32(e + RES_LIFE, 2);
    mem_w32(e + RES_FLAGS, mem_u32(e + RES_FLAGS) | 2);
    return mem_u32(e + RES_DATA);
}

// N64 0x800DF570: frees a cache entry: a file (key >= 0) has its block heap_free'd unless still pending (flags & 1:
// a block already allocated for a failed read is then leaked); a text (key < 0) is text_release'd. Then key -1,
// flags 0, data 0 (life kept).
void res_entry_release(u32 entry) {
    if (mem_s32(entry + RES_KEY) >= 0) {
        if ((mem_u32(entry + RES_FLAGS) & 1) == 0)
            heap_free(mem_u32(entry + RES_DATA));
    } else {
        text_release(mem_u32(entry + RES_DATA));
    }
    mem_w32(entry + RES_KEY, (u32)-1);
    mem_w32(entry + RES_FLAGS, 0);
    mem_w32(entry + RES_DATA, 0);
}

// N64 0x800DF5DC: releases the cache entry keyed `key`, if any.
void res_release(s32 key) {
    const u32 e = res_cache_find(key);
    if (e != 0)
        res_entry_release(e);
}

// N64 0x800DF608: releases every used cache entry; with free_pools nonzero also frees the slot pools *0x80106140 and
// *0x80105B70 (the slot entries themselves are left as they are).
void res_cache_clear(s32 free_pools) {
    u32 e = A_RES;
    for (s32 i = 0; i < RES_N; i++, e += RES_SIZE) {
        if (mem_s32(e + RES_KEY) != -1)
            res_entry_release(e);
    }
    if (free_pools != 0) {
        heap_free(mem_u32(A_POOL_B));
        heap_free(mem_u32(A_POOL_C));
    }
}

// N64 0x800DF694: once a frame: resets text_create's byte budget (0x80045978), then for every used entry life - 1,
// capped at 2; an entry whose life drops below 0 (not acquired for about three frames) is released. Then
// texts_free_stale.
void res_cache_age() {
    mem_w32(A_TEXT_BYTES, 0);
    u32 e = A_RES;
    for (s32 i = 0; i < RES_N; i++, e += RES_SIZE) {
        if (mem_s32(e + RES_KEY) == -1)
            continue;
        s32 life = mem_s32(e + RES_LIFE) - 1;
        mem_w32(e + RES_LIFE, (u32)life);
        if (life >= 3)
            mem_w32(e + RES_LIFE, 2);
        if (mem_s32(e + RES_LIFE) < 0)
            res_entry_release(e);
    }
    texts_free_stale();
}

// N64 0x800DF744: loads what is pending. (1) Cache entries with flags & 1: file_lookup for the unpacked size; if the
// entry has no block yet, heap_alloc one (failure: stop this pass) and file_read into it; a read of size 0 stops
// the pass, else the pending bit is cleared. An entry that already has a block but is still pending is skipped
// (it never loads). (2) The 40 slot entries at 0x80105EA8 with flags & 1: data = the slot's pool address
// (*0x80106140, + 32 + 960 i for i > 0), file_read; size 0 stops, else the bit is cleared. (3) The same for the 18
// entries at 0x801056F0 into *0x80105B70 + 2096 i.
void res_cache_load() {
    u32 info[4];
    u32 e = A_RES;
    for (s32 i = 0; i < RES_N; i++, e += RES_SIZE) {
        const u32 key = mem_u32(e + RES_KEY);
        if ((s32)key == -1)
            continue;
        if ((mem_u32(e + RES_FLAGS) & 1) == 0)
            continue;
        u32 look[4];
        file_lookup(look, (u16)key);
        if (mem_u32(e + RES_DATA) != 0)
            continue;
        const u32 buf = heap_alloc(look[2]);
        mem_w32(e + RES_DATA, buf);
        if (buf == 0)
            break;
        file_read(info, mem_u16(e + 2), buf);
        if (info[2] == 0)
            break;
        mem_w32(e + RES_FLAGS, mem_u32(e + RES_FLAGS) & ~1u);
    }

    e = A_RES_B;
    u32 off = 32;
    for (s32 i = 0; i < RES_B_N; i++, e += RES_SIZE, off += 960) {
        if (mem_s32(e + RES_KEY) == -1)
            continue;
        if ((mem_u32(e + RES_FLAGS) & 1) == 0)
            continue;
        const u32 pool = mem_u32(A_POOL_B);
        mem_w32(e + RES_DATA, pool);
        if (i != 0)
            mem_w32(e + RES_DATA, pool + off);
        file_read(info, mem_u16(e + 2), mem_u32(e + RES_DATA));
        if (info[2] == 0)
            break;
        mem_w32(e + RES_FLAGS, mem_u32(e + RES_FLAGS) & ~1u);
    }

    e = A_RES_C;
    off = 0;
    for (s32 i = 0; i < RES_C_N; i++, e += RES_SIZE, off += 2096) {
        if (mem_s32(e + RES_KEY) == -1)
            continue;
        if ((mem_u32(e + RES_FLAGS) & 1) == 0)
            continue;
        const u32 pool = mem_u32(A_POOL_C);
        mem_w32(e + RES_DATA, pool);
        if (i != 0)
            mem_w32(e + RES_DATA, pool + off);
        file_read(info, mem_u16(e + 2), mem_u32(e + RES_DATA));
        if (info[2] == 0)
            break;
        mem_w32(e + RES_FLAGS, mem_u32(e + RES_FLAGS) & ~1u);
    }
}

}  // namespace nm
