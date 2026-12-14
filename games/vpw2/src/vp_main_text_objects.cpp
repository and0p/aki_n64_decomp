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

}  // namespace vpw2
