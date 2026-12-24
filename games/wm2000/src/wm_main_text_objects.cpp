// wm_main_text_objects.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_text_objects.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x800083B4: writes a number as text at out; returns the address of the terminator. Bit 0x200000 of value is
// its sign ('-' then the 22-bit magnitude). Flags & 0x8C0: 0x880 a 'v' prefix; 0x800 inches as feet'inches (only
// the units digit of the feet); any nonzero mode appends a unit suffix string. Digits from 0x8003DFBC. A '0' is
// put at the start and overwritten by the first digit.
// No Mercy: number_format (0x800096D0). The power of ten is computed inline (No Mercy calls number_pow10); no
// decimal point for mode 0x80; the suffix is picked by an inline switch and copied by an inline strcpy (No Mercy:
// number_suffix + str_copy); with mode 0 nothing more is written after the digits.
u32 number_format(u32 out, s32 value, u32 flags) {
    if (value & 0x200000) {
        value = -value & 0x3FFFFF;
        mem_w8(out, '-');
        out++;
    }
    if ((flags & 0x8C0) == 0x880) {
        mem_w8(out, 'v');
        out++;
    }
    mem_w8(out, '0');
    s32 div = 1;  // the largest power of ten not above value (1 below 10)
    for (s32 q = value / 10; q > 0; q = q / 10)
        div = div * 10;
    if ((flags & 0x8C0) == 0x800) {
        s32 feet = value / 12;
        s32 inches = value - feet * 12;
        mem_w8(out, mem_u8(0x8003DFBC + (u32)(feet - feet / 10 * 10)));  // the digit characters
        out++;
        mem_w8(out, '\'');
        out++;
        s32 tens = inches / 10;
        if (tens != 0) {
            mem_w8(out, mem_u8(0x8003DFBC + (u32)tens));
            out++;
        }
        mem_w8(out, mem_u8(0x8003DFBC + (u32)(inches - tens * 10)));
        out++;
        mem_w8(out, 0);
    } else if (div != 0) {
        do {
            s32 q = WM_DIV(value, div);
            mem_w8(out, mem_u8(0x8003DFBC + (u32)(q - q / 10 * 10)));
            out++;
            div = div / 10;
            mem_w8(out, 0);
        } while (div != 0);
    }
    u32 mode = flags & 0x8C0;
    if (mode == 0)
        return out;
    u32 suffix;  // the unit suffix strings
    switch (mode) {
    case 0x40: suffix = 0x8004AB68; break;
    case 0x80: suffix = 0x8004AB6C; break;
    case 0xC0: suffix = 0x8004AB70; break;
    case 0x800: suffix = 0x8004AB7C; break;
    case 0x840: suffix = 0x8004AB80; break;
    default: suffix = 0x8004AB84; break;  // 0x880, 0x8C0
    }
    for (;;) {  // inline strcpy; out ends on the terminator
        mem_w8(out, mem_u8(suffix));
        if (mem_u8(suffix) == 0)
            break;
        suffix++;
        out++;
    }
    return out;
}

// N64 0x80008A40: italics (text flags & 8): shifts each bitmap row right, in place, by (line height - row in line -
// 1) / 4 pixels, so the top of each line leans right; the bytes uncovered on the left are cleared. Rows from the
// margin 0x8005A924 to rows - margin (inclusive); line height 24 with flags & 0x8000, else 14. The text record:
// +4 bitmap address, +12 s16 width in pixels, +14 s16 rows.
// No Mercy: text_italic (0x80009B30). No difference found.
void text_italic(u32 text, u32 flags) {
    s32 line_h = (flags & 0x8000) ? 24 : 14;
    s32 row = mem_s32(0x8005A924);  // s32: the text margin (No Mercy's A_MARGIN)
    s32 n = 0;                      // rows done, for the row within the line
    s32 pitch = mem_s16(text + 12) / 2;  // bytes a row
    s32 off = row * pitch;
    s32 end = mem_s16(text + 14) - row + 1;  // first test: the margin loaded above (0x80008A58)
    while (row < end) {
        s32 shift = (line_h - WM_REM(n, line_h) - 1) / 4;  // pixels
        s32 bytes = shift / 2;
        s32 d = pitch - 1;
        u32 src = mem_u32(text + 4) + (u32)(pitch - (bytes + 1) + off);
        if (bytes < d) {
            u32 odd = (u32)shift & 1;
            do {
                u32 b;
                if (src == 0)  // the original tests the address against 0 (never true in practice)
                    b = mem_u8(src);
                else
                    b = mem_u8(src) | (u32)mem_u8(src - 1) << 8;
                if (odd)
                    b >>= 4;
                mem_w8(mem_u32(text + 4) + (u32)(d + off), (u8)b);
                d--;
                src--;
            } while (bytes < d);
        }
        while (d >= 0) {
            mem_w8(mem_u32(text + 4) + (u32)(d + off), 0);
            d--;
        }
        row++;
        n++;
        off += pitch;
        end = mem_s16(text + 14) - mem_s32(0x8005A924) + 1;  // later tests re-read the margin (0x80008B7C)
    }
}

// N64 0x80008EE8: makes (or finds) the text for a string and flags; returns its 24-byte slot of the table at
// *0x80088458 (0: no slot, over the 32767-byte budget 0x8003DFD0, or no memory). str & 0x40000000: a number (low 22
// bits, number_format into a stack buffer while rendering).
// No Mercy: text_create (0x80009F6C). What differs:
// - The slot search is inline (No Mercy's text_slot_find / text_key_hash): the key is a u16 length (+20) and a u16
//   hash (+22: the sum of each byte << (its position & 7), 16 bits), both 0 for a number; slots are 24 bytes, 128 of
//   them; a match needs str (+0), flags (+18, u16) and the length / hash word (+20) equal.
// - The shading (No Mercy's text_shade) is inline: 0x20 two outline passes, 0x30 one, 0x10 six with colours 6..1.
// - No check that the slot already has a bitmap before allocating one.
// - Globals: margin 0x8005A924, outline colour 0x8005A922, budget 0x8003DFD0.
// - Slot found; already made (str set): returned as is.
// - str set (the number buffer for a number), the margin from flags & 0x30 (0x10 8, 0x20 2, 0x30 1, else 0), the
//   flags to +18, the measure (text_measure).
// - The budget: size (+8) plus size x margin / 4 for a shaded text; over 32767 (when something was already counted)
//   or no bitmap memory: the slot is freed (str 0), 0.
// - Bitmap (+4) and, when shaded, a scratch copy of the same size; bitmap cleared, rendered (text_render), the
//   number word back into str, italics (flags 8, text_italic), the shading passes (text_outline_pass) into the scratch,
//   the scratch freed, the budget counted.
u32 text_create(u32 str, u32 flags) {
    u32 flags16 = flags & 0xFFFF;
    u16 key_len = 0;
    u16 key_hash = 0;
    if (!(str & 0x40000000) && mem_u8(str) != 0) {
        u32 p = str;
        do {
            u32 c = mem_u8(p);
            p++;
            u16 len = key_len;
            key_hash = (u16)(key_hash + (c << (len & 7)));
            key_len = (u16)(len + 1);
        } while (mem_u8(p) != 0);
    }
    u32 key = (u32)key_len << 16 | key_hash;  // the word at +20: length, hash
    u32 t = 0;
    bool found = false;
    {
        u32 s = mem_u32(0x80088458);  // the text table (No Mercy A_TEXTS)
        for (s32 i = 0; i < 128; i++, s += 24) {
            if (mem_u32(s + 0) == str && mem_u16(s + 18) == flags16 && mem_u32(s + 20) == key) {
                t = s;
                found = true;
                break;
            }
        }
    }
    if (!found) {
        u32 s = mem_u32(0x80088458);
        for (s32 i = 0; i < 128; i++, s += 24) {
            if (mem_u32(s + 0) == 0) {
                mem_w16(s + 20, key_len);
                mem_w16(s + 22, key_hash);
                t = s;
                break;
            }
        }
    }
    if (t == 0)
        return 0;
    if (mem_u32(t + 0) != 0)
        return t;  // already made
    if (str & 0x40000000) {
        u32 numbuf = cur_frame_sp(104) + 16;  // the number string, in text_create's stack frame (sp+16)
        mem_w32(t + 0, numbuf);
        number_format(numbuf, (s32)(str & 0x3FFFFF), flags16);
    } else {
        mem_w32(t + 0, str);
    }
    // 0x8005A924: s32 the border in pixels around the ink (No Mercy A_MARGIN)
    switch (flags & 0x30) {
    case 0x20: mem_w32(0x8005A924, 2); break;
    case 0x10: mem_w32(0x8005A924, 8); break;
    case 0x30: mem_w32(0x8005A924, 1); break;
    default: mem_w32(0x8005A924, 0); break;
    }
    mem_w16(t + 18, (u16)flags);
    text_measure(t, flags16);  // measure (No Mercy text_measure)
    s32 bytes = mem_s32(t + 8);
    if (flags & 0x30) {
        s32 extra = bytes * mem_s32(0x8005A924);
        bytes += extra / 4;
    }
    u32 total = mem_u32(0x8003DFD0);  // bitmap bytes made so far (No Mercy A_TEXT_BYTES)
    if (total != 0 && 32767u < total + (u32)bytes) {
        mem_w32(t + 0, 0);
        return 0;
    }
    u32 bmp = heap_alloc(mem_u32(t + 8));
    mem_w32(t + 4, bmp);
    if (bmp == 0) {
        mem_w32(t + 0, 0);
        return 0;
    }
    u32 mode = flags & 0x30;
    u32 scratch = 0;
    if (mode != 0)
        scratch = heap_alloc(mem_u32(t + 8));
    mem_zero(mem_u32(t + 4), mem_u32(t + 8));
    text_render(t, flags16);  // render (No Mercy text_render)
    if (str & 0x40000000)
        mem_w32(t + 0, str);  // the number word again, not the stack buffer
    if (flags & 8)
        text_italic(t, flags16);
    if (scratch != 0) {
        // the shading (No Mercy text_shade, inline); 0x8005A922: u8 the outline colour (No Mercy A_OUTLINE_COLOUR)
        switch (mode) {
        case 0x20:
            text_outline_pass(t, scratch, mem_u8(0x8005A922));
            // fall through
        case 0x30:
            text_outline_pass(t, scratch, mem_u8(0x8005A922));
            break;
        case 0x10: {
            s32 n = 6;
            do {
                text_outline_pass(t, scratch, (u8)n);
                n--;
            } while (n > 0);
            break;
        }
        default:
            break;
        }
        heap_free(scratch);  // heap free
    }
    mem_w32(0x8003DFD0, mem_u32(0x8003DFD0) + (u32)bytes);
    return t;
}

// N64 0x80008CB4: one outline pass over a text's bitmap: every pixel that is empty and touches ink (above, below, or
// the horizontal neighbour; off the bitmap reads as 0) gets `colour`; bytes with both pixels set are copied as they
// are. The result is built in `scratch` and copied over the bitmap (mem_copy, the text's size +8).
// No Mercy: text_outline_pass (0x80009C94). Not paired by the group file; compared by hand. No Mercy's edge test
// (text_outline_edge) is inline here; otherwise no difference found.
void text_outline_pass(u32 text, u32 scratch, u8 colour) {
    u8 lo = colour;             // sp+17: right (odd) pixel
    u8 hi = (u8)(colour << 4);  // sp+16: left (even) pixel
    s32 i = 0;                  // byte index in the bitmap
    s32 pitch = (s16)mem_u16(text + 12) / 2;  // bytes a row
    for (s32 row = 0; row < mem_s16(text + 14); row++) {
        u32 dst = scratch + (u32)i;
        for (s32 col = 0; col < pitch; col++, dst++, i++) {
            u32 bmp = mem_u32(text + 4);
            u32 cur = mem_u8(bmp + (u32)i);
            if ((cur & 0xF0) && (cur & 0xF)) {
                mem_w8(dst, (u8)cur);
                continue;
            }
            u32 up = 0, down = 0, left = 0, right = 0;
            if (row != 0)
                up = mem_u8(bmp + (u32)(col + (row - 1) * pitch));
            if (row < mem_s16(text + 14) - 1)
                down = mem_u8(mem_u32(text + 4) + (u32)(col + (row + 1) * pitch));
            if (col != 0)
                left = mem_u8((u32)(row * pitch + col) + mem_u32(text + 4) - 1);
            if (col < pitch - 1)
                right = mem_u8((u32)(row * pitch + col) + mem_u32(text + 4) + 1);
            u32 edge = 0;
            if (!(cur & 0xF0) && ((up & 0xF0) || (down & 0xF0) || (left & 0xF) || (cur & 0xF)))
                edge = 16;
            if (!(cur & 0xF) && ((up & 0xF) || (down & 0xF) || (cur & 0xF0) || (right & 0xF0)))
                edge |= 1;
            if (edge & 0x10)
                cur |= hi;
            if (edge & 1)
                cur |= lo;
            mem_w8(dst, (u8)cur);
        }
    }
    mem_copy(scratch, mem_u32(text + 4), mem_u32(text + 8));
}

// N64 0x80009290: frees a text (a 24-byte slot of *0x80088458): nothing for a free slot (+0 == 0). When its string
// lies in the string pool *0x800951B8 (40 x 72 bytes) that pool record is freed inline (+64 / +68 cleared, byte +0
// set to 255); then the bitmap (+4) goes back to the heap and +0 is cleared (+4 is left as it was).
// No Mercy: text_release (0x8000A1BC). Not paired by the group file; compared by hand. The pool free is inline (No
// Mercy calls text_buf_free); the pool is 2880 bytes (No Mercy 3520); +4 is not cleared.
void text_release(u32 text) {
    u32 s = mem_u32(text + 0);
    if (s == 0)
        return;
    u32 pool = mem_u32(0x800951B8);  // heap pointer: the string pool (No Mercy's A_STR_POOL)
    if (!(s < pool) && s < pool + 2880) {
        mem_w32(s + 64, 0);
        mem_w32(s + 68, 0);
        mem_w8(s + 0, 255);
    }
    heap_free(mem_u32(text + 4));  // heap free
    mem_w32(text + 0, 0);
}

// N64 0x80007C78: draws a text's string (+0) into its (zeroed) bitmap (+4, pitch +12). Flags & 0x7000 set the outline
// colour 0x8005A922 (0 1, 0x1000 10, 0x2000 12, 0x3000 13, 0x4000 11, 0x5000 15, 0x6000 6, 0x7000 7); flags & 0x700
// the start colour 0x8005A921, copied to the home colour 0x8005A920 (0 15, 0x100 10, 0x200 12, 0x300 13, 0x400 11,
// 0x500 1, 0x600 6, 0x700 7). Flag 2: right to left from the ink width (+16); flag 1: lines go upwards from the
// bottom; 0x8000 tall lines (24, else 14). The pen starts at the margin 0x8005A924. Codes: '{' stops drawing and '}'
// resumes it (the pointer still advances), '<' / '>' skipped, '\n' a new line, "#c" moves the pen by base-36 digit
// c, "%abc" draws a name token (inline), "$c" a 20 x 14 big digit from the glyphs at 0x80057420, "@c" a colour
// (B 13, C 7, G 12, K 1, O 9, P 6, R 10, W 15, Y 11, either case; anything else the home colour); a doubled code
// draws the character itself.
// No Mercy: text_render (0x800090CC). What differs:
// - Not paired by the group file; compared by hand. The outline colour comes from flags & 0x7000 (No Mercy sets it
//   to 1); the start-colour table has 0 -> 15 and 0x500 -> 1 as No Mercy's.
// - '{' / '}' (draw off / on) and '<' / '>' (skipped) are new; '\n' does not test flag 1 (No Mercy stops there):
//   flag 1 makes the pen start at (rows - margin - 1) x pitch and each new line go up by the line height.
// - The name token (No Mercy's text_token_draw) and the big digit (No Mercy's big_digit_draw) are inline; the colour
//   letters are an inline switch (No Mercy's text_color_code), and 'H' is not special.
void text_render(u32 text, u32 flags) {
    u8 outline;
    switch (flags & 0x7000) {
    case 0x1000: outline = 10; break;
    case 0x2000: outline = 12; break;
    case 0x3000: outline = 13; break;
    case 0x4000: outline = 11; break;
    case 0x5000: outline = 15; break;
    case 0x6000: outline = 6; break;
    case 0x7000: outline = 7; break;
    default: outline = 1; break;  // 0
    }
    mem_w8(0x8005A922, outline);  // u8: the outline colour (No Mercy's A_OUTLINE_COLOUR)
    u8 colour;
    switch (flags & 0x700) {
    case 0x000: colour = 15; break;
    case 0x100: colour = 10; break;
    case 0x200: colour = 12; break;
    case 0x300: colour = 13; break;
    case 0x400: colour = 11; break;
    case 0x600: colour = 6; break;
    case 0x700: colour = 7; break;
    default: colour = 1; break;  // 0x500
    }
    mem_w8(0x8005A921, colour);  // u8: the colour glyph_draw plots with (No Mercy's A_COLOR_DRAW)
    u32 p = mem_u32(text + 0);
    mem_w8(0x8005A920, mem_u8(0x8005A921));  // u8: the home colour (No Mercy's A_COLOUR_HOME)
    s32 on = 1;  // drawing (cleared by '{', set by '}')
    s32 x;
    if (flags & 2)
        x = mem_s16(text + 16) - mem_s32(0x8005A924);  // the margin
    else
        x = mem_s32(0x8005A924);
    s32 y;
    if (flags & 1)  // ? y in rows times the pitch: glyph_draw multiplies y by the pitch again; literal
        y = (mem_s16(text + 14) - (mem_s32(0x8005A924) + 1)) * mem_s16(text + 12);
    else
        y = mem_s32(0x8005A924);
    s32 line_h = (flags & 0x8000) ? 24 : 14;  // sp+28
    if (mem_u8(p) == 0)
        return;
    u32 rtl = flags & 2;  // sp+36
    u32 c = mem_u8(p);
    do {
        s32 adv = 0;
        switch (c) {
        case '\n':
            if (!on) {
                p += 1;
                break;
            }
            x = rtl ? mem_s16(text + 16) : 0;
            if (flags & 1)
                y -= line_h;
            else
                y += line_h;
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
                adv = glyph_draw(p, mem_u32(text + 4), x, y, mem_s16(text + 12), flags);
            } else if (c1 - 48 < 10) {  // base-36 digit; anything else moves nothing
                adv = (s32)c1 - 48;
            } else if (c1 - 97 < 26) {
                adv = (s32)c1 - 87;
            } else if (c1 - 65 < 26) {
                adv = (s32)c1 - 55;
            }
            p += 2;
            break;
        }
        case '%': {
            if (mem_u8(p + 1) == c) {
                if (on)
                    adv = glyph_draw(p, mem_u32(text + 4), x, y, mem_s16(text + 12), flags);
                p += 2;
                break;
            }
            if (!on) {
                p += 4;
                break;
            }
            // the name token (No Mercy's text_token_draw, inline): as text_token_width, drawing each glyph
            u32 bitmap = mem_u32(text + 4);  // sp+44
            s32 pitch = mem_s16(text + 12);  // sp+52
            s32 id = text_token_name_id(p + 1);
            u32 c1 = mem_u8(p + 1);
            u32 bank = 0;
            if (c1 == 0x70 || c1 == 0x50) {  // 'p' / 'P'
                u32 c3 = mem_u8(p + 3);
                u32 off;
                if (c3 == 48)  // '0'
                    off = mem_u32(0x8003DFD4) << 2;  // ? a current slot index (not range checked, as in the original)
                else
                    off = ((c3 - 49) & 3) << 2;
                bank = mem_u32(A_SLOT_BANK_IN + off);
            }
            s32 total = 0;
            u32 s = string_get(id, bank);  // the name string
            s32 pen = x;
            while (mem_u8(s) != 0) {
                s32 w = glyph_draw(s, bitmap, pen, y, pitch, flags);
                s += (u32)text_char_len(s);
                if (rtl)
                    pen -= w;
                else
                    pen += w;
                total += w;
            }
            adv = total;
            p += 4;
            break;
        }
        case '$': {
            if (!on) {
                p += 2;
                break;
            }
            u32 c1 = mem_u8(p + 1);
            if (c1 == c) {
                adv = glyph_draw(p, mem_u32(text + 4), x, y, mem_s16(text + 12), flags);
                p += 2;
                break;
            }
            // a big digit (No Mercy's big_digit_draw, inline): 14 rows of 20 4-bit pixels, 12 bytes a row, 192 a digit
            u32 bitmap = mem_u32(text + 4);
            s32 pitch = mem_s16(text + 12);
            s32 d;
            if (c1 - 48 < 10)
                d = (s32)c1 - 48;
            else if (c1 - 97 < 26)
                d = (s32)c1 - 87;
            else if (c1 - 65 < 26)
                d = (s32)c1 - 55;
            else
                d = 0;
            u32 src = (u32)(d * 192) + 0x80057420;  // the big digit glyphs (file 8, texts_init)
            for (s32 row = 0; row < 14; row++, src += 12) {
                u32 line = bitmap + (u32)(pitch * (y + row) / 2);
                s32 sc = 0;  // source column
                s32 dc = x;  // destination column
                do {
                    u32 nib;
                    if (sc & 1) {
                        u32 lo = mem_u8(src + (u32)(sc / 2)) & 0xF;
                        nib = (dc & 1) ? lo : lo << 4;
                    } else {
                        nib = mem_u8(src + (u32)(sc / 2)) & 0xF0;
                        if (dc & 1)
                            nib >>= 4;
                    }
                    u32 a = line + (u32)(dc >> 1);
                    mem_w8(a, (u8)(mem_u8(a) | nib));
                    if (rtl) {
                        // ? right to left the source column also counts down from 0, so the loop (sc < 20) runs on
                        // until sc wraps past INT32_MIN (an original bug); written with wrapping arithmetic
                        dc = (s32)((u32)dc - 1);
                        sc = (s32)((u32)sc - 1);
                    } else {
                        dc++;
                        sc++;
                    }
                } while (sc < 20);
            }
            adv = 20;
            p += 2;
            break;
        }
        case '@': {
            if (!on) {
                p += 2;
                break;
            }
            u32 c1 = mem_u8(p + 1);
            if (c1 == c) {
                adv = glyph_draw(p, mem_u32(text + 4), x, y, mem_s16(text + 12), flags);
                p += 2;
                break;
            }
            u8 col;
            switch (c1) {  // jump table 0x8004AA88, c1 - 'B' below 56
            case 'B': case 'b': col = 13; break;
            case 'C': case 'c': col = 7; break;
            case 'G': case 'g': col = 12; break;
            case 'K': case 'k': col = 1; break;
            case 'O': case 'o': col = 9; break;
            case 'P': case 'p': col = 6; break;
            case 'R': case 'r': col = 10; break;
            case 'W': case 'w': col = 15; break;
            case 'Y': case 'y': col = 11; break;
            default: col = mem_u8(0x8005A920); break;  // the home colour
            }
            mem_w8(0x8005A921, col);
            p += 2;
            break;
        }
        default:
            if (on)
                adv = glyph_draw(p, mem_u32(text + 4), x, y, mem_s16(text + 12), flags);
            p += (u32)text_char_len(p);
            break;
        }
        if (rtl == 0)
            x += adv;
        else
            x -= adv;
        c = mem_u8(p);
    } while (c != 0);
}

// N64 0x80009780: frees all texts and the text tables: first the bitmaps of the discarded slots (+0 == -1, cleared
// to 0), then every slot as text_release does (inline), then the string pool (*0x800951B8) and the slot table
// (*0x80088458) themselves.
// No Mercy: texts_free (0x8000A5C4). Not paired by the group file; compared by hand. texts_free_stale and
// text_release are inline and +4 is not cleared; the pool and the slot table are freed last, as there.
void texts_free() {
    u32 t = mem_u32(0x80088458);  // heap pointer: 128 text slots x 24 bytes (No Mercy's A_TEXTS)
    for (s32 i = 0; i < 128; i++, t += 24) {
        if (mem_u32(t + 0) == 0xFFFFFFFF) {
            heap_free(mem_u32(t + 4));  // heap free
            mem_w32(t + 0, 0);
        }
    }
    u32 off = 0;
    for (s32 i = 0; i < 128; i++, off += 24) {
        u32 slot = off + mem_u32(0x80088458);
        u32 s = mem_u32(slot + 0);
        if (s == 0)
            continue;
        u32 pool = mem_u32(0x800951B8);  // heap pointer: the string pool
        if (!(s < pool) && s < pool + 2880) {
            mem_w32(s + 64, 0);
            mem_w32(s + 68, 0);
            mem_w8(s + 0, 255);
        }
        heap_free(mem_u32(slot + 4));
        mem_w32(slot + 0, 0);
    }
    heap_free(mem_u32(0x800951B8));
    heap_free(mem_u32(0x80088458));
}

}  // namespace wm2000
