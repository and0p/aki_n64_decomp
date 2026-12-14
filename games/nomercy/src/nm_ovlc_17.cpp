// ovl_c (the menus) 0x801196E8-0x8011A81C: fixed parts of three menu screens, drawn by the screen drawer 0x8011A81C:
// the Pay Per View card header (three title rows, the left / right arrows and the 15-match strip, screen 15), the
// backdrop layers every screen draws (by layer kind), and the Survival results page (screen 24). Static decomp from the
// asm (ovl_c IDA build), not yet run against a recording; nothing calls these yet.
#include "nm_ovlc_17.h"
#include "nm_main_attires.h"  // extra_name_ptr, attire_appearance_byte60
#include "nm_strings.h"       // string_get_a
#include "nm_ovla_03.h"       // text_draw_fit
#include "nm_ovla_06.h"       // tex_fetch_split

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_A3DCC        = 0x800A3DCC,  // u8 x 4: the Survival run's wins by pin fall, by submission, by TKO, and losses
                                  //   (from the labels drawn beside them; a guess)
    A_A3E31        = 0x800A3E31,  // s8: camera fly-in stage (nm_ovlc_03); non-zero = no backdrop layers
    A_PPV_MATCH    = 0x800A5710,  // s8: the Pay Per View card's current match (guess, nm_ovla_15)
    A_A403A        = 0x800A403A,  // u16: the roster word of the wrestler on the results page
    A_FALL_TIME    = 0x800A84C0,  // s16 fall 0's minutes (shown as hours:minutes here), +2 s16 seconds
    A_A895B        = 0x800A895B,  // s8: that wrestler's attire
    A_PPV_CARD     = 0x800BD5A8,  // Pay Per View card, 34-byte entries (match_rules.md); u8 +30 tested here
    // ovl_c data
    T_LABELS       = 0x8014A694,  // u16[3]: header row label images 0x4849, 0x484B, 0x484A
    T_ARROWS       = 0x8014A69C,  // u16[2]: arrow images 0x45AD (left), 0x45AC (right)
    T_ARROW_RECTS  = 0x8014A6A0,  // s32[2][4]: their screen rects {x0, y0, x1, y1}: {40, 60, 65, 78}, {425, 60, 450, 78}
    T_ARROW_VTX    = 0x8014A2A0,  // 4 vertices (G_VTX source; zero in the image, so filled in at run time)
    T_TWO_DIGITS   = 0x8014A6C0,  // char[10][3]: "00", "01", ... "09"
    S_RESULT       = 0x80154BD4,  // "RESULT"
    S_TIME         = 0x80154BDC,  // "Time"
    S_COLON        = 0x80154BE4,  // ":"
    S_MARKS        = 0x80154BE8,  // "Marks"
    S_PIN_FALL     = 0x80154BF0,  // "Pin Fall"
    S_SUBMIT       = 0x80154BFC,  // "Submit"
    S_TKO          = 0x80154C04,  // "TKO"
    S_LOSE         = 0x80154C0C,  // "LOSE"
    // ovl_c bss
    A_158160       = 0x80158160,  // s32: the value on the last results row (beside image 473; a score / time?)
    A_PPV_TEXT_0   = 0x80158170,  // char[]: header row 0's text (filled at run time)
    A_PPV_TEXT_1   = 0x80158186,  // char[]: header row 1's text (filled at run time)
    A_15819C       = 0x8015819C,  // u8: the cursor of 1054 in Pay Per View; row 2 shows extra name [it]
    A_15819D       = 0x8015819D,  // u8: matches on the card (guess: strip markers past it are drawn at half alpha)
    A_MARKS        = 0x8015829C,  // s32: the "Marks" value (a number key)
    A_1595B2       = 0x801595B2,  // u16: 1 or 2 (meaning not known; nm_ovlc_09); screen 15 skips layer 2 when set
    A_15A0B4       = 0x8015A0B4,  // u32: an item array (s8 +76 of item 0 is the byte action 1124 clears on screen 24)
};

// Display lists in RAM, as the original writes them (KSEG0 bit stripped).
enum : u32 {
    DL_WAVE_SETUP  = 0x000F3748,  // 0x800F3748 (ovl_a): render mode before text / image strips (nm_ovla_03)
    DL_SPRITE_SETUP = 0x000F3780, // 0x800F3780 (ovl_a): render mode for the image drawers (nm_ovla_03)
    DL_BG_SCREEN2  = 0x0014A360,  // 0x8014A360 (ovl_c): layer set-up for layer kind 2
    DL_BG_SHADE_PPV = 0x0014A010, // 0x8014A010: the shade for kind 4 when the card match's byte +30 is set
    DL_BG_SHADE_2  = 0x0014A080,  // 0x8014A080: the shade for kind 2
    DL_BG_SHADE    = 0x00149FD8,  // 0x80149FD8: the shade for the other kinds
};
// The per-kind layer lists 0x80154BC0 (jump table): kind 0 -> 0x8014A048, 1 -> 0x8014A110, 2 -> 0x8014A1B8,
// 3 -> 0x8014A148, 4 -> 0x8014A180.
constexpr u32 kKindDl[5] = {0x0014A048, 0x0014A110, 0x0014A1B8, 0x0014A148, 0x0014A180};

// Emits one 8-byte command at *dl.
inline void put(u32 *dl, u32 w0, u32 w1) {
    const u32 p = *dl;
    *dl = p + 8;
    mem_w32(p, w0);
    mem_w32(p + 4, w1);
}

// A G_MODIFYVTX G_MWO_POINT_XYSCREEN word: x << 2 in the high half, (y << 2) & 0xFFFF in the low (the original's
// sll 18 / sll 18, srl 16).
inline u32 xy(s32 x, s32 y) { return ((u32)x << 18) | (((u32)y << 18) >> 16); }

// A two-digit number's text key: the "0N" string below 10, else the number itself (text_draw_fit's key >= 0).
inline s32 two_digits(s32 v) { return v < 10 ? (s32)(T_TWO_DIGITS + (u32)(v * 3)) : v; }

}  // namespace

// N64 0x801196E8: the Pay Per View card's header (screen 15, when 0x801595B2 is non-zero; after menu_backdrop_draw
// kind 4). G_SETENVCOLOR 0x000000FF, render mode 0x00504240. Then three rows i = 0-2 (x = 160 + 45i, y = 23 + 15i,
// top = 20 + 15i): a half-alpha white bar (G_MODIFYVTX colours 0xFFFFFF80 and corners (x - 10, top)-(480, y), one
// G_TRI2) after G_DL 0x800F3748; image 0x4846 over (0, y - 6)-(x, y + 6); the row's label image T_LABELS[i] over
// (x - 80, y - 10)-(x - 15, y + 5); and in prim colour 0x006FFFFF the row's text centred on (310, top), at most
// 280 x 13: row 0 the string 0x80158170, row 1 0x80158186, row 2 extra name [u8 0x8015819C]. Then image 0x4847
// over (0, 78)-(480, 90), the two arrows (T_ARROWS: CI4 16 x 16 textures with their TLUTs, 4 vertices from 0x8014A2A0
// placed on T_ARROW_RECTS), and the match strip of 15 markers (image 0x4858), i = 0-14: the current match
// (s8 0x800A5710) wide over (70 + 22i, 60)-(110 + 22i, 76) with its name (ovlc_801131CC(match)) centred on
// (90 + 22i, 68) at most 38 x 12; earlier matches small and upside down over (75 + 22i, 72)-(90 + 22i, 64); later
// ones upside down over (90 + 22i, 72)-(105 + 22i, 64), at alpha 0xFF while i < u8 0x8015819D, else 0x80.
void ppv_card_header_draw(u32 *dl) {
    u32 p = *dl;
    s32 x = 160;    // s7
    s32 y = 23;     // s6
    s32 top = 20;   // sp+60
    u32 text = 0;   // fp: set on every row (rows 0-2)

    put(&p, 0xFB000000, 0x000000FF);  // G_SETENVCOLOR
    put(&p, 0xE200001C, 0x00504240);  // G_SETOTHERMODE_L (render mode)
    for (s32 i = 0; i < 3; i++) {
        put(&p, 0xFC51FEA3, 0x44FE773B);  // G_SETCOMBINE
        put(&p, 0xE200001C, 0x00504240);  // G_SETOTHERMODE_L
        put(&p, 0xDE000000, DL_WAVE_SETUP);  // G_DL
        put(&p, 0xFA000000, 0xFFFFFF80);  // G_SETPRIMCOLOR
        put(&p, 0x02100000, 0xFFFFFF80);  // G_MODIFYVTX RGBA, vertex 0
        put(&p, 0x02100002, 0xFFFFFF80);  //   vertex 1
        put(&p, 0x02100004, 0xFFFFFF80);  //   vertex 2
        put(&p, 0x02100006, 0xFFFFFF80);  //   vertex 3
        put(&p, 0x02180000, xy(x - 10, top));  // G_MODIFYVTX XYSCREEN, vertex 0
        put(&p, 0x02180002, xy(480, top));     //   vertex 1
        put(&p, 0x02180004, xy(x - 10, y));    //   vertex 2
        put(&p, 0x02180006, xy(480, y));       //   vertex 3
        put(&p, 0x07000206, 0x00000604);  // G_TRI2 (0, 1, 3), (0, 3, 2)
        put(&p, 0xE7000000, 0);           // G_RDPPIPESYNC
        put(&p, 0xFC5196A3, 0x112CFE7F);  // G_SETCOMBINE
        put(&p, 0xFA000000, 0x000000FF);  // G_SETPRIMCOLOR
        ovlc_80114294(&p, 0x4846, 0, y - 6, x, y + 6, 255);
        ovlc_80114294(&p, mem_u16(T_LABELS + (u32)(i * 2)), x - 80, y - 10, x - 15, y + 5, 255);
        if (i == 1)
            text = A_PPV_TEXT_1;
        else if (i >= 2) {
            if (i == 2)
                text = extra_name_ptr(mem_u8(A_15819C));
        } else if (i == 0)
            text = A_PPV_TEXT_0;
        const s32 row_top = top;
        x += 45;
        y += 15;
        top += 15;
        put(&p, 0xFA000000, 0x006FFFFF);  // G_SETPRIMCOLOR (blue text)
        text_draw_fit(&p, (s32)text, 310, row_top, 255, 48, 280, 13);
    }

    put(&p, 0xFA000000, 0x000000FF);  // G_SETPRIMCOLOR
    ovlc_80114294(&p, 0x4847, 0, 78, 480, 90, 255);
    put(&p, 0xFC5196A3, 0x112CFE7F);  // G_SETCOMBINE
    for (s32 j = 0; j < 2; j++) {
        u32 img, tlut;  // sp+36, sp+40
        if (tex_fetch_split(mem_u16(T_ARROWS + (u32)(j * 2)), &img, &tlut) == 0)
            continue;
        const u32 r = T_ARROW_RECTS + (u32)(j * 16);
        put(&p, 0xFD100000, tlut);        // G_SETTIMG RGBA 16b (the TLUT)
        put(&p, 0xE8000000, 0);           // G_RDPTILESYNC
        put(&p, 0xF5000100, 0x07000000);  // G_SETTILE tile 7, tmem 0x100
        put(&p, 0xE6000000, 0);           // G_RDPLOADSYNC
        put(&p, 0xF0000000, 0x0703C000);  // G_LOADTLUT tile 7, 16 colours
        put(&p, 0xE7000000, 0);           // G_RDPPIPESYNC
        put(&p, 0xFD500000, img);         // G_SETTIMG CI 16b (the texels, block-loaded)
        put(&p, 0xF5500000, 0x07080200);  // G_SETTILE tile 7
        put(&p, 0xE6000000, 0);           // G_RDPLOADSYNC
        put(&p, 0xF3000000, 0x0703F800);  // G_LOADBLOCK
        put(&p, 0xE7000000, 0);           // G_RDPPIPESYNC
        put(&p, 0xF5400200, 0x00080200);  // G_SETTILE tile 0 CI4
        put(&p, 0xF2000000, 0x0003C03C);  // G_SETTILESIZE 16 x 16
        put(&p, 0x01004008, T_ARROW_VTX); // G_VTX 4 vertices
        put(&p, 0x02180000, xy(mem_s32(r + 0), mem_s32(r + 4)));   // G_MODIFYVTX XYSCREEN (x0, y0)
        put(&p, 0x02180002, xy(mem_s32(r + 8), mem_s32(r + 4)));   //   (x1, y0)
        put(&p, 0x02180004, xy(mem_s32(r + 0), mem_s32(r + 12)));  //   (x0, y1)
        put(&p, 0x02180006, xy(mem_s32(r + 8), mem_s32(r + 12)));  //   (x1, y1)
        put(&p, 0x02140000, 0);           // G_MODIFYVTX ST, vertex 0: (0, 0)
        put(&p, 0x02140002, 0x02000000);  //   vertex 1: (16, 0)
        put(&p, 0x02140004, 0x00000200);  //   vertex 2: (0, 16)
        put(&p, 0x02140006, 0x02000200);  //   vertex 3: (16, 16)
        put(&p, 0x07000206, 0x00000604);  // G_TRI2
        put(&p, 0xE7000000, 0);           // G_RDPPIPESYNC
    }

    // The match strip. Registers: s1 / s2 the current marker's x0 / x1, s0 its text x (and the later markers' x0),
    // s3 the earlier markers' x0, s4 the later markers' x1; all step by 22.
    s32 cur_x0 = 70, cur_x1 = 110, mid = 90, early_x0 = 75, late_x1 = 105;
    for (s32 i = 0; i < 15; i++) {
        const s32 cur = mem_s8(A_PPV_MATCH);
        if (i == cur) {
            ovlc_80114294(&p, 0x4858, cur_x0, 68 - 8, cur_x1, 68 + 8, 255);
            late_x1 += 22;
            const u32 name = ovlc_801131CC(mem_s8(A_PPV_MATCH));
            text_draw_fit(&p, (s32)name, mid, 68, 255, 48, 38, 12);
            early_x0 += 22;
        } else {
            if (i < cur)
                ovlc_80114294(&p, 0x4858, early_x0, 68 + 4, mid, 64, 255);
            else
                ovlc_80114294(&p, 0x4858, mid, 68 + 4, late_x1, 64,
                              (s32)(((u32)-(s32)(i < (s32)mem_u8(A_15819D)) & 0xFF) | 0x80));
            late_x1 += 22;
            early_x0 += 22;
        }
        cur_x1 += 22;
        cur_x0 += 22;
        mid += 22;
    }
    *dl = p;
}

// N64 0x80119F1C: a screen's backdrop layer of kind `kind` (0-5; the screen drawer 0x8011A81C passes the screen in
// `screen`: kinds 0, 2, 5 on screens 2-4; 5 with screen -1 on 41 when u8 0x800A9461 < 6; 1, 2 on most set-up screens;
// 2 on 13; 2, 3 on 15 and 24, or only 4 on 15 when 0x801595B2 is set). Always G_DL 0x800F3780. Unless the fly-in stage
// s8 0x800A3E31 is set or kind is 5: G_DL 0x8014A360 for kind 2, else 0x800F3748; G_SETENVCOLOR 0xFFFFFF00,
// render mode 0x00504240; prim colour 0x20 and a shade list (0x8014A010 for kind 4 when the current card match's
// byte +30 is set, else 0x8014A080 for kind 2, 0x80149FD8 otherwise); the kind's list from kKindDl (kinds 0-4); then
// ovlc_80118424(kind). Then by kind: 2 -> ovlc_8011846C(screen), unless the fly-in is on or (screen 15 and
// 0x801595B2 set); 1 -> ovlc_80118E4C(screen); 5 -> ovlc_801189A8(screen - 2), or -1 when screen < 0 or the
// fly-in is on.
void menu_backdrop_draw(u32 *dl, s32 kind, s32 screen) {
    u32 p = *dl;
    put(&p, 0xDE000000, DL_SPRITE_SETUP);  // G_DL
    if (mem_s8(A_A3E31) == 0 && kind != 5) {
        if (kind == 2)
            put(&p, 0xDE000000, DL_BG_SCREEN2);  // G_DL
        else
            put(&p, 0xDE000000, DL_WAVE_SETUP);  // G_DL
        put(&p, 0xFB000000, 0xFFFFFF00);  // G_SETENVCOLOR
        put(&p, 0xE200001C, 0x00504240);  // G_SETOTHERMODE_L
        if (kind == 4 && mem_u8(A_PPV_CARD + 34u * (u32)(s32)mem_s8(A_PPV_MATCH) + 30) != 0) {
            put(&p, 0xFA000000, 0x00000020);  // G_SETPRIMCOLOR
            put(&p, 0xDE000000, DL_BG_SHADE_PPV);  // G_DL
        } else {
            put(&p, 0xFA000000, 0x00000020);  // G_SETPRIMCOLOR
            if (kind == 2)
                put(&p, 0xDE000000, DL_BG_SHADE_2);  // G_DL
            else
                put(&p, 0xDE000000, DL_BG_SHADE);    // G_DL
        }
        if ((u32)kind < 5)
            put(&p, 0xDE000000, kKindDl[kind]);  // G_DL
        if (kind != 5)
            ovlc_80118424(&p, kind);
    }
    if (kind == 2) {
        if (mem_s8(A_A3E31) == 0 && (screen != 15 || mem_u16(A_1595B2) == 0))
            ovlc_8011846C(&p, screen);
    } else if (kind < 3) {
        if (kind == 1)
            ovlc_80118E4C(&p, screen);
    } else if (kind == 5) {
        s32 index = -1;
        if (screen >= 0 && mem_s8(A_A3E31) == 0)
            index = screen - 2;
        ovlc_801189A8(&p, index);
    }
    *dl = p;
}

// N64 0x8011A250: the Survival results page (screen 24, after menu_backdrop_draw kinds 2 and 3). Render mode
// 0x00504240, combiner 0xFC5196A3 / 0x112CFE7F, prim 0xFF; "RESULT" centred on (130, 75) (at most 90 x 18) and the
// wrestler's name string_get_a(u16 0x800A403A, s8 0x800A895B) on (140, 110) (140 x 18), both text flags 0x8030; the
// portrait image 17843 + (s8)attire_appearance_byte60(roster, attire) over (105, 140)-(165, 180). Then, flags 48:
// "Time" at (250, 80) and H:MM:SS from fall 0's s16 minutes 0x800A84C0 (/ 60 and % 60, two digits each, at 320 / 350)
// and seconds 0x800A84C2 (at 380), with ":" at 335 / 365; "Marks" (250, 95) and the number s32 0x8015829C at 350;
// "Pin Fall", "Submit", "TKO", "LOSE" at y 110 / 125 / 140 / 155 with the u8 counts 0x800A3DCC-CF at x 350; image
// 473 over (220, 160)-(278, 190) and beside it at (350, 175) s32 0x80158160, or (0x80158160 / 60) * (61 - b) when
// b = s8 +76 of the item array *0x8015A0B4 is > 0.
void survival_results_draw(u32 *dl) {
    u32 p = *dl;
    put(&p, 0xE200001C, 0x00504240);  // G_SETOTHERMODE_L
    put(&p, 0xFC5196A3, 0x112CFE7F);  // G_SETCOMBINE
    put(&p, 0xFA000000, 0x000000FF);  // G_SETPRIMCOLOR
    text_draw_fit(&p, (s32)S_RESULT, 130, 75, 255, 0x8030, 90, 18);

    const s16 minutes = (s16)mem_u16(A_FALL_TIME);
    const s32 roster = mem_u16(A_A403A);
    const s32 attire = mem_s8(A_A895B);
    const s32 secs = mem_s16(A_FALL_TIME + 2);  // s7
    const s32 pins = mem_u8(A_A3DCC);           // fp
    const s32 hours_q = minutes / 60;
    const s32 hh = (s16)hours_q;                       // s5
    const s32 mm = (s16)(minutes - hours_q * 60);      // s6
    const s32 submits = mem_u8(A_A3DCC + 1);    // sp+52
    const s32 tkos = mem_u8(A_A3DCC + 2);       // sp+60
    const s32 losses = mem_u8(A_A3DCC + 3);     // sp+68

    text_draw_fit(&p, (s32)string_get_a(roster, attire), 140, 110, 255, 0x8030, 140, 18);
    ovlc_80114294(&p, (u16)((s8)attire_appearance_byte60(roster, attire) + 17843), 105, 140, 165, 180, 255);
    text_draw_fit(&p, (s32)S_TIME, 250, 80, 255, 48, 60, 15);
    text_draw_fit(&p, two_digits(hh), 320, 80, 255, 48, 30, 15);
    text_draw_fit(&p, (s32)S_COLON, 335, 80, 255, 48, 20, 15);
    text_draw_fit(&p, two_digits(mm), 350, 80, 255, 48, 30, 15);
    text_draw_fit(&p, (s32)S_COLON, 365, 80, 255, 48, 20, 15);
    text_draw_fit(&p, two_digits(secs), 380, 80, 255, 48, 30, 15);
    text_draw_fit(&p, (s32)S_MARKS, 250, 95, 255, 48, 60, 15);
    text_draw_fit(&p, mem_s32(A_MARKS), 350, 95, 255, 48, 60, 15);
    text_draw_fit(&p, (s32)S_PIN_FALL, 250, 110, 255, 48, 60, 15);
    text_draw_fit(&p, pins, 350, 110, 255, 48, 60, 15);
    text_draw_fit(&p, (s32)S_SUBMIT, 250, 125, 255, 48, 60, 15);
    text_draw_fit(&p, submits, 350, 125, 255, 48, 60, 15);
    text_draw_fit(&p, (s32)S_TKO, 250, 140, 255, 48, 60, 15);
    text_draw_fit(&p, tkos, 350, 140, 255, 48, 60, 15);
    text_draw_fit(&p, (s32)S_LOSE, 250, 155, 255, 48, 60, 15);
    text_draw_fit(&p, losses, 350, 155, 255, 48, 60, 15);
    ovlc_80114294(&p, 473, 220, 160, 278, 190, 255);

    const s32 b = mem_s8(mem_u32(A_15A0B4) + 76);
    s32 value;
    if (b > 0)
        value = (s32)((u32)(mem_s32(A_158160) / 60) * (u32)(61 - b));  // mult, low word
    else
        value = mem_s32(A_158160);
    text_draw_fit(&p, value, 350, 175, 255, 48, 60, 15);
    *dl = p;
}

}  // namespace nm
