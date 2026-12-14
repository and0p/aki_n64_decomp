// rv_main_text_objects.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_text_objects.cpp; checked against the
// machine code only.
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

}  // namespace revenge
