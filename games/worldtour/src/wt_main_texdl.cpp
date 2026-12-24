// wt_main_texdl.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_texdl.cpp; checked against
// the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x8009A290: frees what text_layer_build allocated.
// - Clears the text layer node's +0x10 word.
// - Frees the three display lists (0x800EFF80) and zeroes their pointers.
// - Then hud_names_free and hud_buffers_free.
// Revenge: match_texts_free (0x800984C8). The text records' textures and the string buffer are not released
// here: hud_names_free is called instead (between the lists and hud_buffers_free).
void match_texts_free() {
    mem_w32(0x800EFEB0, 0);  // text layer node (0x800EFEA0) +0x10
    for (u32 i = 0; i < 3; i++) {
        heap_free(mem_u32(A_TEXT_LAYER_DLS + 4 * i));
        mem_w32(A_TEXT_LAYER_DLS + 4 * i, 0);
    }
    hud_names_free();
    hud_buffers_free();
}

// N64 0x80007B58: builds the display list of a HUD image node: the paletted image `image` (a texture / palette
// pair: +0 the texture, whose byte 0 is width - 1, byte 1 height - 1, byte 2 the format (1 = 8-bit CI, else 4-bit
// CI), texels at +8; +4 the palette) drawn at screen (x, y). The first time (node +16 zero) it allocates a
// 2560-byte list, gives the node a display record, adds it to the draw list and sets node +25. With no image the
// list is just G_ENDDL (F3D: 0xB8).
// No Mercy: hud_image_build (0x8000FA54). The list is always 2560 bytes (No Mercy sizes it from x when there is
// no image); older F3D opcodes (0xB9 / 0xBA / 0xB8 for 0xE2 / 0xE3 / 0xDF); no G_SETOTHERMODE_H cycle-type
// command (No Mercy sets G_CYC_1CYCLE); dl_textured_rect's s_end is width - 1 (No Mercy passes width).
// - Render mode, combiner, point filtering, no perspective correction.
// - The palette loaded to TMEM 0x100 (16 colours for 4-bit, 256 for 8-bit), then pipe sync.
// - dl_textured_rect in 64 x 32 (4-bit) or 32 x 32 (8-bit) blocks.
// - Pipe sync, perspective correction and bilinear filtering back on, G_ENDDL.
void hud_image_build(u32 node, u32 image, f32 x, f32 y) {
    if (mem_u32(node + 16) == 0) {  // node +16: its display list
        mem_w32(node + 16, heap_alloc(2560));
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        mem_w8(node + 25, 1);  // node +25: list built
    }
    u32 cur = mem_u32(node + 16);  // sp+164
    if (image != 0) {
        mem_w32(cur + 0, 0xB900031D);   // G_SETOTHERMODE_L: render mode
        mem_w32(cur + 4, 0x0F0A7008);
        mem_w32(cur + 8, 0xFCFFFFFF);   // G_SETCOMBINE
        mem_w32(cur + 12, 0xFFFCF279);
        mem_w32(cur + 16, 0xBA000C02);  // G_SETOTHERMODE_H: G_TF_POINT
        mem_w32(cur + 20, 0);
        mem_w32(cur + 24, 0xBA001301);  // G_SETOTHERMODE_H: G_TP_NONE
        mem_w32(cur + 28, 0);
        cur += 32;
        const bool ci8 = mem_u8(mem_u32(image) + 2) == 1;
        mem_w32(cur + 0, 0xFD100000);                            // G_SETTIMG 16b: the palette
        mem_w32(cur + 4, mem_u32(image + 4) + 0x80000000u);      // KSEG0 -> physical
        mem_w32(cur + 8, 0xE8000000);                            // G_RDPTILESYNC
        mem_w32(cur + 12, 0);
        mem_w32(cur + 16, 0xF5000100);                           // G_SETTILE tile 7, TMEM 0x100
        mem_w32(cur + 20, 0x07000000);
        mem_w32(cur + 24, 0xE6000000);                           // G_RDPLOADSYNC
        mem_w32(cur + 28, 0);
        mem_w32(cur + 32, 0xF0000000);                           // G_LOADTLUT: 256 / 16 colours
        mem_w32(cur + 36, ci8 ? 0x073FC000u : 0x0703C000u);
        mem_w32(cur + 40, 0xE7000000);                           // G_RDPPIPESYNC
        mem_w32(cur + 44, 0);
        cur += 48;
        const u32 tex = mem_u32(image);
        const s32 w_minus1 = mem_u8(tex + 0);
        const s32 h = mem_u8(tex + 1) + 1;
        // s_end is byte 0 (width - 1) while t_end is byte 1 + 1 (height): literal from the asm (sp+40 / sp+44).
        // dl_textured_rect treats both ends as exclusive (loops while start < end), so the original drops the
        // image's last texel column; kept as-is for fidelity.
        if (ci8) {
            dl_textured_rect(&cur, tex + 0x80000008u, 2, 1, w_minus1 + 1, h, 32, 32, 0, 0, w_minus1, h, x, y);
        } else {
            dl_textured_rect(&cur, tex + 0x80000008u, 2, 0, w_minus1 + 1, h, 64, 32, 0, 0, w_minus1, h, x, y);
        }
        mem_w32(cur + 0, 0xE7000000);   // G_RDPPIPESYNC
        mem_w32(cur + 4, 0);
        mem_w32(cur + 8, 0xBA001301);   // G_SETOTHERMODE_H: G_TP_PERSP
        mem_w32(cur + 12, 0x00080000);
        mem_w32(cur + 16, 0xBA000C02);  // G_SETOTHERMODE_H: G_TF_BILERP
        mem_w32(cur + 20, 0x2000);
        cur += 24;
    }
    mem_w32(cur + 0, 0xB8000000);  // G_ENDDL
    mem_w32(cur + 4, 0);
}

// N64 0x800082D0: frees a node's buffer at +12 and display list at +16, clearing each that was set.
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

// N64 0x80008324: frees a 40-byte sprite record in use (+0 nonzero; +0 cleared): each of its five buffers +12,
// +16, +20, +24, +28 that is set is freed and cleared.
// No Mercy: sprite_free (0x80010034). World Tour's record has no single-block buffer (+16 there) and no shared
// flag (+48): the five words are freed one by one, unconditionally on any flag.
// Revenge: sprite_free (0x80006D64).
void sprite_free(u32 sprite) {
    if (mem_u8(sprite + 0) == 0) return;
    mem_w8(sprite + 0, 0);
    for (u32 off = 12; off <= 28; off += 4) {
        if (mem_u32(sprite + off) != 0) {
            heap_free(mem_u32(sprite + off));
            mem_w32(sprite + off, 0);
        }
    }
}

// N64 0x800083D0: frees and clears the two pointers of a texture / palette pair (+0, +4) when set.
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

// N64 0x800089D4: points `node` at entry `index` of the 40-byte model table `parts`: display list `list` at node
// +16, the entry's buffer (+12) at node +12; node_attach_display(node, (s8) entry +2); display record (node +20)
// word +0 = 0.
// No Mercy: node_bind_model (0x8001062C). Entries are 40 bytes with the buffer at +12 (No Mercy: 52, +20).
void node_bind_model(u32 node, u32 parts, u32 list, s16 index) {
    const u32 entry = parts + 40 * (u32)(s32)index;
    const u32 buf = mem_u32(entry + 12);
    mem_w32(node + 16, list);
    mem_w32(node + 12, buf);
    node_attach_display(node, mem_s8(entry + 2));
    mem_w32(mem_u32(node + 20), 0);
}

// N64 0x80008A30: as node_bind_model for an entry drawn through the display record: node +26 = entry +6, node +12
// = entry +12, node_attach_display(node, (s8) entry +2); the record (node +20): +0 = 1, +48 = entry +12, s16 +44 =
// (s8) entry +2, s16 +46 = (s8) entry +3, +52 = `list`. Node +16 is not written.
// No Mercy: node_bind_model_ex (0x80010688). Entries are 40 bytes with the buffer at +12 (No Mercy: 52, +20);
// record stores in the order +48, +44, +46, +52 (no effect).
void node_bind_model_ex(u32 node, u32 parts, u32 list, s16 index) {
    const u32 entry = parts + 40 * (u32)(s32)index;
    mem_w8(node + 26, mem_u8(entry + 6));
    mem_w32(node + 12, mem_u32(entry + 12));
    node_attach_display(node, mem_s8(entry + 2));
    const u32 rec = mem_u32(node + 20);
    mem_w32(rec + 0, 1);
    mem_w32(rec + 48, mem_u32(entry + 12));
    mem_w16(rec + 44, (u16)(s16)mem_s8(entry + 2));
    mem_w16(rec + 46, (u16)(s16)mem_s8(entry + 3));
    mem_w32(rec + 52, list);
}

// N64 0x800073D0: writes a texture of `width` texels (format `fmt`, size `siz`: 0 4-bit, 1 8-bit, 2 16-bit; any
// other value emits no loads) into the list at *dl as a grid of block_w x block_h tiles covering texels
// [s_start, s_end) x [t_start, t_end), drawn at screen (x, y). Per tile, when siz is 0-2, seven load commands
// (56 bytes): G_SETTIMG, G_SETTILE load tile 7, G_RDPLOADSYNC, G_LOADTILE of the tile grown by one texel on each side
// (from 0 at least, to s_end - 1 / t_end - 1 at most), G_RDPPIPESYNC, G_SETTILE tile 0, G_SETTILESIZE. Then G_TEXRECT
// (0xE4) clipped to 480 x 240, the Fast3D G_RDPHALF_1 (0xB4) with the s / t origin ((s - 0.5) * 32, (t - 0.5) * 32) and
// G_RDPHALF_2 (0xB3) with dsdx = dtdy = 1.0: 24 bytes. `height` is not read. Every range test is unsigned (sltu).
// No Mercy: dl_textured_rect (0x8000F3B0). The two words after G_TEXRECT are the Fast3D 0xB4 / 0xB3 (No Mercy's
// F3DEX2 0xE1 / 0xF1); the image is tex + 0x80000000 (No Mercy subtracts: same word); the row and column loop tests
// compare unsigned (No Mercy's signed); the x clip is "< 480 else 480" (same result as No Mercy's "< 481").
void dl_textured_rect(u32 *dl, u32 tex, s32 fmt, s32 siz, s32 width, s32 height, s32 block_w, s32 block_h,
                      s32 s_start, s32 t_start, s32 s_end, s32 t_end, f32 x, f32 y) {
    (void)height;  // stack +284: not read
    u32 cur = *dl;
    s32 t = t_start;
    s32 sy = (s32)y;  // trunc.w.s
    if ((u32)t < (u32)t_end) {
        const s32 sx0 = (s32)x;  // trunc.w.s, sp+100
        const u32 fmt_bits = (u32)(fmt & 7) << 21;
        const u32 img = tex + 0x80000000u;
        do {
            s32 s = s_start;
            s32 sx = sx0;
            if ((u32)s < (u32)s_end) {
                const f32 t_org = (f32)((f64)(f32)t - 0.5);  // f64 0.5 built in f0 / f1
                const u32 t_fix = (u32)(s32)(t_org * 32.0f) & 0xFFFF;  // sp+52
                const s32 t_lim = t_end - 1;               // sp+76
                const s32 s_lim = s_end - 1;               // sp+92
                const s32 sy_lim = sy + t_end - t;         // sp+60
                const s32 sy_next = sy + block_h;          // sp+64
                do {
                    const s32 ul_s = s - 1 > 0 ? s - 1 : 0;                                       // t1
                    const s32 s_next = s + block_w;                                               // s4
                    const s32 lr_s = (u32)s_next < (u32)s_lim ? s_next : s_lim;                   // t2
                    const s32 ul_t = t - 1 > 0 ? t - 1 : 0;                                       // s1
                    const s32 lr_t = (u32)(t + block_h) < (u32)t_lim ? t + block_h : t_lim;       // s0
                    const f64 s_f = (f64)(f32)s;                                                  // f6
                    if (siz == 0) {
                        // 4-bit: loaded as 8-bit texels of half the width (s coordinates * 2 in 10.2).
                        const u32 line = (u32)((((((lr_s - ul_s) + 1) >> 1) + 7) >> 3) & 0x1FF) << 9;
                        const u32 ul_t2 = (u32)(ul_t << 2) & 0xFFF;
                        const u32 lr_t2 = (u32)(lr_t << 2) & 0xFFF;
                        // G_SETTIMG 8b
                        mem_w32(cur, 0xFD000000u | fmt_bits | 0x80000u | ((((u32)width >> 1) - 1) & 0xFFF));
                        mem_w32(cur + 4, img);
                        mem_w32(cur + 8, 0xF5000000u | fmt_bits | 0x80000u | line);  // G_SETTILE tile 7 8b
                        mem_w32(cur + 12, 0x07080200);
                        mem_w32(cur + 16, 0xE6000000);  // G_RDPLOADSYNC
                        mem_w32(cur + 20, 0);
                        mem_w32(cur + 24, 0xF4000000u | (((u32)(ul_s << 1) & 0xFFF) << 12) | ul_t2);  // G_LOADTILE
                        mem_w32(cur + 28, 0x07000000u | (((u32)(lr_s << 1) & 0xFFF) << 12) | lr_t2);
                        mem_w32(cur + 32, 0xE7000000);  // G_RDPPIPESYNC
                        mem_w32(cur + 36, 0);
                        mem_w32(cur + 40, 0xF5000000u | fmt_bits | line);  // G_SETTILE tile 0 4b
                        mem_w32(cur + 44, 0x00080200);
                        mem_w32(cur + 48, 0xF2000000u | (((u32)(ul_s << 2) & 0xFFF) << 12) | ul_t2);  // G_SETTILESIZE
                        mem_w32(cur + 52, (((u32)(lr_s << 2) & 0xFFF) << 12) | lr_t2);
                        cur += 56;
                    } else if (siz == 1) {
                        // 8-bit: one 64-bit TMEM line per 8 texels.
                        const u32 line = (u32)((((lr_s - ul_s) + 8) >> 3) & 0x1FF) << 9;
                        const u32 settile = 0xF5000000u | fmt_bits | 0x80000u | line;
                        const u32 ul = (((u32)(ul_s << 2) & 0xFFF) << 12) | ((u32)(ul_t << 2) & 0xFFF);
                        const u32 lr = (((u32)(lr_s << 2) & 0xFFF) << 12) | ((u32)(lr_t << 2) & 0xFFF);
                        mem_w32(cur, 0xFD000000u | fmt_bits | 0x80000u | ((u32)(width - 1) & 0xFFF));  // G_SETTIMG 8b
                        mem_w32(cur + 4, img);
                        mem_w32(cur + 8, settile);  // G_SETTILE tile 7
                        mem_w32(cur + 12, 0x07080200);
                        mem_w32(cur + 16, 0xE6000000);  // G_RDPLOADSYNC
                        mem_w32(cur + 20, 0);
                        mem_w32(cur + 24, 0xF4000000u | ul);  // G_LOADTILE tile 7
                        mem_w32(cur + 28, 0x07000000u | lr);
                        mem_w32(cur + 32, 0xE7000000);  // G_RDPPIPESYNC
                        mem_w32(cur + 36, 0);
                        mem_w32(cur + 40, settile);  // G_SETTILE tile 0
                        mem_w32(cur + 44, 0x00080200);
                        mem_w32(cur + 48, 0xF2000000u | ul);  // G_SETTILESIZE tile 0
                        mem_w32(cur + 52, lr);
                        cur += 56;
                    } else if (siz == 2) {
                        // 16-bit: one line per 4 texels.
                        const u32 line = (u32)(((((lr_s - ul_s) << 1) + 9) >> 3) & 0x1FF) << 9;
                        const u32 settile = 0xF5000000u | fmt_bits | 0x100000u | line;
                        const u32 ul = (((u32)(ul_s << 2) & 0xFFF) << 12) | ((u32)(ul_t << 2) & 0xFFF);
                        const u32 lr = (((u32)(lr_s << 2) & 0xFFF) << 12) | ((u32)(lr_t << 2) & 0xFFF);
                        mem_w32(cur, 0xFD000000u | fmt_bits | 0x100000u | ((u32)(width - 1) & 0xFFF));  // G_SETTIMG 16b
                        mem_w32(cur + 4, img);
                        mem_w32(cur + 8, settile);  // G_SETTILE tile 7
                        mem_w32(cur + 12, 0x07080200);
                        mem_w32(cur + 16, 0xE6000000);  // G_RDPLOADSYNC
                        mem_w32(cur + 20, 0);
                        mem_w32(cur + 24, 0xF4000000u | ul);  // G_LOADTILE tile 7
                        mem_w32(cur + 28, 0x07000000u | lr);
                        mem_w32(cur + 32, 0xE7000000);  // G_RDPPIPESYNC
                        mem_w32(cur + 36, 0);
                        mem_w32(cur + 40, settile);  // G_SETTILE tile 0
                        mem_w32(cur + 44, 0x00080200);
                        mem_w32(cur + 48, 0xF2000000u | ul);  // G_SETTILESIZE tile 0
                        mem_w32(cur + 52, lr);
                        cur += 56;
                    }
                    // The rectangle: right / bottom edge clipped (unsigned) to the texels left, then to the screen.
                    const s32 sx_next = sx + block_w;  // t2 after the loads
                    s32 lrx = (u32)sx_next < (u32)(sx + s_end - s) ? sx_next : sx + s_end - s;
                    if (!(lrx < 480))
                        lrx = 480;
                    s32 lry = (u32)sy_next < (u32)sy_lim ? sy_next : sy_lim;
                    if (!(lry < 240))
                        lry = 240;
                    // G_TEXRECT
                    mem_w32(cur, 0xE4000000u | (((u32)(lrx << 2) & 0xFFF) << 12) | ((u32)(lry << 2) & 0xFFF));
                    mem_w32(cur + 4, (((u32)(sx << 2) & 0xFFF) << 12) | ((u32)(sy << 2) & 0xFFF));
                    const f32 s_org = (f32)(s_f - 0.5);
                    const s32 s_fix = (s32)(s_org * 32.0f);  // mul.s, trunc.w.s
                    mem_w32(cur + 8, 0xB4000000);  // G_RDPHALF_1 (Fast3D): s, t origin
                    mem_w32(cur + 12, ((u32)s_fix << 16) | t_fix);
                    mem_w32(cur + 16, 0xB3000000);  // G_RDPHALF_2 (Fast3D): dsdx, dtdy 1.0
                    mem_w32(cur + 20, 0x04000400);
                    cur += 24;
                    s = s_next;
                    sx = sx_next;
                } while ((u32)s < (u32)s_end);
            }
            t += block_h;
            sy += block_h;
        } while ((u32)t < (u32)t_end);
    }
    *dl = cur;
}

// N64 0x800080EC: builds the full-screen fade rectangle display list of `node` in colour (r, g, b, a). The first time
// (node +16 zero) it allocates 768 bytes, gives the node a display record, adds it to the draw list, sets the display
// record's (node +20) f32 +36 to -15000.0f and sets node +25 to 1. The list: pipe sync, G_SETPRIMCOLOR, render mode
// (Fast3D G_SETOTHERMODE_L 0xB9), primitive-colour combiner, then 8 G_FILLRECTs of 30 lines each covering
// (0, 0)-(479, 240), pipe sync, G_ENDDL (0xB8).
// No Mercy: fade_quad_build (0x8000FE4C). Fast3D opcodes; depth -15000.0f (No Mercy -60000.0f); no G_SETOTHERMODE_H
// cycle-type command; 8 rectangles of 30 lines down to y 240 where No Mercy draws 60 of 4 lines down to 240.
void fade_quad_build(u32 node, u8 r, u8 g, u8 b, u8 a) {
    u32 cur = mem_u32(node + 16);
    if (cur == 0) {
        mem_w32(node + 16, heap_alloc(768));
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        mem_wf32(mem_u32(node + 20) + 36, -15000.0f);  // f32 at 0x80033F70
        cur = mem_u32(node + 16);
        mem_w8(node + 25, 1);
    }
    mem_w32(cur, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cur + 4, 0);
    mem_w32(cur + 8, 0xFA000000);  // G_SETPRIMCOLOR
    mem_w32(cur + 12, ((u32)r << 24) | ((u32)g << 16) | ((u32)b << 8) | (u32)a);
    mem_w32(cur + 16, 0xB900031D);  // G_SETOTHERMODE_L: render mode
    mem_w32(cur + 20, 0x00504240);
    mem_w32(cur + 24, 0xFCFFFFFF);  // G_SETCOMBINE: primitive colour
    mem_w32(cur + 28, 0xFFFDF6FB);
    cur += 32;
    for (u32 y = 0; y != 240; y += 30) {  // asm: unrolled by 4, counter = last lry 120 stepped by 120 until 360
        // G_FILLRECT: lrx 479 (0x77C), lry y + 30; ulx 0, uly y (10.2).
        mem_w32(cur, 0xF677C000u | (((y + 30) & 0x3FF) << 2));
        mem_w32(cur + 4, (y & 0x3FF) << 2);
        cur += 8;
    }
    mem_w32(cur, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cur + 4, 0);
    mem_w32(cur + 8, 0xB8000000);  // G_ENDDL
    mem_w32(cur + 12, 0);
}

// N64 0x80008774: loads `count` mesh parts into the 40-byte records at `parts` (mesh_part_load_s16 with the s16 ids at
// `meshes`; for a nonzero u16 p at `palettes`, texture_load_bind_scenery(part, p + 1, p): texture file p + 1, palette
// file p, and
// material_dl_build(part, 1)) and returns one display list (heap, count * 32 + 64 bytes) drawing them: render mode
// (G_SETOTHERMODE_L 0x0F0A7008), combiner FCFFFFFF : FFFCF279; then per part with a positive s8 +1: an F3DEX 1 G_VTX
// (0x04) of its vertex buffer (+12) when set (count +2, base +3), and G_DL (0x06, push: a call) to +16, or to +20 when
// +16 is zero; G_ENDDL (0xB8).
// No Mercy: scenery_object (0x80010314). 40-byte records with other offsets (vertices +12, lists +16 / +20); the list
// is allocated at count * 32 + 64; material_dl_build is called inside texture_load_bind_scenery, not here; one fixed
// combiner
// and no cycle-type command (No Mercy picks by the first part's +6 and the two-cycle flag); the draw loop does not
// skip parts without a palette; the G_VTX is F3DEX 1's encoding (0x04) and the G_DL is Fast3D's 0x06 (still a push).
// Revenge: scenery_object (0x80007020).
u32 scenery_object(u32 parts, u32 meshes, u32 palettes, s16 count) {
    u32 dl = heap_alloc(((u32)(s32)count << 5) + 64);
    for (s32 i = 0; i < count; i++) {
        u32 part = parts + 40u * (u32)i;
        mesh_part_load_s16(part, mem_s16(meshes + 2u * (u32)i));
        u32 pal = mem_u16(palettes + 2u * (u32)i);
        if (pal != 0)
            texture_load_bind_scenery(part, (s16)(pal + 1), (s16)pal);
    }
    mem_w32(dl, 0xB900031D);  // G_SETOTHERMODE_L: render mode
    mem_w32(dl + 4, 0x0F0A7008);
    mem_w32(dl + 8, 0xFCFFFFFF);  // G_SETCOMBINE
    mem_w32(dl + 12, 0xFFFCF279);
    u32 cur = dl + 16;
    for (s32 i = 0; i < count; i++) {
        u32 part = parts + 40u * (u32)i;
        if (mem_s8(part + 1) <= 0)
            continue;
        if (mem_u32(part + 12) != 0) {
            s32 nv = mem_s8(part + 2);
            s32 base = mem_s8(part + 3);
            // G_VTX (F3DEX 1): v0 * 2 in bits 16-23, n in bits 10-15, n * 16 - 1 in bits 0-9.
            mem_w32(cur, 0x04000000u | (((u32)(base << 1) & 0xFF) << 16) |
                             ((u32)((nv << 10) | ((nv << 4) - 1)) & 0xFFFF));
            u32 at = cur;
            cur += 8;
            mem_w32(at + 4, virt_to_phys(mem_u32(part + 12)));
        }
        if (mem_u32(part + 16) != 0) {
            mem_w32(cur, 0x06000000);  // G_DL, push
            mem_w32(cur + 4, mem_u32(part + 16) + 0x80000000u);
            cur += 8;
        } else if (mem_u32(part + 20) != 0) {
            mem_w32(cur, 0x06000000);  // G_DL, push
            mem_w32(cur + 4, mem_u32(part + 20) + 0x80000000u);
            cur += 8;
        }
    }
    mem_w32(cur, 0xB8000000);  // G_ENDDL
    mem_w32(cur + 4, 0);
    return dl;
}

// N64 0x80008AC0: fills a 16-byte N64 Vtx on the z = 0 plane: s16 x, y, z = 0, flag = 0, texture s, t (the low
// halfwords of the arguments), colour bytes r, g, b, a.
// No Mercy: vtx_set_xy (0x8001072C). No difference found.
void vtx_set_xy(u32 vtx, s32 x, s32 y, s32 s, s32 t, u8 r, u8 g, u8 b, u8 a) {
    mem_w16(vtx + 0, (u16)x);
    mem_w16(vtx + 2, (u16)y);
    mem_w16(vtx + 4, 0);
    mem_w16(vtx + 6, 0);
    mem_w16(vtx + 8, (u16)s);
    mem_w16(vtx + 10, (u16)t);  // lh of the argument's low half
    mem_w8(vtx + 12, r);
    mem_w8(vtx + 13, g);
    mem_w8(vtx + 14, b);
    mem_w8(vtx + 15, a);
}

// The compiler helper __ll_div (0x8001358C) written inline as the brief says, with the original's checks. No N64
// address of its own here; shared with wt_main_anim_setup.cpp.
s64 vtx_bounds_ll_div(s64 a, s64 b) {
    if (b == 0)
        trap(__func__, "break 7: signed divide by zero");
    if (b == -1 && a == INT64_MIN)
        trap(__func__, "break 6: signed divide overflow");
    return a / b;
}

// N64 0x8000896C: frees `count` 40-byte part records starting at `parts` (sprite_free on each), then frees the
// object's display list `list` (heap_free).
// Revenge: scenery_object_free (0x800072E8).
void scenery_object_free(u32 parts, u32 list, s16 count) {
    u32 part = parts;
    for (s32 i = 0; i < count; i++) {
        sprite_free(part);
        part += 40;
    }
    heap_free(list);
}

// N64 0x80008424: mirrors a texture left to right in place. Header: byte 2 format (1 = 8-bit, else 4-bit),
// byte 6 log2 of the width in texels, byte 7 log2 of the height; texels at +8. Each row is reversed into a heap
// buffer of (u16)(1 << byte6) bytes and copied back (a 4-bit row is half the width in bytes, each byte's nibbles
// swapped); the buffer is freed after.
// - width / height as u16s, buffer = heap_alloc(width)
// - format 1: per row, buffer[width - 1 - i] = row[i], then row[i] = buffer[i]
// - else: per row of width / 2 bytes, the same with each byte nibble-swapped on the way into the buffer
// - heap_free(buffer)
// Revenge: tex_mirror_x (0x80006E7C).
void tex_mirror_x(u32 tex) {
    const u32 width = (u16)(1u << mem_u8(tex + 6));    // texels per row
    const u32 height = (u16)(1u << mem_u8(tex + 7));   // rows (kept as a u16 on the stack)
    const u32 buf = heap_alloc(width);
    const u32 texels = tex + 8;
    if (mem_u8(tex + 2) != 1) {
        // 4-bit: two texels per byte.
        const s32 half = (s32)width / 2;  // signed halving (bgez / sra); width is never negative
        for (u32 row = 0; row < height; row++) {
            for (s32 i = 0; i < half; i++) {
                const u32 v = mem_u8(texels + (u32)half * row + (u32)i);
                const u32 dst = buf + (u32)half - (u32)i - 1;
                mem_w8(dst, (u8)(v >> 4));               // ? the original stores the high nibble first,
                mem_w8(dst, (u8)((v >> 4) | (v << 4)));  //   then overwrites the same byte with the swapped one
            }
            for (s32 i = 0; i < half; i++)
                mem_w8(texels + (u32)half * row + (u32)i, mem_u8(buf + (u32)i));
        }
    } else {
        // 8-bit: one texel per byte.
        for (u32 row = 0; row < height; row++) {
            for (u32 i = 0; i < width; i++)
                mem_w8(buf + width - i - 1, mem_u8(texels + width * row + i));
            for (u32 i = 0; i < width; i++)
                mem_w8(texels + width * row + i, mem_u8(buf + i));
        }
    }
    heap_free(buf);
}

}  // namespace wt
