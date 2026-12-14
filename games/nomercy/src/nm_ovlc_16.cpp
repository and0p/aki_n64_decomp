// ovl_c (menus, match set-up) set-up screen display lists (0x8011851C-0x801196E8): the screen header (a 128x32 title
// graphic plus a 96 / 128 x 16 subtitle), the three-card mode picker with its two arrow icons, and the set-up tab bar
// (MATCH / PLAYER / ARENA / RULES / BELT, ORDER / NUMBER in Royal Rumble ...) whose page depends on the game mode.
// Static decomp from the asm, not yet run against a recording; nothing calls these yet.
//
// All four build F3DEX2 display lists at *dl the same way: fetch a CI4 texture by resource id (tex_fetch_split), load
// its 16-colour palette and texels, set tile 0 up, load the 4 vertices at 0x8014A2A0 (G_VTX) and then move them with
// G_MODIFYVTX (screen x / y in pixels << 2, texture s / t in texels << 5) before one G_QUAD (0,1,3)(0,3,2). Vertex
// order: v0 top-left, v1 top-right, v2 bottom-left, v3 bottom-right.
#include "nm_ovlc_16.h"
#include "nm_ovla_03.h"  // text_draw_fit
#include "nm_ovla_06.h"  // tex_fetch_split
#include "nm_ovlc_03.h"  // game_mode_get

namespace nm {

namespace {

enum : u32 {
    // Overlay data (ovl_c).
    DL_SETUP_PHYS = 0x0014A3B8,    // G_DL target: the physical address of 0x8014A3B8 (a set-up display list)
    VTX_QUAD = 0x8014A2A0,         // 4 vertices loaded by G_VTX before the G_MODIFYVTX commands
    HDR_TEX_IDS = 0x8014A60C,      // u16[16] header texture ids by index: 0 none, 17555-17568
    HDR_QUAD_TITLE = 0x8014A5DC,   // s16[8] {x0, y0, s0, t0, x1, y1, s1, t1}: (45,8)-(173,39), 128x32 texels
    HDR_QUAD_SUB_W = 0x8014A5EC,   // s16[8]: (178,18)-(305,33), 128x16 texels (wide subtitle)
    HDR_QUAD_SUB = 0x8014A5FC,     // s16[8]: (178,18)-(273,33), 96x16 texels
    CARD_TEX_IDS = 0x8014A62C,     // u16[5]: 17555, 17556, 17557 (cards), 17837, 17836 (icons)
    CARD_XY = 0x8014A638,          // s16[5][4] {x0, y0, x1, y1} per card / icon
    CARD_ST_CARD = 0x8014A660,     // s16[4] {s0, t0, s1, t1} = 0,0,128,32
    CARD_ST_ICON = 0x8014A668,     // s16[4] = 0,0,16,16
    TAB_ARROW_XY = 0x8014A670,     // s32[2][4] {x0, y0, x1, y1}: (34,39)-(56,57) and (433,39)-(455,57)
    TAB_ARROW_IDS = 0x8014A690,    // u16[2]: 17837, 17836 (the same two icons as the card picker's)
    DL_TAB_SETUP_PHYS = 0x000F3748,  // G_DL target: physical 0x800F3748 (text_draw_fit also emits it: sprite set-up)

    // Tab lists, 52-byte entries (see setup_tabs_draw_page).
    TABS_PAGE0 = 0x80149924,  // 5: MATCH 7, PLAYER 6, ARENA 5, RULES 21, BELT 12 (x 95..395, width 60)
    TABS_PAGE1 = 0x80149A28,  // 6: ORDER 7, NUMBER 9, PLAYER 6, ARENA 5, RULES 21, BELT 12 (x 90..400, width 49)
    TABS_PAGE2 = 0x80149BFC,  // 5: MATCH 7, NUMBER 9, ARENA 5, RULES 21, BELT 12 (x 95..395, width 60)
    TABS_PAGE3 = 0x80149D00,  // 2: ARENA 5, RULES 21 (x 165, 325, width 100)
    TABS_PAGE4 = 0x80149B60,  // 3: MATCH 7, RULES 21, BELT 12 (x 130, 245, 360, width 100)
    TAB_LABEL = 0, TAB_X = 32, TAB_SCREEN = 36, TAB_SHAPE_ON = 40, TAB_SHAPE_OFF = 44, TAB_MAX_W = 48, TAB_SIZE = 52,

    // Menu globals.
    A_158168 = 0x80158168,  // s8: non-zero lets screen 21 (RULES) show the tab bar in King of the Ring
    A_1595B2 = 0x801595B2,  // u16: Pay Per View shows its tab bar only while this is 1
};

// Set-up screen ids the tab bar marks (the `screen` argument; one tab per screen).
enum : s32 { SCR_ARENA = 5, SCR_PLAYER = 6, SCR_MATCH = 7, SCR_NUMBER = 9, SCR_BELT = 12, SCR_RULES = 21 };

inline void dl_put(u32 &g, u32 w0, u32 w1) {
    mem_w32(g, w0);
    mem_w32(g + 4, w1);
    g += 8;
}

// G_MODIFYVTX word 1 for G_MWO_POINT_XYSCREEN (shift 18) or G_MWO_POINT_ST (shift 21): `hi` in the upper half, `lo`
// in the lower (sll n / srl 16 | sll n).
inline u32 vtx_pair(s32 hi, s32 lo, u32 shift) { return (((u32)lo << shift) >> 16) | ((u32)hi << shift); }

// The palette + CI4 texel load and tile set-up shared by setup_header_draw and mode_cards_draw: 15 commands for a
// w x h CI4 texture (palette `tlut`, texels `img`, KSEG0 addresses written as they are). Tiles clamp in s and t.
void dl_ci4_load(u32 &g, u32 img, u32 tlut, s32 w, s32 h) {
    dl_put(g, 0xFD100000u, tlut);         // G_SETTIMG RGBA16 width 1 (the palette)
    dl_put(g, 0xE8000000u, 0);            // G_RDPTILESYNC
    dl_put(g, 0xF5000100u, 0x07000000u);  // G_SETTILE tile 7, tmem 0x100
    dl_put(g, 0xE6000000u, 0);            // G_RDPLOADSYNC
    dl_put(g, 0xF0000000u, 0x0703C000u);  // G_LOADTLUT tile 7, 16 colours
    dl_put(g, 0xE7000000u, 0);            // G_RDPPIPESYNC
    dl_put(g, 0xFD500000u, img);          // G_SETTIMG CI16 width 1
    dl_put(g, 0xF5500000u, 0x07080200u);  // G_SETTILE CI16 tile 7, clamp s / t
    dl_put(g, 0xE6000000u, 0);            // G_RDPLOADSYNC
    const s32 words = w / 16;             // bgez / +15 / sra 4: 64-bit words per CI4 line
    const s32 num = (words > 0) ? words + 2047 : 2048;
    s32 texels = (s32)((u32)(w * h) >> 2) - 1;  // mult / srl 2 / -1
    if (!(texels < 2048)) texels = 2047;
    const u32 dxt = (words > 0) ? ((u32)(num / words) & 0xFFF) : ((u32)num & 0xFFF);
    dl_put(g, 0xF3000000u, ((((u32)texels & 0xFFF) << 12) | 0x07000000u) | dxt);  // G_LOADBLOCK tile 7
    dl_put(g, 0xE7000000u, 0);                                                     // G_RDPPIPESYNC
    dl_put(g, ((u32)w << 5) | 0xF5400000u, 0x00080200u);  // G_SETTILE CI4 tile 0, line w/16, clamp s / t
    dl_put(g, 0xF2000000u, ((((u32)(w - 1) << 2) & 0xFFF) << 12) | (((u32)(h - 1) << 2) & 0xFFF));  // G_SETTILESIZE
    dl_put(g, 0xE7000000u, 0);  // G_RDPPIPESYNC
}

}  // namespace

// N64 0x8011851C: the set-up screen header. Calls G_DL 0x8014A3B8 (physical 0x0014A3B8) once, then draws up to two
// textured quads: pass 0 the title, texture HDR_TEX_IDS[title] as a 128x32 CI4 image at (45,8)-(173,39); pass 1 the
// subtitle, HDR_TEX_IDS[subtitle] at (178,18), 128x16 when wide_subtitle != 0 (to x 305) else 96x16 (to x 273). A pass
// whose table id is 0 or whose texture does not resolve emits nothing. The caller (0x8011846C) passes three signed
// bytes from a per-screen table at 0x8014A5B8.
//   Per pass (192 bytes): dl_ci4_load, G_VTX 4 from 0x8014A2A0, 8 G_MODIFYVTX from the quad table, G_QUAD.
void setup_header_draw(u32 *dl, s8 title, s8 subtitle, s8 wide_subtitle) {
    u32 g = *dl;
    dl_put(g, 0xDE000000u, DL_SETUP_PHYS);  // G_DL (push)
    for (s32 pass = 0; pass < 2; pass++) {
        s32 w, h;
        s8 index;
        if (pass == 0) {
            index = title;
            w = 128;
            h = 32;
        } else {
            index = subtitle;
            w = (wide_subtitle != 0) ? 128 : 96;
            h = 16;
        }
        const u16 id = mem_u16(HDR_TEX_IDS + (u32)((s32)index * 2));  // sll 24 / sra 23: signed byte index
        if (id == 0) continue;
        u32 img, tlut;  // sp+16, sp+20
        if (tex_fetch_split(id, &img, &tlut) == 0) continue;
        dl_ci4_load(g, img, tlut, w, h);
        dl_put(g, 0x01004008u, VTX_QUAD);  // G_VTX 4 vertices into v0
        u32 q;
        if (pass == 0)
            q = HDR_QUAD_TITLE;
        else
            q = (wide_subtitle != 0) ? HDR_QUAD_SUB_W : HDR_QUAD_SUB;
        // q: s16 {x0, y0, s0, t0, x1, y1, s1, t1}.
        const s32 x0 = mem_s16(q + 0), y0 = mem_s16(q + 2), s0 = mem_s16(q + 4), t0 = mem_s16(q + 6);
        const s32 x1 = mem_s16(q + 8), y1 = mem_s16(q + 10), s1 = mem_s16(q + 12), t1 = mem_s16(q + 14);
        dl_put(g, 0x02180000u, vtx_pair(x0, y0, 18));  // G_MODIFYVTX XYSCREEN v0
        dl_put(g, 0x02180002u, vtx_pair(x1, y0, 18));  // v1
        dl_put(g, 0x02180004u, vtx_pair(x0, y1, 18));  // v2
        dl_put(g, 0x02180006u, vtx_pair(x1, y1, 18));  // v3
        dl_put(g, 0x02140000u, vtx_pair(s0, t0, 21));  // G_MODIFYVTX ST v0
        dl_put(g, 0x02140002u, vtx_pair(s1, t0, 21));  // v1
        dl_put(g, 0x02140004u, vtx_pair(s0, t1, 21));  // v2
        dl_put(g, 0x02140006u, vtx_pair(s1, t1, 21));  // v3
        dl_put(g, 0x07000206u, 0x00000604u);           // G_QUAD (0,1,3) (0,3,2)
    }
    *dl = g;
}

// N64 0x801189A8: the three-card picker (caller 0x80119F1C passes its cursor - 2, or -1). Calls G_DL 0x8014A3B8
// once, then for i = 0..4 draws CARD_TEX_IDS[i] at CARD_XY[i]: cards 0-2 (17555, 17556, 17557, 128x32 texels drawn
// 92x17, stepped up and right: (258,185), (289,170), (320,155)) and the two 16x16 icons 17837 at (232,185)-(257,205)
// and 17836 at (413,155)-(438,175). Each is preceded by G_SETPRIMCOLOR alpha 255 when sel >= 0 and (i == sel or
// i >= 3), else alpha 128 (dimmed; with sel < 0 the icons dim too). A missing texture skips that item.
//   Per item (200 bytes): G_SETPRIMCOLOR, dl_ci4_load, G_VTX 4 from 0x8014A2A0, 8 G_MODIFYVTX, G_QUAD.
void mode_cards_draw(u32 *dl, s32 sel) {
    u32 g = *dl;
    dl_put(g, 0xDE000000u, DL_SETUP_PHYS);  // G_DL (push)
    for (s32 i = 0; i < 5; i++) {
        u32 img, tlut;  // sp+16, sp+20
        if (tex_fetch_split(mem_u16(CARD_TEX_IDS + (u32)(i * 2)), &img, &tlut) == 0) continue;
        u32 alpha = 128;
        if (sel >= 0 && ((i == sel) | !(i < 3))) alpha = 255;
        dl_put(g, 0xFA000000u, alpha);  // G_SETPRIMCOLOR 0,0,0,alpha
        s32 w, h;
        if (i < 3) {
            w = 128;
            h = 32;
        } else {
            w = 16;
            h = 16;
        }
        dl_ci4_load(g, img, tlut, w, h);
        dl_put(g, 0x01004008u, VTX_QUAD);  // G_VTX 4 vertices into v0
        const u32 xy = CARD_XY + (u32)(i * 8);
        const u32 st = (i < 3) ? CARD_ST_CARD : CARD_ST_ICON;
        const s32 x0 = mem_s16(xy + 0), y0 = mem_s16(xy + 2), x1 = mem_s16(xy + 4), y1 = mem_s16(xy + 6);
        const s32 s0 = mem_s16(st + 0), t0 = mem_s16(st + 2), s1 = mem_s16(st + 4), t1 = mem_s16(st + 6);
        dl_put(g, 0x02180000u, vtx_pair(x0, y0, 18));  // G_MODIFYVTX XYSCREEN v0
        dl_put(g, 0x02180002u, vtx_pair(x1, y0, 18));  // v1
        dl_put(g, 0x02180004u, vtx_pair(x0, y1, 18));  // v2
        dl_put(g, 0x02180006u, vtx_pair(x1, y1, 18));  // v3
        dl_put(g, 0x02140000u, vtx_pair(s0, t0, 21));  // G_MODIFYVTX ST v0
        dl_put(g, 0x02140002u, vtx_pair(s1, t0, 21));  // v1
        dl_put(g, 0x02140004u, vtx_pair(s0, t1, 21));  // v2
        dl_put(g, 0x02140006u, vtx_pair(s1, t1, 21));  // v3
        dl_put(g, 0x07000206u, 0x00000604u);           // G_QUAD (0,1,3) (0,3,2)
    }
    *dl = g;
}

// N64 0x80118E4C: the set-up tab bar for the current game mode (game_mode_get, 0x800A9578); `screen` is the set-up
// screen shown, whose tab is highlighted. Picks the page of setup_tabs_draw_page (jump table 0x80154B40):
//   0 Exhibition, 4 Guest Referee, 5, 6: page 0 (MATCH PLAYER ARENA RULES BELT)
//   1 Royal Rumble: page 1 (ORDER NUMBER PLAYER ARENA RULES BELT)
//   3 King of the Ring: page 2 (MATCH NUMBER ARENA RULES BELT) on screens 5, 7, 9, 12, and on 21 only while
//     0x80158168 != 0 (table 0x80154B60 on screen - 5); other screens draw no bar
//   2 Pay Per View: page 4 (MATCH RULES BELT) on screens 7, 12, 21 while u16 0x801595B2 == 1; else no bar
//   7 Survival: page 3 (ARENA RULES)
//   8 and up (Championship ...): no bar.
void setup_tabs_draw(u32 *dl, s32 screen) {
    u32 g = *dl;  // sp+16
    switch ((u32)game_mode_get()) {
    case 0:
    case 4:
    case 5:
    case 6:
        setup_tabs_draw_page(&g, screen, 0);
        break;
    case 1:
        setup_tabs_draw_page(&g, screen, 1);
        break;
    case 7:
        setup_tabs_draw_page(&g, screen, 3);
        break;
    case 3:
        switch ((u32)(screen - 5)) {
        case SCR_RULES - 5:
            if (mem_s8(A_158168) == 0) break;
            // fall through
        case SCR_ARENA - 5:
        case SCR_MATCH - 5:
        case SCR_NUMBER - 5:
        case SCR_BELT - 5:
            setup_tabs_draw_page(&g, screen, 2);
            break;
        default:
            break;
        }
        break;
    case 2:
        if (mem_u16(A_1595B2) != 1) break;
        if (screen == SCR_BELT || screen == SCR_MATCH || screen == SCR_RULES) setup_tabs_draw_page(&g, screen, 4);
        break;
    default:
        break;
    }
    *dl = g;
}

// N64 0x80118F78: draws one page of the set-up tab bar with the tab for `screen` highlighted.
//   Set-up: G_SETOTHERMODE_L render mode 0x00504240 (G_RM_XLU_SURF, G_RM_XLU_SURF2), G_SETCOMBINE FC5196A3 112CFE7F,
//   G_SETPRIMCOLOR alpha 255.
//   Two arrow icons (TAB_ARROW_IDS 17837 at (34,39)-(56,57), 17836 at (433,39)-(455,57)): each a 16x16 CI4 texture
//   loaded with fixed commands and drawn as a quad (G_VTX 0x8014A2A0, G_MODIFYVTX x / y from TAB_ARROW_XY (s32
//   words), s / t 0..16), then G_RDPPIPESYNC. A missing texture skips that icon.
//   Page list (jump table 0x80154BA8, page 0-4; see TABS_PAGE*). Each 52-byte entry: +0 the label string (passed to
//   text_draw_fit as its key), +32 s32 centre x, +36 s32 the screen id of the tab, +40 / +44 pointers to two s32[8]
//   vertex offset lists {x, y} x 4 (the tab's "on" and "off" shapes), +48 s32 the label's maximum width. Per tab:
//     G_SETCOMBINE FC51FEA3 44FE773B; G_SETPRIMCOLOR alpha 96 for the BELT tab (screen 12) when ovlc_801370A4()
//     returns 0, else alpha 255 (guess: belts not available dims it);
//     two quads, shape +44 then shape +40: G_DL 0x800F3748, G_MODIFYVTX RGBA of all 4 vertices 0xA0A0A0FF (light)
//     when the shape matches the tab's state (+44 for a tab that is not `screen`, +40 for the one that is) else
//     0x404040FF (dark), G_MODIFYVTX x / y = (centre x + dx, dy + 48), G_QUAD;
//     G_RDPPIPESYNC; the label via text_draw_fit at (centre x, 48), scale 255, flags 0x2430 for the highlighted tab
//     else 0x2030, clamped to (max width, 10); G_RDPPIPESYNC.
// The caller (setup_tabs_draw) only passes pages 0-4. For page >= 5 the original falls through with s4 / fp (the list
// and count) left over from its caller; the decomp draws no list then.
void setup_tabs_draw_page(u32 *dl, s32 screen, s32 page) {
    u32 g = *dl;  // sp+40
    dl_put(g, 0xE200001Cu, 0x00504240u);  // G_SETOTHERMODE_L shift 3 len 29: render mode XLU_SURF / XLU_SURF2
    dl_put(g, 0xFC5196A3u, 0x112CFE7Fu);  // G_SETCOMBINE
    dl_put(g, 0xFA000000u, 255);          // G_SETPRIMCOLOR 0,0,0,255
    for (s32 i = 0; i < 2; i++) {
        u32 img, tlut;  // sp+32, sp+36
        if (tex_fetch_split(mem_u16(TAB_ARROW_IDS + (u32)(i * 2)), &img, &tlut) == 0) continue;
        const u32 xy = TAB_ARROW_XY + (u32)(i * 16);
        dl_put(g, 0xFD100000u, tlut);         // G_SETTIMG RGBA16 width 1 (the palette)
        dl_put(g, 0xE8000000u, 0);            // G_RDPTILESYNC
        dl_put(g, 0xF5000100u, 0x07000000u);  // G_SETTILE tile 7, tmem 0x100
        dl_put(g, 0xE6000000u, 0);            // G_RDPLOADSYNC
        dl_put(g, 0xF0000000u, 0x0703C000u);  // G_LOADTLUT tile 7, 16 colours
        dl_put(g, 0xE7000000u, 0);            // G_RDPPIPESYNC
        dl_put(g, 0xFD500000u, img);          // G_SETTIMG CI16 width 1
        dl_put(g, 0xF5500000u, 0x07080200u);  // G_SETTILE CI16 tile 7, clamp s / t
        dl_put(g, 0xE6000000u, 0);            // G_RDPLOADSYNC
        dl_put(g, 0xF3000000u, 0x0703F800u);  // G_LOADBLOCK tile 7, 64 words, dxt 0x800 (16x16 CI4)
        dl_put(g, 0xE7000000u, 0);            // G_RDPPIPESYNC
        dl_put(g, 0xF5400200u, 0x00080200u);  // G_SETTILE CI4 tile 0, line 1, clamp s / t
        dl_put(g, 0xF2000000u, 0x0003C03Cu);  // G_SETTILESIZE 0,0 to 15,15
        dl_put(g, 0x01004008u, VTX_QUAD);     // G_VTX 4 vertices into v0
        const s32 x0 = (s32)mem_u32(xy + 0), y0 = (s32)mem_u32(xy + 4);
        const s32 x1 = (s32)mem_u32(xy + 8), y1 = (s32)mem_u32(xy + 12);
        dl_put(g, 0x02180000u, vtx_pair(x0, y0, 18));  // G_MODIFYVTX XYSCREEN v0
        dl_put(g, 0x02180002u, vtx_pair(x1, y0, 18));  // v1
        dl_put(g, 0x02180004u, vtx_pair(x0, y1, 18));  // v2
        dl_put(g, 0x02180006u, vtx_pair(x1, y1, 18));  // v3
        dl_put(g, 0x02140000u, 0x00000000u);           // G_MODIFYVTX ST v0 (0, 0)
        dl_put(g, 0x02140002u, 0x02000000u);           // v1 (16, 0)
        dl_put(g, 0x02140004u, 0x00000200u);           // v2 (0, 16)
        dl_put(g, 0x02140006u, 0x02000200u);           // v3 (16, 16)
        dl_put(g, 0x07000206u, 0x00000604u);           // G_QUAD (0,1,3) (0,3,2)
        dl_put(g, 0xE7000000u, 0);                     // G_RDPPIPESYNC
    }

    u32 list = 0;   // s4
    s32 count = 0;  // fp (see the header: page >= 5 reads the caller's leftovers in the original)
    switch ((u32)page) {
    case 0: list = TABS_PAGE0; count = 5; break;
    case 1: list = TABS_PAGE1; count = 6; break;
    case 2: list = TABS_PAGE2; count = 5; break;
    case 3: list = TABS_PAGE3; count = 2; break;
    case 4: list = TABS_PAGE4; count = 3; break;
    default: break;
    }

    for (s32 n = 0; n < count; n++) {
        const u32 e = list + (u32)(n * TAB_SIZE);
        dl_put(g, 0xFC51FEA3u, 0x44FE773Bu);  // G_SETCOMBINE
        if (ovlc_801370A4() == 0 && (s32)mem_u32(e + TAB_SCREEN) == SCR_BELT)
            dl_put(g, 0xFA000000u, 96);   // G_SETPRIMCOLOR alpha 96 (BELT tab dimmed)
        else
            dl_put(g, 0xFA000000u, 255);  // G_SETPRIMCOLOR alpha 255
        for (s32 k = 0; k < 2; k++) {
            dl_put(g, 0xDE000000u, DL_TAB_SETUP_PHYS);  // G_DL (push)
            const bool is_screen = (s32)mem_u32(e + TAB_SCREEN) == screen;
            const bool light = (k == 0) ? !is_screen : is_screen;
            const u32 rgba = light ? 0xA0A0A0FFu : 0x404040FFu;
            dl_put(g, 0x02100000u, rgba);  // G_MODIFYVTX RGBA v0
            dl_put(g, 0x02100002u, rgba);  // v1
            dl_put(g, 0x02100004u, rgba);  // v2
            dl_put(g, 0x02100006u, rgba);  // v3
            const u32 shape = (k == 0) ? mem_u32(e + TAB_SHAPE_OFF) : mem_u32(e + TAB_SHAPE_ON);
            for (u32 v = 0; v < 4; v++) {
                const s32 dx = (s32)mem_u32(shape + v * 8), dy = (s32)mem_u32(shape + v * 8 + 4);
                const s32 cx = (s32)mem_u32(e + TAB_X);
                // G_MODIFYVTX XYSCREEN v: (centre x + dx, dy + 48)
                dl_put(g, 0x02180000u | (v * 2), (((u32)(dy + 48) << 18) >> 16) | ((u32)(cx + dx) << 18));
            }
            dl_put(g, 0x07000206u, 0x00000604u);  // G_QUAD (0,1,3) (0,3,2)
        }
        dl_put(g, 0xE7000000u, 0);  // G_RDPPIPESYNC
        const bool on = (s32)mem_u32(e + TAB_SCREEN) == screen;
        text_draw_fit(&g, (s32)(e + TAB_LABEL), (s32)mem_u32(e + TAB_X), 48, 255, on ? 0x2430u : 0x2030u,
                      (s32)mem_u32(e + TAB_MAX_W), 10);
        dl_put(g, 0xE7000000u, 0);  // G_RDPPIPESYNC
    }
    *dl = g;
}

}  // namespace nm
