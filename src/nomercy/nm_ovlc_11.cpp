// ovl_c (the menus) 0x8011290C-0x80113A30: menu strings cached in the text pool (text_buf_get(key, kind): a buffer
// whose byte 0 is still 0xFF is new and gets filled once), most of them left over from the Japanese release (their
// literals are Shift-JIS and the text ids they copy are empty in the English table); a right-aligned number
// formatter; the six 64-byte menu text lines at 0x80156770 (text pages and a grid of years); and the three menu
// backdrop nodes. Static port from the asm (ovl_c IDA build), not yet run against a recording.
#include "nm_ovlc_11.h"
#include "nm_strings.h"             // str_copy, string_get
#include "nm_main_text.h"           // text_buf_get, text_put_gap, text_measure
#include "nm_main_text_objects.h"   // number_format, text_extent
#include "nm_main_boot.h"           // node_init, node_attach_display, draw_list_add_unique
#include "nm_ovla_04.h"             // text_id_string, text_id_copy
#include "nm_ovla_05.h"             // res_acquire

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_TIME_LIMIT_OPT = 0x8009FE6C,  // s8: time limit option (index into 0x80148D9C here)
    A_CATEGORY       = 0x800A957C,  // u32: match category word (match_rules.md; 0x2 tag)
    A_TITLE          = 0x800AA084,  // s32: the title at stake (-1 none)
    // ovl_a data / bss (loaded beside ovl_c)
    A_BG_VTX         = 0x800F3688,  // ovl_a: the 4 quad vertices (nm_ovla_02: G_VTX source of the quad DL)
    A_BG_SETUP_DL    = 0x800F36C8,  // ovl_a: the background set-up display list (nm_ovla_04 A_DL_BG_SETUP)
    A_NODE_C         = 0x80105820,  // ovl_a bss: backdrop node 2 (kind 3)
    A_NODE_A         = 0x80105A38,  // ovl_a bss: backdrop node 1 (kind 0), returned by menu_backdrop_nodes_create
    A_NODE_E         = 0x80106530,  // ovl_a bss: backdrop node 3 (kind 5)
    // ovl_c data
    A_EMPTY          = 0x801488B8,  // "" (a zero byte)
    A_PAGE_IDS       = 0x80148804,  // u16[7][6] text ids of the menu text pages (0 = blank line); pages 2-6 used:
                                    //   2: 0xF689-0xF68E, 3: 0xF371 0xF372, 4: 0xF373-0xF377, 5: 0xF378 0xF379 - 0xF37A
                                    //   0xF37B, 6: 0xF37C-0xF37F - 0xF380 (0 / 1: 0xF35F-0xF36A, not reached here)
    A_DASHES         = 0x80148B80,  // "--"
    A_AND_PREFIX     = 0x80148B84,  // "#4" SJIS 0x8195 (fullwidth '&') "#4": a 4-pixel gap each side
    A_WITH_PREFIX    = 0x80148B8C,  // "#4W/"
    A_MATCH_KINDS    = 0x80148B94,  // u16 text ids by match kind: 0xF0F0 Single Match, 0xF0F1 Tag Match, 0xF0F6 Royal
                                    //   Rumble, 0xF0F2 Triple Threat, 0xF0F3 Handicap, ... 0xF101 Ironman Handi
    A_TITLE_NAMES    = 0x80148BB8,  // u16[7] by title: 0xF10A World Heavyweight Championship ... 0xF110 Women's
    A_TITLE_FINALS   = 0x80148BC8,  // u16[7] by title: 0xF111 World Heavyweight Championship Finals ... 0xF117
    A_TIME_LIMIT_IDS = 0x80148D9C,  // u16 text ids by time limit option: 0xF629, 0xF61D-0xF623
    A_ZERO_STR       = 0x8014A3E0,  // "0"
    A_LINES_KEY      = 0x8014A3E4,  // u32: the key the lines at 0x80156770 were built for (-1 at load):
                                    //   page << 8 | n (menu_lines_build), n + 0x700 (year_grid_build)
    A_SJ_AND         = 0x80154A50,  // SJIS 0x8195 fullwidth '&'
    A_SJ_KUMI        = 0x80154A54,  // SJIS 0x9167 "kumi" (team / pair)
    A_SJ_SHO         = 0x80154A58,  // SJIS 0x8F89 "sho" (first)
    A_SJ_DAI         = 0x80154A5C,  // SJIS 0x91E6 "dai" (ordinal prefix)
    A_SJ_DAI_GEN     = 0x80154A60,  // SJIS 0x91E3 "dai" (generation)
    A_SJ_TEAM_TH     = 0x80154A64,  // SJIS "chi-mu me" ("-th team")
    A_SJ_PERSON_TH   = 0x80154A70,  // SJIS "nin me" ("-th person")
    A_SFX_ST         = 0x80154A78,  // "st"
    A_SFX_ND         = 0x80154A7C,  // "nd"
    A_SFX_RD         = 0x80154A80,  // "rd"
    A_SFX_TH         = 0x80154A84,  // "th"
    A_80155660       = 0x80155660,  // u32: read by ovlc_80155660_get (meaning not known; 0 in the image)
    A_LINES          = 0x80156770,  // 6 x 64 bytes: menu text lines
    A_LINES_ROW2_16  = 0x80156800,  // = A_LINES + 2 x 64 + 16
    // Stand-ins for the original's stack buffers (sp+16 of each function); not overlapping the other stand-ins
    A_STK_PROFILE_NUM = 0x807FD800, // profile_line_format's 16-byte number string
    A_STK_ALIGN_NUM  = 0x807FD840,  // number_right_align's 16-byte number string
    A_STK_TEXT_REC   = 0x807FD880,  // text_string_width's 32-byte text record (only +0 string set; +16 width read)
};

// The common shape of the cached-string getters: 0 from text_buf_get (a zero key or a full pool) gives `fallback`;
// a buffer whose byte 0 is 0xFF has just been claimed and the caller fills it. Returns the buffer or `fallback`.
inline bool buf_is_new(u32 buf) { return mem_u8(buf) == 255; }

} // namespace

// N64 0x8011290C: empty (IDA nullsub_15).
void ovlc_empty_8011290C() {}

// N64 0x80112920: a tag team's name: name_a, then when name_b is a non-empty string, SJIS '&' + name_b + "kumi"
// (team), and a terminator. Returns the terminator. (team_name_text never passes name_b = 0.)
u32 team_name_format(u32 out, u32 name_a, u32 name_b) {
    out = str_copy(out, name_a);
    if (name_b == 0 || mem_u8(name_b) == 0) {
        mem_w8(out, 0);
        return out;
    }
    out = str_copy(out, A_SJ_AND);
    out = str_copy(out, name_b);
    out = str_copy(out, A_SJ_KUMI);
    mem_w8(out, 0);
    return out;
}

// N64 0x8011298C: the cached team name of (name_a, name_b) (keyed by the two string addresses); "" when name_a is
// empty, name_b is 0 or the pool is full.
u32 team_name_text(u32 name_a, u32 name_b) {
    if (mem_u8(name_a) == 0)
        return A_EMPTY;
    u32 buf = text_buf_get(name_a, name_b);
    if (buf == 0)
        return A_EMPTY;
    if (buf_is_new(buf))
        team_name_format(buf, name_a, name_b);
    return buf;
}

// N64 0x80112A0C: "#4W/" (a 4-pixel gap, "W/" = with) + name, terminated. Returns the terminator.
u32 with_name_format(u32 out, u32 name) {
    out = str_copy(out, A_WITH_PREFIX);
    out = str_copy(out, name);
    mem_w8(out, 0);
    return out;
}

// N64 0x80112A4C: the cached "#4W/" + name (kind 6, keyed by the string address); "" for an empty name or a full
// pool.
u32 with_name_text(u32 name) {
    if (mem_u8(name) == 0)
        return A_EMPTY;
    u32 buf = text_buf_get(name, 6);
    if (buf == 0)
        return A_EMPTY;
    if (buf_is_new(buf))
        with_name_format(buf, name);
    return buf;
}

// N64 0x80112ABC: "#4" SJIS '&' "#4" + name, terminated. Returns the terminator.
u32 and_name_format(u32 out, u32 name) {
    out = str_copy(out, A_AND_PREFIX);
    out = str_copy(out, name);
    mem_w8(out, 0);
    return out;
}

// N64 0x80112AFC: the cached " & " + name (kind 26, keyed by the string address; no empty-string test, unlike
// with_name_text); "" for name 0 or a full pool.
u32 and_name_text(u32 name) {
    u32 buf = text_buf_get(name, 26);
    if (buf == 0)
        return A_EMPTY;
    if (buf_is_new(buf))
        and_name_format(buf, name);
    return buf;
}

// N64 0x80112B60: a packed count as "A" or "A(B)": A = v & 0x3F; when bits 10-14 are non-zero, "(" B ")" with
// B = bits 12-17 (the test and the printed field overlap but differ, as in the asm). Terminated; returns the
// terminator.
u32 count_pair_format(u32 out, u32 v) {
    u32 p = number_format(out, (s32)(v & 0x3F), 0);
    if ((v >> 10) & 0x1F) {
        mem_w8(p, '(');
        p = number_format(p + 1, (s32)((v >> 12) & 0x3F), 0);
        mem_w8(p, ')');
        p++;
    }
    mem_w8(p, 0);
    return p;
}

// N64 0x80112BD0: the cached count_pair_format of v (kind 7); "0" for v = 0 or a full pool.
u32 count_pair_text(u32 v) {
    u32 buf = text_buf_get(v, 7);
    if (buf == 0)
        return A_ZERO_STR;
    if (buf_is_new(buf))
        count_pair_format(buf, v);
    return buf;
}

// N64 0x80112C34: "" for n < 240 (signed), else the string of text id n + 0xF0BF (0xF1AF and up).
u32 text_index_string(s32 n) {
    if (n < 240)
        return A_EMPTY;
    return text_id_string((u32)(n + 0xF0BF));
}

// N64 0x80112C6C: a line of numbers from a record of five s16 (one 10-byte entry of the 102-wrestler block
// 0x800F612C, which wrestler_order_alloc hands to an empty function, so nothing fills it in this build). Each
// field is right-aligned in a field of `w` pixels (a text_put_gap of w - its text_extent width when narrower),
// followed by its unit text: with_first: +6 (w 30, text 0xF1AA), then always +0 (20, 0xF1AB), +2 (20, 0xF1AC),
// +4 (20, 0xF1AD); with_first again: text 0xF1AE (an ideographic space) then +8 in tenths (number flags 0x80, w 52,
// no unit). The unit texts 0xF1AA-0xF1AD are empty in the English table (Japanese units, perhaps year / month / day,
// a guess). Returns the end of the text (str_copy / text_id_copy's terminator).
u32 profile_line_format(u32 out, u32 rec, s32 with_first) {
    s32 i, end;
    if (with_first != 0) {
        i = 0;
        end = 5;
    } else {
        i = 1;
        end = 4;
    }
    for (; i < end; i++) {
        s32 value;
        u32 unit;
        s32 width;
        switch (i) {
        case 1:  value = mem_s16(rec + 0); unit = 0xF1AB; width = 20; break;
        case 2:  value = mem_s16(rec + 2); unit = 0xF1AC; width = 20; break;
        case 3:  value = mem_s16(rec + 4); unit = 0xF1AD; width = 20; break;
        case 4:
            out = text_id_copy(out, 0xF1AE);
            value = mem_s16(rec + 8);
            unit = 0;
            width = 52;
            break;
        default: value = mem_s16(rec + 6); unit = 0xF1AA; width = 30; break;
        }
        number_format(A_STK_PROFILE_NUM, value, unit == 0 ? 0x80 : 0);
        s32 w = (s32)(text_extent(A_STK_PROFILE_NUM, 0, 256) & 0xFFFF);
        if (w < width)
            out = text_put_gap(out, width - w);
        out = str_copy(out, A_STK_PROFILE_NUM);
        if (unit != 0)
            out = text_id_copy(out, unit);
    }
    return out;
}

// N64 0x80112DD8: the cached profile_line_format (kind 14), keyed by +0 + 100 * +2 + 10000 * +4 + 1000000 *
// (with_first + 1): +6 and +8 are not in the key, so a change to them alone is not redrawn. "" on a full pool.
u32 profile_line_text(u32 rec, s32 with_first) {
    u32 key = (u32)((s32)mem_s16(rec + 0) + (s32)mem_s16(rec + 2) * 100 + (s32)mem_s16(rec + 4) * 10000 +
                    (with_first + 1) * 1000000);
    u32 buf = text_buf_get(key, 14);
    if (buf == 0)
        return A_EMPTY;
    if (buf_is_new(buf))
        profile_line_format(buf, rec, with_first);
    return buf;
}

// N64 0x80112EB4: a title lineage in Japanese: n = 1 "sho-dai" (first generation), else "dai" n "dai" (the n-th).
// Returns the terminator of the last str_copy.
u32 title_lineage_format(u32 out, s32 n) {
    u32 p;
    if (n == 1) {
        p = str_copy(out, A_SJ_SHO);
    } else {
        p = str_copy(out, A_SJ_DAI);
        p = number_format(p, n, 0);
    }
    return str_copy(p, A_SJ_DAI_GEN);
}

// N64 0x80112F1C: the cached title lineage of n (kind 16, key n | 0x10000): "" for 0, "--" for n >= 100 (signed).
u32 title_lineage_text(s32 n) {
    if (n == 0)
        return A_EMPTY;
    if (n >= 100)
        return A_DASHES;
    u32 buf = text_buf_get((u32)n | 0x10000, 16);
    if (buf == 0)
        return A_EMPTY;
    if (buf_is_new(buf))
        title_lineage_format(buf, n);
    return buf;
}

// N64 0x80112FA0: a letter + number code: v / 256 (signed, truncating) as a letter ('@' + it, 1 = 'A') when
// non-zero, then v & 0xFF as a number when non-zero (number_format writes the terminator; with no number nothing is
// terminated, the pool buffer being zeroed). Returns the end.
u32 letter_number_format(u32 out, s32 v) {
    s32 hi = v / 256;
    if (hi != 0) {
        mem_w8(out, (u8)(hi + 64));
        out++;
    }
    s32 lo = v & 0xFF;
    if (lo != 0)
        out = number_format(out, lo, 0);
    return out;
}

// N64 0x80112FF4: the cached letter_number_format of v (kind 24, key v | 0x10000); "" for 0 or a full pool.
u32 letter_number_text(s32 v) {
    if (v == 0)
        return A_EMPTY;
    u32 buf = text_buf_get((u32)v | 0x10000, 24);
    if (buf == 0)
        return A_EMPTY;
    if (buf_is_new(buf))
        letter_number_format(buf, v);
    return buf;
}

// N64 0x80113064: (v & 0xFF) + 1 then, in Japanese, "-th team" when the match category (0x800A957C) has the tag bit
// 0x2, else "-th person" (an entrant's order). Returns the terminator.
u32 entry_order_format(u32 out, u32 v) {
    u32 p = number_format(out, (s32)((v & 0xFF) + 1), 0);
    return str_copy(p, (mem_u32(A_CATEGORY) & 0x2) ? A_SJ_TEAM_TH : A_SJ_PERSON_TH);
}

// N64 0x801130B8: the cached entry_order_format of v (kind 18, key v | 0x10000); "" on a full pool. The category is
// not in the key.
u32 entry_order_text(u32 v) {
    u32 buf = text_buf_get(v | 0x10000, 18);
    if (buf == 0)
        return A_EMPTY;
    if (buf_is_new(buf))
        entry_order_format(buf, v);
    return buf;
}

// N64 0x80113124: (v & 0xFF) + 1 as an English ordinal: "1st", "2nd", "3rd", any other "th" (so 21 is "21th").
// Returns the terminator.
u32 ordinal_format(u32 out, u32 v) {
    s32 n = (s32)(v & 0xFF) + 1;
    u32 p = number_format(out, n, 0);
    u32 sfx;
    switch (n) {
    case 1: sfx = A_SFX_ST; break;
    case 2: sfx = A_SFX_ND; break;
    case 3: sfx = A_SFX_RD; break;
    default: sfx = A_SFX_TH; break;
    }
    return str_copy(p, sfx);
}

// N64 0x801131CC: the cached ordinal of v (kind 22, key v | 0x10000); "" on a full pool. Called with the Pay Per
// View card's current match (0x800A5710) by 0x801196E8.
u32 ordinal_text(u32 v) {
    u32 buf = text_buf_get(v | 0x10000, 22);
    if (buf == 0)
        return A_EMPTY;
    if (buf_is_new(buf))
        ordinal_format(buf, v);
    return buf;
}

// N64 0x80113238: a match kind's title line by v & 0xF00: 0x100 / 0x200 / 0x300: text 0xF0D7 when v & 0xFF is 0xFF,
// else (0x300 only) text 0xF123; then 0x200 adds text 0xF124 (all three empty in English). 0x400: the name of the
// title at stake (0x80148BB8[0x800AA084], "... Championship"). Others: nothing. Terminated; returns the terminator.
u32 match_kind_title_format(u32 out, u32 v) {
    u32 kind = v & 0xF00;
    if (kind == 1024) {
        out = text_id_copy(out, mem_u16(A_TITLE_NAMES + (u32)(mem_s32(A_TITLE) * 2)));
        mem_w8(out, 0);
        return out;
    }
    if (kind != 256 && kind != 512 && kind != 768) {
        mem_w8(out, 0);
        return out;
    }
    if ((v & 0xFF) == 255)
        out = text_id_copy(out, 0xF0D7);
    else if (kind == 768)
        out = text_id_copy(out, 0xF123);
    if (kind == 512)
        out = text_id_copy(out, 0xF124);
    mem_w8(out, 0);
    return out;
}

// N64 0x80113314: a match kind's name string: v & 0xF00 = 0x200: "<title at stake> Championship Finals"
// (0x80148BC8); 0x400: "<title> Championship" (0x80148BB8); otherwise 0x80148B94[v] (the whole of v as the index:
// 0 Single Match, 1 Tag Match, 2 Royal Rumble, 3 Triple Threat, ...).
u32 match_kind_string(u32 v) {
    u32 kind = v & 0xF00;
    u32 id;
    if (kind == 512)
        id = mem_u16(A_TITLE_FINALS + (u32)(mem_s32(A_TITLE) * 2));
    else if (kind == 1024)
        id = mem_u16(A_TITLE_NAMES + (u32)(mem_s32(A_TITLE) * 2));
    else
        id = mem_u16(A_MATCH_KINDS + (v << 1));
    return text_id_string(id);
}

// N64 0x80113394: "<" + the time limit option's text (0x80148D9C[s8 0x8009FE6C]) + text 0xF653 + ">", terminated.
// Returns the terminator.
u32 time_limit_tag_format(u32 out) {
    mem_w8(out, '<');
    u32 p = text_id_copy(out + 1, mem_u16(A_TIME_LIMIT_IDS + (u32)(mem_s8(A_TIME_LIMIT_OPT) * 2)));
    p = text_id_copy(p, 0xF653);
    mem_w8(p, '>');
    p++;
    mem_w8(p, 0);
    return p;
}

// N64 0x801133F4: the cached time-limit tag (kind 21, key 0x10000; built once, so a later change of the option is
// not shown until the buffer is freed); "" while file 58 is not loaded (res_acquire(58, 0), which also keeps it
// for this frame) or on a full pool.
u32 time_limit_tag_text() {
    if (res_acquire(58, 0) == 0)
        return A_EMPTY;
    u32 buf = text_buf_get(0x10000, 21);
    if (buf == 0)
        return A_EMPTY;
    if (buf_is_new(buf))
        time_limit_tag_format(buf);
    return buf;
}

// N64 0x8011345C: copies a wrestler's name (string_get(id, 0)) where id is read from three digit characters at
// `code` as hex nibbles ((c0 - '0') << 8 + (c1 - '0') << 4 + c2 - '0'). No terminator is written; returns the end.
u32 wrestler_code_name_copy(u32 out, u32 code) {
    s32 c0 = mem_u8(code + 0);
    s32 c1 = mem_u8(code + 1);
    s32 c2 = mem_u8(code + 2);
    s32 id = ((c0 - 48) << 8) + ((c1 - 48) << 4) - 48 + c2;
    u32 s = string_get(id, 0);
    for (;;) {
        u8 c = mem_u8(s);
        if (c == 0)
            break;
        s++;
        mem_w8(out, c);
        out++;
    }
    return out;
}

// N64 0x801134C8: the cached two-byte string at p (kind 11, key p[0] << 8 | p[1]): a copy of the two bytes and a
// terminator. "" for p = 0 or a full pool.
u32 two_char_text(u32 p) {
    if (p == 0)
        return A_EMPTY;
    u32 buf = text_buf_get(((u32)mem_u8(p) << 8) | mem_u8(p + 1), 11);
    if (buf == 0)
        return A_EMPTY;
    if (buf_is_new(buf)) {
        mem_w8(buf + 0, mem_u8(p));
        u8 b1 = mem_u8(p + 1);
        mem_w8(buf + 2, 0);
        mem_w8(buf + 1, b1);
    }
    return buf;
}

// N64 0x80113540: the pixel width of a string: text_measure on a stack text record holding only the string (+0),
// flags 0; returns its width (+16, s16).
s32 text_string_width(u32 str) {
    mem_w32(A_STK_TEXT_REC + 0, str);
    text_measure(A_STK_TEXT_REC, 0);
    return mem_s16(A_STK_TEXT_REC + 16);
}

// N64 0x80113568: returns the word at 0x80155660 (meaning not known).
u32 ovlc_80155660_get() {
    return mem_u32(A_80155660);
}

// N64 0x80113574: returns 0 (called by 0x8013F8C4).
s32 ovlc_zero_80113574() {
    return 0;
}

// N64 0x8011357C: returns 0 (called by 0x8013E3CC).
s32 ovlc_zero_8011357C() {
    return 0;
}

// N64 0x80113584: the menu text lines 0x80156770 (6 x 64 bytes).
u32 menu_lines_buf() {
    return A_LINES;
}

// N64 0x80113590: writes `value` right-aligned in `width` pixels: builds the number in a 16-byte stack buffer (sign
// > 0: a leading '+' for 2, '-' for any other, and number flags 0xC0 (the unit-suffix mode of number_format); sign
// < 0: the sign is a string address appended after the number), then a text_put_gap of width - its text_extent
// (count `count`) width, then the number. Returns the terminator.
u32 number_right_align(u32 out, s32 value, s32 sign, s32 count, s32 width) {
    u32 p = A_STK_ALIGN_NUM;
    u32 flags = 0;
    if (sign > 0) {
        mem_w8(A_STK_ALIGN_NUM, sign == 2 ? '+' : '-');
        p = A_STK_ALIGN_NUM + 1;
        flags = 192;
    }
    u32 end = number_format(p, value, flags);
    if (sign < 0)
        str_copy(end, (u32)sign);
    u32 w = text_extent(A_STK_ALIGN_NUM, 0, count) & 0xFFFF;
    out = text_put_gap(out, (s32)((u32)width - w));
    return str_copy(out, A_STK_ALIGN_NUM);
}

// N64 0x80113644: a 6 x 5 grid of years from 1950 + 5n into the menu lines (each line five years, each right-aligned
// in 44 pixels, count 4), rebuilt only when the key 0x8014A3E4 is not n + 0x700. Returns the lines 0x80156770.
// The first argument is not read.
u32 year_grid_build(u32 unused, s32 n) {
    (void)unused;
    if (mem_u32(A_LINES_KEY) != (u32)(n + 1792)) {
        mem_w32(A_LINES_KEY, (u32)(n + 1792));
        s32 year = n * 5 + 1950;
        for (s32 row = 0; row < 6; row++) {
            u32 p = A_LINES + ((u32)row << 6);
            for (s32 col = 0; col < 5; col++) {
                p = number_right_align(p, year, 0, 4, 44);
                year++;
            }
            mem_w8(p, 0);
        }
    }
    return A_LINES;
}

// N64 0x80113700: menu text page `page` into the six menu lines (text ids 0x80148804 + 12 page; id 0 a blank line),
// rebuilt only when the key 0x8014A3E4 is not page << 8 | n. A text whose string is still empty (not loaded) stops
// the build and returns 0 with the key unchanged (lines before it are already written). Page 4 then cuts line 2 at
// character 16 + 4n. Returns the lines 0x80156770.
u32 menu_lines_build(s32 page, s32 n) {
    u32 key = (u32)(n + (page << 8));
    if (mem_u32(A_LINES_KEY) == key)
        return A_LINES;
    u32 dst = A_LINES;
    u32 off = 0;
    u32 ids = A_PAGE_IDS + (u32)(page * 12);
    for (s32 i = 0; i < 6; i++) {
        u32 id = mem_u16(ids);
        if (id == 0) {
            mem_w8(A_LINES + off, 0);
            dst += 64;
        } else {
            u32 s = text_id_string(id);
            if (mem_u8(s) == 0)
                return 0;
            str_copy(dst, s);
            dst += 64;
        }
        off += 64;
        ids += 2;
    }
    if (page == 4)
        mem_w8(A_LINES_ROW2_16 + (u32)(n << 2), 0);
    mem_w32(A_LINES_KEY, (u32)(n + (page << 8)));
    return A_LINES;
}

// N64 0x80113814: the menu lines for code c & 0xFF (jump table 0x80154A88 on c - 64): '@' the year grid of n; 'D'
// page 3, 'E' page 4, 'H' page 6, 'I' page 5, anything else page 2 (each of n).
u32 menu_lines_for(u32 c, s32 n) {
    c &= 0xFF;
    s32 page;
    switch (c - 64) {
    case 0: return year_grid_build(c, n);
    case 4: page = 3; break;
    case 5: page = 4; break;
    case 8: page = 6; break;
    case 9: page = 5; break;
    default: page = 2; break;
    }
    return menu_lines_build(page, n);
}

// N64 0x8011388C: makes the three menu backdrop nodes, siblings under `parent`: 0x80105A38 (kind 0) -> 0x80105820
// (kind 3) -> 0x80106530 (kind 5) -> `next`. Each is node_init'ed at the origin, given parent (+0), next sibling
// (+8), the ovl_a quad vertices 0x800F3688 (+12) and set-up display list 0x800F36C8 (+16), a display record at layer
// 1 added to the draw list, and its record's +36 set to 16384.0 (the first two) or -16384.0 (the third; a depth or
// sort key, guess). Returns the first node (menu_screens_init stores it as the root's first child).
u32 menu_backdrop_nodes_create(u32 parent, u32 next) {
    node_init(A_NODE_A, 0, 0.0f, 0.0f, 0.0f);
    mem_w32(A_NODE_A + 8, A_NODE_C);
    mem_w32(A_NODE_A + 0, parent);
    mem_w32(A_NODE_A + 12, A_BG_VTX);
    mem_w32(A_NODE_A + 16, A_BG_SETUP_DL);
    node_attach_display(A_NODE_A, 1);
    draw_list_add_unique(A_NODE_A);
    mem_wf32(mem_u32(A_NODE_A + 20) + 36, 16384.0f);

    node_init(A_NODE_C, 3, 0.0f, 0.0f, 0.0f);
    mem_w32(A_NODE_C + 8, A_NODE_E);
    mem_w32(A_NODE_C + 0, parent);
    mem_w32(A_NODE_C + 12, A_BG_VTX);
    mem_w32(A_NODE_C + 16, A_BG_SETUP_DL);
    node_attach_display(A_NODE_C, 1);
    draw_list_add_unique(A_NODE_C);
    mem_wf32(mem_u32(A_NODE_C + 20) + 36, 16384.0f);

    node_init(A_NODE_E, 5, 0.0f, 0.0f, 0.0f);
    mem_w32(A_NODE_E + 8, next);
    mem_w32(A_NODE_E + 0, parent);
    mem_w32(A_NODE_E + 12, A_BG_VTX);
    mem_w32(A_NODE_E + 16, A_BG_SETUP_DL);
    node_attach_display(A_NODE_E, 1);
    draw_list_add_unique(A_NODE_E);
    mem_wf32(mem_u32(A_NODE_E + 20) + 36, -16384.0f);
    return A_NODE_A;
}

} // namespace nm
