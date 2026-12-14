// ovl_a's 2D image blitters (0x800DACD8-0x800DBE44): draw an image larger than TMEM as a grid of 64-texel-wide tiles
// (48 rows for 4-bit images, 24 for 8 / 16-bit), each loaded with ovla_800E1448 and drawn either as a G_TEXRECT or as
// a screen-space quad (G_MODIFYVTX on four pre-loaded vertices, then G_QUAD), scaled and optionally rotated. Called
// from the menu / story / edit overlays (ovl_b, ovl_c, ovl_d) and from ovl_a itself; nothing here touches match state.
// Static decomp from the asm, not yet run against a recording; nothing calls these yet.
#include "nm_ovla_02.h"

namespace nm {

namespace {

enum : u32 {
    // ovl_a data: a display list that does G_RDPPIPESYNC, G_VTX of 4 vertices from 0x800F3688 into slots 0-3,
    // G_MODIFYVTX(G_MWO_POINT_ZSCREEN) = 0 on each, G_ENDDL. The quad blitters G_DL to it (push) once per image,
    // then overwrite the four vertices' XY / ST per tile. The image's vertices start with s / t = 0 / 0x800 and
    // alpha 0xFF (top two) / 0x7F (bottom two); everything else zero.
    A_QUAD_VTX_DL = 0x000F3748,  // physical (segment 0) address of 0x800F3748
};

inline void dl_put(u32 at, u32 w0, u32 w1) {
    mem_w32(at, w0);
    mem_w32(at + 4, w1);
}

// max(v, 0) the way the original does it: v & (~v >> 31).
inline s32 clamp0(s32 v) { return v & (~v >> 31); }

// Pi / 1800 with pi as 3.14159 (double at 0x80103268): tenths of a degree to radians.
constexpr f64 kTenthDegToRad = 0x1.c986f6e7c9d81p-10;  // 0.0017453277777777778

}  // namespace

// N64 0x800DACD8: draws an image `cols` x `rows` texels (row stride `stride` texels, siz as ovla_800E1448) at screen
// (x, y) as G_TEXRECTs, unscaled horizontally (dsdx 1.0) and stretched vertically to `draw_h` lines
// (dtdy = (rows << 10) / draw_h in 5.10, the original traps on draw_h == 0). Tiles are 64 texels wide and 48 rows
// (siz 0) or 24 rows (otherwise). A negative x / y skips the off-screen texels (s / t start at -x / -y) but the
// row accumulator for the y position still starts at 0. Per tile: the load (56 bytes) of the tile grown by one
// texel up / left (clamped at 0) and clipped to cols - 1 / rows - 1, then G_TEXRECT tile 0 from (sx, y + acc * scale)
// to (min(sx + 64, x + cols - 1, 480), min(y + (acc + th) * scale, y + (rows - 1) * scale, 240)), G_RDPHALF_1 with
// the s / t origin (s * 32, t * 32 in 10.5) and G_RDPHALF_2 (dsdx 1.0, dtdy): 24 bytes.
void img_blit_texrect(u32 *dl, u32 img, s32 siz, s32 x, s32 y, s32 stride, s32 rows, s32 cols, s32 draw_h) {
    u32 cur = *dl;
    s32 th = 48;              // s3: tile rows
    const s32 tw = 64;        // s6: tile columns
    if (siz != 0) th = 24;
    s32 dtdy = (s32)((u32)rows << 10) / draw_h;                 // t5 (div; break on 0 / overflow)
    f32 scale = (f32)((1.0 / (f64)rows) * (f64)draw_h);         // f22: screen lines per texel row
    s32 t = 0;                                                  // s2
    if (y < 0) t = -y;
    f32 acc = 0.0f;                                             // f20: rows drawn so far (as float)
    if (t < rows) {
        s32 s_lim = cols - 1;      // fp
        s32 t_lim = rows - 1;      // s4
        s32 x_lim = x + cols - 1;  // s7
        const f32 x_max = 480.0f;  // f14
        do {
            s32 s, sx;  // s0 texel column, s1 screen x
            if (x < 0) {
                s = -x;
                sx = 0;
            } else {
                s = 0;
                sx = x;
            }
            if (s < cols) {
                f32 ft = (f32)t;                                    // f30
                u32 half2 = ((u32)dtdy & 0xFFFF) | 0x04000000;      // t1: dsdx 1.0, dtdy
                do {
                    s32 uls = clamp0(s - 1);
                    s32 lrs = s + tw;
                    f32 fs = (f32)s;                                // f24
                    if (s_lim < lrs) lrs = s_lim;
                    s32 ult = clamp0(t - 1);
                    s32 lrt = t + th;
                    if (t_lim < lrt) lrt = t_lim;
                    ovla_800E1448(&cur, img, siz, stride, rows, uls, ult, lrs, lrt);
                    s32 rx = sx + tw;
                    f32 ulx = (f32)sx;                              // f10
                    f32 fy = (f32)y;                                // f6
                    f32 off = acc * scale;
                    f32 uly = fy + off;                             // f12
                    if (x_lim < rx) rx = x_lim;
                    f32 lrx = (f32)rx;                              // f8
                    if (!(lrx <= x_max)) lrx = x_max;
                    f32 lo = (acc + (f32)th) * scale;
                    f32 hi = (f32)t_lim * scale;
                    f32 lry = fy + lo;                              // f4
                    f32 lry_max = fy + hi;
                    if (!(lry <= lry_max)) lry = lry_max;
                    if (!(lry <= 240.0f)) lry = 240.0f;
                    s += tw;
                    sx += tw;
                    f32 s32x = fs * 32.0f;
                    // G_TEXRECT: lrx / lry in 10.2, tile 0, ulx / uly.
                    dl_put(cur,
                           ((((u32)(s32)lrx << 2) & 0xFFF) << 12) | (((u32)(s32)lry << 2) & 0xFFF) | 0xE4000000,
                           ((((u32)(s32)ulx << 2) & 0xFFF) << 12) | (((u32)(s32)uly << 2) & 0xFFF));
                    f32 t32 = ft * 32.0f;
                    dl_put(cur + 8, 0xE1000000,                     // G_RDPHALF_1: s, t (10.5)
                           ((u32)(s32)s32x << 16) | ((u32)(s32)t32 & 0xFFFF));
                    dl_put(cur + 16, 0xF1000000, half2);            // G_RDPHALF_2: dsdx, dtdy
                    cur += 24;
                } while (s < cols);
            }
            t += th;
            acc = acc + (f32)th;
        } while (t < rows);
    }
    *dl = cur;
}

// N64 0x800DB0D0: rewrites vertices v..v+3 (already loaded, e.g. by A_QUAD_VTX_DL) as a screen rectangle and
// draws it: G_MODIFYVTX(G_MWO_POINT_XYSCREEN) v = (x0, y0), v+1 = (x1, y0), v+2 = (x0, y1), v+3 = (x1, y1)
// (pixels, written as 10.2 and masked to 14 bits), G_MODIFYVTX(G_MWO_POINT_ST) with (s0, t0), (s1, t0), (s0, t1),
// (s1, t1) (texels, as 10.5 masked to 11 bits), then G_QUAD as triangles (v, v+1, v+3) and (v, v+3, v+2): 72 bytes.
void vtx_quad_emit(u32 *dl, s32 v, s32 x0, s32 y0, s32 x1, s32 y1, s32 s0, s32 t0, s32 s1, s32 t1) {
    u32 cur = *dl;
    u32 i0 = (u32)v << 1;        // vertex indices are passed doubled
    u32 i1 = (u32)(v + 1) << 1;
    u32 i2 = (u32)(v + 2) << 1;
    u32 i3 = (u32)(v + 3) << 1;
    u32 ya = ((u32)y0 << 18) >> 16;
    u32 yb = ((u32)y1 << 18) >> 16;
    u32 xa = (u32)x0 << 18;
    u32 xb = (u32)x1 << 18;
    dl_put(cur, 0x02180000 | (i0 & 0xFFFF), ya | xa);
    dl_put(cur + 8, 0x02180000 | (i1 & 0xFFFF), ya | xb);
    dl_put(cur + 16, 0x02180000 | (i2 & 0xFFFF), yb | xa);
    dl_put(cur + 24, 0x02180000 | (i3 & 0xFFFF), yb | xb);
    u32 ta = ((u32)t0 << 21) >> 16;
    u32 tb = ((u32)t1 << 21) >> 16;
    u32 sa = (u32)s0 << 21;
    u32 sb = (u32)s1 << 21;
    dl_put(cur + 32, 0x02140000 | (i0 & 0xFFFF), ta | sa);
    dl_put(cur + 40, 0x02140000 | (i1 & 0xFFFF), ta | sb);
    dl_put(cur + 48, 0x02140000 | (i2 & 0xFFFF), tb | sa);
    dl_put(cur + 56, 0x02140000 | (i3 & 0xFFFF), tb | sb);
    dl_put(cur + 64, 0x07000000 | ((i0 & 0xFF) << 16) | ((i1 & 0xFF) << 8) | (i3 & 0xFF),  // G_QUAD
           ((i0 & 0xFF) << 16) | ((i3 & 0xFF) << 8) | (i2 & 0xFF));
    *dl = cur + 72;
}

// N64 0x800DB2A4: draws an image `cols` x `rows` texels (row stride `stride`, siz as ovla_800E1448) scaled to
// draw_w x draw_h pixels, centred on screen (cx, cy) and rotated by `angle` tenths of a degree (0: no rotation;
// sinf / cosf are only called when nonzero). Emits G_DL A_QUAD_VTX_DL once, then per tile (64 x 48, or 64 x 24 when
// siz != 0; the loops run s = 0..cols and t = 0..rows inclusive, so the last tile in each direction can be empty):
// G_RDPPIPESYNC, the tile load (grown by one texel up / left, clipped to cols / rows, not cols - 1 / rows - 1), the
// corners relative to the centre ((s * xs - w / 2, t * ys - h / 2) to (min(s_next * xs, w) - w / 2, ...)), then
// the four vertices' XY (in 10.2) and ST (s .. min(s + 63, cols - 1), t .. min(t + th - 1, rows - 1)) and
// G_QUAD (0, 1, 3) (0, 3, 2): 72 bytes. Rotated, X = cx + 1.5 * (x cos + y sin), Y = cy + (y cos - x sin): the
// 1.5 widens x only in the rotated path (an aspect correction, a guess). No off-screen culling.
void img_draw_rotated(u32 *dl, u32 img, s32 siz, s32 cx, s32 cy, s32 cols, s32 rows, s32 draw_w, s32 draw_h,
                      s32 stride, s32 angle) {
    u32 cur = *dl;
    f32 sn = 0.0f, cs = 0.0f;  // f28 / f26: left unset by the original when angle == 0 (then never read)
    if (angle != 0) {
        f32 r = (f32)((f64)angle * kTenthDegToRad);
        sn = sinf_n64(r);
        cs = cosf_n64(r);
    }
    f32 ys = (f32)((f64)draw_h / (f64)rows);  // t6
    f32 xs = (f32)((f64)draw_w / (f64)cols);  // t5
    s32 th = 48;                              // fp
    if (siz != 0) th = 24;
    const s32 tw = 64;                        // t4
    dl_put(cur, 0xDE000000, A_QUAD_VTX_DL);   // G_DL (push)
    cur += 8;
    if (rows >= 0) {
        const f32 k4 = 4.0f;    // f24: pixels to 10.2
        const f32 k15 = 1.5f;   // f30
        s32 t = 0;              // s2
        do {
            if (cols >= 0) {
                s32 s = 0;                              // s1
                s32 t_end = t + th;                     // t3
                u32 t_lo = ((u32)t << 21) >> 16;        // s5
                do {
                    s32 uls = clamp0(s - 1);
                    s32 ult = clamp0(t - 1);
                    s32 lrs = s + tw;
                    if (cols < lrs) lrs = cols;
                    s32 lrt = t + th;
                    if (rows < lrt) lrt = rows;
                    s32 s_next = s + tw;                // s0
                    s32 s_hi = s_next - 1;              // s3
                    if (cols - 1 < s_hi) s_hi = cols - 1;
                    s32 t_hi = t_end - 1;               // s4
                    if (rows - 1 < t_hi) t_hi = rows - 1;
                    dl_put(cur, 0xE7000000, 0);         // G_RDPPIPESYNC
                    cur += 8;
                    ovla_800E1448(&cur, img, siz, stride, rows, uls, ult, lrs, lrt);
                    f32 x1 = (f32)s_next * xs;          // f18
                    f32 xa = (f32)s * xs;
                    f32 fw = (f32)draw_w;               // f10
                    f32 half_w = (f32)(draw_w / 2);     // f16
                    f32 ya_ = (f32)t * ys;
                    f32 x0 = xa - half_w;               // f4
                    f32 half_h = (f32)(draw_h / 2);     // f8
                    f32 y0 = ya_ - half_h;              // f6
                    if (!(x1 <= fw)) x1 = fw;
                    f32 y1 = (f32)t_end * ys;           // f0
                    f32 fh = (f32)draw_h;
                    x1 = x1 - half_w;                   // f16
                    if (!(y1 <= fh)) y1 = fh;
                    y1 = y1 - half_h;                   // f22
                    if (angle == 0) {
                        f32 fcy = (f32)cy;
                        f32 Y0 = (fcy + y0) * k4;
                        f32 fcx = (f32)cx;
                        f32 X0 = (fcx + x0) * k4;
                        f32 X1 = (fcx + x1) * k4;
                        f32 Y1 = (fcy + y1) * k4;
                        u32 ya = (u32)(s32)Y0 & 0xFFFF;
                        u32 xa16 = (u32)(s32)X0 << 16;
                        u32 xb16 = (u32)(s32)X1 << 16;
                        u32 yb = (u32)(s32)Y1 & 0xFFFF;
                        dl_put(cur, 0x02180000, ya | xa16);           // G_MODIFYVTX XYSCREEN v0 (x0, y0)
                        dl_put(cur + 8, 0x02180002, ya | xb16);       // v1 (x1, y0)
                        dl_put(cur + 16, 0x02180004, yb | xa16);      // v2 (x0, y1)
                        dl_put(cur + 24, 0x02180006, yb | xb16);      // v3 (x1, y1)
                    } else {
                        f32 x0c = x0 * cs;
                        f32 y0s = y0 * sn;
                        f32 x1c = x1 * cs;
                        f32 y1s = y1 * sn;
                        f32 y0c = y0 * cs;
                        f32 X0 = x0c + y0s;
                        f32 X1 = x1c + y0s;
                        f32 x0s = x0 * sn;
                        f32 X2 = x0c + y1s;
                        f32 X3 = x1c + y1s;
                        f32 x1s = x1 * sn;
                        f32 Y0 = y0c - x0s;
                        f32 Y1 = y0c - x1s;
                        f32 fcy = (f32)cy;
                        f32 y1c = y1 * cs;
                        Y0 = fcy + Y0;
                        Y1 = fcy + Y1;
                        X0 = X0 * k15;
                        f32 Y2 = y1c - x0s;
                        f32 Y3 = y1c - x1s;
                        X1 = X1 * k15;
                        f32 fcx = (f32)cx;
                        X0 = fcx + X0;
                        X1 = fcx + X1;
                        X2 = X2 * k15;
                        Y2 = fcy + Y2;
                        Y3 = fcy + Y3;
                        X3 = X3 * k15;
                        X2 = fcx + X2;
                        X3 = fcx + X3;
                        f32 qy0 = Y0 * k4, qx0 = X0 * k4;
                        dl_put(cur, 0x02180000, ((u32)(s32)qy0 & 0xFFFF) | ((u32)(s32)qx0 << 16));  // v0
                        f32 qy1 = Y1 * k4, qx1 = X1 * k4;
                        dl_put(cur + 8, 0x02180002, ((u32)(s32)qy1 & 0xFFFF) | ((u32)(s32)qx1 << 16));  // v1
                        f32 qy2 = Y2 * k4, qx2 = X2 * k4;
                        dl_put(cur + 16, 0x02180004, ((u32)(s32)qy2 & 0xFFFF) | ((u32)(s32)qx2 << 16));  // v2
                        f32 qy3 = Y3 * k4, qx3 = X3 * k4;
                        dl_put(cur + 24, 0x02180006, ((u32)(s32)qy3 & 0xFFFF) | ((u32)(s32)qx3 << 16));  // v3
                    }
                    u32 t_hi_lo = ((u32)t_hi << 21) >> 16;
                    dl_put(cur + 32, 0x02140000, t_lo | ((u32)s << 21));         // G_MODIFYVTX ST v0 (s, t)
                    dl_put(cur + 40, 0x02140002, t_lo | ((u32)s_hi << 21));      // v1 (s_hi, t)
                    dl_put(cur + 48, 0x02140004, t_hi_lo | ((u32)s << 21));      // v2 (s, t_hi)
                    dl_put(cur + 56, 0x02140006, t_hi_lo | ((u32)s_hi << 21));   // v3 (s_hi, t_hi)
                    dl_put(cur + 64, 0x07000206, 0x00000604);                    // G_QUAD (0,1,3) (0,3,2)
                    cur += 72;
                    s += tw;
                } while (!(cols < s));
            }
            t += th;
        } while (!(rows < t));
    }
    *dl = cur;
}

// N64 0x800DB9E8: draws an image `cols` x `rows` texels (row stride `stride`, siz as ovla_800E1448) scaled to
// draw_w x draw_h pixels with its top-left at screen (x, y), unrotated, as screen-space quads. Emits G_DL
// A_QUAD_VTX_DL once, then per tile (64 x 48, or 64 x 24 when siz != 0; s = 0..cols and t = 0..rows inclusive):
// screen corners (x + s * xs, y + t * ys) to (min(x + s_next * xs, x + draw_w), min(y + t_end * ys, y + draw_h));
// a tile wholly left of / above 0, wholly at or right of 480 / below 240, or of zero width or height is skipped.
// Otherwise G_RDPPIPESYNC, the tile load (grown by one texel up / left, clipped to cols - 1 / rows - 1) and
// vtx_quad_emit on vertices 0-3 with ST s .. min(s + 63, cols - 1), t .. min(t + th - 1, rows - 1).
void img_draw_scaled(u32 *dl, u32 img, s32 siz, s32 x, s32 y, s32 cols, s32 rows, s32 draw_w, s32 draw_h,
                     s32 stride) {
    f32 ys = (f32)((f64)draw_h / (f64)rows);  // sp+84
    f32 xs = (f32)((f64)draw_w / (f64)cols);  // f30
    u32 cur = *dl;
    s32 th = 48;                              // s7
    const s32 tw = 64;                        // fp
    if (siz != 0) th = 24;
    dl_put(cur, 0xDE000000, A_QUAD_VTX_DL);   // G_DL (push)
    cur += 8;
    if (rows >= 0) {
        s32 s_last = cols - 1;  // s5
        s32 t_last = rows - 1;  // s4
        const f32 zero = 0.0f;  // f28
        s32 t = 0;              // s1
        do {
            if (cols >= 0) {
                s32 s = 0;               // s0
                s32 t_end = t + th;      // s6
                do {
                    s32 uls = clamp0(s - 1);   // t1
                    s32 ult = clamp0(t - 1);   // t0
                    s32 lrs = s + tw;          // t3
                    if (s_last < lrs) lrs = s_last;
                    s32 lrt = t + th;          // t2
                    if (t_last < lrt) lrt = t_last;
                    s32 s_next = s + tw;       // v1
                    s32 s_hi = s_next - 1;     // s3
                    if (s_last < s_hi) s_hi = s_last;
                    s32 t_hi = t_end - 1;      // s2
                    if (t_last < t_hi) t_hi = t_last;
                    f32 dx1 = (f32)s_next * xs;
                    f32 dx0 = (f32)s * xs;
                    f32 fx = (f32)x;
                    f32 x1 = fx + dx1;                  // f22
                    f32 dy0 = (f32)t * ys;
                    f32 x0 = fx + dx0;                  // f26
                    f32 x_lim = (f32)(x + draw_w);
                    f32 fy = (f32)y;
                    f32 y0 = fy + dy0;                  // f24
                    if (!(x1 <= x_lim)) x1 = x_lim;
                    f32 y1 = fy + (f32)t_end * ys;      // f20
                    f32 y_lim = (f32)(y + draw_h);
                    if (!(y1 <= y_lim)) y1 = y_lim;
                    bool skip = ((x0 < zero) & (x1 < zero)) || ((y0 < zero) & (y1 < zero)) ||
                                ((480.0f <= x0) & (480.0f <= x1)) || ((240.0f <= y0) & (240.0f <= y1)) ||
                                ((x0 == x1) | (y0 == y1));
                    if (!skip) {
                        dl_put(cur, 0xE7000000, 0);     // G_RDPPIPESYNC
                        cur += 8;
                        ovla_800E1448(&cur, img, siz, stride, rows, uls, ult, lrs, lrt);
                        vtx_quad_emit(&cur, 0, (s32)x0, (s32)y0, (s32)x1, (s32)y1, s, t, s_hi, t_hi);
                    }
                    s += tw;
                } while (!(cols < s));
            }
            t += th;
        } while (!(rows < t));
    }
    *dl = cur;
}

}  // namespace nm
