// vp_main_text.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_text.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x80007660: draws the glyph of the char at str into a 4-bit bitmap (pitch pixels a row) with its left edge at
// x and top at y, in colour 0x8006FD01; returns its advance (4 when there is no glyph). Pixels are plotted where the
// glyph's bit is CLEAR, ORed into the nibble (high nibble for even x). Flag 2 steps x leftwards (mirrored).
// No Mercy: glyph_draw (0x80008AEC). The big set (0x8000) is used only while the big-font buffer 0x8003EFB8 is
// loaded (else the small path runs); big rows 1-21 (No Mercy 1-22); small rows 0-12 (No Mercy 0-13); no 0x4000
// advance override; fixed-width small columns 1..14 as No Mercy.
// - Big: columns left..right-1 from header bytes 0 / 1 (0..23 when fixed-width, flag 4; 6 returned when
//   right < left), 24-bit rows from header + 3.
// - Small: columns from header byte 1's nibbles (1..14 fixed-width; 4 returned when right < left), 16-bit rows
//   from header + 2.
s32 glyph_draw(u32 str, u32 bitmap, s32 x, s32 y, s32 pitch, u32 flags) {
    u32 g = glyph_get(str, flags);
    if (!g)
        return 4;
    u8 nib[2];  // sp+16
    u8 col = mem_u8(0x8006FD01);  // u8: the text draw colour (No Mercy A_COLOR_DRAW)
    nib[1] = col;              // odd x: low nibble
    nib[0] = (u8)(col << 4);   // even x: high nibble
    s32 step = (flags & 2) ? -1 : 1;
    s32 left, right;
    if ((flags & 0x8000) && mem_u32(0x8003EFB8) != 0) {  // u32: the big-font buffer (texts_init), 0 none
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

// N64 0x80007254: the glyph of the char at str. A byte whose high nibble is 0x80, 0x90, 0xE0 or 0xF0 starts a
// two-byte (Shift-JIS) char, looked up in the pair table 0x8006E300 (index = its byte offset there, -1 when
// missing); any other byte is looked up in the single-byte table 0x8003ED50 (index = 2 * its position, 0 when
// missing). Flag 0x8000 with the big font loaded (*0x8003EFB8 != 0): the big glyph, 33 bytes per index unit from
// that pointer (fallback 0x8003EEF8 for -1); otherwise the small glyph, 14 bytes per index unit from 0x80057E00
// (fallback 0x8003EEB8).
// No Mercy: glyph_get (0x800084E0). Different lookup: No Mercy indexes one char table (charset_index) and picks
// one of three fixed glyph sets by flags 0x8000 / 0x2000; this one has a two-byte pair table, no 0x2000 set, and
// a big set reached through a pointer (used only when it is non-zero).
u32 glyph_get(u32 str, u32 flags) {
    u32 lead = mem_u8(str) & 0xF0;
    s32 bytes;  // 2: a two-byte char
    if (lead == 0x90)
        bytes = 2;
    else if (lead < 0x91)
        bytes = lead == 0x80 ? 2 : 1;
    else if (lead == 0xE0 || lead == 0xF0)
        bytes = 2;
    else
        bytes = 1;

    s32 index;
    if (bytes == 1) {
        // single-byte char table (0x8003ED50, zero-terminated)
        u32 c = mem_u8(str);
        s32 i = 0;
        u8 t = mem_u8(0x8003ED50);
        index = 0;
        for (;;) {
            if (t == c) {
                index = i << 1;
                break;
            }
            t = mem_u8(0x8003ED50 + (u32)(i + 1));
            i++;
            if (t == 0)
                break;  // missing: index 0
        }
    } else {
        // two-byte char table (0x8006E300, pairs, ends at a zero first byte)
        u32 p = 0x8006E300;
        u32 second = mem_u8(str + 1);
        s32 off = 0;
        index = -1;
        for (;;) {
            if (second == mem_u8(p + 1) && mem_u8(str) == mem_u8(p)) {
                index = off;
                break;
            }
            p += 2;
            off += 2;
            if (mem_u8(p) == 0)
                break;
        }
    }

    if (flags & 0x8000) {
        u32 big = mem_u32(0x8003EFB8);  // the big font's glyphs (pointer; 0 when not loaded)
        if (big != 0) {
            if (index < 0)
                return 0x8003EEF8;  // missing big glyph
            return big + (u32)(index * 33);
        }
    }
    if (index < 0)
        return 0x8003EEB8;  // missing small glyph
    return (u32)(index * 14) + 0x80057E00;  // small glyphs (archive file 2)
}

// N64 0x80007390: the name id a three-char text code stands for. "pN" / "PN" (third char N): the roster name id of
// slot N - 1 (& 3), or of the slot in 0x8003EFB4 when N is '0' (A_SLOT_ROSTER_IN). Otherwise the three chars as
// base-36-style digits ('0'-'9' = 0-9, 'a'-'z' and 'A'-'Z' = 10-35, anything else 0): d0 * 256 + d1 * 16 + d2.
s32 text_token_name_id(u32 str) {
    u32 c0 = mem_u8(str);
    if (c0 == 0x70 || c0 == 0x50) {  // 'p' / 'P'
        u32 c2 = mem_u8(str + 2);
        u32 idx4;
        if (c2 == 48)  // '0': the slot in 0x8003EFB4
            idx4 = (u32)mem_s32(0x8003EFB4) << 2;  // s32: ? the text's current slot (not masked in the original)
        else
            idx4 = ((c2 - 49) & 3) << 2;
        return mem_s32(A_SLOT_ROSTER_IN + idx4);
    }
    s32 d0 = (s32)c0 - 48;
    if (!(c0 - 48 < 10)) {
        if (c0 - 97 < 26)
            d0 = (s32)c0 - 87;
        else if (c0 - 65 < 26)
            d0 = (s32)c0 - 55;
        else
            d0 = 0;
    }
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
    return (s32)(((u32)d0 << 8) + ((u32)d1 << 4) + (u32)d2);
}

// N64 0x800074B8: the pixel width of the name a text code (text_token_name_id) stands for, drawn with `flags`.
// - name id from the code; for a "pN" code the slot's name bank from 0x800A35B8 (same slot choice), else bank 0
// - the name string from string_get(id, bank); empty: 0
// - per char: big set (flags 0x8000 with the big font 0x8003EFB8 loaded): 24 when flags & 4 (fixed pitch), else
//   glyph bytes [0] / [1] as first / last column, width last - first + 1 (6 when none or last < first); small
//   set: 14 fixed, else glyph byte [1]'s nibbles (high first, low last), width last - first + 1 (4 when none or
//   last < first)
// - chars with high nibble 0x80 / 0x90 / 0xE0 / 0xF0 are two bytes, the rest one
s32 text_token_width(u32 str, u32 flags) {
    s32 id = text_token_name_id(str);
    u32 c0 = mem_u8(str);
    s32 total = 0;
    s32 bank;
    if (c0 == 0x70 || c0 == 0x50) {  // 'p' / 'P'
        u32 c2 = mem_u8(str + 2);
        u32 idx4;
        if (c2 == 48)
            idx4 = (u32)mem_s32(0x8003EFB4) << 2;  // s32: ? the text's current slot (not masked in the original)
        else
            idx4 = ((c2 - 49) & 3) << 2;
        bank = mem_s32(0x800A35B8 + idx4);  // s32[4]: each slot's name bank (attire)
    } else {
        bank = 0;
    }
    u32 s = string_get(id, bank);
    if (mem_u8(s) == 0)
        return total;
    u32 fixed = flags & 4;
    do {
        s32 w;
        if ((flags & 0x8000) && mem_u32(0x8003EFB8) != 0) {  // u32: the big-font buffer, 0 none
            if (fixed != 0) {
                w = 24;
            } else {
                u32 g = glyph_get(s, flags);
                if (g == 0) {
                    w = 6;
                } else {
                    s32 first = mem_u8(g);
                    s32 last = mem_u8(g + 1);
                    w = (last < first) ? 6 : last - first + 1;
                }
            }
        } else {
            if (fixed != 0) {
                w = 14;
            } else {
                u32 g = glyph_get(s, flags);
                if (g == 0) {
                    w = 4;
                } else {
                    u32 cols = mem_u8(g + 1);
                    s32 first = (s32)(cols >> 4);
                    s32 last = (s32)(cols & 0xF);
                    w = (last < first) ? 4 : last - first + 1;
                }
            }
        }
        u32 hi = mem_u8(s) & 0xF0;
        u32 len;
        if (hi == 144)
            len = 2;
        else if (hi < 145)
            len = (hi == 128) ? 2 : 1;
        else
            len = (hi == 224 || hi == 240) ? 2 : 1;
        s += len;
        total += w;
    } while (mem_u8(s) != 0);
    return total;
}

}  // namespace vpw2
