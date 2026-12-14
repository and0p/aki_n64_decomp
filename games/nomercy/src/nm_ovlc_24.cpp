// ovl_c 0x80121BA0-0x80122FBC (menus, match set-up, edit mode): menu item drawers. Kind 0x7D draws a bar of cells
// with a blinking cursor span, kind 0x64 the button-assignment panel of one controller (10 rows of action name +
// button glyph), kind 0x06 a button (background texture + caption); plus the "text resource in a rectangle" helpers
// they share. Static decomp from the asm (ovl_c IDA build), not yet run against a recording.
#include "nm_funcs.h"
#include "nm_ovlc_24.h"
#include "nm_libultra.h"           // virt_to_phys
#include "nm_main_text_objects.h"  // text_dl_tlut
#include "nm_ovla_01.h"            // tab16_offsets_get, tab16_offsets_apply
#include "nm_ovla_04.h"            // text_id_string, text_id_resource
#include "nm_ovla_05.h"            // res_acquire
#include "nm_ovla_06.h"            // dl_load_tex_id, dl_load_tex_id_rows

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_FRAME_COUNT = 0x800A9580,   // s16 (lh here): the menu loop's frame counter; the jitter index of the
                                  //   cursor row (tab16_offsets_apply)
    // ovl_a data / bss
    A_PADS_LIVE = 0x800F2954,     // s32: pads connected from port 1 up without a gap (menu_pad_update)
    A_STR_80105538 = 0x80105538,  // a string buffer in ovl_a bss (filled at run time; zero in the image), drawn by
                                  //   kind 0x7D when item +96 bit 0x80 is set
    A_STR_8010555A = 0x8010555A,  // another one 34 bytes on, drawn by kind 0x7D otherwise
    // ovl_c data / bss
    A_TEX_OF_KIND = 0x80147F60,   // u16[]: texture file per kind word; [1..4] = 0x4594..0x4597 (per-pad panel art)
    A_BUTTONS = 0x80148168,       // {u16 texture file (0 none), u16 caption text kind word 0xF0xx}[] per button id
    A_TEXT_OF_KIND = 0x80148494,  // {u16 text id, u16 text flags}[] for kind words 0xF000-0xF0CD (index = low byte)
    A_CELL_SPANS = 0x8014E20C,    // u8 pairs {first cell, end cell}: cursor spans of kind-0x7D bars with flag bit 0
    A_PADCFG_TEXT = 0x8014E40C,   // u16[18]: text ids 0xF13E-0xF14F: [0] "Default" [1] "Decision" [2] "Grapple"
                                  //   [3] "Striking" [4] "Run" [5] "Guard" [6] "Ducking" [7] "Tag" [8] "Focus"
                                  //   [9] "Flip"; from 0x8014E420 ([10..17]) the glyph strings "$0" "$1" "$2"
                                  //   "$3" "$6" "$7" "$8" "$9" (button glyph codes, guess)
    A_PADCFG_GLYPH = 0x8014E420,  // u16[]: = A_PADCFG_TEXT + 20: text id of button glyph n
    A_PADCFG_FLAGS = 0x8014E430,  // u16[]: text flags of the action name per assigned button n (0x0300, 0x0200, 0,
                                  //   0, 0x0400 x4, ...), | 0x30
    A_DL_CURSOR_FRAME = 0x8014E538,  // display list: G_RDPPIPESYNC, combine, two quads on vertices 24-31, G_ENDDL
    A_CELL_TIMER = 0x801582A0,    // s32: the cursor span shows while < 15 (and the pulse has bits 0xC0)
    A_CELL_CURSOR = 0x801582AC,   // s32: the cursor cell (or pair / span index) of the kind-0x7D bar
    A_PULSE = 0x801581C2,         // u8: highlight pulse 0-254 (triangle wave)
    A_VTX = 0x80158328,           // u32: the menu vertex buffer write pointer (16-byte Vtx)
    A_PADCFG = 0x8015B8A0,        // u16[4][16]: per pad, 10 used rows: (action << 4) | button (see 0x80122410)

    // Stand-ins for the original's stack pairs (the callees take N64 addresses); the host picks these.
    A_S_BAR_XS = 0x807FD800,      // menu_cell_bar_draw sp+32: s32 x0, x1
    A_S_BAR_YS = 0x807FD808,      // menu_cell_bar_draw sp+48: s32 y0, y1
    A_S_PAD_XS = 0x807FD810,      // pad_config_panel_draw sp+32
    A_S_PAD_YS = 0x807FD818,      // pad_config_panel_draw sp+40
    A_S_TXT_XS = 0x807FD820,      // menu_text_rect_draw sp+24
    A_S_TXT_YS = 0x807FD828,      // menu_text_rect_draw sp+32
    A_S_BTN_A = 0x807FD830,       // menu_button_bg_draw sp+32 (tab16_offsets_get outputs)
    A_S_BTN_B = 0x807FD838,       // menu_button_bg_draw sp+40
};

// Item record fields used here (136 bytes, see nm_ovlc_01.cpp): +84 s16 jitter index, +86 u8 alpha, +87 u8 grey
// (0 = none), +96 u16 kind word (+97 its low byte), +98 u16 second parameter (low nibble a cursor row), +100 the
// definition (+15 u8 bit 0x20, +20 u16 bit 0x400), +104 the template (+4 its layout rectangle record: s16 fields).
enum : u32 { IT_JITTER = 84, IT_ALPHA = 86, IT_GREY = 87, IT_KIND = 96, IT_KIND_LO = 97, IT_PARAM2 = 98,
             IT_DEF = 100, IT_TMPL = 104 };

inline void pair_set(u32 a, s32 v0, s32 v1) {
    mem_w32(a + 0, (u32)v0);
    mem_w32(a + 4, (u32)v1);
}

inline void vtx_advance(u32 n) { mem_w32(A_VTX, mem_u32(A_VTX) + n); }

inline u32 item_rect(u32 item) { return mem_u32(mem_u32(item + IT_TMPL) + 4); }

}  // namespace

// N64 0x80121BA0: draws kind 0x7D (item +96 = 0x7Dxx): a bar of cells with a label and a blinking cursor span.
// key = (kind & 0x7F) | 0x5100; the record (key & 0x7F) of the 3-byte table 0x801502E8 gives the cell count n
// (ovlc_8013DDB8) and flags (ovlc_8013DDD4). Layout rect r = template +4 (s16 fields).
//  1. Label: bit 0x80 of the kind word -> text 0xF16F and string buffer 0x80105538; else text by key (jump table
//     0x80154E58: 0x510D 0xF18E "Event", 0x510F 0xF190 "Place", 0x5111 0xF192, 0x5112 0xF193, 0x5113 0xF194,
//     0x5114 0xF195, 0x5115 0xF19A, 0x5116 0xF19B, 0x5117 0xF19C, else 0xF170) and string buffer 0x8010555A.
//  2. G_VTX 6 at 0: a textured quad (r+0, r+2)-(r+8, r+10), s/t 0..127 / 0..31 (vertices 0-3), and two vertices
//     at x = r+16 + w: (y -7, s 127, t 0, white) and (y 7, s 127, t 15, black), where w = (r+24 - r+16) * n / 16
//     for n < 16, else the full width. G_RDPPIPESYNC, prim grey 0 alpha / 4, untextured combine, quad 0 1 3 2.
//  3. The string buffer's resource (res_acquire flags 0x80000034); not ready -> return WITHOUT writing *dl back.
//  4. Bit 0x80: quad 1 4 5 3. Else n cells (G_VTX 4 at 8 each, ovlc_8011C128, quad 8 9 11 10), cell i spanning
//     x0 + 14w*i/(14n+4) + 1 .. x0 + 14w*(i+1)/(14n+4) + 1, y -6..8. Then, while 0x801582A0 < 15 and the pulse
//     0x801581C2 has a bit of 0xC0, the cursor span c = 0x801582AC: flags bit 0 -> cells table 0x8014E20C[c]
//     (first, end); bit 1 -> 3c .. 3c+2; else c .. c+1. Prim grey 0 alpha / 2, G_VTX 4 at 16 (ovlc_8011BE64,
//     y -6..8), quad 16 17 19 18.
//  5. The width limit grows to the resource's s16 +16 if larger; pipe sync, textured combine, prim grey 0 alpha;
//     text_dl_tlut; the resource drawn in (x0, r+18)-(x0 + w, r+26); then the label string in (r+0, r+2)-(r+8,
//     r+10) (ovlc_8011D5C8 width 48).
//  6. After a cursor span: G_VTX 8 at 24, two quads around it (ovlc_8011BDC4: first-1 .. end+1, y -7..9, and first .. end,
//     y -6..8)
//     and G_DL 0x8014E538 (the cursor frame).
// The vertex pointer 0x80158328 advances in the original's odd steps (16 then 48 per quad, 16 per vertex).
void menu_cell_bar_draw(u32 *dl, u32 item) {
    u32 g = *dl;  // sp+64
    const u16 word = mem_u16(item + IT_KIND);
    const s32 key = (word & 0x7F) | 0x5100;  // sp+108
    u32 label;     // s7
    u32 str_buf;   // sp+100
    if (word & 0x80) {
        label = text_id_string(0xF16F);
        str_buf = A_STR_80105538;
    } else {
        u32 id;
        switch (key) {  // jump table 0x80154E58 (key - 0x510D < 11)
        case 0x510D: id = 0xF18E; break;
        case 0x510F: id = 0xF190; break;
        case 0x5111: id = 0xF192; break;
        case 0x5112: id = 0xF193; break;
        case 0x5113: id = 0xF194; break;
        case 0x5114: id = 0xF195; break;
        case 0x5115: id = 0xF19A; break;
        case 0x5116: id = 0xF19B; break;
        case 0x5117: id = 0xF19C; break;
        default: id = 0xF170; break;  // also 0x510E, 0x5110
        }
        label = text_id_string(id);
        str_buf = A_STR_8010555A;
    }
    const s32 n = ovlc_8013DDB8(key);  // s5: cell count

    u32 c = g;
    g += 8;
    mem_w32(c + 0, 0x0100600C);  // G_VTX 6 vertices at 0
    mem_w32(c + 4, virt_to_phys(mem_u32(A_VTX)));

    const u32 r = item_rect(item);  // s6
    u32 v = mem_u32(A_VTX);
    pair_set(A_S_BAR_XS, mem_s16(r + 0), mem_s16(r + 8));
    pair_set(A_S_BAR_YS, mem_s16(r + 2), mem_s16(r + 10));
    mem_w32(A_VTX, v + 16);
    ovlc_8011C3D8(v, A_S_BAR_XS, A_S_BAR_YS, 0, 0, 127, 31);
    vtx_advance(48);

    const s32 x0 = mem_s16(r + 16);
    mem_w32(A_S_BAR_XS + 0, (u32)x0);
    mem_w32(A_S_BAR_YS + 0, (u32)mem_s16(r + 18));
    const s32 x1 = mem_s16(r + 24);
    mem_w32(A_S_BAR_XS + 4, (u32)x1);
    mem_w32(A_S_BAR_YS + 4, (u32)mem_s16(r + 26));
    s32 lim = n * 14 + 4;  // s2
    s32 w;                 // s4
    if (n < 16)
        w = ((x1 - x0) * n) / 16;
    else
        w = x1 - x0;

    v = mem_u32(A_VTX);
    mem_w32(A_VTX, v + 16);
    mem_w32(A_S_BAR_XS + 4, (u32)(x0 + w));
    ovlc_8011C39C(v, x0 + w, -7, 127, 0, 255);
    v = mem_u32(A_VTX);
    mem_w32(A_VTX, v + 16);
    ovlc_8011C39C(v, mem_s32(A_S_BAR_XS) + w, 7, 127, 15, 0);

    c = g;
    g = c + 8;
    mem_w32(c + 0, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(c + 4, 0);
    g = c + 16;
    ovlc_8011BD60(c + 8, 0, mem_u8(item + IT_ALPHA) >> 2);

    u32 tex = 0;         // sp+92
    bool cursor = false; // sp+116
    s32 span0 = 0;       // fp
    s32 span1 = 0;       // sp+124
    c = g;
    g = c + 16;
    mem_w32(c + 0, 0xFC51FEA3);  // G_SETCOMBINE (untextured, primitive colour)
    mem_w32(c + 4, 0x44FE773B);
    mem_w32(c + 8, 0x07000206);  // G_QUAD 0 1 3 / 0 3 2
    mem_w32(c + 12, 0x00000604);

    if (str_buf != 0) {  // always true (a constant address)
        tex = res_acquire((s32)str_buf, (s32)0x80000034);
        if (tex == 0)
            return;  // 0x801223E0: *dl is not written back
        if (mem_u16(item + IT_KIND) & 0x80) {
            c = g;
            g = c + 8;
            mem_w32(c + 0, 0x0702080A);  // G_QUAD 1 4 5 / 1 5 3
            mem_w32(c + 4, 0x00020A06);
        } else {
            if (0 < n) {
                const s32 step = w * 14;  // s3
                s32 i = 0;                // s1
                do {
                    c = g;
                    g = c + 8;
                    mem_w32(c + 0, 0x01004018);  // G_VTX 4 vertices at 8
                    const u32 phys = virt_to_phys(mem_u32(A_VTX));
                    const s32 a = (i * step) / lim;
                    const s32 b = ((i + 1) * step) / lim;
                    v = mem_u32(A_VTX);
                    mem_w32(c + 4, phys);
                    const s32 bx = mem_s32(A_S_BAR_XS);
                    i = i + 1;
                    mem_w32(A_VTX, v + 16);
                    ovlc_8011C128(v, bx + a + 1, -6, bx + b + 1, 8, 0, 255);
                    vtx_advance(48);
                    c = g;
                    g = c + 8;
                    mem_w32(c + 0, 0x07101216);  // G_QUAD 8 9 11 / 8 11 10
                    mem_w32(c + 4, 0x00101614);
                } while (i < n);
            }
            if (mem_s32(A_CELL_TIMER) < 15 && (mem_u8(A_PULSE) & 0xC0) != 0) {
                const s32 fl = ovlc_8013DDD4(key);
                if (fl & 1) {
                    const u32 e = A_CELL_SPANS + (u32)(mem_s32(A_CELL_CURSOR) << 1);
                    span0 = mem_u8(e + 0);
                    span1 = mem_u8(e + 1);
                } else if (fl & 2) {
                    const s32 cc = mem_s32(A_CELL_CURSOR);
                    span0 = cc * 2 + cc;
                    span1 = span0 + 2;
                } else {
                    span0 = mem_s32(A_CELL_CURSOR);
                    span1 = span0 + 1;
                }
                const s32 step = w * 14;
                const s32 a = (span0 * step) / lim;
                const s32 b = (span1 * step) / lim;
                c = g;
                cursor = true;
                g = c + 8;
                const s32 bx = mem_s32(A_S_BAR_XS);
                span0 = bx + a + 1;
                span1 = bx + b + 1;
                ovlc_8011BD60(c, 0, mem_u8(item + IT_ALPHA) >> 1);
                c = g;
                g = c + 8;
                mem_w32(c + 0, 0x01004028);  // G_VTX 4 vertices at 16
                mem_w32(c + 4, virt_to_phys(mem_u32(A_VTX)));
                v = mem_u32(A_VTX);
                mem_w32(A_VTX, v + 16);
                ovlc_8011BE64(v, span0, -6, span1, 8);
                vtx_advance(48);
                c = g;
                g = c + 8;
                mem_w32(c + 0, 0x07202226);  // G_QUAD 16 17 19 / 16 19 18
                mem_w32(c + 4, 0x00202624);
            }
        }
        // 0x8012222C
        const s32 tw = mem_s16(tex + 16);
        if (lim < tw)
            lim = tw;
    }
    // 0x80122240
    c = g;
    mem_w32(c + 0, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(c + 4, 0);
    g = c + 16;
    mem_w32(c + 8, 0xFC5196A3);  // G_SETCOMBINE (textured)
    mem_w32(c + 12, 0x112CFE7F);
    g = c + 24;
    ovlc_8011BD60(c + 16, 0, mem_u8(item + IT_ALPHA));
    text_dl_tlut(&g);
    if (str_buf != 0)
        ovlc_8011CE80(&g, tex, A_S_BAR_XS, A_S_BAR_YS, 4, lim);
    pair_set(A_S_BAR_XS, mem_s16(r + 0), mem_s16(r + 8));
    pair_set(A_S_BAR_YS, mem_s16(r + 2), mem_s16(r + 10));
    ovlc_8011D5C8(&g, label, 48, A_S_BAR_XS, A_S_BAR_YS, 4, 48);
    if (cursor) {
        c = g;
        g = c + 8;
        mem_w32(c + 0, 0x01008040);  // G_VTX 8 vertices at 24
        mem_w32(c + 4, virt_to_phys(mem_u32(A_VTX)));
        v = mem_u32(A_VTX);
        mem_w32(A_VTX, v + 16);
        ovlc_8011BDC4(v, span0 - 1, -7, span1 + 1, 9);
        v = mem_u32(A_VTX);
        mem_w32(A_VTX, v + 64);
        ovlc_8011BDC4(v + 48, span0, -6, span1, 8);
        vtx_advance(48);
        c = g;
        g = c + 8;
        mem_w32(c + 0, 0xDE000000);  // G_DL
        mem_w32(c + 4, A_DL_CURSOR_FRAME);
    }
    *dl = g;
}

// N64 0x80122410: draws kind 0x64: the button-assignment panel of controller p = item +96 & 3. Layout rect r =
// template +4. Cursor row = item +98 & 15.
//  1. G_RDPPIPESYNC; G_VTX 4 at 4: a quad (r+32, r+34)-(r+56, r+58), s/t up to (r+60, r+62) (the panel back).
//  2. p >= pads connected (0x800F2954): untextured combine, pipe sync, prim grey 0 alpha / 4, quad 4 5 7 6 (a dark
//     panel) and done.
//  3. Else textured combine; the pad's art 0x80147F60[1 + p] (files 0x4594-0x4597) and, when loaded, a pipe sync,
//     prim grey 0 alpha / 2 and quad 4 5 7 6; pipe sync, prim grey 0 alpha; texture 63 rows (p+1)*16..+16 (the
//     player label strip) on (r+0, r+2)-(r+24, r+26) s/t (r+28, r+30); texture 98 (the cursor bar) on (r+64,
//     r+66 + 12*row)-(r+104, r+106 + 12*row), 96 x 16, jittered by the frame counter (tab16_offsets_apply).
//  4. text_dl_tlut; then the 10 rows k (y + 12k), from 0x8015B8A0[p][k] = (action a << 4) | button b:
//     a >= 2: action name 0x8014E40C[a] (flags 0x8014E430[b] | 0x30) at (r+0)-(r+32), width 96, and the button
//     glyph 0x8014E420[b] (flags 48) at (r+8)-(r+40), width 16, jittered on the cursor row;
//     a < 2: "Default" / "Decision" (flags 32) at (r+0)-(r+40), centred in 120 (ovlc_8011CD58), jittered on the
//     cursor row.
void pad_config_panel_draw(u32 *dl, u32 item) {
    u32 r = item_rect(item);  // s1
    const u32 v0p = mem_u32(A_VTX);
    const u16 word = mem_u16(item + IT_KIND);
    u32 c = *dl;  // s0
    mem_w32(c + 0, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(c + 4, 0);
    pair_set(A_S_PAD_XS, mem_s16(r + 32), mem_s16(r + 56));
    pair_set(A_S_PAD_YS, mem_s16(r + 34), mem_s16(r + 58));
    s32 s1v = mem_s16(r + 60);
    s32 t1v = mem_s16(r + 62);
    const s32 p = word & 3;  // fp
    u32 g = c + 16;          // sp+48
    mem_w32(c + 8, 0x01004010);  // G_VTX 4 vertices at 4
    mem_w32(c + 12, virt_to_phys(v0p));
    u32 v = mem_u32(A_VTX);
    mem_w32(A_VTX, v + 16);
    ovlc_8011C3D8(v, A_S_PAD_XS, A_S_PAD_YS, 0, 0, s1v, t1v);
    vtx_advance(48);
    if (!(p < mem_s32(A_PADS_LIVE))) {
        c = g;
        mem_w32(c + 0, 0xFC51FEA3);  // G_SETCOMBINE (untextured)
        mem_w32(c + 4, 0x44FE773B);
        mem_w32(c + 8, 0xE7000000);  // G_RDPPIPESYNC
        mem_w32(c + 12, 0);
        mem_w32(c + 16, 0xFA000000);  // G_SETPRIMCOLOR grey 0, alpha / 4
        mem_w32(c + 20, mem_u8(item + IT_ALPHA) >> 2);
        mem_w32(c + 24, 0x07080A0E);  // G_QUAD 4 5 7 / 4 7 6
        mem_w32(c + 28, 0x00080E0C);
        *dl = c + 32;
        return;
    }
    c = g;
    mem_w32(c + 4, 0x112CFE7F);
    mem_w32(c + 0, 0xFC5196A3);  // G_SETCOMBINE (textured)
    g = c + 8;
    if (dl_load_tex_id(&g, mem_u16(A_TEX_OF_KIND + 2 + (u32)(p << 1))) != 0) {
        c = g;
        g = c + 8;
        mem_w32(c + 0, 0xE7000000);  // G_RDPPIPESYNC
        mem_w32(c + 4, 0);
        g = c + 16;
        ovlc_8011BD60(c + 8, 0, mem_u8(item + IT_ALPHA) >> 1);
        c = g;
        g = c + 8;
        mem_w32(c + 0, 0x07080A0E);  // G_QUAD 4 5 7 / 4 7 6
        mem_w32(c + 4, 0x00080E0C);
    }
    c = g;
    g = c + 8;
    mem_w32(c + 0, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(c + 4, 0);
    g = c + 16;
    ovlc_8011BD60(c + 8, 0, mem_u8(item + IT_ALPHA));
    dl_load_tex_id_rows(&g, (p + 1) << 4, 16, 63);
    pair_set(A_S_PAD_XS, mem_s16(r + 0), mem_s16(r + 24));
    pair_set(A_S_PAD_YS, mem_s16(r + 2), mem_s16(r + 26));
    s1v = mem_s16(r + 28);
    t1v = mem_s16(r + 30);
    ovlc_8011CA60(&g, A_S_PAD_XS, A_S_PAD_YS, 0, 0, s1v, t1v);

    const u32 r2 = item_rect(item);  // s0 (reloaded)
    dl_load_tex_id(&g, 98);
    {
        const s32 row = mem_u16(item + IT_PARAM2) & 0xF;
        const s32 frame = mem_s16(A_FRAME_COUNT);
        pair_set(A_S_PAD_XS, mem_s16(r2 + 64), mem_s16(r2 + 104));
        pair_set(A_S_PAD_YS, mem_s16(r2 + 66) + row * 12, mem_s16(r2 + 106) + (mem_u16(item + IT_PARAM2) & 0xF) * 12);
        tab16_offsets_apply(frame, A_S_PAD_XS, A_S_PAD_YS);
    }
    ovlc_8011CA60(&g, A_S_PAD_XS, A_S_PAD_YS, 0, 0, 96, 16);
    text_dl_tlut(&g);

    r = r2 + 64;  // s1
    s32 dy = 0;   // s2
    for (s32 k = 0; k < 10; k++, dy += 12) {  // s4
        const u16 e = mem_u16(A_PADCFG + (u32)(((p << 4) + k) << 1));
        const s32 act = e >> 4;
        const s32 btn = e & 0xF;
        if (!(act < 2)) {
            u32 res = text_id_resource(mem_u16(A_PADCFG_TEXT + (u32)(act << 1)),
                                       mem_u16(A_PADCFG_FLAGS + (u32)(btn << 1)) | 0x30);
            if (res != 0) {
                pair_set(A_S_PAD_XS, mem_s16(r + 0), mem_s16(r + 32));
                pair_set(A_S_PAD_YS, mem_s16(r + 2) + dy, mem_s16(r + 34) + dy);
                ovlc_8011CE80(&g, res, A_S_PAD_XS, A_S_PAD_YS, 0, 96);
            }
            res = text_id_resource(mem_u16(A_PADCFG_GLYPH + (u32)(btn << 1)), 48);
            if (res == 0)
                continue;
            pair_set(A_S_PAD_XS, mem_s16(r + 8), mem_s16(r + 40));
            pair_set(A_S_PAD_YS, mem_s16(r + 10) + dy, mem_s16(r + 42) + dy);
            if ((mem_u16(item + IT_PARAM2) & 0xF) == (u32)k)
                tab16_offsets_apply(mem_s16(A_FRAME_COUNT), A_S_PAD_XS, A_S_PAD_YS);
            ovlc_8011CE80(&g, res, A_S_PAD_XS, A_S_PAD_YS, 0, 16);
        } else {
            const u32 res = text_id_resource(mem_u16(A_PADCFG_TEXT + (u32)(act << 1)), 32);
            if (res == 0)
                continue;
            pair_set(A_S_PAD_XS, mem_s16(r + 0), mem_s16(r + 40));
            pair_set(A_S_PAD_YS, mem_s16(r + 2) + dy, mem_s16(r + 42) + dy);
            if ((mem_u16(item + IT_PARAM2) & 0xF) == (u32)k)
                tab16_offsets_apply(mem_s16(A_FRAME_COUNT), A_S_PAD_XS, A_S_PAD_YS);
            const s32 width = ovlc_8011CD58(res, A_S_PAD_XS, 120);
            ovlc_8011CE80(&g, res, A_S_PAD_XS, A_S_PAD_YS, 0, width);
        }
    }
    *dl = g;
}

// N64 0x80122978: draws string `str` (as a text resource: res_acquire(str, tflags & 0xFFF0)) in rect (s16 r+0, r+2)
// -(r+8, r+10) with width limit r+12 (r+4 when that is 0). tflags & 0x8004 == 4: width * 14 / 24; tflags bit 0:
// centred (ovlc_8011CD58), bit 1: right-aligned (ovlc_8011CDF8). The rect is offset by tab16_offsets_apply(jitter).
// Nothing is drawn while the resource is not ready. `item` (a1) is not read.
void menu_text_rect_draw(u32 *dl, u32 item, u32 rect, u32 str, s32 tflags, s32 jitter) {
    (void)item;
    u32 g = *dl;  // sp+40
    const u32 tex = res_acquire((s32)str, tflags & 0xFFF0);  // s2
    if (tex != 0) {
        text_dl_tlut(&g);
        pair_set(A_S_TXT_XS, mem_s16(rect + 0), mem_s16(rect + 8));
        pair_set(A_S_TXT_YS, mem_s16(rect + 2), mem_s16(rect + 10));
        s32 width = mem_s16(rect + 12);  // s1
        if (width == 0)
            width = mem_s16(rect + 4);
        if ((tflags & 0x8004) == 4)
            width = (width * 14) / 24;  // mult 0x2AAAAAAB, sra 2: signed /24
        if (tflags & 1)
            width = ovlc_8011CD58(tex, A_S_TXT_XS, width);
        else if (tflags & 2)
            width = ovlc_8011CDF8(tex, A_S_TXT_XS, width);
        tab16_offsets_apply(jitter, A_S_TXT_XS, A_S_TXT_YS);
        ovlc_8011CE80(&g, tex, A_S_TXT_XS, A_S_TXT_YS, 0, width);
    }
    *dl = g;
}

// N64 0x80122ABC: menu_text_rect_draw with text id `text_id`'s string (text_id_string).
void menu_text_id_draw(u32 *dl, u32 item, u32 rect, s32 text_id, s32 tflags, s32 jitter) {
    u32 g = *dl;  // sp+24
    const u32 str = text_id_string((u32)text_id);
    menu_text_rect_draw(&g, item, rect, str, tflags, jitter);
    *dl = g;
}

// N64 0x80122B40: menu_text_id_draw with (text id, flags) from 0x80148494[text_kind & 0xFF] (the table of text
// kind words 0xF000-0xF0CD).
void menu_text_kind_draw(u32 *dl, u32 item, u32 rect, s32 text_kind, s32 jitter) {
    u32 g = *dl;  // sp+24
    const u32 e = A_TEXT_OF_KIND + ((u32)(text_kind & 0xFF) << 2);
    menu_text_id_draw(&g, item, rect, mem_u16(e + 0), mem_u16(e + 2), jitter);
    *dl = g;
}

// N64 0x80122BA4: menu_text_kind_draw with button `button`'s caption: the text kind word at 0x80148168[button]
// +2 (only its low byte is used).
void menu_button_caption_draw(u32 *dl, u32 item, u32 rect, s32 button, s32 jitter) {
    u32 g = *dl;  // sp+24
    menu_text_kind_draw(&g, item, rect, mem_u16(A_BUTTONS + 2 + ((u32)(button & 0xFF) << 2)), jitter);
    *dl = g;
}

// N64 0x80122BF8: draws the background of button `button & 0xFF` in `rect`: the offsets tab16_offsets_get(jitter)
// go to two stack pairs; texture 0x80148168[button] +0 when nonzero (textured combine, dl_load_tex_id), else the
// untextured combine and no texture; ovlc_8011C5D4(rect, tex, offsets, 2, 0); quad 0 1 3 2. Without a texture it
// then resets to a pipe sync and the textured combine. Returns the button's texture file (u16; callers ignore it).
u32 menu_button_bg_draw(u32 *dl, u32 rect, s32 button, s32 jitter) {
    u32 g = *dl;  // sp+48
    tab16_offsets_get(jitter, A_S_BTN_A, A_S_BTN_B);
    const u32 e = A_BUTTONS + ((u32)(button & 0xFF) << 2);
    u32 c;
    if (mem_u16(e) != 0) {
        c = g;
        mem_w32(c + 0, 0xFC5196A3);  // G_SETCOMBINE (textured)
        mem_w32(c + 4, 0x112CFE7F);
        g = c + 8;
        const u32 tex = dl_load_tex_id(&g, mem_u16(e));
        ovlc_8011C5D4(&g, rect, tex, A_S_BTN_A, A_S_BTN_B, 2, 0);
    } else {
        c = g;
        g = c + 8;
        mem_w32(c + 0, 0xFC51FEA3);  // G_SETCOMBINE (untextured)
        mem_w32(c + 4, 0x44FE773B);
        ovlc_8011C5D4(&g, rect, 0, A_S_BTN_A, A_S_BTN_B, 2, 0);
    }
    c = g;
    mem_w32(c + 0, 0x07000206);  // G_QUAD 0 1 3 / 0 3 2
    mem_w32(c + 4, 0x00000604);
    g = c + 8;
    if (mem_u16(e) == 0) {
        g = c + 16;
        mem_w32(c + 8, 0xE7000000);  // G_RDPPIPESYNC
        mem_w32(c + 12, 0);
        g = c + 24;
        mem_w32(c + 16, 0xFC5196A3);  // G_SETCOMBINE (textured)
        mem_w32(c + 20, 0x112CFE7F);
    }
    *dl = g;
    return mem_u16(e);
}

// N64 0x80122D88: loads texture file `tex_id` (dl_load_tex_id) and, when it resolves, draws it as a quad on the
// caller's pairs xs / ys with s/t from 0 to the texture's u16 +4 / +6 (ovlc_8011CA60).
void menu_tex_quad_draw(u32 *dl, s32 tex_id, u32 xs, u32 ys) {
    u32 g = *dl;  // sp+32
    const u32 tex = dl_load_tex_id(&g, tex_id);
    if (tex != 0)
        ovlc_8011CA60(&g, xs, ys, 0, 0, mem_u16(tex + 4), mem_u16(tex + 6));
    *dl = g;
}

// N64 0x80122E08: draws kind 0x06 (a button, `button` = the kind's low byte): ovlc_80122FBC(item, rect) first when
// item +87 (grey) is 0; the primitive colour: grey 128 when def +15 bit 0x20, else grey item +87 when nonzero,
// else black, all with alpha item +86; the background (menu_button_bg_draw, jitter item +84); prim grey 0 again
// when +87 or def +15 bit 0x20; then the caption text 0x80148494[byte 0x80148168[item +97] +3]: its flags become
// (f & 0x68CF) | 0x35 with def +15 bit 0x20, else (f & 0xE8CF) | 0x8031 with def +20 bit 0x400, drawn
// unjittered (menu_text_id_draw jitter 0).
void menu_button_draw(u32 *dl, u32 item, s32 button) {
    u32 g = *dl;  // sp+24
    if (mem_u8(item + IT_GREY) == 0)
        ovlc_80122FBC(&g, item, item_rect(item));
    if (mem_u8(mem_u32(item + IT_DEF) + 15) & 0x20) {
        const u32 c = g;
        g = c + 8;
        ovlc_8011BD60(c, 128, mem_u8(item + IT_ALPHA));
    } else if (mem_u8(item + IT_GREY) != 0) {
        const u32 c = g;
        g = c + 8;
        ovlc_8011BD60(c, mem_u8(item + IT_GREY), mem_u8(item + IT_ALPHA));
    } else {
        const u32 c = g;
        g = c + 8;
        mem_w32(c + 0, 0xFA000000);  // G_SETPRIMCOLOR 0, 0, 0, alpha
        mem_w32(c + 4, mem_u8(item + IT_ALPHA));
    }
    menu_button_bg_draw(&g, item_rect(item), button, mem_s16(item + IT_JITTER));
    if (mem_u8(item + IT_GREY) != 0 || (mem_u8(mem_u32(item + IT_DEF) + 15) & 0x20)) {
        const u32 c = g;
        g = c + 8;
        ovlc_8011BD60(c, 0, mem_u8(item + IT_ALPHA));
    }
    const u32 idx = mem_u8(A_BUTTONS + 3 + ((u32)mem_u8(item + IT_KIND_LO) << 2));
    const u32 def = mem_u32(item + IT_DEF);
    u32 fl = mem_u16(A_TEXT_OF_KIND + 2 + (idx << 2));
    if (mem_u8(def + 15) & 0x20)
        fl = (fl & 0x68CF) | 0x35;
    else if (mem_u16(def + 20) & 0x400)
        fl = (fl & 0xE8CF) | 0x8031;
    menu_text_id_draw(&g, item, item_rect(item), mem_u16(A_TEXT_OF_KIND + (idx << 2)), (s32)fl, 0);
    *dl = g;
}

}  // namespace nm
