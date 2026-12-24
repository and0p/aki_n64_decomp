// rv_main_texdl.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_texdl.cpp; checked against
// the machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800984C8: frees what text_layer_build allocated. No arguments.
// - Clears node 0x800EB0B0's +0x10 word.
// - Frees the three display lists (0x800EB18C) and zeroes their pointers.
// - Releases the two text records' textures (the pointers at 0x800EB1A4 and 0x800EB1B4, when set).
// - Frees the string buffer (0x800EB1B8), then texts_free.
// No Mercy: match_texts_free (0x800DBD10). It also clears the node's list, releases both texts and calls texts_free;
// the three heap display lists and the string buffer are freed only here.
void match_texts_free() {
    mem_w32(A_TEXT_LAYER_NODE_DL, 0);  // text layer node +0x10
    for (u32 i = 0; i < 3; i++) {
        heap_free(mem_u32(A_TEXT_LAYER_DLS + 4 * i));
        mem_w32(A_TEXT_LAYER_DLS + 4 * i, 0);
    }
    if (mem_u32(A_BANNER_TEXT) != 0)
        text_release(mem_u32(A_BANNER_TEXT));
    if (mem_u32(A_TEXT_B_TEXT) != 0)
        text_release(mem_u32(A_TEXT_B_TEXT));
    heap_free(mem_u32(A_TEXT_B_BUF));
    texts_free();
}

// Display-list helpers kept static in No Mercy's nm_main_texdl.cpp (no N64 address of their own); every function of
// this group goes into rv_main_texdl.cpp, so they stay static there.

// Static helper (No Mercy's file keeps it static): one 64-bit display-list command at `at`.
static inline void dl_put(u32 at, u32 w0, u32 w1) {
    mem_w32(at, w0);
    mem_w32(at + 4, w1);
}

// Static helper (No Mercy's file keeps it static): unsigned minimum as the original's sltu / branch pairs do it.
static inline s32 min_u(s32 a, s32 limit) { return ((u32)limit < (u32)a) ? limit : a; }

// Static helper (No Mercy's file keeps it static): max(v, 0) the way the original does it: v & (~v >> 31).
static inline s32 clamp0(s32 v) { return v & (~v >> 31); }

// N64 0x80006178: writes a texture of `width` texels (format `fmt`, size `siz`: 0 4-bit, 1 8-bit, 2 16-bit; any
// other value emits no loads) into the list at *dl as a grid of block_w x block_h tiles covering texels
// [s_start, s_end) x [t_start, t_end), drawn at screen (x, y). Per tile, when siz is 0-2, seven load commands
// (56 bytes): G_SETTIMG (4-bit: width / 2 as 8-bit texels), G_SETTILE load tile 7, G_RDPLOADSYNC, G_LOADTILE of
// the tile grown by one texel on each side (from 0 at least, to s_end - 1 / t_end - 1 at most), G_RDPPIPESYNC,
// G_SETTILE tile 0, G_SETTILESIZE. Then G_TEXRECT clipped to 480 x 240, G_RDPHALF_1 with the tile's s / t origin
// ((s - 0.5) * 32, (t - 0.5) * 32) and G_RDPHALF_2 (dsdx = dtdy = 1.0): 24 bytes. `tex` has 0x80000000
// subtracted. `height` (stack +132) is not read.
// No Mercy: dl_textured_rect (0x8000F3B0). No difference found (the 0.5 double is read from 0x8003B120 here).
void dl_textured_rect(u32 *dl, u32 tex, s32 fmt, s32 siz, s32 width, s32 height, s32 block_w, s32 block_h,
                      s32 s_start, s32 t_start, s32 s_end, s32 t_end, f32 x, f32 y) {
    (void)height;
    u32 cur = *dl;
    s32 t = t_start;
    s32 sy = (s32)y;  // trunc.w.s
    if (t < t_end) {
        const s32 s_lim = s_end - 1;                 // sp+20
        const s32 t_lim = t_end - 1;                 // sp+28
        const u32 half = (u32)width >> 1;            // sp+36 (srl)
        const u32 fmt_bits = (u32)(fmt & 7) << 21;   // t5
        do {
            s32 s = s_start;
            s32 sx = (s32)x;  // trunc.w.s, reset every row
            if (s < s_end) {
                const u32 timg_4b = 0xFD080000u | fmt_bits | ((half - 1) & 0xFFF);  // sp+44: G_SETTIMG 8b
                const u32 width_m1 = (u32)(width - 1) & 0xFFF;                     // sp+52
                const u32 timg_8b = 0xFD080000u | fmt_bits | width_m1;              // sp+60: G_SETTIMG 8b
                const u32 img = tex - 0x80000000u;                                 // s1
                const f32 t_org = (f32)((f64)(f32)t - 0.5);  // 0.5 is the double at 0x8003B120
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
                        const u32 ul = (((u32)(ul_s << 2) & 0xFFF) << 12) | ((u32)(ul_t << 2) & 0xFFF);
                        const u32 lr = (((u32)(lr_s << 2) & 0xFFF) << 12) | ((u32)(lr_t << 2) & 0xFFF);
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
                        const u32 ul_t2 = (u32)(ul_t << 2) & 0xFFF;
                        const u32 lr_t2 = (u32)(lr_t << 2) & 0xFFF;
                        dl_put(cur, timg_4b, img);                                          // G_SETTIMG
                        dl_put(cur + 8, 0xF5080000u | fmt_bits | line, 0x07080200);          // G_SETTILE tile 7
                        dl_put(cur + 16, 0xE6000000, 0);                                    // G_RDPLOADSYNC
                        dl_put(cur + 24, 0xF4000000u | (((u32)(ul_s << 1) & 0xFFF) << 12) | ul_t2,
                               0x07000000u | (((u32)(lr_s << 1) & 0xFFF) << 12) | lr_t2);   // G_LOADTILE tile 7
                        dl_put(cur + 32, 0xE7000000, 0);                                    // G_RDPPIPESYNC
                        dl_put(cur + 40, 0xF5000000u | fmt_bits | line, 0x00080200);         // G_SETTILE tile 0 4b
                        dl_put(cur + 48, 0xF2000000u | (((u32)(ul_s << 2) & 0xFFF) << 12) | ul_t2,
                               (((u32)(lr_s << 2) & 0xFFF) << 12) | lr_t2);                 // G_SETTILESIZE
                        cur += 56;
                    } else if (siz == 2) {
                        // 16-bit: one line per 4 texels.
                        const u32 line = (u32)(((((lr_s - ul_s) << 1) + 9) >> 3) & 0x1FF) << 9;
                        const u32 settile = 0xF5100000u | fmt_bits | line;
                        const u32 ul = (((u32)(ul_s << 2) & 0xFFF) << 12) | ((u32)(ul_t << 2) & 0xFFF);
                        const u32 lr = (((u32)(lr_s << 2) & 0xFFF) << 12) | ((u32)(lr_t << 2) & 0xFFF);
                        dl_put(cur, 0xFD100000u | fmt_bits | width_m1, img);   // G_SETTIMG 16b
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
                    dl_put(cur, 0xE4000000u | (((u32)(lrx << 2) & 0xFFF) << 12) | ((u32)(lry << 2) & 0xFFF),
                           (((u32)(sx << 2) & 0xFFF) << 12) | ((u32)(sy << 2) & 0xFFF));  // G_TEXRECT tile 0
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

// N64 0x8000670C: loads archive file `file` (a texture) into the buffer at pair +0 and file `palette` into the
// buffer at pair +4, each only when its id is nonzero. For each: file_lookup for its unpacked size (record +8); an
// existing buffer is kept when the size is below 2057 (texture) / 33 (palette), else freed; a missing or freed
// buffer is allocated at max(size, 2056) / max(size, 32) bytes; then file_read into it.
// No Mercy: tex_pair_load (0x8000F944). A freed buffer's pointer is not cleared before the new allocation is
// stored over it (No Mercy clears it first; the result is the same). The palette uses its own lookup record.
void tex_pair_load(u32 pair, s16 file, s16 palette) {
    u32 tex_rec[4];  // sp+16
    u32 pal_rec[4];  // sp+32
    u32 info[4];     // sp+48
    if ((u16)file != 0) {
        file_lookup(tex_rec, (u16)file);
        if (mem_u32(pair) != 0) {
            if ((s32)tex_rec[2] < 2057) goto read_tex;
            heap_free(mem_u32(pair));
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
            heap_free(mem_u32(pair + 4));
        }
        if ((s32)pal_rec[2] < 32) pal_rec[2] = 32;
        mem_w32(pair + 4, heap_alloc(pal_rec[2]));
    read_pal:
        file_read(info, (u16)palette, mem_u32(pair + 4));
    }
}

// N64 0x80006814: builds the display list of a HUD image node: the paletted image `image` (a texture / palette
// pair filled by tex_pair_load: texture byte 0 width - 1, byte 1 height - 1, byte 2 format 1 = 8-bit CI else
// 4-bit CI, texels at +8) drawn at screen (x, y).
// - The first time (node +16 zero): allocates a 2560-byte list, gives the node a display record, adds it to the draw
//   list and sets +25 to 1.
// - With no image the list is just G_ENDDL.
// - Else: render mode, combiner, point filtering, no perspective correction; the palette loaded to TMEM 0x100
//   (16 colours for 4-bit, 256 for 8-bit); dl_textured_rect in 64 x 32 (4-bit) or 32 x 32 (8-bit) tiles; then pipe
//   sync, perspective correction and bilinear filtering back on, G_ENDDL.
// No Mercy: hud_image_build (0x8000FA54). The list is always 2560 bytes (No Mercy sizes it from x when there is no
// image); no G_SETOTHERMODE_H cycle-type command is written (the header is 4 commands, not 5).
void hud_image_build(u32 node, u32 image, f32 x, f32 y) {
    if (mem_u32(node + 16) == 0) {  // node +16: its display list
        mem_w32(node + 16, heap_alloc(2560));
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        mem_w8(node + 25, 1);  // node +25: built
    }
    u32 cur = mem_u32(node + 16);  // sp+56
    if (image != 0) {
        dl_put(cur, 0xE200001C, 0x0F0A7008);       // G_SETOTHERMODE_L: render mode
        dl_put(cur + 8, 0xFCFFFFFF, 0xFFFCF279);   // G_SETCOMBINE
        dl_put(cur + 16, 0xE3001201, 0);           // G_SETOTHERMODE_H: G_TF_POINT
        dl_put(cur + 24, 0xE3000C00, 0);           // G_SETOTHERMODE_H: G_TP_NONE
        // Read order as the asm: format byte after the 4 header commands, the palette pointer after the
        // G_SETTIMG word 0, the texture pointer after the whole palette load.
        const bool ci8 = mem_u8(mem_u32(image) + 2) == 1;
        mem_w32(cur + 32, 0xFD100000);                                  // G_SETTIMG 16b: the palette
        const u32 pal = mem_u32(image + 4);
        mem_w32(cur + 36, pal - 0x80000000u);
        dl_put(cur + 40, 0xE8000000, 0);                                // G_RDPTILESYNC
        dl_put(cur + 48, 0xF5000100, 0x07000000);                       // G_SETTILE tile 7, TMEM 0x100
        dl_put(cur + 56, 0xE6000000, 0);                                // G_RDPLOADSYNC
        dl_put(cur + 64, 0xF0000000, ci8 ? 0x073FC000u : 0x0703C000u);  // G_LOADTLUT: 256 / 16 colours
        dl_put(cur + 72, 0xE7000000, 0);                                // G_RDPPIPESYNC
        cur += 80;
        const u32 tex = mem_u32(image);
        const s32 w = mem_u8(tex + 0) + 1;
        const s32 h = mem_u8(tex + 1) + 1;
        dl_textured_rect(&cur, tex + 0x80000008u, 2, ci8 ? 1 : 0, w, h, ci8 ? 32 : 64, 32, 0, 0, w, h, x, y);
        dl_put(cur, 0xE7000000, 0);            // G_RDPPIPESYNC
        dl_put(cur + 8, 0xE3000C00, 0x80000);  // G_SETOTHERMODE_H: G_TP_PERSP
        dl_put(cur + 16, 0xE3001201, 0x2000);  // G_SETOTHERMODE_H: G_TF_BILERP
        cur += 24;
    }
    dl_put(cur, 0xDF000000, 0);  // G_ENDDL
}

// N64 0x80006D14: frees a node's vertex buffer (+12) and display list (+16), clearing each that was set.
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

// N64 0x80006D64: frees a 44-byte mesh part / sprite record in use (+0 nonzero; +0 cleared). +12 (vertex buffer),
// +16 and +20 (display lists) are each freed unless +40 marks them shared, and cleared when set; then +24 (texture)
// and +28 (palette) are freed and cleared when set.
// No Mercy: sprite_free (0x80010034). Different record: no +16 one-block case; the buffers are +12 / +16 / +20, the
// texture / palette +24 / +28 and the shared flag +40 (No Mercy: +20 / +24 / +28, +32 / +36, +48).
void sprite_free(u32 sprite) {
    if (mem_u8(sprite + 0) == 0) return;  // +0: in use
    mem_w8(sprite + 0, 0);
    const u32 offs[3] = {12, 16, 20};  // vertex buffer, display list A, display list B
    for (u32 k = 0; k < 3; k++) {
        if (mem_u32(sprite + offs[k]) == 0) continue;
        if (mem_u32(sprite + 40) == 0) heap_free(mem_u32(sprite + offs[k]));  // +40: buffers shared
        mem_w32(sprite + offs[k], 0);
    }
    if (mem_u32(sprite + 24) != 0) {  // texture
        heap_free(mem_u32(sprite + 24));
        mem_w32(sprite + 24, 0);
    }
    if (mem_u32(sprite + 28) != 0) {  // palette
        heap_free(mem_u32(sprite + 28));
        mem_w32(sprite + 28, 0);
    }
}

// N64 0x80006E2C: frees and clears the two pointers of a texture / palette pair (+0, +4) when set.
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

// N64 0x80006E7C: mirrors a texture left-right in place. Header: byte 2 format (1 = 8-bit, else 4-bit), byte 6
// log2 of the width in texels, byte 7 log2 of the height; texels at +8. A row is reversed into a heap buffer of
// 1 << byte6 bytes (4-bit rows are half that in bytes, each byte's nibbles swapped) and copied back; the buffer
// is freed after.
// No Mercy: tex_mirror_x (0x80010170). No difference found.
void tex_mirror_x(u32 tex) {
    const u32 width = 1u << (mem_u8(tex + 6) & 31);  // sllv: the shift uses the low 5 bits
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

// N64 0x80007020: loads `count` mesh parts into the 44-byte records at `parts` and returns one display list (heap,
// count * 16 + 64 bytes) drawing them.
// - Per part: mesh_part_load with the s16 id at `files`. For a nonzero u16 p at `palettes`: texture file p + 1
//   through the shared texture list at 0x800307A4 (12-byte entries: +0 next, +4 buffer, +8 u16 file id, +10 u16
//   reference count; a missing file gets a new entry appended, its buffer allocated at the file's size and read),
//   its reference count raised and its buffer stored at part +24; then texture_load(part, 0, p) (the palette into
//   +28) and material_dl_build(part, 1).
// - The list: render mode, combiner; then per part with a palette and a positive +1: G_VTX of its vertex buffer
//   (+12) when set (count +2, base +3), and G_DL to +16, or to +20 when +16 is zero; G_ENDDL.
// No Mercy: scenery_object (0x80010314). 44-byte parts (No Mercy 52) with the vertex buffer / display lists at
// +12 / +16 / +20 (No Mercy +20 / +24 / +28); the texture is cached inline in a list here (No Mercy calls
// texture_load_bind_shared); no combiner choice by part +6 or two-cycle flag and no cycle-type command: the header
// is G_SETOTHERMODE_L + one fixed G_SETCOMBINE (16 bytes, not 24).
u32 scenery_object(u32 parts, u32 files, u32 palettes, s16 count) {
    const u32 dl = heap_alloc(((u32)(s32)count << 4) + 64);  // s6
    if (count != 0) {
        u32 part = parts;        // s3
        u32 file_p = files;      // s5
        u32 pal_p = palettes;    // s4
        const u32 pal_end = palettes + ((u32)(s32)count << 1);
        do {
            mesh_part_load(part, mem_s16(file_p));
            const u16 p = mem_u16(pal_p);
            if (p != 0) {
                const u16 tex_id = (u16)(p + 1);  // s2 (kept as the u16 the asm stores and compares)
                u32 entry = mem_u32(0x800307A4);  // shared texture list head
                u32 prev = 0;
                while (entry != 0) {
                    if (mem_u16(entry + 8) == tex_id) break;
                    prev = entry;
                    entry = mem_u32(entry + 0);
                }
                if (entry == 0) {
                    entry = heap_alloc(12);
                    if (prev == 0)
                        mem_w32(0x800307A4, entry);  // shared texture list head
                    else
                        mem_w32(prev + 0, entry);
                    mem_w32(entry + 0, 0);
                    u32 rec[4];   // sp+16
                    u32 info[4];  // sp+32
                    file_lookup(rec, tex_id);
                    const u32 buf = heap_alloc(rec[2]);
                    mem_w32(entry + 4, buf);
                    file_read(info, tex_id, buf);
                    mem_w16(entry + 8, tex_id);
                    mem_w16(entry + 10, 0);
                }
                mem_w16(entry + 10, (u16)(mem_u16(entry + 10) + 1));
                mem_w32(part + 24, mem_u32(entry + 4));  // part +24: texture
                texture_load(part, 0, mem_s16(pal_p));
                material_dl_build(part, 1);
            }
            pal_p += 2;
            part += 44;
            file_p += 2;
        } while (pal_p < pal_end);  // sltu on the addresses, as the asm compares them
    }
    dl_put(dl, 0xE200001C, 0x0F0A7008);      // G_SETOTHERMODE_L: render mode
    dl_put(dl + 8, 0xFCFFFFFF, 0xFFFCF279);  // G_SETCOMBINE
    u32 cur = dl + 16;  // s2 (s0 trails it by 4)
    const u32 n = (u32)(s32)count;
    u32 part = parts;
    for (u32 i = 0; i < n; i++, part += 44) {
        if (mem_u16(palettes + 2 * i) == 0) continue;
        if (mem_s8(part + 1) <= 0) continue;  // part +1: triangle count
        if (mem_u32(part + 12) != 0) {        // part +12: vertex buffer
            const s32 nv = mem_s8(part + 2);
            const s32 base = mem_s8(part + 3);
            // G_VTX: n = +2 (u8), end index (+3 + +2) & 0x7F, times 2.
            mem_w32(cur, 0x01000000u | (((u32)nv & 0xFF) << 12) | ((u32)((base + nv) & 0x7F) << 1));
            cur += 8;
            mem_w32(cur - 4, virt_to_phys(mem_u32(part + 12)));
        }
        u32 sub;
        if (mem_u32(part + 16) != 0) {
            sub = mem_u32(part + 16);
        } else if (mem_u32(part + 20) != 0) {
            sub = mem_u32(part + 20);
        } else {
            continue;
        }
        dl_put(cur, 0xDE000000, sub - 0x80000000u);  // G_DL (push)
        cur += 8;
    }
    dl_put(cur, 0xDF000000, 0);  // G_ENDDL
    return dl;
}

// N64 0x80007920: fills an N64 Vtx (16 bytes) on the z = 0 plane: s16 x, y, z = 0, flag = 0, texture s, t
// (halfwords of the arguments), colour bytes r, g, b, a.
// No Mercy: vtx_set_xy (0x8001072C). No difference found.
void vtx_set_xy(u32 vtx, s32 x, s32 y, s32 s, s32 t, u8 r, u8 g, u8 b, u8 a) {
    mem_w16(vtx + 0, (u16)x);
    mem_w16(vtx + 2, (u16)y);
    mem_w16(vtx + 4, 0);
    mem_w16(vtx + 6, 0);
    mem_w16(vtx + 8, (u16)s);
    mem_w16(vtx + 10, (u16)t);
    mem_w8(vtx + 12, r);
    mem_w8(vtx + 13, g);
    mem_w8(vtx + 14, b);
    mem_w8(vtx + 15, a);
}

// N64 0x80006B84: builds the full-screen fade quad of `node` in colour (r, g, b, alpha) (each the low byte). The
// first time (node +16 zero) it allocates 768 bytes, gives the node a display record, adds it to the draw list, sets
// the display record's f32 +36 to -15000.0f (0xC66A6000) and sets byte +25. The list: pipe sync, G_SETPRIMCOLOR,
// render mode 0x00504240, primitive-colour combiner, then 8 G_FILLRECTs of 30 lines each covering (0, 0)-(479, 240),
// pipe sync, G_ENDDL.
// No Mercy: fade_quad_build (0x8000FE4C). No G_SETOTHERMODE_H cycle-type command; 8 rectangles of 30 lines (No
// Mercy 60 of 4); depth -15000.0f (No Mercy -60000.0f).
void fade_quad_build(u32 node, s32 r, s32 g, s32 b, s32 alpha) {
    const u32 cr = (u32)r & 0xFF, cg = (u32)g & 0xFF, cb = (u32)b & 0xFF, ca = (u32)alpha & 0xFF;
    if (mem_u32(node + 16) == 0) {
        mem_w32(node + 16, heap_alloc(768));  // display list
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        mem_wf32(mem_u32(node + 20) + 36, -15000.0f);  // display record depth (0xC66A6000)
        mem_w8(node + 25, 1);
    }
    u32 cur = mem_u32(node + 16);
    mem_w32(cur, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cur + 4, 0);
    mem_w32(cur + 8, 0xFA000000);  // G_SETPRIMCOLOR
    mem_w32(cur + 12, (cr << 24) | (cg << 16) | (cb << 8) | ca);
    mem_w32(cur + 16, 0xE200001C);  // G_SETOTHERMODE_L: render mode
    mem_w32(cur + 20, 0x00504240);
    mem_w32(cur + 24, 0xFCFFFFFF);  // G_SETCOMBINE: primitive colour
    mem_w32(cur + 28, 0xFFFDF6FB);
    cur += 32;
    for (u32 i = 0; i < 8; i++) {
        // G_FILLRECT: lrx 479 (0x77C), lry (i + 1) * 30; ulx 0, uly i * 30 (10.2).
        mem_w32(cur, 0xF677C000u | (((i + 1) * 120) & 0xFF8));
        mem_w32(cur + 4, (i * 120) & 0xFF8);
        cur += 8;
    }
    mem_w32(cur, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cur + 4, 0);
    mem_w32(cur + 8, 0xDF000000);  // G_ENDDL
    mem_w32(cur + 12, 0);
}

// N64 0x80007818: points `node` at part `index` of the 44-byte table `table`: display list `dl` at +16, the part's
// vertex buffer (+12) at node +12; node_attach_display(node, (s8) part +2); display record word +0 = 0.
// No Mercy: node_bind_model (0x8001062C). Part records are 44 bytes with the vertex buffer at +12 (No Mercy 52 /
// +20).
void node_bind_model(u32 node, u32 table, u32 dl, s16 index) {
    const u32 part = table + 44 * (u32)(s32)index;
    const u32 verts = mem_u32(part + 12);
    mem_w32(node + 16, dl);
    mem_w32(node + 12, verts);
    node_attach_display(node, mem_s8(part + 2));
    mem_w32(mem_u32(node + 20), 0);
}

// N64 0x80007874: as node_bind_model for a part drawn through the display record: node +26 = part +6, node +12 =
// part +12, node_attach_display(node, (s8) part +2); the record: +0 = 1, +48 / +52 = 0, s16 +44 = (s8) part +2,
// s16 +46 = (s8) part +3, +52 = `dl`, +48 = part +12.
// No Mercy: node_bind_model_ex (0x80010688). 44-byte parts with the vertex buffer at +12 (No Mercy 52 / +20); the
// record's +48 / +52 are zeroed before they are written.
void node_bind_model_ex(u32 node, u32 models, u32 data, s16 index) {
    const u32 part = models + 44 * (u32)(s32)index;
    mem_w8(node + 26, mem_u8(part + 6));
    mem_w32(node + 12, mem_u32(part + 12));
    node_attach_display(node, mem_s8(part + 2));
    const u32 rec = mem_u32(node + 20);
    mem_w32(rec + 0, 1);
    mem_w32(rec + 48, 0);
    mem_w32(rec + 52, 0);
    mem_w16(rec + 44, (u16)(s16)mem_s8(part + 2));
    mem_w16(rec + 46, (u16)(s16)mem_s8(part + 3));
    const u32 verts = mem_u32(part + 12);
    mem_w32(rec + 52, data);
    mem_w32(rec + 48, verts);
}

// N64 0x800072E8: frees what scenery_object (0x80007020) loaded: for each of the `count` 44-byte parts at `nodes`,
// releases its texture (+24) from the shared texture list at 0x800307A4 (reference count +10 down by one; at zero
// the entry is unlinked and both its buffer and itself freed), then, when the part is loaded (byte +0, cleared),
// frees +12 / +16 / +20 unless +40 (shared buffers) is set, and +24 / +28 when set, zeroing each; finally frees the
// display list `list` (always, even with no parts).
// - A texture not found in the list only clears +24.
// No Mercy: scenery_object_free (0x800105B4).
void scenery_object_free(u32 nodes, u32 list, s16 count) {
    if (count != 0) {
        const u32 end = nodes + (u32)((s32)count * 44);  // compared unsigned
        u32 part = nodes;  // s1
        do {
            u32 tex = mem_u32(part + 24);
            if (tex != 0) {
                u32 prev = 0;                     // v1
                u32 entry = mem_u32(0x800307A4);  // shared texture list head
                while (entry != 0) {
                    if (mem_u32(entry + 4) == tex) break;
                    prev = entry;
                    entry = mem_u32(entry + 0);
                }
                if (entry != 0) {
                    u16 refs = (u16)(mem_u16(entry + 10) - 1);
                    mem_w16(entry + 10, refs);
                    if (refs == 0) {
                        if (prev == 0)
                            mem_w32(0x800307A4, mem_u32(entry + 0));  // shared texture list head
                        else
                            mem_w32(prev + 0, mem_u32(entry + 0));
                        heap_free(mem_u32(entry + 4));
                        heap_free(entry);
                    }
                }
                mem_w32(part + 24, 0);
            }
            if (mem_u8(part + 0) != 0) {
                mem_w8(part + 0, 0);
                if (mem_u32(part + 12) != 0) {
                    if (mem_u32(part + 40) == 0)
                        heap_free(mem_u32(part + 12));
                    mem_w32(part + 12, 0);
                }
                if (mem_u32(part + 16) != 0) {
                    if (mem_u32(part + 40) == 0)
                        heap_free(mem_u32(part + 16));
                    mem_w32(part + 16, 0);
                }
                if (mem_u32(part + 20) != 0) {
                    if (mem_u32(part + 40) == 0)
                        heap_free(mem_u32(part + 20));
                    mem_w32(part + 20, 0);
                }
                // +24 is always 0 here (cleared above); the asm still tests it.
                if (mem_u32(part + 24) != 0) {
                    heap_free(mem_u32(part + 24));
                    mem_w32(part + 24, 0);
                }
                if (mem_u32(part + 28) != 0) {
                    heap_free(mem_u32(part + 28));
                    mem_w32(part + 28, 0);
                }
            }
            part += 44;
        } while (part < end);
    }
    heap_free(list);
}

}  // namespace revenge
