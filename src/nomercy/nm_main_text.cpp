// Main-segment text helpers (0x80007FB8-0x800090CC): walking strings of 1- and 2-byte chars, the 40-slot string buffer
// pool, bit packing (7-bit text), glyph lookup / widths, the inline escapes ('#' gap, '$' big digit, '%' name token,
// '@' colour) and drawing glyphs into the 4-bit text bitmaps text_create allocates.
// Static port from the asm, not yet run against a recording; nothing calls these yet.
#include "nm_main_text.h"
#include "nm_libultra.h"
#include "nm_main_objects_draw.h"
#include "nm_main_wrestler_data.h"

namespace nm {

namespace {

enum : u32 {
    A_TEXT_POOL = 0x8009EDD8,      // u32: base of the string buffer pool, 40 records of 88 bytes (set at run time)
    A_CHAR2_TABLE = 0x80067C60,    // 2-byte chars, 0-terminated (filled at run time)
    A_CUR_SLOT = 0x8004597C,       // s32: the slot a "P0" / "p0" token names
    A_SLOT_NAME_ID = 0x800A4038,      // s32[4]: each slot's name id (-1 empty)
    A_SLOT_NAME_BANK = 0x800A8958,      // s32[4]: each slot's name bank
    A_C_TOKEN_NAMES = 0x800BD900,  // u16[8]: a 'C' token's name word (low 12 bits the id, bits 12-13 the bank)
    A_COLOR_DEFAULT = 0x80069660,  // u8: the default text colour (palette index)
    A_COLOR_DRAW = 0x80069661,     // u8: the colour glyph_draw plots with (palette index, 4 bits)
    A_TEXT_EXTRA = 0x80069664,     // s32: text_create's mode extra (0 / 1 / 2 / 8 from flags 0x30), added twice to w and h
    A_GLYPHS_BIG = 0x80065E60,     // 69-byte big glyphs (flag 0x8000): 3-byte header, 22 rows of 24 bits
    A_GLYPHS_ALT = 0x80065060,     // 30-byte small glyphs, second set (flag 0x2000): 2-byte header, 14 rows of 16 bits
    A_GLYPHS_SMALL = 0x80064260,   // 30-byte small glyphs
    A_GLYPH_BIG_MISSING = 0x800458C0,    // big glyph used for a negative index
    A_GLYPH_SMALL_MISSING = 0x80045880,  // small glyph used for a negative index
    A_BIG_DIGITS = 0x80063560,     // 192-byte big digit glyphs ('$' escape): rows of 12 bytes, 4 bits a pixel
};

// String buffer pool record (88 bytes): +0..79 the string (byte 0 = 0xFF when free / fresh), +80 key a, +84 key b.
enum : u32 { BUF_KEY_A = 80, BUF_KEY_B = 84, BUF_SIZE = 88, BUF_COUNT = 40 };

// Text record (28 bytes, the table at *0x80091C84; text_create): +0 string address (0x40000000 set = packed in place),
// +4 bitmap, +8 bitmap bytes, +12 u16 pitch (pixels), +14 u16 height, +16 u16 width, +18 u16 flags, +20 u16 length,
// +24 u32 hash.
enum : u32 { TXT_STR = 0, TXT_SIZE = 8, TXT_PITCH = 12, TXT_H = 14, TXT_W = 16, TXT_FLAGS = 18, TXT_LEN = 20, TXT_HASH = 24 };

}  // namespace

// N64 0x80007FB8: strcat: walks dst to its terminator and str_copy's src there; returns where the copy started (the old
// end of dst), not str_copy's result.
u32 str_cat(u32 dst, u32 src) {
    while (mem_u8(dst))
        dst++;
    str_copy(dst, src);
    return dst;
}

// N64 0x80007FF8: the start of the next line: just past the first '\n', else the terminator. Steps by char length
// (sjis_char_len), so a '\n' trailing a 2-byte char's lead byte is not seen.
u32 text_next_line(u32 s) {
    u8 c = mem_u8(s);
    if (!c)
        return s;
    do {
        if (c == 10)
            return s + 1;
        s += (u32)sjis_char_len(s);
        c = mem_u8(s);
    } while (c);
    return s;
}

// N64 0x8000805C: the number of lines: 1 plus the '\n' chars, stepping by char length.
s32 text_line_count(u32 s) {
    s32 n = 1;
    u8 c = mem_u8(s);
    while (c) {
        n += (c == 10);
        s += (u32)sjis_char_len(s);
        c = mem_u8(s);
    }
    return n;
}

// N64 0x800080B8: writes a horizontal gap of px pixels as '#' escapes ("#" + one base-36 digit, at most 35 each:
// '1'-'9', then 'A'-'Z' for 10-35), then a terminator; returns the terminator's address.
u32 text_put_gap(u32 out, s32 px) {
    while (px > 0) {
        s32 n = px < 35 ? px : 35;
        mem_w8(out, 35);  // '#'
        mem_w8(out + 1, (u8)(n < 10 ? n + 48 : n + 55));
        out += 2;
        px -= n;
    }
    mem_w8(out, 0);
    return out;
}

// N64 0x80008110: the string buffer pool record (*0x8009EDD8, 40 x 88 bytes) whose keys (+80, +84) are (a, b); else the
// first free one (+80 == 0); else 0.
u32 text_buf_find(u32 key_a, u32 key_b) {
    u32 r = mem_u32(A_TEXT_POOL);
    for (s32 i = 0; i < (s32)BUF_COUNT; i++, r += BUF_SIZE) {
        if (mem_u32(r + BUF_KEY_A) == key_a && mem_u32(r + BUF_KEY_B) == key_b)
            return r;
    }
    r = mem_u32(A_TEXT_POOL);
    for (s32 i = 0; i < (s32)BUF_COUNT; i++, r += BUF_SIZE) {
        if (mem_u32(r + BUF_KEY_A) == 0)
            return r;
    }
    return 0;
}

// N64 0x80008184: the pool buffer for keys (a, b), claiming a free one: 0 when either key is 0 or the pool is full. A
// newly claimed record gets its keys, its 80 string bytes zeroed and byte 0 set to 0xFF.
u32 text_buf_get(u32 key_a, u32 key_b) {
    if (key_a == 0 || key_b == 0)
        return 0;
    u32 r = text_buf_find(key_a, key_b);
    if (!r)
        return 0;
    if (mem_u32(r + BUF_KEY_A) != 0)
        return r;
    mem_w32(r + BUF_KEY_A, key_a);
    mem_w32(r + BUF_KEY_B, key_b);
    mem_zero(r, 80);
    mem_w8(r, 255);
    return r;
}

// N64 0x80008214: frees a pool buffer (text_release when the text's string lies in the pool): clears both keys and sets
// byte 0 to 0xFF.
void text_buf_free(u32 buf) {
    mem_w32(buf + BUF_KEY_A, 0);
    mem_w32(buf + BUF_KEY_B, 0);
    mem_w8(buf, 255);
}

// N64 0x80008228: the byte offset of the 2-byte char at s in the table 0x80067C60 (pairs, ended by a 0 first byte; the
// first entry is compared even if it is the end), or -1. (0x80008274 passes a1 = 0; this function never reads a1.)
s32 text_char_find(u32 s) {
    u32 t = A_CHAR2_TABLE;
    s32 off = 0;
    u8 second = mem_u8(s + 1);
    do {
        if (second == mem_u8(t + 1) && mem_u8(s) == mem_u8(t))
            return off;
        t += 2;
        off += 2;
    } while (mem_u8(t));
    return -1;
}

// N64 0x80008274: the table entry (0x80067C60 + offset) of the 2-byte char at s, 0 when absent.
u32 text_char_lookup(u32 s) {
    s32 off = text_char_find(s);
    if (off < 0)
        return 0;
    return (u32)off + A_CHAR2_TABLE;
}

// N64 0x800082A8: ORs the low n bits of value into buf at bit *pos (LSB first, little-endian bytes, up to 4 bytes
// touched; a byte is only rewritten when its part is nonzero), then advances *pos by n. Shifts use n & 31 as the
// MIPS sllv does. No callers found in the main segment or the overlay; *pos is taken as a host pointer.
void bits_write_lsb(u32 value, s32 n, u32 buf, s32 *pos) {
    s32 p = *pos;
    value &= (1u << (n & 31)) - 1;
    value <<= (p & 7);
    buf += (u32)(p / 8);
    if (value & 0xFF)
        mem_w8(buf, (u8)(mem_u8(buf) | value));
    if (value & 0xFF00)
        mem_w8(buf + 1, (u8)(mem_u8(buf + 1) | (value >> 8)));
    if (value & 0xFF0000)
        mem_w8(buf + 2, (u8)(mem_u8(buf + 2) | (value >> 16)));
    if (value & 0xFF000000)
        mem_w8(buf + 3, (u8)(mem_u8(buf + 3) | (value >> 24)));
    *pos += n;
}

// N64 0x80008350: reads n bits (LSB first) from buf at bit *pos (a little-endian word at byte *pos / 8), advancing
// *pos by n. No callers found; *pos is taken as a host pointer.
u32 bits_read_lsb(s32 n, u32 buf, s32 *pos) {
    s32 p = *pos;
    u32 a = buf + (u32)(p / 8);
    u32 w = (u32)mem_u8(a) | (u32)mem_u8(a + 1) << 8 | (u32)mem_u8(a + 2) << 16 | (u32)mem_u8(a + 3) << 24;
    *pos = p + n;
    return (w >> (p & 7)) & ((1u << (n & 31)) - 1);
}

// N64 0x800083BC: packs n chars as 7 bits each (bitstream, LSB first) into dst: (7n + 7) / 8 bytes, zeroed first. The
// bitstream's length is the byte count & 0xFF; mem_zero gets the full count.
void text_pack7(u32 dst, u32 src, s32 n) {
    s32 bytes = (7 * n + 7) / 8;
    BitStream bs;
    bitstream_init(&bs, dst, (u8)bytes);
    mem_zero(dst, (u32)bytes);
    for (s32 i = 0; i < n; i++)
        bitstream_write(&bs, mem_u8(src + (u32)i), 7);
}

// N64 0x80008468: unpacks n 7-bit chars from src (text_pack7's form) into dst, one byte each.
void text_unpack7(u32 dst, u32 src, s32 n) {
    s32 bytes = (7 * n + 7) / 8;
    BitStream bs;
    bitstream_init(&bs, src, (u8)bytes);
    for (s32 i = 0; i < n; i++)
        mem_w8(dst + (u32)i, (u8)bitstream_read(&bs, 7));
}

// N64 0x800084E0: the glyph of the char at str, by its index in the char table 0x800457C0 (charset_index; index 0 is
// ' ', also returned for chars not in the table): flag 0x8000 the big set (69 bytes each at 0x80065E60), else flag
// 0x2000 the second small set (30 bytes at 0x80065060), else the small set (30 bytes at 0x80064260). A negative index
// (which charset_index never returns) gives the fallback glyph 0x800458C0 (big) or 0x80045880 (small).
u32 glyph_get(u32 str, u32 flags) {
    s32 i = charset_index(mem_u8(str));
    if (flags & 0x8000)
        return i < 0 ? A_GLYPH_BIG_MISSING : 69u * (u32)i + A_GLYPHS_BIG;
    if (flags & 0x2000)
        return i < 0 ? A_GLYPH_SMALL_MISSING : 30u * (u32)i + A_GLYPHS_ALT;
    return i < 0 ? A_GLYPH_SMALL_MISSING : 30u * (u32)i + A_GLYPHS_SMALL;
}

// N64 0x80008594: the advance of the char at str in pixels. Big (0x8000): 24 when fixed-width (flag 4), else the
// glyph's right - left + 1 from header bytes 0 / 1 (6 when there is no glyph or right < left). Small: 8 with flag
// 0x4000, 14 when fixed-width (4), else from header byte 1's nibbles (left high, right low; 4 when none / right < left).
s32 glyph_width(u32 str, u32 flags) {
    if (flags & 0x8000) {
        if (flags & 4)
            return 24;
        u32 g = glyph_get(str, flags);
        if (!g)
            return 6;
        s32 left = mem_u8(g);
        s32 right = mem_u8(g + 1);
        if (right < left)
            return 6;
        return right - left + 1;
    }
    if (flags & 0x4000)
        return 8;
    if (flags & 4)
        return 14;
    u32 g = glyph_get(str, flags);
    if (!g)
        return 4;
    u8 b = mem_u8(g + 1);
    s32 left = b >> 4;
    s32 right = b & 0xF;
    if (right < left)
        return 4;
    return right - left + 1;
}

// N64 0x80008630: a base-36 digit's value: '0'-'9' 0-9, 'a'-'z' and 'A'-'Z' 10-35, anything else 0.
s32 base36_digit(u8 c) {
    if ((u8)(c - 48) < 10)
        return c - 48;
    if ((u8)(c - 97) < 26)
        return c - 87;
    if ((u8)(c - 65) < 26)
        return c - 55;
    return 0;
}

// N64 0x80008694: the lookup key of a text record (sub_80009E88 builds it on its stack): zeroes the hash (+24) and the
// length (+20), then, unless the string is packed in place (+0 & 0x40000000), sums each byte b shifted left by
// (b + its index) & 15 into the hash and counts the bytes; flag 1 (+18, single line) stops at the first '\n'.
void text_key_hash(u32 rec) {
    u32 s = mem_u32(rec + TXT_STR);
    mem_w32(rec + TXT_HASH, 0);
    mem_w16(rec + TXT_LEN, 0);
    if (s & 0x40000000)
        return;
    u8 c = mem_u8(s);
    if (!c)
        return;
    u32 single = mem_u16(rec + TXT_FLAGS) & 1;
    do {
        if (single && c == 10)
            return;
        u32 b = mem_u8(s);
        u16 len = mem_u16(rec + TXT_LEN);
        s++;
        mem_w32(rec + TXT_HASH, mem_u32(rec + TXT_HASH) + (b << ((b + len) & 0xF)));
        mem_w16(rec + TXT_LEN, (u16)(len + 1));
        c = mem_u8(s);
    } while (c);
}

// N64 0x80008720: the name id of a '%' token (the 3 chars after the '%'): "P<d>" / "p<d>" slot d's name (0x800A4038,
// d = '1'-'4', taken & 3; '0' the slot in 0x8004597C); "C<d>" / "c<d>" the low 12 bits of 0x800BD900[d - 1] (& 7; '0'
// entry 0); anything else three base-36 digits as hex-like nibbles (a << 8) + (b << 4) + c.
s32 text_token_name_id(u32 tok) {
    u8 c = mem_u8(tok);
    if (c == 'P' || c == 'p') {
        u8 d = mem_u8(tok + 2);
        u32 idx4 = d == '0' ? (u32)mem_s32(A_CUR_SLOT) << 2 : ((u32)(d - 49) & 3) << 2;
        return mem_s32(A_SLOT_NAME_ID + idx4);
    }
    if (c == 'C' || c == 'c') {
        u8 d = mem_u8(tok + 2);
        u32 idx = d == '0' ? 0 : ((u32)(d - 49) & 7);
        return mem_u16(A_C_TOKEN_NAMES + (idx << 1)) & 0xFFF;
    }
    s32 a = base36_digit(mem_u8(tok));
    s32 b = base36_digit(mem_u8(tok + 1));
    s32 d = base36_digit(mem_u8(tok + 2));
    return (a << 8) + (b << 4) + d;
}

// N64 0x80008824: the name bank of a '%' token: "P<d>" slot d's bank (0x800A8958, the same indexing as
// text_token_name_id); "C<d>" bits 12-13 of the 0x800BD900 word; anything else 0.
s32 text_token_name_bank(u32 tok) {
    u8 c = mem_u8(tok);
    if (c == 'P' || c == 'p') {
        u8 d = mem_u8(tok + 2);
        u32 idx4 = d == '0' ? (u32)mem_s32(A_CUR_SLOT) << 2 : ((u32)(d - 49) & 3) << 2;
        return mem_s32(A_SLOT_NAME_BANK + idx4);
    }
    if (c == 'C' || c == 'c') {
        u8 d = mem_u8(tok + 2);
        u32 idx = d == '0' ? 0 : ((u32)(d - 49) & 7);
        return (mem_u16(A_C_TOKEN_NAMES + (idx << 1)) >> 12) & 3;
    }
    return 0;
}

// N64 0x800088D4: the width in pixels of a '%' token's name (string_get of its id and bank): the sum of its chars'
// glyph_width.
s32 text_token_width(u32 tok, u32 flags) {
    s32 id = text_token_name_id(tok);
    s32 bank = text_token_name_bank(tok);
    u32 s = string_get(id, bank);
    s32 total = 0;
    while (mem_u8(s)) {
        s32 w = glyph_width(s, flags);
        s += (u32)sjis_char_len(s);
        total += w;
    }
    return total;
}

// N64 0x80008968: draws a '%' token's name at (x, y) with glyph_draw, moving x right by each advance (left with flag
// 2, the mirrored draw); returns the total advance.
s32 text_token_draw(u32 tok, u32 bitmap, s32 x, s32 y, s32 pitch, u32 flags) {
    s32 id = text_token_name_id(tok);
    s32 bank = text_token_name_bank(tok);
    u32 s = string_get(id, bank);
    s32 total = 0;
    if (mem_u8(s)) {
        u32 mirror = flags & 2;
        do {
            s32 w = glyph_draw(s, bitmap, x, y, pitch, flags);
            s += (u32)sjis_char_len(s);
            if (mirror)
                x -= w;
            else
                x += w;
            total += w;
        } while (mem_u8(s));
    }
    return total;
}

// N64 0x80008A58: the palette index an '@' colour letter selects (either case; jump table 0x80055A20 for 'B'-'y'):
// R 10, G 12, B 13, K 1, P 6, O 9, C 7, W 15, Y 11, H the default colour unless it is 15 (then 11). Anything else: the
// default colour 0x80069660.
s32 text_color_code(u32 c) {
    switch (c & 0xFF) {
    case 'R': case 'r': return 10;
    case 'G': case 'g': return 12;
    case 'B': case 'b': return 13;
    case 'K': case 'k': return 1;
    case 'P': case 'p': return 6;
    case 'O': case 'o': return 9;
    case 'C': case 'c': return 7;
    case 'W': case 'w': return 15;
    case 'H': case 'h': {
        u8 d = mem_u8(A_COLOR_DEFAULT);
        return d != 15 ? d : 11;
    }
    case 'Y': case 'y': return 11;
    default: return mem_u8(A_COLOR_DEFAULT);
    }
}

// N64 0x80008AEC: draws the glyph of the char at str into a 4-bit bitmap (pitch pixels a row) with its left edge at x
// and top at y, in colour 0x80069661; returns its advance (as glyph_width; 4 when there is no glyph). Pixels are
// plotted where the glyph's bit is CLEAR, ORed into the nibble (high nibble for even x). Flag 2 steps x leftwards
// (mirrored). Big (0x8000): columns left..right-1 of rows 1-22 (header bytes 0 / 1; 0..22 when fixed-width, flag 4),
// 24-bit rows. Small: columns from header byte 1's nibbles (1..13 fixed-width) of rows 0-13, 16-bit rows; flag 0x4000
// then reports 8.
s32 glyph_draw(u32 str, u32 bitmap, s32 x, s32 y, s32 pitch, u32 flags) {
    u32 g = glyph_get(str, flags);
    if (!g)
        return 4;
    u8 nib[2];
    u8 col = mem_u8(A_COLOR_DRAW);
    nib[1] = col;              // odd x: low nibble
    nib[0] = (u8)(col << 4);   // even x: high nibble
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
        for (s32 row = 1; row < 23; row++, rowp += 3) {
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
    for (s32 row = 0; row < 14; row++, rowp += 2) {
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
    if (flags & 0x4000) {
        left = 1;
        right = 8;
    }
    return right - left + 1;
}

// N64 0x80008D50: big digit glyph i (192 bytes each from 0x80063560).
u32 big_digit_glyph(s32 i) { return 192u * (u32)i + A_BIG_DIGITS; }

// N64 0x80008D6C: draws the '$' big digit for char c (base-36 value) into a 4-bit bitmap at (x, y): 14 rows of 20
// pixels copied (ORed) from the glyph's 4-bit rows (12 bytes a row), realigning nibbles when x is odd; returns 20.
// With flag 2 (mirrored) the original walks both the source and destination columns downwards from 0 and only stops
// when the source column wraps past 2^31: it reads and writes far outside the glyph and bitmap (an address error on the
// console), so that path is not translated.
s32 big_digit_draw(u8 c, u32 bitmap, s32 x, s32 y, s32 pitch, u32 flags) {
    u32 g = big_digit_glyph(base36_digit(c));
    if (flags & 2) {
        // 0x80008E48: sx-- / dx-- per pixel while sx < 20 (slti): never ends before sx wraps. Return rather than
        // draw a normal digit the original never could.
        NM_UNPORTED("big_digit_draw mirrored (flag 2): source column counts down without bound");
        return 20;
    }
    for (s32 row = 0; row < 14; row++, g += 12) {
        s32 off = pitch * (y + row);
        u32 line = bitmap + (u32)(off / 2);
        s32 sx = 0;
        s32 dx = x;
        do {
            u8 src = mem_u8(g + (u32)(sx / 2));
            u8 v;
            if (sx & 1) {
                v = src & 0xF;          // odd source column: low nibble
                if (!(dx & 1))
                    v = (u8)(v << 4);
            } else {
                v = src & 0xF0;         // even source column: high nibble
                if (dx & 1)
                    v = (u8)(v >> 4);
            }
            u32 a = line + (u32)(dx >> 1);
            mem_w8(a, (u8)(mem_u8(a) | v));
            dx++;
            sx++;
        } while (sx < 20);
    }
    return 20;
}

// N64 0x80008E9C: measures a text record's string (text_create): line height 24 (flag 0x8000, big) or 14; walks the
// chars: '\n' a new line (flag 1: stop instead); "##" / "$$" / "%%" / "@@" a literal char; "#d" a gap of base-36 d
// pixels; "$d" a big digit, 20; "%Xd" a name token (text_token_width); "@X" a colour code, no width; others
// glyph_width. Then height +14 = line height (24 / 14) * lines + 1 and width +16 = widest line + 1, each plus twice 0x80069664; flag 8 (outline)
// widens by 16 (big) / 8; pitch +12 = (width + 17) & ~15 and the bitmap bytes +8 = pitch * height / 2.
void text_measure(u32 rec, u32 flags) {
    u32 s = mem_u32(rec + TXT_STR);
    s32 stop = 0;
    s32 line_w = 0;
    s32 max_w = 0;
    s32 line_h, h;
    if (flags & 0x8000)
        line_h = h = 24;
    else
        line_h = h = 14;
    for (;;) {
        u8 c = mem_u8(s);
        if (!(c != 0 && stop == 0))
            break;
        switch (c) {
        case 10:  // '\n'
            if (flags & 1) {
                stop = 1;
            } else {
                line_w = 0;
                h += line_h;
                s++;
            }
            break;
        case 35:  // '#': "##" literal, else a gap of base-36 pixels
            if (mem_u8(s + 1) == 35) {
                line_w += glyph_width(s, flags);
            } else {
                line_w += base36_digit(mem_u8(s + 1));
            }
            s += 2;
            break;
        case 36:  // '$': "$$" literal, else a big digit (20 wide)
            if (mem_u8(s + 1) == 36)
                line_w += glyph_width(s, flags);
            else
                line_w += 20;
            s += 2;
            break;
        case 37:  // '%': "%%" literal, else a 3-char name token
            if (mem_u8(s + 1) == 37) {
                line_w += glyph_width(s, flags);
                s += 2;
            } else {
                line_w += text_token_width(s + 1, flags);
                s += 4;
            }
            break;
        case 64:  // '@': "@@" literal, else a colour code (no width)
            if (mem_u8(s + 1) != 64) {
                s += 2;
            } else {
                line_w += glyph_width(s, flags);
                s += 2;
            }
            break;
        default:
            line_w += glyph_width(s, flags);
            s += (u32)sjis_char_len(s);
            break;
        }
        if (max_w < line_w)
            max_w = line_w;
    }
    s32 extra = mem_s32(A_TEXT_EXTRA) << 1;
    mem_w16(rec + TXT_H, (u16)(h + 1));
    u32 hh = mem_u16(rec + TXT_H);
    s32 w = max_w + 1;
    mem_w16(rec + TXT_W, (u16)w);
    w += extra;
    hh += (u32)extra;
    mem_w16(rec + TXT_W, (u16)w);
    mem_w16(rec + TXT_H, (u16)hh);
    if (flags & 8) {
        if (flags & 0x8000)
            mem_w16(rec + TXT_W, (u16)(mem_u16(rec + TXT_W) + 16));
        else
            mem_w16(rec + TXT_W, (u16)(mem_u16(rec + TXT_W) + 8));
    }
    u32 pitch = ((u32)mem_u16(rec + TXT_W) + 17) & 0xFFFFFFF0u;
    s32 bytes = (s32)(s16)pitch * (s32)mem_s16(rec + TXT_H);
    mem_w16(rec + TXT_PITCH, (u16)pitch);
    mem_w32(rec + TXT_SIZE, (u32)(bytes >> 1));
}

}  // namespace nm
