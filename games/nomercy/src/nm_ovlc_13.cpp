// ovl_c (the menus) 0x80114CBC-0x80115E0C: the wrestler-select screen's match card panel (slot frames, portraits,
// names, player labels, title-holder marks and match-style decorations, or the "n / total" pick counter), a fitted
// string drawer, a 32 x 16 icon drawer and the match title line. Static decomp from the asm (ovl_c IDA build), not
// yet run against a recording; nothing calls these yet.
#include "nm_ovlc_13.h"
#include "nm_main_attires.h"  // attire_appearance_byte60, wrestler_roster_word, string_get
#include "nm_ovla_02.h"       // img_blit_texrect, img_draw_scaled
#include "nm_ovla_03.h"       // text_draw_fit
#include "nm_ovla_04.h"       // text_id_string
#include "nm_ovla_05.h"       // res_acquire
#include "nm_ovla_06.h"       // dl_load_tex_id_rows
#include "nm_ovlc_03.h"       // game_mode_get

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_SCREEN = 0x800457A4,        // s16: the current menu screen (index of the 312-byte records at 0x80158360)
    A_LINEUP_COUNT = 0x800457AC,  // s32: line-up length / round (compared with entrants - 2 in King of the Ring:
                                  //      the final; 4 in Championship Royal Rumble kind; meaning a guess)
    A_TITLE_RECS = 0x800A3EB0,    // 7 x 52 bytes: title records (u8 +2 / +3 holders' wrestler indexes, +4 / +5
                                  //      their attires)
    A_CATEGORY = 0x800A957C,      // u32: the match category word (match_rules.md)
    A_WRESTLERS_9582 = 0x800A9582,     // s16: number of wrestlers in the match
    A_ENTRANT_COUNT_958A = 0x800A958A, // s16: number of entrants (King of the Ring)
    A_SLOTS = 0x800A95A0,         // 12-byte selection slots: s16 +0 roster word (<= 0 not chosen yet), u8 +2 attire,
                                  //      u8 +3 the slot's player label (0 CPU?, 1-4 controller? a guess)
    A_TITLE = 0x800AA084,         // s32: the title at stake (-1 none)
    A_PICK_SLOT = 0x800BD948,     // s32: the selection slot being chosen now (reset with the slots)
    // ovl_c data / bss
    A_PICK_FRAMES = 0x80149058,   // 2 x {x0, y0, x1, y1}: the pick counter's two frames (326,30)-(440,106),
                                  //      (326,100)-(440,176)
    A_PICK_PORTRAIT = 0x80149078, // {x0, y0, x1, y1}: (338,40)-(428,96), the cursor wrestler's portrait
    A_PICK_BOX = 0x80149088,      // {x0, y0, x1, y1}: (338,110)-(428,166), the empty box under it
    A_PULSE = 0x80149FB4,         // s32: highlight pulse, ping-pongs -11..11 (ovlc_80114798 steps it)
    T_LABELS = 0x80149FBC,        // u16[6]: player label textures 17834, 17826, 17828, 17830, 17832, 0 (by label)
    T_LABELS_HI = 0x80149FC8,     // u16[6]: their highlight masks 17835, 17827, 17829, 17831, 17833, 0
    T_STYLE_BADGE = 0x8014A4E4,   // 8 x {x0, y0, x1, y1}: where texture 17822 goes, by match style 0-7
    A_SCREENS = 0x80158360,       // 43 x 312-byte screen records
    S_SLASH = 0x80154B0C,         // "/"
};

// Screen record and item record fields (nm_ovlc_03.cpp).
enum : u32 {
    SCR_CURSOR = 4,               // s16: focused item
    SCR_ITEMS = 20,               // u32: the item records (136 bytes each)
    SCR_SIZE = 312,
    IT_ATTIRE = 96,               // u16: on the roster pages, the item's attire (low 2 bits)
    IT_ROSTER = 98,               // u16: on the roster pages, the item's roster word
    IT_SIZE = 136,
};

// A text resource (nm_ovla_03.cpp).
enum : u32 { T_BITMAP = 4, T_PITCH = 12, T_ROWS = 14, T_INK = 16 };

// Textures drawn here (file ids; what they show is read off the layout, not seen).
enum : u16 {
    TEX_FRAME_MASK = 17818,       // a slot's frame (mask, tinted)
    TEX_BOX = 17820,              // an empty portrait box / frame
    TEX_BOX_GLOW = 17821,         // its pulsing highlight (mask)
    TEX_STYLE_BADGE = 17822,      // the match-style badge (a "VS"? a guess)
    TEX_PARTNER_LINK = 17838,     // drawn between two partners' frames (tag / handicap)
    TEX_REFEREE = 17839,          // guest-referee label (a guess: drawn only for styles 5-7)
    TEX_REFEREE_GLOW = 17840,     // its mask
    TEX_TITLE_MARK = 17841,       // drawn on a portrait of the holder of the title at stake
    TEX_PORTRAIT_0 = 17843,       // + an attire's appearance byte 60: the wrestler's portrait
};

inline u32 rd(u32 a) { return mem_u32(a); }

// The pulsing alpha: pulse * 5 - 128 as a byte.
inline u8 pulse_alpha() { return (u8)((u32)mem_s32(A_PULSE) * 5u - 128u); }

// The portrait texture of a roster word / attire: 17843 + (s8)appearance byte 60, as a u16.
inline u16 portrait_tex(s32 roster, s32 attire) {
    const s8 app = (s8)attire_appearance_byte60(roster, attire);
    return (u16)(app + TEX_PORTRAIT_0);
}

// The current screen's focused item: screens[*0x800457A4].items + cursor * 136.
inline u32 focus_item() {
    const u32 scr = A_SCREENS + (u32)((s32)mem_s16(A_SCREEN) * (s32)SCR_SIZE);
    return rd(scr + SCR_ITEMS) + (u32)((s32)mem_s16(scr + SCR_CURSOR) * (s32)IT_SIZE);
}

}  // namespace

// N64 0x80114CBC: the wrestler-select panel when the match has more wrestlers than boxes (ovlc_80114798 picks it
// when the card is not shown slot by slot): two tinted frames (17818, TLUT 3, colour 2, alpha 128) at
// 0x80149058 on vertex quads vtx and vtx + 64; the portrait of the wrestler under the cursor (the focused item's
// roster word +98 and attire +96 & 3) at 0x80149078; the pulsing highlight 17821 (TLUT 0, colour 4) on quad
// vtx + 128 and the box 17820 at 0x80149088; then G_RDPPIPESYNC, G_SETENVCOLOR 0xFFFFFF00, G_SETPRIMCOLOR
// 0x91FF20FF and the counter "n / total": n = min(slot being chosen 0x800BD948 + 1, wrestlers 0x800A9582) at
// (365, 130) fitted in 35 x 16, "/" at (382, 140) and the total at (400, 145), all text flags 0x8030.
void match_card_pick_count_draw(u32 *dl, u32 vtx) {
    const u32 item = focus_item();
    u32 p = *dl;  // sp+40
    u32 r = A_PICK_FRAMES;
    for (s32 i = 0; i < 2; i++) {
        ovlc_80113DB4(&p, vtx, TEX_FRAME_MASK, 3, mem_s32(r), mem_s32(r + 4), mem_s32(r + 8), mem_s32(r + 12), 2,
                      128);
        r += 16;
        vtx += 64;
    }
    ovlc_80114294(&p, portrait_tex(mem_u16(item + IT_ROSTER), mem_u16(item + IT_ATTIRE) & 3),
                  mem_s32(A_PICK_PORTRAIT), mem_s32(A_PICK_PORTRAIT + 4), mem_s32(A_PICK_PORTRAIT + 8),
                  mem_s32(A_PICK_PORTRAIT + 12), 255);
    ovlc_80113DB4(&p, vtx, TEX_BOX_GLOW, 0, mem_s32(A_PICK_BOX), mem_s32(A_PICK_BOX + 4), mem_s32(A_PICK_BOX + 8),
                  mem_s32(A_PICK_BOX + 12), 4, pulse_alpha());
    ovlc_80114294(&p, TEX_BOX, mem_s32(A_PICK_BOX), mem_s32(A_PICK_BOX + 4), mem_s32(A_PICK_BOX + 8),
                  mem_s32(A_PICK_BOX + 12), 255);
    mem_w32(p + 0, 0xE7000000);   // G_RDPPIPESYNC
    mem_w32(p + 4, 0);
    mem_w32(p + 8, 0xFB000000);   // G_SETENVCOLOR
    mem_w32(p + 12, 0xFFFFFF00);
    mem_w32(p + 16, 0xFA000000);  // G_SETPRIMCOLOR
    mem_w32(p + 20, 0x91FF20FF);
    p += 24;
    s32 n = mem_s32(A_PICK_SLOT) + 1;
    const s32 total = mem_s16(A_WRESTLERS_9582);
    if (total < n)
        n = total;
    text_draw_fit(&p, n, 365, 130, 255, 0x8030, 35, 16);
    text_draw_fit(&p, (s32)S_SLASH, 382, 140, 255, 0x8030, 100, 100);
    text_draw_fit(&p, mem_s16(A_WRESTLERS_9582), 400, 145, 255, 0x8030, 35, 16);
    *dl = p;
}

// N64 0x80114FBC: the wrestler-select screen's match card: `count` slots, each with four 16-byte rectangles
// {x0, y0, x1, y1} from the tables `frames`, `portraits`, `names` and `labels` (ovlc_80114798 passes them by match
// style, e.g. 0x80149058 / 0x80149078 / 0x80149098 / 0x801490B8 for a single match), drawn on consecutive 64-byte
// vertex quads from vtx. `style` (0 single, 1 tag / Royal Rumble, 2 triple threat, 3 handicap, 5-7 guest referee
// single / triple / handicap; -1 none) places the style badge and decorations.
//  1. Each slot's frame: 17818 tinted with TLUT 3, colour 2 (colour 6 for slot 0 when style >= 5: the referee's
//     frame? a guess), alpha 128, at frames[i]; one quad each.
//  2. Each slot i (selection slot 0x800A95A0 + 12 i):
//     - chosen (roster word > 0): its portrait (17843 + attire appearance byte 60) at portraits[i]; when a title is
//       at stake (0x800AA084 >= 0) and this roster word / attire is its holder a (title record +2 / +4) or holder
//       b (+3 / +5), the title mark 17841 over the portrait moved down 9 pixels; then the wrestler's name
//       (string_get) centred in names[i], fitted to the portrait's width x 12, text flags 48. One quad is skipped
//       (vtx += 64) though nothing is drawn on it.
//     - not chosen: a player label: slot + 1 in game modes 2 (Pay Per View), 7 (Survival) and 8 (Championship),
//       else the slot's byte +3, cleared to 0 for an odd slot whose byte equals its partner's (slot - 1). The slot
//       being chosen (0x800BD948) shows the cursor wrestler's portrait (the focused item, as in
//       match_card_pick_count_draw) at portraits[i], the pulsing highlight 17821 (TLUT 0, colour 4) and the box
//       17820 grown by 9 / 6 pixels around it, then label texture T_LABELS[label] at names[i] with its highlight
//       T_LABELS_HI[label] (TLUT label + 4, colour 4, pulsing). Both highlights use the same quad (vtx is advanced
//       once, after the second); their colour and alpha are the same, so this shows nothing odd. Any other empty
//       slot: the label T_LABELS[label] at labels[i] and the box 17820 at portraits[i]; no quad used.
//  3. style >= 0: the style badge 17822 at 0x8014A4E4[style], then by style: 1 with category bit 0x2 (tag, not
//     Royal Rumble) the partner link 17838 at (372,70)-(398,80) and (372,125)-(398,135); 3 the link at
//     (372,70)-(398,80); 5 the referee label 17839 at (305,120)-(390,135) with its mask 17840 (TLUT 5, colour 6,
//     alpha 128) on the next quad; 6 the same at (305,82)-(390,97); 7 the link at (372,70)-(398,80) and the
//     referee label at (380,115)-(465,130). Styles 0, 2, 4: the badge only.
void match_card_slots_draw(u32 *dl, u32 vtx, s8 style, s8 count, u32 frames, u32 portraits, u32 names,
                           u32 labels) {
    u32 p = *dl;  // sp+40
    const u32 item = focus_item();  // sp+76
    // 1. The frames.
    if (count > 0) {
        const bool referee = style > 4;  // (style << 24) > 0x04000000
        u32 r = frames;
        for (s32 i = 0; i < count; i++) {
            const s32 color = (referee && i == 0) ? 6 : 2;
            ovlc_80113DB4(&p, vtx, TEX_FRAME_MASK, 3, mem_s32(r), mem_s32(r + 4), mem_s32(r + 8), mem_s32(r + 12),
                          color, 128);
            r += 16;
            vtx += 64;
        }
    }
    // 2. The slots.
    for (s32 i = 0; i < count; i++) {
        const u32 P = portraits + (u32)i * 16;  // s5 / s3 = P + 4
        const u32 N = names + (u32)i * 16;      // s7 / s4 = N + 12
        const u32 L = labels + (u32)i * 16;     // sp+116
        const u32 slot = A_SLOTS + (u32)i * 12;
        const s32 roster = mem_s16(slot);
        const u8 attire = mem_u8(slot + 2);     // sp+87
        if (roster > 0) {
            ovlc_80114294(&p, portrait_tex(roster, attire), mem_s32(P), mem_s32(P + 4), mem_s32(P + 8),
                          mem_s32(P + 12), 255);
            if (mem_s32(A_TITLE) >= 0) {
                bool holder = false;
                u32 t = A_TITLE_RECS + (u32)(mem_s32(A_TITLE) * 52);
                if (wrestler_roster_word(mem_u8(t + 2)) == roster) {
                    t = A_TITLE_RECS + (u32)(mem_s32(A_TITLE) * 52);
                    if (mem_u8(t + 4) == attire)
                        holder = true;
                }
                if (!holder) {
                    t = A_TITLE_RECS + (u32)(mem_s32(A_TITLE) * 52);
                    if (wrestler_roster_word(mem_u8(t + 3)) == roster) {
                        t = A_TITLE_RECS + (u32)(mem_s32(A_TITLE) * 52);
                        if (mem_u8(t + 5) == attire)
                            holder = true;
                    }
                }
                if (holder)
                    ovlc_80114294(&p, TEX_TITLE_MARK, mem_s32(P), mem_s32(P + 4) + 9, mem_s32(P + 8),
                                  mem_s32(P + 12) + 9, 255);
            }
            const s32 cx = (mem_s32(N) + mem_s32(N + 8)) / 2;
            const s32 cy = (mem_s32(N + 4) + mem_s32(N + 12)) / 2;
            vtx += 64;
            const s32 max_w = mem_s32(P + 8) - mem_s32(P);
            const u32 name = string_get((s16)roster, attire);
            text_draw_fit(&p, (s32)name, cx, cy, 255, 48, max_w, 12);
        } else {
            s32 label;
            const s32 mode = game_mode_get();
            if (mode == 2 || mode == 7 || mode == 8) {
                label = i + 1;
            } else {
                label = mem_u8(slot + 3);
                if (i & 1) {
                    const u8 partner = mem_u8(slot - 12 + 3);
                    label = label & -(s32)((u32)label != (u32)partner);
                }
            }
            if (i == mem_s32(A_PICK_SLOT)) {
                ovlc_80114294(&p, portrait_tex(mem_u16(item + IT_ROSTER), mem_u16(item + IT_ATTIRE) & 3),
                              mem_s32(P), mem_s32(P + 4), mem_s32(P + 8), mem_s32(P + 12), 255);
                ovlc_80113DB4(&p, vtx, TEX_BOX_GLOW, 0, mem_s32(P) - 9, mem_s32(P + 4) - 6, mem_s32(P + 8) + 9,
                              mem_s32(P + 12) + 6, 4, pulse_alpha());
                ovlc_80114294(&p, TEX_BOX, mem_s32(P) - 9, mem_s32(P + 4) - 6, mem_s32(P + 8) + 9,
                              mem_s32(P + 12) + 6, 255);
                const u32 off = (u32)label * 2;
                ovlc_80114294(&p, mem_u16(T_LABELS + off), mem_s32(N), mem_s32(N + 4), mem_s32(N + 8),
                              mem_s32(N + 12), 255);
                ovlc_80113DB4(&p, vtx, mem_u16(T_LABELS_HI + off), label + 4, mem_s32(N), mem_s32(N + 4),
                              mem_s32(N + 8), mem_s32(N + 12), 4, pulse_alpha());
                vtx += 64;
            } else {
                ovlc_80114294(&p, mem_u16(T_LABELS + (u32)label * 2), mem_s32(L), mem_s32(L + 4), mem_s32(L + 8),
                              mem_s32(L + 12), 255);
                ovlc_80114294(&p, TEX_BOX, mem_s32(P), mem_s32(P + 4), mem_s32(P + 8), mem_s32(P + 12), 255);
            }
        }
    }
    // 3. The style badge and decorations.
    if (style >= 0) {
        const u32 b = T_STYLE_BADGE + (u32)((s32)style << 4);
        ovlc_80114294(&p, TEX_STYLE_BADGE, mem_s32(b), mem_s32(b + 4), mem_s32(b + 8), mem_s32(b + 12), 255);
        switch ((s8)(style - 1)) {  // jump table 0x80154B10 (7 cases)
        case 0:  // style 1: tag (category bit 0x2; not the Royal Rumble)
            if (mem_u32(A_CATEGORY) & 0x2) {
                ovlc_80114294(&p, TEX_PARTNER_LINK, 372, 70, 398, 80, 255);
                ovlc_80114294(&p, TEX_PARTNER_LINK, 372, 125, 398, 135, 255);
            }
            break;
        case 2:  // style 3: handicap
            ovlc_80114294(&p, TEX_PARTNER_LINK, 372, 70, 398, 80, 255);
            break;
        case 4:  // style 5: guest referee, single
            ovlc_80114294(&p, TEX_REFEREE, 305, 120, 390, 135, 255);
            ovlc_80113DB4(&p, vtx, TEX_REFEREE_GLOW, 5, 305, 120, 390, 135, 6, 128);
            break;
        case 5:  // style 6: guest referee, triple threat
            ovlc_80114294(&p, TEX_REFEREE, 305, 82, 390, 97, 255);
            ovlc_80113DB4(&p, vtx, TEX_REFEREE_GLOW, 5, 305, 82, 390, 97, 6, 128);
            break;
        case 6:  // style 7: guest referee, handicap
            ovlc_80114294(&p, TEX_PARTNER_LINK, 372, 70, 398, 80, 255);
            ovlc_80114294(&p, TEX_REFEREE, 380, 115, 465, 130, 255);
            ovlc_80113DB4(&p, vtx, TEX_REFEREE_GLOW, 5, 380, 115, 465, 130, 6, 128);
            break;
        default:  // styles 0, 2, 4
            break;
        }
    }
    *dl = p;
}

// N64 0x801158A8: draws string `str` (an N64 address) at (x, y), vertically centred on y, and returns the drawn
// width (0 when str is 0 or its text is not ready; *dl is then left alone). The text resource is res_acquire(str,
// 0x30 | (flags & 0x40 ? 0x31 : 0) | (flags & 1 ? 0x8000 : 0)). Size: flags & 3 (either bit) scales it to height
// 15 and width ink * 22 / rows (the original traps when rows is 0); else ink x rows. A width over max_w is clamped
// to max_w (and drawn scaled). x: flags & 0x20 left edge, else flags & 0x10 right edge, else centre. flags & 0x80:
// G_SETPRIMCOLOR 0xD60006FF (red), else 0x000000FF. Unscaled: G_SETOTHERMODE_H G_TP_NONE and img_blit_texrect
// (pitch x rows); scaled: G_DL 0x800F3748, G_TP_PERSP and img_draw_scaled to the computed size.
s32 menu_string_draw(u32 *dl, u32 str, s32 x, s32 y, s32 max_w, u32 flags) {
    u32 p = *dl;  // sp+40
    if (str == 0)
        return 0;
    const u32 base = (u32)(-(s32)((flags & 0x40) != 0)) & 0x31;
    const u32 tflags = (flags & 1) ? (base | 0x8030) : (base | 0x30);
    const u32 t = res_acquire((s32)str, (s32)tflags);
    if (t == 0)
        return 0;
    bool scaled = false;  // t0
    s32 w, h;             // s0, a2
    if ((flags & 2) || (flags & 1)) {
        scaled = true;
        w = (mem_s16(t + T_INK) * 22) / mem_s16(t + T_ROWS);
        h = 15;
    } else {
        w = mem_s16(t + T_INK);
        h = mem_s16(t + T_ROWS);
    }
    if (max_w < w) {
        scaled = true;
        w = max_w;
    }
    s32 dx;
    if (flags & 0x20)
        dx = x;
    else if (flags & 0x10)
        dx = x - w;
    else
        dx = x - w / 2;
    mem_w32(p + 0, 0xFA000000);  // G_SETPRIMCOLOR
    mem_w32(p + 4, (flags & 0x80) ? 0xD60006FFu : 0x000000FFu);
    p += 8;
    if (!scaled) {
        mem_w32(p + 0, 0xE3000C00);  // G_SETOTHERMODE_H bit 19 = 0 (G_TP_NONE)
        mem_w32(p + 4, 0);
        p += 8;
        img_blit_texrect(&p, rd(t + T_BITMAP), 0, dx, y - h / 2, mem_s16(t + T_PITCH), mem_s16(t + T_ROWS),
                         mem_s16(t + T_PITCH), mem_s16(t + T_ROWS));
    } else {
        mem_w32(p + 0, 0xDE000000);  // G_DL 0x800F3748
        mem_w32(p + 4, 0x000F3748);
        mem_w32(p + 8, 0xE3000C00);  // G_SETOTHERMODE_H bit 19 = 1 (G_TP_PERSP)
        mem_w32(p + 12, 0x00080000);
        p += 16;
        img_draw_scaled(&p, rd(t + T_BITMAP), 0, dx, y - h / 2, mem_s16(t + T_INK), mem_s16(t + T_ROWS), w, h,
                        mem_s16(t + T_PITCH));
    }
    *dl = p;
    return w;
}

// N64 0x80115B34: draws icon `icon` of texture file 103 (a column of 16-row icons: rows icon * 16, 32 rows loaded
// with dl_load_tex_id_rows) as a G_TEXRECT (tile 0, s / t 0, scale 1.0) from (cx - 16, cy - 8) to (cx + 15,
// cy + 7). Nothing is drawn while the texture is not ready.
void menu_icon_draw(u32 *dl, s32 icon, s32 cx, s32 cy) {
    u32 p = *dl;  // sp+16
    const s32 x0 = cx - 16, x1 = cx + 15;
    const s32 y0 = cy - 8, y1 = cy + 7;
    if (dl_load_tex_id_rows(&p, icon << 4, 32, 103) != 0) {
        mem_w32(p + 0, 0xE4000000 | (((u32)(x1 << 2) & 0xFFF) << 12) | ((u32)(y1 << 2) & 0xFFF));  // G_TEXRECT
        mem_w32(p + 4, (((u32)(x0 << 2) & 0xFFF) << 12) | ((u32)(y0 << 2) & 0xFFF));
        mem_w32(p + 8, 0xE1000000);   // G_RDPHALF_1: s, t = 0
        mem_w32(p + 12, 0);
        mem_w32(p + 16, 0xF1000000);  // G_RDPHALF_2: dsdx, dtdy = 1.0
        mem_w32(p + 20, 0x04000400);
        p += 24;
    }
    *dl = p;
}

// N64 0x80115C28: draws the match's title line at (x, y) with menu_string_draw (max width 344, flags 3: scaled to
// height 15, centred). The text:
//  - category bit 0x100000: "Single Match" (0xF0F0) with bit 0x1, else "Tag Match" (0xF0F1);
//  - Championship (game mode 8) with category bit 0x200 and 0x800457AC == 4: "4Way Match" (0xF122);
//  - King of the Ring (mode 3) when 0x800457AC == entrants (0x800A958A) - 2 (the final): with a title at stake
//    (0x800AA084 >= 0) "<title> Championship Finals" (ovlc_80113314(title & 0xFF | 0x200)), else "Ladder Math
//    Finals" (0xF11A, bit 0x40), "Single Match Finals" (0xF118, bit 0x1) or "Tag Math Finals" (0xF119) (the
//    game's own spelling);
//  - another mode than 3 with a title at stake: "<title> Championship" (ovlc_80113314(title | 0x400));
//  - else by category bit: 0x40 "Ladder Match" (0xF0F5), 0x10 "Cage Match" (0xF0F4), 0x1 "Single Match", 0x4
//    "Triple Threat" (0xF0F2), 0x200 "Royal Rumble" (0xF0F6), 0x8 "Handicap Match" (0xF0F3), else "Tag Match".
// Nothing is drawn when the string is 0.
void match_title_draw(u32 *dl, s32 x, s32 y) {
    u32 p = *dl;  // sp+24
    const u32 cat = mem_u32(A_CATEGORY);
    u32 id;
    u32 str;
    if (cat & 0x100000) {
        id = (cat & 0x1) ? 0xF0F0 : 0xF0F1;
        goto by_id;
    }
    if (game_mode_get() == 8 && (mem_u32(A_CATEGORY) & 0x200) && mem_s32(A_LINEUP_COUNT) == 4) {
        id = 0xF122;
        goto by_id;
    }
    if (game_mode_get() == 3 && mem_s32(A_LINEUP_COUNT) == mem_s16(A_ENTRANT_COUNT_958A) - 2) {
        const s32 title = mem_s32(A_TITLE);
        if (title >= 0) {
            str = ovlc_80113314(((u32)title & 0xFF) | 0x200);
            goto draw;
        }
        const u32 c = mem_u32(A_CATEGORY);
        if (c & 0x40)
            id = 0xF11A;
        else if (c & 0x1)
            id = 0xF118;
        else
            id = 0xF119;
        goto by_id;
    }
    if (game_mode_get() != 3) {
        const s32 title = mem_s32(A_TITLE);
        if (title >= 0) {
            str = ovlc_80113314((u32)title | 0x400);
            goto draw;
        }
    }
    {
        const u32 c = mem_u32(A_CATEGORY);
        if (c & 0x40)
            id = 0xF0F5;
        else if (c & 0x10)
            id = 0xF0F4;
        else if (c & 0x1)
            id = 0xF0F0;
        else if (c & 0x4)
            id = 0xF0F2;
        else if (c & 0x200)
            id = 0xF0F6;
        else if (c & 0x8)
            id = 0xF0F3;
        else
            id = 0xF0F1;
    }
by_id:
    str = text_id_string(id);
draw:
    if (str != 0)
        menu_string_draw(&p, str, x, y, 344, 3);
    *dl = p;
}

}  // namespace nm
