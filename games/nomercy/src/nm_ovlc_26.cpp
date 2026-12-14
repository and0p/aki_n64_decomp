// ovl_c 0x8012412C-0x801252AF (the menu overlay): item-kind drawers called by menu_item_draw_kind (nm_ovlc_01.cpp):
// an option row (kind 0x86: a label and a row of option boxes, the chosen one lit), icon items (kind 0x65), a
// tournament bracket's entrant box (kind 0x13) and, for the league table (kind 0x10's drawer), the result cells of
// one pairing; plus two empty stubs and an ovl_c copy of the wobble offsets. Static decomp from the asm, not yet run
// against a recording.
#include "nm_funcs.h"
#include "nm_ovlc_26.h"
#include "nm_libultra.h"
#include "nm_main_text_objects.h"
#include "nm_ovla_01.h"
#include "nm_ovla_04.h"
#include "nm_ovla_05.h"
#include "nm_ovla_06.h"
#include "nm_ovlc_03.h"
#include "nm_ovlc_04.h"

namespace nm {

namespace {

enum : u32 {
    // Main segment.
    A_SCREEN = 0x800457A4,        // s16: the current menu screen (18 and 21 read the chosen option, see below)
    A_RULE_DEFAULTS = 0x80091CA8, // s8[]: the default rule record (ovlc_80134140 copies it to 0x800AA044); screen 21
                                  // (RULES) shows byte [n] as option row n's chosen option
    A_NAMES24 = 0x800A87CA,       // 24-byte name records (game mode 15's sides, nm_ovlc_14.cpp)
    A_BRACKET_KIND = 0x800A10F8,  // s32: the tournament descriptor's kind (1 / 2 / other; nm_ovlc_08.cpp)
    A_ANIM_T = 0x800A110C,        // s32: result animation progress 0-255 (nm_ovlc_08.cpp); +3 is its low byte
    A_CATEGORY = 0x800A957C,      // u32: the match category word (0x02 tag)
    A_FRAME = 0x800A9580,         // s16: the menu loop's frame counter (drives the wobble)
    A_SIDE_A = 0x800A958E,        // s16: side A's entrant of the match being played
    A_SIDE_B = 0x800A9590,        // s16: side B's entrant
    A_A9598 = 0x800A9598,         // s16: non-zero while the bracket scrolls (nm_ovlc_03: a scroll velocity)
    A_SIDE_MAP = 0x800A9808,      // u8[]: entrant -> name record (game mode 15)
    // ovl_c data.
    T_LABEL_TEXT = 0x801480D0,    // u16[]: option row n's label text (0xF125, 0xF126, 0xF128, ...)
    T_ICON_TEX = 0x80148044,      // u16[10]: kind 0x65 item n's texture (17963-17972)
    T_ICON6_TEX = 0x80148058,     // u16[8][6]: kind 0x650A's six textures per row (17973-18032)
    T_WOBBLE = 0x8014FC48,        // s32[16]: 1 1 2 2 3 3 2 2 1 1 0 0 0 0 0 0 (wobble_offsets_apply)
    T_OPTION_ROWS = 0x80150AA0,   // 20-byte option row records (see menu_option_row_draw)
    T_RULE_INDEX = 0x80150CF4,    // s8[]: screen 21: option row n -> rule byte (rows 9-18 -> 1-8 ...)
    // ovl_c bss.
    A_158168 = 0x80158168,        // s8: screen 21 (RULES): while 0 the option rows are drawn unlit (not editable)
    A_DL2 = 0x80158328,           // u32: the current vertex buffer (16 bytes a vertex)
    A_SCREEN18_SEL = 0x8015834C,  // s8[]: screen 18: option row n's chosen option (set elsewhere)
    A_SCR5_CURSOR = 0x8015897C,   // s16: screen 5's focused item (0x80158360 + 5 * 312 + 4)
    A_SCR5_ITEMS = 0x8015898C,    // u32: screen 5's item records (+20)
    // Stand-ins for the original's stack buffers (the callees take N64 addresses). Not overlapping the other
    // stand-ins (0x807FD800.., 0x807FE000.., 0x807FF000.., 0x807FFA00.., 0x807FFC00, 0x807FFE00).
    A_STK_OFS_A = 0x807FC000,     // menu_option_row_draw sp+56: s32[2] x offsets
    A_STK_OFS_B = 0x807FC008,     // menu_option_row_draw sp+64: s32[2] y offsets
    A_STK_RECT = 0x807FC010,      // menu_option_row_draw sp+40: two {s16 x, y, s, t} corners
    A_STK_ICON_XS = 0x807FC020,   // menu_icon_item_draw sp+32: s32[2]
    A_STK_ICON_YS = 0x807FC028,   // menu_icon_item_draw sp+40: s32[2]
    A_STK_BOX_XS = 0x807FC030,    // entrant_box_draw sp+32: s32[2] x0, x1
    A_STK_BOX_YS = 0x807FC038,    // entrant_box_draw sp+40: s32[2] y0, y1
    A_STK_BOX_W = 0x807FC040,     // entrant_box_draw sp+52: s32 texture width out
    A_STK_BOX_H = 0x807FC044,     // entrant_box_draw sp+56: s32 texture height out
    A_STK_CELL_XS = 0x807FC048,   // league_result_cells_draw sp+32: s32[2]
    A_STK_CELL_YS = 0x807FC050,   // league_result_cells_draw sp+40: s32[2]
};

// Item record fields read here (136 bytes; nm_ovlc_01.cpp has the layout).
enum : u32 {
    IT_76 = 76,        // s8: a row block of texture 103 (entrant_box_draw's tag strip)
    IT_84 = 84,        // s16: wobble phase
    IT_ALPHA = 86,     // u8: alpha
    IT_87 = 87,        // u8: non-zero = draw unlit (no highlight box)
    IT_KIND = 96,      // u16: kind word (high byte the drawer, low byte its parameter)
    IT_KIND_LO = 97,   // u8: the kind word's low byte
    IT_PARAM2 = 98,    // u16
    IT_TMPL = 104,     // u32: the item's template (A_TEMPLATES); its +4 is the drawers' layout record
};

constexpr u32 ITEM_SIZE = 136;

// Display-list words.
constexpr u32 G_SETCOMBINE_HI = 0xFC5196A3, G_SETCOMBINE_LO = 0x112CFE7F;  // the menus' textured combine mode
constexpr u32 G_SETPRIMCOLOR = 0xFA000000;
constexpr u32 G_QUAD_HI = 0x07000206, G_QUAD_LO = 0x00000604;  // G_QUAD of vertices 0-3
constexpr u32 G_RDPPIPESYNC = 0xE7000000;
constexpr u32 G_VTX4 = 0x01004008;                             // G_VTX, 4 vertices at 0
constexpr u32 G_SETOTHERMODE_H_TP = 0xE3001001;                // G_SETOTHERMODE_H (texture perspective), w1 0x8000
constexpr u32 G_SETSCISSOR = 0xED000000;

inline void emit(u32 &g, u32 w0, u32 w1) {
    mem_w32(g + 0, w0);
    mem_w32(g + 4, w1);
    g += 8;
}

inline u32 tmpl_rect(u32 item) { return mem_u32(mem_u32(item + IT_TMPL) + 4); }

}  // namespace

// N64 0x8012412C: draws an option row (item kind 0x86, param = the row number n): a label and a row of option boxes.
// 1. The label box: unlit (G_SETPRIMCOLOR alpha only) when item +87 is set, on screen 21 (RULES) while 0x80158168 is
//    0, or for row 7; else the pulsing highlight box behind it (ovlc_80122FBC) and prim 0x006FFF00 | alpha.
//    Wobble offsets for item +84 (tab16_offsets_get), the combine mode; row 7 alone also draws texture 17794 as a box
//    on the template rect (ovlc_8011C5D4 mode 2) and, when lit, sets the 0x006FFF00 prim again.
//    Then its label text T_LABEL_TEXT[n] (ovlc_80122ABC, text flags 53).
// 2. The options, from record T_OPTION_ROWS[n] (20 bytes: +0 u32 the option texts (u16 each), +4 s16 count, +8 u32
//    a layout of four {s16 x, y, s, t} corners (0, 1 the text rect; 2, 3 the box), +12 f32 x of option 0, +16 f32
//    x step; e.g. 50 / 40, or 46.5 / 33 for rows 8 / 9 / 20). Only when texture 17794 is ready and count > 0.
//    On screen 21 the chosen option is A_RULE_DEFAULTS[T_RULE_INDEX[n]], on screen 18 A_SCREEN18_SEL[n]: that option's
//    prim is alpha only, the others 0x808080 | alpha (grey). On other screens every option is drawn alike (the
//    "chosen" flag, s6, still holds the label's text flags 53, so it is always true).
//    Per option i: box corners 2 / 3 with x + base + step * i (f32, truncated); texture 17794 again; four vertices in
//    the vertex buffer A_DL2 (G_SETOTHERMODE_H, G_VTX, ovlc_8011BF8C with the wobble offsets added, texcoords up to
//    the texture's width / height) and G_QUAD; then the text corners 0 / 1 moved the same way and option text i.
void menu_option_row_draw(u32 *dl, u32 item, s32 param) {
    u32 g = *dl;  // sp+72
    s32 tflags = 53;  // s6
    bool unlit;
    if (mem_u8(item + IT_87) != 0)
        unlit = true;
    else if (mem_s16(A_SCREEN) == 21 && mem_s8(A_158168) == 0)
        unlit = true;
    else
        unlit = (param == 7);
    if (unlit) {
        emit(g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA));
    } else {
        ovlc_80122FBC(&g, item, tmpl_rect(item));
        emit(g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA) | 0x006FFF00u);
    }
    tab16_offsets_get(mem_s16(item + IT_84), A_STK_OFS_A, A_STK_OFS_B);
    emit(g, G_SETCOMBINE_HI, G_SETCOMBINE_LO);
    if (param == 7) {
        const u32 tex = dl_load_tex_id(&g, 17794);
        ovlc_8011C5D4(&g, tmpl_rect(item), tex, A_STK_OFS_A, A_STK_OFS_B, 2, 0);
        emit(g, G_QUAD_HI, G_QUAD_LO);
    }
    if (mem_u8(item + IT_87) == 0 && param == 7)
        emit(g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA) | 0x006FFF00u);
    ovlc_80122ABC(&g, item, tmpl_rect(item), mem_u16(T_LABEL_TEXT + 2u * (u32)param), tflags, 0);

    const u32 rec = T_OPTION_ROWS + 20u * (u32)param;  // s1
    const u32 tex = dl_load_tex_id(&g, 17794);         // s2 (only tested here)
    s32 sel_idx = param;                               // s5
    if (mem_s16(A_SCREEN) == 21)
        sel_idx = mem_s8(T_RULE_INDEX + (u32)param);
    if (tex != 0 && mem_s16(rec + 4) > 0) {
        s32 chosen = tflags;  // s6: still 53 unless screen 18 / 21 sets it
        for (s32 i = 0; i < mem_s16(rec + 4); i++) {
            const s16 screen = mem_s16(A_SCREEN);
            if (screen == 18)
                chosen = (mem_s8(A_SCREEN18_SEL + (u32)sel_idx) == i);
            else if (screen == 21)
                chosen = (mem_s8(A_RULE_DEFAULTS + (u32)sel_idx) == i);
            if (chosen != 0)
                emit(g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA));
            else
                emit(g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA) | 0x80808000u);

            // The box: layout corners 2 and 3 (+16 .. +31), x moved to option i.
            const f32 fi = (f32)i;
            for (u32 j = 0; j < 2; j++) {
                const u32 e = mem_u32(rec + 8) + 8u * j;
                f32 x = (f32)mem_s16(e + 16) + mem_f32(rec + 12);
                x = x + mem_f32(rec + 16) * fi;
                const u32 d = A_STK_RECT + 8u * j;
                mem_w16(d + 0, (u16)(s32)x);
                mem_w16(d + 2, mem_u16(mem_u32(rec + 8) + 8u * j + 18));
                mem_w16(d + 4, mem_u16(mem_u32(rec + 8) + 8u * j + 20));
                mem_w16(d + 6, mem_u16(mem_u32(rec + 8) + 8u * j + 22));
            }
            const u32 t = dl_load_tex_id(&g, 17794);  // s2; not tested (a missing texture reads its size at 4 / 6)
            const u32 c = g;
            g += 16;
            mem_w32(c + 4, 0x8000);
            mem_w32(c + 0, G_SETOTHERMODE_H_TP);
            mem_w32(c + 8, G_VTX4);
            mem_w32(c + 12, virt_to_phys(mem_u32(A_DL2)));
            const u32 vtx = mem_u32(A_DL2);
            const s32 x0 = mem_s16(A_STK_RECT + 0) + mem_s32(A_STK_OFS_A + 0);
            const s32 y0 = mem_s16(A_STK_RECT + 2) + mem_s32(A_STK_OFS_B + 0);
            const s32 x1 = mem_s16(A_STK_RECT + 8) + mem_s32(A_STK_OFS_A + 4);
            const s32 y1 = mem_s16(A_STK_RECT + 10) + mem_s32(A_STK_OFS_B + 4);
            const s32 tw = mem_u16(t + 4);
            const s32 th = mem_u16(t + 6);
            mem_w32(A_DL2, vtx + 16);
            ovlc_8011BF8C(vtx, x0, y0, x1, y1, 0, 0, tw, th);
            mem_w32(A_DL2, mem_u32(A_DL2) + 48);
            emit(g, G_QUAD_HI, G_QUAD_LO);

            // The text: layout corners 0 and 1, moved the same way.
            for (u32 j = 0; j < 2; j++) {
                const u32 e = mem_u32(rec + 8) + 8u * j;
                f32 x = (f32)mem_s16(e + 0) + mem_f32(rec + 12);
                x = x + mem_f32(rec + 16) * fi;
                const u32 d = A_STK_RECT + 8u * j;
                mem_w16(d + 0, (u16)(s32)x);
                mem_w16(d + 2, mem_u16(mem_u32(rec + 8) + 8u * j + 2));
                mem_w16(d + 4, mem_u16(mem_u32(rec + 8) + 8u * j + 4));
                mem_w16(d + 6, mem_u16(mem_u32(rec + 8) + 8u * j + 6));
            }
            ovlc_80122ABC(&g, item, A_STK_RECT, mem_u16(mem_u32(rec + 0) + 2u * (u32)i), 53, 0);
        }
    }
    *dl = g;
}

// N64 0x80124688: empty (jr ra). No caller found in ovl_c's code (maybe a table entry).
void ovlc_80124688() {}

// N64 0x80124690: empty (jr ra): the drawer of item kind 0x62 (menu_item_draw_kind), which draws nothing.
void menu_item_draw_empty(u32 *dl, u32 item) {
    (void)dl;
    (void)item;
}

// N64 0x80124698: draws an icon item (kind 0x65, param n): the combine mode, then
// - kind word 0x650A: prim alpha, then six textures T_ICON6_TEX[row][0..5], row = the low nibble of the kind word of
//   screen 5's focused item, each as a box on the next 16-byte rect of the template layout (ovlc_8011C5D4 mode 0,
//   wobble offsets of item +84 recomputed for each) and G_QUAD;
// - else: unlit (prim alpha) when item +87 is set, else the pulsing highlight box (ovlc_80122FBC) and prim
//   0x006FFF00 | alpha; then texture T_ICON_TEX[n] as one box (ovlc_8011C5D4 mode +87 == 0) and G_QUAD.
// Ends with G_RDPPIPESYNC.
void menu_icon_item_draw(u32 *dl, u32 item, s32 param) {
    u32 rect = tmpl_rect(item);  // s3
    const u32 a0 = *dl;
    mem_w32(a0 + 0, G_SETCOMBINE_HI);
    mem_w32(a0 + 4, G_SETCOMBINE_LO);
    u32 g = a0 + 8;  // sp+48
    if (mem_u16(item + IT_KIND) == 0x650A) {
        mem_w32(a0 + 8, G_SETPRIMCOLOR);
        mem_w32(a0 + 12, mem_u8(item + IT_ALPHA));
        g = a0 + 16;
        const s32 n = mem_s16(A_SCR5_CURSOR);
        const u32 kw = mem_u16(mem_u32(A_SCR5_ITEMS) + (u32)n * ITEM_SIZE + IT_KIND);
        const s32 row = (s32)(kw & 0xF) * 6;  // s5
        for (s32 k = 0; k < 6;) {
            tab16_offsets_get(mem_s16(item + IT_84), A_STK_ICON_XS, A_STK_ICON_YS);
            const s32 file = mem_u16(T_ICON6_TEX + 2u * (u32)(row + k));
            k++;
            const u32 tex = dl_load_tex_id(&g, file);
            ovlc_8011C5D4(&g, rect, tex, A_STK_ICON_XS, A_STK_ICON_YS, 1, 0);
            rect += 16;
            emit(g, G_QUAD_HI, G_QUAD_LO);
        }
    } else {
        if (mem_u8(item + IT_87) != 0) {
            mem_w32(a0 + 8, G_SETPRIMCOLOR);
            mem_w32(a0 + 12, mem_u8(item + IT_ALPHA));
            g = a0 + 16;
        } else {
            ovlc_80122FBC(&g, item, rect);
            emit(g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA) | 0x006FFF00u);
        }
        tab16_offsets_get(mem_s16(item + IT_84), A_STK_ICON_XS, A_STK_ICON_YS);
        const s32 lit = (mem_u8(item + IT_87) == 0);  // s1 (read before the call)
        const u32 tex = dl_load_tex_id(&g, mem_u16(T_ICON_TEX + 2u * (u32)param));
        ovlc_8011C5D4(&g, rect, tex, A_STK_ICON_XS, A_STK_ICON_YS, 1, lit);
        emit(g, G_QUAD_HI, G_QUAD_LO);
    }
    emit(g, G_RDPPIPESYNC, 0);
    *dl = g;
}

// N64 0x80124914: ovl_c's own copy of tab16_offsets_apply (0x800DAC40) on its static table T_WOBBLE (indices & 15):
// a[0] -= T[i], a[1] += T[i - 3], b[0] -= T[i - 4], b[1] += T[i - 7]. A small wobble of a rect driven by a frame
// counter. (The original also opens and closes an unused 24-byte stack frame.)
void wobble_offsets_apply(s32 i, u32 a, u32 b) {
    mem_w32(a + 0, (u32)(mem_s32(a + 0) - mem_s32(T_WOBBLE + 4u * ((u32)i & 0xF))));
    i -= 3;
    mem_w32(a + 4, (u32)(mem_s32(a + 4) + mem_s32(T_WOBBLE + 4u * ((u32)i & 0xF))));
    i -= 1;
    const s32 b0 = mem_s32(b + 0) - mem_s32(T_WOBBLE + 4u * ((u32)i & 0xF));
    i -= 3;
    const s32 b1 = mem_s32(b + 4);  // read before b[0] is stored
    mem_w32(b + 0, (u32)b0);
    mem_w32(b + 4, (u32)(b1 + mem_s32(T_WOBBLE + 4u * ((u32)i & 0xF))));
}

// N64 0x801249AC: draws an entrant's name box (a bracket / table entry). r = the layout record (template +4: s16
// coordinates at +0 ... +58), xo / yo added to all of them, flags = the item's kind low byte (low nibble the entrant e)
// plus: 0x100 the entrant plays the current match, 0x200 / 0x400 grey prims, 0x40 the tag strip, 0x10 no tag strip,
// 0x800 the box only. `unused` (the caller's sp+20: 101 / 102) is not read.
// 1. Unless 0x800: with 0x100, a glow behind the box: texture 17795 (ovlc_8011D894, prim alpha) as a quad over
//    x (r+48, r+56), y (r+50, r+58) wobbled by the frame counter (wobble_offsets_apply), then pipe sync, texture
//    perspective, prim alpha.
// 2. The box texture `tex` (when non-zero) over x (r+0, r+24), y (r+18, r+26) when alt_rows else (r+2, r+10).
// 3. Unless 0x800: 0x400 sets prim grey 64; the tag strip (0x40 without 0x10): 32 rows of texture 103 from row
//    16 * item +76, a 31 x 15 quad at x (r+32, r+8) when the kind word has 0x80 else (r+16, r+40), y (r+2, r+10),
//    wobbled (tab16_offsets_apply) when 0x100; 0x200 sets prim grey 128; then the name at x (r+8, r+16):
//    game mode 15 the 24-byte name record A_SIDE_MAP[e]; game mode 14 with e >= 10 text 0xF15D; else side_name(e)
//    with text flag 0x400 added when entrant_attire(e, or 2e in tag) has bit 0x10. Text flags 48; drawn with the
//    text palette (text_dl_tlut), fitted into 96 (ovlc_8011CD58) and ovlc_8011CE80.
void entrant_box_draw(u32 *dl, u32 item, u32 r, u32 flags, s32 tex, s32 unused, s32 xo, s32 yo, s32 alt_rows) {
    (void)unused;
    u32 g = *dl;  // sp+48
    mem_w32(A_STK_BOX_XS + 0, (u32)(mem_s16(r + 48) + xo));
    mem_w32(A_STK_BOX_XS + 4, (u32)(mem_s16(r + 56) + xo));
    mem_w32(A_STK_BOX_YS + 0, (u32)(mem_s16(r + 50) + yo));
    mem_w32(A_STK_BOX_YS + 4, (u32)(mem_s16(r + 58) + yo));
    wobble_offsets_apply(mem_s16(A_FRAME), A_STK_BOX_XS, A_STK_BOX_YS);
    if (!(flags & 0x800) && (flags & 0x100)) {
        if (ovlc_8011D894(&g, mem_u32(A_DL2), 17795, A_STK_BOX_W, A_STK_BOX_H, 10, mem_u8(item + IT_ALPHA), -1) != 0) {
            const u32 c = g;
            g += 8;
            mem_w32(c + 0, G_VTX4);
            mem_w32(c + 4, virt_to_phys(mem_u32(A_DL2)));
            const u32 vtx = mem_u32(A_DL2);
            mem_w32(A_DL2, vtx + 16);
            ovlc_8011C004(vtx, A_STK_BOX_XS, A_STK_BOX_YS, 0, 0, mem_s32(A_STK_BOX_W), mem_s32(A_STK_BOX_H));
            mem_w32(A_DL2, mem_u32(A_DL2) + 48);
            emit(g, G_QUAD_HI, G_QUAD_LO);
            emit(g, G_RDPPIPESYNC, 0);
            emit(g, G_SETOTHERMODE_H_TP, 0x8000);
            emit(g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA));
        }
    }
    mem_w32(A_STK_BOX_XS + 0, (u32)(mem_s16(r + 0) + xo));
    mem_w32(A_STK_BOX_XS + 4, (u32)(mem_s16(r + 24) + xo));
    if (alt_rows != 0) {
        mem_w32(A_STK_BOX_YS + 0, (u32)(mem_s16(r + 18) + yo));
        mem_w32(A_STK_BOX_YS + 4, (u32)(mem_s16(r + 26) + yo));
    } else {
        mem_w32(A_STK_BOX_YS + 0, (u32)(mem_s16(r + 2) + yo));
        mem_w32(A_STK_BOX_YS + 4, (u32)(mem_s16(r + 10) + yo));
    }
    if (tex != 0)
        ovlc_80122D88(&g, tex, A_STK_BOX_XS, A_STK_BOX_YS);
    if (!(flags & 0x800)) {
        if (flags & 0x400) {
            const u32 c = g;
            g += 8;
            ovlc_8011BD60(c, 64, mem_u8(item + IT_ALPHA));
        }
        mem_w32(A_STK_BOX_YS + 0, (u32)(mem_s16(r + 2) + yo));
        mem_w32(A_STK_BOX_YS + 4, (u32)(mem_s16(r + 10) + yo));
        const s32 e = (s32)(flags & 0xF);  // s3
        if ((flags & 0x40) && !(flags & 0x10)) {
            if (dl_load_tex_id_rows(&g, (s32)((u32)mem_s8(item + IT_76) << 4), 32, 103) != 0) {
                if (mem_u16(item + IT_KIND) & 0x80) {
                    mem_w32(A_STK_BOX_XS + 0, (u32)(mem_s16(r + 32) + xo));
                    mem_w32(A_STK_BOX_XS + 4, (u32)(mem_s16(r + 8) + xo));
                } else {
                    mem_w32(A_STK_BOX_XS + 0, (u32)(mem_s16(r + 16) + xo));
                    mem_w32(A_STK_BOX_XS + 4, (u32)(mem_s16(r + 40) + xo));
                }
                if (flags & 0x100)
                    tab16_offsets_apply(mem_s16(A_FRAME), A_STK_BOX_XS, A_STK_BOX_YS);
                ovlc_8011CA60(&g, A_STK_BOX_XS, A_STK_BOX_YS, 0, 0, 31, 15);
                mem_w32(A_STK_BOX_YS + 0, (u32)(mem_s16(r + 2) + yo));
                mem_w32(A_STK_BOX_YS + 4, (u32)(mem_s16(r + 10) + yo));
            }
        }
        mem_w32(A_STK_BOX_XS + 0, (u32)(mem_s16(r + 8) + xo));
        mem_w32(A_STK_BOX_XS + 4, (u32)(mem_s16(r + 16) + xo));
        if (flags & 0x200) {
            const u32 c = g;
            g += 8;
            ovlc_8011BD60(c, 128, mem_u8(item + IT_ALPHA));
        }
        s32 tflags = 48;  // s1
        u32 key;          // s0: a string address
        if (game_mode_get() == 15) {
            key = A_NAMES24 + 24u * mem_u8(A_SIDE_MAP + (u32)e);
        } else if (game_mode_get() == 14 && e >= 10) {
            key = text_id_string(0xF15D);
        } else {
            key = side_name(e);
            const u32 idx = (mem_u32(A_CATEGORY) & 0x2) ? (u32)(e << 1) : (u32)e;
            if (entrant_attire(idx) & 0x10)
                tflags |= 0x400;
        }
        const u32 res = res_acquire((s32)key, tflags);
        if (res != 0) {
            text_dl_tlut(&g);
            const s32 w = ovlc_8011CD58(res, A_STK_BOX_XS, 96);
            ovlc_8011CE80(&g, res, A_STK_BOX_XS, A_STK_BOX_YS, 4, w);
        }
    }
    *dl = g;
}

// N64 0x80124E50: draws a tournament bracket entry (item kind 0x13; e = the kind word's low nibble, the entrant).
// Pipe sync and prim black | alpha (ovlc_8011BD60), the combine mode. Flag 0x100 when e is side A or B of the match
// being played (0x800A958E / 0x800A9590). By the tournament kind (0x800A10F8):
//   1: nothing more (and *dl NOT written back, so the three commands are dropped) when item +98 is set; while
//      0x800A9598 is non-zero a scissor (0, 74)-(480, 193) (G_SETSCISSOR 0x128 / 0x780, 0x304 in quarter pixels)
//      and alt_rows -1, else alt_rows 1; box texture 79 for odd e, 81 for even;
//   2: e < 5 texture 81, 5-9 79, 10+ texture 77 and the marker forced;
//   other: texture 17796.
// With 0x100: when the kind word has (bits 0x30) == 0x20 or the marker is forced, a marker sprite (ovlc_8011EBB0)
// code 0x8119 (forced), else by the kind word 0x40: 0x811A when bit 0x80 is set, 0x811B when clear, else 0x8119.
// Then entrant_box_draw (flags = kind low byte | 0x100), pipe sync, and with the scissor its reset to (0, 0)-(480, 240).
void bracket_entrant_item_draw(u32 *dl, u32 item) {
    const u32 rect = tmpl_rect(item);  // s7
    u32 g = *dl;                       // sp+56
    const u16 kw = mem_u16(item + IT_KIND);
    s32 scissor = 0;  // s4
    mem_w32(g + 0, G_RDPPIPESYNC);
    mem_w32(g + 4, 0);
    const u32 c = g + 8;
    g += 16;
    s32 s5 = 101;  // passed on, never read
    const s32 e = kw & 0xF;  // s1
    ovlc_8011BD60(c, 0, mem_u8(item + IT_ALPHA));
    emit(g, G_SETCOMBINE_HI, G_SETCOMBINE_LO);
    u32 flags = mem_u8(item + IT_KIND_LO);  // s3
    s32 forced = 0;  // a2
    if (e == mem_s16(A_SIDE_A) || e == mem_s16(A_SIDE_B))
        flags |= 0x100;
    s32 tex;  // s0
    const s32 kind = mem_s32(A_BRACKET_KIND);
    if (kind == 1) {
        if (mem_u16(item + IT_PARAM2) != 0)
            return;  // *dl left unchanged
        if (mem_s16(A_A9598) != 0) {
            scissor = -1;
            emit(g, G_RDPPIPESYNC, 0);
            emit(g, G_SETSCISSOR | 0x128, 0x00780304);
        } else {
            scissor = 1;
        }
        tex = (e & 1) ? 79 : 81;
    } else if (kind == 2) {
        s5 = 102;
        if (e < 10) {
            tex = (e < 5) ? 81 : 79;
        } else {
            tex = 77;
            forced = 1;
        }
    } else {
        tex = 17796;
    }
    if (flags & 0x100) {
        const bool k20 = (mem_u32(item + IT_KIND) & 0x00300000u) == 0x00200000u;  // kind word bits 0x30 == 0x20
        if ((s32)k20 | forced) {
            s32 code = 0x8119;
            if (forced == 0) {
                const u16 k = mem_u16(item + IT_KIND);
                if (k & 0x40)
                    code = (k & 0x80) ? 0x811A : 0x811B;
            }
            ovlc_8011EBB0(&g, code, 0, mem_s16(A_FRAME), 0, 0);
        }
    }
    entrant_box_draw(&g, item, rect, flags, tex, s5, 0, 0, scissor);
    emit(g, G_RDPPIPESYNC, 0);
    if (scissor < 0)
        emit(g, G_SETSCISSOR, 0x007803C0);
    *dl = g;
}

// N64 0x801250D0: draws the league table's result cells of entrants a and b (called by kind 0x10's drawer,
// 0x801252B0): the table is a grid of 14-pixel cells scrolled by (col0, row0) cells, 9 x 9 visible. Prim alpha =
// the result animation's progress (0x800A110C low byte); the cells grow from 7 pixels in by
// k = (255 - progress) * 14 / 510. Two passes: (row a, column b, pair_result_get(b, a)) and the mirror (row b,
// column a, pair_result_get(a, b)); a visible cell gets pipe sync and the result icon: rows 16 * result .. +15 of the
// loaded texture as a 15 x 15 quad (ovlc_8011CA60) over x ((col - 4) * 14 - k, (col - 3) * 14 + k),
// y ((row - 4) * 14 - k, (row - 3) * 14 + k).
void league_result_cells_draw(u32 *dl, s32 a, s32 b, s32 col0, s32 row0) {
    u32 g = *dl;
    mem_w32(g + 0, G_SETPRIMCOLOR);
    mem_w32(g + 4, mem_u8(A_ANIM_T + 3));
    g += 8;  // sp+48
    const s32 v = (255 - mem_s32(A_ANIM_T)) * 14;
    const s32 k = v / 510;  // s2 (signed, truncating)
    for (s32 pass = 0; pass < 2; pass++) {
        s32 row, col, res;
        if (pass == 0) {
            row = a - row0;
            col = b - col0;
            res = pair_result_get(b, a);
        } else {
            row = b - row0;
            col = a - col0;
            res = pair_result_get(a, b);
        }
        const s32 t0 = res << 4;
        if (!((u32)row < 9u) || col < 0)
            continue;
        if (!(col < 9))
            continue;
        mem_w32(A_STK_CELL_XS + 0, (u32)((col - 4) * 14 - k));
        mem_w32(A_STK_CELL_XS + 4, (u32)((col - 3) * 14 + k));
        mem_w32(A_STK_CELL_YS + 0, (u32)((row - 4) * 14 - k));
        mem_w32(A_STK_CELL_YS + 4, (u32)((row - 3) * 14 + k));
        emit(g, G_RDPPIPESYNC, 0);
        ovlc_8011CA60(&g, A_STK_CELL_XS, A_STK_CELL_YS, 0, t0, 15, t0 + 15);
    }
    *dl = g;
}

}  // namespace nm
