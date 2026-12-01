// ovl_a 0x800EF478-0x800F0748 (shared menu / mode code, first overlay slot): the attract-mode demo match set-up
// (picked by the ovl_c menu loop after 900 idle frames), the message box the menus and story mode draw (text lookup,
// speech-bubble frame, typewriter text, choice list with a cursor), a 6-byte keyframe stepper and a 60-frame image
// loop. Static port from the asm (ovl_c IDA build), not yet run against a recording.
#include "nm_ovla_20.h"
#include "nm_libultra.h"
#include "nm_main_text.h"
#include "nm_main_text_objects.h"
#include "nm_ovla_02.h"
#include "nm_ovla_04.h"
#include "nm_ovla_05.h"
#include "nm_ovla_06.h"
#include "nm_ovla_07.h"
#include "nm_ovla_08.h"
#include "nm_ovla_16.h"
#include "nm_ovla_19.h"

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_RUMBLE_TOTAL = 0x800457AC,  // s32: Royal Rumble entrants in all (nm_frame copies it to 0x80159210)
    A_ED24 = 0x8009ED24,          // u8[4]: per-side bytes (ovlc_8012E670 sets them to entrants / 4 or 0); cleared for the rumble
    A_MATCH_TRACK = 0x800A10F0,   // u8: the match's music track (read by the match, nm_match.cpp)
    A_MATCH_ARENA = 0x800A10F1,   // u8: the match's arena (read by the match, nm_match.cpp)
    A_SLOT_BANK = 0x800A9358,     // u8[]: per roster slot, the attire / bank byte (w->run_in_e8 in the match)
    A_CATEGORY = 0x800A957C,      // u32: match category word (match_rules.md: 0x01 single, 0x02 tag, 0x200 rumble ...)
    A_ENTRANTS = 0x800A958C,      // s16: wrestlers in the match (36 for the demo rumble)
    A_SLOT_LEVEL = 0x800A98E0,    // u8[]: per roster slot, copied to 0x8009ED10[slot] on entry (3 here; slot_wrestler_set
                                  // also writes 3; read as the CPU level)
    A_SLOT_NAME = 0x800BD4D0,     // u16[]: per roster slot, the wrestler (name id)
    A_ARENA_ID = 0x800BD5A0,      // u8: the arena to build (nm_match.cpp copies it to 0x8016B340)
    // ovl_a data
    A_DEMO_MATCHES = 0x80102998,  // 10-byte demo match records (33): u16 slot words [4] (slot_wrestler_set: id & 0xFFF,
                                  // bank >> 12), u16 +8: bits 0-3 rule preset - 45, bits 8-11 arena variant; u8 +9 bits
                                  // 4-7 arena
    A_DEMO_RANGES = 0x80102AE4,   // u8[10]: first record of each demo kind: 0 3 11 16 17 18 19 27 30 33
    A_RUMBLE_LINEUP = 0x80102AF8, // u16[32]: the demo rumble's entrants 4-35 (id & 0xFFF, bank >> 12)
    A_EMPTY_STR = 0x80102B40,     // "" (first byte 0): the text when no story bank is active
    A_DL_BUBBLE_SETUP = 0x00102E40,  // physical: G_SETCOMBINE, G_VTX 15 from 0x80102D50, Z of each set to 0, G_ENDDL
    A_DL_BUBBLE_DRAW = 0x00102ED0,   // physical: the bubble's quads / triangles over vertices 0-14, G_ENDDL
    A_CURSOR_STR = 0x80103800,    // ">": the choice cursor
    A_TEXT_BANK = 0x80106630,     // s16: story text bank (-1 = none; then msg_text_get returns "")
    A_MSG_STYLE = 0x80106682,     // u16: message box style: 0 bubble at the top, 1 plain at the top, 3 bottom, 4 bottom
                                  // over a dimmed screen, else centred; bit 0x80: a choice list (low nibble = choices)
    A_MSG_TIMER = 0x801066D8,     // s16: message timer: -1 hidden, 0-7 opening, 8-1023 typing (chars + 8), 1024 shown,
                                  // 2048-2056 closing; with style 0x80 the selected choice
    A_MSG_ID = 0x801066E0,        // u16: the message's text id (msg_text_get)
    // Stand-in for the original's stack: demo_match_setup's word list at sp+16 (shuffle_words reads it from RAM).
    A_STK_LIST = 0x807FFC00,
};

// The 28-byte text slot (nm_main_text_objects.cpp), as res_acquire returns it for a text key.
enum : u32 {
    T_STR = 0,      // u32: the string
    T_BITMAP = 4,   // u32: the 4-bit bitmap
    T_PITCH = 12,   // s16: bitmap width in pixels
    T_ROWS = 14,    // s16: bitmap height in rows
    T_INK = 16,     // s16: drawn width
    T_FLAGS = 18,   // u16: the text flags it was made with
    T_LEN = 20,     // u16: string length (characters)
};

// A G_MODIFYVTX G_MWO_POINT_XYSCREEN word: x in the top 14 bits, y in the low 16, both in quarter pixels.
inline u32 xy_screen(s32 x, s32 y) { return ((u32)x << 18) | (((u32)y << 18) >> 16); }

}  // namespace

// N64 0x800EF478: sets up the attract-mode demo match. Called by the ovl_c menu loop (0x8011179C) after 900 idle
// frames with the demo counter 0x800457AA (when it is even) and stores the result back there; the loop then exits
// with -6 (start the match).
// n (n < 18, else 0; a negative n is kept) / 2 picks the demo kind; the kind's records (0x80102AE4[kind] up to
// 0x80102AE4[kind + 1]) are listed and shuffled (shuffle_words) and the first is used. The category word 0x800A957C:
// kind 0 0x42 (ladder, tag), 1 0x01 single, 2 0x11 (cage), 3 0x01 single, 4 0x48 (ladder, handicap), 5 Royal Rumble
// (0x20200, 36 entrants, ovlc_8012E670(0)), 6 0x02 tag, 7 0x04 triple threat, 8 0x08 handicap; other kinds keep it.
// The record's four words go to slots 0-3 (slot_wrestler_set). The rumble also fills slots 4-35 from 0x80102AF8 (CPU
// level byte 3), clears 0x8009ED24-27 and sets the entrant total 0x800457AC. Then the rule preset (+8 low nibble)
// + 45, the match rules (ovlc_80135EE8), the profiles (ovlc_80136CC8(0)), the arena 0x800BD5A0 (+9 >> 4) and its
// variant 0x800A10F1 (champ_arena_variant with +8 bits 8-11), and a random music track 1-6 in 0x800A10F0.
// Returns the clamped n.
s32 demo_match_setup(s32 n) {
    const s32 idx = n & -(s32)(n < 18);  // s4: n < 18 ? n : 0 (slti / subu / and)
    const s32 kind = idx / 2;            // s2
    const u32 range = A_DEMO_RANGES + (u32)kind;
    s32 i = 0;
    if ((s32)mem_u8(range + 1) - (s32)mem_u8(range) > 0) {
        do {
            mem_w32(A_STK_LIST + 4u * (u32)i, (u32)((s32)mem_u8(range) + i));
            i++;
        } while (i < (s32)mem_u8(range + 1) - (s32)mem_u8(range));
    }
    shuffle_words(A_STK_LIST, (s32)mem_u8(range + 1) - (s32)mem_u8(range));
    const u32 rec = A_DEMO_MATCHES + (u32)(mem_s32(A_STK_LIST) * 10);  // s3

    if ((u32)kind < 9) {  // jump table 0x801037D8
        switch (kind) {
        case 0: mem_w32(A_CATEGORY, 66); break;   // 0x42: ladder match, tag style
        case 1: mem_w32(A_CATEGORY, 1); break;    // single
        case 2: mem_w32(A_CATEGORY, 17); break;   // 0x11: cage
        case 3: mem_w32(A_CATEGORY, 1); break;    // single
        case 4: mem_w32(A_CATEGORY, 72); break;   // 0x48: ladder match, handicap style
        case 5:                                   // Royal Rumble, 36 entrants
            mem_w32(A_CATEGORY, 0x00020200);
            mem_w16(A_ENTRANTS, 36);
            ovlc_8012E670(0);  // result (26) unused
            break;
        case 6: mem_w32(A_CATEGORY, 2); break;    // tag
        case 7: mem_w32(A_CATEGORY, 4); break;    // triple threat
        case 8: mem_w32(A_CATEGORY, 8); break;    // handicap
        }
    }

    for (s32 s = 0; s < 4; s++)
        slot_wrestler_set(s, (s32)mem_u16(rec + 2u * (u32)s));

    if (kind == 5) {
        s32 v = 4;
        if (4 < mem_s16(A_ENTRANTS)) {
            u32 src = A_RUMBLE_LINEUP;
            do {
                mem_w16(A_SLOT_NAME + 2u * (u32)v, (u16)(mem_u16(src) & 0xFFF));
                mem_w8(A_SLOT_LEVEL + (u32)v, 3);
                mem_w8(A_SLOT_BANK + (u32)v, (u8)(mem_u16(src) >> 12));
                src += 2;
                v++;
            } while (v < mem_s16(A_ENTRANTS));
        }
        const s32 total = mem_s16(A_ENTRANTS);
        mem_w8(A_ED24 + 3, 0);
        mem_w8(A_ED24 + 2, 0);
        mem_w8(A_ED24 + 1, 0);
        mem_w8(A_ED24 + 0, 0);
        mem_w32(A_RUMBLE_TOTAL, (u32)total);
    }

    rules_preset_load((s32)(mem_u16(rec + 8) & 0xF) + 45);
    ovlc_80135EE8();
    ovlc_80136CC8(0);
    const u8 arena = (u8)(mem_u8(rec + 9) >> 4);
    const s32 sel = (s32)((mem_u16(rec + 8) & 0xF00) >> 8);
    mem_w8(A_ARENA_ID, arena);
    mem_w8(A_MATCH_ARENA, (u8)champ_arena_variant((s32)arena, sel));
    const s32 r = (s32)rng_main();
    mem_w8(A_MATCH_TRACK, (u8)(r % 6 + 1));
    return idx;
}

// N64 0x800EF760: the message text for text id `id`: with a story text bank (0x80106630 >= 0) ovl_b's lookup
// ovlb_8010CC38(id), else the empty string 0x80102B40. The id is passed through in a0 untouched.
u32 msg_text_get(s32 id) {
    if (mem_s16(A_TEXT_BANK) >= 0)
        return ovlb_8010CC38(id);
    return A_EMPTY_STR;
}

// N64 0x800EF798: appends the message box's speech bubble (136 bytes): G_DL to the set-up list 0x00102E40 (combiner
// and the 15 vertices of 0x80102D50), 15 G_MODIFYVTX (0x02, G_MWO_POINT_XYSCREEN 0x18) placing them, and G_DL to the
// draw list 0x00102ED0. b = min(open, 8) is both the opening step and the border width: below 8 the box (x, y, w, h)
// shrinks about its centre to b / 16 of its size. With box l, t, r, bt (quarter-pixel screen coordinates): vertices
// 0-3 the corners, 4-7 the top / bottom edges b outside, 8-11 the left / right edges b outside, 12-14 the tail: a
// triangle under the box's middle, (mid - b, bt), (mid + b, bt), (mid, bt + 2b).
void dl_msg_bubble(u32 *dl, s32 x, s32 y, s32 w, s32 h, s32 open) {
    const u32 p = *dl;
    s32 b = 8;  // t9
    if (open < 8)
        b = open;
    s32 l, t, r, bt;  // s7, t8, s6, s4
    if (!(b < 8)) {
        l = x;
        t = y;
        r = l + w;
        bt = t + h;
    } else {
        const s32 cx = x + w / 2;
        const s32 dx = (s32)((u32)w * (u32)b) / 16;
        l = cx - dx;
        r = cx + dx;
        const s32 cy = y + h / 2;
        const s32 dy = (s32)((u32)h * (u32)b) / 16;
        t = cy - dy;
        bt = cy + dy;
    }
    const s32 mid = (l + r) / 2;
    mem_w32(p + 0, 0xDE000000);  // G_DL (push)
    mem_w32(p + 4, A_DL_BUBBLE_SETUP);
    const u32 xy[15] = {
        xy_screen(l, t),          xy_screen(r, t),          xy_screen(l, bt),         xy_screen(r, bt),
        xy_screen(l, t - b),      xy_screen(r, t - b),      xy_screen(l, bt + b),     xy_screen(r, bt + b),
        xy_screen(l - b, t),      xy_screen(r + b, t),      xy_screen(l - b, bt),     xy_screen(r + b, bt),
        xy_screen(mid - b, bt),   xy_screen(mid + b, bt),   xy_screen(mid, bt + 2 * b),
    };
    for (u32 k = 0; k < 15; k++) {
        mem_w32(p + 8 + 8 * k, 0x02180000 | (2 * k));  // G_MODIFYVTX XYSCREEN, vertex k
        mem_w32(p + 12 + 8 * k, xy[k]);
    }
    mem_w32(p + 128, 0xDE000000);  // G_DL (push)
    mem_w32(p + 132, A_DL_BUBBLE_DRAW);
    *dl = p + 136;
}

// N64 0x800EFB5C: draws n text lines (slots[], text slots) typewriter style, one every 16 rows from (x, y), showing
// `limit` characters in all: a line whose first character is past the limit is skipped; the line the limit falls in
// is cut to the width of its first limit - count + 1 characters (text_extent). `center`: each drawn line is centred
// on the 480-wide screen (x = (480 - pitch) / 2, kept for later lines). Blits with img_blit_texrect, unscaled.
// Returns the characters of all n lines.
s32 dl_text_lines_reveal(u32 *dl, const u32 *slots, s32 x, s32 y, s32 n, s32 limit, s32 center) {
    u32 local = *dl;  // sp+40
    s32 count = 0;    // s1
    if (n > 0) {
        const u32 *sp = slots;  // s0
        do {
            if (!(limit < count)) {
                if (center != 0)
                    x = (480 - mem_s16(*sp + T_PITCH)) / 2;
                const u32 s = *sp;
                s32 cols;
                if (count + (s32)mem_u16(s + T_LEN) < limit)
                    cols = mem_s16(s + T_PITCH);
                else
                    cols = (s32)(text_extent(mem_u32(s + T_STR), mem_u16(s + T_FLAGS), limit - count + 1) & 0xFFFF);
                const u32 s2 = *sp;
                img_blit_texrect(&local, mem_u32(s2 + T_BITMAP), 0, x, y, mem_s16(s2 + T_PITCH), mem_s16(s2 + T_ROWS),
                                 cols, mem_s16(s2 + T_ROWS));
            }
            count += (s32)mem_u16(*sp + T_LEN);
            sp++;
            y += 16;
        } while (sp < slots + n);
    }
    *dl = local;
    return count;
}

// N64 0x800EFCC4: draws the message's choice list: the lines of `text` (text_line_count / text_next_line, each
// acquired as a text slot with flags 0x8031; any missing: returns with *dl untouched), one every 24 rows from (x, y);
// `center`: x -= widest / 2.
// sel & 0xF0 non-zero: only line sel & 3 is drawn, stretched to rows * (256 + (sel & 0xF0)) / 256 about its row
// (top moved up by half the growth, less 12), with primitive alpha 240 - (sel & 0xF0) (a selection pulse; guess).
// Else every line is drawn (sel >= 0) or only line i where sel == ~i, then the cursor ">" (0x80103800, text flags
// 0x8030, dl_load_text_bitmap) as a G_TEXRECT 24 px left of x at line sel's row.
// The original's frame holds 4 slot words (sp+40) right below the line strings (sp+56) and the list copy (sp+72),
// so a fifth line overwrites the strings and the list copy; fr[] keeps that layout.
void dl_menu_lines(u32 *dl, u32 text, s32 x, s32 y, s32 sel, s32 center) {
    u32 fr[11] = {};          // sp+40 .. sp+80
    u32 *const slots = &fr[0];  // sp+40
    u32 *const strs = &fr[4];   // sp+56
    u32 &local = fr[8];         // sp+72
    local = *dl;
    s32 widest = 0;  // s3
    s32 i = 0;       // s1
    const s32 lines = text_line_count(text);  // s4
    strs[0] = text;
    if (lines > 7)
        NM_UNPORTED("dl_menu_lines: 8+ lines overwrite the saved dl pointer (sp+84) and the saved registers");
    if (lines > 0) {
        do {
            if (i != 0)
                strs[i] = text_next_line(strs[i - 1]);
            const u32 s = res_acquire((s32)strs[i], 0x8031);
            slots[i] = s;
            if (s == 0)
                return;
            if (widest < mem_s16(s + T_PITCH))
                widest = mem_s16(s + T_PITCH);
            i++;
        } while (i < lines);
    }
    if (center != 0)
        x -= widest / 2;
    const s32 pulse = sel & 0xF0;  // a2
    const s32 line = sel & 3;      // a0
    if (pulse != 0) {
        const u32 s = slots[line];  // t0
        const s32 draw_h = (mem_s16(s + T_ROWS) * (pulse + 256)) / 256;  // a1 (product rounded toward 0)
        const s32 top = (y + line * 24) - (draw_h / 2 - 12);             // s2
        const u32 p = local;
        local = p + 8;
        mem_w32(p + 0, 0xFA000000);                      // G_SETPRIMCOLOR
        mem_w32(p + 4, (u32)((240 - pulse) & 0xFF));     //   black, alpha 240 - pulse
        img_blit_texrect(&local, mem_u32(s + T_BITMAP), 0, x, top, mem_s16(s + T_PITCH), mem_s16(s + T_ROWS),
                         mem_s16(s + T_INK), draw_h);
    } else {
        s32 row = y;  // s2
        for (i = 0; i < lines; i++) {
            if (sel >= 0 || sel == ~i) {
                const u32 s = slots[i];
                img_blit_texrect(&local, mem_u32(s + T_BITMAP), 0, x, row, mem_s16(s + T_PITCH), mem_s16(s + T_ROWS),
                                 mem_s16(s + T_INK), mem_s16(s + T_ROWS));
            }
            row += 24;
        }
        const u32 c = dl_load_text_bitmap(&local, (s32)A_CURSOR_STR, 0x8030);
        if (c != 0) {
            const u32 p = local;
            const s32 cy = y + sel * 24;  // v1
            local = p + 8;
            mem_w32(p + 4, ((((u32)(x - 24) << 2) & 0xFFF) << 12) | (((u32)cy << 2) & 0xFFF));
            mem_w32(p + 0, ((((u32)(x + (mem_s16(c + T_PITCH) - 24)) << 2) & 0xFFF) << 12) |
                               ((((u32)(cy + mem_s16(c + T_ROWS)) << 2) & 0xFFF) | 0xE4000000));  // G_TEXRECT tile 0
            local = p + 16;
            mem_w32(p + 8, 0xE1000000);   // G_RDPHALF_1: s, t 0
            mem_w32(p + 12, 0);
            local = p + 24;
            mem_w32(p + 16, 0xF1000000);  // G_RDPHALF_2: dsdx 1.0, dtdy 1.0
            mem_w32(p + 20, 0x04000400);
        }
    }
    *dl = local;
}

// N64 0x800EFFD4: draws n text lines (slots[]) each centred on the 480-wide screen, one every 16 rows from
// y = 104 - 16 n (so the block ends at row 104), unscaled. The header lines above a choice list.
void dl_text_lines_centered(u32 *dl, const u32 *slots, s32 n) {
    u32 local = *dl;    // sp+40
    s32 y = 104 - (n << 4);  // s2
    for (s32 i = 0; i < n; i++) {
        const u32 s = slots[i];
        img_blit_texrect(&local, mem_u32(s + T_BITMAP), 0, (480 - mem_s16(s + T_PITCH)) / 2, y, mem_s16(s + T_PITCH),
                         mem_s16(s + T_ROWS), mem_s16(s + T_PITCH), mem_s16(s + T_ROWS));
        y += 16;
    }
    *dl = local;
}

// N64 0x800F00C0: draws the message box and advances its timer. Called from 0x800F28F0. Nothing while style
// 0x80106682 has no 0x80 and the timer 0x801066D8 is -1. The text is msg_text_get(0x801066E0) (0: nothing); up to 10
// of its lines are acquired as text slots (flags 0x500 | 1 with style 0, else 0x30 | 1; any missing: nothing is
// stored to *dl). Then env colour 0 and primitive black / 255.
// Style 0x80 (a choice list of style & 0xF lines at the end): the first lines (n - choices) are drawn centred above
// row 104 (dl_text_lines_centered), the choices by dl_menu_lines at (240, 120), centred, with the cursor on choice
// 0x801066D8; the timer is not advanced.
// Else open = timer (< 8), 8, or 2056 - timer (>= 2048, closing). Style 0: the speech bubble (dl_msg_bubble) around
// the widest line, centred, at row 24, all the text's lines high (16 each), lines from row 24; 1: lines from row 24;
// 3: lines ending at row 216; 4: the screen dimmed (dl_screen_fade -16 open) and lines ending at row 216; else
// lines centred vertically. While the timer is 8-2047 the lines are typed (dl_text_lines_reveal, limit timer - 8,
// centred unless style 0). The timer goes up by 2 a frame (2 characters), jumps to 1024 once all characters are
// out (timer >= chars + 8, below 2048), holds at 1024-2047 and runs on from 2048 (closing; its end is the
// caller's).
void msg_box_draw(u32 *dl) {
    u32 local = *dl;  // sp+112
    u32 strs[10];     // sp+32
    u32 slots[10];    // sp+72
    if (!(mem_u16(A_MSG_STYLE) & 0x80) && mem_s16(A_MSG_TIMER) == -1)
        return;
    const u32 text = msg_text_get((s32)mem_u16(A_MSG_ID));
    if (text == 0)
        return;
    const s32 total = text_line_count(text);  // fp
    s32 n = total;                             // s2
    if (!(n < 11))
        n = 10;
    strs[0] = text;
    s32 widest = 0;  // s3
    s32 tflags;      // s1
    s32 center;      // sp+140
    if (mem_u16(A_MSG_STYLE) == 0) {
        tflags = 1280;
        center = 0;
    } else {
        tflags = 48;
        center = 1;
    }
    // s4: the first choice line. Without style 0x80 the original leaves the caller's s4 here; it is only read
    // under 0x80 below (or overwritten first).
    s32 first = 0;
    {
        const u16 st = mem_u16(A_MSG_STYLE);
        if (st & 0x80)
            first = n - (st & 0xF);
    }
    if (n > 0) {
        s32 i = 0;
        do {
            if (i != 0)
                strs[i] = text_next_line(strs[i - 1]);
            if (((mem_u16(A_MSG_STYLE) >> 7) & 1) && i >= first)
                break;
            const u32 s = res_acquire((s32)strs[i], tflags | 1);
            slots[i] = s;
            if (s == 0)
                return;
            if (widest < mem_s16(s + T_PITCH))
                widest = mem_s16(s + T_PITCH);
            i++;
        } while (i < n);
    }

    {
        const u32 p = local;
        local = p + 16;
        mem_w32(p + 0, 0xFB000000);   // G_SETENVCOLOR 0, 0, 0, 0
        mem_w32(p + 4, 0);
        mem_w32(p + 8, 0xFA000000);   // G_SETPRIMCOLOR 0, 0, 0, 255
        mem_w32(p + 12, 255);
    }
    if (mem_u16(A_MSG_STYLE) & 0x80) {
        text_dl_tlut(&local);
        const u32 p = local;
        local = p + 8;
        mem_w32(p + 0, 0xE3000C00);   // G_SETOTHERMODE_H: texture perspective off (G_TP_NONE)
        mem_w32(p + 4, 0);
        dl_text_lines_centered(&local, slots, first);
        dl_menu_lines(&local, strs[first], 240, 120, mem_s16(A_MSG_TIMER), 1);
        *dl = local;
        return;
    }

    const s32 timer = mem_s16(A_MSG_TIMER);
    s32 open = timer;  // t0
    if (!(timer < 8)) {
        open = 8;
        if (!(timer < 2048))
            open = 2056 - timer;
    }
    // sp+132: the bubble's x. Only style 0 sets it; otherwise the original passes an unset stack word, which
    // dl_text_lines_reveal replaces before any use (center is 1 for every non-zero style).
    s32 bx = 0;
    s32 ty;  // s1
    const u16 style = mem_u16(A_MSG_STYLE);
    if (style == 1) {
        ty = 24;
    } else if (style < 2) {  // 0
        ty = 24;
        bx = (480 - widest) / 2;
        dl_msg_bubble(&local, bx, 24, widest, total << 4, open);
    } else if (style == 3) {
        ty = 216 - (n << 4);
    } else if (style == 4) {
        dl_screen_fade(&local, -(open << 4));
        const u32 p = local;
        local = p + 8;
        mem_w32(p + 0, 0xFA000000);   // G_SETPRIMCOLOR 0, 0, 0, 255
        mem_w32(p + 4, 255);
        ty = 216 - (n << 4);
    } else {
        ty = (240 - (n << 4)) >> 1;
    }

    s32 shown;  // s4
    if ((u32)((s32)mem_u16(A_MSG_TIMER) - 8) < 2040u) {
        text_dl_tlut(&local);
        const s32 limit = mem_s16(A_MSG_TIMER) - 8;
        const u32 p = local;
        local = p + 8;
        mem_w32(p + 0, 0xE3000C00);   // G_SETOTHERMODE_H: texture perspective off (G_TP_NONE)
        mem_w32(p + 4, 0);
        shown = dl_text_lines_reveal(&local, slots, bx, ty, n, limit, center);
    } else {
        shown = 2048;
    }
    const s32 tv = mem_s16(A_MSG_TIMER);
    if (!(tv < shown + 8) && tv < 2048) {
        mem_w16(A_MSG_TIMER, 1024);
    } else {
        const u16 tu = mem_u16(A_MSG_TIMER);
        if (!((u32)((s32)tu - 1024) < 1024u))
            mem_w16(A_MSG_TIMER, (u16)(tu + 2));
    }
    *dl = local;
}

// N64 0x800F04B8: one frame of a keyframe track. track +4 points at 6-byte keyframes (s16 +0, u8 +2, s8 +3, u8 +4,
// u8 +5 frames to the next key); st is {s16 frame, s16 key}. A key with 0 frames is copied to out whole (mem_copy, 6
// bytes) and the track stays there. Else out gets the key's four fields moved toward the next key's by
// frame / frames (each (next - this) * frame / frames, truncated; +3 signed), out +5 untouched; then frame + 1, and
// on reaching frames, frame 0 and key + 1. Called from 0x800F0860. What the fields mean is not known.
void keyframe_step(u32 out, u32 track, u32 st) {
    const s32 key = mem_s16(st + 2);
    const u32 kf = mem_u32(track + 4) + (u32)(key * 6);
    const s32 frames = mem_u8(kf + 5);
    if (frames == 0) {
        mem_copy(kf, out, 6);
        return;
    }
    mem_w16(out + 0, (u16)(mem_s16(kf + 0) + ((mem_s16(kf + 6) - mem_s16(kf + 0)) * mem_s16(st)) / frames));
    mem_w8(out + 2, (u8)((s32)mem_u8(kf + 2) +
                         (((s32)mem_u8(kf + 8) - (s32)mem_u8(kf + 2)) * mem_s16(st)) / (s32)mem_u8(kf + 5)));
    mem_w8(out + 3, (u8)((s32)mem_s8(kf + 3) +
                         (((s32)mem_s8(kf + 9) - (s32)mem_s8(kf + 3)) * mem_s16(st)) / (s32)mem_u8(kf + 5)));
    mem_w8(out + 4, (u8)((s32)mem_u8(kf + 4) +
                         (((s32)mem_u8(kf + 10) - (s32)mem_u8(kf + 4)) * mem_s16(st)) / (s32)mem_u8(kf + 5)));
    const u16 f = (u16)(mem_u16(st) + 1);
    mem_w16(st, f);
    if (!((s32)(s16)f < (s32)mem_u8(kf + 5))) {
        const u16 k = (u16)(mem_u16(st + 2) + 1);
        mem_w16(st, 0);
        mem_w16(st + 2, k);
    }
}

// N64 0x800F068C: frame n of a 60-frame image loop held in files 403-462: acquires the next frame's file
// ((n + 1) % 60 + 403, res_acquire flags 0, result unused) so it is loading, then returns frame n % 60's texture
// header (tex_fetch_split: *pixels, *palette set; 0 while not loaded). Signed remainders. Called from 0x800F08B4
// (and ovl_b 0x80111DEC). Which screen shows it is not known.
u32 image_loop_frame(s32 n, u32 *pixels, u32 *palette) {
    res_acquire((n + 1) % 60 + 403, 0);
    return tex_fetch_split(n % 60 + 403, pixels, palette);
}

}  // namespace nm
