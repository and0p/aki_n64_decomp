// vp_unsorted.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_unsorted.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// Pause menu sprite helpers. No address of their own: No Mercy has them as functions (pause_menu_item 0x800DA630,
// pause_menu_item_b 0x800DA6B4); here pause_menu_sprites does the same thing inline at every use.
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
    dl_sprite(dl, mem_u32(0x80158874), mem_u32(A_PAUSE_FILES), (f32)x, y);
}

// N64 0x800E7374: appends the pause menu's sprites to the display list when `draw` is 1 (returns 1 either way); the
// same job as No Mercy's pause_menu_sprites (0x800DA720). Palette 1300 is normal, 1301 grey.
// - First sets the render mode / combiner (1-cycle, point filter, no perspective).
// - Main menu (0x80158838 0): 1312; row 1 1314 under g_match_type 0x1000 (grey when slots_human_legal_mask gives
//   a nonzero mask, else row 1 is reopened, 0x8015883D = 0) or 1315; 1313 (grey under 0x2000); 1319 / 1318 by
//   byte 0x800A4052; 1317 / 1316 by 0x8016C016 when (g_match_type & 0x20100) is 0x100, else 1316 grey;
//   1321 / 1320 by byte 0x800A4054 unless g_match_type 0x200 (1320 grey); the row's footer text (s16 table
//   0x80151688) and the cursor by the row's item (s16 table 0x80151694).
// - Confirm box (0x80158838 1 / 2): 1329, 1330, 1327 for row 1 (1326 under g_match_type 0x1000) or 1328
//   otherwise, the cursor by 1329 or 1330, footer 1324.
// - Then always 1334 / 1336 / 1332 (palettes 1333 / 1335 / 1331), 1322, 1323, and the pausing player's label
//   1306 and 1307 + n in palette 1302 + n.
// - Ends with perspective on and bilinear filtering.
s32 pause_menu_sprites(u32 *dl, s16 draw) {
    if (draw != 1)
        return 1;
    u32 command = *dl;
    mem_w32(command + 0, 0xE200001C);  // G_SETOTHERMODE_L (render mode)
    mem_w32(command + 4, 0x0F0A7008);
    mem_w32(command + 8, 0xFCFFFFFF);  // G_SETCOMBINE (texture)
    mem_w32(command + 12, 0xFFFCF279);
    mem_w32(command + 16, 0xE3000A01);  // G_SETOTHERMODE_H cycle type: 1-cycle
    mem_w32(command + 20, 0);
    mem_w32(command + 24, 0xE3001201);  // G_SETOTHERMODE_H texture filter: point
    mem_w32(command + 28, 0);
    mem_w32(command + 32, 0xE3000C00);  // G_SETOTHERMODE_H texture perspective: off
    mem_w32(command + 36, 0);
    *dl = command + 40;
    if (mem_s16(A_PAUSE_CONFIRM) == pause_confirm::Menu) {  // the main menu (No Mercy's A_PAUSE_CONFIRM 0)
        pause_item_inline(dl, 1312, 1300);
        s16 row1;
        s16 row1_pal = 1300;
        if (g_match_type & match_type::Championship) {
            row1 = 1314;
            if ((u8)slots_human_legal_mask() != 0)
                row1_pal = 1301;  // grey
            else
                mem_w8(A_PAUSE_ROW1_OFF, 0);  // ? row 1 opened again (the row-open table 0x8015883C, entry 1)
        } else {
            row1 = 1315;
        }
        pause_item_inline(dl, row1, row1_pal);
        pause_item_inline(dl, 1313, (g_match_type & match_type::NoExit) ? 1301 : 1300);
        pause_item_inline(dl, mem_u8(A_OPT_HUD_OFF) == 0 ? 1319 : 1318, 1300);  // row 3 by its option byte
        if ((g_match_type & 0x20100) == 0x100)
            pause_item_inline(dl, mem_s16(A_HUD_CAPTIONS_ON) != 0 ? 1317 : 1316, 1300);  // row 4 by its option halfword
        else
            pause_item_inline(dl, 1316, 1301);
        if (g_match_type & match_type::Tag)
            pause_item_inline(dl, 1320, 1301);
        else
            pause_item_inline(dl, mem_u8(A_OPT_REPLAY_OFF) == 0 ? 1321 : 1320, 1300);  // row 5 by its option byte
        // The cursor row (No Mercy's A_PAUSE_CURSOR) picks the footer text and the item the cursor sits by.
        pause_item_inline(dl, mem_s16(0x80151688 + 2u * (u32)(s32)mem_s16(A_PAUSE_CURSOR)), 1300);
        pause_cursor_inline(dl, mem_s16(0x80151694 + 2u * (u32)(s32)mem_s16(A_PAUSE_CURSOR)));
    } else {  // the confirm box
        pause_item_inline(dl, 1329, 1300);
        pause_item_inline(dl, 1330, 1300);
        s16 confirm_item;
        // The original compares the row with the `draw` register, which is 1 here.
        if (mem_s16(A_PAUSE_CURSOR) != draw)
            confirm_item = 1328;
        else
            confirm_item = (g_match_type & match_type::Championship) ? 1326 : 1327;
        pause_item_inline(dl, confirm_item, 1300);
        pause_cursor_inline(dl, mem_s16(A_PAUSE_CONFIRM) == pause_confirm::Accept ? 1329 : 1330);
        pause_item_inline(dl, 1324, 1300);
    }
    pause_item_inline(dl, 1334, 1333);
    pause_item_inline(dl, 1336, 1335);
    pause_item_inline(dl, 1332, 1331);
    pause_item_inline(dl, 1322, 1300);
    pause_item_inline(dl, 1323, 1300);
    // The pausing pad (No Mercy's A_PAUSE_PLAYER) picks the label and its palette.
    pause_item_inline(dl, 1306, (s16)(mem_u16(A_PAUSE_PLAYER) + 1302));
    u16 player = mem_u16(A_PAUSE_PLAYER);
    pause_item_inline(dl, (s16)(player + 1307), (s16)(player + 1302));
    command = *dl;
    mem_w32(command + 0, 0xE3000C00);  // G_SETOTHERMODE_H texture perspective: on
    mem_w32(command + 4, 0x00080000);
    mem_w32(command + 8, 0xE3001201);  // G_SETOTHERMODE_H texture filter: bilinear
    mem_w32(command + 12, 0x00002000);
    *dl = command + 16;
    return 1;
}

// N64 0x800E8948: the caption for wrestler slot `slot` (text from the slot's character, roster_name_id, and `id`).
// Called from the camera code with the halfword 0x800A44D0 + 2 x slot as `id`.
// - Asked again for the slot already shown (0x801599E0): marks it as wanted (0x801599E2 = 1) when that slot is
//   valid.
// - For another slot: clears 0x801599D4 (-1) and 0x801599E2; then
//   - a caption already made (0x801599DC) is freed first, with 0x801599E0 set to 4 (no slot), and this call does
//     no more;
//   - otherwise the slot is recorded and the caption made (text_create, flags 48).
void hud_slot_name_text(s16 slot, s16 id) {
    s16 shown_slot = mem_s16(A_BANNER_NAME);
    if (shown_slot == slot) {
        if (shown_slot >= 0)
            mem_w16(A_BANNER_AGE, 1);
        return;
    }
    u32 text = mem_u32(A_BANNER_TEXT);
    mem_w16(A_BANNER_REC, 0xFFFF);
    mem_w16(A_BANNER_AGE, 0);
    if (text != 0) {
        mem_w16(A_BANNER_NAME, banner_name::Released);
        text_release(text);
        mem_w32(A_BANNER_TEXT, 0);
    } else {
        mem_w16(A_BANNER_NAME, (u16)slot);
        s16 character = roster_name_id(slot);
        u32 name_text = string_get_a(character, id);
        mem_w32(A_BANNER_TEXT, text_create(name_text, 48));
    }
}

// N64 0x800E8A08: the music track for the match's winner: the highest slot whose bit is set in the cause word
// 0x8009D5DC (bits 0-3), its character (roster_name_id; 0 with no bit set) and that character's track
// (string_get_b), kept when it is 22-31 and 18 otherwise (also 18 for a character id <= 0).
s32 winner_theme_track() {
    s16 slot = -1;
    u32 cause = mem_u32(A_RESULT_CAUSE);
    for (u32 i = 0; i < 4; i++) {
        if (cause & (1u << i))
            slot = (s16)i;
    }
    s16 character;
    if (slot < 0)
        character = 0;
    else
        character = roster_name_id(slot);
    if (character <= 0)
        return 18;
    s32 track = string_get_b(character);
    if ((u16)(track - 22) >= 10)
        track = 18;
    return (s16)track;
}

// N64 0x800E97CC: sets up the four HUD message quads (the 36-byte records at 0x8015D6F0 that hud_messages_play plays).
// - Each quad: no frames left, targets x 240 / y 120 / alpha 0, at x 240.0 / y 120.0 / alpha 0, scales 2.4 / 1.8,
//   tint white.
// - Its sprite: 0x8015D620 + 52 n, hud_sprite_alloc mode 2.
// - Its screen node: 0x8015D2B0 + 220 n, kind 5, layer 0, on the draw list, with view x ortho: guLookAtF eye
//   (0, 240, -1) at (0, 240, 0) up (0, -1, 0) times guOrthoF 0-480 x 0-240, near -1, far 10.
// - The node's entry is hidden (bit 0x80) with +0x24 -5000 and +0x20 100.
void hud_layout_init() {
    for (u32 i = 0; i < 4; i++) {
        u32 quad = A_MSG_SLOTS + 36u * i;  // the quad record (No Mercy's A_MSG_SLOTS)
        mem_w16(quad + 8, 240);   // target x
        mem_w8(quad + 6, 0);      // frames left
        mem_w16(quad + 4, 0);     // ? +4
        mem_w32(quad + 12, 0);    // alpha 0.0f
        mem_wf32(quad + 16, 240.0f);  // x
        mem_w8(quad + 7, 0);      // target alpha
        mem_w16(quad + 10, 120);  // target y
        mem_w8(quad + 32, 255);   // tint r, g, b
        mem_w8(quad + 33, 255);
        mem_w8(quad + 34, 255);
        mem_wf32(quad + 20, 120.0f);  // y
        mem_wf32(quad + 24, 2.4f);    // x scale (0x4019999A)
        mem_wf32(quad + 28, 1.8f);    // y scale (0x3FE66666)
        hud_sprite_alloc(A_MSG_SPRITES + 52u * i, 2);
        u32 node = A_MSG_NODES + 220u * i;
        node_init(node, 5, 0.0f, 0.0f, 0.0f);
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        f32 ortho[16], view[16], product[16];
        mtx_mul4(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
        mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
        mtx_mul(view, ortho, product);  // the original writes the product straight into the node's matrix (node + 156)
        for (u32 k = 0; k < 16; k++)
            mem_wf32(node + 156 + 4u * k, product[k]);
        u32 entry = mem_u32(node + 0x14);  // its draw-list entry; word +0 bit 0x80 hides it
        mem_w8(node + 0x19, 1);
        mem_w32(entry, mem_u32(entry) | 0x80);
        mem_wf32(mem_u32(node + 0x14) + 0x24, -5000.0f);  // 0xC59C4000
        mem_wf32(mem_u32(node + 0x14) + 0x20, 100.0f);
    }
}

// N64 0x800EA7F4: draws one step of a timed HUD event: two text sprites, nodes[0] with sprite nodes[1] and
// nodes[2] (its shadow / second layer) with sprite nodes[3], at (240, 194), anchors 0.5, scale 1.2, white.
// - Returns 1 at once if the first node is hidden.
// - By `step`:
//   - 0-5: both fade in (alpha 95 + 32 x step);
//   - 6-8: both full;
//   - 9-17: the second's green and blue drop by 30 a step from 255;
//   - 18-77: the second is red (green, blue 0);
//   - 78-80: both white again;
//   - 81-89: the second fades to red again;
//   - 90-119: red;
//   - 120-122: both fade out (alpha 255 - 90 x (step - 120)) with the second red;
//   - from 123: both drawn at alpha 0 and hidden, and 1 is returned.
// - Returns 0 otherwise.
s32 hud_clock_event_draw(const u32 *nodes, s32 step) {
    u32 node_a = nodes[0];
    u32 sprite_a = nodes[1];
    u32 node_b = nodes[2];
    u32 sprite_b = nodes[3];
    if (mem_u32(mem_u32(node_a + 20)) & 0x80)  // the first node's entry is hidden
        return 1;
    HudTextStyle text_style = {240, 194, 0.5f, 0.5f, 1.2f, 1.2f, 255, 255, 255, 255};  // 1.2f: 0x3F99999A
    s32 step_index = (s16)step;
    if (step_index < 6) {
        text_style.a = (u8)(step_index * 32 + 95);
        hud_text(node_a, sprite_a, &text_style);
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 9) {
        hud_text(node_a, sprite_a, &text_style);
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 18) {
        hud_text(node_a, sprite_a, &text_style);
        u8 green_blue = (u8)~((step_index - 9) * 30);
        text_style.g = green_blue;
        text_style.b = green_blue;
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 78) {
        hud_text(node_a, sprite_a, &text_style);
        text_style.g = 0;
        text_style.b = 0;
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 81) {
        hud_text(node_a, sprite_a, &text_style);
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 90) {
        hud_text(node_a, sprite_a, &text_style);
        u8 green_blue = (u8)~((step_index - 81) * 30);
        text_style.g = green_blue;
        text_style.b = green_blue;
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 120) {
        hud_text(node_a, sprite_a, &text_style);
        text_style.g = 0;
        text_style.b = 0;
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 123) {
        text_style.a = (u8)~((step_index - 120) * 90);
        hud_text(node_a, sprite_a, &text_style);
        text_style.g = 0;
        text_style.b = 0;
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    text_style.a = 0;
    hud_text(node_a, sprite_a, &text_style);
    text_style.g = 0;
    text_style.b = 0;
    hud_text(node_b, sprite_b, &text_style);
    u32 entry = mem_u32(node_a + 20);
    mem_w32(entry, mem_u32(entry) | 0x80);
    entry = mem_u32(node_b + 20);
    mem_w32(entry, mem_u32(entry) | 0x80);
    return 1;
}

// Inlined in match_hud_init (no N64 address of its own): after texture_load, picks the colour channel (0 red,
// 1 green, 2 blue: shifts from the s8 table 0x80152018) holding the highest 5-bit value in the sprite's 16-entry
// palette (+36; 0xFFFF entries skipped, ties keep the first), tints the palette by it (tlut_channel_to_ia16) and writes
// the header of the sprite's per-frame list (+24): render mode 0x00504240, combiner 0xFC121824 / 0xFF33FFFF,
// G_CYC_1CYCLE. (The same pick as hud_msg_quad_set_texture at 0x800E9418, without its brightest-colour store.)
static void hud_sprite_tint(u32 sprite) {
    s32 best = 0;
    u32 channel = 0;
    u32 pal = mem_u32(sprite + 36);
    for (u32 entry = 0; entry < 16; entry++) {
        u16 color = mem_u16(pal);
        pal += 2;
        if (color == 0xFFFF)
            continue;
        for (u32 k = 0; k < 3; k++) {
            s32 level = ((s32)color >> (mem_s8(A_RGB_SHIFTS + k) & 31)) & 0x1F;
            if (best < level) {
                best = level;
                channel = k;
            }
        }
    }
    tlut_channel_to_ia16(mem_u32(sprite + 36), (u8)channel);
    u32 dl = mem_u32(sprite + 24);
    mem_w32(dl, 0xE200001C);  // G_SETOTHERMODE_L render mode 0x00504240
    mem_w32(dl + 4, 0x00504240);
    mem_w32(dl + 8, 0xFC121824);  // G_SETCOMBINE
    mem_w32(dl + 12, 0xFF33FFFF);
    mem_w32(dl + 16, 0xE3000A01);  // G_SETOTHERMODE_H G_CYC_1CYCLE
    mem_w32(dl + 20, 0);
}

// Inlined in match_hud_init (no N64 address of its own; the same sequence as pause_menu_init / text_layer_build):
// a screen node (kind 5, at the origin) attached to layer 0 and the draw list, its matrix guLookAtF eye (0, 240, -1)
// at (0, 240, 0) up (0, -1, 0) times guOrthoF 0..480 x 0..240, -1..10; byte +0x19 = 1, its display record (+0x14)
// hidden (bit 0x80 of the first word) with +0x24 -5000 and +0x20 100.
static void hud_screen_node(u32 node) {
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(node, 0);
    draw_list_add_unique(node);
    f32 proj[16], view[16], product[16];
    mtx_mul4(proj, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(view, proj, product);  // the original writes the product straight into the node's matrix (node + 156)
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 156 + 4 * i, product[i]);
    u32 disp = mem_u32(node + 20);  // node + 0x14: the display record
    mem_w8(node + 25, 1);           // node + 0x19
    mem_w32(disp, mem_u32(disp) | 0x80);
    mem_wf32(mem_u32(node + 20) + 36, -5000.0f);  // 0xC59C4000
    mem_wf32(mem_u32(node + 20) + 32, 100.0f);
}

// Inlined in match_hud_init (no N64 address of its own): binds a loaded texture record {texture, palette} to a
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
// - The panel count 0x8015D788 = the byte table 0x80152028 at the s32 0x800A3140; 0x8016C010 / 14 / 18 =
//   0 / 1 / 0, 0x8015A444 and 0x8015AFE2 = 0; 0x8016C016 = 1 when fewer than 3 panels and 0x800A4053 is set,
//   else 0.
// - The 5 clock glyph nodes 0x80159CA0 (220 apart), each an empty box at x 32, hidden at depth -3000; the clock
//   glyph textures 0x8015A0F0[11] (files 864-874, palette 863).
// - Node 0x80159B10: an empty box at x 192, hidden at -3000; its +0x10 buffer freed, three 2560-byte buffers at
//   0x80159BEC; 0x80159C8A = 128, 0x80159C8C.. cleared, 0x80159C90 = 111, 0x80159C88 = 0.
// - 18 textures 0x80159BF8 (files 1193 + 2k + b, palettes 1192 + 2k + b, b from the byte table 0x8015202C at
//   0x800A4053), greyed when 0x8003FDB0 is 1.
// - Three pairs of tinted digit sprites 0x8015A308 (files 880-882, palette 879) and 0x8015A3A8 (876-878 / 875);
//   screen nodes 0x8015A228 and 0x8015A148.
// - Twice (520 bytes apart): ten tinted sprites 0x8015A7C0 (files 904 + 2k, palettes 903 + 2k) and 0x8015ABD0
//   (884 + 2k / 883 + 2k); screen nodes 0x8015A600 and 0x8015A448 (+220).
// - 0x8015AFE2 / E0 / EC = -1, 0x8015AFEE = 0; 15 sprite pairs 0x8015B1B0 / 0x8015B4C0, tinted from the s16
//   table 0x80151C08 / u16 table 0x80151C28 (file v + 1, palette v) where the first entry is > 0; screen nodes
//   0x8015B0D0, 0x8015AFF0; 0x8015B7CC / D0 / D2 / D4 = -1.
// - Textures 0x8015D138[20] (files 923-942, palette 943); 4 sprites 0x8015D1D8 with screen nodes 0x8015CDC8,
//   bytes 0x8015D2A8[4] = -1.
// - 0x8015BB78[4] cleared; 0x8015BB98 / A0 (970 / 971, palette 960); 20 palettes 0x8015BBA8 (file 0, palettes
//   from the s16 table 0x80151E78); 0x8015C090 / 98 / A0 (973 / 972, 975 / 974, 977 / 976); 2 at 0x8015C318
//   from the u16 table 0x80151E5C, or 0x80151E60 with g_match_type 0x8000 (file v + 1, palette v); with
//   g_match_rules 0x10000, 16 pairs 0x8015C768 / 0x8015C7E8 (files 1048 + k, palettes 1047 / 1046).
// - Sprite 0x8015C950 bound to 0x8015C320, drawn once at (64, 24), scale 2 x 1, through screen node 0x8015C870.
// - Per slot i:
//   - sprite 0x8015BC48 + 52i bound to the texture 0x8015BB78 + 8i: file 970 / palette 961 unless
//     0x800A0730[i] > 0, then 964 + the s8 tables 0x80151EA0 (slots 0-1, or slot 0) / 0x80151EA8 at
//     0x800A24B0[i]: with g_match_type 0x100 slot 0 palette 944, the others 948; with 0x400 the palette from the
//     s16 table 0x80151E78 at 4 x 0x800A24B0[i]; else 945 (slots 0-1) / 949;
//   - screen nodes 0x8015B808, 0x8015C988, 0x8015BD20 (+220i) with sprite 0x8015CCF8 + 52i;
//   - sprites 0x8015C0A8 / 0x8015C178 / 0x8015C248 (+52i) bound to 0x8015C090 / 98 / A0;
//   - sprite 0x8015C698 + 52i with screen node 0x8015C328 + 220i, bound (when 0x800A0730[i] > 0) to 0x8015C318,
//     or with g_match_rules 0x10000 to 0x8015C768.
// - hud_slots_layout, hud_layout_init, then 0x8003FDB0 restored.
void match_hud_init(s32 count) {
    (void)count;  // the original never reads a0
    // ? saved, zeroed and restored like No Mercy's 0x80047EB0 in hud_init
    u16 saved_greyscale = mem_u16(A_TLUT_GREYSCALE);
    mem_w16(A_TLUT_GREYSCALE, 0);
    u8 panels = mem_u8(0x80152028 + (u32)mem_s32(A_MATCH_KIND));  // panel count by 0x800A3140 (the match kind)
    mem_w16(A_RESULT_SHOWN, 0);
    mem_w16(A_PLAY_LOCK, 1);
    mem_w16(A_PANELS_ON, 0);
    mem_w16(A_HUD_PIN_COUNT, 0);
    mem_w16(A_CO_COUNT, 0);
    mem_w16(A_HUD_PANEL_COUNT, panels);  // the HUD panel count (No Mercy's A_HUD_PANELS); hud_slots_layout reads it

    // The 5 clock glyph nodes: empty boxes at x 32, hidden, depth -3000.
    for (u32 i = 0; i < 5; i++) {
        u32 node = A_HUD_CLOCK_NODES + 220 * i;
        node_init(node, 5, 0.0f, 0.0f, 0.0f);
        hud_image_build(node, 0, 32.0f, 0.0f);  // x: the f64 32.0 at 0x80154838, rounded to f32
        node_tree_update(node);
        u32 disp = mem_u32(node + 20);
        mem_w32(disp, mem_u32(disp) | 0x80);
        mem_wf32(mem_u32(node + 20) + 36, -3000.0f);  // 0xC53B8000
    }
    for (u32 i = 0; i < 11; i++)
        tex_pair_load(A_DIGIT_GLYPHS + 8 * i, (s16)(864 + i), 863);  // the clock glyph textures
    if (mem_u16(A_HUD_PANEL_COUNT) < 3 && mem_u8(A_OPT_4053) != 0)
        mem_w16(A_HUD_CAPTIONS_ON, 1);
    else
        mem_w16(A_HUD_CAPTIONS_ON, 0);

    mem_w8(A_HUD_CAPTION_TIMER, 0);
    mem_w8(A_HUD_CAPTION_STEP, 0);
    mem_w16(A_HUD_CAPTION_SLIDE, 0);
    mem_w16(A_HUD_CAPTION_Y, 111);
    mem_w8(A_HUD_CAPTION_KIND, hud_caption::None);
    mem_w8(A_HUD_CAPTION_GLYPH, 0);
    node_init(A_HUD_CAPTION_NODE, 5, 0.0f, 0.0f, 0.0f);
    hud_image_build(A_HUD_CAPTION_NODE, 0, 192.0f, 0.0f);
    node_tree_update(A_HUD_CAPTION_NODE);
    {
        u32 disp = mem_u32(A_HUD_CAPTION_NODE_DISP);  // node 0x80159B10 + 0x14
        mem_w32(disp, mem_u32(disp) | 0x80);
        mem_wf32(mem_u32(A_HUD_CAPTION_NODE_DISP) + 36, -3000.0f);  // 0xC53B8000
    }
    mem_w16(A_HUD_CAPTION_FLAGS, hud_caption_flags::Parked);
    heap_free(mem_u32(A_HUD_CAPTION_NODE_DL));  // node 0x80159B10 + 0x10
    mem_w32(A_HUD_CAPTION_NODE_DL, 0);
    for (u32 i = 0; i < 3; i++)
        mem_w32(A_HUD_CAPTION_BUFS + 4 * i, heap_alloc(2560));
    mem_w16(A_HUD_CAPTION_BUF_INDEX, 0);

    // 18 textures; the file and palette move with the byte table 0x8015202C at 0x800A4053 (re-read each time).
    for (u32 i = 0; i < 18; i++) {
        u8 file_offset = mem_u8(0x8015202C + mem_u8(A_OPT_4053));
        tex_pair_load(A_HUD_CAPTION_GLYPHS + 8 * i, (s16)(file_offset + 2 * i + 1193),
                         (s16)(file_offset + 1192 + 2 * i));
        if (mem_u16(A_TLUT_GREYSCALE) == 1)  // ? zeroed above; only true if a callee sets it
            tlut_greyscale(mem_u32(0x80159BFC + 8 * i), 16);
    }

    // Three pairs of tinted sprites.
    for (u32 i = 0; i < 3; i++) {
        u32 sprite = A_HUD_PIN_SPRITES + 52 * i;
        hud_sprite_alloc(sprite, 2);
        texture_load(sprite, (s16)(880 + i), 879);
        hud_sprite_tint(sprite);
        u32 shadow = A_HUD_PIN_SHADOW_SPRITES + 52 * i;
        hud_sprite_alloc(shadow, 2);
        texture_load(shadow, (s16)(876 + i), 875);
        hud_sprite_tint(shadow);
    }
    hud_screen_node(A_HUD_PIN_SHADOW_NODE);
    hud_screen_node(A_HUD_PIN_NODE);

    // Twice (520 bytes apart): ten pairs of tinted sprites, then two screen nodes (220 apart).
    for (u32 copy = 0; copy < 2; copy++) {
        for (u32 k = 0; k < 10; k++) {
            u32 sprite = A_CO_SPRITES + 520 * copy + 52 * k;
            hud_sprite_alloc(sprite, 2);
            texture_load(sprite, (s16)(904 + 2 * k), (s16)(903 + 2 * k));
            hud_sprite_tint(sprite);
            u32 shadow = A_CO_SHADOW_SPRITES + 520 * copy + 52 * k;
            hud_sprite_alloc(shadow, 2);
            texture_load(shadow, (s16)(884 + 2 * k), (s16)(883 + 2 * k));
            hud_sprite_tint(shadow);
        }
        hud_screen_node(A_CO_SHADOW_NODES + 220 * copy);
        hud_screen_node(A_CO_NODES + 220 * copy);
    }
    mem_w16(A_CO_COUNT, 0xFFFF);
    mem_w16(A_CO_STEP, 0xFFFF);
    mem_w16(A_RESULT_MSG_KIND, result_msg::None);
    mem_w16(A_RESULT_MSG_DELAY, 0);

    // 15 sprite pairs, loaded and tinted only where the s16 table 0x80151C08 has a file.
    for (u32 k = 0; k < 15; k++) {
        u32 sprite = A_CLOCK_EVENT_SPRITES + 52 * k;
        u32 layer_sprite = A_CLOCK_EVENT_LAYER_SPRITES + 52 * k;
        hud_sprite_alloc(sprite, 2);
        hud_sprite_alloc(layer_sprite, 2);
        s16 palette_id = mem_s16(0x80151C08 + 2 * k);
        if (palette_id > 0) {
            texture_load(sprite, (s16)(palette_id + 1), palette_id);
            hud_sprite_tint(sprite);
            u16 layer_palette = mem_u16(0x80151C28 + 2 * k);
            texture_load(layer_sprite, (s16)(layer_palette + 1), (s16)layer_palette);
            hud_sprite_tint(layer_sprite);
        }
    }
    hud_screen_node(A_CLOCK_EVENT_LAYER_NODE);
    hud_screen_node(A_CLOCK_EVENT_NODE);  // the original writes 0x8015B7CC.. below between this node's +0x24 and +0x20 stores
    mem_w16(A_CLOCK_EVENT, 0xFFFF);
    mem_w16(A_MSG_REFRESH_TIMER, 0xFFFF);
    mem_w16(A_MSG_REFRESH_VALUE, 0xFFFF);
    mem_w16(A_MSG_REFRESH_SHOWN, 0xFFFF);

    for (u32 i = 0; i < 20; i++)
        tex_pair_load(A_BLOWS_PAIRS + 8 * i, (s16)(923 + i), 943);
    for (u32 i = 0; i < 4; i++) {
        hud_sprite_alloc(A_BLOWS_SPRITES + 52 * i, 1);
        hud_screen_node(A_BLOWS_NODES + 220 * i);
        mem_w8(A_BLOWS_SHOWN + i, 0xFF);
    }

    for (u32 k = 0; k < 32; k += 8) {  // the per-slot texture records 0x8015BB78[4]
        mem_w32(A_PANEL_PAIRS + k, 0);
        mem_w32(0x8015BB7C + k, 0);
    }
    tex_pair_load(A_PANEL_TEMPLATES, 970, 960);
    tex_pair_load(0x8015BBA0, 971, 960);
    for (u32 k = 0; k < 20; k++) {
        mem_w32(A_PALETTES + 8 * k, 0);
        tex_pair_load(A_PALETTES + 8 * k, 0, mem_s16(0x80151E78 + 2 * k));
    }
    tex_pair_load(A_BADGE_SPECIAL_ALT_PAIR, 973, 972);
    tex_pair_load(A_BADGE_SPECIAL_PAIR, 975, 974);
    tex_pair_load(A_BADGE_EMPTY_PAIR, 977, 976);
    const u32 icon_table = (g_match_type & match_type::Demo) ? 0x80151E60 : 0x80151E5C;
    for (u32 k = 0; k < 2; k++) {
        u16 icon_palette = mem_u16(icon_table + 2 * k);
        tex_pair_load(A_HUD_ICON_PAIRS + 8 * k, (s16)(icon_palette + 1), (s16)icon_palette);
    }
    if (g_match_rules & match_rules::PointRule) {
        for (u32 k = 0; k < 16; k++) {
            s16 mark_file = (s16)(1048 + k);
            tex_pair_load(A_MARK_PAIRS_SLOT0 + 8 * k, mark_file, 1047);
            tex_pair_load(A_MARK_PAIRS_OTHERS + 8 * k, mark_file, 1046);
        }
    }

    // Sprite 0x8015C950 bound to 0x8015C320, drawn once at (64, 24), scale 2 x 1.
    hud_sprite_alloc(A_BLINK_SPRITE, 1);
    hud_screen_node(0x8015C870);
    mem_w32(0x8015C970, mem_u32(0x8015C320));
    mem_w32(0x8015C974, mem_u32(0x8015C324));
    texture_load(A_BLINK_SPRITE, 0, 0);
    mem_w32(0x8015C970, 0);
    mem_w32(0x8015C974, 0);
    HudTextStyle text_style = {64, 24, 0.0f, 0.0f, 2.0f, 1.0f, 255, 255, 255, 255};
    hud_text(0x8015C870, A_BLINK_SPRITE, &text_style);

    for (u32 i = 0; i < 4; i++) {
        hud_sprite_alloc(A_FRAME_SPRITES + 52 * i, 1);
        s32 file, pal;
        if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0) {
            u32 type = g_match_type;
            if (type & match_type::Singles) {
                if (i == 0) {
                    file = (s8)mem_u8(0x80151EA0 + (u32)mem_s32(A_SLOT_PAD_IN)) + 964;
                    pal = 944;
                } else {
                    file = (s8)mem_u8(0x80151EA8 + (u32)mem_s32(A_SLOT_PAD_IN + 4 * i)) + 964;
                    pal = 948;
                }
            } else if (type & match_type::Elimination) {
                s32 pad_entry = mem_s32(A_SLOT_PAD_IN + 4 * i);
                file = (s8)mem_u8((i < 2 ? 0x80151EA0 : 0x80151EA8) + (u32)pad_entry) + 964;
                pal = mem_s16(0x80151E78 + ((u32)pad_entry << 2));
            } else if (i < 2) {
                file = (s8)mem_u8(0x80151EA0 + (u32)mem_s32(A_SLOT_PAD_IN + 4 * i)) + 964;
                pal = 945;
            } else {
                file = (s8)mem_u8(0x80151EA8 + (u32)mem_s32(A_SLOT_PAD_IN + 4 * i)) + 964;
                pal = 949;
            }
        } else {
            file = 970;
            pal = 961;
        }
        u32 texture = A_PANEL_PAIRS + 8 * i;
        tex_pair_load(texture, (s16)file, (s16)pal);
        hud_sprite_bind(A_FRAME_SPRITES + 52 * i, texture);
        hud_screen_node(A_FRAME_NODES + 220 * i);
        hud_sprite_alloc(A_BAR_SPRITES + 52 * i, 1);
        hud_screen_node(A_BAR_NODES + 220 * i);
        hud_screen_node(A_BADGE_NODES + 220 * i);
        hud_sprite_alloc(A_BADGE_SPECIAL_ALT_SPRITES + 52 * i, 0);
        hud_sprite_bind(A_BADGE_SPECIAL_ALT_SPRITES + 52 * i, A_BADGE_SPECIAL_ALT_PAIR);
        hud_sprite_alloc(A_BADGE_SPECIAL_SPRITES + 52 * i, 0);
        hud_sprite_bind(A_BADGE_SPECIAL_SPRITES + 52 * i, A_BADGE_SPECIAL_PAIR);
        hud_sprite_alloc(A_BADGE_EMPTY_SPRITES + 52 * i, 0);
        hud_sprite_bind(A_BADGE_EMPTY_SPRITES + 52 * i, A_BADGE_EMPTY_PAIR);
        u32 mark_sprite = A_MARK_SPRITES + 52 * i;
        if (!(g_match_rules & match_rules::PointRule)) {
            hud_sprite_alloc(mark_sprite, 1);
            hud_screen_node(A_MARK_NODES + 220 * i);
            if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0)
                hud_sprite_bind(mark_sprite, A_HUD_ICON_PAIRS);
        } else {
            hud_sprite_alloc(mark_sprite, 1);
            hud_screen_node(A_MARK_NODES + 220 * i);
            if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0)
                hud_sprite_bind(mark_sprite, A_MARK_PAIRS_SLOT0);  // ? entry 0 of the 0x8015C768 table for every slot
        }
    }
    hud_slots_layout();
    hud_layout_init();
    mem_w16(A_TLUT_GREYSCALE, saved_greyscale);
}

// N64 0x800EEE6C: an empty function (jr ra).
void nullsub_4() {
}

// N64 0x800EEE74: an empty function (jr ra).
void nullsub_5() {
}

// N64 0x800EF3B4: an empty function (jr ra).
void opponent_changed_stub(s32, s32) {  // a caller passes the slot and its new opponent
}

// N64 0x800EF3BC: the caption's per-frame update. Nothing once flag 0x80 is set and the slide is 0.
// - While a caption kind (0x80159C92) is up its timer (0x80159C8C) runs down; at 0 the next entry of the kind's
//   sequence (pointer table 0x80151F7C, s16 entries, -1 loops to the start, 0 ends the caption through
//   hud_caption_clear) gives the glyph (low byte + 88, halved), its time (byte table by kind at 0x80151FE8) and
//   its row (y 80 for glyphs below 5, else 111).
// - The node (0x80159B24) is hidden with the match HUD.
// - The slide (0x80159C8E) eases toward 128 while a caption is up and falls by 20 once it is gone, then the node
//   is hidden and flag 0x80 (0x80159C8A) set.
// - Every frame: a 3-frame cycle picks the image word for 0x80159B20 (table 0x80159BEC) and the box is built at
//   x = 480 - slide, y = the row.
void hud_caption_tick() {
    if ((mem_u16(A_HUD_CAPTION_FLAGS) & hud_caption_flags::Parked) && mem_s16(A_HUD_CAPTION_SLIDE) <= 0)  // slid out and parked
        return;
    s32 timer = mem_s8(A_HUD_CAPTION_TIMER);  // the entry's frames left
    if (timer > 0) {
        mem_w8(A_HUD_CAPTION_TIMER, (u8)(timer - 1));
        if ((s8)(timer - 1) == 0) {
            u32 next_step = (u32)mem_u8(A_HUD_CAPTION_STEP) + 1;  // the entry index
            // the kind's sequence pointer
            u32 sequence_slot = A_HUD_CAPTION_SEQS + 4 * (s32)mem_s8(A_HUD_CAPTION_KIND);
            s16 next_entry = mem_s16(mem_u32(sequence_slot) + 2 * (s32)(s8)next_step);
            mem_w8(A_HUD_CAPTION_STEP, (u8)next_step);
            if (next_entry == -1)  // end of the sequence: loop to the start
                mem_w8(A_HUD_CAPTION_STEP, 0);
            s32 caption_step = mem_s8(A_HUD_CAPTION_STEP);
            s16 entry = mem_s16(mem_u32(sequence_slot) + 2 * caption_step);
            if (entry != 0) {
                s32 glyph = (s32)(s8)(entry + 88) / 2;  // truncating halve (sra after adding the sign bit)
                // the kind's frame counts
                u32 frame_table = mem_u32(A_HUD_CAPTION_FRAMES + 4 * (s32)mem_s8(A_HUD_CAPTION_KIND));
                mem_w8(A_HUD_CAPTION_GLYPH, (u8)glyph);
                mem_w8(A_HUD_CAPTION_TIMER, mem_u8(frame_table + caption_step));
                if (glyph < 5)
                    mem_w16(A_HUD_CAPTION_Y, 80);   // the row (y)
                else
                    mem_w16(A_HUD_CAPTION_Y, 111);
            } else {
                hud_caption_clear();  // entry 0: ends the caption
            }
        }
    }
    if (match_hud_hidden()) {
        u32 display = mem_u32(A_HUD_CAPTION_NODE_DISP);  // the caption node's display record
        mem_w32(display, mem_u32(display) | 0x80);
    } else {
        u32 display = mem_u32(A_HUD_CAPTION_NODE_DISP);
        mem_w32(display, mem_u32(display) & ~0x80u);
    }
    if (mem_s8(A_HUD_CAPTION_KIND) != hud_caption::None) {
        // slide in: half the distance left to 128 each frame
        s32 slide = mem_s16(A_HUD_CAPTION_SLIDE);
        s32 remaining = 128 - slide;
        if (remaining < 2)
            mem_w16(A_HUD_CAPTION_SLIDE, 128);
        else
            mem_w16(A_HUD_CAPTION_SLIDE, (u16)(slide + remaining / 2));
    } else {
        // slide out by 20 a frame; once below 20, park it hidden
        s32 slide = mem_s16(A_HUD_CAPTION_SLIDE);
        if (slide >= 20) {
            mem_w16(A_HUD_CAPTION_SLIDE, (u16)(slide - 20));
        } else {
            u32 display = mem_u32(A_HUD_CAPTION_NODE_DISP);
            mem_w16(A_HUD_CAPTION_SLIDE, 0);
            mem_w16(A_HUD_CAPTION_FLAGS, hud_caption_flags::Parked);
            mem_w32(display, mem_u32(display) | 0x80);
        }
    }
    u16 buffer_index = mem_u16(A_HUD_CAPTION_BUF_INDEX);  // the 3-frame image cycle
    s32 next_index = (s16)(buffer_index + 1);
    mem_w16(A_HUD_CAPTION_BUF_INDEX, (u16)next_index);
    // the image word for this frame
    mem_w32(A_HUD_CAPTION_NODE_DL, mem_u32(A_HUD_CAPTION_BUFS + 4 * (s32)(s16)buffer_index));
    mem_w16(A_HUD_CAPTION_BUF_INDEX, (u16)(next_index - next_index / 3 * 3));
    s32 glyph = mem_s8(A_HUD_CAPTION_GLYPH);
    hud_image_build(A_HUD_CAPTION_NODE, A_HUD_CAPTION_GLYPHS + 8 * glyph, (f32)(480 - mem_s16(A_HUD_CAPTION_SLIDE)), (f32)mem_s16(A_HUD_CAPTION_Y));
}

// N64 0x800EF698: shows caption `kind`.
// - Kind 9 first records `value` (0x8015B7D2):
//   - 0 or less forgets the value shown (0x8015B7D4 = -1);
//   - otherwise the caption becomes kind 11, and a value not already shown is recorded and queues its message
//     unless one is playing (0x8015D780): 0x801517F4 with sprite base (value - 1) * 4 while below the limit for
//     option 0x8009FDC4 (table 0x8015201C), else 0x8015183C; 0x8015B7D0 is cleared.
// - Then, with 0x8016C016 set, the caption is started at its sequence's first entry (glyph, time, row, flags
//   0x80159C8A cleared); without it, the caption is cleared (hud_caption_clear).
void ref_count_reset(s16 kind, s16 value) {
    s32 caption_kind = kind;  // a3: the caption kind written below
    if (kind == hud_caption::Start) {
        // No Mercy's ref_count_reset (0x80117EB0) kind 9, with hud_message_refresh inline
        mem_w16(A_MSG_REFRESH_VALUE, (u16)value);
        if (value <= 0) {
            mem_w16(A_MSG_REFRESH_SHOWN, 0xFFFF);
        } else {
            caption_kind = hud_caption::RoundStart;  // set in a branch delay slot: both ways past here use caption 11
            if (value != mem_s16(A_MSG_REFRESH_SHOWN)) {
                mem_w16(A_MSG_REFRESH_SHOWN, (u16)value);
                if (value == 0) {
                    // ? never reached (value > 0 here); kept as the asm has it
                    if (mem_u32(A_MSG_PTR) == 0) {
                        mem_w32(A_MSG_PTR, A_MSG_REFRESH_SCRIPT);
                        mem_w16(A_MSG_FILE_BASE, 0);
                    }
                } else if (value < mem_s8(0x8015201C + (s32)mem_s8(A_ROUND_COUNT_OPTION))) {
                    if (mem_u32(A_MSG_PTR) == 0) {  // the first message wins
                        mem_w32(A_MSG_PTR, 0x801517F4);
                        mem_w16(A_MSG_FILE_BASE, (u16)((s32)(s16)(value - 1) << 2));
                    }
                } else {
                    if (mem_u32(A_MSG_PTR) == 0) {
                        mem_w32(A_MSG_PTR, 0x8015183C);
                        mem_w16(A_MSG_FILE_BASE, 0);
                    }
                }
                mem_w16(A_MSG_REFRESH_TIMER, 0);
            }
        }
    }
    if (mem_s16(A_HUD_CAPTIONS_ON) != 0) {  // ? a HUD word next to the HUD hold (0x8016C010); what it means is not known
        s32 kind_index = (s8)caption_kind;
        u32 sequence = mem_u32(A_HUD_CAPTION_SEQS + 4 * kind_index);  // the kind's sequence
        mem_w8(A_HUD_CAPTION_KIND, (u8)caption_kind);
        mem_w8(A_HUD_CAPTION_STEP, 0);
        u8 first = mem_u8(sequence + 1);  // the low byte of the first s16 entry
        u32 frame_table = mem_u32(A_HUD_CAPTION_FRAMES + 4 * kind_index);
        s32 glyph = (s32)(s8)(first + 88) / 2;
        mem_w8(A_HUD_CAPTION_GLYPH, (u8)glyph);
        mem_w8(A_HUD_CAPTION_TIMER, mem_u8(frame_table));
        mem_w16(A_HUD_CAPTION_Y, glyph < 5 ? 80 : 111);
        mem_w16(A_HUD_CAPTION_FLAGS, 0);
    } else {
        hud_caption_clear();
    }
}

// N64 0x800EF834: caption 8, then queues the message whose script pointer is the word at 0x80151BD4 (sprite base 0),
// unless a message is playing (0x8015D780) or the match HUD is hidden.
void hud_submission_message() {
    ref_count_reset(hud_caption::RopeBreak, 0);
    if (mem_u32(A_MSG_PTR) != 0)
        return;
    if (match_hud_hidden())
        return;
    if (mem_u32(A_MSG_PTR) == 0) {
        mem_w32(A_MSG_PTR, mem_u32(0x80151BD4));
        mem_w16(A_MSG_FILE_BASE, 0);
    }
}

// N64 0x800EF898: caption 2, then queues the message whose script pointer is the word at 0x80151BD8 (sprite base 0),
// unless a message is playing (0x8015D780) or the match HUD is hidden.
void hud_near_fall_message() {
    ref_count_reset(hud_caption::NearFall, 0);
    if (mem_u32(A_MSG_PTR) != 0)
        return;
    if (match_hud_hidden())
        return;
    if (mem_u32(A_MSG_PTR) == 0) {
        mem_w32(A_MSG_PTR, mem_u32(0x80151BD8));
        mem_w16(A_MSG_FILE_BASE, 0);
    }
}

// N64 0x800EF8FC: caption 1 (the pin count's).
void hud_caption_pin_count() {
    ref_count_reset(hud_caption::PinCount, 0);
}

// N64 0x800EF91C: caption 6 (the count-out's).
void hud_caption_count_out() {
    ref_count_reset(hud_caption::CountOut, 0);
}

// N64 0x800EF93C: caption 6 (the count-out's), then, unless a message is playing (0x8015D780) or the match HUD is
// hidden, queues a message: for n = 0 the script the word at 0x80151BDC points to (sprite base 0), otherwise the one
// at 0x80151BE8 with sprite base (n - 1) * 4.
void hud_points_message_kind1(s16 n) {
    ref_count_reset(hud_caption::CountOut, 0);
    if (n == 0) {
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        if (match_hud_hidden())
            return;
        if (mem_u32(A_MSG_PTR) == 0) {
            mem_w32(A_MSG_PTR, mem_u32(0x80151BDC));
            mem_w16(A_MSG_FILE_BASE, 0);
        }
    } else {
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        if (match_hud_hidden())
            return;
        u32 script = mem_u32(0x80151BE8);
        if (mem_u32(A_MSG_PTR) == 0) {
            mem_w32(A_MSG_PTR, script);
            mem_w16(A_MSG_FILE_BASE, (u16)((s32)(s16)(n - 1) << 2));
        }
    }
}

// N64 0x800EFA0C: shows a HUD message. First ref_count_reset(8, 0); then, when no message is playing (0x8015D780 is
// 0) and the HUD is not hidden, starts the message script from the pointer at 0x80151BE0 (n 0) or 0x80151BEC (n != 0),
// with the script's texture offset 0x8015D784 at 0 (n 0) or (n - 1) x 4.
void hud_points_message_kind2(s16 n) {
    ref_count_reset(hud_caption::RopeBreak, 0);
    if (n == 0) {
        if (mem_u32(A_MSG_PTR) != 0)  // a message already playing (No Mercy's A_MSG_PTR): the first one wins
            return;
        if (match_hud_hidden() != 0)
            return;
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        mem_w32(A_MSG_PTR, mem_u32(0x80151BE0));  // the script for n 0
        mem_w16(A_MSG_FILE_BASE, 0);
    } else {
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        if (match_hud_hidden() != 0)
            return;
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        mem_w32(A_MSG_PTR, mem_u32(0x80151BEC));  // the script for n > 0
        mem_w16(A_MSG_FILE_BASE, (u16)((u32)(s32)(s16)(n - 1) << 2));  // (n - 1) x 4: the texture id offset
    }
}

// N64 0x800EFADC: as hud_points_message_kind2 with the other pair of scripts: ref_count_reset(8, 0), then, when no message is
// playing and the HUD is not hidden, the script from the pointer at 0x80151BE4 (n 0) or 0x80151BF0 (n != 0), with
// 0x8015D784 at 0 or (n - 1) x 4.
void hud_points_message_kind0(s16 n) {
    ref_count_reset(hud_caption::RopeBreak, 0);
    if (n == 0) {
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        if (match_hud_hidden() != 0)
            return;
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        mem_w32(A_MSG_PTR, mem_u32(0x80151BE4));  // the script for n 0
        mem_w16(A_MSG_FILE_BASE, 0);
    } else {
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        if (match_hud_hidden() != 0)
            return;
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        mem_w32(A_MSG_PTR, mem_u32(0x80151BF0));  // the script for n > 0
        mem_w16(A_MSG_FILE_BASE, (u16)((u32)(s32)(s16)(n - 1) << 2));  // (n - 1) x 4: the texture id offset
    }
}

// N64 0x800EFBAC: clears the caption: when a caption is shown (the s8 at 0x80159C92 non-zero), sets it to 0 and the
// byte at 0x80159C8C to 120.
void hud_caption_clear() {
    if (mem_s8(A_HUD_CAPTION_KIND) != hud_caption::None) {
        mem_w8(A_HUD_CAPTION_KIND, hud_caption::None);
        mem_w8(A_HUD_CAPTION_TIMER, 120);  // ? a caption timer or fade value
    }
}

// N64 0x800EFBD4: unless `kind` is 2, shows message 9 (the round caption, as vp_frame.cpp calls it) with the s16 at
// 0x8015B7D2.
void point_rule_caption(s16 kind) {
    if (kind != 2)
        ref_count_reset(hud_caption::Start, mem_s16(A_MSG_REFRESH_VALUE));
}

// N64 0x800F0054: draws a frame. `paused` is the pause state.
// - The HUD-hidden byte (0x800A44A0), the camera, the draw call for this frame's camera record (0x8015D7A0 + 8 x
//   index; the view angle in radians, eye and target from 0x8015D8E4), the barrier; ring_tick(-1.0) unless
//   paused.
// - Per slot with a model: its shadow, its model (lifted by the float at 0x8009D630 + 2480 x slot when the next
//   float's magnitude is over 400), and the light on one of them, rotating with the frame count (frame % slots ==
//   the slot's place among the present ones).
// - Unless paused, and with the HUD hidden only when replay_new_frame says so: the ropes, the objects and the
//   glare.
// - Then voices, shadows, scene nodes, the HUD, the results page, scene_draw and the wrestlers; gfx_sync, then
//   flips the camera record and counts the frame.
// No Mercy: match_draw (0x800E1E60) (found by this decomp; the group gave no counterpart). Here:
// - the model lift is the float at 0x8009D630 + 2480 x slot when |the float at +4| > 400 (No Mercy:
//   arena_ramp_height when the model z is past 800);
// - arena_tick is ring_tick(-1.0);
// - the unpaused block calls ropes_tick and glare_update around objects_draw, with replay_new_frame in place of
//   replay_new_frame;
// - the light nodes are 5500 bytes a slot (No Mercy 6160).
void match_draw(s32 paused) {
    mem_w8(A_HUD_HIDDEN, (u8)match_hud_hidden());  // the HUD hidden this frame (No Mercy's A_HUD_HIDDEN)
    s32 pause_state = (s16)paused;
    camera_update(pause_state);
    s32 cam_index = mem_s32(0x801520F4);  // the camera record index, 0 / 1 (No Mercy's A_CAM_INDEX)
    f32 angle = (f32)((f64)mem_f32(A_CAM_ROLL) * 0.017453292519943295);  // the view angle, degrees to radians
    camera_view_build_no_horizon(A_CAMS + ((u32)cam_index << 3), angle,
              mem_f32(A_CAM_VIEW_BLOCK), mem_f32(0x8015D8E8), mem_f32(0x8015D8EC),
              mem_f32(A_CAM_VIEW_TARGET), mem_f32(0x8015D8F4), mem_f32(0x8015D8F8));  // eye, then target (the camera block)
    barrier_update();
    if (pause_state == 0)
        ring_tick(-1.0f);  // No Mercy calls arena_tick() here
    u32 present = 0;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)  // no model in the slot (No Mercy's A_SLOT_NAME)
            continue;
        s32 slot = (s16)i;
        wrestler_node_modes_pick(slot);  // No Mercy's wrestler_node_modes_pick
        f32 lift = 0.0f;
        if ((f64)absf_b(mem_f32(0x8009D634 + 2480 * i)) > 400.0)
            lift = mem_f32(A_MODEL_TRANS_Y + 2480 * i);
        wrestler_model_update(slot, 90.0f, lift);  // No Mercy's wrestler_model_update
        // divu: the frame count (0x801520F8) and the slot count (s16 0x8015D800, sign-extended) divide unsigned.
        // The original traps (break) when the count is 0.
        u32 n = (u32)(s32)mem_s16(A_WRESTLER_COUNT);
        if (VP_REMU(mem_u32(0x801520F8), n) == present)
            light_set(A_MODEL_NODES + 5500 * i, A_MATCH_LIGHT_POS, mem_u8(0x801520F0), mem_u8(0x801520F1));
        present++;
    }
    if ((paused & 0xFFFF) == 0) {
        if (mem_s8(A_HUD_HIDDEN) == 0 || replay_new_frame() != 0) {
            ropes_tick();
            objects_draw();
            glare_update();
        }
    }
    rumble_patterns_update((s16)(paused | mem_u16(A_RESULT_SHOWN)));  // 0x8016C010: the HUD held (the result shown)
    scene_depth_update();
    scene_nodes_sort(1);
    hud_draw_all((s16)paused);
    results_page_draw();
    scene_draw();  // No Mercy's scene_draw
    wrestler_models_load_tick();
    gfx_sync(A_CAMS + ((u32)mem_s32(0x801520F4) << 3));
    mem_w32(0x801520F4, mem_u32(0x801520F4) ^ 1);
    mem_w32(0x801520F8, mem_u32(0x801520F8) + 1);
}

// N64 0x800F04B0: stores `id` at 0x8015D962 and, for id >= 0, looks it up with string_get_b; the s16 at 0x8015D960
// becomes the result + 19 when it is under 32 (unsigned 16-bit), -1 otherwise (and -1 for a negative id). Returns 1
// when that value is above 0.
s32 music_select(s16 id) {
    mem_w16(0x8015D962, (u16)id);
    s32 selected_track;
    if (id >= 0) {
        s32 track = string_get_b(id);
        mem_w16(A_MUSIC_SELECTED, (u16)track);  // overwritten below
        if ((u16)track < 32)
            selected_track = track + 19;
        else
            selected_track = -1;
    } else {
        selected_track = -1;
    }
    mem_w16(A_MUSIC_SELECTED, (u16)selected_track);
    return mem_s16(A_MUSIC_SELECTED) > 0;
}

// N64 0x800F051C: the s16 at 0x8015D960 (set by music_select).
s32 music_selected() {
    return mem_s16(A_MUSIC_SELECTED);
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
// No Mercy: wrestler_set_state_free (0x800EB704) (found by this decomp; the group gave no counterpart).
// - There it calls wrestler_set_state, which also saves the previous state and clears more fields.
// - Here the set-state body is this game's wrestler_set_state (0x800F8EE0), copied inline, with its own fields and
//   bits.
void wrestler_set_state_free(Wrestler *w, s32 new_state) {
    u16 old_flags88 = w->flags88;
    u16 old_flags8c = w->flags8c;
    u16 old_flags5c = w->flags5c;
    w->state = (s16)new_state;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    wf<s16>(w, 0x24) = 0;  // ? No Mercy's state_timer, by its place in wrestler_set_state
    w->flags88 = old_flags88 & (u16)~flags88::RunAgain;
    u16 old_flags8a = w->flags8a;
    u16 cleared_flags88 = w->flags88;
    w->flags8c = old_flags8c & (u16)~flags8c::RunStrikeCamera;
    w->flags5c = old_flags5c | flags5c::Busy;
    w->flags8a = old_flags8a & (u16)~flags8a::PushingDazed;
    w->flags88 = cleared_flags88 | flags88::StateSet;
    wrestler_unpair(w);
}

// N64 0x800F9090: puts w and other into their paired states (wrestler_pair_set_state), then sets flags5c
// 0x01 and flags88 0x02 on both.
void wrestler_pair_set_state_move(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b) {
    wrestler_pair_set_state(w, state_a, other, state_b);
    w->flags5c |= flags5c::Busy;      // ? already set by wrestler_pair_set_state; the original sets it again
    other->flags5c |= flags5c::Busy;
    w->flags88 |= flags88::Updated;
    other->flags88 |= flags88::Updated;
}

// N64 0x800F90F0: puts w and other into their paired states (wrestler_pair_set_state), then sets flags88
// 0x01 on both.
void wrestler_pair_set_state_now(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b) {
    wrestler_pair_set_state(w, state_a, other, state_b);
    w->flags88 |= flags88::RunAgain;
    other->flags88 |= flags88::RunAgain;
}

// N64 0x800F9138: starts a two-wrestler state: w goes to state_a and other to state_b.
// - Each from step 0 with state_counter, state_flags and +0x24 cleared, flags88 0x01 off and 0x10 on, flags8c
//   0x10 off, flags5c 0x01 on, flags8a 0x20 off, and unpaired.
// - Both drop out of every record's pair_slot / +0x2C0 (pair_link_clear_others).
// - Then w gets flags88 0x04, pair_other -1 and pair_slot = other's slot; the two become each other's opponent
//   and other's pair_other is w.
void wrestler_pair_set_state(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b) {
    w->state = (s16)state_a;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    wf<s16>(w, 0x24) = 0;
    w->flags88 = (u16)(w->flags88 & (u16)~flags88::RunAgain);
    w->flags8c = (u16)(w->flags8c & (u16)~flags8c::RunStrikeCamera);
    w->flags5c = (u16)(w->flags5c | flags5c::Busy);
    w->flags8a = (u16)(w->flags8a & (u16)~flags8a::PushingDazed);
    w->flags88 = (u16)(w->flags88 | flags88::StateSet);
    wrestler_unpair(w);
    other->state = (s16)state_b;
    other->state_step = 0;
    other->state_counter = 0;
    other->state_flags = 0;
    wf<s16>(other, 0x24) = 0;
    other->flags88 = (u16)(other->flags88 & (u16)~flags88::RunAgain);
    other->flags8c = (u16)(other->flags8c & (u16)~flags8c::RunStrikeCamera);
    other->flags5c = (u16)(other->flags5c | flags5c::Busy);
    other->flags8a = (u16)(other->flags8a & (u16)~flags8a::PushingDazed);
    other->flags88 = (u16)(other->flags88 | flags88::StateSet);
    wrestler_unpair(other);
    pair_link_clear_others(w);
    pair_link_clear_others(other);
    w->flags88 |= flags88::PairLeader;
    w->pair_other = -1;
    w->pair_slot = other->slot;
    w->opponent = other->slot;
    other->opponent = w->slot;
    other->pair_other = w->slot;
}

// N64 0x800F9260: removes w's slot from every live record's pair_slot and +0x2C0 (No Mercy's
// pair_slot2), setting each match to -1; a record left with both -1 loses flags88 0x04. Records with
// +0x18 == -1 (empty slots) are skipped; w's own record is not.
void pair_link_clear_others(Wrestler *w) {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *rec = &g_wrestlers[i];
        if (rec->roster_id == -1)  // an empty slot (No Mercy's roster_id)
            continue;
        if (rec->pair_slot == w->slot)
            rec->pair_slot = -1;
        if (rec->pair_slot2 == w->slot)
            rec->pair_slot2 = -1;
        if (rec->pair_slot != -1)
            continue;
        if (rec->pair_slot2 != rec->pair_slot)
            continue;
        rec->flags88 = (u16)(rec->flags88 & (u16)~flags88::PairLeader);
    }
}

// N64 0x800F9320: the angle and the distance from a's point_120 to b's (line_xz), into
// angle_out / dist_out where they are not null.
void wrestler_angle_dist_to(Wrestler *a, Wrestler *b, s32 *angle_out, f32 *dist_out) {
    struct { f32 dx, dist, dz; s32 angle; } seg;
    line_xz(&a->point_120, &b->point_120, &seg);
    if (angle_out != nullptr)
        *angle_out = seg.angle;
    if (dist_out != nullptr)
        *dist_out = seg.dist;
}

// N64 0x800F9538: sets step_vec to the slide from point_120 to `to` over `frames` frames, x and z
// only (step_xz_over_frames; frames 0 gives the whole distance).
void slide_vector_from_point(Wrestler *w, const Vec3 *to, s32 frames) {
    step_xz_over_frames(&w->point_120, to, frames, &w->step_vec);
}

// N64 0x800F96D0: lists the other live wrestlers by distance from `from`, nearest first, into four
// 12-byte entries {slot, angle, dist} (unused: slot -1).
// - A wrestler counts when its slot index is not w's slot, it has a bit of `mask` in flags88 (any wrestler when
//   mask is 0) and no flags8a 0x40.
// - The angle and distance are line_xz from `from` to its point_120.
void wrestlers_by_distance(Wrestler *w, const Vec3 *from, void *out, u16 mask) {
    // One entry of the list (a stack record of the caller, no address of its own).
    struct Near {
        s32 slot;   // +0x00: the wrestler's slot, -1 unused
        s32 angle;  // +0x04: the angle from `from` (line_xz)
        f32 dist;   // +0x08: the distance from `from` (line_xz)
    };
    static_assert(sizeof(Near) == 12, "Near size");
    Near *entries = (Near *)out;
    for (s32 k = 3; k >= 0; k--)
        entries[k].slot = -1;
    s32 n = 0;
    Near *next = entries;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)  // an empty slot
            continue;
        if (i == w->slot)  // the index against w's slot (not o->slot)
            continue;
        if (mask != 0 && !(mask & o->flags88))
            continue;
        if (o->flags8a & flags8a::Airborne)
            continue;
        struct { f32 dx, dist, dz; s32 angle; } seg;
        line_xz(from, &o->point_120, &seg);
        next->slot = i;
        next->dist = seg.dist;
        next->angle = seg.angle;
        n++;
        next++;
    }
    // Selection sort, nearest first: swaps when a later entry is strictly nearer.
    for (s32 i = 0; i < n - 1; i++) {
        for (s32 j = i + 1; j < n; j++) {
            if (entries[j].dist < entries[i].dist) {
                Near held = entries[i];
                entries[i] = entries[j];
                entries[j] = held;
            }
        }
    }
}

// N64 0x800F98C4: the contact list for the wrestler-against-wrestler push: up to four 44-byte
// entries {slot, angle, dist, Body} for the other live wrestlers w can touch, nearest first (unused:
// slot -1).
// - w's own body goes into entry 3's body.
// - A body is lying_body_axis's (lying) for a wrestler with flags5c 0x200 or flags8a 0x2000, else a 33 x 33
//   ellipse turned by facing round point_120 (with the word at +0xD4).
// - Another wrestler counts when it is not w (by slot), lacks flags8a 0x40, and the two share a flags5c place:
//   w's bits within its 0x78, either has 0x100, w 0x10 with it 0x40, or w 0x40 with it 0x10.
// - Angle and distance are line_xz from w's body centre to its body centre.
void wrestler_contact_list(Wrestler *w, void *out) {
    // One entry of the list (as vp_bounds.cpp's MoveContact; a stack record, no address of its own).
    struct Contact {
        s32 slot;   // +0x00: the other wrestler's slot, -1 unused
        s32 angle;  // +0x04: the angle from w's body centre (line_xz)
        f32 dist;   // +0x08: the distance from w's body centre (line_xz)
        Body body;  // +0x0C: the other wrestler's body
    };
    static_assert(sizeof(Contact) == 44, "Contact size");
    Contact *entries = (Contact *)out;
    for (s32 k = 3; k >= 0; k--)
        entries[k].slot = -1;
    // w's own body, into entry 3.
    if ((w->flags5c & flags5c::Down) || (w->flags8a & flags8a::InMove)) {
        lying_body_axis(w, &entries[3].body, 0);
    } else {
        entries[3].body.ry = 0.0f;
        entries[3].body.angle = w->facing;
        entries[3].body.rx = 33.0f;
        entries[3].body.rz = 33.0f;
        entries[3].body.center = w->point_120;
        entries[3].body.w1c = w->point_120_w;
    }
    s32 n = 0;
    Contact *next = entries;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)  // an empty slot
            continue;
        if (o->slot == w->slot)
            continue;
        u16 other_place = o->flags5c;
        u16 own_place = w->flags5c;
        bool share = (own_place & (other_place & flags5c::AnyPlace)) != 0 ||
                     ((own_place | other_place) & flags5c::BetweenPlaces) != 0 ||
                     ((own_place & flags5c::OnApron) && (other_place & flags5c::RaisedPlace)) ||
                     ((own_place & flags5c::RaisedPlace) && (other_place & flags5c::OnApron));
        if (!share)
            continue;
        if (o->flags8a & flags8a::Airborne)
            continue;
        if ((o->flags5c & flags5c::Down) || (o->flags8a & flags8a::InMove)) {
            lying_body_axis(o, &next->body, 0);
        } else {
            next->body.rx = 33.0f;
            next->body.rz = 33.0f;
            next->body.ry = 0.0f;
            next->body.angle = o->facing;
            next->body.center = o->point_120;
            next->body.w1c = o->point_120_w;
        }
        struct { f32 dx, dist, dz; s32 angle; } seg;
        line_xz(&entries[3].body.center, &next->body.center, &seg);
        next->slot = i;
        next->angle = seg.angle;
        next->dist = seg.dist;
        n++;
        next++;
    }
    // Selection sort, nearest first: swaps when a later entry is strictly nearer.
    for (s32 i = 0; i < n - 1; i++) {
        for (s32 j = i + 1; j < n; j++) {
            if (entries[j].dist < entries[i].dist) {
                Contact held = entries[i];
                entries[i] = entries[j];
                entries[j] = held;
            }
        }
    }
}

// N64 0x800F9CA4: the side (0-3) the d-pad points to.
// - A diagonal (dpad_diagonal_quadrant not -1): exactly 0x900 / 0x500 / 0x600 / 0xA00 give
//   0 / 1 / 2 / 3, kept when the side's angle (0x80153C10) is within -512..1536 of w's facing
//   (angle_diff), else the next side round ((side + 1) & 3).
// - A straight one: exactly 0x800 / 0x100 / 0x400 / 0x200 give 0 / 1 / 2 / 3.
s32 dpad_side_for_facing(Wrestler *w, u16 dpad) {
    u32 bits = dpad;
    s32 side = 0;
    bool set = false;
    if (dpad_diagonal_quadrant((u16)bits) != -1) {
        if (bits == (btn::DUp | btn::DRight)) { side = ring_side::Far; set = true; }
        if (bits == (btn::DDown | btn::DRight)) { side = ring_side::Right; set = true; }
        if (bits == (btn::DDown | btn::DLeft)) { side = ring_side::Near; set = true; }
        if (bits == (btn::DUp | btn::DLeft)) { side = ring_side::Left; set = true; }
        // ? any other value keeps the caller's s1 register (never initialised here)
        if (!set)
            VP_UNDECOMPILED("diagonal d-pad with other bits: the result is the caller's s1 register");
        s32 diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)side), w->facing);  // angle_diff to the side's angle
        if ((u32)(diff + 512) < 2049u)
            return side;
        return (side + 1) & 3;
    }
    if (bits == btn::DUp) { side = ring_side::Far; set = true; }
    if (bits == btn::DRight) { side = ring_side::Right; set = true; }
    if (bits == btn::DDown) { side = ring_side::Near; set = true; }
    if (bits == btn::DLeft) { side = ring_side::Left; set = true; }
    // ? any other value (0, or several straight bits) returns the caller's s1 register
    if (!set)
        VP_UNDECOMPILED("d-pad not one straight direction: the result is the caller's s1 register");
    return side;
}

// N64 0x800F9E7C: the rope rebound animations' slide off the ropes (per-frame tables by anim_frame),
// along w->dir (0 +z, 1 +x, 2 -z, 3 -x): anims 7105 / 7107 on the table at 0x80152420, 7106 / 7108
// on 0x80152438; wrestler_translate moves x and z.
void rope_rebound_slide(Wrestler *w) {
    u32 table;
    switch (w->anim_id) {
    case 7105: case 7107: table = 0x80152420; break;
    case 7106: case 7108: table = 0x80152438; break;
    default:
        // ? the original still calls wrestler_translate, with the vector left unset (stack leftovers)
        VP_UNDECOMPILED("another anim: wrestler_translate by an uninitialised vector");
    }
    Vec3 step = {0.0f, 0.0f, 0.0f};  // step.y is never written by the original; wrestler_translate reads x / z only
    switch (w->dir) {
    case ring_side::Far: step.x = 0.0f; step.z = mem_f32(table + 4u * (u32)(s32)w->anim_frame); break;
    case ring_side::Right: step.z = 0.0f; step.x = mem_f32(table + 4u * (u32)(s32)w->anim_frame); break;
    case ring_side::Near: step.x = 0.0f; step.z = -mem_f32(table + 4u * (u32)(s32)w->anim_frame); break;
    case ring_side::Left: step.z = 0.0f; step.x = -mem_f32(table + 4u * (u32)(s32)w->anim_frame); break;
    default:
        // ? the original still calls wrestler_translate, with the vector left unset (stack leftovers)
        VP_UNDECOMPILED("a direction out of range: wrestler_translate by an uninitialised vector");
    }
    wrestler_translate(w, &step);
}

// N64 0x800FA04C: the opponent switch, with bit 0 of `pressed`.
// - wrestlers_by_distance lists the other wrestlers round the wrestler's point_120 (four entries of
//   three words, the first the slot, -1 for none).
// - The partner and the current opponent are struck off and the first one left becomes the
//   opponent (opponent_changed_stub is told).
// - Returns 1 when the opponent changed.
s32 opponent_switch_nearest(Wrestler *w, u16 pressed) {
    if (!(pressed & btn::CRight))
        return 0;
    s32 list[12];  // 4 x {slot, ?, ?}
    wrestlers_by_distance(w, &w->point_120, list, 0);
    for (s32 i = 0; i < 4; i++) {
        if (list[3 * i] == w->partner)
            list[3 * i] = -1;
        if (list[3 * i] == w->opponent)
            list[3 * i] = -1;
    }
    for (s32 i = 0; i < 4; i++) {
        s32 candidate = list[3 * i];
        if (candidate != -1) {
            w->opponent = candidate;
            opponent_changed_stub((s8)w->slot, (s8)candidate);  // lb of the slot's low byte, the new opponent as a byte
            return 1;
        }
    }
    return 0;
}

// N64 0x800FB76C: with flags8a 0x800, puts the wrestler's pos on its point_120 (x and z) and then on
// the rope line of its ring zone: zone 0 z = 264, 1 x = 264, 2 z = -264, 3 x = -264 (other zones keep
// the point). 1 when it did, else 0.
s32 wrestler_snap_to_rope_line(Wrestler *w) {
    if (!(w->flags8a & flags8a::ApronLine))
        return 0;
    w->pos.x = w->point_120.x;
    w->pos.z = w->point_120.z;
    switch (w->ring_zone) {
    case ring_side::Far: w->pos.z = 264.0f; break;
    case ring_side::Right: w->pos.x = 264.0f; break;
    case ring_side::Near: w->pos.z = -264.0f; break;
    case ring_side::Left: w->pos.x = -264.0f; break;
    }
    return 1;
}

// N64 0x800FB8A8: whether the match lets go of holds now (callers' comments: No Mercy's
// match_can_interrupt): the byte at 0x80175791 with 0x48, or the word at 0x80175848 with 0x200 while
// any wrestler slot is in use (+0x18 not -1).
s32 match_can_interrupt(void) {
    if (mem_u8(0x80175791) & (match_flags1::NextRound | match_flags1::MatchOver))
        return 1;
    u16 arrived = mem_u16(A_RUNIN_FLAGS) & runin_flags::Arrived;
    for (s32 i = 0; i < 4; i++) {
        if (g_wrestlers[i].roster_id == -1)  // an empty slot
            continue;
        if (arrived)
            return 1;
    }
    return 0;
}

// N64 0x800FB940: whether the wrestler may do move `move` (callers' comment: No Mercy's
// move_allowed).
// - Each listed move needs its bit in the attrs move-set word (attrs +0x38, u16) and its place, read
//   from flags78.
// - The springboard / rope moves 102 / 103 / 257 / 262 / 275 also need flags_ee 0x04 and read the
//   other wrestler `o`'s flags5c (flags86 too for 102 / 103).
// - Move 107 and any move not listed: 0.
s32 move_allowed(const Wrestler *w, const Wrestler *o, s32 move) {
    u32 flags = w->flags78;
    u16 set_bit = 0;
    switch (move) {
    case 70:
        if (!(flags & flags78::Lockup) || !(flags & flags78::FinisherMode) || !(flags & flags78::Strong) ||
            (flags & flags78::Rear))
            return 0;
        return (mem_u16(w->attrs + 0x38) & 0x1) != 0;
    case 81:
        if (!(flags & flags78::Lockup) || !(flags & flags78::FinisherMode) || !(flags & flags78::Strong) ||
            !(flags & flags78::Rear))
            return 0;
        return (mem_u16(w->attrs + 0x38) & 0x2) != 0;
    case 71:
        if (!(flags & flags78::Lockup) || !(flags & flags78::FinisherTauntBoost) || !(flags & flags78::Strong) ||
            (flags & flags78::Rear))
            return 0;
        return (mem_u16(w->attrs + 0x38) & 0x4) != 0;
    case 82:
        if (!(flags & flags78::Lockup) || !(flags & flags78::FinisherTauntBoost) || !(flags & flags78::Strong) ||
            !(flags & flags78::Rear))
            return 0;
        return (mem_u16(w->attrs + 0x38) & 0x8) != 0;
    case 147:
        if (!(flags & flags78::DefenderOnApron))
            return 0;
        set_bit = mem_u16(w->attrs + 0x38) & 0x200;
        break;
    case 151:
        if (!(flags & flags78::AttackerOnApron))
            return 0;
        set_bit = mem_u16(w->attrs + 0x38) & 0x400;
        break;
    case 128:
        if (!(flags & flags78::CornerSlumped))
            return 0;
        set_bit = mem_u16(w->attrs + 0x38) & 0x80;
        break;
    case 138:
        if (!(flags & flags78::CornerSlumped))
            return 0;
        if (!(flags & flags78::Rear))
            return 0;
        set_bit = mem_u16(w->attrs + 0x38) & 0x100;
        break;
    case 102:
    case 103: {
        if (!(mem_u16(w->attrs + 0x38) & 0x10))
            return 0;
        if (!(w->flags_ee & flags_ee::FinisherMode))
            return 0;
        u16 other_flags = o->flags5c;
        if (!(other_flags & flags5c::Running))
            return 0;
        if (!(o->flags86 & (flags86::Whipped | flags86::RopeReversal)))
            return 0;
        return (w->flags5c & other_flags & (flags5c::InRing | flags5c::OnFloor)) != 0;
    }
    case 275:
    case 257:
        if (!(mem_u16(w->attrs + 0x38) & (move == 275 ? 0x2000 : 0x800)))
            return 0;
        if (!(w->flags_ee & flags_ee::FinisherMode))
            return 0;
        if (o->flags5c & flags5c::Down)
            return 0;
        return 1;
    case 262:
        if (!(mem_u16(w->attrs + 0x38) & 0x1000))
            return 0;
        if (!(w->flags_ee & flags_ee::FinisherMode))
            return 0;
        return (o->flags5c & flags5c::Down) != 0;  // the opposite of 257 / 275
    default:  // 107 and every other move
        return 0;
    }
    // 147 / 151 / 128 / 138: the move-set bit, then flags78 0x01 and 0x04 both set.
    if (!set_bit)
        return 0;
    return (flags & (flags78::FinisherMode | flags78::Strong)) == (flags78::FinisherMode | flags78::Strong);
}

// N64 0x800FBEF8: under rule 0x10000, unless the byte at 0x80175791 has 0x0C: a pending flags8c
// 0x1800 request goes to point_rule_caption (0x1800: 0, 0x1000: 2, 0x800: 1) and is cleared.
void point_rule_caption_check(Wrestler *w) {
    if (!(g_match_rules & match_rules::PointRule))
        return;
    if (mem_u8(0x80175791) & (match_flags1::RoundTimeUp | match_flags1::NextRound))
        return;
    u16 request = w->flags8c & (flags8c::PointsCaption | flags8c::PointsLow);
    if (request == 0)
        return;
    s32 kind;
    if (request == (flags8c::PointsCaption | flags8c::PointsLow)) {
        kind = 0;
    } else {
        // The original reads +0x60 as one 32-bit word (flags8a and flags8c) and masks the low half.
        u32 word = (u32)w->flags8a << 16 | w->flags8c;
        kind = ((word & (flags8c::PointsCaption | flags8c::PointsLow)) == flags8c::PointsLow) ? 2 : 1;
    }
    point_rule_caption(kind);
    w->flags8c &= (u16)~(flags8c::PointsCaption | flags8c::PointsLow);
}

// N64 0x800FBF90: returns 0 (no callers).
s32 func_800FBF90(void) {
    return 0;
}

// The test the two "friend in a hold" branches of ai_decide_in_ring share: within 15 / 16 / 20
// situations the skill (AI block +0x20) is rolled whole, otherwise halved. Inlined twice in the
// original; it has no address of its own.
static s32 fd3dc_help_chance() {
    s32 situation = mem_s32(blk(0x48));
    if (situation == 15 || situation == 16 || situation == 20)
        return mem_s32(blk(0x20));
    return mem_s32(blk(0x20)) / 2;
}

// N64 0x800FD3DC: the CPU's decider for where-classes 0x01 / 0x02 (ai_choose_mode).
// - ai_decide_tag, then tag out (71).
// - In the ring (block +0x8A 0x02): far from the opponent with block +0x88 0x40 (beyond 170) mode 13;
//   outside rules 0x404 a 20% roll and the trait 0x80175B68 chance (0x801526A0) for 43 unless 36 or
//   37 is among the slot's last ten modes; beyond 170 mode 13.
// - By situation: 26 / 27 ai_decide_wait_or_engage, 21 / 31 ai_decide_in_ring_main, 43
//   ai_decide_ropes, 45 by distance (beyond 170 ai_try_running_attack(1); under 130 the trait
//   0x80175AB8 chance (0x80152694) for 12, else 1; otherwise 58).
// - In the ring with flags_ee 0x04: 58 beyond 130, else 2.
// - Then ai_vs_runner_armed.
// - Then, unless the CPU has attrs +0x30 0x04: a friend (the partner, or slot ^ 2 under type 0x100)
//   held in state 83 (flags78 0x04) by someone: the CPU's own opponent within 160: mode 1; another
//   within 160 in a shared flags5c 0x78 place: ai_press_focus_switch on a skill roll.
// - Then ai_decide_vs_down, against an opponent with flags_ee 0x04 ai_decide_change_area, else
//   ai_decide_standing.
void ai_decide_in_ring() {
    if (ai_decide_tag())
        return;
    if (ai_wants_tag_out(g_ai_self)) {
        ai_set_mode(ai_mode::ApronWalkTowardPartner);
        return;
    }
    if (mem_u16(blk(0x8A)) & 2) {
        if ((mem_u8(blk(0x88)) & 0x40) && 170.0 < (f64)mem_f32(blk(0x60))) {  // the opponent's distance
            ai_set_mode(ai_mode::EvadeAndCounter);
            return;
        }
        if (!(g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)) && chance_check(200)) {
            if (chance_check(mem_s16(0x801526A0 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)))) {
                u32 hist = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;  // this slot's last ten modes
                s32 found = 0;
                for (s32 i = 0; i < 10; i++)
                    if (mem_s16(hist + 2u * (u32)i) == ai_mode::HeadForRing) { found = 1; break; }
                if (!found) {
                    hist = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
                    for (s32 i = 0; i < 10; i++)
                        if (mem_s16(hist + 2u * (u32)i) == ai_mode::HeadForRingAlternate) { found = 1; break; }
                    if (!found) {
                        ai_set_mode(ai_mode::LeaveRingThroughRopes);
                        return;
                    }
                }
            }
            if (170.0 < (f64)mem_f32(blk(0x60))) {
                ai_set_mode(ai_mode::EvadeAndCounter);
                return;
            }
        }
    }
    s32 situation = mem_s32(blk(0x48));
    if ((u32)(situation - 26) < 2) {
        ai_decide_wait_or_engage();
        return;
    }
    if (situation == 21 || situation == 31) {
        ai_decide_in_ring_main();
        return;
    }
    if (situation == 43) {
        if (ai_decide_ropes())
            return;
    }
    if (mem_s32(blk(0x48)) == 45) {
        f64 dist = (f64)mem_f32(blk(0x60));
        if (170.0 < dist) {
            ai_try_running_attack(1);
            return;
        }
        if (dist < 130.0) {
            if (chance_check(mem_s16(0x80152694 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))))
                ai_set_mode(ai_mode::StrikeThenFollowUp);
            else
                ai_set_mode(ai_mode::EngageNearbyOpponent);
            return;
        }
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if ((mem_u16(blk(0x8A)) & 2) && (g_ai_self->flags_ee & flags_ee::FinisherMode)) {
        if (130.0 < (f64)mem_f32(blk(0x60)))
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        else
            ai_set_mode(ai_mode::GrappleApproach);
        return;
    }
    if (ai_vs_runner_armed())
        return;
    Wrestler *self = g_ai_self;
    if (!(mem_u32(self->attrs + 0x30) & 4)) {
        u32 type_bits = g_match_type;
        if (type_bits & (match_type::Singles | match_type::Tag)) {
            s32 ally_slot = 0;  // ? left unset by the original when neither bit is set (cannot happen here)
            if (type_bits & match_type::Singles)
                ally_slot = (s16)(self->slot ^ 2);
            if (type_bits & match_type::Tag)
                ally_slot = g_ai_partner->slot;
            // The original indexes the records through the g_wrestlers pointer at 0x80175A74.
            if ((u32)ally_slot >= 4)
                VP_UNDECOMPILED("friend slot outside g_wrestlers");  // the original does not check
            Wrestler *ally = &g_wrestlers[ally_slot];
            if (!(mem_u32(ally->attrs + 0x30) & 4) && ally->roster_id != -1 && (ally->flags5c & flags5c::InRing) &&
                ally->state == state::GrappleAttempt && (ally->flags78 & flags78::Strong) &&
                !(ally->flags_ee & self->flags_ee & flags_ee::FinisherMode)) {
                Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
                if (self->opponent == ally->opponent) {
                    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's point copy
                    f32 dist = line_xz(&self_point, &opp_point, nullptr);
                    if ((f64)dist < 160.0) {
                        ai_set_mode(ai_mode::EngageNearbyOpponent);
                        return;
                    }
                } else {
                    f32 dist = line_xz(&self_point, &ally->point_120, nullptr);
                    if ((f64)dist < 160.0 && chance_check(fd3dc_help_chance())) {
                        ai_press_focus_switch();
                        return;
                    }
                }
            }
        } else {
            // The original walks the records through the g_wrestlers pointer at 0x80175A74.
            for (s32 i = 0; i < 4; i++) {
                Wrestler *other = &g_wrestlers[i];
                self = g_ai_self;
                if (other->flags_ee & self->flags_ee & flags_ee::FinisherMode)
                    continue;
                if (mem_u32(other->attrs + 0x30) & 4)
                    continue;
                if (other->roster_id == -1)  // an empty slot
                    continue;
                if (other->slot == self->slot)
                    continue;
                if (other->end_flags & end_flags::Out)
                    continue;
                if (other->state != state::GrappleAttempt)
                    continue;
                if (!(other->flags78 & flags78::Strong))
                    continue;
                s32 their_opponent = other->opponent;
                if (their_opponent == self->opponent) {
                    if (!(self->flags5c & g_ai_opp->flags5c & flags5c::AnyPlace))
                        continue;
                    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
                    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
                    f32 dist = line_xz(&self_point, &opp_point, nullptr);
                    if ((f64)dist < 160.0) {
                        ai_set_mode(ai_mode::EngageNearbyOpponent);
                        return;
                    }
                } else {
                    if ((u32)their_opponent >= 4)
                        VP_UNDECOMPILED("held wrestler's opponent outside g_wrestlers");  // the original does not check
                    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
                    f32 dist = line_xz(&self_point, &g_wrestlers[their_opponent].point_120, nullptr);
                    if (!((f64)dist < 160.0))
                        continue;
                    if (!(g_ai_self->flags5c & g_wrestlers[their_opponent].flags5c & flags5c::AnyPlace))
                        continue;
                    if (chance_check(fd3dc_help_chance())) {
                        ai_press_focus_switch();
                        return;
                    }
                }
            }
        }
    }
    if (ai_decide_vs_down())
        return;
    if ((g_ai_opp->flags_ee & flags_ee::FinisherMode) && ai_decide_change_area())
        return;
    ai_decide_standing();
}

// The skill (AI block +0x20) scaled for situation 11: x 1.2 when the opponent has flags78 0x44, else
// x 0.8 (f64, truncated); other situations unscaled. Inlined twice in ai_decide_standing; it has no
// address of its own.
static s32 fdb50_close_chance() {
    s32 chance = mem_s32(blk(0x20));
    if (mem_s32(blk(0x48)) == 11) {
        f64 scale = (g_ai_opp->flags78 & (flags78::Strong | flags78::Running)) ? 1.2 : 0.8;
        chance = (s32)((f64)chance * scale);
    }
    return chance;
}

// N64 0x800FDB50: the CPU's standing decider (callers' comments: No Mercy's ai_decide_standing). The
// function runs to 0x800FE1D8: the symbols 0x800FDC40 and 0x800FE188 are pieces of it.
// - Within 170 of the opponent, armed (flags_ef 0x01) with trait 0x80175B68 3 (or 2 with block +0x8A
//   0x400): against a lying opponent (flags5c 0x01) 35, else on a skill roll situation 15 picks
//   58 / 25 by block +0x84 vs +0x68 and others 12 (70%) / 6, else 51 on a second roll, else 35.
// - Otherwise within 170, by situation: 15 ai_decide_special, 16 / 19 / 20 / 23 / 24
//   ai_decide_vs_lying, 17 / 18 / 25 their deciders, 8 / 11 a scaled skill roll for ai_decide_close
//   (11) / ai_decide_opponent_focused, else the list 0x801526AC on a roll, else 51; 2 nothing.
// - The rest within 170: 60, the list 0x801526E8 in the ring, against a lying opponent 55 (rule
//   0x10000) / 35, else ai_decide_engage_chance.
// - Beyond 170: against a lying opponent 35 / 55 / 58; armed as above 58 (15) / 13 / the list
//   0x801526D0; on a skill roll by situation (60, ai_decide_vs_down_b, 58, the deciders,
//   ai_decide_close / _opponent_focused, the list 0x801526E8, 60, 7).
// - Then three rolls (skill, the trait 0x80175AB8 chance 0x8015270C, 10%) for
//   ai_try_running_attack(1), else the lists 0x80152700 (flags_ee 0x06) / 0x801526E8 (rule 0x10000) /
//   0x801526D0.
void ai_decide_standing() {
    if ((f64)mem_f32(blk(0x60)) < 170.0) {  // the opponent's distance
        if (g_ai_self->flags_ef & flags_ef::HoldingWeapon) {  // holding a weapon
            s8 trait = mem_s8(A_AI_TRAIT_38);
            if ((trait == 2 && (mem_u16(blk(0x8A)) & 0x400)) || trait == 3) {
                if (g_ai_opp->flags5c & flags5c::Busy) {
                    ai_set_mode(ai_mode::WaitAndWatch);
                    return;
                }
                if (chance_check(mem_s32(blk(0x20)))) {
                    if (mem_s32(blk(0x48)) == 15) {
                        if (mem_f32(blk(0x84)) < mem_f32(blk(0x68))) {  // f32 compare
                            ai_set_mode(ai_mode::WalkToDownedOpponent);
                            return;
                        }
                        ai_set_mode(ai_mode::StrikeDownedOpponent);
                        return;
                    }
                    if (chance_check(700)) {  // the piece the symbols call sub_800FDC40
                        ai_set_mode(ai_mode::StrikeThenFollowUp);
                        return;
                    }
                    ai_set_mode(ai_mode::Strike);
                    return;
                }
                if (chance_check(mem_s32(blk(0x20)))) {
                    ai_set_mode(ai_mode::WalkTowardOpponent);
                    return;
                }
                ai_set_mode(ai_mode::WaitAndWatch);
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
            ai_decide_vs_lying();
            return;
        case 17:
            ai_decide_far();
            return;
        case 18:
            ai_decide_far_b();
            return;
        case 25:
            ai_decide_close_b();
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
                ai_pick_mode_weighted(0x801526AC);
                return;
            }
            ai_set_mode(ai_mode::WalkTowardOpponent);
            return;
        default:
            break;
        }
        Wrestler *self = g_ai_self;
        if ((mem_u32(self->attrs + 0x30) & 4) && (mem_u16(blk(0x8A)) & 1) && (self->flags_ee & flags_ee::Special)) {
            ai_set_mode(ai_mode::ApronWaitAndTaunt);
            return;
        }
        if (mem_u16(blk(0x8A)) & 2) {
            ai_pick_mode_weighted(0x801526E8);
            return;
        }
        if (g_ai_opp->flags5c & flags5c::Busy) {
            if (g_match_rules & match_rules::PointRule)
                ai_set_mode(ai_mode::BackAway);
            else
                ai_set_mode(ai_mode::WaitAndWatch);
            return;
        }
        ai_decide_engage_chance();
        return;
    }
    // Beyond 170 (or not a number).
    if (g_ai_opp->flags5c & flags5c::Busy) {
        if (!chance_check(mem_s32(blk(0x20)))) {
            ai_set_mode(ai_mode::WaitAndWatch);
            return;
        }
        if (g_match_rules & match_rules::PointRule) {
            ai_set_mode(ai_mode::BackAway);
            return;
        }
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if (g_ai_self->flags_ef & flags_ef::HoldingWeapon) {
        s8 trait = mem_s8(A_AI_TRAIT_38);
        if ((trait == 2 && (mem_u16(blk(0x8A)) & 0x400)) || trait == 3) {
            if (mem_s32(blk(0x48)) == 15) {
                ai_set_mode(ai_mode::WalkToDownedOpponent);
                return;
            }
            if (chance_check(mem_s32(blk(0x20)))) {
                ai_set_mode(ai_mode::EvadeAndCounter);
                return;
            }
            ai_pick_mode_weighted(0x801526D0);
            return;
        }
    }
    if (chance_check(mem_s32(blk(0x20)))) {
        s32 fall = 0;  // the cases that go on to the closing rolls instead of returning
        switch (mem_s32(blk(0x48))) {  // jump table 0x80155120, situations 2..25
        case 2:
            return;
        case 15: case 16: case 20: {
            Wrestler *self = g_ai_self;
            if (self->flags_ee & flags_ee::Special) {
                ai_set_mode(ai_mode::ApronWaitAndTaunt);
                return;
            }
            if (self->flags5c & flags5c::InRing) {
                if (ai_decide_vs_down_b())
                    return;
            }
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            fall = 1;  // no return: on to the closing rolls
            break;
        }
        case 17: case 19: case 23: case 24:
            ai_decide_far();
            return;
        case 18:
            ai_decide_far_b();
            return;
        case 25:
            ai_decide_close_b();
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
            u16 where = mem_u16(blk(0x8A));
            if (where & 2) {
                ai_pick_mode_weighted(0x801526E8);
                return;
            }
            Wrestler *self = g_ai_self;
            if (mem_u32(self->attrs + 0x30) & 4) {
                if ((where & 1) && (self->flags_ee & flags_ee::Special)) {
                    ai_set_mode(ai_mode::ApronWaitAndTaunt);  // no return: on to the closing rolls
                } else if (chance_check(450)) {
                    ai_set_mode(ai_mode::ShortBlockHold);
                    return;
                }
            }
        }
    }
    if (chance_check(mem_s32(blk(0x20))) &&
        chance_check(mem_s16(0x8015270C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))) && chance_check(100)) {
        ai_try_running_attack(1);
        return;
    }
    // The piece the symbols call sub_800FE188 starts in the test below.
    if (g_ai_self->flags_ee & (flags_ee::Special | flags_ee::FinisherMode))
        ai_pick_mode_weighted(0x80152700);
    else if (g_match_rules & match_rules::PointRule)
        ai_pick_mode_weighted(0x801526E8);
    else
        ai_pick_mode_weighted(0x801526D0);
}

// N64 0x800FDC40: not a function: the symbol table's sub_800FDC40 is the middle of ai_decide_standing
// (0x800FDC40-0x800FDC50: "chance_check(700) passed: ai_set_mode(12)", then the shared epilogue at
// 0x800FE1D0). Nothing to decomp on its own; it is in ai_decide_standing above.

// N64 0x800FE188: not a function: the symbol table's sub_800FE188 is the tail of ai_decide_standing
// (0x800FE188-0x800FE1D8: the flags_ee 0x06 / rule 0x10000 pick of the weighted list 0x80152700 /
// 0x801526E8 / 0x801526D0 and the epilogue). Nothing to decomp on its own; it is in ai_decide_standing above.

// N64 0x800FE1DC: against a finisher-mode opponent, after a skill roll (1 when it set a mode).
// No Mercy: ai_decide_change_area (0x800F2428).
// - One function from 0x800FE1DC to 0x800FE417, which the symbol table cuts into
//   ai_decide_change_area / sub_800FE224 / sub_800FE2C4 / sub_800FE33C (and the unnamed
//   0x800FE2CC-0x800FE33B).
// - Where bit 0x400 (No Mercy 0x100).
// - The "last 5 modes" tests are inline loops over the history 0x8015252C (No Mercy calls
//   ai_mode_recent; written with it here, it reads the same entries).
// - The modes are 112 / 36 / 37 / 51 / 55 and the excluded ones 42 / 43 (No Mercy 101 / 33 / 34 / 41 /
//   45, excluded 35 / 36); the tables are this game's.
// - With where-class 0x400 (block +0x8A), the two ring zones (block +0x42 / +0x54) different and the
//   perceived distance (block +0x60) beyond 200: unarmed (flags_ef 0x01 clear) the weapon chance
//   (0x80152724 by trait +38 times the f32 0x8015273C by attrs +6) for mode 112; else the trait +38
//   chance (0x80152730), unless 42 or 43 is among the last 5 modes, for 50% 36 / 37.
// - Then, with flags_e9 0x03 clear, the trait +37 chance (0x80152718) for 25% 51, else 55.
s32 ai_decide_change_area() {
    Wrestler *self = g_ai_self;
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        return 0;
    if ((mem_u16(blk(0x8A)) & 0x400) && mem_s16(blk(0x42)) != mem_s16(blk(0x54)) &&
        200.0 < (f64)mem_f32(blk(0x60))) {  // the perceived distance to the opponent
        if (!(self->flags_ef & flags_ef::HoldingWeapon) &&  // not holding a weapon
            chance_check((s16)(s32)((f32)mem_s16(0x80152724 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) *
                                    mem_f32(0x8015273C + 4u * (u32)(s32)mem_s8(self->attrs + 6))))) {
            ai_set_mode(ai_mode::WalkToArea);
            return 1;
        }
        // The original inlines both history tests (first 5 of 0x8015252C + 20 x slot).
        if (chance_check(mem_s16(0x80152730 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) &&  // trait +38
            !ai_mode_recent(ai_mode::DropOffApron, 5) && !ai_mode_recent(ai_mode::LeaveRingThroughRopes, 5)) {
            ai_set_mode(chance_check(500) ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate);
            return 1;
        }
    }
    if (!(self->flags_e9 & (flags_e9::RingsideAlly | flags_e9::RunIn)) &&
        chance_check(mem_s16(0x80152718 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
        ai_set_mode(chance_check(250) ? ai_mode::WalkTowardOpponent : ai_mode::BackAway);
        return 1;
    }
    return 0;
}

// N64 0x800FE224: no code of its own: the middle of ai_decide_change_area (0x800FE224-0x800FE2C3, the
// distance test and the weapon chance for mode 112). Decompiled there.

// N64 0x800FE2C4: no code of its own: a branch stub inside ai_decide_change_area (mode 42 found in the
// history: `j 0x800FE340` with v0 = 1). Decompiled there.

// N64 0x800FE33C: no code of its own: the tail of ai_decide_change_area (0x800FE33C-0x800FE417: the mode 43
// history test, the 36 / 37 roll, the flags_e9 / trait +37 roll for 51 / 55 and the epilogue).
// Decompiled there.

// N64 0x800FE424: no code of its own: 0x800FE424-0x800FE48F of ai_decide_engage_chance (the rule
// 0x10000 rate pick 0x80152778 / 0x80152764 and skill x rate). Already decompiled in vp_ai.cpp.

// N64 0x8010057C: a decider for where-class 0x100 / 0x200 (ai_choose_mode).
// - The floor-timeout and tag deciders first.
// - A marked CPU (flags_e9 0x01) at a line-up opponent (flags_e9 0x02, flags_f1 0x02): 37.
// - Situation 26 / 27: ai_decide_wait_or_engage.
// - (Dead history tests: state 15 in its last 10, 120 / 157 in the opponent's last 16 counted as
//   negative, then a rand_pool_next 36 / 37 / on.)
// - After a skill roll (else the list 0x801528A4): legal (flags_e9 0x08) armed with trait +38 at 3
//   at an opponent with flags5c 0x08: 37; legal with SPECIAL (flags_ee 0x02): 50% 36 / 37.
// - Within 160: not situation 15, the opponent's flags5c 0x03 clear and the +38 chance (0x801528E8):
//   at an opponent with 0x08, or with 0x10 failing the trait +34 chance (0x80152900), mode 1 when
//   unarmed; with 0x10 and that chance 12 in situation 16, else 6; with neither nothing.
//   Otherwise the +38 chance (0x801528DC) doubled in situation 15 / 16 / 20 or halved elsewhere for
//   50% 36 / 37, and in situation 8 against an opponent targeting it the +37 chance (0x801528F4) for
//   56, else 57; otherwise the list 0x801528C4.
// - Beyond 160: an opponent with flags5c 0x10 and not 0x05 in the same ring zone beyond 220 with the
//   +37 chance: 13.
// - Then unarmed the weapon chance (0x801528D0 x 0x80152914 by attrs +6, zero with end_flags 0x01
//   or, under block +0x88 0x20, no apron_walk_dpad) for 112; the +38 chance (0x801528DC) for 50%
//   36 / 37; unarmed the trait 0x80175B52 chance (0x8015290C) for 48; else the list 0x801528A4.
void ai_decide_floor_vs_ring() {
    s32 roll;
    if (ai_decide_floor_timeout())
        return;
    if (ai_decide_tag())
        return;
    if ((g_ai_self->flags_e9 & flags_e9::RingsideAlly) && (g_ai_opp->flags_e9 & flags_e9::RunIn) &&
        (g_ai_opp->flags_f1 & flags_f1::FreshRunIn))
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
        roll = rand_pool_next();
        if (roll < 400) {
            if (roll < 200)
                goto set36;
            goto set37;
        }
    }
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        goto fallback;
    if (g_ai_self->flags_e9 & flags_e9::Legal) {  // the legal man
        if ((g_ai_self->flags_ef & flags_ef::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3 &&
            (g_ai_opp->flags5c & flags5c::InRing))
            goto set37;
        if (g_ai_self->flags_ee & flags_ee::Special)  // SPECIAL
            goto roll36;
    }
    {
        f64 dist = (f64)mem_f32(blk(0x60));  // the perceived distance to the opponent
        if (dist < 160.0) {
            s32 chance = mem_s16(0x801528E8 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));  // trait +38
            if (mem_s32(blk(0x48)) != 15 && !(g_ai_opp->flags5c & 3) && chance_check(chance)) {
                u16 opp_flags = g_ai_opp->flags5c;
                if (!(opp_flags & flags5c::InRing)) {
                    if (!(opp_flags & flags5c::OnApron))
                        return;
                    if (chance_check(mem_s16(0x80152900 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34)))) {  // trait +34
                        ai_set_mode(mem_s32(blk(0x48)) == 16 ? ai_mode::StrikeThenFollowUp : ai_mode::Strike);
                        return;
                    }
                }
                if (g_ai_self->flags_ef & flags_ef::HoldingWeapon)
                    return;
                ai_set_mode(ai_mode::EngageNearbyOpponent);
                return;
            }
            s32 situation = mem_s32(blk(0x48));
            chance = mem_s16(0x801528DC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));  // trait +38
            if (situation == 15 || situation == 16 || situation == 20) {
                if (chance_check(chance << 1))
                    goto roll36;
            } else if (situation == 8) {
                if (g_ai_opp->opponent == g_ai_self->slot) {  // the opponent is after the CPU
                    ai_set_mode(chance_check(mem_s16(0x801528F4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))) ? ai_mode::HoldBlock : ai_mode::BlockDive);
                    return;
                }
            } else {
                if (chance_check(chance / 2))  // the original: (chance + sign) >> 1
                    goto roll36;
            }
            ai_pick_mode_weighted(0x801528C4);
            return;
        }
        u16 opp_flags = g_ai_opp->flags5c;
        if (!(opp_flags & (flags5c::Busy | flags5c::Aerial)) && (opp_flags & flags5c::OnApron) &&
            mem_s16(blk(0x42)) == mem_s16(blk(0x54)) && 220.0 < dist &&
            chance_check(mem_s16(0x801528F4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
            ai_set_mode(ai_mode::EvadeAndCounter);
            return;
        }
    }
    if (!(g_ai_self->flags_ef & flags_ef::HoldingWeapon)) {  // not holding a weapon
        s32 chance = (s16)(s32)((f32)mem_s16(0x801528D0 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) *
                                mem_f32(0x80152914 + 4u * (u32)(s32)mem_s8(g_ai_self->attrs + 6)));
        if (g_ai_self->end_flags & end_flags::Out)
            chance = 0;
        if ((mem_u8(blk(0x88)) & 0x20) && !apron_walk_dpad(g_ai_self->slot))
            chance = 0;
        if (chance_check(chance)) {
            ai_set_mode(ai_mode::WalkToArea);
            return;
        }
    }
    if (chance_check(mem_s16(0x801528DC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))))  // trait +38
        goto roll36;
    if (!(g_ai_self->flags_ef & flags_ef::HoldingWeapon) &&
        chance_check(mem_s16(0x8015290C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
        ai_set_mode(ai_mode::TauntUnlessMeterMode);
        return;
    }
fallback:
    ai_pick_mode_weighted(0x801528A4);
    return;
roll36:
    if (!chance_check(500))
        goto set37;
set36:
    ai_set_mode(ai_mode::HeadForRing);
    return;
set37:
    ai_set_mode(ai_mode::HeadForRingAlternate);
}

// N64 0x80100BD0: a decider for where-class 0x20 (ai_choose_mode).
// - Under rule 0x400 the legal man (flags_e9 0x08): 36.
// - Then ai_decide_tag.
// - In the opponent's ring zone (+0x82) within 170: 30% 6; on the apron side (flags5c 0x10) with
//   block +0x88 0x20 and ai_apron_walk: 70; then on a 30% roll the trait +38 chance (0x80152924) for
//   42 unless 36 / 37 is among the last 10 modes, else 36 unless 42 / 43 is; failing those 15% 66.
// - In the opponent's ring zone, farther: the +38 chance for 42 (not after 36 / 37), 15% 66, else
//   36 unless 42 / 43 was recent.
// - In another ring zone: the +38 chance for 42 (not after 36 / 37), else the legal man 36.
void ai_decide_apron_vs_apron() {
    if ((g_match_rules & match_rules::OverTheTop) && (g_ai_self->flags_e9 & flags_e9::Legal)) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (ai_decide_tag())
        return;
    // The original inlines every history test (first 10 of 0x8015252C + 20 x slot).
    if (g_ai_self->ring_zone == g_ai_opp->ring_zone) {
        if ((f64)mem_f32(blk(0x60)) < 170.0) {  // the perceived distance to the opponent
            if (chance_check(300)) {
                ai_set_mode(ai_mode::Strike);
                return;
            }
            if ((g_ai_self->flags5c & flags5c::OnApron) && (mem_u8(blk(0x88)) & 0x20) && ai_apron_walk()) {
                ai_set_mode(ai_mode::WalkRandomlyByZone);
                return;
            }
            if (chance_check(300)) {
                if (chance_check(mem_s16(0x80152924 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) &&
                    !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
                    ai_set_mode(ai_mode::DropOffApron);
                    return;
                }
                if (!ai_mode_recent(ai_mode::DropOffApron, 10) && !ai_mode_recent(ai_mode::LeaveRingThroughRopes, 10)) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
            }
            if (chance_check(150))
                ai_set_mode(ai_mode::DodgeDive);
            return;
        }
        if (chance_check(mem_s16(0x80152924 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) &&
            !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
            ai_set_mode(ai_mode::DropOffApron);
            return;
        }
        if (chance_check(150)) {
            ai_set_mode(ai_mode::DodgeDive);
            return;
        }
        if (!ai_mode_recent(ai_mode::DropOffApron, 10) && !ai_mode_recent(ai_mode::LeaveRingThroughRopes, 10))
            ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (chance_check(mem_s16(0x80152924 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) &&
        !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
        ai_set_mode(ai_mode::DropOffApron);
        return;
    }
    if (g_ai_self->flags_e9 & flags_e9::Legal)
        ai_set_mode(ai_mode::HeadForRing);
}

// N64 0x80101334: a decider for where-class 0x08 (ai_choose_mode, with the byte 0x800B5D14 == 4).
// - After ai_decide_tag: chance A (0x80152944) and B (0x80152950, +100 under rule 0x100) by trait
//   +38, both x1.5 in finisher mode (flags_ee 0x04) and x0.5 against a finisher-mode opponent; B x0.5
//   x the count of state 27 in the opponent's last 16 states when 3+.
// - After a skill roll (else the list 0x8015257C), by the opponent's situation: 11 against an
//   opponent targeting it within 160: 24; 2 / 8 the same: an armed opponent the list 0x80152930,
//   else 7; 26 / 27 ai_decide_wait_or_engage; 15, 16, 20 (+200 on A with ai_trait_flag2) and the rest
//   count the climb moves (attrs +0x34 / +0x38 bits, by finisher mode).
// - Passing A with the opponent's point z (0x80175B48) under 428: one climb move
//   ai_try_corner_climb; two 47; three 50% the climb, else 47.
// - Then, not situation 15 and the opponent's flags5c 0x01 clear: within 160 the trait +37 chance
//   (0x80152590) and the +34 chance (0x8015259C) for 12 / 6 (an 850 / 200 / 600 roll by situation;
//   nothing at flags5c 0x04), failing +34 mode 1 (not at flags5c 0x02); beyond 170, not at 0x04,
//   with dpad_held 0x400 30% 13.
// - Then with its own point z (0x8016C198) under 200 unarmed the trait 0x80175B52 chance
//   (0x801525B0) for 59; chance B for 44 unless 38 / 39 is among the last 10 modes; else the list
//   0x8015257C.
void ai_decide_ring_vs_area40() {
    if (ai_decide_tag())
        return;
    s32 trait = mem_s8(A_AI_TRAIT_38);  // trait +38
    s32 chance_a = mem_s16(0x80152944 + 2u * (u32)trait);
    s32 chance_b = mem_s16(0x80152950 + 2u * (u32)trait);
    if (g_match_rules & match_rules::FallsCountAnywhere)
        chance_b += 100;
    if (g_ai_self->flags_ee & flags_ee::FinisherMode) {  // finisher mode
        chance_b = (s32)((f64)chance_b * 1.5);
        chance_a = (s32)((f64)chance_a * 1.5);
    }
    if (g_ai_opp->flags_ee & flags_ee::FinisherMode) {
        chance_b = (s32)((f64)chance_b * 0.5);
        chance_a = (s32)((f64)chance_a * 0.5);
    }
    // The original counts inline (state 27 in the opponent's first 16 history entries, 0x80175798).
    s32 count27 = ai_history_count(g_ai_opp->slot, 27, 16, 0);
    if (count27 >= 3)
        chance_b = (s32)((f64)chance_b * 0.5 * (f64)count27);
    s32 climb = 0;  // the climb moves the CPU has: +1 / +2 by bit
    s32 trait_flag = ai_trait_flag2();
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        goto fallback;
    switch (mem_s32(blk(0x48))) {  // the opponent's situation
    case 11:
        if (g_ai_opp->opponent == g_ai_self->slot && (f64)mem_f32(blk(0x60)) < 160.0) {
            ai_set_mode(ai_mode::PressLButton);
            return;
        }
        break;
    case 2:
    case 8:
        if (g_ai_opp->opponent == g_ai_self->slot && (f64)mem_f32(blk(0x60)) < 160.0) {
            if (g_ai_opp->flags_ef & flags_ef::HoldingWeapon)  // the opponent holds a weapon
                ai_pick_mode_weighted(0x80152930);
            else
                ai_set_mode(ai_mode::ShortBlockHold);
            return;
        }
        break;
    case 26:
    case 27:
        ai_decide_wait_or_engage();
        return;
    case 15:
        if (trait_flag)
            chance_a += 200;
        if (g_ai_self->flags_ee & flags_ee::FinisherMode) {
            climb += (mem_u16(g_ai_self->attrs + 0x38) & 0x1000) != 0;
        } else {
            u32 move_set = mem_u32(g_ai_self->attrs + 0x34);
            climb += (move_set & 0x40) != 0;
            if (move_set & 0x40000)
                climb += 2;
        }
        break;
    default: {
        s32 situation = mem_s32(blk(0x48));
        if ((situation == 16 || situation == 20) && trait_flag)
            chance_a += 200;
        u32 second_move;
        if (g_ai_self->flags_ee & flags_ee::FinisherMode) {
            u16 move_set = mem_u16(g_ai_self->attrs + 0x38);
            climb += (move_set & 0x800) != 0;
            second_move = move_set & 0x2000;
        } else {
            u32 move_set = mem_u32(g_ai_self->attrs + 0x34);
            climb += (move_set & 0x20) != 0;
            second_move = move_set & 0x20000;
        }
        if (second_move)
            climb += 2;
        break;
    }
    }
    if (chance_check(chance_a) && (f64)mem_f32(A_AI_OPP_POINT_Z) < 428.0) {  // z of the opponent's point copy
        if (climb == 1) {
            if (ai_try_corner_climb())
                return;
        } else if (climb == 2) {
            ai_set_mode(ai_mode::WalkToOpponentOnRaisedPlace);
            return;
        } else if (climb == 3) {
            if (!chance_check(500) || !ai_try_corner_climb())
                ai_set_mode(ai_mode::WalkToOpponentOnRaisedPlace);
            return;
        }
    }
    if (mem_s32(blk(0x48)) != 15 && !(g_ai_opp->flags5c & flags5c::Busy)) {
        u16 opp_flags = g_ai_opp->flags5c;
        f64 dist = (f64)mem_f32(blk(0x60));  // the perceived distance to the opponent
        if (dist < 160.0) {
            if (chance_check(mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
                if (chance_check(mem_s16(A_AI_AREA40_T34_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34)))) {  // trait +34
                    if (!(g_ai_opp->flags5c & flags5c::Aerial)) {
                        s32 situation = mem_s32(blk(0x48));
                        s32 chance;
                        if (situation == 16)
                            chance = 850;
                        else if (situation < 16)
                            chance = 200;
                        else if (situation < 19)
                            chance = 600;
                        else
                            chance = 200;
                        ai_set_mode(chance_check(chance) ? ai_mode::StrikeThenFollowUp : ai_mode::Strike);
                        return;
                    }
                } else if (!(g_ai_opp->flags5c & 2)) {
                    ai_set_mode(ai_mode::EngageNearbyOpponent);
                    return;
                }
            }
        } else if (170.0 < dist && !(opp_flags & flags5c::Aerial) && (g_ai_opp->dpad_held & 0x400) &&
                   chance_check(300)) {
            // ? dpad_held bit 0x400 of the opponent: what it means here is not known
            ai_set_mode(ai_mode::EvadeAndCounter);
            return;
        }
    }
    if ((f64)mem_f32(A_AI_SELF_POINT_Z) < 200.0 && !(g_ai_self->flags_ef & flags_ef::HoldingWeapon) &&  // z of the CPU's point copy
        chance_check(mem_s16(A_AI_AREA40_T39_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
        ai_set_mode(ai_mode::ApronWait);
        return;
    }
    // The original inlines both history tests (first 10 of 0x8015252C + 20 x slot).
    if (chance_check(chance_b) && !ai_mode_recent(ai_mode::HeadForRingFromRaisedPlace, 10) && !ai_mode_recent(ai_mode::HeadForRingFromRaisedPlaceAlternate, 10)) {
        ai_set_mode(ai_mode::LeaveRingTowardRaisedPlace);
        return;
    }
fallback:
    ai_pick_mode_weighted(A_AI_AREA40_LIST);
}

// No address of its own: the state-history count the deciders below write out inline (the first n
// entries of the slot's state history, 0x80175798 + 32 x slot, equal to `value`). The callers test
// the count with < 0 / >= 0, so those tests always come out the same way (count >= 0).
static s32 unsorted08_state_history_count(s32 slot, s32 value, s32 n) {
    s32 count = 0;
    u32 hist = A_STATE_HISTORY + 32u * (u32)slot;
    for (s32 i = 0; i < n; i++)
        count += mem_s16(hist + 2u * (u32)i) == value;
    return count;
}

// N64 0x80101CAC: the CPU's choice for where-class 0x800 (ai_choose_mode, with the byte 0x800B5D14
// == 4).
// - The floor time-out and ai_decide_tag first.
// - A following wrestler (flags_e9 0x01) at a line-up opponent with flags_f1 0x02: 37.
// - Then (history counts that always pass) an armed CPU (flags_ef 0x01) with trait +38 == 3 at an
//   opponent in the ring (flags5c 0x08): 41; with SPECIAL (flags_ee 0x02) 50% 40, else 41.
// - In another ring zone than the opponent: an unarmed CPU the trait +38 chance
//   (0x8015295C) x the attribute scale (0x801525B8 by attrs +6) for 112 (zero once finished,
//   end_flags 0x01, and with the walk flag when apron_walk_dpad says no), the trait +39 chance
//   (0x801525B0) for 59, else 36.
// - Same zone: a skill roll (failing: the list 0x8015257C); unless the situation is 15 or the
//   opponent has flags5c 0x01, the trait +37 chance (0x80152590): then the trait +34 chance
//   (0x8015259C) within 160 a strike (6; 12 armed in situation 16), beyond 170 armed mode 13 when
//   the opponent's d-pad word at +0xA4 holds 0x100 (quarter 0) / 0x200 (quarter 3); without the +34
//   chance, within 160 unarmed at an opponent without flags5c 0x02: 1.
// - Then by the situation: 8 within 160 at an unarmed opponent the trait +37 chance (0x80152590) for
//   56, else 57; 15 / 16 / 20 a finished CPU within 160 at an opponent without flags5c 0x02: 1 (not
//   finished: 50% 40, else 41); 27 ai_decide_wait_or_engage; others 20% then 50% 40 / 41, else the
//   list.
void ai_decide_floor_vs_area40() {
    if (ai_decide_floor_timeout())
        return;
    if (ai_decide_tag())
        return;
    bool roll_40_41 = false;  // L80101D24: 50% mode 40, else 41
    // State 0x0F among the CPU's last ten states: count < 0 never holds.
    if (unsorted08_state_history_count(g_ai_self->slot, 0x0F, 10) < 0) {
        roll_40_41 = true;
    } else {
        if ((g_ai_self->flags_e9 & flags_e9::RingsideAlly) && (g_ai_opp->flags_e9 & flags_e9::RunIn) &&
            (g_ai_opp->flags_f1 & flags_f1::FreshRunIn)) {
            ai_set_mode(ai_mode::HeadForRingAlternate);
            return;
        }
        // States 0x78 / 0x9D among the opponent's last 16: count < 0 never holds.
        bool rand_roll = unsorted08_state_history_count(g_ai_opp->slot, 0x78, 16) < 0 ||
                         unsorted08_state_history_count(g_ai_opp->slot, 0x9D, 16) < 0;
        if (rand_roll) {
            s32 roll = rand_pool_next();
            if (roll < 200) {
                if (roll < 100)
                    ai_set_mode(ai_mode::HeadForRaisedPlace);
                else
                    ai_set_mode(ai_mode::HeadForRaisedPlaceAlternate);
                return;
            }
        }
        // trait +38 at 0x80175B68
        if ((g_ai_self->flags_ef & flags_ef::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3 &&
            (g_ai_opp->flags5c & flags5c::InRing)) {
            ai_set_mode(ai_mode::HeadForRaisedPlaceAlternate);
            return;
        }
        if (g_ai_self->flags_ee & flags_ee::Special)  // SPECIAL
            roll_40_41 = true;
    }
    if (roll_40_41) {
        if (chance_check(500))
            ai_set_mode(ai_mode::HeadForRaisedPlace);
        else
            ai_set_mode(ai_mode::HeadForRaisedPlaceAlternate);
        return;
    }
    Wrestler *self = g_ai_self;
    if (mem_s16(blk(0x42)) != mem_s16(blk(0x54))) {  // own ring zone vs the opponent's
        if (self->flags_ef & flags_ef::HoldingWeapon) {  // armed
            ai_set_mode(ai_mode::HeadForRing);
            return;
        }
        // trait +38 chance x the attribute record's scale (0x801525B8 by its s8 at +6), in f32
        f32 scale = mem_f32(A_AI_AREA40_ATTR_SCALE + 4u * (u32)(s32)mem_s8(self->attrs + 6));
        s32 chance = (s16)(s32)((f32)mem_s16(0x8015295C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) * scale);
        chance &= -(s32)((self->end_flags & end_flags::Out) == 0);  // 0 once finished
        if (mem_u8(blk(0x88)) & 0x20)  // AI flags: the walk flag
            chance &= -(s32)(apron_walk_dpad(self->slot) != 0);
        if (chance_check(chance)) {
            ai_set_mode(ai_mode::WalkToArea);
            return;
        }
        // trait +39 at 0x80175B52
        if (chance_check(mem_s16(A_AI_AREA40_T39_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
            ai_set_mode(ai_mode::ApronWait);  // No Mercy's ApronWait here
            return;
        }
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    // trait +37 at 0x80175AB8
    s32 chance37 = mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37));
    if (mem_s32(blk(0x48)) != 15 && !(g_ai_opp->flags5c & flags5c::Busy) && chance_check(chance37)) {
        // trait +34 at 0x8016C440
        if (chance_check(mem_s16(A_AI_AREA40_T34_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34)))) {
            if (!(g_ai_opp->flags5c & flags5c::Aerial)) {
                f64 dist = (f64)mem_f32(blk(0x60));  // perceived distance
                if (dist < 160.0) {
                    if ((g_ai_self->flags_ef & flags_ef::HoldingWeapon) && mem_s32(blk(0x48)) == 16)
                        ai_set_mode(ai_mode::StrikeThenFollowUp);
                    else
                        ai_set_mode(ai_mode::Strike);  // Strike
                    return;
                }
                if ((g_ai_self->flags_ef & flags_ef::HoldingWeapon) && 170.0 < dist) {
                    s16 quarter = mem_s16(blk(0x40));  // the CPU's ring quarter
                    // The asm reads the halfword at +0xA4: the upper half of the s32 dpad_held.
                    u16 dpad_upper = (u16)((u32)g_ai_opp->dpad_held >> 16);
                    bool known = true;
                    u16 mask = 0;
                    if (quarter == 0)
                        mask = 256;
                    else if (quarter == 3)
                        mask = 512;
                    else
                        known = false;  // ? quarters 1 / 2: the original uses s1 unset (the caller's s1)
                    if (!known && dpad_upper != 0)
                        VP_UNDECOMPILED("mode 13 mask for quarter 1 / 2 is the caller's s1");
                    if (dpad_upper & mask) {
                        ai_set_mode(ai_mode::EvadeAndCounter);
                        return;
                    }
                }
            }
        } else {
            if ((f64)mem_f32(blk(0x60)) < 160.0 && !(g_ai_self->flags_ef & flags_ef::HoldingWeapon) && !(g_ai_opp->flags5c & 2)) {
                ai_set_mode(ai_mode::EngageNearbyOpponent);  // EngageNearbyOpponent
                return;
            }
        }
    }
    // jump table 0x80155400, by the opponent's situation - 8
    switch (mem_s32(blk(0x48))) {
    case 8:
        if (!((f64)mem_f32(blk(0x60)) < 160.0) || (g_ai_opp->flags_ef & flags_ef::HoldingWeapon)) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        if (chance_check(mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))))
            ai_set_mode(ai_mode::HoldBlock);
        else
            ai_set_mode(ai_mode::BlockDive);
        return;
    case 15:
    case 16:
    case 20:
        if (!(g_ai_self->end_flags & end_flags::Out)) {
            if (chance_check(500))
                ai_set_mode(ai_mode::HeadForRaisedPlace);
            else
                ai_set_mode(ai_mode::HeadForRaisedPlaceAlternate);
            return;
        }
        if (!((f64)mem_f32(blk(0x60)) < 160.0))
            return;
        if (g_ai_opp->flags5c & 2)
            return;
        ai_set_mode(ai_mode::EngageNearbyOpponent);
        return;
    case 27:
        ai_decide_wait_or_engage();
        return;
    default:
        if (!chance_check(200)) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        if (chance_check(500))
            ai_set_mode(ai_mode::HeadForRaisedPlace);
        else
            ai_set_mode(ai_mode::HeadForRaisedPlaceAlternate);
        return;
    }
}

// N64 0x8010232C: the CPU's choice for where-class 0x1000 (ai_choose_mode, with 0x800B5D14 == 4).
// - A finished CPU (end_flags 0x01): 45.
// - ai_decide_tag; with the walk flag ai_decide_apron_side.
// - A following wrestler at a line-up opponent with flags_f1 0x02: 39; (history counts that always
//   pass).
// - Then a skill roll (failing: the list 0x8015257C).
// - The legal man (flags_e9 0x08) armed with trait +38 == 3, or with SPECIAL: 39.
// - By the situation:
//   - 8 / 11: an opponent targeting the CPU within 160, the trait +35 / +36 chance (0x801525A8) for
//     7 / 24, else the list;
//   - 26 / 27: ai_decide_wait_or_engage;
//   - 15: with the opponent's point z beyond 100 ai_try_ground_move(2), else 39.
// - Others a 50% roll (100% in situations 16 / 20):
//   - within 160 at an opponent without flags5c 0x01, the trait +37 then +34 chances for a strike
//     (6; 12 in situation 16) unless flags5c 0x04, or mode 1 unless flags5c 0x02;
//   - z beyond 100: ai_try_run_at_dazed_opponent;
//   - beyond 170 with |x| under 140 at an opponent holding d-pad bit 0x800: mode 13;
//   - else 39 unless 44 was among its last ten modes.
// - A failed roll or a recent 44: unarmed, the trait +38 chance (0x80152968) for 112, the trait +39
//   chance (0x801525B0) for 59, else the list.
void ai_decide_area40_vs_ring() {
    if (g_ai_self->end_flags & end_flags::Out) {
        ai_set_mode(ai_mode::LeaveRaisedPlaceToFloor);
        return;
    }
    if (ai_decide_tag())
        return;
    if (mem_u8(blk(0x88)) & 0x20) {  // AI flags: the walk flag
        ai_decide_apron_side();
        return;
    }
    bool mode_39 = false;  // L801028C8
    if ((g_ai_self->flags_e9 & flags_e9::RingsideAlly) && (g_ai_opp->flags_e9 & flags_e9::RunIn) &&
        (g_ai_opp->flags_f1 & flags_f1::FreshRunIn))
        mode_39 = true;
    // State 0x0F among the CPU's last ten states: count < 0 never holds.
    else if (unsorted08_state_history_count(g_ai_self->slot, 0x0F, 10) < 0)
        mode_39 = true;
    else if ((unsorted08_state_history_count(g_ai_opp->slot, 0x78, 16) < 0 ||
              unsorted08_state_history_count(g_ai_opp->slot, 0x9D, 16) < 0) &&
             chance_check(400))
        mode_39 = true;
    if (mode_39) {
        ai_set_mode(ai_mode::HeadForRingFromRaisedPlaceAlternate);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    {
        const Wrestler *self = g_ai_self;
        if (self->flags_e9 & flags_e9::Legal) {  // the legal man
            // trait +38 at 0x80175B68
            if (((self->flags_ef & flags_ef::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3) ||
                (g_ai_self->flags_ee & flags_ee::Special)) {
                ai_set_mode(ai_mode::HeadForRingFromRaisedPlaceAlternate);
                return;
            }
        }
    }
    s32 engage_chance = 500;
    bool fallback = false;  // L801028D8
    // jump table 0x80155460, by the opponent's situation - 8
    switch (mem_s32(blk(0x48))) {
    case 8:
        if (g_ai_opp->opponent != g_ai_self->slot || !((f64)mem_f32(blk(0x60)) < 160.0)) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        // trait +35 at 0x80175140
        if (!chance_check(mem_s16(A_AI_AREA40_T35_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35)))) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        ai_set_mode(ai_mode::ShortBlockHold);
        return;
    case 11:
        if (g_ai_opp->opponent != g_ai_self->slot || !((f64)mem_f32(blk(0x60)) < 160.0)) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        // trait +36 at 0x80175B69; the same table as case 8
        if (!chance_check(mem_s16(A_AI_AREA40_T35_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_36)))) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        ai_set_mode(ai_mode::PressLButton);
        return;
    case 26:
    case 27:
        ai_decide_wait_or_engage();
        return;
    case 15:
        // z of the opponent's point copy (0x80175B40)
        if (100.0 < (f64)mem_f32(A_AI_OPP_POINT_Z) && ai_try_ground_move(2))
            return;
        ai_set_mode(ai_mode::HeadForRingFromRaisedPlaceAlternate);
        return;
    case 16:
    case 20:
        engage_chance = 1000;
        break;
    default:
        break;
    }
    if (!chance_check(engage_chance)) {
        fallback = true;
    } else {
        if ((f64)mem_f32(blk(0x60)) < 160.0 && !(g_ai_opp->flags5c & flags5c::Busy) &&
            chance_check(mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
            // trait +34 at 0x8016C440
            if (chance_check(mem_s16(A_AI_AREA40_T34_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34))) &&
                !(g_ai_opp->flags5c & flags5c::Aerial)) {
                if (mem_s32(blk(0x48)) == 16)
                    ai_set_mode(ai_mode::StrikeThenFollowUp);
                else
                    ai_set_mode(ai_mode::Strike);  // Strike
                return;
            }
            if (!(g_ai_opp->flags5c & 2)) {
                ai_set_mode(ai_mode::EngageNearbyOpponent);  // EngageNearbyOpponent
                return;
            }
        }
        if (100.0 < (f64)mem_f32(A_AI_OPP_POINT_Z) && ai_try_run_at_dazed_opponent())
            return;
        if (170.0 < (f64)mem_f32(blk(0x60)) && (f64)absf(mem_f32(A_AI_OPP_POINT)) < 140.0 &&
            (g_ai_opp->dpad_held & 0x800)) {
            ai_set_mode(ai_mode::EvadeAndCounter);
            return;
        }
        // Mode 44 among the CPU's last ten modes (0x8015252C + 20 x slot; ai_mode_recent written out).
        s32 recent_44 = 0;
        u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
        for (s32 i = 0; i < 10; i++) {
            if (mem_s16(history + 2u * (u32)i) == ai_mode::LeaveRingTowardRaisedPlace) {
                recent_44 = 1;
                break;
            }
        }
        if (recent_44 == 0) {
            ai_set_mode(ai_mode::HeadForRingFromRaisedPlaceAlternate);
            return;
        }
        fallback = true;
    }
    if (fallback) {
        if (g_ai_self->flags_ef & flags_ef::HoldingWeapon) {  // armed
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        // trait +38 at 0x80175B68
        if (chance_check(mem_s16(0x80152968 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)))) {
            ai_set_mode(ai_mode::WalkToArea);
            return;
        }
        // trait +39 at 0x80175B52
        if (chance_check(mem_s16(A_AI_AREA40_T39_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
            ai_set_mode(ai_mode::ApronWait);
            return;
        }
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
    }
}

// N64 0x80102970: the CPU's choice for where-class 0x2000 (ai_choose_mode, with 0x800B5D14 == 4).
// - A finished CPU: 45.
// - ai_decide_tag.
// - With the walk flag, a CPU that may not act (wrestler_may_act 0) in slot 2 / 3: its point's z
//   beyond 270 mode 134, else the apron walk (70).
// - Then a skill roll (failing: the list 0x8015257C).
// - The trait +38 chance (0x80152974) x the attribute scale and the trait +39 chance (0x801525B0):
//   in another ring zone, unarmed, 112 / 59, else 39.
// - Same zone: situation 8 within 160 the trait +35 chance (0x801525A8) for 7; 26
//   ai_decide_wait_or_engage.
// - Within 160 at an opponent without flags5c 0x01 the trait +37 / +34 chances: 50% 12 else 6 (not
//   with flags5c 0x04), or 1 (not with 0x02).
// - Beyond 170 the +37 / +34 chances for 13 (not with 0x04); then unarmed the halved 112 / 59
//   chances; else the list.
void ai_decide_area40_vs_apron() {
    if (g_ai_self->end_flags & end_flags::Out) {
        ai_set_mode(ai_mode::LeaveRaisedPlaceToFloor);
        return;
    }
    if (ai_decide_tag())
        return;
    if ((mem_u8(blk(0x88)) & 0x20) && !wrestler_may_act(g_ai_self) && ((u16)g_ai_self->slot & 2)) {
        if (270.0 < (f64)mem_f32(A_AI_SELF_POINT_Z)) {  // z of the CPU's point copy (0x8016C190)
            ai_set_mode(ai_mode::WalkDownFromRaisedPlace);
            return;
        }
        if (ai_apron_walk()) {
            ai_set_mode(ai_mode::WalkRandomlyByZone);  // No Mercy's WalkRandomlyByZone here
            return;
        }
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    Wrestler *self = g_ai_self;
    // trait +38 chance x the attribute record's scale (0x801525B8 by its s8 at +6), in f32
    f32 scale = mem_f32(A_AI_AREA40_ATTR_SCALE + 4u * (u32)(s32)mem_s8(self->attrs + 6));
    s32 walk_chance = (s16)(s32)((f32)mem_s16(0x80152974 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) * scale);
    s32 wait_chance = mem_s16(A_AI_AREA40_T39_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39));  // trait +39
    if (mem_s16(blk(0x42)) != mem_s16(blk(0x54))) {  // own ring zone vs the opponent's
        if (!(self->flags_ef & flags_ef::HoldingWeapon)) {
            if (chance_check(walk_chance)) {
                ai_set_mode(ai_mode::WalkToArea);
                return;
            }
            if (chance_check(wait_chance)) {
                ai_set_mode(ai_mode::ApronWait);
                return;
            }
        }
        ai_set_mode(ai_mode::HeadForRingFromRaisedPlaceAlternate);
        return;
    }
    s32 situation = mem_s32(blk(0x48));
    if (situation == 8) {
        // trait +35 at 0x80175140
        if ((f64)mem_f32(blk(0x60)) < 160.0 && chance_check(mem_s16(A_AI_AREA40_T35_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35)))) {
            ai_set_mode(ai_mode::ShortBlockHold);
            return;
        }
    } else if (situation == 26) {
        ai_decide_wait_or_engage();
        return;
    }
    if ((f64)mem_f32(blk(0x60)) < 160.0 && !(g_ai_opp->flags5c & flags5c::Busy) &&
        chance_check(mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
        // trait +34 at 0x8016C440
        if (chance_check(mem_s16(A_AI_AREA40_T34_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34))) &&
            !(g_ai_opp->flags5c & flags5c::Aerial)) {
            if (chance_check(500))
                ai_set_mode(ai_mode::StrikeThenFollowUp);
            else
                ai_set_mode(ai_mode::Strike);  // Strike
            return;
        }
        if (!(g_ai_opp->flags5c & 2)) {
            ai_set_mode(ai_mode::EngageNearbyOpponent);  // EngageNearbyOpponent
            return;
        }
    }
    if (!(170.0 < (f64)mem_f32(blk(0x60)))) {
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    if (chance_check(mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))) &&
        chance_check(mem_s16(A_AI_AREA40_T34_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34))) &&
        !(g_ai_opp->flags5c & flags5c::Aerial)) {
        ai_set_mode(ai_mode::EvadeAndCounter);
        return;
    }
    if (g_ai_self->flags_ef & flags_ef::HoldingWeapon) {  // armed
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    if (chance_check(walk_chance / 2)) {
        ai_set_mode(ai_mode::WalkToArea);
        return;
    }
    if (!chance_check(wait_chance / 2)) {
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    ai_set_mode(ai_mode::ApronWait);
}

// N64 0x80102DCC: the CPU's choice for where-class 0x4000 (ai_choose_mode, with 0x800B5D14 == 4).
// - A finished CPU: 45.
// - ai_decide_tag.
// - Outside rules 0x404: (a history count that always passes) the trait +38 chance (0x8015298C,
//   +150 under rule 0x100; x 1.5 in the CPU's finisher mode, flags_ee 0x04; x 0.5 in the opponent's;
//   1000 armed) for 45.
// - Then a skill roll (failing: the list 0x8015257C).
// - The trait +38 chance (0x80152980) x the attribute scale and the trait +39 chance (0x801525B0):
//   in another ring zone, unarmed, 112 / 59, else 38.
// - Same zone: situation 8 the trait +35 chance (0x801525A8) within 160: 54 when armed with trait
//   +38 == 3, else 7; situation 11 within 160: 54.
// - Then within 170 at an opponent without flags5c 0x05, unarmed: within 160 the +37 / +34 chances
//   for 6, else 98.
// - Beyond, unarmed, the halved 112 / 59 chances; else the list.
void ai_decide_area40_vs_floor() {
    if (g_ai_self->end_flags & end_flags::Out) {
        ai_set_mode(ai_mode::LeaveRaisedPlaceToFloor);
        return;
    }
    if (ai_decide_tag())
        return;
    if (!(g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop))) {
        bool to_45 = false;
        bool do_roll = true;
        // State 0x0D among the CPU's last ten states: count < 0 never holds.
        if (unsorted08_state_history_count(g_ai_self->slot, 0x0D, 10) < 0) {
            if (!(g_ai_opp->flags_ee & flags_ee::FinisherMode)) {
                to_45 = true;
                do_roll = false;
            }
        }
        if (do_roll) {
            // trait +38 at 0x80175B68
            s32 leave_chance = mem_s16(0x8015298C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
            if (g_match_rules & match_rules::FallsCountAnywhere)
                leave_chance += 150;
            const Wrestler *self = g_ai_self;
            if (self->flags_ee & flags_ee::FinisherMode)  // the CPU in finisher mode
                leave_chance = (s32)((f64)leave_chance * 1.5);
            if (g_ai_opp->flags_ee & flags_ee::FinisherMode)  // the opponent in finisher mode
                leave_chance = (s32)((f64)leave_chance * 0.5);
            if (self->flags_ef & flags_ef::HoldingWeapon)  // armed
                leave_chance = 1000;
            if (chance_check(leave_chance))
                to_45 = true;
        }
        if (to_45) {
            ai_set_mode(ai_mode::LeaveRaisedPlaceToFloor);
            return;
        }
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    Wrestler *self = g_ai_self;
    // trait +38 chance x the attribute record's scale (0x801525B8 by its s8 at +6), in f32
    f32 scale = mem_f32(A_AI_AREA40_ATTR_SCALE + 4u * (u32)(s32)mem_s8(self->attrs + 6));
    s32 walk_chance = (s16)(s32)((f32)mem_s16(0x80152980 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) * scale);
    s32 wait_chance = mem_s16(A_AI_AREA40_T39_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39));  // trait +39
    if (mem_s16(blk(0x42)) != mem_s16(blk(0x54))) {  // own ring zone vs the opponent's
        if (!(self->flags_ef & flags_ef::HoldingWeapon)) {
            if (chance_check(walk_chance)) {
                ai_set_mode(ai_mode::WalkToArea);
                return;
            }
            if (chance_check(wait_chance)) {
                ai_set_mode(ai_mode::ApronWait);
                return;
            }
        }
        ai_set_mode(ai_mode::HeadForRingFromRaisedPlace);
        return;
    }
    s32 situation = mem_s32(blk(0x48));
    if (situation == 8) {
        // trait +35 at 0x80175140
        if (chance_check(mem_s16(A_AI_AREA40_T35_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35))) &&
            (f64)mem_f32(blk(0x60)) < 160.0) {
            if ((g_ai_self->flags_ef & flags_ef::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3)
                ai_set_mode(ai_mode::RunAtOpponent);
            else
                ai_set_mode(ai_mode::ShortBlockHold);
            return;
        }
    } else if (situation == 11) {
        if ((f64)mem_f32(blk(0x60)) < 160.0) {
            ai_set_mode(ai_mode::RunAtOpponent);
            return;
        }
    }
    f64 dist = (f64)mem_f32(blk(0x60));  // perceived distance
    if (dist < 170.0) {
        if (g_ai_opp->flags5c & (flags5c::Busy | flags5c::Aerial)) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        if (g_ai_self->flags_ef & flags_ef::HoldingWeapon) {  // armed
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        if (dist < 160.0 && chance_check(mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))) &&
            chance_check(mem_s16(A_AI_AREA40_T34_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34)))) {  // traits +37 / +34
            ai_set_mode(ai_mode::Strike);  // Strike
            return;
        }
        ai_set_mode(ai_mode::WalkToOpponentZAxis);
        return;
    }
    if (g_ai_self->flags_ef & flags_ef::HoldingWeapon) {  // armed
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    if (chance_check(walk_chance / 2)) {
        ai_set_mode(ai_mode::WalkToArea);
        return;
    }
    if (!chance_check(wait_chance / 2)) {
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    ai_set_mode(ai_mode::ApronWait);
}

// N64 0x801040D0: presses C-right (AI block +0x0E = 1) to switch focus, when the CPU can: in state 1,
// in state 10 with act_flags 0x02, or in state 82 at step 2.
void ai_press_focus_switch() {
    const Wrestler *self = g_ai_self;
    s16 state_id = self->state;
    if (state_id == state::TurnbucklePerch) {
        if (!(self->act_flags & act_flags::Perched))
            return;
    } else if (state_id < 11) {
        if (state_id != state::Standing)
            return;
    } else {
        if (state_id != state::GetUp)
            return;
        if (self->state_step != 2)
            return;
    }
    mem_w16(blk(0x0E), btn::CRight);  // the AI's pressed buttons: C-right
}

// N64 0x8010619C: a mode decider.
// - With SPECIAL (flags_ee 0x02): the taunt (60).
// - Beyond 170: a skill roll for ai_try_running_attack(1) (the grapple try), else 58.
// - Within 160: the trait +34 chance (0x80152B14, x 10) picks the list 0x80152AFC, else the list
//   0x80152B08.
// - Between 160 and 170: mode 58.
void ai_decide_far() {
    if (g_ai_self->flags_ee & flags_ee::Special) {
        ai_set_mode(ai_mode::ApronWaitAndTaunt);  // No Mercy's ApronWaitAndTaunt here
        return;
    }
    f64 dist = (f64)mem_f32(blk(0x60));  // perceived distance
    if (170.0 < dist) {
        if (!chance_check(mem_s32(blk(0x20)))) {  // skill
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        ai_try_running_attack(1);
        return;
    }
    // trait +34 at 0x8016C440
    s32 trait_chance = mem_s16(0x80152B14 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
    if (!(dist < 160.0)) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if (chance_check(trait_chance * 10))
        ai_pick_mode_weighted(0x80152AFC);
    else
        ai_pick_mode_weighted(0x80152B08);
}

// N64 0x80106284: a mode decider.
// - With SPECIAL: the taunt (60).
// - A failed skill roll: 58.
// - Beyond 170: a second skill roll for ai_try_running_attack(1), else 58.
// - Beyond 160: 58.
// - Within 160: the trait +34 chance (0x80152B38, x 10) picks the list 0x80152B20, else the list
//   0x80152B2C.
void ai_decide_far_b() {
    if (g_ai_self->flags_ee & flags_ee::Special) {
        ai_set_mode(ai_mode::ApronWaitAndTaunt);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    f64 dist = (f64)mem_f32(blk(0x60));  // perceived distance
    if (170.0 < dist) {
        if (!chance_check(mem_s32(blk(0x20)))) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        ai_try_running_attack(1);
        return;
    }
    if (160.0 < dist) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    // trait +34 at 0x8016C440
    s32 trait_chance = mem_s16(0x80152B38 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
    if (chance_check(trait_chance * 10))
        ai_pick_mode_weighted(0x80152B20);
    else
        ai_pick_mode_weighted(0x80152B2C);
}

// N64 0x8010638C: a mode decider.
// - With SPECIAL: the taunt (60).
// - Under rule 0x10000: a skill roll picks the list 0x80152B44.
// - Beyond 160: a skill roll (failing: nothing) picks the list 0x80152B58 with attrs +0x30 bit 0x04,
//   else 0x80152B64.
// - Within: a skill roll (failing: nothing) gives 55 with that bit, else the list 0x80152B78.
void ai_decide_close_b() {
    if (g_ai_self->flags_ee & flags_ee::Special) {
        ai_set_mode(ai_mode::ApronWaitAndTaunt);
        return;
    }
    if ((g_match_rules & match_rules::PointRule) && chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_pick_mode_weighted(0x80152B44);
        return;
    }
    if (160.0 < (f64)mem_f32(blk(0x60))) {  // perceived distance
        if (!chance_check(mem_s32(blk(0x20))))
            return;
        if (mem_u32(g_ai_self->attrs + 0x30) & 4)
            ai_pick_mode_weighted(0x80152B58);
        else
            ai_pick_mode_weighted(0x80152B64);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20))))
        return;
    if (mem_u32(g_ai_self->attrs + 0x30) & 4) {
        ai_set_mode(ai_mode::BackAway);  // No Mercy's BackAway here
        return;
    }
    ai_pick_mode_weighted(0x80152B78);
}

// N64 0x80107CC4: a chance (out of 1000) from the CPU's and its opponent's s16 at +0x18: CPU 1 against
// 5: 250, against 6: 150, against 268: 100; CPU 3 / 5 against 1: 150; otherwise 25.
s32 ai_mode_104_pair_chance() {
    s16 self_roster = g_ai_self->roster_id;
    if (self_roster == 3 || self_roster == 5)
        return g_ai_opp->roster_id == 1 ? 150 : 25;
    if (self_roster != 1)
        return 25;
    s16 opp_roster = g_ai_opp->roster_id;
    if (opp_roster == 6)
        return 150;
    if (opp_roster == 5)
        return 250;
    if (opp_roster == 268)
        return 100;
    return 25;
}

// N64 0x80109084: the CPU against a lying or dazed opponent (situations 16, 19, 20, 23, 24 of the
// standing decider).
// - In the ring (block +0x8A 0x01) with the weak-opponent plan (0x801758D0[slot]):
//   ai_decide_vs_lying_c first.
// - Then a pairing special: in the ring or block +0x8A 0x8400, in finisher mode (flags_ee 0x04)
//   without bonus_flags 0x04, with attrs +0x38 bits 0xC0000, a finisher other than 0x47 / 0x52 and
//   block +0x3C / +0x4C both under 30, a roll by the two wrestlers' +0x18 (roster id?) for mode 104.
// - flags_ee 0x02: mode 60.
// - Not in finisher mode with block +0x50 81+: the trait 0x80175B52 chance (0x80152CD4) for 59
//   (match type 0x100 in the ring: 5% mode 126).
// - Else lying (20) beyond 130 mode 58, otherwise ai_decide_vs_lying_b.
// No Mercy: ai_decide_vs_lying (0x800F9E40), proposed (the group gives no counterpart). New here: the
// mode-104 block by roster id; situation 20 (No Mercy 19); mode numbers differ.
void ai_decide_vs_lying() {
    Wrestler *self = g_ai_self;
    // 0x801758D0[slot]: the weak-opponent plan byte (No Mercy's 0x8016B718), read signed
    if ((mem_u16(blk(0x8A)) & 1) && mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) != 0) {
        if (ai_decide_vs_lying_c())
            return;
    }
    if (mem_u16(blk(0x8A)) & 0x8401) {
        self = g_ai_self;
        if ((self->flags_ee & flags_ee::FinisherMode) && !(self->bonus_flags & bonus_flags::FinisherTauntUsed) &&
            (mem_u32(self->attrs + 0x38) & 0xC0000)) {
            s32 finisher = mem_s32(A_AI_FINISHER + 4u * (u32)(s32)self->slot);  // the slot's finisher
            if (finisher != 0x47 && finisher != 0x52 && mem_s16(blk(0x3C)) < 30 && mem_s16(blk(0x4C)) < 30) {
                // ? +0x18: the roster id (as the other AI code reads it); the chance depends on who
                // the CPU and its opponent are
                s32 self_roster = self->roster_id;
                s32 pair_chance = 25;
                if (self_roster == 3 || self_roster == 5) {
                    if (g_ai_opp->roster_id == 1)
                        pair_chance = 150;
                } else if (self_roster == 1) {
                    s32 opp_roster = g_ai_opp->roster_id;
                    if (opp_roster == 6)
                        pair_chance = 150;
                    else if (opp_roster == 5)
                        pair_chance = 250;
                    else if (opp_roster == 268)
                        pair_chance = 100;
                }
                if (chance_check(pair_chance)) {
                    ai_set_mode(ai_mode::FinisherStickUpThenGrapple);
                    return;
                }
            }
        }
    }
    u8 self_ee = g_ai_self->flags_ee;
    if (self_ee & flags_ee::Special) {
        ai_set_mode(ai_mode::ApronWaitAndTaunt);  // No Mercy's ApronWaitAndTaunt here
        return;
    }
    // block +0x50: how long the opponent has been down, perceived (No Mercy's AI_OPP_DOWN)
    if (!(self_ee & flags_ee::FinisherMode) && mem_s16(blk(0x50)) >= 81 &&
        chance_check(mem_s16(0x80152CD4u + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {  // trait +39
        if ((g_match_type & match_type::Singles) && (mem_u16(blk(0x8A)) & 1) && chance_check(50))
            ai_set_mode(ai_mode::SpecialMove);  // No Mercy's SpecialMove here
        else
            ai_set_mode(ai_mode::ApronWait);  // taunt (No Mercy's ApronWait)
        return;
    }
    if (mem_s32(blk(0x48)) == 20 && 130.0 < (f64)mem_f32(blk(0x68)))  // lying, beyond 130
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // approach_downed
    else
        ai_decide_vs_lying_b();
}

// N64 0x80109B08: at a downed opponent, the far choice (1 when it set a mode, except mode 6).
// - Lying (situation 20): mode 65.
// - Beyond 200 (block +0x60): a 60% roll and the trait 0x80175AB8 chance (0x80152CDC) for mode 13.
// - Then 6 or 12: healthy (block +0x4C 100+) 50 / 50; hurt, in the ring (block +0x8A 0x01), 25% a
//   favourite of moves 192 / 194 / 196 / 198 (move-set flag 0x8000) for modes 14 / 15 / 16 / 17,
//   else 90% 12.
// - 12: beyond 200 mode 58, else 12.
// - 6: beyond 200 58, else mode 6, returning 0.
// The slot argument is not read.
// No Mercy: ai_decide_vs_down_far (0x800FA5E0), proposed (the group gives no counterpart). Mode numbers
// and the lying situation (20, No Mercy 19) differ; the move records are 32 bytes with the flags at
// +0x1C (No Mercy 36 / +0x20); the health is read again after the healthy roll.
s32 ai_decide_vs_down_far(s32 slot) {
    (void)slot;  // the original overwrites a0 at once
    if (mem_s32(blk(0x48)) == 20) {  // the opponent's situation: lying
        ai_set_mode(ai_mode::LongWait);
        return 1;
    }
    if (200.0 < (f64)mem_f32(blk(0x60)) && chance_check(600) &&
        chance_check(mem_s16(0x80152CDCu + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
        ai_set_mode(ai_mode::EvadeAndCounter);  // No Mercy's EvadeAndCounter here
        return 1;
    }
    s32 planned_mode = 0;  // ? left unset by the original on no path that reads it
    bool hurt = mem_s16(blk(0x4C)) < 100;  // the opponent's health, perceived
    if (!hurt) {
        planned_mode = chance_check(500) ? ai_mode::StrikeThenFollowUp : ai_mode::Strike;
        hurt = mem_s16(blk(0x4C)) < 100;  // the original reads it again
    }
    if (hurt) {
        if ((mem_u16(blk(0x8A)) & 1) && chance_check(250)) {
            u32 move_set = mem_u32(blk(0x90));  // the slot's move set, 32-byte records
            if (mem_u32(move_set + 0x181C) & 0x8000) {  // move 192 a favourite
                ai_set_mode(ai_mode::SideStepAndRun);
                return 1;
            }
            if (mem_u32(move_set + 0x185C) & 0x8000) {  // move 194
                ai_set_mode(ai_mode::SideStepAndRunAlternate);
                return 1;
            }
            if (mem_u32(move_set + 0x189C) & 0x8000) {  // move 196
                ai_set_mode(ai_mode::LineUpAndRunInWithStrike);
                return 1;
            }
            if (mem_u32(move_set + 0x18DC) & 0x8000) {  // move 198
                ai_set_mode(ai_mode::LineUpAndRunInWithStrikeAlternate);
                return 1;
            }
        }
        planned_mode = chance_check(900) ? ai_mode::StrikeThenFollowUp : ai_mode::Strike;
    }
    if (planned_mode == ai_mode::Strike) {
        if (200.0 < (f64)mem_f32(blk(0x60))) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);  // approach_downed
            return 1;
        }
        ai_set_mode(ai_mode::Strike);  // strike
        return 0;
    }
    if (planned_mode == ai_mode::StrikeThenFollowUp) {
        ai_set_mode(200.0 < (f64)mem_f32(blk(0x60)) ? ai_mode::WalkToDownedOpponent : ai_mode::StrikeThenFollowUp);  // 12: No Mercy's StrikeThenFollowUp
        return 1;
    }
    return 0;
}

// N64 0x80109CF0: at a downed opponent, the near choice (1 when it set a mode).
// - Lying (situation 20): mode 65.
// - Healthy (block +0x4C 100+): 50 / 50 modes 1 / 2.
// - Hurt: in the ring 25% a favourite move 104 / 105 for modes 4 / 5, else 90% 2.
// - Mode 1 beyond 160, mode 2 beyond 130 (block +0x60): mode 58.
// The slot argument is not read.
// No Mercy: ai_decide_vs_down_near (0x800FA7C8), proposed (the group gives no counterpart). Mode
// numbers and the lying situation (20) differ; 32-byte move records, flags at +0x1C; the health is
// read again after the healthy roll.
s32 ai_decide_vs_down_near(s32 slot) {
    (void)slot;  // the original overwrites a0 at once
    if (mem_s32(blk(0x48)) == 20) {  // lying
        ai_set_mode(ai_mode::LongWait);
        return 1;
    }
    s32 planned_mode = 0;  // ? left unset by the original on no path that reads it
    bool hurt = mem_s16(blk(0x4C)) < 100;
    if (!hurt) {
        planned_mode = chance_check(500) ? ai_mode::GrappleApproach : ai_mode::EngageNearbyOpponent;
        hurt = mem_s16(blk(0x4C)) < 100;  // the original reads it again
    }
    if (hurt) {
        if ((mem_u16(blk(0x8A)) & 1) && chance_check(250)) {
            u32 move_set = mem_u32(blk(0x90));  // the slot's move set
            if (mem_u32(move_set + 0xD1C) & 0x8000) {  // move 104 a favourite
                ai_set_mode(ai_mode::LineUpAndRunIn);
                return 1;
            }
            if (mem_u32(move_set + 0xD3C) & 0x8000) {  // move 105
                ai_set_mode(ai_mode::LineUpAndRunInAlternate);
                return 1;
            }
        }
        planned_mode = chance_check(900) ? ai_mode::GrappleApproach : ai_mode::EngageNearbyOpponent;
    }
    if (planned_mode == ai_mode::EngageNearbyOpponent) {
        ai_set_mode(160.0 < (f64)mem_f32(blk(0x60)) ? ai_mode::WalkToDownedOpponent : ai_mode::EngageNearbyOpponent);
        return 1;
    }
    if (planned_mode == ai_mode::GrappleApproach) {
        ai_set_mode(130.0 < (f64)mem_f32(blk(0x60)) ? ai_mode::WalkToDownedOpponent : ai_mode::GrappleApproach);
        return 1;
    }
    return 0;
}

// N64 0x8010C78C: the mount attacker's strike buttons (state 0x60). Once per blow (state_flags 0x04
// not yet set): A or B pressed sets state_flags 0x04 and keeps the d-pad's side + 1 at +0x7B; A also
// sets 0x08 (the time-out move).
void ground_strikes_attacker_buttons(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u16 flags = w->state_flags;
    if (flags & 4)
        return;
    if (!(ctx->pressed & (btn::A | btn::B)))  // A / B
        return;
    w->state_flags = flags | 4;
    s32 side = dpad_to_side(ctx->buttons);
    wf<u8>(ctx->self, 0x7B) = (u8)(side + 1);  // the side of the blow
    if (ctx->pressed & btn::A)  // A
        ctx->self->state_flags |= 8;
}

// N64 0x8010C808: the mount's push-off (1 when it happened).
// - The attacker (state 96, 0x60): +0x72 |= 0x05; with its state_flags 0x10 (set by the defender) it
//   is thrown off, 7989 (8004 with the opponent face down, flags8a 0x01), step 10.
// - The defender (0x61): +0x72 |= 0x06; with the attacker's state_flags 0x10 it plays the attacker's
//   animation + 1, step 2.
s32 ground_strikes_check_push_off(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state == state::MountAttacker) {  // 0x60: the mount attacker
        w->flags_72 |= flags_72::Holding | flags_72::BreakUpTarget;
        if (!(ctx->self->state_flags & 0x10))
            return 0;
        wrestler_set_anim(ctx->self, (ctx->rec_a->flags8a & flags8a::FaceDown) ? 8004 : 7989, 6);
        ctx->self->state_step = 10;
        return 1;
    }
    w->flags_72 |= flags_72::Held | flags_72::BreakUpTarget;
    Wrestler *attacker = ctx->rec_a;
    if (!(attacker->state_flags & 0x10))
        return 0;
    wrestler_set_anim(ctx->self, (s32)attacker->anim_id + 1, 6);
    ctx->self->state_step = 2;
    return 1;
}

// N64 0x8010C8D8: the mount defender's guard test (state 0x61; 1 when it guards).
// - Against the attacker's time-out move (its state_flags 0x08): a roll of 1000 / (attacker's blows
//   (aux_timer) + 8 - own guards (+0x8A), at least 1).
// - Otherwise, not CPU-blocked (flags_e9 0x01), the d-pad must match the table 0x80152DF0 entry for
//   the attacker's side (+0x7B): face down (flags8a 0x01) it sets the attacker's state_flags 0x40 at
//   once; then by the guards so far (0-2) the chance 0x80152E04 sets it too.
// - Returns 1 whenever the d-pad matched.
s32 ground_strikes_defender_guard(WrestlerCtx *ctx) {
    Wrestler *attacker = ctx->rec_a;
    u16 attacker_flags = attacker->state_flags;
    if (attacker_flags & 8) {
        Wrestler *self = ctx->self;
        if (self->flags_e9 & flags_e9::RingsideAlly)
            return 0;
        s32 n = (s32)(s16)attacker->aux_timer + 8 - (s32)self->slide_frames;  // ? lh on aux_timer
        if (n <= 0)
            n = 1;
        f64 guard_chance = 1.0 / (f64)n * 1000.0;
        return chance_check((s32)guard_chance);  // trunc.w.d
    }
    Wrestler *self = ctx->self;
    if (self->flags_e9 & flags_e9::RingsideAlly)
        return 0;
    if ((u32)(ctx->buttons & btn::DPad) != (u32)mem_u16(A_MOUNT_GUARD_DPAD + 2u * (u32)(s32)attacker->side_index))
        return 0;
    if (self->flags8a & flags8a::FaceDown)  // face down
        attacker->state_flags = attacker_flags | 0x40;  // the flags read on entry
    s32 n = ctx->self->slide_frames;
    if (n >= 3)
        n = 2;
    if (!chance_check(mem_s16(0x80152E04u + 2u * (u32)n)))
        return 1;
    ctx->rec_a->state_flags |= 0x40;
    return 1;
}

// N64 0x8010CA04: the standing strike exchange attacker's next-blow test (state 0x5A; 1 to queue
// it).
// - Never while match_can_interrupt holds (0).
// - The finishing move: with flags78 0x01 and attrs +0x38 bit 0x01, or flags78 0x02 and attrs +0x38
//   bit 0x04, and ctx +0x14 set, flags78 0x400000 and 1.
// - Else 1 when A or B is pressed.
s32 grapple_strikes_attacker_next_blow(WrestlerCtx *ctx) {
    if (match_can_interrupt())
        return 0;
    Wrestler *w = ctx->self;
    u32 flags = w->flags78;
    if (((flags & flags78::FinisherMode) && (mem_u16(w->attrs + 0x38) & 1)) ||
        ((flags & flags78::FinisherTauntBoost) && (mem_u16(w->attrs + 0x38) & 4))) {
        if (ctx->in_byte != 0) {
            ctx->self->flags78 |= flags78::FinisherCalled;
            return 1;
        }
    }
    return (ctx->pressed & (btn::A | btn::B)) ? 1 : 0;  // A / B
}

// N64 0x8010CCC0: the standing strike exchange defender's d-pad (state 0x5B; 0 nothing, 1 block, 2
// counter).
// - Only on the frame before the attacker's hit frame (anim_frame == anim_player[8] - 1), when the
//   attacker's move record +0x1C bit 0x01 allows it, not CPU-blocked (flags_e9 0x01), and the d-pad
//   matching the table 0x80152DF0 entry for the attacker's side (+0x7B): counts a block (+0x8A).
// - With blows left (attacker's aux_timer) and no flags78 0x800000, and either no flags78 0x01 or own
//   flags_ee 0x0C: the chance 0x80152E0C by the blocks (up to 5) counters with the attacker's move's
//   offset (move_anim_offset of move_num): 2.
// - Blows left or 0x800000: the block move (move_num + 1), 1.
// - The last blow: the counter of move_num - 2, 2.
s32 grapple_strikes_defender_block(WrestlerCtx *ctx) {
    Wrestler *attacker = ctx->rec_a;
    s32 hit_frame = attacker->anim_player[8];  // the hit frame (u8)
    s32 frame = attacker->anim_frame;
    if (frame < hit_frame - 1)
        return 0;
    if (!(frame < hit_frame))
        return 0;
    if (!(mem_u32(attacker->move + 0x1C) & 1))
        return 0;
    Wrestler *self = ctx->self;
    if (self->flags_e9 & flags_e9::RingsideAlly)
        return 0;
    if ((u32)(ctx->buttons & btn::DPad) != (u32)mem_u16(A_MOUNT_GUARD_DPAD + 2u * (u32)(s32)attacker->side_index))
        return 0;
    self->slide_frames = (s16)(self->slide_frames + 1);  // ? +0x8A: the blocks
    s32 move_id;
    bool counter = false;
    attacker = ctx->rec_a;
    if ((s16)attacker->aux_timer != 0) {  // blows left (lh)
        u32 flags = attacker->flags78;
        if (!(flags & flags78::ExchangeLastBlow) &&
            (!(flags & flags78::FinisherMode) || (ctx->self->flags_ee & (flags_ee::FinisherMode | flags_ee::FinisherTauntBoost)))) {
            s32 n = ctx->self->slide_frames;
            if (n >= 5)
                n = 5;
            if (chance_check(mem_s16(0x80152E0Cu + 2u * (u32)n)))
                counter = true;
        }
    }
    if (counter) {
        Wrestler *rec = ctx->rec_a;
        move_id = move_anim_offset(rec, ctx->self, rec->move_num);
    } else if ((s16)ctx->rec_a->aux_timer != 0 || (ctx->rec_a->flags78 & flags78::ExchangeLastBlow)) {
        Wrestler *rec = ctx->rec_a;
        wrestler_start_move(ctx->self, rec->slot, (s32)rec->move_num + 1);  // the block
        return 1;
    } else {
        Wrestler *rec = ctx->rec_a;
        move_id = move_anim_offset(rec, ctx->self, (s32)rec->move_num - 2);
    }
    wrestler_start_move(ctx->self, ctx->rec_a->slot, move_id);  // the counter
    return 2;
}

// N64 0x8010CE50: the strike exchange defender's last chance to reverse the attacker's finishing
// move (state 0x5B steps 7 / 8).
// - Clears the low nibble of flags_f0 every frame.
// - Not for moves 0x46 / 0x48, only when the move record +0x1C bit 0x01 allows it, and not when only
//   the attacker is in finisher mode (flags_ee 0x04).
// - With attrs +0x30 bit 0x1000: a chance_roll kind 10.
// - Else, not CPU-blocked (flags_e9 0x01), the d-pad (left read as right) must match the table
//   0x80152DF0 entry for the attacker's side (+0x7B), then 50%.
// - On success flags_f0 0x02 and the move at offset 0 of the attacker's, from ctx slot_a.
void grapple_strikes_defender_reverse(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->flags_f0 &= (u8)~(flags_f0::ReversalPlayed | flags_f0::MoveReversal | flags_f0::LockupReversal |
                         flags_f0::ReversalTried);
    Wrestler *attacker = ctx->rec_a;
    s32 attacker_move = attacker->move_num;
    if (attacker_move == 0x46 || attacker_move == 0x48)
        return;
    if (!(mem_u32(attacker->move + 0x1C) & 1))
        return;
    if ((attacker->flags_ee & flags_ee::FinisherMode) && !(ctx->self->flags_ee & flags_ee::FinisherMode))
        return;
    Wrestler *self = ctx->self;
    s32 reversed;
    if (mem_u32(self->attrs + 0x30) & 0x1000) {
        reversed = chance_roll(self, attacker, 10);
    } else {
        if (self->flags_e9 & flags_e9::RingsideAlly)
            return;
        u16 buttons = ctx->buttons;
        u32 dpad = buttons & btn::DPad;
        if (buttons & btn::DLeft)  // d-pad left: taken as right
            dpad = (u32)(buttons & (btn::DUp | btn::DDown | btn::DRight)) | btn::DRight;
        if (dpad != (u32)mem_u16(A_MOUNT_GUARD_DPAD + 2u * (u32)(s32)attacker->side_index))
            return;
        reversed = chance_check(500);
    }
    if (!reversed)
        return;
    ctx->self->flags_f0 |= flags_f0::MoveReversal;
    s32 move_id = move_anim_offset(ctx->rec_a, ctx->self, 0);
    wrestler_start_move(ctx->self, ctx->slot_a, move_id);
}

// N64 0x8010CF88: a wrestler's strike exchange count: its aux_timer (read signed) in state 90 (0x5A,
// the exchange attacker: the blows left), else -1.
s32 grapple_strikes_blows_left(s32 slot) {
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("slot out of range");  // the original does not check it
    if (g_wrestlers[slot].state != state::StrikeExchangeAttacker)
        return -1;
    return (s16)g_wrestlers[slot].aux_timer;
}

// N64 0x8010CFD0: a wrestler's +0x8A count while it is the defender of the standing strike exchange
// (state 0x5B, where +0x8A counts the blows it guarded) or the mounted wrestler (0x61); else 0.
s32 strikes_defender_guard_count(s32 slot) {
    // The original indexes the records with the slot unchecked.
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("strikes_defender_guard_count slot outside g_wrestlers");
    const Wrestler *w = &g_wrestlers[slot];
    if (w->state == state::StrikeExchangeDefender || w->state == state::MountDefender)  // exchange defender / mounted wrestler
        return w->slide_frames;                 // +0x8A, read signed (lh)
    return 0;
}

// N64 0x8010D404: sets the CPU's mode (ai_set_mode, inlined: AI block +0x00 = mode, step +0x04 and
// timer +0x08 0, mode flags +0x88 0x03 cleared, +0x56 = the opponent's state, then flag 0x01), then
// sets the CPU's flags88 (+0x5E) 0x01.
// No Mercy: ai_set_mode_now (0x800FCF44). ai_set_mode is inlined; the flag word is +0x5E here
// (No Mercy +0x88); otherwise no difference found.
void ai_set_mode_now(s32 mode) {
    ai_set_mode(mode);
    Wrestler *w = g_ai_self;  // re-read from 0x80175A70 after the mode is set
    w->flags88 = (u16)(w->flags88 | flags88::RunAgain);  // lhu / ori 1 / sh +0x5E
}

// N64 0x8010D460: ai_set_mode (inlined) when the mode differs from the current one (AI block +0x00,
// compared as a full word).
// No Mercy: ai_set_mode_if_new (0x800FCF74). ai_set_mode is inlined here; no difference found.
void ai_set_mode_if_new(s32 mode) {
    if (mem_s32(blk(0x00)) != mode)
        ai_set_mode(mode);
}

// N64 0x8010D4B8: a weighted mode pick: `table` is a list of 6-byte (s16 threshold, s16 mode, u8 ?,
// u8 flags) entries ended by a threshold of -1; the first entry whose threshold is not below a random
// 0-999 (rand_pool_next), or the terminator, gives the mode (ai_set_mode, inlined), and its flags byte
// (+5) goes into the mode flags (AI block +0x88) bits 0x03.
// No Mercy: ai_pick_mode_weighted (0x800FCFA4). ai_set_mode is inlined; the flags byte is +0x88
// (No Mercy +0x80); otherwise no difference found.
void ai_pick_mode_weighted(u32 table) {
    s32 roll = rand_pool_next();
    while (mem_s16(table) != -1 && mem_s16(table) < roll)
        table += 6;
    ai_set_mode(mem_s16(table + 2));
    mem_w8(blk(0x88), (u8)(mem_u8(blk(0x88)) & 0xFC));
    mem_w8(blk(0x88), (u8)(mem_u8(blk(0x88)) | mem_u8(table + 5)));
}

// N64 0x8010D590: ai_pick_mode_weighted's weighted pick, only while the CPU has no mode (AI block +0x00 == 0,
// mode 0: think). No random number is drawn otherwise.
// No Mercy: ai_pick_mode_weighted_idle (0x800FD040). ai_set_mode is inlined; the flags byte is +0x88
// (No Mercy +0x80); otherwise no difference found.
void ai_pick_mode_weighted_idle(u32 table) {
    if (mem_s32(blk(0x00)) != ai_mode::Think)  // mode 0: think
        return;
    s32 roll = rand_pool_next();
    while (mem_s16(table) != -1 && mem_s16(table) < roll)
        table += 6;
    ai_set_mode(mem_s16(table + 2));
    mem_w8(blk(0x88), (u8)(mem_u8(blk(0x88)) & 0xFC));
    mem_w8(blk(0x88), (u8)(mem_u8(blk(0x88)) | mem_u8(table + 5)));
}

// N64 0x8010DB94: how far a point is from ring side 0-3 (the ring edges at +-230): 230 - z, 230 - x,
// z + 230, x + 230 (in f64, rounded to f32).
// No Mercy: ai_side_distance (0x800FD5FC). For a side outside 0-3 No Mercy returns 230; this game
// returns $f0 untouched (whatever the caller left there).
f32 ai_side_distance(s32 side, const Vec3 *point) {
    switch (side) {
    case ring_side::Far: return (f32)(230.0 - (f64)point->z);  // 0x801562E0
    case ring_side::Right: return (f32)(230.0 - (f64)point->x);
    case ring_side::Near: return (f32)((f64)point->z + 230.0);  // 0x801562E8
    case ring_side::Left: return (f32)((f64)point->x + 230.0);
    default:
        // ? the original returns with $f0 unset: the caller's leftover value
        VP_UNDECOMPILED("side outside 0-3: the original returns whatever $f0 held");
    }
}

// N64 0x8010DDB8: the decision for a wrestler that follows another (flags_e9 0x01; a run-in ally),
// standing (state 1) only.
// - It takes its partner as its opponent when its own opponent is more than 200 away (perceived, AI
//   block +0x68).
// - On the floor (flags5c 0x20): it heads up the entrance way (mode 81) when its point (copy at
//   0x8016C190) is 528 or more down the z axis, else to the ring (82) when its ring zone (AI block
//   +0x42) is below 2 (slot 2) or 2 and above (other slots).
// No Mercy: ai_decide_ring_simple (0x800FD828). The floor test is flags5c 0x20 (No Mercy location
// 0x04); the entrance-way threshold is 528 (No Mercy 530); the modes are 81 / 82 (No Mercy 71 / 72);
// ai_set_mode is inlined.
void ai_decide_ring_simple() {
    Wrestler *self = g_ai_self;
    if (self->state != state::Standing)
        return;
    if ((self->flags_e9 & flags_e9::RingsideAlly) && self->opponent != self->partner &&
        200.0 < (f64)mem_f32(blk(0x68))) {
        self->opponent = self->partner;
        return;
    }
    if (!(self->flags5c & flags5c::OnFloor))  // on the floor
        return;
    if (528.0 <= (f64)mem_f32(A_AI_SELF_POINT_Z)) {  // z of the CPU's point copy (No Mercy A_AI_SELF_POINT + 8)
        ai_set_mode(ai_mode::WalkDownTheRing);  // walk up the entrance way
        return;
    }
    s16 zone = mem_s16(blk(0x42));  // its own ring zone (No Mercy AI_ZONE_SELF)
    if (self->slot == 2) {
        if (zone < 2)
            ai_set_mode(ai_mode::WalkToRingCentre);  // walk to the ring
    } else {
        if (zone >= 2)
            ai_set_mode(ai_mode::WalkToRingCentre);
    }
}

// N64 0x80111E88: for an opponent on the mat (flags5c 0x200): the CPU's ground move from where it
// stands.
// - Chosen by the side (|angle to the opponent (AI block +0x70) against its facing| under 1024), its
//   flags8a 0x01 (face down) and flags5c 0x400 through the table at 0x80153188.
// - 1 when the move set (AI block +0x90, 32-byte records) marks that move 0x200 (flags at +0x1C) or
//   the slot's animation for it (0x800906B0 + 1096 x slot) is the style that gives 11600 after + 8278
//   at 0x8016D0B0; such a move starts from a pick-up instead.
// No Mercy: ai_ground_move_needs_pickup (0x80100850). The mat / sitting flags are flags5c 0x200 /
// 0x400 (No Mercy flags80 0x08 / 0x10); the move-set records are 32 bytes with the flags at +0x1C
// (No Mercy 36 / +0x20); the tables are 0x80153188 / 0x800906B0 / 0x8016D0B0 (No Mercy 0x80145D74 /
// 0x8008FA70 / 0x8015A700) and the style test + 8278 == 11600 (No Mercy + 13090 == 15933).
s32 ai_ground_move_needs_pickup() {
    const Wrestler *o = g_ai_opp;
    if (!(o->flags5c & flags5c::Down))
        return 0;
    bool near_side = abs_i(angle_diff(mem_s32(blk(0x70)), o->facing)) < 1024;  // No Mercy's angle_diff
    o = g_ai_opp;  // re-read by the original
    bool sitting = (o->flags5c & flags5c::Sitting) != 0;
    s32 table_index;
    if (o->flags8a & flags8a::FaceDown)
        table_index = near_side ? (sitting ? 7 : 3) : (sitting ? 5 : 1);
    else  // the near face-up case is (flags5c >> 8) & 4
        table_index = near_side ? (sitting ? 4 : 0) : (sitting ? 6 : 2);
    s32 move_id = mem_s16(0x80153188 + 2u * (u32)table_index);
    if (mem_u32(mem_u32(blk(0x90)) + 32u * (u32)move_id + 28) & 0x200)  // the move set's flags (+0x1C)
        return 1;
    s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)(s32)g_ai_self->slot + 2u * (u32)move_id);
    // The asm adds 8278 to the table's s16 and compares with 11600.
    return mem_s16(A_STYLE_ANIMS + 2u * (u32)(s32)anim) + 8278 == 11600 ? 1 : 0;
}

// N64 0x80113A58: the directions 0-7 (out[0], out[1]; -1 for none) from the CPU to the first two
// other loaded wrestlers (not the CPU, not its opponent) sharing a place bit (flags5c 0x78) with it.
// No Mercy: ai_others_dirs (0x80101EF0). The place test is flags5c & 0x78 (No Mercy location &
// 0x7FF); the CPU's point is the copy at 0x8016C190, passed by address; the angle is the fourth word
// of line_xz's out record (No Mercy angle_to). Otherwise no difference found.
void ai_others_dirs(s32 *out) {
    out[0] = -1;
    out[1] = -1;
    s32 n = 0;
    // The original walks the records through the g_wrestlers pointer at 0x80175A74.
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // an empty slot (No Mercy's roster_id)
            continue;
        const Wrestler *self = g_ai_self;
        if (w->slot == self->slot)
            continue;
        if (w->slot == g_ai_opp->slot)
            continue;
        if (!(self->flags5c & w->flags5c & flags5c::AnyPlace))
            continue;
        // N64 0x8016C190: the copy of the CPU's point_120 (No Mercy's ai_self_point).
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        Vec4 line;  // x dx, y the distance, z dz, w the angle (an s32)
        line_xz(&self_point, &w->point_120, &line);
        s32 angle;
        std::memcpy(&angle, &line.w, 4);
        n++;
        *out = (s8)angle_dir8(angle);
        out++;
        if (n >= 2)
            return;
    }
}

// N64 0x80113B5C: whether to whip the opponent from the ring (flags5c 0x08).
// - Not under match type 0x100.
// - With match type 0x200: only with the partner (0x80175AA8) in the ring and standing (state 1).
// - With types 0x10400: only with a third wrestler (loaded, not the CPU or its opponent, not in state
//   167, not flags_f1 0x01) standing in the ring.
// - Then ai_chance_by_advantage (1 when it passed).
// No Mercy: ai_lockup_whip_check (0x80101FE8). The ring test is flags5c 0x08 (No Mercy location
// 0x01); the match types are 0x100 / 0x200 / 0x10400 (No Mercy 0x1000 / 0x2000 / 0xC000); the
// partner is the g_ai_partner pointer (No Mercy g_wrestlers[s->partner]); the excluded state is 167
// (No Mercy 163, RunIn); the result is normalised to 0 / 1.
s32 ai_lockup_whip_check() {
    const Wrestler *self = g_ai_self;
    if (!(self->flags5c & flags5c::InRing))  // in the ring
        return 0;
    if (g_match_type & match_type::Singles)
        return 0;
    if (g_match_type & match_type::Tag) {
        const Wrestler *partner = g_ai_partner;
        if (!(partner->flags5c & flags5c::InRing))
            return 0;
        if (partner->state != state::Standing)
            return 0;
    }
    if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
        s32 i;
        // The original walks the records through the g_wrestlers pointer at 0x80175A74.
        for (i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->roster_id == -1)  // an empty slot (No Mercy's roster_id)
                continue;
            if (w->slot == g_ai_self->slot)
                continue;
            if (w->slot == g_ai_opp->slot)
                continue;
            if (w->state == state::RunIn)
                continue;
            if (w->flags_f1 & flags_f1::NextEntrantPending)
                continue;
            if (w->state != state::Standing)
                continue;
            if (w->flags5c & flags5c::InRing)  // in the ring
                break;
        }
        if (i == 4)
            return 0;
    }
    return ai_chance_by_advantage() != 0 ? 1 : 0;  // the original passes a0 = 1, which it ignores
}

// N64 0x80113CA0: whether the CPU (being whipped from behind, AI situation for mode 125) may try its
// tag / run-in answer.
// - Never in match type 0x100 or with its end_flags 0x01.
// - In a tag match (type 0x200): its partner must be standing (state 1) at flags5c 0x08 and have the
//   attrs +0x34 bit 0x500000 when the CPU is at 0x08, 0x200000 when it is at 0x20.
// - In match types 0x10400: the record at 0x80175A74 is checked the same way four times (see the
//   loop).
// - Then ai_chance_by_advantage.
s32 ai_lockup_tag_check() {
    u32 type_bits = g_match_type;
    if (type_bits & match_type::Singles)
        return 0;
    Wrestler *cpu = g_ai_self;  // the CPU
    if (cpu->end_flags & end_flags::Out)
        return 0;
    if (type_bits & match_type::Tag) {
        Wrestler *partner = g_ai_partner;
        if (!(partner->flags5c & flags5c::InRing))
            return 0;
        if (partner->state != state::Standing)
            return 0;
        if (cpu->flags5c & flags5c::InRing) {
            if (!(mem_u32(partner->attrs + 0x34) & 0x500000))
                return 0;
        }
        if (g_ai_self->flags5c & flags5c::OnFloor) {
            if (!(mem_u32(g_ai_partner->attrs + 0x34) & 0x200000))
                return 0;
        }
    }
    if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
        Wrestler *self = g_ai_self;
        Wrestler *opp = g_ai_opp;
        // ? the N64 pointer at 0x80175A74 (the word after the CPU pointer), read once: a wrestler
        // record by the fields read. The loop below never moves on from it, so all four passes test
        // the same record (i ends 0 or 4).
        Wrestler *rec = &g_wrestlers[(mem_u32(A_AI_WRESTLERS) - A_WRESTLERS) / 788u];
        s16 rec_roster_id = rec->roster_id;  // read once, before the loop
        s32 i = 0;
        for (; i < 4; i++) {
            if (rec_roster_id == -1)
                continue;
            if (rec->slot == self->slot)
                continue;
            if (rec->slot == opp->slot)
                continue;
            if (rec->state == state::RunIn)
                continue;
            if (rec->flags_f1 & flags_f1::NextEntrantPending)
                continue;
            if (rec->state != state::Standing)
                continue;
            if (!(rec->flags5c & flags5c::InRing))
                continue;
            u16 self_place = self->flags5c;
            if ((self_place & flags5c::InRing) && (mem_u32(rec->attrs + 0x34) & 0x500000))
                break;
            if ((self_place & flags5c::OnFloor) &&(mem_u32(rec->attrs + 0x34) & 0x200000))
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

// N64 0x80114A44: the CPU's press in a struggle, with `n` (the caller's count).
// - First roll: on skill (block +0x20) x the struggle rate, made certain (1000) at situations 5-6
//   against an opponent with flags_e9 0x04 and a perceived health lead of 41 or more
//   (block +0x4C - +0x3C); presses 0xC020 (block +0x0E).
// - Second roll, holding a d-pad direction (dpad_held 0xF00) with the record's +0x30C over n: 1000
//   under rule 0x08, else the table chance by both +22 traits once a region the opponent's move
//   hurts is below the table threshold + the margin; presses 15.
void ai_ground_hold_struggle_points(s32 n) {
    f32 rate = ai_struggle_rate(g_ai_blk);
    s32 press_chance = (s32)((f32)mem_s32(blk(0x20)) * rate);  // its skill x the rate
    s32 situation = mem_s32(blk(0x1C));
    if (situation < 7 && !(situation < 5) && (g_ai_opp->flags_e9 & flags_e9::CpuControlled)) {
        if (!(mem_s16(blk(0x4C)) - mem_s16(blk(0x3C)) < 41))
            press_chance = 1000;
    }
    if (chance_check(press_chance))
        mem_w16(blk(0x0E), (btn::A | btn::B | btn::L));  // the press
    Wrestler *self = g_ai_self;
    s32 left = self->points - n - 1;
    if (left < 0)
        left = 0;
    press_chance = 0;
    if ((self->dpad_held & btn::DPad) && left > 0) {
        if (g_match_rules & match_rules::Knockout) {
            press_chance = 1000;
        } else {
            Wrestler *o = g_ai_opp;
            u32 row = 8u * (u32)(3 * (s32)mem_s8(self->attrs + 22) + (s32)mem_s8(o->attrs + 22));
            s32 threshold = mem_s32(0x801532F4 + row) + left;  // the threshold for the two traits, plus the margin
            s32 chance = mem_s32(0x801532F8 + row);
            u32 move_rec = o->move;
            for (s32 i = 0; i < 5; i++) {
                if (mem_s8(move_rec + 18 + i) > 0) {  // the opponent's move hurts region i
                    if (mem_f32(blk(0x28 + 4u * (u32)i)) < (f32)threshold) {
                        press_chance = chance;
                        break;
                    }
                }
            }
        }
    }
    if (chance_check(press_chance))
        mem_w16(blk(0x0E), btn::CButtons);
}

// N64 0x8011E6DC: a per-mille chance from the table 0x80153380 (s16) by the opponent's
// strikes_defender_guard_count value (capped at 3), x 1.5 when the block's +0x90 record has bit 0x8000 in its word
// +0x1FDC (opponent at flags8a 0x01) / +0x1F9C (otherwise) or the CPU's finisher (0x80175130) is 254
// / 252.
s32 ai_ground_strikes_a_chance() {
    s32 guard_count = strikes_defender_guard_count(g_ai_opp->slot);
    if (!(guard_count < 4))
        guard_count = 3;
    f32 factor = 1.0f;
    if (g_ai_opp->flags8a & flags8a::FaceDown) {
        if ((mem_u32(mem_u32(blk(0x90)) + 8156) & 0x8000) ||
            mem_u32(A_AI_FINISHER + 4u * (u32)(s32)g_ai_self->slot) == 254)  // the slot's finisher
            factor = 1.5f;
    } else {
        if ((mem_u32(mem_u32(blk(0x90)) + 8092) & 0x8000) ||
            mem_u32(A_AI_FINISHER + 4u * (u32)(s32)g_ai_self->slot) == 252)  // the slot's finisher
            factor = 1.5f;
    }
    return (s32)((f32)mem_s16(0x80153380 + 2u * (u32)guard_count) * factor);
}

// N64 0x8011E7E4: a per-mille chance from the perceived health of the opponent (block +0x4C, capped
// at 250): (250 - it) / 25 x the factor of the CPU's trait 0x80175B52 (f32 table 0x80153388), x 10.
s32 ai_ground_strikes_taunt_chance() {
    s32 health = mem_s16(blk(0x4C));
    if (!(health < 251))
        health = 250;
    s32 steps = (250 - health) / 25;
    f32 factor = mem_f32(0x80153388 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_39));
    s32 scaled = (s32)((f32)steps * factor);
    return scaled * 10;
}

// N64 0x8012396C: leaving the ring or getting onto a raised place while running at `angle`.
// - Clears flags86 0x4000 first; nothing with flags86 0x28.
// - By where the runner is (flags5c 0x08 / 0x20 / 0x40), C-down (buttons 0x08) or C-up (0x04) near
//   an edge, within 682 of the edge's direction, sets dir and state 0x9C (156) / 0x9D (157) and
//   returns 1.
s32 run_exit_check(WrestlerCtx *ctx, s32 angle) {
    Wrestler *w = ctx->self;
    u16 flags_before = w->flags86;
    w->flags86 = flags_before & (u16)~flags86::RunToApron;
    if (flags_before & (flags86::ToCorner | flags86::Whipped))
        return 0;
    u16 where = w->flags5c;
    Vec3 edge_point;
    f32 dist = 0.0f;  // f20; set on every path that reads it
    if (where & flags5c::InRing) {
        if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && (ctx->buttons & (btn::CUp | btn::CDown)) &&
            (ctx->rec_a->flags5c & (flags5c::OnApron | flags5c::OnFloor | flags5c::RaisedPlace))) {
            if (side_point(&w->point_120, angle, &edge_point) == 0) {
                dist = line_xz(&w->point_120, &edge_point, 0);  // the distance to the side point
                if (80.0 <= (f64)dist && (f64)dist <= 95.0 && (f64)absf(edge_point.x) < 140.0) {
                    if (!(abs_i(angle_diff(angle, 0)) < 682))
                        return 0;
                    w->dir = ring_side::Far;
                    wrestler_set_state_now(w, state::RunOffEdge);  // 0x9C
                    w->state_counter |= 4;
                    return 1;
                }
            }
        }
        if ((ctx->buttons & btn::CUp) && (w->flags86 & flags86::Directed)) {
            s16 dir = w->dir;
            if (dir == ring_side::Right || dir == ring_side::Left)
                dist = w->point_120.x;
            else if (dir == ring_side::Far || dir == ring_side::Near)
                dist = w->point_120.z;
            s32 ok = 0;
            dir = w->dir;
            if (dir >= 0) {
                if (dir < 2) {
                    if (185.0 <= (f64)dist && (f64)dist <= 200.0)
                        ok = 1;
                } else if (dir < 4) {
                    if ((f64)dist <= -185.0 && -200.0 <= (f64)dist)
                        ok = 1;
                }
            }
            if (ok) {
                w->flags86 |= flags86::RunToApron;
                weapon_release(w);  // drops the weapon
                wrestler_set_state_now(w, state::RunOffEdge);  // 0x9C
                return 1;
            }
        }
        if (!(ctx->buttons & btn::CDown))
            return 0;
        if (!may_leave_ring(w))
            return 0;
        if (!(ctx->rec_a->flags5c & (flags5c::OnApron | flags5c::OnFloor | flags5c::RaisedPlace)))
            return 0;
        side_point(&w->point_120, angle, &edge_point);  // (its result is not used here)
        f32 edge_dist = line_xz(&w->point_120, &edge_point, 0);
        if (!(80.0 <= (f64)edge_dist))
            return 0;
        if (!((f64)edge_dist <= 95.0))
            return 0;
        wrestler_set_state_now(w, state::RunOffEdge);  // 0x9C
        return 1;
    }
    if (where & flags5c::OnFloor) {
        if (ctx->buttons & btn::CUp) {
            if (illegal_check(w) || (g_match_type & match_type::Tag)) {
                u16 flags = w->flags86;
                if ((flags & flags86::Directed) && !(flags & flags86::OutsideDiagonal)) {
                    s32 side = (ring_zone_of(&w->point_120) + 2) & 3;
                    if (side == w->dir) {
                        if (side == ring_side::Far || side == ring_side::Near)
                            dist = absf(w->point_120.z);
                        else if (side == ring_side::Right || side == ring_side::Left)
                            dist = absf(w->point_120.x);
                        if ((f64)dist < 335.0 && 280.0 < (f64)dist) {
                            s16 dir = w->dir;
                            if (dir == ring_side::Far || dir == ring_side::Near)
                                dist = absf(w->point_120.x);
                            else if (dir == ring_side::Right || dir == ring_side::Left)
                                dist = absf(w->point_120.z);
                            if ((f64)dist < 230.0) {
                                w->flags86 |= flags86::RunToApron;
                                weapon_release(w);  // drops the weapon
                                wrestler_set_state_now(w, state::RunOntoRaisedPlace);  // 0x9D
                                return 1;
                            }
                        }
                    }
                }
            }
        }
        if (!(ctx->buttons & btn::CDown))
            return 0;
        if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && ctx->self->ring_zone == ring_side::Far) {
            f32 x = w->pos.x;
            s32 side = ring_side::None;
            if (-215.0 < (f64)x && (f64)x < -160.0)
                side = ring_side::Right;
            x = w->pos.x;
            if ((f64)x < 215.0 && 160.0 < (f64)x)
                side = ring_side::Left;
            if (side != ring_side::None) {
                if (abs_i(angle_diff(angle, mem_s32(A_SIDE_ANGLES + 4u * (u32)side))) < 682) {
                    w->dir = (s16)side;
                    wrestler_set_state_now(w, state::RunOntoRaisedPlace);  // 0x9D
                    w->state_counter |= 1;
                    return 1;
                }
            }
        }
        if (!illegal_check(w))
            return 0;
        s32 side = ring_side::None;
        f32 x = w->pos.x;
        if (-230.0 < (f64)x && (f64)x < 230.0) {
            f32 z = w->pos.z;
            if ((f64)z < 335.0 && 280.0 < (f64)z)
                side = ring_side::Far;
            z = w->pos.z;
            if (-335.0 < (f64)z && (f64)z < -280.0)
                side = ring_side::Near;
        }
        f32 z = w->pos.z;
        if (-230.0 < (f64)z && (f64)z < 230.0) {
            x = w->pos.x;
            if ((f64)x < 335.0 && 280.0 < (f64)x)
                side = ring_side::Right;
            x = w->pos.x;
            if (-335.0 < (f64)x && (f64)x < -280.0)
                side = ring_side::Left;
        }
        if (side == ring_side::None)
            return 0;
        if (!(abs_i(angle_diff(angle, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side))) < 682))
            return 0;
        w->dir = (s16)side;
        wrestler_set_state_now(w, state::RunOntoRaisedPlace);  // 0x9D
        return 1;
    }
    if (where & flags5c::RaisedPlace) {
        if (illegal_check(w) && (ctx->buttons & (btn::CUp | btn::CDown))) {
            f32 z = w->pos.z;
            if (310.0 < (f64)z && (f64)z < 325.0) {
                if (abs_i(angle_diff(angle, 2048)) < 682) {
                    w->dir = ring_side::Near;
                    wrestler_set_state_now(w, state::RunOffEdge);  // 0x9C
                    w->state_counter |= 8;
                    return 1;
                }
            }
        }
        if (!(ctx->buttons & btn::CDown))
            return 0;
        if (!may_leave_ring(w))
            return 0;
        f32 z = w->pos.z;
        if (!((f64)z < 528.0))
            return 0;
        if (!(274.0 < (f64)z))
            return 0;
        s32 side = ring_side::None;
        f32 x = w->pos.x;
        if ((f64)x < -75.0 && -130.0 < (f64)x)
            side = ring_side::Left;
        x = w->pos.x;
        if (75.0 < (f64)x && (f64)x < 130.0)
            side = ring_side::Right;
        if (side == ring_side::None)
            return 0;
        if (!(abs_i(angle_diff(angle, mem_s32(A_SIDE_ANGLES + 4u * (u32)side))) < 682))
            return 0;
        w->dir = (s16)side;
        wrestler_set_state_now(w, state::RunOffEdge);  // 0x9C
        w->state_counter |= 2;
        return 1;
    }
    return 0;
}

// N64 0x801255E0: counts a hit (and its damage) in the current damage history entry (the byte pair
// at damage_history + 2 x +0x2F4); nothing for mode != 0 or no damage.
// (No counterpart given; it is No Mercy's damage_history_add (0x80111F90) line for line.)
void damage_history_add(Wrestler *w, s32 damage, s32 mode) {
    if (mode != 0)
        return;
    if (damage == 0)
        return;
    u32 entry = w->damage_history + 2u * (u32)w->damage_hist_pos;  // the current entry
    mem_w8(entry, (u8)(mem_u8(entry) + 1));
    entry = w->damage_history + 2u * (u32)w->damage_hist_pos;
    mem_w8(entry + 1, (u8)(mem_u8(entry + 1) + damage));
}

// N64 0x80125630: sums the damage history's 30 (hits, damage) pairs: *hits, and *ratio the damage per
// hit (0 with no hits); returns the ratio (0 with no hits).
// (No counterpart given; it is No Mercy's damage_history_ratio (0x80111FE0).)
s32 damage_history_ratio(const Wrestler *w, s32 *hits, s32 *ratio) {
    *hits = 0;
    s32 damage = 0;
    s32 total_hits = 0;
    for (s32 i = 0; i < 30; i++) {
        total_hits = *hits + mem_u8(w->damage_history + 2u * (u32)i);
        *hits = total_hits;
        damage += mem_u8(w->damage_history + 2u * (u32)i + 1);
    }
    if (total_hits == 0) {
        *ratio = 0;
        return 0;  // (v0 holds the loop's last slti, 0)
    }
    s32 per_hit = VP_DIV(damage, total_hits);
    *ratio = per_hit;
    return per_hit;
}

// N64 0x801256C4: the damage of `src`'s current move (its `move` record) landed by `att` on `d`.
// - The damage: the base (+0x06) scaled by att's region condition + 50 %, plus (strength - defence)
//   x base / 10 and the spirit difference / 20 (each part not below 0), x1.2 in finisher mode.
// - It comes off d's health (mode 1 in states 72 / 76 / 78, 2 with the move's flag 0x8000000) and
//   goes into the damage history.
// - A quarter of it comes off +0x28 (not below 64).
// - Then the five regions (state 76 adds the table by both +22 traits), the weakest region, then
//   the spirit each side gets (+0x07 / +0x08).
// - Returns the damage.
// (No counterpart given; it does what No Mercy's apply_damage (0x80112074) and spirit_exchange do.)
s32 apply_damage(Wrestler *src, Wrestler *att, Wrestler *d) {
    u32 move_rec = src->move;
    s32 region = mem_s8(move_rec + 11);
    s32 base = mem_s8(move_rec + 6);
    s32 hit_kind = mem_s8(move_rec + 12);
    f32 condition = wrestler_region_condition(att, region);
    s32 parts[3];
    parts[0] = (s32)(((f64)condition + 50.0) * (f64)base * 0.01);
    parts[1] = ((s32)mem_s8(att->attrs + 10 + region) - (s32)mem_s8(d->attrs + 15 + hit_kind)) * base / 10;
    if (base != 0)
        parts[2] = (att->spirit - d->spirit) / 20;
    else
        parts[2] = 0;
    s32 damage = 0;
    for (s32 i = 0; i < 3; i++) {
        if (parts[i] < 0)
            parts[i] = 0;
        damage += parts[i];
    }
    if (att->flags_ee & flags_ee::FinisherMode)  // finisher mode
        damage = (s32)((f64)damage * 1.2);
    s32 mode = (d->state == state::GroundHoldDefender || d->state == state::PinDefender ||
                d->state == state::PinFromMoveDefender) ? 1 : 0;
    if (mem_u32(move_rec + 28) & 0x8000000)
        mode = 2;
    wrestler_add_health(d, -damage, mode);
    if (mode == 0 && damage != 0) {  // damage_history_add, inlined
        u32 entry = d->damage_history + 2u * (u32)d->damage_hist_pos;
        mem_w8(entry, (u8)(mem_u8(entry) + 1));
        entry = d->damage_history + 2u * (u32)d->damage_hist_pos;
        mem_w8(entry + 1, (u8)(mem_u8(entry + 1) + damage));
    }
    s32 max_cut = damage / 4;
    if (max_cut <= 0 && base != 0)
        max_cut = 1;
    wf<u16>(d, 0x28) = (u16)((u16)d->health_max - max_cut);  // No Mercy's health_max
    if ((s16)(u16)d->health_max < 65)
        wf<u16>(d, 0x28) = 64;
    for (s32 i = 0; i < 5; i++) {
        f32 region_damage = (f32)mem_s8(move_rec + 18 + i);
        if (d->state == state::GroundHoldDefender && !((f64)region_damage == 0.0))
            region_damage = region_damage + mem_f32(0x801535C4 + 12u * (u32)(s32)mem_s8(att->attrs + 22) +
                                                    4u * (u32)(s32)mem_s8(d->attrs + 22));
        region_damage = -region_damage;
        region_add(d, i, region_damage);  // region_add
    }
    if (hit_kind != 4) {
        f32 lowest = 50.0f;
        for (s32 i = 0; i < 4; i++)
            if (wf<f32>(d, 0x2A4 + 4u * (u32)i) <= lowest)
                lowest = wf<f32>(d, 0x2A4 + 4u * (u32)i);
        if (wf<f32>(d, 0x2A4 + 4u * (u32)hit_kind) <= lowest)
            d->weakest_region = (u8)hit_kind;
    }
    s32 att_spirit_gain = mem_s8(move_rec + 7);  // the attacker's spirit
    if (att->state != state::GroundHoldDefender && att->health < 49)
        att_spirit_gain += 3;
    if (att->bonus_flags & bonus_flags::Bled) {
        att_spirit_gain += mem_s8(0x801535C0 + (u32)(s32)mem_s8(att->attrs + 5));
        if (att_spirit_gain < 0)
            att_spirit_gain = 0;
    }
    wrestler_add_spirit(att, att_spirit_gain);
    s32 d_spirit_gain = mem_s8(move_rec + 8);  // the defender's
    if (d->bonus_flags & bonus_flags::Bled)
        d_spirit_gain += mem_s8(0x801535C0 + (u32)(s32)mem_s8(d->attrs + 5));
    wrestler_add_spirit(d, d_spirit_gain);
    spirit_update(d, 3);
    att->flags_ee |= flags_ee::DamageExchanged;
    d->flags_ee |= flags_ee::DamageExchanged;
    return damage;
}

// N64 0x80125B08: how long a wrestler stays down, pinned or held, by `op`.
// - Ops 0 / 2 / 4-7 are 0 in finisher mode.
// - Op 0 (down): 180 + 3 x finisher_heat - (health + spirit) / 2 - 80 x down_count (minus 2 under
//   other's flags8c 0x04), x 1.5 at flags5c 0x20 in a tag match (type 0x200), x 0.65 at flags5c 0x10.
// - Op 1: the pin (doubled under rule 0x80000).
// - Op 2: 100 - spirit / 2 - health / 4.
// - Op 3: 60 in finisher mode, else op 6.
// - Op 4: 180 - spirit / 2 - health / 4, 0 with the count-out on and under 6 counts left.
// - Op 5 / 6: (200 / 300 + other.spirit / 2 - (spirit / 4 + health)) / 2.
// - Op 7: op 2's x 8 with flags78 0x04, else x 4.
// - Op 8: (256 - health) / 3 + (100 - spirit) / 2 + 5 x +0x310.
// - Never below 0.
// (No counterpart given; it is No Mercy's escape_time (0x8011241C), with the differences listed in the json.)
s32 escape_time(Wrestler *w, Wrestler *other, s32 op) {
    s32 duration;
    switch (op) {
    case 0: {
        if (w->flags_ee & flags_ee::FinisherMode)
            return 0;
        s32 base = 3 * w->finisher_heat + 180;
        s32 condition = (w->health + w->spirit) / 2;
        s32 downs = (other->flags8c & flags8c::GrappleFinisher) ? w->down_count - 2 : w->down_count;
        s32 down_cut = downs * 80;
        duration = base - condition - down_cut;
        if ((g_match_type & match_type::Tag) && (w->flags5c & flags5c::OnFloor))
            duration = (s32)((f64)duration * 1.5);
        if (w->flags5c & flags5c::OnApron)
            duration = (s32)((f64)duration * 0.65);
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
            u32 offset = 0;
            do {
                offset += 4;
                band++;
            } while (mem_s16(0x801535E8 + offset) < heat);
        }
        s32 base = (s16)(other->spirit / 5) + (mem_s16(0x801535EA + 4u * (u32)band) + 95);
        s32 pins = w->pin_count * 2;  // No Mercy's pin_count
        s32 condition = (s16)(w->spirit / 3) + w->health / 2;
        // damage_history_ratio, inlined
        s32 hits = 0, damage = 0;
        for (s32 i = 0; i < 30; i++) {
            hits += mem_u8(w->damage_history + 2u * (u32)i);
            damage += mem_u8(w->damage_history + 2u * (u32)i + 1);
        }
        s32 ratio = (hits == 0) ? 0 : VP_DIV(damage, hits);
        s32 ratio_extra = ratio - 15;
        if (ratio_extra < 0)
            ratio_extra = 0;
        duration = base + pins - condition + ratio_extra;
        if (g_match_rules & match_rules::SlowCount) {
            duration = (s32)((f64)duration + (f64)duration);
            if (duration < 180)
                break;
            if (w->spirit < 90)
                break;
            duration = 175;
        } else {
            if (duration < 90)
                break;
            if (w->spirit < 90)
                break;
            duration = 87;
        }
        break;
    }
    case 2:
        if (w->flags_ee & flags_ee::FinisherMode)
            return 0;
        duration = 100 - (w->spirit / 2 + w->health / 4);
        break;
    case 3:
        // The ground hold: a fixed 60 in finisher mode, else op 6's time.
        if (w->flags_ee & flags_ee::FinisherMode) {
            duration = 60;
            break;
        }
        duration = (300 + other->spirit / 2 - (w->spirit / 4 + w->health)) / 2;
        break;
    case 4:
        if (w->flags_ee & flags_ee::FinisherMode)
            return 0;
        duration = 180 - (w->spirit / 2 + w->health / 4);
        if (mem_s8(A_COUNTOUT_OPTION) != countout::Off)  // the count-out on (No Mercy A_COUNTOUT)
            if (mem_s32(A_COUNTOUT_LEFT) < 6)  // g_countout_left
                duration = 0;
        break;
    case 5:
        if (w->flags_ee & flags_ee::FinisherMode)
            return 0;
        duration = (200 + other->spirit / 2 - (w->spirit / 4 + w->health)) / 2;
        break;
    case 6:
        if (w->flags_ee & flags_ee::FinisherMode)
            return 0;
        duration = (300 + other->spirit / 2 - (w->spirit / 4 + w->health)) / 2;
        break;
    case 7:
        if (w->flags_ee & flags_ee::FinisherMode)
            return 0;
        duration = 100 - (w->spirit / 2 + w->health / 4);
        duration = (w->flags78 & flags78::Strong) ? duration * 8 : duration * 4;
        break;
    case 8:
        // No finisher-mode test here.
        duration = (256 - w->health) / 3 + (100 - w->spirit) / 2 + 5 * w->tko_count;
        break;
    default:
        // Ops 9 and up: the original returns whatever its caller left in a3 (clamped at 0).
        VP_UNDECOMPILED("op above 8: the result is the caller's leftover a3");
    }
    if (duration < 0)
        duration = 0;
    return duration;
}

// N64 0x80128660: a bit per wrestler slot (bit i for slot i): present (+0x18 not -1), without
// flags_e9 0x04 and with flags_e9 0x08.
u8 slots_human_legal_mask() {
    u32 bits = 0;
    for (s32 i = 3; i >= 0; i--) {
        Wrestler *w = &g_wrestlers[i];
        bits <<= 1;
        if (w->roster_id == -1)
            continue;
        u8 flags = w->flags_e9;
        if (flags & flags_e9::CpuControlled)
            continue;
        if (flags & flags_e9::Legal)
            bits |= 1;
    }
    return (u8)(bits & 0xFF);
}

// N64 0x801286C0: the word at +0x30C of the wrestler in `slot`, or -1 when the slot is not in the
// match (+0x18 == -1).
s32 wrestler_points(s32 slot) {
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("slot outside 0..3");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    if (w->roster_id == -1)  // the slot is empty (No Mercy's roster_id)
        return -1;
    return w->points;  // ? not named yet
}

// N64 0x80128A8C: resets the count-out count: shows the count-out HUD, clears the count-out clock
// (0x8015DBBC: minutes, seconds, frames) and sets g_countout_left (0x80175120) to the start value
// for the count-out option (0x800A4050) from the table 0x80153780.
void countout_restart() {
    hud_countout_show();
    s32 zero_clock[3];
    clock_init(zero_clock, 0, 0);
    for (s32 i = 0; i < 3; i++)
        mem_w32(A_COUNTOUT_CLOCK + 4u * (u32)i, (u32)zero_clock[i]);
    mem_w32(A_COUNTOUT_LEFT, (u32)(s32)mem_s8(A_COUNTOUT_COUNTS + (u32)(s32)mem_s8(A_COUNTOUT_OPTION)));  // g_countout_left
}

// N64 0x80128AD8: the count-out count, once a frame.
// - Only with the count-out option on (0x800A4050), without g_match_rules 0x04 and with no pin under
//   way (0x8015DBA8 == -1); returns 0 otherwise.
// - With no legal man (flags_e9 0x08) of the match outside the ring (flags5c 0x20) the count is
//   reset (as countout_restart).
// - Otherwise, unless match_can_interrupt, the count-out clock 0x8015DBBC ticks at 30 frames a
//   second and each time its seconds reach the pace (2 while 6 or more counts are left, 3 for 3-5,
//   4 below 3) one count goes off g_countout_left, the clock is cleared and the HUD shows the counts
//   made.
// - When no counts are left: match_result(0x10000), with the bell when it returns 1; returns its
//   result.
s32 countout_tick() {
    if (mem_s8(A_COUNTOUT_OPTION) == countout::Off)  // the count-out option
        return 0;
    if (g_match_rules & match_rules::InRingOnly)
        return 0;
    if (mem_s32(A_PIN_SLOT) != -1)  // a pin under way (No Mercy's A_PIN_SLOT)
        return 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // not in the match
            continue;
        if (!(w->flags5c & flags5c::OnFloor))  // in the ring
            continue;
        if (w->flags_e9 & flags_e9::Legal)  // a legal man outside
            break;
    }
    if (i == 4) {
        // Nobody to count: the count starts again (countout_restart inline).
        hud_countout_show();
        s32 zero_clock[3];
        clock_init(zero_clock, 0, 0);
        for (s32 k = 0; k < 3; k++)
            mem_w32(A_COUNTOUT_CLOCK + 4u * (u32)k, (u32)zero_clock[k]);
        mem_w32(A_COUNTOUT_LEFT, (u32)(s32)mem_s8(A_COUNTOUT_COUNTS + (u32)(s32)mem_s8(A_COUNTOUT_OPTION)));  // g_countout_left
        return 0;
    }
    if (match_can_interrupt())  // No Mercy's match_can_interrupt
        return 0;
    if (mem_s32(A_COUNTOUT_LEFT) != 0) {  // g_countout_left
        s32 count_clock[3];
        for (s32 k = 0; k < 3; k++)
            count_clock[k] = mem_s32(A_COUNTOUT_CLOCK + 4u * (u32)k);
        clock_tick(count_clock, 30);
        for (s32 k = 0; k < 3; k++)
            mem_w32(A_COUNTOUT_CLOCK + 4u * (u32)k, (u32)count_clock[k]);
        s32 left = mem_s32(A_COUNTOUT_LEFT);
        s32 pace;
        if (left < 3)
            pace = 4;
        else
            pace = (left < 6) ? 3 : 2;  // (-(left < 6) & 3) | 2
        if (mem_s32(0x8015DBC0) != pace)  // the clock's seconds
            return 0;
        mem_w32(A_COUNTOUT_LEFT, (u32)(mem_s32(A_COUNTOUT_LEFT) - 1));
        s32 zero_clock[3];
        clock_init(zero_clock, 0, 0);
        for (s32 k = 0; k < 3; k++)
            mem_w32(A_COUNTOUT_CLOCK + 4u * (u32)k, (u32)zero_clock[k]);
        // The counts made: the start value less the counts left.
        hud_countout_number((s16)((s32)(s8)mem_u8(A_COUNTOUT_COUNTS + (u32)(s32)mem_s8(A_COUNTOUT_OPTION)) -
                                  mem_s32(A_COUNTOUT_LEFT)));
        if (mem_s32(A_COUNTOUT_LEFT) != 0)
            return 0;
    }
    s32 result = match_result(result_cause::CountOut);
    if (result != 1)
        return result;
    host_sfx(1);  // the bell
    return result;
}

// N64 0x8012C1CC: does nothing.
void match_fall_recorded_nop() {
}

// N64 0x8012C36C: decides a match without playing it.
// - match_simulate_pick_sides picks the winner(s) and loser(s).
// - The result is drawn for the first winner: over-the-top/0x10000 when
//   match_simulate_result_allowed allows it (and, if any other result is allowed, on a 50/1000
//   chance), else count-out 0x8000 (on a 500 / 400 / 100 chance when pin or submission is allowed
//   too), else submission 0x1000 or pin 0x2000 (submission on a 500 / 400 chance when pin is allowed
//   too).
// - For a submission or pin the finishing move (the first loser's move_link) is drawn from the
//   winner's moves of that kind (finish_moves_list, kind 128 / 512) by category bit (0x80000000 on
//   600/1000, then 0x40000000 and 0x20000000 on 500/1000 each, then 0x10000000), the pin's only on
//   a 500/1000 chance.
// - Then the clock is moved on (match_simulate_advance_clock) and the fall recorded
//   (match_record_fall with 0x01100000).
void match_simulate_result() {
    u32 list = heap_alloc(1168);   // the winner's moves of the kind (finish_moves_list)
    u32 picks = heap_alloc(1168);  // the ones with the category bit (finish_moves_pick)
    // the two 292-word lists are host arrays here (the callees take host pointers); the heap blocks are
    // still taken and freed as in the original but stay unwritten
    static s32 list_h[292], picks_h[292];
    s32 winners[2];
    s32 losers[3];
    match_simulate_pick_sides(winners, losers);
    if ((u32)winners[0] >= 4)
        VP_UNDECOMPILED("winner slot outside 0..3");  // the original does not check
    Wrestler *w = &g_wrestlers[winners[0]];
    u32 code;
    if (match_simulate_result_allowed(w, result_cause::CountOut) &&
        (!(match_simulate_result_allowed(w, result_cause::Pinfall) || match_simulate_result_allowed(w, result_cause::Submission) ||
           match_simulate_result_allowed(w, result_cause::Tko)) ||
         chance_check(50))) {
        code = result_cause::CountOut;
    } else {
        s32 chance;
        if (g_match_rules & match_rules::PointRule)
            chance = 500;
        else
            chance = (mem_u32(w->attrs + 0x30) & 4) ? 400 : 100;
        if (match_simulate_result_allowed(w, result_cause::Tko) &&
            (!(match_simulate_result_allowed(w, result_cause::Pinfall) || match_simulate_result_allowed(w, result_cause::Submission)) ||
             chance_check(chance))) {
            code = result_cause::Tko;
        } else {
            chance = (g_match_rules & match_rules::PointRule) ? 500 : 400;
            if (match_simulate_result_allowed(w, result_cause::Submission) &&
                (!match_simulate_result_allowed(w, result_cause::Pinfall) || chance_check(chance)))
                code = result_cause::Submission;
            else
                code = result_cause::Pinfall;
        }
    }
    if ((u32)losers[0] >= 4)
        VP_UNDECOMPILED("loser slot outside 0..3");  // the original does not check
    g_wrestlers[losers[0]].move_link = -1;
    if (code & (result_cause::Submission | result_cause::Pinfall)) {
        if (code & result_cause::Submission) {
            s32 move_id = -1;
            if (finish_moves_list(w, list_h, 128)) {
                if (chance_check(600))
                    move_id = finish_moves_pick(list_h, picks_h, 0x80000000u);
                if (move_id == -1 && chance_check(500))
                    move_id = finish_moves_pick(list_h, picks_h, 0x40000000u);
                if (move_id == -1 && chance_check(500))
                    move_id = finish_moves_pick(list_h, picks_h, 0x20000000u);
                if (move_id == -1)
                    move_id = finish_moves_pick(list_h, picks_h, 0x10000000u);
            }
            g_wrestlers[losers[0]].move_link = (s16)move_id;
        }
        if (code & result_cause::Pinfall) {
            if (chance_check(500) && finish_moves_list(w, list_h, 512)) {
                s32 move_id = -1;
                if (chance_check(600))
                    move_id = finish_moves_pick(list_h, picks_h, 0x80000000u);
                if (move_id == -1 && chance_check(500))
                    move_id = finish_moves_pick(list_h, picks_h, 0x40000000u);
                if (move_id == -1 && chance_check(500))
                    move_id = finish_moves_pick(list_h, picks_h, 0x20000000u);
                if (move_id == -1)
                    move_id = finish_moves_pick(list_h, picks_h, 0x10000000u);
                g_wrestlers[losers[0]].move_link = (s16)move_id;
            }
        }
    }
    match_simulate_advance_clock(&code);
    match_record_fall(winners, losers, code | (result_cause::MatchOver | result_cause::Simulated), 1);
    heap_free(picks);
    heap_free(list);
}

// N64 0x8012C75C: picks the sides of a match decided without playing it.
// - winners[0..1] and losers[0..2] start at -1.
// - In match type 0x400 (elimination, entrants), every slot that is out (end_flags 0x01) takes the
//   next entrant while entrants are left (0x8015DBB8 below the entrant count 0x8015DBB4): the bit
//   is cleared, +0x90 comes from 0x800B5CC0, the slot's word 0x8009B0C0 from 0x800A44A8, the record
//   0x8009FCF8 + 28 x slot gets the entrant index.
// - Then, while entrants are left, a slot drawn from the bottom of the ranking
//   (match_simulate_draw_slot(..., 0)) is replaced by the next entrant the same way.
// - Last: the ranking is drawn again; in match type 0x200 one slot from the top wins with its
//   partner (slot ^ 1) over slot ^ 2 and ^ 3; otherwise one from the top beats one from the bottom.
void match_simulate_pick_sides(s32 *winners, s32 *losers) {
    s32 bins[25];  // match_simulate_rank_slots's ranking: five bins of {slot[4], count}
    winners[0] = -1;
    winners[1] = -1;
    losers[0] = -1;
    losers[1] = -1;
    losers[2] = -1;
    if (g_match_type & match_type::Elimination) {
        s32 count = mem_s32(A_ENTRANT_COUNT);  // the entrant count, read once for this loop
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            u16 flags = w->end_flags;
            if (!(flags & end_flags::Out))
                continue;
            s32 entrant = mem_s32(A_ENTRANT_NEXT);  // the next entrant
            if (!(entrant < count))
                continue;
            w->end_flags = flags & (u16)~end_flags::Out;
            wf<u16>(w, 0x90) = mem_u16(A_ENTRANT_ALLY_IDS + 2u * (u32)entrant);  // No Mercy's ally_id
            u8 level = mem_u8(A_ENTRANT_CPU_LEVEL + (u32)entrant);
            mem_w32(A_ENTRANT_NEXT, (u32)(entrant + 1));
            mem_w16(A_CPU_LEVEL + 2u * (u32)i, level);  // the slot's word (elimination_record's name word)
            mem_w32(A_FALL_TALLY_ENTRANT + 28u * (u32)i, (u32)entrant);
        }
        if (mem_s32(A_ENTRANT_NEXT) < mem_s32(A_ENTRANT_COUNT)) {
            s32 entrant;
            do {
                match_simulate_rank_slots(bins);
                s32 slot = match_simulate_draw_slot(bins, 0);
                if ((u32)slot >= 4)
                    VP_UNDECOMPILED("slot outside 0..3");  // the original does not check
                entrant = mem_s32(A_ENTRANT_NEXT);
                wf<u16>(&g_wrestlers[slot], 0x90) = mem_u16(A_ENTRANT_ALLY_IDS + 2u * (u32)entrant);
                u8 level = mem_u8(A_ENTRANT_CPU_LEVEL + (u32)entrant);
                mem_w32(A_ENTRANT_NEXT, (u32)(entrant + 1));
                mem_w16(A_CPU_LEVEL + 2u * (u32)slot, level);
                mem_w32(A_FALL_TALLY_ENTRANT + 28u * (u32)slot, (u32)entrant);
            } while (entrant + 1 < mem_s32(A_ENTRANT_COUNT));
        }
    }
    match_simulate_rank_slots(bins);
    if (g_match_type & match_type::Tag) {
        s32 slot = match_simulate_draw_slot(bins, 1);
        winners[0] = slot;
        winners[1] = slot ^ 1;
        losers[0] = winners[0] ^ 2;
        losers[1] = winners[0] ^ 3;
    } else {
        winners[0] = match_simulate_draw_slot(bins, 1);
        losers[0] = match_simulate_draw_slot(bins, 0);
    }
}

// N64 0x8012C9AC: ranks the slots for a match decided without playing it, into five bins of
// {slot[4] (-1 empty), count} (20 bytes a bin).
// - Every legal man (flags_e9 0x08) in the match that is not out (end_flags 0x01) goes in the bin
//   of its word 0x8009B0C0[slot], on a 50/1000 chance moved by -5..4 and clamped to 0..4.
// - With fewer than two such slots the ranking is slots 0 and 1 in bin 0 and every other bin empty.
void match_simulate_rank_slots(s32 *bins) {
    for (s32 bin_index = 0; bin_index < 5; bin_index++) {
        for (s32 k = 3; k >= 0; k--)
            bins[5 * bin_index + k] = -1;
        bins[5 * bin_index + 4] = 0;
    }
    s32 n = 0;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // not in the match
            continue;
        if (!(w->flags_e9 & flags_e9::Legal))  // not a legal man
            continue;
        if (w->end_flags & end_flags::Out)  // out
            continue;
        n++;
        s32 rank = mem_s16(A_CPU_LEVEL + 2u * (u32)i);
        if (chance_check(50)) {
            rank = (rank - 5) + rand_pool_next() % 10;
            if (rank < 0)
                rank = 0;
            else if (!(rank < 5))
                rank = 4;
        }
        if ((u32)rank >= 5)
            VP_UNDECOMPILED("rank outside the five bins");  // the original does not check
        s32 *bin = bins + 5 * rank;
        if ((u32)bin[4] >= 4)
            VP_UNDECOMPILED("bin already full");  // the original does not check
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

// N64 0x8012CB50: draws a slot from match_simulate_rank_slots's ranking and takes it out: from the top bin
// down (from_top != 0, starting at bin 4) or the bottom bin up (bin 0), the first bin with any
// slot, a random one of them (rand_pool_next % count); the rest move down and the last place is
// set to -1.
s32 match_simulate_draw_slot(s32 *bins, s32 from_top) {
    s32 bin_index = (from_top != 0) ? 4 : 0;
    for (;;) {
        if ((u32)bin_index >= 5)
            VP_UNDECOMPILED("every bin empty");  // ? the original walks on past the bins
        s32 *bin = bins + 5 * bin_index;
        if (bin[4] != 0) {
            s32 k = VP_REM(rand_pool_next(), bin[4]);
            if ((u32)k >= 4)
                VP_UNDECOMPILED("draw outside the bin");  // the original does not check
            s32 pick = bin[k];
            for (; k < 3; k++)
                bin[k] = bin[k + 1];
            bin[3] = -1;
            bin[4] = bin[4] - 1;
            return pick;
        }
        if (from_top == 0)
            bin_index++;
        else
            bin_index--;
    }
}

// N64 0x8012CC2C: moves the match clock on for a match decided without playing it.
// - With a pin, submission or count-out (code 0xB000) under g_match_rules 0x08 the code gets
//   0x20000000.
// - The time left to the limit, in seconds: under rule 0x10000 with the round length option
//   0x800A1B91, the round's (table 0x80153784) left, plus whole rounds left of option 0x8009FDC4
//   (table 0x80153790, the round count 0x80174EFC) when that is set; otherwise the time limit
//   option 0x8009C1C0 from the table 0x80153770.
// - It is capped at 180 / 90 s (code 0x20000000; the second under rule 0x10000) or 1500 / 300 s,
//   the cap doubled on a 300/1000 chance, and scaled by a random 0.1-0.999 (rand_pool_next % 900
//   + 100, thousandths); that many seconds go on g_match_minutes / seconds (0x80175AAC /
//   0x80175AB0).
// - In rounds (rule 0x10000, both options set) the minutes past a round's length start the next
//   round (0x80174EFC + 1), a clock at 0:00 is made 0:01, and with code 0x00808000 a clock under
//   0:11 gets 10 s more.
void match_simulate_advance_clock(u32 *code) {
    const u32 kSeconds = 0x80175AB0;  // the match clock's seconds
    u32 cause = *code;
    if ((cause & (result_cause::Submission | result_cause::Pinfall | result_cause::Tko)) && (g_match_rules & match_rules::Knockout))
        *code = cause | result_cause::SimShortMatch;
    s32 time_left;
    if ((g_match_rules & match_rules::PointRule) && mem_s8(A_ROUND_LENGTH_OPTION) != round_length::None &&
        mem_s8(A_ROUND_COUNT_OPTION) != 0) {
        s32 round_minutes = mem_s8(A_ROUND_MINUTES + (u32)(s32)mem_s8(A_ROUND_LENGTH_OPTION));  // the round length, minutes
        s32 rounds = mem_s8(A_ROUND_COUNTS + (u32)(s32)mem_s8(A_ROUND_COUNT_OPTION));
        time_left = (rounds - mem_s32(A_ROUND)) * 60 * round_minutes;
        time_left = time_left + (round_minutes - mem_s32(A_MATCH_CLOCK) - 1) * 60;
    } else if ((g_match_rules & match_rules::PointRule) && mem_s8(A_ROUND_LENGTH_OPTION) != round_length::None &&
               mem_s8(A_ROUND_COUNT_OPTION) == 0) {
        s32 round_minutes = mem_s8(A_ROUND_MINUTES + (u32)(s32)mem_s8(A_ROUND_LENGTH_OPTION));
        time_left = (round_minutes - mem_s32(A_MATCH_CLOCK) - 1) * 60;
    } else {
        s32 limit_minutes = mem_s8(A_TIME_LIMITS + (u32)(s32)mem_s8(A_TIME_LIMIT));  // the time limit, minutes
        time_left = (limit_minutes - mem_s32(A_MATCH_CLOCK) - 1) * 60;
    }
    time_left = time_left + 59 - mem_s32(kSeconds);
    s32 cap;
    if (*code & result_cause::SimShortMatch)
        cap = (g_match_rules & match_rules::PointRule) ? 90 : 180;
    else
        cap = (g_match_rules & match_rules::PointRule) ? 300 : 1500;
    if (chance_check(300))
        cap = cap << 1;
    if (cap < time_left)
        time_left = cap;
    s32 thousandths = rand_pool_next() % 900 + 100;
    f64 scaled = (f64)time_left * 0.001;  // the f64 at 0x80157050
    scaled = scaled * (f64)thousandths;
    s32 added_seconds = (s32)scaled;  // trunc.w.d
    s32 minutes = mem_s32(A_MATCH_CLOCK) + added_seconds / 60;
    mem_w32(A_MATCH_CLOCK, (u32)minutes);
    s32 seconds = mem_s32(kSeconds) + (added_seconds - (added_seconds / 60) * 60);
    mem_w32(kSeconds, (u32)seconds);
    if (!(seconds < 60)) {
        mem_w32(A_MATCH_CLOCK, (u32)(minutes + 1));
        mem_w32(kSeconds, (u32)(seconds - 60));
    }
    if (!(g_match_rules & match_rules::PointRule))
        return;
    s8 length_option = mem_s8(A_ROUND_LENGTH_OPTION);
    if (length_option == round_length::None)
        return;
    if (mem_s8(A_ROUND_COUNT_OPTION) == 0)
        return;
    if (!(mem_s32(A_MATCH_CLOCK) < mem_s8(A_ROUND_MINUTES + (u32)(s32)length_option))) {
        s32 over_minutes;
        do {
            over_minutes = mem_s32(A_MATCH_CLOCK) - mem_s8(A_ROUND_MINUTES + (u32)(s32)length_option);
            mem_w32(A_MATCH_CLOCK, (u32)over_minutes);
            mem_w32(A_ROUND, (u32)(mem_s32(A_ROUND) + 1));
        } while (!(over_minutes < mem_s8(A_ROUND_MINUTES + (u32)(s32)length_option)));
    }
    if (mem_s32(A_MATCH_CLOCK) == 0 && mem_s32(kSeconds) == 0)
        mem_w32(kSeconds, 1);
    if ((*code & (result_cause::Tko | result_cause::OutOfPoints)) && mem_s32(A_MATCH_CLOCK) == 0 && mem_s32(kSeconds) < 11)
        mem_w32(kSeconds, (u32)(mem_s32(kSeconds) + 10));
}

// N64 0x8012D024: whether result `code` is allowed for a match decided without playing it, for the
// winner `w`.
// - 0x2000 (pin): g_match_rules 0x20 without rule 0x10000, and not attrs +0x30 bit 0x4000.
// - 0x1000 (submission): rule 0x10.
// - 0x8000 (count-out): without rule 0x10000 rule 0x1001; with it, rule 0x1001 or the byte 0x800B5D15.
// - 0x10000: rule 0x400 or the count-out option 0x800A4050.
// - Anything else 0.
s32 match_simulate_result_allowed(Wrestler *w, s32 code) {
    if (code == result_cause::Pinfall) {
        if (g_match_rules & match_rules::PointRule)
            return 0;
        if (!(g_match_rules & match_rules::Pin))
            return 0;
        if (mem_u32(w->attrs + 0x30) & 0x4000)
            return 0;
        return 1;
    }
    if (code < 0x2001) {
        if (code == result_cause::Submission)
            return (g_match_rules & match_rules::Submission) != 0;
        return 0;
    }
    if (code == result_cause::Tko) {
        u32 rules = g_match_rules;
        if (!(rules & match_rules::PointRule))
            return (rules & (match_rules::Tko | match_rules::FirstBlood)) != 0;
        if (rules & (match_rules::Tko | match_rules::FirstBlood))
            return 1;
        return mem_s8(A_POINT_RULE_SETTING) != point_rule::Off;  // ?
    }
    if (code == result_cause::CountOut) {
        if (g_match_rules & match_rules::OverTheTop)
            return 1;
        return mem_s8(A_COUNTOUT_OPTION) != countout::Off;  // the count-out option
    }
    return 0;
}

// N64 0x8012D118: fills `out` with w's follow-up candidates.
// - out[0..291] are first set to -1.
// - The entry list is the pointer at 0x8003D924 (0x8003D92C with attrs +0x30 bit 0x04, 0x8003D928
//   with bit 0x02, the latter winning), 10-byte entries ended by id -1.
// - Ids 72, 83, 129, 139, 153, 168, 253, 255 and 287 are skipped; otherwise the slot's move for the
//   id (s16 table 0x800906B0, 0x448 bytes a slot) is taken when it is not 0 and the move record's
//   word +0x1C (0x800A4AC0, 0x4480 bytes a slot, 32 a record) has a bit of `mask`.
// - Each kept word is the move number (sign-extended) with bit 0x80000000 when the id is one of the
//   attribute record's +0x1C / +0x20 (No Mercy's finisher fields), 0x40000000 for ids 70, 71, 81,
//   82, 103, 128, 138, 147, 151, 257, 262, 275, 0x20000000 when the record word has 0x8000, and
//   always 0x10000000.
// - Returns the number kept.
s32 finish_moves_list(Wrestler *w, s32 *out, u32 mask) {
    for (s32 i = 291; i >= 0; i--)
        out[i] = -1;
    u32 move_recs = A_MOVESETS + (u32)((s32)w->slot * 0x4480);  // the slot's 32-byte move records
    u32 list = mem_u32(A_MOVE_LISTS);
    u32 attr_flags = mem_u32(w->attrs + 0x30);
    s32 n = 0;
    if (attr_flags & 4)
        list = mem_u32(A_MOVE_LIST_ATTR4);
    if (attr_flags & 2)
        list = mem_u32(A_MOVE_LIST_ATTR2);
    for (; mem_s16(list) != -1; list += 10) {
        s16 id = mem_s16(list);
        switch (id) {
        case 72: case 83: case 129: case 139: case 153:
        case 168: case 253: case 255: case 287:
            continue;
        default:
            break;
        }
        s16 move_id = mem_s16(A_MOVE_ANIMS + (u32)((s32)w->slot * 0x448) + (u32)((s32)id * 2));
        if (move_id == 0)
            continue;
        if ((mem_u32(move_recs + (u32)((s32)id * 32) + 28) & mask) == 0)
            continue;
        *out = (s32)move_id;
        if (mem_s16(list) == mem_s16(w->attrs + 0x1C) || mem_s16(list) == mem_s16(w->attrs + 0x20))
            *out = (s32)((u32)(s32)move_id | 0x80000000u);
        switch (mem_s16(list)) {
        case 70: case 71: case 81: case 82: case 103: case 128:
        case 138: case 147: case 151: case 257: case 262: case 275:
            *out = (s32)((u32)*out | 0x40000000u);
            break;
        default:
            break;
        }
        if (mem_u32(move_recs + (u32)((s32)mem_s16(list) * 32) + 28) & 0x8000)
            *out = (s32)((u32)*out | 0x20000000u);
        n++;
        *out = (s32)((u32)*out | 0x10000000u);
        out++;
    }
    return n;
}

// N64 0x8012D3B4: picks one entry at random from a -1-ended list (as finish_moves_list builds): the
// entries with a bit of `mask` are copied to `out` without their top four bits, and one of them is
// returned (rand_pool_next() % count); -1 when none has the bit.
s32 finish_moves_pick(const s32 *list, s32 *out, u32 mask) {
    s32 n = 0;
    if (*list != -1) {
        s32 *dest = out;
        do {
            u32 entry = (u32)*list;
            if (entry & mask) {
                *dest++ = (s32)(entry & 0x0FFFFFFFu);
                n++;
            }
            list++;
        } while (*list != -1);
    }
    if (n == 0)
        return -1;
    s32 roll = rand_pool_next();
    return out[VP_REM(roll, n)];
}

// N64 0x8012E9C0: the whip target for `direction` (0-7) from state_0B_whip_attacker: whether the
// whip can be thrown that way from where the whipper stands, and if so sets it up.
// - Needs flags78 0x04 (and not flags78 0x2000000 when the opponent's attrs +0x30 has 0x04).
// - In the ring (flags5c 0x08), an odd direction (within 767 of the facing, table 0x80153C40): a
//   corner whip when point_120 is past 150 on both axes toward that corner, aimed at (+-190,
//   +-190), opponent state_flags 0x04, animation 7211.
// - In the ring, an even direction (within 1535, table 0x80153C20): needs point_120 past 130 toward
//   that side and aims at 190 on that axis; then with 0x800B5D14 == 4, direction 0 and
//   |pos.x| < 160 opponent state_flags 0x40, else (unless match rules 0x400) 0x01.
// - On flags5c 0x20 (even direction only): with 0x800B5D14 == 4 and pos.z > 280, sides 1 / 3 by
//   pos.x in (-240, -140) / (140, 240) aim x at -+180 (0x200); else point_120 in a band 280-380 off
//   centre (|other axis| < 230) aims at 320 on that axis (0x02); else beyond 528 in z (sides 1 / 3
//   by x past 40, aim x +-100) or beyond 428 (side 0 with |x| > 140, aim z 488; side 1 x > 428, aim
//   x 488; side 2 z < -428, aim z -488; side 3 x < -380, aim x -488), state_flags 0x08 and
//   animation 7211.
// - On flags5c 0x40 (even direction, pos.z < 528): side 1 / 3 with pos.x past 40 aim x +-100
//   (0x100), side 2 with pos.z < 330 aim z 270 (0x80); side 1 / 3 are undone (0x100 cleared, 0
//   returned) under match rules 0x400.
// - A set-up whip: step_vec toward the aim over 15 frames (y unused), both wrestlers' dir
//   direction / 2, turn_step the angle to the direction / 15, count_timer 15, and with opponent
//   state_flags 0x0C the animation (mode 2).
// - Returns 1 when set up.
s32 whip_target(WrestlerCtx *ctx, s32 direction) {
    Wrestler *w = ctx->self;
    u32 flags = w->flags78;
    if (!(flags & flags78::Strong))
        return 0;
    s32 found = 0;
    s32 frames = 0;    // s4
    s32 angle = 0;     // s5: the direction's angle
    s32 anim = 0;      // s6
    bool anim_set = false;
    Vec3 to;           // sp+0x10; the callee reads x and z only
    to.y = 0.0f;       // ? never written on the odd-direction path; unused by step_xz_over_frames
    s32 side_index = direction / 2;
    if ((mem_u32(ctx->rec_a->attrs + 0x30) & 4) && (flags & flags78::WhipResisted))
        return 0;
    u16 where = w->flags5c;
    if (where & flags5c::InRing) {  // in the ring
        if (direction & 1) {
            // a corner whip
            if (!(abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)side_index), w->facing)) < 768))  // angle_diff
                return 0;
            switch (side_index) {
            case ring_corner::FarRight:
                if (150.0 < (f64)ctx->self->point_120.x && 150.0 < (f64)ctx->self->point_120.z) {
                    found = 1;
                    to.x = 190.0f;
                    to.z = 190.0f;
                }
                break;
            case ring_corner::NearRight:
                if (150.0 < (f64)ctx->self->point_120.x && (f64)ctx->self->point_120.z < -150.0) {
                    found = 1;
                    to.x = 190.0f;
                    to.z = -190.0f;
                }
                break;
            case ring_corner::NearLeft:
                if ((f64)ctx->self->point_120.x < -150.0 && (f64)ctx->self->point_120.z < -150.0) {
                    found = 1;
                    to.x = -190.0f;
                    to.z = -190.0f;
                }
                break;
            case ring_corner::FarLeft:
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
            angle = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(direction / 2));
            anim = 7211;
            anim_set = true;
        } else {
            if (!(abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side_index), w->facing)) < 1536))  // angle_diff
                return 0;
            to = ctx->self->pos;  // (the original copies pos and facing, 16 bytes)
            switch (side_index) {
            case ring_side::Far:
                if (130.0 < (f64)ctx->self->point_120.z) {
                    found = 1;
                    to.z = 190.0f;
                }
                break;
            case ring_side::Right:
                if (130.0 < (f64)ctx->self->point_120.x) {
                    found = 1;
                    to.x = 190.0f;
                }
                break;
            case ring_side::Near:
                if ((f64)ctx->self->point_120.z < -130.0) {
                    found = 1;
                    to.z = -190.0f;
                }
                break;
            case ring_side::Left:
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
            if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && direction / 2 == ring_side::Far &&  // ? 0x800B5D14: the ring / arena kind
                (f64)absf(ctx->self->pos.x) < 160.0) {
                ctx->rec_a->state_flags |= 0x40;
                angle = mem_s32(A_SIDE_IN_ANGLES);
                frames = 15;
            } else {
                if (g_match_rules & match_rules::OverTheTop)
                    return 0;
                frames = 15;
                ctx->rec_a->state_flags |= 1;
                angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(direction / 2));
            }
        }
    } else if (where & flags5c::OnFloor) {
        if (direction & 1)
            return 0;
        if (!(abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side_index), w->facing)) < 1536))  // angle_diff
            return 0;
        to = ctx->self->pos;  // (pos and facing, 16 bytes)
        if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && 280.0 < (f64)ctx->self->pos.z) {
            Wrestler *self = ctx->self;
            if (side_index == ring_side::Right) {
                f64 x = (f64)self->pos.x;
                if (-240.0 < x && x < -140.0) {
                    found = 1;
                    to.x = -180.0f;
                }
            } else if (side_index == ring_side::Left) {
                f64 x = (f64)self->pos.x;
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
            Wrestler *self = ctx->self;
            switch (direction / 2) {
            case ring_side::Far: {
                f64 z = (f64)self->point_120.z;
                if (-380.0 < z && z < -280.0) {
                    f64 x = (f64)self->point_120.x;
                    if (-230.0 < x && x < 230.0) {
                        found = 1;
                        to.z = -320.0f;
                    }
                }
                break;
            }
            case ring_side::Right: {
                f64 x = (f64)self->point_120.x;
                if (-380.0 < x && x < -280.0) {
                    f64 z = (f64)self->point_120.z;
                    if (-230.0 < z && z < 230.0) {
                        found = 1;
                        to.x = -320.0f;
                    }
                }
                break;
            }
            case ring_side::Near: {
                f64 z = (f64)self->point_120.z;
                if (z < 380.0 && 280.0 < z) {
                    f64 x = (f64)self->point_120.x;
                    if (-230.0 < x && x < 230.0) {
                        found = 1;
                        to.z = 320.0f;
                    }
                }
                break;
            }
            case ring_side::Left: {
                f64 x = (f64)self->point_120.x;
                if (x < 380.0 && 280.0 < x) {
                    f64 z = (f64)self->point_120.z;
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
                f64 z = (f64)self->point_120.z;
                if (528.0 < z) {
                    switch (direction / 2) {
                    case ring_side::Right:
                        if (40.0 < (f64)self->point_120.x) {
                            found = 1;
                            to.x = 100.0f;
                        }
                        break;
                    case ring_side::Left:
                        if ((f64)self->point_120.x < -40.0) {
                            found = 1;
                            to.x = -100.0f;
                        }
                        break;
                    default:
                        break;
                    }
                } else {
                    switch (direction / 2) {
                    case ring_side::Far:
                        if (428.0 < z) {
                            f64 x = (f64)self->point_120.x;
                            if (x < -140.0 || 140.0 < x) {
                                found = 1;
                                to.z = 488.0f;
                            }
                        }
                        break;
                    case ring_side::Right:
                        if (428.0 < (f64)self->point_120.x) {
                            found = 1;
                            to.x = 488.0f;
                        }
                        break;
                    case ring_side::Near:
                        if (z < -428.0) {
                            found = 1;
                            to.z = -488.0f;
                        }
                        break;
                    case ring_side::Left:
                        if ((f64)self->point_120.x < -380.0) {  // -380 here, not -428 (0x80157220)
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
        angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(direction / 2));
    } else if (where & flags5c::RaisedPlace) {
        if (direction & 1)
            return 0;
        if (!((f64)w->pos.z < 528.0))
            return 0;
        if (!(abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side_index), w->facing)) < 1536))  // angle_diff
            return 0;
        to = ctx->self->pos;  // (pos and facing, 16 bytes)
        switch (side_index) {
        case ring_side::Right:
            if (40.0 < (f64)ctx->self->pos.x) {
                to.x = 100.0f;
                found = 1;
                ctx->rec_a->state_flags |= 0x100;
            }
            break;
        case ring_side::Left:
            if ((f64)ctx->self->pos.x < -40.0) {
                to.x = -100.0f;
                found = 1;
                ctx->rec_a->state_flags |= 0x100;
            }
            break;
        case ring_side::Near:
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
        if (direction / 2 != ring_side::Near && (g_match_rules & match_rules::OverTheTop)) {
            ctx->rec_a->state_flags &= 0xFEFF;
            return 0;
        }
        frames = 15;
        angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(direction / 2));
    } else {
        return 0;
    }
    // set up the whip
    step_xz_over_frames(&ctx->self->pos, &to, frames, &ctx->self->step_vec);
    s16 side = (s16)((u32)(direction + (s32)((u32)direction >> 31)) >> 1);  // (a logical shift here, not direction / 2)
    ctx->rec_a->dir = side;
    ctx->self->dir = side;
    ctx->self->turn_step = VP_DIV(angle_diff(angle, ctx->self->facing), frames);  // angle_diff
    ctx->self->count_timer = (u16)frames;
    if (ctx->rec_a->state_flags & 0xC) {
        if (!anim_set)
            VP_UNDECOMPILED("animation from the caller's s6");  // ? only the 0x04 / 0x08 paths set it
        wrestler_set_anim(ctx->self, anim, 2);
    }
    return 1;
}

// N64 0x8013067C: adds `amount` to w's body-region value `region` (the f32 array at +0x2A4, No
// Mercy's +0x2C4 regions) and clamps it at 0 from below (a double compare).
void region_add(Wrestler *w, s32 region, f32 amount) {
    f32 value = wf<f32>(w, 0x2A4 + 4u * (u32)region) + amount;
    wf<f32>(w, 0x2A4 + 4u * (u32)region) = value;
    if ((f64)value < 0.0)
        wf<f32>(w, 0x2A4 + 4u * (u32)region) = 0.0f;
}

// N64 0x80130D00: whether the wrestler in `slot` has flags_ee bit 0x02 (the SPECIAL state, by the
// HUD's use).
s32 is_special(s32 slot) {
    if ((u32)slot >= 4) VP_UNDECOMPILED("slot out of range");  // the original does not check
    return (g_wrestlers[slot].flags_ee & flags_ee::Special) != 0;
}

// N64 0x80130D34: whether the wrestler in `slot` has flags_ee bit 0x08 (picks the HUD sprite set).
s32 is_special_alt_badge(s32 slot) {
    if ((u32)slot >= 4) VP_UNDECOMPILED("slot out of range");  // the original does not check
    return (g_wrestlers[slot].flags_ee & flags_ee::FinisherTauntBoost) != 0;
}

// N64 0x8013100C: with flags_e9 bit 0x02 and flags_f1 bit 0x02, clears flags_f1 0x02 once the s16 at
// +0x28 is below 248.
void run_in_fresh_clear(Wrestler *w) {
    if (!(w->flags_e9 & flags_e9::RunIn))
        return;
    u8 flags = w->flags_f1;
    if (!(flags & flags_f1::FreshRunIn))
        return;
    if (w->health_max < 248)
        w->flags_f1 = flags & (u8)~flags_f1::FreshRunIn;
}

// N64 0x80133834: whether w goes over the side of the ring the d-pad / bounds bits `dpad` (& 0xF00)
// name, and which side (w->dir).
// - A diagonal (0x900 / 0x500 / 0x600 / 0xA00: sides 0-3) moves on to the next side (+1, & 3) when
//   w's facing is 513-1535 off the side's angle (table 0x80153C10).
// - A straight one is 0x800 / 0x100 / 0x400 / 0x200 (sides 0-3).
// - Then with hit_flags bit 0x00800000 the facing must be within 226 of the side's angle, without it
//   at least 1821 off; if so w->dir is the side and 1 is returned, else 0.
s32 knockdown_dir_from_zone(Wrestler *w, u16 dpad) {
    u32 zone_bits = dpad & 0xF00;
    s32 side;
    if (dpad_diagonal_quadrant((u16)zone_bits) != ring_corner::None) {
        if (zone_bits == 0x900) side = ring_side::Far;
        else if (zone_bits == 0x500) side = ring_side::Right;
        else if (zone_bits == 0x600) side = ring_side::Near;
        else if (zone_bits == 0xA00) side = ring_side::Left;
        else VP_UNDECOMPILED("side from the caller's s1");  // ? unreachable: the quadrant test admits only these four
        s32 off = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)side), w->facing));  // angle_diff
        if ((u32)(off - 513) < 1023)
            side = (side + 1) & 3;
    } else {
        if (zone_bits == 0x800) side = ring_side::Far;
        else if (zone_bits == 0x100) side = ring_side::Right;
        else if (zone_bits == 0x400) side = ring_side::Near;
        else if (zone_bits == 0x200) side = ring_side::Left;
        else VP_UNDECOMPILED("side from the caller's s1");  // ? the original keeps whatever its caller left in s1
    }
    s32 off = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)side), w->facing));  // angle_diff
    u32 back = (w->hit_flags >> 23) & 1;
    if (back && off < 227) {
        w->dir = (s16)side;
        return 1;
    }
    if (!back && !(off < 1821)) {
        w->dir = (s16)side;
        return 1;
    }
    return 0;
}

// N64 0x80133A34: 1 when w has flags_e9 bits 0x03 or end_flags 0x01, else whether the match rules have
// neither bit 0x400 nor 0x004.
s32 may_leave_ring(const Wrestler *w) {
    if (w->flags_e9 & (flags_e9::RingsideAlly | flags_e9::RunIn))
        return 1;
    if (w->end_flags & end_flags::Out)
        return 1;
    return (g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)) == 0;
}

// N64 0x80134850: the wrestlers w's attack `kind` can reach, in out[0..3] (-1 filled, -1 ended), the
// opponent moved to the front.
// - Each kind gives a place mask the target must not have (`skip`), one it must have (`need`, -1
//   any) and a state that passes regardless (`pass`, -1 none), tested against the target's
//   (+0x72 << 16 | flags5c).
// - Targets with +0x18 == -1 and w itself are left out, and kind 0 (a grab) leaves out w's partner.
// - Kinds 5 / 8 / 9 / 12 depend on the animation frame against anim_player[8..9]:
//   - in the window: skip 517 / pass 139;
//   - on its last frame: (kind 9 or anim_player[6] 2) skip 5 / need 512 / pass 139, or else skip
//     517 / pass 139;
//   - anywhere else nothing is collected.
void hit_candidates(Wrestler *w, s32 kind, s32 *out) {
    for (s32 i = 3; i >= 0; i--)
        out[i] = -1;
    s32 need = -1;
    s32 pass = -1;
    u32 skip;
    if ((u32)kind >= 26)
        VP_UNDECOMPILED("kind >= 26: skip mask from a stale t1");  // ? the original goes on with t1 unset
    switch (kind) {
    case 0: {
        u32 flags = w->flags78;
        if (flags & flags78::Grab) {
            skip = 0x30013;
            need = flags5c::Running;
        } else if (flags & flags78::FromApron) {
            skip = 115;
        } else {
            u16 place = w->flags5c;
            if ((place & flags5c::InRing) || (place & flags5c::RaisedPlace))
                skip = 35;
            else
                skip = 3;
            pass = state::LockupDefender;  // 0x55
        }
        break;
    }
    case 1: case 10: case 13: case 21: case 22: case 25:
        skip = (flags5c::Busy | flags5c::Aerial | flags5c::Down);
        break;
    case 3:
        skip = (flags5c::Busy | flags5c::Aerial | flags5c::Down);
        pass = state::ApronDodge;
        break;
    case 23:
        skip = (flags5c::Busy | flags5c::Aerial | flags5c::InRing | flags5c::Down);
        pass = state::ApronDodge;
        break;
    case 5: case 8: case 9: case 12: {
        s32 frame = w->anim_frame;
        if (!(frame < (s32)w->anim_player[8]) && frame < (s32)w->anim_player[9]) {
            skip = (flags5c::Busy | flags5c::Aerial | flags5c::Down);
            pass = state::CarryDefender;  // 0x8B
            break;
        }
        if (w->anim_frame != (s32)w->anim_player[9])
            return;  // outside the window: nothing collected
        skip = (flags5c::Busy | flags5c::Aerial);
        if (kind == 9 || w->anim_player[6] == 2)
            need = flags5c::Down;
        else
            skip = (flags5c::Busy | flags5c::Aerial | flags5c::Down);
        pass = state::CarryDefender;  // 0x8B
        break;
    }
    case 15: case 16:
        skip = (flags5c::Busy | flags5c::Aerial);
        pass = state::CarryDefender;  // 0x8B
        break;
    case 17:
        skip = (flags5c::Busy | flags5c::Aerial | flags5c::OnApron | flags5c::OnFloor | flags5c::RaisedPlace | flags5c::Down);
        break;
    case 18:
        skip = (flags5c::Busy | flags5c::Aerial | flags5c::InRing | flags5c::OnFloor);
        break;
    case 19:
        skip = (flags5c::Busy | flags5c::Aerial | flags5c::InRing | flags5c::OnApron | flags5c::RaisedPlace | flags5c::Down);
        break;
    case 2: case 4: case 6: case 7: case 11: case 14:
        skip = (flags5c::Busy | flags5c::Aerial);
        need = flags5c::Down;
        break;
    case 20:
        skip = 0x100005;
        need = 0x40000;
        break;
    case 24:
        skip = (flags5c::Busy | flags5c::Aerial | flags5c::InRing | flags5c::OnApron | flags5c::Down);
        break;
    default:
        skip = 0;  // not reached (VP_UNDECOMPILED above)
        break;
    }
    s32 *next = out;
    for (s32 i = 0; i < 4; i++) {
        if (i == w->slot)
            continue;
        Wrestler *target = &g_wrestlers[i];
        if (target->roster_id == -1)
            continue;
        u32 bits = (u32)target->flags_72 << 16 | target->flags5c;
        if (target->state != pass) {
            if (bits & skip)
                continue;
            if (!(bits & (u32)need))  // need -1: any bit at all (a target with none is still left out)
                continue;
        }
        if (kind == 0 && i == w->partner)
            continue;
        *next++ = i;
    }
    if (out[0] == -1)
        return;
    for (s32 *entry = out; *entry != -1; entry++) {
        s32 slot = *entry;
        if (slot == w->opponent) {
            if (entry != out) {
                s32 first = out[0];
                out[0] = slot;
                *entry = first;
            }
            return;
        }
    }
}

// N64 0x80134AA0: knocks the wrestlers standing near w over: every other wrestler in the match
// (record +0x18 not -1) with flags5c 0x10 and none of the flags5c bits in `skip`, whose point_120 is
// within 66 of w's (x / z), is put in state 0x79 (No Mercy's over_ropes by the table, unchecked),
// with hit_flags = bits | 0x80000 and pair_other = w's slot.
void wrestlers_knock_off_apron(Wrestler *w, s32 skip, u32 bits) {
    u32 hit = bits | hit_flags::NoDamage;
    for (s32 i = 0; i < 4; i++) {
        if (i == w->slot)
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // ? +0x18: -1 for a record not in the match
            continue;
        u32 place = other->flags5c;
        if (!(place & flags5c::OnApron))
            continue;
        if ((u32)skip & place)
            continue;
        if (vec_xz_within(&w->point_120, &other->point_120, 66.0f, nullptr)) {
            wrestler_set_state_free(other, state::KnockedOverTopRope);  // state 0x79
            other->hit_flags = hit;
            other->pair_other = w->slot;
        }
    }
}

// N64 0x80135E90: keeps a wrestler in an attacking state inside the ring bounds.
// - With flags5c 0x20: states 0x08 and 0x26-0x27 at scale 2 on joints 14 (bits 1-3), every other
//   state at scale 2 on joints 0xFFFFE (point_120 and joints 2-19).
// - Otherwise by state:
//   - 0x08, 0x22, 0x26, 0x27, 0x2B, 0x2C at scale 2 on joints 14;
//   - 0x1A the same once the animation frame passes anim_player[9];
//   - 0x07, 0x23-0x25, 0x28-0x2A, 0x6A, 0x6B as the first set until the frame passes
//     anim_player[9], then at scale 4 on joints 0xFFFFE;
//   - any other state nothing.
void strike_keep_in_bounds(Wrestler *w) {
    if (w->flags5c & flags5c::OnFloor) {
        s16 current = w->state;
        if (current == state::RunningWeaponStrike ||
            (current >= state::RunningWeaponStrike && current < state::WeaponGroundAttack &&
             current >= state::WeaponSwingLight)) {
            keep_in_bounds_self(w, 2.0f, 0, 14);
            return;
        }
        keep_in_bounds_self(w, 2.0f, 0, 0x000FFFFE);
        return;
    }
    s16 offset = (s16)(w->state - state::RunningShoulderBlock);
    if ((u32)(s32)offset >= 101)
        return;
    switch (offset) {
    case state::CornerReboundStrike - 7:  // 0x1A
        if ((s32)w->anim_player[9] < w->anim_frame)
            break;  // to the scale-2 bounds
        return;
    case state::RunningShoulderBlock - 7:  // 0x07
    case state::StrongStrike - 7: case state::StrikeAtRunner - 7: case state::GetUpAttack - 7:
    case state::WeaponGroundAttack - 7: case state::BreakUpPinOrHold - 7: case state::RunningBreakUpPinOrHold - 7:
    case state::BareHandedGroundAttack - 7: case state::RunningGroundAttack - 7:  // 0x6A, 0x6B
        if ((s32)w->anim_player[9] < w->anim_frame) {
            keep_in_bounds_self(w, 4.0f, 0, 0x000FFFFE);
            return;
        }
        break;
    case state::RunningWeaponStrike - 7:  // 0x08
    case state::Strike - 7:  // 0x22
    case state::WeaponSwingLight - 7: case state::WeaponSwingHard - 7:  // 0x26, 0x27
    case state::StrikeAtOpponentSlumpedInCorner - 7: case state::StrikeAtOpponentHeldUpsideDown - 7:  // 0x2B, 0x2C
        break;
    default:
        return;
    }
    keep_in_bounds_self(w, 2.0f, 0, 14);
}

// N64 0x80139380: whether w (flags5c 0x20) faces its opponent within a quarter turn (512) and stands
// where it can reach it. 1 if so, else 0.
// - Against an opponent with flags5c 0x08: w within -340..340 on x and z.
// - With flags5c 0x40: within -200..200 on x.
s32 grapple_attempt_slide(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(w->flags5c & flags5c::OnFloor))
        return 0;
    if (abs_i(angle_diff(ctx->facing_to_opponent, w->facing)) >= 512)  // angle_diff
        return 0;
    u32 opp_place = ctx->rec_a->flags5c;
    if (opp_place & flags5c::InRing) {
        Wrestler *self = ctx->self;
        f64 x = (f64)self->pos.x;
        if (!(-340.0 < x))
            return 0;
        if (!(x < 340.0))
            return 0;
        f64 z = (f64)self->pos.z;
        if (!(-340.0 < z))
            return 0;
        return (z < 340.0) ? 1 : 0;
    }
    if (!(opp_place & flags5c::RaisedPlace))
        return 0;
    f64 x = (f64)ctx->self->pos.x;
    if (!(-200.0 < x))
        return 0;
    return (x < 200.0) ? 1 : 0;
}

// N64 0x8013949C: for a wrestler whose attributes have +0x30 bit 0x04: plays animation 6974 (mode 3)
// on w and returns 1 when the opponent is in front (within 512 of the facing towards it) and nearer
// than 190, and either:
// - w with flags5c 0x20 against an opponent with 0x10 in the same ring_zone, or
// - an opponent with frame_flags 0x08 sharing w's flags5c 0x08.
// Else 0.
s32 grapple_attempt_plain_reach(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(mem_u32(w->attrs + 0x30) & 4))
        return 0;
    s32 facing_off = abs_i(angle_diff(ctx->facing_to_opponent, w->facing));  // angle_diff
    Wrestler *self = ctx->self;
    if ((self->flags5c & flags5c::OnFloor) && (ctx->rec_a->flags5c & flags5c::OnApron) && self->ring_zone == ctx->rec_a->ring_zone &&
        (f64)ctx->opp_distance < 190.0 && facing_off < 512) {
        wrestler_set_anim(self, 6974, 3);
        return 1;
    }
    Wrestler *o = ctx->rec_a;
    if (!(o->frame_flags & frame_flags::HeldUpsideDown))
        return 0;
    self = ctx->self;
    if (!(self->flags5c & o->flags5c & flags5c::InRing))
        return 0;
    if (!((f64)ctx->opp_distance < 190.0))  // a second 190.0 constant (0x80157840)
        return 0;
    if (facing_off >= 512)
        return 0;
    wrestler_set_anim(self, 6974, 3);
    return 1;
}

// N64 0x8013A198: starts a grapple between att and def, picking the pair of states by where the two
// are (flags5c 0x08 / 0x10 / 0x20 / 0x40) and att's flags78.
// - State names are No Mercy's by the handler table, unchecked: 0x54 / 0x55 the plain grapple,
//   0x88 / 0x89, 0xAF / 0xB0, 0x9E / 0x9F, 0x8F / 0x90, 0x56 / 0x57, 0xA2 / 0xA3 running grapple,
//   0xA4 / 0xA5, 0x5C / 0x5D ground strikes.
// - Where the pair is set, def's flags78 becomes att's (less 0x04 for some pairs).
void grapple_start_pair(Wrestler *att, Wrestler *def) {
    Wrestler *w = att, *d = def;
    if (!(mem_u32(w->attrs + 0x30) & 4)) {
        if (w->flags5c & flags5c::OnApron) {
            if (d->frame_flags & (frame_flags::CornerSlumpRising | frame_flags::CornerSlumpWaiting)) {
                if (!(d->flags8a & flags8a::FaceDown)) {
                    wrestler_pair_set_state_move(w, state::RearLiftAttacker, d, state::RearLiftDefender);  // 0x88 / 0x89
                    d->flags78 = w->flags78 & (u32)~flags78::Strong;
                    return;
                }
            } else {
                if (!(w->flags78 & flags78::Rear))
                    goto places;
                wrestler_pair_set_state_move(w, state::RearLiftAttacker, d, state::RearLiftDefender);  // 0x88 / 0x89
                d->flags78 = w->flags78 & (u32)~flags78::Strong;
                return;
            }
        }
        if (w->flags78 & flags78::Rear) {
            if ((w->flags5c & flags5c::InRing) && (d->flags5c & flags5c::RaisedPlace)) {
                wrestler_pair_set_state_move(w, state::RearLiftAttacker, d, state::RearLiftDefender);  // 0x88 / 0x89
                d->flags78 = w->flags78 & (u32)~flags78::Strong;
                w->state_counter |= 8;  // ? +0x58 used as flag bits
                return;
            }
            if ((w->flags5c & flags5c::RaisedPlace) && (d->flags5c & flags5c::InRing)) {
                wrestler_pair_set_state_move(w, state::RearLiftAttacker, d, state::RearLiftDefender);  // 0x88 / 0x89
                d->flags78 = w->flags78 & (u32)~flags78::Strong;
                w->state_counter |= 0x10;  // ? +0x58 used as flag bits
                return;
            }
        }
    }
places:
    {
        u16 att_place = w->flags5c;
        if ((att_place & flags5c::InRing) && (d->flags5c & flags5c::RaisedPlace)) {
            wrestler_pair_set_state_move(w, state::RaisedPlaceRopesGrappleAttacker, d, state::RaisedPlaceRopesGrappleDefender);  // 0xAF / 0xB0
            return;
        }
        if (att_place & flags5c::RaisedPlace) {
            u16 def_place = d->flags5c;
            if (def_place & flags5c::InRing) {
                wrestler_pair_set_state_move(w, state::RaisedPlaceRopesGrappleAttacker, d, state::RaisedPlaceRopesGrappleDefender);  // 0xAF / 0xB0
                return;
            }
            if (def_place & flags5c::OnApron)
                d->flags5c = (u16)((def_place & (u16)~flags5c::AnyPlace) | flags5c::RaisedPlace);
        }
    }
    if (w->flags5c & flags5c::OnFloor) {
        u16 def_place = d->flags5c;
        if (def_place & flags5c::OnApron) {
            w->flags78 |= flags78::FloorToApron;
            wrestler_pair_set_state_move(w, state::GrappleFromFloorToApronAttacker, d, state::GrappleFromFloorToApronDefender);  // 0x9E / 0x9F
            d->flags78 = w->flags78;
            return;
        }
        if (def_place & (flags5c::InRing | flags5c::RaisedPlace)) {
            w->flags78 |= flags78::FloorToRing;
            wrestler_pair_set_state_move(w, state::GrappleFromFloorAttacker, d, state::GrappleFromFloorDefender);  // 0x8F / 0x90
            d->flags78 = w->flags78;
            return;
        }
    }
    if (!(w->flags_e9 & flags_e9::RingsideAlly)) {
        if (mem_u32(w->attrs + 0x30) & 4)
            goto running;
        if (w->flags78 & flags78::LockupStruggle) {
            wrestler_pair_set_state_move(w, state::LockupStruggleAttacker, d, state::LockupStruggleDefender);  // 0x56 / 0x57
            return;
        }
    }
    if (!(mem_u32(w->attrs + 0x30) & 4)) {
        if (w->flags5c & flags5c::OnApron)
            w->flags78 |= flags78::AttackerOnApron;
        if (d->flags5c & flags5c::OnApron)
            w->flags78 |= flags78::DefenderOnApron;
        u32 flags = w->flags78;
        if (!(flags & flags78::AttackerOnApron) && (d->frame_flags & (frame_flags::CornerSlumpRising | frame_flags::CornerSlumpWaiting))) {
            w->flags78 = flags | flags78::CornerSlumped;
            w->dir = d->dir;
        }
    }
running:
    {
        u32 flags = w->flags78 & (u32)~flags78::Lockup;
        w->flags78 = flags;
        if (!(flags & (flags78::Grab | flags78::CornerSlumped | flags78::AcrossRopes | flags78::LockupStruggle))) {
            flags |= flags78::Lockup;
            w->flags78 = flags;
            // ? the same 0x80708 test again (0x800 is not in it), as the original does
            if (!(flags & (flags78::Grab | flags78::CornerSlumped | flags78::AcrossRopes | flags78::LockupStruggle)) &&
                (flags & flags78::Running)) {
                wrestler_pair_set_state_move(w, state::RunningGrappleAttacker, d, state::RunningGrappleDefender);  // 0xA2 / 0xA3
                return;
            }
        }
    }
    {
        u32 flags = w->flags78;
        if ((flags & flags78::CornerSlumped) && (flags & flags78::Running)) {
            wrestler_pair_set_state_move(w, state::RunningCornerGrappleAttacker, d, state::RunningCornerGrappleDefender);  // 0xA4 / 0xA5
            return;
        }
    }
    if ((mem_u32(w->attrs + 0x30) & 4) && (w->flags78 & flags78::Strong) && !(w->flags78 & flags78::Clash)) {
        wrestler_pair_set_state_move(w, state::MountTackleAttacker, d, state::MountTackleDefender);  // 0x5C / 0x5D
        return;
    }
    wrestler_pair_set_state_move(w, state::LockupAttacker, d, state::LockupDefender);  // 0x54 / 0x55
    d->flags78 = w->flags78 & (u32)~flags78::Strong;
}

// N64 0x8013E200: which of the four ring corners (x / z table at 0x80153BF0, 8 bytes each, 230.0
// out) the point `pos` (w's point_120 when pos is null) is within reach of: the radius by kind, 0-3:
// 31, 40, 52 or 70 times sqrt 2. The first corner's index, or -1.
s32 nearest_corner(Wrestler *w, const Vec3 *pos, s32 kind) {
    f32 radius;
    switch (kind) {
    case 0: radius = 0x1.5eb998p+5f; break;  // 43.840622 (0x422F5CCC)
    case 1: radius = 0x1.c48c6p+5f; break;   // 56.568542 (0x42624630)
    case 2: radius = 0x1.26280cp+6f; break;  // 73.539108 (0x42931406)
    case 3: radius = 0x1.8bfad4p+6f; break;  // 98.994949 (0x42C5FD6A)
    default:
        // ? the original leaves the radius as the caller's f20
        VP_UNDECOMPILED("kind outside 0-3: radius is the caller's f20");
    }
    // The original copies 16 bytes (point_120 and the word after it, or pos's 16 bytes); only x and z
    // are read by vec_xz_within.
    Vec3 point = pos ? *pos : w->point_120;
    for (s32 i = 0; i < 4; i++) {
        Vec3 corner;
        corner.x = mem_f32(A_RING_CORNERS + 8 * i);
        corner.y = 0.0f;  // ? not written in the original (stack); vec_xz_within does not read it
        corner.z = mem_f32(A_RING_CORNERS_Z + 8 * i);
        if (vec_xz_within(&corner, &point, radius, nullptr))
            return i;
    }
    return ring_corner::None;
}

// N64 0x8013E490: wrestler_push_apart(w, scale, mask, exclude, 1).
s32 wrestler_slide_with_mask(Wrestler *w, u16 mask, s32 exclude, f32 scale) {
    return wrestler_push_apart(w, scale, mask, exclude, 1);
}

// N64 0x8013E660: the per-state step table at 0x80153CC8 (one u16 per state):
// - bits 0-11 name the steps it applies in;
// - 0x8000 / 0x4000 say the opponent's matching state is the one before / after;
// - 0x2000 a slide with the scale at 0x80153CA0[3], 0x1000 with [1].
// In a named step (and not flags8c 0x200):
// - when the opponent is in the matching state and the animation frame has not passed
//   anim_player[17], or when w is lying, sets flags8a 0x2000 (the first case ends there);
// - then the slide, if any (wrestler_push_apart, mask 0, nobody excluded, mode 1).
void state_move_step_auto(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->flags8c & flags8c::ForcedStayDown)
        return;
    s16 current = w->state;
    u16 entry = mem_u16(0x80153CC8 + 2 * current);
    s32 match = -1;
    if (entry & 0x8000)
        match = current - 1;
    if (entry & 0x4000)
        match = current + 1;
    s32 slide = (entry & 0x2000) ? 3 : -1;
    if (entry & 0x1000)
        slide = 1;
    u32 steps = entry & 0xFFF;
    u32 bit = 1;
    for (s32 i = 0; i < w->state_step; i++)
        bit <<= 1;
    if (!(bit & steps))
        return;
    if (ctx->rec_a->state == match) {
        Wrestler *self = ctx->self;
        if (!((s32)self->anim_player[17] < self->anim_frame)) {
            self->flags8a |= flags8a::InMove;
            return;
        }
    }
    if (pose_lying(ctx->self))
        ctx->self->flags8a |= flags8a::InMove;
    if (slide != -1)
        wrestler_push_apart(ctx->self, mem_f32(A_PUSH_APART_SPEEDS + 4 * slide), 0, -1, 1);
}

// N64 0x8013EB78: keep_in_bounds for a pair with the caller's mask and joints: no animation limit,
// no points, applied.
u16 keep_in_bounds_pair_mask(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints) {
    // ? the original returns keep_in_bounds's full 32-bit result in v0
    return keep_in_bounds(w, other, other2, scale, nullptr, nullptr, nullptr, mask, joints, 1);
}

// N64 0x8013F5B0: the direction from `from` to `to` as one of eight (angle + 256 over 512, the
// angle being line_xz's, 4096 to a turn).
s32 dir8_to(const Vec3 *from, const Vec3 *to) {
    struct { f32 dx, dist, dz; s32 angle; } seg;
    line_xz(from, to, &seg);
    s32 biased = seg.angle + 4352;
    if (biased < 0)
        biased = seg.angle + 4863;
    return (biased >> 9) & 7;
}

// N64 0x8013F5E4: turns *angle toward target by at most step (12-bit angles, 4096 = a turn).
// - If the short-way difference (angle_diff(target, *angle)) is smaller than step in size, *angle
//   becomes target and the result is 1.
// - Otherwise *angle moves by +-step (the sign of the difference), wrapped to -2048..2047
//   (angle_add, inlined), and the result is 0.
// Same as No Mercy's angle_approach (0x8012E208), which is not paired with it.
s32 angle_approach(s32 *angle, s32 target, s32 step) {
    s32 diff = angle_diff(target, *angle);
    s32 magnitude = diff < 0 ? (s32)(0u - (u32)diff) : diff;  // abs, as the subu does
    if (magnitude < step) {
        *angle = target;
        return 1;
    }
    s32 delta = diff >= 0 ? step : (s32)(0u - (u32)step);
    s32 moved = (s32)((u32)*angle + (u32)delta);
    s32 wrapped = moved & 0xFFF;
    if (moved & 0x800)
        wrapped |= -4096;
    *angle = wrapped;
    return 0;
}

// N64 0x8013F67C: a - b the short way round for 12-bit angles: if |a - b| is more than 2048, 4096 is
// taken off (a positive difference) or added (a negative one). The result is not wrapped beyond
// that one correction. Same as No Mercy's angle_diff (0x8012E294), which is not paired with it.
s32 angle_diff(s32 a, s32 b) {
    s32 diff = (s32)((u32)a - (u32)b);
    s32 magnitude = diff >= 0 ? diff : (s32)(0u - (u32)diff);  // abs, as the subu does
    if (magnitude < 2049)
        return diff;
    if (diff >= 0)
        return (s32)((u32)diff - 4096u);
    return (s32)((u32)diff + 4096u);
}

// N64 0x8013F73C: length and angle of the ground-plane vector (x, z): *len = sqrt(x*x + z*z) in f32
// (stored before the arctangent is taken), *angle = atan2f_n64(x, z) (No Mercy's atan2f_n64)
// converted to angle units in double and truncated toward zero (float_to_angle, inlined). Not
// wrapped.
void vec_xz_len_angle(f32 x, f32 z, f32 *len, s32 *angle) {
    *len = sqrtf_n64(x * x + z * z);
    f32 radians = atan2f_n64(x, z);
    *angle = (s32)((f64)radians * 651.8986469044033);
}

// N64 0x8013F830: the per-frame ground-plane step from `from` to `to`: out->x = to->x - from->x,
// out->z = to->z - from->z, then, if frames is not 0, both are divided by (f32)frames. out->y is not
// written. The x difference is stored before to->z / from->z are read (matters only if out overlaps).
void step_xz_over_frames(const Vec3 *from, const Vec3 *to, s32 frames, Vec3 *out) {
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
// dist = sqrt(dx*dx + dz*dz) and angle = atan2f_n64(dx, dz) in angle units (truncated, not
// wrapped); copies it to out when out is not null, and returns dist. Every input is read before
// out is written.
f32 line_xz(const Vec3 *from, const Vec3 *to, void *out) {
    struct { f32 dx, dist, dz; s32 angle; } rec;
    f32 dx = to->x - from->x;
    rec.dx = dx;
    f32 dz = to->z - from->z;
    rec.dz = dz;
    rec.dist = sqrtf_n64(dx * dx + dz * dz);
    f32 radians = atan2f_n64(dx, dz);
    rec.angle = (s32)((f64)radians * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);
    return rec.dist;
}

// N64 0x8013F930: the angle (12-bit units, truncated, not wrapped) of the ground-plane line from
// `from` to `to`: atan2f_n64(to->x - from->x, to->z - from->z). The original also takes the
// length (sqrtf) and throws it away; the call is kept.
s32 angle_to(const Vec3 *from, const Vec3 *to) {
    f32 dx = to->x - from->x;
    f32 dz = to->z - from->z;
    (void)sqrtf_n64(dx * dx + dz * dz);  // stored to the stack only; unused
    f32 radians = atan2f_n64(dx, dz);
    return (s32)((f64)radians * 651.8986469044033);
}

// N64 0x8013F9B4: as line_xz but in the x-y (vertical) plane. Builds
// {dx (f32), dy (f32), dist (f32), angle (s32)} with dx = to->x - from->x, dy = to->y - from->y,
// dist = sqrt(dx*dx + dy*dy), angle = atan2f_n64(dx, dy) in angle units; copies it to out when
// out is not null, and returns dist. Note the record order differs from line_xz's (dist is
// the third word here).
f32 line_xy(const Vec3 *from, const Vec3 *to, void *out) {
    struct { f32 dx, dy, dist; s32 angle; } rec;
    f32 dx = to->x - from->x;
    rec.dx = dx;
    f32 dy = to->y - from->y;
    rec.dy = dy;
    rec.dist = sqrtf_n64(dx * dx + dy * dy);
    f32 radians = atan2f_n64(dx, dy);
    rec.angle = (s32)((f64)radians * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);
    return rec.dist;
}

// N64 0x8013FA64: as line_xz but in the y-z (vertical) plane. Builds
// {dist (f32), dy (f32), dz (f32), angle (s32)} with dz = to->z - from->z, dy = to->y - from->y,
// dist = sqrt(dy*dy + dz*dz), angle = atan2f_n64(dy, dz) in angle units; copies it to out when
// out is not null, and returns dist. Every input is read before out is written, so out may be
// from or to.
f32 line_yz(const Vec3 *from, const Vec3 *to, void *out) {
    struct { f32 dist, dy, dz; s32 angle; } rec;
    f32 dz = to->z - from->z;
    rec.dz = dz;
    f32 dy = to->y - from->y;
    rec.dy = dy;
    rec.dist = sqrtf_n64(dy * dy + dz * dz);  // the asm adds dy*dy + dz*dz in that order
    f32 radians = atan2f_n64(dy, dz);
    rec.angle = (s32)((f64)radians * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);
    return rec.dist;
}

// N64 0x8013FB14: whether b is within radius of a on the ground plane. Builds the same record as
// line_xz ({dx, dist, dz, angle (s32)}, from a to b), copies it to out when out is not null,
// and returns 1 if dist <= radius, else 0 (0 for a NaN). radius arrives in a2 (an integer register,
// as o32 passes a float after two pointers).
s32 vec_xz_within(const Vec3 *a, const Vec3 *b, f32 radius, Vec4 *out) {
    struct { f32 dx, dist, dz; s32 angle; } rec;
    f32 dx = b->x - a->x;
    rec.dx = dx;
    f32 dz = b->z - a->z;
    rec.dz = dz;
    rec.dist = sqrtf_n64(dx * dx + dz * dz);
    f32 radians = atan2f_n64(dx, dz);
    rec.angle = (s32)((f64)radians * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);  // out->w receives the angle's integer bits
    return rec.dist <= radius ? 1 : 0;
}

// N64 0x8013FBE8: as vec_xz_within but in the x-y (vertical) plane: builds line_xy's record
// ({dx, dy, dist, angle (s32)}, from a to b), copies it to out when out is not null, and returns 1
// if dist <= radius, else 0 (0 for a NaN).
s32 vec_xy_within(const Vec3 *a, const Vec3 *b, f32 radius, Vec4 *out) {
    struct { f32 dx, dy, dist; s32 angle; } rec;
    f32 dx = b->x - a->x;
    rec.dx = dx;
    f32 dy = b->y - a->y;
    rec.dy = dy;
    rec.dist = sqrtf_n64(dx * dx + dy * dy);
    f32 radians = atan2f_n64(dx, dy);
    rec.angle = (s32)((f64)radians * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);  // out->w receives the angle's integer bits
    return rec.dist <= radius ? 1 : 0;
}

// A planar segment between two points as the original builds it on the stack (16 bytes): the x / z
// difference, the xz length and the xz angle (4096 to the turn). Has no address of its own: the
// original inlines the computation (once in relative_position, eight times in lying_body_axis).
struct XzSeg {
    f32 dx;
    f32 dist;
    f32 dz;
    s32 angle;
};

// No address of its own (inlined): from (bx, bz) to (ax, az): dx = ax - bx, dz = az - bz, the length
// by sqrtf, the angle by atan2f_n64 (atan2-like, radians) times 4096 / 2pi, truncated.
static void xz_seg(f32 ax, f32 az, f32 bx, f32 bz, XzSeg *out) {
    f32 dx = ax - bx;
    f32 dz = az - bz;
    out->dx = dx;
    out->dz = dz;
    out->dist = sqrtf_n64(dx * dx + dz * dz);
    out->angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);
}

// No address of its own (inlined angle difference): a difference of two angles brought into
// -2048..2048 (more than 2048 either way: 4096 off).
static s32 xz_angle_wrap(s32 d) {
    s32 magnitude = d < 0 ? -d : d;
    if (!(magnitude < 2049))
        d = d >= 0 ? d - 4096 : d + 4096;
    return d;
}

// No address of its own (inlined): an angle cut to 12 bits and sign-extended (bit 0x800).
static s32 xz_angle_sext12(s32 v) {
    s32 wrapped = v & 0xFFF;
    if (v & 0x800)
        wrapped |= -4096;
    return wrapped;
}

// N64 0x8013FCBC: how two wrestlers face each other, as bits:
// - 1 when a's facing is within a quarter turn (1024) of the direction from a to b (the joint at
//   +0xC8, point_120), else 2;
// - 4 when b's facing is within a quarter turn of the opposite direction (b toward a), else 8.
u32 relative_position(Wrestler *a, Wrestler *b) {
    XzSeg seg;
    xz_seg(b->point_120.x, b->point_120.z, a->point_120.x, a->point_120.z, &seg);
    u32 bits = 0;
    s32 diff = xz_angle_wrap(a->facing - seg.angle);
    if ((diff < 0 ? -diff : diff) < 1025)
        bits |= 1;  // a faces b
    else
        bits |= 2;
    s32 back = xz_angle_sext12(seg.angle + 2048);  // the direction from b to a
    diff = xz_angle_wrap(b->facing - back);
    if ((diff < 0 ? -diff : diff) < 1025)
        bits |= 4;  // b faces a
    else
        bits |= 8;
    return bits & 0xFFFF;
}

// N64 0x801400F8: the body of a lying wrestler for collision.
// - An ellipse 36 wide (rx) and a quarter of the longest pair of xz joint segments long (rz, at least
//   29.7), along the mean angle of that pair.
// - Centred rz along that angle from the midpoint of two joints (8 and 15, or 9 and 17 when one of
//   the later pairs wins).
// - Joints are the 16-byte points at +0xB8 + 16 * n (x at +0, z at +8).
// - The third argument is not read (the register is overwritten before any use).
void lying_body_axis(Wrestler *w, Body *out, s32 unused) {
    (void)unused;
    // ? joint n's x / z at +0xB8 + 16 * n / +0xC0 + 16 * n (joint 1 is point_120)
#define VP_JX(n) wf<f32>(w, 0xB8u + 16u * (u32)(n))
#define VP_JZ(n) wf<f32>(w, 0xC0u + 16u * (u32)(n))
    XzSeg segs[8];
    xz_seg(VP_JX(5), VP_JZ(5), VP_JX(15), VP_JZ(15), &segs[0]);
    xz_seg(VP_JX(5), VP_JZ(5), VP_JX(8), VP_JZ(8), &segs[1]);
    xz_seg(VP_JX(1), VP_JZ(1), VP_JX(15), VP_JZ(15), &segs[2]);
    xz_seg(VP_JX(1), VP_JZ(1), VP_JX(8), VP_JZ(8), &segs[3]);
    xz_seg(VP_JX(15), VP_JZ(15), VP_JX(17), VP_JZ(17), &segs[4]);
    xz_seg(VP_JX(8), VP_JZ(8), VP_JX(9), VP_JZ(9), &segs[5]);
    xz_seg(VP_JX(5), VP_JZ(5), VP_JX(17), VP_JZ(17), &segs[6]);
    xz_seg(VP_JX(5), VP_JZ(5), VP_JX(9), VP_JZ(9), &segs[7]);
    XzSeg seg_far, seg_near;  // the chosen pair (sp+0x90 / sp+0xA0)
    s32 j_far = 15;
    s32 j_near = 8;
    if (segs[2].dist + segs[3].dist < segs[0].dist + segs[1].dist) {
        seg_far = segs[0];
        seg_near = segs[1];
    } else {
        seg_far = segs[2];
        seg_near = segs[3];
    }
    if (seg_far.dist + seg_near.dist < segs[4].dist + segs[5].dist) {
        seg_far = segs[4];
        seg_near = segs[5];
        j_far = 17;
        j_near = 9;
    }
    if (seg_far.dist + seg_near.dist < segs[6].dist + segs[7].dist) {
        seg_far = segs[6];
        seg_near = segs[7];
        j_far = 17;
        j_near = 9;
    }
    s32 diff = xz_angle_wrap(seg_far.angle - seg_near.angle);
    out->angle = xz_angle_sext12(diff / 2 + seg_near.angle);
    out->rx = 36.0f;
    out->rz = (f32)((f64)(seg_far.dist + seg_near.dist) * 0.25);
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
    f32 radians = (f32)((f64)out->angle * 0.0015339807878856412);
    f32 cosine = cosf_n64(radians);
    f32 sine = sinf_n64(radians);
    out->center.x = mid_x + (off_x * cosine + off_z * sine);
    out->center.y = 0.0f;  // stored as the integer word 0
    out->center.z = mid_z + (off_z * cosine - off_x * sine);
}

// N64 0x80140CF8: plays an animation from its start even when it is the current one: anim_id = -1,
// then wrestler_set_anim.
void wrestler_restart_anim(Wrestler *w, s32 anim, s32 mode) {
    w->anim_id = -1;
    wrestler_set_anim(w, anim, mode);
}

// N64 0x8014158C: at the end of an animation:
// - If the current animation is in the zero-ended s16 list at 0x80154300, flags88 |= 0x01 (run
//   again) and nothing else.
// - Otherwise the end bookkeeping (end_pose, the turn, pose_lying_set_flags, anim_end_height, as
//   anim_end_apply but inlined here) and, lying (end pose 18-47, pose_lying_set_flags again,
//   inlined), that pose's lying animation from the s16 table at 0x801542D8 at mode 1.
void lying_anim_settle(Wrestler *w) {
    s32 found = 0;
    for (u32 entry = A_DAZED_TURN_ANIMS;; entry += 2) {
        s16 id = mem_s16(entry);
        if (id == 0)
            break;
        if (w->anim_id == id) {
            found = 1;
            break;
        }
    }
    if (found) {
        w->flags88 |= flags88::RunAgain;
        return;
    }
    // inlined anim_end_apply (0x8014133C): end pose, facing += the turn word at anim_player +0
    w->end_pose = w->anim_player[7];
    u32 turn = (u32)w->anim_player[0] << 24 | (u32)w->anim_player[1] << 16 |
               (u32)w->anim_player[2] << 8 | w->anim_player[3];
    w->facing = angle_add(w->facing, (s32)turn);
    pose_lying_set_flags(w);
    anim_end_height(w);
    // inlined pose_lying_set_flags (0x801414A0) again, its result used
    if (pose_lying_set_flags(w))
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)w->anim_player[7]), 1);
}

// N64 0x80141C90: the standing idle animation for anim_pick kinds 1 and 7.
// - The stance comes from the trait word (attrs + 0x30): 0, or by the highest of bits 0x10-0x200
//   set, 1-6.
// - Kind 7: 6800 + stance (6800 "idle standing", 6801 martial artist stance, 6802 boxer stance).
// - Kind 1:
//   - holding a weapon (flags_ef 0x01): 7780 / 7785 by flags_ef 0x02;
//   - else the weakest region's idle (6809 + region) when its condition is under 15;
//   - else by the xz distance to the opponent: under 340 6800 + stance, over 360 6807, between the
//     two 6807 only if it is already playing.
s32 anim_pick_hurt_b(Wrestler *w, Wrestler *opp, s32 kind) {
    u32 traits = mem_u32(w->attrs + 0x30);
    s32 stance = 0;
    if (traits & 0x3F8) {
        // The original ands its saved register with 0 when bit 0x08 is set and leaves it as it was
        // otherwise; with 0x08 clear one of the bits below is set and overwrites it, so it is 0 here.
        if (traits & 0x10)
            stance = 1;
        if (traits & 0x20)
            stance = 2;
        if (traits & 0x40)
            stance = 3;
        if (traits & 0x80)
            stance = 4;
        if (traits & 0x100)
            stance = 5;
        if (traits & 0x200)
            stance = 6;
    }
    if (kind == 1) {
        u8 flags = w->flags_ef;
        if (flags & flags_ef::HoldingWeapon)  // holding a weapon
            return (flags & flags_ef::WeaponKindBelow5) ? 7785 : 7780;
        if ((f64)wrestler_region_condition(w, (s8)w->weakest_region) < 15.0)
            return (s8)w->weakest_region + 6809;
        f64 dist = (f64)line_xz(&w->point_120, &opp->point_120, nullptr);
        if (dist < 340.0)
            return stance + 6800;
        if (360.0 < dist)
            return 6807;
        if (w->anim_id != 6807)
            return stance + 6800;
        return 6807;
    }
    if (kind == 7)
        return stance + 6800;
    // ? any other kind returns the caller's a3 register untouched; the only caller (anim_pick) passes
    // 1 or 7 only.
    VP_UNDECOMPILED("kind other than 1 / 7: the original returns its caller's a3");
}

// N64 0x80141E2C: clears the words at 0x80174EF4 and 0x8016BE58.
void match_buffers_reset() {
    mem_w32(A_FRAME_BITS, 0);  // ? a flag word (replay_new_frame reads its bit 17)
    mem_w32(0x8016BE58, 0);  // ?
}

// N64 0x80142BCC: bit 17 of the word at 0x80174EF4 (cleared by match_buffers_reset).
s32 replay_new_frame() {
    return (s32)((mem_u32(A_FRAME_BITS) >> 17) & 1);
}

// N64 0x80142C74: moves the wrestler by delta: the position, joints 1-19 (+0xB8 + 16 * n) and the 19
// matching points of the array the word at +0x248 points to (x, then z, then y, each).
void wrestler_translate_xyz(Wrestler *w, const Vec3 *delta) {
    w->pos.x = w->pos.x + delta->x;
    w->pos.z = w->pos.z + delta->z;
    w->pos.y = w->pos.y + delta->y;
    for (s32 i = 1; i < 20; i++) {
        u32 joint = 0xB8u + 16u * (u32)i;
        wf<f32>(w, joint) = wf<f32>(w, joint) + delta->x;
        wf<f32>(w, joint + 8) = wf<f32>(w, joint + 8) + delta->z;
        wf<f32>(w, joint + 4) = wf<f32>(w, joint + 4) + delta->y;
        // the pointer at +0x248 is read again for each of the three
        u32 point = w->joint_pts2 + 16u * (u32)i;
        mem_wf32(point, mem_f32(point) + delta->x);
        point = w->joint_pts2 + 16u * (u32)i;
        mem_wf32(point + 8, mem_f32(point + 8) + delta->z);
        point = w->joint_pts2 + 16u * (u32)i;
        mem_wf32(point + 4, mem_f32(point + 4) + delta->y);
    }
}

// N64 0x80142F20: the xz angle from the wrestler (point_120) to point `dir` of the (x, z) f32 table at
// 0x80153BF0 (8 bytes a point; the first is (230, 230), so ? the ring corners).
s32 angle_to_corner(Wrestler *w, s32 dir) {
    u32 entry = A_RING_CORNERS + ((u32)dir << 3);  // not range-checked
    f32 corner_x = mem_f32(entry);
    f32 corner_z = mem_f32(entry + 4);
    return vec_xz_angle(corner_x - w->point_120.x, corner_z - w->point_120.z);
}

// N64 0x801476EC: starts the ground grapple move: the move from the s16 table at 0x801544F0, indexed
// by ground_side 0x01 (+8 bytes), the opponent lying slouched (flags5c 0x400: +4) and ground_side 0x02
// (+2), from the opponent's slot when ground_side 0x10 is set, else the wrestler's own. With
// ground_side 0x08 or the opponent's state_flags 0x10, the opponent starts the next move (move_num + 1)
// from its own slot and the answer is 1; else 0.
s32 ground_grapple_start(Wrestler *w, Wrestler *o) {
    u8 side = w->ground_side;
    u32 entry = 0x801544F0;
    if (side & ground_side::AtFeet)
        entry += 8;
    if (o->flags5c & flags5c::Sitting)
        entry += 4;
    if (side & ground_side::FaceDown)
        entry += 2;
    s32 from_slot = (side & ground_side::FinisherGrab) ? o->slot : w->slot;
    wrestler_start_move(w, from_slot, mem_s16(entry));
    if ((w->ground_side & ground_side::Reversed) || (o->state_flags & 0x10)) {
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
void idle_timer(Wrestler *w) {
    if (!(w->idle_flags & idle_flags::OutOfPlace)) {
        w->idle_flags &= (u8)~idle_flags::OutOfPlaceTooLong;
        w->idle_count = 0;  // the idle count (No Mercy's idle_count)
        return;
    }
    w->idle_count++;
    // ? 0x800B62CA: a signed byte picking the limit (No Mercy reads 0x800BD929 here)
    if (mem_s16(0x80154504 + 2u * (u32)(s32)mem_s8(0x800B62CA)) < w->idle_count)
        w->idle_flags |= idle_flags::OutOfPlaceTooLong;
}

// N64 0x80148DB8: the two wrestlers' point_120 within 100 of each other (the tag's reach): 1 when
// line_xz's distance is below 100.0.
// No Mercy: dist_between (0x801384A0). The reach is 100.0 (No Mercy 130.0); the distance comes from
// line_xz with a null third argument (No Mercy's dist_to takes two).
s32 dist_between(Wrestler *a, Wrestler *b) {
    return (f64)line_xz(&a->point_120, &b->point_120, nullptr) < 100.0 ? 1 : 0;  // a2 = 0
}

// N64 0x80148E00: the tag: the legal man (w's flags_e9 0x08) goes to 0x96 (tagging out), the other
// to 0x95 (taking the tag); both flags5c 0x01, partner's flags88 0x02; `corner` starts both at step 2.
// No Mercy: tag_exchange (0x801384E4). No difference found beyond the numbers: legal man flags_e9
// 0x08 (No Mercy 0x10), the 0x01 bit is in flags5c (No Mercy flags80), states 150 / 149.
void tag_exchange(Wrestler *w, Wrestler *partner, s32 corner) {
    wrestler_set_state(w, (w->flags_e9 & flags_e9::Legal) ? state::TagOut : state::TagReceived);  // 0x96 : 0x95
    w->flags5c |= flags5c::Busy;
    wrestler_set_state(partner, (w->flags_e9 & flags_e9::Legal) ? state::TagReceived : state::TagOut);  // tested on w again, as the original
    partner->flags5c |= flags5c::Busy;
    partner->flags88 |= flags88::Updated;
    if (corner) {
        w->state_step = 2;
        partner->state_step = 2;
    }
}

// N64 0x8014967C: the legal man re-targets while his partner is in a move: the partner's opponent's
// partner when the partner is the attacker (states 71, 75, 77, 136, 138), the partner's opponent
// when he is the defender (72, 76, 78, 137, 139). Nothing for a wrestler who is his own partner.
// No Mercy: partner_in_move (0x80138D40). No difference found beyond the state numbers (No Mercy
// 0x44 / 0x48 / 0x4A / 0x7F / 0x81 and 0x45 / 0x49 / 0x4B / 0x80 / 0x82).
void partner_in_move(Wrestler *w) {
    if ((s32)w->slot == w->partner)
        return;
    // the original does not check the partner slot
    if ((u32)w->partner >= 4)
        VP_UNDECOMPILED("partner_in_move: partner slot out of range");
    const Wrestler *partner = &g_wrestlers[w->partner];
    s16 offset = (s16)((u16)partner->state - state::PinAttacker);  // lhu, -71, sign-extended; then an unsigned < 69 (jump table 0x80157F00)
    if ((u32)(s32)offset >= 69)
        return;
    switch (offset) {
    case state::PinAttacker - 71:           // 71 0x47
    case state::GroundHoldAttacker - 71:    // 75 0x4B
    case state::PinFromMoveAttacker - 71:   // 77 0x4D
    case state::RearLiftAttacker - 71:      // 136 0x88
    case state::CarryAttacker - 71:         // 138 0x8A
    {
        s32 opp_slot = partner->opponent;
        // the original does not check the partner's opponent slot
        if ((u32)opp_slot >= 4)
            VP_UNDECOMPILED("partner_in_move: partner's opponent slot out of range");
        w->opponent = g_wrestlers[opp_slot].partner;
        return;
    }
    case state::PinDefender - 71:           // 72 0x48
    case state::GroundHoldDefender - 71:    // 76 0x4C
    case state::PinFromMoveDefender - 71:   // 78 0x4E
    case state::RearLiftDefender - 71:      // 137 0x89
    case state::CarryDefender - 71:         // 139 0x8B
        w->opponent = partner->opponent;
        return;
    default:
        return;
    }
}

// N64 0x8014D03C: unpacks a wrestler's move set for `slot` from the packed data at `data`.
// No Mercy: moveset_unpack (0x8013CBAC).
// - Records are 32 bytes with the flags at +28 (No Mercy 36, +32), cleared as +0..+26 and +28..+31
//   (+27 left alone).
// - The records and the animation -> record index are read from files 631 / 633 into heap buffers
//   and freed at the end (No Mercy reads them in RAM, 0x8016B344 / 0x80162A90).
// - Three move lists picked by attrs +48 bits 2 then 4 (No Mercy two by attrs +52 bit 2).
// - The entry's flag bits 1 / 2 set record +10 / +9 to 3 when they are 0 and clear them otherwise
//   (No Mercy has no such step).
// - The fixed-move table is cut after 17 entries without attrs +48 bit 4 (No Mercy takes all).
// - The moves 73-80 copy with attrs +48 bit 4 is new.
// - The attrs' move bits go to +56 (u16) / +52 (No Mercy +60 / +56).
// Steps:
// - Clears the slot's 548 moves (animation 0x800906B0, record index 0x8009C4A0, 1096 bytes a slot;
//   the 32-byte move records 0x800A4AC0, 17536 a slot; the follow-up index 0x800A1BA0, 548 a slot).
// - Reads the move records (file 631) and the animation -> record index (file 633) into heap
//   buffers.
// - Each move-list entry's animation from the packed bits (list 0x8003D924 / 928 / 92C by attrs +48
//   bits 2 / 4; widths 0x8003D930, id lists 0x8003EA8C), with the entry's three flag bits setting
//   record +10 / +9 to 3 (or clearing them) and +28 bit 0x8000.
// - The fixed moves (0x80154540; past the 17th entry only with attrs +48 bit 4).
// - Moves that follow others (0x801545B8).
// - With attrs +48 bit 4 moves 73-80 all take move 73's.
// - For moves with record flags 0x1E00 a follow-up at 292 + n (at most 256).
// - Then the attrs' move bits (+56 from 0x801546A8, +52 from 0x80154720 and moves 235 / 265 / 266).
// - Frees the buffers.
void moveset_unpack(s32 slot, u32 data, u32 attrs) {
    const u32 anims = A_MOVE_ANIMS + 1096u * (u32)slot;    // s16 animation per move
    const u32 record_ids = A_MOVE_RECORD_IDS + 1096u * (u32)slot;   // s16 record index per move
    const u32 sets = A_MOVESETS + 17536u * (u32)slot;    // 32-byte move records
    const u32 followups = A_MOVE_FOLLOWUP + 548u * (u32)slot;      // u8 follow-up index per move
    for (s32 i = 0; i < 548; i++) {
        u32 move = sets + 32u * (u32)i;
        mem_w16(move + 0, 0);
        mem_w16(move + 2, 0);
        mem_w16(move + 4, 0);
        for (u32 k = 6; k <= 26; k++)
            mem_w8(move + k, 0);  // +27 is not cleared
        mem_w32(move + 28, 0);
        mem_w8(followups + (u32)i, 0);
        mem_w16(anims + 2u * (u32)i, 0);
        mem_w16(record_ids + 2u * (u32)i, 0);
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
        mem_w16(record_ids + 2u * (u32)dest, (u16)rec);
        u32 from = records + 32u * (u32)rec;
        u32 to = sets + 32u * (u32)dest;
        for (u32 k = 0; k < 32; k += 4)
            mem_w32(to + k, mem_u32(from + k));
    };

    const u32 list_bits = mem_u32(attrs + 48);  // read once for both tests
    u32 list_entry = mem_u32(A_MOVE_LISTS);
    if (list_bits & 2)
        list_entry = mem_u32(A_MOVE_LIST_ATTR2);
    if (list_bits & 4)
        list_entry = mem_u32(A_MOVE_LIST_ATTR4);
    bits_read(0, 0, 0);
    while (mem_s16(list_entry) != -1) {
        s32 width = 0;
        for (s32 k = 0; k < 4; k++) {
            s32 list_width = mem_s16(0x8003D930 + 2u * (u32)(s32)mem_s16(list_entry + 2 + 2u * (u32)k));
            if (width < list_width)
                width = list_width;
        }
        unsigned long long packed = bits_read(data, width + 5, 1);
        unsigned long long mask = 0;  // `width` ones, built a bit at a time
        for (s32 k = 0; k < width; k++)
            mask = (mask << 1) | 1;
        u32 pick = (u32)(packed >> (width & 63)) & 3;
        s32 list = mem_s16(list_entry + 2 + 2u * pick);
        u32 flags = (u32)(packed >> ((width + 2) & 63)) & 7;  // the entry's three flag bits
        s32 anim = mem_s16(mem_u32(0x8003EA8C + 4u * (u32)list) + 2u * ((u32)packed & (u32)mask));  // low words
        assign(mem_s16(list_entry), anim);
        u32 move = sets + 32u * (u32)(s32)mem_s16(list_entry);
        if (flags & 1) {
            if (mem_s8(move + 10) == 0)
                mem_w8(move + 10, 3);
        } else {
            mem_w8(move + 10, 0);
        }
        if (flags & 2) {
            if (mem_s8(move + 9) == 0)
                mem_w8(move + 9, 3);
        } else {
            mem_w8(move + 9, 0);
        }
        if (flags & 4)
            mem_w32(move + 28, mem_u32(move + 28) | 0x8000);
        list_entry += 10;
    }
    // The fixed moves: {s16 move, s16 list, s16 index}; the first 17 always, the rest with attrs +48 bit 4
    // (attrs +48 re-read per entry).
    for (u32 entry = 0x80154540; mem_s16(entry) != -1; entry += 6) {
        if (((mem_u32(attrs + 48) >> 2) & 1) | ((s32)entry < (s32)0x801545A6u))
            assign(mem_s16(entry), mem_s16(mem_u32(0x8003EA8C + 4u * (u32)(s32)mem_s16(entry + 2)) +
                                           2u * (u32)(s32)mem_s16(entry + 4)));
    }
    // Moves that follow others: {s16 from, s16 to, s16 step}; to > 0: one move; else -to + 1 moves after
    // `from`, each `step` on (the asm tests after the body, so to == 0 still assigns one).
    for (u32 entry = 0x801545B8; mem_s16(entry) != -1; entry += 6) {
        s32 to = mem_s16(entry + 2);
        if (to > 0) {
            assign(to, mem_s16(anims + 2u * (u32)(s32)mem_s16(entry)) + mem_s16(entry + 4));
        } else {
            s32 i = to;
            s32 move = mem_s16(entry);
            s32 anim = mem_s16(anims + 2u * (u32)move);
            do {
                move++;
                anim += mem_s16(entry + 4);  // kept as s32 between moves, as the original
                assign(move, anim);
            } while (++i < 0);
        }
    }
    if (mem_u32(attrs + 48) & 4) {
        // moves 73-80 all take move 73's animation and record (read once)
        s32 anim = mem_s16(anims + 2u * 73);
        s32 rec = mem_s16(index + 2u * (u32)anim);
        for (s32 i = 73; i < 81; i++) {
            mem_w16(anims + 2u * (u32)i, (u16)anim);
            mem_w16(record_ids + 2u * (u32)i, (u16)rec);
            u32 from = records + 32u * (u32)rec;
            u32 to = sets + 32u * (u32)i;
            for (u32 k = 0; k < 32; k += 4)
                mem_w32(to + k, mem_u32(from + k));
        }
    }
    s32 n = 0;
    for (s32 i = 0; i < 292; i++) {
        if (!(mem_u32(sets + 32u * (u32)i + 28) & 0x1E00))
            continue;
        mem_w8(followups + (u32)i, (u8)n);
        assign(292 + n, mem_s16(anims + 2u * (u32)i) + 1);
        n++;
        if (n >= 256)
            break;
    }
    // {s16 move, pad, u32 bits}: a move that has an animation sets the bits
    for (u32 entry = 0x801546A8; mem_s16(entry) != -1; entry += 8)
        if (mem_s16(anims + 2u * (u32)(s32)mem_s16(entry)) != 0)
            mem_w16(attrs + 56, (u16)(mem_u16(attrs + 56) | mem_u32(entry + 4)));  // lhu / or / sh: the low 16 bits
    for (u32 entry = 0x80154720; mem_s16(entry) != -1; entry += 8)
        if (mem_s16(anims + 2u * (u32)(s32)mem_s16(entry)) != 0)
            mem_w32(attrs + 52, mem_u32(attrs + 52) | mem_u32(entry + 4));
    if (mem_u32(sets + 32u * 235 + 28) & 8)
        mem_w32(attrs + 52, mem_u32(attrs + 52) | 1);
    if (mem_u32(sets + 32u * 265 + 28) & 0x20)
        mem_w32(attrs + 52, mem_u32(attrs + 52) | 4);
    if (mem_u32(sets + 32u * 266 + 28) & 0x20)
        mem_w32(attrs + 52, mem_u32(attrs + 52) | 8);
    heap_free(index);
    heap_free(records);
}

// N64 0x8014DF78: on the apron (flags5c 0x10), walking along it into the next corner (state 0x02).
// - Mode 1: with the d-pad `dpad` held along the apron (side_input_check 1 or 2), also in the buttons,
//   and may_act_b, for 9 frames (+0x300). The corner is the ring zone (one back, mod 4, for side 1,
//   which sets flags8a 0x04).
// - Mode 0, or any failed test, clears the count and gives 0.
// - Any other mode gives 0 and leaves the count.
// No Mercy: input_apron_dpad (0x8013D8BC).
// - Takes the d-pad and a mode (No Mercy reads dpad_held and has no mode): mode 0 only clears the
//   count, a mode other than 0 / 1 returns 0 without clearing it.
// - The test against the buttons uses the full `dpad` word.
// - The search for a wrestler already walking to that corner (state 2, same dir) is made but its
//   result is not used (No Mercy returns 0 then).
// - The count is not cleared when the walk starts (No Mercy clears it).
s32 input_apron_dpad(WrestlerCtx *ctx, u32 dpad, s32 mode) {
    if (mode != 0) {
        if (mode != 1)
            return 0;
        Wrestler *w = ctx->self;
        if (w->flags5c & flags5c::OnApron) {  // on the apron
            s32 along = side_input_check(w, (u16)dpad);
            if (along && (ctx->buttons & dpad) && may_act_b(ctx->self, (u16)dpad)) {
                if (++ctx->self->apron_hold < 9)  // the hold count (No Mercy's apron_hold)
                    return 0;
                s32 corner = ctx->self->ring_zone;
                if (along == mode)  // mode is 1 here
                    corner = (corner - 1) & 3;
                // ? the original looks for a wrestler (roster +0x18 not -1) walking to this corner
                // (state 2, dir == corner) but goes on the same way whether it finds one or not.
                for (s32 i = 0; i < 4; i++) {
                    const Wrestler *other = &g_wrestlers[i];
                    if (((Wrestler *)other)->roster_id == -1)
                        continue;
                    if (other->state != state::ApronCornerWalk)
                        continue;
                    if (other->dir == corner)
                        break;
                }
                ctx->self->flags8a &= (u16)~flags8a::CounterClockwise;
                if (along == 1)
                    ctx->self->flags8a |= flags8a::CounterClockwise;
                ctx->self->dir = (s16)corner;
                wrestler_set_state_now(ctx->self, state::ApronCornerWalk);
                return 1;
            }
        }
    }
    ctx->self->apron_hold = 0;
    return 0;
}

// N64 0x8014E198: C-up with the d-pad `dpad` toward the ropes / ring.
// - In the ring: the d-pad's direction allowed (0x80153C8E by dpad_dir8) takes dir from it
//   (dpad_to_side), then the tag (tag_try_partner) or out (119).
// - On the apron: dir = the ring zone; the zone's way in (0x80153C58) in a tag match tries the tag,
//   then the illegal man is sent back (illegal_man_leave) or the legal man re-targets
//   (partner_in_move); then one who may (illegal_check) climbs in (120); the zone's way out
//   (0x80153C50) with may_leave_ring gets down (119, dir from dpad_side_for_facing).
// - On the floor (flags5c 0x20): dir = the ring zone; the way in climbs onto the apron (120) for one
//   who may.
// - At the 0x40 place: the d-pad 0x400 with dpad bit 0x01 sets dir 2, then the same tag / illegal-man
//   steps as the apron and 120.
// No Mercy: input_c_up (0x8013DA8C) has this place in the input order but is built on zone_info
// walls; this one goes by flags5c and the zone tables, and is not a line-by-line counterpart.
s32 input_c_up(WrestlerCtx *ctx, u32 dpad) {
    if ((ctx->self->flags5c & flags5c::InRing) && (ctx->pressed & btn::CUp)) {  // in the ring, C-up
        u32 held = ctx->buttons & dpad;
        if (mem_u16(A_DPAD_BUTTONS + 2u * (u32)dpad_dir8((u16)dpad)) & held) {
            ctx->self->dir = (s16)dpad_to_side((u16)held);
            if (tag_try_partner(ctx))
                return 1;
            wrestler_set_state_now(ctx->self, state::DropDown);  // 0x77, the way out
            return 1;
        }
    }
    if (ctx->self->flags5c & flags5c::OnApron) {  // on the apron
        ctx->self->dir = (s16)ring_zone_of(&ctx->self->point_120);
        if (ctx->pressed & btn::CUp) {
            if (mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)ctx->self->dir) & ctx->buttons & dpad) {  // the way in
                if (g_match_type & match_type::Tag) {  // tag match
                    if (tag_try_partner(ctx))
                        return 1;
                    if (!illegal_check(ctx->self)) {
                        if (illegal_man_leave(ctx->self))
                            return 1;
                    } else {
                        partner_in_move(ctx->self);  // No Mercy's partner_in_move
                    }
                }
                if (illegal_check(ctx->self)) {
                    wrestler_set_state_now(ctx->self, state::ClimbOnto);  // 0x78 climbing in
                    return 1;
                }
            }
            if (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)ctx->self->dir) & ctx->buttons & dpad) {  // the way out
                if (may_leave_ring(ctx->self)) {
                    ctx->self->dir = (s16)dpad_side_for_facing(ctx->self, (u16)dpad);
                    wrestler_set_state_now(ctx->self, state::DropDown);  // 0x77 down off the apron
                    return 1;
                }
            }
        }
    }
    if ((ctx->self->flags5c & flags5c::OnFloor) && (ctx->pressed & btn::CUp)) {  // on the floor, C-up
        ctx->self->dir = (s16)ring_zone_of(&ctx->self->point_120);
        if (mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)ctx->self->dir) & ctx->buttons & dpad) {
            if (illegal_check(ctx->self)) {
                wrestler_set_state_now(ctx->self, state::ClimbOnto);  // 0x78 climbing in
                return 1;
            }
        }
    }
    if (!(ctx->self->flags5c & flags5c::RaisedPlace))  // ? the 0x40 place
        return 0;
    if (!(ctx->pressed & btn::CUp))
        return 0;
    if (!(ctx->buttons & dpad & 0x400))
        return 0;
    if (!(dpad & 1))  // ? dpad bit 0x01
        return 0;
    ctx->self->dir = ring_side::Near;
    if (g_match_type & match_type::Tag) {  // tag match
        if (tag_try_partner(ctx))
            return 1;
        if (!illegal_check(ctx->self)) {
            if (illegal_man_leave(ctx->self))
                return 1;
        } else {
            partner_in_move(ctx->self);
        }
    }
    if (!illegal_check(ctx->self))
        return 0;
    wrestler_set_state_now(ctx->self, state::ClimbOnto);  // 0x78
    return 1;
}

// N64 0x8014E4A0: on the apron (flags5c 0x10) with the byte 0x800B5D14 equal to 4, at ring zone 0 and
// |x| below 160: flags8a 0x04 for x below 0 (cleared otherwise), into state 0xAB; 1 when it does.
s32 input_apron_to_place40(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(w->flags5c & flags5c::OnApron))
        return 0;
    if (mem_u8(A_ARENA_KIND_B5D14) != arena_kind::RaisedPlaceAtFar)  // ? a byte set outside the match
        return 0;
    if (w->ring_zone != ring_side::Far)
        return 0;
    if (!((f64)absf(w->pos.x) < 160.0))
        return 0;
    w = ctx->self;
    if ((f64)w->pos.x < 0.0)
        w->flags8a |= flags8a::CounterClockwise;
    else
        w->flags8a &= (u16)~flags8a::CounterClockwise;
    wrestler_set_state_now(ctx->self, state::ApronToRaisedPlace);  // 0xAB
    return 1;
}

// N64 0x8014E570: at the 0x40 place (flags5c 0x40) with `mask` in the buttons and mask bit 0x04:
// unless a wrestler (any of the four, roster +0x18 not -1) on the apron at ring zone 0 is beyond x
// 160 (mask 0x100) / below -160 (without), sets flags8a 0x04 by mask 0x100, state 0xAA and
// weapon_release; 1 when it does.
s32 input_place40_to_apron(WrestlerCtx *ctx, u32 mask) {
    if (!(ctx->self->flags5c & flags5c::RaisedPlace))
        return 0;
    if (!(ctx->buttons & mask))
        return 0;
    if (!(mask & 4))
        return 0;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in the slot
            continue;
        if (!(other->flags5c & flags5c::OnApron))
            continue;
        if (other->ring_zone != ring_side::Far)
            continue;
        if (mask & 0x100) {
            if (160.0 < (f64)other->pos.x)
                return 0;
        } else {
            if ((f64)other->pos.x < -160.0)
                return 0;
        }
    }
    if (mask & 0x100)
        ctx->self->flags8a |= flags8a::CounterClockwise;
    else
        ctx->self->flags8a &= (u16)~flags8a::CounterClockwise;
    wrestler_set_state_now(ctx->self, state::RaisedPlaceToApron);  // 0xAA
    weapon_release(ctx->self);
    return 1;
}

// N64 0x8014E784: on the floor (flags5c 0x20), C-up with `mask` holding both bits of 0x108 or of
// 0x202: dir 1 (mask 0x08) or 3, state 0x78 with state_counter 0x01 (onto the apron); 1 when it does.
s32 input_floor_climb_side(WrestlerCtx *ctx, u32 mask) {
    Wrestler *w = ctx->self;
    if (!(w->flags5c & flags5c::OnFloor))
        return 0;
    if (!(ctx->pressed & btn::CUp))
        return 0;
    if ((mask & 0x108) != 0x108 && (mask & 0x202) != 0x202)
        return 0;
    w->dir = (mask & 8) ? ring_side::Right : ring_side::Left;
    wrestler_set_state_now(ctx->self, state::ClimbOnto);  // 0x78 climbing in
    ctx->self->state_counter |= 1;
    return 1;
}

// N64 0x8014E81C: from standing (state_01_stand's input chain), a dive from the 0x40 place at the
// opponent on the floor. It needs:
// - self's flags5c 0x40 and the opponent's flags5c 0x20;
// - A just pressed (pressed 0x8000) and the held d-pad (buttons & mask) on 0x100 or 0x200;
// - self's z under 528;
// - the held 0x100 / 0x200 bit on the side of the opponent's x (0x100 with x > 0, 0x200 with x < 0);
// - may_leave_ring(self) agreeing.
// Then dir 1 (0x100) / 3 (else) and state 0xAE (the apron-dive handler shared with 0x7E / 0x7F).
// Returns 1 when it started it.
s32 input_place40_dive(WrestlerCtx *ctx, u32 mask) {
    Wrestler *w = ctx->self;
    if (!(w->flags5c & flags5c::RaisedPlace))
        return 0;
    Wrestler *o = ctx->rec_a;
    if (!(o->flags5c & flags5c::OnFloor))
        return 0;
    if (!(ctx->pressed & btn::A))
        return 0;
    u16 buttons = ctx->buttons;
    if (((buttons & mask) & 0x300) == 0)
        return 0;
    if (!((f64)w->pos.z < 528.0))
        return 0;
    // the side tests read the held buttons unmasked
    bool toward = false;
    if ((buttons & btn::DRight) && 0.0 < (f64)o->pos.x)
        toward = true;
    else if ((buttons & btn::DLeft) && (f64)o->pos.x < 0.0)
        toward = true;
    if (!toward)
        return 0;
    if (!may_leave_ring(ctx->self))
        return 0;
    ctx->self->dir = (ctx->buttons & btn::DRight) ? ring_side::Right : ring_side::Left;
    wrestler_set_state_now(ctx->self, state::ApronDiveGenericMove87);  // 0xAE (handler shared with the apron dives 0x7E / 0x7F)
    return 1;
}

// N64 0x8014F6C8: buttons 0x02 with both wrestlers' flags5c sharing a bit of 0x68: drops self's
// weapon and starts a paired move on the opponent (wrestler_pair_set_state_move), in this order of tests:
// - the opponent's flags5c 0x200 without 0x01 and within 100 of its lying body
//   (running_ground_attack_check) -> 57 / 58 (0x39 / 0x3A, No Mercy's flip-over pair);
// - the opponent in 53 (0x35, dazed) under 85 away -> 153 / 154 (0x99 / 0x9A, the spin of a dazed
//   opponent);
// - the opponent's frame_flags 0x01 without 0x02 under 120 away -> 63 / 64 (0x3F / 0x40).
// Returns 1 when a pair started.
// No Mercy: input_c_left_held (0x8013EE00). Only its anyone part: no guest referee, no weapon use, no
// taunt when none applies.
s32 input_c_left_held(WrestlerCtx *ctx) {
    if (!(ctx->buttons & btn::CLeft))
        return 0;
    if (((ctx->self->flags5c & ctx->rec_a->flags5c) & (flags5c::InRing | flags5c::OnFloor | flags5c::RaisedPlace)) == 0)
        return 0;
    Wrestler *o = ctx->rec_a;
    // the asm reads +0x5C as one 32-bit word (flags5c, flags88): flags5c 0x200 set, 0x01 clear
    if ((((u32)o->flags5c << 16 | o->flags88) & 0x02010000) == 0x02000000 &&
        running_ground_attack_check(ctx->self, ctx->rec_a, 100.0f, nullptr, 0)) {
        weapon_release(ctx->self);  // drops the weapon
        wrestler_pair_set_state_move(ctx->self, state::FlipDownedOpponentAttacker, ctx->rec_a,
                                     state::FlipDownedOpponentDefender);  // 0x39 / 0x3A
        return 1;
    }
    if (ctx->rec_a->state == state::Dazed && (f64)ctx->opp_distance < 85.0) {  // 0x35
        weapon_release(ctx->self);
        wrestler_pair_set_state_move(ctx->self, state::SpinDazedOpponentAttacker, ctx->rec_a,
                                     state::SpinDazedOpponentDefender);  // 0x99 / 0x9A
        return 1;
    }
    u8 opp_frame_flags = ctx->rec_a->frame_flags;
    if (!(opp_frame_flags & frame_flags::CornerSlumped))
        return 0;
    if (opp_frame_flags & frame_flags::CornerSlumpRising)
        return 0;
    if (!((f64)ctx->opp_distance < 120.0))
        return 0;
    weapon_release(ctx->self);
    wrestler_pair_set_state_move(ctx->self, state::CornerPlaceOnTopAttacker, ctx->rec_a,
                                 state::CornerPlaceOnTopDefender);  // 0x3F / 0x40
    return 1;
}

// N64 0x8014F8E4: with mask 0x2000 and flags_ee 0x04 set: clears flags_ee 0x04 and sets +0x2A
// (spirit) to 50.
void finisher_mode_end(Wrestler *w, u32 mask) {
    if (!(mask & 0x2000))
        return;
    u8 flags = w->flags_ee;
    if (!(flags & flags_ee::FinisherMode))
        return;
    w->flags_ee = flags & (u8)~flags_ee::FinisherMode;
    w->spirit = 50;
}

// N64 0x80150580: resets the four object records (0x8016BF10, 64 bytes each): +0x00 / +0x04 / +0x08
// to -1, the flags (+0x10, s16) and +0x14..+0x2C and +0x0C to 0, in the original's store order.
void objects_match_init() {
    for (s32 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 64u * (u32)i;
        mem_w32(obj + 0x00, 0xFFFFFFFF);
        mem_w32(obj + 0x04, 0xFFFFFFFF);
        mem_w32(obj + 0x08, 0xFFFFFFFF);
        mem_w16(obj + 0x10, 0);
        mem_w32(obj + 0x14, 0);
        mem_w32(obj + 0x1C, 0);
        mem_w32(obj + 0x18, 0);
        mem_w32(obj + 0x20, 0);
        mem_w32(obj + 0x28, 0);
        mem_w32(obj + 0x24, 0);
        mem_w32(obj + 0x2C, 0);
        mem_w32(obj + 0x0C, 0);
    }
}

// N64 0x801505D8: gives w a weapon: takes a free object slot (object_free_slot; none -> 0) into
// +0x2FC, sets flags_ef 0x01 (holding) and writes the object's kind (+0x00):
// - with flags 0x04 from the table at 0x801547DF indexed by the profile's (attrs) s8 +8 (that must be
//   non-zero, else 0 at once);
// - else with the profile's s8 +9 non-zero and chance_check(800) from 0x801547F0 by it;
// - else one of the seven at 0x801547E8 (rand_pool_next() % 7).
// A kind under 5 also sets flags_ef 0x02. The holder (+0x08) is w's slot; with flags 0x02 +0x04 is set
// to the kind too. Returns 1 when it gave one.
s32 weapon_pick_type(Wrestler *w, s32 flags) {
    if (flags & 4) {
        if (mem_s8(w->attrs + 8) == 0)
            return 0;
    }
    s32 slot = object_free_slot();
    if (slot == -1)
        return 0;
    w->held_obj = slot;  // the object w holds
    w->flags_ef |= flags_ef::HoldingWeapon;  // holding a weapon
    s32 kind;
    if (flags & 4) {
        kind = mem_s8(0x801547DF + mem_s8(w->attrs + 8));  // ? table read one before 0x801547E0 (index from 1)
    } else if (mem_s8(w->attrs + 9) != 0 && chance_check(800)) {
        kind = mem_s8(0x801547F0 + mem_s8(w->attrs + 9));
    } else {
        s32 roll = rand_pool_next();
        kind = mem_s8(0x801547E8 + roll % 7);
    }
    u32 obj = A_OBJECTS + ((u32)slot << 6);  // the object records
    mem_w32(obj + 0x00, (u32)kind);
    if (kind < 5)
        w->flags_ef |= flags_ef::WeaponKindBelow5;
    mem_w32(obj + 0x08, (u32)(s32)w->slot);  // the holder
    if (flags & 2)
        mem_w32(obj + 0x04, mem_u32(obj + 0x00));
    return 1;
}

// N64 0x801509CC: w drops its weapon where it is: only while holding (flags_ef 0x01).
// - Clears flags_ef 0x01 / 0x02 and sets the object's holder (+0x08) to -1.
// - Poses it in place (object_model_update with holder -1 and its s16 at +0x06 on the pose at +0x14).
// - Sets its flags (+0x10) 0x01 (0x09 with w's flags5c 0x48).
// - Then the fall: +0x3C -1.75 (gravity), +0x38 rand % 7 + 16 (up), +0x34 a spin of rand % 40 - 20
//   pushed 5 away from 0 (-25..-6 / 5..24) times 11.38 (degrees to angle units), +0x0C = 0.
void weapon_release(Wrestler *w) {
    u8 flags = w->flags_ef;
    if (!(flags & flags_ef::HoldingWeapon))
        return;
    s32 slot = w->held_obj;  // the object w holds
    w->flags_ef = flags & (u8)~(flags_ef::HoldingWeapon | flags_ef::WeaponKindBelow5);
    u32 obj = A_OBJECTS + ((u32)slot << 6);
    mem_w32(obj + 0x08, 0xFFFFFFFF);
    {
        // the original passes the object's own pose (+0x14: a point, then four angles); it is in the
        // RDRAM image here, so it goes through a host record and back
        ObjectPose pose;
        pose.pos.x = mem_f32(obj + 0x14);
        pose.pos.y = mem_f32(obj + 0x18);
        pose.pos.z = mem_f32(obj + 0x1C);
        for (s32 k = 0; k < 4; k++)
            pose.angle[k] = mem_s32(obj + 0x20 + 4u * (u32)k);
        object_model_update((s16)slot, -1, mem_s16(obj + 0x06), &pose);
        mem_wf32(obj + 0x14, pose.pos.x);
        mem_wf32(obj + 0x18, pose.pos.y);
        mem_wf32(obj + 0x1C, pose.pos.z);
        for (s32 k = 0; k < 4; k++)
            mem_w32(obj + 0x20 + 4u * (u32)k, (u32)pose.angle[k]);
    }
    u16 obj_flags = mem_u16(obj + 0x10);
    mem_w16(obj + 0x10, (u16)(obj_flags | 1));
    if (w->flags5c & (flags5c::InRing | flags5c::RaisedPlace))
        mem_w16(obj + 0x10, (u16)(obj_flags | 9));
    s32 roll = rand_pool_next();
    f64 up = (f64)(roll % 7) + 19.0;
    mem_wf32(obj + 0x3C, -1.75f);
    mem_wf32(obj + 0x38, (f32)(up - 3.0));
    roll = rand_pool_next();
    f32 spin = (f32)((f64)(roll % 40) - 20.0);
    mem_wf32(obj + 0x34, spin);
    f64 spin_wide = (f64)spin;
    if (spin_wide < 0.0)
        mem_wf32(obj + 0x34, (f32)(spin_wide + -5.0));
    else
        mem_wf32(obj + 0x34, (f32)(spin_wide + 5.0));
    f64 spin_angle = (f64)mem_f32(obj + 0x34) * 11.377777777777778;
    mem_w32(obj + 0x0C, 0);
    mem_wf32(obj + 0x34, (f32)spin_angle);
}

// N64 0x80150C28: packs the four object records (0x8016BF10, 64 bytes each) into the 12-byte
// per-object entries of a replay frame at rec: +0 the holder (+0x08) and +1 +0x04 as bytes, +2 / +4
// / +6 the position (+0x14..+0x1C) x 10 as s16, +8..+11 the four angles (+0x20..+0x2C, s32) / 16 as
// bytes (truncated). The inverse of the replay playback in vp_frame.cpp.
void replay_record_objects(u32 rec) {
    for (s32 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 64u * (u32)i;
        u32 entry = rec + 12u * (u32)i;
        mem_w8(entry + 0, (u8)mem_u32(obj + 0x08));
        mem_w8(entry + 1, (u8)mem_u32(obj + 0x04));
        mem_w16(entry + 2, (u16)(s32)((f64)mem_f32(obj + 0x14) * 10.0));
        mem_w16(entry + 4, (u16)(s32)((f64)mem_f32(obj + 0x18) * 10.0));
        mem_w16(entry + 6, (u16)(s32)((f64)mem_f32(obj + 0x1C) * 10.0));
        mem_w8(entry + 8, (u8)(s32)((f64)mem_s32(obj + 0x20) * 0.0625));
        mem_w8(entry + 9, (u8)(s32)((f64)mem_s32(obj + 0x24) * 0.0625));
        mem_w8(entry + 10, (u8)(s32)((f64)mem_s32(obj + 0x28) * 0.0625));
        mem_w8(entry + 11, (u8)(s32)((f64)mem_s32(obj + 0x2C) * 0.0625));
    }
}

// N64 0x80150F8C: from standing or running (state_01_stand, run_step). It needs:
// - self's flags5c 0x60 (and, with 0x40, z not under 528 and no mask 0x800);
// - mask (the held d-pad / buttons) not holding both of 0x2800, 0x108 or 0x202;
// - in state 1 (stand) pressed 0x08 and the 0x80153C8E bit of dpad_dir8(mask) in buttons & mask, or in
//   state 3 (run) buttons 0x08 and that bit in mask.
// Then dir = dpad_to_side(mask) and state 0x93; a dir of 1 or 3 takes 0x2000 from mask and, with
// flags5c 0x40, sets state_counter 0x01. Returns 1 when it started the state.
s32 input_weapon_grab(WrestlerCtx *ctx, u32 mask) {
    Wrestler *w = ctx->self;
    u16 place = w->flags5c;
    if (!(place & (flags5c::OnFloor | flags5c::RaisedPlace)))
        return 0;
    u16 raised = place & flags5c::RaisedPlace;
    if (raised) {
        if ((f64)w->pos.z < 528.0)
            return 0;
    }
    if ((mask & 0x2800) == 0x2800)
        return 0;
    if (raised && (mask & 0x800))
        return 0;
    if ((mask & 0x108) == 0x108)
        return 0;
    if ((mask & 0x202) == 0x202)
        return 0;
    bool from_stand = false;
    if (w->state == state::Standing && (ctx->pressed & btn::CUp)) {
        s32 direction = dpad_dir8((u16)mask);
        if (mem_u16(A_DPAD_BUTTONS + 2 * direction) & (ctx->buttons & mask))
            from_stand = true;
    }
    if (!from_stand) {
        if (ctx->self->state != state::Running)
            return 0;
        if (!(ctx->buttons & btn::CUp))
            return 0;
        s32 direction = dpad_dir8((u16)mask);
        if (!(mem_u16(A_DPAD_BUTTONS + 2 * direction) & mask))
            return 0;
    }
    ctx->self->dir = (s16)dpad_to_side((u16)mask);
    wrestler_set_state_now(ctx->self, state::CrowdWeaponGrab);  // 0x93
    Wrestler *self = ctx->self;
    s16 dir = self->dir;
    if (dir != ring_side::Right && dir != ring_side::Left)
        return 1;
    if (mask & 0x2000)
        self->dir = (s16)(dir | 0x2000);
    if (!(ctx->self->flags5c & flags5c::RaisedPlace))
        return 1;
    ctx->self->state_counter |= 1;
    return 1;
}

}  // namespace vpw2
