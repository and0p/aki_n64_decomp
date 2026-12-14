// ovl_a (code shared by the menus and modes) 0x800DD298-0x800DE4D4: the text-item queue (64 x 20 bytes at
// *0x80106490) with its fade-in table (96 x 12 bytes at *0x8010581C), text id -> string lookup, cached formatted
// strings (mm:ss times, dates, clock times, attendance), and full-screen fill / fade / letterbox / background image
// display lists. Static decomp, not yet run against a recording.
#include "nm_ovla_04.h"
#include "nm_main_boot.h"
#include "nm_main_text.h"
#include "nm_main_text_objects.h"
#include "nm_strings.h"

namespace nm {

namespace {

enum : u32 {
    // ovl_a globals (allocated elsewhere; zero in the flat image).
    A_FADE_POOL = 0x8010581C,     // u32: fade-in table, 96 entries of 12 bytes:
                                  //   +0 u32 key (a text-queue entry address, 0 = free), +4 s16 alpha (0-255),
                                  //   +6 u16 flags (low 3 bits = rate mode), +8 u32 touched (1 = this frame)
    A_TEXT_QUEUE = 0x80106490,    // u32: text-item queue, 64 entries of 20 bytes:
                                  //   +8 u32 text key (0 = free), +12 u16 x, +14 u16 y, +16 u32 attr
    A_BG_IMAGE = 0x8010651C,      // u32: the background image dl_background_image draws
    A_BG_INSET = 0x800F2958,      // u32: background inset in pixels (0 = unscaled 480x240 blit)
    A_BG_LEVEL = 0x800F295F,      // u8: background brightness (opaque) or alpha (translucent)

    // ovl_a data.
    A_TEXT_PTRS = 0x800B6F58,     // u32[]: indexed by the text id itself; ids 0xF0CE-0xF1CA land at 0x800F3290
    A_TEXT_RANGES = 0x800F3938,   // 15 x {u16 first_id, u16 last_id, u16 string file}: ids 0xF1CC-0xF952
    A_EMPTY = 0x800F3684,         // "" (lookup failure / no buffer)
    A_LETTERBOX = 0x800F3994,     // u8 pairs {top bar bottom, bottom bar top}: (40,170) (48,170) (40,200)
    A_DATE_UNKNOWN = 0x800F399C,  // "????/??/??"
    A_CLOCK_UNKNOWN = 0x800F39A8, // "??" SJIS 0x8E9E (ji, hour) "??" SJIS 0x95AA (fun, minute)
    A_ATTEND_UNKNOWN = 0x800F39B4,// "???,???" SJIS 0x906C (nin, people)
    A_SLASH = 0x80103280,         // "/"
    A_APPROX = 0x80103284,        // SJIS 0x96F1 (yaku, "about")
    A_ATTEND_TAIL = 0x80103288,   // "0" SJIS 0x906C: the value is in tens, then "people"
    A_DL_BG_SETUP = 0x000F36C8,   // physical address of the ovl_a set-up DL at 0x800F36C8 (pipesync, texture on,
                                  // geometry clear, render mode 0x005041C8, ...)
    A_DL_BG_DONE = 0x800F3840,    // ovl_a DL at 0x800F3840 (KSEG0 here, physical above)

    // Text ids of the time / clock separators (the English table has ":" for 0xF1A7 / 0xF1A8, "" for 0xF1A6 /
    // 0xF1A9; the Japanese units they replaced are the hour / minute / second kanji, a guess from the ?? strings).
    TXT_HUNDREDS_SEP = 0xF1A6,    // "" after the hundreds of minutes, so 123 minutes reads "1" "23"
    TXT_HOUR_SEP = 0xF1A7,        // ":"
    TXT_MIN_SEP = 0xF1A8,         // ":"
    TXT_SEC_SEP = 0xF1A9,         // ""
};

}  // namespace

// N64 0x800DD298: frees the fade-in table and the text-item queue (heap_free of *0x8010581C, then *0x80106490).
void text_queue_free() {
    heap_free(mem_u32(A_FADE_POOL));
    heap_free(mem_u32(A_TEXT_QUEUE));
}

// N64 0x800DD2C8: the per-frame alpha step of fade-in mode flags & 7 from `base` (always 32 from text_fade_touch):
// 0 base*2, 1 255 (instant), 2 base/2 (signed), 3 base, 4 base*4, 5-7 base*2.
s32 text_fade_rate(u32 flags, s32 base) {
    u32 mode = flags & 7;
    if (mode == 2)
        return base / 2;
    if (mode < 3) {
        if (mode == 1)
            return 255;
        return base << 1;
    }
    if (mode == 3)
        return base;
    if (mode == 4)
        return base << 2;
    return base << 1;
}

// N64 0x800DD328: keeps the fade-in entry of text-queue entry `item` alive for this frame. An entry with this key
// and the same flags above bit 2 gets the new flags, alpha += text_fade_rate(flags, 32) clamped to 255, touched = 1;
// otherwise a free entry (key 0) is claimed with key, flags, touched = 1 and alpha = the first step. -1 when done,
// 0 when the table is full. (An entry with the key but other flags is skipped and the search goes on.)
s32 text_fade_touch(u32 item, u32 flags) {
    u32 e = mem_u32(A_FADE_POOL);
    for (s32 i = 0; i < 96; i++, e += 12) {
        if (mem_u32(e) != item)
            continue;
        if ((mem_u16(e + 6) & ~7u) != (flags & ~7u))
            continue;
        mem_w16(e + 6, (u16)flags);
        s32 step = text_fade_rate(flags & 0xFFFF, 32);
        u16 alpha = (u16)(mem_u16(e + 4) + step);
        mem_w16(e + 4, alpha);
        if ((s16)alpha >= 255)
            mem_w16(e + 4, 255);
        mem_w32(e + 8, 1);
        return -1;
    }
    e = mem_u32(A_FADE_POOL);
    for (s32 i = 0; i < 96; i++, e += 12) {
        if (mem_u32(e) != 0)
            continue;
        mem_w32(e, item);
        mem_w16(e + 6, (u16)flags);
        u32 f = mem_u16(e + 6);
        mem_w32(e + 8, 1);
        mem_w16(e + 4, (u16)text_fade_rate(f, 32));
        return -1;
    }
    return 0;
}

// N64 0x800DD438: `list` is {u32 desc, u16 n}; desc points at {u32 entries, u32 count} of 12-byte entries. Every
// entry whose word +0 has a tag in its top nibble gets +8 and +0 zeroed (the count is re-read each pass); then
// list's desc and n are zeroed. (Returns v0 = 0 on every path; callers are not known.)
void tagged_list_clear(u32 list) {
    u32 desc = mem_u32(list);
    u32 e = mem_u32(desc);
    for (u32 i = 0; i < mem_u32(desc + 4); i++, e += 12) {
        if (mem_u32(e) & 0xF0000000) {
            mem_w32(e + 8, 0);
            mem_w32(e, 0);
        }
    }
    mem_w32(list, 0);
    mem_w16(list + 4, 0);
}

// N64 0x800DD490: the text-queue entry for (text, attr): an existing one gets x, y; otherwise the first free one
// (text 0) is claimed with text, attr, x, y. Returns the entry or 0 when all 64 are used.
u32 text_queue_put(u32 text, s32 x, s32 y, u32 attr) {
    u32 e = mem_u32(A_TEXT_QUEUE);
    for (s32 i = 0; i < 64; i++, e += 20) {
        if (mem_u32(e + 8) == text && mem_u32(e + 16) == attr) {
            mem_w16(e + 12, (u16)x);
            mem_w16(e + 14, (u16)y);
            return e;
        }
    }
    e = mem_u32(A_TEXT_QUEUE);
    for (s32 i = 0; i < 64; i++, e += 20) {
        if (mem_u32(e + 8) == 0) {
            mem_w32(e + 8, text);
            mem_w32(e + 16, attr);
            mem_w16(e + 12, (u16)x);
            mem_w16(e + 14, (u16)y);
            return e;
        }
    }
    return 0;
}

// N64 0x800DD520: as text_queue_put but matched on the text alone; an existing entry gets attr, x and y.
u32 text_queue_put_by_text(u32 text, s32 x, s32 y, u32 attr) {
    u32 e = mem_u32(A_TEXT_QUEUE);
    for (s32 i = 0; i < 64; i++, e += 20) {
        if (mem_u32(e + 8) == text) {
            mem_w32(e + 16, attr);
            mem_w16(e + 12, (u16)x);
            mem_w16(e + 14, (u16)y);
            return e;
        }
    }
    e = mem_u32(A_TEXT_QUEUE);
    for (s32 i = 0; i < 64; i++, e += 20) {
        if (mem_u32(e + 8) == 0) {
            mem_w32(e + 8, text);
            mem_w32(e + 16, attr);
            mem_w16(e + 12, (u16)x);
            mem_w16(e + 14, (u16)y);
            return e;
        }
    }
    return 0;
}

// N64 0x800DD5A4: puts a text item on screen this frame. `text` with no tag in its top nibble is a text id and gets
// tag 0x10000000 (a KSEG0 string pointer keeps its 8). flags 0x8000: one entry per text (text_queue_put_by_text),
// else per (text, attr). Then the entry's fade-in is kept going with `flags` (low 3 bits the fade rate mode).
// -1 placed, 0 when the queue or the fade table is full.
s32 text_item_add(u32 text, s32 x, s32 y, u32 attr, u32 flags) {
    if ((text & 0xF0000000) == 0)
        text |= 0x10000000;
    u32 e;
    if (flags & 0x8000)
        e = text_queue_put_by_text(text, x, y, attr);
    else
        e = text_queue_put(text, x, y, attr);
    if (e == 0)
        return 0;
    return text_fade_touch(e, flags);
}

// N64 0x800DD614: text_item_add with the same arguments (the fifth re-pushed on the stack).
s32 text_item_add_b(u32 text, s32 x, s32 y, u32 attr, u32 flags) {
    return text_item_add(text, x, y, attr, flags);
}

// N64 0x800DD634: text_item_add with the text's top nibble replaced by tag 0xC (the resource-key tag 0x800E0E04
// gives non-negative keys).
s32 text_item_add_res(u32 text, s32 x, s32 y, u32 attr, u32 flags) {
    return text_item_add((text & 0x0FFFFFFF) | 0xC0000000, x, y, attr, flags);
}

// N64 0x800DD668: returns 0.
s32 ovla_return_zero() { return 0; }

// N64 0x800DD670: loads the text bitmap of text id `id`'s string as a texture (0x800E0E04, flags `arg`) on a copy of *dl, then stores the
// copy back. Returns whatever 0x800E0E04 left in v0.
u32 text_id_load_bitmap(u32 *dl, u32 id, u32 arg) {
    u32 p = *dl;
    u32 s = text_id_string(id);
    u32 r = ovla_800E0E04(&p, s, arg);
    *dl = p;
    return r;
}

// N64 0x800DD6C4: the resource 0x800DF3BC returns for text id `id`'s string (a negative key: looked up by address).
u32 text_id_resource(u32 id, u32 sub) {
    u32 s = text_id_string(id);
    return ovla_800DF3BC((s32)s, (u16)sub);
}

// N64 0x800DD6F4: string `index` of string file `file`: the file (0x800DF3BC, sub 0) starts with u16 offsets from
// its start. "" when the file is not loaded.
u32 string_file_entry(u32 file, s32 index) {
    u32 f = ovla_800DF3BC((s32)file, 0);
    if (f == 0)
        return A_EMPTY;
    return f + mem_u16(f + (u32)(index * 2));
}

// N64 0x800DD740: the string of text id `id`. 0xF0CE-0xF1CA: the pointer table at 0x800F3290 (read as
// 0x800B6F58 + id*4). Otherwise the first of the 15 ranges at 0x800F3938 with first <= id <= last (signed
// compares) gives string id - first of its string file (files 57, 113, 0x4476, 0x4474, 0x4475, 476-485).
// "" when no range holds it.
u32 text_id_string(u32 id) {
    if (id - 0xF0CE < 253)
        return mem_u32(A_TEXT_PTRS + id * 4);
    u32 r = A_TEXT_RANGES;
    for (s32 i = 0; i < 15; i++, r += 6) {
        s32 first = mem_u16(r);
        if ((s32)id < first)
            continue;
        if ((s32)mem_u16(r + 2) < (s32)id)
            continue;
        return string_file_entry(mem_u16(r + 4), (s32)id - first);
    }
    return A_EMPTY;
}

// N64 0x800DD7E8: copies text id `id`'s string to `out`; returns the terminator.
u32 text_id_copy(u32 out, u32 id) {
    return str_copy(out, text_id_string(id));
}

// N64 0x800DD81C: writes a time of `secs` seconds as [hundreds of minutes] mm ss, each part followed by its
// separator text (0xF1A6 "", 0xF1A8 ":", 0xF1A9 ""), so 7425 s reads "123:45". The hundreds only when nonzero;
// minutes and seconds padded to two digits with '0'. Unsigned divides (multu by 0x057619F1 >> 39 = /6000,
// 0x88888889 >> 37 = /60). Returns the terminator.
u32 time_mmss_format(u32 out, u32 secs) {
    u32 hundreds = secs / 6000;
    if (hundreds != 0) {
        out = number_format(out, (s32)hundreds, 0);
        out = text_id_copy(out, TXT_HUNDREDS_SEP);
    }
    u32 mins = secs / 60;
    s32 m = (s32)(mins - hundreds * 100);
    if (m < 10) {
        mem_w8(out, '0');
        out++;
    }
    out = number_format(out, m, 0);
    out = text_id_copy(out, TXT_MIN_SEP);
    s32 s = (s32)(secs - mins * 60);
    if (s < 10) {
        mem_w8(out, '0');
        out++;
    }
    out = number_format(out, s, 0);
    return text_id_copy(out, TXT_SEC_SEP);
}

// N64 0x800DD91C: the cached text of time mins:secs (total = mins*60 + secs): string-pool buffer (total | 0x10000,
// 12), formatted by time_mmss_format the first time (byte 0 still 0xFF). "" when the pool is full.
u32 time_mmss_text(s32 mins, s32 secs) {
    u32 total = (u32)(mins * 60) + (u32)secs;
    u32 buf = text_buf_get(total | 0x10000, 12);
    if (buf == 0)
        return A_EMPTY;
    if (mem_u8(buf) == 255)
        time_mmss_format(buf, total);
    return buf;
}

// N64 0x800DD994: writes a packed date as "YYYY/M/D": year 1950 + (date / 512) % 100, month date / 32 - (date / 512)
// * 16, day date % 32 (signed divides; date is a u16 from date_text, bits 15-9 year, 8-5 month, 4-0 day). `pad`:
// a one-digit month or day gets a leading space. Returns the terminator.
u32 date_format(u32 out, s32 date, s32 pad) {
    s32 y = date / 512;
    out = number_format(out, y % 100 + 1950, 0);
    out = str_copy(out, A_SLASH);
    s32 mo = date / 32 - y * 16;
    if (pad && mo / 10 == 0) {
        mem_w8(out, ' ');
        out++;
    }
    out = number_format(out, mo, 0);
    out = str_copy(out, A_SLASH);
    s32 d = date - (date / 32) * 32;
    if (pad && d / 10 == 0) {
        mem_w8(out, ' ');
        out++;
    }
    return number_format(out, d, 0);
}

// N64 0x800DDAE4: the cached text of packed date `date`: "????/??/??" for 0, else string-pool buffer (date, pad ? 2
// : 1) formatted by date_format(date & 0xFFFF) the first time. "" when the pool is full.
u32 date_text(u32 date, s32 pad) {
    if (date == 0)
        return A_DATE_UNKNOWN;
    u32 buf = text_buf_get(date, pad ? 2 : 1);
    if (buf == 0)
        return A_EMPTY;
    if (mem_u8(buf) == 255)
        date_format(buf, (s32)(date & 0xFFFF), pad);
    return buf;
}

// N64 0x800DDB74: writes clock value `v` as hours v / 8, text 0xF1A7 (":"), minutes (v % 8) * 10 with a '0' before
// a zero, text 0xF1A8 (":"; the English table leaves this trailing separator where the Japanese had the minute
// kanji). `pad`: a one-digit hour gets a leading space. Signed divides. Returns the terminator.
u32 clock_format(u32 out, s32 v, s32 pad) {
    s32 h = v / 8;
    if (pad && h / 10 == 0) {
        mem_w8(out, ' ');
        out++;
    }
    out = number_format(out, h, 0);
    out = text_id_copy(out, TXT_HOUR_SEP);
    s32 m = (v % 8) * 10;
    if (m / 10 == 0) {
        mem_w8(out, '0');
        out++;
    }
    out = number_format(out, m, 0);
    return text_id_copy(out, TXT_MIN_SEP);
}

// N64 0x800DDC50: the cached text of clock value `v`: the "??(hour)??(minute)" placeholder for 255, else
// string-pool buffer (v | 0x10000, 3) formatted by clock_format the first time. "" when the pool is full.
u32 clock_text(s32 v, s32 pad) {
    if (v == 255)
        return A_CLOCK_UNKNOWN;
    u32 buf = text_buf_get((u32)v | 0x10000, 3);
    if (buf == 0)
        return A_EMPTY;
    if (mem_u8(buf) == 255)
        clock_format(buf, v, pad);
    return buf;
}

// N64 0x800DDCE8: writes an attendance figure: `approx` puts the "about" kanji first; then the five digits of v
// from the 10000s down, leading zeros dropped, a ',' after the hundreds digit once a digit has been written, then
// "0" + the "people" kanji (v is in tens). A quotient over 9 (v >= 100000) is written as '0' + q unchanged.
// Signed divides. Returns the terminator.
u32 attendance_format(u32 out, s32 v, s32 approx) {
    s32 div = 10000;
    s32 started = 0;
    if (approx)
        out = str_copy(out, A_APPROX);
    for (s32 i = 0; i < 5; i++) {
        s32 q = v / div;
        if (q != 0) {
            mem_w8(out, (u8)(q + '0'));
            out++;
            started = 1;
        } else if (started) {
            mem_w8(out, '0');
            out++;
        }
        if (i == 2 && started) {
            mem_w8(out, ',');
            out++;
        }
        s32 next = div / 10;
        v = v % div;
        div = next;
    }
    return str_copy(out, A_ATTEND_TAIL);
}

// N64 0x800DDE18: the cached attendance text of `v`: "???,???(people)" for 0, else string-pool buffer
// (v | 0x40000, 15) formatted by attendance_format the first time. "" when the pool is full.
u32 attendance_text(s32 v, s32 approx) {
    if (v == 0)
        return A_ATTEND_UNKNOWN;
    u32 buf = text_buf_get((u32)v | 0x40000, 15);
    if (buf == 0)
        return A_EMPTY;
    if (mem_u8(buf) == 255)
        attendance_format(buf, v, approx);
    return buf;
}

// N64 0x800DDEA4: a filled rectangle (x0, y0)-(x1, y1) in screen pixels, clamped to x0, y0 >= 0, x1 <= 479,
// y1 <= 239, between two G_RDPPIPESYNCs: texture rectangles 4 rows high from y0 while y0 < y1 (the last cut at
// y1), each G_TEXRECT + G_RDPHALF_1 (s, t 0) + G_RDPHALF_2 (dsdx, dtdy 1.0). Coordinates are 10.2 fixed point.
void dl_fill_rect_strips(u32 *dl, s32 x0, s32 y0, s32 x1, s32 y1) {
    u32 p = *dl;
    if (x0 < 0)
        x0 = 0;
    if (x1 >= 480)
        x1 = 479;
    if (y0 < 0)
        y0 = 0;
    if (y1 >= 240)
        y1 = 239;
    mem_w32(p, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(p + 4, 0);
    p += 8;
    if (y0 < y1) {
        u32 xl = (((u32)x1 << 2) & 0xFFF) << 12;
        u32 xh = (((u32)x0 << 2) & 0xFFF) << 12;
        do {
            s32 ye = y0 + 4;
            if (y1 < ye)
                ye = y1;
            mem_w32(p, xl | ((((u32)ye << 2) & 0xFFF) | 0xE4000000));  // G_TEXRECT lrx, lry
            mem_w32(p + 4, xh | (((u32)y0 << 2) & 0xFFF));              // tile 0, ulx, uly
            mem_w32(p + 8, 0xE1000000);                                 // G_RDPHALF_1: s, t = 0
            mem_w32(p + 12, 0);
            mem_w32(p + 16, 0xF1000000);                                // G_RDPHALF_2
            mem_w32(p + 20, 0x04000400);                                // dsdx, dtdy = 1.0
            p += 24;
            y0 += 4;
        } while (y0 < y1);
    }
    mem_w32(p, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(p + 4, 0);
    p += 8;
    *dl = p;
}

// N64 0x800DDFA4: fills the whole screen (0, 0)-(479, 239) with colour (r, g, b, a): G_RDPPIPESYNC, G_SETCOMBINE
// 0xFCFFFFFF 0xFFFDF6FB (primitive colour and alpha in both cycles), G_SETPRIMCOLOR r g b a (r, g, b, a & 0xFF),
// then dl_fill_rect_strips.
void dl_screen_fill(u32 *dl, s32 r, s32 g, s32 b, s32 a) {
    u32 p = *dl;
    mem_w32(p, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(p + 4, 0);
    mem_w32(p + 8, 0xFCFFFFFF);  // G_SETCOMBINE: PRIMITIVE, PRIMITIVE
    mem_w32(p + 12, 0xFFFDF6FB);
    mem_w32(p + 16, 0xFA000000);  // G_SETPRIMCOLOR
    u32 rgb = ((u32)r << 24) | (((u32)g & 0xFF) << 16) | (((u32)b & 0xFF) << 8);
    mem_w32(p + 20, rgb | ((u32)a & 0xFF));
    p += 24;
    dl_fill_rect_strips(&p, 0, 0, 479, 239);
    *dl = p;
}

// N64 0x800DE058: letterbox bars: primitive colour black with alpha v & 0xFF, style v / 256 (signed) picks a pair of
// 0x800F3994 {top bar's bottom row, bottom bar's top row}: 0 (40, 170), 1 (48, 170), 2 (40, 200). Bars (0, 0)-(479,
// top) and (0, bottom)-(479, 239).
void dl_letterbox(u32 *dl, s32 v) {
    u32 p = *dl;
    mem_w32(p, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(p + 4, 0);
    mem_w32(p + 8, 0xFCFFFFFF);  // G_SETCOMBINE: PRIMITIVE, PRIMITIVE
    mem_w32(p + 12, 0xFFFDF6FB);
    mem_w32(p + 16, 0xFA000000);  // G_SETPRIMCOLOR 0 0 0 alpha
    mem_w32(p + 20, (u32)v & 0xFF);
    p += 24;
    u32 pair = A_LETTERBOX + (u32)((v / 256) * 2);
    dl_fill_rect_strips(&p, 0, 0, 479, mem_u8(pair));
    dl_fill_rect_strips(&p, 0, mem_u8(pair + 1), 479, 239);
    *dl = p;
}

// N64 0x800DE14C: a full-screen fade of level v: v >= 0 white at alpha v; -255..-1 black at alpha -v; below -255
// opaque grey -v - 256 (-256 black up to -511 white).
void dl_screen_fade(u32 *dl, s32 v) {
    u32 p = *dl;
    if (v < -255) {
        s32 c = -v - 256;
        dl_screen_fill(&p, c, c, c, 255);
    } else if (v >= 0) {
        dl_screen_fill(&p, 255, 255, 255, v);
    } else {
        dl_screen_fill(&p, 0, 0, 0, -v);
    }
    *dl = p;
}

// N64 0x800DE1E0: draws the background image *0x8010651C over the whole screen. G_DL to the set-up list at
// physical 0x000F36C8, point filtering, no TLUT, combiner 0xFC119623 0xFF2FFFFF; `opaque`: render mode 0x00442048
// and primitive colour grey level *0x800F295F with alpha 255, else render mode 0x004041C8 and white with alpha
// *0x800F295F. Inset *0x800F2958 == 0: no perspective correction and a 480x240 blit (0x800DACD8); else perspective
// on and a scaled blit inset by that many pixels on each side (0x800DB9E8). Then bilinear filtering, G_DL
// 0x800F3840 and G_ENDDL.
void dl_background_image(u32 *dl, s32 opaque) {
    u32 t = *dl;
    mem_w32(t, 0xDE000000);  // G_DL (push)
    mem_w32(t + 4, A_DL_BG_SETUP);
    mem_w32(t + 8, 0xE3001201);  // G_SETOTHERMODE_H TEXTFILT = G_TF_POINT
    mem_w32(t + 12, 0);
    mem_w32(t + 16, 0xE3001001);  // G_SETOTHERMODE_H TEXTLUT = G_TT_NONE
    mem_w32(t + 20, 0);
    mem_w32(t + 24, 0xFC119623);  // G_SETCOMBINE
    mem_w32(t + 28, 0xFF2FFFFF);
    if (opaque) {
        u32 c = mem_u8(A_BG_LEVEL);
        mem_w32(t + 32, 0xE200001C);  // G_SETOTHERMODE_L render mode
        mem_w32(t + 36, 0x00442048);
        mem_w32(t + 40, 0xFA000000);  // G_SETPRIMCOLOR c c c 255
        mem_w32(t + 44, (c << 24) | (c << 16) | (c << 8) | 0xFF);
    } else {
        u32 c = mem_u8(A_BG_LEVEL);
        mem_w32(t + 32, 0xE200001C);  // G_SETOTHERMODE_L render mode
        mem_w32(t + 36, 0x004041C8);
        mem_w32(t + 40, 0xFA000000);  // G_SETPRIMCOLOR 255 255 255 c
        mem_w32(t + 44, c | 0xFFFFFF00);
    }
    u32 p = t + 48;
    s32 inset = (s32)mem_u32(A_BG_INSET);
    if (inset == 0) {
        mem_w32(p, 0xE3000C00);  // G_SETOTHERMODE_H TEXTPERSP = G_TP_NONE
        mem_w32(p + 4, 0);
        p += 8;
        ovla_800DACD8(&p, mem_u32(A_BG_IMAGE), 2, 0, 0, 480, 240, 480, 240);
    } else {
        mem_w32(p, 0xE3000C00);  // G_SETOTHERMODE_H TEXTPERSP = G_TP_PERSP
        mem_w32(p + 4, 0x00080000);
        p += 8;
        ovla_800DB9E8(&p, mem_u32(A_BG_IMAGE), 2, inset, inset, 480, 240, 480 - inset * 2, 240 - inset * 2, 480);
    }
    mem_w32(p, 0xE3001201);  // G_SETOTHERMODE_H TEXTFILT = G_TF_BILERP
    mem_w32(p + 4, 0x2000);
    mem_w32(p + 8, 0xDE000000);  // G_DL (push)
    mem_w32(p + 12, A_DL_BG_DONE);
    mem_w32(p + 16, 0xDF000000);  // G_ENDDL
    mem_w32(p + 20, 0);
    *dl = p + 24;
}

// N64 0x800DE424: a full-screen tint from the s16 triple at `rgb`: each channel under 128 (signed) is 0, else
// (c & 0x7F) * 2 and the alpha becomes 255. Drawn (dl_screen_fill) only when some channel came out nonzero. a1 is
// not read (overwritten as the loop counter).
void dl_screen_tint(u32 *dl, s32 unused_a1, u32 rgb) {
    (void)unused_a1;
    u32 p = *dl;
    s16 c[3];
    s32 alpha = 0;
    for (s32 i = 0; i < 3; i++, rgb += 2) {
        s16 v = mem_s16(rgb);
        if (v < 128) {
            c[i] = 0;
        } else {
            c[i] = (s16)((v & 0x7F) << 1);
            alpha = 255;
        }
    }
    if (c[0] != 0 || c[1] != 0 || c[2] != 0)
        dl_screen_fill(&p, c[0], c[1], c[2], alpha);
    *dl = p;
}

}  // namespace nm
