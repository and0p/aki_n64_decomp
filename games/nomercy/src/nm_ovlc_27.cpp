// ovl_c 0x801252B0-0x80126620 (menus): the league results screen's display lists (screen 10: the round-robin grid's
// cells and result icons, the row headers with each entrant's points, the column header strip) and the King of the
// Ring bracket's entrant tags and connector strips. Static decomp from the asm (ovl_c IDA build), not yet run against
// a recording; nothing calls these yet.
//
// All of them build F3DEX2 display lists at *dl. Vertices are taken from the menu vertex pool 0x80158328 (16 bytes
// each, the pointer is bumped as they are written) and loaded with G_VTX, then retextured / recoloured in place with
// G_MODIFYVTX (0x02, where 0x14 = ST, 0x10 = RGBA; vertex index * 2 in the low half; ST words are s << 16 | t in
// 10.5 texels) and drawn with G_QUAD (0x07, vertex indices * 2).
#include "nm_ovlc_27.h"
#include "nm_libultra.h"            // virt_to_phys
#include "nm_main_text_objects.h"   // text_dl_tlut
#include "nm_ovla_06.h"             // dl_load_tex_id
#include "nm_ovla_07.h"             // dl_load_text_bitmap_key
#include "nm_ovlc_04.h"             // pair_result_get
#include "nm_ovlc_19.h"             // gfx_prim_gray, vtx_* builders

namespace nm {

namespace {

enum : u32 {
    // Main-segment / shared globals (bss below the overlays).
    A_BRACKET_DESC = 0x800A10F8,  // the bracket geometry descriptor passed to ovlc_80147A20
    A_PHASE = 0x800A1108,         // s32: result step phase (1 waiting for a result, 2 / 3 animating; nm_ovlc_08)
    A_MATCHES = 0x800A84F8,       // 8-byte match records: +2 s8 result (1 / 2 = which side won), +6 / +7 s8 entrants
    A_ROWS = 0x800A958A,          // s16: entrant count (grid rows / columns); its low byte is read at 0x800A958B
    A_CUR_ROW = 0x800A958E,       // s16: first cursor / entrant of the pair (a match's +6 byte)
    A_CUR_COL = 0x800A9590,       // s16: second cursor / entrant of the pair (the match's +7 byte)
    A_POINTS = 0x800A97F8,        // u8[]: per-entrant league points (2 per win, 1 per draw; ovlc_80145620)
    // Overlay data / bss (ovl_c).
    A_TAG_TMPL = 0x8014BBD4,      // u32: the entrant tag template (s16 +0 / +2 = x0 / y0, +8 / +10 = x1 / y1)
    A_TAG_MASK = 0x80156960,      // u32: one bit per entrant; set = no highlight bit 0x100 for it (meaning unknown)
    A_VTX_POOL = 0x80158328,      // u32: the menu vertex pool's next free vertex (16 bytes each)
};

// Item record fields used here (136-byte menu items; see nm_ovlc_03.cpp).
enum : u32 {
    IT_ALPHA = 86,                // u8: the item's alpha (fade)
    IT_FLAGS = 98,                // u16: screen 10: grid item 0 = row << 4 | col (first shown), row headers = row,
                                  //      column headers = col; | 0x8000 while the grid scrolls
    IT_DRAW = 104,                // u32: draw data; its u32 +4 = the item's s16 vertex template
};

inline void dl_put(u32 &p, u32 w0, u32 w1) {
    mem_w32(p, w0);
    mem_w32(p + 4, w1);
    p += 8;
}

// G_VTX at p with w1 = the physical address of `src` (w0 is stored before the address is translated, as the
// original does; nothing in between reads the list).
inline void dl_vtx(u32 &p, u32 w0, u32 src) {
    const u32 at = p;
    p += 8;
    mem_w32(at, w0);
    mem_w32(at + 4, virt_to_phys(src));
}

// Takes one 16-byte vertex from the pool 0x80158328 (the pointer is advanced before the builder runs).
inline u32 pool_take() {
    const u32 v = mem_u32(A_VTX_POOL);
    mem_w32(A_VTX_POOL, v + 16);
    return v;
}

}  // namespace

// N64 0x801252B0: screen 10's grid of cells (rows and columns are the league's entrants; cell (row, col) is the
// result of col vs row). item is the grid's menu item (its +98 = first shown row << 4 | col, | 0x8000 while scrolling).
//  1. When the result phase 0x800A1108 is 2 (a result being animated), remembers the pair 0x800A958E / 0x800A9590.
//  2. Writes an 11 x 11 lattice of pool vertices (gray 0, ST 0) at the template's (x, y) + 14 per column / row.
//  3. Shown range: fewer than 8 entrants: rows / columns 0..n-1 drawn from lattice row 1, column 1 (row / column 0
//     of the lattice is the header corner). Scrolling: rows / cols first-1 .. first+8 from lattice (0, 0) inside the
//     scissor (12,74)-(373,193). Else rows / cols first .. first+7 from lattice (1, 1). (Here `first` is a nibble
//     of +98; with fewer than 8 entrants the nibbles are used as the start too.)
//  4. Two passes over the shown cells, each loading two lattice rows per grid row (G_VTX 22 vertices):
//     pass 0: untextured cells in a checkerboard of gray 0 / 48, +96 on the cursor row 0x800A958E or column
//     0x800A9590, 255 on the cursor cell (G_SETPRIMCOLOR gray, alpha = item +86);
//     pass 1: texture 62 (a column of 16 x 16 result icons): each cell whose pair_result_get(col, row) is non-zero
//     gets icon row `result` (4 on the diagonal, -1 for a pair in range, i.e. t = -16), except the pair being
//     animated (both (a, b) and (b, a)) while phase 2 shows it.
//  5. Phase 2: ovlc_801250D0 draws the animated pair's cells. 6. Scrolling: scissor back to the full screen.
void league_grid_draw(u32 *dl, u32 item) {
    u32 g = *dl;                                                  // sp+24
    const u32 tmpl = mem_u32(mem_u32(item + IT_DRAW) + 4);         // s5
    s32 show_pair = 0;                                             // sp+52
    s32 pair_a = 0, pair_b = 0;  // sp+60 / sp+68: left unset by the original unless phase 2 (read only then)
    if (mem_s32(A_PHASE) == 2) {
        show_pair = 1;
        pair_a = mem_s16(A_CUR_ROW);
        pair_b = mem_s16(A_CUR_COL);
    }
    const u32 verts = mem_u32(A_VTX_POOL);                         // sp+124: the lattice's first vertex
    for (s32 row = 0, y = 0; row < 11; row++, y += 14) {
        for (s32 col = 0, x = 0; col < 11; col++, x += 14) {
            const u32 v = pool_take();
            vtx_pos_st_gray(v, mem_s16(tmpl) + x, mem_s16(tmpl + 2) + y, 0, 0, 0);
        }
    }

    const u32 flags = mem_u16(item + IT_FLAGS);
    const s32 n = mem_s16(A_ROWS);
    s32 col0 = (s32)(flags & 0xF);         // sp+76
    s32 row0 = (s32)((flags >> 4) & 0xF);  // sp+84
    s32 row_end, col_end;                  // sp+100, sp+92
    s32 lat_row, lat_col;                  // sp+108 (lattice row * 11), sp+116 (lattice column)
    if (n < 8) {
        row_end = n;
        col_end = n;
        lat_row = 11;
        lat_col = 1;
    } else if (flags & 0x8000) {
        row_end = row0 + 9;
        col_end = col0 + 9;
        lat_col = 0;
        lat_row = 0;
        dl_put(g, 0xE7000000, 0);           // G_RDPPIPESYNC
        dl_put(g, 0xED300128, 0x005D4304);  // G_SETSCISSOR (12,74)-(373,193)
        row0--;
        col0--;
    } else {
        row_end = row0 + 8;
        col_end = col0 + 8;
        lat_row = 11;
        lat_col = 1;
    }

    for (s32 pass = 0; pass < 2; pass++) {  // s7
        dl_put(g, 0xE7000000, 0);  // G_RDPPIPESYNC
        if (pass == 0) {
            dl_put(g, 0xFB000000, 0xFFFFFFFF);  // G_SETENVCOLOR white
            dl_put(g, 0xFC51FEA3, 0x44FE773B);  // G_SETCOMBINE (untextured, shade / prim)
        } else {
            dl_load_tex_id(&g, 62);             // the result icons
            const u32 at = g;
            g += 8;
            gfx_prim_gray(at, 0, mem_u8(item + IT_ALPHA));
            dl_put(g, 0xFC5196A3, 0x112CFE7F);  // G_SETCOMBINE (textured)
        }
        s32 vrow = lat_row;  // s6
        for (s32 row = row0; row < row_end; row++, vrow += 11) {  // s2
            dl_vtx(g, 0x0101602C, verts + 16u * (u32)vrow);  // G_VTX 22 vertices: two lattice rows
            s32 col = col0;                                 // s1
            if (!(col < col_end))
                continue;
            const s32 on_a = row == pair_a;                 // t0
            const s32 on_b = row == pair_b;                 // a3
            s32 i0 = lat_col * 2;   // s0: vertex (lattice column) * 2, top-left
            s32 i1 = i0 + 2;        // s3: top-right
            s32 i11 = i0 + 22;      // s5: bottom-left
            s32 i12 = i0 + 24;      // s4: bottom-right
            do {
                bool draw = true;
                if (pass == 0) {
                    s32 level = ((row + col) & 1) * 48;
                    if (row == mem_s16(A_CUR_ROW)) {
                        level += 96;
                        if (col == mem_s16(A_CUR_COL))
                            level = 255;
                    } else if (col == mem_s16(A_CUR_COL)) {
                        level += 96;
                    }
                    const u32 a = (u32)level & 0xFF;
                    dl_put(g, 0xFA000000, (a << 24) | (a << 16) | (a << 8) | mem_u8(item + IT_ALPHA));  // G_SETPRIMCOLOR
                } else {
                    if (show_pair && ((on_a && col == pair_b) || (on_b && col == pair_a))) {
                        draw = false;  // the animated pair's cells: drawn by ovlc_801250D0
                    } else {
                        const s32 r = pair_result_get(col, row);
                        if (r == 0) {
                            draw = false;
                        } else {
                            const u32 t0 = ((u32)r << 25) >> 16;                 // t = r * 16 (11 bits, 10.5)
                            const u32 t1 = ((u32)(r * 16 + 15) << 21) >> 16;      // t = r * 16 + 15
                            dl_put(g, 0x02140000 | ((u32)i0 & 0xFFFF), t0);               // ST (0, t0)
                            dl_put(g, 0x02140000 | ((u32)i1 & 0xFFFF), t0 | 0x01E00000);  // ST (15, t0)
                            dl_put(g, 0x02140000 | ((u32)i11 & 0xFFFF), t1);              // ST (0, t1)
                            dl_put(g, 0x02140000 | ((u32)i12 & 0xFFFF), t1 | 0x01E00000); // ST (15, t1)
                        }
                    }
                }
                if (draw) {
                    const u32 a = ((u32)i0 & 0xFF) << 16;
                    const u32 d = (u32)i12 & 0xFF;
                    dl_put(g, 0x07000000 | a | (((u32)i1 & 0xFF) << 8) | d,  // G_QUAD (v, v+1, v+12)
                           a | (d << 8) | ((u32)i11 & 0xFF));                // (v, v+12, v+11)
                }
                col++;
                i11 += 2;
                i12 += 2;
                i1 += 2;
                i0 += 2;
            } while (col < col_end);
        }
    }

    if (show_pair)
        ovlc_801250D0(&g, pair_a, pair_b, col0, row0);
    if (mem_u16(item + IT_FLAGS) & 0x8000) {
        dl_put(g, 0xE7000000, 0);           // G_RDPPIPESYNC
        dl_put(g, 0xED000000, 0x007803C0);  // G_SETSCISSOR (0,0)-(320,240)
    }
    *dl = g;
}

// N64 0x80125864: screen 10's row headers (the item's +98 = first shown row, | 0x8000 while scrolling).
//  Range: fewer than 8 entrants rows 0..n-1; scrolling rows (+98 & 0xF) - 1 .. + 9 inside the scissor
//  (0,74)-(30,193); else rows +98 .. +98 + 7 (the whole u16, not a nibble).
//  1. Pool vertices per row boundary first..last: left edge (template x0, y + 14 * i, S 0, gray 255) and right edge
//     (template x1 (+8), same y, S 127, gray 0).
//  2. Stripes: texture 79 on odd rows, then texture 81 on even rows (S 0..127, T 0..31).
//  3. When the cursor row 0x800A958E is in 0..n-1: a vertical gradient bar on it (white top, black bottom, untextured,
//     prim gray 0 at half the item's alpha).
//  4. Each row's text: the entrant's league points 0x800A97F8[row] as a number (text key masked, flags 0x80000032:
//     no second TLUT load), on a 48 x 15 quad after text_dl_tlut.
//  5. Scrolling: scissor back to the full screen.
void league_row_headers_draw(u32 *dl, u32 item) {
    u32 g = *dl;                                                   // sp+24
    const s32 n = mem_s16(A_ROWS);
    const u32 tmpl = mem_u32(mem_u32(item + IT_DRAW) + 4);         // s1
    s32 first, last;                                               // sp+60, sp+68
    if (n < 8) {
        first = 0;
        last = n;
    } else {
        const u32 flags = mem_u16(item + IT_FLAGS);
        if (flags & 0x8000) {
            const s32 r = (s32)(flags & 0xF);
            last = r + 9;
            first = r - 1;
            dl_put(g, 0xE7000000, 0);           // G_RDPPIPESYNC
            dl_put(g, 0xED000128, 0x00780304);  // G_SETSCISSOR (0,74)-(30,193)
        } else {
            first = (s32)flags;
            last = (s32)flags + 8;
        }
    }
    {
        const u32 at = g;
        g += 8;
        gfx_prim_gray(at, 0, mem_u8(item + IT_ALPHA));
    }
    dl_put(g, 0xFC5196A3, 0x112CFE7F);  // G_SETCOMBINE (textured)
    const u32 verts = mem_u32(A_VTX_POOL);  // sp+52
    for (s32 i = first, y = first * 14; i < last + 1; i++, y += 14) {
        u32 v = pool_take();
        vtx_pos_st_gray(v, mem_s16(tmpl), mem_s16(tmpl + 2) + y, 0, 0, 255);
        v = pool_take();
        vtx_pos_st_gray(v, mem_s16(tmpl + 8), mem_s16(tmpl + 2) + y, 127, 0, 0);
    }

    for (s32 pass = 0; pass < 2; pass++) {  // s3
        dl_load_tex_id(&g, pass != 0 ? 81 : 79);
        u32 v = verts;
        for (s32 i = first; i < last; i++, v += 32) {
            if ((i & 1) == pass)
                continue;
            dl_vtx(g, 0x01004008, v);              // G_VTX 4: this row's two vertices and the next row's
            dl_put(g, 0x02140004, 0x000003E0);     // v2 ST (0, 31)
            dl_put(g, 0x02140006, 0x0FE003E0);     // v3 ST (127, 31)
            dl_put(g, 0x07000206, 0x00000604);     // G_QUAD (0, 1, 3) (0, 3, 2)
        }
    }

    const s32 sel = mem_s16(A_CUR_ROW);
    if (sel >= 0 && sel < mem_s16(A_ROWS)) {
        dl_put(g, 0xE7000000, 0);           // G_RDPPIPESYNC
        dl_put(g, 0xFB000000, 0xFFFFFFFF);  // G_SETENVCOLOR white
        dl_put(g, 0xFC51FEA3, 0x44FE773B);  // G_SETCOMBINE (untextured)
        const u32 at = g;
        g += 8;
        gfx_prim_gray(at, 0, mem_u8(item + IT_ALPHA) >> 1);
        dl_vtx(g, 0x01004008, verts + ((u32)(mem_s16(A_CUR_ROW) - first) << 5));
        dl_put(g, 0x02100004, 0xFFFFFFFF);  // v2 RGBA white
        dl_put(g, 0x02100006, 0x000000FF);  // v3 RGBA black
        dl_put(g, 0x07000206, 0x00000604);  // G_QUAD (0, 1, 3) (0, 3, 2)
    }

    dl_put(g, 0xE7000000, 0);  // G_RDPPIPESYNC
    {
        const u32 at = g;
        g += 8;
        gfx_prim_gray(at, 0, mem_u8(item + IT_ALPHA));
    }
    dl_put(g, 0xFC5196A3, 0x112CFE7F);  // G_SETCOMBINE (textured)
    text_dl_tlut(&g);
    u32 v = verts;  // s1
    for (s32 i = first; i < last; i++, v += 32) {
        dl_vtx(g, 0x01004008, v);           // G_VTX 4
        dl_put(g, 0x02140000, 0x06000000);  // v0 ST (48, 0)
        dl_put(g, 0x02140002, 0x00000000);  // v1 ST (0, 0)
        dl_put(g, 0x02140004, 0x060001E0);  // v2 ST (48, 15)
        dl_put(g, 0x02140006, 0x000001E0);  // v3 ST (0, 15)
        dl_load_text_bitmap_key(&g, mem_u8(A_POINTS + (u32)i), (s32)0x80000032);
        dl_put(g, 0x07000206, 0x00000604);  // G_QUAD (0, 1, 3) (0, 3, 2)
    }

    if (mem_u16(item + IT_FLAGS) & 0x8000) {
        dl_put(g, 0xE7000000, 0);           // G_RDPPIPESYNC
        dl_put(g, 0xED000000, 0x007803C0);  // G_SETSCISSOR (0,0)-(320,240)
    }
    *dl = g;
}

// N64 0x80125DF4: screen 10's column header strip (the item's +98 = first shown column, | 0x8000 while scrolling).
//  Range: fewer than 8 entrants columns 0..n; scrolling (+98 & 0x7F) - 1 .. + 9 inside the scissor (12,0)-(373,240);
//  else +98 .. +98 + 8 (the whole u16).
//  1. When the cursor column 0x800A9590 is in 0..n-1: a white quad over its header cell (x 14 * c .. 14 * (c + 1),
//     y -14..0; G_VTX into vertices 4-7, untextured).
//  2. One strip from column `first` to `last` (x 14 * first .. 14 * last, y 0 / -14) textured with texture 101
//     turned on its side: S 0..15 across the strip's height, T 16 * first .. 16 * last - 1 along it (one 16-texel
//     cell per entrant, presumably the entrants' numbers / tags).
//  3. Scrolling: scissor back to the full screen.
void league_col_headers_draw(u32 *dl, u32 item) {
    const s32 n = mem_s16(A_ROWS);
    u32 g = *dl;  // sp+32
    s32 first, last;  // s2, s3
    if (n < 8) {
        first = 0;
        last = n;
    } else {
        const u32 flags = mem_u16(item + IT_FLAGS);
        if (flags & 0x8000) {
            const s32 c = (s32)(flags & 0x7F);
            first = c - 1;
            last = c + 9;
            dl_put(g, 0xE7000000, 0);           // G_RDPPIPESYNC
            dl_put(g, 0xED300000, 0x005D43C0);  // G_SETSCISSOR (12,0)-(373,240)
        } else {
            first = (s32)flags;
            last = first + 8;
        }
    }

    const s32 sel = mem_s16(A_CUR_COL);
    if (sel >= 0 && sel < mem_s16(A_ROWS)) {
        dl_vtx(g, 0x01004010, mem_u32(A_VTX_POOL));  // G_VTX 4 into vertices 4..7
        const s32 c = mem_s16(A_CUR_COL);
        const u32 v = pool_take();                    // the original bumps 16 here and 48 after
        vtx_quad_gray_diag(v, c * 14, -14, (c + 1) * 14, 0, 255, 255);
        mem_w32(A_VTX_POOL, mem_u32(A_VTX_POOL) + 48);
        dl_put(g, 0xFC51FEA3, 0x44FE773B);  // G_SETCOMBINE (untextured)
        dl_put(g, 0x07080A0E, 0x00080E0C);  // G_QUAD (4, 5, 7) (4, 7, 6)
    }

    dl_vtx(g, 0x01004008, mem_u32(A_VTX_POOL));  // G_VTX 4 into vertices 0..3
    {
        const s32 x = first * 14;
        const s32 t = first * 16;
        u32 v = pool_take();
        vtx_pos_st(v, x, 0, 0, t);
        v = pool_take();
        vtx_pos_st(v, x, -14, 15, t);
    }
    {
        const s32 x = last * 14;
        const s32 t = last * 16 - 1;
        u32 v = pool_take();
        vtx_pos_st(v, x, 0, 0, t);
        v = pool_take();
        vtx_pos_st(v, x, -14, 15, t);
    }
    dl_load_tex_id(&g, 101);
    dl_put(g, 0xFC5196A3, 0x112CFE7F);  // G_SETCOMBINE (textured)
    dl_put(g, 0x07000206, 0x00000604);  // G_QUAD (0, 1, 3) (0, 3, 2)
    if (mem_u16(item + IT_FLAGS) & 0x8000) {
        dl_put(g, 0xE7000000, 0);           // G_RDPPIPESYNC
        dl_put(g, 0xED000000, 0x007803C0);  // G_SETSCISSOR (0,0)-(320,240)
    }
    *dl = g;
}

// N64 0x80126124: draws entrant `entrant`'s tag at pos (s16 x, y) with the tag template 0x8014BBD4, through
// ovlc_801249AC. Nothing when entrant < 0 or flags & 0x800 (then *dl is not written back either).
//  Sets prim gray 0 at the item's alpha, then builds the tag flags: entrant & 0xF | flags & 0xE00;
//  | 0x100 when flags & 0x100 and the entrant's bit in 0x80156960 is clear and it is either entrant of the current
//  pair (0x800A958E / 0x800A9590); | 0x80 when entrant >= flags & 0xFF; | 0x800 when entrant < 0 or flags & 0x800
//  (unreachable after the early return). Calls ovlc_801249AC(dl, item, template, tag flags, 17796, 101, x, y, 0).
//  The original also sums the template's corners with pos into four dead stack words (sp+40..52) that nothing reads.
void bracket_entrant_draw(u32 *dl, u32 item, const s16 *pos, s32 entrant, s32 flags) {
    u32 g = *dl;                                 // sp+56
    const u32 tmpl = mem_u32(A_TAG_TMPL);        // s2
    if (entrant < 0)
        return;
    if (flags & 0x800)
        return;
    {
        const u32 at = g;
        g += 8;
        gfx_prim_gray(at, 0, mem_u8(item + IT_ALPHA));
    }
    s32 tag = (entrant & 0xF) | (flags & 0xE00);  // a3
    if (entrant >= 0 && !((flags >> 11) & 1) && (flags & 0x100)) {
        if ((mem_u32(A_TAG_MASK) & (1u << (entrant & 31))) == 0) {
            if (entrant == mem_s16(A_CUR_ROW))
                tag |= 0x100;
            else if (entrant == mem_s16(A_CUR_COL))
                tag |= 0x100;
        }
    }
    if (!(entrant < (flags & 0xFF)))
        tag |= 0x80;
    if (entrant < 0 || (flags & 0x800))
        tag |= 0x800;
    ovlc_801249AC(&g, item, tmpl, tag, 17796, 101, pos[0], pos[1], 0);
    *dl = g;
}

// N64 0x801262C4: a horizontal glow strip between (xa, ya) and (xb, yb), 48 short of each end: from the left point
// (+48) to the right point (-48), via vtx_strip_glow (6 vertices; levels 192 / 64, alpha 255) and two G_QUADs
// (0, 1, 3)(0, 3, 2) and (2, 3, 5)(2, 5, 4). Used for the bracket's connectors (a guess from its callers' area).
void bracket_strip_draw(u32 *dl, s32 xa, s32 ya, s32 xb, s32 yb) {
    u32 g = *dl;  // s1
    dl_vtx(g, 0x0100600C, mem_u32(A_VTX_POOL));  // G_VTX 6
    const u32 v = pool_take();                    // bumped 16 before the call and 80 after
    if (xa < xb)
        vtx_strip_glow(v, xa + 48, ya, xb - 48, yb, 192, 255, 64, 255);
    else
        vtx_strip_glow(v, xb + 48, yb, xa - 48, ya, 192, 255, 64, 255);
    mem_w32(A_VTX_POOL, mem_u32(A_VTX_POOL) + 80);
    dl_put(g, 0x07000206, 0x00000604);  // G_QUAD (0, 1, 3) (0, 3, 2)
    dl_put(g, 0x0704060A, 0x00040A08);  // G_QUAD (2, 3, 5) (2, 5, 4)
    *dl = g;
}

// N64 0x80126418: draws one end of a bracket line `line` (s16 {a, b, c, d}) for match record `match` (8 bytes, as
// 0x800A84F8). When a is non-zero and farther from 0 than c on its side ((a < 0 and a < c) or (a > 0 and c < a)):
// out = {c, b, a} and the entrant is the match's +6 byte (side 2); else out = {a, d, c} and the entrant is +7
// (side 1). flags | 0x200 when the match's result byte +2 equals that side number (side 2 = +7 won, so the drawn
// entrant lost: a guess). Then bracket_entrant_draw(dl, item, out, entrant, flags) (it reads out[0], out[1]).
void bracket_line_entrant_draw(u32 *dl, u32 item, const s16 *line, s16 *out, u32 match, s32 flags) {
    u32 g = *dl;  // sp+24
    const s32 a = line[0];
    s32 result, entrant, side;
    if ((a < 0 && a < line[2]) || (a > 0 && line[2] < a)) {
        out[0] = line[2];
        out[1] = line[1];
        out[2] = line[0];
        result = mem_s8(match + 2);
        entrant = mem_s8(match + 6);
        side = 2;
    } else {
        out[0] = line[0];
        out[1] = line[3];
        out[2] = line[2];
        result = mem_s8(match + 2);
        entrant = mem_s8(match + 7);
        side = 1;
    }
    if (result == side)
        flags |= 0x200;
    bracket_entrant_draw(&g, item, out, entrant, flags);
    *dl = g;
}

// N64 0x801264E8: the two finalists' tags: the final is match count - 2 (0x800A958A entrants; record 0x800A84F8 +
// 8 * (count - 2)). Its +6 entrant is drawn at the match position (geometry s16 [4], [5]) of bracket match
// (s8)(count - 4) and its +7 entrant at that of match (s8)(count - 3) (ovlc_80147A20 on 0x800A10F8; the two
// semi-finals, presumably). flags | 0x100 when cur_match is the final. The count's low byte (0x800A958B) is what is
// read for the match indices.
void bracket_finalists_draw(u32 *dl, u32 item, s32 cur_match, s32 flags) {
    u32 g = *dl;  // sp+40
    s16 geo[8];   // sp+24: ovlc_80147A20 writes 6; [4] / [5] (sp+32) are the match position
    ovlc_80147A20(A_BRACKET_DESC, (s8)(u8)(mem_u8(A_ROWS + 1) - 4), geo);
    {
        const s32 fin = mem_s16(A_ROWS) - 2;
        const s32 entrant = mem_s8(A_MATCHES + (u32)(fin * 8) + 6);
        bracket_entrant_draw(&g, item, &geo[4], entrant, flags | ((cur_match == fin) ? 0x100 : 0));
    }
    ovlc_80147A20(A_BRACKET_DESC, (s8)(u8)(mem_u8(A_ROWS + 1) - 3), geo);
    {
        const s32 fin = mem_s16(A_ROWS) - 2;
        const s32 entrant = mem_s8(A_MATCHES + (u32)(fin * 8) + 7);
        flags |= (cur_match == fin) ? 0x100 : 0;
        bracket_entrant_draw(&g, item, &geo[4], entrant, flags);
    }
    *dl = g;
}

}  // namespace nm
