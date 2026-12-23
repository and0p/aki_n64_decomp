// wm_main_texdl.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_texdl.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// Unsigned minimum as the original's sltu / branch pairs do it. static: inlined in the asm, no N64 address (No
// Mercy's nm_main_texdl.cpp keeps it file-local).
static inline s32 min_u(s32 a, s32 limit) { return ((u32)limit < (u32)a) ? limit : a; }

// max(v, 0) the way the original does it: v & (~v >> 31). static: inlined in the asm, no N64 address.
static inline s32 clamp0(s32 v) { return v & (~v >> 31); }

// N64 0x8000E8A8: writes a texture of `width` texels (format `fmt`, size `siz`: 0 4-bit, 1 8-bit, 2 16-bit; any
// other value emits no loads) into the list at *dl as a grid of block_w x block_h tiles covering texels
// [s_start, s_end) x [t_start, t_end), drawn at screen (x, y). Per tile, when siz is 0-2, seven load commands
// (56 bytes): G_SETTIMG, G_SETTILE load tile 7, G_RDPLOADSYNC, G_LOADTILE of the tile grown by one texel on each
// side (from 0 at least, to s_end - 1 / t_end - 1 at most), G_RDPPIPESYNC, G_SETTILE tile 0, G_SETTILESIZE. Then
// G_TEXRECT clipped to 480 x 240, G_RDPHALF_1 with the tile's s / t origin ((s - 0.5) * 32, (t - 0.5) * 32) and
// G_RDPHALF_2 (dsdx = dtdy = 1.0): 24 bytes. `tex` has 0x80000000 subtracted. `height` (stack +132) is not read.
// No Mercy: dl_textured_rect (0x8000F3B0). No difference found (identical machine code; the 0.5 double is at
// 0x8004AC68 here).
void dl_textured_rect(u32 *dl, u32 tex, s32 fmt, s32 siz, s32 width, s32 height, s32 block_w, s32 block_h,
                      s32 s_start, s32 t_start, s32 s_end, s32 t_end, f32 x, f32 y) {
    (void)height;
    u32 cur = *dl;
    s32 t = t_start;
    s32 sy = (s32)y;  // trunc.w.s
    if (t < t_end) {
        const s32 s_lim = s_end - 1;                          // sp+20
        const s32 t_lim = t_end - 1;                          // sp+28
        const u32 half = (u32)width >> 1;                     // sp+36 (srl)
        const u32 fmt_bits = (u32)(fmt & 7) << 21;
        do {
            s32 s = s_start;
            s32 sx = (s32)x;  // trunc.w.s, reset every row
            if (s < s_end) {
                const u32 timg_4b = 0xFD080000u | fmt_bits | ((half - 1) & 0xFFF);  // sp+44: G_SETTIMG 8b
                const u32 width_m1 = (u32)(width - 1) & 0xFFF;                     // sp+52
                const u32 timg_8b = 0xFD080000u | fmt_bits | width_m1;              // sp+60: G_SETTIMG 8b
                const u32 img = tex - 0x80000000u;
                const f32 t_org = (f32)((f64)(f32)t - 0.5);  // 0.5 is the double at 0x8004AC68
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
                        dl_put(cur, timg_8b, img);                             // G_SETTIMG
                        dl_put(cur + 8, settile, 0x07080200);                  // G_SETTILE tile 7
                        dl_put(cur + 16, 0xE6000000, 0);                       // G_RDPLOADSYNC
                        dl_put(cur + 24, 0xF4000000u | ul, 0x07000000u | lr);  // G_LOADTILE tile 7
                        dl_put(cur + 32, 0xE7000000, 0);                       // G_RDPPIPESYNC
                        dl_put(cur + 40, settile, 0x00080200);                 // G_SETTILE tile 0
                        dl_put(cur + 48, 0xF2000000u | ul, lr);                // G_SETTILESIZE tile 0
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
                        dl_put(cur, 0xFD100000u | width_m1 | fmt_bits, img);   // G_SETTIMG 16b
                        dl_put(cur + 8, settile, 0x07080200);                  // G_SETTILE tile 7
                        dl_put(cur + 16, 0xE6000000, 0);                       // G_RDPLOADSYNC
                        dl_put(cur + 24, 0xF4000000u | ul, 0x07000000u | lr);  // G_LOADTILE tile 7
                        dl_put(cur + 32, 0xE7000000, 0);                       // G_RDPPIPESYNC
                        dl_put(cur + 40, settile, 0x00080200);                 // G_SETTILE tile 0
                        dl_put(cur + 48, 0xF2000000u | ul, lr);                // G_SETTILESIZE tile 0
                        cur += 56;
                    }
                    // The rectangle: right / bottom edge clipped (unsigned) to the texels left and to the screen.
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

// N64 0x8000EE3C: loads archive file `file` (a texture) into the buffer at pair +0 and file `palette` into the
// buffer at pair +4, each only when its id is nonzero. For each: file_lookup for its size (record +8); an existing
// buffer is kept when the size is below 2057 (texture) / 33 (palette), else freed; a buffer that was missing or
// freed is allocated at max(size, 2056) / max(size, 32) bytes; then file_read into it.
// No Mercy: tex_pair_load (0x8000F944). The freed pointer is not cleared before the new heap_alloc overwrites it
// (no effect), and the palette's lookup uses its own stack record (sp+32) rather than the texture's (sp+16).
void tex_pair_load(u32 pair, s16 file, s16 palette) {
    u32 tex_rec[4];  // sp+16: file_lookup's record (+8 the size)
    u32 pal_rec[4];  // sp+32
    u32 info[4];     // sp+48: file_read's record
    if ((u16)file != 0) {
        file_lookup(tex_rec, (u16)file);
        if (mem_u32(pair) != 0) {
            if ((s32)tex_rec[2] < 2057) goto read_tex;
            heap_free(mem_u32(pair));  // heap free; the word is not cleared (overwritten just below)
        }
        if ((s32)tex_rec[2] < 2056) tex_rec[2] = 2056;
        mem_w32(pair, heap_alloc(tex_rec[2]));
    read_tex:
        file_read(info, (u16)file, mem_u32(pair));
    }
    if ((u16)palette != 0) {
        file_lookup(pal_rec, (u16)palette);
        if (mem_u32(pair + 4) != 0) {
            if ((s32)pal_rec[2] < 33) goto read_pal;
            heap_free(mem_u32(pair + 4));  // heap free; the word is not cleared (overwritten just below)
        }
        if ((s32)pal_rec[2] < 32) pal_rec[2] = 32;
        mem_w32(pair + 4, heap_alloc(pal_rec[2]));
    read_pal:
        file_read(info, (u16)palette, mem_u32(pair + 4));
    }
}

// N64 0x8000EF44: builds the display list of a HUD image node: the paletted image `image` (a texture / palette
// pair filled by tex_pair_load: texture byte 0 width - 1, byte 1 height - 1, byte 2 format 1 = 8-bit CI else
// 4-bit CI, texels at +8) drawn at screen (x, y). The first time (node +16 zero) it allocates the list: 2560 bytes
// for an image with x == 0.0 (compared as doubles), else (u32)x * 8 bytes, gives the node a display record, adds it
// to the draw list and sets +25. With no image the list is just G_ENDDL. Else: render mode, combiner, 1-cycle,
// point filtering, no perspective correction; the palette loaded to TMEM 0x100 (16 colours for 4-bit, 256 for
// 8-bit); dl_textured_rect in 64 x 32 (4-bit) or 32 x 32 (8-bit) tiles; then pipe sync, perspective correction
// and bilinear filtering back on, G_ENDDL.
// No Mercy: hud_image_build (0x8000FA54). No difference found (identical machine code).
void hud_image_build(u32 node, u32 image, f32 x, f32 y) {
    if (mem_u32(node + 16) == 0) {  // node +16: its display list
        u32 size;
        if (image != 0 && (f64)x == 0.0) {
            size = 2560;
        } else if (2147483648.0f <= x) {
            size = ((u32)(s32)(x - 2147483648.0f) | 0x80000000u) << 3;  // cvt to unsigned, as the compiler does it
        } else {
            size = (u32)(s32)x << 3;
        }
        mem_w32(node + 16, heap_alloc(size));
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        mem_w8(node + 25, 1);  // node +25: built
    }
    u32 cur = mem_u32(node + 16);  // sp+56
    if (image != 0) {
        dl_put(cur, 0xE200001C, 0x0F0A7008);       // G_SETOTHERMODE_L: render mode
        dl_put(cur + 8, 0xFCFFFFFF, 0xFFFCF279);   // G_SETCOMBINE
        dl_put(cur + 16, 0xE3000A01, 0);           // G_SETOTHERMODE_H: G_CYC_1CYCLE
        dl_put(cur + 24, 0xE3001201, 0);           // G_SETOTHERMODE_H: G_TF_POINT
        dl_put(cur + 32, 0xE3000C00, 0);           // G_SETOTHERMODE_H: G_TP_NONE
        const bool ci8 = mem_u8(mem_u32(image) + 2) == 1;
        const u32 pal = mem_u32(image + 4);
        dl_put(cur + 40, 0xFD100000, pal - 0x80000000u);                   // G_SETTIMG 16b: the palette
        dl_put(cur + 48, 0xE8000000, 0);                                   // G_RDPTILESYNC
        dl_put(cur + 56, 0xF5000100, 0x07000000);                          // G_SETTILE tile 7, TMEM 0x100
        dl_put(cur + 64, 0xE6000000, 0);                                   // G_RDPLOADSYNC
        dl_put(cur + 72, 0xF0000000, ci8 ? 0x073FC000u : 0x0703C000u);     // G_LOADTLUT: 256 / 16 colours
        dl_put(cur + 80, 0xE7000000, 0);                                   // G_RDPPIPESYNC
        cur += 88;
        const u32 tex = mem_u32(image);
        const s32 w = mem_u8(tex + 0) + 1;
        const s32 h = mem_u8(tex + 1) + 1;
        dl_textured_rect(&cur, tex + 0x80000008u, 2, ci8 ? 1 : 0, w, h, ci8 ? 32 : 64, 32, 0, 0, w, h, x, y);
        dl_put(cur, 0xE7000000, 0);             // G_RDPPIPESYNC
        dl_put(cur + 8, 0xE3000C00, 0x80000);   // G_SETOTHERMODE_H: G_TP_PERSP
        dl_put(cur + 16, 0xE3001201, 0x2000);   // G_SETOTHERMODE_H: G_TF_BILERP
        cur += 24;
    }
    dl_put(cur, 0xDF000000, 0);  // G_ENDDL
}

// N64 0x8000F33C: builds the full-screen fade quad of `node` in colour (r, g, b, alpha) (each the low byte). The
// first time (node +16 zero) it allocates 768 bytes, gives the node a display record, adds it to the draw list, sets
// the display record's f32 +36 to -60000.0f (0xC76A6000) and sets +25. The list: pipe sync, G_SETPRIMCOLOR, render
// mode, primitive-colour combiner, 1-cycle, then 60 G_FILLRECTs of 4 lines each covering (0, 0)-(479, 240), pipe
// sync, G_ENDDL.
// No Mercy: fade_quad_build (0x8000FE4C). No difference found (identical machine code).
void fade_quad_build(u32 node, s32 r, s32 g, s32 b, s32 alpha) {
    const u32 cr = (u32)r & 0xFF, cg = (u32)g & 0xFF, cb = (u32)b & 0xFF, ca = (u32)alpha & 0xFF;
    if (mem_u32(node + 16) == 0) {  // node +16: its display list
        mem_w32(node + 16, heap_alloc(768));
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        mem_wf32(mem_u32(node + 20) + 36, -60000.0f);  // display record (node +20) +36: depth
        mem_w8(node + 25, 1);                          // node +25: built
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

// N64 0x8000F4D4: frees a node's vertex buffer (+12) and display list (+16), clearing each that was set.
// No Mercy: node_free_buffers (0x8000FFE4). No difference found (identical machine code).
void node_free_buffers(u32 node) {
    if (mem_u32(node + 12) != 0) {
        heap_free(mem_u32(node + 12));  // heap free
        mem_w32(node + 12, 0);
    }
    if (mem_u32(node + 16) != 0) {
        heap_free(mem_u32(node + 16));  // heap free
        mem_w32(node + 16, 0);
    }
}

// N64 0x8000F524: frees a 52-byte sprite / part record in use (+0 nonzero; +0 cleared). When +16 (one block
// holding the buffers) is set it is freed and +16..+28 cleared; else +20, +24 and +28 are each freed (unless +48
// marks them shared) and cleared. Then the texture (+32) and palette (+36) are freed and cleared.
// No Mercy: sprite_free (0x80010034). No difference found (identical machine code).
void sprite_free(u32 sprite) {
    if (mem_u8(sprite + 0) == 0) return;
    mem_w8(sprite + 0, 0);
    if (mem_u32(sprite + 16) != 0) {
        heap_free(mem_u32(sprite + 16));  // heap free: the block holding +20..+28
        mem_w32(sprite + 16, 0);
        mem_w32(sprite + 20, 0);
        mem_w32(sprite + 24, 0);
        mem_w32(sprite + 28, 0);
    } else {
        const u32 offs[3] = {20, 24, 28};  // vertex buffer, display lists
        for (u32 k = 0; k < 3; k++) {
            if (mem_u32(sprite + offs[k]) == 0) continue;
            if (mem_u32(sprite + 48) == 0) heap_free(mem_u32(sprite + offs[k]));  // heap free unless shared
            mem_w32(sprite + offs[k], 0);
        }
    }
    if (mem_u32(sprite + 32) != 0) {
        heap_free(mem_u32(sprite + 32));  // heap free: texture
        mem_w32(sprite + 32, 0);
    }
    if (mem_u32(sprite + 36) != 0) {
        heap_free(mem_u32(sprite + 36));  // heap free: palette
        mem_w32(sprite + 36, 0);
    }
}

// N64 0x8000F610: frees and clears the two pointers of a texture / palette pair (+0, +4) when set.
// No Mercy: ptr_pair_free (0x80010120). No difference found (identical machine code).
void ptr_pair_free(u32 pair) {
    if (mem_u32(pair) != 0) {
        heap_free(mem_u32(pair));  // heap free
        mem_w32(pair, 0);
    }
    if (mem_u32(pair + 4) != 0) {
        heap_free(mem_u32(pair + 4));  // heap free
        mem_w32(pair + 4, 0);
    }
}

// N64 0x8000F660: mirrors a texture left-right in place. Header: byte 2 format (1 = 8-bit, else 4-bit), byte 6
// log2 of the width in texels, byte 7 log2 of the height; texels at +8. A row is reversed into a heap buffer of
// 1 << byte6 bytes (4-bit rows are half that in bytes, each byte's nibbles swapped) and copied back; the buffer
// is freed after.
// No Mercy: tex_mirror_x (0x80010170). No difference found (identical machine code).
void tex_mirror_x(u32 tex) {
    const u32 width = 1u << (mem_u8(tex + 6) & 31);  // sllv: low 5 bits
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
    heap_free(tmp);  // heap free
}

// N64 0x8000F804: loads `count` mesh parts into the 52-byte records at `parts` (mesh_part_load with the s16 ids at
// `files`; for a nonzero u16 p at `palettes`, texture_load_bind_shared(part, p + 1, p), then material_dl_build(part, 1)) and
// returns one display list (heap, count * 16 + 64 bytes) drawing them: render mode, a combiner and cycle type
// chosen by the lights-tinted flag 0x800413A2 (two-cycle when set); then per part with a palette and a positive
// +1: G_VTX of its vertex buffer (+20) when set (count +2, base +3), and G_DL to +24, or to +28 when +24 is zero;
// G_ENDDL. Parts without a palette are loaded but not drawn.
// No Mercy: scenery_object (0x80010314). The combiner does not depend on the first part's +6 here: always
// FC15FE2B (one-cycle) / FC15FEA3 (two-cycle), which are No Mercy's choices for a nonzero +6. The texture call is
// palette_load (0x8000BCFC), where No Mercy calls texture_load_bind_shared.
u32 scenery_object(u32 parts, u32 files, u32 palettes, s16 count) {
    const u32 n = (u32)(s32)count;  // compared unsigned (sltu)
    const u32 dl = heap_alloc(((u32)(s32)count << 4) + 64);
    for (u32 i = 0; i < n; i++) {
        const u32 part = parts + 52 * i;
        mesh_part_load(part, mem_s16(files + 2 * i));
        const u32 p = mem_u16(palettes + 2 * i);
        if (p != 0) {
            texture_load_bind_shared(part, (s32)(s16)(p + 1), (s32)(s16)p);
            material_dl_build(part, 1);
        }
    }
    dl_put(dl, 0xE200001C, 0x0F0A7008);  // G_SETOTHERMODE_L: render mode
    if (mem_u16(0x800413A2) == 0) {      // lights tinted flag (No Mercy's A_LIGHT_TINTED)
        dl_put(dl + 8, 0xFC15FE2Bu, 0xFFFFF3F9u);  // G_SETCOMBINE (w1 -3079)
        dl_put(dl + 16, 0xE3000A01, 0);            // G_SETOTHERMODE_H: G_CYC_1CYCLE
    } else {
        dl_put(dl + 8, 0xFC15FEA3u, 0xF00FF23Fu);  // G_SETCOMBINE
        dl_put(dl + 16, 0xE3000A01, 0x00100000);   // G_SETOTHERMODE_H: G_CYC_2CYCLE
    }
    u32 cur = dl + 24;
    const u32 n2 = (u32)(s32)count;
    for (u32 i = 0; i < n2; i++) {
        const u32 part = parts + 52 * i;
        if (mem_u16(palettes + 2 * i) == 0) continue;
        if (mem_s8(part + 1) <= 0) continue;  // part +1: triangle count
        if (mem_u32(part + 20) != 0) {        // part +20: vertex buffer
            const s32 nv = mem_s8(part + 2);    // vertex count
            const s32 base = mem_s8(part + 3);  // vertex base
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

// N64 0x8000FCDC: points `node` at part `index` of the 52-byte table `table`: display list `dl` at +16, the part's
// vertex buffer (+20) at +12; node_attach_display(node, (s8) part +2); display record (node +20) word +0 = 0.
// No Mercy: node_bind_model (0x8001062C). No difference found (identical machine code).
void node_bind_model(u32 node, u32 table, u32 dl, s16 index) {
    const u32 part = table + 52 * (u32)(s32)index;
    const u32 verts = mem_u32(part + 20);
    mem_w32(node + 16, dl);
    mem_w32(node + 12, verts);
    node_attach_display(node, mem_s8(part + 2));
    mem_w32(mem_u32(node + 20), 0);
}

// N64 0x8000FDE4: fills an N64 Vtx (16 bytes) on the z = 0 plane: s16 x, y, z = 0, flag = 0, texture s, t,
// colour bytes r, g, b, a. Used for the turnbuckle pads (arena_props_build).
// No Mercy: vtx_set_xy (0x8001072C). No difference found (identical machine code).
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

// N64 0x8000FA6C: frees a scenery object: for each of `count` 52-byte part records, the shared texture / palette
// release (as texture_release_shared, inline), then the part free (as sprite_free, inline); then the object's display list
// `dl` (heap free).
// - The loop is a do-while over the records with an unsigned end test (parts + 52 x count): any nonzero count runs
//   at least once (a negative count runs once).
// - Part free: when +0 (in use) is set it is cleared; +16 (one block holding the buffers) set: freed and +16..+28
//   cleared; else +20, +24, +28 each freed unless +48 (shared) is set, and cleared; then +32 / +36 freed and
//   cleared when set (always 0 by then: the release above has cleared them).
// No Mercy: scenery_object_free (0x800105B4). texture_release_shared and sprite_free are inline here (the cache
// release without No Mercy's zeroing of the record's data word, see texture_release_shared); the loop is a do-while.
void scenery_object_free(u32 parts, u32 dl, s16 count) {
    const s32 n = count;
    if (n != 0) {
        u32 part = parts;
        do {
            // Shared texture (+32) and palette (+36) release (texture_release_shared inline).
            for (u32 off = 32; off <= 36; off += 4) {
                const u32 data = mem_u32(part + off);
                if (data == 0)
                    continue;
                u32 prev = 0;
                u32 rec = mem_u32(0x800413A4);  // file cache list head (No Mercy A_FILE_CACHE)
                while (rec != 0) {
                    if (mem_u32(rec + 4) == data)
                        break;
                    prev = rec;
                    rec = mem_u32(rec + 0);
                }
                if (rec != 0) {
                    const u16 refs = (u16)(mem_u16(rec + 10) - 1);
                    mem_w16(rec + 10, refs);
                    if (refs == 0) {
                        if (prev == 0)
                            mem_w32(0x800413A4, mem_u32(rec + 0));
                        else
                            mem_w32(prev + 0, mem_u32(rec + 0));
                        heap_free(mem_u32(rec + 4));  // heap free: the cached data
                        heap_free(rec);               // heap free: the cache record
                    }
                }
                mem_w32(part + off, 0);
            }
            // Part free (sprite_free inline).
            if (mem_u8(part + 0) != 0) {
                mem_w8(part + 0, 0);
                if (mem_u32(part + 16) != 0) {
                    heap_free(mem_u32(part + 16));  // heap free: the one block
                    mem_w32(part + 16, 0);
                    mem_w32(part + 20, 0);
                    mem_w32(part + 24, 0);
                    mem_w32(part + 28, 0);
                } else {
                    for (u32 off = 20; off <= 28; off += 4) {  // vertices, then the two display lists
                        if (mem_u32(part + off) == 0)
                            continue;
                        if (mem_u32(part + 48) == 0)  // not shared
                            heap_free(mem_u32(part + off));
                        mem_w32(part + off, 0);
                    }
                }
                if (mem_u32(part + 32) != 0) {
                    heap_free(mem_u32(part + 32));
                    mem_w32(part + 32, 0);
                }
                if (mem_u32(part + 36) != 0) {
                    heap_free(mem_u32(part + 36));
                    mem_w32(part + 36, 0);
                }
            }
            part += 52;
        } while (part < parts + (u32)(n * 52));
    }
    heap_free(dl);  // heap free: the object's display list
}

// N64 0x8000FD38: points `node` at part `index` of the 52-byte part table `table`, drawn through its display
// record: node +26 = part +6 (byte), node +12 = part +20 (the vertices), node_attach_display(node, (s8) part +2);
// then the node's record (+20): +0 = 1, s16 +44 = (s8) part +2, s16 +46 = (s8) part +3, +52 = `dl`, +48 = part +20.
// No Mercy: node_bind_model_ex (0x80010688). No difference found.
void node_bind_model_ex(u32 node, u32 table, u32 dl, s16 index) {
    const u32 part = table + 52u * (u32)(s32)index;
    mem_w8(node + 26, mem_u8(part + 6));
    mem_w32(node + 12, mem_u32(part + 20));
    node_attach_display(node, mem_s8(part + 2));
    const u32 rec = mem_u32(node + 20);  // the node's display record
    mem_w32(rec + 0, 1);
    mem_w16(rec + 44, (u16)(s16)mem_s8(part + 2));
    mem_w16(rec + 46, (u16)(s16)mem_s8(part + 3));
    const u32 verts = mem_u32(part + 20);
    mem_w32(rec + 52, dl);
    mem_w32(rec + 48, verts);
}

}  // namespace wm2000
