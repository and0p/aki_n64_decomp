// wm_main_text.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_text.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x800075A4: draws the glyph of the char at str into a 4-bit bitmap (pitch pixels a row) with its left edge at
// x and top at y, in colour 0x8005A921; returns its advance (4 when there is no glyph). Pixels are plotted where
// the glyph's bit is CLEAR, ORed into the nibble (high nibble for even x). Flag 2 steps x leftwards. Big (0x8000):
// columns left..right-1 (header bytes 0 / 1; 0..22 with flag 4) of rows 1-21, 24-bit rows; returns 6 for a bad
// range. Small: columns from header byte 1's nibbles (1..13 with flag 4) of rows 0-12, 16-bit rows.
// No Mercy: glyph_draw (0x80008AEC). The big glyphs draw rows 1-21 (No Mercy 1-22) and the small ones rows 0-12
// (No Mercy 0-13); no flag 0x4000 case (No Mercy reports an advance of 8 there).
s32 glyph_draw(u32 str, u32 bitmap, s32 x, s32 y, s32 pitch, u32 flags) {
    u32 g = glyph_get(str, flags);
    if (!g)
        return 4;
    u8 nib[2];                    // sp+16
    u8 col = mem_u8(0x8005A921);  // u8: the colour glyph_draw plots with (No Mercy's A_COLOR_DRAW)
    nib[1] = col;                 // odd x: low nibble
    nib[0] = (u8)(col << 4);      // even x: high nibble
    s32 step = (flags & 2) ? -1 : 1;
    s32 left, right;
    if (flags & 0x8000) {
        if (flags & 4) {
            left = 0;
            right = 23;
        } else {
            left = mem_u8(g);
            right = mem_u8(g + 1);
            if (right < left)
                return 6;
        }
        u32 rowp = g + 3;
        for (s32 row = 1; row < 22; row++, rowp += 3) {
            s32 off = pitch * (y + row);
            u32 bits = ((u32)mem_u8(rowp) << 16) + ((u32)mem_u8(rowp + 1) << 8) + (u32)mem_u8(rowp + 2);
            bits <<= (left & 31);
            u32 line = bitmap + (u32)(off / 2);
            s32 dx = 0;
            for (s32 cx = left; cx < right; cx++, bits <<= 1) {
                if (!(bits & 0x800000)) {
                    s32 px = x + dx;
                    u32 a = line + (u32)(px >> 1);
                    mem_w8(a, (u8)(mem_u8(a) | nib[px & 1]));
                }
                dx += step;
            }
        }
        return right - left + 1;
    }
    if (flags & 4) {
        left = 1;
        right = 14;
    } else {
        u8 b = mem_u8(g + 1);
        left = b >> 4;
        right = b & 0xF;
        if (right < left)
            return 4;
    }
    u32 rowp = g + 2;
    for (s32 row = 0; row < 13; row++, rowp += 2) {
        s32 off = pitch * (y + row);
        u32 bits = ((u32)mem_u8(rowp) << 8) + (u32)mem_u8(rowp + 1);
        bits <<= (left & 31);
        u32 line = bitmap + (u32)(off / 2);
        s32 dx = 0;
        for (s32 cx = left; cx < right; cx++, bits <<= 1) {
            if (!(bits & 0x8000)) {
                s32 px = x + dx;
                u32 a = line + (u32)(px >> 1);
                mem_w8(a, (u8)(mem_u8(a) | nib[px & 1]));
            }
            dx += step;
        }
    }
    return right - left + 1;
}

// N64 0x800071B0: the glyph of the char at str. A lead byte with high nibble 0x80, 0x90, 0xE0 or 0xF0 (Shift-JIS)
// is a two-byte char, looked up in the pair table 0x8003DDA4 (index 2 per pair, -1 when absent; the 0 that ends the
// table is tested from the second pair on); any other byte is looked up in the one-byte table 0x8003DD30 (index 2 x
// its position, 0 when absent). Flag 0x8000: the big set, 33 bytes per index unit at 0x80058D20 (fallback 0x8003DF18
// for -1); else the small set, 14 bytes per index unit at 0x80058020 (fallback 0x8003DED8).
// No Mercy: glyph_get (0x800084E0). What differs:
// - The char classification and table searches are inline (No Mercy calls a lookup, func_80007E40 / charset_index)
//   and give a doubled index (a one-byte char 2 x its position, a pair 2 per pair), reaching -1 for an unknown pair.
// - No second small set (No Mercy's flag 0x2000 at 0x80065060); the strides 33 / 14 per index unit (No Mercy 69 / 30
//   per char).
u32 glyph_get(u32 str, u32 flags) {
    u32 lead = mem_u8(str) & 0xF0;
    s32 width;
    if (lead == 0x90)
        width = 2;
    else if (lead < 0x91)
        width = lead == 0x80 ? 2 : 1;
    else if (lead == 0xE0 || lead == 0xF0)
        width = 2;
    else
        width = 1;
    s32 idx;
    if (width == 1) {
        u32 p = 0x8003DD30;  // the one-byte char table (0-terminated)
        s32 i = 0;
        u8 c = mem_u8(str);
        u8 v = mem_u8(p);
        for (;;) {
            if (v == c) {
                idx = i << 1;
                break;
            }
            p++;
            v = mem_u8(p);
            i++;
            if (v == 0) {
                idx = 0;
                break;
            }
        }
    } else {
        u32 p = 0x8003DDA4;  // the two-byte char table: (lead, trail) pairs, ended by a 0 lead
        s32 k = 0;
        u8 trail = mem_u8(str + 1);
        for (;;) {
            if (trail == mem_u8(p + 1) && mem_u8(str) == mem_u8(p)) {
                idx = k;
                break;
            }
            p += 2;
            if (mem_u8(p) == 0) {
                idx = -1;
                break;
            }
            k += 2;
        }
    }
    if (flags & 0x8000) {
        if (idx < 0)
            return 0x8003DF18;  // big fallback glyph
        return (u32)(idx * 33) + 0x80058D20;  // the big glyphs
    }
    if (idx < 0)
        return 0x8003DED8;  // small fallback glyph
    return (u32)(idx * 14) + 0x80058020;  // the small glyphs
}

// N64 0x800072E4: reads a 3-character id at `str`. "pN" / "PN" (any second character): the pre-match roster id of
// slot N - 1 (N & 3 after the subtraction; N == '0' uses the slot in the word at 0x8003DFD4) from
// A_SLOT_ROSTER_IN. Otherwise three hex digits (0-9, a-z, A-Z valued as base 36; anything else 0), returned as
// d0 * 256 + d1 * 16 + d2.
// No Mercy: text_token_name_id (0x80008720).
s32 text_token_name_id(u32 str) {
    u32 c0 = mem_u8(str);
    if (c0 == 0x70 || c0 == 0x50) {  // 'p' / 'P'
        u32 c2 = mem_u8(str + 2);
        u32 slot;
        if (c2 == 48)  // '0'
            slot = mem_u32(0x8003DFD4);  // ? a current slot index (not range checked, as in the original)
        else
            slot = (c2 - 49) & 3;
        return mem_s32(A_SLOT_ROSTER_IN + (slot << 2));
    }
    s32 d0;
    if (c0 - 48 < 10)
        d0 = (s32)c0 - 48;
    else if (c0 - 97 < 26)
        d0 = (s32)c0 - 87;
    else if (c0 - 65 < 26)
        d0 = (s32)c0 - 55;
    else
        d0 = 0;
    u32 c1 = mem_u8(str + 1);
    s32 d1;
    if (c1 - 48 < 10)
        d1 = (s32)c1 - 48;
    else if (c1 - 97 < 26)
        d1 = (s32)c1 - 87;
    else if (c1 - 65 < 26)
        d1 = (s32)c1 - 55;
    else
        d1 = 0;
    u32 c2 = mem_u8(str + 2);
    s32 d2;
    if (c2 - 48 < 10)
        d2 = (s32)c2 - 48;
    else if (c2 - 97 < 26)
        d2 = (s32)c2 - 87;
    else if (c2 - 65 < 26)
        d2 = (s32)c2 - 55;
    else
        d2 = 0;
    return (d0 << 8) + (d1 << 4) + d2;
}

// Shared helper (no N64 address of its own; kept in wm_main_text.cpp, used by wm_main_text_objects.cpp too): the byte
// length of the char at str, as the original computes it inline at every use: a lead byte with high nibble 0x80,
// 0x90, 0xE0 or 0xF0 (Shift-JIS) is a two-byte char, anything else one byte.
s32 text_char_len(u32 str) {
    u32 lead = mem_u8(str) & 0xF0;
    if (lead == 0x90)
        return 2;
    if (lead < 0x91)
        return lead == 0x80 ? 2 : 1;
    if (lead == 0xE0 || lead == 0xF0)
        return 2;
    return 1;
}

// Shared helper (no N64 address of its own; kept in wm_main_text.cpp): the advance
// of the glyph of the char at str, as the original computes it inline at every use (the same rule glyph_draw
// returns). Big (flags 0x8000): 24 with flag 4; else 6 without a glyph or when header byte 1 < byte 0, else byte 1 -
// byte 0 + 1. Small: 14 with flag 4; else 4 without a glyph or when header byte 1's low nibble < its high nibble,
// else low - high + 1.
s32 text_glyph_width(u32 str, u32 flags) {
    if (flags & 0x8000) {
        if (flags & 4)
            return 24;
        u32 g = glyph_get(str, flags);
        if (g == 0)
            return 6;
        s32 left = mem_u8(g + 0);
        s32 right = mem_u8(g + 1);
        if (right < left)
            return 6;
        return right - left + 1;
    }
    if (flags & 4)
        return 14;
    u32 g = glyph_get(str, flags);
    if (g == 0)
        return 4;
    u8 b = mem_u8(g + 1);
    s32 left = b >> 4;
    s32 right = b & 0xF;
    if (right < left)
        return 4;
    return right - left + 1;
}

// N64 0x8000740C: the width in pixels of a "%abc" name token (str points at "abc"): the 3-character id
// (text_token_name_id; "pN" a slot's roster id) is looked up as a name (string_get) with, for a "pN" / "PN" id, slot
// N - 1's bank word from A_SLOT_BANK_IN (N == '0': the slot in the word 0x8003DFD4), else bank 0; returns the sum of
// the name's glyph advances (0 for an empty name).
// No Mercy: text_token_width (0x800088D4).
s32 text_token_width(u32 str, u32 flags) {
    s32 id = text_token_name_id(str);
    u32 c0 = mem_u8(str);
    u32 bank = 0;
    if (c0 == 0x70 || c0 == 0x50) {  // 'p' / 'P'
        u32 c2 = mem_u8(str + 2);
        u32 off;
        if (c2 == 48)  // '0'
            off = mem_u32(0x8003DFD4) << 2;  // ? a current slot index (not range checked, as in the original)
        else
            off = ((c2 - 49) & 3) << 2;
        bank = mem_u32(A_SLOT_BANK_IN + off);
    }
    u32 p = string_get(id, bank);  // the name string
    s32 total = 0;
    if (mem_u8(p) == 0)
        return total;
    do {
        s32 w = text_glyph_width(p, flags);
        p += (u32)text_char_len(p);
        total += w;
    } while (mem_u8(p) != 0);
    return total;
}

// N64 0x80007810: measures a text's string (+0) for its bitmap: the widest line and the line count, then the text
// record's +16 (s16 ink width), +14 (s16 rows), +12 (s16 pitch in pixels) and +8 (bitmap bytes). Line height 24 with
// flags 0x8000, else 14. Codes: '{' stops measuring and '}' resumes it (the pointer still advances), '<' and '>'
// are skipped, '\n' a new line, "#c" moves the pen by base-36 digit c, "%abc" a name token (text_token_width), "$c" a
// 20-pixel big digit, "@c" a colour code (no width); a doubled code measures the character itself.
// - the scan: the pen x per line, the widest x kept after every step
// - ink width = widest + 1 + 2 x margin (0x8005A924), rows = lines x line height + 1 + 2 x margin; italics (flags
//   8) widen by 16 (big) or 8
// - pitch = (ink width + 17) & ~15, bytes = pitch x rows / 2
// No Mercy: text_measure (0x80008E9C).
void text_measure(u32 text, u32 flags) {
    u32 p = mem_u32(text + 0);
    s32 widest = 0;
    s32 x = 0;
    s32 line_h = (flags & 0x8000) ? 24 : 14;  // sp+20
    s32 height = line_h;
    if (mem_u8(p) != 0) {
        s32 on = 1;  // measuring (cleared by '{', set by '}')
        u32 c = mem_u8(p);
        do {
            switch (c) {
            case '\n':
                if (on) {
                    x = 0;
                    height += line_h;
                }
                p += 1;
                break;
            case '{':
                on = 0;
                p += 1;
                break;
            case '}':
                on = 1;
                p += 1;
                break;
            case '<':
            case '>':
                p += 1;
                break;
            case '#': {
                if (!on) {
                    p += 2;
                    break;
                }
                u32 c1 = mem_u8(p + 1);
                if (c1 == c) {
                    x += text_glyph_width(p, flags);
                } else {
                    s32 d;  // base-36 digit
                    if (c1 - 48 < 10)
                        d = (s32)c1 - 48;
                    else if (c1 - 97 < 26)
                        d = (s32)c1 - 87;
                    else if (c1 - 65 < 26)
                        d = (s32)c1 - 55;
                    else
                        d = 0;
                    x += d;
                }
                p += 2;
                break;
            }
            case '%':
                if (mem_u8(p + 1) == c) {
                    if (on)
                        x += text_glyph_width(p, flags);
                    p += 2;
                } else {
                    if (on)
                        x += text_token_width(p + 1, flags);
                    p += 4;
                }
                break;
            case '$':
                if (!on) {
                    p += 2;
                    break;
                }
                if (mem_u8(p + 1) == c)
                    x += text_glyph_width(p, flags);
                else
                    x += 20;  // a big digit
                p += 2;
                break;
            case '@':
                if (on && mem_u8(p + 1) == c)
                    x += text_glyph_width(p, flags);
                p += 2;
                break;
            default:
                if (on)
                    x += text_glyph_width(p, flags);
                p += (u32)text_char_len(p);
                break;
            }
            if (widest < x)
                widest = x;
            c = mem_u8(p);
        } while (c != 0);
    }
    s32 margin = mem_s32(0x8005A924);  // s32: the border in pixels around the ink (No Mercy's A_MARGIN)
    mem_w16(text + 14, (u16)(height + 1));
    u32 rows = mem_u16(text + 14);
    u32 ink = (u32)(widest + 1);
    mem_w16(text + 16, (u16)ink);
    ink += (u32)margin << 1;
    rows += (u32)margin << 1;
    mem_w16(text + 16, (u16)ink);
    mem_w16(text + 14, (u16)rows);
    if (flags & 8) {  // italics: room for the lean
        s32 w = mem_s16(text + 16);
        mem_w16(text + 16, (u16)(w + ((flags & 0x8000) ? 16 : 8)));
    }
    u32 pitch = ((u32)mem_u16(text + 16) + 17) & 0xFFFFFFF0u;
    s32 rows16 = mem_s16(text + 14);
    mem_w16(text + 12, (u16)pitch);
    s32 bytes = (s32)((u32)(s32)(s16)pitch * (u32)rows16);
    mem_w32(text + 8, (u32)(bytes >> 1));
}
}  // namespace wm2000
