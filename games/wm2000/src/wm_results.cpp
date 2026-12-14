// wm_results.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_results.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800E3D04: at match start builds the screen-space text layer and resets the banner and second text records.
// No Mercy: text_layer_build (0x800DBB88). texts_init(0) (No Mercy 1); the two record resets are inline stores here
// where No Mercy calls banner_text_init and text_layer_b_init (the same values, in a different order).
// - Node 0x801540C0 (kind 5, at the origin) attached and in the draw list; its matrix (node +156) a 480 x 240 screen
//   (guOrthoF 0..480, 0..240, -1..10 under a view from (0, 240, -1) toward (0, 240, 0), up (0, -1, 0)).
// - Its display record hidden, at -5000 / 100 (+0x24 / +0x20).
// - Both lists ended empty, then the records reset.
void text_layer_build() {
    texts_init(0);
    node_init(0x801540C0, 5, 0.0f, 0.0f, 0.0f);  // the layer's node (No Mercy's A_LIST_NODE)
    node_attach_display(0x801540C0, 0);
    draw_list_add_unique(0x801540C0);
    f32 ortho[16], view[16], view_ortho[16];
    mtx_mul4(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(view, ortho, view_ortho);  // the original writes the product straight into node +156 (0x8015415C)
    for (u32 i = 0; i < 16; i++)
        mem_wf32(0x8015415C + 4u * i, view_ortho[i]);
    u32 display_rec = mem_u32(A_TEXT_LAYER_NODE_DISP);
    mem_w8(0x801540D9, 1);  // node +0x19
    mem_w32(display_rec, mem_u32(display_rec) | 0x80);
    mem_wf32(mem_u32(A_TEXT_LAYER_NODE_DISP) + 36, -5000.0f);  // 0xC59C4000
    mem_wf32(mem_u32(A_TEXT_LAYER_NODE_DISP) + 32, 100.0f);
    for (u32 i = 0; i < 2; i++) {
        mem_w32(A_TEXT_LAYER_LISTS + 2048u * i, 0xDF000000);  // G_ENDDL
        mem_w32(A_TEXT_LAYER_LISTS + 2048u * i + 4, 0);
    }
    // The banner record (No Mercy's banner_text_init) and the second text record (text_layer_b_init), in the
    // original's store order.
    mem_w16(A_BANNER_REC + 6, 180);    // banner y
    mem_w16(0x801551A0, 0);            // s16 cleared (No Mercy's A_LAYER_1)
    mem_w16(A_BANNER_NAME, (u16)banner_name::None);    // no name
    mem_w16(A_BANNER_REC, 0xFFFF);
    mem_w16(A_BANNER_REC + 2, 1);
    mem_w16(A_BANNER_REC + 4, 240);    // banner x
    mem_w32(A_BANNER_REC + 8, 0);      // banner text
    mem_w16(0x801551B6, 1);            // second record +2
    mem_w16(0x801551B8, 240);          // x
    mem_w16(0x801551BA, 140);          // y
    mem_w16(A_TEXT_B_REC, 0xFFFF);       // the record
    mem_w32(A_TEXT_B_TEXT, 0);            // its text
    mem_w8(A_TEXT_B_BUF, 0);
    mem_w16(A_TEXT_B_SHOW, 0xFFFF);       // s16: the second record off (No Mercy's A_TEXT_B_SHOW)
    mem_w16(A_TEXT_LAYER_DRAWN, 0);            // s16: layer drawn (No Mercy's A_TEXT_LAYER_DRAWN)
}

// N64 0x800E3610: draws the name banner into *dl, once a frame.
// No Mercy: results_page_text (0x800DB6C0). What differs:
// - The text-only name is 5 (No Mercy 0x2000); the landing sound is 1040 (No Mercy 137).
// - The panel's six commands are written inline where No Mercy calls hud_quad_dl (same commands), and the shown
//   panel is y 178..206 (No Mercy 178..198), as the closing one.
// - Shown (name 0x801551B0 >= 0, not 5): on its first frame (age 0x801551B2 == 0) the panel restarts at half-width
//   0 (0x8014C7E8), then widens 24 pixels a frame; the frame it would pass 239 it is held at 239, the text record
//   0x801551A4 is shown and sfx 1040 plays. Text y 180; the panel (translucent black, x 239 - half-width ..
//   240 + half-width, y 178..206), then the text.
// - Name 5: text at y 16, shown from age 1 on, no panel.
// - Either way the age counts 0..3; at 3 the name is dropped (-1).
// - Not shown (name < 0): while the panel is open, draws it (y 178..206) and narrows it 24 pixels a frame to 0.
void results_page_text(u32 *dl) {
    u32 list_pos;
    if (mem_s16(A_BANNER_NAME) < 0) {  // no name: close the panel
        s32 half_width = mem_s16(0x8014C7E8);  // the panel's half-width (No Mercy's 0x80144818)
        if (half_width > 0) {
            u32 list_start = *dl;
            mem_w32(list_start + 0, 0xFA000000);  // G_SETPRIMCOLOR 0, 0, 0, 128
            mem_w32(list_start + 4, 128);
            mem_w32(list_start + 32, 0xF6000338 | ((u32)(half_width + 240) & 0x3FF) << 14);  // G_FILLRECT lrx half_width + 240, lry 206
            mem_w32(list_start + 36, ((u32)(239 - half_width) & 0x3FF) << 14 | 0x2C8);       // ulx 239 - half_width, uly 178
            mem_w32(list_start + 8, 0xE200001C);   // G_SETOTHERMODE_L render mode 0x00504240
            mem_w32(list_start + 12, 0x00504240);
            mem_w32(list_start + 16, 0xFCFFFFFF);  // G_SETCOMBINE G_CC_PRIMITIVE
            mem_w32(list_start + 20, 0xFFFDF6FB);
            mem_w32(list_start + 24, 0xE3000A01);  // G_SETOTHERMODE_H G_CYC_1CYCLE
            mem_w32(list_start + 28, 0);
            mem_w32(list_start + 40, 0xE7000000);  // G_RDPPIPESYNC
            mem_w32(list_start + 44, 0);
            list_pos = list_start + 48;
            *dl = list_pos;
            u32 narrowed = (u32)mem_u16(0x8014C7E8) - 24;
            mem_w16(0x8014C7E8, (u16)narrowed);
            if ((s16)narrowed < 0)
                mem_w16(0x8014C7E8, 0);
        }
        return;
    }
    s32 y;
    if (mem_s16(A_BANNER_NAME) != banner_name::TextOnly) {  // not the text-only name
        if (mem_s16(A_BANNER_AGE) == 0)  // first frame: restart the panel
            mem_w16(0x8014C7E8, 0);
        s32 half_width = mem_s16(0x8014C7E8);
        if (half_width < 239) {
            mem_w16(0x8014C7E8, (u16)(half_width + 24));
            if ((s16)(half_width + 24) >= 240) {  // fully open: hold, show the text, play the landing sound
                mem_w16(0x8014C7E8, 239);
                mem_w16(A_BANNER_REC, 0);
                host_sfx(1040);  // sfx_play (0x80015C24)
            }
        }
        y = 180;
    } else {
        y = 16;
        if (mem_s16(A_BANNER_AGE) > 0)
            mem_w16(A_BANNER_REC, 0);
    }
    mem_w16(A_BANNER_REC + 6, (u16)y);  // the text record's y (No Mercy's A_BANNER_Y)
    list_pos = *dl;
    if (mem_s16(A_BANNER_NAME) != banner_name::TextOnly) {
        u32 list_start = list_pos;
        u32 half_width = mem_u16(0x8014C7E8);
        mem_w32(list_start + 0, 0xFA000000);  // G_SETPRIMCOLOR 0, 0, 0, 128
        mem_w32(list_start + 4, 128);
        mem_w32(list_start + 40, 0xE7000000);  // G_RDPPIPESYNC
        mem_w32(list_start + 8, 0xE200001C);   // G_SETOTHERMODE_L render mode 0x00504240
        mem_w32(list_start + 12, 0x00504240);
        mem_w32(list_start + 16, 0xFCFFFFFF);  // G_SETCOMBINE G_CC_PRIMITIVE
        mem_w32(list_start + 20, 0xFFFDF6FB);
        mem_w32(list_start + 24, 0xE3000A01);  // G_SETOTHERMODE_H G_CYC_1CYCLE
        mem_w32(list_start + 28, 0);
        mem_w32(list_start + 44, 0);
        list_pos = list_start + 48;
        mem_w32(list_start + 32, 0xF6000338 | ((half_width + 240) & 0x3FF) << 14);  // G_FILLRECT lrx half_width + 240, lry 206
        mem_w32(list_start + 36, ((239 - half_width) & 0x3FF) << 14 | 0x2C8);        // ulx 239 - half_width, uly 178
    }
    if (mem_s16(A_BANNER_REC) != -1)
        hud_text_dl(&list_pos, A_BANNER_REC);
    *dl = list_pos;
    s32 age = mem_s16(A_BANNER_AGE);
    if (age < 3)
        mem_w16(A_BANNER_AGE, (u16)(age + 1));
    else
        mem_w16(A_BANNER_NAME, (u16)banner_name::None);  // the name is dropped (-1)
}

// N64 0x800E3F54: each frame:
// - Unless the layer is marked drawn (0x801552C0): builds this frame's half of the list (A_TEXT_LAYER_LISTS + 2048 x
//   buffer_index, the byte 0x8014C7EA) with the banner and, while 0x801552C2 >= 0, the second text record
//   (0x801551B4, marking the layer drawn); hides the node (display record A_TEXT_LAYER_NODE_DISP, bit 0x80) when
//   nothing was drawn, shows it otherwise; ends the list with G_ENDDL, publishes it in 0x801540D0 and flips
//   buffer_index.
// - While marked drawn it only hides the node when the HUD is hidden (match_hud_hidden, low byte).
// - Then clears 0x8003DFD0. Returns 0.
// No Mercy: results_page_draw (0x800DBD40). text_layer_b_draw is written inline here (same behaviour).
s32 results_page_draw() {
    if (mem_u16(A_TEXT_LAYER_DRAWN) == 0) {  // the layer is not marked drawn (No Mercy's A_TEXT_LAYER_DRAWN)
        u32 list_pos = A_TEXT_LAYER_LISTS + ((u32)mem_u8(0x8014C7EA) << 11);  // buffer_index (No Mercy's 0x8014481A)
        results_page_text(&list_pos);
        if (mem_s16(A_TEXT_B_SHOW) >= 0) {  // the second record is on (No Mercy's A_TEXT_B_SHOW; text_layer_b_draw)
            u32 text_pos = list_pos;
            mem_w16(A_TEXT_LAYER_DRAWN, 1);  // the layer is drawn
            hud_text_dl(&text_pos, A_TEXT_B_REC);  // the second text record (No Mercy's A_TEXT_B_REC)
            list_pos = text_pos;
        }
        if (list_pos == A_TEXT_LAYER_LISTS + ((u32)mem_u8(0x8014C7EA) << 11)) {
            u32 display_rec = mem_u32(A_TEXT_LAYER_NODE_DISP);
            mem_w32(display_rec, mem_u32(display_rec) | 0x80);  // nothing drawn: hide the node
        } else {
            u32 display_rec = mem_u32(A_TEXT_LAYER_NODE_DISP);
            mem_w32(display_rec, mem_u32(display_rec) & 0xFFFFFF7Fu);
        }
        u32 list_end = list_pos;
        u32 buffer_index = mem_u8(0x8014C7EA);
        mem_w32(list_end, 0xDF000000);  // G_ENDDL
        mem_w32(list_end + 4, 0);
        mem_w8(0x8014C7EA, (u8)(buffer_index + 1));
        mem_w32(A_TEXT_LAYER_NODE_DL, A_TEXT_LAYER_LISTS + (buffer_index << 11));  // publish this frame's list (node +0x10)
        mem_w8(0x8014C7EA, (u8)((buffer_index + 1) & 1));
    } else if ((u8)match_hud_hidden() != 0) {
        u32 display_rec = mem_u32(A_TEXT_LAYER_NODE_DISP);
        mem_w32(display_rec, mem_u32(display_rec) | 0x80);
    }
    mem_w32(0x8003DFD0, 0);  // ? main segment word, meaning unknown (No Mercy's 0x80045978)
    return 0;
}

}  // namespace wm2000
