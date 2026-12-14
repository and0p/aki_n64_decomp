// ovl_c (the menus) 0x801278DC-0x80128D2C: menu item drawers. Kind 0x51, a labelled value field (a wrestler's
// name, a stored string, a number such as height / weight, or a choice from a text list) with its drop-down list
// while it is open; kind 0x88, the Pay Per View card's header rows drawn as items; kind 0x55, an option row (label,
// current value, side caps). Static decomp from the asm (ovl_c IDA build), not yet run against a recording; nothing
// calls these yet.
#include "nm_ovlc_29.h"
#include "nm_ovla_01.h"            // tab16_offsets_apply (0x800DAC40)
#include "nm_ovla_04.h"            // text_id_resource (0x800DD6C4), text_id_string (0x800DD740)
#include "nm_ovla_05.h"            // res_acquire (0x800DF3BC), res_acquire_number (0x800DF4D0)
#include "nm_ovla_06.h"            // dl_load_tex_id (0x800E06D8)
#include "nm_ovla_12.h"            // ovla_800E7180
#include "nm_strings.h"            // string_get_a (0x8000A830)
#include "nm_main_text_objects.h"  // text_dl_tlut (0x8000A3B8)

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_FRAME_COUNT = 0x800A9580,   // s16 (lh here): the menu loop's frame counter, the wobble index of the caps
    // between ovl_a and ovl_c (bss)
    A_STR_PTR_5101 = 0x80106510,  // u32: the string kind 0x5101 shows (a pointer; meaning not known)
    A_STR_5102 = 0x80105E18,      // char[34]: the string kind 0x5102 shows (filled at run time)
    A_STR_5103 = 0x80105E3A,      // char[]: the string kind 0x5103 shows (filled at run time)
    // ovl_c data
    T_FIELD_TEX_TEXT = 0x80148168,  // {u16 texture, u16 label text kind}[]: a field's backing image (0x4587 for
                                    //   most) and label (0xF07B ...), indexed by the low byte of T_FIELD_STYLE
    T_PPV_ROW_TEX = 0x8014811C,   // u16[4] by kind & 0xF: the header row label images 0x4849, 0x484A, 0x484B, 0x484C
    T_FIELD_STYLE = 0x801487CC,   // u16 by kind & 0x7F: 0x66E, 0, 0x66E, 0x66F ... 0x676 (0 = no backing / label)
    T_PPV_MARK_RECT_3 = 0x8014BE90,  // u32: rect for the pulsing marker of row 0x88x3 (0x8014AFD8)
    T_PPV_MARK_RECT = 0x8014BE94,    // u32: rect for the other rows (0x8014AFC8)
    T_RANGE_ROWS = 0x8014E570,    // s16[3][3]: per list row {direction, mode-0 value, mode-1 value}:
                                  //   {-1, 60, 200}, {1, 95, 410}, {0, 0, 0} (0 = show the item's own value)
    T_OPTION_DEFS = 0x8014F7AC,   // 10-byte records by option param: +0 u16 label text id, +2 u16 first value record,
                                  //   +4 s8 number of choices
    T_OPTION_VALUES = 0x8014F664, // 8-byte value records: +0 u32 a list of 6-byte {u16 key, u16 ?, u16 letter-number
                                  //   value} entries, +4 u16 text id, +6 u16 entry count
    // Stand-ins for the originals' stack pairs (callees take N64 addresses). Clear of the other stand-ins
    // (0x807FD800-0x807FD8A0, 0x807FE000-0x807FE720, 0x807FF000-0x807FFE00).
    A_STK_LIST_XS = 0x807FC900,   // menu_field_list_draw sp+40: scroll bar xs
    A_STK_LIST_YS = 0x807FC908,   //   sp+48: scroll bar ys
    A_STK_FIELD_XS = 0x807FC920,  // menu_field_draw sp+32
    A_STK_FIELD_YS = 0x807FC928,  //   sp+40
    A_STK_PPV_XS = 0x807FC940,    // ppv_header_row_draw sp+40
    A_STK_PPV_YS = 0x807FC948,    //   sp+48
    A_STK_LETTER_XS = 0x807FC960, // option_letter_value_draw sp+24
    A_STK_LETTER_YS = 0x807FC968, //   sp+32
    A_STK_NUM_XS = 0x807FC980,    // option_number_value_draw sp+24
    A_STK_NUM_YS = 0x807FC988,    //   sp+32
    A_STK_CAPS_XS = 0x807FC9A0,   // option_caps_draw sp+32
    A_STK_CAPS_YS = 0x807FC9A8,   //   sp+40
    A_STK_CAPS_XS2 = 0x807FC9B0,  //   sp+48
    A_STK_OPT_XS = 0x807FC9C0,    // menu_option_row_draw sp+24
    A_STK_OPT_YS = 0x807FC9C8,    //   sp+32
};

// Item record fields (136 bytes; see nm_ovlc_01.cpp). +72 s16 an open / close timer (-127..127), +76 s8 a list's
// first visible line, +84 s16 the wobble phase, +86 u8 alpha, +87 u8 grey level for the prim colour (0 = plain),
// +96 u16 kind word, +98 u16 second parameter, +104 the template (its +4 is the item's rect record of s16s),
// +116 s16 value / cursor, +118 s16 column / line count, +120 s16 value-record offset.
enum : u32 {
    IT_TIMER = 72, IT_TOP = 76, IT_WOBBLE = 84, IT_ALPHA = 86, IT_GREY = 87, IT_KIND = 96, IT_PARAM2 = 98,
    IT_TMPL = 104, IT_VALUE = 116, IT_118 = 118, IT_120 = 120,
};

constexpr u32 G_SETCOMBINE_HI = 0xFC5196A3;  // G_SETCOMBINE: colour (ENV - TEXEL0) * PRIM + TEXEL0,
constexpr u32 G_SETCOMBINE_LO = 0x112CFE7F;  //   alpha TEXEL0 * PRIM alpha
constexpr u32 G_SETPRIMCOLOR = 0xFA000000;
constexpr u32 G_RDPPIPESYNC = 0xE7000000;

constexpr u32 TEXT_FLAGS = 0x8030;  // the text resource flags these drawers use
constexpr u32 TEXT_OVER = 0xF316;   // text shown for a number over its range (what it says is not known)

constexpr double K_1_127 = 0.007874015748031496;  // 1 / 127 (doubles at 0x80154F10, F20, F30)

// The item's rect record (template +4).
inline u32 item_rect(u32 item) { return mem_u32(mem_u32(item + IT_TMPL) + 4); }
inline s32 r16(u32 rect, u32 off) { return mem_s16(rect + off); }
inline void pair(u32 at, s32 a, s32 b) {
    mem_w32(at + 0, (u32)a);
    mem_w32(at + 4, (u32)b);
}
// Appends G_SETPRIMCOLOR (0, 0, 0, alpha) style words.
inline void put(u32 *g, u32 w0, u32 w1) {
    const u32 p = *g;
    *g = p + 8;
    mem_w32(p, w0);
    mem_w32(p + 4, w1);
}
// alpha * t / 127 for the fade of kinds with bit 0x80: t = timer when it is positive, else timer + 127 (the
// original's magic-number division, truncating).
inline s32 fade_alpha(u32 item) {
    s32 t = mem_s16(item + IT_TIMER);
    const s32 a = mem_u8(item + IT_ALPHA);
    if (t <= 0)
        t += 127;
    return (a * t) / 127;
}

}  // namespace

// N64 0x801278DC: the drop-down list of an open field (menu_field_draw, kind 0x51, while item +98 != 0). `open`
// (0..127) is how far it has opened; rows slide out by open / 127 of their full spacing. x_right / width are the
// field's text box right edge and width. Works on a local copy of *dl (sp+56). By `mode`:
//  - 0 / 1 (kinds 0x5104 / 0x5105; a guess: height in inches / weight in pounds): three rows from T_RANGE_ROWS:
//    the range's low end (60 / 200) 17.5 px above, high end (95 / 410) below, and in the middle the item's value
//    (+116), or text 0xF316 when it is over the high end. Number texts res_acquire_number with flags 0x8830 /
//    0x8870; the outer rows have the grey backing (flags 1), the middle the panel (flags 0).
//  - 6 (kind 0x510A): the 2 x 8 grid (ovlc_80127478). With +98 == 2 one cell (+118 column, +116 row) is the
//    cursor: every other cell flags 1, then the cursor cell flags 0. Otherwise whole row +116 is the cursor: the
//    other rows' two cells flags 1, then its two cells flags 2. Nothing when +116 < 0.
//  - anything else (2-5, kinds 0x5106-0x5109): eight lines of list `mode` (ovlc_80127880) from line +76, 14 px
//    apart, flags 1, skipping the cursor line (+116 - +76), which is drawn last with flags 0 when it is on screen;
//    a scroll bar (0x8011E2B4, 8 of +118 lines from +76) at x_right + 4..12 when the list has 9 lines or more.
void menu_field_list_draw(u32 *dl, u32 item, s32 open, s32 mode, s32 x_right, s32 width) {
    u32 g = *dl;  // sp+56
    s32 tflags = TEXT_FLAGS;  // s5
    s32 i;  // s1

    if (mode >= 0) {
        if (mode < 2) {
            // 0x80127AB0: the three range rows.
            s32 col, max;  // s0 (word index into T_RANGE_ROWS), fp
            if (mode != 1) {
                tflags = 0x8830;
                col = 1;
                max = 95;
            } else {
                tflags = 0x8870;
                col = 2;
                max = 410;
            }
            for (i = 0; i < 3; i++, col += 3) {
                const u32 row = T_RANGE_ROWS + (u32)i * 6;  // s3
                const s32 v = mem_s16(T_RANGE_ROWS + (u32)col * 2);
                u32 res;
                if (v != 0) {
                    res = res_acquire_number(v, tflags);
                } else {
                    const s32 cur = mem_s16(item + IT_VALUE);
                    if (max < cur)
                        res = text_id_resource(TEXT_OVER, (u32)tflags);
                    else
                        res = res_acquire_number(cur, tflags);
                }
                if (res == 0)
                    continue;
                const double f0 = (double)open * 17.5;  // 0x80154F08
                const double f2 = ((double)mem_s16(row) * f0) * K_1_127;
                ovlc_80127274(&g, item, item_rect(item), 0, (s32)f2, res, x_right, width, i != 2 ? 1 : 0);
            }
            *dl = g;
            return;
        }
        if (mode == 6) {
            // 0x80127950: the 2 x 8 grid.
            for (i = 0; i < 8; i++) {
                if (mem_u16(item + IT_PARAM2) == 2) {
                    for (s32 c = 0; c < 2; c++) {
                        if (i == mem_s16(item + IT_VALUE) && c == mem_s16(item + IT_118))
                            continue;
                        ovlc_80127478(&g, item, c, i, open, x_right, width, 1);
                    }
                } else {
                    if (i == mem_s16(item + IT_VALUE))
                        continue;
                    ovlc_80127478(&g, item, 0, i, open, x_right, width, 1);
                    ovlc_80127478(&g, item, 1, i, open, x_right, width, 1);
                }
            }
            const s32 cur = mem_s16(item + IT_VALUE);
            if (cur >= 0) {
                if (mem_u16(item + IT_PARAM2) == 2) {
                    ovlc_80127478(&g, item, mem_s16(item + IT_118), cur, open, x_right, width, 0);
                } else {
                    ovlc_80127478(&g, item, 0, cur, open, x_right, width, 2);
                    ovlc_80127478(&g, item, 1, mem_s16(item + IT_VALUE), open, x_right, width, 2);
                }
            }
            *dl = g;
            return;
        }
    }

    // 0x80127BC8: a text list, eight lines from line +76.
    const s32 cursor = mem_s16(item + IT_VALUE) - mem_s8(item + IT_TOP);  // s0
    for (i = 0; i < 8; i++) {
        if (i == cursor)
            continue;
        const s32 id = ovlc_80127880(mode, mem_s8(item + IT_TOP) + i);
        const u32 res = text_id_resource((u32)id, (u32)tflags);
        if (res == 0)
            continue;
        const double f0 = (double)open * 14.0;  // 0x80154F18
        const double f2 = ((double)i * f0) * K_1_127;
        ovlc_80127274(&g, item, item_rect(item), 0, (s32)f2, res, x_right, width, 1);
    }
    if ((u32)cursor < 8) {
        const double f0 = (double)open * 14.0;  // 0x80154F28
        const s32 dy = (s32)(((double)cursor * f0) * K_1_127);
        const s32 id = ovlc_80127880(mode, mem_s16(item + IT_VALUE));
        const u32 res = text_id_resource((u32)id, (u32)tflags);
        if (res != 0)
            ovlc_80127274(&g, item, item_rect(item), 0, dy, res, x_right, width, 0);
    }
    if (mem_s16(item + IT_118) >= 9) {
        // ys[1] = open * 98/127 + 7 (doubles 0x80154F38, 0x80154F40): the bar grows with the list.
        const double f0 = (double)open * 0.7716535433070866 + 7.0;
        pair(A_STK_LIST_XS, x_right + 4, x_right + 12);
        pair(A_STK_LIST_YS, -7, (s32)f0);
        ovlc_8011E2B4(&g, mem_s8(item + IT_TOP), 8, mem_s16(item + IT_118), A_STK_LIST_XS, A_STK_LIST_YS);
    }
    *dl = g;
}

// N64 0x80127DCC: item kind 0x51, a labelled value field (bit 0x80 of the kind word fades it with the timer +72).
// k = kind & 0xFF7F picks what it shows (the string s2, the list mode s4, text flags from 0x8030):
//   0x5100 a wrestler's short name: string_get_a(+98 & 0xFFF, bank (+98 >> 12) & 3); label text kind
//          0xF072 + bank;
//   0x5101 the string *0x80106510; 0x5102 / 0x5103 the strings at 0x80105E18 / 0x80105E3A;
//   0x5104 the number +116 (flags | 0x800; text 0xF316 when >= 96), list mode 0;
//   0x5105 the number +116 (flags | 0x840; text 0xF316 when >= 411), list mode 1 (a guess: height in inches 60-95
//          and weight in pounds 200-410, from the ranges);
//   0x5106-0x5109 list modes 2-5 and 0x510A the grid (mode 6); the shown text is entry +116 of the list;
//   0x510D-0x5110 the Pay Per View header strings (ovlc_80127120), shown with no list;
//   other kinds draw nothing (and leave *dl alone).
// The width in 20ths (ovlc_8013DD9C, a per-kind table; 0 = draw nothing) narrows the box: x1 = x0 + (x1 - x0) *
// n / 20 and the text width rect +44 the same. Then, when the kind's style (T_FIELD_STYLE) is non-zero: the
// combiner, prim grey +87 (faded with the timer for bit 0x80), its backing image (T_FIELD_TEX_TEXT, from rect +16
// to the box's right, s 0..rect +28, t 0..rect +30; it wobbles with +84 unless the list is open), prim grey 0, the
// label (ovlc_80122B40), prim grey 0. Finally, while the list is open (+98 != 0 with a list mode; open = 127 -
// timer, or -timer while it is negative), menu_field_list_draw; otherwise the string in rect +32..right - 4.
void menu_field_draw(u32 *dl, u32 item) {
    s32 tflags = TEXT_FLAGS;  // sp+92
    u32 g = *dl;  // sp+48
    const u32 rect = item_rect(item);  // s5
    const s32 kind = mem_u16(item + IT_KIND) & 0xFF7F;  // fp
    s32 mode = -1;  // s4
    u32 str = 0;  // s2

    if ((u32)(kind - 0x510D) < 4) {
        str = ovlc_80127120(kind);
    } else {
        const u32 k = (u32)(kind - 0x5100);
        if (k >= 11)
            return;
        // Jump table 0x80154F48.
        switch (k) {
        case 0: {
            const u32 p = mem_u16(item + IT_PARAM2);
            str = string_get_a((s32)(p & 0xFFF), (s32)((p >> 12) & 3));
            break;
        }
        case 1: str = mem_u32(A_STR_PTR_5101); break;
        case 2: str = A_STR_5102; break;
        case 3: str = A_STR_5103; break;
        case 4: {
            const s32 v = mem_s16(item + IT_VALUE);
            str = (u32)v | 0xC0000000u;  // res_acquire's number-text key
            if (v >= 96)
                str = text_id_string(TEXT_OVER);
            else
                tflags |= 0x800;
            mode = 0;
            break;
        }
        case 5: {
            const s32 v = mem_s16(item + IT_VALUE);
            str = (u32)v | 0xC0000000u;
            if (v >= 411)
                str = text_id_string(TEXT_OVER);
            else
                tflags |= 0x840;
            mode = 1;
            break;
        }
        case 6: mode = 2; break;
        case 7: mode = 3; break;
        case 8: mode = 4; break;
        case 9: mode = 5; break;
        default: mode = 6; break;  // case 10
        }
    }

    s32 open = 0;  // s6
    if (mode >= 0) {
        if (mode != 6 && str == 0)
            str = text_id_string((u32)ovlc_80127880(mode, mem_s16(item + IT_VALUE)));
        if (mem_u16(item + IT_PARAM2) != 0) {
            open = -mem_s16(item + IT_TIMER);
            if (open <= 0)
                open += 127;
        }
    }

    const s32 n20 = ovlc_8013DD9C(kind);  // s7
    if (n20 == 0)
        return;
    const u32 style = mem_u16(T_FIELD_STYLE + (u32)(kind & 0x7F) * 2);  // a2
    const u32 xs = A_STK_FIELD_XS, ys = A_STK_FIELD_YS;  // sp+32 / sp+40
    const s32 x0 = r16(rect, 32);
    pair(xs, x0, r16(rect, 40));
    pair(ys, r16(rect, 34), r16(rect, 42));
    if (n20 < 20)
        mem_w32(xs + 4, (u32)(x0 + ((mem_s32(xs + 4) - x0) * n20) / 20));
    const s32 x_right = mem_s32(xs + 4);  // sp+84

    if (style != 0) {
        const u32 g0 = g;
        mem_w32(g0, G_SETCOMBINE_HI);
        mem_w32(g0 + 4, G_SETCOMBINE_LO);
        g = g0 + 8;
        mem_w32(xs, (u32)r16(rect, 16));
        const s32 s_max = r16(rect, 28);  // s3
        const u32 t = (style & 0xFF) * 2;  // sp+68
        const s32 t_max = r16(rect, 30);  // sp+76
        if (mem_u8(item + IT_GREY) != 0) {
            g = g0 + 16;
            if (mem_u16(item + IT_KIND) & 0x80)
                ovlc_8011BD60(g0 + 8, mem_u8(item + IT_GREY), fade_alpha(item));
            else
                ovlc_8011BD60(g0 + 8, mem_u8(item + IT_GREY), mem_u8(item + IT_ALPHA));
        }
        dl_load_tex_id(&g, mem_u16(T_FIELD_TEX_TEXT + t * 2));  // return not used
        if (open == 0)
            tab16_offsets_apply(mem_s16(item + IT_WOBBLE), xs, ys);
        ovlc_8011CA60(&g, xs, ys, 0, 0, s_max, t_max);
        if (mem_u8(item + IT_GREY) != 0) {
            const u32 at = g;
            g += 8;
            if (mem_u16(item + IT_KIND) & 0x80)
                ovlc_8011BD60(at, 0, fade_alpha(item));
            else
                ovlc_8011BD60(at, 0, mem_u8(item + IT_ALPHA));
        }
        if (kind == 0x5100) {
            ovlc_80122B40(&g, item, rect, 0xF072 + (s32)((mem_u16(item + IT_PARAM2) >> 12) & 3), 0);
        } else {
            const s32 label = mem_u16(T_FIELD_TEX_TEXT + 2 + t * 2);
            if (label != 0)
                ovlc_80122B40(&g, item, rect, label, 0);
        }
        const u32 at = g;
        g += 8;
        ovlc_8011BD60(at, 0, mem_u8(item + IT_ALPHA));
    }

    // 0x8012828C
    s32 width = r16(rect, 44);  // s3
    if (n20 < 20)
        width = (width * n20) / 20;
    if (open != 0) {
        menu_field_list_draw(&g, item, open, mode, x_right, width);
    } else if (str != 0) {
        const u32 res = res_acquire((s32)str, tflags);
        if (res != 0) {
            text_dl_tlut(&g);
            mem_w32(xs + 4, (u32)(mem_s32(xs + 4) - 4));
            mem_w32(xs, (u32)r16(rect, 32));
            ovlc_8011CE80(&g, res, xs, ys, 0, width);
        }
    }
    *dl = g;
}

// N64 0x80128384: item kind 0x88, one Pay Per View card header row (kinds 0x8800-0x8803; from the texts
// ovlc_80127120 gives and nm_ovlc_17's header: 0x8800 the row-0 text 0x80158170, 0x8802 the row-1 text 0x80158186,
// 0x8801 extra name [0x8015819C], 0x8803 ovlc_80127108's text when 0x8015819D != 0). In order:
//  1. a black rectangle (120, -3)-(270, 0) at alpha +86 / 3 (ovlc_8011CB64, flat); prim (0, 0, 0, alpha);
//  2. two strips of image 18502 (s 0..128, t 0..16): for row 3 rect {0,2}-{16,18} and {32,34}-{40,42}, for the
//     others {0,2}-{8,10} and {24,26}-{40,42} (pairs of the rect's s16 {x, y});
//  3. when the grey level +87 is 0, the pulsing marker (ovlc_80122FBC) in rect *0x8014BE90 for row 3, else
//     *0x8014BE94; prim (0, 0, 0, alpha);
//  4. the row's label image (T_PPV_ROW_TEX: 0x4849 / 0x484A / 0x484B / 0x484C): row 3 at {48,50}-{64,66}
//     (s 0..128), the others {48,50}-{56,58} (s 0..64), t 0..16;
//  5. G_RDPPIPESYNC, then the row's text (res_acquire flags 48) in prim colour (0x00, 0x6F, 0xFF, alpha), centred in
//     {72,74}-{80,82} at most 40 wide for row 3, else {88,90}-{96,98} at most 230.
void ppv_header_row_draw(u32 *dl, u32 item) {
    u32 g = *dl;  // sp+56
    ovlc_8011CB64(&g, 120, -3, 270, 0, 0, 0, 0, (s32)((mem_u8(item + IT_ALPHA) / 3u) & 0xFF), 0);
    put(&g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA));
    const u32 xs = A_STK_PPV_XS, ys = A_STK_PPV_YS;  // sp+40 / sp+48
    const s32 row = mem_u16(item + IT_KIND) & 0xF;  // s4
    const u32 rect = item_rect(item);  // s0
    for (s32 i = 0; i < 2; i++) {
        if (row == 3) {
            if (i == 0) {
                pair(xs, r16(rect, 0), r16(rect, 16));
                pair(ys, r16(rect, 2), r16(rect, 18));
            } else {
                pair(xs, r16(rect, 32), r16(rect, 40));
                pair(ys, r16(rect, 34), r16(rect, 42));
            }
        } else {
            if (i == 0) {
                pair(xs, r16(rect, 0), r16(rect, 8));
                pair(ys, r16(rect, 2), r16(rect, 10));
            } else {
                pair(xs, r16(rect, 24), r16(rect, 40));
                pair(ys, r16(rect, 26), r16(rect, 42));
            }
        }
        if (dl_load_tex_id(&g, 18502) != 0)
            ovlc_8011CA60(&g, xs, ys, 0, 0, 128, 16);
    }
    const s32 tex = mem_u16(T_PPV_ROW_TEX + (u32)row * 2);  // s4 from here
    if (mem_u8(item + IT_GREY) == 0)
        ovlc_80122FBC(&g, item, tex == 18508 ? mem_u32(T_PPV_MARK_RECT_3) : mem_u32(T_PPV_MARK_RECT));
    put(&g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA));
    if (tex == 18508) {
        pair(xs, r16(rect, 48), r16(rect, 64));
        pair(ys, r16(rect, 50), r16(rect, 66));
        if (dl_load_tex_id(&g, 18508) != 0)
            ovlc_8011CA60(&g, xs, ys, 0, 0, 128, 16);
    } else {
        pair(xs, r16(rect, 48), r16(rect, 56));
        pair(ys, r16(rect, 50), r16(rect, 58));
        if (dl_load_tex_id(&g, tex) != 0)
            ovlc_8011CA60(&g, xs, ys, 0, 0, 64, 16);
    }
    put(&g, G_RDPPIPESYNC, 0);
    const u32 key = ovlc_80127120(mem_u16(item + IT_KIND));
    if (key != 0) {
        const u32 res = res_acquire((s32)key, 48);
        if (res != 0) {
            put(&g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA) | 0x006FFF00u);
            text_dl_tlut(&g);
            s32 lim = 230;
            if (tex == 18508) {
                pair(xs, r16(rect, 72), r16(rect, 80));
                pair(ys, r16(rect, 74), r16(rect, 82));
                lim = 40;
            } else {
                pair(xs, r16(rect, 88), r16(rect, 96));
                pair(ys, r16(rect, 90), r16(rect, 98));
            }
            const s32 w = ovlc_8011CD58(res, xs, lim);
            ovlc_8011CE80(&g, res, xs, ys, 0, w);
        }
    }
    *dl = g;
}

// N64 0x8012872C: an option row's value as a letter-number text (ovlc_80112FF4 of the entry's u16 +2;
// res_acquire flags 48), centred in x rect +40..rect +32 (that order) at most 32 wide, rows rect +2 + dy ..
// rect +10 + dy. Nothing when the text is not ready.
void option_letter_value_draw(u32 *dl, u32 item, u32 entry, s32 dy) {
    const u32 xs = A_STK_LETTER_XS, ys = A_STK_LETTER_YS;  // sp+24 / sp+32
    pair(ys, r16(item_rect(item), 2) + dy, r16(item_rect(item), 10) + dy);
    u32 g = *dl;  // sp+40
    const u32 res = res_acquire((s32)ovlc_80112FF4(mem_u16(entry + 2)), 48);
    if (res != 0) {
        pair(xs, r16(item_rect(item), 40), r16(item_rect(item), 32));
        const s32 w = ovlc_8011CD58(res, xs, 32);
        ovlc_8011CE80(&g, res, xs, ys, 0, w);
    }
    *dl = g;
}

// N64 0x80128800: an option row's value as a number (res_acquire_number flags 48) in x rect +32..rect +24, rows
// rect +34 + dy .. rect +26 + dy, width 48 (not fitted). Nothing when the text is not ready.
void option_number_value_draw(u32 *dl, u32 item, s32 value, s32 dy) {
    const u32 xs = A_STK_NUM_XS, ys = A_STK_NUM_YS;  // sp+24 / sp+32
    pair(ys, r16(item_rect(item), 34) + dy, r16(item_rect(item), 26) + dy);
    u32 g = *dl;  // sp+40
    const u32 res = res_acquire_number(value, 48);
    if (res != 0) {
        pair(xs, r16(item_rect(item), 32), r16(item_rect(item), 24));
        ovlc_8011CE80(&g, res, xs, ys, 0, 48);
    }
    *dl = g;
}

// N64 0x801288B4: in a value record (u32 +0 a list of 6-byte entries whose u16 +0 is a key, u16 +6 the count),
// the entry whose key is `key`; the first entry when none matches (or the list is empty).
u32 option_entry_find(u32 list, u32 key) {
    const s32 n = mem_u16(list + 6);
    if (n > 0) {
        u32 e = mem_u32(list);
        for (s32 i = 0; i < n; i++, e += 6) {
            if (mem_u16(e) == key)
                return e;
        }
    }
    return mem_u32(list);
}

// N64 0x801288F8: the two end caps of image 83 around an option row (s 0..16 and 112..128 of the 128 x 16
// image): box x rect +16..+24, y rect +18..+26, wobbling with the menu frame counter 0x800A9580
// (tab16_offsets_apply); left cap x box left..rect +80, right cap x rect +88..box right. Nothing but *dl
// written back when the image is not ready.
void option_caps_draw(u32 *dl, u32 item) {
    u32 g = *dl;  // sp+56
    if (dl_load_tex_id(&g, 83) != 0) {
        const u32 xs = A_STK_CAPS_XS, ys = A_STK_CAPS_YS, xs2 = A_STK_CAPS_XS2;  // sp+32 / sp+40 / sp+48
        pair(xs, r16(item_rect(item), 16), r16(item_rect(item), 24));
        pair(ys, r16(item_rect(item), 18), r16(item_rect(item), 26));
        tab16_offsets_apply(mem_s16(A_FRAME_COUNT), xs, ys);
        pair(xs2, mem_s32(xs), r16(item_rect(item), 80));
        ovlc_8011CA60(&g, xs2, ys, 0, 0, 16, 16);
        pair(xs2, r16(item_rect(item), 88), mem_s32(xs + 4));
        ovlc_8011CA60(&g, xs2, ys, 112, 0, 128, 16);
    }
    *dl = g;
}

// N64 0x80128A3C: item kind 0x55, an option row; param (the kind's low byte) picks its definition d =
// T_OPTION_DEFS + 10 * param, and its value record v = T_OPTION_VALUES + 8 * (d +2 + item +120).
//  1. Combiner; prim grey +87 when non-zero; image 79 over rect {0,2}-{24,26}, wobbling with +84; prim grey 0.
//  2. When +98 bit 0x8000 is set, d +4 >= 2 choices and ovla_800E7180(param) >= 2: the end caps
//     (option_caps_draw). ovl_a's 0x800E7180 always returns 0, so this never happens with ovl_a loaded.
//  3. The label, text id d +0 (flags 0x8030), centred at most 80 wide in rect {0,2}-{8,10}.
//  4. The value: with +98 bit 0x8000, text id v +4 centred at most 144 wide in x rect +80..+88 (the rows left from
//     step 3, or from the wobble when the label was not ready); else, when v has entries, the letter-number of the
//     entry keyed +98 (option_letter_value_draw); else the number +98 (option_number_value_draw).
void menu_option_row_draw(u32 *dl, u32 item, s32 param) {
    const u32 def = T_OPTION_DEFS + (u32)param * 10;  // s4
    u32 g = *dl;  // sp+40
    const u32 vrec = T_OPTION_VALUES + ((u32)(mem_u16(def + 2) + mem_s16(item + IT_120)) << 3);  // s5
    const u32 g0 = g;
    mem_w32(g0, G_SETCOMBINE_HI);
    mem_w32(g0 + 4, G_SETCOMBINE_LO);
    g = g0 + 8;
    if (mem_u8(item + IT_GREY) != 0) {
        g = g0 + 16;
        ovlc_8011BD60(g0 + 8, mem_u8(item + IT_GREY), mem_u8(item + IT_ALPHA));
    }
    const u32 xs = A_STK_OPT_XS, ys = A_STK_OPT_YS;  // sp+24 / sp+32
    pair(xs, r16(item_rect(item), 0), r16(item_rect(item), 24));
    pair(ys, r16(item_rect(item), 2), r16(item_rect(item), 26));
    tab16_offsets_apply(mem_s16(item + IT_WOBBLE), xs, ys);
    ovlc_80122D88(&g, 79, xs, ys);
    if (mem_u8(item + IT_GREY) != 0) {
        const u32 at = g;
        g += 8;
        ovlc_8011BD60(at, 0, mem_u8(item + IT_ALPHA));
    }
    // The original passes param in a0; ovl_a's 0x800E7180 takes nothing and returns 0.
    if ((mem_u16(item + IT_PARAM2) & 0x8000) && mem_s8(def + 4) >= 2 && ovla_800E7180() >= 2)
        option_caps_draw(&g, item);
    text_dl_tlut(&g);
    u32 res = text_id_resource(mem_u16(def + 0), TEXT_FLAGS);
    if (res != 0) {
        pair(xs, r16(item_rect(item), 0), r16(item_rect(item), 8));
        pair(ys, r16(item_rect(item), 2), r16(item_rect(item), 10));
        const s32 w = ovlc_8011CD58(res, xs, 80);
        ovlc_8011CE80(&g, res, xs, ys, 0, w);
    }
    const u32 p = mem_u16(item + IT_PARAM2);  // a2
    if (p & 0x8000) {
        res = text_id_resource(mem_u16(vrec + 4), TEXT_FLAGS);
        if (res != 0) {
            pair(xs, r16(item_rect(item), 80), r16(item_rect(item), 88));
            const s32 w = ovlc_8011CD58(res, xs, 144);
            ovlc_8011CE80(&g, res, xs, ys, 0, w);
        }
    } else if (mem_u16(vrec + 6) != 0) {
        option_letter_value_draw(&g, item, option_entry_find(vrec, p), 0);
    } else {
        option_number_value_draw(&g, item, (s32)p, 0);
    }
    *dl = g;
}

}  // namespace nm
