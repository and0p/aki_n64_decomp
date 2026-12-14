// ovl_c 0x80126624-0x801278DC (the menu overlay): the tournament screens' charts (the King of the Ring bracket with
// its name plates, and the two-team series chart: lines pairing side A's five members with side B's, the win / loss
// / draw marks), the Pay Per View card header's field texts, a text-in-a-box item drawer, and two small lookups.
// Nothing here writes a match-relevant global. Static decomp from the asm (ovl_c IDA build), not yet run against a
// recording; nothing calls these yet.
//
// Tournament data read here (main segment, see nm_ovlc_08.cpp's header):
//   0x800A84F8  matches, 8 bytes each: s8 +2 result (0 not played, 1 side A won, 2 side B won, 3 draw), s8 +6 / +7
//               the two entrants (-1 = not decided). In a two-team series +6 is side A's member 0-4, +7 side B's
//               member numbered 5-9.
//   0x800A958A  s16: entrants in the bracket
//   0x800A10F8  the bracket descriptor (ovlc_80147A20); s32 +4 (0x800A10FC) an entrant count
//   0x800A1108  s32: result step phase (1 waiting for a result, 2 / 3 animating); 0x800A110C s32 the animation's
//               progress 0-255; 0x800A1114 s32 the current match
#include "nm_ovlc_28.h"
#include "nm_libultra.h"           // virt_to_phys
#include "nm_main_attires.h"       // extra_name_ptr
#include "nm_main_text_objects.h"  // text_dl_tlut
#include "nm_ovla_01.h"            // tab16_offsets_apply
#include "nm_ovla_04.h"            // date_text, clock_text, attendance_text
#include "nm_ovla_06.h"            // dl_load_tex_id
#include "nm_ovlc_19.h"            // gfx_prim_gray, vtx_pair_gray_alpha, vtx_quad_white_skew, vtx_quad_st, gfx_tex_quad
#include "nm_ovlc_21.h"            // menu_panel_draw

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_DESC = 0x800A10F8,          // the bracket descriptor (ovlc_80147A20 / ovlc_80146690)
    A_DESC_COUNT = 0x800A10FC,    // s32 desc +4: an entrant count (the low byte of the plates' flags)
    A_DESC_ALPHA = 0x800A1104,    // s32 desc +12: given the item's alpha (ovlc_80146690 reads desc byte +15)
    A_PHASE = 0x800A1108,         // s32: result step phase (1 waiting for a result, 2 / 3 animating)
    A_ANIM_T = 0x800A110C,        // s32: animation progress 0-255; its low byte at 0x800A110F
    A_MATCH_IDX = 0x800A1114,     // s32: the current match
    A_MATCHES = 0x800A84F8,       // 8-byte match records (file header)
    A_ENTRANTS_N = 0x800A958A,    // s16: entrants in the bracket
    // ovl_a data
    A_THEME_ORDER = 0x800F5384,   // u8[]: list position -> theme entry (0, 1, 2, ... 57 in the image)
    A_THEME_TABLE = 0x800F50D0,   // 12-byte theme entries: s16 +0 track, u16 +2 the theme's name text id
    A_104D08 = 0x80104D08,        // u16[4]: four codes (nm_ovlc_07: copied to items[8] +120 / +122; zero in the image)
    // ovl_c data
    A_VS_TEX = 0x80147F7A,        // u16: texture of the mark between an unplayed pairing (0x4589 = 17801 in the image)
    A_NUM_TEXT = 0x8014FD14,      // char[16][3]: " 0", " 1", ... " 9", "10" ... "15"
    // ovl_c bss
    A_PLATES_SEEN = 0x80156960,   // s32: cleared by bracket_draw; a bit per entrant tested by ovlc_80126124
    A_VTX_POOL = 0x80158328,      // u32: next free vertex in the frame's vertex buffer
    A_PPV_TEXT_0 = 0x80158170,    // char[]: Pay Per View header row 0's text (nm_ovlc_17)
    A_PPV_TEXT_1 = 0x80158186,    // char[]: header row 1's text
    A_PPV_EXTRA = 0x8015819C,     // u8: the cursor of 1054 in Pay Per View: an extra name index (0-9)
    A_PPV_COUNT = 0x8015819D,     // u8: matches on the card
    A_PPV_ATTEND = 0x801581A0,    // u16: an attendance figure (attendance_text)
    A_PPV_DATE = 0x801581A2,      // u16: a packed date (date_text)
    A_PPV_CLOCK = 0x801581A4,     // u8: a clock value (clock_text)
    // Stand-ins for menu_text_box_draw's stack pairs sp+24 / sp+32 (the callees take N64 addresses). Kept clear of
    // the other stand-ins (0x807FD800-0x807FD880, 0x807FE000-0x807FE720, 0x807FF000-0x807FFE00).
    A_STK_XS = 0x807FDC00,        // s32[2]: x0, x1
    A_STK_YS = 0x807FDC08,        // s32[2]: y0, y1
};

// Item record fields used here (136 bytes; see nm_ovlc_21.cpp).
enum : u32 {
    IT_84 = 84,      // s16: per-item phase (wobble index)
    IT_ALPHA = 86,   // u8
    IT_LEVEL = 87,   // u8: grey level of the box
    IT_KIND = 96,    // u16
    IT_PARAM = 98,   // u16: non-zero sets flag 0x800 on the bracket plates (they are not drawn)
};

// Display-list words.
constexpr u32 G_RDPPIPESYNC = 0xE7000000;
constexpr u32 G_SETPRIMCOLOR = 0xFA000000;
constexpr u32 G_SETENVCOLOR = 0xFB000000;
constexpr u32 G_VTX_4 = 0x01004008;      // gSPVertex(addr, 4, 0)
constexpr u32 G_VTX_6 = 0x0100600C;      // gSPVertex(addr, 6, 0)
constexpr u32 G_VTX_8 = 0x01008010;      // gSPVertex(addr, 8, 0)
constexpr u32 G_QUAD_A0 = 0x07000206;    // G_QUAD: triangles (0, 1, 3) (0, 3, 2)
constexpr u32 G_QUAD_A1 = 0x00000604;
constexpr u32 G_QUAD_B0 = 0x0704060A;    // G_QUAD: triangles (2, 3, 5) (2, 5, 4)
constexpr u32 G_QUAD_B1 = 0x00040A08;
constexpr u32 G_QUAD_C0 = 0x07080A0E;    // G_QUAD: triangles (4, 5, 7) (4, 7, 6)
constexpr u32 G_QUAD_C1 = 0x00080E0C;

constexpr s32 TEX_MARKS = 62;            // series marks: t 16-31 win, 32-47 loss, 48-63 draw (s 0-15)

// Appends one 8-byte command at g.
inline void dl_put(u32 &g, u32 w0, u32 w1) {
    mem_w32(g + 0, w0);
    mem_w32(g + 4, w1);
    g += 8;
}

// The series chart's row of member m (0-4 on each side): trunc((m - 0.5) * 21.0), all in double (the 0.5 / 21.0
// pairs at 0x80154EA8, 0x80154EB8, 0x80154EC8).
inline s32 series_row(s32 m) { return (s32)(((f64)m - 0.5) * 21.0); }

}  // namespace

// N64 0x80126624: draws the King of the Ring bracket (screen item `item`) into *dl.
//  - cur = the current match 0x800A1114 while the phase 0x800A1108 is 1 (waiting for its result), else -1.
//  - Clears 0x80156960, stores the item's alpha (+86) in desc +12 (0x800A1104), then ovlc_80146690 draws the
//    bracket's lines (descriptor 0x800A10F8, vertex pool 0x80158328). Combiner 0xFC5196A3 / 0x112CFE7F.
//  - flags = desc +4 (0x800A10FC, an entrant count, in the low byte) | 0x800 when item +98 is set.
//  - The champion's plate: with fewer than 9 entrants at the final's match point (ovlc_80147A20 of match n - 2);
//    with 9 or more ovlc_801264E8 draws the semi-finals / final first and the champion goes at (0, 24). The
//    champion is match n - 1's +6 (the record after the final); flag 0x100 when cur == n - 1.
//  - Then every match from n - 3 (9+ entrants) or n - 2 down to 0: its geometry, a pipe sync + the combiner again,
//    flags = desc +4 | 0x800 (item +98) | 0x400 (result != 0) | 0x100 (the current match); when side A's and B's x
//    differ, ovlc_80126418 draws the winner moving toward the match point (out path at sp+40); then side A's plate
//    (0x200 when B won, result 2) and side B's (0x200 when A won, result 1).
//  - Ends with a pipe sync.
void bracket_draw(u32* dl, u32 item) {
    u32 g = *dl;   // sp+48
    s32 cur = -1;  // s5
    if (mem_s32(A_PHASE) == 1)
        cur = mem_s32(A_MATCH_IDX);
    mem_w32(A_PLATES_SEEN, 0);
    mem_w32(A_DESC_ALPHA, mem_u8(item + IT_ALPHA));
    ovlc_80146690(&g, A_VTX_POOL, A_DESC);
    dl_put(g, 0xFC5196A3, 0x112CFE7F);   // G_SETCOMBINE
    u32 flags;   // s1
    if (mem_u16(item + IT_PARAM) != 0)
        flags = mem_u32(A_DESC_COUNT) | 0x800;
    else
        flags = mem_u32(A_DESC_COUNT);

    s16 pt[6];    // sp+24: entrant A x, y, entrant B x, y, match x, y
    s16 path[3];  // sp+40: ovlc_80126418's out
    s32 m;        // s2
    s32 n = mem_s16(A_ENTRANTS_N);
    if (!(n < 9)) {
        ovlc_801264E8(&g, item, cur, flags);
        s32 n2 = mem_s16(A_ENTRANTS_N);
        pt[4] = 0;
        pt[5] = 24;
        m = n2 - 3;
    } else {
        ovlc_80147A20(A_DESC, (s8)(n - 2), pt);
        m = mem_s16(A_ENTRANTS_N) - 2;
    }
    {
        s32 last = mem_s16(A_ENTRANTS_N) - 1;
        u32 hl = (u32)(cur == last) << 8;
        ovlc_80126124(&g, item, &pt[4], mem_s8(A_MATCHES + 6 + 8u * (u32)last), flags | hl);
    }
    while (m >= 0) {
        u32 rec = A_MATCHES + 8u * (u32)m;   // s0
        ovlc_80147A20(A_DESC, (s8)m, pt);
        dl_put(g, G_RDPPIPESYNC, 0);
        dl_put(g, 0xFC5196A3, 0x112CFE7F);   // G_SETCOMBINE
        u32 f = mem_u32(A_DESC_COUNT) | ((u32)(mem_u16(item + IT_PARAM) != 0) << 11) |
                ((u32)(mem_s8(rec + 2) != 0) << 10) | ((u32)(m == cur) << 8);
        if (pt[0] != pt[2])
            ovlc_80126418(&g, item, pt, path, rec, f);
        m--;
        ovlc_80126124(&g, item, &pt[0], mem_s8(rec + 6), f | ((u32)(mem_s8(rec + 2) == 2) << 9));
        ovlc_80126124(&g, item, &pt[2], mem_s8(rec + 7), f | ((u32)(mem_s8(rec + 2) == 1) << 9));
    }
    dl_put(g, G_RDPPIPESYNC, 0);
    *dl = g;
}

// N64 0x80126904: draws the two-team series chart (screen item `item`): side A's members on the left (x -26),
// side B's on the right (x +26), member m at row y = trunc((m - 0.5) * 21.0) (side B's members are numbered 5-9,
// so m - 5). Nothing (and *dl untouched) while the current match 0x800A1114 is negative.
//  1. Combiner 0xFC51C6A3 / 0x448E7F3F, prim grey 0 at the item's alpha (+86), env colour white.
//  2. Each of the 10 match records but the current one with both members set: a glowing line (-26, yA) to
//     (26, yB): 6 vertices = three edges 3 apart (grey 64 alpha 64, grey 192 alpha 255, grey 64 alpha 64) and two
//     G_QUADs between them.
//  3. The current match (both members set, else stop): combiner 0xFC51FEA3 / 0x44FE773B, then a white band. In
//     phase 3 (0x800A1108, the result animation) it grows in from both ends toward the middle: with t = 0x800A110C,
//     half-thickness h = 3t / 256, the left piece runs from x -26 to -(26 - 26t / 256), y from yA to
//     yA + (mid - yA) t / 256 (mid = (yA + yB) / 2), the right piece the same from yB; 8 vertices. Otherwise one
//     band (-26, yA +- 3) to (26, yB +- 3).
//  4. The mark, for the current match, or in phase 3 for the match before it (its rows recomputed): pipe sync,
//     combiner 0xFC5196A3 / 0x112CFE7F. Not played (result +2 == 0): texture u16 0x80147F7A (17801 in the image)
//     as a 24 x 24 quad at (0, mid). Played: texture 62, in phase 2 prim alpha = t's low byte; a mark left of side
//     A's member (x -26..-10) and right of side B's (x 10..26), 16 high, rows t 16 (win), 32 (loss), 48 (draw):
//     result 1 = A won (16 / 32), 2 = B won (32 / 16), 3 = draw (48 / 48). Nothing more if a texture is not ready.
void series_pairings_draw(u32* dl, u32 item) {
    u32 g = *dl;   // sp+40
    if (mem_s32(A_MATCH_IDX) < 0)
        return;
    mem_w32(g + 4, 0x448E7F3F);
    mem_w32(g + 0, 0xFC51C6A3);   // G_SETCOMBINE
    gfx_prim_gray(g + 8, 0, mem_u8(item + IT_ALPHA));
    g += 16;
    dl_put(g, G_SETENVCOLOR, 0xFFFFFFFF);

    // 2. The other matches' lines.
    for (s32 i = 0; i < 10; i++) {   // s4; s1 = the record's +7
        if (i == mem_s32(A_MATCH_IDX))
            continue;
        const u32 rec = A_MATCHES + 8u * (u32)i;
        const s32 a = mem_s8(rec + 6);
        if (a < 0)
            continue;
        const s32 b = mem_s8(rec + 7);
        if (b < 0)
            continue;
        const s32 ya = series_row(a);       // s2
        const s32 yb = series_row(b - 5);   // s3
        const u32 at = g;
        g += 8;
        mem_w32(at + 0, G_VTX_6);
        mem_w32(at + 4, virt_to_phys(mem_u32(A_VTX_POOL)));
        u32 v = mem_u32(A_VTX_POOL);
        mem_w32(A_VTX_POOL, v + 16);
        vtx_pair_gray_alpha(v, -26, ya - 3, 26, yb - 3, 64, 64);
        v = mem_u32(A_VTX_POOL);
        mem_w32(A_VTX_POOL, v + 32);
        vtx_pair_gray_alpha(v + 16, -26, ya, 26, yb, 192, 255);
        v = mem_u32(A_VTX_POOL);
        mem_w32(A_VTX_POOL, v + 32);
        vtx_pair_gray_alpha(v + 16, -26, ya + 3, 26, yb + 3, 64, 64);
        mem_w32(A_VTX_POOL, mem_u32(A_VTX_POOL) + 16);
        dl_put(g, G_QUAD_A0, G_QUAD_A1);
        dl_put(g, G_QUAD_B0, G_QUAD_B1);
    }

    // 3. The current match's band.
    u32 rec = A_MATCHES + 8u * (u32)mem_s32(A_MATCH_IDX);   // s4
    if (mem_s8(rec + 6) < 0 || mem_s8(rec + 7) < 0) {
        *dl = g;
        return;
    }
    const u32 s0 = g;
    g += 8;
    mem_w32(s0 + 0, 0xFC51FEA3);   // G_SETCOMBINE
    mem_w32(s0 + 4, 0x44FE773B);
    s32 ya = series_row(mem_s8(rec + 6));       // s2
    s32 yb = series_row(mem_s8(rec + 7) - 5);   // s3
    if (mem_s32(A_PHASE) == 3) {
        const s32 t = mem_s32(A_ANIM_T);
        const s32 inner = 26 - (t * 26) / 256;   // s5
        const s32 h = (t * 3) / 256;             // s1
        mem_w32(s0 + 8, G_VTX_8);
        g = s0 + 16;
        mem_w32(s0 + 12, virt_to_phys(mem_u32(A_VTX_POOL)));
        const s32 mid = (ya + yb) / 2;           // s0
        const s32 ea = ya + ((mid - ya) * mem_s32(A_ANIM_T)) / 256;
        u32 v = mem_u32(A_VTX_POOL);
        mem_w32(A_VTX_POOL, v + 16);
        vtx_quad_white_skew(v, -26, -inner, ya - h, ea - h, ya + h, ea + h);
        dl_put(g, G_QUAD_A0, G_QUAD_A1);
        const s32 eb = yb + ((mid - yb) * mem_s32(A_ANIM_T)) / 256;
        v = mem_u32(A_VTX_POOL);
        mem_w32(A_VTX_POOL, v + 48);
        mem_w32(A_VTX_POOL, v + 64);
        vtx_quad_white_skew(v + 48, inner, 26, eb - h, yb - h, eb + h, yb + h);
        mem_w32(A_VTX_POOL, mem_u32(A_VTX_POOL) + 48);
        dl_put(g, G_QUAD_C0, G_QUAD_C1);
    } else {
        mem_w32(s0 + 8, G_VTX_4);
        g = s0 + 16;
        mem_w32(s0 + 12, virt_to_phys(mem_u32(A_VTX_POOL)));
        const u32 v = mem_u32(A_VTX_POOL);
        mem_w32(A_VTX_POOL, v + 16);
        vtx_quad_white_skew(v, -26, 26, ya - 3, yb - 3, ya + 3, yb + 3);
        mem_w32(A_VTX_POOL, mem_u32(A_VTX_POOL) + 48);
        dl_put(g, G_QUAD_A0, G_QUAD_A1);
    }

    // 4. The mark.
    if (mem_s32(A_PHASE) == 3) {
        rec = A_MATCHES - 8 + 8u * (u32)mem_s32(A_MATCH_IDX);   // the match before (0x800A84F0 + 8 * cur)
        ya = series_row(mem_s8(rec + 6));
        yb = series_row(mem_s8(rec + 7) - 5);
    }
    dl_put(g, G_RDPPIPESYNC, 0);
    dl_put(g, 0xFC5196A3, 0x112CFE7F);   // G_SETCOMBINE
    if (mem_s8(rec + 2) == 0) {
        if (dl_load_tex_id(&g, mem_u16(A_VS_TEX)) != 0) {
            const s32 mid = (ya + yb) / 2;
            gfx_tex_quad(&g, -12, mid - 12, 12, mid + 12, 0, 0, 31, 31);
        }
        *dl = g;
        return;
    }
    if (dl_load_tex_id(&g, TEX_MARKS) == 0) {
        *dl = g;
        return;
    }
    if (mem_s32(A_PHASE) == 2)
        dl_put(g, G_SETPRIMCOLOR, mem_u8(A_ANIM_T + 3));
    s32 ta, tb;   // s1, s4: texel rows of side A's and side B's marks
    const s32 res = mem_s8(rec + 2);
    if (res == 3) {
        ta = 48;
        tb = 48;
    } else if (res == 1) {
        ta = 16;
        tb = 32;
    } else {
        ta = 32;
        tb = 16;
    }
    const u32 at = g;
    g += 8;
    mem_w32(at + 0, G_VTX_8);
    mem_w32(at + 4, virt_to_phys(mem_u32(A_VTX_POOL)));
    u32 v = mem_u32(A_VTX_POOL);
    mem_w32(A_VTX_POOL, v + 16);
    vtx_quad_st(v, -26, ya - 8, -10, ya + 8, 0, ta, 15, ta + 15);
    v = mem_u32(A_VTX_POOL);
    mem_w32(A_VTX_POOL, v + 64);
    vtx_quad_st(v + 48, 10, yb - 8, 26, yb + 8, 0, tb, 15, tb + 15);
    mem_w32(A_VTX_POOL, mem_u32(A_VTX_POOL) + 48);
    dl_put(g, G_QUAD_A0, G_QUAD_A1);
    dl_put(g, G_QUAD_C0, G_QUAD_C1);
    *dl = g;
}

// N64 0x80127108: the text of number n (0-15) as two characters, space padded: 0x8014FD14 + 3n (" 0" ... "15").
// Used by ppv_field_text for the card's match count.
u32 two_char_number_text(s32 n) { return A_NUM_TEXT + 3u * (u32)n; }

// N64 0x80127120: the text of a Pay Per View header field by its text code (the item codes 0x510D-0x5113, and
// 0x8800-0x8803 for four of them again). Returns a string address, or 0 when there is none:
//   0x510D, 0x8800  row 0's text 0x80158170          0x510E, 0x8801  extra name [u8 0x8015819C] when it is < 10
//   0x510F, 0x8802  row 1's text 0x80158186          0x5110, 0x8803  " n" for the card's match count 0x8015819D
//   0x5111          date_text(u16 0x801581A2)        0x5113          attendance_text(u16 0x801581A0)
//   other (0x5112)  clock_text(u8 0x801581A4)        (all with the second argument 0)
u32 ppv_field_text(s32 code) {
    u32 r = 0;   // v1
    switch (code) {
    case 0x5111:
        r = date_text(mem_u16(A_PPV_DATE), 0);
        break;
    case 0x510D:
    case 0x8800:
        r = A_PPV_TEXT_0;
        break;
    case 0x510F:
    case 0x8802:
        r = A_PPV_TEXT_1;
        break;
    case 0x510E:
    case 0x8801: {
        const u32 i = mem_u8(A_PPV_EXTRA);
        if (i < 10)
            r = extra_name_ptr((s32)i);
        break;
    }
    case 0x5110:
    case 0x8803: {
        const u32 c = mem_u8(A_PPV_COUNT);
        if (c != 0)
            r = two_char_number_text((s32)c);
        break;
    }
    case 0x5113:
        r = attendance_text(mem_u16(A_PPV_ATTEND), 0);
        break;
    default:
        r = clock_text(mem_u8(A_PPV_CLOCK), 0);
        break;
    }
    return r;
}

// N64 0x80127274: draws text `text` in a box at (x, y) from template `tmpl` (s16 +32 left, +34 top, +42 bottom),
// `w` the right edge relative to x. `flags`:
//   == 0: first the menu panel 0x810F (menu_panel_draw with item +96, wobble item +84, offset (x, y)).
//   bit 1 clear: the box texture 81 over x tmpl+32 + x - 4 .. x + w, y tmpl+34 + y .. tmpl+42 + y, prim grey
//     item +87 at the item's alpha and wobbled with tab16_offsets_apply(item +84), or with bit 0 set grey 128 and
//     not wobbled.
//   Then prim grey 0 at the item's alpha, the TLUT set-up (text_dl_tlut) and the text over x tmpl+32 + x ..
//   x + w - 4 (same rows), ovlc_8011CE80(text, 0, width).
void menu_text_box_draw(u32* dl, u32 item, u32 tmpl, s32 x, s32 y, u32 text, s32 w, s32 width, s32 flags) {
    u32 g = *dl;   // sp+40
    if (flags == 0)
        menu_panel_draw(&g, 0x810F, mem_u16(item + IT_KIND), mem_s16(item + IT_84), x, y);
    if (!(flags & 2)) {
        mem_w32(A_STK_YS + 0, (u32)(mem_s16(tmpl + 34) + y));
        mem_w32(A_STK_YS + 4, (u32)(mem_s16(tmpl + 42) + y));
        mem_w32(A_STK_XS + 4, (u32)(w + x));
        mem_w32(A_STK_XS + 0, (u32)(mem_s16(tmpl + 32) + (x - 4)));
        if (!(flags & 1)) {
            const u32 at = g;
            g += 8;
            gfx_prim_gray(at, mem_u8(item + IT_LEVEL), mem_u8(item + IT_ALPHA));
            tab16_offsets_apply(mem_s16(item + IT_84), A_STK_XS, A_STK_YS);
        } else {
            const u32 at = g;
            g += 8;
            gfx_prim_gray(at, 128, mem_u8(item + IT_ALPHA));
        }
        ovlc_80122D88(&g, 81, A_STK_XS, A_STK_YS);
    }
    {
        const u32 at = g;
        g += 8;
        gfx_prim_gray(at, 0, mem_u8(item + IT_ALPHA));
    }
    mem_w32(A_STK_YS + 0, (u32)(mem_s16(tmpl + 34) + y));
    mem_w32(A_STK_YS + 4, (u32)(mem_s16(tmpl + 42) + y));
    mem_w32(A_STK_XS + 4, (u32)(w + (x - 4)));
    mem_w32(A_STK_XS + 0, (u32)(mem_s16(tmpl + 32) + x));
    text_dl_tlut(&g);
    ovlc_8011CE80(&g, text, A_STK_XS, A_STK_YS, 0, width);
    *dl = g;
}

// N64 0x80127428: which of the four u16 codes at 0x80104D08 equals `code`: 4, 5, 6 or 7 for the first, second,
// third or fourth (first match wins), else -1. The codes are set at run time (zero in the image); nm_ovlc_07 copies
// them into menu 1074's items as two byte pairs. What 4-7 index is not known.
s32 ovlc_80127428(s32 code) {
    if ((s32)mem_u16(A_104D08 + 0) == code) return 4;
    if ((s32)mem_u16(A_104D08 + 2) == code) return 5;
    if ((s32)mem_u16(A_104D08 + 4) == code) return 6;
    return (s32)mem_u16(A_104D08 + 6) != code ? -1 : 7;
}

// N64 0x80127880: the text id of entry i of a list: kind 2 -> 0xF1FC + i, kind 3 -> 0xF23C + i, any other kind ->
// the name text (u16 +2) of theme entry 0x800F5384[i] in the 12-byte theme table 0x800F50D0 (an entrance music
// list; 0x800F5384 is 0, 1, 2, ... in the image). What lists kinds 2 and 3 are is not known.
s32 theme_list_text_id(s32 kind, s32 i) {
    if (kind == 2)
        return i + 0xF1FC;
    if (kind == 3)
        return i + 0xF23C;
    return mem_u16(A_THEME_TABLE + 2 + 12u * (u32)mem_u8(A_THEME_ORDER + (u32)i));
}

}  // namespace nm
