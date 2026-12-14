// ovl_a 0x800F0748-0x800F1B8F (shared menu / mode code, first overlay slot): the keyframed image layouts drawn behind
// some menu screens, the large font (file 474: 24 x 24 4-bit glyphs) rendered into main-segment text slots, the
// "Chapter N" string, texts squeezed to a width, a 4-pixel-wide line drawn as a quad (and a link line between two
// rows of 32-pixel cells), an integer to decimal string, and a value plate (texture 473 plus numbers).
// Static decomp from the asm (ovl_c IDA build), not yet run against a recording; nothing calls these yet.
//
// The display-list pointer *dl is an N64 address; commands are written with mem_w32. Text slots are the main
// segment's 28-byte records (nm_main_text_objects.cpp): +0 str, +4 bitmap, +8 bitmap bytes, +12 s16 pitch, +14 s16
// rows, +16 s16 ink width, +18 u16 flags.
#include "nm_ovla_21.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"
#include "nm_main_text.h"
#include "nm_main_text_objects.h"
#include "nm_math.h"
#include "nm_strings.h"

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_PLATE_VALUE = 0x80097ED8,   // s32: the number on the value plate (meaning not known; a guess: points / money)
    A_PLATE_B = 0x80097EDC,       // s32: second number (-1 = hidden), drawn with a "+" before it (a guess: a gain)
    A_PLATE_A = 0x80097EE0,       // s32: third number, drawn above it when A_PLATE_B != -1

    // ovl_a data / bss
    A_STR_EMPTY = 0x80102B40,     // "" (chapter_str_get's fallback)
    A_LAYOUTS = 0x80103148,       // u32[7]: per layout, its entry list (0x80102F44 ... 0x80103128)
    A_CHARS = 0x80103164,         // the large font's characters, in glyph order, 0-terminated:
                                  // " ?$%&0123456789A-Za-z,.\xA5:'\"/!" (index 0 = space, also used for unknowns)
    A_BIGFONT_TLUT = 0x001031B4,  // 0x801031B4 (physical): the large font's 16-colour RGBA16 palette
    A_STR_CHAPTER = 0x80103804,   // "Chapter "
    A_DEG_TO_RAD_3810 = 0x80103810,    // f64 0.01745327777777778 (pi / 180, slightly low)
    A_STR_PLUS = 0x80103818,      // "+"
    A_LAYOUT_LAST = 0x80104C30,   // s16: the layout the tracks were last reset for
    A_TRACKS = 0x80104C38,        // 4 x {s16 tick, s16 keyframe}: the keyframe tracks of the current layout's entries
    A_BIGFONT = 0x80104C48,       // u32: the large font file 474's data (glyphs at +36, 288 bytes each)
    A_NUMSTR = 0x80104CB8,        // int_to_str's output buffer
    A_LAYOUT_FRAME = 0x80106158,  // s16: frames since the layout started (0 also forces a reset; advanced elsewhere)
    A_LAYOUT = 0x80106674,        // s16: the layout to draw (0-6)

    // Display lists in ovl_a's data, called with G_DL (segment 0 physical addresses).
    DL_SPRITE_SETUP = 0x000F3780, // 0x800F3780: render mode for the image drawers
    DL_QUAD_VTX = 0x000F3748,     // 0x800F3748: loads the four quad vertices (also before text_dl_tlut)

    // Stand-ins for the original's stack: these live on the N64 stack, which has no address here, and the callees
    // read / write them in RAM.
    A_STK_POSE = 0x807FE700,      // anim_layout_draw sp+48: the 6-byte pose ovla_800F04B8 writes
    A_STK_NUMBUF = 0x807FE720,    // bigfont_text_get sp+16: the number string (32 bytes)
};

// A layout entry (8 bytes, list ended by id 0): +0 u16 image id (resource file), +2 u16 flags, +4 u32 keyframes
// (6-byte keyframes: s16 x, u8 y, s8 angle, u8 shrink, u8 duration). Flags: 0x100 the image is the 60-frame
// sequence 403-462 at the layout frame; 0x200 the same sequence run so that it reaches frame 0 at layout frame
// (flags & 0xFF), then held on frame 0; 0x400 the width grows from 0 over the first (flags & 0xFF) frames.
enum : u32 { LE_ID = 0, LE_FLAGS = 2, LE_SIZE = 8 };

// The pose ovla_800F04B8 writes (A_STK_POSE).
enum : u32 { PO_X = 0, PO_Y = 2, PO_ANGLE = 3, PO_SHRINK = 4 };

// Texture header (ovla_800E0680's result): +4 u16 width, +6 u16 height.
enum : u32 { TEX_W = 4, TEX_H = 6 };

// Text slot fields.
enum : u32 { T_STR = 0, T_BITMAP = 4, T_SIZE = 8, T_PITCH = 12, T_ROWS = 14, T_INK = 16, T_FLAGS = 18 };

// Emits one 8-byte command at *dl.
inline void dl_cmd(u32 *dl, u32 w0, u32 w1) {
    u32 p = *dl;
    *dl = p + 8;
    mem_w32(p, w0);
    mem_w32(p + 4, w1);
}

// G_MODIFYVTX G_MWO_POINT_XYSCREEN word: x and y in 10.2 (x << 18 | (y << 18) >> 16).
inline u32 xy_word(s32 x, s32 y) {
    return ((u32)x << 18) | (((u32)y << 18) >> 16);
}

}  // namespace

// N64 0x800F0748: draws the keyframed image layout A_LAYOUT (s16 0x80106674; list *(0x80103148 + 4 * layout)). When
// the layout differs from the one last drawn (0x80104C30) or the layout frame (0x80106158) is 0, records it, zeroes
// the frame and the four tracks (0x80104C38). Emits G_SETPRIMCOLOR (0, 0, 0, 255), G_SETENVCOLOR 0 and texture
// perspective on, then per entry (id != 0; at most 4 have tracks): ovla_800F04B8 steps its track into a pose; the
// image is the 60-frame sequence (flags 0x100 / 0x200, see the entry layout above) or file `id`. A missing image or a
// pose shrink of 255 draws nothing. Else G_DL 0x800F3780 and its palette as a 16-colour TLUT, then ovla_800DB2A4
// centred at the pose (x, y), rotated by the pose angle (degrees), drawn w * (256 - shrink) / 128 wide (times
// frame / n while growing under flags 0x400; then * 480 / 320 when not rotated, the rotated drawer widening itself)
// and h * (256 - shrink) / 128 + 1 high: shrink 128 is the image's own size. Layouts (file ids): 0 the sequence and
// 472 (growing in over 30 frames); 1-3, 5, 6 the sequence (0x13C) with one of 469 / 467 / 463 / 468 / 470 and 471;
// 4 the sequence (0x21E) with 466, 465 and 464. Which screens show them is not known.
void anim_layout_draw(u32 *dl) {
    u32 g = *dl;  // sp+64
    const s16 layout = mem_s16(A_LAYOUT);
    if (layout != mem_s16(A_LAYOUT_LAST) || mem_s16(A_LAYOUT_FRAME) == 0) {
        mem_w16(A_LAYOUT_LAST, (u16)layout);
        mem_w16(A_LAYOUT_FRAME, 0);
        for (u32 i = 0; i < 16; i += 4) {
            mem_w16(A_TRACKS + i + 2, 0);
            mem_w16(A_TRACKS + i, 0);
        }
    }
    u32 e = mem_u32(A_LAYOUTS + ((u32)(s32)mem_s16(A_LAYOUT) << 2));
    dl_cmd(&g, 0xFA000000, 0x000000FF);  // G_SETPRIMCOLOR 0, 0, 0, 255
    dl_cmd(&g, 0xFB000000, 0);           // G_SETENVCOLOR 0
    dl_cmd(&g, 0xE3000C00, 0x00080000);  // G_SETOTHERMODE_H texture perspective: on
    u32 track = A_TRACKS;
    while (mem_u16(e + LE_ID) != 0) {
        ovla_800F04B8(A_STK_POSE, e, track);
        const u32 fl = mem_u16(e + LE_FLAGS);
        u32 pixels = 0, palette = 0;  // sp+56 / sp+60
        u32 tex;
        if (fl & 0x300) {
            s32 frame;
            if (fl & 0x100) {
                frame = mem_s16(A_LAYOUT_FRAME);
            } else {
                const s32 n = (s32)(fl & 0xFF);
                const s32 f = mem_s16(A_LAYOUT_FRAME);
                if (n < f)
                    frame = 0;
                else
                    frame = f - (n - 60);  // reaches 60 (frame 0 of the sequence) when f == n
            }
            tex = ovla_800F068C(frame, &pixels, &palette);
        } else {
            tex = ovla_800E0680(mem_u16(e + LE_ID), &pixels, &palette);
        }
        if (tex != 0 && mem_u8(A_STK_POSE + PO_SHRINK) < 255) {
            dl_cmd(&g, 0xDE000000, DL_SPRITE_SETUP);       // G_DL
            dl_cmd(&g, 0xFD100000, palette - 0x80000000);  // G_SETTIMG RGBA 16-bit: the palette
            dl_cmd(&g, 0xE8000000, 0);                     // G_RDPTILESYNC
            dl_cmd(&g, 0xF5000100, 0x07000000);            // G_SETTILE tile 7, TMEM 0x100
            dl_cmd(&g, 0xE6000000, 0);                     // G_RDPLOADSYNC
            dl_cmd(&g, 0xF0000000, 0x0703C000);            // G_LOADTLUT tile 7, 16 colours
            dl_cmd(&g, 0xE7000000, 0);                     // G_RDPPIPESYNC
            s32 w = (s32)mem_u16(tex + TEX_W) * (256 - (s32)mem_u8(A_STK_POSE + PO_SHRINK));
            w = w / 128;
            const u32 fl2 = mem_u16(e + LE_FLAGS);
            if (fl2 & 0x400) {
                const s32 f = mem_s16(A_LAYOUT_FRAME);
                const s32 n = (s32)(fl2 & 0xFF);
                if (f < n)
                    w = w * f / n;
            }
            if (mem_s8(A_STK_POSE + PO_ANGLE) == 0)
                w = w * 480 / 320;
            s32 h = (s32)mem_u16(tex + TEX_H) * (256 - (s32)mem_u8(A_STK_POSE + PO_SHRINK));
            h = h / 128 + 1;
            ovla_800DB2A4(&g, pixels, 0, mem_s16(A_STK_POSE + PO_X), mem_u8(A_STK_POSE + PO_Y), mem_u16(tex + TEX_W),
                          mem_u16(tex + TEX_H), w, h, mem_u16(tex + TEX_W), mem_s8(A_STK_POSE + PO_ANGLE) * 10);
        }
        e += LE_SIZE;
        track += 4;
    }
    *dl = g;
}

// N64 0x800F0B10: the large font's glyph index of character c: its position in the table 0x80103164 (the first
// entry is compared before the end test), or 0 (the space glyph) when it is not there.
s32 bigfont_char_index(u8 c) {
    u32 t = A_CHARS;
    s32 i = 0;
    u8 v = mem_u8(t);
    for (;;) {
        if (v == c)
            return i;
        t++;
        v = mem_u8(t);
        i++;
        if (v == 0)
            return 0;
    }
}

// N64 0x800F0B4C: the glyph of character c in the large font (*0x80104C48): data + 36 + index * 288 (24 rows of 12
// bytes, two 4-bit pixels a byte; byte 0 is the glyph's advance width, not drawn).
u32 bigfont_glyph(u8 c) {
    const s32 i = bigfont_char_index(c);
    return mem_u32(A_BIGFONT) + (u32)(i * 288 + 36);
}

// N64 0x800F0B84: the advance width of character c in the large font (its glyph's byte 0).
u8 bigfont_char_width(u8 c) {
    return mem_u8(bigfont_glyph(c));
}

// N64 0x800F0BA4: lays out a large-font text slot from its string (+0): width = the sum of the advance widths; rows
// (+14) 25, pitch (+12) (width + 18) & ~15, ink width (+16) width + 1, bitmap bytes (+8) pitch * rows / 2.
void bigfont_text_measure(u32 slot) {
    u32 s = mem_u32(slot + T_STR);
    s32 widest = 0;  // s2: the running maximum of the running sum (the sum itself, widths being unsigned)
    s32 sum = 0;
    u8 c = mem_u8(s);
    while (c != 0) {
        s++;
        sum += bigfont_char_width(c);
        if (widest < sum)
            widest = sum;
        c = mem_u8(s);
    }
    mem_w16(slot + T_ROWS, 25);
    const s32 pitch = (widest + 18) & -16;
    mem_w16(slot + T_PITCH, (u16)pitch);
    mem_w16(slot + T_INK, (u16)(widest + 1));
    mem_w32(slot + T_SIZE, (u32)(((s32)(s16)pitch * (s32)mem_s16(slot + T_ROWS)) >> 1));
}

// N64 0x800F0C50: draws character c's large-font glyph into a 4-bit bitmap (`pitch` pixels a row) at pixel column x,
// rows 0-23; returns its advance width. Zero bytes are transparent (two pixels skipped). At an even x a byte is
// stored over the destination byte (both pixels replaced); at an odd x its two pixels are OR'd into the two
// destination bytes it straddles. Byte 0 (the width) is skipped.
s32 bigfont_glyph_blit(u8 c, u32 bitmap, s32 x, s32 pitch) {
    u32 src = bigfont_glyph(c);
    const u8 width = mem_u8(src);
    s32 rowoff = 0;  // row * pitch, in pixels
    for (s32 row = 0; row < 24; row++, rowoff += pitch) {
        const u32 line = bitmap + (u32)(rowoff / 2);
        s32 px = x;
        for (s32 col = 0; col < 12; col++, px += 2, src++) {
            if (row == 0 && col == 0)
                continue;
            const u8 b = mem_u8(src);
            if (b == 0)
                continue;
            if (px & 1) {
                const u32 d0 = line + (u32)(px >> 1);
                mem_w8(d0, (u8)(mem_u8(d0) | (b >> 4)));
                const u32 d1 = line + (u32)((px + 1) >> 1);
                mem_w8(d1, (u8)(mem_u8(d1) | ((mem_u8(src) & 0xF) << 4)));
            } else {
                mem_w8(line + (u32)(px >> 1), b);
            }
        }
    }
    return width;
}

// N64 0x800F0D58: renders a large-font text slot's string (+0) into its bitmap (+4) glyph by glyph from x = 0.
void bigfont_text_render(u32 slot) {
    u32 s = mem_u32(slot + T_STR);
    s32 x = 0;
    u8 c = mem_u8(s);
    while (c != 0) {
        s++;
        x += bigfont_glyph_blit(c, mem_u32(slot + T_BITMAP), x, mem_s16(slot + T_PITCH));
        c = mem_u8(s);
    }
}

// N64 0x800F0DB8: the large-font text for `key` (a string address, or 0x40000000 | n for the number n in its low 22
// bits): text_slot_find(key, 0) (0 -> 0). A slot with a string already is handed to the resource cache as it is.
// Otherwise the font file 474 is acquired (*0x80104C48; not ready -> 0), the string set (a number is formatted into a
// stack buffer, number_format flags 0, which stands as the string meanwhile), flags 0, laid out, a bitmap allocated
// (none: str 0, return 0), zeroed and rendered, the key restored for a number; then the slot goes to the cache
// (ovla_800DF4F0). Returns the slot or 0. Note the slot is found under flags 0, the same key as text_create's
// flags-0 texts: a string already made by text_create with flags 0 is reused in the small font (a guess that the
// two never meet).
u32 bigfont_text_get(u32 key) {
    const u32 slot = text_slot_find(key, 0);
    if (slot == 0)
        return 0;
    if (mem_u32(slot + T_STR) == 0) {
        const u32 font = ovla_800DF3BC(474, 0);
        mem_w32(A_BIGFONT, font);
        if (font == 0)
            return 0;
        if (key & 0x40000000) {
            mem_w32(slot + T_STR, A_STK_NUMBUF);
            number_format(A_STK_NUMBUF, (s32)(key & 0x3FFFFF), 0);
        } else {
            mem_w32(slot + T_STR, key);
        }
        mem_w16(slot + T_FLAGS, 0);
        bigfont_text_measure(slot);
        const u32 bmp = heap_alloc(mem_u32(slot + T_SIZE));
        mem_w32(slot + T_BITMAP, bmp);
        if (bmp == 0) {
            mem_w32(slot + T_STR, 0);
            return 0;
        }
        mem_zero(bmp, mem_u32(slot + T_SIZE));
        bigfont_text_render(slot);
        if (key & 0x40000000)
            mem_w32(slot + T_STR, key);
    }
    return ovla_800DF4F0(slot);
}

// N64 0x800F0EA0: draws the large-font text `key` (0: nothing) at (x, y), scaled by scale / 256 (256 = own size):
// drawn size ink * scale / 256 by rows * scale / 256. A width of 384 or more is capped to 384 at x = 48 (centred on
// the 480-pixel screen, ignoring the flags); else flags 0x800 centre x, or 0x100 x is the right edge. Flags 0x400
// centre y, or 0x200 y is the bottom. Emits G_SETCOMBINE (as the HUD's), the font palette 0x801031B4 as a 16-colour
// TLUT, then, when capped or scaled, texture perspective on and ovla_800DB9E8 (scaled), else perspective off and
// ovla_800DACD8 (texrects at the bitmap's size).
void bigfont_text_draw(u32 *dl, u32 key, s32 x, s32 y, s32 scale, u32 flags) {
    u32 g = *dl;  // sp+40
    if (key == 0)
        return;
    const u32 slot = bigfont_text_get(key);
    if (slot == 0)
        return;
    s32 pw = (s32)mem_s16(slot + T_INK) * scale;  // v1
    if (pw < 0)
        pw += 255;
    s32 ph = (s32)mem_s16(slot + T_ROWS) * scale;
    if (ph < 0)
        ph += 255;
    s32 w = pw >> 8;  // t1
    const s32 h = ph >> 8;  // t2
    if (!(w < 384)) {
        x = 48;
        w = 384;
    } else if (flags & 0x800) {
        x -= (w + (s32)((u32)pw >> 31)) >> 1;  // the sign of the product, the same as w's
    } else if (flags & 0x100) {
        x -= w;
    }
    if (flags & 0x400)
        y -= (h + (s32)((u32)h >> 31)) >> 1;
    else if (flags & 0x200)
        y -= h;
    dl_cmd(&g, 0xFC5196A3, 0x112CFE7F);      // G_SETCOMBINE
    dl_cmd(&g, 0xFD100000, A_BIGFONT_TLUT);  // G_SETTIMG RGBA 16-bit: the font palette
    dl_cmd(&g, 0xE8000000, 0);               // G_RDPTILESYNC
    dl_cmd(&g, 0xF5000100, 0x07000000);      // G_SETTILE tile 7, TMEM 0x100
    dl_cmd(&g, 0xE6000000, 0);               // G_RDPLOADSYNC
    dl_cmd(&g, 0xF0000000, 0x0703C000);      // G_LOADTLUT tile 7, 16 colours
    dl_cmd(&g, 0xE7000000, 0);               // G_RDPPIPESYNC
    if (!(w < 384) || scale != 256) {
        dl_cmd(&g, 0xE3000C00, 0x00080000);  // G_SETOTHERMODE_H texture perspective: on
        ovla_800DB9E8(&g, mem_u32(slot + T_BITMAP), 0, x, y, mem_s16(slot + T_INK), mem_s16(slot + T_ROWS), w, h,
                      mem_s16(slot + T_PITCH));
    } else {
        dl_cmd(&g, 0xE3000C00, 0);  // G_SETOTHERMODE_H texture perspective: off
        ovla_800DACD8(&g, mem_u32(slot + T_BITMAP), 0, x, y, mem_s16(slot + T_PITCH), mem_s16(slot + T_ROWS),
                      mem_s16(slot + T_INK), mem_s16(slot + T_ROWS));
    }
    *dl = g;
}

// N64 0x800F1138: writes "Chapter " (0x80103804) and the number n (number_format flags 0) at `out`, 0-terminated;
// returns the terminator's address (number_format's result; callers ignore it).
u32 chapter_str_format(u32 out, s32 n) {
    u32 end = str_copy(out, A_STR_CHAPTER);
    end = number_format(end, n, 0);
    mem_w8(end, 0);
    return end;
}

// N64 0x800F117C: the "Chapter n" string in the main string-buffer pool (text_buf_get(n, 29)), written when the
// buffer is fresh (byte 0 = 0xFF); "" (0x80102B40) when no buffer (n == 0 or the pool full). Presumably the story
// (Championship) mode's chapter title.
u32 chapter_str_get(s32 n) {
    const u32 buf = text_buf_get((u32)n, 29);
    if (buf == 0)
        return A_STR_EMPTY;
    if (mem_u8(buf) == 255)
        chapter_str_format(buf, n);
    return buf;
}

// N64 0x800F11E0: draws a text at its own size: ovla_800DC6F0(dl, key, (s16)x, (s16)y, 255, (u16)tflags,
// (u16)flags) (tflags and flags are the low halves of the stack arguments).
void text_draw_plain(u32 *dl, s32 key, s32 x, s32 y, s32 tflags, s32 flags) {
    u32 g = *dl;  // sp+32
    ovla_800DC6F0(&g, key, (s16)x, (s16)y, 255, (u16)tflags, (u16)flags);
    *dl = g;
}

// N64 0x800F1240: draws a text so that it fits between x and `right`: acquires it (ovla_800DF3BC(key, tflags); not
// ready -> nothing); when its ink width exceeds right - x, G_DL 0x800F3780 / 0x800F3748, text_dl_tlut and
// ovla_800DB9E8 squeezed to right - x wide at its own height from (x, y) (flags 0x400 centre y; the x flags are not
// applied); else text_draw_plain's call (ovla_800DC6F0 stretch 255, with the alignment flags).
void text_draw_squeeze(u32 *dl, s32 key, s32 x, s32 y, s32 right, u32 tflags, u32 flags) {
    u32 g = *dl;  // sp+40
    const s32 avail = right - x;
    const u32 slot = ovla_800DF3BC(key, tflags);
    if (slot == 0)
        return;
    if (avail < mem_s16(slot + T_INK)) {
        dl_cmd(&g, 0xDE000000, DL_SPRITE_SETUP);  // G_DL
        dl_cmd(&g, 0xDE000000, DL_QUAD_VTX);      // G_DL
        text_dl_tlut(&g);
        if (flags & 0x400) {
            const s32 rows = (s16)mem_u16(slot + T_ROWS);
            y -= (rows + (s32)((u32)rows >> 31)) >> 1;
        }
        ovla_800DB9E8(&g, mem_u32(slot + T_BITMAP), 0, x, y, mem_s16(slot + T_INK), mem_s16(slot + T_ROWS), avail,
                      mem_s16(slot + T_ROWS), mem_s16(slot + T_PITCH));
    } else {
        ovla_800DC6F0(&g, key, (s16)x, (s16)y, 255, (u16)tflags, (u16)flags);
    }
    *dl = g;
}

// N64 0x800F13C4: draws a line from (x0, y0) to (x1, y1) as a 4-pixel-wide quad (note the argument order x0, x1,
// y0, y1). The direction (ovla_800DF040, 4096ths) is turned to whole degrees (* 360 / 4096, truncated) and the two
// sides at -90 / +90 degrees taken in radians (double * 0x80103810, rounded to single); each corner is an end plus
// (trunc(2 sin), trunc(2 cos)) of a side. Emits G_RDPPIPESYNC, G_MODIFYVTX XY of vertices 0-3 (start -90, start +90,
// end -90, end +90; the vertices come from the caller's G_DL 0x800F3748) and G_QUAD (0, 1, 3) (0, 3, 2).
void line_quad_draw(u32 *dl, s32 x0, s32 x1, s32 y0, s32 y1) {
    u32 p = *dl;
    const s32 ang = ovla_800DF040(x1 - x0, y1 - y0);
    const s32 deg = ang * 360 / 4096;
    const f64 k = mem_f64(A_DEG_TO_RAD_3810);
    const f32 ra = (f32)((f64)(deg - 90) * k);
    f32 v = sinf_n64(ra);
    s32 d = (s32)(v + v);
    const s32 xa0 = x0 + d;  // sp+16
    const s32 xa1 = x1 + d;  // sp+24
    const f32 rb = (f32)((f64)(deg + 90) * k);
    v = sinf_n64(rb);
    d = (s32)(v + v);
    const s32 xb0 = x0 + d;  // sp+20
    const s32 xb1 = x1 + d;  // sp+28
    v = cosf_n64(ra);
    d = (s32)(v + v);
    const s32 ya0 = y0 + d;  // sp+32
    const s32 ya1 = y1 + d;  // sp+40
    v = cosf_n64(rb);
    d = (s32)(v + v);
    const s32 yb0 = y0 + d;  // sp+36
    const s32 yb1 = y1 + d;  // sp+44
    dl_cmd(&p, 0xE7000000, 0);                       // G_RDPPIPESYNC
    dl_cmd(&p, 0x02180000, xy_word(xa0, ya0));       // G_MODIFYVTX vertex 0 XY
    dl_cmd(&p, 0x02180002, xy_word(xb0, yb0));       // G_MODIFYVTX vertex 1 XY
    dl_cmd(&p, 0x02180004, xy_word(xa1, ya1));       // G_MODIFYVTX vertex 2 XY
    dl_cmd(&p, 0x02180006, xy_word(xb1, yb1));       // G_MODIFYVTX vertex 3 XY
    dl_cmd(&p, 0x07000206, 0x00000604);              // G_QUAD (0, 1, 3) (0, 3, 2)
    *dl = p;
}

// N64 0x800F1634: writes |n| in decimal (no sign) to the buffer 0x80104CB8 and returns it. The divisor starts at the
// smallest power of ten above |n| (1 for 0), divided by ten once when 10 or more, then one digit per power down to 1.
// The multiply by ten wraps as the original's does.
u32 int_to_str(s32 n) {
    s32 v = n;
    u32 out = A_NUMSTR;
    if (v < 0)
        v = (s32)(0u - (u32)v);
    s32 div = 1;
    if (v != 0) {
        do {
            div = (s32)((u32)div * 10u);
        } while (v / div != 0);
    }
    if (!(div < 10))
        div = div / 10;
    while (div > 0) {
        const s32 q = v / div;
        div = div / 10;
        mem_w8(out, (u8)(q - (q / 10) * 10 + 48));
        out++;
    }
    mem_w8(out, 0);
    return A_NUMSTR;
}

// N64 0x800F1760: draws the value plate at (x, y), large (72 x 48) when flags & 1, else 48 x 32. G_DL 0x800F3780 /
// 0x800F3748 and texture perspective on; when texture 473 (48 x 32 texels) is ready (ovla_800E06D8), its quad: the
// four vertices' XY at the plate's corners and ST (0, 0) (48, 0) (0, 32) (48, 32), G_QUAD. Then text_dl_tlut and the
// number *0x80097ED8 (int_to_str, text flags 0x8030) scaled to its ink width by 40 (large) / 24 rows with its
// top-left at (x + 84, y + 8) / (x + 56, y + 4); those offsets stay applied only when the text was ready. Then
// texture perspective off; when large and *0x80097EDC != -1: *0x80097EE0 at (x, y - 64) and *0x80097EDC at
// (x, y - 40) at their own size (ovla_800DACD8), and "+" (0x80103818, flags 0x100: right edge at x - 8) at y - 40.
// What the numbers are is not known (a guess: a total and a gain).
void value_plate_draw(u32 *dl, s32 x, s32 y, u32 flags) {
    u32 g = *dl;  // sp+40
    dl_cmd(&g, 0xDE000000, DL_SPRITE_SETUP);  // G_DL
    dl_cmd(&g, 0xDE000000, DL_QUAD_VTX);      // G_DL
    dl_cmd(&g, 0xE3000C00, 0x00080000);       // G_SETOTHERMODE_H texture perspective: on
    if (ovla_800E06D8(&g, 473) != 0) {
        s32 w, h;  // t7 / t6
        if (flags & 1) {
            w = 72;
            h = 48;
        } else {
            w = 48;
            h = 32;
        }
        dl_cmd(&g, 0x02180000, xy_word(x, y));          // G_MODIFYVTX vertex 0 XY
        dl_cmd(&g, 0x02180002, xy_word(x + w, y));      // G_MODIFYVTX vertex 1 XY
        dl_cmd(&g, 0x02180004, xy_word(x, y + h));      // G_MODIFYVTX vertex 2 XY
        dl_cmd(&g, 0x02180006, xy_word(x + w, y + h));  // G_MODIFYVTX vertex 3 XY
        dl_cmd(&g, 0x02140000, 0);                      // G_MODIFYVTX vertex 0 ST (0, 0)
        dl_cmd(&g, 0x02140002, 0x06000000);             // G_MODIFYVTX vertex 1 ST (48, 0) in 10.5
        dl_cmd(&g, 0x02140004, 0x00000400);             // G_MODIFYVTX vertex 2 ST (0, 32)
        dl_cmd(&g, 0x02140006, 0x06000400);             // G_MODIFYVTX vertex 3 ST (48, 32)
        dl_cmd(&g, 0x07000206, 0x00000604);             // G_QUAD (0, 1, 3) (0, 3, 2)
    }
    text_dl_tlut(&g);
    u32 slot = ovla_800DF3BC((s32)int_to_str(mem_s32(A_PLATE_VALUE)), 0x8030);
    if (slot != 0) {
        s32 h;  // t6
        if (flags & 1) {
            x += 84;
            y += 8;
            h = 40;
        } else {
            x += 56;
            y += 4;
            h = 24;
        }
        ovla_800DB9E8(&g, mem_u32(slot + T_BITMAP), 0, x, y, mem_s16(slot + T_INK), mem_s16(slot + T_ROWS),
                      mem_s16(slot + T_INK), h, mem_s16(slot + T_PITCH));
    }
    dl_cmd(&g, 0xE3000C00, 0);  // G_SETOTHERMODE_H texture perspective: off
    if ((flags & 1) && mem_s32(A_PLATE_B) != -1) {
        slot = ovla_800DF3BC((s32)int_to_str(mem_s32(A_PLATE_A)), 0x8030);
        if (slot != 0)
            ovla_800DACD8(&g, mem_u32(slot + T_BITMAP), 0, x, y - 64, mem_s16(slot + T_PITCH),
                          mem_s16(slot + T_ROWS), mem_s16(slot + T_INK), mem_s16(slot + T_ROWS));
        slot = ovla_800DF3BC((s32)int_to_str(mem_s32(A_PLATE_B)), 0x8030);
        if (slot != 0)
            ovla_800DACD8(&g, mem_u32(slot + T_BITMAP), 0, x, y - 40, mem_s16(slot + T_PITCH),
                          mem_s16(slot + T_ROWS), mem_s16(slot + T_INK), mem_s16(slot + T_ROWS));
        ovla_800DC6F0(&g, (s32)A_STR_PLUS, (s16)(x - 8), (s16)(y - 40), 255, 0x8030, 256);
    }
    *dl = g;
}

// N64 0x800F1B00: draws a link line (line_quad_draw) from cell hi of a row of counts[0] cells at y to cell lo of a
// row of counts[1] cells at y + 16, where cell = hi << 4 | lo, cells are 32 pixels apart and each row is centred on
// x: from x - (counts[0] - 1) * 16 + hi * 32 + 16 to x - (counts[1] - 1) * 16 + lo * 32 + 16. `counts` (the stack
// argument) is the N64 address of two u8 counts. A tree or bracket connector (a guess).
void link_line_draw(u32 *dl, s32 x, s32 y, s32 cell, u32 counts) {
    u32 g = *dl;  // sp+56
    const s32 n0 = mem_u8(counts);
    const s32 n1 = mem_u8(counts + 1);
    const s32 xa = x - (n0 - 1) * 16 + (((cell & 0xF0) << 1) + 16);
    const s32 xb = x - (n1 - 1) * 16 + (((cell << 5) & 0x1E0) + 16);
    line_quad_draw(&g, xa, xb, y, y + 16);
    *dl = g;
}

}  // namespace nm
