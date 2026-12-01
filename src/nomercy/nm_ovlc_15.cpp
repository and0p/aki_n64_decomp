// ovl_c 0x80117230-0x8011851C (menus, match set-up, edit mode): the menu overlay's 2D item drawers. 0x80117A84 is
// the per-frame 2D pass: it walks the fade-in table (96 x 12 at *0x8010581C) and draws each live item list through
// 0x80117714, which dispatches every 12-byte item on its kind word (text, text id, sprite file, standings row, icon
// strip, wrestler portrait / name, logo zoom, ...). Also a slot-name phrase builder, a pulsing banner, a tiled
// full-screen picture with a diagonal wipe and the texture-17539 icon quads. Static port from the asm (ovl_c IDA
// build), not yet run against a recording.
#include "nm_ovlc_15.h"
#include "nm_ovla_03.h"       // text_draw_fx, sprite_file_draw
#include "nm_ovla_04.h"       // text_id_string, text_fade_rate, tagged_list_clear, dl_letterbox, dl_screen_fade, ...
#include "nm_ovla_05.h"       // logo_quads_draw, res_slot_file
#include "nm_ovla_06.h"       // tex_fetch_split, dl_load_tex_id
#include "nm_ovla_08.h"       // menu_cam_look_matrix
#include "nm_ovla_22.h"       // info_overlay_draw
#include "nm_main_text.h"     // text_buf_get
#include "nm_main_attires.h"  // wrestler_roster_word
#include "nm_strings.h"       // string_get

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_CUR_SLOT = 0x8004597C,      // s32: the slot a "P0" text token names (the slot being shown)
    A_SLOT_NAME = 0x800A4038,     // s32[4]: each slot's name id / roster word (-1 empty)
    A_SLOT_BANK = 0x800A8958,     // s32[4]: each slot's name bank (attire)
    A_CATEGORY = 0x800A957C,      // u32: the match category word (match_rules.md; bit 0x02 tag)
    A_POINTS = 0x800A97F8,        // u8[]: per-side league points (2 per win, 1 per draw; see ovlc_80145620)
    // ovl_a data / bss
    A_F295C = 0x800F295C,         // s32: background overlay level, counted down by 16 a frame by the menu loop;
                                  //      its low byte 0x800F295F is the alpha dl_background_image uses
    A_1056A0 = 0x801056A0,        // s32: cleared at the end of the 2D pass
    A_FADE_TABLE = 0x8010581C,    // u32: the fade-in table, 96 entries of 12 bytes (see FE_*)
    A_106260 = 0x80106260,        // s32: non-zero = draw ovlc_8011649C(0, 255, 255) after the overlays
    A_DL_START = 0x80106540,      // u32: the display-list pointer at the start of the 2D pass
    A_LOOK_MTX = 0x8010654C,      // f32[16]: the menu camera's look-at translation matrix
    A_LETTERBOX = 0x80106614,     // s32: letterbox level / style for dl_letterbox (0 none)
    // ovl_c data / bss
    A_TEXT_OF_KIND_0 = 0x8010C494,// {u16 text id, u16 text flags}[] indexed by the full kind word: 0x8010C494 +
                                  //   0xF000 * 4 = 0x80148494, ovlc_01's A_TEXT_OF_KIND (kind words 0xF000-0xF0CD)
    A_TEX_OF_KIND = 0x80147F60,   // u16[]: texture file per kind word (entry 15 = 17803, the pulsing banner)
    A_EMPTY_STR = 0x801488B8,     // "" (first byte 0): slot_phrase_text's result without a buffer
    A_PIC_IDS = 0x80148DE0,       // u16[]: first resource id of each tiled picture (40 consecutive ids each):
                                  //   [1] 0x44B4, [3] 0x44DC, [9] 0x4504, [10] 0x452C, [11] 0x4554, [12] 0x481D,
                                  //   [13] 0x468D, ... (0 for unused entries)
    A_DL_PIC_SETUP = 0x00148E10,  // ovl_c DL 0x80148E10 (physical): pipesync, G_SETOTHERMODE_H, 4 vertices from
                                  //   0x800F3688 and their G_MODIFYVTX set-up
    A_ICON_SETS = 0x80149030,     // {s32 count, u32 quads}[5]: {1, 0x80148E70} {2, 0x80148E90} {3, 0x80148ED0}
                                  //   {4, 0x80148F30} {4, 0x80148FB0}: 1 to 4 icons of texture 17539
    A_149FA8 = 0x80149FA8,        // s32: returned by ovlc_80118064
    A_FRAME_PARITY = 0x80149FB0,  // s32: toggled 0 / 1 each 2D pass
    A_ICON_VTX = 0x8014A2A0,      // 4 vertices for icon_quads_draw (G_VTX; zero in the flat image)
    A_BLINK_DIR = 0x8014A5B0,     // s32: blink_banner_draw's direction (1 rising, 0 falling)
    A_BLINK_COUNT = 0x8014A5AC,   // s32: blink_banner_draw's counter (1-40)
    A_MODE_PARAMS = 0x8014A5B8,   // s8[3] per game mode, for ovlc_8011851C:
                                  //   0 {1,4,0} 1 {1,5,1} 2 {1,6,1} 3 {1,7,1} 4 {1,8,1} 5 {1,9,1} 6 {1,10,1}
                                  //   7 {2,11,0} 8 {2,12,1} 9 {0,0,0} 10 {3,13,0} 11 {3,14,0} ...
    A_MODE12_PARAMS = 0x8014A5D0, // mode 12 uses this triple (= mode 8's {2,12,1})

    // Display lists in ovl_a's data, called with G_DL (segment 0 physical addresses).
    DL_BG_SETUP = 0x000F36C8,     // 0x800F36C8: the 2D set-up (pipesync, texture on, render mode 0x005041C8, ...)
    DL_WAVE_SETUP = 0x000F3748,   // 0x800F3748: render mode used before a G_MODIFYVTX quad
    DL_SPRITE_SETUP = 0x000F3780, // 0x800F3780: render mode for the image drawers
    DL_TEXT_END = 0x000F37B0,     // 0x800F37B0: restores the mode after a quad / scaled text

    // Fade-in table entry (12 bytes).
    FE_KEY = 0,                   // u32: the item list (0 = free); the list is {u32 items, u32 count}
    FE_ALPHA = 4,                 // s16: level (> 0: drawn and stepped down by text_fade_rate; <= 0 counts down)
    FE_FLAGS = 6,                 // u16: low 3 bits the fade rate mode, 0x8 drop when not touched
    FE_TOUCHED = 8,               // u32: 1 = touched this frame (text_fade_touch)

    // Item (12 bytes) of an item list.
    IT_WORD = 0,                  // u32: kind word (see item_list_draw)
    IT_X = 4,                     // s16
    IT_Y = 6,                     // s16
    IT_ARG = 8,                   // u32 (the logo kind 0x0A00 reads it whole)
    IT_TFLAGS = 10,               // u16: text flags (the low half of IT_ARG)
};

// Display-list words: two words per command.
inline void dl_put(u32 &p, u32 w0, u32 w1) {
    mem_w32(p, w0);
    mem_w32(p + 4, w1);
    p += 8;
}

}  // namespace

// N64 0x80117230: the phrase "<text rec[0]> <name> <text rec[1]>" for the slot 0x8004597C, cached in a text pool
// buffer keyed ((rec[0] + rec[1]) << 16, 27). rec is {u16 text id before, u16 text id after} (0 = none). The slot's
// name is string_get(0x800A4038[slot], 0x800A8958[slot]); in tag (category 0x02) also the next slot's name (else 0).
// Both names are fetched every call; only a freshly claimed buffer (first byte 0xFF) is filled (ovlc_801171AC).
// Returns the buffer, or "" (0x801488B8) when the pool has none.
u32 slot_phrase_text(u32 rec) {
    const u32 buf = text_buf_get(((u32)mem_u16(rec) + mem_u16(rec + 2)) << 16, 27);
    if (buf == 0)
        return A_EMPTY_STR;
    const u32 slot = (u32)mem_s32(A_CUR_SLOT) << 2;
    const u32 name = string_get(mem_s32(A_SLOT_NAME + slot), mem_s32(A_SLOT_BANK + slot));
    u32 name2 = 0;
    if (mem_u32(A_CATEGORY) & 0x2) {
        const u32 s2 = (u32)mem_s32(A_CUR_SLOT) << 2;  // re-read
        name2 = string_get(mem_s32(A_SLOT_NAME + 4 + s2), mem_s32(A_SLOT_BANK + 4 + s2));
    }
    if (mem_u8(buf) == 0xFF)
        ovlc_801171AC(buf, rec, name, name2);
    return buf;
}

// N64 0x8011733C: empty (IDA nullsub_16). The item drawer calls it for kind 0x7000 items with (dl, word & 0xFF, the
// item's address, alpha, flags on the stack).
void item_kind70_nop(u32 *dl, s32 v, u32 item, s32 alpha, u32 flags) {
    (void)dl; (void)v; (void)item; (void)alpha; (void)flags;
}

// N64 0x80117344: icon `row` (0-127) of texture 101 at y: G_DL 0x000F3780, G_DL 0x000F3748, texture 101 loaded
// (dl_load_tex_id; its 0 result is not checked), then a G_MODIFYVTX quad over screen x 121-145, y .. y + 16 with
// S 0-15 and T row * 16 .. row * 16 + 15 (16x16 cells stacked vertically), and G_DL 0x000F37B0. `unused` (a3, the
// item's text flags) is not read.
void icon_strip_draw(u32 *dl, s32 row, s32 y, s32 unused) {
    (void)unused;
    u32 p = *dl;
    mem_w32(p, 0xDE000000);  // G_DL
    mem_w32(p + 4, DL_SPRITE_SETUP);
    mem_w32(p + 8, 0xDE000000);  // G_DL
    mem_w32(p + 12, DL_WAVE_SETUP);
    u32 g = p + 16;  // sp+16
    dl_load_tex_id(&g, 101);
    const u32 yb = ((u32)(y + 16) << 18) >> 16;  // (y + 16) * 4, 16 bits
    const u32 ya = ((u32)y << 18) >> 16;         // y * 4
    const u32 t0 = ((u32)row << 25) >> 16;       // T row * 16, S10.5
    const u32 t1 = ((u32)(row * 16 + 15) << 21) >> 16;
    dl_put(g, 0x02180000, yb | 0x01E40000);  // G_MODIFYVTX XY: v0 (121, y + 16)
    dl_put(g, 0x02180002, ya | 0x01E40000);  //   v1 (121, y)
    dl_put(g, 0x02180004, yb | 0x02440000);  //   v2 (145, y + 16)
    dl_put(g, 0x02180006, ya | 0x02440000);  //   v3 (145, y)
    dl_put(g, 0x02140000, t0);               // G_MODIFYVTX ST: v0 (0, row*16)
    dl_put(g, 0x02140002, t0 | 0x01E00000);  //   v1 (15, row*16)
    dl_put(g, 0x02140004, t1);               //   v2 (0, row*16 + 15)
    dl_put(g, 0x02140006, t1 | 0x01E00000);  //   v3 (15, row*16 + 15)
    dl_put(g, 0x07000206, 0x00000604);       // G_QUAD (0, 1, 3) (0, 3, 2)
    dl_put(g, 0xDE000000, DL_TEXT_END);      // G_DL
    *dl = g;
}

// N64 0x8011750C: a standings row at y: v's high nibble is the side, its low nibble the place. The side's name
// (ovlc_8010AD64) at x 150 (progress 255, text flags tflags & 0xFFFF, flags 0x20). Unless tflags & 0x700: the place
// as a number (key 0xC0000000 | place) right-aligned at x 114 (text flags tflags | 0x8C0, flags 0x120), and the
// side's points 0x800A97F8[side] as a number at x 380 (text flags tflags | 0xC0, flags 0x20).
void standings_row_draw(u32 *dl, s32 v, s32 y, s32 tflags) {
    u32 g = *dl;  // sp+32
    const s32 side = (v >> 4) & 0xF;
    const s32 place = v & 0xF;
    const u32 name = ovlc_8010AD64(side);
    const s32 yy = (s16)y;
    text_draw_fx(&g, (s32)name, 150, yy, 255, (s32)((u32)tflags & 0xFFFF), 32);
    if (((u32)tflags & 0x700) == 0) {
        text_draw_fx(&g, (s32)((u32)place | 0xC0000000), 114, yy, 255, (s32)(((u32)tflags | 0x8C0) & 0xFFFF), 288);
        text_draw_fx(&g, (s32)((u32)mem_u8(A_POINTS + (u32)side) | 0xC0000000), 380, yy, 255,
                     (s32)(((u32)tflags | 0xC0) & 0xFFFF), 32);
    }
    *dl = g;
}

// N64 0x80117630: the pulsing banner (texture 17803 over (170, 180)-(310, 203); kind word 15 of the item lists).
// A counter 0x8014A5AC runs 1 -> 40 (direction 0x8014A5B0 = 1) then 40 -> 1; alpha = counter * 8 below 33, else
// 255, capped at 255. So it fades in over 32 frames, holds 8, and fades back out.
void blink_banner_draw(u32 *dl) {
    u32 g = *dl;  // sp+32
    if (mem_s32(A_BLINK_DIR) != 0) {
        const s32 c = mem_s32(A_BLINK_COUNT) + 1;
        mem_w32(A_BLINK_COUNT, (u32)c);
        if (c >= 41) {
            mem_w32(A_BLINK_DIR, 0);
            mem_w32(A_BLINK_COUNT, 40);
        }
    } else {
        const s32 c = mem_s32(A_BLINK_COUNT) - 1;
        mem_w32(A_BLINK_COUNT, (u32)c);
        if (c <= 0) {
            mem_w32(A_BLINK_DIR, 1);
            mem_w32(A_BLINK_COUNT, 1);
        }
    }
    const s32 c = mem_s32(A_BLINK_COUNT);
    s32 a = c << 3;
    if (c >= 33) a = 255;
    if (a >= 256) a = 255;
    ovlc_80114294(&g, 17803, 170, 180, 310, 203, a & 0xFF);
    *dl = g;
}

// N64 0x80117714: draws an item list `list` ({u32 items, u32 count}; items 12 bytes: +0 kind word, +4 s16 x, +6
// s16 y, +8 u32 arg / +10 u16 text flags) at level `alpha`. First G_SETPRIMCOLOR alpha & 0xFF and
// G_SETENVCOLOR 0xFFFFFF00. Per item, with s = word & ~0x10000000 (bit 28 is a marker, dropped):
//   s < 0 (bit 31): a string address; text_draw_fx(s, x, y, alpha, text flags, flags & 0xFFFF).
//   0xF0CF <= s <= 0xF952: a text id; text_draw_fx of text_id_string(s), same arguments.
//   else by word & 0xFF00 (v = word & 0xFF):
//     0x0000: s == 15: blink_banner_draw; else the sprite file 0x80147F60[s] at (x, y), scale (s16)alpha, flags
//             & 0xFFFF (sprite_file_draw).
//     0x0A00: logo_quads_draw(word & 0xF, x, y, alpha) (the original also stacks +8 and the flags, unread).
//     0x1300: standings_row_draw(v, y, text flags).
//     0x1500: icon_strip_draw(v, y, text flags).
//     0x2200: ovlc_80116A18(v, y, alpha).
//     0x3100: wrestler v: ovlc_801144EC(alpha, its roster word), then ovlc_80113A30(roster word, (s >> 16) & 3,
//             alpha) (wrestler_roster_word is called once for each).
//     0x7000: item_kind70_nop (empty).
//     0xF000: the {text id, text flags} pair at 0x8010C494 + s * 4 (0x80148494[s - 0xF000] when s < 0x10000):
//             text_draw_fx(text_id_string(id), x, y, alpha, pair flags | text flags, flags & 0xFFFF).
//     0x2100, 0x7900 and anything else: nothing.
// The count is re-read after every item.
void item_list_draw(u32 *dl, u32 list, s32 alpha, u32 flags) {
    u32 p = *dl;
    mem_w32(p, 0xFA000000);  // G_SETPRIMCOLOR 0 0 0 alpha
    mem_w32(p + 4, (u32)alpha & 0xFF);
    mem_w32(p + 8, 0xFB000000);  // G_SETENVCOLOR white, alpha 0
    mem_w32(p + 12, 0xFFFFFF00);
    u32 g = p + 16;  // sp+32
    u32 e = mem_u32(list);
    const u32 fl = flags & 0xFFFF;
    for (u32 i = 0; i < mem_u32(list + 4); i++, e += 12) {
        const u32 word = mem_u32(e + IT_WORD);
        const u32 s = word & 0xEFFFFFFF;
        const s32 x = mem_s16(e + IT_X);
        const s32 y = mem_s16(e + IT_Y);
        if ((s32)s < 0) {
            text_draw_fx(&g, (s32)s, x, y, alpha, mem_u16(e + IT_TFLAGS), fl);
            continue;
        }
        if (s - 0xF0CF < 2180) {
            const u32 str = text_id_string(s);
            text_draw_fx(&g, (s32)str, x, y, alpha, mem_u16(e + IT_TFLAGS), fl);
            continue;
        }
        switch (word & 0xFF00) {
        case 0x0000:
            if (s == 15)
                blink_banner_draw(&g);
            else
                sprite_file_draw(&g, mem_u16(A_TEX_OF_KIND + (s << 1)), x, y, (s16)alpha, mem_u16(e + IT_TFLAGS),
                                 fl);
            break;
        case 0x0A00:
            logo_quads_draw(&g, (s32)(word & 0xF), x, y, alpha);
            break;
        case 0x1300:
            standings_row_draw(&g, (s32)(word & 0xFF), y, mem_u16(e + IT_TFLAGS));
            break;
        case 0x1500:
            icon_strip_draw(&g, (s32)(word & 0xFF), y, mem_u16(e + IT_TFLAGS));
            break;
        case 0x2200:
            ovlc_80116A18(&g, (s32)(word & 0xFF), y, alpha);
            break;
        case 0x3100: {
            const s32 who = (s32)(word & 0xFF);
            ovlc_801144EC(&g, alpha, wrestler_roster_word(who));
            ovlc_80113A30(&g, wrestler_roster_word(who), (s32)((s >> 16) & 3), alpha);
            break;
        }
        case 0x7000:
            item_kind70_nop(&g, (s32)(word & 0xFF), e, alpha, flags);
            break;
        case 0xF000: {
            const u32 pair = A_TEXT_OF_KIND_0 + (s << 2);
            const u32 str = text_id_string(mem_u16(pair));
            text_draw_fx(&g, (s32)str, x, y, alpha, (s32)((u32)mem_u16(pair + 2) | mem_u16(e + IT_TFLAGS)), fl);
            break;
        }
        default:  // 0x2100, 0x7900, others
            break;
        }
    }
    *dl = g;
}

// N64 0x80117A84: the menu overlay's 2D pass for a frame, with screen fade `fade` (capped at 255; > 0 white at that
// alpha, -255..-1 black at -fade, below -255 opaque grey). Toggles 0x80149FB0, keeps the list start in 0x80106540
// and builds the camera look-at matrix at 0x8010654C. A black fade (fade < 0) is drawn first (fade < -255: level
// -256). Then G_DL 0x000F36C8 and the 96 fade-in table entries with a list:
//   level > 0: an untouched entry with flags & 8 drops to level 0 first; the list is drawn (item_list_draw at that
//     level and flags), the level is stepped down by text_fade_rate(flags, 16) (clamped at 0), and touched cleared.
//   level <= 0: below -4 the entry is cleared (tagged_list_clear); the level counts down by 1; touched cleared.
// Then the white / grey fade (fade > 0: fade; fade < -255: -256 - fade), the letterbox (0x80106614, when non-zero),
// info_overlay_draw, the same fade again, ovlc_8011649C(0, 255, 255) when 0x80106260 is set, the background
// image translucent (dl_background_image(0)) while 0x800F295C is non-zero, G_ENDDL, and 0x801056A0 = 0.
void menu_2d_draw(u32 *dl, s32 fade) {
    u32 g = *dl;  // sp+16
    mem_w32(A_FRAME_PARITY, mem_u32(A_FRAME_PARITY) ^ 1);
    mem_w32(A_DL_START, g);
    {
        // menu_cam_look_matrix writes the 16 floats of the matrix at 0x8010654C.
        f32 m[16];
        menu_cam_look_matrix(m);
        for (u32 k = 0; k < 16; k++)
            mem_wf32(A_LOOK_MTX + 4 * k, m[k]);
    }
    s32 f = fade;
    if (f >= 256) f = 255;
    if (f < -255)
        dl_screen_fade(&g, -256);
    else if (f < 0)
        dl_screen_fade(&g, f);
    u32 e = mem_u32(A_FADE_TABLE);
    dl_put(g, 0xDE000000, DL_BG_SETUP);  // G_DL
    for (s32 i = 0; i < 96; i++, e += 12) {
        if (mem_u32(e + FE_KEY) == 0)
            continue;
        if (mem_s16(e + FE_ALPHA) > 0) {
            if (mem_u32(e + FE_TOUCHED) == 0 && (mem_u16(e + FE_FLAGS) & 0x8))
                mem_w16(e + FE_ALPHA, 0);
            item_list_draw(&g, mem_u32(e + FE_KEY), mem_s16(e + FE_ALPHA), mem_u16(e + FE_FLAGS));
            const s32 r = text_fade_rate(mem_u16(e + FE_FLAGS), 16);
            const u16 lv = (u16)(mem_u16(e + FE_ALPHA) - r);
            mem_w16(e + FE_ALPHA, lv);
            if ((s16)lv < 0)
                mem_w16(e + FE_ALPHA, 0);
            mem_w32(e + FE_TOUCHED, 0);
        } else {
            if (mem_s16(e + FE_ALPHA) < -4)
                tagged_list_clear(e);
            mem_w16(e + FE_ALPHA, (u16)(mem_u16(e + FE_ALPHA) - 1));
            mem_w32(e + FE_TOUCHED, 0);
        }
    }
    if (f > 0)
        dl_screen_fade(&g, f);
    else if (f < -255)
        dl_screen_fade(&g, -256 - f);
    const s32 lb = mem_s32(A_LETTERBOX);
    if (lb != 0)
        dl_letterbox(&g, lb);
    info_overlay_draw(&g);
    if (f > 0)
        dl_screen_fade(&g, f);
    else if (f < -255)
        dl_screen_fade(&g, -256 - f);
    if (mem_s32(A_106260) != 0)
        ovlc_8011649C(&g, 0, 255, 255);
    if (mem_s32(A_F295C) != 0)
        dl_background_image(&g, 0);
    dl_put(g, 0xDF000000, 0);  // G_ENDDL
    *dl = g;
    mem_w32(A_1056A0, 0);
}

// N64 0x80117CCC: a full-screen 480x240 picture `pic` made of 40 tiles of 64x30 CI4 texels (5 columns of 96 pixels
// by 8 rows of 30), each its own resource 0x80148DE0[pic] + n in fixed resource slot n (res_slot_file; tile 0's
// file has the 16-colour palette at its start, 32 bytes, then its pixels). Nothing at all (not even *dl updated)
// while tile 0's file is missing. Set-up: G_DL 0x000F3780, G_DL 0x00148E10, the palette load (G_SETTIMG,
// G_RDPTILESYNC, G_SETTILE tile 7 TMEM 0x100, G_RDPLOADSYNC, G_LOADTLUT 16 colours, G_RDPPIPESYNC). Tile n at
// column c, row r gets alpha level - (13 c + 25 r) (reverse: level + 13 c + 25 r - 768), clamped to 0-255: a
// diagonal wipe from the top left (reverse: from the bottom right) as `level` rises. Tiles at alpha 0 or whose file
// is not there are skipped; the others load their pixels (G_LOADBLOCK 480 words) and draw a G_MODIFYVTX quad.
void tiled_picture_draw(u32 *dl, s32 pic, s32 level, s32 reverse) {
    u32 p = *dl;  // s2
    const u32 ids = A_PIC_IDS + ((u32)pic << 1);  // sp+52
    u32 tex = res_slot_file(mem_u16(ids), 0);
    if (tex == 0)
        return;
    dl_put(p, 0xDE000000, DL_SPRITE_SETUP);    // G_DL
    dl_put(p, 0xDE000000, A_DL_PIC_SETUP);     // G_DL
    dl_put(p, 0xFD100000, tex - 0x80000000);   // G_SETTIMG RGBA16: the palette
    dl_put(p, 0xE8000000, 0);                  // G_RDPTILESYNC
    dl_put(p, 0xF5000100, 0x07000000);         // G_SETTILE tile 7, TMEM 0x100
    dl_put(p, 0xE6000000, 0);                  // G_RDPLOADSYNC
    dl_put(p, 0xF0000000, 0x0703C000);         // G_LOADTLUT tile 7, 16 colours
    dl_put(p, 0xE7000000, 0);                  // G_RDPPIPESYNC
    tex += 32;
    s32 tile = 0;              // s3 (runs on across rows)
    u32 y0 = 0;                // t8: row top * 4 << 16
    u32 y1 = 0x00780000;       // t9: row bottom * 4 << 16
    for (s32 row = 0; row < 8; row++) {  // sp+44
        const u32 ya = y0 >> 16;
        const u32 yb = y1 >> 16;
        s32 rstep = tile * 5;  // s5: 25 row + 5 col
        s32 cstep = 0;         // s4: 8 col
        u32 x0 = 0;            // s6: column left * 4 << 16
        u32 x1 = 0x01800000;   // s7: column right * 4 << 16
        for (s32 col = 0; col < 5; col++) {  // fp
            s32 a;
            if (reverse != 0)
                a = level + (cstep + rstep) - 768;
            else
                a = level - (cstep + rstep);
            if (a < 0)
                a = 0;
            else if (a >= 256)
                a = 255;
            if (a != 0) {
                if (tile != 0)
                    tex = res_slot_file((s32)mem_u16(ids) + tile, tile);
                if (tex != 0) {
                    dl_put(p, 0xFA000000, (u32)a & 0xFF);         // G_SETPRIMCOLOR alpha
                    dl_put(p, 0xFD500000, tex - 0x80000000);      // G_SETTIMG CI 16b: the pixels
                    dl_put(p, 0xF5500000, 0x07000000);            // G_SETTILE tile 7
                    dl_put(p, 0xE6000000, 0);                     // G_RDPLOADSYNC
                    dl_put(p, 0xF3000000, 0x071DF200);            // G_LOADBLOCK tile 7, 480 texels
                    dl_put(p, 0xE7000000, 0);                     // G_RDPPIPESYNC
                    dl_put(p, 0xF5400800, 0);                     // G_SETTILE CI4 tile 0, line 64 texels
                    dl_put(p, 0xF2000000, 0x000FC074);            // G_SETTILESIZE 64x30
                    dl_put(p, 0x02180000, ya | (x0 & 0xFFFF0000));  // G_MODIFYVTX XY v0 (left, top)
                    dl_put(p, 0x02180002, ya | (x1 & 0xFFFF0000));  //   v1 (right, top)
                    dl_put(p, 0x02180004, yb | (x0 & 0xFFFF0000));  //   v2 (left, bottom)
                    dl_put(p, 0x02180006, yb | (x1 & 0xFFFF0000));  //   v3 (right, bottom)
                    dl_put(p, 0x07000206, 0x00000604);            // G_QUAD (0, 1, 3) (0, 3, 2)
                    dl_put(p, 0xE7000000, 0);                     // G_RDPPIPESYNC
                }
            }
            x1 += 0x01800000;
            x0 += 0x01800000;
            cstep += 8;
            rstep += 5;
            tile++;
        }
        y1 += 0x00780000;
        y0 += 0x00780000;
    }
    *dl = p;
}

// N64 0x80118064: returns the word 0x80149FA8 (meaning unknown; the menu screen loop 0x80111158 calls it).
s32 ovlc_80118064() {
    return mem_s32(A_149FA8);
}

// N64 0x80118070: draws icon set `set` ({s32 count, u32 quads}; quads of 32 bytes: 4 vertices of {s16 x, s16 y,
// s16 s, s16 t}) with texture 17539 (a 16x16 CI4 image with a 16-colour palette). G_SETCOMBINE 0xFC5196A3
// 0x112CFE7F, G_SETOTHERMODE_L 0x0F0A4000, G_SETOTHERMODE_H bilinear; then per quad, when tex_fetch_split(17539)
// finds the texture: the palette load (G_SETTIMG of the palette address as is, not physical), the pixel load
// (G_LOADBLOCK), tile 0 at 16x16, G_VTX of 4 vertices from 0x8014A2A0, G_MODIFYVTX XY (pixels * 4) and ST (texels
// * 32) of the 4 vertices and G_QUAD. A final G_RDPPIPESYNC. The count is re-read after each quad (signed).
void icon_quads_draw(u32 *dl, u32 set) {
    u32 p = *dl;  // s1
    u32 q = mem_u32(set + 4);  // s2
    dl_put(p, 0xFC5196A3, 0x112CFE7F);  // G_SETCOMBINE
    dl_put(p, 0xE200001C, 0x0F0A4000);  // G_SETOTHERMODE_L render mode
    dl_put(p, 0xE3001001, 0x00008000);  // G_SETOTHERMODE_H texture filter: bilinear
    for (s32 i = 0; i < mem_s32(set); i++, q += 32) {
        u32 img = 0, tlut = 0;  // sp+16, sp+20
        if (tex_fetch_split(17539, &img, &tlut) == 0)
            continue;
        dl_put(p, 0xFD100000, tlut);          // G_SETTIMG RGBA16: the palette
        dl_put(p, 0xE8000000, 0);             // G_RDPTILESYNC
        dl_put(p, 0xF5000100, 0x07000000);    // G_SETTILE tile 7, TMEM 0x100
        dl_put(p, 0xE6000000, 0);             // G_RDPLOADSYNC
        dl_put(p, 0xF0000000, 0x0703C000);    // G_LOADTLUT tile 7, 16 colours
        dl_put(p, 0xE7000000, 0);             // G_RDPPIPESYNC
        dl_put(p, 0xFD500000, img);           // G_SETTIMG CI 16b: the pixels
        dl_put(p, 0xF5500000, 0x07080200);    // G_SETTILE tile 7
        dl_put(p, 0xE6000000, 0);             // G_RDPLOADSYNC
        dl_put(p, 0xF3000000, 0x0703F800);    // G_LOADBLOCK tile 7
        dl_put(p, 0xE7000000, 0);             // G_RDPPIPESYNC
        dl_put(p, 0xF5400200, 0x00080200);    // G_SETTILE CI4 tile 0
        dl_put(p, 0xF2000000, 0x0003C03C);    // G_SETTILESIZE 16x16
        dl_put(p, 0x01004008, A_ICON_VTX);    // G_VTX 4 vertices
        for (u32 v = 0; v < 4; v++) {         // G_MODIFYVTX XY: x << 16 | y, 10.2 fixed point
            const u32 xw = (u32)mem_s16(q + 8 * v) << 18;
            const u32 yw = ((u32)mem_s16(q + 8 * v + 2) << 18) >> 16;
            dl_put(p, 0x02180000 | (v * 2), yw | xw);
        }
        for (u32 v = 0; v < 4; v++) {         // G_MODIFYVTX ST: s << 16 | t, 10.5 fixed point
            const u32 sw = (u32)mem_s16(q + 8 * v + 4) << 21;
            const u32 tw = ((u32)mem_s16(q + 8 * v + 6) << 21) >> 16;
            dl_put(p, 0x02140000 | (v * 2), tw | sw);
        }
        dl_put(p, 0x07000206, 0x00000604);    // G_QUAD (0, 1, 3) (0, 3, 2)
    }
    dl_put(p, 0xE7000000, 0);  // G_RDPPIPESYNC
    *dl = p;
}

// N64 0x80118424: icon_quads_draw of set `index` of 0x80149030 (sets 0-4 hold 1, 2, 3, 4 and 4 icons; a guess:
// rating or count icons).
void icon_quads_set_draw(u32 *dl, s32 index) {
    u32 g = *dl;  // sp+16
    icon_quads_draw(&g, A_ICON_SETS + ((u32)index << 3));
    *dl = g;
}

// N64 0x8011846C: ovlc_8011851C with three s8 values: for 2 <= v <= 4, (v - 1, 0, 0); otherwise the game mode's
// triple from 0x8014A5B8 (3 bytes per mode; mode 12 uses 0x8014A5D0, the same values as mode 8). The game mode is
// read twice (ovlc_801091F0) on the table path.
void mode_params_draw(u32 *dl, s32 v) {
    u32 g = *dl;  // sp+16
    if (v < 5 && v >= 2) {
        ovlc_8011851C(&g, (s8)(v - 1), 0, 0);
    } else {
        u32 t;
        if (ovlc_801091F0() == 12)
            t = A_MODE12_PARAMS;
        else
            t = A_MODE_PARAMS + (u32)(ovlc_801091F0() * 3);
        ovlc_8011851C(&g, mem_s8(t), mem_s8(t + 1), mem_s8(t + 2));
    }
    *dl = g;
}

}  // namespace nm
