// vp_main_text_objects.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_text_objects.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x80008424: writes a number as text at `out`; returns the address of the terminator. `value` is 22 bits,
// bit 0x200000 its sign ('-' then the magnitude). Flags & 0x8C0 is the format:
// - 0x880 a 'v' prefix, 0x40 a '(' prefix.
// - A '0' is put first (overwritten by the first digit); the digits from the highest power of ten in the value
//   (digit table 0x8003EF9C); 0x80 with a one-digit value gives two digits, and 0x80 puts the decimal point
//   (0x8003EFAC) before the last digit.
// - A non-zero format appends its suffix string: 0x40 0x8004A9A8, 0x80 0x8004A9B0, 0xC0 0x8004A9B4, 0x800
//   0x8004A9C0, 0x840 0x8004A9C8, 0x8C0 0x8004A9BC, others (0x880) 0x8004A9D0.
// No Mercy: number_format (0x800096D0). Different: no feet'inches mode (0x800 here is plain digits with a suffix),
// a '(' prefix for 0x40, the power of ten worked out inline (No Mercy calls number_pow10) and the suffix chosen
// inline from a table of strings (No Mercy calls number_suffix and str_copy).
u32 number_format(u32 out, s32 value, u32 flags) {
    if (value & 0x200000) {
        value = (s32)((0u - (u32)value) & 0x3FFFFF);  // subu (wraps; no signed overflow)
        mem_w8(out, '-');
        out++;
    }
    u32 mode = flags & 0x8C0;
    if (mode == 0x880) {
        mem_w8(out, 'v');
        out++;
    } else if (mode == 0x40) {
        mem_w8(out, '(');
        out++;
    }
    mem_w8(out, '0');
    s32 div = 1;
    s32 q = value / 10;
    while (q > 0) {
        div = div * 10;
        q = q / 10;
    }
    if ((flags & 0xFFFF & 0x8C0) == 0x80 && div == 1)
        div = 10;
    if (div != 0) {
        do {
            s32 n = VP_DIV(value, div);
            s32 d = n - n / 10 * 10;
            if (div < 10 && mode == 0x80) {
                mem_w8(out, mem_u8(0x8003EFAC));  // decimal point
                out++;
            }
            mem_w8(out, mem_u8(0x8003EF9C + (u32)d));  // digit table "0123456789..."
            out++;
            div = div / 10;
            mem_w8(out, 0);
        } while (div != 0);
    }
    if ((flags & 0x8C0) != 0) {
        u32 suffix;
        switch (flags & 0x8C0) {
        case 0x40: suffix = 0x8004A9A8; break;
        case 0x80: suffix = 0x8004A9B0; break;
        case 0xC0: suffix = 0x8004A9B4; break;
        case 0x800: suffix = 0x8004A9C0; break;
        case 0x840: suffix = 0x8004A9C8; break;
        case 0x8C0: suffix = 0x8004A9BC; break;
        default: suffix = 0x8004A9D0; break;  // 0x880
        }
        u32 dst = out;
        for (;;) {
            mem_w8(dst, mem_u8(suffix));
            if (mem_u8(suffix) == 0)
                break;
            suffix++;
            dst++;
        }
        out = dst;
    }
    mem_w8(out, 0);
    return out;
}

// N64 0x80008EBC: makes (or finds) the text for a string and flags; returns its 28-byte slot of the table
// *0x800928F8 (128 slots), or 0 (no slot, over the 32767-byte budget 0x8003EFB0, or no memory).
// - Key: a string's length (u16) and hash (each byte b at position i adds b << ((b + i) & 15)); a number
//   (str & 0x40000000) has length 0 and hash 0.
// - The slot whose str (+0), flags (+18), hash (+24) and length (+20) all match; else the first free slot (str 0),
//   given the key's length and hash; else 0. A slot already holding its string is returned as it is.
// - A number is formatted (number_format, low 22 bits) into a stack buffer that the slot points at while it is
//   rendered, then the slot gets the number word back.
// - Flags & 0x30 set the margin 0x8006FD04 (0x10 8, 0x20 2, 0x30 1, else 0); +18 the flags; text_measure
//   measures it (size at +8). The budget counts size + size * margin / 4 for the shaded modes.
// - Bitmap (+4) from the heap, plus a scratch copy for the shaded modes; zeroed, drawn (text_render),
//   slanted when flags & 8 (text_italic), then shaded: 0x20 two outline passes and 0x30 one (text_outline_pass,
//   colour 0x8006FD02), 0x10 six passes in colours 6 down to 1; the scratch is freed.
// No Mercy: text_create (0x80009F6C). Same steps, but the slot search and its hash (No Mercy's text_slot_find /
// text_key_hash) and the shading (No Mercy's text_shade) are inlined here, the key has no flags in its hash
// record, and there is no check of an existing bitmap pointer before allocating (No Mercy gives up when +4 is set).
u32 text_create(u32 str, u32 flags) {
    // Stand-in for the original's stack: text_create's 32-byte number string (sp+16) has no address here, and the
    // callees read it from RAM.
    const u32 numbuf = 0x807FE500;  // ? host-only RDRAM stand-in for sp+16, as No Mercy's A_STK_NUMBUF
    u32 key_flags = flags & 0xFFFF;
    u16 len = 0;
    u32 hash = 0;
    if ((str & 0x40000000) == 0) {
        u32 p = str;
        if (mem_u8(str) != 0) {
            do {
                u32 b = mem_u8(p);
                p++;
                hash += b << ((b + len) & 0xF);
                len = (u16)(len + 1);
            } while (mem_u8(p) != 0);
        }
    }

    u32 slot = 0;
    u32 t = mem_u32(0x800928F8);  // the text slot table (No Mercy A_TEXTS)
    for (s32 i = 0; i < 128; i++, t += 28) {
        if (mem_u32(t) == str && mem_u16(t + 18) == key_flags && mem_u32(t + 24) == hash &&
            mem_u16(t + 20) == len) {
            slot = t;
            break;
        }
    }
    if (slot == 0) {
        t = mem_u32(0x800928F8);
        for (s32 i = 0; i < 128; i++, t += 28) {
            if (mem_u32(t) == 0) {
                mem_w16(t + 20, len);
                mem_w32(t + 24, hash);
                slot = t;
                break;
            }
        }
        if (slot == 0)
            return 0;
    }
    if (mem_u32(slot) != 0)
        return slot;  // already made

    if (str & 0x40000000) {
        mem_w32(slot, numbuf);
        number_format(numbuf, (s32)(str & 0x3FFFFF), flags & 0xFFFF);
    } else {
        mem_w32(slot, str);
    }
    switch (flags & 0x30) {
    case 0x10: mem_w32(0x8006FD04, 8); break;  // text margin (No Mercy A_MARGIN)
    case 0x20: mem_w32(0x8006FD04, 2); break;
    case 0x30: mem_w32(0x8006FD04, 1); break;
    default: mem_w32(0x8006FD04, 0); break;
    }
    mem_w16(slot + 18, (u16)flags);
    text_measure(slot, flags & 0xFFFF);  // measure (No Mercy text_measure)
    s32 bytes = mem_s32(slot + 8);
    if (flags & 0x30)
        bytes += (s32)((u32)bytes * mem_u32(0x8006FD04)) / 4;
    u32 total = mem_u32(0x8003EFB0);  // bitmap bytes made so far (No Mercy A_TEXT_BYTES)
    if (total != 0 && 32767u < total + (u32)bytes) {
        mem_w32(slot, 0);
        return 0;
    }
    u32 bmp = heap_alloc(mem_u32(slot + 8));
    mem_w32(slot + 4, bmp);
    if (bmp == 0) {
        mem_w32(slot, 0);
        return 0;
    }
    u32 mode = flags & 0x30;
    u32 scratch = 0;
    if (mode != 0)
        scratch = heap_alloc(mem_u32(slot + 8));
    u32 f = flags & 0xFFFF;
    mem_zero(mem_u32(slot + 4), mem_u32(slot + 8));
    text_render(slot, f);  // draw the string (No Mercy text_render)
    if (str & 0x40000000)
        mem_w32(slot, str);  // the number word again, not the dead stack buffer
    if (flags & 8)
        text_italic(slot, f);  // slant (No Mercy text_italic)
    if (scratch != 0) {
        if (mode != 0) {
            switch (mode) {
            case 0x20:
                text_outline_pass(slot, scratch, mem_u8(0x8006FD02));  // outline pass (No Mercy text_outline_pass)
                // fall through
            case 0x30:
                text_outline_pass(slot, scratch, mem_u8(0x8006FD02));  // outline colour
                break;
            case 0x10: {
                s32 n = 6;
                do {
                    text_outline_pass(slot, scratch, (u8)n);
                    n--;
                } while (n > 0);
                break;
            }
            default:
                break;
            }
            // (0x80009228 checks the scratch for 0 again before freeing it; it cannot be 0 here)
        }
        heap_free(scratch);
    }
    mem_w32(0x8003EFB0, mem_u32(0x8003EFB0) + (u32)bytes);
    return slot;
}

// N64 0x80008A08: italics (text flags & 8): shifts each bitmap row right, in place, by (line height - row in line -
// 1) / 4 pixels; the bytes uncovered on the left are cleared. Rows from the margin 0x8006FD04 to rows - margin
// (inclusive); line height 24 with flags & 0x8000 and the big font loaded, else 14.
// No Mercy: text_italic (0x80009B30), by function (the group file pairs none). Different: the 24-row line height
// also needs the big font loaded (*0x8003EFB8 != 0).
void text_italic(u32 text, u32 flags) {
    s32 line_h = 14;  // t6
    if ((flags & 0x8000) && mem_u32(0x8003EFB8) != 0)
        line_h = 24;
    s32 row = mem_s32(0x8006FD04);  // t3: from the margin
    s32 n = 0;                      // t4: rows done, for the row within the line
    s32 pitch = (s16)mem_u16(text + 12) / 2;  // t5: bytes a row
    s32 off = row * pitch;                    // t1
    while (row < mem_s16(text + 14) - mem_s32(0x8006FD04) + 1) {
        s32 shift = (line_h - VP_REM(n, line_h) - 1) / 4;  // pixels
        s32 bytes = shift / 2;
        s32 d = pitch - 1;  // a3
        u32 src = mem_u32(text + 4) + (u32)(pitch - (bytes + 1) + off);  // a2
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
    }
}

// N64 0x80008C88: one outline pass: every empty pixel next to ink gets `colour`. A byte holds two pixels (high nibble
// the left one): a byte with both set is copied as it is; else the left pixel takes the colour when it is empty and
// the pixel above, below, to its left (previous byte's low nibble) or its right (own low nibble) is set, and the right
// pixel when it is empty and above, below, own high nibble or the next byte's high nibble is set (off the bitmap
// reads as 0). The result is built in `scratch` and copied over the bitmap (mem_copy, the text's size +8).
// No Mercy: text_outline_pass (0x80009C94), by function (the group file pairs none). The edge test (No Mercy's
// text_outline_edge) is inline here; same rules.
void text_outline_pass(u32 text, u32 scratch, u8 colour) {
    u8 lo = colour;              // sp+17
    u8 hi = (u8)(colour << 4);   // sp+16
    s32 i = 0;                   // t8: byte index
    s32 pitch = (s16)mem_u16(text + 12) / 2;  // t6: bytes a row
    for (s32 row = 0; row < mem_s16(text + 14); row++) {
        u32 dst = (u32)i + scratch;  // t7
        for (s32 col = 0; col < pitch; col++, dst++, i++) {
            u32 bmp = mem_u32(text + 4);
            u8 b = mem_u8(bmp + (u32)i);
            if ((b & 0xF0) && (b & 0xF)) {
                mem_w8(dst, b);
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
            u32 e_hi = 0, e_lo = 0;
            if (!(b & 0xF0) && ((up & 0xF0) || (down & 0xF0) || (left & 0xF) || (b & 0xF)))
                e_hi = 16;
            if (!(b & 0xF) && ((up & 0xF) || (down & 0xF) || (b & 0xF0) || (right & 0xF0)))
                e_lo = 1;
            u32 e = e_hi | e_lo;
            if (e & 0x10)
                b = (u8)(b | hi);
            if (e & 0x1)
                b = (u8)(b | lo);
            mem_w8(dst, b);
        }
    }
    mem_copy(scratch, mem_u32(text + 4), mem_u32(text + 8));
}

// N64 0x80009278: frees a text: when its string is one of the string buffers of the pool *0x8009B188 (3520 bytes)
// that buffer is freed inline (+80 / +84 cleared, byte +0 set to 255); then the bitmap (+4) is freed and the string
// word cleared. Nothing for a free record (string 0).
// No Mercy: text_release (0x8000A1BC), by function (the group file pairs none). Different: the pool buffer is freed
// inline (No Mercy calls text_buf_free) and the bitmap word +4 is not cleared.
void text_release(u32 text) {
    u32 s = mem_u32(text + 0);
    if (s == 0)
        return;
    u32 pool = mem_u32(0x8009B188);  // u32: the 40 string buffers of 88 bytes (No Mercy A_STR_POOL)
    if (!(s < pool) && s < pool + 3520) {
        mem_w32(s + 80, 0);
        mem_w32(s + 84, 0);
        mem_w8(s + 0, 255);
    }
    heap_free(mem_u32(text + 4));
    mem_w32(text + 0, 0);
}

// N64 0x80007D44: draws a text record's string into its (zeroed) bitmap (text_create).
// No Mercy: text_render (0x800090CC), by function (the group file pairs none). Different: the outline colour
// 0x8006FD02 is set from flags & 0x7000 (No Mercy resets it to 1); the big line height needs the big font loaded;
// the "%abc" name token and the "$d" big digit are drawn inline (No Mercy text_token_draw / big_digit_draw); the
// colour codes come from a jump table here (No Mercy text_color_code).
// - Outline colour 0x8006FD02 from flags & 0x7000: 0 1, 0x1000 10, 0x2000 12, 0x3000 13, 0x4000 11, 0x5000 15,
//   0x6000 6, 0x7000 7. Draw colour 0x8006FD01 from flags & 0x700: 0 15, 0x100 10, 0x200 12, 0x300 13, 0x400 11,
//   0x500 1, 0x600 6, 0x700 7; copied to the home colour 0x8006FD00.
// - Pen x: flag 2 (right to left) the drawn width +16 less the margin 0x8006FD04, else the margin; y the margin.
// - '\n': flag 1 stops; else x back to the drawn width (flag 2) or 0, y down a line (24 / 14).
// - "##" / "%%" / "$$" / "@@" a literal glyph; "#d" moves the pen by base-36 d; "%abc" draws the name the code stands
//   for (text_token_name_id id, the slot's bank 0x800A35B8 for a "pN" code, string_get string), glyph by glyph;
//   "$d" a 20 x 14 big digit (192 bytes each from 0x80057200); "@c" a colour code; any other char glyph_draw.
// - The pen moves by each advance (subtracted for flag 2).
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
    mem_w8(0x8006FD02, outline);  // u8: the outline colour (No Mercy A_OUTLINE_COLOUR)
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
    mem_w8(0x8006FD01, colour);                 // u8: the glyph draw colour (No Mercy A_COLOUR)
    mem_w8(0x8006FD00, mem_u8(0x8006FD01));     // u8: the home colour (No Mercy A_COLOUR_HOME)
    u32 p = mem_u32(text + 0);
    s32 x;  // s5
    if (flags & 2)
        x = mem_s16(text + 16) - mem_s32(0x8006FD04);  // drawn width less the margin
    else
        x = mem_s32(0x8006FD04);
    s32 y = mem_s32(0x8006FD04);  // s6
    s32 line_h = 14;               // sp+28
    if ((flags & 0x8000) && mem_u32(0x8003EFB8) != 0)  // the big font loaded
        line_h = 24;
    u32 c = mem_u8(p);
    if (c == 0)
        return;
    s32 stop = 0;          // sp+36
    u32 rtl = flags & 2;   // sp+44
    do {
        s32 adv = 0;  // a2
        switch (c) {
        case 10:  // '\n'
            if (flags & 1) {
                stop = 1;
                break;
            }
            x = rtl ? mem_s16(text + 16) : 0;
            p += 1;
            y += line_h;
            break;
        case 35: {  // '#'
            u32 n = mem_u8(p + 1);
            if (n == c) {
                adv = glyph_draw(p, mem_u32(text + 4), x, y, mem_s16(text + 12), flags);
            } else if (n - 48 < 10) {
                adv = (s32)n - 48;
            } else if (n - 97 < 26) {
                adv = (s32)n - 87;
            } else if (n - 65 < 26) {
                adv = (s32)n - 55;
            }
            p += 2;
            break;
        }
        case 37:  // '%'
            if (mem_u8(p + 1) == c) {
                u32 at = p;
                p += 2;
                adv = glyph_draw(at, mem_u32(text + 4), x, y, mem_s16(text + 12), flags);
            } else {
                // a name token: the name the 3-char code stands for, drawn glyph by glyph
                u32 bitmap = mem_u32(text + 4);  // sp+52
                s32 pitch = mem_s16(text + 12);  // fp
                s32 id = text_token_name_id(p + 1);
                u32 c1 = mem_u8(p + 1);
                s32 total = 0;  // s3
                s32 bank;
                if (c1 == 0x70 || c1 == 0x50) {  // 'p' / 'P'
                    u32 c3 = mem_u8(p + 3);
                    u32 idx4;
                    if (c3 == 48)  // '0': the slot in 0x8003EFB4
                        idx4 = (u32)mem_s32(0x8003EFB4) << 2;  // s32: ? the text's current slot (not masked)
                    else
                        idx4 = ((c3 - 49) & 3) << 2;
                    bank = mem_s32(0x800A35B8 + idx4);  // s32[4]: each slot's name bank (attire)
                } else {
                    bank = 0;
                }
                s32 nx = x;  // s1
                u32 s = string_get(id, bank);
                if (mem_u8(s) != 0) {
                    do {
                        s32 a = glyph_draw(s, bitmap, nx, y, pitch, flags);
                        u32 lead = mem_u8(s) & 0xF0;
                        u32 len;
                        if (lead == 144)
                            len = 2;
                        else if (lead < 145)
                            len = (lead == 128) ? 2 : 1;
                        else
                            len = (lead == 224 || lead == 240) ? 2 : 1;
                        s += len;
                        if (rtl != 0)
                            nx -= a;
                        else
                            nx += a;
                        total += a;
                    } while (mem_u8(s) != 0);
                }
                adv = total;
                p += 4;
            }
            break;
        case 36: {  // '$'
            u32 n = mem_u8(p + 1);
            if (n == c) {
                adv = glyph_draw(p, mem_u32(text + 4), x, y, mem_s16(text + 12), flags);
                p += 2;
                break;
            }
            u32 bitmap = mem_u32(text + 4);  // t3
            s32 pitch = mem_s16(text + 12);  // t2
            s32 d;
            if (n - 48 < 10)
                d = (s32)n - 48;
            else if (n - 97 < 26)
                d = (s32)n - 87;
            else if (n - 65 < 26)
                d = (s32)n - 55;
            else
                d = 0;
            u32 src = (u32)(d * 192) + 0x80057200;  // the big digits (archive file 15, texts_init)
            if (rtl != 0) {
                // ? 0x80008260: with flag 2 the original steps both the destination (dx--) and the source column
                // (sx--) down while sx < 20, so the loop only ends when sx wraps past 2^31, reading and writing far
                // outside the glyph and bitmap. Not translated (as No Mercy's big_digit_draw).
                VP_UNDECOMPILED("text_render big digit right to left (flag 2): source column counts down without bound");
                adv = 20;
                p += 2;
                break;
            }
            for (s32 row = 0; row < 14; row++, src += 12) {
                s32 off = pitch * (y + row);
                u32 line = bitmap + (u32)(off / 2);
                s32 sx = 0;
                s32 dx = x;
                do {
                    u8 b;
                    if (sx & 1) {
                        b = mem_u8(src + (u32)(sx / 2)) & 0xF;  // odd source column: low nibble
                        if (!(dx & 1))
                            b = (u8)(b << 4);
                    } else {
                        b = mem_u8(src + (u32)(sx / 2)) & 0xF0;  // even source column: high nibble
                        if (dx & 1)
                            b = (u8)(b >> 4);
                    }
                    u32 a = line + (u32)(dx >> 1);
                    mem_w8(a, (u8)(mem_u8(a) | b));
                    dx++;
                    sx++;
                } while (sx < 20);
            }
            adv = 20;
            p += 2;
            break;
        }
        case 64: {  // '@'
            u32 n = mem_u8(p + 1);
            if (n == c) {
                adv = glyph_draw(p, mem_u32(text + 4), x, y, mem_s16(text + 12), flags);
                p += 2;
                break;
            }
            // colour code: jump table 0x8004A8C8 on n - 'B' (0-55), the same for either case
            u8 home = mem_u8(0x8006FD00);
            u8 col;
            switch (n) {
            case 'B': case 'b': col = 13; break;
            case 'C': case 'c': col = 7; break;
            case 'G': case 'g': col = 12; break;
            case 'H': case 'h': col = (home == 15) ? 11 : home; break;
            case 'K': case 'k': col = 1; break;
            case 'O': case 'o': col = 9; break;
            case 'P': case 'p': col = 6; break;
            case 'R': case 'r': col = 10; break;
            case 'W': case 'w': col = 15; break;
            case 'Y': case 'y': col = 11; break;
            default: col = home; break;
            }
            mem_w8(0x8006FD01, col);
            p += 2;
            break;
        }
        default: {
            adv = glyph_draw(p, mem_u32(text + 4), x, y, mem_s16(text + 12), flags);
            u32 lead = mem_u8(p) & 0xF0;
            u32 len;
            if (lead == 144)
                len = 2;
            else if (lead < 145)
                len = (lead == 128) ? 2 : 1;
            else
                len = (lead == 224 || lead == 240) ? 2 : 1;
            p += len;
            break;
        }
        }
        if (rtl == 0)
            x += adv;
        else
            x -= adv;
        c = mem_u8(p);
    } while (c != 0 && stop == 0);
}
}  // namespace vpw2
