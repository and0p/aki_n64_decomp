// ovl_c 0x8011E2B4-0x8011F60C (menus, match set-up, edit mode): menu item drawers. A vertical scroll bar (kind
// 0x0C), the 9-slice panel box with its rect table, vertex grid and grow-in (kind 0x81), a two-digit counter drawn
// on both faces of a card (kind 0x08), two text lines (kind 0x09) and a roster group's name. Nothing here writes a
// match-relevant global. Static decomp from the asm (ovl_c IDA build), not yet run against a recording.
#include "nm_ovlc_21.h"
#include "nm_libultra.h"           // virt_to_phys
#include "nm_main_text_objects.h"  // text_dl_tlut
#include "nm_ovla_04.h"            // text_id_resource
#include "nm_ovla_05.h"            // res_acquire
#include "nm_ovla_06.h"            // dl_load_tex_id, dl_load_tex_id_rows
#include "nm_ovlc_03.h"            // game_mode_get

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_GAME_MODE_NOTE = 0x800A9578,  // s8: game mode (read through game_mode_get; 12 = a mode with its own labels)
    A_FRAME_COUNT = 0x800A9580,     // s16 here (u16 counter): the menu loop's frame counter, the wobble phase
    A_GROUP_NAMES = 0x800A99B6,     // 12 roster groups x 56 bytes at 0x800A9990; +0x26 the group's name string
    // ovl_a bss
    A_TABLE16 = 0x800F3B3C,         // s32[16]: tab16_offsets_* table (filled at run time; zero in the image)
    // ovl_c data
    A_PANEL_TEX = 0x80147F76,       // u16: the panel texture id (17804 in the image)
    A_PANEL_DL = 0x0014A930,        // physical 0x8014A930: combiner + 9 G_QUADs over the 4 x 4 grid + G_ENDDL
    A_PANEL_RECTS = 0x8014E224,     // s16[4] per index {y0, y1, x0, x1}: panel boxes (centre-relative)
    A_SLICE_TEXELS = 0x8014FCC8,    // u8[4] {0, 16, 48, 64}: the 9-slice texel breaks (both axes)
    A_COUNTER_DL = 0x0014FCD0,      // physical 0x8014FCD0: geometry mode (clear 0x0600, set 0x0200 cull), TLUT
                                    //   RGBA16, combiner, G_ENDDL
    // ovl_c bss
    A_VTX_BUF = 0x80158328,         // u32: next free vertex in the frame's second buffer (swapped by menu_frame)
};

constexpr s32 TEX_SCROLLBAR = 17810;  // scroll bar strip: s 0-15 top cap, 16-31 thumb, 32-47 track, 48-63 bottom cap
constexpr s32 TEX_DIGITS = 17800;     // digit strip: 48 rows per digit, 0-9 downward

// Item record fields used here (136 bytes; see nm_ovlc_01.cpp / nm_ovlc_02.cpp).
enum : u32 {
    IT_SLIDE = 72,   // s16: slide offset (0 at rest)
    IT_77 = 77,      // s8: list index (destination); bit 0 also picks the counter's face
    IT_78 = 78,      // s8: previous list index
    IT_84 = 84,      // s16: per-item phase (wobble index)
    IT_ALPHA = 86,   // u8
    IT_KIND = 96,    // u16 kind word (high byte the drawer); +97 its low byte
    IT_PARAM = 98,   // u16
    IT_MODEL = 104,  // u32: model; its +4 is the vertex list (8-byte vertices, s16 x at +0, y at +2)
    IT_116 = 116,    // s16: 1 / 2 / other picks the wobble (home x in other kinds)
};

inline u32 vtx_buf() { return mem_u32(A_VTX_BUF); }
inline void vtx_buf_set(u32 v) { mem_w32(A_VTX_BUF, v); }

// The item's model vertex list (item +104, then +4).
inline u32 item_verts(u32 item) { return mem_u32(mem_u32(item + IT_MODEL) + 4); }

// Appends one 8-byte command at *g.
inline void dl_put(u32 &g, u32 w0, u32 w1) {
    mem_w32(g + 0, w0);
    mem_w32(g + 4, w1);
    g += 8;
}

// tab16_offsets_apply (ovl_a 0x800DAC40) on host arrays: the callers here pass their stack locals, which the decomp
// keeps as host s32 pairs; the ovl_a decomp takes N64 addresses. Same reads and order: a[0] -= T[i], a[1] +=
// T[i - 3], b[0] -= T[i - 4], b[1] += T[i - 7] (indices & 15; b[1] read before b[0] is written).
void tab16_apply_host(s32 i, s32 *a, s32 *b) {
    a[0] = a[0] - mem_s32(A_TABLE16 + 4u * ((u32)i & 0xF));
    i -= 3;
    a[1] = a[1] + mem_s32(A_TABLE16 + 4u * ((u32)i & 0xF));
    i -= 1;
    const s32 b0 = b[0] - mem_s32(A_TABLE16 + 4u * ((u32)i & 0xF));
    i -= 3;
    const s32 b1 = b[1];
    b[0] = b0;
    b[1] = b1 + mem_s32(A_TABLE16 + 4u * ((u32)i & 0xF));
}

}  // namespace

// N64 0x8011E2B4: a vertical scroll bar in the box xs[0..1] x ys[0..1], showing `len` of `total` lines from line
// `pos`. IDA split it: 0x8011E404, 0x8011E558 and 0x8011E5A4 are fragments of this function. Works on a copy of *dl.
//  - Nothing (and *dl untouched) when len or total is 0, or texture TEX_SCROLLBAR (17810) is not ready.
//  - w = xs[1] - xs[0] (the bar's width, also the caps' height). If the box is shorter than w, the track runs
//    top = ys[1] to bot = ys[0]; else top = ys[0] + w, bot = ys[1] - w (room for a square cap at each end).
//  - Thumb from top + span * pos / total to top + span * (pos + len) / total (span = bot - top, truncating).
//  - G_VTX of 16 vertices from the vertex buffer 0x80158328, then four quads (64 bytes each): track (s 32-47),
//    thumb (s 16-31), then after the box wobbles with the menu frame counter (tab16_offsets_apply, 0x800A9580):
//    top cap ys[0]..top (s 0-15) and bottom cap bot..ys[1] (s 48-63); t 0-15 for all. The buffer pointer steps
//    +16 before and +48 after each quad.
//  - Triangles: G_QUAD track and thumb always; the top cap only when pos != 0, the bottom cap only when
//    pos + len < total (the caps show there is more above / below).
// The caller's xs / ys are changed by the wobble.
void menu_scrollbar_draw(u32 *dl, s32 pos, s32 len, s32 total, s32 *xs, s32 *ys) {
    u32 g = *dl;  // sp+40
    if (len == 0 || total == 0) return;
    if (dl_load_tex_id(&g, TEX_SCROLLBAR) == 0) return;
    const s32 w = xs[1] - xs[0];
    s32 top, bot;  // s3, s5
    if (ys[1] - ys[0] < w) {
        top = ys[1];
        bot = ys[0];
    } else {
        top = ys[0] + w;
        bot = ys[1] - w;
    }
    const s32 span = bot - top;
    s32 thumb0 = (span * pos) / total;            // s2
    const s32 end = pos + len;                    // sp+60
    s32 thumb1 = (span * end) / total;            // s0
    const u32 cmd = g;
    g += 8;
    mem_w32(cmd + 0, 0x01010020);                 // G_VTX 16 vertices at 0
    thumb0 = top + thumb0;
    thumb1 = top + thumb1;
    mem_w32(cmd + 4, virt_to_phys(vtx_buf()));

    u32 v = vtx_buf();                            // vertices 0-3: track
    vtx_buf_set(v + 16);
    ovlc_8011BF8C(v, xs[0], top, xs[1], bot, 32, 0, 47, 15);
    v = vtx_buf();                                // vertices 4-7: thumb
    vtx_buf_set(v + 64);
    ovlc_8011BF8C(v + 48, xs[0], thumb0, xs[1], thumb1, 16, 0, 31, 15);
    vtx_buf_set(vtx_buf() + 48);
    tab16_apply_host(mem_s16(A_FRAME_COUNT), xs, ys);
    v = vtx_buf();                                // vertices 8-11: top cap
    vtx_buf_set(v + 16);
    ovlc_8011BF8C(v, xs[0], ys[0], xs[1], top, 0, 0, 15, 15);
    v = vtx_buf();                                // vertices 12-15: bottom cap
    vtx_buf_set(v + 64);
    ovlc_8011BF8C(v + 48, xs[0], bot, xs[1], ys[1], 48, 0, 63, 15);
    vtx_buf_set(vtx_buf() + 48);

    dl_put(g, 0x07000206, 0x00000604);            // G_QUAD (0,1,3) (0,3,2): track
    dl_put(g, 0x07080A0E, 0x00080E0C);            // G_QUAD (4,5,7) (4,7,6): thumb
    if (pos != 0) dl_put(g, 0x07101216, 0x00101614);    // G_QUAD (8,9,11) (8,11,10): top cap
    if (end < total) dl_put(g, 0x07181A1E, 0x00181E1C); // G_QUAD (12,13,15) (12,15,14): bottom cap
    *dl = g;
}

// N64 0x8011E624: item kind 0x0C, a scroll bar. Box = the model's vertices 0 and 1 (x0 = v0.x, x1 = v1.x, y0 =
// v0.y, y1 = v1.y). Writes G_RDPPIPESYNC, G_SETCOMBINE 0xFC5196A3 / 0x112CFE7F, G_SETOTHERMODE_H TLUT RGBA16 and
// G_SETPRIMCOLOR (0, 0, 0, item alpha +86) via 0x8011BD60, then menu_scrollbar_draw(pos = kind low byte +97,
// len = +98 low byte, total = +98 high byte).
void menu_item_draw_scrollbar(u32 *dl, u32 item) {
    u32 g = *dl;  // sp+40
    const s32 pos = mem_u8(item + IT_KIND + 1);  // s3
    const u32 param = mem_u16(item + IT_PARAM);  // s1
    s32 xs[2], ys[2];  // sp+24 / sp+28, sp+32 / sp+36
    xs[0] = mem_s16(item_verts(item) + 0);
    ys[0] = mem_s16(item_verts(item) + 2);
    xs[1] = mem_s16(item_verts(item) + 8);
    ys[1] = mem_s16(item_verts(item) + 10);
    const u32 cmd = g;
    g += 32;
    mem_w32(cmd + 0, 0xE7000000);   // G_RDPPIPESYNC
    mem_w32(cmd + 4, 0);
    mem_w32(cmd + 8, 0xFC5196A3);   // G_SETCOMBINE
    mem_w32(cmd + 12, 0x112CFE7F);
    mem_w32(cmd + 16, 0xE3001001);  // G_SETOTHERMODE_H: texture LUT
    mem_w32(cmd + 20, 0x8000);      //   G_TT_RGBA16
    ovlc_8011BD60(cmd + 24, 0, mem_u8(item + IT_ALPHA));  // G_SETPRIMCOLOR 0, 0, 0, alpha
    menu_scrollbar_draw(&g, pos, (s32)(param & 0xFF), (s32)(param >> 8), xs, ys);
    *dl = g;
}

// N64 0x8011E748: rect[0..3] = panel rect `index` (A_PANEL_RECTS + 8 * (u8)index: {y0, y1, x0, x1}), with x1
// scaled as a meter: m = ovlc_8013DD9C(meter_id) (a byte of the 3-byte records at 0x801502E8); when m < 20,
// x1 = trunc(((x1 + 6.0) * m) * 0.05 - 6.0) in doubles, so the bar grows from x = -6 (m = 0) to its full length
// (m = 20). Used for panels 0x0E / 0x0F (ids 0x810E / 0x810F; table x0 = -60 / -6, x1 = 156).
void menu_panel_rect_meter(s32 index, s32 meter_id, s32 *rect) {
    const u32 e = A_PANEL_RECTS + 8u * ((u32)index & 0xFF);
    const s32 m = ovlc_8013DD9C(meter_id);
    rect[0] = mem_s16(e + 0);
    rect[1] = mem_s16(e + 2);
    rect[2] = mem_s16(e + 4);
    if (m < 20) {
        rect[3] = (s32)(((((double)mem_s16(e + 6) + 6.0) * (double)m) * 0.05) - 6.0);
    } else {
        rect[3] = mem_s16(e + 6);
    }
}

// N64 0x8011E804: rect[0..3] = panel rect `index` (A_PANEL_RECTS + 8 * (u8)index: s16 {y0, y1, x0, x1}).
void menu_panel_rect(s32 index, s32 *rect) {
    const u32 e = A_PANEL_RECTS + 8u * ((u32)index & 0xFF);
    rect[0] = mem_s16(e + 0);
    rect[1] = mem_s16(e + 2);
    rect[2] = mem_s16(e + 4);
    rect[3] = mem_s16(e + 6);
}

// N64 0x8011E83C: the 16 vertices of a 9-slice panel for rect {y0, y1, x0, x1} (the caller's; changed here). IDA
// split it: 0x8011E988 is a fragment of this function.
//  1. Grows the rect by 4 on each side, then wobbles it with tab16_offsets_apply(wobble, &rect[2] (x),
//     &rect[0] (y)).
//  2. Column breaks x0, x0 + 12, x1 - 12, x1 and row breaks y0, y0 + 12, y1 - 12, y1 (12-unit borders).
//  3. Writes G_VTX 16 at 0 for the vertex buffer 0x80158328, then the 4 x 4 grid row by row (vertex = row * 4 +
//     column) with 0x8011BF68, texels s / t from A_SLICE_TEXELS {0, 16, 48, 64} by column / row; the buffer pointer
//     steps 16 per vertex.
// The caller then draws the 9 quads with the list at 0x8014A930.
void menu_panel_grid_vtx(u32 *dl, s32 *rect, s32 wobble) {
    u32 g = *dl;  // s4
    rect[0] = rect[0] - 4;
    rect[1] = rect[1] + 4;
    rect[2] = rect[2] - 4;
    rect[3] = rect[3] + 4;
    tab16_apply_host(wobble, &rect[2], &rect[0]);
    s32 cols[4], rows[4];  // sp+24, sp+40
    cols[0] = rect[2];
    cols[1] = rect[2] + 12;
    cols[2] = rect[3] - 12;
    cols[3] = rect[3];
    rows[0] = rect[0];
    rows[1] = rect[0] + 12;
    rows[2] = rect[1] - 12;
    rows[3] = rect[1];
    const u32 cmd = g;
    g += 8;
    mem_w32(cmd + 0, 0x01010020);  // G_VTX 16 vertices at 0
    mem_w32(cmd + 4, virt_to_phys(vtx_buf()));
    for (s32 r = 0; r < 4; r++) {      // s2
        for (s32 c = 0; c < 4; c++) {  // s0
            const u32 v = vtx_buf();
            vtx_buf_set(v + 16);
            ovlc_8011BF68(v, cols[c], rows[r], mem_u8(A_SLICE_TEXELS + (u32)c), mem_u8(A_SLICE_TEXELS + (u32)r));
        }
    }
    *dl = g;
}

// N64 0x8011E9C0: item kind 0x81, a panel that grows in. Only kind word 0x8126 draws:
//  - kind 0x8109, the panel texture (u16 0x80147F76) not ready, or any kind other than 0x8126: closes the list
//    with G_ENDDL (after the texture load when it happened).
//  - else G_SETCOMBINE 0xFC5196A3 / 0x112CFE7F, G_SETPRIMCOLOR 0, 0, 0, 255, G_SETOTHERMODE_L 0x00504240 (render
//    mode), TLUT RGBA16; rect = panel rect +98; with s = slide +72 (+127 when <= 0) each edge moves toward the
//    full box {-12, 180, -132, 132} by s / 127 (doubles, truncated): e += (target - e) * s * (1 / 127); then
//    the 9-slice vertices (wobble = +84). At rest (+72 = 0) it is the full box.
// The caller's list for kind 0x81 continues with the item template (not G_ENDDL); here the drawer ends it itself
// in the not-drawn case.
void menu_item_draw_panel_grow(u32 *dl, u32 item) {
    u32 g = *dl;  // sp+32
    if (mem_u16(item + IT_KIND) != 0x8109 && dl_load_tex_id(&g, mem_u16(A_PANEL_TEX)) != 0 &&
        mem_u16(item + IT_KIND) == 0x8126) {
        const u32 cmd = g;
        mem_w32(cmd + 0, 0xFC5196A3);   // G_SETCOMBINE
        mem_w32(cmd + 4, 0x112CFE7F);
        mem_w32(cmd + 8, 0xFA000000);   // G_SETPRIMCOLOR 0, 0, 0, 255
        mem_w32(cmd + 12, 255);
        mem_w32(cmd + 16, 0xE200001C);  // G_SETOTHERMODE_L: render mode
        mem_w32(cmd + 20, 0x00504240);
        mem_w32(cmd + 24, 0xE3001001);  // G_SETOTHERMODE_H: texture LUT
        mem_w32(cmd + 28, 0x8000);      //   G_TT_RGBA16
        g = cmd + 32;
        s32 rect[4];  // sp+16
        menu_panel_rect(mem_u16(item + IT_PARAM), rect);
        s32 s = mem_s16(item + IT_SLIDE);
        if (s <= 0) s += 127;
        const double sd = (double)s;
        const double k = 0.007874015748031496;  // 1 / 127 (0x80154DE8)
        const double r0 = (double)rect[0];
        const double r1 = (double)rect[1];
        const double r2 = (double)rect[2];
        const double r3 = (double)rect[3];
        const double d0 = ((-12.0 - r0) * sd) * k;
        const double d1 = ((180.0 - r1) * sd) * k;
        const double d2 = ((-132.0 - r2) * sd) * k;
        const double d3 = ((132.0 - r3) * sd) * k;
        rect[0] = (s32)(r0 + d0);
        rect[1] = (s32)(r1 + d1);
        rect[2] = (s32)(r2 + d2);
        rect[3] = (s32)(r3 + d3);
        menu_panel_grid_vtx(&g, rect, mem_s16(item + IT_84));
        *dl = g;
        return;
    }
    dl_put(g, 0xDF000000, 0);  // G_ENDDL
    *dl = g;
}

// N64 0x8011EBB0: draws panel `id` (low byte the rect index) offset by (dx, dy), wobbling with `wobble`. Nothing
// (*dl untouched) while the panel texture (u16 0x80147F76) is not ready. Ids 0x810E / 0x810F take their rect
// from menu_panel_rect_meter (meter `meter_id`), the rest from menu_panel_rect. Then the 9-slice vertices and
// G_DL 0x8014A930 (its 9 quads).
void menu_panel_draw(u32 *dl, s32 id, s32 meter_id, s32 wobble, s32 dx, s32 dy) {
    u32 g = *dl;  // sp+32
    if (dl_load_tex_id(&g, mem_u16(A_PANEL_TEX)) == 0) return;
    s32 rect[4];  // sp+16
    if ((u32)(id - 0x810E) < 2) {
        menu_panel_rect_meter(id, meter_id, rect);
    } else {
        menu_panel_rect(id, rect);
    }
    rect[0] = rect[0] + dy;
    rect[1] = rect[1] + dy;
    rect[2] = rect[2] + dx;
    rect[3] = rect[3] + dx;
    menu_panel_grid_vtx(&g, rect, wobble);
    dl_put(g, 0xDE000000, A_PANEL_DL);  // G_DL 0x8014A930
    *dl = g;
}

// N64 0x8011ECC0: draws a 9-slice panel over xs[0..1] x ys[0..1], wobbling with `wobble`: as menu_panel_draw with
// the rect given. Nothing while the panel texture is not ready.
void menu_panel_draw_at(u32 *dl, s32 wobble, s32 *xs, s32 *ys) {
    u32 g = *dl;  // sp+32
    if (dl_load_tex_id(&g, mem_u16(A_PANEL_TEX)) == 0) return;
    s32 rect[4];  // sp+16
    rect[0] = ys[0];
    rect[1] = ys[1];
    rect[2] = xs[0];
    rect[3] = xs[1];
    menu_panel_grid_vtx(&g, rect, wobble);
    dl_put(g, 0xDE000000, A_PANEL_DL);  // G_DL 0x8014A930
    *dl = g;
}

// N64 0x8011ED80: item kind 0x08, a number of up to two digits drawn on both faces of a card. G_DL 0x8014FCD0
// first (geometry mode with face culling, TLUT RGBA16, combiner). Box = model vertices 0 / 1; it wobbles with
// tab16_offsets_apply, index the menu frame counter 0x800A9580 when +116 == 1, 0 when +116 == 2, else +84.
// Values: scale = kind bits 4-7 (1 when 0), base = kind bits 0-3; a = (s8)+77 * scale + base, b = (s8)+78 *
// scale + base. The front value is a and the back b when +77 is even, swapped when odd.
// Each value: two digits (value / 10 != 0, truncating) as two quads, tens at x0 - 16 .. 8 and units at -8 ..
// x1 + 16 (G_VTX 8), else one quad over the box (G_VTX 4); each digit is 48 texture rows of TEX_DIGITS (17800)
// at row digit * 48, s 0-31, t 0-47. The front value's quads are wound (0,1,3) (0,3,2); the back value's have t
// flipped (47 at the top) and the reverse winding, so with culling only one face shows (a flip counter: a guess
// from the geometry; the card's rotation comes from the caller's matrix).
// `word98` is the dispatcher's a2 (+98); this function does not read it.
void menu_item_draw_flip_counter(u32 *dl, u32 item, u32 word98) {
    (void)word98;
    const u32 cmd0 = *dl;
    mem_w32(cmd0 + 0, 0xDE000000);  // G_DL 0x8014FCD0
    mem_w32(cmd0 + 4, A_COUNTER_DL);
    s32 xs[2], ys[2];  // sp+40 / sp+44, sp+48 / sp+52
    xs[0] = mem_s16(item_verts(item) + 0);
    ys[0] = mem_s16(item_verts(item) + 2);
    xs[1] = mem_s16(item_verts(item) + 8);
    ys[1] = mem_s16(item_verts(item) + 10);
    u32 g = cmd0 + 8;  // sp+56
    const s16 mode = mem_s16(item + IT_116);
    if (mode == 1) {
        tab16_apply_host(mem_s16(A_FRAME_COUNT), xs, ys);
    } else if (mode == 2) {
        tab16_apply_host(0, xs, ys);
    } else {
        tab16_apply_host(mem_s16(item + IT_84), xs, ys);
    }
    const u32 nib = mem_u16(item + IT_KIND) & 0xF0;
    const s32 scale = nib != 0 ? (s32)(nib >> 4) : 1;
    const s32 base = mem_u16(item + IT_KIND) & 0xF;
    const u8 i77 = mem_u8(item + IT_77);
    s32 front, back;  // s3, s4
    if (i77 & 1) {
        back = (s32)(s8)i77 * scale + base;
        front = (s32)mem_s8(item + IT_78) * scale + base;
    } else {
        front = (s32)(s8)i77 * scale + base;
        back = (s32)mem_s8(item + IT_78) * scale + base;
    }

    // Front face.
    s32 tens = front / 10;  // s2
    if (tens != 0) {
        const u32 cmd = g;
        g += 8;
        mem_w32(cmd + 0, 0x01008010);  // G_VTX 8 vertices at 0
        mem_w32(cmd + 4, virt_to_phys(vtx_buf()));
        u32 v = vtx_buf();             // vertices 0-3: tens
        vtx_buf_set(v + 16);
        ovlc_8011BF8C(v, xs[0] - 16, ys[0], 8, ys[1], 0, 0, 31, 47);
        v = vtx_buf();                 // vertices 4-7: units
        vtx_buf_set(v + 64);
        ovlc_8011BF8C(v + 48, -8, ys[0], xs[1] + 16, ys[1], 0, 0, 31, 47);
        vtx_buf_set(vtx_buf() + 48);
        dl_load_tex_id_rows(&g, (front - tens * 10) * 48, 48, TEX_DIGITS);
        dl_put(g, 0x07080A0E, 0x00080E0C);  // G_QUAD (4,5,7) (4,7,6): units
        dl_load_tex_id_rows(&g, tens * 48, 48, TEX_DIGITS);
    } else {
        const u32 cmd = g;
        g += 8;
        mem_w32(cmd + 0, 0x01004008);  // G_VTX 4 vertices at 0
        mem_w32(cmd + 4, virt_to_phys(vtx_buf()));
        const u32 v = vtx_buf();
        vtx_buf_set(v + 16);
        ovlc_8011C004(v, xs, ys, 0, 0, 31, 47);
        vtx_buf_set(vtx_buf() + 48);
        dl_load_tex_id_rows(&g, front * 48, 48, TEX_DIGITS);
    }
    dl_put(g, 0x07000206, 0x00000604);  // G_QUAD (0,1,3) (0,3,2)

    // Back face: t flipped, reverse winding.
    tens = back / 10;
    if (tens != 0) {
        const u32 cmd = g;
        g += 8;
        mem_w32(cmd + 0, 0x01008010);  // G_VTX 8 vertices at 0
        mem_w32(cmd + 4, virt_to_phys(vtx_buf()));
        u32 v = vtx_buf();
        vtx_buf_set(v + 16);
        ovlc_8011BF8C(v, xs[0] - 16, ys[0], 8, ys[1], 0, 47, 31, 0);
        v = vtx_buf();
        vtx_buf_set(v + 64);
        ovlc_8011BF8C(v + 48, -8, ys[0], xs[1] + 16, ys[1], 0, 47, 31, 0);
        vtx_buf_set(vtx_buf() + 48);
        dl_load_tex_id_rows(&g, (back - tens * 10) * 48, 48, TEX_DIGITS);
        dl_put(g, 0x070C0E0A, 0x000C0A08);  // G_QUAD (6,7,5) (6,5,4): units
        dl_load_tex_id_rows(&g, tens * 48, 48, TEX_DIGITS);
    } else {
        const u32 cmd = g;
        g += 8;
        mem_w32(cmd + 0, 0x01004008);  // G_VTX 4 vertices at 0
        mem_w32(cmd + 4, virt_to_phys(vtx_buf()));
        const u32 v = vtx_buf();
        vtx_buf_set(v + 16);
        ovlc_8011C004(v, xs, ys, 0, 47, 31, 0);
        vtx_buf_set(vtx_buf() + 48);
        dl_load_tex_id_rows(&g, back * 48, 48, TEX_DIGITS);
    }
    dl_put(g, 0x07040602, 0x00040200);  // G_QUAD (2,3,1) (2,1,0)
    *dl = g;
}

// N64 0x8011F304: item kind 0x09, two text lines. When +116 == 1, first panel 0x810A (menu_panel_draw, wobble =
// the menu frame counter 0x800A9580). Then the text set-up (text_dl_tlut) and:
//  - text 0xF109 when kind bit 0x80 is set, else 0xF108 (sub 48), in the box of model vertices 2 / 3, centred
//    within 64 units (0x8011CD58), drawn by 0x8011CE80;
//  - text 0xF105 + (kind & 0xF) (sub 32), in the box of vertices 0 / 1, the same way.
// A text whose resource is not ready is skipped.
void menu_item_draw_text_pair(u32 *dl, u32 item) {
    u32 g = *dl;  // sp+40
    if (mem_s16(item + IT_116) == 1) menu_panel_draw(&g, 0x810A, 0, mem_s16(A_FRAME_COUNT), 0, 0);
    text_dl_tlut(&g);
    u32 res = text_id_resource((mem_u16(item + IT_KIND) & 0x80) != 0 ? 0xF109 : 0xF108, 48);
    if (res != 0) {
        s32 xs[2], ys[2];  // sp+24 / sp+28, sp+32 / sp+36
        xs[0] = mem_s16(item_verts(item) + 16);
        ys[0] = mem_s16(item_verts(item) + 18);
        xs[1] = mem_s16(item_verts(item) + 24);
        ys[1] = mem_s16(item_verts(item) + 26);
        const s32 width = ovlc_8011CD58(res, xs, 64);
        ovlc_8011CE80(&g, res, xs, ys, 0, width);
    }
    res = text_id_resource((mem_u16(item + IT_KIND) & 0xF) + 0xF105, 32);
    if (res != 0) {
        s32 xs[2], ys[2];
        xs[0] = mem_s16(item_verts(item) + 0);
        ys[0] = mem_s16(item_verts(item) + 2);
        xs[1] = mem_s16(item_verts(item) + 8);
        ys[1] = mem_s16(item_verts(item) + 10);
        const s32 width = ovlc_8011CD58(res, xs, 64);
        ovlc_8011CE80(&g, res, xs, ys, 0, width);
    }
    *dl = g;
}

// N64 0x8011F4AC: the name of roster group `group` (the string at +0x26 of its 56-byte record, 0x800A9990 + 56 *
// group, through res_acquire with flags 0x8230); in game mode 12 instead text 0xF1C9 (even group) / 0xF1CA (odd).
// Box = model vertices 4 / 5 offset by (dx, dy); text set-up (text_dl_tlut), G_SETPRIMCOLOR (0, 0, 0, item alpha
// +86), centred within 160 units (0x8011CD58), drawn by 0x8011CE80 (a4 = 4). Nothing when the resource is not
// ready. a2 is not read (callers pass item +84).
void menu_group_name_draw(u32 *dl, u32 item, s32 a2, s32 group, s32 dx, s32 dy) {
    (void)a2;
    u32 g = *dl;  // sp+40
    const u32 verts = item_verts(item);  // s2
    u32 res;  // s1
    if (game_mode_get() == 12) {
        res = text_id_resource((group & 1) != 0 ? 0xF1CA : 0xF1C9, 0x8230);
    } else {
        res = res_acquire((s32)(A_GROUP_NAMES + (u32)group * 56u), 0x8230);
    }
    if (res != 0) {
        s32 xs[2], ys[2];  // sp+24 / sp+28, sp+32 / sp+36
        xs[0] = mem_s16(verts + 32) + dx;
        ys[0] = mem_s16(verts + 34) + dy;
        xs[1] = mem_s16(verts + 40) + dx;
        ys[1] = mem_s16(verts + 42) + dy;
        text_dl_tlut(&g);
        const u32 cmd = g;
        g += 8;
        ovlc_8011BD60(cmd, 0, mem_u8(item + IT_ALPHA));  // G_SETPRIMCOLOR 0, 0, 0, alpha
        const s32 width = ovlc_8011CD58(res, xs, 160);
        ovlc_8011CE80(&g, res, xs, ys, 4, width);
    }
    *dl = g;
}

}  // namespace nm
