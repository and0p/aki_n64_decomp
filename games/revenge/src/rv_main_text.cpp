// rv_main_text.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_text.cpp; checked against the
// machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x80028F3C: measures a text record's string (+0): line height 24 (flags 0x8000) or 14; walks the chars:
// '\n' a new line, '#d' a gap of base-36 d pixels, '@X' a colour code (no width), others the glyph width
// (glyph_width). With flags 0x40, only text between '{' and '}' (or after '<') counts; '>' stops counting.
// Then height +14 = lines * line height + 1 and width +16 = widest line + 1 (+2 with flags 4), +1 with flags 8,
// +16 / +8 (big / small) with flags 1, both +16 with flags 2; pitch +12 = (width + 17) & ~15 and the bitmap
// bytes +8 = pitch * height / 2.
// No Mercy: text_measure (0x80008E9C). Different code: no '$' big digits, '%' name tokens or "##"-style literals,
// no margin 0x80069664, no stop at '\n' for flags 1; '{' '}' '<' '>' counting switches (flags 0x40) are new; a
// '#' or glyph is only measured while counting; one byte per glyph (no SJIS length); the width flags are 4, 8, 1
// and 2 as above.
void text_measure(u32 rec, u32 flags) {
    u32 s = mem_u32(rec + 0);  // the string
    s32 max_w = 0;
    s32 line_w = 0;
    s32 h = (flags & 0x8000) ? 24 : 14;
    u8 c = mem_u8(s);
    s32 counting = (flags & 0x40) == 0;  // s1
    if (c != 0) {
        u32 braces = flags & 0x40;          // s6
        s32 close_mask = -counting;         // fp: '>' clears counting only with flags 0x40
        do {
            switch (c) {
            case 62:  // '>'
                counting &= close_mask;
                s++;
                break;
            case 123:  // '{'
                counting = braces != 0;
                s++;
                break;
            case 125:  // '}'
                counting = braces == 0;
                s++;
                break;
            case 64:  // '@': a colour code, no width
                s += 2;
                break;
            case 10:  // '\n'
                if (counting) {
                    line_w = 0;
                    if (flags & 0x8000)
                        h += 24;
                    else
                        h += 14;
                }
                s++;
                break;
            case 60:  // '<'
                if (braces)
                    counting = 1;
                s++;
                break;
            case 35:  // '#': a gap of base-36 pixels
                if (counting) {
                    u8 d = mem_u8(s + 1);
                    s32 gap;
                    if ((u32)(d - 48) < 10)
                        gap = d - 48;
                    else if ((u32)(d - 97) < 26)
                        gap = d - 87;
                    else if ((u32)(d - 65) < 26)
                        gap = d - 55;
                    else
                        gap = 0;
                    line_w += gap;
                }
                s += 2;
                break;
            default:
                if (counting)
                    line_w += glyph_width(s, flags);  // the glyph's width
                s++;
                break;
            }
            if (max_w < line_w)
                max_w = line_w;
            c = mem_u8(s);
        } while (c != 0);
    }
    mem_w16(rec + 14, (u16)(h + 1));      // height
    mem_w16(rec + 16, (u16)(max_w + 1));  // width
    if (flags & 4)
        mem_w16(rec + 16, (u16)(max_w + 2));
    if (flags & 8)
        mem_w16(rec + 16, (u16)(mem_u16(rec + 16) + 1));
    if (flags & 1) {
        s32 w = mem_s16(rec + 16);
        mem_w16(rec + 16, (u16)((flags & 0x8000) ? w + 16 : w + 8));
    }
    if (flags & 2) {
        u16 w = (u16)(mem_u16(rec + 16) + 16);
        u16 hh = (u16)(mem_u16(rec + 14) + 16);
        mem_w16(rec + 16, w);
        mem_w16(rec + 14, hh);
    }
    u32 pitch = ((u32)mem_u16(rec + 16) + 17) & 0xFFFFFFF0u;
    s32 bytes = (s32)(s16)pitch * (s32)mem_s16(rec + 14);
    mem_w16(rec + 12, (u16)pitch);         // pitch (pixels)
    mem_w32(rec + 8, (u32)(bytes >> 1));   // bitmap bytes (4 bits a pixel)
}

// N64 0x80028E28: returns the pixel width of the character at `str` (RDRAM). Flag 0x80: a fixed width, 24 for
// the large font (flag 0x8000), else 14. Otherwise the character is looked up in the font's character list
// (0x80038B40 large, 0x80038AC0 small; not found counts as index 0) and its glyph record taken (large: 72 bytes
// each from the pointer 0x80064AD4; small: 30 bytes each from 0x80064AD0). Large: last column - first column + 1
// (bytes 1 and 0); small: byte 1 holds first (high nibble) and last (low nibble) column, 4 when last < first.
// A null glyph pointer gives 4.
s32 glyph_width(u32 str, u32 flags) {
    if ((flags & 0x80) != 0)
        return (flags & 0x8000) != 0 ? 24 : 14;
    u32 list = 0x80038AC0u;  // u8[]: the small font's characters, 0-terminated
    u8 c = mem_u8(str);
    if ((flags & 0x8000) != 0) list = 0x80038B40u;  // u8[]: the large font's characters
    s32 i = 0;
    u8 ch = mem_u8(list);
    for (;;) {
        if (ch == c) break;
        list++;
        ch = mem_u8(list);
        i++;
        if (ch == 0) { i = 0; break; }
    }
    s32 i2 = i * 2;
    u32 glyph;
    if (i2 < 0) {  // ? never true for an index found by the scan; kept as the asm has it
        glyph = (flags & 0x8000) != 0 ? 0x80038DF0u : 0x80038DD0u;
    } else if ((flags & 0x8000) != 0) {
        glyph = mem_u32(0x80064AD4) + (u32)(((i << 4) + i2) << 2);  // large glyphs, 72 bytes each
    } else {
        glyph = mem_u32(0x80064AD0) + (u32)((i << 5) - i2);  // small glyphs, 30 bytes each
    }
    if (glyph == 0) return 4;
    if ((flags & 0x8000) != 0)
        return (s32)mem_u8(glyph + 1) - (s32)mem_u8(glyph) + 1;
    u32 b = mem_u8(glyph + 1);
    s32 first = (s32)(b >> 4);
    s32 last = (s32)(b & 0xF);
    if (last < first) return 4;
    return last - first + 1;
}

}  // namespace revenge
