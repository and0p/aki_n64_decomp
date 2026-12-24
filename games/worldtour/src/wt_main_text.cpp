// wt_main_text.cpp: see README.md. Checked against the machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x800274D0: clears a string-pool buffer: its two key words (+128, +132) and its first byte.
void text_buf_free(u32 buf) {
    mem_w32(buf + 128, 0);
    mem_w32(buf + 132, 0);
    mem_w8(buf + 0, 0);
}

// N64 0x800274E8: the byte offset of the 2-byte char at ch in the 2-byte char table (0x80034A00 with kind 0x100,
// else 0x8003491C; pairs ended by a 0 first byte, the first entry compared even if it is the end), or -1.
s32 text_char_find(u32 ch, u32 kind) {
    u32 t = (kind & 0x100) ? 0x80034A00u : 0x8003491Cu;  // big / small 2-byte char tables
    s32 off = 0;
    u8 second = mem_u8(ch + 1);
    u8 next;
    do {
        if (second == mem_u8(t + 1) && mem_u8(ch + 0) == mem_u8(t + 0))
            return off;
        next = mem_u8(t + 2);
        off += 2;
        t += 2;
    } while (next != 0);
    return -1;
}

// N64 0x80027584: the glyph of the char at ch. A 1-byte char (bit 7 clear): charset_index's index x 2; a 2-byte
// char: text_char_find's byte offset. Big font (kind 0x100): *0x80062080 + n x 36 (72-byte glyphs), else
// *0x8006207C + n x 15 (30-byte glyphs). A negative n (2-byte char not found) gives the fallback glyph 0x80034B40
// (big) or 0x80034B20.
u32 glyph_get(u32 ch, u32 kind) {
    u8 c = mem_u8(ch);
    s32 n;
    if (!(c & 0x80))
        n = charset_index(c, kind) << 1;
    else
        n = text_char_find(ch, kind);
    if (n < 0)
        return (kind & 0x100) ? 0x80034B40u : 0x80034B20u;  // fallback glyphs
    if (kind & 0x100)
        return mem_u32(0x80062080) + (u32)(n * 36);  // u32: big font glyph base
    return mem_u32(0x8006207C) + (u32)(n * 15);  // u32: small font glyph base
}

// N64 0x80027630: the advance of the char at ch in pixels. Fixed width (kind 0x80): 24 big (0x100) / 14. Else 4 with
// no glyph; big: header bytes 1 - 0 + 1; small: header byte 1's nibbles (left high, right low), right - left + 1,
// 4 when right < left.
// Revenge: glyph_width (0x80028E28).
s32 glyph_width(u32 ch, u32 kind) {
    if (kind & 0x80) {
        if (kind & 0x100)
            return 24;
        return 14;
    }
    u32 g = glyph_get(ch, kind);
    if (g == 0)
        return 4;
    if (kind & 0x100) {
        s32 left = mem_u8(g + 0);
        s32 right = mem_u8(g + 1);
        return right - left + 1;
    }
    u8 b = mem_u8(g + 1);
    s32 left = (b & 0xF0) >> 4;
    s32 right = b & 0xF;
    if (right < left)
        return 4;
    return right - left + 1;
}

// N64 0x800276D4: a base-36 digit's value: '0'-'9' 0-9, 'a'-'z' and 'A'-'Z' 10-35, anything else 0.
s32 base36_digit(u8 c) {
    s32 v = c;
    if (v >= 48 && v < 58)
        return v - 48;
    if (v >= 97 && v < 123)
        return v - 87;
    if (v >= 65 && v < 91)
        return v - 55;
    return 0;
}

// N64 0x80027740: a text record's lookup key: zeroes the count (u16 +20) and the hash (u16 +22), then, unless the
// string word (+0) has bit 30 set (a number, not a pointer), adds each byte shifted left by (its index & 7) into the
// hash (16-bit), counting the bytes.
void text_key_hash(u32 text) {
    u32 s = mem_u32(text + 0);
    mem_w16(text + 20, 0);
    mem_w16(text + 22, 0);
    if (s & 0x40000000)
        return;
    u8 c = mem_u8(s);
    if (c == 0)
        return;
    do {
        u16 idx = mem_u16(text + 20);
        u16 sum = mem_u16(text + 22);
        s++;
        mem_w16(text + 22, (u16)(sum + ((u32)c << (idx & 7))));
        mem_w16(text + 20, (u16)(idx + 1));
        c = mem_u8(s);
    } while (c != 0);
}

// N64 0x8002779C: measures a text record's string (+0) for its bitmap: line height 24 (kind 0x100, big) or 14.
// Width counts only while "on" (on at the start; off at the start with kind 0x40).
// - '\n': when on, a new line (width 0, height + line height). '#d': when on, a gap of base-36 d pixels. '$x':
//   when on, 20. '@x': nothing (2 bytes). '<' / '>': on / off, only with kind 0x40. '{': on with kind 0x40, else
//   off. '}': off with kind 0x40, else on. Anything else: when on, glyph_width's advance; 2 bytes when bit 7 is
//   set, else 1.
// - +14 = height + 1, +16 = widest line + 1, +12 = widest + 2 (+16 big / +8 with kind 1); then +12 = (+12 + 16) &
//   0xFFF0 (the pitch) and +8 = pitch x height / 2 (the bitmap's bytes).
// Revenge: text_measure (0x80028F3C).
void text_measure(u32 text, u32 kind) {
    u32 s = mem_u32(text + 0);
    s32 line_w = 0;
    s32 max_w = 0;
    u32 big = kind & 0x100;
    s32 h = big ? 24 : 14;
    u32 toggles = kind & 0x40;
    s32 on = 1;
    if (toggles)
        on = 0;
    u8 c = mem_u8(s);
    while (c != 0) {
        u32 cur = c;
        bool other = false;
        if (c >= 124) {
            if (c == 125) {  // '}'
                on = toggles ? 0 : 1;
                s++;
            } else {
                other = true;
            }
        } else if (c >= 65) {
            if (c == 123) {  // '{'
                on = toggles ? 1 : 0;
                s++;
            } else {
                other = true;
            }
        } else {
            switch (c) {  // jump table 0x80035CC8 on c - 10
            case 10:  // '\n'
                if (on) {
                    line_w = 0;
                    if (big)
                        h += 24;
                    else
                        h += 14;
                }
                s++;
                break;
            case 35:  // '#': a gap of base-36 pixels
                if (on)
                    line_w += base36_digit(mem_u8(s + 1));
                s += 2;
                break;
            case 36:  // '$': 20 pixels
                if (on)
                    line_w += 20;
                s += 2;
                break;
            case 60:  // '<'
                if (toggles)
                    on = 1;
                s++;
                break;
            case 62:  // '>'
                if (toggles)
                    on = 0;
                s++;
                break;
            case 64:  // '@': a colour code, no width
                s += 2;
                break;
            default:
                other = true;
                break;
            }
        }
        if (other) {
            if (on) {
                line_w += glyph_width(s, kind);
                cur = mem_u8(s);
            }
            if (cur & 0x80)
                s += 2;
            else
                s += 1;
        }
        if (max_w < line_w)
            max_w = line_w;
        c = mem_u8(s);
    }
    mem_w16(text + 14, (u16)(h + 1));
    mem_w16(text + 16, (u16)(max_w + 1));
    mem_w16(text + 12, (u16)(max_w + 2));
    if (kind & 1) {
        s32 extra = big ? 16 : 8;
        mem_w16(text + 12, (u16)(mem_s16(text + 12) + extra));
    }
    s32 w = mem_s16(text + 12);
    s32 hh = mem_s16(text + 14);
    u32 padded = (u32)(w + 16);
    u32 pitch = padded & 0xFFF0;
    mem_w16(text + 12, (u16)padded);
    mem_w16(text + 12, (u16)pitch);
    s32 bytes = (s32)(pitch * (u32)hh);
    mem_w32(text + 8, (u32)(bytes / 2));  // the asm rounds toward zero (bgez / +1 / sra)
}

// N64 0x80027A28: the 4-bit colour nibble for a pixel at x, by the colour letter at 0x80062084: 'B' 14, 'G' 11,
// 'R' 7, 'Y' 8, else 15; in the low nibble for odd x, the high nibble (value << 4) for even x.
u8 text_color_nibble(s32 x) {
    u8 letter = mem_u8(0x80062084);  // u8: the current text colour letter
    u32 odd = x & 1;
    switch (letter) {
    case 66:  // 'B'
        return odd ? 14 : 224;
    case 71:  // 'G'
        return odd ? 11 : 176;
    case 82:  // 'R'
        return odd ? 7 : 112;
    case 89:  // 'Y'
        return odd ? 8 : 128;
    default:
        return odd ? 15 : 240;
    }
}

// N64 0x80027AF4: draws the glyph of the char at ch into a 4-bit bitmap (pitch pixels a row) with its left edge at
// x and top at y; returns its advance (4 with no glyph, or a small glyph with right < left). Pixels are plotted where
// the glyph's bit is CLEAR, ORed with text_color_nibble's nibble. Kind 0x10 steps x leftwards (mirrored).
// - Big (0x100): columns left..right-1 (header bytes 0 / 1; 0..23 fixed-width, 0x80) of rows 1-23, 24-bit rows from
//   glyph + 3.
// - Small: columns from header byte 1's nibbles (1..15 fixed-width) of rows 0-13, 16-bit rows from glyph + 2.
// - Returns right - left + 1.
// Revenge: glyph_draw (0x800291C0).
s32 glyph_draw(u32 ch, u32 bitmap, s32 x, s32 y, s32 pitch, u32 kind) {
    u32 g = glyph_get(ch, kind);
    if (g == 0)
        return 4;
    s32 left, right;
    if (kind & 0x100) {
        if (kind & 0x80) {
            left = 0;
            right = 23;
        } else {
            left = mem_u8(g + 0);
            right = mem_u8(g + 1);
        }
        u32 rowp = g + 3;
        for (s32 row = 1; row != 24; row++, rowp += 3) {
            s32 col = left;
            s32 dx = 0;
            u32 bits = (u32)mem_u8(rowp + 2) + ((u32)mem_u8(rowp + 0) << 16) + ((u32)mem_u8(rowp + 1) << 8);
            if (col < right) {
                u32 mirror = kind & 0x10;
                do {
                    if (((u32)(0x800000 >> (col & 31)) & bits) == 0) {
                        s32 off = (s32)((u32)(y + row) * (u32)pitch);
                        s32 px = x + dx;
                        u32 line = (u32)(off / 2) + bitmap;  // the asm rounds toward zero
                        u8 nib = text_color_nibble(px);
                        u32 a = (u32)(px >> 1) + line;
                        mem_w8(a, (u8)(mem_u8(a) | nib));
                    }
                    col++;
                    if (mirror)
                        dx--;
                    else
                        dx++;
                } while (col != right);
            }
        }
        return right - left + 1;
    }
    if (kind & 0x80) {
        left = 1;
        right = 15;
    } else {
        u8 b = mem_u8(g + 1);
        left = (b & 0xF0) >> 4;
        right = b & 0xF;
        if (right < left)
            return 4;
    }
    u32 rowp = g + 2;
    for (s32 row = 0; row != 14; row++, rowp += 2) {
        s32 col = left;
        s32 dx = 0;
        u32 bits = (u32)mem_u8(rowp + 1) + ((u32)mem_u8(rowp + 0) << 8);
        if (col < right) {
            u32 mirror = kind & 0x10;
            do {
                if (((u32)(0x8000 >> (col & 31)) & bits) == 0) {
                    s32 off = (s32)((u32)(y + row) * (u32)pitch);
                    s32 px = x + dx;
                    u32 line = (u32)(off / 2) + bitmap;  // the asm rounds toward zero
                    u8 nib = text_color_nibble(px);
                    u32 a = (u32)(px >> 1) + line;
                    mem_w8(a, (u8)(mem_u8(a) | nib));
                }
                col++;
                if (mirror)
                    dx--;
                else
                    dx++;
            } while (col != right);
        }
    }
    return right - left + 1;
}

// N64 0x80027D9C: the address of big-digit glyph n: 256 bytes each from 0x80034B9C (4 bits per pixel, 16 bytes a
// row, 14 rows used by big_digit_draw).
u32 big_digit_glyph(s32 n) {
    return ((u32)n << 8) + 0x80034B9Cu;  // the big-digit glyphs
}

// N64 0x80027DB0: draws big digit `c` (a base-36 character, base36_digit; glyph digit + 1) into a 4-bit text bitmap
// at pixel (x, y), `pitch` pixels a row: 14 rows of 20 pixels, each glyph nibble ORed into the bitmap nibble of the
// same parity. Flags & 0x10 draws right to left. Returns the advance, always 20.
// - ? right to left (flags & 0x10) steps the glyph column down from 0, so `col < 20` stays true until the counter
//   wraps past INT32_MIN: the original walks about 2^31 pixels down memory. Translated literally (wrapping
//   arithmetic); text_render's '$' code reaches it whenever the text was made with kind & 0x10.
s32 big_digit_draw(u32 c, u32 bitmap, s32 x, s32 y, s32 pitch, u32 flags) {
    s32 digit = base36_digit(c & 0xFF);
    u32 glyph = big_digit_glyph(digit + 1);
    u32 rtl = flags & 0x10;
    s32 row_off = (s32)((u32)y * (u32)pitch);  // multu: the low word
    for (s32 row = 0; row != 14; row++) {
        s32 col = 0;       // glyph pixel
        s32 px = x;        // bitmap pixel
        u32 line = bitmap + (u32)(row_off / 2);
        do {
            u8 ink;
            if (col & 1) {
                u8 b = mem_u8(glyph + (u32)(col / 2)) & 0xF;  // the right pixel of the glyph byte
                ink = (px & 1) ? b : (u8)(b << 4);
            } else {
                u8 b = mem_u8(glyph + (u32)(col / 2)) & 0xF0;  // the left pixel
                ink = (px & 1) ? (u8)(b >> 4) : b;
            }
            u32 dst = line + (u32)(px >> 1);  // sra: rounds down
            mem_w8(dst, (u8)(mem_u8(dst) | ink));
            if (rtl != 0) {
                col = (s32)((u32)col - 1);
                px = (s32)((u32)px - 1);
            } else {
                col = (s32)((u32)col + 1);
                px = (s32)((u32)px + 1);
            }
        } while (col < 20);
        row_off = (s32)((u32)row_off + (u32)pitch);
        glyph += 16;
    }
    return 20;
}

// N64 0x80027060: the index of 1-byte char c in the char table (0x800348B8 with kind 0x100, the big font; else
// 0x80034850), a 0-ended byte string; 0 when absent (the same as index 0). The first entry is compared before the
// end test.
s32 charset_index(u8 c, u32 kind) {
    u32 t = (kind & 0x100) ? 0x800348B8u : 0x80034850u;  // big / small font char tables
    s32 i = 0;
    u8 e = mem_u8(t);
    do {
        if (c == e)
            return i;
        e = mem_u8(t + 1);
        i++;
        t++;
    } while (e != 0);
    return 0;
}

}  // namespace wt
