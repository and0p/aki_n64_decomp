// wm_main_unsorted.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_unsorted.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x800009A0: returns block `p` (the address heap_alloc handed out, 16 bytes past the block header) to the heap.
// Nothing for p == 0. Clears header words +8 / +12 with no check of them, finds the free block it follows (K&R: from
// the rover 0x8003BAB0, stopping where blk lies between q and q->next, or at the list's wrap point when blk lies past
// either end), merges with the next free block if adjacent, then with the previous one if adjacent (else links in
// after it). The rover becomes the previous block; the block count 0x8009E988 goes down.
// - header words +8 / +12 cleared, blk = p - 16
// - the walk from the rover
// - merge with (or link to) the next block, then merge into (or link from) the previous one
// - rover = previous block, count - 1
void heap_free(u32 p) {
    if (p == 0)
        return;
    u32 q = mem_u32(0x8003BAB0);  // heap rover (No Mercy's A_HEAP_ROVER)
    mem_w32(p - 8, 0);
    mem_w32(p - 4, 0);
    u32 blk = p - 16;
    for (;;) {
        if (q < blk && blk < mem_u32(q))
            break;
        u32 next = mem_u32(q);
        if (q < next) {
            q = next;
            continue;
        }
        if (q < blk || blk < next)
            break;
        q = next;
    }
    u32 units = mem_u32(blk + 4);
    u32 next = mem_u32(q);
    if (blk + (units << 4) == next) {
        // the next free block is adjacent: absorb it
        mem_w32(blk + 4, units + mem_u32(next + 4));
        mem_w32(blk, mem_u32(mem_u32(q)));
    } else {
        mem_w32(blk, next);
    }
    u32 q_units = mem_u32(q + 4);
    if (q + (q_units << 4) == blk) {
        // adjacent to the previous free block: that one absorbs blk
        mem_w32(q + 4, q_units + mem_u32(blk + 4));
        mem_w32(q, mem_u32(blk));
    } else {
        mem_w32(q, blk);
    }
    s32 count = mem_s32(0x8009E988);  // heap block count (No Mercy's A_HEAP_COUNT)
    mem_w32(0x8003BAB0, q);           // heap rover
    mem_w32(0x8009E988, (u32)(count - 1));
}

// N64 0x80003BD4: sets the songs' master volume: ignored when (s8)vol is negative; above 87 it is 87. Stores
// vol << 8 (low byte | 0xFF when nonzero) at s16 0x800571F4 and hands it to func_80022B48(2, ...).
void music_master_volume_set(s32 vol) {
    s32 v = vol;
    s32 b = (s8)vol;
    if (b < 0)
        return;
    if (!(b < 88))
        v = 87;
    s32 w = (s32)((u32)v << 24) >> 16;  // (s8)v << 8
    mem_w16(0x800571F4, (u16)w);  // songs master volume (No Mercy's A_MUSIC_MASTER)
    if (w != 0)
        mem_w16(0x800571F4, (u16)(w | 0xFF));
    func_80022B48(2, mem_s16(0x800571F4));
}

// N64 0x80003C48: sets the music volume (word 0x8003BAE4) and the music handle's volume (func_800231E4) when it
// changes. (s16)vol below 0 is 0, above 256 is 256.
void music_volume_set(s32 vol) {
    s32 v = vol;
    s32 s = (s16)vol;
    if (s < 0)
        v = 0;
    else if (!(s < 257))
        v = 256;
    v = (s16)v;
    if (v == mem_s32(0x8003BAE4))  // music volume (No Mercy: A_MUSIC_VOL), a word here
        return;
    u32 handle = mem_u32(0x8003BAE0);  // music handle
    mem_w32(0x8003BAE4, (u32)v);       // stored in the jal delay slot: before the call
    func_800231E4(handle, (s16)v);
}

// N64 0x80003CAC: does nothing.
void nullsub_1(s32 value) {
    (void)value;
}

// N64 0x80004228: the game's atan2: the angle of (y, x) measured so that y == 0 gives 0 for x >= 0 and pi for
// x < 0. Otherwise t = x / y, folded into [-1, 1] by t = 1 / t (remembering which side), atan(t) by an 8-term
// continued fraction t / (1 + K) with K from k = 8 down to 1: K = k*k*t*t / (2k + 1 + K) (k stepped in f64),
// unfolded by +-pi/2 - a; then pi/2 - a for y > 0 and -(a + pi/2) for y < 0.
// - y == 0: 0 or pi by the sign of x
// - t = x / y and the fold (the asm repeats this block for each sign of y, with its own copies of the constants)
// - the continued fraction, the unfold, the quadrant
f32 atan2f_n64(f32 y, f32 x) {
    if ((f64)y == 0.0) {
        if (0.0 <= (f64)x)
            return 0.0f;
        return 3.14159274f;  // 0x40490FDB
    }
    bool y_pos = 0.0 <= (f64)y;
    f32 t = x / y;
    s32 fold = 0;
    if (1.0 < (f64)t) {  // 0x8004A830 / 0x8004A858 (f64 1.0)
        t = 1.0f / t;
        fold = 1;
    }
    if ((f64)t < -1.0) {  // 0x8004A838 / 0x8004A860 (f64 -1.0)
        t = 1.0f / t;
        fold = -1;
    }
    f32 k = 8.0f;
    f32 frac = 0.0f;
    for (s32 n = 8; n > 0; n--) {
        f32 num = k * k;
        f32 den = k + k;
        num = num * t;
        f64 k_next = (f64)k - 1.0;
        den = den + 1.0f;
        num = num * t;
        den = den + frac;
        k = (f32)k_next;
        frac = num / den;
    }
    f32 a = t / (frac + 1.0f);
    f32 r;
    if (fold > 0)
        r = (f32)(1.5707963267948966 - (f64)a);  // 0x8004A840 / 0x8004A868
    else if (fold == 0)
        r = a;
    else
        r = (f32)(-1.5707963267948966 - (f64)a);  // 0x8004A848 / 0x8004A870
    if (y_pos)
        return (f32)(1.5707963267948966 - (f64)r);  // 0x8004A850
    return (f32)(-((f64)r + 1.5707963267948966));  // 0x8004A878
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
// text_release are inline; the pool and the slot table are freed too.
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

// N64 0x80009964: the 66-byte name record of (character, b) (attire_get), its first string (+0).
u32 string_get_a(s32 character, s32 b) {  // both passed on in full (a0 / a1 untouched)
    return attire_get(character, b);
}

// N64 0x80009980: the name record of (character, bank) (attire_get) + 29: its second string.
u32 string_get(s32 character, u32 bank) {
    return attire_get(character, (s32)bank) + 29;
}

// N64 0x800099A0: the name record of (name, bank) (attire_get) + 45: its third field (the packed appearance the
// models code unpacks).
u32 profile_appearance(s32 name, s32 bank) {
    return attire_get(name, bank) + 45;
}

// N64 0x80009A34: a byte 0-255 for a name id (the models code passes it on with the appearance). With the word
// 0x8004138C clear: the position i of id among the 40 u16 ids at A_ENTRANT_ALLY_IDS picks byte +3 of the i-th
// 244-byte record at 0x8008DC30; 128 when absent. Otherwise the u16 +0 of the 188-byte record roster_blocks_ptr gives:
// v below 36 as is, else (v - 36) x 12; returned as that x 255 / 35.
s32 profile_byte1(s32 name) {
    if (mem_u32(0x8004138C) == 0) {  // heap pointer: the 188-byte records (0 when not loaded)
        u32 p = A_ENTRANT_ALLY_IDS;
        for (s32 i = 0; i < 40; i++, p += 2) {
            if ((s32)mem_u16(p) == name)
                return mem_u8(0x8008DC33 + 244u * (u32)i);  // byte +3 of a 244-byte record at 0x8008DC30
        }
        return 128;
    }
    u32 rec = roster_blocks_ptr(name);
    s32 v = mem_u16(rec + 0);
    s32 x = v + 60;
    if (!(x < 96))
        x = (v - 36) * 12 + 60;  // ? 36 and over: (v - 36) x 12, as the asm computes it
    x -= 60;
    return (x * 255) / 35;
}

// N64 0x8001108C: the address of animation `anim`'s event pairs: byte +20 of its 36-byte record in the animation
// record file (*0x8005B424, the first animation 5641; 0xFFFCE6BC = -36 x 5641).
u32 anim_record_events(s16 anim) {
    const u32 rec_off = (u32)((s32)anim * 36) + 0xFFFCE6BCu;
    return mem_u32(0x8005B424) + rec_off + 20;  // 0x8005B424: animation records file (No Mercy A_ANIM_RECORDS)
}

// N64 0x80013B44: lets go of every rope the slot's limbs hold: for limbs 0-7 whose rope (A_LIMB_ROPE[slot][limb])
// is set (>= 0), rope_attach(slot, 0, that limb's side, rope) marks the rope free, and the limb's rope becomes -1.
// No Mercy: ropes_release_all (0x80013EB0). rope_release (No Mercy's per-limb helper) is inline.
void ropes_release_all(s16 slot) {
    const u32 ropes = A_LIMB_ROPE + 8u * (u32)(s32)slot;
    const u32 sides = A_LIMB_ROPE_SIDE + 8u * (u32)(s32)slot;
    for (u32 limb = 0; limb < 8; limb++) {
        const s32 rope = mem_s8(ropes + limb);
        if (rope < 0)
            continue;
        rope_attach(slot, 0, mem_s8(sides + limb), rope);
        mem_w8(ropes + limb, 0xFF);
    }
}

// N64 0x80013C8C: slot's roster name id (s16[4] at 0x80073800, No Mercy's A_NAME_ID / A_ROSTER_NAME).
s16 roster_name_id(s16 slot) {
    return mem_s16(0x80073800 + 2u * (u32)(s32)slot);
}

// N64 0x80013CBC: restores the slot's face part (part record 20, 0x8009B0D0 + 1300 x slot + 1040) from the clean
// copies the pointer pair 0x8006E2D0 + 8 x slot holds, when the slot has them (byte 0x80097496 + slot): the palette
// (pair +4) into the part's palette (+36), in 8-byte steps counted by the halfword 0x8006E2F0 + 2 x slot, then 257
// 8-byte steps (2056 bytes) of the texture (pair +0) into the part's texture (+32). Under the greyscale HUD flag the
// restored palette is greyed again (tlut_greyscale with that count).
// - The palette copy runs count x 8 bytes although the halfword holds the palette file's size in bytes
//   (model_load_parts stores file_lookup's +8 there).
void face_alt_apply(s16 slot) {
    const s32 s = slot;
    if (mem_s8(0x80097496 + (u32)s) == 0)  // s8[4]: the slot has a clean face pair (set by model_load_parts)
        return;
    u32 src = mem_u32(0x8006E2D4 + 8u * (u32)s);         // the pair's palette copy (pair +4)
    u32 dst = mem_u32(0x8009B504 + 1300u * (u32)s);      // part 20's palette (+36)
    const u32 count = 0x8006E2F0 + 2u * (u32)s;          // s16[4]: the palette size (file_lookup +8)
    // ? count x 8 bytes are copied, eight times the palette's size in bytes; the count is re-read each step
    for (u32 i = 0; i < (u32)(s32)mem_s16(count); i++) {  // sltu against the sign-extended halfword
        u32 w0 = mem_u32(src + 0);
        u32 w1 = mem_u32(src + 4);
        src += 8;
        mem_w32(dst + 0, w0);
        mem_w32(dst + 4, w1);
        dst += 8;
    }
    dst = mem_u32(0x8009B500 + 1300u * (u32)s);  // part 20's texture (+32)
    src = mem_u32(0x8006E2D0 + 8u * (u32)s);     // the pair's texture copy (pair +0)
    for (u32 i = 0; i < 257; i++) {
        u32 w0 = mem_u32(src + 0);
        u32 w1 = mem_u32(src + 4);
        src += 8;
        mem_w32(dst + 0, w0);
        mem_w32(dst + 4, w1);
        dst += 8;
    }
    if (mem_u16(A_TLUT_GREYSCALE) == 1)
        tlut_greyscale(mem_u32(0x8009B504 + 1300u * (u32)s), mem_u16(0x8006E2F0 + 2u * (u32)s));
}

// N64 0x80013E20: loads a part record's texture `tex` and palette `pal` (texture_load_bind) and, when `pal` is not 0,
// keeps a clean heap copy of the palette file for slot `slot`, entry `index` (u32 0x80073808 + 100 x slot + 4 x
// index; any old copy is freed first) with its size / 2 in the halfword 0x80073998 + 50 x slot + 2 x index. The
// copy is allocated at least 32 bytes.
void part_texture_load_save_palette(u32 part, s32 tex, s32 pal, s32 slot, s32 index) {
    const s32 p = (s16)pal;
    texture_load_bind(part, (s16)tex, p);
    if (p == 0)
        return;
    u32 info[4];  // sp+16: file_lookup's record (+8 the size)
    const u16 file = (u16)pal;
    file_lookup(info, file);
    const s32 row = 25 * (s32)(s16)slot;  // s3
    const s32 col = (s16)index;           // s2
    const u32 buf = 0x80073808 + 4u * (u32)row + 4u * (u32)col;  // u32[4][25]: clean palette copies
    if (mem_u32(buf) != 0) {
        heap_free(mem_u32(buf));  // heap free
        mem_w32(buf, 0);
    }
    u32 size = info[2];
    if (size < 32)
        size = 32;
    u32 rd[4];  // sp+32: file_read's record
    u32 copy = heap_alloc(size);
    mem_w32(buf, copy);
    file_read(rd, file, copy);
    mem_w16(0x80073998 + 2u * (u32)row + 2u * (u32)col, (u16)(size >> 1));  // s16[4][25]: the copy's size / 2
}

// N64 0x80013F3C: stamps a 32 x 64 one-bit mask (64 words, bit 31 first; a clear bit stamps) into a part
// record's texture (+32: header +0 width byte, +1 height byte, +2 palette size, pixels from +8) as its last palette
// entry, which is set to `colour` (5551). By the texture's format:
// - palette size 256 (8-bit): palette entry 255; byte (row x 32 + bit) = 255;
// - else (4-bit), palette entry 15:
//   - width x height <= 2048: nibble (row x 32 + bit) |= 0xF (high nibble for even bits);
//   - width <= 64: the mask is mirrored into two rows, (row ^ 1) and (127 - row), read backwards from their byte
//     15: even bits set the high nibble of both, odd bits the low nibble of both;
//   - wider: mask word 2 x r + h (r 0-31, h 0-1) goes forwards into row 4r + h (nibble high for even bits) and
//     backwards from byte 15 of row 4r + 3 - h (the other nibble).
// Then, under the greyscale HUD flag, the palette's last entry is greyed (tlut_greyscale on that one entry).
void texture_mask_stamp(u32 part, u32 mask, u16 colour) {
    const u32 tex = mem_u32(part + 32);  // s0: the texture header
    const u32 pix = tex + 8;             // t2: the pixels
    if (mem_u16(tex + 2) == 256) {
        mem_w16(mem_u32(part + 36) + 510, colour);  // palette entry 255
        for (u32 row = 0; row < 64; row++) {
            u32 bit = 0x80000000u;
            for (u32 x = 0; x < 32; x++) {
                if ((mem_u32(mask) & bit) == 0)
                    mem_w8(pix + row * 32 + x, 255);
                bit >>= 1;
            }
            mask += 4;
        }
    } else {
        mem_w16(mem_u32(part + 36) + 30, colour);  // palette entry 15
        const s32 w = mem_u8(tex + 0);
        const s32 h = mem_u8(tex + 1);
        if (w * h < 2049) {
            for (u32 row = 0; row < 64; row++) {
                u32 bit = 0x80000000u;
                for (u32 x = 0; x < 32; x++) {
                    if ((mem_u32(mask) & bit) == 0) {
                        const u32 a = pix + row * 16 + (x >> 1);
                        if ((x & 1) == 0)
                            mem_w8(a, (u8)(mem_u8(a) | 0xF0));
                        else
                            mem_w8(a, (u8)(mem_u8(a) | 0x0F));
                    }
                    bit >>= 1;
                }
                mask += 4;
            }
        } else if ((u32)w < 65) {
            for (u32 row = 0; row < 64; row++) {
                u32 bit = 0x80000000u;
                const u32 end_a = ((row ^ 1) << 4) + 15;    // t3
                const u32 end_b = ((127 - row) << 4) + 15;  // t0
                for (u32 x = 0; x < 32; x++) {
                    if ((mem_u32(mask) & bit) == 0) {
                        const u32 half = x >> 1;
                        const u32 a = pix + end_a - half;
                        const u32 b = pix + end_b - half;
                        if ((x & 1) == 0) {
                            mem_w8(a, (u8)(mem_u8(a) | 0xF0));
                            mem_w8(b, (u8)(mem_u8(b) | 0xF0));
                        } else {
                            mem_w8(a, (u8)(mem_u8(a) | 0x0F));
                            mem_w8(b, (u8)(mem_u8(b) | 0x0F));
                        }
                    }
                    bit >>= 1;
                }
                mask += 4;
            }
        } else {
            u32 back_row = 3;  // t6: 4r + 3
            for (u32 r = 0; r < 32; r++) {
                for (u32 hh = 0; hh < 2; hh++) {
                    u32 bit = 0x80000000u;
                    const u32 word = mask + (r * 2 + hh) * 4;   // t5
                    const u32 fwd = (r * 4 + hh) << 4;          // t4
                    const u32 back = ((back_row - hh) << 4) + 15;  // t3
                    for (u32 x = 0; x < 32; x++) {
                        if ((mem_u32(word) & bit) == 0) {
                            const u32 half = x >> 1;
                            const u32 a = pix + fwd + half;
                            const u32 b = pix + back - half;
                            if ((x & 1) == 0) {
                                mem_w8(a, (u8)(mem_u8(a) | 0xF0));
                                mem_w8(b, (u8)(mem_u8(b) | 0x0F));
                            } else {
                                mem_w8(a, (u8)(mem_u8(a) | 0x0F));
                                mem_w8(b, (u8)(mem_u8(b) | 0xF0));
                            }
                        }
                        bit >>= 1;
                    }
                }
                back_row += 4;
            }
        }
    }
    if (mem_u16(A_TLUT_GREYSCALE) == 1)
        tlut_greyscale(mem_u32(part + 36) + 2u * mem_u16(tex + 2) - 2, 1);  // the last palette entry
}

// N64 0x8001424C: blood on the slot's model, unless the byte 0x8009E997 is set (blood off?): stamps the masks
// 0x800415B0 into part 20 (the face, 0x8009B0D0 + 1300 x slot + 1040) and 0x800416B0 into part 4 (+208), then
// 0x800418B0 (texture width byte 63) or 0x800417B0 into part 3 (+156), all in red 0xF801 (texture_mask_stamp).
void blood_stamp_apply(s16 slot) {
    if (mem_u8(0x8009E997) != 0)  // ? an option byte: no blood when set
        return;
    const u32 off = 1300u * (u32)(s32)slot;  // s0
    texture_mask_stamp(0x8009B4E0 + off, 0x800415B0, 0xF801);  // part 20
    texture_mask_stamp(0x8009B1A0 + off, 0x800416B0, 0xF801);  // part 4
    if (mem_u8(mem_u32(0x8009B18C + off)) == 63)           // part 3's texture: width byte
        texture_mask_stamp(0x8009B16C + off, 0x800418B0, 0xF801);
    else
        texture_mask_stamp(0x8009B16C + off, 0x800417B0, 0xF801);
}

// N64 0x8001430C: as blood_stamp_apply without the 0x8009E997 test, in the colour of object `index` (u16 at
// 0x800974B8 + 2 x index, the object's effect colour) instead of blood red.
void texture_stamp_by_class(s32 slot, s32 index) {
    const u32 off = 1300u * (u32)(s32)(s16)slot;                         // s0
    const u16 colour = mem_u16(0x800974B8 + 2u * (u32)(s32)(s16)index);  // s1: the object's effect colour
    texture_mask_stamp(0x8009B4E0 + off, 0x800415B0, colour);  // part 20
    texture_mask_stamp(0x8009B1A0 + off, 0x800416B0, colour);  // part 4
    if (mem_u8(mem_u32(0x8009B18C + off)) == 63)          // part 3's texture: width byte
        texture_mask_stamp(0x8009B16C + off, 0x800418B0, colour);
    else
        texture_mask_stamp(0x8009B16C + off, 0x800417B0, colour);
}

// N64 0x80015904: asks for the slot's model to become wrestler `id` in costume `costume` (0-3). While the slot's
// load step (s8 0x80073A68 + slot) is negative (loaded) and the id (0x80073A60) or costume (0x8006E288) differs,
// records both, sets the step to 0 (start loading) and hides the slot's nodes (node 1's mode | 0x80). Returns 1
// while the step is not negative (loading), 0 once the model is the one asked for.
s32 wrestler_model_set_costume(s32 slot, s32 id, s32 costume) {
    const s32 s = (s16)slot;
    if (mem_s8(0x80073A68 + (u32)s) < 0) {  // load step: loaded
        const u32 bank = 0x8006E288 + 2u * (u32)s;  // s16[4]: the costume
        const s32 c = costume & 3;
        if (c != mem_s16(bank) || (s16)id != mem_s16(0x80073A60 + 2u * (u32)s)) {
            mem_w16(bank, (u16)c);
            mem_w16(0x80073A60 + 2u * (u32)s, (u16)id);  // s16[4]: the model's wrestler id
            mem_w8(0x80073A68 + (u32)s, 0);               // load step 0
            wrestler_nodes_mode_set(s, (u8)(mem_u8(A_MODEL_NODES + 5500u * (u32)s + 244) | 0x80));
        }
    }
    return mem_s8(0x80073A68 + (u32)(s32)(s16)slot) >= 0 ? 1 : 0;  // nor + srl 31
}

// N64 0x80016248: switches the music to track `track` (0-68; 0 when `enabled`'s low byte is 0), unless it is the
// current one (s16 0x80041ED0). While music still plays it only stops it (fade, at least 2) and marks the current
// track -1, so a later call starts the new one. Otherwise the track becomes current and its song (s16 table
// 0x800419B0) starts, unless negative: songs from 1078 are files read into one of two 38656-byte buffers
// (0x8005B470, the halfword 0x80041ECE picks it and flips) and started with music_song_start and the track's volume
// (s16 table 0x80041A3C, x 4) through music_volume_set; lower ones go to music_effect_start_ex with that volume, pan 128.
void music_update(s32 track, s32 fade, s32 enabled) {
    s32 speed = fade;  // s1
    if (!((u16)track < 69))
        return;
    const s32 t = ((u8)enabled != 0) ? track : 0;  // a0 & -(low byte != 0)
    if ((s16)fade < 2)
        speed = 2;
    const s32 ts = (s16)t;  // s0
    if (ts == mem_s16(0x80041ED0))  // the current track
        return;
    if ((s16)music_is_playing() != 0) {
        mem_w16(0x80041ED0, (u16)-1);
        music_stop((s16)speed);
        return;
    }
    const u32 i2 = 2u * (u32)ts;  // s1
    const s32 song = mem_s16(0x800419B0 + i2);  // s16[69]: the track's song
    mem_w16(0x80041ED0, (u16)t);
    if (song < 0)
        return;
    if (!(song < 1078)) {
        u32 info[4];  // sp+24: file_read's record
        file_read(info, (u16)song, 0x8005B470 + 38656u * (u32)(s32)mem_s16(0x80041ECE));
        music_song_start(0x8005B470 + 38656u * (u32)(s32)mem_s16(0x80041ECE));
        music_volume_set((s16)(u16)((u32)(s32)mem_s16(0x80041A3C + i2) << 2));  // s16[69]: the track's volume, x 4
        mem_w16(0x80041ECE, (u16)(mem_u16(0x80041ECE) ^ 1));  // the other buffer next time
    } else {
        music_effect_start_ex(song, (s16)(u16)((u32)(s32)mem_s16(0x80041A3C + i2) << 2), 128, 0, -1);
    }
}

// N64 0x80016D0C: loads one half of the slot's textures from its 600-byte model record `rec` into the slot's part
// records (0x8009B0D0 + 1300 x slot, 52 bytes a part).
// - which 0: parts 1-19 whose kind (s8 0x8004150C[i]) is not negative get texture / palette (rec +8i +2 / +4)
//   through part_texture_load_save_palette (entry i); with rec +597 > 0 that palette row (x 32 bytes) is copied to the palette's
//   start. Parts 22-24 get (rec +178 / +180 + 8k) when the texture is not 0 (entry 22 + k). Then model_build_textures and
//   hand_skin_copy.
// - which != 0: part 4 from rec +34 / +36 (entry 4), part 5 from +42 / +44 (texture_load_bind). With a palette at +172
//   the clean face pair 0x8006E2D0 + 8 x slot is loaded (+170 / +172), the flag 0x80097496 set and the palette's
//   size kept at 0x8006E2F0; else the flag is cleared. Part 20 from +162 / +164 when +164 is not 0; then
//   appearance_layers_stamp.
void model_load_parts(u32 rec, s32 slot, s32 which) {
    const s32 s = (s16)slot;
    const u32 parts = 0x8009B0D0 + 1300u * (u32)s;  // s5
    if ((u16)which == 0) {
        u32 src = rec + 8;      // s2
        u32 part = parts + 52;  // s0
        for (u32 i = 1; i < 20; i++) {
            if (mem_s8(0x8004150C + i) >= 0) {  // s8[20]: the part's kind
                part_texture_load_save_palette(part, mem_s16(src + 2), mem_s16(src + 4), (s16)s, (s16)i);
                const s32 row = mem_s8(rec + 597);
                if (row > 0) {
                    const u32 pal = mem_u32(part + 36);
                    mem_copy(pal + ((u32)row << 5), pal, 32);
                }
            }
            src += 8;
            part += 52;
        }
        u32 e = rec;  // s0
        for (u32 k = 0; k < 3; k++) {
            const s32 tex = mem_s16(e + 178);
            if (tex != 0)
                part_texture_load_save_palette(parts + 1144 + 52 * k, tex, mem_s16(e + 180), (s16)s, (s16)(22 + k));
            e += 8;
        }
        model_build_textures((s16)s, rec);
        hand_skin_copy((s16)s);
        return;
    }
    part_texture_load_save_palette(parts + 208, mem_s16(rec + 34), mem_s16(rec + 36), s, 4);  // part 4
    texture_load_bind(parts + 260, mem_s16(rec + 42), mem_s16(rec + 44));        // part 5
    const s32 pal = mem_s16(rec + 172);
    if (pal != 0) {
        tex_pair_load(0x8006E2D0 + 8u * (u32)s, mem_s16(rec + 170), (s16)pal);  // the clean face pair
        u32 info[4];  // sp+24: file_lookup's record (+8 the size)
        file_lookup(info, mem_u16(rec + 172));
        const u32 size = info[2];
        mem_w8(0x80097496 + (u32)s, 1);                // u8[4]: the slot has a clean face pair
        mem_w16(0x8006E2F0 + 2u * (u32)s, (u16)size);  // s16[4]: its palette size
    } else {
        mem_w8(0x80097496 + (u32)s, 0);
    }
    const s32 face_pal = mem_s16(rec + 164);
    if (face_pal != 0)
        texture_load_bind(parts + 1040, mem_s16(rec + 162), face_pal);  // part 20
    appearance_layers_stamp((s16)slot, rec);
}

// N64 0x80017840: field `field` (0-2) of the extra-part code `code`: the 4-bit nibble at bit 4 x field, mapped
// through the s8 table 0x80047144 (a node number, model_nodes_build's parent / seam nodes). Field 3 and up (of the
// low byte) gives 0.
s32 part_code_field(s32 field, s16 code) {
    u32 f = (u32)field & 0xFF;
    if (f >= 3)
        return 0;
    u32 nibble = (u32)((s32)code >> (4 * f)) & 0xF;
    return mem_s8(0x80047144 + nibble);  // s8[16]: node per code nibble
}

// N64 0x8001787C: the depth of the extra-part code `code`: its top nibble (signed, bits 12-15) times 2.
s32 part_code_depth(s16 code) {
    return ((s32)code >> 12) * 2;
}

// N64 0x8001788C: the same code as part_code_field (a second copy at its own address): field `field` (0-2) of the
// code `code`, its nibble mapped through the s8 table 0x80047144; 0 for field 3 and up.
s32 part_code_field_copy(s32 field, s16 code) {
    u32 f = (u32)field & 0xFF;
    if (f >= 3)
        return 0;
    u32 nibble = (u32)((s32)code >> (4 * f)) & 0xF;
    return mem_s8(0x80047144 + nibble);  // s8[16]: node per code nibble
}

// N64 0x800178FC: expands the appearance bytes `app` (an N64 address: triplets of item, colour 1, colour 2) into
// the 600-byte model record `rec` (an N64 address the caller has zeroed; part slot k at +8k: s16 mesh, texture,
// palette, two colour bytes; layer entries of 4 bytes: s16 file, two colour bytes; flags u32 +580). The item
// numbers are checked against the small "count" functions 0x8001A7C8-0x8001A8E4 (constants, or table lookups) and
// replaced by 0 when out of range. Writes app[37] (the colour byte of item 36) as a side effect.
// No Mercy's appearance_build (0x80018A3C) does the same job on another layout; not paired.
// - flags bit 0x01 from app[11]; +597 skin tone (app[1]) and +598 hair colour (app[10]), 0 when out of range;
// - items: body (app[0]), lower (app[3]), upper (app[6]), head wear (app[51]), face detail (app[24]);
// - base body meshes (0x80044020[body], 17 slots) and palettes (0x80044060[body], texture = palette + 1, colours
//   app[1..2]);
// - lower item meshes (0x80044D04[lower][body]), layers at +200 (0x80044E60[lower], colours app[4..5]), its three
//   extra parts (+35 kind: meshes at +176.., codes at +586.., +592), colours +584 = app[4..5]; flag 0x10 for two
//   lower mesh tables;
// - head wear: meshes (0x80045B64[head][body]), layers at +336 (0x80045BB8[head], app[52..53]) copied over +200
//   when set; when the lower item's layer list has +34 == 0: its extra parts, +584 = app[52..53], and the extra
//   meshes 4659-4716 shifted by a face-row step; then 0x80045C0C[head] (a face layer: +576 / +578 / +596, or for
//   head wear 2 without the 0x80046808 byte, it replaces the face detail item); head wear 18 sets flag 0x40;
// - upper item (only without head wear meshes): meshes (0x80045004[upper][body]), layers at +268, extra parts and
//   +584 = app[7..8] when the lower list's +34 == 0, flag 0x10 for three upper mesh tables;
// - the first nonzero layer of +344 / +276 / +208: its file (+1) is read into a heap buffer; when the file starts
//   with byte 63, the body meshes are replaced by 0x80044040[body] if the slot-2 mesh is still the base one, and
//   the "file ok" byte is set; the buffer is freed;
// - layers for items 27 (+ meshes), 30, 33, 36 (colour 1 from the skin tone, +412 when "file ok"), 39, 42, 45, 48
//   (+ meshes; for some lower mesh tables flag 0x08, else meshes +532 / +540 cleared by the lower mesh table);
// - head / neck / face meshes from 0x80046510 (by 0x80044014[body], the face row of app[15], app[9]);
// - flag 0x01 clear: skin palettes by tone, head textures 4431 (+ app[12]), 4400, 4399; face layers +548..+558 by
//   app[15]; +560 / +562 (app[21]: file 4532 + n, +594 row shift); face detail +564..+578 / +595; head wear 12
//   puts meshes 5450 / 5451 and textures 5335-5338 and sets flag 0x20;
// - flag 0x01 set: flag 0x02, and fixed meshes / textures (head wear 12: 4732, 5450, 5451, 4723, 4724, 5335-5338
//   and flag 0x20; otherwise 4727-4729, 4717-4722).
void appearance_build(u32 app, u32 rec) {
    u8 file_ok = 0;  // sp+55: set when the layer file read below starts with byte 63

    // Mesh list: each part slot in the 0-ended s8 list `slots` takes the next s16 of `meshes` when nonzero.
    auto put_meshes = [rec](u32 meshes, u32 slots) {
        if (rec == 0 || meshes == 0)
            return;
        for (u32 p = slots; mem_s8(p) != 0; p++, meshes += 2) {
            s16 m = mem_s16(meshes);
            if (m != 0)
                mem_w16(rec + (u32)(8 * (s32)mem_s8(p)), (u16)m);
        }
    };
    // Layer list: one 4-byte entry at `dst` per slot of the 0-ended list `slots`; a nonzero s16 of `layers` is
    // written with the two colour bytes app[item + 1], app[item + 2] (`cols` = app + item).
    auto put_layers = [](u32 dst, u32 layers, u32 slots, u32 cols) {
        // ? the original tests dst (rec + offset) for zero, a null check of the record field's address
        if (dst == 0 || layers == 0)
            return;
        for (u32 p = slots; mem_s8(p) != 0; p++, layers += 2, dst += 4) {
            s16 v = mem_s16(layers);
            if (v != 0) {
                mem_w16(dst, (u16)v);
                for (u32 j = 0; j < 2; j++)
                    mem_w8(dst + j + 2, mem_u8(cols + j + 1));
            }
        }
    };

    if (mem_s8(app + 11) != 0)
        mem_w32(rec + 580, mem_u32(rec + 580) | 0x1);

    // Skin tone (+597) and hair colour (+598), 0 when not under their counts.
    mem_w8(rec + 597, mem_u8(app + 1));
    s8 tone_count = (s8)appearance_skin_tone_limit();
    if (!(mem_s8(rec + 597) < tone_count))
        mem_w8(rec + 597, 0);
    mem_w8(rec + 598, mem_u8(app + 10));
    s8 hair_count = (s8)appearance_hair_colour_limit();
    if (!(mem_s8(rec + 598) < hair_count))
        mem_w8(rec + 598, 0);

    // The items, each 0 when not under its count (signed compare: a negative item passes).
    s32 body = mem_s8(app + 0);  // s5
    if (!(body < (s8)appearance_body_limit()))
        body = 0;
    s32 lower = mem_s8(app + 3);  // s6
    if (!(lower < (s8)appearance_lower_limit()))  // the asm sets a0 = body; the callee does not read it
        lower = 0;
    s32 upper = mem_s8(app + 6);  // s7
    if (!(upper < (s8)appearance_upper_limit(body, lower)))
        upper = 0;
    s32 head = mem_s8(app + 51);  // fp
    if (!(head < (s8)appearance_headwear_limit(body, lower)))
        head = 0;
    s32 detail = mem_s8(app + 24);  // s2: face detail item
    if (!(detail < (s8)appearance_face_detail_limit()))  // a0/a1 = app[9], app[12] set up, not read
        detail = 0;

    // 0x80017A9C: base body meshes (17 slots of the list 0x80047104) and palettes (texture = palette + 1).
    u32 meshes = mem_u32(0x80044020 + (u32)(4 * body));    // u32[body]: s16[17] meshes
    u32 palettes = mem_u32(0x80044060 + (u32)(4 * body));  // u32[body]: s16[17] palettes
    if (rec != 0) {
        if (meshes != 0) {
            for (u32 i = 0; i < 17; i++) {
                s16 m = mem_s16(meshes + 2 * i);
                if (m != 0)
                    mem_w16(rec + (u32)(8 * (s32)mem_s8(0x80047104 + i)), (u16)m);
            }
        }
        if (palettes != 0) {
            for (u32 p = 0x80047104; p < 0x80047115; p++, palettes += 2) {
                s16 pal = mem_s16(palettes);
                if (pal != 0) {
                    u32 part = rec + (u32)(8 * (s32)mem_s8(p));
                    mem_w16(part + 4, (u16)pal);
                    mem_w16(part + 2, (u16)(mem_u16(palettes) + 1));
                    for (u32 j = 0; j < 2; j++)
                        mem_w8(rec + (u32)(8 * (s32)mem_s8(p)) + j + 6, mem_u8(app + j + 1));
                }
            }
        }
    }

    // Extra parts of an item's layer list `list` (u8 kind at +35): three meshes (+176 + 8t) with their codes
    // (+586 + 2t), the kind's code word +592; then the colour bytes +584 / +585 = app[c], app[c + 1].
    auto put_extras = [rec, app, body](u32 list, u32 c) {
        u32 kind = mem_u8(list + 35);
        if (kind != 0) {
            u32 codes = mem_u32(0x80043C68 + 4 * kind);  // t2: u32[kind] -> s16 codes
            u32 row = mem_u32(mem_u32(0x80043CE8 + 4 * kind) + 4 * ((u32)body & 0xFF));  // u32[kind] -> u32[body]
            mem_w16(rec + 592, mem_u16(row + 6));
            for (u32 t = 0; t < 3; t++) {
                u32 n = 22 + t;
                s16 code = mem_s16(codes + (u32)(2 * (s32)mem_s8(0x80041ECA + n)));  // s8 code index per extra part
                s8 pal_idx = (s8)mem_u8(0x80041ECE + n);                              // s8 palette index per extra part
                if (code != 0) {
                    mem_w16(rec + 586 + 2 * t, (u16)code);
                    u32 part = rec + 176 + 8 * t;
                    mem_w16(part + 0, mem_u16(row + 2 * t));
                    u32 pal_at = codes + (u32)(2 * (s32)pal_idx);
                    mem_w16(part + 2, (u16)(mem_u16(pal_at) + 1));
                    mem_w16(part + 4, mem_u16(pal_at));
                }
            }
        }
        for (u32 j = 0; j < 2; j++)
            mem_w8(rec + 584 + j, mem_u8(app + c + j));
    };

    // 0x80017B8C: lower item meshes.
    put_meshes(mem_u32(mem_u32(0x80044D04 + (u32)(4 * lower)) + (u32)(4 * body)), 0x80047104);
    // 0x80017C10: lower item layers at +200, colours app[4..5].
    put_layers(rec + 200, mem_u32(0x80044E60 + (u32)(4 * lower)), 0x80047104, app + 3);
    // 0x80017C94: its extra parts, colours +584 = app[4..5].
    put_extras(mem_u32(0x80044E60 + (u32)(4 * lower)), 4);
    {
        u32 tbl = mem_u32(0x80044D04 + (u32)(4 * lower));
        if (tbl == 0x800429E0 || tbl == 0x80042C28)
            mem_w32(rec + 580, mem_u32(rec + 580) | 0x10);
    }

    // 0x80017DD8: head wear.
    if (head != 0) {
        u32 tbl = mem_u32(0x80045B64 + (u32)(4 * head));  // u32[head] -> u32[body] mesh lists
        if (tbl != 0)
            put_meshes(mem_u32(tbl + (u32)(4 * body)), 0x80047104);
        u32 layers = mem_u32(0x80045BB8 + (u32)(4 * head));
        if (layers != 0) {
            put_layers(rec + 336, layers, 0x80047104, app + 51);
            if (mem_s16(rec + 336) != 0) {
                // lwl / lwr: the first head wear layer entry replaces the first lower item one
                for (u32 k = 0; k < 4; k++)
                    mem_w8(rec + 200 + k, mem_u8(rec + 336 + k));
            }
            if (mem_s16(mem_u32(0x80044E60 + (u32)(4 * lower)) + 34) == 0) {
                put_extras(mem_u32(0x80045BB8 + (u32)(4 * head)), 52);
                // 0x8001802C: extra-part meshes 4659-4716 are shifted by the face row step of app[15]
                u32 part = rec + 176;
                for (u32 n = 22; n < 25; n++, part += 8) {
                    u16 m = mem_u16(part);
                    if ((u32)(m - 4659) < 58) {
                        s8 row = mem_s8(0x80046790 + (u32)(s32)mem_s8(app + 15));  // s8[face]: face row
                        s8 step = (s8)mem_u8(0x8004655C + (u32)(s32)row);
                        mem_w16(part, (u16)(m + step));
                    }
                }
            }
        }

        // 0x80018084: the head wear's face layer.
        s32 face = mem_s8(0x80045C0C + (u32)head);  // s8[head]
        if (face != 0) {
            s8 det_flags = mem_s8(0x80046808 + (u32)detail);  // s8[detail]
            if (det_flags == 0 && head == 2) {
                detail = face;  // head wear 2: the face layer becomes the face detail item
            } else {
                mem_w16(rec + 576, (u16)(face + 4563));
                mem_w16(rec + 578, 4398);
                u8 a12 = mem_u8(app + 12);
                if ((u16)detail < 32 && a12 < 51) {
                    s8 shift = mem_s8(0x800467E8 + (u32)(s32)mem_s8(0x80045C0C + (u32)head));
                    if (shift >= 0)
                        mem_w8(rec + 596, (u8)(mem_u8(0x8004659C + (u32)(s32)(s8)a12) - shift));
                }
            }
        }
        if (head == 18)
            mem_w32(rec + 580, mem_u32(rec + 580) | 0x40);
    }

    // 0x80018150: upper item, only when the head wear has no mesh table.
    if (upper != 0 && mem_u32(0x80045B64 + (u32)(4 * head)) == 0) {
        put_meshes(mem_u32(mem_u32(0x80045004 + (u32)(4 * upper)) + (u32)(4 * body)), 0x80047104);
        put_layers(rec + 268, mem_u32(0x80045914 + (u32)(4 * upper)), 0x80047104, app + 6);
        if (mem_s16(mem_u32(0x80044E60 + (u32)(4 * lower)) + 34) == 0)
            put_extras(mem_u32(0x80045914 + (u32)(4 * upper)), 7);
        u32 tbl = mem_u32(0x80045004 + (u32)(4 * upper));
        if (tbl == 0x80042B04 || tbl == 0x80042DFC || tbl == 0x80043218)
            mem_w32(rec + 580, mem_u32(rec + 580) | 0x10);
    }

    // 0x800183E8: the first set layer of head wear (+344), upper (+276), lower (+208): its file + 1 is read.
    s16 layer = mem_s16(rec + 344);
    if (layer == 0)
        layer = mem_s16(rec + 276);
    if (layer == 0)
        layer = mem_s16(rec + 208);
    if (layer != 0) {
        u16 id = (u16)(layer + 1);
        u32 info[4];  // file_lookup's record (sp+16)
        file_lookup(info, id);
        u32 buf = heap_alloc(info[2]);
        u32 info2[4];  // file_read's record (sp+32)
        file_read(info2, id, buf);
        if (mem_u8(buf) == 63) {
            u32 base = mem_u32(0x80044020 + (u32)(4 * body));
            if (mem_s16(rec + (u32)(8 * (s32)mem_s8(0x80047106))) == mem_s16(base + 4)) {
                // the slot-2 mesh is still the base body's: the alternative body meshes
                u32 alt = mem_u32(0x80044040 + (u32)(4 * body));  // u32[body]: s16[17] meshes
                if (rec != 0) {
                    if (alt != 0) {
                        for (u32 i = 0; i < 17; i++) {
                            s16 m = mem_s16(alt + 2 * i);
                            if (m != 0)
                                mem_w16(rec + (u32)(8 * (s32)mem_s8(0x80047104 + i)), (u16)m);
                        }
                    }
                    // ? the original then runs the palette loop of 0x80017B04 with its list pointer set to 0
                    // (0x80018490), so it never runs: no palettes here
                }
            }
            file_ok = 1;
        }
        heap_free(buf);  // heap free
    }

    // 0x8001856C: item 27: meshes and layers (+476).
    {
        s32 item = mem_s8(app + 27);
        if (item < (s8)appearance_item27_limit(body, lower, upper)) {
            put_meshes(mem_u32(mem_u32(0x80045CAC + (u32)(4 * item)) + (u32)(4 * body)), 0x80047118);
            put_layers(rec + 476, mem_u32(0x80045CC8 + (u32)(4 * mem_s8(app + 27))), 0x80047118, app + 27);
        }
    }
    // 0x80018694: item 30: layers (+500).
    {
        s32 item = mem_s8(app + 30);
        if (item < (s8)appearance_item30_limit(body, lower, upper))
            put_layers(rec + 500, mem_u32(0x80045CF8 + (u32)(4 * item)), 0x80047120, app + 30);
    }
    // 0x80018748: item 33: layers (+508), same table.
    {
        s32 item = mem_s8(app + 33);
        if (item < (s8)appearance_item30_limit(body, lower, upper))
            put_layers(rec + 508, mem_u32(0x80045CF8 + (u32)(4 * item)), 0x80047124, app + 33);
    }
    // 0x800187FC: item 36: layers (+404), colour 1 from the skin tone; +412 when the file read found byte 63.
    {
        s32 item = mem_s8(app + 36);
        if (item < (s8)appearance_item36_limit()) {
            if (mem_u32(0x80047060 + (u32)(4 * item)) != 0) {
                u8 col = mem_u8(0x800470CC + (u32)(s32)mem_s8(rec + 597));  // u8[tone]
                u32 list = mem_u32(0x80047060 + (u32)(4 * mem_s8(app + 36)));
                mem_w8(app + 37, col);
                put_layers(rec + 404, list, 0x80047104, app + 36);
                if (file_ok != 0)
                    mem_w16(rec + 412, mem_u16(mem_u32(0x80047060 + (u32)(4 * mem_s8(app + 36))) + 34));
                mem_w8(app + 37, 0);
            }
        }
    }
    // 0x80018900: item 39: layers (+472).
    {
        s32 item = mem_s8(app + 39);
        if (item < (s8)appearance_item39_limit(body, lower, upper))
            put_layers(rec + 472, mem_u32(0x80045D28 + (u32)(4 * item)), 0x80047128, app + 39);
    }
    // 0x800189B4: item 42: layers (+516).
    {
        s32 item = mem_s8(app + 42);
        if (item < (s8)appearance_item42_limit(body, lower, upper))
            put_layers(rec + 516, mem_u32(0x80045D8C + (u32)(4 * item)), 0x80047130, app + 42);
    }
    // 0x80018A68: item 45: layers (+524), same table.
    {
        s32 item = mem_s8(app + 45);
        if (item < (s8)appearance_item42_limit(body, lower, upper))
            put_layers(rec + 524, mem_u32(0x80045D8C + (u32)(4 * item)), 0x80047134, app + 45);
    }
    // 0x80018B1C: item 48: meshes and layers (+532); then by the lower item's mesh table: flag 0x08, or meshes
    // +532 / +540 cleared where the lower item has meshes in list entries 3 / 10.
    {
        s32 item = mem_s8(app + 48);
        if (item < (s8)appearance_item48_limit(body, lower, upper)) {
            put_meshes(mem_u32(0x80045EE8 + (u32)(4 * item)), 0x80047138);
            put_layers(rec + 532, mem_u32(0x80045F68 + (u32)(4 * mem_s8(app + 48))), 0x80047138, app + 48);
            u32 tbl_at = 0x80044D04 + (u32)(4 * lower);
            u32 tbl = mem_u32(tbl_at);
            if (tbl == 0x80042518 || tbl == 0x800425F0 || tbl == 0x80042224) {
                mem_w32(rec + 580, mem_u32(rec + 580) | 0x8);
            } else {
                if (mem_s16(mem_u32(tbl + (u32)(4 * body)) + 6) != 0)
                    mem_w16(rec + 532, 0);
                if (mem_s16(mem_u32(mem_u32(tbl_at) + (u32)(4 * body)) + 20) != 0)
                    mem_w16(rec + 540, 0);
            }
        }
    }

    // 0x80018CC0: neck (+32), head (+40) and face (+160) meshes.
    u8 head_set = mem_u8(0x80044014 + (u32)body);  // u8[body]
    u32 entry_at;
    s32 a9 = mem_s8(app + 9);
    if (a9 < (s8)appearance_item9_limit()) {
        u8 row = mem_u8(0x80046790 + (u32)(s32)mem_s8(app + 15));  // face row of app[15]
        if (row < 16) {
            u32 rows = mem_u32(0x80046510 + (u32)(4 * (s32)(s8)row));
            entry_at = mem_u32(rows + (u32)(4 * (s32)(s8)head_set)) + (u32)(4 * a9);
        } else {
            entry_at = mem_u32(mem_u32(0x80046510) + (u32)(4 * (s32)(s8)head_set));
        }
    } else {
        entry_at = mem_u32(mem_u32(0x80046510) + (u32)(4 * (s32)(s8)head_set));
    }
    u32 entry = mem_u32(entry_at);  // s16 head, neck, face meshes
    mem_w16(rec + 160, mem_u16(entry + 4));
    mem_w16(rec + 32, mem_u16(entry + 2));
    u32 flags = mem_u32(rec + 580);
    mem_w16(rec + 40, mem_u16(entry + 0));

    if ((flags & 0x1) == 0) {
        // 0x80018D7C: skin palettes and head textures by the skin tone.
        s32 tone = mem_s8(rec + 597);
        mem_w16(rec + 172, 0);
        mem_w16(rec + 170, 0);
        mem_w16(rec + 164, mem_u16(0x80046538 + (u32)(2 * tone)));
        mem_w16(rec + 36, mem_u16(0x80046550 + (u32)(2 * mem_s8(rec + 597))));
        u16 head_pal = mem_u16(0x80046544 + (u32)(2 * mem_s8(rec + 597)));
        mem_w16(rec + 162, 4431);
        mem_w16(rec + 44, head_pal);
        s32 a12 = mem_s8(app + 12);
        if (a12 < (s8)appearance_item12_limit(mem_s8(app + 9)))
            mem_w16(rec + 162, (u16)(mem_u16(rec + 162) + a12));
        mem_w16(rec + 34, 4400);
        mem_w16(rec + 42, 4399);

        // 0x80018E10: face layers +548..+558 by app[15].
        bool face_layers = false;
        if (mem_s8(app + 15) != 0) {
            s8 cnt = (s8)appearance_item15_limit(mem_s8(app + 9), mem_s8(app + 12));
            if (mem_s8(app + 15) < cnt)
                face_layers = true;
        }
        if (face_layers) {
            mem_w16(rec + 550, mem_u16(mem_u32(0x80046644 + (u32)(4 * mem_s8(rec + 597))) +
                                       (u32)(2 * mem_s8(rec + 598))));
            mem_w16(rec + 548, mem_u16(mem_u32(0x80046750 + (u32)(4 * mem_s8(app + 15)))));
            mem_w16(rec + 554, mem_u16(mem_u32(0x80046688 + (u32)(4 * mem_s8(rec + 597))) +
                                       (u32)(2 * mem_s8(rec + 598))));
            mem_w16(rec + 552, mem_u16(mem_u32(0x80046750 + (u32)(4 * mem_s8(app + 15))) + 2));
            mem_w16(rec + 558, mem_u16(mem_u32(0x80046600 + (u32)(4 * mem_s8(rec + 597))) +
                                       (u32)(2 * mem_s8(rec + 598))));
            s16 v = mem_s16(mem_u32(0x80046750 + (u32)(4 * mem_s8(app + 15))) + 4);
            if (v == 0) {
                mem_w16(rec + 556, 4482);
                s8 cnt = (s8)appearance_item18_limit(mem_s8(app + 9), mem_s8(app + 12), mem_s8(app + 15));
                s32 a18 = mem_s8(app + 18);
                if (a18 < cnt)
                    mem_w16(rec + 556, (u16)(mem_u16(rec + 556) + a18));
            } else if (v <= 0) {
                mem_w16(rec + 556, 0);
            } else {
                mem_w16(rec + 556, (u16)v);
            }
        } else {
            mem_w16(rec + 550, 0);
            mem_w16(rec + 548, 0);
            mem_w16(rec + 554, 0);
            mem_w16(rec + 552, 0);
            mem_w16(rec + 558, 0);
            mem_w16(rec + 556, 0);
        }

        // 0x80018F74: +560 / +562, app[21] (file 4532 + n, +594 row shift).
        u16 pal562 = mem_u16(mem_u32(0x800466BC + (u32)(4 * mem_s8(rec + 597))) + (u32)(2 * mem_s8(rec + 598)));
        mem_w16(rec + 560, 0);
        mem_w16(rec + 562, pal562);
        if (mem_s8(app + 21) > 0) {
            s8 cnt = (s8)appearance_item21_limit();  // a0/a1 = app[9], app[12] set up, not read
            s32 a21 = mem_s8(app + 21);
            if (a21 < cnt) {
                mem_w16(rec + 560, (u16)(a21 + 4532));
                u8 b12 = mem_u8(app + 12);
                if (b12 < 51) {
                    u8 b21 = mem_u8(app + 21);
                    if (b21 < 32)
                        mem_w8(rec + 594, (u8)(mem_u8(0x80046568 + (u32)(s32)(s8)b12) -
                                               mem_u8(0x800467A0 + (u32)(s32)(s8)b21)));
                }
            }
        }

        // 0x80019024: face detail (+564..+578, +595).
        if ((s16)detail > 0) {
            u16 file = (u16)(detail + 4563);
            mem_w16(rec + 564, file);
            s8 shift = mem_s8(0x800467E8 + (u32)(s32)(s16)detail);  // s8[detail]: row shift, or ~index
            if (shift >= 0) {
                s16 f = (s16)file;
                if (f == 4572)
                    mem_w16(rec + 572, 4427);
                else if (f != 4586)
                    mem_w16(rec + 572, 0);
                else
                    mem_w16(rec + 572, 4430);
                mem_w16(rec + 568, 0);
            } else {
                u32 pair = mem_u32(0x800467D4 + (u32)(4 * (s32)(s8)~shift));  // u32[~shift] -> s16 (+568, +572)
                mem_w16(rec + 568, mem_u16(pair));
                mem_w16(rec + 572, mem_u16(mem_u32(0x800467D4 + (u32)(4 * (s32)(s8)~shift)) + 2));
            }
            if (mem_s8(0x800467E8 + (u32)(s32)(s16)detail) != -1) {
                if (mem_s8(0x80046828 + (u32)(s32)mem_s8(app + 15)) == 0)
                    mem_w16(rec + 568, 0);
            }
            if (mem_s8(0x80046808 + (u32)(s32)(s16)detail) == 1)
                mem_w16(rec + 576, 0);
            mem_w16(rec + 566, 4398);
            mem_w16(rec + 570, 4398);
            mem_w16(rec + 574, 4398);
            u8 b12 = mem_u8(app + 12);
            if ((u16)detail < 32 && b12 < 51) {
                s8 s = mem_s8(0x800467E8 + (u32)(s32)(s16)detail);
                if (s >= 0)
                    mem_w8(rec + 595, (u8)(mem_u8(0x8004659C + (u32)(s32)(s8)b12) - s));
            }
        }

        // 0x8001915C: head wear 12.
        if ((s16)head == 12) {
            mem_w16(rec + 32, 5450);
            u32 f = mem_u32(rec + 580);
            mem_w16(rec + 40, 5451);
            mem_w16(rec + 36, 5337);
            mem_w16(rec + 34, 5338);
            mem_w16(rec + 44, 5335);
            mem_w16(rec + 42, 5336);
            mem_w32(rec + 580, f | 0x20);
        }
        return;
    }

    // 0x80019184: flag 0x01 set: flag 0x02 and fixed meshes / textures.
    mem_w32(rec + 580, flags | 0x2);
    if ((s16)head == 12) {
        u32 f = mem_u32(rec + 580);
        mem_w16(rec + 160, 4732);
        mem_w16(rec + 32, 5450);
        mem_w16(rec + 40, 5451);
        mem_w16(rec + 164, 4723);
        mem_w16(rec + 162, 4724);
        mem_w16(rec + 36, 5337);
        mem_w16(rec + 34, 5338);
        mem_w16(rec + 44, 5335);
        mem_w16(rec + 42, 5336);
        mem_w32(rec + 580, f | 0x20);
    } else {
        mem_w16(rec + 160, 4729);
        mem_w16(rec + 32, 4728);
        mem_w16(rec + 40, 4727);
        mem_w16(rec + 164, 4721);
        mem_w16(rec + 162, 4722);
        mem_w16(rec + 36, 4719);
        mem_w16(rec + 34, 4720);
        mem_w16(rec + 44, 4717);
        mem_w16(rec + 42, 4718);
    }
}

// N64 0x80019268: fills a 600-byte appearance record `rec` (the record appearance_layers_stamp reads; an N64 address) from
// the source record `src` (N64 address) by its kind byte src+3 (0 when it is not 0..11, compared unsigned).
// - rec+580 |= 0x04 (before the rec == 0 test)
// - rec != 0: the kind's table 0x80046AA8[kind] (17 s16 files): each nonzero file to rec + 8 * part (+0), the
//   part from the byte list 0x80047104; then the shared table at word 0x80044068 (17 s16 files): each nonzero file
//   to rec + 8 * part +4, file + 1 to +2, src+1..+2 to +6..+7
// - the kind's table 0x80046C88[kind] (s16 files, walked while the list 0x80047104 is nonzero): each nonzero file
//   to rec +200 + 4 i, src+4..+5 to the next two bytes
// - byte +35 of that same record, when nonzero, picks entries of 0x80043CE8 / 0x80043C68: rec+592 and up to three
//   (file, file + 1, file) triples at rec+176 + 8 i, their key at rec+586 + 2 i
// - src+4..+5 to rec+584..+585; nine u16 from the kind's record 0x800468C8[kind] to rec+32..+44 / +160..+164
// - kind 6: rec+516 = rec+524 = 4900, src+4..+5 after each
void appearance_build_preset(u32 src, u32 rec) {
    s32 kind = mem_s8(src + 3);  // t5
    if ((u32)kind >= 12)         // sltiu: negative kinds become 0 too
        kind = 0;
    mem_w32(rec + 580, mem_u32(rec + 580) | 0x4);
    const u32 k4 = (u32)(s32)(s16)kind * 4;
    u32 files_a = mem_u32(0x80046AA8 + k4);  // a2: the kind's 17-file table
    u32 files_b = mem_u32(0x80044068);       // a3: one shared 17-file table
    if (rec != 0) {
        if (files_a != 0) {
            for (u32 i = 0; i < 17; i++, files_a += 2) {
                const s16 file = mem_s16(files_a);
                if (file != 0) {
                    const s32 part = mem_s8(0x80047104 + i);  // the part list
                    mem_w16(rec + (u32)(part * 8), (u16)file);
                }
            }
        }
        if (files_b != 0) {
            for (u32 p = 0x80047104; p < 0x80047115; p++, files_b += 2) {
                const s16 file = mem_s16(files_b);
                if (file == 0)
                    continue;
                mem_w16(rec + (u32)(mem_s8(p) * 8) + 4, (u16)file);
                const u16 f = mem_u16(files_b);
                mem_w16(rec + (u32)(mem_s8(p) * 8) + 2, (u16)(f + 1));
                for (u32 j = 0; j < 2; j++)
                    mem_w8(rec + (u32)(mem_s8(p) * 8) + j + 6, mem_u8(src + j + 1));
            }
        }
    }
    u32 files_c = mem_u32(0x80046C88 + k4);  // t1: the kind's record (s16 files)
    if (rec + 200 != 0 && files_c != 0 && mem_s8(0x80047104) != 0) {  // ? rec + 200 == 0 tested literally
        u32 p = 0x80047104;
        u32 dst = rec + 200;
        do {
            const s16 file = mem_s16(files_c);
            if (file != 0) {
                mem_w16(dst, (u16)file);
                for (u32 j = 0; j < 2; j++)
                    mem_w8(dst + 2 + j, mem_u8(src + 3 + 1 + j));  // src+4..+5
            }
            p++;
            files_c += 2;
            dst += 4;
        } while (mem_s8(p) != 0);
    }
    const u32 n = mem_u8(mem_u32(0x80046C88 + k4) + 35);  // ? read with no check that the record is nonzero
    if (n != 0) {
        const u32 ent = mem_u32(0x80043CE8 + n * 4);
        const u32 keys = mem_u32(ent + 8);              // a3 / v1
        const u32 shorts = mem_u32(0x80043C68 + n * 4);  // t3
        mem_w16(rec + 592, mem_u16(keys + 6));
        for (u32 i = 0; i < 3; i++) {
            const s32 ia = mem_s8(0x80041EE0 + i);  // 0x80041ECA + 22 + i
            const s16 file = mem_s16(shorts + (u32)(ia * 2));
            const u8 ib = mem_u8(0x80041EE4 + i);   // 0x80041ECE + 22 + i
            if (file == 0)
                continue;
            mem_w16(rec + 586 + 2 * i, (u16)file);
            const u32 out = rec + 176 + 8 * i;
            const u32 q = shorts + (u32)((s32)(s8)ib * 2);
            mem_w16(out, mem_u16(keys + 2 * i));
            mem_w16(out + 2, (u16)(mem_u16(q) + 1));
            mem_w16(out + 4, mem_u16(q));
        }
    }
    for (u32 j = 0; j < 2; j++)
        mem_w8(rec + 584 + j, mem_u8(src + 4 + j));
    const s32 ks = (s16)kind;
    const u32 tbl = 0x800468C8 + (u32)(ks * 4);  // per-kind record pointers (each field re-read through it)
    mem_w16(rec + 160, mem_u16(mem_u32(tbl) + 4));
    mem_w16(rec + 32, mem_u16(mem_u32(tbl) + 2));
    mem_w16(rec + 40, mem_u16(mem_u32(tbl) + 0));
    mem_w16(rec + 164, mem_u16(mem_u32(tbl) + 10));
    mem_w16(rec + 36, mem_u16(mem_u32(tbl) + 8));
    mem_w16(rec + 44, mem_u16(mem_u32(tbl) + 6));
    mem_w16(rec + 162, (u16)(mem_u16(mem_u32(tbl) + 10) + 1));
    mem_w16(rec + 34, (u16)(mem_u16(mem_u32(tbl) + 8) + 1));
    mem_w16(rec + 42, (u16)(mem_u16(mem_u32(tbl) + 6) + 1));
    if (ks == 6) {
        mem_w16(rec + 516, 4900);
        for (u32 j = 0; j < 2; j++)
            mem_w8(rec + 518 + j, mem_u8(src + 4 + j));
        mem_w16(rec + 524, 4900);
        for (u32 j = 0; j < 2; j++)
            mem_w8(rec + 526 + j, mem_u8(src + 4 + j));
    }
}

// N64 0x800195FC: clears the 600-byte appearance record `rec` and fills it from `src`: with appearance_build when
// (s8)src+9 is below (s8)appearance_item9_limit() (5), else with appearance_build_preset (both N64 addresses).
void appearance_record_fill(u32 src, u32 rec) {
    mem_zero(rec, 600);
    const s32 limit = (s8)appearance_item9_limit();
    if (mem_s8(src + 9) < limit)
        appearance_build(src, rec);
    else
        appearance_build_preset(src, rec);
}

// appearance_record_fill (0x800195FC) on a host copy of the caller's stack buffer (wrestler_model_build's 63-byte appearance): the
// bytes go to the A_STACK stand-in, as the other stack buffers of this decomp, and the N64-address form reads them there.
void appearance_record_fill(const u8 *app, u32 rec) {
    const u32 src = A_STACK + 24;  // the appearance's place in the original caller's frame (sp+24)
    for (u32 k = 0; k < 63; k++)
        mem_w8(src + k, app[k]);
    appearance_record_fill(src, rec);
}

// N64 0x8001966C: empty.
void model_record_nullsub(u32 rec) { (void)rec; }

// The body of layers_stamp (0x80019674) for both forms of its entry list: `entries` an N64 address, or `host` a
// host copy (model_build_textures passes a stack buffer of 17 entries). Not an N64 function of its own.
static void func_80019674_core(s16 slot, u32 entries, const u8 *host, u32 list, u8 band, s32 row) {
    const u32 parts = 0x8009B0D0 + 1300 * (u32)(s32)slot;  // s4 + s5: the slot's part records (52 bytes each)
    const s32 row8 = (s8)row;                             // s6
    u32 i = 0;                                             // entry number (s1 steps 4 bytes per list byte)
    for (u32 p = list; mem_s8(p) != 0; p++, i++) {
        if (host && i >= 17)
            WM_UNDECOMPILED("layers_stamp: entry list longer than the 17-entry stack buffer");  // original does not check
        const s16 file = host ? (s16)(((u32)host[4 * i] << 8) | host[4 * i + 1]) : mem_s16(entries + 4 * i);
        if (file == 0)
            continue;
        const s32 part = mem_s8(p);
        const s8 kind = mem_s8(0x800470D4 + (u32)part);  // per-part texture kind
        if (kind == 0)
            continue;
        const u32 t = parts + 52 * (u32)part;
        u8 band_arg;
        if (kind == 8) {
            texture_stamp_layer(t, (u16)(s16)(file + 1), (u16)file, band, 32, 0, row8);
            band_arg = band;
        } else {
            texture_load_bind(t, (s32)(s16)(file + 1), (s32)file);
            band_arg = 0;
        }
        u8 cols[4];  // the entry's 4 bytes (band_recolour reads +2 / +3)
        for (u32 k = 0; k < 4; k++)
            cols[k] = host ? host[4 * i + k] : mem_u8(entries + 4 * i + k);
        band_recolour(slot, cols, (s16)mem_s8(p), (s32)band_arg);
    }
}

// N64 0x80019674 with the entries in a host copy of the caller's stack buffer (model_build_textures). Same code as above.
void layers_stamp(s16 slot, const u8 *entries, u32 list, u8 band, s32 row) {
    func_80019674_core(slot, 0, entries, list, band, row);
}

// N64 0x80019674 with the entries at an N64 address (the appearance record's lists). Same code as above.
void layers_stamp(s16 slot, u32 entries, u32 list, u8 band, s32 row) {
    func_80019674_core(slot, entries, nullptr, list, band, row);
}

// N64 0x800197DC: for each part of the 0-ended list `list` whose kind (0x800470D4[part]) equals `kind` and whose
// entry (4 bytes at `entries` + 4 i: s16 file, s8 shade at +2) has a nonzero file: kind 8 stamps file + 1 / file
// at band 96 (32 rows) and copies the 32 palette bytes at +192 + 32 shade over +192 (the part's palette, +36);
// other kinds overlay the sprite with sprite_tex_overlay(file + 1, file, 11, 4, shade << 4, palette +14 != 0).
void tattoo_layers_stamp(s16 slot, u32 entries, u32 list, s8 kind) {
    const u32 parts = 0x8009B0D0 + 1300 * (u32)(s32)slot;  // s4: the slot's part records
    u32 shade = entries + 2;                              // s1: the entry's byte +2
    u32 ent = entries;                                    // s3
    for (u32 p = list; mem_s8(p) != 0; p++, ent += 4, shade += 4) {
        const s16 file = mem_s16(ent);
        if (file == 0)
            continue;
        const s32 part = mem_s8(p);
        const s8 pk = mem_s8(0x800470D4 + (u32)part);
        if (pk != kind)
            continue;
        const u32 t = parts + 52 * (u32)part;  // s0
        if (pk == 8) {
            texture_stamp_layer(t, (u16)(s16)(file + 1), (u16)file, 96, 32, 0, 0);
            const u32 pal = mem_u32(t + 36);
            mem_copy(pal + ((u32)(s32)mem_s8(shade) << 5) + 192, pal + 192, 32);
        } else {
            const u8 mode = mem_u16(mem_u32(t + 36) + 14) != 0 ? 1 : 0;
            sprite_tex_overlay(t, (u16)(s16)(file + 1), (u16)file, 11, 4, (u8)((u32)(s32)mem_s8(shade) << 4), mode);
        }
    }
}

// N64 0x80019954: applies the appearance record `rec` (N64 address) to slot `slot`'s part textures and records the
// per-slot band results at 0x800747D0 + 60 slot.
// - tattoo_layers_stamp(rec+404, list 0x80047104, kind 8)
// - flags rec+580 bit 0x10: five layers_stamp passes (rec+472 lists 0x80047128 / 0x8004712C band 192, rec+500
//   0x80047120 / rec+508 0x80047124 band 128, rec+476 0x80047118 band 160) before the rest, else after it
// - a 17-entry stack list: rec+200 + 4 i, or rec+268 + 4 i where that file is 0; entries 0..2 replaced by
//   rec+336 + 4 i where nonzero; layers_stamp(list 0x80047104, band 64)
// - entry 2 / entry 1 nonzero: rec+412 / rec+408 cleared when part 3's / part 2's palette +22 is nonzero
// - tattoo_layers_stamp(rec+404, 0x80047104, kind 4)
// - entry 2 nonzero: sprite overlays on parts 3 and 2 (files 2665 / 2664, 2667 / 2666 when part 3's texture byte is
//   63, else rec+26 / +28 and rec+18 / +20), each skipped by a nonzero palette field
// - band_recolour with rec+584..+585 for the three parts of 0x80047140 whose rec + 8 part +2 is nonzero
// - rec+532 (0x80047138, band 192, row 43 when rec+580 bit 0x08), rec+516 (0x80047130) and rec+524 (0x80047134)
//   band 160
// - rec+580 bit 0x40: sprite_flip_x on parts 7 and 14
// - a second stack list (first halves zeroed, kind-8 parts from rec+336) through layers_stamp(band 224)
// - ten layer_palette_keys results into the bytes 0x800747D0.. + 60 slot (one cleared), their colours to 0x800747DC..
void model_build_textures(s16 slot, u32 rec) {
    const u32 parts = 1300 * (u32)(s32)slot;
    tattoo_layers_stamp(slot, rec + 404, 0x80047104, 8);
    if (mem_u32(rec + 580) & 0x10) {
        layers_stamp(slot, rec + 472, 0x80047128, 192, 0);
        layers_stamp(slot, rec + 472, 0x8004712C, 192, 0);
        layers_stamp(slot, rec + 500, 0x80047120, 128, 0);
        layers_stamp(slot, rec + 508, 0x80047124, 128, 0);
        layers_stamp(slot, rec + 476, 0x80047118, 160, 0);
    }
    u8 ents[68];  // sp+32: 17 entries of 4 bytes (kept across both uses below, as on the stack)
    for (u32 i = 0; i < 17; i++) {
        const u32 from = (mem_s16(rec + 200 + 4 * i) != 0) ? rec + 200 + 4 * i : rec + 268 + 4 * i;
        for (u32 k = 0; k < 4; k++)
            ents[4 * i + k] = mem_u8(from + k);
    }
    for (u32 i = 0; i < 3; i++) {
        if (mem_s16(rec + 336 + 4 * i) != 0)
            for (u32 k = 0; k < 4; k++)
                ents[4 * i + k] = mem_u8(rec + 336 + 4 * i + k);
    }
    layers_stamp(slot, ents, 0x80047104, 64, 0);
    const bool ent2 = (s16)(((u32)ents[8] << 8) | ents[9]) != 0;  // lh sp+40
    const bool ent1 = (s16)(((u32)ents[4] << 8) | ents[5]) != 0;  // lh sp+36
    if (ent2 && mem_u16(mem_u32(0x8009B190 + parts) + 22) != 0)  // part 3's palette (+36)
        mem_w16(rec + 412, 0);
    if (ent1 && mem_u16(mem_u32(0x8009B15C + parts) + 22) != 0)  // part 2's palette (+36)
        mem_w16(rec + 408, 0);
    tattoo_layers_stamp(slot, rec + 404, 0x80047104, 4);
    if ((s16)(((u32)ents[8] << 8) | ents[9]) != 0) {
        if (mem_u8(mem_u32(0x8009B18C + parts)) == 63) {  // part 3's texture (+32), byte 0
            if (mem_u16(mem_u32(0x8009B190 + parts) + 14) == 0)
                sprite_tex_overlay(0x8009B16C + parts, 2665, 2664, 7, 4, (u8)((u32)(s32)mem_s8(rec + 597) << 4), 0);
            if (mem_u16(mem_u32(0x8009B15C + parts) + 14) == 0)
                sprite_tex_overlay(0x8009B138 + parts, 2667, 2666, 7, 4, (u8)((u32)(s32)mem_s8(rec + 597) << 4), 0);
        } else {
            if (mem_u16(mem_u32(0x8009B190 + parts) + 10) == 0)
                sprite_tex_overlay(0x8009B16C + parts, (u16)mem_s16(rec + 26), (u16)mem_s16(rec + 28), 5, 10,
                                   (u8)((u32)(s32)mem_s8(rec + 597) << 4), 0);
            if (mem_u16(mem_u32(0x8009B15C + parts) + 8) == 0)
                sprite_tex_overlay(0x8009B138 + parts, (u16)mem_s16(rec + 18), (u16)mem_s16(rec + 20), 5, 10,
                                   (u8)((u32)(s32)mem_s8(rec + 597) << 4), 0);
        }
    }
    u8 cols[4] = {0, 0, 0, 0};  // sp+104: only +2 / +3 set (band_recolour reads those)
    for (u32 j = 0; j < 2; j++)
        cols[2 + j] = mem_u8(rec + 584 + j);
    for (u32 i = 0; i < 3; i++) {
        const s32 part = mem_s8(0x80047140 + i);
        if (mem_s16(rec + (u32)(part * 8) + 2) != 0)
            band_recolour(slot, cols, (s16)part, 0);
    }
    if (!(mem_u32(rec + 580) & 0x10)) {
        layers_stamp(slot, rec + 472, 0x80047128, 192, 0);
        layers_stamp(slot, rec + 472, 0x8004712C, 192, 0);
        layers_stamp(slot, rec + 500, 0x80047120, 128, 0);
        layers_stamp(slot, rec + 508, 0x80047124, 128, 0);
        layers_stamp(slot, rec + 476, 0x80047118, 160, 0);
    }
    layers_stamp(slot, rec + 532, 0x80047138, 192, (mem_u32(rec + 580) & 0x8) ? 0x2B : 0);
    layers_stamp(slot, rec + 516, 0x80047130, 160, 0);
    layers_stamp(slot, rec + 524, 0x80047134, 160, 0);
    if (mem_u32(rec + 580) & 0x40) {
        sprite_flip_x(0x8009B23C + parts);  // part 7
        sprite_flip_x(0x8009B3A8 + parts);  // part 14
    }
    for (u32 i = 0; i < 17; i++) {
        ents[4 * i] = 0;  // sh zero: only the file half; the colour bytes keep the first list's
        ents[4 * i + 1] = 0;
        const s32 part = mem_s8(0x80047104 + i);
        if (mem_s8(0x800470D4 + (u32)part) == 8)
            for (u32 k = 0; k < 4; k++)
                ents[4 * i + k] = mem_u8(rec + 336 + 4 * i + k);
    }
    layers_stamp(slot, ents, 0x80047104, 224, 0);
    const u32 blk = 60 * (u32)(s32)slot;  // per-slot block at 0x800747D0
    u8 r;
    r = (u8)layer_palette_keys(slot, rec + 200, 0x80047104, 64, 0x800747DC + blk);
    mem_w8(0x800747D0 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 268, 0x80047104, 64, 0x800747E0 + blk);
    mem_w8(0x800747D1 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 336, 0x80047104, 224, 0x80074808 + blk);
    mem_w8(0x800747DB + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 476, 0x80047118, 160, 0x800747E4 + blk);
    mem_w8(0x800747D2 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 500, 0x80047120, 128, 0x800747E8 + blk);
    mem_w8(0x800747D3 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 508, 0x80047124, 128, 0x800747EC + blk);
    mem_w8(0x800747D4 + blk, r);
    mem_w8(0x800747D5 + blk, 0);
    r = (u8)layer_palette_keys(slot, rec + 472, 0x8004712C, 192, 0x800747F4 + blk);
    mem_w8(0x800747D6 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 516, 0x80047130, 160, 0x800747F8 + blk);
    mem_w8(0x800747D7 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 524, 0x80047134, 160, 0x800747FC + blk);
    mem_w8(0x800747D8 + blk, r);
    r = (u8)layer_palette_keys(slot, rec + 532, 0x80047138, 192, 0x80074800 + blk);
    mem_w8(0x800747D9 + blk, r);
}

// N64 0x8001A4CC: scans the 16 palette keys of band `band` (u16 at pal + 2 ((band + 16) & 0xFF) + 2 k; the
// colour 32 bytes before it) for each of the two key fields (masks 0x80047154, shifts 0x80047158). A key with no bits
// outside the field and >= 2 sets result bit 1 << field. Field value < 16: the largest key so far (best[f], kept
// across calls) wins and its colour goes to out[f]. Field value >= 16: the smallest value is kept locally, and its
// colour goes to out[f] only when best[f] is still 0 after the band. Returns the field bits.
// `out` / `best`: the caller's stack arrays of two u16 (host).
u32 layer_palette_scan(u32 pal, s32 band, u16 *out, u16 *best) {
    u32 result = 0;      // a0
    u16 low_val[2];      // sp+0: the smallest field value >= 16 (starts 255)
    u16 low_colour[2];   // sp+8: its colour
    for (u32 f = 0; f < 2; f++) {
        u32 t4 = (u32)(band + 16) & 0xFF;
        const u32 end = t4 + 16;
        low_val[f] = 255;
        low_colour[f] = 0;
        if (t4 < end) {  // always (t4 <= 255)
            u32 at = pal + 2 * t4;  // t2
            do {
                const u16 key = mem_u16(at);
                const u16 mask = mem_u16(0x80047154 + 2 * f);
                if (((u32)key & ~(u32)mask) == 0 && key >= 2) {
                    const u32 shift = mem_u8(0x80047158 + f);
                    const u32 v = (u32)((s32)((u32)mask & (u32)key) >> shift);
                    const u16 val = (u16)v;
                    result |= 1u << f;
                    if (val < 16) {
                        if (best[f] < key) {
                            best[f] = key;
                            out[f] = mem_u16(at - 32);
                        }
                    } else if (val < low_val[f]) {
                        low_val[f] = (u16)v;
                        low_colour[f] = mem_u16(at - 32);
                    }
                }
                t4++;
                at += 2;
            } while (t4 < end);
        }
        if (best[f] == 0)
            out[f] = low_colour[f];
    }
    return result;
}

// N64 0x8001A65C: runs layer_palette_scan over the palettes (+36) of slot `slot`'s parts named by the 0-ended list
// `list` whose entry (s16 at `entries` + 4 i) is nonzero and whose kind (0x800470D4[part]) is nonzero: band
// `band` & 0xFF for kind 8, else 0. best / out start at 0 and are shared by all parts. Stores the two out colours
// at `dst` (N64 address) when nonzero; returns the OR of the field bits.
u32 layer_palette_keys(s16 slot, u32 entries, u32 list, s32 band, u32 dst) {
    u16 best[2];  // sp+16
    u16 out[2];   // sp+24
    for (u32 f = 0; f < 2; f++) {
        best[f] = 0;
        out[f] = 0;
    }
    u32 bits = 0;  // s0
    const u32 parts = 1300 * (u32)(s32)slot;  // s3
    u32 ent = entries;
    for (u32 p = list; mem_s8(p) != 0; p++, ent += 4) {
        if (mem_s16(ent) == 0)
            continue;
        const s32 part = mem_s8(p);
        const s8 kind = mem_s8(0x800470D4 + (u32)part);
        if (kind == 0)
            continue;
        const u32 pal = mem_u32(0x8009B0F4 + 52 * (u32)part + parts);  // the part record's palette (+36)
        const s32 b = (kind == 8) ? (s32)((u32)band & 0xFF) : 0;
        bits |= layer_palette_scan(pal, b, out, best);
    }
    if (dst != 0)
        for (u32 f = 0; f < 2; f++)
            mem_w16(dst + 2 * f, out[f]);
    return bits;
}

// N64 0x8001A7C8: returns 5 (appearance_build's limit for src+1, stored at rec+597).
s32 appearance_skin_tone_limit() { return 5; }

// N64 0x8001A7D0: returns 7 (appearance_build's limit for src+10, stored at rec+598).
s32 appearance_hair_colour_limit() { return 7; }

// N64 0x8001A7D8: returns 8.
s32 appearance_body_limit() { return 8; }

// N64 0x8001A7E0: returns 87.
s32 appearance_lower_limit() { return 87; }

// N64 0x8001A7E8: option count for one appearance slot of the wrestler-appearance builder (appearance_build, its only
// caller). Reads the record that the pointer table 0x80044E60 holds for index `idx`: 0x3A (58) when the record's
// s16 words +4, +2 and +34 are all zero, else 0. The caller clamps its byte to this count.
s32 appearance_upper_limit(s8 unused_a0, s8 idx) {
    (void)unused_a0;  // a0 is set up by the caller but never read
    u32 rec = mem_u32(0x80044E60 + (u32)((s32)idx * 4));  // pointer table 0x80044E60 (s8 index, not checked)
    if (mem_s16(rec + 4) != 0)
        return 0;
    if (mem_s16(rec + 2) != 0)
        return 0;
    return mem_s16(rec + 34) == 0 ? 0x3A : 0;  // sltiu / subu / andi 0x3A
}

// N64 0x8001A82C: option count for another appearance slot (caller appearance_build). Same record as appearance_upper_limit
// (pointer table 0x80044E60 at `idx`): 21 when its s16 words +4, +2 and +34 are all zero, else 10.
s32 appearance_headwear_limit(s8 unused_a0, s8 idx) {
    (void)unused_a0;  // a0 is set up by the caller but never read
    u32 rec = mem_u32(0x80044E60 + (u32)((s32)idx * 4));  // pointer table 0x80044E60 (s8 index, not checked)
    if (mem_s16(rec + 4) != 0)
        return 10;
    if (mem_s16(rec + 2) != 0)
        return 10;
    if (mem_s16(rec + 34) == 0)
        return 21;
    return 10;
}

// N64 0x8001A86C: constant option count (7) for an appearance slot (caller appearance_build passes three s8 values,
// not read).
s32 appearance_item27_limit(s8 a0, s8 a1, s8 a2) {
    (void)a0; (void)a1; (void)a2;
    return 7;
}

// N64 0x8001A874: constant option count (6) for an appearance slot (caller appearance_build passes three s8 values,
// not read).
s32 appearance_item30_limit(s8 a0, s8 a1, s8 a2) {
    (void)a0; (void)a1; (void)a2;
    return 6;
}

// N64 0x8001A87C: constant option count (7) for an appearance slot (caller appearance_build passes three s8 values,
// not read).
s32 appearance_item39_limit(s8 a0, s8 a1, s8 a2) {
    (void)a0; (void)a1; (void)a2;
    return 7;
}

// N64 0x8001A884: constant option count (19) for an appearance slot (caller appearance_build passes three s8 values,
// not read).
s32 appearance_item42_limit(s8 a0, s8 a1, s8 a2) {
    (void)a0; (void)a1; (void)a2;
    return 19;
}

// N64 0x8001A88C: constant option count (32) for an appearance slot (caller appearance_build passes three s8 values,
// not read).
s32 appearance_item48_limit(s8 a0, s8 a1, s8 a2) {
    (void)a0; (void)a1; (void)a2;
    return 32;
}

// N64 0x8001A894: constant option count (27) for an appearance slot (caller appearance_build, no arguments set up).
s32 appearance_item36_limit() {
    return 27;
}

// N64 0x8001A89C: constant option count (5) for an appearance slot (caller appearance_build, no arguments set up).
s32 appearance_item9_limit() {
    return 5;
}

// N64 0x8001A8A4: constant option count (51) for an appearance slot (caller appearance_build passes one s8, not read).
s32 appearance_item12_limit(s8 a0) {
    (void)a0;
    return 51;
}

// N64 0x8001A8AC: constant option count (16) for an appearance slot (caller appearance_build passes two s8 values,
// not read).
s32 appearance_item15_limit(s8 a0, s8 a1) {
    (void)a0; (void)a1;
    return 16;
}

// N64 0x8001A8B4: option count for an appearance slot (caller appearance_build). Reads the record that the pointer
// table 0x80046750 holds for index `idx` (the third argument): 0x33 (51) when its s16 word +4 is zero, else 0.
s32 appearance_item18_limit(s8 unused_a0, s8 unused_a1, s8 idx) {
    (void)unused_a0; (void)unused_a1;  // set up by the caller but never read
    u32 rec = mem_u32(0x80046750 + (u32)((s32)idx * 4));  // pointer table 0x80046750 (s8 index, not checked)
    return mem_s16(rec + 4) == 0 ? 0x33 : 0;  // sltiu / subu / andi 0x33
}

// N64 0x8001A8DC: returns 32.
s32 appearance_item21_limit() {
    return 32;
}

// N64 0x8001A8E4: returns 32.
s32 appearance_face_detail_limit() {
    return 32;
}

// Not in the original as a function (the asm inlines this loop twice in ring_tick): for each of the 5 part
// records (52 bytes) from `parts`, each of its vertices (count s8 at +2, 16-byte vertices from the pointer at +20):
// a vertex at y >= 91 gets y = 540 - prev when x * z < 0, else 540 + prev; a lower one gets y = -jitter when x is 0,
// else y = jitter when z is 0 (else it keeps its y). Every vertex's alpha byte (+15) is set to `alpha`.
static void func_8001BB84_vtx_pass(u32 parts, s32 prev, s32 jitter, u8 alpha) {
    const s32 high = prev + 540;  // t4
    const s32 low = 540 - prev;   // t3
    const s32 neg = -jitter;      // t2
    for (u32 p = 0; p < 5; p++) {
        const u32 rec = parts + 52u * p;
        if (mem_s8(rec + 2) == 0)
            continue;
        u32 vtx = mem_u32(rec + 20);
        // The count is re-read every pass and compared unsigned (sltu) with the sign-extended byte.
        for (u32 i = 0; i < (u32)(s32)mem_s8(rec + 2); i++, vtx += 16) {
            if (!(mem_s16(vtx + 2) < 91)) {
                if ((s32)mem_s16(vtx + 0) * (s32)mem_s16(vtx + 4) < 0)
                    mem_w16(vtx + 2, (u16)low);
                else
                    mem_w16(vtx + 2, (u16)high);
            } else if (mem_s16(vtx + 0) == 0) {
                mem_w16(vtx + 2, (u16)neg);
            } else if (mem_s16(vtx + 4) == 0) {
                mem_w16(vtx + 2, (u16)jitter);
            }
            mem_w8(vtx + 15, alpha);
        }
    }
}

// N64 0x8001BB84: one frame of the ring's bounce and the arena's scenery. The ring bounce (target 0x8007CE88,
// height 0x8007CE8C, step 0x8007CE90) moves the height by the step until it is within 0.1 of the target; then the
// target flips to -0.3 x itself and the step becomes (target - height) / 6, or, once |target| < 0.1, all three are
// cleared. The ring node (0x80075C90) is raised to the height and its tree updated. In arena kind 1 (0x8007CE84)
// a fade level 0-192 (`a`, or from the camera's ground distance when `a` < 0) and a wobble (+-2 while the countdown
// 0x8007CE86 runs) are written into two sets of scenery vertices when either changed. Then backdrop_animate.
// - |target - height| > 0.1: height += step. Else target = -(target x 0.3) in double; |target| < 0.1 clears target,
//   height and step, else step = (target - height) x (1/6) in double.
// - mtx_set_translation(node +28, 0, height, 0); node_tree_update(node).
// - kind 1: t = `a`, or (sqrt(x^2 + z^2) of the camera eye - 280) x 0.0019230769 (1/520) when `a` < 0; clamped to
//   0..1; level = (u32)(t x 192). The countdown, when nonzero, gives wobble = ((countdown & 2) << 1) - 2 and counts
//   down. If the level's low byte differs from 0x80047C10 or the wobble from 0x80047C11 (s8): the parts at 0x80077EF8
//   get func_8001BB84_vtx_pass(prev wobble, jitter, level), where jitter = 3 x (rng_main() % 3 - 1) when the previous
//   wobble is nonzero, else 0; if the wobble changed, the parts at 0x8007789C get the same pass (a new jitter) with
//   alpha 255. Then the level and the wobble are stored.
void ring_tick(f32 a) {
    const u32 target = 0x8007CE88;  // f32: ring bounce target
    const u32 height = 0x8007CE8C;  // f32: ring bounce height
    const u32 step = 0x8007CE90;    // f32: ring bounce step per frame
    if (0.1 < (f64)absf_b(mem_f32(target) - mem_f32(height))) {  // 0x8004AD90
        mem_wf32(height, mem_f32(height) + mem_f32(step));
    } else {
        const f32 to = (f32)(-((f64)mem_f32(target) * 0.3));  // 0x8004AD98
        mem_wf32(target, to);
        if ((f64)absf_b(to) < 0.1) {
            mem_w32(target, 0);
            mem_w32(height, 0);
            mem_w32(step, 0);
        } else {
            mem_wf32(step, (f32)((f64)(mem_f32(target) - mem_f32(height)) * 0.16666666666666666));  // 0x8004ADA0
        }
    }
    {
        // mtx_set_translation(0x80075CAC = ring node 0x80075C90 +28, 0, height, 0): the matrix lives in RDRAM, so
        // it is copied through a host temporary (only elements 12-14 change). a2 is the raw word at the height.
        const u32 m = 0x80075CAC;
        f32 hm[16];
        for (u32 k = 0; k < 16; k++)
            hm[k] = mem_f32(m + 4 * k);
        mtx_set_translation(hm, 0.0f, mem_f32(height), 0.0f);
        for (u32 k = 0; k < 16; k++)
            mem_wf32(m + 4 * k, hm[k]);
    }
    node_tree_update(0x80075C90);  // the ring's render nodes

    if (mem_s16(0x8007CE84) == 1) {  // arena kind
        f32 eye_x, t, eye_z;          // sp+16, sp+20, sp+24 (sp+20 receives the eye's y, then t)
        if ((f64)a < 0.0) {
            camera_eye_get(&eye_x, &t, &eye_z);
            const f32 dist = sqrtf_n64(eye_x * eye_x + eye_z * eye_z);
            const f32 off = (f32)((f64)dist - 280.0);                // 0x8004ADA8
            t = (f32)((f64)off * 0.0019230769230769232);              // 0x8004ADB0
        } else {
            t = a;
        }
        if ((f64)t < 0.0)
            t = 0.0f;  // sw zero
        else if (1.0 < (f64)t)  // 0x8004ADB8
            t = 1.0f;
        // (u32)(t x 192.0) through the compiler's double -> unsigned sequence.
        const f64 scaled = (f64)t * 192.0;  // 0x8004ADC0
        u32 level;
        if (2147483648.0 <= scaled)  // 0x8004ADC8
            level = (u32)(s32)(scaled - 2147483648.0) | 0x80000000u;
        else
            level = (u32)(s32)scaled;

        s32 wobble = 0;  // s3
        const s16 countdown = mem_s16(0x8007CE86);
        if (countdown != 0) {
            wobble = (((s32)countdown & 2) << 1) - 2;
            mem_w16(0x8007CE86, (u16)((s32)countdown - 1));
        }

        if ((level & 0xFF) != mem_u8(0x80047C10) || (s32)(s8)wobble != (s32)mem_s8(0x80047C11)) {
            // First set: alpha = the level.
            s32 prev = (s8)mem_u8(0x80047C11);  // s0: the previous wobble
            s32 jitter = 0;                     // t1
            if (prev != 0)
                jitter = ((s32)rng_main() % 3 - 1) * 3;
            func_8001BB84_vtx_pass(0x80077EF8, prev, jitter, (u8)level);

            // Second set, only when the wobble changed: alpha 255.
            prev = mem_s8(0x80047C11);
            if ((s32)(s8)wobble != prev) {
                jitter = 0;
                if (prev != 0)
                    jitter = ((s32)rng_main() % 3 - 1) * 3;
                func_8001BB84_vtx_pass(0x8007789C, prev, jitter, 255);
            }
            mem_w8(0x80047C10, (u8)level);
            mem_w8(0x80047C11, (u8)wobble);
        }
    }
    backdrop_animate();
}

}  // namespace wm2000
