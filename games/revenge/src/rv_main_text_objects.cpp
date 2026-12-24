// rv_main_text_objects.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_text_objects.cpp;
// checked against the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x80029FFC: italics (text_create, flags & 1): shifts each bitmap row (4 bits a pixel) right in place by
// (line height - 1 - row in line) / 4 pixels, so the top of each line leans right; the bytes uncovered on the
// left are cleared. Every row 0..height-1; line height 24 with flags & 0x8000, else 14.
// No Mercy: text_italic (0x80009B30). No margin: rows run from 0 to the height (+14), not margin..rows-margin.
void text_italic(u32 rec, u32 flags) {
    for (s32 row = 0; row < mem_s16(rec + 14); row++) {
        s32 lean;
        if (flags & 0x8000)
            lean = 23 - row % 24;
        else
            lean = 13 - row % 14;
        s32 shift = lean / 4;  // pixels
        s32 pitch = mem_s16(rec + 12);
        s32 half = pitch / 2;  // bytes a row
        s32 d = half - 1;
        s32 shift_bytes = shift / 2;
        u32 src = mem_u32(rec + 4) + (u32)(half - (shift_bytes + 1) + row * pitch / 2);
        if (shift_bytes < d) {
            u32 odd = (u32)shift & 1;
            do {
                u32 b;
                if (src == 0)  // the original tests the address against 0 (never true in practice)
                    b = mem_u8(src);
                else
                    b = mem_u8(src) | (u32)mem_u8(src - 1) << 8;
                if (odd)
                    b >>= 4;
                mem_w8(mem_u32(rec + 4) + (u32)(d + row * mem_s16(rec + 12) / 2), (u8)b);
                d--;
                src--;
            } while (shift_bytes < d);
        }
        while (d >= 0) {
            mem_w8(mem_u32(rec + 4) + (u32)(d + row * mem_s16(rec + 12) / 2), 0);
            d--;
        }
    }
}

// N64 0x8002A2FC: makes (or finds) the text object for a string and flags; returns its 24-byte record in the
// 128-record table at *0x8007FC34, or 0 (no free record, or no memory).
// No Mercy: text_create (0x80009F6C). Different code: records are keyed by (string, flags, length << 16 | hash)
// and found or taken here (no text_slot_find); no margin modes (flags 0x30), no scratch copy or shading, no
// 32 KB byte budget and no "bitmap already set" check; flags 1 italics, 4 a fringe pass, 2 / 8 two post passes.
// - The key: for a string (not str & 0x40000000), its length and hash = sum of byte << (index & 7), both u16.
// - A record with the same string, flags (+18) and key (+20) is returned; else the first free one (+0 == 0)
//   takes the key; none: 0. A record already made (+0 set) is returned as is.
// - str & 0x40000000: a number (low 22 bits) formatted (number_format) into a stack buffer while rendering.
// - Flags to +18, text_measure, the bitmap (+4) from heap_alloc(+8) (none: the record is freed, 0), cleared,
//   rendered (text_render); then italics (flags 1), the fringe pass (flags 4), text_glow (flags 2) and
//   text_outline_in_place (flags 8).
u32 text_create(u32 str, u32 flags) {
    u32 flags16 = flags & 0xFFFF;
    // the key (sp+48 .. sp+71): +20 u16 length, +22 u16 hash
    u16 key_len = 0;
    u16 key_hash = 0;
    if (!(str & 0x40000000) && mem_u8(str) != 0) {
        u32 p = str;
        do {
            u32 ch = mem_u8(p);
            p++;
            key_hash = (u16)(key_hash + (ch << (key_len & 7)));
            key_len = (u16)(key_len + 1);
        } while (mem_u8(p) != 0);
    }
    u32 key = (u32)key_len << 16 | key_hash;  // lw sp+68

    u32 t = 0;
    u32 table = mem_u32(0x8007FC34);  // the 128 text records, 24 bytes each
    bool found = false;
    for (s32 i = 0; i < 128; i++) {
        u32 rec = table + 24u * (u32)i;
        if (mem_u32(rec + 0) == str && mem_u16(rec + 18) == flags16 && mem_u32(rec + 20) == key) {
            t = rec;
            found = true;
            break;
        }
    }
    if (!found) {
        for (s32 i = 0; i < 128; i++) {
            u32 rec = table + 24u * (u32)i;
            if (mem_u32(rec + 0) == 0) {
                mem_w16(rec + 20, key_len);
                mem_w16(rec + 22, key_hash);
                t = rec;
                break;
            }
        }
    }
    if (t == 0)
        return 0;
    if (mem_u32(t + 0) != 0)
        return t;  // already made

    if (str & 0x40000000) {
        // ? The original points +0 at its own stack frame (sp+16, 32 bytes) while it measures and renders; the
        // decomp uses a host scratch address above the 4 MB the game uses.
        const u32 kNumberBuf = 0x807FFF00;
        mem_w32(t + 0, kNumberBuf);
        number_format(kNumberBuf, str & 0x3FFFFF, flags & 0xFFFF);  // the number's string
    } else {
        mem_w32(t + 0, str);
    }
    u32 mode = flags & 0xFFFF;
    mem_w16(t + 18, (u16)flags);
    text_measure(t, mode);
    u32 bitmap = heap_alloc(mem_u32(t + 8));
    mem_w32(t + 4, bitmap);
    if (bitmap == 0) {
        mem_w32(t + 0, 0);
        return 0;
    }
    mem_zero(bitmap, mem_u32(t + 8));
    text_render(t, mode);  // renders the string into the bitmap
    if (str & 0x40000000)
        mem_w32(t + 0, str);  // the number word again, not the dead stack buffer
    if (flags & 1)
        text_italic(t, mode);
    if (flags & 4) {
        // A fringe pass over every byte (two 4-bit pixels): a byte whose low pixel is 0 before a byte whose high
        // pixel is 0xF takes 0xF low (not the row's last byte); a byte of exactly 0x0F becomes 0xFF (not the first).
        u32 p = mem_u32(t + 4);
        for (s32 row = 0; row < mem_s16(t + 14); row++) {
            for (s32 i = 0; i < mem_s16(t + 12) / 2; i++) {
                if (i < mem_s16(t + 12) / 2 - 1) {
                    u8 b = mem_u8(p);
                    if ((b & 0xF) == 0 && (mem_u8(p + 1) & 0xF0) == 240)
                        mem_w8(p, (u8)(b | 0xF));
                }
                if (i != 0) {
                    u8 b = mem_u8(p);
                    if (b == 15)
                        mem_w8(p, (u8)(b | 0xF0));
                }
                p++;
            }
        }
    }
    if (flags & 2)
        text_glow(t);
    if (flags & 8)
        text_outline_in_place(t);
    return t;
}

// N64 0x8002A1C4: a one-pixel outline in colour 1 over a text bitmap, worked in place: each empty nibble whose
// neighbours text_outline_edge reports (threshold 2) is set to 1. Every byte is written back, changed or not.
// - No Mercy's text_outline_pass (0x80009C94) with colour 1 is the nearest relative; not paired by the group.
//   Different there: no scratch buffer (in place), fixed colour 1, the test is made for every byte (also full
//   ones), and the offset is col + row * width / 2.
// No Mercy: text_outline_pass (0x80009C94). Medium confidence.
void text_outline_in_place(u32 rec) {
    for (s32 row = 0; row < mem_s16(rec + 14); row++) {
        for (s32 col = 0; col < mem_s16(rec + 12) / 2; col++) {
            u8 b = mem_u8(mem_u32(rec + 4) + (u32)(col + row * mem_s16(rec + 12) / 2));
            u32 edge = text_outline_edge(rec, col, row, 2, b);
            if ((edge & 0xF0) && !(b & 0xF0))
                b |= 0x10;
            if ((edge & 0xF) && !(b & 0xF))
                b |= 0x1;
            mem_w8(mem_u32(rec + 4) + (u32)(col + row * mem_s16(rec + 12) / 2), b);
        }
    }
}

// N64 0x800295B4: draws the string of a text record `rec` (RDRAM: +0 string pointer, +4 4-bit image, +12 s16
// stride, +14 s16 height, +16 s16 width) with glyph_draw, handling control characters.
// - colour letter 0x80064AD8 from flags & 0x700: 0x100 'R', 0x200 'G', 0x300 'B', 0x400 'Y', 0x500 'D', else 'W'
// - drawing on unless flag 0x40; start x = (flags << 2) & 8 (or width - that with flag 0x10, right to left); start
//   y = the same value, or (height - (it + 1)) * stride with flag 0x20 (lines go up)
// - '\n': x back to 0 (or width), y += 14 (-= 14 with flag 0x20); '>': with flag 0x40 drawing off;
//   '<': with flag 0x40 drawing on; '{': drawing = flag 0x40; '}': drawing = !flag 0x40;
//   '@c': colour letter c; '#h': a gap of base-36 digit h pixels (0-9, a-z, A-Z); the escapes and '\n' do nothing
//   while drawing is off
// - other characters are drawn while drawing is on; x moves by the advance (0 when not drawn)
// No Mercy: text_render (0x800090CC).
void text_render(u32 rec, u32 flags) {
    u8 colour;
    s32 sel = flags & 0x700;
    if (sel == 768) colour = 66;        // 'B'
    else if (sel < 769) {
        if (sel == 256) colour = 82;    // 'R'
        else if (sel == 512) colour = 71;  // 'G'
        else colour = 87;               // 'W'
    } else {
        if (sel == 1024) colour = 89;   // 'Y'
        else if (sel == 1280) colour = 68;  // 'D'
        else colour = 87;               // 'W'
    }
    mem_w8(0x80064AD8, colour);  // u8: the current text colour letter
    s32 drawing = (flags & 0x40) == 0;
    u32 s = mem_u32(rec);
    s32 margin = (flags << 2) & 0x8;
    s32 x = margin;
    if ((flags & 0x10) != 0) x = (s32)mem_s16(rec + 16) - margin;
    s32 y;
    if ((flags & 0x20) != 0)
        y = (s32)((u32)((s32)mem_s16(rec + 14) - (margin + 1)) * (u32)(s32)mem_s16(rec + 12));
    else
        y = margin;
    u32 c = mem_u8(s);
    if (c == 0) return;
    s32 rtl = flags & 0x10;
    s32 hide_flag = flags & 0x40;
    s32 on_mask = -(s32)(hide_flag == 0);
    do {
        s32 adv = 0;
        switch (c) {
        case '>':
            drawing &= on_mask;
            s++;
            break;
        case '#':
            if (drawing == 0) { s += 2; break; }
            {
                u32 d = mem_u8(s + 1);
                if (d - 48 < 10) adv = (s32)d - 48;
                else if (d - 97 < 26) adv = (s32)d - 87;
                else if (d - 65 < 26) adv = (s32)d - 55;
            }
            s += 2;
            break;
        case '\n':
            if (drawing == 0) { s++; break; }
            x = 0;
            if (rtl != 0) x = mem_s16(rec + 16);
            if ((flags & 0x20) == 0) y += 14;
            else y -= 14;
            s++;
            break;
        case '<':
            if (hide_flag != 0) { drawing = 1; s++; break; }
            s++;
            break;
        case '{':
            drawing = hide_flag != 0;
            s++;
            break;
        case '}':
            drawing = hide_flag == 0;
            s++;
            break;
        case '@':
            if (drawing == 0) { s += 2; break; }
            mem_w8(0x80064AD8, mem_u8(s + 1));
            s += 2;
            break;
        default:
            if (drawing != 0)
                adv = glyph_draw(s, mem_u32(rec + 4), x, y, (s32)mem_s16(rec + 12), (s32)flags);
            s++;
            break;
        }
        if (rtl == 0) x += adv;
        else x -= adv;
        c = mem_u8(s);
    } while (c != 0);
}

// N64 0x80029868: counts the edges of the 4-bit pixel pair `pixel` at byte column `col`, row `row` of a text
// record's image (`rec` as in 0x800295B4: +4 image, +12 s16 stride, +14 s16 height), against the level `level`:
// reads the bytes above, below, left and right (0 off the image). When the pixel byte's high nibble is 0, adds 16
// for each of: above's high nibble, below's high nibble, left's low nibble, the byte's own low nibble that is
// >= the level. When its low nibble is 0, adds 1 for each of: above's low nibble, below's low nibble, the byte's
// own high nibble, right's high nibble that is >= the level. Returns the sum as a byte.
// No Mercy: text_outline_edge (0x80009444).
u8 text_outline_edge(u32 rec, s32 col, s32 row, s32 level, u8 pixel) {
    u32 above;
    if (row != 0) {
        s32 off = (s32)((u32)(row - 1) * (u32)(s32)mem_s16(rec + 12));
        above = mem_u8(mem_u32(rec + 4) + (u32)(col + off / 2));
    } else {
        above = 0;
    }
    u32 below;
    if (row < (s32)mem_s16(rec + 14) - 1) {
        s32 off = (s32)((u32)(row + 1) * (u32)(s32)mem_s16(rec + 12));
        below = mem_u8(mem_u32(rec + 4) + (u32)(col + off / 2));
    } else {
        below = 0;
    }
    u32 left = 0;
    if (col != 0) {
        s32 off = (s32)((u32)row * (u32)(s32)mem_s16(rec + 12));
        left = mem_u8((u32)(off / 2 + col) + mem_u32(rec + 4) - 1);
    }
    s32 stride = (s16)mem_u16(rec + 12);
    u32 right = 0;
    if (col < stride / 2 - 1) {
        s32 off = (s32)((u32)row * (u32)stride);
        right = mem_u8((u32)(off / 2 + col) + mem_u32(rec + 4) + 1);
    }
    u32 hi_level = (u32)level << 4;
    u32 n = 0;
    if ((pixel & 0xF0) == 0) {
        u32 hl = hi_level & 0xFF;
        u32 a = (u32)!((above & 0xF0) < hl) << 4;
        n = a;
        if (!((below & 0xF0) < hl)) n = a + 16;
        u32 ll = (u32)level & 0xFF;
        if (!((left & 0xF) < ll)) n += 16;
        if (!(((u32)pixel & 0xF) < ll)) n += 16;
    }
    u32 lo_level = (u32)level & 0xFF;
    if ((pixel & 0xF) == 0) {
        if (!((above & 0xF) < lo_level)) n++;
        if (!((below & 0xF) < lo_level)) n++;
        u32 hl = hi_level & 0xFF;
        if (!(((u32)pixel & 0xF0) < hl)) n++;
        if (!((right & 0xF0) < hl)) n++;
    }
    return (u8)n;
}

// N64 0x80029A24: formats `value` as decimal text at `out` (RDRAM) and returns the address of the closing NUL.
// Value bit 0x200000 means negative: a '-' first, then the magnitude (-value & 0x3FFFFF). flags & 0x3000 picks a
// suffix string (0x1000 *0x8003BAB0, 0x2000 *0x8003BAB4, 0x3000 *0x8003BAB8); 0x2000 is also a tenths mode: a
// decimal point (byte 0x80038E5C) goes before the last digit, and a single-digit value is printed "0.d".
// - The digits come from the table 0x80038E4C, most significant first, one NUL written after each.
// - No Mercy's number_format (0x800096D0) is the nearest relative (its flags are 0x8C0, it has feet/inches and
//   number_pow10 / number_suffix as separate functions); not paired by the group.
// No Mercy: number_format (0x800096D0).
u32 number_format(u32 out, s32 value, u32 flags) {
    if (value & 0x200000) {
        value = -value & 0x3FFFFF;
        mem_w8(out, '-');
        out++;
    }
    mem_w8(out, '0');  // overwritten by the first digit
    // The largest power of ten <= value (1 for 0..9).
    s32 div = 1;
    s32 q = value / 10;
    while (q > 0) {
        div = div * 10;
        q = q / 10;
    }
    u32 lo_flags = flags & 0xFFFF;
    if ((lo_flags & 0x3000) == 0x2000 && div == 1)
        div = 10;  // tenths mode: at least two digits ("0.d")
    if (div != 0) {  // ? always true here (div starts 1 or 10); the asm still tests it
        do {
            s32 n = RV_DIV(value, div);
            s32 digit = n - n / 10 * 10;
            if (div < 10 && (flags & 0x3000) == 0x2000) {
                mem_w8(out, mem_u8(0x80038E5C));  // the decimal point character
                out++;
            }
            mem_w8(out + 1, 0);
            mem_w8(out, mem_u8(0x80038E4C + (u32)digit));  // the digit characters
            div = div / 10;
            out++;
        } while (div != 0);
    }
    u32 mode = flags & 0x3000;
    if (mode != 0) {
        u32 src;
        if (mode == 0x2000)
            src = 0x8003BAB4;  // the 0x2000 suffix string
        else if (mode == 0x1000)
            src = 0x8003BAB0;  // the 0x1000 suffix string
        else if (mode == 0x3000)
            src = 0x8003BAB8;  // the 0x3000 suffix string
        else
            src = 0x8003BAC0;  // ? unreachable (mode is one of the three above); kept as the asm has it
        // Copy the suffix including its NUL; out ends on the NUL.
        for (;;) {
            u8 c = mem_u8(src);
            mem_w8(out, c);
            if (mem_u8(src) == 0)
                break;
            src++;
            out++;
        }
    }
    return out;
}

// N64 0x80029E94: the six-level glow of a text bitmap (4 bits per pixel, two pixels per byte), worked in place:
// for level 6 down to 1, every byte with an empty nibble gets level in each empty half that text_outline_edge (the
// neighbour test, threshold level + 1) reports. Text record: +4 the bitmap address, +12 s16 the width in pixels
// (a row is width / 2 bytes), +14 s16 the row count.
// - No Mercy's text_shade mode 0x10 (six text_outline_pass calls) is the nearest relative; not paired by the
//   group. Different there: Revenge writes into the bitmap itself (no scratch copy), so later bytes of a pass see
//   earlier results, and the byte offset is col + row * width / 2 (the product halved, not the pitch).
void text_glow(u32 rec) {
    for (s32 level = 6; level > 0; level--) {
        for (s32 row = 0; row < mem_s16(rec + 14); row++) {
            for (s32 col = 0; col < mem_s16(rec + 12) / 2; col++) {
                u32 at = mem_u32(rec + 4) + (u32)(col + row * mem_s16(rec + 12) / 2);
                u8 b = mem_u8(at);
                if ((b & 0xF0) && (b & 0xF))
                    continue;  // both pixels already inked
                u32 edge = text_outline_edge(rec, col, row, (u8)(level + 1), b);
                if ((edge & 0xFF) == 0)
                    continue;
                if (edge & 0xF0)
                    b |= (u8)(level << 4);
                if (edge & 0xF)
                    b |= (u8)level;
                mem_w8(mem_u32(rec + 4) + (u32)(col + row * mem_s16(rec + 12) / 2), b);
            }
        }
    }
}
}  // namespace revenge
