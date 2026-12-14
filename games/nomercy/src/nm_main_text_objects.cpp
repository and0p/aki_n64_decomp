// Main-segment text objects (0x800090CC-0x8000A4DC): a text is a 28-byte slot of the table at *0x80091C84 (128
// slots) holding a string and its 4-bit-per-pixel bitmap; text_create renders it once and later calls with the same
// string and flags get the same slot. Also number formatting, the text TLUT display list and the font loader.
// Static decomp, not yet run against a recording.
#include "nm_main_text_objects.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_text.h"
#include "nm_main_wrestler_data.h"

namespace nm {

namespace {

enum : u32 {
    A_COLOUR_HOME = 0x80069660,   // u8: the colour a text starts in (@H and unknown @ codes return to it; @H gives 11
                                  // when it is 15)
    A_COLOUR = 0x80069661,        // u8: current glyph colour (4-bit palette index)
    A_OUTLINE_COLOUR = 0x80069662,  // u8: outline colour of text_shade's passes; set to 1 by text_render
    A_MARGIN = 0x80069664,        // s32: border in pixels around the ink (flags 0x30: 0x10 8, 0x20 2, 0x30 1, else 0)
    A_DIGITS = 0x80045964,        // "0123456789ABCDEF"
    A_DECIMAL_POINT = 0x80045974, // '.'
    A_TEXT_BYTES = 0x80045978,    // u32: bitmap bytes made by text_create (32767 cap)
    A_FONT_FILES = 0x80045980,    // u16[10]: font file ids 0x447A-0x4482, 0x447E
    A_FONT = 0x80065E60,          // the font buffer (file_read destination; the glyph lookup reads it)
    A_TEXTS = 0x80091C84,         // u32: the text table, 128 slots of 28 bytes
    A_STR_POOL = 0x8009EDD8,      // u32: the string buffer pool, 3520 bytes (40 x 88)

    // The unit suffixes of number_format.
    A_SFX_LBS = 0x80055B00,       // "lbs."
    A_SFX_PERCENT = 0x80055B08,   // "%%" (an escaped %)
    A_SFX_PTS = 0x80055B0C,       // "pts."
    A_SFX_RANK = 0x80055B14,      // Shift-JIS 0x88CA (a rank / place kanji)
    A_SFX_INCH = 0x80055B18,      // "\""
    A_SFX_KG = 0x80055B1C,        // Shift-JIS fullwidth "kg"
    A_SFX_NONE = 0x80055B24,      // ""

    // Stand-ins for the original's stack: these buffers live on the N64 stack, which has no address here, and the
    // callees read them from RAM.
    A_STK_LAYOUT = 0x807FE000,    // text_extent's 1024-byte layout buffer (sp+16)
    A_STK_NUMBUF = 0x807FE500,    // text_create's 32-byte number string (sp+16)
    A_STK_KEY = 0x807FE540,       // text_slot_find's 28-byte key record (sp+16)
};

// The 28-byte text slot.
enum : u32 {
    T_STR = 0,        // u32: string address (0 free, 0xFFFFFFFF discarded; 0x40000000 | n for a number)
    T_BITMAP = 4,     // u32: the 4-bit bitmap (heap)
    T_SIZE = 8,       // u32: bitmap bytes (pitch * rows / 2)
    T_PITCH = 12,     // s16: bitmap width in pixels (a multiple of 16)
    T_ROWS = 14,      // s16: bitmap height in rows
    T_INK = 16,       // s16: drawn width (where right-to-left drawing starts)
    T_FLAGS = 18,     // u16: the flags it was made with
    T_KEY_LEN = 20,   // u16: string length (text_key_hash)
    T_KEY_HASH = 24,  // u32: string hash (text_key_hash)
    T_RECORD = 28,
    TEXT_SLOTS = 128,
};

}  // namespace

// N64 0x800090CC: draws a text's string into its (zeroed) bitmap. Flags: 0x700 the start colour (0 white 15, 0x100
// 10, 0x200 12, 0x300 13, 0x400 11, 0x500 1, 0x600 6, 0x700 7; the @-code letters give the same indices: W 15, R 10,
// G 12, B 13, Y 11, K 1, P 6, C 7, O 9, either case (text_color_code, table 0x80055A20); H the start colour (11 if
// that is white 15); any other byte the start colour), 2 right to left from the ink width, 1 stop at the first newline, 0x8000 tall
// lines (24 rows, else 14). Pen starts at the margin 0x80069664. Codes: '\n' new line; "#c" moves the pen by
// base-36 digit c; "%abc" draws a name token; "$c" a big digit; "@c" sets the colour; a doubled code draws the
// character itself. Outline colour 0x80069662 is reset to 1.
void text_render(u32 text, u32 flags) {
    mem_w8(A_OUTLINE_COLOUR, 1);
    u8 colour;
    switch (flags & 0x700) {
    case 0x000: colour = 15; break;
    case 0x100: colour = 10; break;
    case 0x200: colour = 12; break;
    case 0x300: colour = 13; break;
    case 0x400: colour = 11; break;
    case 0x600: colour = 6; break;
    case 0x700: colour = 7; break;
    default: colour = 1; break;   // 0x500
    }
    mem_w8(A_COLOUR, colour);
    mem_w8(A_COLOUR_HOME, mem_u8(A_COLOUR));
    u32 p = mem_u32(text + T_STR);
    s32 x;
    if (flags & 2)
        x = mem_s16(text + T_INK) - mem_s32(A_MARGIN);
    else
        x = mem_s32(A_MARGIN);
    s32 y = mem_s32(A_MARGIN);
    s32 line_h = (flags & 0x8000) ? 24 : 14;
    u8 c = mem_u8(p);
    if (c == 0)
        return;
    s32 done = 0;
    u32 rtl = flags & 2;
    do {
        s32 adv = 0;
        switch (c) {
        case '\n':
            if (flags & 1) {
                done = 1;
                break;
            }
            x = rtl ? mem_s16(text + T_INK) : 0;
            y += line_h;
            p += 1;
            break;
        case '#':
            if (mem_u8(p + 1) == '#')
                adv = glyph_draw(p, mem_u32(text + T_BITMAP), x, y, mem_s16(text + T_PITCH), flags);
            else
                adv = base36_digit(mem_u8(p + 1));
            p += 2;
            break;
        case '%':
            if (mem_u8(p + 1) == '%') {
                u32 at = p;
                p += 2;
                adv = glyph_draw(at, mem_u32(text + T_BITMAP), x, y, mem_s16(text + T_PITCH), flags);
            } else {
                u32 at = p + 1;
                p += 4;
                adv = text_token_draw(at, mem_u32(text + T_BITMAP), x, y, mem_s16(text + T_PITCH), flags);
            }
            break;
        case '$':
            if (mem_u8(p + 1) == '$')
                adv = glyph_draw(p, mem_u32(text + T_BITMAP), x, y, mem_s16(text + T_PITCH), flags);
            else
                adv = big_digit_draw(mem_u8(p + 1), mem_u32(text + T_BITMAP), x, y, mem_s16(text + T_PITCH), flags);
            p += 2;
            break;
        case '@':
            if (mem_u8(p + 1) == '@') {
                adv = glyph_draw(p, mem_u32(text + T_BITMAP), x, y, mem_s16(text + T_PITCH), flags);
                p += 2;
            } else {
                u8 code = mem_u8(p + 1);
                p += 2;
                mem_w8(A_COLOUR, (u8)text_color_code(code));
            }
            break;
        default:
            adv = glyph_draw(p, mem_u32(text + T_BITMAP), x, y, mem_s16(text + T_PITCH), flags);
            p += sjis_char_len(p);
            break;
        }
        if (rtl == 0)
            x += adv;
        else
            x -= adv;
        c = mem_u8(p);
    } while (c != 0 && !done);
}

// N64 0x80009444: whether the two pixels of bitmap byte (x, y) (`cur`; high nibble the left pixel) are empty and
// touch ink, for the outline pass. 16: the left pixel is empty and the pixel above, below, left (previous byte's low
// nibble) or right (own low nibble) is set; 1: the same for the right pixel (above, below, own high nibble, next
// byte's high nibble). Neighbours off the bitmap read as 0. `pitch` is bytes per row.
u32 text_outline_edge(u32 text, s32 x, s32 y, u8 cur, s32 pitch) {
    u32 up = 0, down = 0, left = 0, right = 0;
    if (y != 0)
        up = mem_u8(mem_u32(text + T_BITMAP) + (u32)(x + (y - 1) * pitch));
    if (y < mem_s16(text + T_ROWS) - 1)
        down = mem_u8(mem_u32(text + T_BITMAP) + (u32)(x + (y + 1) * pitch));
    if (x != 0)
        left = mem_u8((u32)(y * pitch + x) + mem_u32(text + T_BITMAP) - 1);
    if (x < pitch - 1)
        right = mem_u8((u32)(y * pitch + x) + mem_u32(text + T_BITMAP) + 1);
    u32 hi = 0, lo = 0;
    if (!(cur & 0xF0) && ((up & 0xF0) || (down & 0xF0) || (left & 0xF) || (cur & 0xF)))
        hi = 16;
    if (!(cur & 0xF) && ((up & 0xF) || (down & 0xF) || (cur & 0xF0) || (right & 0xF0)))
        lo = 1;
    return lo | hi;
}

// N64 0x80009594: the unit suffix string for number flags & 0x8C0: 0x40 "lbs.", 0x80 "%%", 0xC0 "pts.", 0x800 '"'
// (inches), 0x840 "kg" (Shift-JIS), 0x8C0 a rank kanji, else "".
u32 number_suffix(u32 flags) {
    switch (flags & 0x8C0) {
    case 0x40: return A_SFX_LBS;
    case 0x80: return A_SFX_PERCENT;
    case 0xC0: return A_SFX_PTS;
    case 0x8C0: return A_SFX_RANK;
    case 0x800: return A_SFX_INCH;
    case 0x840: return A_SFX_KG;
    default: return A_SFX_NONE;
    }
}

// N64 0x80009654: the largest power of ten not above `value` (1 for value < 10); 10 at least in percent mode (flags
// & 0x8C0 == 0x80, value in tenths: at least "0.x").
s32 number_pow10(s32 value, u32 flags) {
    s32 n = value / 10;
    s32 p = 1;
    while (n > 0) {
        p *= 10;
        n /= 10;
    }
    if ((flags & 0x8C0) == 0x80 && p == 1)
        p = 10;
    return p;
}

// N64 0x800096D0: writes a number as text at `out`; returns the address of the terminator. `value` is 22 bits, bit
// 0x200000 its sign ('-' then the magnitude). Flags & 0x8C0: 0x880 a 'v' prefix; 0x800 inches as feet'inches"
// (only the units digit of the feet); 0x80 tenths with a decimal point before the last digit; the others a unit
// suffix (number_suffix). A '0' is put at the start and overwritten by the first digit.
u32 number_format(u32 out, s32 value, u32 flags) {
    if (value & 0x200000) {
        value = -value & 0x3FFFFF;
        mem_w8(out, '-');
        out++;
    }
    u32 mode = flags & 0x8C0;
    if (mode == 0x880) {
        mem_w8(out, 'v');
        out++;
    }
    mem_w8(out, '0');
    s32 div = number_pow10(value, flags & 0xFFFF);
    if (mode == 0x800) {
        s32 feet = value / 12;
        s32 inches = value - feet * 12;
        mem_w8(out, mem_u8(A_DIGITS + (u32)(feet - feet / 10 * 10)));
        out++;
        mem_w8(out, '\'');
        out++;
        s32 tens = inches / 10;
        if (tens != 0) {
            mem_w8(out, mem_u8(A_DIGITS + (u32)tens));
            out++;
        }
        mem_w8(out, mem_u8(A_DIGITS + (u32)(inches - tens * 10)));
        out++;
        mem_w8(out, 0);
    } else if (div != 0) {
        do {
            s32 q = value / div;
            s32 d = q - q / 10 * 10;
            if (div < 10 && mode == 0x80) {
                mem_w8(out, mem_u8(A_DECIMAL_POINT));
                out++;
            }
            mem_w8(out, mem_u8(A_DIGITS + (u32)d));
            out++;
            div = div / 10;
            mem_w8(out, 0);
        } while (div != 0);
    }
    if ((flags & 0x8C0) == 0) {
        mem_w8(out, 0);
        return out;
    }
    out = str_copy(out, number_suffix(flags & 0xFFFF));
    mem_w8(out, 0);
    return out;
}

// N64 0x80009934: text_layout into a 1024-byte stack buffer that is then dropped; returns its result (the pen x
// after the last character | that character's width << 16). The buffer is sp+16 with the saved ra at sp+1040 (word
// 256): count >= 253 can overwrite the original's ra (layout may write up to word count+3); the stand-in does not.
u32 text_extent(u32 str, u32 flags, s32 count) {
    return text_layout(str, flags & 0xFFFF, A_STK_LAYOUT, count);
}

// N64 0x80009958: lays a string out into `buf`, one word per string byte (count words zeroed first): pen x (low 16
// bits), the glyph width (bits 16-23) and the line (bits 24-31). Widths: '#c' base-36 c (2 bytes), '%%' and other
// glyphs glyph_width, '%' token 4 (4 bytes, reserved width), '$' big digit 20, '@' code 0, '\n' 0 (x back to 0,
// next line; with flags & 1 it stops instead). A newline also writes its next word without the width. Stops at
// the terminator (its word written) or index >= `count`; idx steps by n (1..4) and each word is stored before the
// test, so a word in [count, count+3] may be written past the zeroed area.
// Returns the final pen x | the last width << 16.
u32 text_layout(u32 str, u32 flags, u32 buf, s32 count) {
    mem_zero(buf, (u32)count << 2);
    s32 stop = 0, line = 0, idx = 0, x = 0;
    u32 one_line = flags & 1;   // sp+28
    s32 w, n = 0;  // n: on the flags & 1 newline path it keeps the last value but is not read (the loop stops)
    for (;;) {
        u8 c = mem_u8(str);
        w = 4;
        switch (c) {
        case '\n':
            if (one_line) {
                stop = 1;
                break;
            }
            w = 0;
            x = 0;
            line++;
            n = 1;
            break;
        case '#':
            n = 2;
            w = base36_digit(mem_u8(str + 1));
            break;
        case '%':
            n = 4;
            if (mem_u8(str + 1) == '%') {
                w = glyph_width(str, flags & 0xFFFF);
                n = 2;
            }
            break;
        case '$':
            w = 20;
            n = 2;
            break;
        case '@':
            w = 0;
            n = 2;
            break;
        default:
            w = glyph_width(str, flags & 0xFFFF);
            n = sjis_char_len(str);
            break;
        }
        u32 at = buf + ((u32)idx << 2);
        u32 rec = ((u32)x & 0xFFFF) | ((u32)line << 24);
        mem_w32(at, rec | (((u32)w & 0xFF) << 16));
        if (!(idx < count))
            break;
        if (mem_u8(str) == 0 || stop)
            break;
        if (n == 1)
            mem_w32(at + 4, rec);
        str += n;
        idx += n;
        x += w;
    }
    return ((u32)x & 0xFFFF) | ((u32)w << 16);
}

// N64 0x80009B30: italics (text flags & 8): shifts each bitmap row right, in place, by (line height - row in line -
// 1) / 4 pixels, so the top of each line leans right; the bytes uncovered on the left are cleared. Rows from the
// margin 0x80069664 to rows - margin (inclusive); line height 24 with flags & 0x8000, else 14.
void text_italic(u32 text, u32 flags) {
    s32 line_h = (flags & 0x8000) ? 24 : 14;
    s32 row = mem_s32(A_MARGIN);
    s32 n = 0;   // rows done, for the row within the line
    s32 pitch = (s16)mem_u16(text + T_PITCH) / 2;
    s32 off = row * pitch;
    while (row < mem_s16(text + T_ROWS) - mem_s32(A_MARGIN) + 1) {
        s32 shift = (line_h - n % line_h - 1) / 4;   // pixels
        s32 bytes = shift / 2;
        s32 d = pitch - 1;
        u32 src = mem_u32(text + T_BITMAP) + (u32)(pitch - (bytes + 1) + off);
        if (bytes < d) {
            u32 odd = (u32)shift & 1;
            do {
                u32 b;
                if (src == 0)   // the original tests the address against 0 (never true in practice)
                    b = mem_u8(src);
                else
                    b = mem_u8(src) | (u32)mem_u8(src - 1) << 8;
                if (odd)
                    b >>= 4;
                mem_w8(mem_u32(text + T_BITMAP) + (u32)(d + off), (u8)b);
                d--;
                src--;
            } while (bytes < d);
        }
        while (d >= 0) {
            mem_w8(mem_u32(text + T_BITMAP) + (u32)(d + off), 0);
            d--;
        }
        row++;
        n++;
        off += pitch;
    }
}

// N64 0x80009C94: one outline pass: every empty pixel next to ink (text_outline_edge) gets `colour`; the result is
// built in `scratch` and copied over the bitmap (mem_copy, the text's size).
void text_outline_pass(u32 text, u32 scratch, u8 colour) {
    u8 lo = colour;              // sp+25
    u8 hi = (u8)(colour << 4);   // sp+24
    s32 i = 0;
    s32 pitch = (s16)mem_u16(text + T_PITCH) / 2;
    for (s32 row = 0; row < mem_s16(text + T_ROWS); row++) {
        u32 dst = (u32)i + scratch;
        for (s32 col = 0; col < pitch; col++, dst++, i++) {
            u8 b = mem_u8(mem_u32(text + T_BITMAP) + (u32)i);
            if ((b & 0xF0) && (b & 0xF)) {
                mem_w8(dst, b);
                continue;
            }
            u32 e = text_outline_edge(text, col, row, b, pitch);
            if (e & 0xF0)
                b |= hi;
            if (e & 0xF)
                b |= lo;
            mem_w8(dst, b);
        }
    }
    mem_copy(scratch, mem_u32(text + T_BITMAP), mem_u32(text + T_SIZE));
}

// N64 0x80009DD0: the shading of text flags & 0x30: 0x20 two outline passes and 0x30 one, in colour 0x80069662;
// 0x10 a six-pass glow, colours 6 down to 1.
void text_shade(u32 text, u32 scratch, s32 mode) {
    switch (mode) {
    case 32:
        text_outline_pass(text, scratch, mem_u8(A_OUTLINE_COLOUR));
        // fall through
    case 48:
        text_outline_pass(text, scratch, mem_u8(A_OUTLINE_COLOUR));
        break;
    case 16: {
        s32 n = 6;
        do {
            text_outline_pass(text, scratch, (u8)n);
            n--;
        } while (n > 0);
        break;
    }
    default:
        break;
    }
}

// N64 0x80009E88: the text slot for (str, flags): builds a key record on the stack (+0 str, +18 flags) and hashes
// it (text_key_hash: +20 length, +24 hash); returns the slot of *0x80091C84 whose str, flags, hash and length all
// match, else the first free slot (str 0) with the key's length and hash stored, else 0.
u32 text_slot_find(u32 str, u32 flags) {
    mem_w32(A_STK_KEY + T_STR, str);
    mem_w16(A_STK_KEY + T_FLAGS, (u16)flags);
    text_key_hash(A_STK_KEY);
    u32 hash = mem_u32(A_STK_KEY + T_KEY_HASH);
    u16 len = mem_u16(A_STK_KEY + T_KEY_LEN);
    u32 t = mem_u32(A_TEXTS);
    for (s32 i = 0; i < (s32)TEXT_SLOTS; i++, t += T_RECORD) {
        if (mem_u32(t + T_STR) == str && mem_u16(t + T_FLAGS) == flags &&   // u16 vs the full a1 (80009ED8)
            mem_u32(t + T_KEY_HASH) == hash && mem_u16(t + T_KEY_LEN) == len)
            return t;
    }
    t = mem_u32(A_TEXTS);
    for (s32 i = 0; i < (s32)TEXT_SLOTS; i++, t += T_RECORD) {
        if (mem_u32(t + T_STR) == 0) {
            mem_w16(t + T_KEY_LEN, mem_u16(A_STK_KEY + T_KEY_LEN));
            mem_w32(t + T_KEY_HASH, mem_u32(A_STK_KEY + T_KEY_HASH));
            return t;
        }
    }
    return 0;
}

// N64 0x80009F6C: makes (or finds) the text for a string and flags; returns its slot (0: no slot, over the 32767-byte
// budget 0x80045978, or no memory). str & 0x40000000: a number (low 22 bits, number_format into a stack buffer
// while rendering). Flags & 0x30 pick the margin 0x80069664 and the shading (text_shade, into a scratch copy that
// is freed); & 8 italics. The budget counts size + size * margin / 4 for shaded texts. Routed to the host as
// host_text_create until the main segment runs.
u32 text_create(u32 str, s32 flags_in) {
    u32 flags = (u32)flags_in & 0xFFFF;
    u32 t = text_slot_find(str, flags);
    if (t == 0)
        return 0;
    if (mem_u32(t + T_STR) != 0)
        return t;   // already made
    if (str & 0x40000000) {
        mem_w32(t + T_STR, A_STK_NUMBUF);
        number_format(A_STK_NUMBUF, (s32)(str & 0x3FFFFF), flags);
    } else {
        mem_w32(t + T_STR, str);
    }
    switch (flags & 0x30) {
    case 0x10: mem_w32(A_MARGIN, 8); break;
    case 0x20: mem_w32(A_MARGIN, 2); break;
    case 0x30: mem_w32(A_MARGIN, 1); break;
    default: mem_w32(A_MARGIN, 0); break;
    }
    mem_w16(t + T_FLAGS, (u16)flags);
    text_measure(t, flags);
    s32 bytes = mem_s32(t + T_SIZE);
    if (flags & 0x30)
        bytes += bytes * mem_s32(A_MARGIN) / 4;
    u32 total = mem_u32(A_TEXT_BYTES);
    if (total != 0 && 32767u < total + (u32)bytes) {
        mem_w32(t + T_STR, 0);
        return 0;
    }
    if (mem_u32(t + T_BITMAP) != 0) {
        mem_w32(t + T_STR, 0);
        return 0;
    }
    u32 bmp = heap_alloc(mem_u32(t + T_SIZE));
    mem_w32(t + T_BITMAP, bmp);
    if (bmp == 0) {
        mem_w32(t + T_STR, 0);
        return 0;
    }
    u32 mode = flags & 0x30;
    u32 scratch = 0;
    if (mode)
        scratch = heap_alloc(mem_u32(t + T_SIZE));
    mem_zero(mem_u32(t + T_BITMAP), mem_u32(t + T_SIZE));
    text_render(t, flags);
    if (str & 0x40000000)
        mem_w32(t + T_STR, str);   // the number word again, not the dead stack buffer
    if (flags & 8)
        text_italic(t, flags);
    if (scratch) {
        if (mode)
            text_shade(t, scratch, (s32)mode);
        heap_free(scratch);
    }
    mem_w32(A_TEXT_BYTES, mem_u32(A_TEXT_BYTES) + (u32)bytes);
    return t;
}

// N64 0x8000A1BC: frees a text: when its string is a buffer of the pool *0x8009EDD8 (3520 bytes) that buffer too
// (text_buf_free); then the bitmap; the slot is cleared. Nothing for a free slot. Routed to the host as
// host_text_release until the main segment runs.
void text_release(u32 text) {
    u32 s = mem_u32(text + T_STR);
    if (s == 0)
        return;
    u32 pool = mem_u32(A_STR_POOL);
    if (!(s < pool) && s < pool + 3520)
        text_buf_free(s);
    heap_free(mem_u32(text + T_BITMAP));
    mem_w32(text + T_BITMAP, 0);
    mem_w32(text + T_STR, 0);
}

// N64 0x8000A220: discards a text without freeing its bitmap: frees a pool string buffer as text_release does and
// sets the string to -1, for texts_free_stale.
void text_discard(u32 text) {
    u32 s = mem_u32(text + T_STR);
    if (s == 0)
        return;
    u32 pool = mem_u32(A_STR_POOL);
    if (!(s < pool) && s < pool + 3520)
        text_buf_free(s);
    mem_w32(text + T_STR, 0xFFFFFFFF);
}

// N64 0x8000A280: frees the bitmaps of the discarded texts (string -1) and clears those slots.
void texts_free_stale() {
    u32 t = mem_u32(A_TEXTS);
    for (s32 i = 0; i < (s32)TEXT_SLOTS; i++, t += T_RECORD) {
        if (mem_u32(t + T_STR) == 0xFFFFFFFF) {
            heap_free(mem_u32(t + T_BITMAP));
            mem_w32(t + T_BITMAP, 0);
            mem_w32(t + T_STR, 0);
        }
    }
}

// N64 0x8000A2F8: frees every slot's bitmap (heap_free even of 0) and clears every slot's string and bitmap.
void texts_free_all() {
    u32 t = mem_u32(A_TEXTS);
    for (s32 i = 0; i < (s32)TEXT_SLOTS; i++, t += T_RECORD) {
        heap_free(mem_u32(t + T_BITMAP));
        mem_w32(t + T_STR, 0);
        mem_w32(t + T_BITMAP, 0);
    }
}

// N64 0x8000A358: text_release of the text for (str, flags); -1, or 0 when text_slot_find gives no slot. When there
// is no such text it gets a free slot (and writes the key there), so this releases nothing and still returns -1.
s32 text_release_key(u32 str, u32 flags) {
    u32 t = text_slot_find(str, flags & 0xFFFF);
    if (t == 0)
        return 0;
    text_release(t);
    return -1;
}

// N64 0x8000A388: text_discard of the text for (str, flags); returns as text_release_key.
s32 text_discard_key(u32 str, u32 flags) {
    u32 t = text_slot_find(str, flags & 0xFFFF);
    if (t == 0)
        return 0;
    text_discard(t);
    return -1;
}

// N64 0x8000A3B8: appends the text drawing setup to the display list at *dl (seven commands, 56 bytes): the text
// render-mode list 0x80045830 and a 16-colour RGBA16 TLUT load from 0x80045860.
void text_dl_tlut(u32 *dl) {
    u32 p = *dl;
    mem_w32(p + 0, 0xDE000000);    // G_DL
    mem_w32(p + 4, 0x00045830);    //   the setup list at 0x80045830 (physical)
    mem_w32(p + 8, 0xFD100000);    // G_SETTIMG RGBA 16-bit
    mem_w32(p + 12, 0x00045860);   //   the palette at 0x80045860 (physical)
    mem_w32(p + 16, 0xE8000000);   // G_RDPTILESYNC
    mem_w32(p + 20, 0);
    mem_w32(p + 28, 0x07000000);   // G_SETTILE tile 7, TMEM 0x100
    mem_w32(p + 24, 0xF5000100);
    mem_w32(p + 32, 0xE6000000);   // G_RDPLOADSYNC
    mem_w32(p + 36, 0);
    mem_w32(p + 40, 0xF0000000);   // G_LOADTLUT tile 7, 16 colours
    mem_w32(p + 44, 0x0703C000);
    mem_w32(p + 48, 0xE7000000);   // G_RDPPIPESYNC
    mem_w32(p + 52, 0);
    *dl = p + 56;
}

// N64 0x8000A470: loads font n (negative as 0, modulo 10) from the file ids at 0x80045980 into the font buffer
// 0x80065E60. The original returns file_read's result (its own stack record), which callers cannot use.
void font_load(s32 n) {
    if (n < 0)
        n = 0;
    u32 info[4];   // the original's 16-byte record at sp+16
    file_read(info, mem_u16(A_FONT_FILES + ((u32)(n % 10) << 1)), A_FONT);
}

}  // namespace nm
