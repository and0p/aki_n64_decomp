// The in-match pause menu: its screen node and triple-buffered display list, the slide-in backdrop, the menu sprites
// (archive files 1221-1261) and the D-pad / A handling. Static port from the ASM and IDA drafts, not yet run against a
// recording; nothing calls it yet. The display-list words are written to the same N64 addresses the original uses.
#include "nm_pause.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_hands_sfx.h"
#include "nm_main_music.h"

namespace nm {

namespace {

enum : u32 {
    A_PAUSE_NODE = 0x80151F00,      // the menu's screen node (node_init kind 5)
    A_PAUSE_NODE_DL = 0x80151F10,   // node + 16: the display list it draws (this frame's buffer)
    A_PAUSE_NODE_OBJ = 0x80151F14,  // node + 20: its draw-list entry (node_attach_display); word +0 bit 0x80 hides it
    A_PAUSE_NODE_19 = 0x80151F19,   // node + 25: set to 1
    A_PAUSE_NODE_MTX = 0x80151F9C,  // node + 156: its matrix (view x ortho)
    A_PAUSE_DLS = 0x80151FDC,       // u32[3]: the three 4096-byte display-list buffers
    A_PAUSE_CONFIRM = 0x80151FE8,   // s16: 0 the main menu, 1 / 2 the confirm box with the cursor on 1250 / 1251
    A_PAUSE_CURSOR = 0x80151FEA,    // s16: the main menu's row (0-5)
    A_PAUSE_ROW_OFF = 0x80151FEC,   // s8[6]: -1 marks a row the cursor skips (drawn with the grey palette 1222)
    A_PAUSE_PRESENT = 0x80151FF2,   // s16: how many of the first A_PAUSE_SLOTS words at 0x800A6028 are nonzero
    A_PAUSE_SLOTS = 0x80151FF4,     // s16: a slot count by match kind (see pause_menu)
    A_PAUSE_PLAYER = 0x80151FF6,    // s16: the pad that paused (0-3), picks sprite 1228 + n and palette 1223 + n
    A_PAUSE_CAMERA = 0x80151FF8,    // s16: the camera mode row's value (camera_mode_set)
    A_PAUSE_SPRITES = 0x80150CEC,   // u32[]: indexed by file id; files 1221-1261 are the 41 words at 0x80152000
    A_PAUSE_FILES = 0x80152000,     // u32[41]: archive files 1221-1261 as loaded (file 1221 the normal palette)
    A_PAUSE_CURSOR_IMG = 0x8015202C,  // file 1232: the cursor sprite
    A_PAUSE_ITEM_X = 0x80143CE6,    // u16[] by file id (ids 1221-1258 at 0x80144670): sprite x
    A_PAUSE_ITEM_Y = 0x80143D32,    // u16[] by file id (ids 1221-1258 at 0x801446BC): sprite y
    A_PAUSE_ROW_TEXT = 0x80144708,  // s16[6]: the footer text per row (1245, 1245, 1245, 1246, 1246, 1246)
    A_PAUSE_ROW_ITEM = 0x80144714,  // s16[6]: the item the cursor sits by per row (1233, 1236, 1234, 1240, 1238, 1242)
    A_PAUSE_SLIDE = 0x80144720,     // s8[7]: backdrop opening by step (0, 15, 30, 40, 47, 49, 50)
    A_PAUSE_SLIDE_STEP = 0x80144727,  // s8: the step (0-6)
    A_PAUSE_SLOTS_BY_KIND = 0x80144728,  // u8[] by 0x800A8440 (2, 4, 3, 3, 2, 2, 2, 2, 4, ...)
    A_PAUSE_DL_INDEX = 0x80144731,  // s8: which of the three buffers is written this frame (0-2)
    A_PAUSE_SLIDE_OUT = 0x80144732, // s8: nonzero (1 in the image): closing slides the backdrop out
    A_PAUSE_MUTE_WAIT = 0x80144733, // s8: frames of sfx_stop_all left before the pause sound (3 in the image)
    A_MATCH_KIND = 0x800A8440,      // s32: indexes A_PAUSE_SLOTS_BY_KIND
    A_SLOT_WORDS = 0x800A6028,      // u32[]: a per-slot word counted into A_PAUSE_PRESENT
    A_OPT_ROW3 = 0x800A9469,        // u8: toggled by row 3 (sprite 1239 when set, 1240 when clear)
    A_OPT_ROW5 = 0x800A946A,        // u8: toggled by row 5 (1241 when set, 1242 when clear)
    A_OPT_CAMERA = 0x800A946B,      // u8: the camera mode the menu starts from
    A_8968 = 0x800A8968,            // s16: rows 4 and 5 are open only while it is below 10 (see pause_rows45_open)
    A_RESULT_CAUSE = 0x800A10EC,    // u32: the last fall's cause word
};

// The menu's sound: sfx_play, then audio_sfx_start on the handle it returns with 0 (ids 1029 confirm, 1030 move,
// 1036 the pause sound, as the sites use them).
void pause_sfx(s32 id) { audio_sfx_start(sfx_play(id), 0); }

// Rows 4 (camera) and 5 are open in a two-side match (0x1000: singles or fixed-partner team play) without cage
// (0x10000) or guest referee (0x80000), while 0x800A8968 is below 10.
bool pause_rows45_open() { return (g_match_type & 0x91000) == 0x1000 && mem_s16(A_8968) < 10; }

}  // namespace

// N64 0x800DA310: appends the menu's backdrop at *dl and steps its slide. The step (0x80144727, 0-6) picks the opening
// `off` from 0x80144720 (0, 15, 30, 40, 47, 49, 50): translucent black (prim colour 0x00000080) G_FILLRECTs, a panel
// x 155-325 that opens from y 115-125 to 115 - off .. 125 + off (as four quarters), a bar y 41-58 that is 4 x off
// wide and a bar y 183-200 6 x off wide, both centred on x 240. `opening` 1 steps the slide up, anything else down;
// returns 1 when it was already fully open (clamped at 6) or fully closed (clamped at 0).
s32 pause_menu_draw(u32 *dl, s16 opening) {
    s32 done = 0;
    u32 p = *dl;
    s32 off = mem_s8(A_PAUSE_SLIDE + (u32)(s32)mem_s8(A_PAUSE_SLIDE_STEP));
    mem_w32(p + 0, 0xFA000000);  // G_SETPRIMCOLOR
    mem_w32(p + 4, 0x00000080);  // black, alpha 128
    mem_w32(p + 8, 0xE200001C);  // G_SETOTHERMODE_L (render mode)
    mem_w32(p + 12, 0x00504240);
    mem_w32(p + 16, 0xFCFFFFFF);  // G_SETCOMBINE: primitive colour
    mem_w32(p + 20, 0xFFFDF6FB);
    mem_w32(p + 24, 0xE3000A01);  // G_SETOTHERMODE_H cycle type: 1-cycle
    mem_w32(p + 28, 0);
    // G_FILLRECT: w0 = lrx << 14 | lry << 2 (10.2), w1 = ulx, uly.
    mem_w32(p + 32, 0xF63C01E0);  // (155, 115 - off) - (240, 120)
    mem_w32(p + 36, (((u32)(115 - off) & 0x3FF) << 2) | 0x0026C000);
    mem_w32(p + 40, 0xF65141E0);  // (240, 115 - off) - (325, 120)
    mem_w32(p + 44, (((u32)(115 - off) & 0x3FF) << 2) | 0x003C0000);
    mem_w32(p + 48, (((u32)(off + 125) & 0x3FF) << 2) | 0xF63C0000);  // (155, 120) - (240, 125 + off)
    mem_w32(p + 52, 0x0026C1E0);
    mem_w32(p + 56, (((u32)(off + 125) & 0x3FF) << 2) | 0xF6514000);  // (240, 120) - (325, 125 + off)
    mem_w32(p + 60, 0x003C01E0);
    mem_w32(p + 64, (((u32)(off * 3 + 240) & 0x3FF) << 14) | 0xF6000320);  // (240 - 3 off, 183) - (240 + 3 off, 200)
    mem_w32(p + 68, (((u32)(240 - off * 3) & 0x3FF) << 14) | 0x2DC);
    mem_w32(p + 72, (((u32)(off * 2 + 240) & 0x3FF) << 14) | 0xF60000E8);  // (240 - 2 off, 41) - (240 + 2 off, 58)
    mem_w32(p + 76, (((u32)(240 - off * 2) & 0x3FF) << 14) | 0xA4);
    mem_w32(p + 80, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(p + 84, 0);
    mem_w32(p + 88, 0xE200001C);  // G_SETOTHERMODE_L (render mode)
    mem_w32(p + 92, 0x0F0A7008);
    *dl = p + 96;
    if (opening == 1) {
        u8 step = (u8)(mem_u8(A_PAUSE_SLIDE_STEP) + 1);
        mem_w8(A_PAUSE_SLIDE_STEP, step);
        if ((s8)step < 7)
            return done;
        mem_w8(A_PAUSE_SLIDE_STEP, 6);
        done = 1;
    } else {
        u8 step = (u8)(mem_u8(A_PAUSE_SLIDE_STEP) - 1);
        mem_w8(A_PAUSE_SLIDE_STEP, step);
        if ((s8)step >= 0)
            return done;
        mem_w8(A_PAUSE_SLIDE_STEP, 0);
        done = 1;
    }
    return done;
}

// N64 0x800DA630: appends menu sprite `image` (an archive file id, 1221-1261) with the palette file `palette` (1221
// normal, 1222 grey for a closed row, 1223 + n for player n's label) at its place from the per-id tables 0x80143CE6 (x)
// and 0x80143D32 (y).
void pause_menu_item(u32 *dl, s16 image, s16 palette) {
    f32 y = (f32)(s32)mem_u16(A_PAUSE_ITEM_Y + 2u * (u32)(s32)image);
    f32 x = (f32)(s32)mem_u16(A_PAUSE_ITEM_X + 2u * (u32)(s32)image);
    dl_sprite(dl, mem_u32(A_PAUSE_SPRITES + 4u * (u32)(s32)image), mem_u32(A_PAUSE_SPRITES + 4u * (u32)(s32)palette),
              x, y);
}

// N64 0x800DA6B4: appends the cursor (file 1232, palette 1221) 16 pixels left of item `at`'s place.
void pause_menu_item_b(u32 *dl, s16 at) {
    s32 x = (s32)mem_u16(A_PAUSE_ITEM_X + 2u * (u32)(s32)at) - 16;
    f32 y = (f32)(s32)mem_u16(A_PAUSE_ITEM_Y + 2u * (u32)(s32)at);
    dl_sprite(dl, mem_u32(A_PAUSE_CURSOR_IMG), mem_u32(A_PAUSE_FILES), (f32)x, y);
}

// N64 0x800DA720: appends the menu's sprites when `draw` is 1 (returns 1 either way). Main menu (0x80151FE8 0): row 0
// 1233; row 1 1236 and row 2 1234 (grey when g_match_type 0x400000 / 0x800000); row 3 1239 / 1240 by 0x800A9469;
// row 4 1237 / 1238 by the camera row 0x80151FF8 and row 5 1241 / 1242 by 0x800A946A (both grey 1237 / 1241 unless
// pause_rows45_open); the row's footer text (0x80144708) and the cursor by the row's item (0x80144714). Confirm box
// (0x80151FE8 1 / 2): 1250, 1251, 1248 for row 1 or 1249 otherwise, the cursor by 1250 or 1251, footer 1245. Then
// always 1255 / 1257 / 1253 (palettes 1254 / 1256 / 1252), 1243, 1244, and the pausing player's label 1227 and
// 1228 + n in palette 1223 + n.
s32 pause_menu_panel(u32 *dl, s16 draw) {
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
    if (mem_s16(A_PAUSE_CONFIRM) == 0) {
        pause_menu_item(dl, 1233, 1221);
        pause_menu_item(dl, 1236, (g_match_type & 0x400000) ? 1222 : 1221);
        pause_menu_item(dl, 1234, (g_match_type & 0x800000) ? 1222 : 1221);
        pause_menu_item(dl, mem_u8(A_OPT_ROW3) ? 1239 : 1240, 1221);
        if (pause_rows45_open())
            pause_menu_item(dl, mem_s16(A_PAUSE_CAMERA) ? 1237 : 1238, 1221);
        else
            pause_menu_item(dl, 1237, 1222);
        if (pause_rows45_open())
            pause_menu_item(dl, mem_u8(A_OPT_ROW5) ? 1241 : 1242, 1221);
        else
            pause_menu_item(dl, 1241, 1222);
        pause_menu_item(dl, mem_s16(A_PAUSE_ROW_TEXT + 2u * (u32)(s32)mem_s16(A_PAUSE_CURSOR)), 1221);
        pause_menu_item_b(dl, mem_s16(A_PAUSE_ROW_ITEM + 2u * (u32)(s32)mem_s16(A_PAUSE_CURSOR)));
    } else {
        pause_menu_item(dl, 1250, 1221);
        pause_menu_item(dl, 1251, 1221);
        pause_menu_item(dl, mem_s16(A_PAUSE_CURSOR) == 1 ? 1248 : 1249, 1221);
        pause_menu_item_b(dl, mem_s16(A_PAUSE_CONFIRM) == 1 ? 1250 : 1251);
        pause_menu_item(dl, 1245, 1221);
    }
    pause_menu_item(dl, 1255, 1254);
    pause_menu_item(dl, 1257, 1256);
    pause_menu_item(dl, 1253, 1252);
    pause_menu_item(dl, 1243, 1221);
    pause_menu_item(dl, 1244, 1221);
    pause_menu_item(dl, 1227, (s16)(mem_u16(A_PAUSE_PLAYER) + 1223));
    u16 player = mem_u16(A_PAUSE_PLAYER);
    pause_menu_item(dl, (s16)(player + 1228), (s16)(player + 1223));
    p = *dl;
    mem_w32(p + 0, 0xE3000C00);  // G_SETOTHERMODE_H texture perspective: on
    mem_w32(p + 4, 0x00080000);
    mem_w32(p + 8, 0xE3001201);  // G_SETOTHERMODE_H texture filter: bilinear
    mem_w32(p + 12, 0x00002000);
    *dl = p + 16;
    return 1;
}

// N64 0x800DAAE4: sets the menu up. The screen node 0x80151F00 (kind 5, attached to layer 0 and the draw list) gets
// view x ortho: guLookAtF eye (0, 240, -1) at (0, 240, 0) up (0, -1, 0) times guOrthoF 0-480 x 0-240, near -1, far 10;
// its entry is hidden (bit 0x80) with +0x24 -5000 and +0x20 100. Allocates the three 4096-byte display lists (each
// starts G_ENDDL) and loads archive files 1221-1261 into 0x80152000. Rows: all open, then 0x80151FF4 = a count from
// 0x80144728 by 0x800A8440, 4 for elimination / tag (0x6000), else 3 for 0x28000, 2 for 0x11000, + 1 with a guest
// referee (0x80000); 0x80151FF2 = how many of the first that many words at 0x800A6028 are nonzero. Row 1 closes with
// g_match_type 0x400000, row 2 with 0x800000. The camera starts from 0x800A946B; unless pause_rows45_open, row 4
// closes and the camera row is forced to 1, and row 5 closes.
void pause_menu() {
    node_init(A_PAUSE_NODE, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(A_PAUSE_NODE, 0);
    draw_list_add_unique(A_PAUSE_NODE);
    f32 ortho[16], view[16], m[16];
    mtx_mul4(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(view, ortho, m);  // the original writes the product straight into the node's matrix
    for (u32 i = 0; i < 16; i++)
        mem_wf32(A_PAUSE_NODE_MTX + 4u * i, m[i]);
    u32 obj = mem_u32(A_PAUSE_NODE_OBJ);
    mem_w8(A_PAUSE_NODE_19, 1);
    mem_w32(obj, mem_u32(obj) | 0x80);
    mem_wf32(mem_u32(A_PAUSE_NODE_OBJ) + 0x24, -5000.0f);  // 0xC59C4000
    mem_wf32(mem_u32(A_PAUSE_NODE_OBJ) + 0x20, 100.0f);
    for (u32 i = 0; i < 3; i++) {
        u32 buf = heap_alloc(4096);
        mem_w32(A_PAUSE_DLS + 4u * i, buf);
        mem_w32(buf, 0xDF000000);  // G_ENDDL
        mem_w32(buf + 4, 0);
    }
    for (u32 i = 0; i < 41; i++) {
        u32 info[4], info2[4];
        u16 id = (u16)(i + 1221);
        file_lookup(info, id);
        u32 buf = heap_alloc(info[2]);
        mem_w32(A_PAUSE_FILES + 4u * i, buf);
        file_read(info2, id, buf);
    }
    for (u32 i = 0; i < 6; i++)
        mem_w8(A_PAUSE_ROW_OFF + i, 0);
    mem_w16(A_PAUSE_SLOTS, mem_u8(A_PAUSE_SLOTS_BY_KIND + (u32)mem_s32(A_MATCH_KIND)));
    if (g_match_type & 0x6000) {
        mem_w16(A_PAUSE_SLOTS, 4);
    } else {
        if (g_match_type & 0x28000)
            mem_w16(A_PAUSE_SLOTS, 3);
        else if (g_match_type & 0x11000)
            mem_w16(A_PAUSE_SLOTS, 2);
        if (g_match_type & 0x80000)
            mem_w16(A_PAUSE_SLOTS, (u16)(mem_u16(A_PAUSE_SLOTS) + 1));
    }
    s32 n = mem_s16(A_PAUSE_SLOTS);
    mem_w16(A_PAUSE_PRESENT, 0);
    if (n != 0) {
        for (u32 i = 0; i < (u32)n; i++)  // unsigned compare (sltu)
            if (mem_u32(A_SLOT_WORDS + 4u * i) != 0)
                mem_w16(A_PAUSE_PRESENT, (u16)(mem_u16(A_PAUSE_PRESENT) + 1));
    }
    if (g_match_type & 0x400000)
        mem_w8(A_PAUSE_ROW_OFF + 1, 0xFF);
    if (g_match_type & 0x800000)
        mem_w8(A_PAUSE_ROW_OFF + 2, 0xFF);
    camera_mode_set((s16)mem_u8(A_OPT_CAMERA));
    mem_w16(A_PAUSE_CAMERA, (u16)camera_mode_get());
    if (!pause_rows45_open()) {
        mem_w8(A_PAUSE_ROW_OFF + 4, 0xFF);
        mem_w16(A_PAUSE_CAMERA, 1);
    }
    camera_mode_set(mem_s16(A_PAUSE_CAMERA));
    if (!pause_rows45_open())
        mem_w8(A_PAUSE_ROW_OFF + 5, 0xFF);
}

// N64 0x800DAE9C: frees the menu: clears the node's display list, then frees and clears the three display-list
// buffers and the 41 loaded files.
void pause_menu_free() {
    mem_w32(A_PAUSE_NODE_DL, 0);
    for (u32 i = 0; i < 3; i++) {
        heap_free(mem_u32(A_PAUSE_DLS + 4u * i));
        mem_w32(A_PAUSE_DLS + 4u * i, 0);
    }
    for (u32 i = 0; i < 41; i++) {
        heap_free(mem_u32(A_PAUSE_FILES + 4u * i));
        mem_w32(A_PAUSE_FILES + 4u * i, 0);
    }
}

// N64 0x800DAF18: runs the menu for a frame and returns what was chosen. `player` is the pausing pad + 1, or 0 when
// nobody holds the menu (closing). Writes this frame's display list into buffer 0x80144731 (cycling 0-2) and hands it
// to the node.
//   player != 0: the backdrop slides open (pause_menu_draw 1); until it is fully open the cursor stays at row 0 of the
//   main menu. Then, main menu: D-up (0x800) / D-down (0x400) move the cursor round rows 0-5, skipping closed rows
//   (sound 1030); A (0x8000): row 0 returns 2 (resume), rows 1 / 2 open the confirm box on 1251, row 3 toggles
//   0x800A9469, row 4 toggles the camera row and sets the camera mode, row 5 toggles 0x800A946A (sound 1029).
//   Confirm box: D-up / D-down swap 1 / 2 (sound 1030); A on 1 returns row + 2 (3 or 4) after match_abort_draw and
//   clearing the cause word 0x800A10EC (5 without them for row 1 with g_match_type 0x400000) and restores the music
//   volume; A on 2 goes back to the main menu (sound 1029 either way). Then the sprites (pause_menu_panel).
//   player == 0: the backdrop slides shut when 0x80144732 is set (still opens otherwise).
// Shown: the node is unhidden; for the first 4 frames sfx_stop_all, then the pause sound 1036, then the music held at
// volume 0 each frame; returns 1 if nothing else. Fully shut: the node is hidden; the first such frame restores the
// music volume and rearms the 4-frame wait; returns 0.
s16 pause_menu_update(s32 player) {
    s32 result = 0;  // s1
    s32 shut = 0;    // s3
    u32 dl = mem_u32(A_PAUSE_DLS + 4u * (u32)(s32)mem_s8(A_PAUSE_DL_INDEX));
    s16 pl = (s16)player;
    if (pl != 0) {
        mem_w16(A_PAUSE_PLAYER, (u16)(player - 1));
        if ((s16)pause_menu_draw(&dl, 1) == 0) {
            mem_w16(A_PAUSE_CONFIRM, 0);
            mem_w16(A_PAUSE_CURSOR, 0);
        } else {
            s16 confirm = mem_s16(A_PAUSE_CONFIRM);
            if (confirm == 0) {
                if (g_pads[pl - 1].pressed & 0x800) {
                    do {
                        u16 c = (u16)(mem_u16(A_PAUSE_CURSOR) - 1);
                        mem_w16(A_PAUSE_CURSOR, c);
                        if ((s16)c < 0)
                            mem_w16(A_PAUSE_CURSOR, 5);
                    } while (mem_s8(A_PAUSE_ROW_OFF + (u32)(s32)mem_s16(A_PAUSE_CURSOR)) < 0);
                    pause_sfx(1030);
                }
                if (g_pads[pl - 1].pressed & 0x400) {
                    do {
                        u16 c = (u16)(mem_u16(A_PAUSE_CURSOR) + 1);
                        mem_w16(A_PAUSE_CURSOR, c);
                        if ((s16)c >= 6)
                            mem_w16(A_PAUSE_CURSOR, 0);
                    } while (mem_s8(A_PAUSE_ROW_OFF + (u32)(s32)mem_s16(A_PAUSE_CURSOR)) < 0);
                    pause_sfx(1030);
                }
                if (g_pads[pl - 1].pressed & 0x8000) {
                    s16 row = mem_s16(A_PAUSE_CURSOR);
                    if (row == 3) {
                        mem_w8(A_OPT_ROW3, mem_u8(A_OPT_ROW3) ^ 1);
                    } else if (row < 4) {
                        if (row == 0)
                            result = 2;
                        else
                            mem_w16(A_PAUSE_CONFIRM, 2);  // rows 1, 2 (and a negative cursor)
                    } else if (row == 4) {
                        u16 cam = mem_u16(A_PAUSE_CAMERA) ^ 1;
                        mem_w16(A_PAUSE_CAMERA, cam);
                        camera_mode_set((s16)cam);
                    } else if (row == 5) {
                        mem_w8(A_OPT_ROW5, mem_u8(A_OPT_ROW5) ^ 1);
                    } else {
                        mem_w16(A_PAUSE_CONFIRM, 2);  // a cursor past 5
                    }
                    pause_sfx(1029);
                }
            } else {
                if (g_pads[pl - 1].pressed & 0xC00) {
                    mem_w16(A_PAUSE_CONFIRM, (u16)((((s32)confirm - 1) ^ 1) + 1));
                    pause_sfx(1030);
                }
                if (g_pads[pl - 1].pressed & 0x8000) {
                    if (mem_s16(A_PAUSE_CONFIRM) == 1) {
                        if (mem_s16(A_PAUSE_CURSOR) == 1 && (g_match_type & 0x400000)) {
                            result = 5;
                        } else {
                            result = (s32)mem_u16(A_PAUSE_CURSOR) + 2;
                            match_abort_draw();
                            mem_w32(A_RESULT_CAUSE, 0);
                        }
                        music_volume_set(music_track_current());
                    } else {
                        mem_w16(A_PAUSE_CONFIRM, 0);
                    }
                    pause_sfx(1029);
                }
            }
            pause_menu_panel(&dl, 1);
        }
    } else if (mem_s8(A_PAUSE_SLIDE_OUT) != 0) {
        shut = pause_menu_draw(&dl, 0);
    } else {
        pause_menu_draw(&dl, 1);
    }
    // End the list and hand it to the node; the next frame writes the next buffer.
    u8 idx = mem_u8(A_PAUSE_DL_INDEX);
    mem_w32(dl, 0xDF000000);  // G_ENDDL
    mem_w32(dl + 4, 0);
    u32 buf = mem_u32(A_PAUSE_DLS + 4u * (u32)(s32)(s8)idx);
    dl += 8;
    s32 next = (s8)(u8)(idx + 1);
    mem_w8(A_PAUSE_DL_INDEX, (u8)(idx + 1));
    mem_w32(A_PAUSE_NODE_DL, buf);
    mem_w8(A_PAUSE_DL_INDEX, (u8)(next - 3 * (next / 3)));
    if ((s16)shut != 0) {
        if (!(mem_u32(mem_u32(A_PAUSE_NODE_OBJ)) & 0x80)) {
            music_volume_set(music_track_current());
            mem_w8(A_PAUSE_MUTE_WAIT, 3);
        }
        u32 obj = mem_u32(A_PAUSE_NODE_OBJ);
        mem_w32(obj, mem_u32(obj) | 0x80);
        return (s16)result;
    }
    if (mem_s8(A_PAUSE_MUTE_WAIT) >= 0) {
        sfx_stop_all(0);
        u8 wait = (u8)(mem_u8(A_PAUSE_MUTE_WAIT) - 1);
        mem_w8(A_PAUSE_MUTE_WAIT, wait);
        if ((s8)wait < 0)
            pause_sfx(1036);
    } else {
        music_volume_set(0);
    }
    u32 obj = mem_u32(A_PAUSE_NODE_OBJ);
    mem_w32(obj, mem_u32(obj) & ~0x80u);
    if ((s16)result == 0)
        result = 1;
    return (s16)result;
}

}  // namespace nm
