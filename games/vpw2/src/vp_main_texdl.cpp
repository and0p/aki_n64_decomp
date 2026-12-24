// vp_main_texdl.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_texdl.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// File-local helpers (No Mercy's nm_main_texdl.cpp keeps these in an anonymous namespace; no N64 address of their own).
// One 64-bit display-list command: two words at `at`.
static inline void dl_put(u32 at, u32 w0, u32 w1) {
    mem_w32(at, w0);
    mem_w32(at + 4, w1);
}

// Unsigned minimum as the original's sltu / branch pairs do it: `limit` when (u32)limit < (u32)a.
static inline s32 min_u(s32 a, s32 limit) { return ((u32)limit < (u32)a) ? limit : a; }

// max(v, 0) the way the original does it: v & (~v >> 31) (nor / sra / and).
static inline s32 clamp0(s32 v) { return v & (~v >> 31); }

// N64 0x8000F22C: writes a texture of `width` texels (format `fmt`, size `siz`: 0 4-bit, 1 8-bit, 2 16-bit; any
// other value emits no loads) into the list at *dl as a grid of block_w x block_h tiles covering texels
// [s_start, s_end) x [t_start, t_end), drawn at screen (x, y). Per tile, when siz is 0-2, seven load commands
// (56 bytes): G_SETTIMG (4-bit: width / 2 as 8-bit texels), G_SETTILE load tile 7, G_RDPLOADSYNC, G_LOADTILE of
// the tile grown by one texel on each side (from 0 at least, to s_end - 1 / t_end - 1 at most, unsigned),
// G_RDPPIPESYNC, G_SETTILE tile 0, G_SETTILESIZE. Then G_TEXRECT clipped to 480 x 240, G_RDPHALF_1 with the tile's
// s / t origin ((s - 0.5) * 32, (t - 0.5) * 32 in 10.5) and G_RDPHALF_2 (dsdx = dtdy = 1.0): 24 bytes.
// No Mercy: dl_textured_rect (0x8000F3B0). No difference found (the 0.5 double is at 0x8004AA30 here).
// - `tex` has 0x80000000 subtracted (callers pass it with 0x80000000 added); `height` (stack +132) is not read.
// - x (stack +160) is the row start column, y (stack +164) the first row's screen line, both trunc.w.s.
void dl_textured_rect(u32 *dl, u32 tex, s32 fmt, s32 siz, s32 width, s32 height, s32 block_w, s32 block_h,
                      s32 s_start, s32 t_start, s32 s_end, s32 t_end, f32 x, f32 y) {
    (void)height;
    u32 cur = *dl;
    s32 t = t_start;
    s32 sy = (s32)y;  // trunc.w.s
    if (t < t_end) {
        const s32 s_lim = s_end - 1;           // sp+20
        const s32 t_lim = t_end - 1;           // sp+28
        const u32 half = (u32)width >> 1;      // sp+36 (srl)
        const u32 fmt_bits = (u32)(fmt & 7) << 21;
        do {
            s32 s = s_start;
            s32 sx = (s32)x;  // trunc.w.s, reset every row
            if (s < s_end) {
                const u32 timg_4b = 0xFD080000u | fmt_bits | ((half - 1) & 0xFFF);  // sp+44: G_SETTIMG 8b
                const u32 width_m1 = (u32)(width - 1) & 0xFFF;                     // sp+52
                const u32 timg_8b = 0xFD080000u | fmt_bits | width_m1;              // sp+60: G_SETTIMG 8b
                const u32 img = tex - 0x80000000u;
                const f32 t_org = (f32)((f64)(f32)t - 0.5);  // 0.5: the double at 0x8004AA30
                const s32 sy_lim = sy + (t_end - t);         // sp+68
                do {
                    const s32 ul_s = clamp0(s - 1);
                    const s32 lr_s = min_u(s + block_w, s_lim);
                    const f32 s_org = (f32)((f64)(f32)s - 0.5);
                    const s32 ul_t = clamp0(t - 1);
                    const s32 lr_t = min_u(t + block_h, t_lim);
                    if (siz == 1) {
                        // 8-bit: one 64-bit TMEM line per 8 texels.
                        const u32 line = (u32)((((lr_s - ul_s) + 8) >> 3) & 0x1FF) << 9;
                        const u32 settile = 0xF5080000u | fmt_bits | line;
                        const u32 ul = ((((u32)ul_s << 2) & 0xFFF) << 12) | (((u32)ul_t << 2) & 0xFFF);
                        const u32 lr = ((((u32)lr_s << 2) & 0xFFF) << 12) | (((u32)lr_t << 2) & 0xFFF);
                        dl_put(cur, timg_8b, img);                              // G_SETTIMG
                        dl_put(cur + 8, settile, 0x07080200);                   // G_SETTILE tile 7
                        dl_put(cur + 16, 0xE6000000, 0);                        // G_RDPLOADSYNC
                        dl_put(cur + 24, 0xF4000000u | ul, 0x07000000u | lr);   // G_LOADTILE tile 7
                        dl_put(cur + 32, 0xE7000000, 0);                        // G_RDPPIPESYNC
                        dl_put(cur + 40, settile, 0x00080200);                  // G_SETTILE tile 0
                        dl_put(cur + 48, 0xF2000000u | ul, lr);                 // G_SETTILESIZE tile 0
                        cur += 56;
                    } else if (siz == 0) {
                        // 4-bit: loaded as 8-bit texels of half the width (s coordinates * 2 in 10.2).
                        const u32 line = (u32)((((((lr_s - ul_s) + 1) >> 1) + 7) >> 3) & 0x1FF) << 9;
                        const u32 ul_t2 = ((u32)ul_t << 2) & 0xFFF;
                        const u32 lr_t2 = ((u32)lr_t << 2) & 0xFFF;
                        dl_put(cur, timg_4b, img);                                           // G_SETTIMG
                        dl_put(cur + 8, 0xF5080000u | fmt_bits | line, 0x07080200);           // G_SETTILE tile 7
                        dl_put(cur + 16, 0xE6000000, 0);                                     // G_RDPLOADSYNC
                        dl_put(cur + 24, 0xF4000000u | ((((u32)ul_s << 1) & 0xFFF) << 12) | ul_t2,
                               0x07000000u | ((((u32)lr_s << 1) & 0xFFF) << 12) | lr_t2);    // G_LOADTILE tile 7
                        dl_put(cur + 32, 0xE7000000, 0);                                     // G_RDPPIPESYNC
                        dl_put(cur + 40, 0xF5000000u | fmt_bits | line, 0x00080200);          // G_SETTILE tile 0 4b
                        dl_put(cur + 48, 0xF2000000u | ((((u32)ul_s << 2) & 0xFFF) << 12) | ul_t2,
                               ((((u32)lr_s << 2) & 0xFFF) << 12) | lr_t2);                  // G_SETTILESIZE
                        cur += 56;
                    } else if (siz == 2) {
                        // 16-bit: one line per 4 texels.
                        const u32 line = (u32)(((((lr_s - ul_s) << 1) + 9) >> 3) & 0x1FF) << 9;
                        const u32 settile = 0xF5100000u | fmt_bits | line;
                        const u32 ul = ((((u32)ul_s << 2) & 0xFFF) << 12) | (((u32)ul_t << 2) & 0xFFF);
                        const u32 lr = ((((u32)lr_s << 2) & 0xFFF) << 12) | (((u32)lr_t << 2) & 0xFFF);
                        dl_put(cur, 0xFD100000u | width_m1 | fmt_bits, img);    // G_SETTIMG 16b
                        dl_put(cur + 8, settile, 0x07080200);                   // G_SETTILE tile 7
                        dl_put(cur + 16, 0xE6000000, 0);                        // G_RDPLOADSYNC
                        dl_put(cur + 24, 0xF4000000u | ul, 0x07000000u | lr);   // G_LOADTILE tile 7
                        dl_put(cur + 32, 0xE7000000, 0);                        // G_RDPPIPESYNC
                        dl_put(cur + 40, settile, 0x00080200);                  // G_SETTILE tile 0
                        dl_put(cur + 48, 0xF2000000u | ul, lr);                 // G_SETTILESIZE tile 0
                        cur += 56;
                    }
                    // The rectangle: right / bottom edge clipped (unsigned) to the texels left, then (signed) to
                    // the screen.
                    s32 lrx = min_u(sx + block_w, sx + (s_end - s));
                    if (!(lrx < 481)) lrx = 480;
                    s32 lry = min_u(sy + block_h, sy_lim);
                    if (!(lry < 241)) lry = 240;
                    dl_put(cur, 0xE4000000u | ((((u32)lrx << 2) & 0xFFF) << 12) | (((u32)lry << 2) & 0xFFF),
                           ((((u32)sx << 2) & 0xFFF) << 12) | (((u32)sy << 2) & 0xFFF));  // G_TEXRECT tile 0
                    const s32 s_fix = (s32)(s_org * 32.0f);  // mul.s, trunc.w.s
                    const s32 t_fix = (s32)(t_org * 32.0f);
                    dl_put(cur + 8, 0xE1000000, ((u32)s_fix << 16) | ((u32)t_fix & 0xFFFF));  // G_RDPHALF_1: s, t
                    dl_put(cur + 16, 0xF1000000, 0x04000400);                                // G_RDPHALF_2: 1.0, 1.0
                    cur += 24;
                    s += block_w;
                    sx += block_w;
                } while (s < s_end);
            }
            t += block_h;
            sy += block_h;
        } while (t < t_end);
    }
    *dl = cur;
}

// N64 0x8000F7C0: loads archive file `file` (a texture) into the buffer at dst +0 and file `palette` into the
// buffer at dst +4, each only when its id (low 16 bits) is nonzero. For each: file_lookup for its unpacked size
// (record +8); an existing buffer is kept when the size is below 2057 (texture) / 33 (palette), else freed and
// cleared; a missing buffer is allocated at max(size, 2056) / max(size, 32) bytes; then file_read into it.
// No Mercy: tex_pair_load (0x8000F944). No difference found (the lookups use two stack records, sp+16 / sp+32,
// where No Mercy's decomp reuses one; same effect).
void tex_pair_load(u32 dst, s16 file, s16 palette) {
    u32 rec_tex[4];  // sp+16
    u32 rec_pal[4];  // sp+32
    u32 info[4];     // sp+48
    if ((u16)file != 0) {
        file_lookup(rec_tex, (u16)file);
        if (mem_u32(dst) != 0) {
            if ((s32)rec_tex[2] < 2057) goto read_tex;
            heap_free(mem_u32(dst));
            mem_w32(dst, 0);
        }
        if ((s32)rec_tex[2] < 2056) rec_tex[2] = 2056;
        mem_w32(dst, heap_alloc(rec_tex[2]));
    read_tex:
        file_read(info, (u16)file, mem_u32(dst));
    }
    if ((u16)palette != 0) {
        file_lookup(rec_pal, (u16)palette);
        if (mem_u32(dst + 4) != 0) {
            if ((s32)rec_pal[2] < 33) goto read_pal;
            heap_free(mem_u32(dst + 4));
            mem_w32(dst + 4, 0);
        }
        if ((s32)rec_pal[2] < 32) rec_pal[2] = 32;
        mem_w32(dst + 4, heap_alloc(rec_pal[2]));
    read_pal:
        file_read(info, (u16)palette, mem_u32(dst + 4));
    }
}

// N64 0x8000F8D0: builds the display list of a HUD image node: the paletted image `glyph` (a texture / palette pair
// filled by tex_pair_load: texture byte 0 width - 1, byte 1 height - 1, byte 2 format 1 = 8-bit CI else 4-bit
// CI, texels at +8) drawn at screen (x, y).
// No Mercy: hud_image_build (0x8000FA54). No difference found.
// - First time (node +16 zero): allocate the list: 2560 bytes for a glyph with x == 0.0 (compared as doubles),
//   else (u32)x * 8 bytes; give the node a display record, add it to the draw list, set +25.
// - No glyph: the list is just G_ENDDL.
// - Else: render mode, combiner, 1-cycle, point filtering, no perspective correction; the palette loaded to TMEM
//   0x100 (16 colours for 4-bit, 256 for 8-bit); dl_textured_rect in 64 x 32 (4-bit) or 32 x 32 (8-bit) tiles;
//   pipe sync, perspective correction and bilinear filtering back on; G_ENDDL.
void hud_image_build(u32 node, u32 glyph, f32 x, f32 y) {
    if (mem_u32(node + 16) == 0) {  // node display list
        u32 size;
        if (glyph != 0 && (f64)x == 0.0) {
            size = 2560;
        } else if (2147483648.0f <= x) {
            size = ((u32)(s32)(x - 2147483648.0f) | 0x80000000u) << 3;  // cvt to unsigned, as the compiler does it
        } else {
            size = (u32)(s32)x << 3;  // trunc.w.s
        }
        mem_w32(node + 16, heap_alloc(size));
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        mem_w8(node + 25, 1);  // built
    }
    u32 cur = mem_u32(node + 16);  // sp+56
    if (glyph != 0) {
        dl_put(cur, 0xE200001C, 0x0F0A7008);       // G_SETOTHERMODE_L: render mode
        dl_put(cur + 8, 0xFCFFFFFF, 0xFFFCF279);   // G_SETCOMBINE
        dl_put(cur + 16, 0xE3000A01, 0);           // G_SETOTHERMODE_H: G_CYC_1CYCLE
        dl_put(cur + 24, 0xE3001201, 0);           // G_SETOTHERMODE_H: G_TF_POINT
        dl_put(cur + 32, 0xE3000C00, 0);           // G_SETOTHERMODE_H: G_TP_NONE
        const bool ci8 = mem_u8(mem_u32(glyph) + 2) == 1;
        mem_w32(cur + 40, 0xFD100000);             // G_SETTIMG 16b: the palette
        const u32 pal = mem_u32(glyph + 4);
        mem_w32(cur + 48, 0xE8000000);             // G_RDPTILESYNC
        mem_w32(cur + 60, 0x07000000);
        mem_w32(cur + 64, 0xE6000000);             // G_RDPLOADSYNC
        mem_w32(cur + 72, 0xF0000000);             // G_LOADTLUT
        mem_w32(cur + 80, 0xE7000000);             // G_RDPPIPESYNC
        mem_w32(cur + 52, 0);
        mem_w32(cur + 56, 0xF5000100);             // G_SETTILE tile 7, TMEM 0x100
        mem_w32(cur + 68, 0);
        mem_w32(cur + 76, ci8 ? 0x073FC000u : 0x0703C000u);  // G_LOADTLUT: 256 / 16 colours
        mem_w32(cur + 84, 0);
        mem_w32(cur + 44, pal - 0x80000000u);
        cur += 88;
        const u32 tex = mem_u32(glyph);
        const s32 w = mem_u8(mem_u32(glyph) + 0) + 1;
        const s32 h = mem_u8(mem_u32(glyph) + 1) + 1;
        dl_textured_rect(&cur, tex + 0x80000008u, 2, ci8 ? 1 : 0, w, h, ci8 ? 32 : 64, 32, 0, 0, w, h, x, y);
        dl_put(cur, 0xE7000000, 0);            // G_RDPPIPESYNC
        dl_put(cur + 8, 0xE3000C00, 0x80000);  // G_SETOTHERMODE_H: G_TP_PERSP
        dl_put(cur + 16, 0xE3001201, 0x2000);  // G_SETOTHERMODE_H: G_TF_BILERP
        cur += 24;
    }
    dl_put(cur, 0xDF000000, 0);  // G_ENDDL
}

// N64 0x8000FCC8: builds the full-screen fade quad of `node` in colour (r, g, b, alpha) (each the low byte; alpha
// is the stack argument, read as the byte at +59). The first time (node +16 zero) it allocates 768 bytes,
// gives the node a display record, adds it to the draw list, sets the display record's (node +20) f32 +36 to
// -60000.0f (0xC76A6000) and sets +25. The list: pipe sync, G_SETPRIMCOLOR, render mode, primitive-colour
// combiner, 1-cycle, then 60 G_FILLRECTs of 4 lines each covering (0, 0)-(479, 240), pipe sync, G_ENDDL.
// No Mercy: fade_quad_build (0x8000FE4C). No difference found.
void fade_quad_build(u32 node, s32 r, s32 g, s32 b, s32 alpha) {
    const u32 cr = (u32)r & 0xFF, cg = (u32)g & 0xFF, cb = (u32)b & 0xFF, ca = (u32)alpha & 0xFF;
    if (mem_u32(node + 16) == 0) {  // node display list
        mem_w32(node + 16, heap_alloc(768));
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        mem_wf32(mem_u32(node + 20) + 36, -60000.0f);  // display record depth (0xC76A6000)
        mem_w8(node + 25, 1);  // built
    }
    u32 cur = mem_u32(node + 16);
    dl_put(cur, 0xE7000000, 0);                                             // G_RDPPIPESYNC
    dl_put(cur + 8, 0xFA000000, (cr << 24) | (cg << 16) | (cb << 8) | ca);  // G_SETPRIMCOLOR
    dl_put(cur + 16, 0xE200001C, 0x00504240);                               // G_SETOTHERMODE_L: render mode
    dl_put(cur + 24, 0xFCFFFFFF, 0xFFFDF6FB);                               // G_SETCOMBINE: primitive colour
    dl_put(cur + 32, 0xE3000A01, 0);                                        // G_SETOTHERMODE_H: G_CYC_1CYCLE
    cur += 40;
    for (u32 i = 0; i < 60; i++) {
        // G_FILLRECT: lrx 479 (0x77C), lry (i + 1) * 4; ulx 0, uly i * 4 (10.2).
        dl_put(cur, 0xF677C000u | (((i + 1) << 4) & 0xFF0), (i << 4) & 0xFF0);
        cur += 8;
    }
    dl_put(cur, 0xE7000000, 0);      // G_RDPPIPESYNC
    dl_put(cur + 8, 0xDF000000, 0);  // G_ENDDL
}

// N64 0x8000FE60: frees a node's vertex buffer (+12) and display list (+16), clearing each that was set.
// No Mercy: node_free_buffers (0x8000FFE4). No difference found.
void node_free_buffers(u32 node) {
    if (mem_u32(node + 12) != 0) {
        heap_free(mem_u32(node + 12));
        mem_w32(node + 12, 0);
    }
    if (mem_u32(node + 16) != 0) {
        heap_free(mem_u32(node + 16));
        mem_w32(node + 16, 0);
    }
}

// N64 0x8000FEB0: frees a 52-byte sprite / part record in use (+0 nonzero; +0 cleared).
// No Mercy: sprite_free (0x80010034). No difference found.
// - +16 (one block holding the buffers) set: free it, clear +16, +20, +24, +28.
// - Else +20, +24, +28 in turn: each set one is freed unless they came from a pool
//   (+48), then cleared.
// - Then the texture (+32) and palette (+36) are freed and cleared when set.
void sprite_free(u32 sprite) {
    if (mem_u8(sprite + 0) == 0) return;
    mem_w8(sprite + 0, 0);
    if (mem_u32(sprite + 16) != 0) {
        heap_free(mem_u32(sprite + 16));
        mem_w32(sprite + 16, 0);
        mem_w32(sprite + 20, 0);
        mem_w32(sprite + 24, 0);
        mem_w32(sprite + 28, 0);
    } else {
        const u32 offs[3] = {20, 24, 28};  // vertex buffer, display list A, display list B
        for (u32 k = 0; k < 3; k++) {
            if (mem_u32(sprite + offs[k]) == 0) continue;
            if (mem_u32(sprite + 48) == 0) heap_free(mem_u32(sprite + offs[k]));
            mem_w32(sprite + offs[k], 0);
        }
    }
    if (mem_u32(sprite + 32) != 0) {
        heap_free(mem_u32(sprite + 32));
        mem_w32(sprite + 32, 0);
    }
    if (mem_u32(sprite + 36) != 0) {
        heap_free(mem_u32(sprite + 36));
        mem_w32(sprite + 36, 0);
    }
}

// N64 0x8000FF9C: frees and clears the two pointers of a texture / palette pair (+0, +4) when set.
// No Mercy: ptr_pair_free (0x80010120). No difference found.
void ptr_pair_free(u32 pair) {
    if (mem_u32(pair) != 0) {
        heap_free(mem_u32(pair));
        mem_w32(pair, 0);
    }
    if (mem_u32(pair + 4) != 0) {
        heap_free(mem_u32(pair + 4));
        mem_w32(pair + 4, 0);
    }
}

// N64 0x8000FFEC: mirrors a texture left-right in place. Header: byte 2 format (1 = 8-bit, else 4-bit), byte 6
// log2 of the width in texels, byte 7 log2 of the height; texels at +8. Each row is reversed into a heap buffer of
// 1 << byte6 bytes (4-bit rows are half that in bytes, each byte's nibbles swapped) and copied back; the buffer is
// freed after.
// No Mercy: tex_mirror_x (0x80010170). No difference found.
void tex_mirror_x(u32 tex) {
    const u32 width = 1u << (mem_u8(tex + 6) & 31);  // sllv: shift amount mod 32
    const u32 rows = 1u << (mem_u8(tex + 7) & 31);
    const u32 tmp = heap_alloc(width);
    const u32 texels = tex + 8;
    if (mem_u8(tex + 2) != 1) {
        const u32 row_bytes = width >> 1;
        for (u32 row = 0; row < rows; row++) {
            for (u32 i = 0; i < row_bytes; i++) {
                const u32 v = mem_u8(texels + row * row_bytes + i);
                mem_w8(tmp + (row_bytes - (i + 1)), (u8)((v >> 4) | (v << 4)));
            }
            for (u32 i = 0; i < row_bytes; i++) mem_w8(texels + row * row_bytes + i, mem_u8(tmp + i));
        }
    } else {
        u32 base = 0;
        for (u32 row = 0; row < rows; row++) {
            for (u32 i = 0; i < width; i++) mem_w8(tmp + (width - (i + 1)), mem_u8(texels + base + i));
            for (u32 i = 0; i < width; i++) mem_w8(texels + base + i, mem_u8(tmp + i));
            base += width;
        }
    }
    heap_free(tmp);
}

// N64 0x80010190: loads `count` mesh parts into the 52-byte records at `parts` and returns one display list (heap,
// count * 16 + 64 bytes) drawing them.
// No Mercy: scenery_object (0x80010314). The combiner does not depend on the first part's +6 flag here: it is
// always 0xFC15FE2B (one-cycle) / 0xFC15FEA3 (two-cycle), chosen only by the u16 at 0x8003FDB2.
// - Per part: mesh_part_load with the s16 id at `files`; for a nonzero u16 p at `palettes`, texture_load_bind_shared(part,
//   p + 1, p) (texture and palette, No Mercy texture_load_bind_shared) then material_dl_build(part, 1).
// - The list: render mode; combiner and cycle type by 0x8003FDB2 (two-cycle when set).
// - Per part with a palette and a positive s8 +1: G_VTX of its vertex buffer (+20) when set (count +2, base +3),
//   and G_DL to +24, or to +28 when +24 is zero; G_ENDDL. Parts without a palette are loaded but not drawn.
u32 scenery_object(u32 parts, u32 files, u32 palettes, s16 count) {
    const u32 n = (u32)(s32)count;  // sltu loop bound
    const u32 dl = heap_alloc(((u32)(s32)count << 4) + 64);
    for (u32 i = 0; i < n; i++) {
        const u32 part = parts + 52 * i;
        mesh_part_load(part, mem_s16(files + 2 * i));
        const u32 p = mem_u16(palettes + 2 * i);
        if (p != 0) {
            // The asm passes both ids sign-extended from 16 bits; the declaration takes u16.
            texture_load_bind_shared(part, (u16)(p + 1), (u16)p);
            material_dl_build(part, 1);
        }
    }
    dl_put(dl, 0xE200001C, 0x0F0A7008);  // G_SETOTHERMODE_L: render mode
    if (mem_u16(0x8003FDB2) == 0) {      // lights tinted flag (No Mercy A_LIGHT_TINTED / A_RENDER_2CYCLE)
        dl_put(dl + 8, 0xFC15FE2B, 0xFFFFF3F9);   // G_SETCOMBINE (w1 -3079)
        dl_put(dl + 16, 0xE3000A01, 0);           // G_SETOTHERMODE_H: G_CYC_1CYCLE
    } else {
        dl_put(dl + 8, 0xFC15FEA3, 0xF00FF23F);   // G_SETCOMBINE
        dl_put(dl + 16, 0xE3000A01, 0x00100000);  // G_SETOTHERMODE_H: G_CYC_2CYCLE
    }
    u32 cur = dl + 24;
    const u32 n2 = (u32)(s32)count;
    for (u32 i = 0; i < n2; i++) {
        const u32 part = parts + 52 * i;
        if (mem_u16(palettes + 2 * i) == 0) continue;
        if (mem_s8(part + 1) <= 0) continue;  // triangle count
        if (mem_u32(part + 20) != 0) {        // vertex buffer
            const s32 nv = mem_s8(part + 2);
            const s32 base = mem_s8(part + 3);
            // G_VTX: n = +2 (u8), end index (+3 + +2) & 0x7F, times 2.
            mem_w32(cur, 0x01000000u | (((u32)nv & 0xFF) << 12) | ((u32)((base + nv) & 0x7F) << 1));
            cur += 8;
            mem_w32(cur - 4, virt_to_phys(mem_u32(part + 20)));
        }
        u32 sub;
        if (mem_u32(part + 24) != 0) {
            sub = mem_u32(part + 24);
        } else if (mem_u32(part + 28) != 0) {
            sub = mem_u32(part + 28);
        } else {
            continue;
        }
        dl_put(cur, 0xDE000000, sub - 0x80000000u);  // G_DL (push)
        cur += 8;
    }
    dl_put(cur, 0xDF000000, 0);  // G_ENDDL
    return dl;
}

// N64 0x80010670: points `node` at part `index` of the 52-byte table `table`: display list `dl` at +16, the part's
// vertex buffer (+20) at +12; node_attach_display(node, (s8) part +2); display record (node +20) word +0 = 0.
// No Mercy: node_bind_model (0x8001062C). No difference found.
void node_bind_model(u32 node, u32 table, u32 dl, s16 index) {
    const u32 part = table + (u32)(52 * (s32)index);
    const u32 verts = mem_u32(part + 20);
    mem_w32(node + 16, dl);
    mem_w32(node + 12, verts);
    node_attach_display(node, mem_s8(part + 2));
    mem_w32(mem_u32(node + 20), 0);
}

// N64 0x80010778: fills an N64 Vtx (16 bytes) on the z = 0 plane: s16 x, y, z = 0, flag = 0, texture s, t, colour
// bytes r, g, b, a.
// No Mercy: vtx_set_xy (0x8001072C). No difference found.
void vtx_set_xy(u32 vtx, s16 x, s16 y, u16 s, u16 t, u8 r, u8 g, u8 b, u8 a) {
    mem_w16(vtx + 0, (u16)x);
    mem_w16(vtx + 2, (u16)y);
    mem_w16(vtx + 4, 0);
    mem_w16(vtx + 6, 0);
    mem_w16(vtx + 8, s);
    mem_w16(vtx + 10, t);
    mem_w8(vtx + 12, r);
    mem_w8(vtx + 13, g);
    mem_w8(vtx + 14, b);
    mem_w8(vtx + 15, a);
}

// N64 0x800103F8: frees `count` 52-byte parts from `parts`, then the display list buffer `dl`.
// - Per part: the two cached files (+32, +36) are released (inline here: the same code as texture_release_shared, which is
//   called for it).
// - A part in use (+0 non-zero) is marked unused; with a buffer at +16 that is freed and +16..+28 cleared; else
//   +20, +24 and +28 are freed when +48 is 0 (otherwise they came from a pool: only the pointer is cleared).
// - Then +32 and +36 are freed if still set (they are 0 by now) and cleared.
// - count is tested for 0 first; the loop runs while the part address is below parts + 52 x count (unsigned).
void scenery_object_free(u32 parts, u32 dl, s16 count) {
    if (count != 0) {
        u32 part = parts;
        do {
            texture_release_shared(part);  // inlined in the original
            if (mem_u8(part + 0) != 0) {
                mem_w8(part + 0, 0);
                u32 buf = mem_u32(part + 16);
                if (buf != 0) {
                    heap_free(buf);
                    mem_w32(part + 16, 0);
                    mem_w32(part + 20, 0);
                    mem_w32(part + 24, 0);
                    mem_w32(part + 28, 0);
                } else {
                    for (u32 off = 20; off <= 28; off += 4) {
                        u32 p = mem_u32(part + off);
                        if (p == 0)
                            continue;
                        if (mem_u32(part + 48) == 0)  // not shared
                            heap_free(p);
                        mem_w32(part + off, 0);
                    }
                }
                u32 p = mem_u32(part + 32);
                if (p != 0) {
                    heap_free(p);
                    mem_w32(part + 32, 0);
                }
                p = mem_u32(part + 36);
                if (p != 0) {
                    heap_free(p);
                    mem_w32(part + 36, 0);
                }
            }
            part += 52;
        } while (part < parts + 52u * (u32)(s32)count);
    }
    heap_free(dl);
}

// N64 0x800106CC: sets render node `node` up from part `index` of the 52-byte parts at `parts`: node +26 = the part's
// +6 (u8), node +12 = the part's +20; node_attach_display(node, part +2 as s8); then the node's draw record (node
// +20): +0 = 1, +44 = part +2 (s8), +46 = part +3 (s8), +48 = part +20 (vertices), +52 = `user` (a display list).
void node_bind_model_ex(u32 node, u32 parts, u32 user, s16 index) {
    u32 part = parts + 52u * (u32)(s32)index;
    mem_w8(node + 26, mem_u8(part + 6));
    mem_w32(node + 12, mem_u32(part + 20));
    node_attach_display(node, mem_s8(part + 2));
    u32 draw = mem_u32(node + 20);
    mem_w32(draw + 0, 1);
    mem_w16(draw + 44, (u16)(s16)mem_s8(part + 2));
    mem_w16(draw + 46, (u16)(s16)mem_s8(part + 3));
    u32 verts = mem_u32(part + 20);
    mem_w32(draw + 52, user);
    mem_w32(draw + 48, verts);
}

}  // namespace vpw2
