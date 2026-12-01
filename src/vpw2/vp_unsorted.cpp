// vp_unsorted.cpp: see README.md. Ported by difference from src/nomercy/nm_unsorted.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// Pause menu sprite helpers. No address of their own: No Mercy has them as functions (pause_menu_item 0x800DA630,
// pause_menu_item_b 0x800DA6B4); here func_800E7374 does the same thing inline at every use.
// The pause menu's archive files 1300-1340 are loaded into 0x80158848 (u32 per file); 0x801573F8 + 4 x id is that
// array indexed by the file id itself. Per-id places: x u16 at 0x80150BC8 + 2 x id, y u16 at 0x80150C14 + 2 x id
// (0x801515F0 / 0x8015163C for id 1300).
static void pause_item_inline(u32 *dl, s16 image, s16 palette) {
    f32 y = (f32)(s32)mem_u16(0x80150C14 + 2u * (u32)(s32)image);
    f32 x = (f32)(s32)mem_u16(0x80150BC8 + 2u * (u32)(s32)image);
    dl_sprite(dl, mem_u32(0x801573F8 + 4u * (u32)(s32)image), mem_u32(0x801573F8 + 4u * (u32)(s32)palette), x, y);
}
// The cursor (file 1311 at 0x80158874, palette 1300) 16 pixels left of item `at`'s place.
static void pause_cursor_inline(u32 *dl, s16 at) {
    s32 x = (s32)mem_u16(0x80150BC8 + 2u * (u32)(s32)at) - 16;
    f32 y = (f32)(s32)mem_u16(0x80150C14 + 2u * (u32)(s32)at);
    dl_sprite(dl, mem_u32(0x80158874), mem_u32(0x80158848), (f32)x, y);
}

// N64 0x800E7374: appends the pause menu's sprites to the display list when `draw` is 1 (returns 1 either way); the
// same job as No Mercy's pause_menu_panel (0x800DA720). Sets the render mode / combiner first (1-cycle, point
// filter, no perspective). Main menu (0x80158838 0): 1312; row 1 1314 under g_match_type 0x1000 (grey when
// func_80128660 gives a nonzero mask, else row 1 is reopened, 0x8015883D = 0) or 1315; 1313 (grey under 0x2000);
// 1319 / 1318 by byte 0x800A4052; 1317 / 1316 by 0x8016C016 when (g_match_type & 0x20100) is 0x100, else 1316 grey;
// 1321 / 1320 by byte 0x800A4054 unless g_match_type 0x200 (1320 grey); the row's footer text (s16 table 0x80151688)
// and the cursor by the row's item (s16 table 0x80151694). Confirm box (0x80158838 1 / 2): 1329, 1330, 1327 for row 1
// (1326 under g_match_type 0x1000) or 1328 otherwise, the cursor by 1329 or 1330, footer 1324. Then always 1334 / 1336
// / 1332 (palettes 1333 / 1335 / 1331), 1322, 1323, and the pausing player's label 1306 and 1307 + n in palette
// 1302 + n. Ends with perspective on and bilinear filtering. Palette 1300 is normal, 1301 grey.
s32 func_800E7374(u32 *dl, s16 draw) {
    if (draw != 1)
        return 1;
    u32 p = *dl;
    mem_w32(p + 0, 0xE200001C);  // G_SETOTHERMODE_L (render mode)
    mem_w32(p + 4, 0x0F0A7008);
    mem_w32(p + 8, 0xFCFFFFFF);  // G_SETCOMBINE (texture)
    mem_w32(p + 12, 0xFFFCF279);
    mem_w32(p + 16, 0xE3000A01);  // G_SETOTHERMODE_H cycle type: 1-cycle
    mem_w32(p + 20, 0);
    mem_w32(p + 24, 0xE3001201);  // G_SETOTHERMODE_H texture filter: point
    mem_w32(p + 28, 0);
    mem_w32(p + 32, 0xE3000C00);  // G_SETOTHERMODE_H texture perspective: off
    mem_w32(p + 36, 0);
    *dl = p + 40;
    if (mem_s16(0x80158838) == 0) {  // the main menu (No Mercy's A_PAUSE_CONFIRM 0)
        pause_item_inline(dl, 1312, 1300);
        s16 row1;
        s16 row1_pal = 1300;
        if (g_match_type & 0x1000) {
            row1 = 1314;
            if ((u8)func_80128660() != 0)
                row1_pal = 1301;  // grey
            else
                mem_w8(0x8015883D, 0);  // ? row 1 opened again (the row-open table 0x8015883C, entry 1)
        } else {
            row1 = 1315;
        }
        pause_item_inline(dl, row1, row1_pal);
        pause_item_inline(dl, 1313, (g_match_type & 0x2000) ? 1301 : 1300);
        pause_item_inline(dl, mem_u8(0x800A4052) == 0 ? 1319 : 1318, 1300);  // row 3 by its option byte
        if ((g_match_type & 0x20100) == 0x100)
            pause_item_inline(dl, mem_s16(0x8016C016) != 0 ? 1317 : 1316, 1300);  // row 4 by its option halfword
        else
            pause_item_inline(dl, 1316, 1301);
        if (g_match_type & 0x200)
            pause_item_inline(dl, 1320, 1301);
        else
            pause_item_inline(dl, mem_u8(0x800A4054) == 0 ? 1321 : 1320, 1300);  // row 5 by its option byte
        // The cursor row (No Mercy's A_PAUSE_CURSOR) picks the footer text and the item the cursor sits by.
        pause_item_inline(dl, mem_s16(0x80151688 + 2u * (u32)(s32)mem_s16(0x8015883A)), 1300);
        pause_cursor_inline(dl, mem_s16(0x80151694 + 2u * (u32)(s32)mem_s16(0x8015883A)));
    } else {  // the confirm box
        pause_item_inline(dl, 1329, 1300);
        pause_item_inline(dl, 1330, 1300);
        s16 q;
        // The original compares the row with the `draw` register, which is 1 here.
        if (mem_s16(0x8015883A) != draw)
            q = 1328;
        else
            q = (g_match_type & 0x1000) ? 1326 : 1327;
        pause_item_inline(dl, q, 1300);
        pause_cursor_inline(dl, mem_s16(0x80158838) == 1 ? 1329 : 1330);
        pause_item_inline(dl, 1324, 1300);
    }
    pause_item_inline(dl, 1334, 1333);
    pause_item_inline(dl, 1336, 1335);
    pause_item_inline(dl, 1332, 1331);
    pause_item_inline(dl, 1322, 1300);
    pause_item_inline(dl, 1323, 1300);
    // The pausing pad (No Mercy's A_PAUSE_PLAYER) picks the label and its palette.
    pause_item_inline(dl, 1306, (s16)(mem_u16(0x80158846) + 1302));
    u16 player = mem_u16(0x80158846);
    pause_item_inline(dl, (s16)(player + 1307), (s16)(player + 1302));
    p = *dl;
    mem_w32(p + 0, 0xE3000C00);  // G_SETOTHERMODE_H texture perspective: on
    mem_w32(p + 4, 0x00080000);
    mem_w32(p + 8, 0xE3001201);  // G_SETOTHERMODE_H texture filter: bilinear
    mem_w32(p + 12, 0x00002000);
    *dl = p + 16;
    return 1;
}

// N64 0x800E8948: the caption for wrestler slot `slot` (text from the slot's character, func_800140CC, and `id`).
// Asked again for the slot already shown (0x801599E0), marks it as wanted (0x801599E2 = 1) when that slot is valid.
// For another slot: clears 0x801599D4 (-1) and 0x801599E2; a caption already made (0x801599DC) is freed first, with
// 0x801599E0 set to 4 (no slot), and this call does no more; otherwise the slot is recorded and the caption made
// (text_create, flags 48). Called from the camera code with the halfword 0x800A44D0 + 2 x slot as `id`.
void func_800E8948(s16 slot, s16 id) {
    s16 cur = mem_s16(0x801599E0);
    if (cur == slot) {
        if (cur >= 0)
            mem_w16(0x801599E2, 1);
        return;
    }
    u32 text = mem_u32(0x801599DC);
    mem_w16(0x801599D4, 0xFFFF);
    mem_w16(0x801599E2, 0);
    if (text != 0) {
        mem_w16(0x801599E0, 4);
        func_80009278(text);
        mem_w32(0x801599DC, 0);
    } else {
        mem_w16(0x801599E0, (u16)slot);
        s16 ch = func_800140CC(slot);
        u32 str = func_80009A7C(ch, id);
        mem_w32(0x801599DC, text_create(str, 48));
    }
}

// N64 0x800E8A08: the music track for the match's winner: the highest slot whose bit is set in the cause word
// 0x8009D5DC (bits 0-3), its character (func_800140CC; 0 with no bit set) and that character's track
// (func_80009F44), kept when it is 22-31 and 18 otherwise (also 18 for a character id <= 0).
s32 func_800E8A08() {
    s16 slot = -1;
    u32 cause = mem_u32(0x8009D5DC);
    for (u32 i = 0; i < 4; i++) {
        if (cause & (1u << i))
            slot = (s16)i;
    }
    s16 ch;
    if (slot < 0)
        ch = 0;
    else
        ch = func_800140CC(slot);
    if (ch <= 0)
        return 18;
    s32 track = func_80009F44(ch);
    if ((u16)(track - 22) >= 10)
        track = 18;
    return (s16)track;
}

// N64 0x800E97CC: sets up the four HUD message quads (the 36-byte records at 0x8015D6F0 that hud_draw_bars plays):
// no frames left, targets x 240 / y 120 / alpha 0, at x 240.0 / y 120.0 / alpha 0, scales 2.4 / 1.8, tint white;
// each gets its sprite (0x8015D620 + 52 n, hud_sprite_alloc mode 2) and its screen node (0x8015D2B0 + 220 n, kind 5,
// layer 0, on the draw list) with view x ortho: guLookAtF eye (0, 240, -1) at (0, 240, 0) up (0, -1, 0) times guOrthoF
// 0-480 x 0-240, near -1, far 10; the node's entry is hidden (bit 0x80) with +0x24 -5000 and +0x20 100.
void func_800E97CC() {
    for (u32 i = 0; i < 4; i++) {
        u32 q = 0x8015D6F0 + 36u * i;  // the quad record (No Mercy's A_MSG_SLOTS)
        mem_w16(q + 8, 240);   // target x
        mem_w8(q + 6, 0);      // frames left
        mem_w16(q + 4, 0);     // ? +4
        mem_w32(q + 12, 0);    // alpha 0.0f
        mem_wf32(q + 16, 240.0f);  // x
        mem_w8(q + 7, 0);      // target alpha
        mem_w16(q + 10, 120);  // target y
        mem_w8(q + 32, 255);   // tint r, g, b
        mem_w8(q + 33, 255);
        mem_w8(q + 34, 255);
        mem_wf32(q + 20, 120.0f);  // y
        mem_wf32(q + 24, 2.4f);    // x scale (0x4019999A)
        mem_wf32(q + 28, 1.8f);    // y scale (0x3FE66666)
        hud_sprite_alloc(0x8015D620 + 52u * i, 2);
        u32 node = 0x8015D2B0 + 220u * i;
        node_init(node, 5, 0.0f, 0.0f, 0.0f);
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        f32 ortho[16], view[16], m[16];
        mtx_mul4(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
        mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
        mtx_mul(view, ortho, m);  // the original writes the product straight into the node's matrix (node + 156)
        for (u32 k = 0; k < 16; k++)
            mem_wf32(node + 156 + 4u * k, m[k]);
        u32 obj = mem_u32(node + 0x14);  // its draw-list entry; word +0 bit 0x80 hides it
        mem_w8(node + 0x19, 1);
        mem_w32(obj, mem_u32(obj) | 0x80);
        mem_wf32(mem_u32(node + 0x14) + 0x24, -5000.0f);  // 0xC59C4000
        mem_wf32(mem_u32(node + 0x14) + 0x20, 100.0f);
    }
}

// N64 0x800EA7F4: draws one step of a timed HUD event: two text sprites, nodes[0] with sprite nodes[1] and
// nodes[2] (its shadow / second layer) with sprite nodes[3], at (240, 194), anchors 0.5, scale 1.2, white. Returns 1
// at once if the first node is hidden. By `step`: 0-5 both fade in (alpha 95 + 32 x step); 6-8 both full;
// 9-17 the second's green and blue drop by 30 a step from 255; 18-77 the second is red (green, blue 0);
// 78-80 both white again; 81-89 the second fades to red again; 90-119 red; 120-122 both fade out (alpha 255 - 90 x
// (step - 120)) with the second red; from 123 both drawn at alpha 0 and hidden, and 1 is returned (0 otherwise).
s32 func_800EA7F4(const u32 *nodes, s32 step) {
    u32 node_a = nodes[0];
    u32 sprite_a = nodes[1];
    u32 node_b = nodes[2];
    u32 sprite_b = nodes[3];
    if (mem_u32(mem_u32(node_a + 20)) & 0x80)  // the first node's entry is hidden
        return 1;
    HudTextStyle st = {240, 194, 0.5f, 0.5f, 1.2f, 1.2f, 255, 255, 255, 255};  // 1.2f: 0x3F99999A
    s32 s = (s16)step;
    if (s < 6) {
        st.a = (u8)(s * 32 + 95);
        hud_text(node_a, sprite_a, &st);
        hud_text(node_b, sprite_b, &st);
        return 0;
    }
    if (s < 9) {
        hud_text(node_a, sprite_a, &st);
        hud_text(node_b, sprite_b, &st);
        return 0;
    }
    if (s < 18) {
        hud_text(node_a, sprite_a, &st);
        u8 c = (u8)~((s - 9) * 30);
        st.g = c;
        st.b = c;
        hud_text(node_b, sprite_b, &st);
        return 0;
    }
    if (s < 78) {
        hud_text(node_a, sprite_a, &st);
        st.g = 0;
        st.b = 0;
        hud_text(node_b, sprite_b, &st);
        return 0;
    }
    if (s < 81) {
        hud_text(node_a, sprite_a, &st);
        hud_text(node_b, sprite_b, &st);
        return 0;
    }
    if (s < 90) {
        hud_text(node_a, sprite_a, &st);
        u8 c = (u8)~((s - 81) * 30);
        st.g = c;
        st.b = c;
        hud_text(node_b, sprite_b, &st);
        return 0;
    }
    if (s < 120) {
        hud_text(node_a, sprite_a, &st);
        st.g = 0;
        st.b = 0;
        hud_text(node_b, sprite_b, &st);
        return 0;
    }
    if (s < 123) {
        st.a = (u8)~((s - 120) * 90);
        hud_text(node_a, sprite_a, &st);
        st.g = 0;
        st.b = 0;
        hud_text(node_b, sprite_b, &st);
        return 0;
    }
    st.a = 0;
    hud_text(node_a, sprite_a, &st);
    st.g = 0;
    st.b = 0;
    hud_text(node_b, sprite_b, &st);
    u32 r = mem_u32(node_a + 20);
    mem_w32(r, mem_u32(r) | 0x80);
    r = mem_u32(node_b + 20);
    mem_w32(r, mem_u32(r) | 0x80);
    return 1;
}

// Inlined in func_800EAA28 (no N64 address of its own): after texture_load, picks the colour channel (0 red,
// 1 green, 2 blue: shifts from the s8 table 0x80152018) holding the highest 5-bit value in the sprite's 16-entry
// palette (+36; 0xFFFF entries skipped, ties keep the first), tints the palette by it (hud_tint_text) and writes
// the header of the sprite's per-frame list (+24): render mode 0x00504240, combiner 0xFC121824 / 0xFF33FFFF,
// G_CYC_1CYCLE. (The same pick as hud_quad_reset at 0x800E9418, without its brightest-colour store.)
static void hud_sprite_tint(u32 sprite) {
    s32 best = 0;
    u32 ch = 0;
    u32 pal = mem_u32(sprite + 36);
    for (u32 e = 0; e < 16; e++) {
        u16 c = mem_u16(pal);
        pal += 2;
        if (c == 0xFFFF)
            continue;
        for (u32 k = 0; k < 3; k++) {
            s32 v = ((s32)c >> (mem_s8(0x80152018 + k) & 31)) & 0x1F;
            if (best < v) {
                best = v;
                ch = k;
            }
        }
    }
    hud_tint_text(mem_u32(sprite + 36), (u8)ch);
    u32 dl = mem_u32(sprite + 24);
    mem_w32(dl, 0xE200001C);  // G_SETOTHERMODE_L render mode 0x00504240
    mem_w32(dl + 4, 0x00504240);
    mem_w32(dl + 8, 0xFC121824);  // G_SETCOMBINE
    mem_w32(dl + 12, 0xFF33FFFF);
    mem_w32(dl + 16, 0xE3000A01);  // G_SETOTHERMODE_H G_CYC_1CYCLE
    mem_w32(dl + 20, 0);
}

// Inlined in func_800EAA28 (no N64 address of its own; the same sequence as pause_menu / results_screen_build):
// a screen node (kind 5, at the origin) attached to layer 0 and the draw list, its matrix guLookAtF eye (0, 240, -1)
// at (0, 240, 0) up (0, -1, 0) times guOrthoF 0..480 x 0..240, -1..10; byte +0x19 = 1, its display record (+0x14)
// hidden (bit 0x80 of the first word) with +0x24 -5000 and +0x20 100.
static void hud_screen_node(u32 node) {
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(node, 0);
    draw_list_add_unique(node);
    f32 proj[16], view[16], m[16];
    mtx_mul4(proj, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(view, proj, m);  // the original writes the product straight into the node's matrix (node + 156)
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 156 + 4 * i, m[i]);
    u32 disp = mem_u32(node + 20);  // node + 0x14: the display record
    mem_w8(node + 25, 1);           // node + 0x19
    mem_w32(disp, mem_u32(disp) | 0x80);
    mem_wf32(mem_u32(node + 20) + 36, -5000.0f);  // 0xC59C4000
    mem_wf32(mem_u32(node + 20) + 32, 100.0f);
}

// Inlined in func_800EAA28 (no N64 address of its own): binds a loaded texture record {texture, palette} to a
// sprite: copies the two words to sprite +32 / +36, texture_load(sprite, 0, 0), then clears them again.
static void hud_sprite_bind(u32 sprite, u32 rec) {
    mem_w32(sprite + 32, mem_u32(rec));
    mem_w32(sprite + 36, mem_u32(rec + 4));
    texture_load(sprite, 0, 0);
    mem_w32(sprite + 32, 0);
    mem_w32(sprite + 36, 0);
}

// N64 0x800EAA28: builds the match HUD (the role of No Mercy's hud_init, 0x800DDB10; called from the match set-up
// with a count it never reads). With 0x8003FDB0 zeroed until the end:
//  - the panel count 0x8015D788 = the byte table 0x80152028 at the s32 0x800A3140; 0x8016C010 / 14 / 18 = 0 / 1 / 0,
//    0x8015A444 and 0x8015AFE2 = 0; 0x8016C016 = 1 when fewer than 3 panels and 0x800A4053 is set, else 0;
//  - the 5 clock glyph nodes 0x80159CA0 (220 apart), each an empty box at x 32, hidden at depth -3000; the clock
//    glyph textures 0x8015A0F0[11] (files 864-874, palette 863);
//  - node 0x80159B10: an empty box at x 192, hidden at -3000; its +0x10 buffer freed, three 2560-byte buffers at
//    0x80159BEC; 0x80159C8A = 128, 0x80159C8C.. cleared, 0x80159C90 = 111, 0x80159C88 = 0;
//  - 18 textures 0x80159BF8 (files 1193 + 2k + b, palettes 1192 + 2k + b, b from the byte table 0x8015202C at
//    0x800A4053), greyed when 0x8003FDB0 is 1;
//  - three pairs of tinted digit sprites 0x8015A308 (files 880-882, palette 879) and 0x8015A3A8 (876-878 / 875);
//    screen nodes 0x8015A228 and 0x8015A148;
//  - twice (520 bytes apart): ten tinted sprites 0x8015A7C0 (files 904 + 2k, palettes 903 + 2k) and 0x8015ABD0
//    (884 + 2k / 883 + 2k); screen nodes 0x8015A600 and 0x8015A448 (+220);
//  - 0x8015AFE2 / E0 / EC = -1, 0x8015AFEE = 0; 15 sprite pairs 0x8015B1B0 / 0x8015B4C0, tinted from the s16 table
//    0x80151C08 / u16 table 0x80151C28 (file v + 1, palette v) where the first entry is > 0; screen nodes 0x8015B0D0,
//    0x8015AFF0; 0x8015B7CC / D0 / D2 / D4 = -1;
//  - textures 0x8015D138[20] (files 923-942, palette 943); 4 sprites 0x8015D1D8 with screen nodes 0x8015CDC8,
//    bytes 0x8015D2A8[4] = -1;
//  - 0x8015BB78[4] cleared; 0x8015BB98 / A0 (970 / 971, palette 960); 20 palettes 0x8015BBA8 (file 0, palettes from
//    the s16 table 0x80151E78); 0x8015C090 / 98 / A0 (973 / 972, 975 / 974, 977 / 976); 2 at 0x8015C318 from the
//    u16 table 0x80151E5C, or 0x80151E60 with g_match_type 0x8000 (file v + 1, palette v); with g_match_rules
//    0x10000, 16 pairs 0x8015C768 / 0x8015C7E8 (files 1048 + k, palettes 1047 / 1046);
//  - sprite 0x8015C950 bound to 0x8015C320, drawn once at (64, 24), scale 2 x 1, through screen node 0x8015C870;
//  - per slot i: sprite 0x8015BC48 + 52i bound to the texture 0x8015BB78 + 8i: file 970 / palette 961 unless
//    0x800A0730[i] > 0, then 964 + the s8 tables 0x80151EA0 (slots 0-1, or slot 0) / 0x80151EA8 at 0x800A24B0[i]:
//    with g_match_type 0x100 slot 0 palette 944, the others 948; with 0x400 the palette from the s16 table
//    0x80151E78 at 4 x 0x800A24B0[i]; else 945 (slots 0-1) / 949; screen nodes 0x8015B808, 0x8015C988, 0x8015BD20
//    (+220i) with sprite 0x8015CCF8 + 52i; sprites 0x8015C0A8 / 0x8015C178 / 0x8015C248 (+52i) bound to
//    0x8015C090 / 98 / A0; sprite 0x8015C698 + 52i with screen node 0x8015C328 + 220i, bound (when 0x800A0730[i] > 0)
//    to 0x8015C318, or with g_match_rules 0x10000 to 0x8015C768;
//  - hud_slots_layout, func_800E97CC, then 0x8003FDB0 restored.
void func_800EAA28(s32 count) {
    (void)count;  // the original never reads a0
    u16 saved = mem_u16(0x8003FDB0);  // ? saved, zeroed and restored like No Mercy's 0x80047EB0 in hud_init
    mem_w16(0x8003FDB0, 0);
    u8 panels = mem_u8(0x80152028 + (u32)mem_s32(0x800A3140));  // panel count by 0x800A3140 (the match kind)
    mem_w16(0x8016C010, 0);
    mem_w16(0x8016C014, 1);
    mem_w16(0x8016C018, 0);
    mem_w16(0x8015A444, 0);
    mem_w16(0x8015AFE2, 0);
    mem_w16(0x8015D788, panels);  // the HUD panel count (No Mercy's A_HUD_PANELS); hud_slots_layout reads it

    // The 5 clock glyph nodes: empty boxes at x 32, hidden, depth -3000.
    for (u32 i = 0; i < 5; i++) {
        u32 node = 0x80159CA0 + 220 * i;
        node_init(node, 5, 0.0f, 0.0f, 0.0f);
        hud_box_build(node, 0, 32.0f, 0.0f);  // x: the f64 32.0 at 0x80154838, rounded to f32
        node_tree_update(node);
        u32 disp = mem_u32(node + 20);
        mem_w32(disp, mem_u32(disp) | 0x80);
        mem_wf32(mem_u32(node + 20) + 36, -3000.0f);  // 0xC53B8000
    }
    for (u32 i = 0; i < 11; i++)
        file_read_cached(0x8015A0F0 + 8 * i, (s16)(864 + i), 863);  // the clock glyph textures
    if (mem_u16(0x8015D788) < 3 && mem_u8(0x800A4053) != 0)
        mem_w16(0x8016C016, 1);
    else
        mem_w16(0x8016C016, 0);

    mem_w8(0x80159C8C, 0);
    mem_w8(0x80159C8D, 0);
    mem_w16(0x80159C8E, 0);
    mem_w16(0x80159C90, 111);
    mem_w8(0x80159C92, 0);
    mem_w8(0x80159C93, 0);
    node_init(0x80159B10, 5, 0.0f, 0.0f, 0.0f);
    hud_box_build(0x80159B10, 0, 192.0f, 0.0f);
    node_tree_update(0x80159B10);
    {
        u32 disp = mem_u32(0x80159B24);  // node 0x80159B10 + 0x14
        mem_w32(disp, mem_u32(disp) | 0x80);
        mem_wf32(mem_u32(0x80159B24) + 36, -3000.0f);  // 0xC53B8000
    }
    mem_w16(0x80159C8A, 128);
    heap_free(mem_u32(0x80159B20));  // node 0x80159B10 + 0x10
    mem_w32(0x80159B20, 0);
    for (u32 i = 0; i < 3; i++)
        mem_w32(0x80159BEC + 4 * i, heap_alloc(2560));
    mem_w16(0x80159C88, 0);

    // 18 textures; the file and palette move with the byte table 0x8015202C at 0x800A4053 (re-read each time).
    for (u32 i = 0; i < 18; i++) {
        u8 b = mem_u8(0x8015202C + mem_u8(0x800A4053));
        file_read_cached(0x80159BF8 + 8 * i, (s16)(b + 2 * i + 1193), (s16)(b + 1192 + 2 * i));
        if (mem_u16(0x8003FDB0) == 1)  // ? zeroed above; only true if a callee sets it
            tlut_greyscale(mem_u32(0x80159BFC + 8 * i), 16);
    }

    // Three pairs of tinted sprites.
    for (u32 i = 0; i < 3; i++) {
        u32 a = 0x8015A308 + 52 * i;
        hud_sprite_alloc(a, 2);
        texture_load(a, (s16)(880 + i), 879);
        hud_sprite_tint(a);
        u32 b = 0x8015A3A8 + 52 * i;
        hud_sprite_alloc(b, 2);
        texture_load(b, (s16)(876 + i), 875);
        hud_sprite_tint(b);
    }
    hud_screen_node(0x8015A228);
    hud_screen_node(0x8015A148);

    // Twice (520 bytes apart): ten pairs of tinted sprites, then two screen nodes (220 apart).
    for (u32 d = 0; d < 2; d++) {
        for (u32 k = 0; k < 10; k++) {
            u32 a = 0x8015A7C0 + 520 * d + 52 * k;
            hud_sprite_alloc(a, 2);
            texture_load(a, (s16)(904 + 2 * k), (s16)(903 + 2 * k));
            hud_sprite_tint(a);
            u32 b = 0x8015ABD0 + 520 * d + 52 * k;
            hud_sprite_alloc(b, 2);
            texture_load(b, (s16)(884 + 2 * k), (s16)(883 + 2 * k));
            hud_sprite_tint(b);
        }
        hud_screen_node(0x8015A600 + 220 * d);
        hud_screen_node(0x8015A448 + 220 * d);
    }
    mem_w16(0x8015AFE2, 0xFFFF);
    mem_w16(0x8015AFE0, 0xFFFF);
    mem_w16(0x8015AFEC, 0xFFFF);
    mem_w16(0x8015AFEE, 0);

    // 15 sprite pairs, loaded and tinted only where the s16 table 0x80151C08 has a file.
    for (u32 k = 0; k < 15; k++) {
        u32 a = 0x8015B1B0 + 52 * k;
        u32 b = 0x8015B4C0 + 52 * k;
        hud_sprite_alloc(a, 2);
        hud_sprite_alloc(b, 2);
        s16 t = mem_s16(0x80151C08 + 2 * k);
        if (t > 0) {
            texture_load(a, (s16)(t + 1), t);
            hud_sprite_tint(a);
            u16 u = mem_u16(0x80151C28 + 2 * k);
            texture_load(b, (s16)(u + 1), (s16)u);
            hud_sprite_tint(b);
        }
    }
    hud_screen_node(0x8015B0D0);
    hud_screen_node(0x8015AFF0);  // the original writes 0x8015B7CC.. below between this node's +0x24 and +0x20 stores
    mem_w16(0x8015B7CC, 0xFFFF);
    mem_w16(0x8015B7D0, 0xFFFF);
    mem_w16(0x8015B7D2, 0xFFFF);
    mem_w16(0x8015B7D4, 0xFFFF);

    for (u32 i = 0; i < 20; i++)
        file_read_cached(0x8015D138 + 8 * i, (s16)(923 + i), 943);
    for (u32 i = 0; i < 4; i++) {
        hud_sprite_alloc(0x8015D1D8 + 52 * i, 1);
        hud_screen_node(0x8015CDC8 + 220 * i);
        mem_w8(0x8015D2A8 + i, 0xFF);
    }

    for (u32 k = 0; k < 32; k += 8) {  // the per-slot texture records 0x8015BB78[4]
        mem_w32(0x8015BB78 + k, 0);
        mem_w32(0x8015BB7C + k, 0);
    }
    file_read_cached(0x8015BB98, 970, 960);
    file_read_cached(0x8015BBA0, 971, 960);
    for (u32 k = 0; k < 20; k++) {
        mem_w32(0x8015BBA8 + 8 * k, 0);
        file_read_cached(0x8015BBA8 + 8 * k, 0, mem_s16(0x80151E78 + 2 * k));
    }
    file_read_cached(0x8015C090, 973, 972);
    file_read_cached(0x8015C098, 975, 974);
    file_read_cached(0x8015C0A0, 977, 976);
    const u32 table = (g_match_type & 0x8000) ? 0x80151E60 : 0x80151E5C;
    for (u32 k = 0; k < 2; k++) {
        u16 v = mem_u16(table + 2 * k);
        file_read_cached(0x8015C318 + 8 * k, (s16)(v + 1), (s16)v);
    }
    if (g_match_rules & 0x10000) {
        for (u32 k = 0; k < 16; k++) {
            s16 f = (s16)(1048 + k);
            file_read_cached(0x8015C768 + 8 * k, f, 1047);
            file_read_cached(0x8015C7E8 + 8 * k, f, 1046);
        }
    }

    // Sprite 0x8015C950 bound to 0x8015C320, drawn once at (64, 24), scale 2 x 1.
    hud_sprite_alloc(0x8015C950, 1);
    hud_screen_node(0x8015C870);
    mem_w32(0x8015C970, mem_u32(0x8015C320));
    mem_w32(0x8015C974, mem_u32(0x8015C324));
    texture_load(0x8015C950, 0, 0);
    mem_w32(0x8015C970, 0);
    mem_w32(0x8015C974, 0);
    HudTextStyle st = {64, 24, 0.0f, 0.0f, 2.0f, 1.0f, 255, 255, 255, 255};
    hud_text(0x8015C870, 0x8015C950, &st);

    for (u32 i = 0; i < 4; i++) {
        hud_sprite_alloc(0x8015BC48 + 52 * i, 1);
        s32 file, pal;
        if (mem_s32(0x800A0730 + 4 * i) > 0) {
            u32 t = g_match_type;
            if (t & 0x100) {
                if (i == 0) {
                    file = (s8)mem_u8(0x80151EA0 + (u32)mem_s32(0x800A24B0)) + 964;
                    pal = 944;
                } else {
                    file = (s8)mem_u8(0x80151EA8 + (u32)mem_s32(0x800A24B0 + 4 * i)) + 964;
                    pal = 948;
                }
            } else if (t & 0x400) {
                s32 who = mem_s32(0x800A24B0 + 4 * i);
                file = (s8)mem_u8((i < 2 ? 0x80151EA0 : 0x80151EA8) + (u32)who) + 964;
                pal = mem_s16(0x80151E78 + ((u32)who << 2));
            } else if (i < 2) {
                file = (s8)mem_u8(0x80151EA0 + (u32)mem_s32(0x800A24B0 + 4 * i)) + 964;
                pal = 945;
            } else {
                file = (s8)mem_u8(0x80151EA8 + (u32)mem_s32(0x800A24B0 + 4 * i)) + 964;
                pal = 949;
            }
        } else {
            file = 970;
            pal = 961;
        }
        u32 tex = 0x8015BB78 + 8 * i;
        file_read_cached(tex, (s16)file, (s16)pal);
        hud_sprite_bind(0x8015BC48 + 52 * i, tex);
        hud_screen_node(0x8015B808 + 220 * i);
        hud_sprite_alloc(0x8015CCF8 + 52 * i, 1);
        hud_screen_node(0x8015C988 + 220 * i);
        hud_screen_node(0x8015BD20 + 220 * i);
        hud_sprite_alloc(0x8015C0A8 + 52 * i, 0);
        hud_sprite_bind(0x8015C0A8 + 52 * i, 0x8015C090);
        hud_sprite_alloc(0x8015C178 + 52 * i, 0);
        hud_sprite_bind(0x8015C178 + 52 * i, 0x8015C098);
        hud_sprite_alloc(0x8015C248 + 52 * i, 0);
        hud_sprite_bind(0x8015C248 + 52 * i, 0x8015C0A0);
        u32 spr = 0x8015C698 + 52 * i;
        if (!(g_match_rules & 0x10000)) {
            hud_sprite_alloc(spr, 1);
            hud_screen_node(0x8015C328 + 220 * i);
            if (mem_s32(0x800A0730 + 4 * i) > 0)
                hud_sprite_bind(spr, 0x8015C318);
        } else {
            hud_sprite_alloc(spr, 1);
            hud_screen_node(0x8015C328 + 220 * i);
            if (mem_s32(0x800A0730 + 4 * i) > 0)
                hud_sprite_bind(spr, 0x8015C768);  // ? entry 0 of the 0x8015C768 table for every slot
        }
    }
    hud_slots_layout();
    func_800E97CC();
    mem_w16(0x8003FDB0, saved);
}

// N64 0x800EEE6C: an empty function (jr ra).
void nullsub_4() {
}

// N64 0x800EEE74: an empty function (jr ra).
void nullsub_5() {
}

// N64 0x800EF3B4: an empty function (jr ra).
void nullsub_6(s32, s32) {  // a caller passes the slot and its new opponent
}

// N64 0x800EF3BC: the caption's per-frame update. While a caption kind (0x80159C92) is up its timer (0x80159C8C) runs
// down; at 0 the next entry of the kind's sequence (pointer table 0x80151F7C, s16 entries, -1 loops to the start,
// 0 ends the caption through func_800EFBAC) gives the glyph (low byte + 88, halved), its time (byte table by kind at
// 0x80151FE8) and its row (y 80 for glyphs below 5, else 111). The node (0x80159B24) is hidden with the match HUD.
// The slide (0x80159C8E) eases toward 128 while a caption is up and falls by 20 once it is gone, then the node is
// hidden and flag 0x80 (0x80159C8A) set. Every frame: a 3-frame cycle picks the image word for 0x80159B20 (table
// 0x80159BEC) and the box is built at x = 480 - slide, y = the row. Nothing once flag 0x80 is set and the slide is 0.
void func_800EF3BC() {
    if ((mem_u16(0x80159C8A) & 0x80) && mem_s16(0x80159C8E) <= 0)  // slid out and parked
        return;
    s32 t = mem_s8(0x80159C8C);  // the entry's frames left
    if (t > 0) {
        mem_w8(0x80159C8C, (u8)(t - 1));
        if ((s8)(t - 1) == 0) {
            u32 idx = (u32)mem_u8(0x80159C8D) + 1;  // the entry index
            u32 seqp = 0x80151F7C + 4 * (s32)mem_s8(0x80159C92);  // the kind's sequence pointer
            s16 e = mem_s16(mem_u32(seqp) + 2 * (s32)(s8)idx);
            mem_w8(0x80159C8D, (u8)idx);
            if (e == -1)  // end of the sequence: loop to the start
                mem_w8(0x80159C8D, 0);
            s32 i = mem_s8(0x80159C8D);
            s16 g = mem_s16(mem_u32(seqp) + 2 * i);
            if (g != 0) {
                s32 glyph = (s32)(s8)(g + 88) / 2;  // truncating halve (sra after adding the sign bit)
                u32 dur = mem_u32(0x80151FE8 + 4 * (s32)mem_s8(0x80159C92));  // the kind's frame counts
                mem_w8(0x80159C93, (u8)glyph);
                mem_w8(0x80159C8C, mem_u8(dur + i));
                if (glyph < 5)
                    mem_w16(0x80159C90, 80);   // the row (y)
                else
                    mem_w16(0x80159C90, 111);
            } else {
                func_800EFBAC();  // entry 0: ends the caption
            }
        }
    }
    if (match_hud_hidden()) {
        u32 node = mem_u32(0x80159B24);  // the caption's node
        mem_w32(node, mem_u32(node) | 0x80);
    } else {
        u32 node = mem_u32(0x80159B24);
        mem_w32(node, mem_u32(node) & ~0x80u);
    }
    if (mem_s8(0x80159C92) != 0) {
        // slide in: half the distance left to 128 each frame
        s32 s = mem_s16(0x80159C8E);
        s32 d = 128 - s;
        if (d < 2)
            mem_w16(0x80159C8E, 128);
        else
            mem_w16(0x80159C8E, (u16)(s + d / 2));
    } else {
        // slide out by 20 a frame; once below 20, park it hidden
        s32 s = mem_s16(0x80159C8E);
        if (s >= 20) {
            mem_w16(0x80159C8E, (u16)(s - 20));
        } else {
            u32 n = mem_u32(0x80159B24);
            mem_w16(0x80159C8E, 0);
            mem_w16(0x80159C8A, 128);
            mem_w32(n, mem_u32(n) | 0x80);
        }
    }
    u16 f = mem_u16(0x80159C88);  // the 3-frame image cycle
    s32 nf = (s16)(f + 1);
    mem_w16(0x80159C88, (u16)nf);
    mem_w32(0x80159B20, mem_u32(0x80159BEC + 4 * (s32)(s16)f));  // the image word for this frame
    mem_w16(0x80159C88, (u16)(nf - nf / 3 * 3));
    s32 glyph = mem_s8(0x80159C93);
    hud_box_build(0x80159B10, 0x80159BF8 + 8 * glyph, (f32)(480 - mem_s16(0x80159C8E)), (f32)mem_s16(0x80159C90));
}

// N64 0x800EF698: shows caption `kind`. Kind 9 first records `value` (0x8015B7D2): 0 or less forgets the value shown
// (0x8015B7D4 = -1); otherwise the caption becomes kind 11, and a value not already shown is recorded and queues its
// message unless one is playing (0x8015D780): 0x801517F4 with sprite base (value - 1) * 4 while below the limit for
// option 0x8009FDC4 (table 0x8015201C), else 0x8015183C; 0x8015B7D0 is cleared. Then, with 0x8016C016 set, the
// caption is started at its sequence's first entry (glyph, time, row, flags 0x80159C8A cleared); without it, the
// caption is cleared (func_800EFBAC).
void func_800EF698(s16 kind, s16 value) {
    s32 k = kind;  // a3: the caption kind written below
    if (kind == 9) {
        // No Mercy's ref_count_reset (0x80117EB0) kind 9, with hud_message_refresh inline
        mem_w16(0x8015B7D2, (u16)value);
        if (value <= 0) {
            mem_w16(0x8015B7D4, 0xFFFF);
        } else {
            k = 11;  // set in a branch delay slot: both ways past here use caption 11
            if (value != mem_s16(0x8015B7D4)) {
                mem_w16(0x8015B7D4, (u16)value);
                if (value == 0) {
                    // ? never reached (value > 0 here); kept as the asm has it
                    if (mem_u32(0x8015D780) == 0) {
                        mem_w32(0x8015D780, 0x801517A0);
                        mem_w16(0x8015D784, 0);
                    }
                } else if (value < mem_s8(0x8015201C + (s32)mem_s8(0x8009FDC4))) {
                    if (mem_u32(0x8015D780) == 0) {  // the first message wins
                        mem_w32(0x8015D780, 0x801517F4);
                        mem_w16(0x8015D784, (u16)((s32)(s16)(value - 1) << 2));
                    }
                } else {
                    if (mem_u32(0x8015D780) == 0) {
                        mem_w32(0x8015D780, 0x8015183C);
                        mem_w16(0x8015D784, 0);
                    }
                }
                mem_w16(0x8015B7D0, 0);
            }
        }
    }
    if (mem_s16(0x8016C016) != 0) {  // ? a HUD word next to the HUD hold (0x8016C010); what it means is not known
        s32 ki = (s8)k;
        u32 seq = mem_u32(0x80151F7C + 4 * ki);  // the kind's sequence
        mem_w8(0x80159C92, (u8)k);
        mem_w8(0x80159C8D, 0);
        u8 first = mem_u8(seq + 1);  // the low byte of the first s16 entry
        u32 dur = mem_u32(0x80151FE8 + 4 * ki);
        s32 glyph = (s32)(s8)(first + 88) / 2;
        mem_w8(0x80159C93, (u8)glyph);
        mem_w8(0x80159C8C, mem_u8(dur));
        mem_w16(0x80159C90, glyph < 5 ? 80 : 111);
        mem_w16(0x80159C8A, 0);
    } else {
        func_800EFBAC();
    }
}

// N64 0x800EF834: caption 8, then queues the message whose script pointer is the word at 0x80151BD4 (sprite base 0),
// unless a message is playing (0x8015D780) or the match HUD is hidden.
void func_800EF834() {
    func_800EF698(8, 0);
    if (mem_u32(0x8015D780) != 0)
        return;
    if (match_hud_hidden())
        return;
    if (mem_u32(0x8015D780) == 0) {
        mem_w32(0x8015D780, mem_u32(0x80151BD4));
        mem_w16(0x8015D784, 0);
    }
}

// N64 0x800EF898: caption 2, then queues the message whose script pointer is the word at 0x80151BD8 (sprite base 0),
// unless a message is playing (0x8015D780) or the match HUD is hidden.
void func_800EF898() {
    func_800EF698(2, 0);
    if (mem_u32(0x8015D780) != 0)
        return;
    if (match_hud_hidden())
        return;
    if (mem_u32(0x8015D780) == 0) {
        mem_w32(0x8015D780, mem_u32(0x80151BD8));
        mem_w16(0x8015D784, 0);
    }
}

// N64 0x800EF8FC: caption 1 (the pin count's).
void func_800EF8FC() {
    func_800EF698(1, 0);
}

// N64 0x800EF91C: caption 6 (the count-out's).
void func_800EF91C() {
    func_800EF698(6, 0);
}

// N64 0x800EF93C: caption 6 (the count-out's), then, unless a message is playing (0x8015D780) or the match HUD is
// hidden, queues a message: for n = 0 the script the word at 0x80151BDC points to (sprite base 0), otherwise the one
// at 0x80151BE8 with sprite base (n - 1) * 4.
void func_800EF93C(s16 n) {
    func_800EF698(6, 0);
    if (n == 0) {
        if (mem_u32(0x8015D780) != 0)
            return;
        if (match_hud_hidden())
            return;
        if (mem_u32(0x8015D780) == 0) {
            mem_w32(0x8015D780, mem_u32(0x80151BDC));
            mem_w16(0x8015D784, 0);
        }
    } else {
        if (mem_u32(0x8015D780) != 0)
            return;
        if (match_hud_hidden())
            return;
        u32 msg = mem_u32(0x80151BE8);
        if (mem_u32(0x8015D780) == 0) {
            mem_w32(0x8015D780, msg);
            mem_w16(0x8015D784, (u16)((s32)(s16)(n - 1) << 2));
        }
    }
}

// N64 0x800EFA0C: shows a HUD message. First func_800EF698(8, 0); then, when no message is playing (0x8015D780 is
// 0) and the HUD is not hidden, starts the message script from the pointer at 0x80151BE0 (n 0) or 0x80151BEC (n != 0),
// with the script's texture offset 0x8015D784 at 0 (n 0) or (n - 1) x 4.
void func_800EFA0C(s16 n) {
    func_800EF698(8, 0);
    if (n == 0) {
        if (mem_u32(0x8015D780) != 0)  // a message already playing (No Mercy's A_MSG_PTR): the first one wins
            return;
        if (match_hud_hidden() != 0)
            return;
        if (mem_u32(0x8015D780) != 0)
            return;
        mem_w32(0x8015D780, mem_u32(0x80151BE0));  // the script for n 0
        mem_w16(0x8015D784, 0);
    } else {
        if (mem_u32(0x8015D780) != 0)
            return;
        if (match_hud_hidden() != 0)
            return;
        if (mem_u32(0x8015D780) != 0)
            return;
        mem_w32(0x8015D780, mem_u32(0x80151BEC));  // the script for n > 0
        mem_w16(0x8015D784, (u16)((u32)(s32)(s16)(n - 1) << 2));  // (n - 1) x 4: the texture id offset
    }
}

// N64 0x800EFADC: as func_800EFA0C with the other pair of scripts: func_800EF698(8, 0), then, when no message is
// playing and the HUD is not hidden, the script from the pointer at 0x80151BE4 (n 0) or 0x80151BF0 (n != 0), with
// 0x8015D784 at 0 or (n - 1) x 4.
void func_800EFADC(s16 n) {
    func_800EF698(8, 0);
    if (n == 0) {
        if (mem_u32(0x8015D780) != 0)
            return;
        if (match_hud_hidden() != 0)
            return;
        if (mem_u32(0x8015D780) != 0)
            return;
        mem_w32(0x8015D780, mem_u32(0x80151BE4));  // the script for n 0
        mem_w16(0x8015D784, 0);
    } else {
        if (mem_u32(0x8015D780) != 0)
            return;
        if (match_hud_hidden() != 0)
            return;
        if (mem_u32(0x8015D780) != 0)
            return;
        mem_w32(0x8015D780, mem_u32(0x80151BF0));  // the script for n > 0
        mem_w16(0x8015D784, (u16)((u32)(s32)(s16)(n - 1) << 2));  // (n - 1) x 4: the texture id offset
    }
}

// N64 0x800EFBAC: clears the caption: when a caption is shown (the s8 at 0x80159C92 non-zero), sets it to 0 and the
// byte at 0x80159C8C to 120.
void func_800EFBAC() {
    if (mem_s8(0x80159C92) != 0) {
        mem_w8(0x80159C92, 0);
        mem_w8(0x80159C8C, 120);  // ? a caption timer or fade value
    }
}

// N64 0x800EFBD4: unless `kind` is 2, shows message 9 (the round caption, as vp_frame.cpp calls it) with the s16 at
// 0x8015B7D2.
void func_800EFBD4(s16 kind) {
    if (kind != 2)
        func_800EF698(9, mem_s16(0x8015B7D2));
}

// N64 0x800F0054: draws a frame. `paused` is the pause state. The HUD-hidden byte (0x800A44A0), the camera, the draw
// call for this frame's camera record (0x8015D7A0 + 8 x index; the view angle in radians, eye and target from
// 0x8015D8E4), the barrier; func_8001D2F0(-1.0) unless paused. Per slot with a model: its shadow, its model (lifted
// by the float at 0x8009D630 + 2480 x slot when the next float's magnitude is over 400), and the light on one of
// them, rotating with the frame count (frame % slots == the slot's place among the present ones). Unless paused, and
// with the HUD hidden only when func_80142BCC says so: the ropes, the objects and the glare. Then voices, shadows,
// scene nodes, the HUD, the results page, func_800182F0 and the wrestlers; gfx_sync, then flips the camera record
// and counts the frame.
// No Mercy: match_draw (0x800E1E60) (found by this port; the group gave no counterpart). Here the model lift is the
// float at 0x8009D630 + 2480 x slot when |the float at +4| > 400 (No Mercy: arena_ramp_height when the model z is past
// 800); arena_tick is func_8001D2F0(-1.0); the unpaused block calls ropes_tick and glare_update around objects_draw,
// with func_80142BCC in place of match_flag_100; the light nodes are 5500 bytes a slot (No Mercy 6160).
void func_800F0054(s32 paused) {
    mem_w8(0x800A44A0, (u8)match_hud_hidden());  // the HUD hidden this frame (No Mercy's A_HUD_HIDDEN)
    s32 p = (s16)paused;
    camera_update(p);
    s32 idx = mem_s32(0x801520F4);  // the camera record index, 0 / 1 (No Mercy's A_CAM_INDEX)
    f32 angle = (f32)((f64)mem_f32(0x8015D90C) * 0.017453292519943295);  // the view angle, degrees to radians
    draw_call(0x8015D7A0 + ((u32)idx << 3), angle, mem_f32(0x8015D8E4), mem_f32(0x8015D8E8), mem_f32(0x8015D8EC),
              mem_f32(0x8015D8F0), mem_f32(0x8015D8F4), mem_f32(0x8015D8F8));  // eye, then target (the camera block)
    barrier_update();
    if (p == 0)
        func_8001D2F0(-1.0f);  // No Mercy calls arena_tick() here
    u32 present = 0;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(0x80175124 + 2 * i) < 0)  // no model in the slot (No Mercy's A_SLOT_NAME)
            continue;
        s32 slot = (s16)i;
        func_8001504C(slot);  // No Mercy's wrestler_shadow_place
        f32 lift = 0.0f;
        if ((f64)absf_b(mem_f32(0x8009D634 + 2480 * i)) > 400.0)
            lift = mem_f32(0x8009D630 + 2480 * i);
        func_80014A40(slot, 90.0f, lift);  // No Mercy's wrestler_model_update
        // divu: the frame count (0x801520F8) and the slot count (s16 0x8015D800, sign-extended) divide unsigned.
        // ? The original traps (break) when the count is 0.
        u32 n = (u32)(s32)mem_s16(0x8015D800);
        if (mem_u32(0x801520F8) % n == present)
            light_set(0x80092900 + 5500 * i, 0x8015D8FC, mem_u8(0x801520F0), mem_u8(0x801520F1));
        present++;
    }
    if ((paused & 0xFFFF) == 0) {
        if (mem_s8(0x800A44A0) == 0 || func_80142BCC() != 0) {
            ropes_tick();
            objects_draw();
            glare_update();
        }
    }
    voices_update((s16)(paused | mem_u16(0x8016C010)));  // 0x8016C010: the HUD held (the result shown)
    shadows_update();
    scene_nodes_select(1);
    hud_draw_all((s16)paused);
    results_page_draw();
    func_800182F0();  // No Mercy's scene_draw
    wrestler_models_draw();
    gfx_sync(0x8015D7A0 + ((u32)mem_s32(0x801520F4) << 3));
    mem_w32(0x801520F4, mem_u32(0x801520F4) ^ 1);
    mem_w32(0x801520F8, mem_u32(0x801520F8) + 1);
}

// N64 0x800F04B0: stores `id` at 0x8015D962 and, for id >= 0, looks it up with func_80009F44; the s16 at 0x8015D960
// becomes the result + 19 when it is under 32 (unsigned 16-bit), -1 otherwise (and -1 for a negative id). Returns 1
// when that value is above 0.
s32 func_800F04B0(s16 id) {
    mem_w16(0x8015D962, (u16)id);
    s32 v;
    if (id >= 0) {
        s32 r = func_80009F44(id);
        mem_w16(0x8015D960, (u16)r);  // overwritten below
        if ((u16)r < 32)
            v = r + 19;
        else
            v = -1;
    } else {
        v = -1;
    }
    mem_w16(0x8015D960, (u16)v);
    return mem_s16(0x8015D960) > 0;
}

// N64 0x800F051C: the s16 at 0x8015D960 (set by func_800F04B0).
s32 func_800F051C() {
    return mem_s16(0x8015D960);
}

// N64 0x800F26FC: does nothing.
void nullsub_7() {
}

// N64 0x800F2704: does nothing.
void nullsub_8() {
}

// N64 0x800F8F88: puts the wrestler in `state` and frees it from its pair: wrestler_set_state's body, inline (state,
// step 0, +0x58 / +0x2BA / +0x24 cleared, flags88 bit 0x01 cleared and 0x10 set, flags8c 0x10 and flags8a 0x20
// cleared, flags5c 0x01 set), then wrestler_unpair.
// No Mercy: wrestler_set_state_free (0x800EB704) (found by this port; the group gave no counterpart). There it calls
// wrestler_set_state, which also saves the previous state and clears more fields; here the set-state body is this
// game's wrestler_set_state (0x800F8EE0), copied inline, with its own fields and bits.
void func_800F8F88(Wrestler *w, s32 state) {
    u16 f88 = w->flags88;
    u16 f8c = w->flags8c;
    u16 f5c = w->flags5c;
    w->state = (s16)state;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    wf<s16>(w, 0x24) = 0;  // ? No Mercy's state_timer, by its place in wrestler_set_state
    w->flags88 = f88 & 0xFFFE;
    u16 f8a = w->flags8a;
    u16 f88b = w->flags88;
    w->flags8c = f8c & 0xFFEF;
    w->flags5c = f5c | 0x1;
    w->flags8a = f8a & 0xFFDF;
    w->flags88 = f88b | 0x10;
    wrestler_unpair(w);
}

// N64 0x800F9090: puts w and other into their paired states (func_800F9138), then sets flags5c
// 0x01 and flags88 0x02 on both.
void func_800F9090(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b) {
    func_800F9138(w, state_a, other, state_b);
    w->flags5c |= 1;      // ? already set by func_800F9138; the original sets it again
    other->flags5c |= 1;
    w->flags88 |= 2;
    other->flags88 |= 2;
}

// N64 0x800F90F0: puts w and other into their paired states (func_800F9138), then sets flags88
// 0x01 on both.
void func_800F90F0(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b) {
    func_800F9138(w, state_a, other, state_b);
    w->flags88 |= 1;
    other->flags88 |= 1;
}

// N64 0x800F9138: starts a two-wrestler state: w goes to state_a and other to state_b, each from
// step 0 with state_counter, state_flags and +0x24 cleared, flags88 0x01 off and 0x10 on, flags8c
// 0x10 off, flags5c 0x01 on, flags8a 0x20 off, and unpaired; both drop out of every record's
// pair_slot / +0x2C0 (func_800F9260). Then w gets flags88 0x04, pair_other -1 and pair_slot =
// other's slot; the two become each other's opponent and other's pair_other is w.
void func_800F9138(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b) {
    w->state = (s16)state_a;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    wf<s16>(w, 0x24) = 0;
    w->flags88 = (u16)(w->flags88 & 0xFFFE);
    w->flags8c = (u16)(w->flags8c & 0xFFEF);
    w->flags5c = (u16)(w->flags5c | 1);
    w->flags8a = (u16)(w->flags8a & 0xFFDF);
    w->flags88 = (u16)(w->flags88 | 0x10);
    wrestler_unpair(w);
    other->state = (s16)state_b;
    other->state_step = 0;
    other->state_counter = 0;
    other->state_flags = 0;
    wf<s16>(other, 0x24) = 0;
    other->flags88 = (u16)(other->flags88 & 0xFFFE);
    other->flags8c = (u16)(other->flags8c & 0xFFEF);
    other->flags5c = (u16)(other->flags5c | 1);
    other->flags8a = (u16)(other->flags8a & 0xFFDF);
    other->flags88 = (u16)(other->flags88 | 0x10);
    wrestler_unpair(other);
    func_800F9260(w);
    func_800F9260(other);
    w->flags88 |= 4;
    w->pair_other = -1;
    w->pair_slot = other->slot;
    w->opponent = other->slot;
    other->opponent = w->slot;
    other->pair_other = w->slot;
}

// N64 0x800F9260: removes w's slot from every live record's pair_slot and +0x2C0 (No Mercy's
// pair_slot2), setting each match to -1; a record left with both -1 loses flags88 0x04. Records with
// +0x18 == -1 (empty slots) are skipped; w's own record is not.
void func_800F9260(Wrestler *w) {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *r = &g_wrestlers[i];
        if (wf<s16>(r, 0x18) == -1)  // an empty slot (No Mercy's roster_id)
            continue;
        if (r->pair_slot == w->slot)
            r->pair_slot = -1;
        if (wf<s32>(r, 0x2C0) == w->slot)
            wf<s32>(r, 0x2C0) = -1;
        if (r->pair_slot != -1)
            continue;
        if (wf<s32>(r, 0x2C0) != r->pair_slot)
            continue;
        r->flags88 = (u16)(r->flags88 & 0xFFFB);
    }
}

// N64 0x800F9320: the angle and the distance from a's point_120 to b's (func_8013F880), into
// angle_out / dist_out where they are not null.
void func_800F9320(Wrestler *a, Wrestler *b, s32 *angle_out, f32 *dist_out) {
    struct { f32 dx, dist, dz; s32 angle; } seg;
    func_8013F880(&a->point_120, &b->point_120, &seg);
    if (angle_out != nullptr)
        *angle_out = seg.angle;
    if (dist_out != nullptr)
        *dist_out = seg.dist;
}

// N64 0x800F9538: sets step_vec to the slide from point_120 to `to` over `frames` frames, x and z
// only (func_8013F830; frames 0 gives the whole distance).
void func_800F9538(Wrestler *w, const Vec3 *to, s32 frames) {
    func_8013F830(&w->point_120, to, frames, &w->step_vec);
}

// N64 0x800F96D0: lists the other live wrestlers by distance from `from`, nearest first, into four
// 12-byte entries {slot, angle, dist} (unused: slot -1). A wrestler counts when its slot index is not
// w's slot, it has a bit of `mask` in flags88 (any wrestler when mask is 0) and no flags8a 0x40; the
// angle and distance are func_8013F880 from `from` to its point_120.
void func_800F96D0(Wrestler *w, const Vec3 *from, void *out, u16 mask) {
    // One entry of the list (a stack record of the caller, no address of its own).
    struct Near {
        s32 slot;   // +0x00: the wrestler's slot, -1 unused
        s32 angle;  // +0x04: the angle from `from` (func_8013F880)
        f32 dist;   // +0x08: the distance from `from` (func_8013F880)
    };
    static_assert(sizeof(Near) == 12, "Near size");
    Near *e = (Near *)out;
    for (s32 k = 3; k >= 0; k--)
        e[k].slot = -1;
    s32 n = 0;
    Near *p = e;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (wf<s16>(o, 0x18) == -1)  // an empty slot
            continue;
        if (i == w->slot)  // the index against w's slot (not o->slot)
            continue;
        if (mask != 0 && !(mask & o->flags88))
            continue;
        if (o->flags8a & 0x40)
            continue;
        struct { f32 dx, dist, dz; s32 angle; } seg;
        func_8013F880(from, &o->point_120, &seg);
        p->slot = i;
        p->dist = seg.dist;
        p->angle = seg.angle;
        n++;
        p++;
    }
    // Selection sort, nearest first: swaps when a later entry is strictly nearer.
    for (s32 i = 0; i < n - 1; i++) {
        for (s32 j = i + 1; j < n; j++) {
            if (e[j].dist < e[i].dist) {
                Near t = e[i];
                e[i] = e[j];
                e[j] = t;
            }
        }
    }
}

// N64 0x800F98C4: the contact list for the wrestler-against-wrestler push: up to four 44-byte
// entries {slot, angle, dist, Body} for the other live wrestlers w can touch, nearest first (unused:
// slot -1). w's own body goes into entry 3's body. A body is func_801400F8's (lying) for a wrestler
// with flags5c 0x200 or flags8a 0x2000, else a 33 x 33 ellipse turned by facing round point_120 (with
// the word at +0xD4). Another wrestler counts when it is not w (by slot), lacks flags8a 0x40, and the
// two share a flags5c place: w's bits within its 0x78, either has 0x100, w 0x10 with it 0x40, or w
// 0x40 with it 0x10. Angle and distance are func_8013F880 from w's body centre to its body centre.
void func_800F98C4(Wrestler *w, void *out) {
    // One entry of the list (as vp_bounds.cpp's MoveContact; a stack record, no address of its own).
    struct Contact {
        s32 slot;   // +0x00: the other wrestler's slot, -1 unused
        s32 angle;  // +0x04: the angle from w's body centre (func_8013F880)
        f32 dist;   // +0x08: the distance from w's body centre (func_8013F880)
        Body body;  // +0x0C: the other wrestler's body
    };
    static_assert(sizeof(Contact) == 44, "Contact size");
    Contact *e = (Contact *)out;
    for (s32 k = 3; k >= 0; k--)
        e[k].slot = -1;
    // w's own body, into entry 3.
    if ((w->flags5c & 0x200) || (w->flags8a & 0x2000)) {
        func_801400F8(w, &e[3].body, 0);
    } else {
        e[3].body.ry = 0.0f;
        e[3].body.angle = w->facing;
        e[3].body.rx = 33.0f;
        e[3].body.rz = 33.0f;
        e[3].body.center = w->point_120;
        e[3].body.w1c = wf<u32>(w, 0xD4);
    }
    s32 n = 0;
    Contact *p = e;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (wf<s16>(o, 0x18) == -1)  // an empty slot
            continue;
        if (o->slot == w->slot)
            continue;
        u16 of = o->flags5c;
        u16 wfl = w->flags5c;
        bool share = (wfl & (of & 0x78)) != 0 || ((wfl | of) & 0x100) != 0 ||
                     ((wfl & 0x10) && (of & 0x40)) || ((wfl & 0x40) && (of & 0x10));
        if (!share)
            continue;
        if (o->flags8a & 0x40)
            continue;
        if ((o->flags5c & 0x200) || (o->flags8a & 0x2000)) {
            func_801400F8(o, &p->body, 0);
        } else {
            p->body.rx = 33.0f;
            p->body.rz = 33.0f;
            p->body.ry = 0.0f;
            p->body.angle = o->facing;
            p->body.center = o->point_120;
            p->body.w1c = wf<u32>(o, 0xD4);
        }
        struct { f32 dx, dist, dz; s32 angle; } seg;
        func_8013F880(&e[3].body.center, &p->body.center, &seg);
        p->slot = i;
        p->angle = seg.angle;
        p->dist = seg.dist;
        n++;
        p++;
    }
    // Selection sort, nearest first: swaps when a later entry is strictly nearer.
    for (s32 i = 0; i < n - 1; i++) {
        for (s32 j = i + 1; j < n; j++) {
            if (e[j].dist < e[i].dist) {
                Contact t = e[i];
                e[i] = e[j];
                e[j] = t;
            }
        }
    }
}

// N64 0x800F9CA4: the side (0-3) the d-pad points to. A diagonal (dpad_diagonal_quadrant not -1):
// exactly 0x900 / 0x500 / 0x600 / 0xA00 give 0 / 1 / 2 / 3, kept when the side's angle (0x80153C10)
// is within -512..1536 of w's facing (func_8013F67C), else the next side round ((s + 1) & 3). A
// straight one: exactly 0x800 / 0x100 / 0x400 / 0x200 give 0 / 1 / 2 / 3.
s32 func_800F9CA4(Wrestler *w, u16 dpad) {
    u32 b = dpad;
    s32 s = 0;
    bool set = false;
    if (dpad_diagonal_quadrant((u16)b) != -1) {
        if (b == 0x900) { s = 0; set = true; }
        if (b == 0x500) { s = 1; set = true; }
        if (b == 0x600) { s = 2; set = true; }
        if (b == 0xA00) { s = 3; set = true; }
        // ? any other value keeps the caller's s1 register (never initialised here)
        if (!set)
            VP_UNPORTED("diagonal d-pad with other bits: the result is the caller's s1 register");
        s32 d = func_8013F67C(mem_s32(0x80153C10 + 4u * (u32)s), w->facing);  // angle_diff to the side's angle
        if ((u32)(d + 512) < 2049u)
            return s;
        return (s + 1) & 3;
    }
    if (b == 0x800) { s = 0; set = true; }
    if (b == 0x100) { s = 1; set = true; }
    if (b == 0x400) { s = 2; set = true; }
    if (b == 0x200) { s = 3; set = true; }
    // ? any other value (0, or several straight bits) returns the caller's s1 register
    if (!set)
        VP_UNPORTED("d-pad not one straight direction: the result is the caller's s1 register");
    return s;
}

// N64 0x800F9E7C: the rope rebound animations' slide off the ropes (per-frame tables by anim_frame),
// along w->dir (0 +z, 1 +x, 2 -z, 3 -x): anims 7105 / 7107 on the table at 0x80152420, 7106 / 7108
// on 0x80152438; wrestler_translate moves x and z.
void func_800F9E7C(Wrestler *w) {
    u32 table;
    switch (w->anim_id) {
    case 7105: case 7107: table = 0x80152420; break;
    case 7106: case 7108: table = 0x80152438; break;
    default:
        // ? the original still calls wrestler_translate, with the vector left unset (stack leftovers)
        VP_UNPORTED("another anim: wrestler_translate by an uninitialised vector");
    }
    Vec3 d = {0.0f, 0.0f, 0.0f};  // d.y is never written by the original; wrestler_translate reads x / z only
    switch (w->dir) {
    case 0: d.x = 0.0f; d.z = mem_f32(table + 4u * (u32)(s32)w->anim_frame); break;
    case 1: d.z = 0.0f; d.x = mem_f32(table + 4u * (u32)(s32)w->anim_frame); break;
    case 2: d.x = 0.0f; d.z = -mem_f32(table + 4u * (u32)(s32)w->anim_frame); break;
    case 3: d.z = 0.0f; d.x = -mem_f32(table + 4u * (u32)(s32)w->anim_frame); break;
    default:
        // ? the original still calls wrestler_translate, with the vector left unset (stack leftovers)
        VP_UNPORTED("a direction out of range: wrestler_translate by an uninitialised vector");
    }
    wrestler_translate(w, &d);
}

// N64 0x800FA04C: the opponent switch: with bit 0 of `pressed`, func_800F96D0 lists the other
// wrestlers round the wrestler's point_120 (four entries of three words, the first the slot, -1 for
// none); the partner and the current opponent are struck off and the first one left becomes the
// opponent (nullsub_6 is told). 1 when the opponent changed.
s32 func_800FA04C(Wrestler *w, u16 pressed) {
    if (!(pressed & 1))
        return 0;
    s32 list[12];  // 4 x {slot, ?, ?}
    func_800F96D0(w, &w->point_120, list, 0);
    for (s32 i = 0; i < 4; i++) {
        if (list[3 * i] == w->partner)
            list[3 * i] = -1;
        if (list[3 * i] == w->opponent)
            list[3 * i] = -1;
    }
    for (s32 i = 0; i < 4; i++) {
        s32 t = list[3 * i];
        if (t != -1) {
            w->opponent = t;
            nullsub_6((s8)w->slot, (s8)t);  // lb of the slot's low byte, the new opponent as a byte
            return 1;
        }
    }
    return 0;
}

// N64 0x800FB76C: with flags8a 0x800, puts the wrestler's pos on its point_120 (x and z) and then on
// the rope line of its ring zone: zone 0 z = 264, 1 x = 264, 2 z = -264, 3 x = -264 (other zones keep
// the point). 1 when it did, else 0.
s32 func_800FB76C(Wrestler *w) {
    if (!(w->flags8a & 0x800))
        return 0;
    w->pos.x = w->point_120.x;
    w->pos.z = w->point_120.z;
    switch (w->ring_zone) {
    case 0: w->pos.z = 264.0f; break;
    case 1: w->pos.x = 264.0f; break;
    case 2: w->pos.z = -264.0f; break;
    case 3: w->pos.x = -264.0f; break;
    }
    return 1;
}

// N64 0x800FB8A8: whether the match lets go of holds now (callers' comments: No Mercy's
// match_can_interrupt): the byte at 0x80175791 with 0x48, or the word at 0x80175848 with 0x200 while
// any wrestler slot is in use (+0x18 not -1).
s32 func_800FB8A8(void) {
    if (mem_u8(0x80175791) & 0x48)
        return 1;
    u16 f = mem_u16(0x80175848) & 0x200;
    for (s32 i = 0; i < 4; i++) {
        if (wf<s16>(&g_wrestlers[i], 0x18) == -1)  // an empty slot
            continue;
        if (f)
            return 1;
    }
    return 0;
}

// N64 0x800FB940: whether the wrestler may do move `move` (callers' comment: No Mercy's
// move_allowed): each listed move needs its bit in the attrs move-set word (attrs +0x38, u16) and its
// place, read from flags78; the springboard / rope moves 102 / 103 / 257 / 262 / 275 also need
// flags_ee 0x04 and read the other wrestler `o`'s flags5c (flags86 too for 102 / 103). Move 107 and
// any move not listed: 0.
s32 func_800FB940(const Wrestler *w, const Wrestler *o, s32 move) {
    u32 f = w->flags78;
    u16 set = 0;
    switch (move) {
    case 70:
        if (!(f & 0x800) || !(f & 1) || !(f & 4) || (f & 0x80))
            return 0;
        return (mem_u16(w->attrs + 0x38) & 0x1) != 0;
    case 81:
        if (!(f & 0x800) || !(f & 1) || !(f & 4) || !(f & 0x80))
            return 0;
        return (mem_u16(w->attrs + 0x38) & 0x2) != 0;
    case 71:
        if (!(f & 0x800) || !(f & 2) || !(f & 4) || (f & 0x80))
            return 0;
        return (mem_u16(w->attrs + 0x38) & 0x4) != 0;
    case 82:
        if (!(f & 0x800) || !(f & 2) || !(f & 4) || !(f & 0x80))
            return 0;
        return (mem_u16(w->attrs + 0x38) & 0x8) != 0;
    case 147:
        if (!(f & 0x200))
            return 0;
        set = mem_u16(w->attrs + 0x38) & 0x200;
        break;
    case 151:
        if (!(f & 0x400))
            return 0;
        set = mem_u16(w->attrs + 0x38) & 0x400;
        break;
    case 128:
        if (!(f & 0x100))
            return 0;
        set = mem_u16(w->attrs + 0x38) & 0x80;
        break;
    case 138:
        if (!(f & 0x100))
            return 0;
        if (!(f & 0x80))
            return 0;
        set = mem_u16(w->attrs + 0x38) & 0x100;
        break;
    case 102:
    case 103: {
        if (!(mem_u16(w->attrs + 0x38) & 0x10))
            return 0;
        if (!(w->flags_ee & 4))
            return 0;
        u16 ol = o->flags5c;
        if (!(ol & 0x800))
            return 0;
        if (!(o->flags86 & 0x220))
            return 0;
        return (w->flags5c & ol & 0x28) != 0;
    }
    case 275:
    case 257:
        if (!(mem_u16(w->attrs + 0x38) & (move == 275 ? 0x2000 : 0x800)))
            return 0;
        if (!(w->flags_ee & 4))
            return 0;
        if (o->flags5c & 0x200)
            return 0;
        return 1;
    case 262:
        if (!(mem_u16(w->attrs + 0x38) & 0x1000))
            return 0;
        if (!(w->flags_ee & 4))
            return 0;
        return (o->flags5c & 0x200) != 0;  // the opposite of 257 / 275
    default:  // 107 and every other move
        return 0;
    }
    // 147 / 151 / 128 / 138: the move-set bit, then flags78 0x01 and 0x04 both set.
    if (!set)
        return 0;
    return (f & 5) == 5;
}

// N64 0x800FBEF8: under rule 0x10000, unless the byte at 0x80175791 has 0x0C: a pending flags8c
// 0x1800 request goes to func_800EFBD4 (0x1800: 0, 0x1000: 2, 0x800: 1) and is cleared.
void func_800FBEF8(Wrestler *w) {
    if (!(g_match_rules & 0x10000))
        return;
    if (mem_u8(0x80175791) & 0xC)
        return;
    u16 r = w->flags8c & 0x1800;
    if (r == 0)
        return;
    s32 kind;
    if (r == 0x1800) {
        kind = 0;
    } else {
        // The original reads +0x60 as one 32-bit word (flags8a and flags8c) and masks the low half.
        u32 word = (u32)w->flags8a << 16 | w->flags8c;
        kind = ((word & 0x1800) == 0x1000) ? 2 : 1;
    }
    func_800EFBD4(kind);
    w->flags8c &= 0xE7FF;
}

// N64 0x800FBF90: returns 0 (no callers).
s32 func_800FBF90(void) {
    return 0;
}

// The test the two "friend in a hold" branches of func_800FD3DC share: within 15 / 16 / 20
// situations the skill (AI block +0x20) is rolled whole, otherwise halved. Inlined twice in the
// original; it has no address of its own.
static s32 fd3dc_help_chance() {
    s32 s = mem_s32(blk(0x48));  // the situation
    if (s == 15 || s == 16 || s == 20)
        return mem_s32(blk(0x20));
    return mem_s32(blk(0x20)) / 2;
}

// N64 0x800FD3DC: the CPU's decider for where-classes 0x01 / 0x02 (ai_choose_mode). ai_decide_tag,
// then tag out (71). In the ring (block +0x8A 0x02): far from the opponent with block +0x88 0x40
// (beyond 170) mode 13; outside rules 0x404 a 20% roll and the trait 0x80175B68 chance (0x801526A0)
// for 43 unless 36 or 37 is among the slot's last ten modes; beyond 170 mode 13. By situation:
// 26 / 27 ai_decide_wait_or_engage, 21 / 31 ai_decide_in_ring_main, 43 ai_decide_ropes, 45 by distance
// (beyond 170 func_800FE854(1); under 130 the trait 0x80175AB8 chance (0x80152694) for 12, else 1;
// otherwise 58). In the ring with flags_ee 0x04: 58 beyond 130, else 2. Then ai_vs_runner_armed. Then,
// unless the CPU has attrs +0x30 0x04: a friend (the partner, or slot ^ 2 under type 0x100) held in
// state 83 (flags78 0x04) by someone: the CPU's own opponent within 160: mode 1; another within 160
// in a shared flags5c 0x78 place: func_801040D0 on a skill roll. Then ai_decide_vs_down, against an
// opponent with flags_ee 0x04 func_800FE1DC, else func_800FDB50.
void func_800FD3DC() {
    if (ai_decide_tag())
        return;
    if (ai_wants_tag_out(g_ai_self)) {
        ai_set_mode(71);
        return;
    }
    if (mem_u16(blk(0x8A)) & 2) {
        if ((mem_u8(blk(0x88)) & 0x40) && 170.0 < (f64)mem_f32(blk(0x60))) {  // the opponent's distance
            ai_set_mode(13);
            return;
        }
        if (!(g_match_rules & 0x404) && chance_check(200)) {
            if (chance_check(mem_s16(0x801526A0 + 2u * (u32)(s32)mem_s8(0x80175B68)))) {
                u32 hist = 0x8015252C + 20u * (u32)(s32)g_ai_self->slot;  // this slot's last ten modes
                s32 found = 0;
                for (s32 i = 0; i < 10; i++)
                    if (mem_s16(hist + 2u * (u32)i) == 36) { found = 1; break; }
                if (!found) {
                    hist = 0x8015252C + 20u * (u32)(s32)g_ai_self->slot;
                    for (s32 i = 0; i < 10; i++)
                        if (mem_s16(hist + 2u * (u32)i) == 37) { found = 1; break; }
                    if (!found) {
                        ai_set_mode(43);
                        return;
                    }
                }
            }
            if (170.0 < (f64)mem_f32(blk(0x60))) {
                ai_set_mode(13);
                return;
            }
        }
    }
    s32 sit = mem_s32(blk(0x48));  // the situation
    if ((u32)(sit - 26) < 2) {
        ai_decide_wait_or_engage();
        return;
    }
    if (sit == 21 || sit == 31) {
        ai_decide_in_ring_main();
        return;
    }
    if (sit == 43) {
        if (ai_decide_ropes())
            return;
    }
    if (mem_s32(blk(0x48)) == 45) {
        f64 d = (f64)mem_f32(blk(0x60));
        if (170.0 < d) {
            func_800FE854(1);
            return;
        }
        if (d < 130.0) {
            if (chance_check(mem_s16(0x80152694 + 2u * (u32)(s32)mem_s8(0x80175AB8))))
                ai_set_mode(12);
            else
                ai_set_mode(1);
            return;
        }
        ai_set_mode(58);
        return;
    }
    if ((mem_u16(blk(0x8A)) & 2) && (g_ai_self->flags_ee & 4)) {
        if (130.0 < (f64)mem_f32(blk(0x60)))
            ai_set_mode(58);
        else
            ai_set_mode(2);
        return;
    }
    if (ai_vs_runner_armed())
        return;
    Wrestler *s = g_ai_self;
    if (!(mem_u32(s->attrs + 0x30) & 4)) {
        u32 mt = g_match_type;
        if (mt & 0x300) {
            s32 fi = 0;  // ? left unset by the original when neither bit is set (cannot happen here)
            if (mt & 0x100)
                fi = (s16)(s->slot ^ 2);
            if (mt & 0x200)
                fi = g_ai_partner->slot;
            // The original indexes the records through the g_wrestlers pointer at 0x80175A74.
            if ((u32)fi >= 4)
                VP_UNPORTED("friend slot outside g_wrestlers");  // the original does not check
            Wrestler *fr = &g_wrestlers[fi];
            if (!(mem_u32(fr->attrs + 0x30) & 4) && wf<s16>(fr, 0x18) != -1 && (fr->flags5c & 8) &&
                fr->state == 83 && (fr->flags78 & 4) && !(fr->flags_ee & s->flags_ee & 4)) {
                Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
                if (s->opponent == fr->opponent) {
                    Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // the opponent's point copy
                    f32 d = func_8013F880(&sp, &op, nullptr);
                    if ((f64)d < 160.0) {
                        ai_set_mode(1);
                        return;
                    }
                } else {
                    f32 d = func_8013F880(&sp, &fr->point_120, nullptr);
                    if ((f64)d < 160.0 && chance_check(fd3dc_help_chance())) {
                        func_801040D0();
                        return;
                    }
                }
            }
        } else {
            // The original walks the records through the g_wrestlers pointer at 0x80175A74.
            for (s32 i = 0; i < 4; i++) {
                Wrestler *w = &g_wrestlers[i];
                s = g_ai_self;
                if (w->flags_ee & s->flags_ee & 4)
                    continue;
                if (mem_u32(w->attrs + 0x30) & 4)
                    continue;
                if (wf<s16>(w, 0x18) == -1)  // an empty slot
                    continue;
                if (w->slot == s->slot)
                    continue;
                if (w->end_flags & 1)
                    continue;
                if (w->state != 83)
                    continue;
                if (!(w->flags78 & 4))
                    continue;
                s32 t = w->opponent;
                if (t == s->opponent) {
                    if (!(s->flags5c & g_ai_opp->flags5c & 0x78))
                        continue;
                    Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
                    Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
                    f32 d = func_8013F880(&sp, &op, nullptr);
                    if ((f64)d < 160.0) {
                        ai_set_mode(1);
                        return;
                    }
                } else {
                    if ((u32)t >= 4)
                        VP_UNPORTED("held wrestler's opponent outside g_wrestlers");  // the original does not check
                    Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
                    f32 d = func_8013F880(&sp, &g_wrestlers[t].point_120, nullptr);
                    if (!((f64)d < 160.0))
                        continue;
                    if (!(g_ai_self->flags5c & g_wrestlers[t].flags5c & 0x78))
                        continue;
                    if (chance_check(fd3dc_help_chance())) {
                        func_801040D0();
                        return;
                    }
                }
            }
        }
    }
    if (ai_decide_vs_down())
        return;
    if ((g_ai_opp->flags_ee & 4) && func_800FE1DC())
        return;
    func_800FDB50();
}

// The skill (AI block +0x20) scaled for situation 11: x 1.2 when the opponent has flags78 0x44, else
// x 0.8 (f64, truncated); other situations unscaled. Inlined twice in func_800FDB50; it has no
// address of its own.
static s32 fdb50_close_chance() {
    s32 c = mem_s32(blk(0x20));
    if (mem_s32(blk(0x48)) == 11) {
        f64 k = (g_ai_opp->flags78 & 0x44) ? 1.2 : 0.8;
        c = (s32)((f64)c * k);
    }
    return c;
}

// N64 0x800FDB50: the CPU's standing decider (callers' comments: No Mercy's ai_decide_standing). The
// function runs to 0x800FE1D8: the symbols 0x800FDC40 and 0x800FE188 are pieces of it. Within 170 of
// the opponent: armed (flags_ef 0x01) with trait 0x80175B68 3 (or 2 with block +0x8A 0x400): against
// a lying opponent (flags5c 0x01) 35, else on a skill roll situation 15 picks 58 / 25 by block +0x84
// vs +0x68 and others 12 (70%) / 6, else 51 on a second roll, else 35. Otherwise by situation: 15
// ai_decide_special, 16 / 19 / 20 / 23 / 24 func_80109084, 17 / 18 / 25 their deciders, 8 / 11 a
// scaled skill roll for ai_decide_close (11) / ai_decide_opponent_focused, else the list 0x801526AC on
// a roll, else 51; 2 nothing; the rest: 60, the list 0x801526E8 in the ring, against a lying opponent
// 55 (rule 0x10000) / 35, else func_800FE418. Beyond 170: against a lying opponent 35 / 55 / 58;
// armed as above 58 (15) / 13 / the list 0x801526D0; on a skill roll by situation (60, ai_decide_vs_down_b,
// 58, the deciders, ai_decide_close / _opponent_focused, the list 0x801526E8, 60, 7); then three rolls
// (skill, the trait 0x80175AB8 chance 0x8015270C, 10%) for func_800FE854(1), else the lists
// 0x80152700 (flags_ee 0x06) / 0x801526E8 (rule 0x10000) / 0x801526D0.
void func_800FDB50() {
    if ((f64)mem_f32(blk(0x60)) < 170.0) {  // the opponent's distance
        if (g_ai_self->flags_ef & 1) {  // holding a weapon
            s8 t = mem_s8(0x80175B68);
            if ((t == 2 && (mem_u16(blk(0x8A)) & 0x400)) || t == 3) {
                if (g_ai_opp->flags5c & 1) {
                    ai_set_mode(35);
                    return;
                }
                if (chance_check(mem_s32(blk(0x20)))) {
                    if (mem_s32(blk(0x48)) == 15) {
                        if (mem_f32(blk(0x84)) < mem_f32(blk(0x68))) {  // f32 compare
                            ai_set_mode(58);
                            return;
                        }
                        ai_set_mode(25);
                        return;
                    }
                    if (chance_check(700)) {  // the piece the symbols call sub_800FDC40
                        ai_set_mode(12);
                        return;
                    }
                    ai_set_mode(6);
                    return;
                }
                if (chance_check(mem_s32(blk(0x20)))) {
                    ai_set_mode(51);
                    return;
                }
                ai_set_mode(35);
                return;
            }
        }
        switch (mem_s32(blk(0x48))) {  // the situation (jump table 0x801550B0, situations 2..25)
        case 2:
            return;
        case 15:
            ai_decide_special();
            return;
        case 16: case 19: case 20: case 23: case 24:
            func_80109084();
            return;
        case 17:
            func_8010619C();
            return;
        case 18:
            func_80106284();
            return;
        case 25:
            func_8010638C();
            return;
        case 8:
        case 11:
            if (chance_check(fdb50_close_chance())) {
                if (mem_s32(blk(0x48)) == 11)
                    ai_decide_close();
                else
                    ai_decide_opponent_focused();
                return;
            }
            if (chance_check(mem_s32(blk(0x20)))) {
                func_8010D4B8(0x801526AC);
                return;
            }
            ai_set_mode(51);
            return;
        default:
            break;
        }
        Wrestler *s = g_ai_self;
        if ((mem_u32(s->attrs + 0x30) & 4) && (mem_u16(blk(0x8A)) & 1) && (s->flags_ee & 2)) {
            ai_set_mode(60);
            return;
        }
        if (mem_u16(blk(0x8A)) & 2) {
            func_8010D4B8(0x801526E8);
            return;
        }
        if (g_ai_opp->flags5c & 1) {
            if (g_match_rules & 0x10000)
                ai_set_mode(55);
            else
                ai_set_mode(35);
            return;
        }
        func_800FE418();
        return;
    }
    // Beyond 170 (or not a number).
    if (g_ai_opp->flags5c & 1) {
        if (!chance_check(mem_s32(blk(0x20)))) {
            ai_set_mode(35);
            return;
        }
        if (g_match_rules & 0x10000) {
            ai_set_mode(55);
            return;
        }
        ai_set_mode(58);
        return;
    }
    if (g_ai_self->flags_ef & 1) {
        s8 t = mem_s8(0x80175B68);
        if ((t == 2 && (mem_u16(blk(0x8A)) & 0x400)) || t == 3) {
            if (mem_s32(blk(0x48)) == 15) {
                ai_set_mode(58);
                return;
            }
            if (chance_check(mem_s32(blk(0x20)))) {
                ai_set_mode(13);
                return;
            }
            func_8010D4B8(0x801526D0);
            return;
        }
    }
    if (chance_check(mem_s32(blk(0x20)))) {
        s32 fall = 0;  // the cases that go on to the closing rolls instead of returning
        switch (mem_s32(blk(0x48))) {  // jump table 0x80155120, situations 2..25
        case 2:
            return;
        case 15: case 16: case 20: {
            Wrestler *s = g_ai_self;
            if (s->flags_ee & 2) {
                ai_set_mode(60);
                return;
            }
            if (s->flags5c & 8) {
                if (ai_decide_vs_down_b())
                    return;
            }
            ai_set_mode(58);
            fall = 1;  // no return: on to the closing rolls
            break;
        }
        case 17: case 19: case 23: case 24:
            func_8010619C();
            return;
        case 18:
            func_80106284();
            return;
        case 25:
            func_8010638C();
            return;
        case 8:
        case 11:
            if (chance_check(fdb50_close_chance())) {
                if (mem_s32(blk(0x48)) == 11)
                    ai_decide_close();
                else
                    ai_decide_opponent_focused();
                return;
            }
            break;
        default:
            break;
        }
        if (!fall) {
            u16 m = mem_u16(blk(0x8A));
            if (m & 2) {
                func_8010D4B8(0x801526E8);
                return;
            }
            Wrestler *s = g_ai_self;
            if (mem_u32(s->attrs + 0x30) & 4) {
                if ((m & 1) && (s->flags_ee & 2)) {
                    ai_set_mode(60);  // no return: on to the closing rolls
                } else if (chance_check(450)) {
                    ai_set_mode(7);
                    return;
                }
            }
        }
    }
    if (chance_check(mem_s32(blk(0x20))) &&
        chance_check(mem_s16(0x8015270C + 2u * (u32)(s32)mem_s8(0x80175AB8))) && chance_check(100)) {
        func_800FE854(1);
        return;
    }
    // The piece the symbols call sub_800FE188 starts in the test below.
    if (g_ai_self->flags_ee & 6)
        func_8010D4B8(0x80152700);
    else if (g_match_rules & 0x10000)
        func_8010D4B8(0x801526E8);
    else
        func_8010D4B8(0x801526D0);
}

// N64 0x800FDC40: not a function: the symbol table's sub_800FDC40 is the middle of func_800FDB50
// (0x800FDC40-0x800FDC50: "chance_check(700) passed: ai_set_mode(12)", then the shared epilogue at
// 0x800FE1D0). Nothing to port on its own; it is in func_800FDB50 above.

// N64 0x800FE188: not a function: the symbol table's sub_800FE188 is the tail of func_800FDB50
// (0x800FE188-0x800FE1D8: the flags_ee 0x06 / rule 0x10000 pick of the weighted list 0x80152700 /
// 0x801526E8 / 0x801526D0 and the epilogue). Nothing to port on its own; it is in func_800FDB50 above.

// N64 0x800FE1DC: against a finisher-mode opponent, after a skill roll (1 when it set a mode). With
// where-class 0x400 (block +0x8A), the two ring zones (block +0x42 / +0x54) different and the
// perceived distance (block +0x60) beyond 200: unarmed (flags_ef 0x01 clear) the weapon chance
// (0x80152724 by trait +38 times the f32 0x8015273C by attrs +6) for mode 112; else the trait +38
// chance (0x80152730), unless 42 or 43 is among the last 5 modes, for 50% 36 / 37. Then, with
// flags_e9 0x03 clear, the trait +37 chance (0x80152718) for 25% 51, else 55.
// No Mercy: ai_decide_change_area (0x800F2428). One function from 0x800FE1DC to 0x800FE417, which
// the symbol table cuts into sub_800FE1DC / sub_800FE224 / sub_800FE2C4 / sub_800FE33C (and the
// unnamed 0x800FE2CC-0x800FE33B). Where bit 0x400 (No Mercy 0x100); the "last 5 modes" tests are
// inline loops over the history 0x8015252C (No Mercy calls ai_mode_recent; written with it here, it
// reads the same entries); the modes are 112 / 36 / 37 / 51 / 55 and the excluded ones 42 / 43
// (No Mercy 101 / 33 / 34 / 41 / 45, excluded 35 / 36); the tables are this game's.
s32 func_800FE1DC() {
    Wrestler *s = g_ai_self;
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        return 0;
    if ((mem_u16(blk(0x8A)) & 0x400) && mem_s16(blk(0x42)) != mem_s16(blk(0x54)) &&
        200.0 < (f64)mem_f32(blk(0x60))) {  // the perceived distance to the opponent
        if (!(s->flags_ef & 1) &&  // not holding a weapon
            chance_check((s16)(s32)((f32)mem_s16(0x80152724 + 2u * (u32)(s32)mem_s8(0x80175B68)) *
                                    mem_f32(0x8015273C + 4u * (u32)(s32)mem_s8(s->attrs + 6))))) {
            ai_set_mode(112);
            return 1;
        }
        // The original inlines both history tests (first 5 of 0x8015252C + 20 x slot).
        if (chance_check(mem_s16(0x80152730 + 2u * (u32)(s32)mem_s8(0x80175B68))) &&  // trait +38
            !ai_mode_recent(42, 5) && !ai_mode_recent(43, 5)) {
            ai_set_mode(chance_check(500) ? 36 : 37);
            return 1;
        }
    }
    if (!(s->flags_e9 & 3) &&
        chance_check(mem_s16(0x80152718 + 2u * (u32)(s32)mem_s8(0x80175AB8)))) {  // trait +37
        ai_set_mode(chance_check(250) ? 51 : 55);
        return 1;
    }
    return 0;
}

// N64 0x800FE224: no code of its own: the middle of func_800FE1DC (0x800FE224-0x800FE2C3, the
// distance test and the weapon chance for mode 112). Ported there.

// N64 0x800FE2C4: no code of its own: a branch stub inside func_800FE1DC (mode 42 found in the
// history: `j 0x800FE340` with v0 = 1). Ported there.

// N64 0x800FE33C: no code of its own: the tail of func_800FE1DC (0x800FE33C-0x800FE417: the mode 43
// history test, the 36 / 37 roll, the flags_e9 / trait +37 roll for 51 / 55 and the epilogue).
// Ported there.

// N64 0x800FE424: no code of its own: 0x800FE424-0x800FE48F of ai_decide_engage_chance (the rule
// 0x10000 rate pick 0x80152778 / 0x80152764 and skill x rate). Already ported in vp_ai.cpp.

// N64 0x8010057C: a decider for where-class 0x100 / 0x200 (ai_choose_mode). The floor-timeout and
// tag deciders first. A marked CPU (flags_e9 0x01) at a line-up opponent (flags_e9 0x02, flags_f1
// 0x02): 37. Situation 26 / 27: ai_decide_wait_or_engage. (Dead history tests: state 15 in its last
// 10, 120 / 157 in the opponent's last 16 counted as negative, then a rand_pool_next 36 / 37 / on.)
// After a skill roll (else the list 0x801528A4): legal (flags_e9 0x08) armed with trait +38 at 3 at
// an opponent with flags5c 0x08: 37; legal with SPECIAL (flags_ee 0x02): 50% 36 / 37. Within 160:
// not situation 15, the opponent's flags5c 0x03 clear and the +38 chance (0x801528E8): at an
// opponent with 0x08, or with 0x10 failing the trait +34 chance (0x80152900), mode 1 when unarmed;
// with 0x10 and that chance 12 in situation 16, else 6; with neither nothing. Otherwise the +38
// chance (0x801528DC) doubled in situation 15 / 16 / 20 or halved elsewhere for 50% 36 / 37, and in
// situation 8 against an opponent targeting it the +37 chance (0x801528F4) for 56, else 57;
// otherwise the list 0x801528C4. Beyond 160: an opponent with flags5c 0x10 and not 0x05 in the same
// ring zone beyond 220 with the +37 chance: 13. Then unarmed the weapon chance (0x801528D0 x
// 0x80152914 by attrs +6, zero with end_flags 0x01 or, under block +0x88 0x20, no apron_walk_dpad)
// for 112; the +38 chance (0x801528DC) for 50% 36 / 37; unarmed the trait 0x80175B52 chance
// (0x8015290C) for 48; else the list 0x801528A4.
void func_8010057C() {
    s32 r;
    if (ai_decide_floor_timeout())
        return;
    if (ai_decide_tag())
        return;
    if ((g_ai_self->flags_e9 & 1) && (g_ai_opp->flags_e9 & 2) && (g_ai_opp->flags_f1 & 2))
        goto set37;
    if ((u32)(mem_s32(blk(0x48)) - 26) < 2) {  // the opponent's situation 26 / 27
        ai_decide_wait_or_engage();
        return;
    }
    // ? The original counts inline (as ai_history_count mode 0) and branches on a negative count,
    // which never happens: the 36 / 37 roll here and the rand_pool_next below are never reached.
    if (ai_history_count(g_ai_self->slot, 15, 10, 0) < 0)
        goto roll36;
    if (ai_history_count(g_ai_opp->slot, 120, 16, 0) < 0 || ai_history_count(g_ai_opp->slot, 157, 16, 0) < 0) {
        r = rand_pool_next();
        if (r < 400) {
            if (r < 200)
                goto set36;
            goto set37;
        }
    }
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        goto fallback;
    if (g_ai_self->flags_e9 & 8) {  // the legal man
        if ((g_ai_self->flags_ef & 1) && mem_s8(0x80175B68) == 3 && (g_ai_opp->flags5c & 8))
            goto set37;
        if (g_ai_self->flags_ee & 2)  // SPECIAL
            goto roll36;
    }
    {
        f64 d = (f64)mem_f32(blk(0x60));  // the perceived distance to the opponent
        if (d < 160.0) {
            s32 c = mem_s16(0x801528E8 + 2u * (u32)(s32)mem_s8(0x80175B68));  // trait +38
            if (mem_s32(blk(0x48)) != 15 && !(g_ai_opp->flags5c & 3) && chance_check(c)) {
                u16 of = g_ai_opp->flags5c;
                if (!(of & 8)) {
                    if (!(of & 0x10))
                        return;
                    if (chance_check(mem_s16(0x80152900 + 2u * (u32)(s32)mem_s8(0x8016C440)))) {  // trait +34
                        ai_set_mode(mem_s32(blk(0x48)) == 16 ? 12 : 6);
                        return;
                    }
                }
                if (g_ai_self->flags_ef & 1)
                    return;
                ai_set_mode(1);
                return;
            }
            s32 sit = mem_s32(blk(0x48));
            c = mem_s16(0x801528DC + 2u * (u32)(s32)mem_s8(0x80175B68));  // trait +38
            if (sit == 15 || sit == 16 || sit == 20) {
                if (chance_check(c << 1))
                    goto roll36;
            } else if (sit == 8) {
                if (g_ai_opp->opponent == g_ai_self->slot) {  // the opponent is after the CPU
                    ai_set_mode(chance_check(mem_s16(0x801528F4 + 2u * (u32)(s32)mem_s8(0x80175AB8))) ? 56 : 57);
                    return;
                }
            } else {
                if (chance_check(c / 2))  // the original: (c + sign) >> 1
                    goto roll36;
            }
            func_8010D4B8(0x801528C4);
            return;
        }
        u16 of = g_ai_opp->flags5c;
        if (!(of & 5) && (of & 0x10) && mem_s16(blk(0x42)) == mem_s16(blk(0x54)) && 220.0 < d &&
            chance_check(mem_s16(0x801528F4 + 2u * (u32)(s32)mem_s8(0x80175AB8)))) {  // trait +37
            ai_set_mode(13);
            return;
        }
    }
    if (!(g_ai_self->flags_ef & 1)) {  // not holding a weapon
        s32 c = (s16)(s32)((f32)mem_s16(0x801528D0 + 2u * (u32)(s32)mem_s8(0x80175B68)) *
                           mem_f32(0x80152914 + 4u * (u32)(s32)mem_s8(g_ai_self->attrs + 6)));
        if (g_ai_self->end_flags & 1)
            c = 0;
        if ((mem_u8(blk(0x88)) & 0x20) && !apron_walk_dpad(g_ai_self->slot))
            c = 0;
        if (chance_check(c)) {
            ai_set_mode(112);
            return;
        }
    }
    if (chance_check(mem_s16(0x801528DC + 2u * (u32)(s32)mem_s8(0x80175B68))))  // trait +38
        goto roll36;
    if (!(g_ai_self->flags_ef & 1) &&
        chance_check(mem_s16(0x8015290C + 2u * (u32)(s32)mem_s8(0x80175B52)))) {
        ai_set_mode(48);
        return;
    }
fallback:
    func_8010D4B8(0x801528A4);
    return;
roll36:
    if (!chance_check(500))
        goto set37;
set36:
    ai_set_mode(36);
    return;
set37:
    ai_set_mode(37);
}

// N64 0x80100BD0: a decider for where-class 0x20 (ai_choose_mode). Under rule 0x400 the legal man
// (flags_e9 0x08): 36. Then ai_decide_tag. In the opponent's ring zone (+0x82) within 170: 30% 6;
// on the apron side (flags5c 0x10) with block +0x88 0x20 and ai_apron_walk: 70; then on a 30% roll
// the trait +38 chance (0x80152924) for 42 unless 36 / 37 is among the last 10 modes, else 36 unless
// 42 / 43 is; failing those 15% 66. Farther: the +38 chance for 42 (not after 36 / 37), 15% 66,
// else 36 unless 42 / 43 was recent. In another ring zone: the +38 chance for 42 (not after 36 /
// 37), else the legal man 36.
void func_80100BD0() {
    if ((g_match_rules & 0x400) && (g_ai_self->flags_e9 & 8)) {
        ai_set_mode(36);
        return;
    }
    if (ai_decide_tag())
        return;
    // The original inlines every history test (first 10 of 0x8015252C + 20 x slot).
    if (g_ai_self->ring_zone == g_ai_opp->ring_zone) {
        if ((f64)mem_f32(blk(0x60)) < 170.0) {  // the perceived distance to the opponent
            if (chance_check(300)) {
                ai_set_mode(6);
                return;
            }
            if ((g_ai_self->flags5c & 0x10) && (mem_u8(blk(0x88)) & 0x20) && ai_apron_walk()) {
                ai_set_mode(70);
                return;
            }
            if (chance_check(300)) {
                if (chance_check(mem_s16(0x80152924 + 2u * (u32)(s32)mem_s8(0x80175B68))) &&
                    !ai_mode_recent(36, 10) && !ai_mode_recent(37, 10)) {
                    ai_set_mode(42);
                    return;
                }
                if (!ai_mode_recent(42, 10) && !ai_mode_recent(43, 10)) {
                    ai_set_mode(36);
                    return;
                }
            }
            if (chance_check(150))
                ai_set_mode(66);
            return;
        }
        if (chance_check(mem_s16(0x80152924 + 2u * (u32)(s32)mem_s8(0x80175B68))) &&
            !ai_mode_recent(36, 10) && !ai_mode_recent(37, 10)) {
            ai_set_mode(42);
            return;
        }
        if (chance_check(150)) {
            ai_set_mode(66);
            return;
        }
        if (!ai_mode_recent(42, 10) && !ai_mode_recent(43, 10))
            ai_set_mode(36);
        return;
    }
    if (chance_check(mem_s16(0x80152924 + 2u * (u32)(s32)mem_s8(0x80175B68))) &&
        !ai_mode_recent(36, 10) && !ai_mode_recent(37, 10)) {
        ai_set_mode(42);
        return;
    }
    if (g_ai_self->flags_e9 & 8)
        ai_set_mode(36);
}

// N64 0x80101334: a decider for where-class 0x08 (ai_choose_mode, with the byte 0x800B5D14 == 4).
// After ai_decide_tag: chance A (0x80152944) and B (0x80152950, +100 under rule 0x100) by trait +38,
// both x1.5 in finisher mode (flags_ee 0x04) and x0.5 against a finisher-mode opponent; B x0.5 x the
// count of state 27 in the opponent's last 16 states when 3+. After a skill roll (else the list
// 0x8015257C), by the opponent's situation: 11 against an opponent targeting it within 160: 24;
// 2 / 8 the same: an armed opponent the list 0x80152930, else 7; 26 / 27 ai_decide_wait_or_engage;
// 15, 16, 20 (+200 on A with ai_trait_flag2) and the rest count the climb moves (attrs +0x34 /
// +0x38 bits, by finisher mode). Passing A with the opponent's point z (0x80175B48) under 428: one
// climb move ai_try_corner_climb; two 47; three 50% the climb, else 47. Then, not situation 15 and
// the opponent's flags5c 0x01 clear: within 160 the trait +37 chance (0x80152590) and the +34
// chance (0x8015259C) for 12 / 6 (an 850 / 200 / 600 roll by situation; nothing at flags5c 0x04),
// failing +34 mode 1 (not at flags5c 0x02); beyond 170, not at 0x04, with dpad_held 0x400 30% 13.
// Then with its own point z (0x8016C198) under 200 unarmed the trait 0x80175B52 chance (0x801525B0)
// for 59; chance B for 44 unless 38 / 39 is among the last 10 modes; else the list 0x8015257C.
void func_80101334() {
    if (ai_decide_tag())
        return;
    s32 t38 = mem_s8(0x80175B68);  // trait +38
    s32 ca = mem_s16(0x80152944 + 2u * (u32)t38);
    s32 cb = mem_s16(0x80152950 + 2u * (u32)t38);
    if (g_match_rules & 0x100)
        cb += 100;
    if (g_ai_self->flags_ee & 4) {  // finisher mode
        cb = (s32)((f64)cb * 1.5);
        ca = (s32)((f64)ca * 1.5);
    }
    if (g_ai_opp->flags_ee & 4) {
        cb = (s32)((f64)cb * 0.5);
        ca = (s32)((f64)ca * 0.5);
    }
    // The original counts inline (state 27 in the opponent's first 16 history entries, 0x80175798).
    s32 n27 = ai_history_count(g_ai_opp->slot, 27, 16, 0);
    if (n27 >= 3)
        cb = (s32)((f64)cb * 0.5 * (f64)n27);
    s32 climb = 0;  // the climb moves the CPU has: +1 / +2 by bit
    s32 flag2 = ai_trait_flag2();
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        goto fallback;
    switch (mem_s32(blk(0x48))) {  // the opponent's situation
    case 11:
        if (g_ai_opp->opponent == g_ai_self->slot && (f64)mem_f32(blk(0x60)) < 160.0) {
            ai_set_mode(24);
            return;
        }
        break;
    case 2:
    case 8:
        if (g_ai_opp->opponent == g_ai_self->slot && (f64)mem_f32(blk(0x60)) < 160.0) {
            if (g_ai_opp->flags_ef & 1)  // the opponent holds a weapon
                func_8010D4B8(0x80152930);
            else
                ai_set_mode(7);
            return;
        }
        break;
    case 26:
    case 27:
        ai_decide_wait_or_engage();
        return;
    case 15:
        if (flag2)
            ca += 200;
        if (g_ai_self->flags_ee & 4) {
            climb += (mem_u16(g_ai_self->attrs + 0x38) & 0x1000) != 0;
        } else {
            u32 m = mem_u32(g_ai_self->attrs + 0x34);
            climb += (m & 0x40) != 0;
            if (m & 0x40000)
                climb += 2;
        }
        break;
    default: {
        s32 sit = mem_s32(blk(0x48));
        if ((sit == 16 || sit == 20) && flag2)
            ca += 200;
        u32 m;
        if (g_ai_self->flags_ee & 4) {
            u16 h = mem_u16(g_ai_self->attrs + 0x38);
            climb += (h & 0x800) != 0;
            m = h & 0x2000;
        } else {
            u32 w = mem_u32(g_ai_self->attrs + 0x34);
            climb += (w & 0x20) != 0;
            m = w & 0x20000;
        }
        if (m)
            climb += 2;
        break;
    }
    }
    if (chance_check(ca) && (f64)mem_f32(0x80175B48) < 428.0) {  // z of the opponent's point copy
        if (climb == 1) {
            if (ai_try_corner_climb())
                return;
        } else if (climb == 2) {
            ai_set_mode(47);
            return;
        } else if (climb == 3) {
            if (!chance_check(500) || !ai_try_corner_climb())
                ai_set_mode(47);
            return;
        }
    }
    if (mem_s32(blk(0x48)) != 15 && !(g_ai_opp->flags5c & 1)) {
        u16 of = g_ai_opp->flags5c;
        f64 d = (f64)mem_f32(blk(0x60));  // the perceived distance to the opponent
        if (d < 160.0) {
            if (chance_check(mem_s16(0x80152590 + 2u * (u32)(s32)mem_s8(0x80175AB8)))) {  // trait +37
                if (chance_check(mem_s16(0x8015259C + 2u * (u32)(s32)mem_s8(0x8016C440)))) {  // trait +34
                    if (!(g_ai_opp->flags5c & 4)) {
                        s32 sit = mem_s32(blk(0x48));
                        s32 c;
                        if (sit == 16)
                            c = 850;
                        else if (sit < 16)
                            c = 200;
                        else if (sit < 19)
                            c = 600;
                        else
                            c = 200;
                        ai_set_mode(chance_check(c) ? 12 : 6);
                        return;
                    }
                } else if (!(g_ai_opp->flags5c & 2)) {
                    ai_set_mode(1);
                    return;
                }
            }
        } else if (170.0 < d && !(of & 4) && (g_ai_opp->dpad_held & 0x400) && chance_check(300)) {
            // ? dpad_held bit 0x400 of the opponent: what it means here is not known
            ai_set_mode(13);
            return;
        }
    }
    if ((f64)mem_f32(0x8016C198) < 200.0 && !(g_ai_self->flags_ef & 1) &&  // z of the CPU's point copy
        chance_check(mem_s16(0x801525B0 + 2u * (u32)(s32)mem_s8(0x80175B52)))) {
        ai_set_mode(59);
        return;
    }
    // The original inlines both history tests (first 10 of 0x8015252C + 20 x slot).
    if (chance_check(cb) && !ai_mode_recent(38, 10) && !ai_mode_recent(39, 10)) {
        ai_set_mode(44);
        return;
    }
fallback:
    func_8010D4B8(0x8015257C);
}

// No address of its own: the state-history count the deciders below write out inline (the first n
// entries of the slot's state history, 0x80175798 + 32 x slot, equal to `value`). The callers test
// the count with < 0 / >= 0, so those tests always come out the same way (count >= 0).
static s32 unsorted08_state_history_count(s32 slot, s32 value, s32 n) {
    s32 count = 0;
    u32 h = 0x80175798 + 32u * (u32)slot;
    for (s32 i = 0; i < n; i++)
        count += mem_s16(h + 2u * (u32)i) == value;
    return count;
}

// N64 0x80101CAC: the CPU's choice for where-class 0x800 (ai_choose_mode, with the byte 0x800B5D14
// == 4). The floor time-out and ai_decide_tag first. A following wrestler (flags_e9 0x01) at a line-up
// opponent with flags_f1 0x02: 37. Then (history counts that always pass) an armed CPU (flags_ef 0x01)
// with trait +38 == 3 at an opponent in the ring (flags5c 0x08): 41; with SPECIAL (flags_ee 0x02) 50%
// 40, else 41. In another ring zone than the opponent: an unarmed CPU the trait +38 chance
// (0x8015295C) x the attribute scale (0x801525B8 by attrs +6) for 112 (zero once finished, end_flags
// 0x01, and with the walk flag when apron_walk_dpad says no), the trait +39 chance (0x801525B0) for
// 59, else 36. Same zone: a skill roll (failing: the list 0x8015257C); unless the situation is 15 or
// the opponent has flags5c 0x01, the trait +37 chance (0x80152590): then the trait +34 chance
// (0x8015259C) within 160 a strike (6; 12 armed in situation 16), beyond 170 armed mode 13 when the
// opponent's d-pad word at +0xA4 holds 0x100 (quarter 0) / 0x200 (quarter 3); without the +34 chance,
// within 160 unarmed at an opponent without flags5c 0x02: 1. Then by the situation: 8 within 160 at
// an unarmed opponent the trait +37 chance (0x80152590) for 56, else 57; 15 / 16 / 20 a finished CPU
// within 160 at an opponent without flags5c 0x02: 1 (not finished: 50% 40, else 41); 27
// ai_decide_wait_or_engage; others 20% then 50% 40 / 41, else the list.
void func_80101CAC() {
    if (ai_decide_floor_timeout())
        return;
    if (ai_decide_tag())
        return;
    bool roll_40_41 = false;  // L80101D24: 50% mode 40, else 41
    // State 0x0F among the CPU's last ten states: count < 0 never holds.
    if (unsorted08_state_history_count(g_ai_self->slot, 0x0F, 10) < 0) {
        roll_40_41 = true;
    } else {
        if ((g_ai_self->flags_e9 & 1) && (g_ai_opp->flags_e9 & 2) && (g_ai_opp->flags_f1 & 2)) {
            ai_set_mode(37);
            return;
        }
        // States 0x78 / 0x9D among the opponent's last 16: count < 0 never holds.
        bool rand_roll = unsorted08_state_history_count(g_ai_opp->slot, 0x78, 16) < 0 ||
                         unsorted08_state_history_count(g_ai_opp->slot, 0x9D, 16) < 0;
        if (rand_roll) {
            s32 r = rand_pool_next();
            if (r < 200) {
                if (r < 100)
                    ai_set_mode(40);
                else
                    ai_set_mode(41);
                return;
            }
        }
        // trait +38 at 0x80175B68
        if ((g_ai_self->flags_ef & 1) && mem_s8(0x80175B68) == 3 && (g_ai_opp->flags5c & 8)) {
            ai_set_mode(41);
            return;
        }
        if (g_ai_self->flags_ee & 2)  // SPECIAL
            roll_40_41 = true;
    }
    if (roll_40_41) {
        if (chance_check(500))
            ai_set_mode(40);
        else
            ai_set_mode(41);
        return;
    }
    Wrestler *s = g_ai_self;
    if (mem_s16(blk(0x42)) != mem_s16(blk(0x54))) {  // own ring zone vs the opponent's
        if (s->flags_ef & 1) {  // armed
            ai_set_mode(36);
            return;
        }
        // trait +38 chance x the attribute record's scale (0x801525B8 by its s8 at +6), in f32
        f32 scale = mem_f32(0x801525B8 + 4u * (u32)(s32)mem_s8(s->attrs + 6));
        s32 c = (s16)(s32)((f32)mem_s16(0x8015295C + 2u * (u32)(s32)mem_s8(0x80175B68)) * scale);
        c &= -(s32)((s->end_flags & 1) == 0);  // 0 once finished
        if (mem_u8(blk(0x88)) & 0x20)  // AI flags: the walk flag
            c &= -(s32)(apron_walk_dpad(s->slot) != 0);
        if (chance_check(c)) {
            ai_set_mode(112);
            return;
        }
        // trait +39 at 0x80175B52
        if (chance_check(mem_s16(0x801525B0 + 2u * (u32)(s32)mem_s8(0x80175B52)))) {
            ai_set_mode(59);  // No Mercy's ApronWait here
            return;
        }
        ai_set_mode(36);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        func_8010D4B8(0x8015257C);
        return;
    }
    // trait +37 at 0x80175AB8
    s32 c37 = mem_s16(0x80152590 + 2u * (u32)(s32)mem_s8(0x80175AB8));
    if (mem_s32(blk(0x48)) != 15 && !(g_ai_opp->flags5c & 1) && chance_check(c37)) {
        // trait +34 at 0x8016C440
        if (chance_check(mem_s16(0x8015259C + 2u * (u32)(s32)mem_s8(0x8016C440)))) {
            if (!(g_ai_opp->flags5c & 4)) {
                f64 d = (f64)mem_f32(blk(0x60));  // perceived distance
                if (d < 160.0) {
                    if ((g_ai_self->flags_ef & 1) && mem_s32(blk(0x48)) == 16)
                        ai_set_mode(12);
                    else
                        ai_set_mode(6);  // Strike
                    return;
                }
                if ((g_ai_self->flags_ef & 1) && 170.0 < d) {
                    s16 q = mem_s16(blk(0x40));  // the CPU's ring quarter
                    // The asm reads the halfword at +0xA4: the upper half of the s32 dpad_held.
                    u16 hi = (u16)((u32)g_ai_opp->dpad_held >> 16);
                    bool known = true;
                    u16 mask = 0;
                    if (q == 0)
                        mask = 256;
                    else if (q == 3)
                        mask = 512;
                    else
                        known = false;  // ? quarters 1 / 2: the original uses s1 unset (the caller's s1)
                    if (!known && hi != 0)
                        VP_UNPORTED("mode 13 mask for quarter 1 / 2 is the caller's s1");
                    if (hi & mask) {
                        ai_set_mode(13);
                        return;
                    }
                }
            }
        } else {
            if ((f64)mem_f32(blk(0x60)) < 160.0 && !(g_ai_self->flags_ef & 1) && !(g_ai_opp->flags5c & 2)) {
                ai_set_mode(1);  // EngageNearbyOpponent
                return;
            }
        }
    }
    // jump table 0x80155400, by the opponent's situation - 8
    switch (mem_s32(blk(0x48))) {
    case 8:
        if (!((f64)mem_f32(blk(0x60)) < 160.0) || (g_ai_opp->flags_ef & 1)) {
            func_8010D4B8(0x8015257C);
            return;
        }
        if (chance_check(mem_s16(0x80152590 + 2u * (u32)(s32)mem_s8(0x80175AB8))))
            ai_set_mode(56);
        else
            ai_set_mode(57);
        return;
    case 15:
    case 16:
    case 20:
        if (!(g_ai_self->end_flags & 1)) {
            if (chance_check(500))
                ai_set_mode(40);
            else
                ai_set_mode(41);
            return;
        }
        if (!((f64)mem_f32(blk(0x60)) < 160.0))
            return;
        if (g_ai_opp->flags5c & 2)
            return;
        ai_set_mode(1);
        return;
    case 27:
        ai_decide_wait_or_engage();
        return;
    default:
        if (!chance_check(200)) {
            func_8010D4B8(0x8015257C);
            return;
        }
        if (chance_check(500))
            ai_set_mode(40);
        else
            ai_set_mode(41);
        return;
    }
}

// N64 0x8010232C: the CPU's choice for where-class 0x1000 (ai_choose_mode, with 0x800B5D14 == 4). A
// finished CPU (end_flags 0x01): 45. ai_decide_tag; with the walk flag ai_decide_apron_side. A
// following wrestler at a line-up opponent with flags_f1 0x02: 39; (history counts that always pass)
// then a skill roll (failing: the list 0x8015257C). The legal man (flags_e9 0x08) armed with trait
// +38 == 3, or with SPECIAL: 39. By the situation: 8 / 11 an opponent targeting the CPU within 160
// the trait +35 / +36 chance (0x801525A8) for 7 / 24, else the list; 26 / 27
// ai_decide_wait_or_engage; 15 with the opponent's point z beyond 100 ai_try_ground_move(2), else 39.
// Others a 50% roll (100% in situations 16 / 20): within 160 at an opponent without flags5c 0x01 the
// trait +37 then +34 chances for a strike (6; 12 in situation 16) unless flags5c 0x04, or mode 1
// unless flags5c 0x02; z beyond 100 ai_try_run_at_dazed_opponent; beyond 170 with |x| under 140 at an
// opponent holding d-pad bit 0x800 mode 13; else 39 unless 44 was among its last ten modes. A failed
// roll or a recent 44: unarmed, the trait +38 chance (0x80152968) for 112, the trait +39 chance
// (0x801525B0) for 59, else the list.
void func_8010232C() {
    if (g_ai_self->end_flags & 1) {
        ai_set_mode(45);
        return;
    }
    if (ai_decide_tag())
        return;
    if (mem_u8(blk(0x88)) & 0x20) {  // AI flags: the walk flag
        ai_decide_apron_side();
        return;
    }
    bool mode_39 = false;  // L801028C8
    if ((g_ai_self->flags_e9 & 1) && (g_ai_opp->flags_e9 & 2) && (g_ai_opp->flags_f1 & 2))
        mode_39 = true;
    // State 0x0F among the CPU's last ten states: count < 0 never holds.
    else if (unsorted08_state_history_count(g_ai_self->slot, 0x0F, 10) < 0)
        mode_39 = true;
    else if ((unsorted08_state_history_count(g_ai_opp->slot, 0x78, 16) < 0 ||
              unsorted08_state_history_count(g_ai_opp->slot, 0x9D, 16) < 0) &&
             chance_check(400))
        mode_39 = true;
    if (mode_39) {
        ai_set_mode(39);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        func_8010D4B8(0x8015257C);
        return;
    }
    {
        const Wrestler *s = g_ai_self;
        if (s->flags_e9 & 8) {  // the legal man
            // trait +38 at 0x80175B68
            if (((s->flags_ef & 1) && mem_s8(0x80175B68) == 3) || (g_ai_self->flags_ee & 2)) {
                ai_set_mode(39);
                return;
            }
        }
    }
    s32 roll = 500;
    bool tail = false;  // L801028D8
    // jump table 0x80155460, by the opponent's situation - 8
    switch (mem_s32(blk(0x48))) {
    case 8:
        if (g_ai_opp->opponent != g_ai_self->slot || !((f64)mem_f32(blk(0x60)) < 160.0)) {
            func_8010D4B8(0x8015257C);
            return;
        }
        // trait +35 at 0x80175140
        if (!chance_check(mem_s16(0x801525A8 + 2u * (u32)(s32)mem_s8(0x80175140)))) {
            func_8010D4B8(0x8015257C);
            return;
        }
        ai_set_mode(7);
        return;
    case 11:
        if (g_ai_opp->opponent != g_ai_self->slot || !((f64)mem_f32(blk(0x60)) < 160.0)) {
            func_8010D4B8(0x8015257C);
            return;
        }
        // trait +36 at 0x80175B69; the same table as case 8
        if (!chance_check(mem_s16(0x801525A8 + 2u * (u32)(s32)mem_s8(0x80175B69)))) {
            func_8010D4B8(0x8015257C);
            return;
        }
        ai_set_mode(24);
        return;
    case 26:
    case 27:
        ai_decide_wait_or_engage();
        return;
    case 15:
        // z of the opponent's point copy (0x80175B40)
        if (100.0 < (f64)mem_f32(0x80175B48) && ai_try_ground_move(2))
            return;
        ai_set_mode(39);
        return;
    case 16:
    case 20:
        roll = 1000;
        break;
    default:
        break;
    }
    if (!chance_check(roll)) {
        tail = true;
    } else {
        if ((f64)mem_f32(blk(0x60)) < 160.0 && !(g_ai_opp->flags5c & 1) &&
            chance_check(mem_s16(0x80152590 + 2u * (u32)(s32)mem_s8(0x80175AB8)))) {  // trait +37
            // trait +34 at 0x8016C440
            if (chance_check(mem_s16(0x8015259C + 2u * (u32)(s32)mem_s8(0x8016C440))) && !(g_ai_opp->flags5c & 4)) {
                if (mem_s32(blk(0x48)) == 16)
                    ai_set_mode(12);
                else
                    ai_set_mode(6);  // Strike
                return;
            }
            if (!(g_ai_opp->flags5c & 2)) {
                ai_set_mode(1);  // EngageNearbyOpponent
                return;
            }
        }
        if (100.0 < (f64)mem_f32(0x80175B48) && ai_try_run_at_dazed_opponent())
            return;
        if (170.0 < (f64)mem_f32(blk(0x60)) && (f64)absf(mem_f32(0x80175B40)) < 140.0 &&
            (g_ai_opp->dpad_held & 0x800)) {
            ai_set_mode(13);
            return;
        }
        // Mode 44 among the CPU's last ten modes (0x8015252C + 20 x slot; ai_mode_recent written out).
        s32 recent = 0;
        u32 h = 0x8015252C + 20u * (u32)(s32)g_ai_self->slot;
        for (s32 i = 0; i < 10; i++) {
            if (mem_s16(h + 2u * (u32)i) == 44) {
                recent = 1;
                break;
            }
        }
        if (recent == 0) {
            ai_set_mode(39);
            return;
        }
        tail = true;
    }
    if (tail) {
        if (g_ai_self->flags_ef & 1) {  // armed
            func_8010D4B8(0x8015257C);
            return;
        }
        // trait +38 at 0x80175B68
        if (chance_check(mem_s16(0x80152968 + 2u * (u32)(s32)mem_s8(0x80175B68)))) {
            ai_set_mode(112);
            return;
        }
        // trait +39 at 0x80175B52
        if (chance_check(mem_s16(0x801525B0 + 2u * (u32)(s32)mem_s8(0x80175B52)))) {
            ai_set_mode(59);
            return;
        }
        func_8010D4B8(0x8015257C);
    }
}

// N64 0x80102970: the CPU's choice for where-class 0x2000 (ai_choose_mode, with 0x800B5D14 == 4). A
// finished CPU: 45. ai_decide_tag. With the walk flag, a CPU that may not act (wrestler_may_act 0)
// in slot 2 / 3: its point's z beyond 270 mode 134, else the apron walk (70). Then a skill roll
// (failing: the list 0x8015257C). The trait +38 chance (0x80152974) x the attribute scale and the
// trait +39 chance (0x801525B0): in another ring zone, unarmed, 112 / 59, else 39. Same zone:
// situation 8 within 160 the trait +35 chance (0x801525A8) for 7; 26 ai_decide_wait_or_engage. Within
// 160 at an opponent without flags5c 0x01 the trait +37 / +34 chances: 50% 12 else 6 (not with
// flags5c 0x04), or 1 (not with 0x02). Beyond 170 the +37 / +34 chances for 13 (not with 0x04); then
// unarmed the halved 112 / 59 chances; else the list.
void func_80102970() {
    if (g_ai_self->end_flags & 1) {
        ai_set_mode(45);
        return;
    }
    if (ai_decide_tag())
        return;
    if ((mem_u8(blk(0x88)) & 0x20) && !wrestler_may_act(g_ai_self) && ((u16)g_ai_self->slot & 2)) {
        if (270.0 < (f64)mem_f32(0x8016C198)) {  // z of the CPU's point copy (0x8016C190)
            ai_set_mode(134);
            return;
        }
        if (ai_apron_walk()) {
            ai_set_mode(70);  // No Mercy's WalkRandomlyByZone here
            return;
        }
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        func_8010D4B8(0x8015257C);
        return;
    }
    Wrestler *s = g_ai_self;
    // trait +38 chance x the attribute record's scale (0x801525B8 by its s8 at +6), in f32
    f32 scale = mem_f32(0x801525B8 + 4u * (u32)(s32)mem_s8(s->attrs + 6));
    s32 c112 = (s16)(s32)((f32)mem_s16(0x80152974 + 2u * (u32)(s32)mem_s8(0x80175B68)) * scale);
    s32 c59 = mem_s16(0x801525B0 + 2u * (u32)(s32)mem_s8(0x80175B52));  // trait +39
    if (mem_s16(blk(0x42)) != mem_s16(blk(0x54))) {  // own ring zone vs the opponent's
        if (!(s->flags_ef & 1)) {
            if (chance_check(c112)) {
                ai_set_mode(112);
                return;
            }
            if (chance_check(c59)) {
                ai_set_mode(59);
                return;
            }
        }
        ai_set_mode(39);
        return;
    }
    s32 sit = mem_s32(blk(0x48));
    if (sit == 8) {
        // trait +35 at 0x80175140
        if ((f64)mem_f32(blk(0x60)) < 160.0 && chance_check(mem_s16(0x801525A8 + 2u * (u32)(s32)mem_s8(0x80175140)))) {
            ai_set_mode(7);
            return;
        }
    } else if (sit == 26) {
        ai_decide_wait_or_engage();
        return;
    }
    if ((f64)mem_f32(blk(0x60)) < 160.0 && !(g_ai_opp->flags5c & 1) &&
        chance_check(mem_s16(0x80152590 + 2u * (u32)(s32)mem_s8(0x80175AB8)))) {  // trait +37
        // trait +34 at 0x8016C440
        if (chance_check(mem_s16(0x8015259C + 2u * (u32)(s32)mem_s8(0x8016C440))) && !(g_ai_opp->flags5c & 4)) {
            if (chance_check(500))
                ai_set_mode(12);
            else
                ai_set_mode(6);  // Strike
            return;
        }
        if (!(g_ai_opp->flags5c & 2)) {
            ai_set_mode(1);  // EngageNearbyOpponent
            return;
        }
    }
    if (!(170.0 < (f64)mem_f32(blk(0x60)))) {
        func_8010D4B8(0x8015257C);
        return;
    }
    if (chance_check(mem_s16(0x80152590 + 2u * (u32)(s32)mem_s8(0x80175AB8))) &&
        chance_check(mem_s16(0x8015259C + 2u * (u32)(s32)mem_s8(0x8016C440))) && !(g_ai_opp->flags5c & 4)) {
        ai_set_mode(13);
        return;
    }
    if (g_ai_self->flags_ef & 1) {  // armed
        func_8010D4B8(0x8015257C);
        return;
    }
    if (chance_check(c112 / 2)) {
        ai_set_mode(112);
        return;
    }
    if (!chance_check(c59 / 2)) {
        func_8010D4B8(0x8015257C);
        return;
    }
    ai_set_mode(59);
}

// N64 0x80102DCC: the CPU's choice for where-class 0x4000 (ai_choose_mode, with 0x800B5D14 == 4). A
// finished CPU: 45. ai_decide_tag. Outside rules 0x404: (a history count that always passes) the
// trait +38 chance (0x8015298C, +150 under rule 0x100; x 1.5 in the CPU's finisher mode, flags_ee
// 0x04; x 0.5 in the opponent's; 1000 armed) for 45. Then a skill roll (failing: the list
// 0x8015257C). The trait +38 chance (0x80152980) x the attribute scale and the trait +39 chance
// (0x801525B0): in another ring zone, unarmed, 112 / 59, else 38. Same zone: situation 8 the trait
// +35 chance (0x801525A8) within 160: 54 when armed with trait +38 == 3, else 7; situation 11 within
// 160: 54. Then within 170 at an opponent without flags5c 0x05, unarmed: within 160 the +37 / +34
// chances for 6, else 98; beyond, unarmed, the halved 112 / 59 chances; else the list.
void func_80102DCC() {
    if (g_ai_self->end_flags & 1) {
        ai_set_mode(45);
        return;
    }
    if (ai_decide_tag())
        return;
    if (!(g_match_rules & 0x404)) {
        bool to_45 = false;
        bool roll = true;
        // State 0x0D among the CPU's last ten states: count < 0 never holds.
        if (unsorted08_state_history_count(g_ai_self->slot, 0x0D, 10) < 0) {
            if (!(g_ai_opp->flags_ee & 4)) {
                to_45 = true;
                roll = false;
            }
        }
        if (roll) {
            // trait +38 at 0x80175B68
            s32 c = mem_s16(0x8015298C + 2u * (u32)(s32)mem_s8(0x80175B68));
            if (g_match_rules & 0x100)
                c += 150;
            const Wrestler *s = g_ai_self;
            if (s->flags_ee & 4)  // the CPU in finisher mode
                c = (s32)((f64)c * 1.5);
            if (g_ai_opp->flags_ee & 4)  // the opponent in finisher mode
                c = (s32)((f64)c * 0.5);
            if (s->flags_ef & 1)  // armed
                c = 1000;
            if (chance_check(c))
                to_45 = true;
        }
        if (to_45) {
            ai_set_mode(45);
            return;
        }
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        func_8010D4B8(0x8015257C);
        return;
    }
    Wrestler *s = g_ai_self;
    // trait +38 chance x the attribute record's scale (0x801525B8 by its s8 at +6), in f32
    f32 scale = mem_f32(0x801525B8 + 4u * (u32)(s32)mem_s8(s->attrs + 6));
    s32 c112 = (s16)(s32)((f32)mem_s16(0x80152980 + 2u * (u32)(s32)mem_s8(0x80175B68)) * scale);
    s32 c59 = mem_s16(0x801525B0 + 2u * (u32)(s32)mem_s8(0x80175B52));  // trait +39
    if (mem_s16(blk(0x42)) != mem_s16(blk(0x54))) {  // own ring zone vs the opponent's
        if (!(s->flags_ef & 1)) {
            if (chance_check(c112)) {
                ai_set_mode(112);
                return;
            }
            if (chance_check(c59)) {
                ai_set_mode(59);
                return;
            }
        }
        ai_set_mode(38);
        return;
    }
    s32 sit = mem_s32(blk(0x48));
    if (sit == 8) {
        // trait +35 at 0x80175140
        if (chance_check(mem_s16(0x801525A8 + 2u * (u32)(s32)mem_s8(0x80175140))) &&
            (f64)mem_f32(blk(0x60)) < 160.0) {
            if ((g_ai_self->flags_ef & 1) && mem_s8(0x80175B68) == 3)
                ai_set_mode(54);
            else
                ai_set_mode(7);
            return;
        }
    } else if (sit == 11) {
        if ((f64)mem_f32(blk(0x60)) < 160.0) {
            ai_set_mode(54);
            return;
        }
    }
    f64 d = (f64)mem_f32(blk(0x60));  // perceived distance
    if (d < 170.0) {
        if (g_ai_opp->flags5c & 5) {
            func_8010D4B8(0x8015257C);
            return;
        }
        if (g_ai_self->flags_ef & 1) {  // armed
            func_8010D4B8(0x8015257C);
            return;
        }
        if (d < 160.0 && chance_check(mem_s16(0x80152590 + 2u * (u32)(s32)mem_s8(0x80175AB8))) &&
            chance_check(mem_s16(0x8015259C + 2u * (u32)(s32)mem_s8(0x8016C440)))) {  // traits +37 / +34
            ai_set_mode(6);  // Strike
            return;
        }
        ai_set_mode(98);
        return;
    }
    if (g_ai_self->flags_ef & 1) {  // armed
        func_8010D4B8(0x8015257C);
        return;
    }
    if (chance_check(c112 / 2)) {
        ai_set_mode(112);
        return;
    }
    if (!chance_check(c59 / 2)) {
        func_8010D4B8(0x8015257C);
        return;
    }
    ai_set_mode(59);
}

// N64 0x801040D0: presses C-right (AI block +0x0E = 1) to switch focus, when the CPU can: in state 1,
// in state 10 with act_flags 0x02, or in state 82 at step 2.
void func_801040D0() {
    const Wrestler *s = g_ai_self;
    s16 st = s->state;
    if (st == 10) {
        if (!(s->act_flags & 2))
            return;
    } else if (st < 11) {
        if (st != 1)
            return;
    } else {
        if (st != 82)
            return;
        if (s->state_step != 2)
            return;
    }
    mem_w16(blk(0x0E), 1);  // the AI's pressed buttons: C-right
}

// N64 0x8010619C: a mode decider. With SPECIAL (flags_ee 0x02) the taunt (60). Beyond 170 a skill
// roll for func_800FE854(1) (the grapple try), else 58; within 160 the trait +34 chance (0x80152B14,
// x 10) picks the list 0x80152AFC, else the list 0x80152B08; between 160 and 170 mode 58.
void func_8010619C() {
    if (g_ai_self->flags_ee & 2) {
        ai_set_mode(60);  // No Mercy's ApronWaitAndTaunt here
        return;
    }
    f64 d = (f64)mem_f32(blk(0x60));  // perceived distance
    if (170.0 < d) {
        if (!chance_check(mem_s32(blk(0x20)))) {  // skill
            ai_set_mode(58);
            return;
        }
        func_800FE854(1);
        return;
    }
    // trait +34 at 0x8016C440
    s32 c = mem_s16(0x80152B14 + 2u * (u32)(s32)mem_s8(0x8016C440));
    if (!(d < 160.0)) {
        ai_set_mode(58);
        return;
    }
    if (chance_check(c * 10))
        func_8010D4B8(0x80152AFC);
    else
        func_8010D4B8(0x80152B08);
}

// N64 0x80106284: a mode decider. With SPECIAL the taunt (60). A failed skill roll: 58. Beyond 170 a
// second skill roll for func_800FE854(1), else 58; beyond 160 58; within 160 the trait +34 chance
// (0x80152B38, x 10) picks the list 0x80152B20, else the list 0x80152B2C.
void func_80106284() {
    if (g_ai_self->flags_ee & 2) {
        ai_set_mode(60);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_set_mode(58);
        return;
    }
    f64 d = (f64)mem_f32(blk(0x60));  // perceived distance
    if (170.0 < d) {
        if (!chance_check(mem_s32(blk(0x20)))) {
            ai_set_mode(58);
            return;
        }
        func_800FE854(1);
        return;
    }
    if (160.0 < d) {
        ai_set_mode(58);
        return;
    }
    // trait +34 at 0x8016C440
    s32 c = mem_s16(0x80152B38 + 2u * (u32)(s32)mem_s8(0x8016C440));
    if (chance_check(c * 10))
        func_8010D4B8(0x80152B20);
    else
        func_8010D4B8(0x80152B2C);
}

// N64 0x8010638C: a mode decider. With SPECIAL the taunt (60). Under rule 0x10000 a skill roll picks
// the list 0x80152B44. Beyond 160 a skill roll (failing: nothing) picks the list 0x80152B58 with
// attrs +0x30 bit 0x04, else 0x80152B64; within, a skill roll (failing: nothing) gives 55 with that
// bit, else the list 0x80152B78.
void func_8010638C() {
    if (g_ai_self->flags_ee & 2) {
        ai_set_mode(60);
        return;
    }
    if ((g_match_rules & 0x10000) && chance_check(mem_s32(blk(0x20)))) {  // skill
        func_8010D4B8(0x80152B44);
        return;
    }
    if (160.0 < (f64)mem_f32(blk(0x60))) {  // perceived distance
        if (!chance_check(mem_s32(blk(0x20))))
            return;
        if (mem_u32(g_ai_self->attrs + 0x30) & 4)
            func_8010D4B8(0x80152B58);
        else
            func_8010D4B8(0x80152B64);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20))))
        return;
    if (mem_u32(g_ai_self->attrs + 0x30) & 4) {
        ai_set_mode(55);  // No Mercy's BackAway here
        return;
    }
    func_8010D4B8(0x80152B78);
}

// N64 0x80107CC4: a chance (out of 1000) from the CPU's and its opponent's s16 at +0x18: CPU 1 against
// 5: 250, against 6: 150, against 268: 100; CPU 3 / 5 against 1: 150; otherwise 25.
s32 func_80107CC4() {
    s16 a = wf<s16>(g_ai_self, 0x18);
    if (a == 3 || a == 5)
        return wf<s16>(g_ai_opp, 0x18) == 1 ? 150 : 25;
    if (a != 1)
        return 25;
    s16 b = wf<s16>(g_ai_opp, 0x18);
    if (b == 6)
        return 150;
    if (b == 5)
        return 250;
    if (b == 268)
        return 100;
    return 25;
}

// N64 0x80109084: the CPU against a lying or dazed opponent (situations 16, 19, 20, 23, 24 of the
// standing decider). In the ring (block +0x8A 0x01) with the weak-opponent plan (0x801758D0[slot])
// ai_decide_vs_lying_c first. Then a pairing special: in the ring or block +0x8A 0x8400, in finisher
// mode (flags_ee 0x04) without bonus_flags 0x04, with attrs +0x38 bits 0xC0000, a finisher other than
// 0x47 / 0x52 and block +0x3C / +0x4C both under 30, a roll by the two wrestlers' +0x18 (roster id?)
// for mode 104. flags_ee 0x02: mode 60. Not in finisher mode with block +0x50 81+, the trait
// 0x80175B52 chance (0x80152CD4) for 59 (match type 0x100 in the ring: 5% mode 126). Else lying (20)
// beyond 130 mode 58, otherwise ai_decide_vs_lying_b.
// No Mercy: ai_decide_vs_lying (0x800F9E40), proposed (the group gives no counterpart). New here: the
// mode-104 block by roster id; situation 20 (No Mercy 19); mode numbers differ.
void func_80109084() {
    Wrestler *s = g_ai_self;
    // 0x801758D0[slot]: the weak-opponent plan byte (No Mercy's 0x8016B718), read signed
    if ((mem_u16(blk(0x8A)) & 1) && mem_s8(0x801758D0u + (u32)(s32)s->slot) != 0) {
        if (ai_decide_vs_lying_c())
            return;
    }
    if (mem_u16(blk(0x8A)) & 0x8401) {
        s = g_ai_self;
        if ((s->flags_ee & 4) && !(s->bonus_flags & 4) && (mem_u32(s->attrs + 0x38) & 0xC0000)) {
            s32 fin = mem_s32(0x80175130u + 4u * (u32)(s32)s->slot);  // the slot's finisher
            if (fin != 0x47 && fin != 0x52 && mem_s16(blk(0x3C)) < 30 && mem_s16(blk(0x4C)) < 30) {
                // ? +0x18: the roster id (as the other AI code reads it); the chance depends on who
                // the CPU and its opponent are
                s32 me = wf<s16>(s, 0x18);
                s32 c = 25;
                if (me == 3 || me == 5) {
                    if (wf<s16>(g_ai_opp, 0x18) == 1)
                        c = 150;
                } else if (me == 1) {
                    s32 op = wf<s16>(g_ai_opp, 0x18);
                    if (op == 6)
                        c = 150;
                    else if (op == 5)
                        c = 250;
                    else if (op == 268)
                        c = 100;
                }
                if (chance_check(c)) {
                    ai_set_mode(104);
                    return;
                }
            }
        }
    }
    u8 ee = g_ai_self->flags_ee;
    if (ee & 2) {
        ai_set_mode(60);  // No Mercy's ApronWaitAndTaunt here
        return;
    }
    // block +0x50: how long the opponent has been down, perceived (No Mercy's AI_OPP_DOWN)
    if (!(ee & 4) && mem_s16(blk(0x50)) >= 81 &&
        chance_check(mem_s16(0x80152CD4u + 2u * (u32)(s32)mem_s8(0x80175B52)))) {  // trait +39
        if ((g_match_type & 0x100) && (mem_u16(blk(0x8A)) & 1) && chance_check(50))
            ai_set_mode(126);  // No Mercy's SpecialMove here
        else
            ai_set_mode(59);  // taunt (No Mercy's ApronWait)
        return;
    }
    if (mem_s32(blk(0x48)) == 20 && 130.0 < (f64)mem_f32(blk(0x68)))  // lying, beyond 130
        ai_set_mode(58);  // approach_downed
    else
        ai_decide_vs_lying_b();
}

// N64 0x80109B08: at a downed opponent, the far choice (1 when it set a mode, except mode 6). Lying
// (situation 20) mode 65. Beyond 200 (block +0x60) a 60% roll and the trait 0x80175AB8 chance
// (0x80152CDC) for mode 13. Then 6 or 12: healthy (block +0x4C 100+) 50 / 50; hurt, in the ring
// (block +0x8A 0x01), 25% a favourite of moves 192 / 194 / 196 / 198 (move-set flag 0x8000) for modes
// 14 / 15 / 16 / 17, else 90% 12. 12: beyond 200 mode 58, else 12. 6: beyond 200 58, else mode 6,
// returning 0. The slot argument is not read.
// No Mercy: ai_decide_vs_down_far (0x800FA5E0), proposed (the group gives no counterpart). Mode numbers
// and the lying situation (20, No Mercy 19) differ; the move records are 32 bytes with the flags at
// +0x1C (No Mercy 36 / +0x20); the health is read again after the healthy roll.
s32 func_80109B08(s32 slot) {
    (void)slot;  // the original overwrites a0 at once
    if (mem_s32(blk(0x48)) == 20) {  // the opponent's situation: lying
        ai_set_mode(65);
        return 1;
    }
    if (200.0 < (f64)mem_f32(blk(0x60)) && chance_check(600) &&
        chance_check(mem_s16(0x80152CDCu + 2u * (u32)(s32)mem_s8(0x80175AB8)))) {  // trait +37
        ai_set_mode(13);  // No Mercy's EvadeAndCounter here
        return 1;
    }
    s32 v = 0;  // ? left unset by the original on no path that reads it
    bool hurt = mem_s16(blk(0x4C)) < 100;  // the opponent's health, perceived
    if (!hurt) {
        v = chance_check(500) ? 12 : 6;
        hurt = mem_s16(blk(0x4C)) < 100;  // the original reads it again
    }
    if (hurt) {
        if ((mem_u16(blk(0x8A)) & 1) && chance_check(250)) {
            u32 ms = mem_u32(blk(0x90));  // the slot's move set, 32-byte records
            if (mem_u32(ms + 0x181C) & 0x8000) {  // move 192 a favourite
                ai_set_mode(14);
                return 1;
            }
            if (mem_u32(ms + 0x185C) & 0x8000) {  // move 194
                ai_set_mode(15);
                return 1;
            }
            if (mem_u32(ms + 0x189C) & 0x8000) {  // move 196
                ai_set_mode(16);
                return 1;
            }
            if (mem_u32(ms + 0x18DC) & 0x8000) {  // move 198
                ai_set_mode(17);
                return 1;
            }
        }
        v = chance_check(900) ? 12 : 6;
    }
    if (v == 6) {
        if (200.0 < (f64)mem_f32(blk(0x60))) {
            ai_set_mode(58);  // approach_downed
            return 1;
        }
        ai_set_mode(6);  // strike
        return 0;
    }
    if (v == 12) {
        ai_set_mode(200.0 < (f64)mem_f32(blk(0x60)) ? 58 : 12);  // 12: No Mercy's StrikeThenFollowUp
        return 1;
    }
    return 0;
}

// N64 0x80109CF0: at a downed opponent, the near choice (1 when it set a mode). Lying (situation 20)
// mode 65. Healthy (block +0x4C 100+): 50 / 50 modes 1 / 2; hurt: in the ring 25% a favourite move
// 104 / 105 for modes 4 / 5, else 90% 2. Mode 1 beyond 160, mode 2 beyond 130 (block +0x60): mode 58.
// The slot argument is not read.
// No Mercy: ai_decide_vs_down_near (0x800FA7C8), proposed (the group gives no counterpart). Mode
// numbers and the lying situation (20) differ; 32-byte move records, flags at +0x1C; the health is
// read again after the healthy roll.
s32 func_80109CF0(s32 slot) {
    (void)slot;  // the original overwrites a0 at once
    if (mem_s32(blk(0x48)) == 20) {  // lying
        ai_set_mode(65);
        return 1;
    }
    s32 v = 0;  // ? left unset by the original on no path that reads it
    bool hurt = mem_s16(blk(0x4C)) < 100;
    if (!hurt) {
        v = chance_check(500) ? 2 : 1;
        hurt = mem_s16(blk(0x4C)) < 100;  // the original reads it again
    }
    if (hurt) {
        if ((mem_u16(blk(0x8A)) & 1) && chance_check(250)) {
            u32 ms = mem_u32(blk(0x90));  // the slot's move set
            if (mem_u32(ms + 0xD1C) & 0x8000) {  // move 104 a favourite
                ai_set_mode(4);
                return 1;
            }
            if (mem_u32(ms + 0xD3C) & 0x8000) {  // move 105
                ai_set_mode(5);
                return 1;
            }
        }
        v = chance_check(900) ? 2 : 1;
    }
    if (v == 1) {
        ai_set_mode(160.0 < (f64)mem_f32(blk(0x60)) ? 58 : 1);
        return 1;
    }
    if (v == 2) {
        ai_set_mode(130.0 < (f64)mem_f32(blk(0x60)) ? 58 : 2);
        return 1;
    }
    return 0;
}

// N64 0x8010C78C: the mount attacker's strike buttons (state 0x60). Once per blow (state_flags 0x04
// not yet set): A or B pressed sets state_flags 0x04 and keeps the d-pad's side + 1 at +0x7B; A also
// sets 0x08 (the time-out move).
void func_8010C78C(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u16 f = w->state_flags;
    if (f & 4)
        return;
    if (!(ctx->pressed & 0xC000))  // A / B
        return;
    w->state_flags = f | 4;
    s32 side = dpad_to_side(ctx->buttons);
    wf<u8>(ctx->self, 0x7B) = (u8)(side + 1);  // the side of the blow
    if (ctx->pressed & 0x8000)  // A
        ctx->self->state_flags |= 8;
}

// N64 0x8010C808: the mount's push-off (1 when it happened). The attacker (state 96, 0x60): +0x72 |=
// 0x05; with its state_flags 0x10 (set by the defender) it is thrown off, 7989 (8004 with the opponent
// face down, flags8a 0x01), step 10. The defender (0x61): +0x72 |= 0x06; with the attacker's
// state_flags 0x10 it plays the attacker's animation + 1, step 2.
s32 func_8010C808(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state == 96) {  // 0x60: the mount attacker
        wf<u8>(w, 0x72) |= 5;
        if (!(ctx->self->state_flags & 0x10))
            return 0;
        wrestler_set_anim(ctx->self, (ctx->rec_a->flags8a & 1) ? 8004 : 7989, 6);
        ctx->self->state_step = 10;
        return 1;
    }
    wf<u8>(w, 0x72) |= 6;
    Wrestler *a = ctx->rec_a;
    if (!(a->state_flags & 0x10))
        return 0;
    wrestler_set_anim(ctx->self, (s32)a->anim_id + 1, 6);
    ctx->self->state_step = 2;
    return 1;
}

// N64 0x8010C8D8: the mount defender's guard test (state 0x61; 1 when it guards). Against the
// attacker's time-out move (its state_flags 0x08): a roll of 1000 / (attacker's blows (aux_timer) + 8 -
// own guards (+0x8A), at least 1). Otherwise, not CPU-blocked (flags_e9 0x01), the d-pad must match the
// table 0x80152DF0 entry for the attacker's side (+0x7B): face down (flags8a 0x01) it sets the attacker's
// state_flags 0x40 at once; then by the guards so far (0-2) the chance 0x80152E04 sets it too. Returns 1
// whenever the d-pad matched.
s32 func_8010C8D8(WrestlerCtx *ctx) {
    Wrestler *a = ctx->rec_a;
    u16 af = a->state_flags;
    if (af & 8) {
        Wrestler *s = ctx->self;
        if (s->flags_e9 & 1)
            return 0;
        s32 n = (s32)(s16)a->aux_timer + 8 - (s32)s->slide_frames;  // ? lh on aux_timer
        if (n <= 0)
            n = 1;
        f64 r = 1.0 / (f64)n * 1000.0;
        return chance_check((s32)r);  // trunc.w.d
    }
    Wrestler *s = ctx->self;
    if (s->flags_e9 & 1)
        return 0;
    if ((u32)(ctx->buttons & 0xF00) != (u32)mem_u16(0x80152DF0u + 2u * (u32)(s32)wf<s8>(a, 0x7B)))
        return 0;
    if (s->flags8a & 1)  // face down
        a->state_flags = af | 0x40;  // the flags read on entry
    s32 n = ctx->self->slide_frames;
    if (n >= 3)
        n = 2;
    if (!chance_check(mem_s16(0x80152E04u + 2u * (u32)n)))
        return 1;
    ctx->rec_a->state_flags |= 0x40;
    return 1;
}

// N64 0x8010CA04: the standing strike exchange attacker's next-blow test (state 0x5A; 1 to queue
// it). Never while func_800FB8A8 holds (0). The finishing move: with flags78 0x01 and attrs +0x38 bit
// 0x01, or flags78 0x02 and attrs +0x38 bit 0x04, and ctx +0x14 set, flags78 0x400000 and 1. Else 1 when
// A or B is pressed.
s32 func_8010CA04(WrestlerCtx *ctx) {
    if (func_800FB8A8())
        return 0;
    Wrestler *w = ctx->self;
    u32 f = w->flags78;
    if (((f & 1) && (mem_u16(w->attrs + 0x38) & 1)) || ((f & 2) && (mem_u16(w->attrs + 0x38) & 4))) {
        if (ctx->in_byte != 0) {
            ctx->self->flags78 |= 0x400000;
            return 1;
        }
    }
    return (ctx->pressed & 0xC000) ? 1 : 0;  // A / B
}

// N64 0x8010CCC0: the standing strike exchange defender's d-pad (state 0x5B; 0 nothing, 1 block, 2
// counter). Only on the frame before the attacker's hit frame (anim_frame == anim_player[8] - 1), when
// the attacker's move record +0x1C bit 0x01 allows it, not CPU-blocked (flags_e9 0x01), and the d-pad
// matching the table 0x80152DF0 entry for the attacker's side (+0x7B): counts a block (+0x8A). With
// blows left (attacker's aux_timer) and no flags78 0x800000, and either no flags78 0x01 or own
// flags_ee 0x0C, the chance 0x80152E0C by the blocks (up to 5) counters with the attacker's move's
// offset (move_anim_offset of move_num): 2. Blows left or 0x800000: the block move (move_num + 1), 1.
// The last blow: the counter of move_num - 2, 2.
s32 func_8010CCC0(WrestlerCtx *ctx) {
    Wrestler *a = ctx->rec_a;
    s32 hit = a->anim_player[8];  // the hit frame (u8)
    s32 fr = a->anim_frame;
    if (fr < hit - 1)
        return 0;
    if (!(fr < hit))
        return 0;
    if (!(mem_u32(a->move + 0x1C) & 1))
        return 0;
    Wrestler *s = ctx->self;
    if (s->flags_e9 & 1)
        return 0;
    if ((u32)(ctx->buttons & 0xF00) != (u32)mem_u16(0x80152DF0u + 2u * (u32)(s32)wf<s8>(a, 0x7B)))
        return 0;
    s->slide_frames = (s16)(s->slide_frames + 1);  // ? +0x8A: the blocks
    s32 mv;
    bool counter = false;
    a = ctx->rec_a;
    if ((s16)a->aux_timer != 0) {  // blows left (lh)
        u32 f = a->flags78;
        if (!(f & 0x800000) && (!(f & 1) || (ctx->self->flags_ee & 0xC))) {
            s32 n = ctx->self->slide_frames;
            if (n >= 5)
                n = 5;
            if (chance_check(mem_s16(0x80152E0Cu + 2u * (u32)n)))
                counter = true;
        }
    }
    if (counter) {
        Wrestler *b = ctx->rec_a;
        mv = move_anim_offset(b, ctx->self, b->move_num);
    } else if ((s16)ctx->rec_a->aux_timer != 0 || (ctx->rec_a->flags78 & 0x800000)) {
        Wrestler *b = ctx->rec_a;
        wrestler_start_move(ctx->self, b->slot, (s32)b->move_num + 1);  // the block
        return 1;
    } else {
        Wrestler *b = ctx->rec_a;
        mv = move_anim_offset(b, ctx->self, (s32)b->move_num - 2);
    }
    wrestler_start_move(ctx->self, ctx->rec_a->slot, mv);  // the counter
    return 2;
}

// N64 0x8010CE50: the strike exchange defender's last chance to reverse the attacker's finishing
// move (state 0x5B steps 7 / 8). Clears the low nibble of flags_f0 every frame. Not for moves 0x46 /
// 0x48, only when the move record +0x1C bit 0x01 allows it, and not when only the attacker is in
// finisher mode (flags_ee 0x04). With attrs +0x30 bit 0x1000 a chance_roll kind 10; else, not
// CPU-blocked (flags_e9 0x01), the d-pad (left read as right) must match the table 0x80152DF0 entry for
// the attacker's side (+0x7B), then 50%. On success flags_f0 0x02 and the move at offset 0 of the
// attacker's, from ctx slot_a.
void func_8010CE50(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->flags_f0 &= 0xF0;
    Wrestler *a = ctx->rec_a;
    s32 mn = a->move_num;
    if (mn == 0x46 || mn == 0x48)
        return;
    if (!(mem_u32(a->move + 0x1C) & 1))
        return;
    if ((a->flags_ee & 4) && !(ctx->self->flags_ee & 4))
        return;
    Wrestler *s = ctx->self;
    s32 ok;
    if (mem_u32(s->attrs + 0x30) & 0x1000) {
        ok = chance_roll(s, a, 10);
    } else {
        if (s->flags_e9 & 1)
            return;
        u16 b = ctx->buttons;
        u32 d = b & 0xF00;
        if (b & 0x200)  // d-pad left: taken as right
            d = (u32)(b & 0xD00) | 0x100;
        if (d != (u32)mem_u16(0x80152DF0u + 2u * (u32)(s32)wf<s8>(a, 0x7B)))
            return;
        ok = chance_check(500);
    }
    if (!ok)
        return;
    ctx->self->flags_f0 |= 2;
    s32 mv = move_anim_offset(ctx->rec_a, ctx->self, 0);
    wrestler_start_move(ctx->self, ctx->slot_a, mv);
}

// N64 0x8010CF88: a wrestler's strike exchange count: its aux_timer (read signed) in state 90 (0x5A,
// the exchange attacker: the blows left), else -1.
s32 func_8010CF88(s32 slot) {
    if ((u32)slot >= 4)
        VP_UNPORTED("slot out of range");  // the original does not check it
    if (g_wrestlers[slot].state != 90)
        return -1;
    return (s16)g_wrestlers[slot].aux_timer;
}

// N64 0x8010CFD0: a wrestler's +0x8A count while it is the defender of the standing strike exchange
// (state 0x5B, where +0x8A counts the blows it guarded) or the mounted wrestler (0x61); else 0.
s32 func_8010CFD0(s32 slot) {
    // The original indexes the records with the slot unchecked.
    if ((u32)slot >= 4)
        VP_UNPORTED("func_8010CFD0 slot outside g_wrestlers");
    const Wrestler *w = &g_wrestlers[slot];
    if (w->state == 0x5B || w->state == 0x61)  // exchange defender / mounted wrestler
        return w->slide_frames;                 // +0x8A, read signed (lh)
    return 0;
}

// N64 0x8010D404: sets the CPU's mode (ai_set_mode, inlined: AI block +0x00 = mode, step +0x04 and
// timer +0x08 0, mode flags +0x88 0x03 cleared, +0x56 = the opponent's state, then flag 0x01), then
// sets the CPU's flags88 (+0x5E) 0x01.
// No Mercy: ai_set_mode_now (0x800FCF44). ai_set_mode is inlined; the flag word is +0x5E here
// (No Mercy +0x88); otherwise no difference found.
void func_8010D404(s32 mode) {
    ai_set_mode(mode);
    Wrestler *w = g_ai_self;  // re-read from 0x80175A70 after the mode is set
    w->flags88 = (u16)(w->flags88 | 1);  // lhu / ori 1 / sh +0x5E
}

// N64 0x8010D460: ai_set_mode (inlined) when the mode differs from the current one (AI block +0x00,
// compared as a full word).
// No Mercy: ai_set_mode_if_new (0x800FCF74). ai_set_mode is inlined here; no difference found.
void func_8010D460(s32 mode) {
    if (mem_s32(blk(0x00)) != mode)
        ai_set_mode(mode);
}

// N64 0x8010D4B8: a weighted mode pick: `table` is a list of 6-byte (s16 threshold, s16 mode, u8 ?,
// u8 flags) entries ended by a threshold of -1; the first entry whose threshold is not below a random
// 0-999 (rand_pool_next), or the terminator, gives the mode (ai_set_mode, inlined), and its flags byte
// (+5) goes into the mode flags (AI block +0x88) bits 0x03.
// No Mercy: ai_pick_mode_weighted (0x800FCFA4). ai_set_mode is inlined; the flags byte is +0x88
// (No Mercy +0x80); otherwise no difference found.
void func_8010D4B8(u32 table) {
    s32 r = rand_pool_next();
    while (mem_s16(table) != -1 && mem_s16(table) < r)
        table += 6;
    ai_set_mode(mem_s16(table + 2));
    mem_w8(blk(0x88), (u8)(mem_u8(blk(0x88)) & 0xFC));
    mem_w8(blk(0x88), (u8)(mem_u8(blk(0x88)) | mem_u8(table + 5)));
}

// N64 0x8010D590: func_8010D4B8's weighted pick, only while the CPU has no mode (AI block +0x00 == 0,
// mode 0: think). No random number is drawn otherwise.
// No Mercy: ai_pick_mode_weighted_idle (0x800FD040). ai_set_mode is inlined; the flags byte is +0x88
// (No Mercy +0x80); otherwise no difference found.
void func_8010D590(u32 table) {
    if (mem_s32(blk(0x00)) != 0)  // mode 0: think
        return;
    s32 r = rand_pool_next();
    while (mem_s16(table) != -1 && mem_s16(table) < r)
        table += 6;
    ai_set_mode(mem_s16(table + 2));
    mem_w8(blk(0x88), (u8)(mem_u8(blk(0x88)) & 0xFC));
    mem_w8(blk(0x88), (u8)(mem_u8(blk(0x88)) | mem_u8(table + 5)));
}

// N64 0x8010DB94: how far a point is from ring side 0-3 (the ring edges at +-230): 230 - z, 230 - x,
// z + 230, x + 230 (in f64, rounded to f32).
// No Mercy: ai_side_distance (0x800FD5FC). For a side outside 0-3 No Mercy returns 230; this game
// returns $f0 untouched (whatever the caller left there).
f32 func_8010DB94(s32 side, const Vec3 *p) {
    switch (side) {
    case 0: return (f32)(230.0 - (f64)p->z);  // 0x801562E0
    case 1: return (f32)(230.0 - (f64)p->x);
    case 2: return (f32)((f64)p->z + 230.0);  // 0x801562E8
    case 3: return (f32)((f64)p->x + 230.0);
    default:
        // ? the original returns with $f0 unset: the caller's leftover value
        VP_UNPORTED("side outside 0-3: the original returns whatever $f0 held");
    }
}

// N64 0x8010DDB8: the decision for a wrestler that follows another (flags_e9 0x01; a run-in ally),
// standing (state 1) only: it takes its partner as its opponent when its own opponent is more than
// 200 away (perceived, AI block +0x68); on the floor (flags5c 0x20) it heads up the entrance way
// (mode 81) when its point (copy at 0x8016C190) is 528 or more down the z axis, else to the ring (82)
// when its ring zone (AI block +0x42) is below 2 (slot 2) or 2 and above (other slots).
// No Mercy: ai_decide_ring_simple (0x800FD828). The floor test is flags5c 0x20 (No Mercy location
// 0x04); the entrance-way threshold is 528 (No Mercy 530); the modes are 81 / 82 (No Mercy 71 / 72);
// ai_set_mode is inlined.
void func_8010DDB8() {
    Wrestler *s = g_ai_self;
    if (s->state != 1)  // standing
        return;
    if ((s->flags_e9 & 1) && s->opponent != s->partner && 200.0 < (f64)mem_f32(blk(0x68))) {
        s->opponent = s->partner;
        return;
    }
    if (!(s->flags5c & 0x20))  // on the floor
        return;
    if (528.0 <= (f64)mem_f32(0x8016C198)) {  // z of the CPU's point copy (No Mercy A_AI_SELF_POINT + 8)
        ai_set_mode(81);  // walk up the entrance way (No Mercy WalkDownTheRing)
        return;
    }
    s16 zone = mem_s16(blk(0x42));  // its own ring zone (No Mercy AI_ZONE_SELF)
    if (s->slot == 2) {
        if (zone < 2)
            ai_set_mode(82);  // walk to the ring (No Mercy WalkToRingCentre)
    } else {
        if (zone >= 2)
            ai_set_mode(82);
    }
}

// N64 0x80111E88: for an opponent on the mat (flags5c 0x200): the CPU's ground move from where it
// stands, chosen by the side (|angle to the opponent (AI block +0x70) against its facing| under
// 1024), its flags8a 0x01 (face down) and flags5c 0x400 through the table at 0x80153188. 1 when the
// move set (AI block +0x90, 32-byte records) marks that move 0x200 (flags at +0x1C) or the slot's
// animation for it (0x800906B0 + 1096 x slot) is the style that gives 11600 after + 8278 at
// 0x8016D0B0; such a move starts from a pick-up instead.
// No Mercy: ai_ground_move_needs_pickup (0x80100850). The mat / sitting flags are flags5c 0x200 /
// 0x400 (No Mercy flags80 0x08 / 0x10); the move-set records are 32 bytes with the flags at +0x1C
// (No Mercy 36 / +0x20); the tables are 0x80153188 / 0x800906B0 / 0x8016D0B0 (No Mercy 0x80145D74 /
// 0x8008FA70 / 0x8015A700) and the style test + 8278 == 11600 (No Mercy + 13090 == 15933).
s32 func_80111E88() {
    const Wrestler *o = g_ai_opp;
    if (!(o->flags5c & 0x200))
        return 0;
    bool near = abs_i(func_8013F67C(mem_s32(blk(0x70)), o->facing)) < 1024;  // No Mercy's angle_diff
    o = g_ai_opp;  // re-read by the original
    bool bit = (o->flags5c & 0x400) != 0;
    s32 i;
    if (o->flags8a & 1)
        i = near ? (bit ? 7 : 3) : (bit ? 5 : 1);
    else
        i = near ? (bit ? 4 : 0) : (bit ? 6 : 2);  // the near face-up case is (flags5c >> 8) & 4
    s32 move = mem_s16(0x80153188 + 2u * (u32)i);
    if (mem_u32(mem_u32(blk(0x90)) + 32u * (u32)move + 28) & 0x200)  // the move set's flags (+0x1C)
        return 1;
    s16 anim = mem_s16(0x800906B0 + 1096u * (u32)(s32)g_ai_self->slot + 2u * (u32)move);
    // The asm adds 8278 to the table's s16 and compares with 11600.
    return mem_s16(0x8016D0B0 + 2u * (u32)(s32)anim) + 8278 == 11600 ? 1 : 0;
}

// N64 0x80113A58: the directions 0-7 (out[0], out[1]; -1 for none) from the CPU to the first two
// other loaded wrestlers (not the CPU, not its opponent) sharing a place bit (flags5c 0x78) with it.
// No Mercy: ai_others_dirs (0x80101EF0). The place test is flags5c & 0x78 (No Mercy location &
// 0x7FF); the CPU's point is the copy at 0x8016C190, passed by address; the angle is the fourth word
// of func_8013F880's out record (No Mercy angle_to). Otherwise no difference found.
void func_80113A58(s32 *out) {
    out[0] = -1;
    out[1] = -1;
    s32 n = 0;
    // The original walks the records through the g_wrestlers pointer at 0x80175A74.
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (wf<s16>(w, 0x18) == -1)  // an empty slot (No Mercy's roster_id)
            continue;
        const Wrestler *s = g_ai_self;
        if (w->slot == s->slot)
            continue;
        if (w->slot == g_ai_opp->slot)
            continue;
        if (!(s->flags5c & w->flags5c & 0x78))
            continue;
        // N64 0x8016C190: the copy of the CPU's point_120 (No Mercy's ai_self_point).
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
        func_8013F880(&sp, &w->point_120, &rel);
        s32 angle;
        std::memcpy(&angle, &rel.w, 4);
        n++;
        *out = (s8)angle_dir8(angle);
        out++;
        if (n >= 2)
            return;
    }
}

// N64 0x80113B5C: whether to whip the opponent from the ring (flags5c 0x08), not under match type
// 0x100: with match type 0x200 only with the partner (0x80175AA8) in the ring and standing (state
// 1); with types 0x10400 only with a third wrestler (loaded, not the CPU or its opponent, not in
// state 167, not flags_f1 0x01) standing in the ring; then ai_chance_by_advantage (1 when it passed).
// No Mercy: ai_lockup_whip_check (0x80101FE8). The ring test is flags5c 0x08 (No Mercy location
// 0x01); the match types are 0x100 / 0x200 / 0x10400 (No Mercy 0x1000 / 0x2000 / 0xC000); the
// partner is the g_ai_partner pointer (No Mercy g_wrestlers[s->partner]); the excluded state is 167
// (No Mercy 163, RunIn); the result is normalised to 0 / 1.
s32 func_80113B5C() {
    const Wrestler *s = g_ai_self;
    if (!(s->flags5c & 8))  // in the ring
        return 0;
    if (g_match_type & 0x100)
        return 0;
    if (g_match_type & 0x200) {
        const Wrestler *p = g_ai_partner;
        if (!(p->flags5c & 8))
            return 0;
        if (p->state != 1)  // standing
            return 0;
    }
    if (g_match_type & 0x10400) {
        s32 i;
        // The original walks the records through the g_wrestlers pointer at 0x80175A74.
        for (i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (wf<s16>(w, 0x18) == -1)  // an empty slot (No Mercy's roster_id)
                continue;
            if (w->slot == g_ai_self->slot)
                continue;
            if (w->slot == g_ai_opp->slot)
                continue;
            if (w->state == 167)
                continue;
            if (w->flags_f1 & 1)
                continue;
            if (w->state != 1)  // standing
                continue;
            if (w->flags5c & 8)  // in the ring
                break;
        }
        if (i == 4)
            return 0;
    }
    return ai_chance_by_advantage() != 0 ? 1 : 0;  // the original passes a0 = 1, which it ignores
}

// N64 0x80113CA0: whether the CPU (being whipped from behind, AI situation for mode 125) may try its
// tag / run-in answer: never in match type 0x100 or with its end_flags 0x01; in a tag match (type
// 0x200) its partner must be standing (state 1) at flags5c 0x08 and have the attrs +0x34 bit
// 0x500000 when the CPU is at 0x08, 0x200000 when it is at 0x20; in match types 0x10400 the record
// at 0x80175A74 is checked the same way four times (see the loop); then ai_chance_by_advantage.
s32 func_80113CA0() {
    u32 mt = g_match_type;
    if (mt & 0x100)
        return 0;
    Wrestler *s = g_ai_self;  // the CPU
    if (s->end_flags & 1)
        return 0;
    if (mt & 0x200) {
        Wrestler *p = g_ai_partner;
        if (!(p->flags5c & 8))
            return 0;
        if (p->state != 1)  // stand
            return 0;
        if (s->flags5c & 8) {
            if (!(mem_u32(p->attrs + 0x34) & 0x500000))
                return 0;
        }
        if (g_ai_self->flags5c & 0x20) {
            if (!(mem_u32(g_ai_partner->attrs + 0x34) & 0x200000))
                return 0;
        }
    }
    if (g_match_type & 0x10400) {
        Wrestler *self = g_ai_self;
        Wrestler *opp = g_ai_opp;
        // ? the N64 pointer at 0x80175A74 (the word after the CPU pointer), read once: a wrestler
        // record by the fields read. The loop below never moves on from it, so all four passes test
        // the same record (i ends 0 or 4).
        Wrestler *r = &g_wrestlers[(mem_u32(0x80175A74) - 0x8016C450u) / 788u];
        s16 r18 = wf<s16>(r, 0x18);  // read once, before the loop
        s32 i = 0;
        for (; i < 4; i++) {
            if (r18 == -1)
                continue;
            if (r->slot == self->slot)
                continue;
            if (r->slot == opp->slot)
                continue;
            if (r->state == 167)
                continue;
            if (r->flags_f1 & 1)
                continue;
            if (r->state != 1)  // stand
                continue;
            if (!(r->flags5c & 8))
                continue;
            u16 f = self->flags5c;
            if ((f & 8) && (mem_u32(r->attrs + 0x34) & 0x500000))
                break;
            if ((f & 0x20) && (mem_u32(r->attrs + 0x34) & 0x200000))
                break;
        }
        if (i == 4)
            return 0;
    }
    // (the original also loads 2 into a0; ai_chance_by_advantage takes no argument and sets its own)
    if (ai_chance_by_advantage() != 0)
        return 1;
    return 0;
}

// N64 0x80114A44: the CPU's press in a struggle, with `n` (the caller's count): a roll on skill
// (block +0x20) x the struggle rate, made certain (1000) at situations 5-6 against an opponent with
// flags_e9 0x04 and a perceived health lead of 41 or more (block +0x4C - +0x3C), presses 0xC020
// (block +0x0E); then, holding a d-pad direction (dpad_held 0xF00) with the record's +0x30C over n,
// a second roll (1000 under rule 0x08, else the table chance by both +22 traits once a region the
// opponent's move hurts is below the table threshold + the margin) presses 15.
void func_80114A44(s32 n) {
    f32 rate = ai_struggle_rate(g_ai_blk);
    s32 c = (s32)((f32)mem_s32(blk(0x20)) * rate);  // its skill x the rate
    s32 sit = mem_s32(blk(0x1C));
    if (sit < 7 && !(sit < 5) && (g_ai_opp->flags_e9 & 4)) {
        if (!(mem_s16(blk(0x4C)) - mem_s16(blk(0x3C)) < 41))
            c = 1000;
    }
    if (chance_check(c))
        mem_w16(blk(0x0E), 0xC020);  // the press
    Wrestler *s = g_ai_self;
    s32 left = wf<s32>(s, 0x30C) - n - 1;
    if (left < 0)
        left = 0;
    c = 0;
    if ((s->dpad_held & 0xF00) && left > 0) {
        if (g_match_rules & 8) {
            c = 1000;
        } else {
            Wrestler *o = g_ai_opp;
            u32 k = 8u * (u32)(3 * (s32)mem_s8(s->attrs + 22) + (s32)mem_s8(o->attrs + 22));
            s32 thr = mem_s32(0x801532F4 + k) + left;  // the threshold for the two traits, plus the margin
            s32 chance = mem_s32(0x801532F8 + k);
            u32 mv = o->move;
            for (s32 i = 0; i < 5; i++) {
                if (mem_s8(mv + 18 + i) > 0) {  // the opponent's move hurts region i
                    if (mem_f32(blk(0x28 + 4u * (u32)i)) < (f32)thr) {
                        c = chance;
                        break;
                    }
                }
            }
        }
    }
    if (chance_check(c))
        mem_w16(blk(0x0E), 15);
}

// N64 0x8011E6DC: a per-mille chance from the table 0x80153380 (s16) by the opponent's
// func_8010CFD0 value (capped at 3), x 1.5 when the block's +0x90 record has bit 0x8000 in its word
// +0x1FDC (opponent at flags8a 0x01) / +0x1F9C (otherwise) or the CPU's finisher (0x80175130) is 254
// / 252.
s32 func_8011E6DC() {
    s32 k = func_8010CFD0(g_ai_opp->slot);
    if (!(k < 4))
        k = 3;
    f32 m = 1.0f;
    if (g_ai_opp->flags8a & 1) {
        if ((mem_u32(mem_u32(blk(0x90)) + 8156) & 0x8000) ||
            mem_u32(0x80175130 + 4u * (u32)(s32)g_ai_self->slot) == 254)  // the slot's finisher
            m = 1.5f;
    } else {
        if ((mem_u32(mem_u32(blk(0x90)) + 8092) & 0x8000) ||
            mem_u32(0x80175130 + 4u * (u32)(s32)g_ai_self->slot) == 252)  // the slot's finisher
            m = 1.5f;
    }
    return (s32)((f32)mem_s16(0x80153380 + 2u * (u32)k) * m);
}

// N64 0x8011E7E4: a per-mille chance from the perceived health of the opponent (block +0x4C, capped
// at 250): (250 - it) / 25 x the factor of the CPU's trait 0x80175B52 (f32 table 0x80153388), x 10.
s32 func_8011E7E4() {
    s32 h = mem_s16(blk(0x4C));
    if (!(h < 251))
        h = 250;
    s32 v = (250 - h) / 25;
    f32 f = mem_f32(0x80153388 + 4u * (u32)(s32)mem_s8(0x80175B52));
    s32 r = (s32)((f32)v * f);
    return r * 10;
}

// N64 0x8012396C: leaving the ring or getting onto a raised place while running at `angle`: by
// where the runner is (flags5c 0x08 / 0x20 / 0x40), C-down (buttons 0x08) or C-up (0x04) near an
// edge, within 682 of the edge's direction, sets dir and state 0x9C (156) / 0x9D (157) and returns 1.
// Clears flags86 0x4000 first; nothing with flags86 0x28.
s32 func_8012396C(WrestlerCtx *ctx, s32 angle) {
    Wrestler *w = ctx->self;
    u16 f86 = w->flags86;
    w->flags86 = f86 & 0xBFFF;
    if (f86 & 0x28)
        return 0;
    u16 loc = w->flags5c;
    Vec3 at;
    f32 d = 0.0f;  // f20; set on every path that reads it
    if (loc & 8) {
        if (mem_u8(0x800B5D14) == 4 && (ctx->buttons & 0xC) && (ctx->rec_a->flags5c & 0x70)) {
            if (side_point(&w->point_120, angle, &at) == 0) {
                d = func_8013F880(&w->point_120, &at, 0);  // the distance to the side point
                if (80.0 <= (f64)d && (f64)d <= 95.0 && (f64)absf(at.x) < 140.0) {
                    if (!(abs_i(func_8013F67C(angle, 0)) < 682))
                        return 0;
                    w->dir = 0;
                    wrestler_set_state_now(w, 156);  // 0x9C: run off the edge (No Mercy RunOffEdge)
                    w->state_counter |= 4;
                    return 1;
                }
            }
        }
        if ((ctx->buttons & 8) && (w->flags86 & 1)) {
            s16 dir = w->dir;
            if (dir == 1 || dir == 3)
                d = w->point_120.x;
            else if (dir == 0 || dir == 2)
                d = w->point_120.z;
            s32 ok = 0;
            dir = w->dir;
            if (dir >= 0) {
                if (dir < 2) {
                    if (185.0 <= (f64)d && (f64)d <= 200.0)
                        ok = 1;
                } else if (dir < 4) {
                    if ((f64)d <= -185.0 && -200.0 <= (f64)d)
                        ok = 1;
                }
            }
            if (ok) {
                w->flags86 |= 0x4000;
                func_801509CC(w);  // drops the weapon
                wrestler_set_state_now(w, 156);  // 0x9C: run off the edge
                return 1;
            }
        }
        if (!(ctx->buttons & 4))
            return 0;
        if (!func_80133A34(w))
            return 0;
        if (!(ctx->rec_a->flags5c & 0x70))
            return 0;
        side_point(&w->point_120, angle, &at);  // (its result is not used here)
        f32 e = func_8013F880(&w->point_120, &at, 0);
        if (!(80.0 <= (f64)e))
            return 0;
        if (!((f64)e <= 95.0))
            return 0;
        wrestler_set_state_now(w, 156);  // 0x9C
        return 1;
    }
    if (loc & 0x20) {
        if (ctx->buttons & 8) {
            if (illegal_check(w) || (g_match_type & 0x200)) {
                u16 f = w->flags86;
                if ((f & 1) && !(f & 0x10)) {
                    s32 side = (ring_zone_of(&w->point_120) + 2) & 3;
                    if (side == w->dir) {
                        if (side == 0 || side == 2)
                            d = absf(w->point_120.z);
                        else if (side == 1 || side == 3)
                            d = absf(w->point_120.x);
                        if ((f64)d < 335.0 && 280.0 < (f64)d) {
                            s16 dir = w->dir;
                            if (dir == 0 || dir == 2)
                                d = absf(w->point_120.x);
                            else if (dir == 1 || dir == 3)
                                d = absf(w->point_120.z);
                            if ((f64)d < 230.0) {
                                w->flags86 |= 0x4000;
                                func_801509CC(w);  // drops the weapon
                                wrestler_set_state_now(w, 157);  // 0x9D: onto the raised place (No Mercy RunOntoRaisedPlace)
                                return 1;
                            }
                        }
                    }
                }
            }
        }
        if (!(ctx->buttons & 4))
            return 0;
        if (mem_u8(0x800B5D14) == 4 && ctx->self->ring_zone == 0) {
            f32 x = w->pos.x;
            s32 side = -1;
            if (-215.0 < (f64)x && (f64)x < -160.0)
                side = 1;
            x = w->pos.x;
            if ((f64)x < 215.0 && 160.0 < (f64)x)
                side = 3;
            if (side != -1) {
                if (abs_i(func_8013F67C(angle, mem_s32(0x80153C10 + 4u * (u32)side))) < 682) {
                    w->dir = (s16)side;
                    wrestler_set_state_now(w, 157);  // 0x9D
                    w->state_counter |= 1;
                    return 1;
                }
            }
        }
        if (!illegal_check(w))
            return 0;
        s32 side = -1;
        f32 x = w->pos.x;
        if (-230.0 < (f64)x && (f64)x < 230.0) {
            f32 z = w->pos.z;
            if ((f64)z < 335.0 && 280.0 < (f64)z)
                side = 0;
            z = w->pos.z;
            if (-335.0 < (f64)z && (f64)z < -280.0)
                side = 2;
        }
        f32 z = w->pos.z;
        if (-230.0 < (f64)z && (f64)z < 230.0) {
            x = w->pos.x;
            if ((f64)x < 335.0 && 280.0 < (f64)x)
                side = 1;
            x = w->pos.x;
            if (-335.0 < (f64)x && (f64)x < -280.0)
                side = 3;
        }
        if (side == -1)
            return 0;
        if (!(abs_i(func_8013F67C(angle, mem_s32(0x80153C20 + 4u * (u32)side))) < 682))
            return 0;
        w->dir = (s16)side;
        wrestler_set_state_now(w, 157);  // 0x9D
        return 1;
    }
    if (loc & 0x40) {
        if (illegal_check(w) && (ctx->buttons & 0xC)) {
            f32 z = w->pos.z;
            if (310.0 < (f64)z && (f64)z < 325.0) {
                if (abs_i(func_8013F67C(angle, 2048)) < 682) {
                    w->dir = 2;
                    wrestler_set_state_now(w, 156);  // 0x9C
                    w->state_counter |= 8;
                    return 1;
                }
            }
        }
        if (!(ctx->buttons & 4))
            return 0;
        if (!func_80133A34(w))
            return 0;
        f32 z = w->pos.z;
        if (!((f64)z < 528.0))
            return 0;
        if (!(274.0 < (f64)z))
            return 0;
        s32 side = -1;
        f32 x = w->pos.x;
        if ((f64)x < -75.0 && -130.0 < (f64)x)
            side = 3;
        x = w->pos.x;
        if (75.0 < (f64)x && (f64)x < 130.0)
            side = 1;
        if (side == -1)
            return 0;
        if (!(abs_i(func_8013F67C(angle, mem_s32(0x80153C10 + 4u * (u32)side))) < 682))
            return 0;
        w->dir = (s16)side;
        wrestler_set_state_now(w, 156);  // 0x9C
        w->state_counter |= 2;
        return 1;
    }
    return 0;
}

// N64 0x801255E0: counts a hit (and its damage) in the current damage history entry (the byte pair
// at damage_history + 2 x +0x2F4); nothing for mode != 0 or no damage.
// (No counterpart given; it is No Mercy's damage_history_add (0x80111F90) line for line.)
void func_801255E0(Wrestler *w, s32 damage, s32 mode) {
    if (mode != 0)
        return;
    if (damage == 0)
        return;
    u32 e = w->damage_history + 2u * (u32)wf<s32>(w, 0x2F4);  // the current entry
    mem_w8(e, (u8)(mem_u8(e) + 1));
    e = w->damage_history + 2u * (u32)wf<s32>(w, 0x2F4);
    mem_w8(e + 1, (u8)(mem_u8(e + 1) + damage));
}

// N64 0x80125630: sums the damage history's 30 (hits, damage) pairs: *hits, and *ratio the damage per
// hit (0 with no hits); returns the ratio (0 with no hits).
// (No counterpart given; it is No Mercy's damage_history_ratio (0x80111FE0).)
s32 func_80125630(const Wrestler *w, s32 *hits, s32 *ratio) {
    *hits = 0;
    s32 dmg = 0;
    s32 h = 0;
    for (s32 i = 0; i < 30; i++) {
        h = *hits + mem_u8(w->damage_history + 2u * (u32)i);
        *hits = h;
        dmg += mem_u8(w->damage_history + 2u * (u32)i + 1);
    }
    if (h == 0) {
        *ratio = 0;
        return 0;  // (v0 holds the loop's last slti, 0)
    }
    s32 r = dmg / h;
    *ratio = r;
    return r;
}

// N64 0x801256C4: the damage of `src`'s current move (its `move` record) landed by `att` on `d`: the
// base (+0x06) scaled by att's region condition + 50 %, plus (strength - defence) x base / 10 and the
// spirit difference / 20 (each part not below 0), x1.2 in finisher mode; off d's health (mode 1 in
// states 72 / 76 / 78, 2 with the move's flag 0x8000000), into the damage history, a quarter off
// +0x28 (not below 64), the five regions (state 76 adds the table by both +22 traits), the weakest
// region, then the spirit each side gets (+0x07 / +0x08). Returns the damage.
// (No counterpart given; it does what No Mercy's apply_damage (0x80112074) and spirit_exchange do.)
s32 func_801256C4(Wrestler *src, Wrestler *att, Wrestler *d) {
    u32 mv = src->move;
    s32 region = mem_s8(mv + 11);
    s32 base = mem_s8(mv + 6);
    s32 hitkind = mem_s8(mv + 12);
    f32 cond = wrestler_region_condition(att, region);
    s32 v[3];
    v[0] = (s32)(((f64)cond + 50.0) * (f64)base * 0.01);
    v[1] = ((s32)mem_s8(att->attrs + 10 + region) - (s32)mem_s8(d->attrs + 15 + hitkind)) * base / 10;
    if (base != 0)
        v[2] = (att->spirit - d->spirit) / 20;
    else
        v[2] = 0;
    s32 sum = 0;
    for (s32 i = 0; i < 3; i++) {
        if (v[i] < 0)
            v[i] = 0;
        sum += v[i];
    }
    if (att->flags_ee & 4)  // finisher mode
        sum = (s32)((f64)sum * 1.2);
    s32 mode = (d->state == 76 || d->state == 72 || d->state == 78) ? 1 : 0;
    if (mem_u32(mv + 28) & 0x8000000)
        mode = 2;
    wrestler_add_health(d, -sum, mode);
    if (mode == 0 && sum != 0) {  // damage_history_add, inlined
        u32 e = d->damage_history + 2u * (u32)wf<s32>(d, 0x2F4);
        mem_w8(e, (u8)(mem_u8(e) + 1));
        e = d->damage_history + 2u * (u32)wf<s32>(d, 0x2F4);
        mem_w8(e + 1, (u8)(mem_u8(e + 1) + sum));
    }
    s32 q = sum / 4;
    if (q <= 0 && base != 0)
        q = 1;
    wf<u16>(d, 0x28) = (u16)(wf<u16>(d, 0x28) - q);  // No Mercy's health_max
    if ((s16)wf<u16>(d, 0x28) < 65)
        wf<u16>(d, 0x28) = 64;
    for (s32 i = 0; i < 5; i++) {
        f32 f = (f32)mem_s8(mv + 18 + i);
        if (d->state == 76 && !((f64)f == 0.0))
            f = f + mem_f32(0x801535C4 + 12u * (u32)(s32)mem_s8(att->attrs + 22) + 4u * (u32)(s32)mem_s8(d->attrs + 22));
        f = -f;
        func_8013067C(d, i, f);  // region_add
    }
    if (hitkind != 4) {
        f32 m = 50.0f;
        for (s32 i = 0; i < 4; i++)
            if (wf<f32>(d, 0x2A4 + 4u * (u32)i) <= m)
                m = wf<f32>(d, 0x2A4 + 4u * (u32)i);
        if (wf<f32>(d, 0x2A4 + 4u * (u32)hitkind) <= m)
            d->weakest_region = (u8)hitkind;
    }
    s32 a = mem_s8(mv + 7);  // the attacker's spirit
    if (att->state != 76 && att->health < 49)
        a += 3;
    if (att->bonus_flags & 2) {
        a += mem_s8(0x801535C0 + (u32)(s32)mem_s8(att->attrs + 5));
        if (a < 0)
            a = 0;
    }
    wrestler_add_spirit(att, a);
    s32 b = mem_s8(mv + 8);  // the defender's
    if (d->bonus_flags & 2)
        b += mem_s8(0x801535C0 + (u32)(s32)mem_s8(d->attrs + 5));
    wrestler_add_spirit(d, b);
    spirit_update(d, 3);
    att->flags_ee |= 0x10;
    d->flags_ee |= 0x10;
    return sum;
}

// N64 0x80125B08: how long a wrestler stays down, pinned or held, by `op` (ops 0 / 2 / 4-7 are 0 in
// finisher mode): op 0 (down): 180 + 3 x finisher_heat - (health + spirit) / 2 - 80 x down_count
// (minus 2 under other's flags8c 0x04), x 1.5 at flags5c 0x20 in a tag match (type 0x200), x 0.65 at
// flags5c 0x10; op 1 the pin (doubled under rule 0x80000); op 2 100 - spirit / 2 - health / 4; op 3
// 60 in finisher mode, else op 6; op 4 180 - spirit / 2 - health / 4, 0 with the count-out on and
// under 6 counts left; op 5 / 6 (200 / 300 + other.spirit / 2 - (spirit / 4 + health)) / 2; op 7
// op 2's x 8 with flags78 0x04, else x 4; op 8 (256 - health) / 3 + (100 - spirit) / 2 + 5 x +0x310.
// Never below 0.
// (No counterpart given; it is No Mercy's escape_time (0x8011241C), with the differences listed in the json.)
s32 func_80125B08(Wrestler *w, Wrestler *other, s32 op) {
    s32 t;
    switch (op) {
    case 0: {
        if (w->flags_ee & 4)
            return 0;
        s32 a = 3 * w->finisher_heat + 180;
        s32 b = (w->health + w->spirit) / 2;
        s32 downs = (other->flags8c & 4) ? w->down_count - 2 : w->down_count;
        s32 c = downs * 80;
        t = a - b - c;
        if ((g_match_type & 0x200) && (w->flags5c & 0x20))
            t = (s32)((f64)t * 1.5);
        if (w->flags5c & 0x10)
            t = (s32)((f64)t * 0.65);
        break;
    }
    case 1: {
        // The pin: 95 plus the band of finisher_heat (s16 pairs at 0x801535E8) plus the pinner's
        // spirit / 5, plus 2 x +0x36, minus spirit / 3 and health / 2, plus the damage history ratio
        // over 15; under rule 0x80000 doubled, cut to 175 when 180+ with 90+ spirit; else a time of
        // 90+ with 90+ spirit is cut to 87.
        s32 heat = w->finisher_heat;
        s32 band = 0;
        if (mem_s16(0x801535E8) < heat) {
            u32 i = 0;
            do {
                i += 4;
                band++;
            } while (mem_s16(0x801535E8 + i) < heat);
        }
        s32 a = (s16)(other->spirit / 5) + (mem_s16(0x801535EA + 4u * (u32)band) + 95);
        s32 b = wf<s16>(w, 0x36) * 2;  // No Mercy's pin_count
        s32 c = (s16)(w->spirit / 3) + w->health / 2;
        // damage_history_ratio, inlined
        s32 hits = 0, dmg = 0;
        for (s32 i = 0; i < 30; i++) {
            hits += mem_u8(w->damage_history + 2u * (u32)i);
            dmg += mem_u8(w->damage_history + 2u * (u32)i + 1);
        }
        s32 ratio = (hits == 0) ? 0 : dmg / hits;
        s32 e = ratio - 15;
        if (e < 0)
            e = 0;
        t = a + b - c + e;
        if (g_match_rules & 0x80000) {
            t = (s32)((f64)t + (f64)t);
            if (t < 180)
                break;
            if (w->spirit < 90)
                break;
            t = 175;
        } else {
            if (t < 90)
                break;
            if (w->spirit < 90)
                break;
            t = 87;
        }
        break;
    }
    case 2:
        if (w->flags_ee & 4)
            return 0;
        t = 100 - (w->spirit / 2 + w->health / 4);
        break;
    case 3:
        // The ground hold: a fixed 60 in finisher mode, else op 6's time.
        if (w->flags_ee & 4) {
            t = 60;
            break;
        }
        t = (300 + other->spirit / 2 - (w->spirit / 4 + w->health)) / 2;
        break;
    case 4:
        if (w->flags_ee & 4)
            return 0;
        t = 180 - (w->spirit / 2 + w->health / 4);
        if (mem_s8(0x800A4050) != 0)  // the count-out on (No Mercy A_COUNTOUT)
            if (mem_s32(0x80175120) < 6)  // g_countout_left
                t = 0;
        break;
    case 5:
        if (w->flags_ee & 4)
            return 0;
        t = (200 + other->spirit / 2 - (w->spirit / 4 + w->health)) / 2;
        break;
    case 6:
        if (w->flags_ee & 4)
            return 0;
        t = (300 + other->spirit / 2 - (w->spirit / 4 + w->health)) / 2;
        break;
    case 7:
        if (w->flags_ee & 4)
            return 0;
        t = 100 - (w->spirit / 2 + w->health / 4);
        t = (w->flags78 & 4) ? t * 8 : t * 4;
        break;
    case 8:
        // No finisher-mode test here.
        t = (256 - w->health) / 3 + (100 - w->spirit) / 2 + 5 * wf<s32>(w, 0x310);
        break;
    default:
        // Ops 9 and up: the original returns whatever its caller left in a3 (clamped at 0).
        VP_UNPORTED("op above 8: the result is the caller's leftover a3");
    }
    if (t < 0)
        t = 0;
    return t;
}

// N64 0x80128660: a bit per wrestler slot (bit i for slot i): present (+0x18 not -1), without
// flags_e9 0x04 and with flags_e9 0x08.
u8 func_80128660() {
    u32 bits = 0;
    for (s32 i = 3; i >= 0; i--) {
        Wrestler *w = &g_wrestlers[i];
        bits <<= 1;
        if (wf<s16>(w, 0x18) == -1)
            continue;
        u8 f = w->flags_e9;
        if (f & 4)
            continue;
        if (f & 8)
            bits |= 1;
    }
    return (u8)(bits & 0xFF);
}

// N64 0x801286C0: the word at +0x30C of the wrestler in `slot`, or -1 when the slot is not in the
// match (+0x18 == -1).
s32 func_801286C0(s32 slot) {
    if ((u32)slot >= 4)
        VP_UNPORTED("slot outside 0..3");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    if (wf<s16>(w, 0x18) == -1)  // the slot is empty (No Mercy's roster_id)
        return -1;
    return wf<s32>(w, 0x30C);  // ? not named yet
}

// N64 0x80128A8C: resets the count-out count: shows the count-out HUD, clears the count-out clock
// (0x8015DBBC: minutes, seconds, frames) and sets g_countout_left (0x80175120) to the start value
// for the count-out option (0x800A4050) from the table 0x80153780.
void func_80128A8C() {
    hud_countout_show();
    s32 z[3];
    match_flags_clear(z, 0, 0);
    for (s32 i = 0; i < 3; i++)
        mem_w32(0x8015DBBC + 4u * (u32)i, (u32)z[i]);
    mem_w32(0x80175120, (u32)(s32)mem_s8(0x80153780 + (u32)(s32)mem_s8(0x800A4050)));  // g_countout_left
}

// N64 0x80128AD8: the count-out count, once a frame. Only with the count-out option on (0x800A4050),
// without g_match_rules 0x04 and with no pin under way (0x8015DBA8 == -1); returns 0 otherwise. With
// no legal man (flags_e9 0x08) of the match outside the ring (flags5c 0x20) the count is reset
// (as func_80128A8C). Otherwise, unless func_800FB8A8, the count-out clock 0x8015DBBC ticks at 30
// frames a second and each time its seconds reach the pace (2 while 6 or more counts are left, 3
// for 3-5, 4 below 3) one count goes off g_countout_left, the clock is cleared and the HUD shows the
// counts made. When no counts are left: match_result(0x10000), with the bell when it returns 1;
// returns its result.
s32 func_80128AD8() {
    if (mem_s8(0x800A4050) == 0)  // the count-out option
        return 0;
    if (g_match_rules & 4)
        return 0;
    if (mem_s32(0x8015DBA8) != -1)  // a pin under way (No Mercy's A_PIN_SLOT)
        return 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (wf<s16>(w, 0x18) == -1)  // not in the match
            continue;
        if (!(w->flags5c & 0x20))  // in the ring
            continue;
        if (w->flags_e9 & 8)  // a legal man outside
            break;
    }
    if (i == 4) {
        // Nobody to count: the count starts again (func_80128A8C inline).
        hud_countout_show();
        s32 z[3];
        match_flags_clear(z, 0, 0);
        for (s32 k = 0; k < 3; k++)
            mem_w32(0x8015DBBC + 4u * (u32)k, (u32)z[k]);
        mem_w32(0x80175120, (u32)(s32)mem_s8(0x80153780 + (u32)(s32)mem_s8(0x800A4050)));  // g_countout_left
        return 0;
    }
    if (func_800FB8A8())  // No Mercy's match_can_interrupt
        return 0;
    if (mem_s32(0x80175120) != 0) {  // g_countout_left
        s32 c[3];
        for (s32 k = 0; k < 3; k++)
            c[k] = mem_s32(0x8015DBBC + 4u * (u32)k);
        clock_tick(c, 30);
        for (s32 k = 0; k < 3; k++)
            mem_w32(0x8015DBBC + 4u * (u32)k, (u32)c[k]);
        s32 left = mem_s32(0x80175120);
        s32 pace;
        if (left < 3)
            pace = 4;
        else
            pace = (left < 6) ? 3 : 2;  // (-(left < 6) & 3) | 2
        if (mem_s32(0x8015DBC0) != pace)  // the clock's seconds
            return 0;
        mem_w32(0x80175120, (u32)(mem_s32(0x80175120) - 1));
        s32 z[3];
        match_flags_clear(z, 0, 0);
        for (s32 k = 0; k < 3; k++)
            mem_w32(0x8015DBBC + 4u * (u32)k, (u32)z[k]);
        // The counts made: the start value less the counts left.
        hud_countout_number((s16)((s32)(s8)mem_u8(0x80153780 + (u32)(s32)mem_s8(0x800A4050)) -
                                  mem_s32(0x80175120)));
        if (mem_s32(0x80175120) != 0)
            return 0;
    }
    s32 r = match_result(0x10000);
    if (r != 1)
        return r;
    host_sfx(1);  // the bell
    return r;
}

// N64 0x8012C1CC: does nothing.
void nullsub_9() {
}

// N64 0x8012C36C: decides a match without playing it. func_8012C75C picks the winner(s) and
// loser(s); the result is drawn for the first winner: over-the-top/0x10000 when func_8012D024
// allows it (and, if any other result is allowed, on a 50/1000 chance), else count-out 0x8000 (on a
// 500 / 400 / 100 chance when pin or submission is allowed too), else submission 0x1000 or pin
// 0x2000 (submission on a 500 / 400 chance when pin is allowed too). For a submission or pin the
// finishing move (the first loser's move_link) is drawn from the winner's moves of that kind
// (func_8012D118, kind 128 / 512) by category bit (0x80000000 on 600/1000, then 0x40000000 and
// 0x20000000 on 500/1000 each, then 0x10000000), the pin's only on a 500/1000 chance. Then the
// clock is moved on (func_8012CC2C) and the fall recorded (match_record_fall with 0x01100000).
void func_8012C36C() {
    u32 list = heap_alloc(1168);   // the winner's moves of the kind (func_8012D118)
    u32 picks = heap_alloc(1168);  // the ones with the category bit (func_8012D3B4)
    // the two 292-word lists are host arrays here (the callees take host pointers); the heap blocks are
    // still taken and freed as in the original but stay unwritten
    static s32 list_h[292], picks_h[292];
    s32 winners[2];
    s32 losers[3];
    func_8012C75C(winners, losers);
    if ((u32)winners[0] >= 4)
        VP_UNPORTED("winner slot outside 0..3");  // the original does not check
    Wrestler *w = &g_wrestlers[winners[0]];
    u32 code;
    if (func_8012D024(w, 0x10000) &&
        (!(func_8012D024(w, 0x2000) || func_8012D024(w, 0x1000) || func_8012D024(w, 0x8000)) ||
         chance_check(50))) {
        code = 0x10000;
    } else {
        s32 n;
        if (g_match_rules & 0x10000)
            n = 500;
        else
            n = (mem_u32(w->attrs + 0x30) & 4) ? 400 : 100;
        if (func_8012D024(w, 0x8000) &&
            (!(func_8012D024(w, 0x2000) || func_8012D024(w, 0x1000)) || chance_check(n))) {
            code = 0x8000;
        } else {
            n = (g_match_rules & 0x10000) ? 500 : 400;
            if (func_8012D024(w, 0x1000) && (!func_8012D024(w, 0x2000) || chance_check(n)))
                code = 0x1000;
            else
                code = 0x2000;
        }
    }
    if ((u32)losers[0] >= 4)
        VP_UNPORTED("loser slot outside 0..3");  // the original does not check
    g_wrestlers[losers[0]].move_link = -1;
    if (code & 0x3000) {
        if (code & 0x1000) {
            s32 mv = -1;
            if (func_8012D118(w, list_h, 128)) {
                if (chance_check(600))
                    mv = func_8012D3B4(list_h, picks_h, 0x80000000u);
                if (mv == -1 && chance_check(500))
                    mv = func_8012D3B4(list_h, picks_h, 0x40000000u);
                if (mv == -1 && chance_check(500))
                    mv = func_8012D3B4(list_h, picks_h, 0x20000000u);
                if (mv == -1)
                    mv = func_8012D3B4(list_h, picks_h, 0x10000000u);
            }
            g_wrestlers[losers[0]].move_link = (s16)mv;
        }
        if (code & 0x2000) {
            if (chance_check(500) && func_8012D118(w, list_h, 512)) {
                s32 mv = -1;
                if (chance_check(600))
                    mv = func_8012D3B4(list_h, picks_h, 0x80000000u);
                if (mv == -1 && chance_check(500))
                    mv = func_8012D3B4(list_h, picks_h, 0x40000000u);
                if (mv == -1 && chance_check(500))
                    mv = func_8012D3B4(list_h, picks_h, 0x20000000u);
                if (mv == -1)
                    mv = func_8012D3B4(list_h, picks_h, 0x10000000u);
                g_wrestlers[losers[0]].move_link = (s16)mv;
            }
        }
    }
    func_8012CC2C(&code);
    match_record_fall(winners, losers, code | 0x01100000, 1);
    heap_free(picks);
    heap_free(list);
}

// N64 0x8012C75C: picks the sides of a match decided without playing it: winners[0..1] and
// losers[0..2] start at -1. In match type 0x400 (elimination, entrants), every slot that is out
// (end_flags 0x01) takes the next entrant while entrants are left (0x8015DBB8 below the entrant
// count 0x8015DBB4): the bit is cleared, +0x90 comes from 0x800B5CC0, the slot's word 0x8009B0C0
// from 0x800A44A8, the record 0x8009FCF8 + 28 x slot gets the entrant index; then, while entrants
// are left, a slot drawn from the bottom of the ranking (func_8012CB50(..., 0)) is replaced by the
// next entrant the same way. Last: the ranking is drawn again; in match type 0x200 one slot from
// the top wins with its partner (slot ^ 1) over slot ^ 2 and ^ 3; otherwise one from the top beats
// one from the bottom.
void func_8012C75C(s32 *winners, s32 *losers) {
    s32 bins[25];  // func_8012C9AC's ranking: five bins of {slot[4], count}
    winners[0] = -1;
    winners[1] = -1;
    losers[0] = -1;
    losers[1] = -1;
    losers[2] = -1;
    if (g_match_type & 0x400) {
        s32 count = mem_s32(0x8015DBB4);  // the entrant count, read once for this loop
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            u16 f = w->end_flags;
            if (!(f & 1))
                continue;
            s32 e = mem_s32(0x8015DBB8);  // the next entrant
            if (!(e < count))
                continue;
            w->end_flags = f & 0xFFFE;
            wf<u16>(w, 0x90) = mem_u16(0x800B5CC0 + 2u * (u32)e);  // No Mercy's ally_id
            u8 name = mem_u8(0x800A44A8 + (u32)e);
            mem_w32(0x8015DBB8, (u32)(e + 1));
            mem_w16(0x8009B0C0 + 2u * (u32)i, name);  // the slot's word (elimination_record's name word)
            mem_w32(0x8009FCF8 + 28u * (u32)i, (u32)e);
        }
        if (mem_s32(0x8015DBB8) < mem_s32(0x8015DBB4)) {
            s32 e;
            do {
                func_8012C9AC(bins);
                s32 s = func_8012CB50(bins, 0);
                if ((u32)s >= 4)
                    VP_UNPORTED("slot outside 0..3");  // the original does not check
                e = mem_s32(0x8015DBB8);
                wf<u16>(&g_wrestlers[s], 0x90) = mem_u16(0x800B5CC0 + 2u * (u32)e);
                u8 name = mem_u8(0x800A44A8 + (u32)e);
                mem_w32(0x8015DBB8, (u32)(e + 1));
                mem_w16(0x8009B0C0 + 2u * (u32)s, name);
                mem_w32(0x8009FCF8 + 28u * (u32)s, (u32)e);
            } while (e + 1 < mem_s32(0x8015DBB4));
        }
    }
    func_8012C9AC(bins);
    if (g_match_type & 0x200) {
        s32 s = func_8012CB50(bins, 1);
        winners[0] = s;
        winners[1] = s ^ 1;
        losers[0] = winners[0] ^ 2;
        losers[1] = winners[0] ^ 3;
    } else {
        winners[0] = func_8012CB50(bins, 1);
        losers[0] = func_8012CB50(bins, 0);
    }
}

// N64 0x8012C9AC: ranks the slots for a match decided without playing it, into five bins of
// {slot[4] (-1 empty), count} (20 bytes a bin). Every legal man (flags_e9 0x08) in the match that
// is not out (end_flags 0x01) goes in the bin of its word 0x8009B0C0[slot], on a 50/1000 chance
// moved by -5..4 and clamped to 0..4. With fewer than two such slots the ranking is slots 0 and 1
// in bin 0 and every other bin empty.
void func_8012C9AC(s32 *bins) {
    for (s32 b = 0; b < 5; b++) {
        for (s32 k = 3; k >= 0; k--)
            bins[5 * b + k] = -1;
        bins[5 * b + 4] = 0;
    }
    s32 n = 0;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (wf<s16>(w, 0x18) == -1)  // not in the match
            continue;
        if (!(w->flags_e9 & 8))  // not a legal man
            continue;
        if (w->end_flags & 1)  // out
            continue;
        n++;
        s32 rank = mem_s16(0x8009B0C0 + 2u * (u32)i);
        if (chance_check(50)) {
            rank = (rank - 5) + rand_pool_next() % 10;
            if (rank < 0)
                rank = 0;
            else if (!(rank < 5))
                rank = 4;
        }
        if ((u32)rank >= 5)
            VP_UNPORTED("rank outside the five bins");  // the original does not check
        s32 *bin = bins + 5 * rank;
        if ((u32)bin[4] >= 4)
            VP_UNPORTED("bin already full");  // the original does not check
        bin[bin[4]] = i;
        bin[4] = bin[4] + 1;
    }
    if (n < 2) {
        bins[4] = 2;
        bins[0] = 0;
        bins[1] = 1;
        bins[9] = 0;
        bins[14] = 0;
        bins[19] = 0;
        bins[24] = 0;
    }
}

// N64 0x8012CB50: draws a slot from func_8012C9AC's ranking and takes it out: from the top bin
// down (from_top != 0, starting at bin 4) or the bottom bin up (bin 0), the first bin with any
// slot, a random one of them (rand_pool_next % count); the rest move down and the last place is
// set to -1.
s32 func_8012CB50(s32 *bins, s32 from_top) {
    s32 b = (from_top != 0) ? 4 : 0;
    for (;;) {
        if ((u32)b >= 5)
            VP_UNPORTED("every bin empty");  // ? the original walks on past the bins
        s32 *bin = bins + 5 * b;
        if (bin[4] != 0) {
            s32 k = rand_pool_next() % bin[4];
            if ((u32)k >= 4)
                VP_UNPORTED("draw outside the bin");  // the original does not check
            s32 pick = bin[k];
            for (; k < 3; k++)
                bin[k] = bin[k + 1];
            bin[3] = -1;
            bin[4] = bin[4] - 1;
            return pick;
        }
        if (from_top == 0)
            b++;
        else
            b--;
    }
}

// N64 0x8012CC2C: moves the match clock on for a match decided without playing it. With a
// pin, submission or count-out (code 0xB000) under g_match_rules 0x08 the code gets 0x20000000.
// The time left to the limit, in seconds (rule 0x10000 with the round length option 0x800A1B91:
// the round's (table 0x80153784) left, plus whole rounds left of option 0x8009FDC4 (table
// 0x80153790, the round count 0x80174EFC) when that is set; otherwise the time limit option
// 0x8009C1C0 from the table 0x80153770), is capped at 180 / 90 s (code 0x20000000; the second
// under rule 0x10000) or 1500 / 300 s, the cap doubled on a 300/1000 chance, and scaled by a random
// 0.1-0.999 (rand_pool_next % 900 + 100, thousandths); that many seconds go on g_match_minutes /
// seconds (0x80175AAC / 0x80175AB0). In rounds (rule 0x10000, both options set) the minutes past a
// round's length start the next round (0x80174EFC + 1), a clock at 0:00 is made 0:01, and with code
// 0x00808000 a clock under 0:11 gets 10 s more.
void func_8012CC2C(u32 *code) {
    const u32 kMinutes = 0x80175AAC;  // g_match_minutes
    const u32 kSeconds = 0x80175AB0;  // the match clock's seconds
    const u32 kRound = 0x80174EFC;    // the rounds gone
    u32 c = *code;
    if ((c & 0xB000) && (g_match_rules & 8))
        *code = c | 0x20000000;
    s32 t;
    if ((g_match_rules & 0x10000) && mem_s8(0x800A1B91) != 0 && mem_s8(0x8009FDC4) != 0) {
        s32 len = mem_s8(0x80153784 + (u32)(s32)mem_s8(0x800A1B91));  // the round length, minutes
        s32 rounds = mem_s8(0x80153790 + (u32)(s32)mem_s8(0x8009FDC4));
        t = (rounds - mem_s32(kRound)) * 60 * len;
        t = t + (len - mem_s32(kMinutes) - 1) * 60;
    } else if ((g_match_rules & 0x10000) && mem_s8(0x800A1B91) != 0 && mem_s8(0x8009FDC4) == 0) {
        s32 len = mem_s8(0x80153784 + (u32)(s32)mem_s8(0x800A1B91));
        t = (len - mem_s32(kMinutes) - 1) * 60;
    } else {
        s32 lim = mem_s8(0x80153770 + (u32)(s32)mem_s8(0x8009C1C0));  // the time limit, minutes
        t = (lim - mem_s32(kMinutes) - 1) * 60;
    }
    t = t + 59 - mem_s32(kSeconds);
    s32 cap;
    if (*code & 0x20000000)
        cap = (g_match_rules & 0x10000) ? 90 : 180;
    else
        cap = (g_match_rules & 0x10000) ? 300 : 1500;
    if (chance_check(300))
        cap = cap << 1;
    if (cap < t)
        t = cap;
    s32 r = rand_pool_next() % 900 + 100;
    f64 d = (f64)t * 0.001;  // the f64 at 0x80157050
    d = d * (f64)r;
    s32 secs = (s32)d;  // trunc.w.d
    s32 m = mem_s32(kMinutes) + secs / 60;
    mem_w32(kMinutes, (u32)m);
    s32 s = mem_s32(kSeconds) + (secs - (secs / 60) * 60);
    mem_w32(kSeconds, (u32)s);
    if (!(s < 60)) {
        mem_w32(kMinutes, (u32)(m + 1));
        mem_w32(kSeconds, (u32)(s - 60));
    }
    if (!(g_match_rules & 0x10000))
        return;
    s8 opt = mem_s8(0x800A1B91);
    if (opt == 0)
        return;
    if (mem_s8(0x8009FDC4) == 0)
        return;
    if (!(mem_s32(kMinutes) < mem_s8(0x80153784 + (u32)(s32)opt))) {
        s32 mm;
        do {
            mm = mem_s32(kMinutes) - mem_s8(0x80153784 + (u32)(s32)opt);
            mem_w32(kMinutes, (u32)mm);
            mem_w32(kRound, (u32)(mem_s32(kRound) + 1));
        } while (!(mm < mem_s8(0x80153784 + (u32)(s32)opt)));
    }
    if (mem_s32(kMinutes) == 0 && mem_s32(kSeconds) == 0)
        mem_w32(kSeconds, 1);
    if ((*code & 0x00808000) && mem_s32(kMinutes) == 0 && mem_s32(kSeconds) < 11)
        mem_w32(kSeconds, (u32)(mem_s32(kSeconds) + 10));
}

// N64 0x8012D024: whether result `code` is allowed for a match decided without playing it, for the
// winner `w`. 0x2000 (pin): g_match_rules 0x20 without rule 0x10000, and not attrs +0x30 bit 0x4000.
// 0x1000 (submission): rule 0x10. 0x8000 (count-out): without rule 0x10000 rule 0x1001; with it,
// rule 0x1001 or the byte 0x800B5D15. 0x10000: rule 0x400 or the count-out option 0x800A4050.
// Anything else 0.
s32 func_8012D024(Wrestler *w, s32 code) {
    if (code == 0x2000) {
        if (g_match_rules & 0x10000)
            return 0;
        if (!(g_match_rules & 0x20))
            return 0;
        if (mem_u32(w->attrs + 0x30) & 0x4000)
            return 0;
        return 1;
    }
    if (code < 0x2001) {
        if (code == 0x1000)
            return (g_match_rules & 0x10) != 0;
        return 0;
    }
    if (code == 0x8000) {
        u32 rules = g_match_rules;
        if (!(rules & 0x10000))
            return (rules & 0x1001) != 0;
        if (rules & 0x1001)
            return 1;
        return mem_s8(0x800B5D15) != 0;  // ?
    }
    if (code == 0x10000) {
        if (g_match_rules & 0x400)
            return 1;
        return mem_s8(0x800A4050) != 0;  // the count-out option
    }
    return 0;
}

// N64 0x8012D118: fills `out` with w's follow-up candidates. out[0..291] are first set to -1. The
// entry list is the pointer at 0x8003D924 (0x8003D92C with attrs +0x30 bit 0x04, 0x8003D928 with bit
// 0x02, the latter winning), 10-byte entries ended by id -1. Ids 72, 83, 129, 139, 153, 168, 253, 255
// and 287 are skipped; otherwise the slot's move for the id (s16 table 0x800906B0, 0x448 bytes a slot)
// is taken when it is not 0 and the move record's word +0x1C (0x800A4AC0, 0x4480 bytes a slot, 32 a
// record) has a bit of `mask`. Each kept word is the move number (sign-extended) with bit 0x80000000
// when the id is one of the attribute record's +0x1C / +0x20 (No Mercy's finisher fields), 0x40000000
// for ids 70, 71, 81, 82, 103, 128, 138, 147, 151, 257, 262, 275, 0x20000000 when the record word has
// 0x8000, and always 0x10000000. Returns the number kept.
s32 func_8012D118(Wrestler *w, s32 *out, u32 mask) {
    for (s32 i = 291; i >= 0; i--)
        out[i] = -1;
    u32 recs = 0x800A4AC0u + (u32)((s32)w->slot * 0x4480);  // the slot's 32-byte move records
    u32 list = mem_u32(0x8003D924);
    u32 a30 = mem_u32(w->attrs + 0x30);
    s32 n = 0;
    if (a30 & 4)
        list = mem_u32(0x8003D92C);
    if (a30 & 2)
        list = mem_u32(0x8003D928);
    for (; mem_s16(list) != -1; list += 10) {
        s16 id = mem_s16(list);
        switch (id) {
        case 72: case 83: case 129: case 139: case 153:
        case 168: case 253: case 255: case 287:
            continue;
        default:
            break;
        }
        s16 mv = mem_s16(0x800906B0u + (u32)((s32)w->slot * 0x448) + (u32)((s32)id * 2));
        if (mv == 0)
            continue;
        if ((mem_u32(recs + (u32)((s32)id * 32) + 28) & mask) == 0)
            continue;
        *out = (s32)mv;
        if (mem_s16(list) == mem_s16(w->attrs + 0x1C) || mem_s16(list) == mem_s16(w->attrs + 0x20))
            *out = (s32)((u32)(s32)mv | 0x80000000u);
        switch (mem_s16(list)) {
        case 70: case 71: case 81: case 82: case 103: case 128:
        case 138: case 147: case 151: case 257: case 262: case 275:
            *out = (s32)((u32)*out | 0x40000000u);
            break;
        default:
            break;
        }
        if (mem_u32(recs + (u32)((s32)mem_s16(list) * 32) + 28) & 0x8000)
            *out = (s32)((u32)*out | 0x20000000u);
        n++;
        *out = (s32)((u32)*out | 0x10000000u);
        out++;
    }
    return n;
}

// N64 0x8012D3B4: picks one entry at random from a -1-ended list (as func_8012D118 builds): the
// entries with a bit of `mask` are copied to `out` without their top four bits, and one of them is
// returned (rand_pool_next() % count); -1 when none has the bit.
s32 func_8012D3B4(const s32 *list, s32 *out, u32 mask) {
    s32 n = 0;
    if (*list != -1) {
        s32 *o = out;
        do {
            u32 e = (u32)*list;
            if (e & mask) {
                *o++ = (s32)(e & 0x0FFFFFFFu);
                n++;
            }
            list++;
        } while (*list != -1);
    }
    if (n == 0)
        return -1;
    s32 r = rand_pool_next();
    return out[r % n];
}

// N64 0x8012E9C0: the whip target for direction d (0-7) from state_0B_whip_attacker: whether the whip
// can be thrown that way from where the whipper stands, and if so sets it up. Needs flags78 0x04 (and
// not flags78 0x2000000 when the opponent's attrs +0x30 has 0x04). In the ring (flags5c 0x08): an odd
// d (within 767 of the facing, table 0x80153C40) is a corner whip when point_120 is past 150 on both
// axes toward that corner, aimed at (+-190, +-190), opponent state_flags 0x04, animation 7211; an even
// d (within 1535, table 0x80153C20) needs point_120 past 130 toward that side and aims at 190 on that
// axis; then with 0x800B5D14 == 4, d 0 and |pos.x| < 160 opponent state_flags 0x40, else (unless match
// rules 0x400) 0x01. On flags5c 0x20 (even d only): with 0x800B5D14 == 4 and pos.z > 280, sides 1 / 3
// by pos.x in (-240, -140) / (140, 240) aim x at -+180 (0x200); else point_120 in a band 280-380 off
// centre (|other axis| < 230) aims at 320 on that axis (0x02); else beyond 528 in z (sides 1 / 3 by
// x past 40, aim x +-100) or beyond 428 (side 0 with |x| > 140, aim z 488; side 1 x > 428, aim x 488;
// side 2 z < -428, aim z -488; side 3 x < -380, aim x -488), state_flags 0x08 and animation 7211. On
// flags5c 0x40 (even d, pos.z < 528): side 1 / 3 with pos.x past 40 aim x +-100 (0x100), side 2 with
// pos.z < 330 aim z 270 (0x80); side 1 / 3 are undone (0x100 cleared, 0 returned) under match rules
// 0x400. A set-up whip: step_vec toward the aim over 15 frames (y unused), both wrestlers' dir d / 2,
// turn_step the angle to the direction / 15, count_timer 15, and with opponent state_flags 0x0C the
// animation (mode 2). Returns 1 when set up.
s32 func_8012E9C0(WrestlerCtx *ctx, s32 d) {
    Wrestler *w = ctx->self;
    u32 f78 = w->flags78;
    if (!(f78 & 4))
        return 0;
    s32 found = 0;
    s32 frames = 0;    // s4
    s32 angle = 0;     // s5: the direction's angle
    s32 anim = 0;      // s6
    bool anim_set = false;
    Vec3 to;           // sp+0x10; the callee reads x and z only
    to.y = 0.0f;       // ? never written on the odd-direction path; unused by func_8013F830
    s32 h = d / 2;
    if ((mem_u32(ctx->rec_a->attrs + 0x30) & 4) && (f78 & 0x2000000))
        return 0;
    u16 loc = w->flags5c;
    if (loc & 8) {  // in the ring
        if (d & 1) {
            // a corner whip
            if (!(abs_i(func_8013F67C(mem_s32(0x80153C40 + 4u * (u32)h), w->facing)) < 768))  // angle_diff
                return 0;
            switch (h) {
            case 0:
                if (150.0 < (f64)ctx->self->point_120.x && 150.0 < (f64)ctx->self->point_120.z) {
                    found = 1;
                    to.x = 190.0f;
                    to.z = 190.0f;
                }
                break;
            case 1:
                if (150.0 < (f64)ctx->self->point_120.x && (f64)ctx->self->point_120.z < -150.0) {
                    found = 1;
                    to.x = 190.0f;
                    to.z = -190.0f;
                }
                break;
            case 2:
                if ((f64)ctx->self->point_120.x < -150.0 && (f64)ctx->self->point_120.z < -150.0) {
                    found = 1;
                    to.x = -190.0f;
                    to.z = -190.0f;
                }
                break;
            case 3:
                if ((f64)ctx->self->point_120.x < -150.0 && 150.0 < (f64)ctx->self->point_120.z) {
                    found = 1;
                    to.x = -190.0f;
                    to.z = 190.0f;
                }
                break;
            default:
                break;
            }
            if (!found)
                return 0;
            frames = 15;
            ctx->rec_a->state_flags |= 4;
            angle = mem_s32(0x80153C40 + 4u * (u32)(d / 2));
            anim = 7211;
            anim_set = true;
        } else {
            if (!(abs_i(func_8013F67C(mem_s32(0x80153C20 + 4u * (u32)h), w->facing)) < 1536))  // angle_diff
                return 0;
            to = ctx->self->pos;  // (the original copies pos and facing, 16 bytes)
            switch (h) {
            case 0:
                if (130.0 < (f64)ctx->self->point_120.z) {
                    found = 1;
                    to.z = 190.0f;
                }
                break;
            case 1:
                if (130.0 < (f64)ctx->self->point_120.x) {
                    found = 1;
                    to.x = 190.0f;
                }
                break;
            case 2:
                if ((f64)ctx->self->point_120.z < -130.0) {
                    found = 1;
                    to.z = -190.0f;
                }
                break;
            case 3:
                if ((f64)ctx->self->point_120.x < -130.0) {
                    found = 1;
                    to.x = -190.0f;
                }
                break;
            default:
                break;
            }
            if (!found)
                return 0;
            if (mem_u8(0x800B5D14) == 4 && d / 2 == 0 &&  // ? 0x800B5D14: the ring / arena kind
                (f64)absf(ctx->self->pos.x) < 160.0) {
                ctx->rec_a->state_flags |= 0x40;
                angle = mem_s32(0x80153C20);
                frames = 15;
            } else {
                if (g_match_rules & 0x400)
                    return 0;
                frames = 15;
                ctx->rec_a->state_flags |= 1;
                angle = mem_s32(0x80153C20 + 4u * (u32)(d / 2));
            }
        }
    } else if (loc & 0x20) {
        if (d & 1)
            return 0;
        if (!(abs_i(func_8013F67C(mem_s32(0x80153C20 + 4u * (u32)h), w->facing)) < 1536))  // angle_diff
            return 0;
        to = ctx->self->pos;  // (pos and facing, 16 bytes)
        if (mem_u8(0x800B5D14) == 4 && 280.0 < (f64)ctx->self->pos.z) {
            Wrestler *s = ctx->self;
            if (h == 1) {
                f64 x = (f64)s->pos.x;
                if (-240.0 < x && x < -140.0) {
                    found = 1;
                    to.x = -180.0f;
                }
            } else if (h == 3) {
                f64 x = (f64)s->pos.x;
                if (x < 240.0 && 140.0 < x) {
                    found = 1;
                    to.x = 180.0f;
                }
            }
        }
        frames = 15;
        if (found) {
            ctx->rec_a->state_flags |= 0x200;
        } else {
            Wrestler *s = ctx->self;
            switch (d / 2) {
            case 0: {
                f64 z = (f64)s->point_120.z;
                if (-380.0 < z && z < -280.0) {
                    f64 x = (f64)s->point_120.x;
                    if (-230.0 < x && x < 230.0) {
                        found = 1;
                        to.z = -320.0f;
                    }
                }
                break;
            }
            case 1: {
                f64 x = (f64)s->point_120.x;
                if (-380.0 < x && x < -280.0) {
                    f64 z = (f64)s->point_120.z;
                    if (-230.0 < z && z < 230.0) {
                        found = 1;
                        to.x = -320.0f;
                    }
                }
                break;
            }
            case 2: {
                f64 z = (f64)s->point_120.z;
                if (z < 380.0 && 280.0 < z) {
                    f64 x = (f64)s->point_120.x;
                    if (-230.0 < x && x < 230.0) {
                        found = 1;
                        to.z = 320.0f;
                    }
                }
                break;
            }
            case 3: {
                f64 x = (f64)s->point_120.x;
                if (x < 380.0 && 280.0 < x) {
                    f64 z = (f64)s->point_120.z;
                    if (-230.0 < z && z < 230.0) {
                        found = 1;
                        to.x = 320.0f;
                    }
                }
                break;
            }
            default:
                break;
            }
            frames = 15;
            if (found) {
                ctx->rec_a->state_flags |= 2;
            } else {
                f64 z = (f64)s->point_120.z;
                if (528.0 < z) {
                    switch (d / 2) {
                    case 1:
                        if (40.0 < (f64)s->point_120.x) {
                            found = 1;
                            to.x = 100.0f;
                        }
                        break;
                    case 3:
                        if ((f64)s->point_120.x < -40.0) {
                            found = 1;
                            to.x = -100.0f;
                        }
                        break;
                    default:
                        break;
                    }
                } else {
                    switch (d / 2) {
                    case 0:
                        if (428.0 < z) {
                            f64 x = (f64)s->point_120.x;
                            if (x < -140.0 || 140.0 < x) {
                                found = 1;
                                to.z = 488.0f;
                            }
                        }
                        break;
                    case 1:
                        if (428.0 < (f64)s->point_120.x) {
                            found = 1;
                            to.x = 488.0f;
                        }
                        break;
                    case 2:
                        if (z < -428.0) {
                            found = 1;
                            to.z = -488.0f;
                        }
                        break;
                    case 3:
                        if ((f64)s->point_120.x < -380.0) {  // -380 here, not -428 (0x80157220)
                            found = 1;
                            to.x = -488.0f;
                        }
                        break;
                    default:
                        break;
                    }
                }
                if (!found)
                    return 0;
                anim = 7211;
                anim_set = true;
                ctx->rec_a->state_flags |= 8;
                frames = 15;
            }
        }
        angle = mem_s32(0x80153C20 + 4u * (u32)(d / 2));
    } else if (loc & 0x40) {
        if (d & 1)
            return 0;
        if (!((f64)w->pos.z < 528.0))
            return 0;
        if (!(abs_i(func_8013F67C(mem_s32(0x80153C20 + 4u * (u32)h), w->facing)) < 1536))  // angle_diff
            return 0;
        to = ctx->self->pos;  // (pos and facing, 16 bytes)
        switch (h) {
        case 1:
            if (40.0 < (f64)ctx->self->pos.x) {
                to.x = 100.0f;
                found = 1;
                ctx->rec_a->state_flags |= 0x100;
            }
            break;
        case 3:
            if ((f64)ctx->self->pos.x < -40.0) {
                to.x = -100.0f;
                found = 1;
                ctx->rec_a->state_flags |= 0x100;
            }
            break;
        case 2:
            if ((f64)ctx->self->pos.z < 330.0) {
                to.z = 270.0f;
                found = 1;
                ctx->rec_a->state_flags |= 0x80;
            }
            break;
        default:
            break;
        }
        if (!found)
            return 0;
        if (d / 2 != 2 && (g_match_rules & 0x400)) {
            ctx->rec_a->state_flags &= 0xFEFF;
            return 0;
        }
        frames = 15;
        angle = mem_s32(0x80153C20 + 4u * (u32)(d / 2));
    } else {
        return 0;
    }
    // set up the whip
    func_8013F830(&ctx->self->pos, &to, frames, &ctx->self->step_vec);
    s16 side = (s16)((u32)(d + (s32)((u32)d >> 31)) >> 1);  // (a logical shift here, not d / 2)
    ctx->rec_a->dir = side;
    ctx->self->dir = side;
    ctx->self->turn_step = func_8013F67C(angle, ctx->self->facing) / frames;  // angle_diff
    ctx->self->count_timer = (u16)frames;
    if (ctx->rec_a->state_flags & 0xC) {
        if (!anim_set)
            VP_UNPORTED("animation from the caller's s6");  // ? only the 0x04 / 0x08 paths set it
        wrestler_set_anim(ctx->self, anim, 2);
    }
    return 1;
}

// N64 0x8013067C: adds `amount` to w's body-region value `region` (the f32 array at +0x2A4, No
// Mercy's +0x2C4 regions) and clamps it at 0 from below (a double compare).
void func_8013067C(Wrestler *w, s32 region, f32 amount) {
    f32 v = wf<f32>(w, 0x2A4 + 4u * (u32)region) + amount;
    wf<f32>(w, 0x2A4 + 4u * (u32)region) = v;
    if ((f64)v < 0.0)
        wf<f32>(w, 0x2A4 + 4u * (u32)region) = 0.0f;
}

// N64 0x80130D00: whether the wrestler in `slot` has flags_ee bit 0x02 (the SPECIAL state, by the
// HUD's use).
s32 func_80130D00(s32 slot) {
    if ((u32)slot >= 4) VP_UNPORTED("slot out of range");  // the original does not check
    return (g_wrestlers[slot].flags_ee & 2) != 0;
}

// N64 0x80130D34: whether the wrestler in `slot` has flags_ee bit 0x08 (picks the HUD sprite set).
s32 func_80130D34(s32 slot) {
    if ((u32)slot >= 4) VP_UNPORTED("slot out of range");  // the original does not check
    return (g_wrestlers[slot].flags_ee & 8) != 0;
}

// N64 0x8013100C: with flags_e9 bit 0x02 and flags_f1 bit 0x02, clears flags_f1 0x02 once the s16 at
// +0x28 is below 248.
void func_8013100C(Wrestler *w) {
    if (!(w->flags_e9 & 2))
        return;
    u8 f = w->flags_f1;
    if (!(f & 2))
        return;
    if (wf<s16>(w, 0x28) < 248)
        w->flags_f1 = f & 0xFD;
}

// N64 0x80133834: whether w goes over the side of the ring the d-pad / bounds bits `dpad` (& 0xF00)
// name, and which side (w->dir). A diagonal (0x900 / 0x500 / 0x600 / 0xA00: sides 0-3) moves on to
// the next side (+1, & 3) when w's facing is 513-1535 off the side's angle (table 0x80153C10). A
// straight one is 0x800 / 0x100 / 0x400 / 0x200 (sides 0-3). Then with hit_flags bit 0x00800000 the
// facing must be within 226 of the side's angle, without it at least 1821 off; if so w->dir is the
// side and 1 is returned, else 0.
s32 func_80133834(Wrestler *w, u16 dpad) {
    u32 d = dpad & 0xF00;
    s32 side;
    if (dpad_diagonal_quadrant((u16)d) != -1) {
        if (d == 0x900) side = 0;
        else if (d == 0x500) side = 1;
        else if (d == 0x600) side = 2;
        else if (d == 0xA00) side = 3;
        else VP_UNPORTED("side from the caller's s1");  // ? unreachable: the quadrant test admits only these four
        s32 a = abs_i(func_8013F67C(mem_s32(0x80153C10 + 4u * (u32)side), w->facing));  // angle_diff
        if ((u32)(a - 513) < 1023)
            side = (side + 1) & 3;
    } else {
        if (d == 0x800) side = 0;
        else if (d == 0x100) side = 1;
        else if (d == 0x400) side = 2;
        else if (d == 0x200) side = 3;
        else VP_UNPORTED("side from the caller's s1");  // ? the original keeps whatever its caller left in s1
    }
    s32 a = abs_i(func_8013F67C(mem_s32(0x80153C10 + 4u * (u32)side), w->facing));  // angle_diff
    u32 back = (w->hit_flags >> 23) & 1;
    if (back && a < 227) {
        w->dir = (s16)side;
        return 1;
    }
    if (!back && !(a < 1821)) {
        w->dir = (s16)side;
        return 1;
    }
    return 0;
}

// N64 0x80133A34: 1 when w has flags_e9 bits 0x03 or end_flags 0x01, else whether the match rules have
// neither bit 0x400 nor 0x004.
s32 func_80133A34(const Wrestler *w) {
    if (w->flags_e9 & 3)
        return 1;
    if (w->end_flags & 1)
        return 1;
    return (g_match_rules & 0x404) == 0;
}

// N64 0x80134850: the wrestlers w's attack `kind` can reach, in out[0..3] (-1 filled, -1 ended), the
// opponent moved to the front. Each kind gives a place mask the target must not have (`skip`), one it
// must have (`need`, -1 any) and a state that passes regardless (`pass`, -1 none), tested against
// the target's (+0x72 << 16 | flags5c); targets with +0x18 == -1 and w itself are left out, and kind 0
// (a grab) leaves out w's partner. Kinds 5 / 8 / 9 / 12 depend on the animation frame against
// anim_player[8..9]: in the window skip 517 / pass 139, on its last frame (kind 9 or anim_player[6] 2)
// skip 5 / need 512 / pass 139 or else skip 517 / pass 139, anywhere else nothing is collected.
void func_80134850(Wrestler *w, s32 kind, s32 *out) {
    for (s32 i = 3; i >= 0; i--)
        out[i] = -1;
    s32 need = -1;
    s32 pass = -1;
    u32 skip;
    if ((u32)kind >= 26)
        VP_UNPORTED("kind >= 26: skip mask from a stale t1");  // ? the original goes on with t1 unset
    switch (kind) {
    case 0: {
        u32 f = w->flags78;
        if (f & 8) {
            skip = 0x30013;
            need = 2048;
        } else if (f & 0x20) {
            skip = 115;
        } else {
            u16 loc = w->flags5c;
            if ((loc & 8) || (loc & 0x40))
                skip = 35;
            else
                skip = 3;
            pass = 85;  // 0x55
        }
        break;
    }
    case 1: case 10: case 13: case 21: case 22: case 25:
        skip = 517;
        break;
    case 3:
        skip = 517;
        pass = 9;
        break;
    case 23:
        skip = 525;
        pass = 9;
        break;
    case 5: case 8: case 9: case 12: {
        s32 f = w->anim_frame;
        if (!(f < (s32)w->anim_player[8]) && f < (s32)w->anim_player[9]) {
            skip = 517;
            pass = 139;  // 0x8B
            break;
        }
        if (w->anim_frame != (s32)w->anim_player[9])
            return;  // outside the window: nothing collected
        skip = 5;
        if (kind == 9 || w->anim_player[6] == 2)
            need = 512;
        else
            skip = 517;
        pass = 139;  // 0x8B
        break;
    }
    case 15: case 16:
        skip = 5;
        pass = 139;  // 0x8B
        break;
    case 17:
        skip = 629;
        break;
    case 18:
        skip = 45;
        break;
    case 19:
        skip = 605;
        break;
    case 2: case 4: case 6: case 7: case 11: case 14:
        skip = 5;
        need = 512;
        break;
    case 20:
        skip = 0x100005;
        need = 0x40000;
        break;
    case 24:
        skip = 541;
        break;
    default:
        skip = 0;  // not reached (VP_UNPORTED above)
        break;
    }
    s32 *o = out;
    for (s32 i = 0; i < 4; i++) {
        if (i == w->slot)
            continue;
        Wrestler *t = &g_wrestlers[i];
        if (wf<s16>(t, 0x18) == -1)
            continue;
        u32 bits = (u32)wf<u8>(t, 0x72) << 16 | t->flags5c;
        if (t->state != pass) {
            if (bits & skip)
                continue;
            if (!(bits & (u32)need))  // need -1: any bit at all (a target with none is still left out)
                continue;
        }
        if (kind == 0 && i == w->partner)
            continue;
        *o++ = i;
    }
    if (out[0] == -1)
        return;
    for (s32 *p = out; *p != -1; p++) {
        s32 s = *p;
        if (s == w->opponent) {
            if (p != out) {
                s32 first = out[0];
                out[0] = s;
                *p = first;
            }
            return;
        }
    }
}

// N64 0x80134AA0: knocks the wrestlers standing near w over: every other wrestler in the match
// (record +0x18 not -1) with flags5c 0x10 and none of the flags5c bits in `a`, whose point_120 is
// within 66 of w's (x / z), is put in state 0x79 (No Mercy's over_ropes by the table, unchecked),
// with hit_flags = bits | 0x80000 and pair_other = w's slot.
void func_80134AA0(Wrestler *w, s32 a, u32 bits) {
    u32 hit = bits | 0x80000;
    for (s32 i = 0; i < 4; i++) {
        if (i == w->slot)
            continue;
        Wrestler *o = &g_wrestlers[i];
        if (wf<s16>(o, 0x18) == -1)  // ? +0x18: -1 for a record not in the match
            continue;
        u32 f = o->flags5c;
        if (!(f & 0x10))
            continue;
        if ((u32)a & f)
            continue;
        if (func_8013FB14(&w->point_120, &o->point_120, 66.0f, nullptr)) {
            func_800F8F88(o, 121);  // state 0x79 (over_ropes by the table, unchecked)
            o->hit_flags = hit;
            o->pair_other = w->slot;
        }
    }
}

// N64 0x80135E90: keeps a wrestler in an attacking state inside the ring bounds. With flags5c 0x20:
// states 0x08 and 0x26-0x27 at scale 2 on joints 14 (bits 1-3), every other state at scale 2 on
// joints 0xFFFFE (point_120 and joints 2-19). Otherwise by state: 0x08, 0x22, 0x26, 0x27, 0x2B,
// 0x2C at scale 2 on joints 14; 0x1A the same once the animation frame passes anim_player[9];
// 0x07, 0x23-0x25, 0x28-0x2A, 0x6A, 0x6B as the first set until the frame passes anim_player[9],
// then at scale 4 on joints 0xFFFFE; any other state nothing.
void func_80135E90(Wrestler *w) {
    if (w->flags5c & 0x20) {
        s16 st = w->state;
        if (st == 8 || (st >= 8 && st < 40 && st >= 38)) {
            keep_in_bounds_self(w, 2.0f, 0, 14);
            return;
        }
        keep_in_bounds_self(w, 2.0f, 0, 0x000FFFFE);
        return;
    }
    s16 k = (s16)(w->state - 7);
    if ((u32)(s32)k >= 101)
        return;
    switch (k) {
    case 19:  // state 0x1A (corner_rebound_strike by the table)
        if ((s32)w->anim_player[9] < w->anim_frame)
            break;  // to the scale-2 bounds
        return;
    case 0:   // 0x07
    case 28: case 29: case 30:  // 0x23-0x25
    case 33: case 34: case 35:  // 0x28-0x2A
    case 99: case 100:          // 0x6A, 0x6B
        if ((s32)w->anim_player[9] < w->anim_frame) {
            keep_in_bounds_self(w, 4.0f, 0, 0x000FFFFE);
            return;
        }
        break;
    case 1:   // 0x08
    case 27:  // 0x22
    case 31: case 32:  // 0x26, 0x27
    case 36: case 37:  // 0x2B, 0x2C
        break;
    default:
        return;
    }
    keep_in_bounds_self(w, 2.0f, 0, 14);
}

// N64 0x80139380: whether w (flags5c 0x20) faces its opponent within a quarter turn (512) and stands
// where it can reach it: against an opponent with flags5c 0x08, w within -340..340 on x and z; with
// flags5c 0x40, within -200..200 on x. 1 if so, else 0.
s32 func_80139380(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(w->flags5c & 0x20))
        return 0;
    if (abs_i(func_8013F67C(ctx->facing_to_opponent, w->facing)) >= 512)  // angle_diff
        return 0;
    u32 of = ctx->rec_a->flags5c;
    if (of & 0x8) {
        Wrestler *s = ctx->self;
        f64 x = (f64)s->pos.x;
        if (!(-340.0 < x))
            return 0;
        if (!(x < 340.0))
            return 0;
        f64 z = (f64)s->pos.z;
        if (!(-340.0 < z))
            return 0;
        return (z < 340.0) ? 1 : 0;
    }
    if (!(of & 0x40))
        return 0;
    f64 x = (f64)ctx->self->pos.x;
    if (!(-200.0 < x))
        return 0;
    return (x < 200.0) ? 1 : 0;
}

// N64 0x8013949C: for a wrestler whose attributes have +0x30 bit 0x04: when the opponent is in front
// (within 512 of the facing towards it) and nearer than 190, either w with flags5c 0x20 against an
// opponent with 0x10 in the same ring_zone, or an opponent with frame_flags 0x08 sharing w's flags5c
// 0x08, plays animation 6974 (mode 3) on w and returns 1; else 0.
s32 func_8013949C(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(mem_u32(w->attrs + 0x30) & 4))
        return 0;
    s32 d = abs_i(func_8013F67C(ctx->facing_to_opponent, w->facing));  // angle_diff
    Wrestler *s = ctx->self;
    if ((s->flags5c & 0x20) && (ctx->rec_a->flags5c & 0x10) && s->ring_zone == ctx->rec_a->ring_zone &&
        (f64)ctx->opp_distance < 190.0 && d < 512) {
        wrestler_set_anim(s, 6974, 3);
        return 1;
    }
    Wrestler *o = ctx->rec_a;
    if (!(o->frame_flags & 8))
        return 0;
    s = ctx->self;
    if (!(s->flags5c & o->flags5c & 8))
        return 0;
    if (!((f64)ctx->opp_distance < 190.0))  // a second 190.0 constant (0x80157840)
        return 0;
    if (d >= 512)
        return 0;
    wrestler_set_anim(s, 6974, 3);
    return 1;
}

// N64 0x8013A198: starts a grapple between att and def, picking the pair of states by where the two
// are (flags5c 0x08 / 0x10 / 0x20 / 0x40) and att's flags78. State names are No Mercy's by the
// handler table, unchecked: 0x54 / 0x55 the plain grapple, 0x88 / 0x89, 0xAF / 0xB0, 0x9E / 0x9F,
// 0x8F / 0x90, 0x56 / 0x57, 0xA2 / 0xA3 running grapple, 0xA4 / 0xA5, 0x5C / 0x5D ground strikes.
// Where the pair is set, def's flags78 becomes att's (less 0x04 for some pairs).
void func_8013A198(Wrestler *att, Wrestler *def) {
    Wrestler *w = att, *d = def;
    if (!(mem_u32(w->attrs + 0x30) & 4)) {
        if (w->flags5c & 0x10) {
            if (d->frame_flags & 6) {
                if (!(d->flags8a & 1)) {
                    func_800F9090(w, 136, d, 137);  // 0x88 / 0x89
                    d->flags78 = w->flags78 & ~4u;
                    return;
                }
            } else {
                if (!(w->flags78 & 0x80))
                    goto places;
                func_800F9090(w, 136, d, 137);  // 0x88 / 0x89
                d->flags78 = w->flags78 & ~4u;
                return;
            }
        }
        if (w->flags78 & 0x80) {
            if ((w->flags5c & 8) && (d->flags5c & 0x40)) {
                func_800F9090(w, 136, d, 137);  // 0x88 / 0x89
                d->flags78 = w->flags78 & ~4u;
                w->state_counter |= 8;  // ? +0x58 used as flag bits
                return;
            }
            if ((w->flags5c & 0x40) && (d->flags5c & 8)) {
                func_800F9090(w, 136, d, 137);  // 0x88 / 0x89
                d->flags78 = w->flags78 & ~4u;
                w->state_counter |= 0x10;  // ? +0x58 used as flag bits
                return;
            }
        }
    }
places:
    {
        u16 f = w->flags5c;
        if ((f & 8) && (d->flags5c & 0x40)) {
            func_800F9090(w, 175, d, 176);  // 0xAF / 0xB0
            return;
        }
        if (f & 0x40) {
            u16 g = d->flags5c;
            if (g & 8) {
                func_800F9090(w, 175, d, 176);  // 0xAF / 0xB0
                return;
            }
            if (g & 0x10)
                d->flags5c = (u16)((g & 0xFF87) | 0x40);
        }
    }
    if (w->flags5c & 0x20) {
        u16 g = d->flags5c;
        if (g & 0x10) {
            w->flags78 |= 0x20000;
            func_800F9090(w, 158, d, 159);  // 0x9E / 0x9F
            d->flags78 = w->flags78;
            return;
        }
        if (g & 0x48) {
            w->flags78 |= 0x40000;
            func_800F9090(w, 143, d, 144);  // 0x8F / 0x90
            d->flags78 = w->flags78;
            return;
        }
    }
    if (!(w->flags_e9 & 1)) {
        if (mem_u32(w->attrs + 0x30) & 4)
            goto running;
        if (w->flags78 & 0x80000) {
            func_800F9090(w, 86, d, 87);  // 0x56 / 0x57
            return;
        }
    }
    if (!(mem_u32(w->attrs + 0x30) & 4)) {
        if (w->flags5c & 0x10)
            w->flags78 |= 0x400;
        if (d->flags5c & 0x10)
            w->flags78 |= 0x200;
        u32 v = w->flags78;
        if (!(v & 0x400) && (d->frame_flags & 6)) {
            w->flags78 = v | 0x100;
            w->dir = d->dir;
        }
    }
running:
    {
        u32 v = w->flags78 & ~0x800u;
        w->flags78 = v;
        if (!(v & 0x80708)) {
            v |= 0x800;
            w->flags78 = v;
            // ? the same 0x80708 test again (0x800 is not in it), as the original does
            if (!(v & 0x80708) && (v & 0x40)) {
                func_800F9090(w, 162, d, 163);  // 0xA2 / 0xA3 running grapple
                return;
            }
        }
    }
    {
        u32 v = w->flags78;
        if ((v & 0x100) && (v & 0x40)) {
            func_800F9090(w, 164, d, 165);  // 0xA4 / 0xA5
            return;
        }
    }
    if ((mem_u32(w->attrs + 0x30) & 4) && (w->flags78 & 4) && !(w->flags78 & 0x200000)) {
        func_800F9090(w, 92, d, 93);  // 0x5C / 0x5D ground strikes start
        return;
    }
    func_800F9090(w, 84, d, 85);  // 0x54 / 0x55 grapple
    d->flags78 = w->flags78 & ~4u;
}

// N64 0x8013E200: which of the four ring corners (x / z table at 0x80153BF0, 8 bytes each, 230.0
// out) the point p (w's point_120 when p is null) is within reach of: the radius by kind, 0-3:
// 31, 40, 52 or 70 times sqrt 2. The first corner's index, or -1.
s32 func_8013E200(Wrestler *w, const Vec3 *p, s32 kind) {
    f32 radius;
    switch (kind) {
    case 0: radius = 0x1.5eb998p+5f; break;  // 43.840622 (0x422F5CCC)
    case 1: radius = 0x1.c48c6p+5f; break;   // 56.568542 (0x42624630)
    case 2: radius = 0x1.26280cp+6f; break;  // 73.539108 (0x42931406)
    case 3: radius = 0x1.8bfad4p+6f; break;  // 98.994949 (0x42C5FD6A)
    default:
        // ? the original leaves the radius as the caller's f20
        VP_UNPORTED("kind outside 0-3: radius is the caller's f20");
    }
    // The original copies 16 bytes (point_120 and the word after it, or p's 16 bytes); only x and z
    // are read by func_8013FB14.
    Vec3 pt = p ? *p : w->point_120;
    for (s32 i = 0; i < 4; i++) {
        Vec3 c;
        c.x = mem_f32(0x80153BF0 + 8 * i);
        c.y = 0.0f;  // ? not written in the original (stack); func_8013FB14 does not read it
        c.z = mem_f32(0x80153BF4 + 8 * i);
        if (func_8013FB14(&c, &pt, radius, nullptr))
            return i;
    }
    return -1;
}

// N64 0x8013E490: wrestler_move_step(w, scale, mask, exclude, 1).
s32 func_8013E490(Wrestler *w, u16 mask, s32 exclude, f32 scale) {
    return wrestler_move_step(w, scale, mask, exclude, 1);
}

// N64 0x8013E660: the per-state step table at 0x80153CC8 (one u16 per state): bits 0-11 name the
// steps it applies in; 0x8000 / 0x4000 say the opponent's matching state is the one before / after;
// 0x2000 a slide with the scale at 0x80153CA0[3], 0x1000 with [1]. In a named step (and not flags8c
// 0x200): when the opponent is in the matching state and the animation frame has not passed
// anim_player[17], or when w is lying, sets flags8a 0x2000 (the first case ends there); then the
// slide, if any (wrestler_move_step, mask 0, nobody excluded, mode 1).
void func_8013E660(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->flags8c & 0x200)
        return;
    s16 st = w->state;
    u16 e = mem_u16(0x80153CC8 + 2 * st);
    s32 match = -1;
    if (e & 0x8000)
        match = st - 1;
    if (e & 0x4000)
        match = st + 1;
    s32 slide = (e & 0x2000) ? 3 : -1;
    if (e & 0x1000)
        slide = 1;
    u32 steps = e & 0xFFF;
    u32 bit = 1;
    for (s32 i = 0; i < w->state_step; i++)
        bit <<= 1;
    if (!(bit & steps))
        return;
    if (ctx->rec_a->state == match) {
        Wrestler *s = ctx->self;
        if (!((s32)s->anim_player[17] < s->anim_frame)) {
            s->flags8a |= 0x2000;
            return;
        }
    }
    if (pose_lying(ctx->self))
        ctx->self->flags8a |= 0x2000;
    if (slide != -1)
        wrestler_move_step(ctx->self, mem_f32(0x80153CA0 + 4 * slide), 0, -1, 1);
}

// N64 0x8013EB78: keep_in_bounds for a pair with the caller's mask and joints: no animation limit,
// no points, applied.
u16 func_8013EB78(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints) {
    // ? the original returns keep_in_bounds's full 32-bit result in v0
    return keep_in_bounds(w, other, other2, scale, nullptr, nullptr, nullptr, mask, joints, 1);
}

// N64 0x8013F5B0: the direction from `from` to `to` as one of eight (angle + 256 over 512, the
// angle being func_8013F880's, 4096 to a turn).
s32 func_8013F5B0(const Vec3 *from, const Vec3 *to) {
    struct { f32 dx, dist, dz; s32 angle; } seg;
    func_8013F880(from, to, &seg);
    s32 v = seg.angle + 4352;
    if (v < 0)
        v = seg.angle + 4863;
    return (v >> 9) & 7;
}

// N64 0x8013F5E4: turns *angle toward target by at most step (12-bit angles, 4096 = a turn). If the
// short-way difference (func_8013F67C(target, *angle)) is smaller than step in size, *angle becomes
// target and the result is 1; otherwise *angle moves by +-step (the sign of the difference),
// wrapped to -2048..2047 (angle_add, inlined), and the result is 0. Same as No Mercy's
// angle_approach (0x8012E208), which is not paired with it.
s32 func_8013F5E4(s32 *angle, s32 target, s32 step) {
    s32 d = func_8013F67C(target, *angle);
    s32 mag = d < 0 ? (s32)(0u - (u32)d) : d;  // abs, as the subu does
    if (mag < step) {
        *angle = target;
        return 1;
    }
    s32 delta = d >= 0 ? step : (s32)(0u - (u32)step);
    s32 a = (s32)((u32)*angle + (u32)delta);
    s32 wrapped = a & 0xFFF;
    if (a & 0x800)
        wrapped |= -4096;
    *angle = wrapped;
    return 0;
}

// N64 0x8013F67C: a - b the short way round for 12-bit angles: if |a - b| is more than 2048, 4096 is
// taken off (a positive difference) or added (a negative one). The result is not wrapped beyond
// that one correction. Same as No Mercy's angle_diff (0x8012E294), which is not paired with it.
s32 func_8013F67C(s32 a, s32 b) {
    s32 d = (s32)((u32)a - (u32)b);
    s32 mag = d >= 0 ? d : (s32)(0u - (u32)d);  // abs, as the subu does
    if (mag < 2049)
        return d;
    if (d >= 0)
        return (s32)((u32)d - 4096u);
    return (s32)((u32)d + 4096u);
}

// N64 0x8013F73C: length and angle of the ground-plane vector (x, z): *len = sqrt(x*x + z*z) in f32
// (stored before the arctangent is taken), *angle = func_80004228(x, z) (No Mercy's atan2f_n64)
// converted to angle units in double and truncated toward zero (float_to_angle, inlined). Not
// wrapped.
void func_8013F73C(f32 x, f32 z, f32 *len, s32 *angle) {
    *len = sqrtf_n64(x * x + z * z);
    f32 r = func_80004228(x, z);
    *angle = (s32)((f64)r * 651.8986469044033);
}

// N64 0x8013F830: the per-frame ground-plane step from `from` to `to`: out->x = to->x - from->x,
// out->z = to->z - from->z, then, if frames is not 0, both are divided by (f32)frames. out->y is not
// written. The x difference is stored before to->z / from->z are read (matters only if out overlaps).
void func_8013F830(const Vec3 *from, const Vec3 *to, s32 frames, Vec3 *out) {
    out->x = to->x - from->x;
    out->z = to->z - from->z;
    if (frames != 0) {
        f32 n = (f32)frames;
        f32 x = out->x / n;
        f32 z = out->z / n;
        out->x = x;
        out->z = z;
    }
}

// N64 0x8013F880: the ground-plane line from `from` to `to`. Builds the 16-byte record
// {dx (f32), dist (f32), dz (f32), angle (s32)} with dx = to->x - from->x, dz = to->z - from->z,
// dist = sqrt(dx*dx + dz*dz) and angle = func_80004228(dx, dz) in angle units (truncated, not
// wrapped); copies it to out when out is not null, and returns dist. Every input is read before
// out is written.
f32 func_8013F880(const Vec3 *from, const Vec3 *to, void *out) {
    struct { f32 dx, dist, dz; s32 angle; } rec;
    f32 dx = to->x - from->x;
    rec.dx = dx;
    f32 dz = to->z - from->z;
    rec.dz = dz;
    rec.dist = sqrtf_n64(dx * dx + dz * dz);
    f32 r = func_80004228(dx, dz);
    rec.angle = (s32)((f64)r * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);
    return rec.dist;
}

// N64 0x8013F930: the angle (12-bit units, truncated, not wrapped) of the ground-plane line from
// `from` to `to`: func_80004228(to->x - from->x, to->z - from->z). The original also takes the
// length (sqrtf) and throws it away; the call is kept.
s32 func_8013F930(const Vec3 *from, const Vec3 *to) {
    f32 dx = to->x - from->x;
    f32 dz = to->z - from->z;
    (void)sqrtf_n64(dx * dx + dz * dz);  // stored to the stack only; unused
    f32 r = func_80004228(dx, dz);
    return (s32)((f64)r * 651.8986469044033);
}

// N64 0x8013F9B4: as func_8013F880 but in the x-y (vertical) plane. Builds
// {dx (f32), dy (f32), dist (f32), angle (s32)} with dx = to->x - from->x, dy = to->y - from->y,
// dist = sqrt(dx*dx + dy*dy), angle = func_80004228(dx, dy) in angle units; copies it to out when
// out is not null, and returns dist. Note the record order differs from func_8013F880's (dist is
// the third word here).
f32 func_8013F9B4(const Vec3 *from, const Vec3 *to, void *out) {
    struct { f32 dx, dy, dist; s32 angle; } rec;
    f32 dx = to->x - from->x;
    rec.dx = dx;
    f32 dy = to->y - from->y;
    rec.dy = dy;
    rec.dist = sqrtf_n64(dx * dx + dy * dy);
    f32 r = func_80004228(dx, dy);
    rec.angle = (s32)((f64)r * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);
    return rec.dist;
}

// N64 0x8013FA64: as func_8013F880 but in the y-z (vertical) plane. Builds
// {dist (f32), dy (f32), dz (f32), angle (s32)} with dz = to->z - from->z, dy = to->y - from->y,
// dist = sqrt(dy*dy + dz*dz), angle = func_80004228(dy, dz) in angle units; copies it to out when
// out is not null, and returns dist. Every input is read before out is written, so out may be
// from or to.
f32 func_8013FA64(const Vec3 *from, const Vec3 *to, void *out) {
    struct { f32 dist, dy, dz; s32 angle; } rec;
    f32 dz = to->z - from->z;
    rec.dz = dz;
    f32 dy = to->y - from->y;
    rec.dy = dy;
    rec.dist = sqrtf_n64(dy * dy + dz * dz);  // the asm adds dy*dy + dz*dz in that order
    f32 r = func_80004228(dy, dz);
    rec.angle = (s32)((f64)r * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);
    return rec.dist;
}

// N64 0x8013FB14: whether b is within radius of a on the ground plane. Builds the same record as
// func_8013F880 ({dx, dist, dz, angle (s32)}, from a to b), copies it to out when out is not null,
// and returns 1 if dist <= radius, else 0 (0 for a NaN). radius arrives in a2 (an integer register,
// as o32 passes a float after two pointers).
s32 func_8013FB14(const Vec3 *a, const Vec3 *b, f32 radius, Vec4 *out) {
    struct { f32 dx, dist, dz; s32 angle; } rec;
    f32 dx = b->x - a->x;
    rec.dx = dx;
    f32 dz = b->z - a->z;
    rec.dz = dz;
    rec.dist = sqrtf_n64(dx * dx + dz * dz);
    f32 r = func_80004228(dx, dz);
    rec.angle = (s32)((f64)r * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);  // out->w receives the angle's integer bits
    return rec.dist <= radius ? 1 : 0;
}

// N64 0x8013FBE8: as func_8013FB14 but in the x-y (vertical) plane: builds func_8013F9B4's record
// ({dx, dy, dist, angle (s32)}, from a to b), copies it to out when out is not null, and returns 1
// if dist <= radius, else 0 (0 for a NaN).
s32 func_8013FBE8(const Vec3 *a, const Vec3 *b, f32 radius, Vec4 *out) {
    struct { f32 dx, dy, dist; s32 angle; } rec;
    f32 dx = b->x - a->x;
    rec.dx = dx;
    f32 dy = b->y - a->y;
    rec.dy = dy;
    rec.dist = sqrtf_n64(dx * dx + dy * dy);
    f32 r = func_80004228(dx, dy);
    rec.angle = (s32)((f64)r * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);  // out->w receives the angle's integer bits
    return rec.dist <= radius ? 1 : 0;
}

// A planar segment between two points as the original builds it on the stack (16 bytes): the x / z
// difference, the xz length and the xz angle (4096 to the turn). Has no address of its own: the
// original inlines the computation (once in func_8013FCBC, eight times in func_801400F8).
struct XzSeg {
    f32 dx;
    f32 dist;
    f32 dz;
    s32 angle;
};

// No address of its own (inlined): from (bx, bz) to (ax, az): dx = ax - bx, dz = az - bz, the length
// by sqrtf, the angle by func_80004228 (atan2-like, radians) times 4096 / 2pi, truncated.
static void xz_seg(f32 ax, f32 az, f32 bx, f32 bz, XzSeg *out) {
    f32 dx = ax - bx;
    f32 dz = az - bz;
    out->dx = dx;
    out->dz = dz;
    out->dist = sqrtf_n64(dx * dx + dz * dz);
    out->angle = (s32)((f64)func_80004228(dx, dz) * 651.8986469044033);
}

// No address of its own (inlined angle difference): a difference of two angles brought into
// -2048..2048 (more than 2048 either way: 4096 off).
static s32 xz_angle_wrap(s32 d) {
    s32 a = d < 0 ? -d : d;
    if (!(a < 2049))
        d = d >= 0 ? d - 4096 : d + 4096;
    return d;
}

// No address of its own (inlined): an angle cut to 12 bits and sign-extended (bit 0x800).
static s32 xz_angle_sext12(s32 v) {
    s32 r = v & 0xFFF;
    if (v & 0x800)
        r |= -4096;
    return r;
}

// N64 0x8013FCBC: how two wrestlers face each other, as bits: 1 when a's facing is within a quarter
// turn (1024) of the direction from a to b (the joint at +0xC8, point_120), else 2; 4 when b's facing
// is within a quarter turn of the opposite direction (b toward a), else 8.
u32 func_8013FCBC(Wrestler *a, Wrestler *b) {
    XzSeg s;
    xz_seg(b->point_120.x, b->point_120.z, a->point_120.x, a->point_120.z, &s);
    u32 r = 0;
    s32 d = xz_angle_wrap(a->facing - s.angle);
    if ((d < 0 ? -d : d) < 1025)
        r |= 1;  // a faces b
    else
        r |= 2;
    s32 back = xz_angle_sext12(s.angle + 2048);  // the direction from b to a
    d = xz_angle_wrap(b->facing - back);
    if ((d < 0 ? -d : d) < 1025)
        r |= 4;  // b faces a
    else
        r |= 8;
    return r & 0xFFFF;
}

// N64 0x801400F8: the body of a lying wrestler for collision: an ellipse 36 wide (rx) and a quarter of
// the longest pair of xz joint segments long (rz, at least 29.7), along the mean angle of that pair,
// centred rz along that angle from the midpoint of two joints (8 and 15, or 9 and 17 when one of the
// later pairs wins). Joints are the 16-byte points at +0xB8 + 16 * n (x at +0, z at +8). The third
// argument is not read (the register is overwritten before any use).
void func_801400F8(Wrestler *w, Body *out, s32 a2) {
    (void)a2;
    // ? joint n's x / z at +0xB8 + 16 * n / +0xC0 + 16 * n (joint 1 is point_120)
#define VP_JX(n) wf<f32>(w, 0xB8u + 16u * (u32)(n))
#define VP_JZ(n) wf<f32>(w, 0xC0u + 16u * (u32)(n))
    XzSeg r[8];
    xz_seg(VP_JX(5), VP_JZ(5), VP_JX(15), VP_JZ(15), &r[0]);
    xz_seg(VP_JX(5), VP_JZ(5), VP_JX(8), VP_JZ(8), &r[1]);
    xz_seg(VP_JX(1), VP_JZ(1), VP_JX(15), VP_JZ(15), &r[2]);
    xz_seg(VP_JX(1), VP_JZ(1), VP_JX(8), VP_JZ(8), &r[3]);
    xz_seg(VP_JX(15), VP_JZ(15), VP_JX(17), VP_JZ(17), &r[4]);
    xz_seg(VP_JX(8), VP_JZ(8), VP_JX(9), VP_JZ(9), &r[5]);
    xz_seg(VP_JX(5), VP_JZ(5), VP_JX(17), VP_JZ(17), &r[6]);
    xz_seg(VP_JX(5), VP_JZ(5), VP_JX(9), VP_JZ(9), &r[7]);
    XzSeg s1, s0;  // the chosen pair (sp+0x90 / sp+0xA0)
    s32 j_far = 15;
    s32 j_near = 8;
    if (r[2].dist + r[3].dist < r[0].dist + r[1].dist) {
        s1 = r[0];
        s0 = r[1];
    } else {
        s1 = r[2];
        s0 = r[3];
    }
    if (s1.dist + s0.dist < r[4].dist + r[5].dist) {
        s1 = r[4];
        s0 = r[5];
        j_far = 17;
        j_near = 9;
    }
    if (s1.dist + s0.dist < r[6].dist + r[7].dist) {
        s1 = r[6];
        s0 = r[7];
        j_far = 17;
        j_near = 9;
    }
    s32 d = xz_angle_wrap(s1.angle - s0.angle);
    out->angle = xz_angle_sext12(d / 2 + s0.angle);
    out->rx = 36.0f;
    out->rz = (f32)((f64)(s1.dist + s0.dist) * 0.25);
    out->ry = 0.0f;  // stored as the integer word 0
    if ((f64)out->rz < 29.7)
        out->rz = 29.7f;
    f32 jn_x = VP_JX(j_near), jf_x = VP_JX(j_far);
    f32 mid_x = (f32)((f64)(jn_x - jf_x) * 0.5 + (f64)jf_x);
    f32 jn_z = VP_JZ(j_near), jf_z = VP_JZ(j_far);
    f32 mid_z = (f32)((f64)(jn_z - jf_z) * 0.5 + (f64)jf_z);
#undef VP_JX
#undef VP_JZ
    // The offset (0, 0, rz) turned by the angle (an inlined point-at-offset).
    f32 off_x = 0.0f;  // stored as the integer word 0 and read back as f32
    f32 off_z = out->rz;
    f32 ang = (f32)((f64)out->angle * 0.0015339807878856412);
    f32 c = cosf_n64(ang);
    f32 s = sinf_n64(ang);
    out->center.x = mid_x + (off_x * c + off_z * s);
    out->center.y = 0.0f;  // stored as the integer word 0
    out->center.z = mid_z + (off_z * c - off_x * s);
}

// N64 0x80140CF8: plays an animation from its start even when it is the current one: anim_id = -1,
// then wrestler_set_anim.
void func_80140CF8(Wrestler *w, s32 anim, s32 mode) {
    w->anim_id = -1;
    wrestler_set_anim(w, anim, mode);
}

// N64 0x8014158C: at the end of an animation: if the current animation is in the zero-ended s16 list
// at 0x80154300, flags88 |= 0x01 (run again) and nothing else; otherwise the end bookkeeping
// (end_pose, the turn, pose_is_lying, anim_end_height, as anim_end_apply but inlined here) and, lying
// (end pose 18-47, pose_is_lying again, inlined), that pose's lying animation from the s16 table at
// 0x801542D8 at mode 1.
void func_8014158C(Wrestler *w) {
    s32 found = 0;
    for (u32 p = 0x80154300;; p += 2) {
        s16 id = mem_s16(p);
        if (id == 0)
            break;
        if (w->anim_id == id) {
            found = 1;
            break;
        }
    }
    if (found) {
        w->flags88 |= 0x01;
        return;
    }
    // inlined anim_end_apply (0x8014133C): end pose, facing += the turn word at anim_player +0
    w->end_pose = w->anim_player[7];
    u32 turn = (u32)w->anim_player[0] << 24 | (u32)w->anim_player[1] << 16 |
               (u32)w->anim_player[2] << 8 | w->anim_player[3];
    w->facing = angle_add(w->facing, (s32)turn);
    pose_is_lying(w);
    anim_end_height(w);
    // inlined pose_is_lying (0x801414A0) again, its result used
    if (pose_is_lying(w))
        wrestler_set_anim(w, mem_s16(0x801542D8 + 2u * (u32)w->anim_player[7]), 1);
}

// N64 0x80141C90: the standing idle animation for anim_pick kinds 1 and 7. The stance v comes from the
// trait word (attrs + 0x30): 0, or by the highest of bits 0x10-0x200 set, 1-6. Kind 7: 6800 + v (6800
// "idle standing", 6801 martial artist stance, 6802 boxer stance). Kind 1: holding a weapon (flags_ef
// 0x01) 7780 / 7785 by flags_ef 0x02; else the weakest region's idle (6809 + region) when its condition
// is under 15; else by the xz distance to the opponent: under 340 6800 + v, over 360 6807, between the
// two 6807 only if it is already playing.
s32 func_80141C90(Wrestler *w, Wrestler *opp, s32 kind) {
    u32 traits = mem_u32(w->attrs + 0x30);
    s32 v = 0;
    if (traits & 0x3F8) {
        // The original ands its saved register with 0 when bit 0x08 is set and leaves it as it was
        // otherwise; with 0x08 clear one of the bits below is set and overwrites it, so it is 0 here.
        if (traits & 0x10)
            v = 1;
        if (traits & 0x20)
            v = 2;
        if (traits & 0x40)
            v = 3;
        if (traits & 0x80)
            v = 4;
        if (traits & 0x100)
            v = 5;
        if (traits & 0x200)
            v = 6;
    }
    if (kind == 1) {
        u8 f = w->flags_ef;
        if (f & 1)  // holding a weapon
            return (f & 2) ? 7785 : 7780;
        if ((f64)wrestler_region_condition(w, (s8)w->weakest_region) < 15.0)
            return (s8)w->weakest_region + 6809;
        f64 dist = (f64)func_8013F880(&w->point_120, &opp->point_120, nullptr);
        if (dist < 340.0)
            return v + 6800;
        if (360.0 < dist)
            return 6807;
        if (w->anim_id != 6807)
            return v + 6800;
        return 6807;
    }
    if (kind == 7)
        return v + 6800;
    // ? any other kind returns the caller's a3 register untouched; the only caller (anim_pick) passes
    // 1 or 7 only.
    VP_UNPORTED("kind other than 1 / 7: the original returns its caller's a3");
}

// N64 0x80141E2C: clears the words at 0x80174EF4 and 0x8016BE58.
void func_80141E2C() {
    mem_w32(0x80174EF4, 0);  // ? a flag word (func_80142BCC reads its bit 17)
    mem_w32(0x8016BE58, 0);  // ?
}

// N64 0x80142BCC: bit 17 of the word at 0x80174EF4 (cleared by func_80141E2C).
s32 func_80142BCC() {
    return (s32)((mem_u32(0x80174EF4) >> 17) & 1);
}

// N64 0x80142C74: moves the wrestler by d: the position, joints 1-19 (+0xB8 + 16 * n) and the 19
// matching points of the array the word at +0x248 points to (x, then z, then y, each).
void func_80142C74(Wrestler *w, const Vec3 *d) {
    w->pos.x = w->pos.x + d->x;
    w->pos.z = w->pos.z + d->z;
    w->pos.y = w->pos.y + d->y;
    for (s32 i = 1; i < 20; i++) {
        u32 j = 0xB8u + 16u * (u32)i;
        wf<f32>(w, j) = wf<f32>(w, j) + d->x;
        wf<f32>(w, j + 8) = wf<f32>(w, j + 8) + d->z;
        wf<f32>(w, j + 4) = wf<f32>(w, j + 4) + d->y;
        // the pointer at +0x248 is read again for each of the three
        u32 p = wf<u32>(w, 0x248) + 16u * (u32)i;
        mem_wf32(p, mem_f32(p) + d->x);
        p = wf<u32>(w, 0x248) + 16u * (u32)i;
        mem_wf32(p + 8, mem_f32(p + 8) + d->z);
        p = wf<u32>(w, 0x248) + 16u * (u32)i;
        mem_wf32(p + 4, mem_f32(p + 4) + d->y);
    }
}

// N64 0x80142F20: the xz angle from the wrestler (point_120) to point `dir` of the (x, z) f32 table at
// 0x80153BF0 (8 bytes a point; the first is (230, 230), so ? the ring corners).
s32 func_80142F20(Wrestler *w, s32 dir) {
    u32 e = 0x80153BF0 + ((u32)dir << 3);  // not range-checked
    f32 tx = mem_f32(e);
    f32 tz = mem_f32(e + 4);
    return vec_xz_angle(tx - w->point_120.x, tz - w->point_120.z);
}

// N64 0x801476EC: starts the ground grapple move: the move from the s16 table at 0x801544F0, indexed
// by ground_side 0x01 (+8 bytes), the opponent lying slouched (flags5c 0x400: +4) and ground_side 0x02
// (+2), from the opponent's slot when ground_side 0x10 is set, else the wrestler's own. With
// ground_side 0x08 or the opponent's state_flags 0x10, the opponent starts the next move (move_num + 1)
// from its own slot and the answer is 1; else 0.
s32 func_801476EC(Wrestler *w, Wrestler *o) {
    u8 gs = w->ground_side;
    u32 t = 0x801544F0;
    if (gs & 0x01)
        t += 8;
    if (o->flags5c & 0x400)
        t += 4;
    if (gs & 0x02)
        t += 2;
    s32 from = (gs & 0x10) ? o->slot : w->slot;
    wrestler_start_move(w, from, mem_s16(t));
    if ((w->ground_side & 0x08) || (o->state_flags & 0x10)) {
        wrestler_start_move(o, o->slot, w->move_num + 1);
        return 1;
    }
    return 0;
}

// N64 0x801487D8: counts frames while idle_flags 0x01 is set (+0x308); past the limit for the
// setting byte 0x800B62CA (s16 table 0x80154504) sets idle_flags 0x02. Bit 0x01 clear: clears 0x02
// and the count.
// No Mercy: idle_timer (0x80137F24). No difference found beyond the numbers (count at +0x308, table
// 0x80154504 by the byte 0x800B62CA; No Mercy 0x8014DCA4 by 0x800BD929).
void func_801487D8(Wrestler *w) {
    if (!(w->idle_flags & 1)) {
        w->idle_flags &= 0xFD;
        wf<s32>(w, 0x308) = 0;  // the idle count (No Mercy's idle_count)
        return;
    }
    wf<s32>(w, 0x308)++;
    // ? 0x800B62CA: a signed byte picking the limit (No Mercy reads 0x800BD929 here)
    if (mem_s16(0x80154504 + 2u * (u32)(s32)mem_s8(0x800B62CA)) < wf<s32>(w, 0x308))
        w->idle_flags |= 0x02;
}

// N64 0x80148DB8: the two wrestlers' point_120 within 100 of each other (the tag's reach): 1 when
// func_8013F880's distance is below 100.0.
// No Mercy: dist_between (0x801384A0). The reach is 100.0 (No Mercy 130.0); the distance comes from
// func_8013F880 with a null third argument (No Mercy's dist_to takes two).
s32 func_80148DB8(Wrestler *a, Wrestler *b) {
    return (f64)func_8013F880(&a->point_120, &b->point_120, nullptr) < 100.0 ? 1 : 0;  // a2 = 0
}

// N64 0x80148E00: the tag: the legal man (a's flags_e9 0x08) goes to 0x96 (tagging out), the other
// to 0x95 (taking the tag); both flags5c 0x01, b's flags88 0x02; `corner` starts both at step 2.
// No Mercy: tag_exchange (0x801384E4). No difference found beyond the numbers: legal man flags_e9
// 0x08 (No Mercy 0x10), the 0x01 bit is in flags5c (No Mercy flags80), states 150 / 149.
void func_80148E00(Wrestler *w, Wrestler *p, s32 corner) {
    wrestler_set_state(w, (w->flags_e9 & 8) ? 150 : 149);  // 0x96 tag out : 0x95 tag received
    w->flags5c |= 1;
    wrestler_set_state(p, (w->flags_e9 & 8) ? 149 : 150);  // tested on w again, as the original
    p->flags5c |= 1;
    p->flags88 |= 2;
    if (corner) {
        w->state_step = 2;
        p->state_step = 2;
    }
}

// N64 0x8014967C: the legal man re-targets while his partner is in a move: the partner's opponent's
// partner when the partner is the attacker (states 71, 75, 77, 136, 138), the partner's opponent
// when he is the defender (72, 76, 78, 137, 139). Nothing for a wrestler who is his own partner.
// No Mercy: partner_in_move (0x80138D40). No difference found beyond the state numbers (No Mercy
// 0x44 / 0x48 / 0x4A / 0x7F / 0x81 and 0x45 / 0x49 / 0x4B / 0x80 / 0x82).
void func_8014967C(Wrestler *w) {
    if ((s32)w->slot == w->partner)
        return;
    // the original does not check the partner slot
    if ((u32)w->partner >= 4)
        VP_UNPORTED("func_8014967C: partner slot out of range");
    const Wrestler *pw = &g_wrestlers[w->partner];
    s16 d = (s16)((u16)pw->state - 71);  // lhu, -71, sign-extended; then an unsigned < 69 (jump table 0x80157F00)
    if ((u32)(s32)d >= 69)
        return;
    switch (d) {
    case 0:   // 71 0x47 pin attacker
    case 4:   // 75 0x4B hold (attacker)
    case 6:   // 77 0x4D
    case 65:  // 136 0x88 rear lift (attacker)
    case 67:  // 138 0x8A carry (attacker)
    {
        s32 o = pw->opponent;
        // the original does not check the partner's opponent slot
        if ((u32)o >= 4)
            VP_UNPORTED("func_8014967C: partner's opponent slot out of range");
        w->opponent = g_wrestlers[o].partner;
        return;
    }
    case 1:   // 72 0x48 pin defender
    case 5:   // 76 0x4C held
    case 7:   // 78 0x4E
    case 66:  // 137 0x89
    case 68:  // 139 0x8B carried
        w->opponent = pw->opponent;
        return;
    default:
        return;
    }
}

// N64 0x8014D03C: unpacks a wrestler's move set for `slot` from the packed data at `data`: clears the
// slot's 548 moves (animation 0x800906B0, record index 0x8009C4A0, 1096 bytes a slot; the 32-byte
// move records 0x800A4AC0, 17536 a slot; the follow-up index 0x800A1BA0, 548 a slot), reads the move
// records (file 631) and the animation -> record index (file 633) into heap buffers, then: each
// move-list entry's animation from the packed bits (list 0x8003D924 / 928 / 92C by attrs +48 bits 2 /
// 4; widths 0x8003D930, id lists 0x8003EA8C), with the entry's three flag bits setting record +10 /
// +9 to 3 (or clearing them) and +28 bit 0x8000; the fixed moves (0x80154540; past the 17th entry
// only with attrs +48 bit 4); moves that follow others (0x801545B8); with attrs +48 bit 4 moves 73-80
// all take move 73's; for moves with record flags 0x1E00 a follow-up at 292 + k (at most 256); then
// the attrs' move bits (+56 from 0x801546A8, +52 from 0x80154720 and moves 235 / 265 / 266). Frees
// the buffers.
// No Mercy: moveset_unpack (0x8013CBAC). Records are 32 bytes with the flags at +28 (No Mercy 36,
// +32), cleared as +0..+26 and +28..+31 (+27 left alone); the records and the animation -> record
// index are read from files 631 / 633 into heap buffers and freed at the end (No Mercy reads them in
// RAM, 0x8016B344 / 0x80162A90); three move lists picked by attrs +48 bits 2 then 4 (No Mercy two by
// attrs +52 bit 2); the entry's flag bits 1 / 2 set record +10 / +9 to 3 when they are 0 and clear
// them otherwise (No Mercy has no such step); the fixed-move table is cut after 17 entries without
// attrs +48 bit 4 (No Mercy takes all); the moves 73-80 copy with attrs +48 bit 4 is new; the attrs'
// move bits go to +56 (u16) / +52 (No Mercy +60 / +56).
void func_8014D03C(s32 slot, u32 data, u32 attrs) {
    const u32 anims = 0x800906B0u + 1096u * (u32)slot;    // s16 animation per move
    const u32 recidx = 0x8009C4A0u + 1096u * (u32)slot;   // s16 record index per move
    const u32 sets = 0x800A4AC0u + 17536u * (u32)slot;    // 32-byte move records
    const u32 next = 0x800A1BA0u + 548u * (u32)slot;      // u8 follow-up index per move
    for (s32 i = 0; i < 548; i++) {
        u32 m = sets + 32u * (u32)i;
        mem_w16(m + 0, 0);
        mem_w16(m + 2, 0);
        mem_w16(m + 4, 0);
        for (u32 k = 6; k <= 26; k++)
            mem_w8(m + k, 0);  // +27 is not cleared
        mem_w32(m + 28, 0);
        mem_w8(next + (u32)i, 0);
        mem_w16(anims + 2u * (u32)i, 0);
        mem_w16(recidx + 2u * (u32)i, 0);
    }
    u32 info_a[4];  // file_read's info record (sp+16)
    u32 info_b[4];  // (sp+32)
    const u32 records = heap_alloc(0x11FE0);  // 73696 bytes: the 32-byte move records
    file_read(info_a, 631, records);
    const u32 index = heap_alloc(32322);  // s16 record index by animation
    file_read(info_b, 633, index);

    // No address of its own: the store / look-up / 32-byte copy the original repeats inline.
    auto assign = [&](s32 dest, s32 anim) {
        mem_w16(anims + 2u * (u32)dest, (u16)anim);
        s32 rec = mem_s16(index + 2u * (u32)anim);
        mem_w16(recidx + 2u * (u32)dest, (u16)rec);
        u32 from = records + 32u * (u32)rec;
        u32 to = sets + 32u * (u32)dest;
        for (u32 k = 0; k < 32; k += 4)
            mem_w32(to + k, mem_u32(from + k));
    };

    const u32 sel = mem_u32(attrs + 48);  // read once for both tests
    u32 e = mem_u32(0x8003D924);
    if (sel & 2)
        e = mem_u32(0x8003D928);
    if (sel & 4)
        e = mem_u32(0x8003D92C);
    bits_read(0, 0, 0);
    while (mem_s16(e) != -1) {
        s32 width = 0;
        for (s32 k = 0; k < 4; k++) {
            s32 wd = mem_s16(0x8003D930 + 2u * (u32)(s32)mem_s16(e + 2 + 2u * (u32)k));
            if (width < wd)
                width = wd;
        }
        unsigned long long v = bits_read(data, width + 5, 1);
        unsigned long long mask = 0;  // `width` ones, built a bit at a time
        for (s32 k = 0; k < width; k++)
            mask = (mask << 1) | 1;
        u32 pick = (u32)(v >> (width & 63)) & 3;
        s32 list = mem_s16(e + 2 + 2u * pick);
        u32 f = (u32)(v >> ((width + 2) & 63)) & 7;  // the entry's three flag bits
        s32 anim = mem_s16(mem_u32(0x8003EA8C + 4u * (u32)list) + 2u * ((u32)v & (u32)mask));  // low words
        assign(mem_s16(e), anim);
        u32 m = sets + 32u * (u32)(s32)mem_s16(e);
        if (f & 1) {
            if (mem_s8(m + 10) == 0)
                mem_w8(m + 10, 3);
        } else {
            mem_w8(m + 10, 0);
        }
        if (f & 2) {
            if (mem_s8(m + 9) == 0)
                mem_w8(m + 9, 3);
        } else {
            mem_w8(m + 9, 0);
        }
        if (f & 4)
            mem_w32(m + 28, mem_u32(m + 28) | 0x8000);
        e += 10;
    }
    // The fixed moves: {s16 move, s16 list, s16 index}; the first 17 always, the rest with attrs +48 bit 4
    // (attrs +48 re-read per entry).
    for (u32 t = 0x80154540; mem_s16(t) != -1; t += 6) {
        if (((mem_u32(attrs + 48) >> 2) & 1) | ((s32)t < (s32)0x801545A6u))
            assign(mem_s16(t), mem_s16(mem_u32(0x8003EA8C + 4u * (u32)(s32)mem_s16(t + 2)) +
                                       2u * (u32)(s32)mem_s16(t + 4)));
    }
    // Moves that follow others: {s16 from, s16 to, s16 step}; to > 0: one move; else -to + 1 moves after
    // `from`, each `step` on (the asm tests after the body, so to == 0 still assigns one).
    for (u32 t = 0x801545B8; mem_s16(t) != -1; t += 6) {
        s32 to = mem_s16(t + 2);
        if (to > 0) {
            assign(to, mem_s16(anims + 2u * (u32)(s32)mem_s16(t)) + mem_s16(t + 4));
        } else {
            s32 i = to;
            s32 d = mem_s16(t);
            s32 a = mem_s16(anims + 2u * (u32)d);
            do {
                d++;
                a += mem_s16(t + 4);  // kept as s32 between moves, as the original
                assign(d, a);
            } while (++i < 0);
        }
    }
    if (mem_u32(attrs + 48) & 4) {
        // moves 73-80 all take move 73's animation and record (read once)
        s32 a = mem_s16(anims + 2u * 73);
        s32 rec = mem_s16(index + 2u * (u32)a);
        for (s32 i = 73; i < 81; i++) {
            mem_w16(anims + 2u * (u32)i, (u16)a);
            mem_w16(recidx + 2u * (u32)i, (u16)rec);
            u32 from = records + 32u * (u32)rec;
            u32 to = sets + 32u * (u32)i;
            for (u32 k = 0; k < 32; k += 4)
                mem_w32(to + k, mem_u32(from + k));
        }
    }
    s32 k = 0;
    for (s32 i = 0; i < 292; i++) {
        if (!(mem_u32(sets + 32u * (u32)i + 28) & 0x1E00))
            continue;
        mem_w8(next + (u32)i, (u8)k);
        assign(292 + k, mem_s16(anims + 2u * (u32)i) + 1);
        k++;
        if (k >= 256)
            break;
    }
    // {s16 move, pad, u32 bits}: a move that has an animation sets the bits
    for (u32 t = 0x801546A8; mem_s16(t) != -1; t += 8)
        if (mem_s16(anims + 2u * (u32)(s32)mem_s16(t)) != 0)
            mem_w16(attrs + 56, (u16)(mem_u16(attrs + 56) | mem_u32(t + 4)));  // lhu / or / sh: the low 16 bits
    for (u32 t = 0x80154720; mem_s16(t) != -1; t += 8)
        if (mem_s16(anims + 2u * (u32)(s32)mem_s16(t)) != 0)
            mem_w32(attrs + 52, mem_u32(attrs + 52) | mem_u32(t + 4));
    if (mem_u32(sets + 32u * 235 + 28) & 8)
        mem_w32(attrs + 52, mem_u32(attrs + 52) | 1);
    if (mem_u32(sets + 32u * 265 + 28) & 0x20)
        mem_w32(attrs + 52, mem_u32(attrs + 52) | 4);
    if (mem_u32(sets + 32u * 266 + 28) & 0x20)
        mem_w32(attrs + 52, mem_u32(attrs + 52) | 8);
    heap_free(index);
    heap_free(records);
}

// N64 0x8014DF78: on the apron (flags5c 0x10), walking along it into the next corner (state 0x02):
// mode 1 with the d-pad `dpad` held along the apron (side_input_check 1 or 2), also in the buttons,
// and may_act_b, for 9 frames (+0x300). The corner is the ring zone (one back, mod 4, for side 1,
// which sets flags8a 0x04). Mode 0, or any failed test, clears the count and gives 0; any other mode
// gives 0 and leaves the count.
// No Mercy: input_apron_dpad (0x8013D8BC). Takes the d-pad and a mode (No Mercy reads dpad_held and
// has no mode): mode 0 only clears the count, a mode other than 0 / 1 returns 0 without clearing it;
// the test against the buttons uses the full `dpad` word; the search for a wrestler already walking
// to that corner (state 2, same dir) is made but its result is not used (No Mercy returns 0 then);
// the count is not cleared when the walk starts (No Mercy clears it).
s32 func_8014DF78(WrestlerCtx *ctx, u32 dpad, s32 mode) {
    if (mode != 0) {
        if (mode != 1)
            return 0;
        Wrestler *w = ctx->self;
        if (w->flags5c & 0x10) {  // on the apron
            s32 along = side_input_check(w, (u16)dpad);
            if (along && (ctx->buttons & dpad) && may_act_b(ctx->self, (u16)dpad)) {
                if (++wf<s32>(ctx->self, 0x300) < 9)  // the hold count (No Mercy's apron_hold)
                    return 0;
                s32 corner = ctx->self->ring_zone;
                if (along == mode)  // mode is 1 here
                    corner = (corner - 1) & 3;
                // ? the original looks for a wrestler (roster +0x18 not -1) walking to this corner
                // (state 2, dir == corner) but goes on the same way whether it finds one or not.
                for (s32 i = 0; i < 4; i++) {
                    const Wrestler *o = &g_wrestlers[i];
                    if (wf<s16>((Wrestler *)o, 0x18) == -1)
                        continue;
                    if (o->state != 2)
                        continue;
                    if (o->dir == corner)
                        break;
                }
                ctx->self->flags8a &= 0xFFFB;
                if (along == 1)
                    ctx->self->flags8a |= 4;
                ctx->self->dir = (s16)corner;
                wrestler_set_state_now(ctx->self, 2);  // apron corner walk
                return 1;
            }
        }
    }
    wf<s32>(ctx->self, 0x300) = 0;
    return 0;
}

// N64 0x8014E198: C-up with the d-pad `dpad` toward the ropes / ring. In the ring: the d-pad's
// direction allowed (0x80153C8E by dpad_dir8) takes dir from it (dpad_to_side), then the tag
// (tag_try_partner) or out (119). On the apron: dir = the ring zone; the zone's way in (0x80153C58)
// in a tag match tries the tag, then the illegal man is sent back (illegal_man_leave) or the legal man
// re-targets (func_8014967C); then one who may (illegal_check) climbs in (120); the zone's way out
// (0x80153C50) with func_80133A34 gets down (119, dir from func_800F9CA4). On the floor (flags5c 0x20):
// dir = the ring zone; the way in climbs onto the apron (120) for one who may. At the 0x40 place: the
// d-pad 0x400 with dpad bit 0x01 sets dir 2, then the same tag / illegal-man steps as the apron and
// 120.
// No Mercy: input_c_up (0x8013DA8C) has this place in the input order but is built on zone_info
// walls; this one goes by flags5c and the zone tables, and is not a line-by-line counterpart.
s32 func_8014E198(WrestlerCtx *ctx, u32 dpad) {
    if ((ctx->self->flags5c & 8) && (ctx->pressed & 8)) {  // in the ring, C-up
        u32 held = ctx->buttons & dpad;
        if (mem_u16(0x80153C8E + 2u * (u32)dpad_dir8((u16)dpad)) & held) {
            ctx->self->dir = (s16)dpad_to_side((u16)held);
            if (tag_try_partner(ctx))
                return 1;
            wrestler_set_state_now(ctx->self, 119);  // 0x77 (states.toml climb_onto; used as the way out here)
            return 1;
        }
    }
    if (ctx->self->flags5c & 0x10) {  // on the apron
        ctx->self->dir = (s16)ring_zone_of(&ctx->self->point_120);
        if (ctx->pressed & 8) {
            if (mem_u16(0x80153C58 + 2u * (u32)(s32)ctx->self->dir) & ctx->buttons & dpad) {  // the way in
                if (g_match_type & 0x200) {  // tag match
                    if (tag_try_partner(ctx))
                        return 1;
                    if (!illegal_check(ctx->self)) {
                        if (illegal_man_leave(ctx->self))
                            return 1;
                    } else {
                        func_8014967C(ctx->self);  // No Mercy's partner_in_move
                    }
                }
                if (illegal_check(ctx->self)) {
                    wrestler_set_state_now(ctx->self, 120);  // 0x78 climbing in
                    return 1;
                }
            }
            if (mem_u16(0x80153C50 + 2u * (u32)(s32)ctx->self->dir) & ctx->buttons & dpad) {  // the way out
                if (func_80133A34(ctx->self)) {
                    ctx->self->dir = (s16)func_800F9CA4(ctx->self, (u16)dpad);
                    wrestler_set_state_now(ctx->self, 119);  // 0x77 down off the apron
                    return 1;
                }
            }
        }
    }
    if ((ctx->self->flags5c & 0x20) && (ctx->pressed & 8)) {  // on the floor, C-up
        ctx->self->dir = (s16)ring_zone_of(&ctx->self->point_120);
        if (mem_u16(0x80153C58 + 2u * (u32)(s32)ctx->self->dir) & ctx->buttons & dpad) {
            if (illegal_check(ctx->self)) {
                wrestler_set_state_now(ctx->self, 120);  // 0x78 climbing in
                return 1;
            }
        }
    }
    if (!(ctx->self->flags5c & 0x40))  // ? the 0x40 place
        return 0;
    if (!(ctx->pressed & 8))
        return 0;
    if (!(ctx->buttons & dpad & 0x400))
        return 0;
    if (!(dpad & 1))  // ? dpad bit 0x01
        return 0;
    ctx->self->dir = 2;
    if (g_match_type & 0x200) {  // tag match
        if (tag_try_partner(ctx))
            return 1;
        if (!illegal_check(ctx->self)) {
            if (illegal_man_leave(ctx->self))
                return 1;
        } else {
            func_8014967C(ctx->self);
        }
    }
    if (!illegal_check(ctx->self))
        return 0;
    wrestler_set_state_now(ctx->self, 120);  // 0x78
    return 1;
}

// N64 0x8014E4A0: on the apron (flags5c 0x10) with the byte 0x800B5D14 equal to 4, at ring zone 0 and
// |x| below 160: flags8a 0x04 for x below 0 (cleared otherwise), into state 0xAB; 1 when it does.
s32 func_8014E4A0(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(w->flags5c & 0x10))
        return 0;
    if (mem_u8(0x800B5D14) != 4)  // ? a byte set outside the match
        return 0;
    if (w->ring_zone != 0)
        return 0;
    if (!((f64)absf(w->pos.x) < 160.0))
        return 0;
    w = ctx->self;
    if ((f64)w->pos.x < 0.0)
        w->flags8a |= 4;
    else
        w->flags8a &= 0xFFFB;
    wrestler_set_state_now(ctx->self, 171);  // 0xAB
    return 1;
}

// N64 0x8014E570: at the 0x40 place (flags5c 0x40) with `mask` in the buttons and mask bit 0x04:
// unless a wrestler (any of the four, roster +0x18 not -1) on the apron at ring zone 0 is beyond x
// 160 (mask 0x100) / below -160 (without), sets flags8a 0x04 by mask 0x100, state 0xAA and
// func_801509CC; 1 when it does.
s32 func_8014E570(WrestlerCtx *ctx, u32 mask) {
    if (!(ctx->self->flags5c & 0x40))
        return 0;
    if (!(ctx->buttons & mask))
        return 0;
    if (!(mask & 4))
        return 0;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (wf<s16>(o, 0x18) == -1)  // no wrestler in the slot
            continue;
        if (!(o->flags5c & 0x10))
            continue;
        if (o->ring_zone != 0)
            continue;
        if (mask & 0x100) {
            if (160.0 < (f64)o->pos.x)
                return 0;
        } else {
            if ((f64)o->pos.x < -160.0)
                return 0;
        }
    }
    if (mask & 0x100)
        ctx->self->flags8a |= 4;
    else
        ctx->self->flags8a &= 0xFFFB;
    wrestler_set_state_now(ctx->self, 170);  // 0xAA
    func_801509CC(ctx->self);
    return 1;
}

// N64 0x8014E784: on the floor (flags5c 0x20), C-up with `mask` holding both bits of 0x108 or of
// 0x202: dir 1 (mask 0x08) or 3, state 0x78 with state_counter 0x01 (onto the apron); 1 when it does.
s32 func_8014E784(WrestlerCtx *ctx, u32 mask) {
    Wrestler *w = ctx->self;
    if (!(w->flags5c & 0x20))
        return 0;
    if (!(ctx->pressed & 8))
        return 0;
    if ((mask & 0x108) != 0x108 && (mask & 0x202) != 0x202)
        return 0;
    w->dir = (mask & 8) ? 1 : 3;
    wrestler_set_state_now(ctx->self, 120);  // 0x78 climbing in
    ctx->self->state_counter |= 1;
    return 1;
}

// N64 0x8014E81C: from standing (state_01_stand's input chain): with self's flags5c 0x40 and the
// opponent's flags5c 0x20, A just pressed (pressed 0x8000) and the held d-pad (buttons & mask) on
// 0x100 or 0x200, self's z under 528 and the held 0x100 / 0x200 bit on the side of the opponent's x
// (0x100 with x > 0, 0x200 with x < 0), and func_80133A34(self) agreeing: dir 1 (0x100) / 3 (else)
// and state 0xAE (the apron-dive handler shared with 0x7E / 0x7F). Returns 1 when it started it.
s32 func_8014E81C(WrestlerCtx *ctx, u32 mask) {
    Wrestler *w = ctx->self;
    if (!(w->flags5c & 0x40))
        return 0;
    Wrestler *o = ctx->rec_a;
    if (!(o->flags5c & 0x20))
        return 0;
    if (!(ctx->pressed & 0x8000))
        return 0;
    u16 b = ctx->buttons;
    if (((b & mask) & 0x300) == 0)
        return 0;
    if (!((f64)w->pos.z < 528.0))
        return 0;
    // the side tests read the held buttons unmasked
    bool toward = false;
    if ((b & 0x100) && 0.0 < (f64)o->pos.x)
        toward = true;
    else if ((b & 0x200) && (f64)o->pos.x < 0.0)
        toward = true;
    if (!toward)
        return 0;
    if (!func_80133A34(ctx->self))
        return 0;
    ctx->self->dir = (ctx->buttons & 0x100) ? 1 : 3;
    wrestler_set_state_now(ctx->self, 174);  // 0xAE (handler shared with the apron dives 0x7E / 0x7F)
    return 1;
}

// N64 0x8014F6C8: buttons 0x02 with both wrestlers' flags5c sharing a bit of 0x68: drops self's
// weapon and starts a paired move on the opponent (func_800F9090), in this order of tests: the
// opponent's flags5c 0x200 without 0x01 and within 100 of its lying body (running_ground_attack_check)
// -> 57 / 58 (0x39 / 0x3A, No Mercy's flip-over pair); the opponent in 53 (0x35, dazed) under 85 away
// -> 153 / 154 (0x99 / 0x9A, the spin of a dazed opponent); the opponent's frame_flags 0x01 without
// 0x02 under 120 away -> 63 / 64 (0x3F / 0x40). Returns 1 when a pair started.
s32 func_8014F6C8(WrestlerCtx *ctx) {
    if (!(ctx->buttons & 2))
        return 0;
    if (((ctx->self->flags5c & ctx->rec_a->flags5c) & 0x68) == 0)
        return 0;
    Wrestler *o = ctx->rec_a;
    // the asm reads +0x5C as one 32-bit word (flags5c, flags88): flags5c 0x200 set, 0x01 clear
    if ((((u32)o->flags5c << 16 | o->flags88) & 0x02010000) == 0x02000000 &&
        running_ground_attack_check(ctx->self, ctx->rec_a, 100.0f, nullptr, 0)) {
        func_801509CC(ctx->self);  // drops the weapon
        func_800F9090(ctx->self, 57, ctx->rec_a, 58);  // 0x39 / 0x3A
        return 1;
    }
    if (ctx->rec_a->state == 53 && (f64)ctx->opp_distance < 85.0) {  // 0x35 dazed
        func_801509CC(ctx->self);
        func_800F9090(ctx->self, 153, ctx->rec_a, 154);  // 0x99 spin_dazed / 0x9A spun
        return 1;
    }
    u8 ff = ctx->rec_a->frame_flags;
    if (!(ff & 1))
        return 0;
    if (ff & 2)
        return 0;
    if (!((f64)ctx->opp_distance < 120.0))
        return 0;
    func_801509CC(ctx->self);
    func_800F9090(ctx->self, 63, ctx->rec_a, 64);  // 0x3F / 0x40
    return 1;
}

// N64 0x8014F8E4: with mask 0x2000 and flags_ee 0x04 set: clears flags_ee 0x04 and sets +0x2A
// (spirit) to 50.
void func_8014F8E4(Wrestler *w, u32 mask) {
    if (!(mask & 0x2000))
        return;
    u8 f = w->flags_ee;
    if (!(f & 4))
        return;
    w->flags_ee = f & 0xFB;
    w->spirit = 50;
}

// N64 0x80150580: resets the four object records (0x8016BF10, 64 bytes each): +0x00 / +0x04 / +0x08
// to -1, the flags (+0x10, s16) and +0x14..+0x2C and +0x0C to 0, in the original's store order.
void func_80150580() {
    for (s32 i = 0; i < 4; i++) {
        u32 o = 0x8016BF10 + 64u * (u32)i;
        mem_w32(o + 0x00, 0xFFFFFFFF);
        mem_w32(o + 0x04, 0xFFFFFFFF);
        mem_w32(o + 0x08, 0xFFFFFFFF);
        mem_w16(o + 0x10, 0);
        mem_w32(o + 0x14, 0);
        mem_w32(o + 0x1C, 0);
        mem_w32(o + 0x18, 0);
        mem_w32(o + 0x20, 0);
        mem_w32(o + 0x28, 0);
        mem_w32(o + 0x24, 0);
        mem_w32(o + 0x2C, 0);
        mem_w32(o + 0x0C, 0);
    }
}

// N64 0x801505D8: gives w a weapon: takes a free object slot (object_free_slot; none -> 0) into
// +0x2FC, sets flags_ef 0x01 (holding) and writes the object's kind (+0x00): with flags 0x04 from the
// table at 0x801547DF indexed by the profile's (attrs) s8 +8 (that must be non-zero, else 0 at once);
// else with the profile's s8 +9 non-zero and chance_check(800) from 0x801547F0 by it; else one of the
// seven at 0x801547E8 (rand_pool_next() % 7). A kind under 5 also sets flags_ef 0x02. The holder
// (+0x08) is w's slot; with flags 0x02 +0x04 is set to the kind too. Returns 1 when it gave one.
s32 func_801505D8(Wrestler *w, s32 flags) {
    if (flags & 4) {
        if (mem_s8(w->attrs + 8) == 0)
            return 0;
    }
    s32 slot = object_free_slot();
    if (slot == -1)
        return 0;
    wf<s32>(w, 0x2FC) = slot;  // the object w holds
    w->flags_ef |= 1;  // holding a weapon
    s32 kind;
    if (flags & 4) {
        kind = mem_s8(0x801547DF + mem_s8(w->attrs + 8));  // ? table read one before 0x801547E0 (index from 1)
    } else if (mem_s8(w->attrs + 9) != 0 && chance_check(800)) {
        kind = mem_s8(0x801547F0 + mem_s8(w->attrs + 9));
    } else {
        s32 r = rand_pool_next();
        kind = mem_s8(0x801547E8 + r % 7);
    }
    u32 o = 0x8016BF10 + ((u32)slot << 6);  // the object records
    mem_w32(o + 0x00, (u32)kind);
    if (kind < 5)
        w->flags_ef |= 2;
    mem_w32(o + 0x08, (u32)(s32)w->slot);  // the holder
    if (flags & 2)
        mem_w32(o + 0x04, mem_u32(o + 0x00));
    return 1;
}

// N64 0x801509CC: w drops its weapon where it is: only while holding (flags_ef 0x01); clears flags_ef
// 0x01 / 0x02, sets the object's holder (+0x08) to -1, poses it in place (object_model_update with
// holder -1 and its s16 at +0x06 on the pose at +0x14), sets its flags (+0x10) 0x01 (0x09 with w's
// flags5c 0x48), then the fall: +0x3C -1.75 (gravity), +0x38 rand % 7 + 16 (up), +0x34 a spin of
// rand % 40 - 20 pushed 5 away from 0 (-25..-6 / 5..24) times 11.38 (degrees to angle units),
// +0x0C = 0.
void func_801509CC(Wrestler *w) {
    u8 f = w->flags_ef;
    if (!(f & 1))
        return;
    s32 slot = wf<s32>(w, 0x2FC);  // the object w holds
    w->flags_ef = f & 0xFC;
    u32 o = 0x8016BF10 + ((u32)slot << 6);
    mem_w32(o + 0x08, 0xFFFFFFFF);
    {
        // the original passes the object's own pose (+0x14: a point, then four angles); it is in the
        // RDRAM image here, so it goes through a host record and back
        ObjectPose p;
        p.pos.x = mem_f32(o + 0x14);
        p.pos.y = mem_f32(o + 0x18);
        p.pos.z = mem_f32(o + 0x1C);
        for (s32 k = 0; k < 4; k++)
            p.angle[k] = mem_s32(o + 0x20 + 4u * (u32)k);
        object_model_update((s16)slot, -1, mem_s16(o + 0x06), &p);
        mem_wf32(o + 0x14, p.pos.x);
        mem_wf32(o + 0x18, p.pos.y);
        mem_wf32(o + 0x1C, p.pos.z);
        for (s32 k = 0; k < 4; k++)
            mem_w32(o + 0x20 + 4u * (u32)k, (u32)p.angle[k]);
    }
    u16 of = mem_u16(o + 0x10);
    mem_w16(o + 0x10, (u16)(of | 1));
    if (w->flags5c & 0x48)
        mem_w16(o + 0x10, (u16)(of | 9));
    s32 r = rand_pool_next();
    f64 up = (f64)(r % 7) + 19.0;
    mem_wf32(o + 0x3C, -1.75f);
    mem_wf32(o + 0x38, (f32)(up - 3.0));
    r = rand_pool_next();
    f32 spin = (f32)((f64)(r % 40) - 20.0);
    mem_wf32(o + 0x34, spin);
    f64 s = (f64)spin;
    if (s < 0.0)
        mem_wf32(o + 0x34, (f32)(s + -5.0));
    else
        mem_wf32(o + 0x34, (f32)(s + 5.0));
    f64 t = (f64)mem_f32(o + 0x34) * 11.377777777777778;
    mem_w32(o + 0x0C, 0);
    mem_wf32(o + 0x34, (f32)t);
}

// N64 0x80150C28: packs the four object records (0x8016BF10, 64 bytes each) into the 12-byte
// per-object entries of a replay frame at rec: +0 the holder (+0x08) and +1 +0x04 as bytes, +2 / +4
// / +6 the position (+0x14..+0x1C) x 10 as s16, +8..+11 the four angles (+0x20..+0x2C, s32) / 16 as
// bytes (truncated). The inverse of the replay playback in vp_frame.cpp.
void func_80150C28(u32 rec) {
    for (s32 i = 0; i < 4; i++) {
        u32 o = 0x8016BF10 + 64u * (u32)i;
        u32 r = rec + 12u * (u32)i;
        mem_w8(r + 0, (u8)mem_u32(o + 0x08));
        mem_w8(r + 1, (u8)mem_u32(o + 0x04));
        mem_w16(r + 2, (u16)(s32)((f64)mem_f32(o + 0x14) * 10.0));
        mem_w16(r + 4, (u16)(s32)((f64)mem_f32(o + 0x18) * 10.0));
        mem_w16(r + 6, (u16)(s32)((f64)mem_f32(o + 0x1C) * 10.0));
        mem_w8(r + 8, (u8)(s32)((f64)mem_s32(o + 0x20) * 0.0625));
        mem_w8(r + 9, (u8)(s32)((f64)mem_s32(o + 0x24) * 0.0625));
        mem_w8(r + 10, (u8)(s32)((f64)mem_s32(o + 0x28) * 0.0625));
        mem_w8(r + 11, (u8)(s32)((f64)mem_s32(o + 0x2C) * 0.0625));
    }
}

// N64 0x80150F8C: from standing or running (state_01_stand, run_step): with self's flags5c 0x60 (and,
// with 0x40, z not under 528 and no mask 0x800), mask (the held d-pad / buttons) not holding both of
// 0x2800, 0x108 or 0x202: in state 1 (stand) with pressed 0x08 and the 0x80153C8E bit of
// dpad_dir8(mask) in buttons & mask, or in state 3 (run) with buttons 0x08 and that bit in mask:
// dir = dpad_to_side(mask) and state 0x93; a dir of 1 or 3 takes 0x2000 from mask and, with flags5c
// 0x40, sets state_counter 0x01. Returns 1 when it started the state.
s32 func_80150F8C(WrestlerCtx *ctx, u32 mask) {
    Wrestler *w = ctx->self;
    u16 loc = w->flags5c;
    if (!(loc & 0x60))
        return 0;
    u16 hi = loc & 0x40;
    if (hi) {
        if ((f64)w->pos.z < 528.0)
            return 0;
    }
    if ((mask & 0x2800) == 0x2800)
        return 0;
    if (hi && (mask & 0x800))
        return 0;
    if ((mask & 0x108) == 0x108)
        return 0;
    if ((mask & 0x202) == 0x202)
        return 0;
    bool go = false;
    if (w->state == 1 && (ctx->pressed & 8)) {  // standing
        s32 d = dpad_dir8((u16)mask);
        if (mem_u16(0x80153C8E + 2 * d) & (ctx->buttons & mask))
            go = true;
    }
    if (!go) {
        if (ctx->self->state != 3)  // running
            return 0;
        if (!(ctx->buttons & 8))
            return 0;
        s32 d = dpad_dir8((u16)mask);
        if (!(mem_u16(0x80153C8E + 2 * d) & mask))
            return 0;
    }
    ctx->self->dir = (s16)dpad_to_side((u16)mask);
    wrestler_set_state_now(ctx->self, 147);  // 0x93
    Wrestler *s = ctx->self;
    s16 dir = s->dir;
    if (dir != 1 && dir != 3)
        return 1;
    if (mask & 0x2000)
        s->dir = (s16)(dir | 0x2000);
    if (!(ctx->self->flags5c & 0x40))
        return 1;
    ctx->self->state_counter |= 1;
    return 1;
}

}  // namespace vpw2
