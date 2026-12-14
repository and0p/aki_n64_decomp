// ovl_c (the menus) 0x8012096C-0x80121BA0: menu item drawers called from menu_item_draw_kind (0x80106B14) for
// kinds 0x31 / 0x33 (a wrestler row, the 8-row wrestler list), 0x34 (the Pay Per View card list), 0x7B (an icon
// panel), 0x7C (a six-line text panel with a pulsing cursor box) and 0x83, plus their helpers. Static decomp from the
// asm (ovl_c IDA build), not yet run against a recording.
#include "nm_ovlc_23.h"
#include "nm_libultra.h"           // virt_to_phys
#include "nm_main_attires.h"       // wrestler_roster_word, roster_group_of
#include "nm_main_text_objects.h"  // text_dl_tlut
#include "nm_ovla_01.h"            // tab16_offsets_apply
#include "nm_ovla_05.h"            // res_acquire
#include "nm_ovla_06.h"            // dl_load_tex_id_wrap
#include "nm_strings.h"            // string_get_a

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_GROUP_NAMES = 0x800A99B6,  // roster group records (0x800A9990, 56 bytes) + 38: the group's name (guess)
    A_CARD_USED = 0x800BD5AA,    // s16: Pay Per View card entry (0x800BD5A8, 34 bytes each) + 2; 0 = empty entry
    // ovl_a bss
    A_ORDER_BUF = 0x800F612C,    // u32: 1020-byte block of 10-byte wrestler records (wrestler_order_alloc)
    A_ORDER_IDX = 0x800F6130,    // u32: 102-byte block: the displayed order of the wrestler indices
    A_TEX_ENTRIES = 0x800F612C,  // the same address read as 4-byte entries {u16 texture file, u8, s8 flag}: see
                                 //   item_tex_row_draw (entries 0-2 overlap the two pointers and the save pointer)
    // ovl_c bss
    A_PANEL_FRAME = 0x8014FCF8,  // s32: text_panel_draw's frame counter (drives the cursor box's pulse)
    A_LIST_TOTAL = 0x801581F4,   // s32: number of lines of the text panel's list (scroll bar shown from 7)
    A_CUR_COL = 0x801582A0,      // s32: text panel cursor column (15 or more: no cursor box)
    A_CUR_ROW = 0x801582A4,      // s32: text panel cursor row (14-pixel rows)
    A_VTX_POOL = 0x80158328,     // u32: the menu vertex pool write pointer (ovlc_03's "second buffer")

    // Stand-ins for the original's stack (sp+16 / sp+24 of icon_panel_draw), which tab16_offsets_apply reads and
    // writes in RAM.
    A_STK_XS = 0x807FE7C0,       // s32[2]
    A_STK_YS = 0x807FE7C8,       // s32[2]
};

// Item record fields used here (136 bytes; see nm_ovlc_01.cpp): +84 s16 phase for tab16_offsets_apply, +86 u8
// alpha, +87 u8 grey level, +96 u16 kind word (+97 its low byte, the drawer's parameter), +98 u16 second
// parameter, +104 the template (its +4 is the coordinate list `pts`: s16 values read at fixed byte offsets),
// +116 s16.
enum : u32 {
    IT_84 = 84, IT_ALPHA = 86, IT_GREY = 87, IT_KIND = 96, IT_PARAM = 97, IT_PARAM2 = 98, IT_TMPL = 104,
    IT_116 = 116,
};

// Text slot (res_acquire on a string): +4 the bitmap (KSEG0 address), +12 s16 width, +14 s16 rows.
enum : u32 { T_BITMAP = 4, T_W = 12, T_H = 14 };

inline u32 item_pts(u32 item) { return mem_u32(mem_u32(item + IT_TMPL) + 4); }

inline void dl_cmd(u32 at, u32 w0, u32 w1) {
    mem_w32(at + 0, w0);
    mem_w32(at + 4, w1);
}

}  // namespace

// N64 0x8012096C: draws 1-3 textures side by side across the box xs[0]..xs[1] x ys[0]..ys[1]. kind 21: three
// textures from entries 0-2 of A_TEX_ENTRIES, s 40..87 each; kind 22: two from entries 0-1, s 32..95; any other kind:
// one, entry `kind`, s 0..127. Each texture is loaded with dl_load_tex_id_wrap(file, cms 1 (mirror), cmt 0, masks 6,
// maskt 0), i.e. 64 texels mirrored to 128, so the pieces show its centre; t 0..31. Piece i spans
// xs[0] + (xs[1] - xs[0]) * i / n to xs[0] + (xs[1] - xs[0]) * (i + 1) / n. A texture that is not loaded is skipped.
void item_tex_row_draw(u32 *dl, s32 kind, const s32 *xs, const s32 *ys) {
    u32 g = *dl;  // sp+40
    s32 first = kind;  // s5
    s32 n;             // s1
    s32 half;          // s3
    if (kind == 21) {
        first = 0;
        n = 3;
        half = 24;
    } else if (kind == 22) {
        first = 0;
        n = 2;
        half = 32;
    } else {
        n = 1;
        half = 64;
    }
    for (s32 i = 0; i < n; i++) {
        const s32 tex = mem_u16(A_TEX_ENTRIES + 4u * (u32)(first + i));
        if (dl_load_tex_id_wrap(&g, tex, 1, 0, 6, 0) == 0)
            continue;
        s32 bx[2];  // sp+32
        bx[0] = xs[0] + (xs[1] - xs[0]) * i / n;
        bx[1] = xs[0] + (xs[1] - xs[0]) * (i + 1) / n;
        ovlc_8011CA60(&g, bx, ys, 64 - half, 0, half + 63, 31);
    }
    *dl = g;
}

// N64 0x80120B48: the box of list row `row` from a coordinate list: x from pts +0 / +24, y from pts +2 / +26 moved
// down 14 * (row + 1). With flags & 0x80 the rows wrap every 7 (y uses row % 7) and one x is cleared: xs[1] for
// rows 0-6, xs[0] for rows 7 and up (a two-column list). Nothing in ovl_c calls it (no jal, no pointer to it).
void list_row_rect(u32 pts, s32 *xs, s32 *ys, s32 row, s32 flags) {
    xs[0] = mem_s16(pts + 0);
    xs[1] = mem_s16(pts + 24);
    if (flags & 0x80) {
        const s32 off = ((row % 7) * 2 + 2) * 7;
        ys[0] = mem_s16(pts + 2) + off;
        ys[1] = mem_s16(pts + 26) + off;
        if (row < 7)
            xs[1] = 0;
        else
            xs[0] = 0;
    } else {
        const s32 off = (row * 2 + 2) * 7;
        ys[0] = mem_s16(pts + 2) + off;
        ys[1] = mem_s16(pts + 26) + off;
    }
}

// N64 0x80120C00: kind 0x7B: an icon panel. G_SETCOMBINE (0xFC5196A3, 0x112CFE7F), then the box pts +16 / +24 (x)
// by +18 / +26 (y) jiggled by tab16_offsets_apply(item +84) gets a background texture: 79 when the s8 at
// A_TEX_ENTRIES + 4 * param + 3 is negative, else 80 (param = item +97). Then item_tex_row_draw(param) on the
// unjiggled box.
void icon_panel_draw(u32 *dl, u32 item) {
    const u32 pts = item_pts(item);  // s1
    u32 g = *dl;
    dl_cmd(g, 0xFC5196A3, 0x112CFE7F);  // G_SETCOMBINE
    mem_w32(A_STK_XS + 0, (u32)mem_s16(pts + 16));
    mem_w32(A_STK_YS + 0, (u32)mem_s16(pts + 18));
    mem_w32(A_STK_XS + 4, (u32)mem_s16(pts + 24));
    mem_w32(A_STK_YS + 4, (u32)mem_s16(pts + 26));
    g += 8;  // sp+32
    tab16_offsets_apply(mem_s16(item + IT_84), A_STK_XS, A_STK_YS);
    const s32 param = mem_u8(item + IT_PARAM);  // s3
    const s32 tex = mem_s8(A_TEX_ENTRIES + 4u * (u32)param + 3) < 0 ? 79 : 80;
    s32 xs[2] = {mem_s32(A_STK_XS + 0), mem_s32(A_STK_XS + 4)};  // sp+16
    s32 ys[2] = {mem_s32(A_STK_YS + 0), mem_s32(A_STK_YS + 4)};  // sp+24
    ovlc_80122D88(&g, tex, xs, ys);
    xs[0] = mem_s16(pts + 16);
    ys[0] = mem_s16(pts + 18);
    xs[1] = mem_s16(pts + 24);
    ys[1] = mem_s16(pts + 26);
    item_tex_row_draw(&g, param, xs, ys);
    *dl = g;
}

// N64 0x80120D18: kind 0x83: only G_SETCOMBINE (0xFC5196A3, 0x112CFE7F) and text_dl_tlut. (It also copies the box
// pts +16 / +18 / +24 / +26 into its outgoing argument slots sp+16..sp+28, which text_dl_tlut does not read.)
void text_setup_draw(u32 *dl, u32 item) {
    (void)item;
    u32 g = *dl;  // sp+32
    dl_cmd(g, 0xFC5196A3, 0x112CFE7F);  // G_SETCOMBINE
    g += 8;
    text_dl_tlut(&g);
    *dl = g;
}

// N64 0x80120D98: one wrestler row, moved down by dy. Prim colour (grey item +87, alpha item +86), G_SETCOMBINE,
// G_SETPRIMCOLOR (0, 0, 0, 128). Row y range pts +10 .. pts +82 (+ dy). Background: striped rows (the list) get six
// textures alternating 17808 / 17809 between the x values pts +8, +16, ... +56; a single row gets texture 74 from
// pts +0 to pts +72. Then prim colour (0, 0, 0, item alpha), text_dl_tlut, and texts (ovlc_8011D5C8, a2 48):
//   striped: the wrestler's record text (ovlc_80112DD8(order record, 1)) at (pts +0, pts +56), a6 144;
//   single: the record text (variant 0) at (pts +96, pts +48), a6 128, then, unless the roster word's group nibble
//           (& 0xF00) is 0xD00 or more, the roster group's name at (pts +104, pts +72), a6 96;
//   both: the short name string_get_a(roster word, 0), a6 128, at (pts +8, pts +0) striped, (pts +0, pts +24) single.
// The order record is A_ORDER_BUF + 10 * wrestler.
void wrestler_row_draw(u32 *dl, u32 item, s32 wrestler, s32 dy, s32 striped) {
    u32 g = *dl;                     // sp+48
    const u32 pts = item_pts(item);  // s2
    const s32 roster = wrestler_roster_word(wrestler);  // s5
    u32 c = g;
    g += 8;
    ovlc_8011BD60(c, mem_u8(item + IT_GREY), mem_u8(item + IT_ALPHA));
    dl_cmd(g + 0, 0xFC5196A3, 0x112CFE7F);  // G_SETCOMBINE
    dl_cmd(g + 8, 0xFA000000, 128);         // G_SETPRIMCOLOR (0, 0, 0, 128)
    const s32 ys[2] = {mem_s16(pts + 10) + dy, mem_s16(pts + 82) + dy};  // sp+40
    g += 16;
    s32 xs[2];  // sp+32
    if (striped) {
        for (s32 i = 0; i < 6; i++) {
            xs[0] = mem_s16(pts + 8 + 8u * (u32)i);
            xs[1] = mem_s16(pts + 16 + 8u * (u32)i);
            ovlc_80122D88(&g, (i & 1) ? 17809 : 17808, xs, ys);
        }
    } else {
        xs[0] = mem_s16(pts + 0);
        xs[1] = mem_s16(pts + 72);
        ovlc_80122D88(&g, 74, xs, ys);
    }
    c = g;
    g += 8;
    ovlc_8011BD60(c, 0, mem_u8(item + IT_ALPHA));
    text_dl_tlut(&g);
    if (striped) {
        const u32 rec = mem_u32(A_ORDER_BUF) + (u32)(wrestler * 10);
        xs[0] = mem_s16(pts + 0);
        xs[1] = mem_s16(pts + 56);
        ovlc_8011D5C8(&g, ovlc_80112DD8(rec, 1), 48, xs, ys, 0, 144);
        xs[0] = mem_s16(pts + 8);
        xs[1] = mem_s16(pts + 0);
    } else {
        const u32 rec = mem_u32(A_ORDER_BUF) + (u32)(wrestler * 10);
        xs[0] = mem_s16(pts + 96);
        xs[1] = mem_s16(pts + 48);
        ovlc_8011D5C8(&g, ovlc_80112DD8(rec, 0), 48, xs, ys, 0, 128);
        if ((roster & 0xF00) < 3328) {
            xs[0] = mem_s16(pts + 104);
            xs[1] = mem_s16(pts + 72);
            const s32 grp = roster_group_of(roster);
            ovlc_8011D5C8(&g, A_GROUP_NAMES + (u32)(grp * 56), 48, xs, ys, 0, 96);
        }
        xs[0] = mem_s16(pts + 0);
        xs[1] = mem_s16(pts + 24);
    }
    ovlc_8011D5C8(&g, string_get_a(roster, 0), 48, xs, ys, 0, 128);
    *dl = g;
}

// N64 0x80121080: kind 0x31: a single wrestler row for wrestler index item +97 (not striped, no offset).
void wrestler_one_draw(u32 *dl, u32 item) {
    u32 g = *dl;  // sp+40
    wrestler_row_draw(&g, item, mem_u8(item + IT_PARAM), 0, 0);
    *dl = g;
}

// N64 0x801210C4: kind 0x33: the wrestler list: 8 striped rows, 16 pixels apart from dy -16, for the wrestlers at
// positions item +97 .. +7 of the order A_ORDER_IDX; then the scroll bar (first item +97, 8 visible, item +98 in
// all) at x pts +72 .. +80, y pts +74 - 16 .. pts +82 + 96.
void wrestler_list_draw(u32 *dl, u32 item) {
    u32 g = *dl;                                // sp+40
    const s32 first = mem_u8(item + IT_PARAM);  // s3
    s32 dy = -16;                               // s1
    for (s32 i = 0; i < 8; i++) {
        const s32 w = mem_u8(mem_u32(A_ORDER_IDX) + (u32)(first + i));
        wrestler_row_draw(&g, item, w, dy, 1);
        dy += 16;
    }
    const u32 pts = item_pts(item);
    const s32 xs[2] = {mem_s16(pts + 72), mem_s16(pts + 80)};             // sp+24
    const s32 ys[2] = {mem_s16(pts + 74) - 16, mem_s16(pts + 82) + 96};   // sp+32
    ovlc_8011E2B4(&g, first, 8, mem_u16(item + IT_PARAM2), xs, ys);
    *dl = g;
}

// N64 0x801211D4: kind 0x34: the Pay Per View card list: entries item +97 .. +3 of the card (0x800BD5A8, 34 bytes
// each) whose s16 +2 is nonzero are drawn by ovlc_8012C85C(flags 129); with 5 or more entries (item +98) the scroll
// bar (4 visible) at x pts +96 .. +104, y pts +98 - 38 .. pts +98 + 114.
void card_list_draw(u32 *dl, u32 item) {
    u32 g = *dl;                                // sp+40
    const s32 first = mem_u8(item + IT_PARAM);  // s2
    for (s32 i = 0; i < 4; i++) {
        const s32 e = first + i;
        if (mem_s16(A_CARD_USED + (u32)(e * 34)) != 0)
            ovlc_8012C85C(&g, item, e, 129);
    }
    if (mem_u16(item + IT_PARAM2) >= 5) {
        const u32 pts = item_pts(item);
        const s32 xs[2] = {mem_s16(pts + 96), mem_s16(pts + 104)};  // sp+24
        const s32 y = mem_s16(pts + 98);
        const s32 ys[2] = {y - 38, y + 114};                          // sp+32
        ovlc_8011E2B4(&g, first, 4, mem_u16(item + IT_PARAM2), xs, ys);
    }
    *dl = g;
}

// N64 0x801212D8: kind 0x7C: a six-line text panel (list kind = item +97, 64-73 known to ovlc_80113814) with a
// cursor box. Steps:
//  1. A_PANEL_FRAME += 1. G_RDPPIPESYNC, G_SETCOMBINE, prim colour (0, 0, 0, alpha / 2).
//     `top` = item +116 (s16) for list kind 69, else item +98: passed to the scroll bar and ovlc_80113814.
//  2. When A_CUR_COL < 15: the cursor cell x0..x1 from the column c by list kind: 64: 208c/5 .. 208(c+1)/5;
//     68, 72: /6; 69: /7; 73: /3; others: n = 2c (+1 from c 5, +1 more from c 10; 2c + 2 when kind & 0x80),
//     208n/32 .. 208(n+2)/32. y0..y1 = 14 r .. 14 r + 14 (r = A_CUR_ROW). The pulse d = ((frame / 2) & 3) + 3.
//     G_VTX of 12 vertices from the pool into slots 20-31 (0x0100C040): a quad grown by 5 with s / t 0..24, one
//     grown by d with s / t 0..64 (slots 24-27), and one grown by d - 1 with colour (255, 0, 0, 255) and no
//     texture coordinates (the pool advances 16, 64, 64, 48: 192 bytes in all). mode = -1 if kind word & 0x40,
//     else 1. Otherwise mode = 0.
//  3. G_SETOTHERMODE_H texture filter bilinear. Mode 1: ovlc_8011D894 (texture 17818, palette 10, alpha 255, colour
//     4) on slots 24-27; if it loaded, G_QUAD (24, 25, 27, 26), TLUT RGBA16 and G_SETPRIMCOLOR (0, 0, 0, alpha).
//     Then prim colour (0, 0, 0, alpha). Mode != 0 and A_LIST_TOTAL >= 7: scroll bar (first `top`, 6 visible)
//     over x pts +16 .. +24, y pts +18 .. +26.
//  4. text_dl_tlut; lines = ovlc_80113814(kind, top). If there are lines: texture filter point, then each of the
//     six 64-byte lines that res_acquire (flags 0x30 if kind & 0x40, else 0x34) has rendered is loaded as an IA
//     bitmap (G_SETTIMG 16b, G_LOADBLOCK, G_SETTILE 8b, G_SETTILESIZE) and drawn at x pts +32 .. +40, y 14 i ..
//     14 i + 14 (line 2 starts a pixel higher), s 0..225, t 0..17.
//  5. G_RDPPIPESYNC.
// The quads in slots 20-23 and 28-31 are not drawn here.
void text_panel_draw(u32 *dl, u32 item) {
    u32 g = *dl;  // sp+56
    mem_w32(A_PANEL_FRAME, (u32)(mem_s32(A_PANEL_FRAME) + 1));
    dl_cmd(g + 0, 0xE7000000, 0);           // G_RDPPIPESYNC
    dl_cmd(g + 8, 0xFC5196A3, 0x112CFE7F);  // G_SETCOMBINE
    const u32 c = g + 16;
    g += 24;
    ovlc_8011BD60(c, 0, mem_u8(item + IT_ALPHA) >> 1);
    const u32 pts = item_pts(item);             // s4
    const s32 kind = mem_u8(item + IT_PARAM);   // s5
    const s32 top = (kind == 69) ? (s32)mem_s16(item + IT_116) : (s32)mem_u16(item + IT_PARAM2);  // s3

    s32 mode = 0;   // s0
    u32 vtx2 = 0;   // s1: the second quad's vertices (set only when mode != 0)
    if (mem_s32(A_CUR_COL) < 15) {
        const s32 col = mem_s32(A_CUR_COL);
        s32 x0, x1;  // sp+40, sp+44
        switch ((u32)(kind - 64)) {  // jump table 0x80154E30, 10 entries
        case 0:  // 64
            x0 = 208 * col / 5;
            x1 = 208 * (col + 1) / 5;
            break;
        case 4:  // 68
        case 8:  // 72
            x0 = 208 * col / 6;
            x1 = 208 * (col + 1) / 6;
            break;
        case 5:  // 69
            x0 = 208 * col / 7;
            x1 = 208 * (col + 1) / 7;
            break;
        case 9:  // 73
            x0 = 208 * col / 3;
            x1 = 208 * (col + 1) / 3;
            break;
        default: {
            s32 n = col * 2;
            if (kind & 0x80) {
                n = col * 2 + 2;
            } else {
                if (col >= 5) n = col * 2 + 1;
                if (col >= 10) n += 1;
            }
            x0 = 208 * n / 32;
            x1 = 208 * (n + 2) / 32;
            break;
        }
        }
        s32 d = mem_s32(A_PANEL_FRAME);
        d = ((d / 2) & 3) + 3;
        const s32 row = mem_s32(A_CUR_ROW);
        const s32 y0 = row * 14;       // sp+48
        const s32 y1 = row * 14 + 14;  // sp+52
        const u32 v = g;               // s1
        g += 8;
        mem_w32(v + 0, 0x0100C040);    // G_VTX: 12 vertices into slots 20-31
        mem_w32(v + 4, virt_to_phys(mem_u32(A_VTX_POOL)));
        const u32 p0 = mem_u32(A_VTX_POOL);
        mem_w32(A_VTX_POOL, p0 + 16);
        ovlc_8011BF8C(p0, x0 - 5, y0 - 5, x1 + 5, y1 + 5, 0, 0, 24, 24);
        d &= 0xFF;
        const u32 p1 = mem_u32(A_VTX_POOL);
        vtx2 = p1 + 48;
        mem_w32(A_VTX_POOL, p1 + 64);
        ovlc_8011BF8C(vtx2, x0 - d, y0 - d, x1 + d, y1 + d, 0, 0, 64, 64);
        const u32 p2 = mem_u32(A_VTX_POOL);
        mem_w32(A_VTX_POOL, p2 + 64);
        ovlc_8011BDC4(p2 + 48, x0 - d + 1, y0 - d + 1, x1 + d - 1, y1 + d - 1);
        const u32 p3 = mem_u32(A_VTX_POOL);
        mem_w32(A_VTX_POOL, p3 + 48);
        mode = (mem_u16(item + IT_KIND) & 0x40) ? -1 : 1;
    }

    dl_cmd(g, 0xE3001201, 0x2000);  // G_SETOTHERMODE_H: G_MDSFT_TEXTFILT = G_TF_BILERP
    g += 8;
    if (mode > 0) {
        s32 w, h;  // sp+60, sp+64 (not read afterwards)
        if (ovlc_8011D894(&g, vtx2, 17818, &w, &h, 10, 255, -1) != 0) {
            dl_cmd(g + 0, 0x07303236, 0x00303634);           // G_QUAD (F3DEX2): vertices 24, 25, 27 / 24, 27, 26
            dl_cmd(g + 8, 0xE3001001, 0x8000);               // G_SETOTHERMODE_H: G_MDSFT_TEXTLUT = G_TT_RGBA16
            dl_cmd(g + 16, 0xFA000000, mem_u8(item + IT_ALPHA));  // G_SETPRIMCOLOR (0, 0, 0, alpha)
            g += 24;
        }
    }
    {
        const u32 c2 = g;
        g += 8;
        ovlc_8011BD60(c2, 0, mem_u8(item + IT_ALPHA));
    }
    if (mode != 0 && mem_s32(A_LIST_TOTAL) >= 7) {
        const s32 xs[2] = {mem_s16(pts + 16), mem_s16(pts + 24)};  // sp+40
        const s32 ys[2] = {mem_s16(pts + 18), mem_s16(pts + 26)};  // sp+48
        ovlc_8011E2B4(&g, top, 6, mem_s32(A_LIST_TOTAL), xs, ys);
    }
    text_dl_tlut(&g);
    const u32 lines = ovlc_80113814(kind, top);  // s3
    if (lines != 0) {
        const s32 tflags = (kind & 0x40) ? 0x30 : 0x34;  // s6
        dl_cmd(g, 0xE3001201, 0);  // G_SETOTHERMODE_H: G_MDSFT_TEXTFILT = G_TF_POINT
        g += 8;
        const s32 xs[2] = {mem_s16(pts + 32), mem_s16(pts + 40)};  // sp+40
        s32 y_top = 0;   // s1
        s32 y_bot = 14;  // s2
        for (s32 i = 0; i < 6; i++) {
            const u32 t = res_acquire((s32)(lines + 64u * (u32)i), tflags);
            if (t != 0) {
                const u32 v = g;
                mem_w32(v + 0, 0xFD500000);  // G_SETTIMG IA 16b
                mem_w32(v + 8, 0xF5500000);  // G_SETTILE IA 16b, tile 7
                mem_w32(v + 16, 0xE6000000); // G_RDPLOADSYNC
                mem_w32(v + 24, 0xF3000000); // G_LOADBLOCK tile 7
                mem_w32(v + 12, 0x07000000);
                mem_w32(v + 20, 0);
                mem_w32(v + 4, mem_u32(t + T_BITMAP) - 0x80000000u);
                g = v + 32;
                const s32 w = mem_s16(t + T_W);
                const s32 q = w / 16;
                const s32 dxt_base = (q > 0) ? q + 2047 : 2048;
                s32 lrs = ((w * mem_s16(t + T_H) + 3) >> 2) - 1;
                if (lrs >= 2048) lrs = 2047;
                const u32 lb = ((u32)(lrs & 0xFFF) << 12) | 0x07000000;
                const u32 dxt = (q <= 0) ? ((u32)dxt_base & 0xFFF) : ((u32)(dxt_base / q) & 0xFFF);
                mem_w32(v + 28, lb | dxt);
                const u32 u = g;
                mem_w32(u + 0, 0xE7000000);  // G_RDPPIPESYNC
                mem_w32(u + 4, 0);
                mem_w32(u + 16, 0xF2000000); // G_SETTILESIZE
                mem_w32(u + 12, 0);
                const s32 line = ((((s32)(s16)mem_u16(t + T_W) >> 1) + 7) >> 3) & 0x1FF;  // lhu, then sll 16 / sra 17
                mem_w32(u + 8, ((u32)line << 9) | 0xF5400000);  // G_SETTILE IA 8b, tile 0, line = (w / 2 + 7) / 8
                g = u + 24;
                const s32 tw = mem_s16(t + T_W);
                const s32 th = mem_s16(t + T_H);
                mem_w32(u + 20, (((u32)((tw - 1) << 2) & 0xFFF) << 12) | ((u32)((th - 1) << 2) & 0xFFF));
                s32 ys[2] = {y_top, y_bot};  // sp+48
                if (i == 2) ys[0] = y_top - 1;
                ovlc_8011CA60(&g, xs, ys, 0, 0, 225, 17);
            }
            y_bot += 14;
            y_top += 14;
        }
    }
    dl_cmd(g, 0xE7000000, 0);  // G_RDPPIPESYNC
    g += 8;
    *dl = g;
}

}  // namespace nm
