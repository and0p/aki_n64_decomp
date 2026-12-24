// wt_main_text_objects.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_text_objects.cpp;
// checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x80028E90: makes (or finds) the text for (text, kind); returns its 24-byte slot, 0 when there is no slot or
// no memory. text & 0x40000000: a number (low 20 bits), formatted into a stack buffer while rendering.
// No Mercy: text_load (0x8000B354). Not the same function (that one builds the created wrestlers' attires): this
// is No Mercy's text_create (0x80009F6C), simpler: no 32767-byte budget, no margin, no scratch copy; kind bits
// 1 / 4 / 2 / 8 each run their own pass after rendering.
// - text_slot_find (text_slot_find): the slot; 0 -> return 0. A slot already made (+0 != 0) is returned as is.
// - +0 = the string (or the stack buffer, with number_format writing the number into it); +18 = kind.
// - text_measure measures it (+8 the bitmap size); +4 = heap_alloc(+8), cleared; none -> +0 = 0, return 0.
// - text_render renders it; +0 = the number word again for a number.
// - kind & 1: text_italic; & 4: text_bold; & 2: text_thicken; & 8: text_outline_pass.
// Revenge: text_create (0x8002A2FC).
u32 text_create(u32 text, u16 kind) {
    u32 slot = text_slot_find(text, kind);
    if (slot == 0)
        return 0;
    if (mem_u32(slot + 0) != 0)
        return slot;  // already made
    u32 number = text & 0x40000000;
    if (number != 0) {
        // ? the original's buffer is its own stack (sp+44, 44 bytes), which has no address here: a stand-in as No
        // Mercy's text_create uses (A_STK_NUMBUF 0x807FE500)
        const u32 numbuf = 0x807FE500;
        mem_w32(slot + 0, numbuf);
        number_format(numbuf, text & 0x000FFFFF, kind);
    } else {
        mem_w32(slot + 0, text);
    }
    mem_w16(slot + 18, kind);
    text_measure(slot, kind);
    u32 bitmap = heap_alloc(mem_u32(slot + 8));
    mem_w32(slot + 4, bitmap);
    if (bitmap == 0) {
        mem_w32(slot + 0, 0);
        return 0;
    }
    mem_zero(mem_u32(slot + 4), mem_u32(slot + 8));
    text_render(slot, kind);
    if (number != 0)
        mem_w32(slot + 0, text);  // the number word again, not the dead stack buffer
    if (kind & 1)
        text_italic(slot, kind);
    if (kind & 4)
        text_bold(slot);
    if (kind & 2)
        text_thicken(slot);
    if (kind & 8)
        text_outline_pass(slot);
    return slot;
}

// N64 0x80028FCC: frees a text: when its string is a buffer of the pool *0x80062078 (2176 bytes) that buffer is
// cleared too (text_buf_free); then the bitmap (+4) is freed and the string word cleared. Nothing for a free slot.
// No Mercy: text_release (0x8000A1BC). The pool is 2176 bytes (not 3520); the bitmap word +4 is freed but not
// cleared.
// Revenge: text_release (0x8002A5F4).
void text_release(u32 text) {
    u32 str = mem_u32(text + 0);
    if (str == 0)
        return;
    u32 pool = mem_u32(0x80062078);  // u32: the string buffer pool (No Mercy's A_STR_POOL)
    if (!(str < pool) && str < pool + 2176)
        text_buf_free(str);
    heap_free(mem_u32(text + 4));
    mem_w32(text + 0, 0);
}

// N64 0x80027F00: draws a text's string (+0) into its zeroed 4-bit bitmap (+4, pitch +12 pixels). Kind bits: 0x10
// right to left from x = +16; 0x20 bottom up, from y = (rows - 1) * pitch (? as the asm has it) and 14 up per line;
// 0x40 starts with drawing off. Colour byte 0x80062084 starts at 87. Codes: '\n' new line; "#c" moves the pen by
// base-36 digit c; "$c" big digit c (big_digit_draw); "@c" sets the colour byte to c; '<' / '{' (with 0x40) turn
// drawing on, '>' / '}' turn it off ('{' without 0x40 turns it off, '}' without 0x40 on); any other character is a
// glyph (glyph_draw), two bytes when its first byte has bit 0x80 (EUC-JP). While drawing is off the codes still
// consume their bytes but draw nothing and the pen does not move.
// - ? a '\n' while drawing is off does not reset x or move y.
// Revenge: text_render (0x800295B4).
void text_render(u32 text, u32 kind) {
    mem_w8(0x80062084, 87);  // u8: the current glyph colour (No Mercy's A_COLOUR)
    u32 off_mode = kind & 0x40;
    s32 draw = (off_mode != 0) ? 0 : 1;
    u32 rtl = kind & 0x10;
    u32 p = mem_u32(text + 0);
    s32 x = (rtl != 0) ? mem_s16(text + 16) : 0;
    u32 up = kind & 0x20;  // sp+68
    s32 y;
    if (up != 0)
        y = (s32)((u32)(mem_s16(text + 14) - 1) * (u32)mem_s16(text + 12));  // ? rows - 1 times the pitch
    else
        y = 0;
    u8 c = mem_u8(p);
    while (c != 0) {
        s32 adv = 0;
        switch (c) {
        case '\n':
            if (draw != 0) {
                x = (rtl != 0) ? mem_s16(text + 16) : 0;
                if (up != 0)
                    y -= 14;
                else
                    y += 14;
            }
            p += 1;
            break;
        case '<':
            if (off_mode != 0)
                draw = 1;
            p += 1;
            break;
        case '>':
            if (off_mode != 0)
                draw = 0;
            p += 1;
            break;
        case '{':
            draw = (off_mode != 0) ? 1 : 0;
            p += 1;
            break;
        case '}':
            draw = (off_mode != 0) ? 0 : 1;
            p += 1;
            break;
        case '#':
            if (draw != 0)
                adv = base36_digit(mem_u8(p + 1));
            p += 2;
            break;
        case '$':
            if (draw != 0)
                adv = big_digit_draw(mem_u8(p + 1), mem_u32(text + 4), x, y, mem_s16(text + 12), kind);
            p += 2;
            break;
        case '@':
            if (draw != 0)
                mem_w8(0x80062084, mem_u8(p + 1));  // the colour byte
            p += 2;
            break;
        default: {
            u8 first = c;
            if (draw != 0) {
                adv = glyph_draw(p, mem_u32(text + 4), x, y, mem_s16(text + 12), kind);
                first = mem_u8(p);  // reloaded after the call
            }
            p += (first & 0x80) ? 2 : 1;
            break;
        }
        }
        if (rtl == 0)
            x += adv;
        else
            x -= adv;
        c = mem_u8(p);
    }
}

// N64 0x80028194: counts the neighbours of bitmap byte (x, y) (x in bytes; `cur`'s low byte is the threshold
// colour) for the thicken passes. When the byte's left pixel is empty: +16 for each of the pixel above, below, to
// the left (previous byte's low nibble) and to the right (own low nibble) at or above the threshold's high / low
// nibble. When its right pixel is empty: +1 for each of above, below (low nibbles, against the threshold's low
// nibble), own high nibble and next byte's high nibble (against the threshold's high nibble). Neighbours off the
// bitmap read as 0. The byte's pitch is +12 / 2. Returns at most 64 + 4.
// Revenge: text_outline_edge (0x80029868).
u32 text_outline_edge(u32 text, s32 x, s32 y, u32 cur) {
    s32 pitch = mem_s16(text + 12);  // pixels
    u32 col = mem_u32(text + 4) + (u32)x;
    u32 at = col + (u32)((s32)((u32)y * (u32)pitch) / 2);
    u8 self = mem_u8(at);
    u8 up = 0;
    if (y != 0)
        up = mem_u8(col + (u32)((s32)((u32)(y - 1) * (u32)pitch) / 2));
    u8 down = 0;
    if (y < mem_s16(text + 14) - 1)
        down = mem_u8(col + (u32)((s32)((u32)(y + 1) * (u32)pitch) / 2));
    u8 left = (x != 0) ? mem_u8(at - 1) : 0;
    u8 right = 0;
    if (x < pitch / 2 - 1)
        right = mem_u8(at + 1);
    u8 thr = (u8)cur;  // the low byte of the argument (lbu 15(sp))
    u32 n = 0;
    s32 self_hi = self & 0xF0;
    if (self_hi == 0) {
        s32 thr_hi = thr & 0xF0;
        if (!((up & 0xF0) < thr_hi))
            n = 16;
        if (!((down & 0xF0) < thr_hi))
            n = (n + 16) & 0xFF;
        s32 thr_lo = thr & 0xF;
        if (!((left & 0xF) < thr_lo))
            n = (n + 16) & 0xFF;
        if (!((self & 0xF) < thr_lo))
            n = (n + 16) & 0xFF;
    }
    if ((self & 0xF) == 0) {
        s32 thr_lo = thr & 0xF;
        s32 thr_hi = thr & 0xF0;
        if (!((up & 0xF) < thr_lo))
            n = (n + 1) & 0xFF;
        if (!((down & 0xF) < thr_lo))
            n = (n + 1) & 0xFF;
        if (!(self_hi < thr_hi))
            n = (n + 1) & 0xFF;
        if (!((right & 0xF0) < thr_hi))
            n = (n + 1) & 0xFF;
    }
    return n;
}

// N64 0x80028384: the unit suffix string for number flags & 0xF000 (EUC-JP): 0x1000 0x80035CA0 (a "points" kanji),
// 0x2000 0x80035CA4 (fullwidth '%'), 0x3000 0x80035CA8 ("bouts"), 0x4000 0x80035CAC ("wins"), 0x5000 0x80035CB0
// ("losses"), 0x6000 0x80035CB4 ("minutes"), 0x7000 0x80035CB8 (fullwidth "pts."); else 0x80035CC4 ("").
u32 number_suffix(u32 flags) {
    switch (flags & 0xF000) {
    case 0x1000: return 0x80035CA0;
    case 0x2000: return 0x80035CA4;
    case 0x3000: return 0x80035CA8;
    case 0x4000: return 0x80035CAC;
    case 0x5000: return 0x80035CB0;
    case 0x6000: return 0x80035CB4;
    case 0x7000: return 0x80035CB8;
    default: return 0x80035CC4;
    }
}

// N64 0x8002842C: the largest power of ten not above `value` (1 for value < 10); 10 at least in percent mode (flags
// & 0xF000 == 0x2000: the value is in tenths, at least "0.x").
s32 number_pow10(s32 value, u32 flags) {
    s32 p = 1;
    for (;;) {
        value = WT_DIV(value, 10);
        if (value <= 0)
            break;
        p = (s32)((u32)p * 10u);
    }
    if ((flags & 0xF000) == 0x2000 && p == 1)
        p = 10;
    return p;
}

// N64 0x8002849C: writes a number as text at `out`; returns the address of its end (the terminator). `value` is 20
// bits, bit 0x80000 its sign ('-' then the magnitude). Flags & 0xF000 == 0x2000: tenths, a '.' (0x80034B98) before
// the last digit; any flags & 0xF000: a unit suffix (number_suffix) appended with str_copy. Digits from 0x80034B88.
// Revenge: number_format (0x80029A24).
u32 number_format(u32 out, u32 value, u32 flags) {
    u32 fl = flags & 0xFFFF;
    s32 v = (s32)value;
    if ((s32)(value << 12) < 0) {
        v = (s32)((0u - value) & 0x000FFFFF);
        mem_w8(out, '-');
        out += 1;
    }
    s32 div = number_pow10(v, fl);
    if (div != 0) {
        do {
            s32 q = WT_DIV(v, div);
            s32 d = WT_REM(q, 10);
            u32 digit = 0x80034B88u + (u32)d;  // "0123456789ABCDEF"
            if (div < 10 && (fl & 0xF000) == 0x2000) {
                mem_w8(out, mem_u8(0x80034B98));  // '.'
                out += 1;
            }
            div = WT_DIV(div, 10);
            u8 ch = mem_u8(digit);
            mem_w8(out + 1, 0);
            out += 1;
            mem_w8(out - 1, ch);
        } while (div != 0);
    }
    if ((fl & 0xF000) != 0)
        out = str_copy(out, number_suffix(fl));
    return out;
}

// N64 0x800287EC: a thicken pass (text_create kind & 2): every byte of the bitmap (in order, in place) whose left
// pixel has at least three full-ink (15) neighbours (text_outline_edge with threshold 255: high count >= 48) gets 3
// ORed
// into its left pixel, and likewise 3 into its right pixel for three or more full right-pixel neighbours.
// Revenge: text_glow (0x80029E94). Medium confidence.
void text_thicken(u32 text) {
    for (s32 row = 0; row < mem_s16(text + 14); row++) {
        for (s32 col = 0; col < mem_s16(text + 12) / 2; col++) {
            u8 b = mem_u8(mem_u32(text + 4) + (u32)col +
                          (u32)((s32)((u32)row * (u32)mem_s16(text + 12)) / 2));
            u32 n = text_outline_edge(text, col, row, 255);
            if (!((s32)(n & 0xF0) < 33))
                b = (u8)(b | 0x30);
            if (!((s32)(n & 0xF) < 3))
                b = (u8)(b | 0x3);
            mem_w8(mem_u32(text + 4) + (u32)col + (u32)((s32)((u32)row * (u32)mem_s16(text + 12)) / 2), b);
        }
    }
}

// N64 0x8002891C: italics (text_create kind & 1): shifts each bitmap row right, in place, by (line height - row % line
// height - 1) / 4 pixels, line height 24 with kind & 0x100 else 14, so the top of each line leans right; the bytes
// uncovered on the left are cleared. Every row, from 0.
// Revenge: text_italic (0x80029FFC).
void text_italic(u32 text, u32 kind) {
    u32 tall = kind & 0x100;
    for (s32 row = 0; row < mem_s16(text + 14); row++) {
        s32 pitch_b = mem_s16(text + 12) / 2;  // bytes a row
        s32 off = (s32)((u32)row * (u32)mem_s16(text + 12));  // in pixels; halved below
        s32 d = pitch_b - 1;
        s32 shift;  // pixels
        if (tall != 0)
            shift = (23 - WT_REM(row, 24)) / 4;
        else
            shift = (13 - WT_REM(row, 14)) / 4;
        s32 bytes = shift / 2;
        u32 src = mem_u32(text + 4) + (u32)pitch_b - (u32)bytes + (u32)(off / 2) - 1;
        if (bytes < d) {
            u32 odd = (u32)shift & 1;
            do {
                s32 row_b = (s32)((u32)row * (u32)mem_s16(text + 12)) / 2;
                u32 bitmap = mem_u32(text + 4);
                u32 w;
                if (src == 0)  // ? the original tests the address against 0 (never true in practice)
                    w = mem_u8(src);
                else
                    w = ((u32)mem_u8(src - 1) << 8 | mem_u8(src)) & 0xFFFF;
                if (odd != 0)
                    mem_w8(bitmap + (u32)d + (u32)row_b, (u8)((s32)w >> 4));
                else
                    mem_w8(bitmap + (u32)d + (u32)row_b, (u8)w);
                d--;
                src--;
            } while (bytes < d);
        }
        while (d >= 0) {
            u32 at = mem_u32(text + 4) + (u32)d;
            d--;
            mem_w8(at + (u32)((s32)((u32)row * (u32)mem_s16(text + 12)) / 2), 0);
        }
    }
}

// N64 0x80028B1C: fills half-inked bytes (text_create kind & 4), walking the bitmap bytes in order: a byte (not the
// last of its row) whose right pixel is empty and whose next byte's left pixel is full ink (15) gets its right pixel
// set to 15; then a byte (not the first of its row) whose left pixel is empty and right pixel is 15 gets its left
// pixel set to 15 (reading the byte after the first step).
void text_bold(u32 text) {
    u32 p = mem_u32(text + 4);
    for (s32 row = 0; row < mem_s16(text + 14); row++) {
        for (s32 col = 0; col < mem_s16(text + 12) / 2; col++, p++) {
            if (col < mem_s16(text + 12) / 2 - 1) {
                u8 b = mem_u8(p);
                if ((b & 0xF) == 0 && (mem_u8(p + 1) & 0xF0) == 0xF0)
                    mem_w8(p, (u8)(b | 0xF));
            }
            if (col != 0) {
                u8 b = mem_u8(p);
                if ((b & 0xF0) == 0 && (b & 0xF) == 15)
                    mem_w8(p, (u8)(b | 0xF0));
            }
        }
    }
}

// N64 0x80028BF8: an outline pass (text_create kind & 8): every byte of the bitmap (in order, in place) whose left
// pixel is empty and has a neighbour of colour 2 or more (text_outline_edge with threshold 0x22) gets colour 1 there,
// and likewise for its right pixel.
// Revenge: text_outline_in_place (0x8002A1C4).
void text_outline_pass(u32 text) {
    for (s32 row = 0; row < mem_s16(text + 14); row++) {
        for (s32 col = 0; col < mem_s16(text + 12) / 2; col++) {
            u8 b = mem_u8(mem_u32(text + 4) + (u32)col +
                          (u32)((s32)((u32)row * (u32)mem_s16(text + 12)) / 2));
            u32 n = text_outline_edge(text, col, row, 34);
            if ((n & 0xF0) != 0 && (b & 0xF0) == 0)
                b = (u8)(b | 0x10);
            if ((n & 0xF) != 0 && (b & 0xF) == 0)
                b = (u8)(b | 0x1);
            mem_w8(mem_u32(text + 4) + (u32)col + (u32)((s32)((u32)row * (u32)mem_s16(text + 12)) / 2), b);
        }
    }
}

// N64 0x80028D40: the text slot for (text, kind): builds a key record on the stack (+0 the string) and hashes it
// (text_key_hash: +20 length, +22 hash); returns the slot of the table *0x80062070 (128 slots of 24 bytes) whose
// string, kind (+18), hash and length all match, else the first free slot (string 0) with the key's length and hash
// stored, else 0.
// - ? the key record is the original's stack (sp+36, 24 bytes), which has no address here: a stand-in, as No
//   Mercy's text_slot_find uses (A_STK_KEY 0x807FE540). Its +18 is never written, as in the original.
u32 text_slot_find(u32 text, u32 kind) {
    const u32 key = 0x807FE540;  // stand-in for the stack key record
    mem_w32(key + 0, text);
    text_key_hash(key);
    u32 table = mem_u32(0x80062070);  // u32: the text table (No Mercy's A_TEXTS)
    u32 t = table;
    for (s32 i = 0; i < 128; i++, t += 24) {
        if (mem_u32(t + 0) == text && mem_u16(t + 18) == kind &&  // u16 vs the full a1
            mem_u16(key + 22) == mem_u16(t + 22) && mem_u16(key + 20) == mem_u16(t + 20))
            return t;
    }
    t = table;
    for (s32 i = 0; i < 128; i++, t += 24) {
        if (mem_u32(t + 0) == 0) {
            mem_w16(t + 20, mem_u16(key + 20));
            mem_w16(t + 22, mem_u16(key + 22));
            return t;
        }
    }
    return 0;
}
}  // namespace wt
