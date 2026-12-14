// vp_main_unsorted.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_unsorted.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x80003BD4: sets the music master volume: vol < 0 does nothing; otherwise the halfword 0x80056FD4 = vol << 8,
// | 0xFF when non-zero, and the library gets it (func_80023918(2, that as s16)).
void music_master_volume_set(s8 vol) {
    s32 v = vol;
    if (v < 0)
        return;
    v <<= 8;
    mem_w16(0x80056FD4, (u16)v);  // s16: music master volume << 8 (| 0xFF)
    if (v != 0)
        mem_w16(0x80056FD4, (u16)(v | 0xFF));
    func_80023918(2, mem_s16(0x80056FD4));
}

// N64 0x80003C34: sets the current music's volume: (s16)vol clamped to 0..256; when it differs from the word
// 0x8003C8C4 it is stored there and passed to func_80023FB4 with the music handle 0x8003C8C0.
void music_volume_set(s32 vol) {
    s32 v = vol;
    s16 v16 = (s16)vol;
    if (v16 < 0)
        v = 0;
    else if (!(v16 < 257))
        v = 256;
    s32 clamped = (s16)v;
    if (clamped == mem_s32(0x8003C8C4))  // s32: music volume
        return;
    mem_w32(0x8003C8C4, (u32)clamped);
    func_80023FB4(mem_u32(0x8003C8C0), (s16)clamped);  // u32: music handle
}

// N64 0x80003C98: empty.
void nullsub_1(s32 a0) { (void)a0; }

// N64 0x80004228: atan2-style angle of (x, z) in radians: 0 / pi on the z axis (x == 0), else atan(z / x) from an
// 8-term continued fraction (with the reciprocal for |z / x| > 1), turned into pi/2 - a for x >= 0 and
// -(a + pi/2) for x < 0 (or NaN).
// - x == 0 (as a double): 0 when z >= 0, else pi (also for NaN z)
// - t = z / x; |t| > 1: t = 1 / t, sign +1 / -1
// - frac = 0; for k = 8 .. 1: frac = (k * k * t * t) / (2k + 1 + frac) (f32, k stepped down through a double)
// - r = t / (frac + 1) is atan(t) (or atan(1 / t))
f32 atan2f_n64(f32 x, f32 z) {
    if ((f64)x == 0.0) {
        if (0.0 <= (f64)z)
            return 0.0f;
        return 3.14159274f;  // 0x40490FDB
    }
    bool x_nonneg = 0.0 <= (f64)x;  // false for NaN: the x < 0 path
    f32 t = z / x;                  // div.s in the branch delay slot: both paths
    s32 sign = 0;
    if (1.0 < (f64)t) {             // 0x8004A670 / 0x8004A698 (double 1.0)
        sign = 1;
        t = 1.0f / t;
    }
    if ((f64)t < -1.0) {            // 0x8004A678 / 0x8004A6A0 (double -1.0)
        sign = -1;
        t = 1.0f / t;
    }
    f32 k = 8.0f;
    f32 frac = 0.0f;
    for (s32 n = 8; n > 0; n--) {
        f32 num = k * k;
        f32 den = k + k;
        num = num * t;
        f64 kd = (f64)k - 1.0;
        den = den + 1.0f;
        num = num * t;
        den = den + frac;
        k = (f32)kd;
        frac = num / den;
    }
    f32 r = t / (frac + 1.0f);
    if (x_nonneg) {
        f32 a;
        if (sign > 0)
            a = (f32)(1.5707963267948966 - (f64)r);   // 0x8004A680
        else if (sign == 0)
            a = r;
        else
            a = (f32)(-1.5707963267948966 - (f64)r);  // 0x8004A688
        return (f32)(1.5707963267948966 - (f64)a);    // 0x8004A690
    }
    f32 a;
    if (sign > 0)
        a = (f32)(1.5707963267948966 - (f64)r);       // 0x8004A6A8
    else if (sign == 0)
        a = r;
    else
        a = (f32)(-1.5707963267948966 - (f64)r);      // 0x8004A6B0
    return (f32)(-((f64)a + 1.5707963267948966));     // 0x8004A6B8
}

// N64 0x800078DC: measures a text record's string (text_create): walks the chars, keeping the widest line, and sets
// the record's height (+14), drawn width (+16), pitch (+12) and bitmap size (+8).
// No Mercy: text_measure (0x80008E9C), by function (the group file pairs none). Different: the big line height (24)
// and the big glyph widths need the big font loaded (*0x8003EFB8 != 0) as well as flag 0x8000, and the italic
// (flag 8) widening is +16 only on that same condition; glyph widths and name-token widths are inline here.
// - Line height 24 (flag 0x8000 with the big font loaded) else 14; the height starts at one line.
// - '\n': flag 1 stops; else a new line (width 0, height + line height). "##" / "%%" / "$$" / "@@" a literal glyph
//   (2 bytes); "#d" a gap of base-36 d pixels; "$d" a big digit, 20; "%abc" a name token (text_token_width, 4 bytes);
//   "@c" a colour code (no width); any other char its glyph width, 1 or 2 bytes by its lead nibble.
// - Glyph width: big set 24 fixed (flag 4), else glyph bytes [0] / [1] first / last column, last - first + 1 (6 when
//   no glyph or last < first); small set 14 fixed, else glyph byte [1]'s nibbles, high first (4 when none / reversed).
// - Height + 1 and widest + 1, each plus twice the margin 0x8006FD04; flag 8 adds 16 (big) or 8 to the width.
// - Pitch = (width + 17) & ~15; size = pitch * height >> 1.
void text_measure(u32 text, u32 flags) {
    u32 s = mem_u32(text + 0);
    s32 max_w = 0;   // fp
    s32 line_w = 0;  // s1
    s32 stop = 0;    // s7
    s32 line_h, h;   // sp+20, s6
    if ((flags & 0x8000) && mem_u32(0x8003EFB8) != 0) {  // u32: the big-font buffer (texts_init), 0 none
        line_h = 24;
        h = 24;
    } else {
        line_h = 14;
        h = 14;
    }
    u32 c = mem_u8(s);
    while (c != 0 && stop == 0) {
        s32 glyph = 0;  // 1: a literal glyph (2 bytes), 2: a plain char (1 or 2 bytes)
        switch (c) {
        case 10:  // '\n'
            if (flags & 1) {
                stop = 1;
            } else {
                line_w = 0;
                s += 1;
                h += line_h;
            }
            break;
        case 35: {  // '#': "##" literal, else a gap of base-36 pixels
            u32 n = mem_u8(s + 1);
            if (n == c) {
                glyph = 1;
                break;
            }
            s32 d;
            if (n - 48 < 10)
                d = (s32)n - 48;
            else if (n - 97 < 26)
                d = (s32)n - 87;
            else if (n - 65 < 26)
                d = (s32)n - 55;
            else
                d = 0;
            line_w += d;
            s += 2;
            break;
        }
        case 37:  // '%': "%%" literal, else a 3-char name token
            if (mem_u8(s + 1) == c) {
                glyph = 1;
            } else {
                line_w += text_token_width(s + 1, flags);
                s += 4;
            }
            break;
        case 36:  // '$': "$$" literal, else a big digit (20 wide)
            if (mem_u8(s + 1) == c) {
                glyph = 1;
            } else {
                line_w += 20;
                s += 2;
            }
            break;
        case 64:  // '@': "@@" literal, else a colour code (no width)
            if (mem_u8(s + 1) != c)
                s += 2;
            else
                glyph = 1;
            break;
        default:
            glyph = 2;
            break;
        }
        if (glyph != 0) {
            s32 w;
            if ((flags & 0x8000) && mem_u32(0x8003EFB8) != 0) {
                if (flags & 4) {
                    w = 24;
                } else {
                    u32 g = glyph_get(s, flags);
                    if (g == 0) {
                        w = 6;
                    } else {
                        s32 first = mem_u8(g + 0);
                        s32 last = mem_u8(g + 1);
                        w = (last < first) ? 6 : last - first + 1;
                    }
                }
            } else {
                if (flags & 4) {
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
            line_w += w;
            if (glyph == 1) {
                s += 2;
            } else {
                u32 lead = mem_u8(s) & 0xF0;
                u32 len;
                if (lead == 144)
                    len = 2;
                else if (lead < 145)
                    len = (lead == 128) ? 2 : 1;
                else
                    len = (lead == 224 || lead == 240) ? 2 : 1;
                s += len;
            }
        }
        if (max_w < line_w)
            max_w = line_w;
        c = mem_u8(s);
    }
    s32 extra = mem_s32(0x8006FD04) << 1;  // s32: the text margin (No Mercy A_MARGIN), both sides
    mem_w16(text + 14, (u16)(h + 1));
    u32 rows = mem_u16(text + 14);
    u32 w = (u32)(max_w + 1);
    mem_w16(text + 16, (u16)w);
    w += (u32)extra;
    rows += (u32)extra;
    mem_w16(text + 16, (u16)w);
    mem_w16(text + 14, (u16)rows);
    if (flags & 8) {
        s32 iw = mem_s16(text + 16);
        if ((flags & 0x8000) && mem_u32(0x8003EFB8) != 0)
            mem_w16(text + 16, (u16)(iw + 16));
        else
            mem_w16(text + 16, (u16)(iw + 8));
    }
    u32 pitch = ((u32)mem_u16(text + 16) + 17u) & 0xFFFFFFF0u;
    s32 r = mem_s16(text + 14);
    mem_w16(text + 12, (u16)pitch);
    mem_w32(text + 8, (u32)(((s32)(s16)pitch * r) >> 1));  // mult (lo), sra 1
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

// N64 0x8000ACB4: a 62-byte record for id `id`, variant `variant & 3` (4 records per index): the index is
// id - 3214 for ids 0xD00-0xDFF, else the position (0-114) of id in a table of 115 pointers at 0x8003FAB0 whose
// targets start with that id as a u16 (0 when not found). Indices 115-130 come from the extra block pointed to by
// 0x8003FD94 (index - 115) when it is loaded; indices 1-114 from the block pointed to by 0x8003FD8C; anything else
// (or a block not loaded) gets the default record at 0x8006FD10.
u32 attire_get(s32 id, s32 variant) {
    s32 index;
    if ((id & 0xF00) == 0xD00) {
        index = id - 3214;
    } else {
        index = 0;
        for (s32 i = 0; i < 115; i++) {
            // u32[115] at 0x8003FAB0: pointers to records led by their id (u16)
            if ((u32)mem_u16(mem_u32(0x8003FAB0 + 4u * (u32)i)) == (u32)id) {
                index = i;
                break;
            }
        }
    }
    if ((u32)(index - 115) < 16) {
        u32 extra = mem_u32(0x8003FD94);  // block for indices 115-130 (pointer, 0 = not loaded)
        if (extra != 0)
            return extra + (u32)(((index - 115) * 4 + (variant & 3)) * 62);
    }
    u32 table = mem_u32(0x8003FD8C);  // block for indices 1-114 (pointer, 0 = not loaded)
    if (table == 0 || !((u32)(index - 1) < 114))
        return 0x8006FD10;  // default 62-byte record
    return table + (u32)((index * 4 + (variant & 3)) * 62);
}

// N64 0x8000ADEC: the 192-byte record for id `id`, indexed as attire_get does (id - 3214 for ids 0xD00-0xDFF,
// else the position in the 115 pointers at 0x8003FAB0, 0 when not found): indices 115-130 from the block pointed to
// by 0x8003FD98 when it is loaded, indices 1-114 from the block pointed to by 0x8003FD90, else the default record at
// 0x8006FD50.
u32 profile_record_get(s32 id) {
    s32 index;
    if ((id & 0xF00) == 0xD00) {
        index = id - 3214;
    } else {
        index = 0;
        for (s32 i = 0; i < 115; i++) {
            if ((u32)mem_u16(mem_u32(0x8003FAB0 + 4u * (u32)i)) == (u32)id) {
                index = i;
                break;
            }
        }
    }
    if ((u32)(index - 115) < 16) {
        u32 extra = mem_u32(0x8003FD98);  // block for indices 115-130 (pointer, 0 = not loaded)
        if (extra != 0)
            return extra + (u32)(index * 192 - 22080);  // (index - 115) x 192
    }
    u32 table = mem_u32(0x8003FD90);  // block for indices 1-114 (pointer, 0 = not loaded)
    if (table == 0 || !((u32)(index - 1) < 114))
        return 0x8006FD50;  // default 192-byte record
    return table + (u32)(index * 192);
}

// N64 0x8000C824: releases the two cached files a part holds (+32 and +36): each is looked up by its data pointer in
// the file cache list (head 0x8003FDB4; 12-byte records: +0 next, +4 data, +8 id, +10 use count), its use count
// goes down by one, and at 0 the record is unlinked and the data and the record are freed (the record's data
// pointer cleared first). The part's pointer is cleared in every case (found or not).
void texture_release_shared(u32 part) {
    for (u32 off = 32; off <= 36; off += 4) {
        u32 data = mem_u32(part + off);
        if (data == 0)
            continue;
        u32 prev = 0;
        u32 rec = mem_u32(0x8003FDB4);  // head of the file cache list (No Mercy's A_FILE_CACHE)
        while (rec != 0) {
            if (mem_u32(rec + 4) == data)
                break;
            prev = rec;
            rec = mem_u32(rec + 0);
        }
        if (rec != 0) {
            u16 uses = (u16)(mem_u16(rec + 10) - 1);
            mem_w16(rec + 10, uses);
            if (uses == 0) {
                if (prev == 0)
                    mem_w32(0x8003FDB4, mem_u32(rec + 0));  // first record: the list head
                else
                    mem_w32(prev + 0, mem_u32(rec + 0));
                heap_free(mem_u32(rec + 4));
                mem_w32(rec + 4, 0);
                heap_free(rec);
            }
        }
        mem_w32(part + off, 0);
    }
}

// N64 0x800118C0: the event list of animation `anim` (36-byte animation records from the table pointed to by
// 0x800707C4, indexed by anim - 6800): the record's +20.
u32 anim_events_ptr(s32 anim) {
    // animation records (No Mercy's A_ANIM_RECORDS); 0xFFFC43C0 = - 36 x 6800
    return mem_u32(0x800707C4) + ((u32)((s32)(s16)anim * 36) + 0xFFFC43C0u) + 20;
}

// N64 0x800140FC: restores the texture of slot `slot`'s render part 20 (the part record's image word +32, at
// 0x800A0B70 + 1300 x slot) from the slot's saved copy (word 0x80079F08 + 8 x slot): 2056 bytes (the 8-byte header
// and 2048 bytes of texels), when the slot's flag byte 0x8009D5D5[slot] is set.
void face_texture_restore(s16 slot) {
    if (mem_s8(0x8009D5D5 + slot) != 0)  // s8[4]: ? set when the slot has a saved texture (No Mercy A_SLOT_10D9)
        mem_copy(mem_u32(0x80079F08 + 8 * slot),        // u32 (stride 8): the slot's saved texture copy
                 mem_u32(0x800A0B70 + 1300 * slot),     // part record 20's image pointer (+32)
                 2056);
}

// N64 0x80014168: loads texture `tex` with palette `pal` into the sprite record `sprite` (texture_load), then, for
// a palette other than 0, keeps a private copy of the palette file in the per-node buffer of render node `node`
// of slot `slot` (word 0x8007F438 + 100 x slot + 4 x node, freed first if set) and its colour count (the file size
// / 2) in the halfword 0x8007F5C8 + 50 x slot + 2 x node.
// - The buffer is heap_alloc'd at file_lookup's unpacked size, at least 32 bytes, and filled with file_read.
// - `node` is the fifth argument (the caller's stack word +16).
void part_texture_load(u32 sprite, s16 tex, s16 pal, s16 slot, s16 node) {
    texture_load(sprite, tex, pal);
    if (pal == 0)
        return;
    u32 info[4];  // file_lookup's record (sp+16; info[2] the unpacked size)
    u32 rd[4];    // file_read's record (sp+32)
    file_lookup(info, (u16)pal);
    u32 buf_word = 0x8007F438 + 100 * slot + 4 * node;  // u32[4][25]: per render node, the palette copy
    if (mem_u32(buf_word) != 0) {
        heap_free(mem_u32(buf_word));
        mem_w32(buf_word, 0);
    }
    u32 size = info[2];
    if (size < 32)  // sltiu: unsigned
        size = 32;
    u32 buf = heap_alloc(size);
    mem_w32(buf_word, buf);
    file_read(rd, (u16)pal, buf);
    mem_w16(0x8007F5C8 + 50 * slot + 2 * node, (u16)(size >> 1));  // u16[4][25]: the copy's colour count
}

// N64 0x80014284: stamps a mark into a render part's texture: `part` is the part record (+32 the texture: byte 0
// width, byte 1 height, u16 +2 the format word, texels from +8; +36 the palette), `mask` 64 words of 32 bits (a
// clear bit marks a texel), `colour` the colour the marked texels get.
// - Format word 256 (8-bit texels): palette entry 255 = colour; each clear mask bit (row r 0-63, bit b 0-31 from
//   the top) writes texel byte 255 at r x 32 + b.
// - Otherwise (4-bit texels): palette entry 15 = colour; marked texels get nibble 15:
//   - width x height < 2049: row r 0-63 at r x 16, bit b in byte b / 2 (even b the high nibble);
//   - width < 65: the mask's rows 0-63 go to texture rows (r ^ 1) and 127 - r, each mirrored (byte 15 - b / 2 of
//     the row), always the high nibble for even b and the low nibble for odd b in both;
//   - else: mask rows in pairs (row 2 t + h, t 0-31, h 0-1): bytes (4 t + h) x 16 + b / 2 and its mirror
//     (3 + 4 t - h) x 16 + 15 - b / 2, opposite nibbles (even b: high in the first, low in the mirror).
// - Then, while palettes are turned grey (A_TLUT_GREYSCALE == 1), the one palette entry written is greyed.
void texture_stamp_mask(u32 part, u32 mask, u16 colour) {
    u32 tex = mem_u32(part + 32);
    u32 texels = tex + 8;
    s32 entry;  // the palette entry written (s1)
    if (mem_u16(tex + 2) == 256) {
        entry = 255;
        mem_w16(mem_u32(part + 36) + 510, colour);
        for (u32 row = 0; row < 64; row++) {
            u32 bit = 0x80000000u;
            for (u32 b = 0; b < 32; b++) {
                if ((mem_u32(mask) & bit) == 0)
                    mem_w8(texels + row * 32 + b, 255);
                bit >>= 1;
            }
            mask += 4;
        }
    } else {
        mem_w16(mem_u32(part + 36) + 30, colour);
        u32 width = mem_u8(tex + 0);
        u32 height = mem_u8(tex + 1);
        entry = 15;
        if ((s32)(width * height) >= 2049) {
            if (width >= 65) {
                u32 t7 = 3;  // 3 + 4 x pair: the mirror row base (t6)
                for (u32 pair = 0; pair < 32; pair++) {
                    for (u32 half = 0; half < 2; half++) {
                        u32 bit = 0x80000000u;
                        u32 word = mask + (pair * 2 + half) * 4;
                        u32 fwd = (pair * 4 + half) << 4;
                        u32 mir = ((t7 - half) << 4) + 15;
                        for (u32 b = 0; b < 32; b++) {
                            if ((mem_u32(word) & bit) == 0) {
                                u32 byte = b >> 1;
                                u32 p = texels + fwd + byte;
                                u32 q = texels + mir - byte;
                                if ((b & 1) == 0) {
                                    mem_w8(p, mem_u8(p) | 0xF0);
                                    mem_w8(q, mem_u8(q) | 0x0F);
                                } else {
                                    mem_w8(p, mem_u8(p) | 0x0F);
                                    mem_w8(q, mem_u8(q) | 0xF0);
                                }
                            }
                            bit >>= 1;
                        }
                    }
                    t7 += 4;
                }
            } else {
                for (u32 row = 0; row < 64; row++) {
                    u32 bit = 0x80000000u;
                    u32 a = ((row ^ 1) << 4) + 15;
                    u32 m = ((127 - row) << 4) + 15;
                    for (u32 b = 0; b < 32; b++) {
                        if ((mem_u32(mask) & bit) == 0) {
                            u32 byte = b >> 1;
                            u32 p = texels + a - byte;
                            u32 q = texels + m - byte;
                            if ((b & 1) == 0) {
                                mem_w8(p, mem_u8(p) | 0xF0);
                                mem_w8(q, mem_u8(q) | 0xF0);
                            } else {
                                mem_w8(p, mem_u8(p) | 0x0F);
                                mem_w8(q, mem_u8(q) | 0x0F);
                            }
                        }
                        bit >>= 1;
                    }
                    mask += 4;
                }
            }
        } else {
            for (u32 row = 0; row < 64; row++) {
                u32 bit = 0x80000000u;
                for (u32 b = 0; b < 32; b++) {
                    if ((mem_u32(mask) & bit) == 0) {
                        u32 p = texels + (row << 4) + (b >> 1);
                        if ((b & 1) == 0)
                            mem_w8(p, mem_u8(p) | 0xF0);
                        else
                            mem_w8(p, mem_u8(p) | 0x0F);
                    }
                    bit >>= 1;
                }
                mask += 4;
            }
        }
    }
    if (mem_u16(A_TLUT_GREYSCALE) == 1)
        tlut_greyscale(mem_u32(part + 36) + (u32)(entry * 2), 1);
}

// N64 0x80014594: with the match rule bit 0x800 (blood on), stamps the blood marks (colour 0xF801) into slot
// `slot`'s textures: part 20 with the mask 0x8003FFB0, part 4 with 0x800400B0, and part 3 with 0x800402B0 when that
// part's texture is 63 wide (byte 0), else 0x800401B0.
void blood_stamp_apply(s16 slot) {
    if ((g_match_rules & 0x800) == 0)
        return;
    u32 off = 1300 * slot;  // the slot's 25 part records of 52 bytes
    texture_stamp_mask(0x800A0B50 + off, 0x8003FFB0, 0xF801);  // part 20
    texture_stamp_mask(0x800A0810 + off, 0x800400B0, 0xF801);  // part 4
    if (mem_u8(mem_u32(0x800A07FC + off)) == 63)          // part 3's texture width
        texture_stamp_mask(0x800A07DC + off, 0x800402B0, 0xF801);
    else
        texture_stamp_mask(0x800A07DC + off, 0x800401B0, 0xF801);
}

// N64 0x80014658: the same three stamps as blood_stamp_apply (parts 20, 4 and 3 of slot `slot`), unconditionally, in
// the colour of texture class `tex_class` (u16 0x8009D5E0[tex_class]).
void texture_stamp_by_class(s16 slot, s16 tex_class) {
    u32 off = 1300 * slot;
    u16 colour = mem_u16(0x8009D5E0 + 2 * tex_class);  // u16[]: ? a colour per class
    texture_stamp_mask(0x800A0B50 + off, 0x8003FFB0, colour);
    texture_stamp_mask(0x800A0810 + off, 0x800400B0, colour);
    if (mem_u8(mem_u32(0x800A07FC + off)) == 63)
        texture_stamp_mask(0x800A07DC + off, 0x800402B0, colour);
    else
        texture_stamp_mask(0x800A07DC + off, 0x800401B0, colour);
}

// N64 0x80015A78: asks for slot `slot`'s model to be (re)loaded as roster `roster`, costume `costume` & 3, when no
// load is running (step byte 0x8007F698[slot] < 0) and either differs from the current costume (0x80079EBC) / name
// (0x8007F690): stores them, sets the load step to 0, and hides the slot's nodes (wrestler_nodes_mode_set with node
// 1's draw byte | 0x80). Returns 1 while a load is running (step >= 0), else 0.
s32 wrestler_model_set_costume(s16 slot, s16 roster, s32 costume) {
    u32 step = 0x8007F698 + slot;  // s8[4]: model load step, -1 loaded
    if (mem_s8(step) < 0) {
        u32 cost = 0x80079EBC + 2 * slot;  // s16[4]: the costume
        u32 name = 0x8007F690 + 2 * slot;  // s16[4]: the model name
        s32 c = costume & 3;
        if (c != mem_s16(cost) || roster != mem_s16(name)) {
            mem_w16(cost, (u16)c);
            mem_w16(name, (u16)roster);
            mem_w8(step, 0);
            wrestler_nodes_mode_set(slot, (u8)(mem_u8(A_MODEL_NODES + 5500 * slot + 244) | 0x80));
        }
    }
    return mem_s8(step) >= 0 ? 1 : 0;
}

// N64 0x8001600C: stops the sound handle kept at 0x80040878 (func_80023EA8 with 30) and clears it, if set. The
// argument is not read.
void crowd_loop_stop(s32 a0) {
    (void)a0;
    u32 handle = mem_u32(0x80040878);  // u32: ? a playing music / sound handle
    if (handle != 0) {
        func_80023EA8(handle, 30);
        mem_w32(0x80040878, 0);
    }
}

// N64 0x8001606C: plays animation sound `id` for slot `slot`, its volume falling off with the camera's distance.
// - id < 256: the sound is `id`.
// - id >= 256: e = id - 256. If the rumble table byte 0x8004054B[e] is set and the slot's byte 0x8009B0CC is set,
//   rumble_pattern_set on the slot's pad (A_SLOT_PAD_IN - 1) with the table's three bytes.
//   - On the ground (model y < 90) and away from the ring centre (|x| or |z| >= 280): e 6 or 13 becomes 0, e 24-29
//     becomes 8 (24-27) or 9 (28, 29). Otherwise e 24-29 starts ring_bounce_start(e - 24).
//   - e 45-63: crowd_sfx_play(e) and e becomes 0.
//   - The sound is the table entry u16 0x80040438[e]; for e 33 / 34 none (-1) while that sound's last handle is
//     still playing.
// - Volume = (1 - (distance - 500) x 0.0004) x 80 + 48, at most 128, from the camera eye's ground distance to the
//   model (x difference, z sum); sounds 0-226 play with pan 128, the handle kept in 0x8007F6A0[sound]. Sound 33
//   also plays 217 when the slot's spirit (0x800A3178) is below 20; sound 35 also plays 215.
void sfx_play_slot(s16 slot, s16 id) {
    s32 ev = id;    // s0
    s32 sound;      // s3
    if (id < 256) {
        sound = id;
    } else {
        ev = id - 256;
        u8 rumble = mem_u8(0x8004054B + (s16)ev);  // u8[]: rumble kind per event (0 none)
        if (rumble != 0 && mem_u8(0x8009B0CC + slot) != 0) {  // u8[4]: ? rumble enabled for the slot
            rumble_pattern_set((s8)(mem_s32(A_SLOT_PAD_IN + 4 * slot) - 1),
                          mem_s8(0x80040544 + rumble), mem_s8(0x80040534 + rumble), mem_s8(0x8004053C + rumble));
        }
        u32 model = 2480 * (u32)(s32)slot;
        bool bounce = true;  // take the ring_bounce_start test (L80016228)
        if ((f64)mem_f32(A_MODEL_TRANS_Y + model) < 90.0) {
            f32 mx = mem_f32(0x8009D6F0 + model);  // g_models + 0xD0: model x
            f32 mz = mem_f32(0x8009D6F8 + model);  // g_models + 0xD8: model z
            bool centre = false;
            if ((f64)absf_b(mx) < 280.0)
                centre = (f64)absf_b(mz) < 280.0;
            if (!centre) {
                bounce = false;
                s16 e = (s16)ev;
                if (e == 6 || e == 13)
                    ev = 0;
                else if ((u16)(ev - 24) < 6)
                    ev = (e >= 28) ? 9 : 8;
            }
        }
        if (bounce) {
            u16 b = (u16)(ev - 24);
            if (b < 6)
                ring_bounce_start(b);
        }
        if ((u16)(ev - 45) < 19) {
            crowd_sfx_play((s16)ev);
            ev = 0;
        }
        sound = mem_u16(0x80040438 + 2 * (s16)ev);  // u16[]: sound per event
        if ((u16)(ev - 33) < 2) {
            if ((s16)sfx_is_playing(mem_u32(0x8007F6A0 + 4 * (s16)sound)) == 1)
                sound = -1;
        }
    }
    s32 snd = (s16)sound;  // s1
    if (snd < 0)
        return;
    f32 ex, ey, ez;
    camera_eye_get(&ex, &ey, &ez);
    u32 model = 2480 * (u32)(s32)slot;
    f32 dx = ex - mem_f32(0x8009D6F0 + model);
    f32 dz = ez + mem_f32(0x8009D6F8 + model);  // add.s: the sum, as the asm
    f32 dist = sqrtf_n64(dx * dx + dz * dz);
    s32 vol = (s32)((1.0 - ((f64)dist - 500.0) * 0.0004) * 80.0) + 48;  // trunc.w.d
    if ((s16)vol >= 129)
        vol = 128;
    if (snd >= 227)
        return;
    s32 v = (s16)vol;
    mem_w32(0x8007F6A0 + 4 * snd, sfx_start_ex(snd, v, 128, 0, -1));  // u32[227]: last handle per sound
    if (snd == 33) {
        if (mem_s8(0x800A3178 + slot) < 20) {  // the spirit shown
            sound = 217;
            mem_w32(0x8007FA04, sfx_start_ex(217, v, 128, 0, -1));  // u32: ? the handle of sound 217
        }
    }
    if ((s16)sound == 35)
        mem_w32(0x8007F9FC, sfx_start_ex(215, (s16)vol, 128, 0, -1));  // u32: ? the handle of sound 215
}

// N64 0x80016478: a voice id for slot `slot`'s wrestler from profile_voice_ids of its roster name (0x8007F430): kind 0
// the low byte (0 when >= 63), else the high byte + 63 (0 when the byte is 0 or >= 63).
s16 wrestler_voice_id(s16 slot, s16 kind) {
    u32 pair = profile_voice_ids(mem_s16(0x8007F430 + 2 * slot));  // s16[4]: roster name id
    u32 v;
    if (kind == 0) {
        v = pair & 0xFF;
        if (v >= 63)
            v = 0;
    } else {
        v = (pair >> 8) & 0xFF;
        if (v >= 63)
            v = 0;
        else if (v != 0)
            v += 63;
    }
    return (s16)v;
}

// N64 0x800164FC: the music player, called with the wanted track (0-31; level's low byte 0 means silence = track
// 0) and the fade-out frames (at least 2). A simpler form of No Mercy's music_update (0x80017C64): no voice sets or
// cross-fades. The callers re-send the wanted track every frame, so the fade wait below resumes on later calls.
// - The fade counter (s16 0x80040892) counts down to -1 first.
// - Tracks 32+ return at once (without the timer step below).
// - The track already playing (s16 0x80040890) does nothing more.
// - Music still playing: track = -1, fade counter = 15, music_stop(fade).
// - Else track = the wanted one; by its bank entry (s16 0x800403B0[track]): negative nothing; below 844 started as a
//   music effect (music_effect_start_ex(entry, volume 0x800403F8[track], 128, 0, -1)); 844+ a file: while the fade
//   counter runs, track = 0 (retried next call); else the file is read to the stream buffer 0x80070820 (kept in
//   0x80079EA0), started as a song and its volume set (0x800403F8[track], -1 = the music volume option's).
// - Last, the s32 0x8004087C (the crowd sample-45 wait, crowd_sfx_play) counts down to -1.
void music_update(s32 track, s32 fade, s32 level) {
    s16 fading = mem_s16(0x80040892);  // s16: frames left of the old music's fade-out (No Mercy MUSIC_FADE)
    if (fading >= 0)
        mem_w16(0x80040892, (u16)(fading - 1));
    if ((u16)track >= 32)
        return;
    u32 trk = (u32)track & (u32)-(s32)(((u32)level << 24) != 0);  // s2: track, or 0 when level's low byte is 0
    s32 fade_v = fade;                                             // s1
    if ((s16)fade < 2)
        fade_v = 2;
    s32 tr = (s16)trk;  // s0
    if (tr != mem_s16(0x80040890)) {  // s16: the track playing (No Mercy MUSIC_TRACK)
        if ((s16)music_is_playing() != 0) {
            mem_w16(0x80040890, 0xFFFF);
            mem_w16(0x80040892, 15);
            music_stop((s16)fade_v);
        } else {
            u32 entry_addr = 0x800403B0 + 2u * (u32)tr;  // s16[32]: per track, a music effect (< 844) or a file id
            s32 entry = mem_s16(entry_addr);
            mem_w16(0x80040890, (u16)trk);
            if (entry >= 0) {
                if (entry < 844) {
                    // s16[32] 0x800403F8: per track volume
                    music_effect_start_ex(entry, mem_s16(0x800403F8 + 2u * (u32)tr), 128, 0, -1);
                } else if (mem_s16(0x80040892) >= 0) {
                    mem_w16(0x80040890, 0);  // fade still running: retried on a later call
                } else {
                    const u32 stream = (0x8007082Fu >> 4) << 4;  // 0x80070820: the music file buffer, 16-aligned
                    mem_w32(0x80079EA0, stream);                  // u32: the stream buffer (No Mercy MUSIC_STREAM)
                    u32 info[4];                                  // sp+40
                    file_read(info, mem_u16(entry_addr), stream);
                    music_song_start(mem_u32(0x80079EA0));
                    s32 vol = mem_s16(0x800403F8 + 2u * (u32)tr);
                    u16 v;
                    if (vol != -1)
                        v = mem_u16(0x800403F8 + 2u * (u32)tr);
                    else
                        // u16[4] 0x800403F0: volume per music volume option; u8 0x800A4058: the option
                        v = mem_u16(0x800403F0 + 2u * (u32)mem_u8(0x800A4058));
                    music_volume_set((s16)v);
                }
            }
        }
    }
    s32 timer = mem_s32(0x8004087C);  // s32: crowd sample-45 wait (No Mercy MUSIC_TIMER / A_CROWD70_WAIT)
    if (timer >= 0)
        mem_w32(0x8004087C, (u32)(timer - 1));
}

// N64 0x80016B54: loads the first extra sound bank once (s16 0x80040882 0 -> 1; nothing if already loaded): the
// pointer bank ROM 0x01E487B0-0x01E49FB0 (0x1800 bytes) into a heap buffer kept at 0x8007FA40, the effect bank ROM
// 0x01E47EF0-0x01E487B0 (0x8C0 bytes) into one kept at 0x8007FA3C; then the music library's effect bank init, the
// pointer bank init (wave bank at ROM 0x01E49FB0) and the link of the effect bank to its pointer bank.
// No heap_alloc result is checked.
void sfx_bank1_load() {
    if (mem_s16(0x80040882) != 0)  // s16: bank 1 loaded
        return;
    u32 len = 0x01E49FB0u - 0x01E487B0u;
    u32 buf = heap_alloc(len);
    mem_w32(0x8007FA40, buf);  // u32: bank 1 pointer bank
    rom_dma(0x01E487B0, buf, (s32)len);
    len = 0x01E487B0u - 0x01E47EF0u;
    buf = heap_alloc(len);
    mem_w32(0x8007FA3C, buf);  // u32: bank 1 effect bank
    rom_dma(0x01E47EF0, buf, (s32)len);
    func_800243D0(mem_u32(0x8007FA3C));
    func_80024208(mem_u32(0x8007FA40), 0x01E49FB0);
    func_80024480(mem_u32(0x8007FA3C), mem_u32(0x8007FA40));
    mem_w16(0x80040882, 1);
}

// N64 0x80016C2C: frees the first extra sound bank (s16 0x80040882 1 -> 0; nothing unless it is 1): stops its
// sound (sfx_bank1_play(0x6000)), frees both buffers and clears their words.
void sfx_bank1_free() {
    if (mem_s16(0x80040882) != 1)
        return;
    sfx_bank1_play(0x6000);
    heap_free(mem_u32(0x8007FA40));
    mem_w32(0x8007FA40, 0);
    heap_free(mem_u32(0x8007FA3C));
    mem_w32(0x8007FA3C, 0);
    mem_w16(0x80040882, 0);
}

// N64 0x80016C88: plays sound `id` (0-35) from the first extra sound bank, one at a time; returns the id playing
// (s16 0x800408A0, -1 none). Only while the bank is loaded (0x80040882 == 1).
// - A finished sound clears the id (-1) and the handle (0x8004089C).
// - id -1: nothing more.
// - id & 0x4000: the id becomes -1 (a stop request), else id &= 0x9FFF; with 0x2000 or 0x4000 set and the id not the
//   one playing, the playing one is stopped (func_80023EA8(handle, 0)) and cleared.
// - Nothing playing and the id below 36: id kept, the bank selected (func_80024468) and the effect started
//   (func_80023C44(id, 255, 128, 0, -1)); its handle kept.
s16 sfx_bank1_play(s16 id) {
    s32 n = id;  // s0
    if (mem_s16(0x80040882) == 1) {
        if (mem_s16(0x800408A0) != -1) {  // s16: the bank-1 sound playing
            if (func_80023F5C(mem_u32(0x8004089C)) == 0) {  // u32: its handle
                mem_w16(0x800408A0, 0xFFFF);
                mem_w32(0x8004089C, 0);
            }
        }
        if ((s16)n != -1) {
            u32 flags = (u32)n & 0x6000;
            if (n & 0x4000)
                n = -1;
            else
                n = (s32)((u32)n & 0x9FFF);
            if (flags != 0 && (s16)n != mem_s16(0x800408A0)) {
                func_80023EA8(mem_u32(0x8004089C), 0);
                mem_w16(0x800408A0, 0xFFFF);
                mem_w32(0x8004089C, 0);
            }
            s32 playing = mem_s16(0x800408A0);  // s1
            if (playing == -1 && (u16)n < 36) {
                u32 bank = mem_u32(0x8007FA3C);
                mem_w16(0x800408A0, (u16)n);
                func_80024468(bank);
                mem_w32(0x8004089C, func_80023C44((s16)n, 255, 128, 0, (s16)playing));
            }
        }
    }
    return mem_s16(0x800408A0);
}

// N64 0x80016DC4: loads the second and third extra sound banks once (s16 0x80040884 0 -> 1); returns 0x80040884.
// - Four heap buffers: pointer bank A (ROM 0x01E90700-0x01E930D0, 0x29D0 bytes) at 0x8007FA48, effect bank A
//   (0x01E90030-0x01E90700, 0x6D0) at 0x8007FA44, pointer bank B (0x01EDCAE0-0x01EDF4B0, 0x29D0) at 0x8007FA50,
//   effect bank B (0x01EDC410-0x01EDCAE0, 0x6D0) at 0x8007FA4C.
// - All four allocated: each read from ROM. Else voice_banks_free frees what was allocated (0x80040884 back to 0).
// - Still loaded: for A then B, the effect bank init, the pointer bank init (wave bank at ROM 0x01E930D0 /
//   0x01EDF4B0) and the link of the effect bank to its pointer bank.
s16 voice_banks_load() {
    if (mem_s16(0x80040884) != 0)  // s16: banks 2 / 3 loaded
        return mem_s16(0x80040884);
    const u32 rom_pa = 0x01E90700, len_pa = 0x01E930D0u - 0x01E90700u;  // s7, s3
    mem_w16(0x80040884, 1);
    mem_w32(0x8007FA48, heap_alloc(len_pa));  // u32: pointer bank A
    const u32 rom_fa = 0x01E90030, len_fa = 0x01E90700u - 0x01E90030u;  // s6, s2
    mem_w32(0x8007FA44, heap_alloc(len_fa));  // u32: effect bank A
    const u32 rom_pb = 0x01EDCAE0, len_pb = 0x01EDF4B0u - 0x01EDCAE0u;  // s5, s1
    mem_w32(0x8007FA50, heap_alloc(len_pb));  // u32: pointer bank B
    const u32 rom_fb = 0x01EDC410, len_fb = 0x01EDCAE0u - 0x01EDC410u;  // s4, s0
    u32 fb = heap_alloc(len_fb);
    mem_w32(0x8007FA4C, fb);  // u32: effect bank B
    u32 pa = mem_u32(0x8007FA48);
    if (pa != 0 && mem_u32(0x8007FA44) != 0 && mem_u32(0x8007FA50) != 0 && fb != 0) {
        rom_dma(rom_pa, pa, (s32)len_pa);
        rom_dma(rom_fa, mem_u32(0x8007FA44), (s32)len_fa);
        rom_dma(rom_pb, mem_u32(0x8007FA50), (s32)len_pb);
        rom_dma(rom_fb, mem_u32(0x8007FA4C), (s32)len_fb);
    } else {
        voice_banks_free();
    }
    if (mem_s16(0x80040884) == 0)
        return 0;
    func_800243D0(mem_u32(0x8007FA44));
    func_80024208(mem_u32(0x8007FA48), 0x01E930D0);
    func_80024480(mem_u32(0x8007FA44), mem_u32(0x8007FA48));
    func_800243D0(mem_u32(0x8007FA4C));
    func_80024208(mem_u32(0x8007FA50), 0x01EDF4B0);
    func_80024480(mem_u32(0x8007FA4C), mem_u32(0x8007FA50));
    return mem_s16(0x80040884);
}

// N64 0x80016FCC: frees the second and third extra sound banks (s16 0x80040884 -> 0; nothing while it is 0): stops
// their sound (voice_play(0x6000)), then frees each of the four buffers that is set (0x8007FA48, 0x8007FA44,
// 0x8007FA50, 0x8007FA4C) and clears its word.
void voice_banks_free() {
    if (mem_s16(0x80040884) == 0)
        return;
    voice_play(0x6000);
    if (mem_u32(0x8007FA48) != 0) {
        heap_free(mem_u32(0x8007FA48));
        mem_w32(0x8007FA48, 0);
    }
    if (mem_u32(0x8007FA44) != 0) {
        heap_free(mem_u32(0x8007FA44));
        mem_w32(0x8007FA44, 0);
    }
    if (mem_u32(0x8007FA50) != 0) {
        heap_free(mem_u32(0x8007FA50));
        mem_w32(0x8007FA50, 0);
    }
    if (mem_u32(0x8007FA4C) != 0) {
        heap_free(mem_u32(0x8007FA4C));
        mem_w32(0x8007FA4C, 0);
    }
    mem_w16(0x80040884, 0);
}

// N64 0x8001707C: plays voice `id` (1-179) from the second / third extra sound banks, one at a time; returns the
// voice playing (s16 0x800408A8, -1 none; kept as id - 1). Only while those banks are loaded (0x80040884).
// - A non-negative id is taken as id - 1.
// - A finished voice clears the number (-1) and the handle (0x800408A4).
// - -1: nothing more.
// - & 0x4000: the number becomes -1 (a stop request), else &= 0x9FFF; with 0x2000 or 0x4000 set and the number not
//   the one playing, the playing one is stopped (func_80023EA8(handle, 0)) and cleared.
// - Nothing playing and the number below 179: kept; numbers 0-62 from effect bank A (0x8007FA44), 63+ as number - 63
//   from effect bank B (0x8007FA4C): the bank selected (func_80024468) and the effect started
//   (func_80023C44(n, 128, 128, 0, -1)); its handle kept.
s16 voice_play(s16 id) {
    s32 n = id;  // s0
    if ((s16)id >= 0)
        n = id - 1;
    if (mem_s16(0x80040884) != 0) {
        if (mem_s16(0x800408A8) != -1) {  // s16: the bank-2/3 voice playing
            if (func_80023F5C(mem_u32(0x800408A4)) == 0) {  // u32: its handle
                mem_w16(0x800408A8, 0xFFFF);
                mem_w32(0x800408A4, 0);
            }
        }
        if ((s16)n != -1) {
            u32 flags = (u32)n & 0x6000;
            if (n & 0x4000)
                n = -1;
            else
                n = (s32)((u32)n & 0x9FFF);
            if (flags != 0 && (s16)n != mem_s16(0x800408A8)) {
                func_80023EA8(mem_u32(0x800408A4), 0);
                mem_w16(0x800408A8, 0xFFFF);
                mem_w32(0x800408A4, 0);
            }
            if (mem_s16(0x800408A8) == -1 && (u16)n < 179) {
                mem_w16(0x800408A8, (u16)n);
                u32 bank;
                if ((s16)n < 63) {
                    bank = mem_u32(0x8007FA44);  // effect bank A
                } else {
                    n = n - 63;
                    bank = mem_u32(0x8007FA4C);  // effect bank B
                }
                func_80024468(bank);
                mem_w32(0x800408A4, func_80023C44((s16)n, 128, 128, 0, -1));
            }
        }
    }
    return mem_s16(0x800408A8);
}

// N64 0x8001743C: sets a pad's rumble pattern (4 bytes at 0x8007FA58 + 4 x pad): count (low 7 bits) pulses of `on`
// frames with `off` frames between, timer 0. With the pad's low-health byte (A_SLOT_LOW_HEALTH) set, a count under 2
// gets 2 more pulses, else one more pulse and one more frame on and off. Like No Mercy's rumble_pattern_set
// (0x80018480), but there is no check for a negative pad here.
void rumble_pattern_set(s32 pad, s32 count, s32 on, s32 off) {
    s32 p = (s8)pad;
    s32 c = count & 0x7F;
    s32 n = c;
    s32 o = on;
    s32 f = off;
    if (mem_u8(A_SLOT_LOW_HEALTH + (u32)p) != 0) {
        if (c < 2) {
            n = c + 2;
        } else {
            n = c + 1;
            o = on + 1;
            f = off + 1;
        }
    }
    u32 r = 0x8007FA58 + (u32)(p * 4);  // u8[4][4]: rumble patterns (No Mercy RUMBLE_PAT)
    mem_w8(r + 0, (u8)n);
    mem_w8(r + 1, (u8)o);
    mem_w8(r + 2, (u8)f);
    mem_w8(r + 3, 0);
}

// N64 0x80017C68: loads a slot's part textures from its 624-byte model record `rec` (0x800A35D0 + 624 x slot) into
// the part records (0x800A0740 + 1300 x slot, 52 bytes each). Called with which 0 then 1 (as No Mercy's
// model_load_parts, 0x80016464, whose code this resembles only loosely).
// which 0:
// - parts 1-19 with s8 0x8003FF0C[i] >= 0: part_texture_load(part, texture +8i+2, palette +8i+4, slot, i); then with
//   rec +584 bit 0x800 the part's palette (+36) gets 16 halfwords of 1, else for parts other than 1 with a skin tone
//   (s8 +591 > 0) the palette's first 32 bytes are replaced by the tone's (palette + 32 x tone).
// - parts 22-24 with a texture (+178 + 8k): part_texture_load(part, +178 + 8k, +180 + 8k, slot, 22 + k).
// - model_build_textures(slot, rec) and hand_skin_copy(slot).
// which != 0:
// - part 4: part_texture_load(part, +34, +36, slot, 4); part 5: texture_load(+42, +44).
// - +582 set: tex_pair_load(0x80079F08 + 8 x slot, +580, +582), the file's unpacked size into u16
//   0x80079F28[slot] and the byte 0x8009D5D5[slot] = 1; else that byte = 0.
// - part 20 from +162 / +164 and part 21 from +170 / +172, each when its palette word is set (texture_load).
// - model_build_head_textures(slot, rec).
void model_load_parts(u32 rec, s16 slot, s16 which) {
    s32 s = slot;                                // s1
    u32 parts = 0x800A0740 + 1300u * (u32)s;     // s5: the slot's part records (No Mercy A_PARTS)
    if (which == 0) {
        u32 e = rec + 8;           // s2
        u32 part = parts + 52;     // s0
        for (s32 i = 1; i < 20; i++, e += 8, part += 52) {
            if (mem_s8(0x8003FF0C + (u32)i) < 0)  // s8[20]: per part, < 0 = no texture of its own here
                continue;
            part_texture_load(part, mem_s16(e + 2), mem_s16(e + 4), slot, (s16)i);
            if (mem_u32(rec + 584) & 0x800) {
                u32 pal = mem_u32(part + 36);
                for (u32 k = 0; k < 16; k++)
                    mem_w16(pal + 2 * k, 1);
                continue;
            }
            s32 tone = mem_s8(rec + 591);
            if (tone > 0 && i != 1) {
                u32 pal = mem_u32(part + 36);
                mem_copy(pal + ((u32)tone << 5), pal, 32);
            }
        }
        for (u32 k = 0; k < 3; k++) {
            u32 x = rec + 8 * k;
            s16 tex = mem_s16(x + 178);
            if (tex != 0)
                part_texture_load(parts + 1144 + 52 * k, tex, mem_s16(x + 180), slot, (s16)(22 + k));
        }
        model_build_textures(slot, rec);
        hand_skin_copy(slot);
        return;
    }
    part_texture_load(parts + 208, mem_s16(rec + 34), mem_s16(rec + 36), slot, 4);
    texture_load(parts + 260, mem_s16(rec + 42), mem_s16(rec + 44));
    s16 pal = mem_s16(rec + 582);
    if (pal != 0) {
        tex_pair_load(0x80079F08 + 8u * (u32)s, mem_s16(rec + 580), pal);
        u32 info[4];  // sp+24
        file_lookup(info, mem_u16(rec + 582));
        mem_w8(0x8009D5D5 + (u32)s, 1);
        mem_w16(0x80079F28 + 2u * (u32)s, (u16)info[2]);  // the file's unpacked size
    } else {
        mem_w8(0x8009D5D5 + (u32)s, 0);
    }
    s16 p20 = mem_s16(rec + 164);
    if (p20 != 0)
        texture_load(parts + 1040, mem_s16(rec + 162), p20);
    s16 p21 = mem_s16(rec + 172);
    if (p21 != 0)
        texture_load(parts + 1092, mem_s16(rec + 170), p21);
    model_build_head_textures(slot, rec);
}

// N64 0x800186D0: one field of a 16-bit part code: for field (low byte) 0-2, s8 0x80046BAC[(code >> 4 x field) & 15]
// (an arithmetic shift of the s16 code); 0 for any other field.
s32 part_code_field(s32 field, s16 code) {
    u32 f = (u32)field & 0xFF;
    if (f >= 3)
        return 0;
    s32 nib = ((s32)code >> (f * 4)) & 0xF;
    return mem_s8(0x80046BAC + (u32)nib);  // s8[16]: part code nibble -> value
}

// N64 0x8001870C: the signed top nibble of a 16-bit part code, times 2.
s32 part_code_top_x2(s16 code) {
    return ((s32)code >> 12) << 1;
}

// N64 0x8001871C: reads nibble `field` (0-2) of the packed code `code` (a model record's +618) and maps it through
// the s8 table at 0x80046BAC (16 entries) to a model node number; field 3 and up gives 0 (no node).
s32 extra_part_offset_node(s32 field, s16 code) {
    u32 k = (u32)field & 0xFF;
    if (k >= 3)
        return 0;
    // srav: the s16 code sign-extended, shifted right arithmetically by 4 * field, low nibble kept
    s32 nib = ((s32)code >> (k * 4)) & 0xF;
    return (s32)mem_s8(0x80046BAC + (u32)nib);  // nibble -> node table (s8[16])
}

// N64 0x80018758: sets up a model record's three extra parts (nodes / parts 22-24) for model set `set` and variant
// `variant`: for each part i whose code (from set table 0x8004287C) is non-zero, stores the code at +606 + 2i,
// ORs the variant's flag word with the part's mask into +618, copies two bytes from `src` to +612 + 2i, and fills
// the part's mesh entry at +176 + 8i (variant's mesh i, then two codes from the same set table). `set` 0 does
// nothing.
// - set table s = 0x8004287C[set] (an s16 table), variant entry v = (0x80042914[set])[variant] (u16 mesh[3], u16
//   flags);
// - for i = 0-2: code = s[(s8)0x800408B0[i]]; non-zero: +606 + 2i = code, +618 |= v.flags & 0x80046BA4[i],
//   +612 + 2i .. +613 + 2i = src[0..1] (src: a host pointer into the caller's appearance copy), +176 + 8i = v.mesh[i], +178 + 8i = s[(s8)0x800408B4[i]] + 1,
//   +180 + 8i = s[(s8)0x800408B4[i]].
void appearance_item_parts(u32 rec, const u8 *src, u8 variant, u8 set) {
    if (set == 0)
        return;
    u32 codes = mem_u32(0x8004287C + 4u * set);                       // per-set s16 code table
    u32 entry = mem_u32(mem_u32(0x80042914 + 4u * set) + 4u * variant); // per-set table of variant entries
    for (u32 i = 0; i < 3; i++) {
        s32 code_idx = (s32)mem_s8(0x800408B0 + i);   // 0x8004089A + 22 + i: index into the code table
        u8 seq_idx = mem_u8(0x800408B4 + i);          // 0x8004089E + 22 + i: second index (used as s8)
        s16 code = mem_s16(codes + (u32)(code_idx * 2));
        if (code == 0)
            continue;
        mem_w16(rec + 606 + 2 * i, (u16)code);
        // flags: the entry's +6 word (the same entry word every pass) masked by this part's mask
        u16 mask = mem_u16(0x80046BA4 + 2 * i);  // per-part flag masks (u16[3])
        mem_w16(rec + 618, (u16)(mem_u16(rec + 618) | (mem_u16(entry + 6) & mask)));
        // two bytes from src, byte by byte (src: appearance_build's appearance copy, a stack buffer in the original)
        u32 d = rec + 612 + 2 * i;
        const u8 *s = src;
        do {
            mem_w8(d, *s);
            d++;
            s++;
        } while (d < rec + 614 + 2 * i);
        u32 mesh = rec + 176 + 8 * i;
        u32 seq = codes + (u32)((s32)(s8)seq_idx * 2);
        mem_w16(mesh + 0, mem_u16(entry + 2 * i));
        mem_w16(mesh + 2, (u16)(mem_u16(seq) + 1));
        mem_w16(mesh + 4, mem_u16(seq));
    }
}

// Inlined in the original (appearance_build holds several copies; No Mercy keeps it as appearance_meshes): for each
// slot k of the 0-ended s8 slot list `slots`, the next s16 of `list` is the mesh of the 624-byte model record
// `rec`'s part slot k (rec + 8k) when non-zero. Nothing happens when rec or list is 0 (the copies test both).
static void appearance_meshes_inl(u32 rec, u32 list, u32 slots) {
    if (rec == 0 || list == 0)
        return;
    for (u32 p = slots; mem_s8(p) != 0; p++, list += 2) {
        s16 mesh = mem_s16(list);
        if (mesh != 0)
            mem_w16(rec + (u32)((s32)mem_s8(p) * 8), (u16)mesh);
    }
}

// Inlined in the original (No Mercy's appearance_layers): one 4-byte layer entry at `dst` + 4i per slot of the
// 0-ended s8 slot list `slots` (only the count is used): when the i-th s16 of `list` is non-zero, the entry gets
// that file and the item's two colours (item[1], item[2]: `item` points at the item byte of the stack appearance).
// Nothing happens when dst or list is 0 (the copies test both).
static void appearance_layers_inl(u32 dst, u32 list, const u8 *item, u32 slots) {
    if (dst == 0 || list == 0)
        return;
    for (u32 p = slots; mem_s8(p) != 0; p++, list += 2, dst += 4) {
        s16 file = mem_s16(list);
        if (file != 0) {
            mem_w16(dst, (u16)file);
            for (u32 k = 0; k < 2; k++)
                mem_w8(dst + 2 + k, item[1 + k]);
        }
    }
}

// Inlined in the original (twice): the base body. For each of the 17 part slots in the s8 table 0x80046B5C: the
// non-zero s16 mesh from `meshes` (rec + 8 slot); then the non-zero s16 palette p from `palettes`: +4 = p, +2 = p + 1
// (the texture), +6 / +7 = the appearance's skin colours (bytes 1, 2). Nothing at all when rec is 0; each list is
// skipped when 0.
static void appearance_base_inl(u32 rec, u32 meshes, u32 palettes, const u8 *app) {
    if (rec == 0)
        return;
    if (meshes != 0) {
        for (u32 i = 0; i < 17; i++) {
            s16 mesh = mem_s16(meshes + 2 * i);
            if (mesh != 0)
                mem_w16(rec + (u32)((s32)mem_s8(0x80046B5C + i) * 8), (u16)mesh);  // s8[17]: part slot list
        }
    }
    if (palettes != 0) {
        for (u32 i = 0; i < 17; i++) {
            s16 pal = mem_s16(palettes + 2 * i);
            if (pal == 0)
                continue;
            u32 e = rec + (u32)((s32)mem_s8(0x80046B5C + i) * 8);
            mem_w16(e + 4, (u16)pal);
            mem_w16(e + 2, (u16)(mem_u16(palettes + 2 * i) + 1));
            for (u32 k = 0; k < 2; k++)
                mem_w8(e + 6 + k, app[1 + k]);
        }
    }
}

// The model record's flag word (+584).
static void rec_flags_or(u32 rec, u32 mask) { mem_w32(rec + 584, mem_u32(rec + 584) | mask); }

// N64 0x800188AC: expands the 62-byte appearance `appearance` (host: the caller's stack copy) into the 624-byte model
// record `rec` (0x800A35D0 + 624 x slot; model_record_build zeroes it first): body meshes, outfit / head-wear / accessory
// meshes and texture layers with their colours, the head, face, hair and face-detail files, and the flag word +584.
// Every appearance byte is range-checked against a small constant-returning function (appearance_tone_limit ...) and
// replaced by 0 when out of range; zero colour bytes are filled from default-colour tables.
// - Copies the appearance to the stack (62 bytes). Byte 11 non-zero sets flag 0x1 (the masked-head path at the end).
// - +591 skin tone = byte 1 (< 4; 32 sets flag 0x800; else 0), +592 hair colour = byte 10 (< 8, else 0).
// - Body = byte 0 (< 9), lower = byte 3 (< 121), upper = byte 6 (< appearance_upper_limit), head wear = byte 54 (<
//   appearance_head_wear_limit). Each item's two colour bytes (4/5, 7/8, 55/56) default from 0x80043E40 / 0x80044C7C /
//   0x80045260 [2 item + i]; a non-zero default stores the item at +597 / +598 / +599 and sets flag 0x1000 / 0x2000
//   / 0x4000. Bytes 43/44, 46/47, 49/50, 52/53 likewise from bytes 42, 45, 48, 51 (0x8004544C, 0x800454E4 twice,
//   0x80045864): flags 0x8000 / 0x20000 / 0x40000 / 0x10000 and +600 - +603.
// - Face detail = byte 24 (1 - 31, s16 on the stack), byte 27's index = byte 27 + 31 (byte 27 1 - 31).
// - Base body meshes and palettes (0x80042CD0 / 0x80042D18 [body]); lower meshes (0x80043F7C [lower][body], or row 0
//   when head wear's mesh table is one of three special ones), appearance_item_parts for the lower item's extra parts, lower
//   layers at +200; flag 0x10 from the lower row's entry 0.
// - Head wear (byte 54): meshes, layers at +336 (copied to +200 when the first is set), appearance_item_parts, face detail
//   override 0x80045240, flag 0x40 for head wear 14, 15, 25.
// - Upper (byte 6) when head wear has no meshes: meshes, layers at +268, appearance_item_parts, flag 0x10.
// - Third layer file (+344, +276 or +208) + 1 is loaded; a first byte of 63 sets the retexture flag (and, when slot
//   tbl[2]'s mesh is the base one, puts the base meshes of 0x80042CF4 [body] in).
// - Items: byte 30 (meshes + layers +476, 7 sets flag 0x400), 33 (+500), 36 (+508), 39 (+404; colour 1 from the
//   tone table 0x800463C4; with the retexture flag +412 from the list's +34; byte 40 cleared), 42 (+472), 45 (+516),
//   48 (+524), 51 (meshes + layers +532; +536 / +544 files >= 5219 step by 2 x tone; 0x80043F7C tests).
// - Head: build = 0x80042CC4[body]; head meshes (+160, +32, +40) from 0x80045D70 [0x80046048[byte 15]][build][byte
//   9]. Then either the masked-head path (flag 0x1, see below) or: palettes, face (+162), face files (+548 - +558),
//   hair (+560 - +562, +588), detail (+564 - +574, +589), byte 27 (+576 - +578, +590), head wear 31 / 29 overrides.
// - Masked-head path: bytes 9, 12, 15, 18, 21 re-read and checked, meshes from 0x80046764, extra head piece from
//   0x80046AC8, palettes 6441, 0x80046828 / 0x80046880, the four mask colours +593 - +596 (default 0x80046AD4),
//   +604, flag 0x100 for byte 18 == 3.
void appearance_build(const u8 *appearance, u32 rec) {
    // mem_copy(appearance, sp+32, 62): the stack copy; callees get pointers into it.
    u8 app[62];
    for (u32 i = 0; i < 62; i++)
        app[i] = appearance[i];
    const u32 slots = 0x80046B5C;  // s8[]: the 0-ended part slot list (17 entries before the 0)

    u8 retex = 0;  // fp: set when the loaded layer file starts with 63
    if ((s8)app[11] != 0)
        rec_flags_or(rec, 0x1);

    // Skin tone (+591): byte 1, < appearance_tone_limit (4); 32 sets flag 0x800; out of range -> 0.
    mem_w8(rec + 591, app[1]);
    bool tone_ok = false;
    if ((s8)app[1] >= 0) {
        s8 lim = (s8)appearance_tone_limit();
        if (mem_s8(rec + 591) < lim)
            tone_ok = true;
    }
    if (!tone_ok) {
        if (mem_s8(rec + 591) == 32)
            rec_flags_or(rec, 0x800);
        mem_w8(rec + 591, 0);
    }
    // Hair colour (+592): byte 10, < appearance_hair_colour_limit (8), else 0.
    mem_w8(rec + 592, app[10]);
    if ((s8)app[10] < 0) {
        mem_w8(rec + 592, 0);
    } else {
        s8 lim = (s8)appearance_hair_colour_limit();
        if (!(mem_s8(rec + 592) < lim))
            mem_w8(rec + 592, 0);
    }

    // Body (byte 0, < 9).
    s32 body = (s8)app[0];  // s3
    if (body < 0 || !(body < (s8)appearance_body_limit()))
        body = 0;
    // Lower item (byte 3, < 121) and its default colours (bytes 4, 5).
    s32 lower = (s8)app[3];  // s4
    if (lower < 0 || !(lower < (s8)appearance_lower_limit((s8)body)))
        lower = 0;
    for (u32 i = 0; i < 2; i++) {
        u32 t = 0x80043E40 + (u32)((s32)(s16)lower * 2) + i;  // u8[lower][2]: default colours
        if ((s8)app[4 + i] == 0)
            app[4 + i] = mem_u8(t);
        if (mem_s8(t) != 0) {
            mem_w8(rec + 597, (u8)lower);
            rec_flags_or(rec, 0x1000);
        }
    }
    // Upper item (byte 6) and its default colours (bytes 7, 8).
    s32 upper = (s8)app[6];  // s5
    if (upper < 0 || !(upper < (s8)appearance_upper_limit((s8)body, (s8)lower)))
        upper = 0;
    for (u32 i = 0; i < 2; i++) {
        u32 t = 0x80044C7C + (u32)((s32)(s16)upper * 2) + i;  // u8[upper][2]: default colours
        if ((s8)app[7 + i] == 0)
            app[7 + i] = mem_u8(t);
        if (mem_s8(t) != 0) {
            mem_w8(rec + 598, (u8)upper);
            rec_flags_or(rec, 0x2000);
        }
    }
    // Head wear (byte 54) and its default colours (bytes 55, 56).
    s32 head = (s8)app[54];  // s6
    if (head < 0 || !(head < (s8)appearance_head_wear_limit((s8)app[11], (s8)lower)))
        head = 0;
    for (u32 i = 0; i < 2; i++) {
        u32 t = 0x80045260 + (u32)((s32)(s16)head * 2) + i;  // u8[head wear][2]: default colours
        if ((s8)app[55 + i] == 0)
            app[55 + i] = mem_u8(t);
        if (mem_s8(t) != 0) {
            mem_w8(rec + 599, (u8)head);
            rec_flags_or(rec, 0x4000);
        }
    }
    // Default colours of the items in bytes 42, 45, 48, 51 (colour bytes item + 1, item + 2).
    for (u32 i = 0; i < 2; i++) {
        u32 t = 0x8004544C + (u32)((s32)(s8)app[42] * 2) + i;  // u8[][2]
        if ((s8)app[43 + i] == 0)
            app[43 + i] = mem_u8(t);
        if (mem_s8(0x8004544C + (u32)((s32)(s8)app[42] * 2) + i) != 0) {
            rec_flags_or(rec, 0x8000);
            mem_w8(rec + 600, app[42]);
        }
        t = 0x800454E4 + (u32)((s32)(s8)app[45] * 2) + i;  // u8[][2]
        if ((s8)app[46 + i] == 0)
            app[46 + i] = mem_u8(t);
        if (mem_s8(0x800454E4 + (u32)((s32)(s8)app[45] * 2) + i) != 0) {
            rec_flags_or(rec, 0x20000);
            mem_w8(rec + 601, app[45]);
        }
        t = 0x800454E4 + (u32)((s32)(s8)app[48] * 2) + i;  // the same table as byte 45's
        if ((s8)app[49 + i] == 0)
            app[49 + i] = mem_u8(t);
        if (mem_s8(0x800454E4 + (u32)((s32)(s8)app[48] * 2) + i) != 0) {
            rec_flags_or(rec, 0x40000);
            mem_w8(rec + 602, app[48]);
        }
        t = 0x80045864 + (u32)((s32)(s8)app[51] * 2) + i;  // u8[][2]
        if ((s8)app[52 + i] == 0)
            app[52 + i] = mem_u8(t);
        if (mem_s8(0x80045864 + (u32)((s32)(s8)app[51] * 2) + i) != 0) {
            rec_flags_or(rec, 0x10000);
            mem_w8(rec + 603, app[51]);
        }
    }

    // Face detail (byte 24, 1 - appearance_face_detail_limit (32)); kept on the stack as an s16 (sp+118).
    s16 detail = (s16)(s8)app[24];
    {
        s32 d = (s8)app[24];
        if (d <= 0 || !(d < (s8)appearance_face_detail_limit((s8)app[9], (s8)app[12])))
            detail = 0;
    }
    // Byte 27 (1 - appearance_face_detail2_limit (32)): its index is byte 27 + 31.
    s32 b27 = (s8)app[27];  // s7
    if (b27 <= 0 || !(b27 < (s8)appearance_face_detail2_limit((s8)app[9], (s8)app[12])))
        b27 = 0;
    else
        b27 += 31;

    // Base body meshes / palettes.
    appearance_base_inl(rec, mem_u32(0x80042CD0 + 4u * (u32)(s16)body),  // u32[body]: 17 base meshes
                        mem_u32(0x80042D18 + 4u * (u32)(s16)body), app);  // u32[body]: 17 base palettes

    // Lower item meshes: row 0 of 0x80043F7C when head wear's mesh table is one of three special tables.
    bool lower_full = false;
    if ((u32)(u16)head < 29) {
        u32 hm = mem_u32(0x80045140 + 4u * (u32)(s16)head);  // u32[head wear]: head wear mesh table
        if (hm != 0x80041EDC && hm != 0x80040E7C && hm != 0x800424C4)
            lower_full = true;
    }
    if (lower_full) {
        appearance_meshes_inl(rec, mem_u32(mem_u32(0x80043F7C + 4u * (u32)(s16)lower) + 4u * (u32)(s16)body),
                              slots);  // u32[lower] -> u32[body]: lower meshes
        appearance_item_parts(rec, app + 4, (u8)body, mem_u8(mem_u32(0x80044160 + 4u * (u32)(s16)lower) + 35));
    } else {
        appearance_meshes_inl(rec, mem_u32(mem_u32(0x80043F7C) + 4u * (u32)(s16)body), slots);
    }
    // Lower item layers (+200).
    appearance_layers_inl(rec + 200, mem_u32(0x80044160 + 4u * (u32)(s16)lower), app + 3, slots);  // u32[lower]
    {
        u32 e0 = mem_u32(mem_u32(0x80043F7C + 4u * (u32)(s16)lower));  // the lower row's entry 0
        if (mem_s16(e0 + 18) != 0 || mem_s16(e0 + 16) != 0 || mem_s16(e0 + 32) != 0 || mem_s16(e0 + 26) != 0)
            rec_flags_or(rec, 0x10);
    }

    // Head wear (byte 54).
    if ((s16)head != 0) {
        u32 hm = mem_u32(0x80045140 + 4u * (u32)(s16)head);
        if (hm != 0)
            appearance_meshes_inl(rec, mem_u32(hm + 4u * (u32)(s16)body), slots);
        u32 hl = mem_u32(0x800451C0 + 4u * (u32)(s16)head);  // u32[head wear]: layer list (+35 u8: parts set)
        if (hl != 0) {
            appearance_layers_inl(rec + 336, hl, app + 54, slots);
            if (mem_s16(rec + 336) != 0) {
                for (u32 k = 0; k < 4; k++)  // lwl / lwr, swl / swr: the first layer entry over the lower's
                    mem_w8(rec + 200 + k, mem_u8(rec + 336 + k));
            }
            appearance_item_parts(rec, app + 55, (u8)body, mem_u8(mem_u32(0x800451C0 + 4u * (u32)(s16)head) + 35));
        }
        s8 d = mem_s8(0x80045240 + (u32)(s32)(s16)head);  // s8[head wear]: face detail override
        if (d != 0)
            detail = d;
        if ((u16)(head - 14) < 2 || (s16)head == 25)
            rec_flags_or(rec, 0x40);
    }

    // Upper item (byte 6), only when head wear has no mesh table.
    if ((s16)upper != 0 && mem_u32(0x80045140 + 4u * (u32)(s16)head) == 0) {
        appearance_meshes_inl(rec, mem_u32(mem_u32(0x8004438C + 4u * (u32)(s16)upper) + 4u * (u32)(s16)body),
                              slots);  // u32[upper] -> u32[body]: upper meshes
        appearance_layers_inl(rec + 268, mem_u32(0x80044BAC + 4u * (u32)(s16)upper), app + 6, slots);
        appearance_item_parts(rec, app + 7, (u8)body, mem_u8(mem_u32(0x80044BAC + 4u * (u32)(s16)upper) + 35));
        u32 e0 = mem_u32(mem_u32(0x8004438C + 4u * (u32)(s16)upper));  // the upper row's entry 0
        if (mem_s16(e0 + 18) != 0 || mem_s16(e0 + 16) != 0 || mem_s16(e0 + 32) != 0 || mem_s16(e0 + 26) != 0)
            rec_flags_or(rec, 0x10);
    }

    // The third layer file of head wear (+344), else upper (+276), else lower (+208): file + 1 is loaded into a
    // heap buffer; a first byte of 63 sets the retexture flag.
    s16 probe = mem_s16(rec + 344);
    if (probe == 0)
        probe = mem_s16(rec + 276);
    if (probe == 0)
        probe = mem_s16(rec + 208);
    if (probe != 0) {
        u16 id = (u16)(probe + 1);
        u32 info[4];  // sp+16
        file_lookup(info, id);
        u32 buf = heap_alloc(info[2]);
        u32 info2[4];  // sp+96
        file_read(info2, id, buf);
        if (mem_u8(buf) == 63) {
            u32 base = mem_u32(0x80042CD0 + 4u * (u32)(s16)body);
            if (mem_s16(rec + (u32)((s32)mem_s8(0x80046B5E) * 8)) != mem_s16(base + 4)) {
                retex = 1;  // slot tbl[2]'s mesh is not the base one
            } else {
                // The second base mesh set (0x80042CF4 [body]); the palette list is 0 (the copy's palette loop is
                // dead code).
                appearance_base_inl(rec, mem_u32(0x80042CF4 + 4u * (u32)(s16)body), 0, app);
                retex = 1;
            }
        }
        heap_free(buf);
    }

    // Byte 30 (< appearance_byte30_limit (8)): meshes and layers (+476) on slot list 0x80046B70; 7 sets flag 0x400.
    if ((s8)app[30] > 0) {
        s8 lim = (s8)appearance_byte30_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[30] < lim) {
            s32 it = (s8)app[30];
            appearance_meshes_inl(rec, mem_u32(mem_u32(0x80045384 + 4u * (u32)it) + 4u * (u32)(s16)body),
                                  0x80046B70);
            appearance_layers_inl(rec + 476, mem_u32(0x800453A4 + 4u * (u32)(s32)(s8)app[30]), app + 30, 0x80046B70);
            if ((s8)app[30] == 7)
                rec_flags_or(rec, 0x400);
        }
    }
    // Bytes 33 and 36 (< appearance_byte33_limit (4)): layers +500 / +508 (slot lists 0x80046B78 / 0x80046B7C).
    if ((s8)app[33] > 0) {
        s8 lim = (s8)appearance_byte33_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[33] < lim)
            appearance_layers_inl(rec + 500, mem_u32(0x800453D0 + 4u * (u32)(s32)(s8)app[33]), app + 33, 0x80046B78);
    }
    if ((s8)app[36] > 0) {
        s8 lim = (s8)appearance_byte33_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[36] < lim)
            appearance_layers_inl(rec + 508, mem_u32(0x800453D0 + 4u * (u32)(s32)(s8)app[36]), app + 36, 0x80046B7C);
    }
    // Byte 39 (< appearance_byte39_limit (16)) with a list: colour 1 (byte 40) from the skin tone, layers +404; with the
    // retexture flag +412 = the list's u16 +34. Byte 40 is cleared again either way.
    if ((s8)app[39] > 0) {
        s8 lim = (s8)appearance_byte39_limit();
        if ((s8)app[39] < lim && mem_u32(0x80046384 + 4u * (u32)(s32)(s8)app[39]) != 0) {
            app[40] = mem_u8(0x800463C4 + (u32)(s32)mem_s8(rec + 591));  // u8[tone]
            appearance_layers_inl(rec + 404, mem_u32(0x80046384 + 4u * (u32)(s32)(s8)app[39]), app + 39, slots);
            if (retex != 0)
                mem_w16(rec + 412, mem_u16(mem_u32(0x80046384 + 4u * (u32)(s32)(s8)app[39]) + 34));
            app[40] = 0;
        }
    }
    // Byte 42 (< appearance_byte42_limit (14)): layers +472 (0x80046B80).
    if ((s8)app[42] > 0) {
        s8 lim = (s8)appearance_byte42_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[42] < lim)
            appearance_layers_inl(rec + 472, mem_u32(0x80045414 + 4u * (u32)(s32)(s8)app[42]), app + 42, 0x80046B80);
    }
    // Bytes 45 and 48 (< appearance_byte45_limit (16)): layers +516 / +524 (0x80046B88 / 0x80046B8C), one list table.
    if ((s8)app[45] > 0) {
        s8 lim = (s8)appearance_byte45_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[45] < lim)
            appearance_layers_inl(rec + 516, mem_u32(0x800454A4 + 4u * (u32)(s32)(s8)app[45]), app + 45, 0x80046B88);
    }
    if ((s8)app[48] > 0) {
        s8 lim = (s8)appearance_byte45_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[48] < lim)
            appearance_layers_inl(rec + 524, mem_u32(0x800454A4 + 4u * (u32)(s32)(s8)app[48]), app + 48, 0x80046B8C);
    }
    // Byte 51 (0 - appearance_byte51_limit (52); 0 included): meshes (a direct list) and layers +532 on 0x80046B90.
    if ((s8)app[51] >= 0) {
        s8 lim = (s8)appearance_byte51_limit((s8)body, (s8)lower, (s8)upper);
        if ((s8)app[51] < lim) {
            appearance_meshes_inl(rec, mem_u32(0x800456C4 + 4u * (u32)(s32)(s8)app[51]), 0x80046B90);
            appearance_layers_inl(rec + 532, mem_u32(0x80045794 + 4u * (u32)(s32)(s8)app[51]), app + 51, 0x80046B90);
            // Layer files from 5219 up step by 2 x skin tone.
            s16 f = mem_s16(rec + 536);
            if (!(f < 5219))
                mem_w16(rec + 536, (u16)(f + mem_s8(rec + 591) * 2));
            f = mem_s16(rec + 544);
            if (!(f < 5219))
                mem_w16(rec + 544, (u16)(f + mem_s8(rec + 591) * 2));
            u32 lrow = mem_u32(0x80043F7C + 4u * (u32)(s16)lower);
            if (lrow == 0x80040B88) {
                rec_flags_or(rec, 0x8);
            } else {
                if (mem_s16(mem_u32(lrow + 4u * (u32)(s16)body) + 6) != 0)
                    mem_w16(rec + 532, 0);
                if (mem_s16(mem_u32(mem_u32(0x80043F7C + 4u * (u32)(s16)lower) + 4u * (u32)(s16)body) + 20) != 0)
                    mem_w16(rec + 540, 0);
            }
        }
    }

    // Head meshes: build = 0x80042CC4[body]; entry = 0x80045D70 [face kind][build][byte 9], face kind =
    // 0x80046048[byte 15] (< 16); head wear 29 / 31 with face kind 1 or 8 use face kind 0x80046048[0]; byte 9 or
    // the face kind out of range -> 0x80045D70 [0][build][0].
    u8 build = mem_u8(0x80042CC4 + (u32)(s32)(s16)body);  // fp from here on (u8[body])
    u32 entry = 0;
    bool by_face = false;
    if ((s8)app[9] >= 0) {
        s8 lim = (s8)appearance_head_style_limit();
        s32 style = (s8)app[9];
        if (style < lim) {
            u8 kind = mem_u8(0x80046048 + (u32)(s32)(s8)app[15]);  // u8[byte 15]: face kind
            if (kind < 16) {
                s32 fk = (s8)kind;
                u32 bo = (u32)((s32)(s8)build * 4);
                u32 so = (u32)(style * 4);
                entry = mem_u32(so + mem_u32(bo + mem_u32(0x80045D70 + 4u * (u32)fk)));
                by_face = true;
                if (((s16)head == 29 || (s16)head == 31) && (fk == 1 || fk == 8))
                    entry = mem_u32(so + mem_u32(bo + mem_u32(0x80045D70 + 4u * (u32)(s32)mem_s8(0x80046048))));
            }
        }
    }
    if (!by_face)
        entry = mem_u32(mem_u32((u32)((s32)(s8)build * 4) + mem_u32(0x80045D70)));
    mem_w16(rec + 160, mem_u16(entry + 4));
    mem_w16(rec + 32, mem_u16(entry + 2));
    mem_w16(rec + 40, mem_u16(entry + 0));

    if ((mem_u32(rec + 584) & 0x1) == 0) {
        // Palettes: 5961 for tone 32 (flag 0x800), else from the tone tables.
        mem_w16(rec + 172, 0);
        mem_w16(rec + 170, 0);
        u16 pal44;
        if (mem_u32(rec + 584) & 0x800) {
            mem_w16(rec + 164, 5961);
            mem_w16(rec + 36, 5961);
            pal44 = 5961;
        } else {
            mem_w16(rec + 164, mem_u16(0x80045D94 + 2u * (u32)(s32)mem_s8(rec + 591)));  // u16[tone]
            mem_w16(rec + 36, mem_u16(0x80045DA4 + 2u * (u32)(s32)mem_s8(rec + 591)));   // u16[tone]
            pal44 = mem_u16(0x80045D9C + 2u * (u32)(s32)mem_s8(rec + 591));              // u16[tone]
        }
        mem_w16(rec + 44, pal44);
        // Face (+162): 6128 + byte 12 when byte 12 < appearance_face_limit (110).
        mem_w16(rec + 162, 6128);
        if ((s8)app[12] >= 0) {
            s8 lim = (s8)appearance_face_limit((s8)app[9]);
            s32 b12 = (s8)app[12];
            if (b12 < lim)
                mem_w16(rec + 162, (u16)(mem_u16(rec + 162) + b12));
        }
        mem_w16(rec + 34, 5993);
        mem_w16(rec + 42, 5992);

        // Byte 15 (1 - appearance_face_kind_limit (16)): the face / hair files +548 - +558 from tone and hair colour.
        bool face_ok = false;
        if ((s8)app[15] > 0) {
            s8 lim = (s8)appearance_face_kind_limit((s8)app[9], (s8)app[12]);
            if ((s8)app[15] < lim)
                face_ok = true;
        }
        if (face_ok) {
            mem_w16(rec + 550, mem_u16(mem_u32(0x80045F08 + 4u * (u32)(s32)mem_s8(rec + 591)) +
                                       2u * (u32)(s32)mem_s8(rec + 592)));  // u32[tone] -> u16[hair colour]
            mem_w16(rec + 548, mem_u16(mem_u32(0x80046008 + 4u * (u32)(s32)(s8)app[15])));  // u32[byte 15]
            mem_w16(rec + 554, mem_u16(mem_u32(0x80045F48 + 4u * (u32)(s32)mem_s8(rec + 591)) +
                                       2u * (u32)(s32)mem_s8(rec + 592)));
            mem_w16(rec + 552, mem_u16(mem_u32(0x80046008 + 4u * (u32)(s32)(s8)app[15]) + 2));
            mem_w16(rec + 558, mem_u16(mem_u32(0x80045EC8 + 4u * (u32)(s32)mem_s8(rec + 591)) +
                                       2u * (u32)(s32)mem_s8(rec + 592)));
            s16 v = mem_s16(mem_u32(0x80046008 + 4u * (u32)(s32)(s8)app[15]) + 4);
            if (v == 0) {
                mem_w16(rec + 556, 6238);
                s8 lim = (s8)appearance_byte18_limit((s8)app[9], (s8)app[12], (s8)app[15]);
                s32 b18 = (s8)app[18];
                if (b18 < lim)
                    mem_w16(rec + 556, (u16)(mem_u16(rec + 556) + b18));
            } else if (v <= 0) {
                mem_w16(rec + 556, 0);
            } else {
                mem_w16(rec + 556, (u16)v);
            }
            if ((s16)head == 29 || (s16)head == 31) {
                mem_w16(rec + 554, 0);
                mem_w16(rec + 552, 0);
            }
        } else {
            mem_w16(rec + 550, 0);
            mem_w16(rec + 548, 0);
            mem_w16(rec + 554, 0);
            mem_w16(rec + 552, 0);
            mem_w16(rec + 558, 0);
            mem_w16(rec + 556, 0);
        }

        // +562 from tone and hair colour; byte 21 (1 - appearance_hair_limit (32)): +560 = 6347 + byte 21 and the row shift
        // +588 = 0x80045DB8[byte 12] - 0x80046058[byte 21] (byte 12 < 110, byte 21 < 32).
        u16 v562 = mem_u16(mem_u32(0x80045F78 + 4u * (u32)(s32)mem_s8(rec + 591)) + 2u * (u32)(s32)mem_s8(rec + 592));
        mem_w16(rec + 560, 0);
        mem_w16(rec + 562, v562);
        if ((s8)app[21] > 0) {
            s8 lim = (s8)appearance_hair_limit((s8)app[9], (s8)app[12]);
            s32 b21 = (s8)app[21];
            if (b21 < lim) {
                mem_w16(rec + 560, (u16)(b21 + 6347));
                u8 u12 = app[12];
                if (u12 < 110) {
                    u8 u21 = app[21];
                    if (u21 < 32)
                        mem_w8(rec + 588, (u8)(mem_u8(0x80045DB8 + (u32)(s32)(s8)u12) -
                                               mem_u8(0x80046058 + (u32)(s32)(s8)u21)));
                }
            }
        }

        // Face detail (stack s16): +564 = 6378 + detail; a negative row 0x800460D8[detail] (and byte 15 != 7) takes
        // +568 / +572 from 0x800460A8[~row] when 0x80046118[detail] & 2 or 0x80046158[byte 15] == 1, else clears
        // them; +566 / +570 / +574 = 5991; the row shift +589.
        if ((s16)detail > 0) {
            s32 di = (s16)detail;
            mem_w16(rec + 564, (u16)((u16)detail + 6378));
            s32 row = mem_s8(0x800460D8 + (u32)di);  // s8[detail index]: row (negative: ~ index into 0x800460A8)
            if (row < 0) {
                s32 face = (s8)app[15];
                if (face != 7) {
                    bool take = false;
                    if (mem_u8(0x80046118 + (u32)di) & 0x2)  // u8[detail index]: flags
                        take = true;
                    else if (mem_s8(0x80046158 + (u32)face) == 1)  // s8[byte 15]
                        take = true;
                    if (take) {
                        u32 p = 0x800460A8 + 4u * (u32)(~row);  // u32[]: -> {u16, u16}
                        mem_w16(rec + 568, mem_u16(mem_u32(p)));
                        mem_w16(rec + 572, mem_u16(mem_u32(p) + 2));
                    } else {
                        mem_w16(rec + 568, 0);
                        mem_w16(rec + 572, 0);
                    }
                }
            }
            mem_w16(rec + 566, 5991);
            mem_w16(rec + 570, 5991);
            mem_w16(rec + 574, 5991);
            s32 b12 = (s8)app[12];
            if (b12 >= 0 && (u32)b12 < 110 && (u16)detail < 63) {
                s32 d2 = (s16)detail;
                s32 r2 = mem_s8(0x800460D8 + (u32)d2);
                if (r2 >= 0) {
                    u8 base;
                    if (mem_u8(0x80046118 + (u32)d2) & 0x4)
                        base = mem_u8(0x80045DB8 + (u32)b12);  // u8[byte 12]
                    else
                        base = mem_u8(0x80045E28 + (u32)b12);  // u8[byte 12]
                    mem_w8(rec + 589, (u8)(base - r2));
                }
            }
        }

        // Byte 27 (index = byte 27 + 31): +576 = 6378 + index; +568 / +572 only overwritten by non-zero values;
        // +578 / +570 / +574 = 5991; the row shift +590.
        if ((s16)b27 > 0) {
            s32 bi = (s16)b27;
            mem_w16(rec + 576, (u16)(b27 + 6378));
            s32 row = mem_s8(0x800460D8 + (u32)bi);
            if (row < 0) {
                s32 face = (s8)app[15];
                if (face != 7) {
                    bool take = false;
                    if (mem_u8(0x80046118 + (u32)bi) & 0x2)
                        take = true;
                    else if (mem_s8(0x80046158 + (u32)face) == 1)
                        take = true;
                    if (take) {
                        u32 p = 0x800460A8 + 4u * (u32)(~row);
                        s16 h = mem_s16(mem_u32(p));
                        if (h != 0)
                            mem_w16(rec + 568, (u16)h);
                        h = mem_s16(mem_u32(p) + 2);
                        if (h != 0)
                            mem_w16(rec + 572, (u16)h);
                    }
                }
            }
            mem_w16(rec + 578, 5991);
            mem_w16(rec + 570, 5991);
            mem_w16(rec + 574, 5991);
            s32 b12 = (s8)app[12];
            if (b12 >= 0 && (u32)b12 < 110 && (u16)b27 < 63) {
                s32 d2 = (s16)b27;
                s32 r2 = mem_s8(0x800460D8 + (u32)d2);
                if (r2 >= 0) {
                    u8 base;
                    if (mem_u8(0x80046118 + (u32)d2) & 0x4)
                        base = mem_u8(0x80045DB8 + (u32)b12);
                    else
                        base = mem_u8(0x80045E28 + (u32)b12);
                    mem_w8(rec + 590, (u8)(base - r2));
                }
            }
        }

        // Head wear 31 / 29: fixed head meshes (by build 2 or not) and palettes; flags 0x220 / 0x200.
        if ((s16)head == 31) {
            u16 m40;
            if ((s8)build == 2) {
                mem_w16(rec + 32, 3195);
                m40 = 3204;
            } else {
                mem_w16(rec + 32, 3346);
                m40 = 3355;
            }
            mem_w16(rec + 40, m40);
            mem_w16(rec + 36, 5563);
            mem_w16(rec + 34, 5564);
            mem_w16(rec + 44, 5561);
            mem_w16(rec + 42, 5562);
            rec_flags_or(rec, 0x220);
        }
        if ((s16)head == 29) {
            u16 m40;
            if ((s8)build == 2) {
                mem_w16(rec + 32, 2640);
                m40 = 2641;
            } else {
                mem_w16(rec + 32, 2982);
                m40 = 2983;
            }
            mem_w16(rec + 40, m40);
            mem_w16(rec + 36, 5529);
            mem_w16(rec + 34, 5530);
            mem_w16(rec + 44, 5527);
            mem_w16(rec + 42, 5528);
            rec_flags_or(rec, 0x200);
        }
        return;
    }

    // Masked-head path (flag 0x1, byte 11): bytes 9, 12, 15, 18, 21 re-checked (< 3, 22, 4, 5, 12).
    s32 m_style = (s8)app[9];  // s5
    if (m_style < 0 || !(m_style < (s8)appearance_mask_style_limit()))
        m_style = 0;
    s32 m_shape = (s8)app[12];  // s6
    if (m_shape < 0 || !(m_shape < (s8)appearance_mask_shape_limit()))
        m_shape = 0;
    s32 m_face = (s8)app[15];  // s3
    if (m_face < 0 || !(m_face < (s8)appearance_mask_face_limit()))
        m_face = 0;
    s32 m_kind = (s8)app[18];  // s7
    if (m_kind < 0 || !(m_kind < (s8)appearance_mask_kind_limit()))
        m_kind = 0;
    s32 m_extra = (s8)app[21];  // s4
    if (m_extra < 0 || !(m_extra < (s8)appearance_mask_piece_limit()))
        m_extra = 0;

    u32 bo = (u32)((s32)(s8)build * 4);  // a2
    u32 so = 4u * (u32)(s16)m_style;      // a3
    u32 fo = 4u * (u32)(s16)m_face;       // a0
    // 0x80046764 [byte 18][byte 15][build][byte 9] -> {u16 +160, u16 +32, u16 +40}.
    u32 mrow = mem_u32(fo + mem_u32(0x80046764 + 4u * (u32)(s16)m_kind));
    u32 ment = mem_u32(so + mem_u32(bo + mrow));
    u32 fpal = 0x800468CC + fo;  // u32[byte 15] -> {?, u16 +34, u16 +42}
    mem_w16(rec + 34, mem_u16(mem_u32(fpal) + 2));
    mem_w16(rec + 42, mem_u16(mem_u32(fpal) + 4));
    mem_w16(rec + 160, mem_u16(ment + 0));
    mem_w16(rec + 32, mem_u16(ment + 2));
    mem_w16(rec + 40, mem_u16(ment + 4));
    if ((s16)m_extra != 0) {
        // 0x80046AC8 [byte 9][build][byte 21] -> {u16 mesh, u16 extra}: the extra head piece (slot 21) with
        // palette 6441, or a replacement +160 mesh when its second halfword is 0.
        u32 xp = 0x80046AC8 + so;
        u32 xe = mem_u32(4u * (u32)(s16)m_extra + mem_u32(bo + mem_u32(xp)));
        u16 h = mem_u16(xe + 2);
        mem_w16(rec + 170, h);
        if (h != 0) {
            u16 m = mem_u16(mem_u32(4u * (u32)(s16)m_extra + mem_u32(bo + mem_u32(xp))));
            mem_w16(rec + 172, 6441);
            mem_w16(rec + 168, m);
        } else {
            mem_w16(rec + 160, mem_u16(mem_u32(4u * (u32)(s16)m_extra + mem_u32(bo + mem_u32(xp)))));
        }
        if ((s16)m_extra == 7 || (s16)m_extra == 11)
            rec_flags_or(rec, 0x80);
    }
    mem_w16(rec + 164, 6441);
    mem_w16(rec + 36, 6441);
    mem_w16(rec + 44, 6441);
    {
        u32 sp = 0x80046828 + 4u * (u32)(s16)m_shape;  // u32[byte 12] -> {u16 +162, s16 +34, u16 +42}
        s16 cur42 = mem_s16(rec + 42);
        mem_w16(rec + 162, mem_u16(mem_u32(sp)));
        if (cur42 == 0) {
            mem_w16(rec + 42, mem_u16(mem_u32(sp) + 4));
            s16 h = mem_s16(mem_u32(sp) + 2);
            if (h != 0)
                mem_w16(rec + 34, (u16)h);
        }
    }
    mem_w16(rec + 582, 6441);
    mem_w16(rec + 580, mem_u16(0x80046880 + 2u * (u32)(s32)(s16)m_shape));  // u16[byte 12]
    // The four mask colours +593 - +596: bytes 19, 20, 22, 23 unless flag 0x800; 32 and up -> 0; 0 -> default
    // 0x80046AD4 [byte 12][i].
    if ((mem_u32(rec + 584) & 0x800) == 0) {
        mem_w8(rec + 593, app[19]);
        mem_w8(rec + 594, app[20]);
        mem_w8(rec + 595, app[22]);
        mem_w8(rec + 596, app[23]);
    }
    for (u32 i = 0; i < 4; i++) {
        u32 a = rec + 593 + i;
        if (!(mem_u8(a) < 32))
            mem_w8(a, 0);
        if (mem_s8(a) == 0)
            mem_w8(a, mem_u8(0x80046AD4 + (u32)((s32)(s16)m_shape * 4) + i));
    }
    mem_w8(rec + 604, (u8)m_shape);
    if ((s16)m_kind == 3)
        rec_flags_or(rec, 0x100);
}

// N64 0x8001A858: clears the slot's 624-byte model record `rec` (0x800A35D0 + 624 x slot) and fills it from the
// 62-byte appearance `app` (appearance_build). Called by wrestler_model_build.
void model_record_build(u8 *app, u32 rec) {
    mem_zero(rec, 624);  // bzero (boundary)
    appearance_build(app, rec);
}

// N64 0x8001A89C: does nothing (jr ra). wrestler_model_load calls it with the slot's 624-byte model record.
void model_record_nop(u32 rec) {
    (void)rec;
}

// N64 0x8001A8A4: for each part slot in the 0-ended s8 list `parts` (4-byte layer entries in `layers`, s16 file
// first) whose file is non-zero and whose slot type byte (s8 0x80046B2C[part slot]) is non-zero, loads layer file
// `file + 1` / palette `file` onto the part's sprite (part record 0x800A0740 + 1300 x slot + 52 x part slot), then
// recolours the band with the entry's colours (band_recolour):
//  - type 8: texture_stamp_layer(part, file + 1, file, band, 32 colours, yoff 0, row `row`), recolour at `band`;
//  - any other: texture_load(part, file + 1, file), recolour at band 0.
void layers_stamp(s16 slot, u32 layers, u32 parts, u8 band, s8 row) {
    const u32 slot_parts = 0x800A0740 + 1300u * (u32)(s32)slot;  // the slot's 25 part records of 52 bytes
    u32 e = layers;  // s1
    u32 p = parts;   // s0
    while (mem_s8(p) != 0) {
        const s16 file = mem_s16(e);
        if (file != 0) {
            const s32 ps = mem_s8(p);
            const s8 type = mem_s8(0x80046B2C + (u32)ps);  // s8 per part slot: the slot's texture type
            if (type != 0) {
                const u32 part = slot_parts + 52u * (u32)ps;
                if (type == 8) {
                    texture_stamp_layer(part, (u16)(s16)(file + 1), (u16)file, band, 32, 0, row);
                    band_recolour(slot, e, (s16)mem_s8(p), band);
                } else {
                    texture_load(part, (s16)(file + 1), file);
                    band_recolour(slot, e, (s16)mem_s8(p), 0);
                }
            }
        }
        p += 1;
        e += 4;
    }
}

// N64 0x8001AA0C: for each part slot in the 0-ended s8 list `parts` (4-byte layer entries in `layers`: s16 file,
// then s8 band index at +2) whose file is non-zero and whose slot type byte (0x80046B2C[part slot]) equals `type`:
//  - type 8: texture_stamp_layer(part, file + 1, file, band 96, 32 colours, 0, 0), then the palette's 16 colours at
//    entry 96 + 16 x band index are copied over entries 96-111 (mem_copy of 32 bytes inside the part's palette +36);
//  - otherwise: sprite_tex_overlay(part, file + 1, file, base 11, count 4, first (band index << 4) & 0xFF, mode =
//    the part palette's u16 +14 != 0).
void tone_layers_stamp(s16 slot, u32 layers, u32 parts, s8 type) {
    const u32 slot_parts = 0x800A0740 + 1300u * (u32)(s32)slot;  // s4
    u32 e = layers;          // s3
    u32 band_at = layers + 2;  // s1: the entry's s8 at +2
    u32 p = parts;           // s2
    while (mem_s8(p) != 0) {
        const s16 file = mem_s16(e);
        if (file != 0) {
            const s32 ps = mem_s8(p);
            const s8 t = mem_s8(0x80046B2C + (u32)ps);  // s8 per part slot: the slot's texture type
            if (t == type) {
                const u32 part = slot_parts + 52u * (u32)ps;  // s0
                if (t == 8) {
                    texture_stamp_layer(part, (u16)(s16)(file + 1), (u16)file, 96, 32, 0, 0);
                    const u32 pal = mem_u32(part + 36);  // the part's palette
                    mem_copy(pal + (u32)(((s32)mem_s8(band_at) << 5) + 192), pal + 192, 32);  // bcopy (boundary)
                } else {
                    const u32 pal = mem_u32(part + 36);  // the part's palette (lw 36(s0), read before the call)
                    const u16 h14 = mem_u16(pal + 14);   // its colour 7: non-zero gives mode 1
                    sprite_tex_overlay(part, (u16)(s16)(file + 1), (u16)file, 11, 4,
                                       (u8)((s32)mem_s8(band_at) << 4), (u8)(h14 != 0));
                }
            }
        }
        band_at += 4;
        p += 1;
        e += 4;
    }
}

// N64 0x8001AB84: builds the slot's body textures from its 624-byte model record `rec` (0x800A35D0 + 624 x slot):
// layered skin / attire textures, recolour bands, the palette keys written to 0x800804F0 + 64 x slot, and the
// extra colour pairs. Called by model_load_parts.
// - tone_layers_stamp(slot, rec + 404, list 0x80046B5C, type 8).
// - flags (rec + 584) & 0x10: five layers_stamp layer passes (rec + 472 twice, + 500, + 508, + 476) first.
// - a 17-entry layer list on the stack (sp+32): rec + 200 entry k, or rec + 268 entry k when its file is 0; then
//   entries 0-2 replaced by rec + 336 entries 0-2 where those are non-zero; layers_stamp(list 0x80046B5C, band 64).
// - entry 2 / 1 of that list non-zero and part 3 / 2's palette u16 +22 non-zero: rec s16 +412 / +408 cleared.
// - tone_layers_stamp(slot, rec + 404, list 0x80046B5C, type 4).
// - entry 2 non-zero: overlays on parts 3 and 2 (sprite_tex_overlay): with part 3's +32 header byte 63, files
//   3666 / 3665 and 3668 / 3667 (base 7, count 4) where the part's palette u16 +14 is 0; otherwise the record's
//   files (rec +26 / +28 on part 3, +18 / +20 on part 2; base 5, count 10) where u16 +10 / +8 is 0. Flag 0x800
//   swaps the palette file for 5961 and the first entry for 0.
// - three recolours (band_recolour) for the part slots in 0x80046BA0 whose rec s16 +2 + 8 x part slot is non-zero,
//   with the colour pair rec + 612 + 2k.
// - flags & 0x10 clear: the five layer passes of step 2 here instead; then passes rec + 532 (row 43 with flag 8),
//   rec + 516, rec + 524.
// - flag 0x40: parts 7 and 14 flipped (sprite_flip_x).
// - a second stack list: entry k's file zeroed, then rec + 336 entry k where part slot 0x80046B5C[k] has type 8;
//   layers_stamp(list 0x80046B5C, band 224).
// - ten layer_palette_keys scans into 0x800804FC + 64 x slot (+0, +4, +48, +8, +12, +16, +24, +28, +32, +36), each
//   result byte to 0x800804F0 + 64 x slot (+0, +1, +11, +2, +3, +4, +6, +7, +8, +9; +5 cleared), some followed by
//   a ramp_colour_pair override under a flag bit.
// - flag 1: byte +10 = 15 and mask_colours_set; otherwise byte +10 = 0.
void model_build_textures(s16 slot, u32 rec) {
    const s32 s = slot;
    // ? sp+32 (17 four-byte layer entries) and sp+104 (a band_recolour layer entry whose colours are at sp+106) are
    // on the N64 stack, which has no address here; A_STACK + the same offsets stands in for them, as slot_load_a
    // does. The callees (layers_stamp, band_recolour) read them from RDRAM.
    const u32 list = A_STACK + 32;
    const u32 pair = A_STACK + 104;
    const u32 slot_parts = 0x800A0740 + 1300u * (u32)s;  // the slot's 25 part records of 52 bytes

    tone_layers_stamp((s16)s, rec + 404, 0x80046B5C, 8);
    if (mem_u32(rec + 584) & 0x10) {
        layers_stamp((s16)s, rec + 472, 0x80046B80, 192, 0);
        layers_stamp((s16)s, rec + 472, 0x80046B84, 192, 0);
        layers_stamp((s16)s, rec + 500, 0x80046B78, 128, 0);
        layers_stamp((s16)s, rec + 508, 0x80046B7C, 128, 0);
        layers_stamp((s16)s, rec + 476, 0x80046B70, 160, 0);
    }

    // The first layer list: rec + 200 entry k, or rec + 268 entry k when the first's file (its s16) is 0.
    for (u32 k = 0; k < 17; k++) {
        mem_w32(list + 4 * k, mem_u32(rec + 200 + 4 * k));
        if (mem_s16(list + 4 * k) == 0)
            mem_w32(list + 4 * k, mem_u32(rec + 268 + 4 * k));
    }
    for (u32 k = 0; k < 3; k++) {
        if (mem_s16(rec + 336 + 4 * k) != 0)
            mem_w32(list + 4 * k, mem_u32(rec + 336 + 4 * k));
    }
    layers_stamp((s16)s, list, 0x80046B5C, 64, 0);
    if (mem_s16(list + 8) != 0) {  // sp+40
        if (mem_u16(mem_u32(slot_parts + 3 * 52 + 36) + 22) != 0)  // 0x800A0800: part 3's palette
            mem_w16(rec + 412, 0);
    }
    if (mem_s16(list + 4) != 0) {  // sp+36
        if (mem_u16(mem_u32(slot_parts + 2 * 52 + 36) + 22) != 0)  // 0x800A07CC: part 2's palette
            mem_w16(rec + 408, 0);
    }
    tone_layers_stamp((s16)s, rec + 404, 0x80046B5C, 4);

    if (mem_s16(list + 8) != 0) {
        const u32 part3 = slot_parts + 3 * 52;  // 0x800A07DC
        const u32 part2 = slot_parts + 2 * 52;  // 0x800A07A8
        if (mem_u8(mem_u32(part3 + 32)) == 63) {  // 0x800A07FC: part 3's texture, header byte 0
            if (mem_u16(mem_u32(part3 + 36) + 14) == 0) {
                if (!(mem_u32(rec + 584) & 0x800))
                    sprite_tex_overlay(part3, 3666, 3665, 7, 4, (u8)((s32)mem_s8(rec + 591) << 4), 0);
                else
                    sprite_tex_overlay(part3, 3666, 5961, 7, 4, 0, 0);
            }
            if (mem_u16(mem_u32(part2 + 36) + 14) == 0) {
                if (!(mem_u32(rec + 584) & 0x800))
                    sprite_tex_overlay(part2, 3668, 3667, 7, 4, (u8)((s32)mem_s8(rec + 591) << 4), 0);
                else
                    sprite_tex_overlay(part2, 3668, 5961, 7, 4, 0, 0);
            }
        } else {
            if (mem_u16(mem_u32(part3 + 36) + 10) == 0) {
                if (!(mem_u32(rec + 584) & 0x800))
                    sprite_tex_overlay(part3, (u16)mem_s16(rec + 26), (u16)mem_s16(rec + 28), 5, 10,
                                       (u8)((s32)mem_s8(rec + 591) << 4), 0);
                else
                    sprite_tex_overlay(part3, (u16)mem_s16(rec + 26), 5961, 5, 10, 0, 0);
            }
            if (mem_u16(mem_u32(part2 + 36) + 8) == 0) {
                if (!(mem_u32(rec + 584) & 0x800))
                    sprite_tex_overlay(part2, (u16)mem_s16(rec + 18), (u16)mem_s16(rec + 20), 5, 10,
                                       (u8)((s32)mem_s8(rec + 591) << 4), 0);
                else
                    sprite_tex_overlay(part2, (u16)mem_s16(rec + 18), 5961, 5, 10, 0, 0);
            }
        }
    }

    // Three recolours: part slots from the s8 list 0x80046BA0, colours from rec + 612 + 2k.
    u32 ps_at = 0x80046BA0;
    for (u32 k = 0; k < 3; k++) {
        const s32 ps = mem_s8(ps_at);
        if (mem_s16(rec + (u32)(ps << 3) + 2) != 0) {
            for (u32 b = 0; b < 2; b++)
                mem_w8(pair + 2 + b, mem_u8(rec + 612 + 2 * k + b));
            band_recolour((s16)s, pair, (s16)mem_s8(ps_at), 0);
        }
        ps_at += 1;
    }

    if (!(mem_u32(rec + 584) & 0x10)) {
        layers_stamp((s16)s, rec + 472, 0x80046B80, 192, 0);
        layers_stamp((s16)s, rec + 472, 0x80046B84, 192, 0);
        layers_stamp((s16)s, rec + 500, 0x80046B78, 128, 0);
        layers_stamp((s16)s, rec + 508, 0x80046B7C, 128, 0);
        layers_stamp((s16)s, rec + 476, 0x80046B70, 160, 0);
    }
    layers_stamp((s16)s, rec + 532, 0x80046B90, 192, (mem_u32(rec + 584) & 0x8) ? (s8)0x2B : (s8)0);
    layers_stamp((s16)s, rec + 516, 0x80046B88, 160, 0);
    layers_stamp((s16)s, rec + 524, 0x80046B8C, 160, 0);
    if (mem_u32(rec + 584) & 0x40) {
        sprite_flip_x(slot_parts + 7 * 52);   // 0x800A08AC: part 7
        sprite_flip_x(slot_parts + 14 * 52);  // 0x800A0A18: part 14
    }

    // The second layer list: only the file halfword is cleared (the halfword after it keeps the first list's
    // value), then rec + 336 entry k where part slot 0x80046B5C[k] has type 8. k runs to 16 whatever the list's
    // terminator (the original reads 17 bytes of 0x80046B5C).
    for (u32 k = 0; k < 17; k++) {
        mem_w16(list + 4 * k, 0);
        const s32 ps = mem_s8(0x80046B5C + k);
        if (mem_s8(0x80046B2C + (u32)ps) == 8)
            mem_w32(list + 4 * k, mem_u32(rec + 336 + 4 * k));
    }
    layers_stamp((s16)s, list, 0x80046B5C, 224, 0);

    // Palette keys: colours to 0x800804FC + 64 x slot, scan bits to the bytes 0x800804F0 + 64 x slot.
    const u32 keys = 0x800804F0 + 64u * (u32)s;  // u8[12] per slot: layer_palette_keys channel bits
    const u32 cols = 0x800804FC + 64u * (u32)s;  // u16 pairs per slot: the key colours
    mem_w8(keys + 0, layer_palette_keys((s16)s, rec + 200, 0x80046B5C, cols + 0));
    if (mem_u32(rec + 584) & 0x1000)
        ramp_colour_pair(0x80043E40 + 2u * mem_u8(rec + 597), cols + 0);
    mem_w8(keys + 1, layer_palette_keys((s16)s, rec + 268, 0x80046B5C, cols + 4));
    if (mem_u32(rec + 584) & 0x2000)
        ramp_colour_pair(0x80044C7C + 2u * mem_u8(rec + 598), cols + 4);
    mem_w8(keys + 11, layer_palette_keys((s16)s, rec + 336, 0x80046B5C, cols + 48));
    if (mem_u32(rec + 584) & 0x4000)
        ramp_colour_pair(0x80045260 + 2u * mem_u8(rec + 599), cols + 48);
    mem_w8(keys + 2, layer_palette_keys((s16)s, rec + 476, 0x80046B70, cols + 8));
    mem_w8(keys + 3, layer_palette_keys((s16)s, rec + 500, 0x80046B78, cols + 12));
    mem_w8(keys + 4, layer_palette_keys((s16)s, rec + 508, 0x80046B7C, cols + 16));
    mem_w8(keys + 5, 0);
    mem_w8(keys + 6, layer_palette_keys((s16)s, rec + 472, 0x80046B84, cols + 24));
    if (mem_u32(rec + 584) & 0x8000)
        ramp_colour_pair(0x8004544C + 2u * mem_u8(rec + 600), cols + 24);
    mem_w8(keys + 7, layer_palette_keys((s16)s, rec + 516, 0x80046B88, cols + 28));
    if (mem_u32(rec + 584) & 0x20000)
        ramp_colour_pair(0x800454E4 + 2u * mem_u8(rec + 601), cols + 28);
    mem_w8(keys + 8, layer_palette_keys((s16)s, rec + 524, 0x80046B8C, cols + 32));
    if (mem_u32(rec + 584) & 0x40000)
        ramp_colour_pair(0x800454E4 + 2u * mem_u8(rec + 602), cols + 32);  // same table as the previous one
    mem_w8(keys + 9, layer_palette_keys((s16)s, rec + 532, 0x80046B90, cols + 36));
    if (mem_u32(rec + 584) & 0x10000)
        ramp_colour_pair(0x80045864 + 2u * mem_u8(rec + 603), cols + 36);
    if (!(mem_u32(rec + 584) & 0x1)) {
        mem_w8(keys + 10, 0);
    } else {
        mem_w8(keys + 10, 15);
        mask_colours_set((s16)s, rec);
    }
}

// N64 0x8001B5B4: builds the slot's head / face textures from its 624-byte model record `rec`. Called by
// model_load_parts.
// - flag 1 (rec + 584): head_ramps_apply (ramp palettes from files 6442 / 6443), then ramp_band_apply for the four ramp
//   indices rec s8 +593..596 into bands 2-5; with A_TLUT_GREYSCALE == 1 the palettes of the part slots in the
//   0-ended s8 list 0x80046B98 are greyed (tlut_greyscale, 256 colours). Done.
// - otherwise: flag 0x200 recolours parts 5 and 4 with the entry at rec + 344; then texture_stamp_layer passes on
//   parts 5, 4 and 20 from the record's file pairs (+548, +568, +572, +552, +560, +564, +576, +556), the +564 /
//   +576 layers before +556 unless their file's flag byte (0x80046118[file - 6378]) has bit 2, then after it.
void model_build_head_textures(s16 slot, u32 rec) {
    const s32 s = slot;
    const u32 slot_parts = 0x800A0740 + 1300u * (u32)s;  // s4
    const u32 flags = mem_u32(rec + 584);
    if (flags & 0x1) {
        head_ramps_apply((s16)s, rec);
        for (u32 k = 0; k < 4; k++)
            ramp_band_apply((s16)s, (s16)mem_s8(rec + 593 + k), (u8)(k + 2));
        if (mem_u16(A_TLUT_GREYSCALE) != 1)
            return;
        if (mem_s8(0x80046B98) == 0)  // s8[]: 0-ended part slot list (the ramp-coloured parts)
            return;
        u32 p = 0x80046B98;
        do {
            const s32 ps = mem_s8(p);
            const u32 pal = mem_u32(0x800A0764 + 1300u * (u32)s + 52u * (u32)ps);  // part record +36
            if (pal != 0)
                tlut_greyscale(pal, 256);
            p += 1;
        } while (mem_s8(p) != 0);
        return;
    }
    if (flags & 0x200) {
        // ? sp+32 holds the copied layer entry; A_STACK + 32 stands in for it (band_recolour reads it from RDRAM).
        const u32 entry = A_STACK + 32;
        mem_w32(entry, mem_u32(rec + 344));
        band_recolour((s16)s, entry, 5, 0);
        band_recolour((s16)s, entry, 4, 0);
    }
    const u32 part5 = slot_parts + 260;    // part 5
    const u32 part4 = slot_parts + 208;    // part 4
    const u32 part20 = slot_parts + 1040;  // part 20
    texture_stamp_layer(part5, (u16)mem_s16(rec + 548), (u16)mem_s16(rec + 550), 32, 32, 0, 0);
    texture_stamp_layer(part5, (u16)mem_s16(rec + 568), (u16)mem_s16(rec + 570), 128, 48, 0, 0);
    texture_stamp_layer(part4, (u16)mem_s16(rec + 572), (u16)mem_s16(rec + 574), 128, 48, 0, 0);
    texture_stamp_layer(part4, (u16)mem_s16(rec + 552), (u16)mem_s16(rec + 554), 32, 15, 0, 0);
    texture_stamp_layer(part20, (u16)mem_s16(rec + 560), (u16)mem_s16(rec + 562), 64, 32,
                        (s8)(mem_u8(rec + 588) + 32), 0);
    // u8 0x80046118[file - 6378]: per-file flags; bit 2 puts the layer after the +556 one.
    const u16 file_a = mem_u16(rec + 564);
    const s32 ia = (s16)(file_a - 6378);  // s3
    if (!(mem_u8(0x80046118 + (u32)ia) & 0x2))
        texture_stamp_layer(part20, file_a, (u16)mem_s16(rec + 566), 128, 48, mem_s8(rec + 589), 0);
    const u16 file_b = mem_u16(rec + 576);
    const s32 ib = (s16)(file_b - 6378);  // s1
    if (!(mem_u8(0x80046118 + (u32)ib) & 0x2))
        texture_stamp_layer(part20, file_b, (u16)mem_s16(rec + 578), 128, 48, mem_s8(rec + 590), 0);
    texture_stamp_layer(part20, (u16)mem_s16(rec + 556), (u16)mem_s16(rec + 558), 32, 29, 0, 0);
    if (mem_u8(0x80046118 + (u32)ia) & 0x2)
        texture_stamp_layer(part20, (u16)mem_s16(rec + 564), (u16)mem_s16(rec + 566), 128, 48, mem_s8(rec + 589), 0);
    if (mem_u8(0x80046118 + (u32)ib) & 0x2)
        texture_stamp_layer(part20, (u16)mem_s16(rec + 576), (u16)mem_s16(rec + 578), 128, 48, mem_s8(rec + 590), 0);
}

// N64 0x8001B93C: copies ramp `ramp` (16 colours, 32 bytes at 0x800800F0 + 32 x ramp) into band `band` (entries
// 16 x band..) of the palette of each part slot in the 0-ended s8 list 0x80046B98 that has one. Loads the ramps
// (file 3664) into 0x800800F0 first when 0x80046BC4 is set, and clears it.
void ramp_band_apply(s16 slot, s16 ramp, u8 band) {
    if (mem_u32(0x80046BC4) != 0) {  // ramps pending (No Mercy A_RAMP_PENDING)
        u32 info[4];  // sp+16: file_read's record
        file_read(info, 3664, 0x800800F0);
        mem_w32(0x80046BC4, 0);
    }
    if (mem_s8(0x80046B98) == 0)
        return;
    const s32 src_off = (s32)ramp << 5;   // s2
    const u32 dst_off = (u32)band << 5;   // s1
    u32 p = 0x80046B98;
    do {
        const s32 ps = mem_s8(p);
        const u32 pal = mem_u32(0x800A0764 + 1300u * (u32)(s32)slot + 52u * (u32)ps);  // part record +36
        if (pal != 0)
            mem_copy(0x800800F0 + (u32)src_off, pal + dst_off, 32);  // bcopy (boundary)
        p += 1;
    } while (mem_s8(p) != 0);
}

// N64 0x8001BA40: loads the two ramp files 6442 and 6443 into heap buffers in turn and copies one 16-colour ramp
// of each into the palettes of the part slots in the 0-ended s8 list 0x80046B98: file 6442's ramp rec s8 +592 into
// band 1 (palette +32), then file 6443's ramp rec s8 +591 into band 0. With flag 0x800 (rec + 584) both passes
// fill band 0 (palette +0..+31) with colour 0x0001 instead: the first pass's fill does not step to +32
// (0x8001BB30), so band 1 is left untouched. Each buffer is freed after its pass.
void head_ramps_apply(s16 slot, u32 rec) {
    const s32 ramp0 = mem_s8(rec + 591);  // s7
    const s32 ramp1 = mem_s8(rec + 592);  // s4
    u32 look[4];   // sp+16: file_lookup's record (look[2], sp+24, the unpacked size)
    u32 info1[4];  // sp+32: file_read's record
    u32 info2[4];  // sp+48
    file_lookup(look, 6442);
    u32 buf = heap_alloc(look[2]);
    file_read(info1, 6442, buf);
    if (mem_s8(0x80046B98) != 0) {
        const u32 src_off = (u32)((s32)(s16)ramp1 << 5);
        u32 p = 0x80046B98;
        do {
            const s32 ps = mem_s8(p);
            const u32 pal = mem_u32(0x800A0764 + 1300u * (u32)(s32)slot + 52u * (u32)ps);  // part record +36
            if (pal != 0) {
                if (mem_u32(rec + 584) & 0x800) {
                    for (u32 j = 0; j < 16; j++)
                        mem_w16(pal + 2 * j, 1);  // band 0, not band 1: the fill does not step to +32 (as the original)
                } else {
                    mem_copy(buf + src_off, pal + 32, 32);  // bcopy (boundary)
                }
            }
            p += 1;
        } while (mem_s8(p) != 0);
    }
    heap_free(buf);
    file_lookup(look, 6443);
    buf = heap_alloc(look[2]);
    file_read(info2, 6443, buf);
    if (mem_s8(0x80046B98) != 0) {
        const u32 src_off = (u32)((s32)(s16)ramp0 << 5);
        u32 p = 0x80046B98;
        do {
            const s32 ps = mem_s8(p);
            const u32 pal = mem_u32(0x800A0764 + 1300u * (u32)(s32)slot + 52u * (u32)ps);
            if (pal != 0) {
                if (mem_u32(rec + 584) & 0x800) {
                    for (u32 j = 0; j < 16; j++)
                        mem_w16(pal + 2 * j, 1);  // ? the same band 0 entries the copy below writes
                } else {
                    mem_copy(buf + src_off, pal, 32);  // bcopy (boundary)
                }
            }
            p += 1;
        } while (mem_s8(p) != 0);
    }
    heap_free(buf);
}

// N64 0x8001C0D4: writes two colours to `out` (u16[2]): for i 0, 1 the ramp colour at 0x80080104 + 32 x
// (s8 `pair`[i]) (shade 10 of that ramp in the ramp table at 0x800800F0). Loads the ramps (file 3664) first when
// 0x80046BC4 is set, and clears it.
void ramp_colour_pair(u32 pair, u32 out) {
    if (mem_u32(0x80046BC4) != 0) {  // ramps pending (No Mercy A_RAMP_PENDING)
        u32 info[4];  // sp+16
        file_read(info, 3664, 0x800800F0);
        mem_w32(0x80046BC4, 0);
    }
    for (u32 i = 0; i < 2; i++)
        mem_w16(out + 2 * i, mem_u16(0x80080104 + (u32)((s32)mem_s8(pair + i) << 5)));
}

// N64 0x8001C160: writes four colours to u16[4] 0x80080524 + 64 x slot: colour i is the ramp colour at
// 0x80080104 + 32 x s8 0x80046AD4[4 x (rec u8 +604) + i]. Loads the ramps (file 3664) first when 0x80046BC4 is set,
// and clears it.
void mask_colours_set(s16 slot, u32 rec) {
    if (mem_u32(0x80046BC4) != 0) {  // ramps pending (No Mercy A_RAMP_PENDING)
        u32 info[4];  // sp+16
        file_read(info, 3664, 0x800800F0);
        mem_w32(0x80046BC4, 0);
    }
    const u32 out = 0x80080524 + (u32)((s32)slot << 6);  // u16[4] per slot (64-byte stride)
    for (u32 i = 0; i < 4; i++) {
        const u32 idx = 4u * mem_u8(rec + 604) + i;
        const s32 ramp = mem_s8(0x80046AD4 + idx);  // s8[][4]: ramp indices per colour set
        mem_w16(out + 2 * i, mem_u16(0x80080104 + (u32)(ramp << 5)));
    }
}

// N64 0x8001C210: clears the 62-byte appearance `appearance` (the stand-in when the roster name is <= 0). `name`
// and `bank` are not read.
void appearance_fixed(s16 name, s16 bank, u8 *appearance) {
    (void)name;
    (void)bank;
    // ? The appearance is a host array here (the callers' stack); bzero (the boundary) works on RDRAM, so the
    // clear runs on the stand-in A_STACK + 16 and is copied into the host array.
    mem_zero(A_STACK + 16, 62);  // bzero (boundary)
    for (u32 i = 0; i < 62; i++)
        appearance[i] = mem_u8(A_STACK + 16 + i);
}

// N64 0x8001C230: returns 4 (appearance_build's upper bound for the record's s8 +591).
s32 appearance_tone_limit() {
    return 4;
}

// N64 0x8001C238: returns the constant 8. Takes no arguments the code reads; probably one entry of a table of
// per-case value getters (its neighbours 0x8001C240..0x8001C2F8 are the same shape).
s32 appearance_hair_colour_limit() {
    return 8;
}

// N64 0x8001C240: returns the constant 9 (a constant getter like appearance_hair_colour_limit).
s32 appearance_body_limit() {
    return 9;
}

// N64 0x8001C248: returns the constant 121 (a constant getter like appearance_hair_colour_limit).
s32 appearance_lower_limit(s32 /*body*/) {
    return 121;
}

// N64 0x8001C250: looks up record pointer `idx` (sign-extended byte) in the word table at 0x80044160 and returns 1
// when either its s16 at +4 or its s16 at +2 is non-zero, else 52. The first argument (a0) is not read.
s32 appearance_upper_limit(s8, s8 idx) {  // a0 (body) not read
    // ? the original does not check idx; the table 0x80044160 holds N64 pointers to records with s16 fields +2 / +4
    u32 rec = mem_u32(0x80044160u + (u32)((s32)idx * 4));
    if (mem_s16(rec + 4) != 0)
        return 1;
    if (mem_s16(rec + 2) == 0)
        return 52;
    return 1;
}

// N64 0x8001C284: as appearance_upper_limit (record `idx` from the table at 0x80044160; 1 when its s16 +4 or +2 is
// non-zero), but when both are zero it returns 29 if the low byte of `flag` is non-zero, else 32.
s32 appearance_head_wear_limit(s8 flag, s8 idx) {
    // ? the original does not check idx; the table 0x80044160 holds N64 pointers to records with s16 fields +2 / +4
    u32 rec = mem_u32(0x80044160u + (u32)((s32)idx * 4));
    if (mem_s16(rec + 4) != 0)
        return 1;
    if (mem_s16(rec + 2) != 0)
        return 1;
    if (flag != 0)  // sll a0, 24: only the low byte is tested
        return 29;
    return 32;
}

// N64 0x8001C2C8: returns the constant 8 (a constant getter like appearance_hair_colour_limit).
s32 appearance_byte30_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/) {
    return 8;
}

// N64 0x8001C2D0: returns the constant 4 (a constant getter like appearance_hair_colour_limit).
s32 appearance_byte33_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/) {
    return 4;
}

// N64 0x8001C2D8: returns the constant 14 (a constant getter like appearance_hair_colour_limit).
s32 appearance_byte42_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/) {
    return 14;
}

// N64 0x8001C2E0: returns the constant 16 (a constant getter like appearance_hair_colour_limit).
s32 appearance_byte45_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/) {
    return 16;
}

// N64 0x8001C2E8: returns the constant 52 (a constant getter like appearance_hair_colour_limit).
s32 appearance_byte51_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/) {
    return 52;
}

// N64 0x8001C2F0: returns the constant 16 (a constant getter like appearance_hair_colour_limit).
s32 appearance_byte39_limit() {
    return 16;
}

// N64 0x8001C2F8: returns the constant 5 (a constant getter like appearance_hair_colour_limit).
s32 appearance_head_style_limit() {
    return 5;
}

// N64 0x8001C300: the option count 110 for one appearance field (wrestler model build, appearance_build at
// 0x80019F20, called with the appearance's s8 +9 and compared as s8 against its +12). Takes no argument it reads.
s32 appearance_face_limit(s32 /*style*/) {
    return 110;
}

// N64 0x8001C308: the option count 16 for one appearance field (appearance_build at 0x80019F6C).
s32 appearance_face_kind_limit(s32 /*style*/, s32 /*shape*/) {
    return 16;
}

// N64 0x8001C310: the option count for an appearance field that depends on the part chosen by `part` (the
// appearance's s8 +15): 1 when that part's record (pointer table 0x80046008[part]) has a non-zero s16 at +4, else
// 110 (appearance_build at 0x8001A06C, which only calls it when that s16 is 0). `a0` / `a1` (the appearance's +9 / +12)
// are passed but not read.
s32 appearance_byte18_limit(s32 a0, s32 a1, s32 part) {
    (void)a0;
    (void)a1;
    const s32 idx = (s32)(s8)part;  // sll 24 / sra 22: the low byte, sign-extended, times 4
    const u32 rec = mem_u32(0x80046008 + 4 * (u32)idx);  // u32[]: part record pointers (also read by appearance_build)
    if (mem_s16(rec + 4) != 0)
        return 1;
    return 110;
}

// N64 0x8001C33C: the option count 32 for one appearance field (appearance_build at 0x8001A128).
s32 appearance_hair_limit(s32 /*style*/, s32 /*shape*/) {
    return 32;
}

// N64 0x8001C344: the option count 32 for one appearance field (appearance_build at 0x80018D18).
s32 appearance_face_detail_limit(s32 /*style*/, s32 /*shape*/) {
    return 32;
}

// N64 0x8001C34C: the option count 32 for one appearance field (appearance_build at 0x80018D50).
s32 appearance_face_detail2_limit(s32 /*style*/, s32 /*shape*/) {
    return 32;
}

// N64 0x8001C354: the option count 3 for one appearance field (appearance_build at 0x8001A4F0).
s32 appearance_mask_style_limit() {
    return 3;
}

// N64 0x8001C35C: the option count 22 for one appearance field (appearance_build at 0x8001A524).
s32 appearance_mask_shape_limit() {
    return 22;
}

// N64 0x8001C364: the option count 4 for one appearance field (appearance_build at 0x8001A558).
s32 appearance_mask_face_limit() {
    return 4;
}

// N64 0x8001C36C: the option count 5 for one appearance field (appearance_build at 0x8001A58C).
s32 appearance_mask_kind_limit() {
    return 5;
}

// N64 0x8001C374: the option count 12 for one appearance field (no jal to it found in appearance_build's listing).
s32 appearance_mask_piece_limit() {
    return 12;
}

// N64 0x8001E6FC: the per-ring-variant value s16 0x80047B54[variant] (variant s16 0x800869D2). The camera presets
// compare it with 4.
s16 arena_variant_kind() {
    return mem_s16(0x80047B54 + 2 * (u32)(s32)mem_s16(0x800869D2));
}

// N64 0x800218AC: frees what arena_props_build (vp_hud_bars.cpp, really the arena props) built: the seven scenery objects
// (scenery_object_free, each display-list slot zeroed after), the four vertex rings 0x80089350 (vtx_ring_free), the four
// meshes 0x800893E0 with their pools 0x80089470 (mesh_free, gfx_pool_free), the four textures 0x80089420
// (tex_file_free), the 26 effect frames 0x80088F00 and the two texture pairs 0x80089820 / 0x80089828
// (ptr_pair_free). The render nodes are left alone. Like No Mercy's arena_props_free (0x80024AE4), with no
// context-2/3 models and the effect frames freed last.
void arena_props_free() {
    scenery_object_free(0x80087638, mem_u32(0x800873A0), 2);
    mem_w32(0x800873A0, 0);
    scenery_object_free(0x80087598, mem_u32(0x8008739C), 2);
    mem_w32(0x8008739C, 0);
    scenery_object_free(0x800873B8, mem_u32(0x800873A4), 3);
    mem_w32(0x800873A4, 0);
    scenery_object_free(0x80087458, mem_u32(0x800873A8), 3);
    mem_w32(0x800873A8, 0);
    scenery_object_free(0x80087600, mem_u32(0x80087394), 1);
    mem_w32(0x80087394, 0);
    scenery_object_free(0x80087530, mem_u32(0x80087390), 2);
    mem_w32(0x80087390, 0);
    scenery_object_free(0x800874F8, mem_u32(0x80087398), 1);
    mem_w32(0x80087398, 0);

    for (u32 i = 0; i < 4; i++)
        vtx_ring_free(0x80089350 + 36 * i);  // vertex rings
    for (u32 i = 0; i < 4; i++) {
        mesh_free(0x800893E0 + 16 * i);
        gfx_pool_free(0x80089470 + 16 * i);
    }
    for (u32 i = 0; i < 4; i++)
        tex_file_free(0x80089420 + 20 * i);
    for (u32 i = 0; i < 26; i++)
        ptr_pair_free(0x80088F00 + 8 * i);  // effect frames
    ptr_pair_free(0x80089820);
    ptr_pair_free(0x80089828);
}

}  // namespace vpw2
