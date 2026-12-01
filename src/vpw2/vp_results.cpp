// vp_results.cpp: see README.md. Ported by difference from src/nomercy/nm_results.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800E8AAC: builds the results layer: palette 1, node 0x801588F0 (kind 5, at the origin) attached and in the
// draw list, its matrix a 480 x 240 screen (guOrthoF 0..480, 0..240, -1..10 under a view from (0, 240, -1) toward
// (0, 240, 0), up (0, -1, 0)), its display record hidden at depth -5000 / 100 (+0x24 / +0x20), both 2048-byte lists at
// 0x801589D0 ended empty, then both text records reset in place: the banner (0x801599D4..: hidden, 1, x 240, y 180,
// no text, name -1) and the second record (0x801599E4..: hidden, 1, x 240, y 140, no text, byte 0, show -1, drawn 0).
// No Mercy: results_screen_build (0x800DBB88). No Mercy calls results_text_init and results_text_init_b; here the
// same stores are inlined (in a different order, the banner's name -1 among them); the values are the same.
void results_screen_build() {
    tex_pal_load(1);
    node_init(0x801588F0, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(0x801588F0, 0);
    draw_list_add_unique(0x801588F0);
    f32 proj[16], view[16], m[16];
    mtx_mul4(proj, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(view, proj, m);  // the original writes the product straight into the node's matrix (node + 156)
    for (u32 i = 0; i < 16; i++)
        mem_wf32(0x8015898C + 4 * i, m[i]);
    u32 disp = mem_u32(0x80158904);  // node + 0x14: the display record (bit 0x80 of its first word hides it)
    mem_w8(0x80158909, 1);           // node + 0x19
    mem_w32(disp, mem_u32(disp) | 0x80);
    mem_wf32(mem_u32(0x80158904) + 36, -5000.0f);  // 0xC59C4000
    mem_wf32(mem_u32(0x80158904) + 32, 100.0f);
    for (u32 i = 0; i < 2; i++) {
        mem_w32(0x801589D0 + 2048 * i, 0xDF000000);  // G_ENDDL
        mem_w32(0x801589D0 + 2048 * i + 4, 0);
    }
    mem_w16(0x801599DA, 180);     // banner y (No Mercy's A_BANNER_Y)
    mem_w16(0x801599D0, 0);       // No Mercy's A_LAYER_1 (meaning unknown)
    mem_w16(0x801599E0, 0xFFFF);  // banner name: none (A_BANNER_NAME)
    mem_w16(0x801599D4, 0xFFFF);  // banner record hidden (A_BANNER_REC)
    mem_w16(0x801599D6, 1);       // A_BANNER_REC_2
    mem_w16(0x801599D8, 240);     // banner x
    mem_w32(0x801599DC, 0);       // banner text: none
    mem_w16(0x801599E6, 1);       // second record: A_TEXT_B_2
    mem_w16(0x801599E8, 240);     // x
    mem_w16(0x801599EA, 140);     // y
    mem_w16(0x801599E4, 0xFFFF);  // hidden (A_TEXT_B_REC)
    mem_w32(0x801599EC, 0);       // text: none
    mem_w8(0x801599F0, 0);        // A_TEXT_B_C
    mem_w16(0x80159AF2, 0xFFFF);  // A_TEXT_B_SHOW: off
    mem_w16(0x80159AF0, 0);       // A_LAYER_DRAWN
}

// N64 0x800E8690: draws the name banner into *dl, once a frame. Shown (name 0x801599E0 >= 0, not 5): on its first
// frame (age 0x801599E2 == 0) the panel restarts at half-width 0, then widens 24 pixels a frame; the frame it would
// pass 239 it is held at 239, the text record 0x801599D4 is shown and sfx 1037 plays. Text y 180; the panel
// (translucent black, x 239-s .. 240+s, y 178..198) is drawn inline, then the text. Name 5: text at y 16, shown from
// age 1 on, no panel. Either way the age counts 0..3; at 3 the name is dropped (-1). Not shown (name < 0): while the
// panel is open, draws it (y 178..206) and narrows it 24 pixels a frame to 0.
// No Mercy: results_page_text (0x800DB6C0). The text-only name is 5 (No Mercy 0x2000); the landing sound is 1037
// (No Mercy 137); the panel's six commands are written inline where No Mercy calls hud_quad_dl (same commands).
void results_page_text(u32 *dl) {
    u32 gfx;
    if (mem_s16(0x801599E0) < 0) {  // no name: close the panel
        s32 s = mem_s16(0x80151798);  // the panel's half-width (No Mercy's 0x80144818)
        if (s > 0) {
            u32 g = *dl;
            gfx = g;
            mem_w32(g + 0, 0xFA000000);  // G_SETPRIMCOLOR 0, 0, 0, 128
            mem_w32(g + 4, 128);
            mem_w32(g + 32, 0xF6000338 | ((u32)(s + 240) & 0x3FF) << 14);     // G_FILLRECT lrx s + 240, lry 206
            mem_w32(g + 36, ((u32)(239 - s) & 0x3FF) << 14 | 0x2C8);          // ulx 239 - s, uly 178
            mem_w32(g + 8, 0xE200001C);   // G_SETOTHERMODE_L render mode 0x00504240
            mem_w32(g + 12, 0x00504240);
            mem_w32(g + 16, 0xFCFFFFFF);  // G_SETCOMBINE G_CC_PRIMITIVE
            mem_w32(g + 20, 0xFFFDF6FB);
            mem_w32(g + 24, 0xE3000A01);  // G_SETOTHERMODE_H G_CYC_1CYCLE
            mem_w32(g + 28, 0);
            mem_w32(g + 40, 0xE7000000);  // G_RDPPIPESYNC
            mem_w32(g + 44, 0);
            gfx = g + 48;
            *dl = gfx;
            u32 n = (u32)mem_u16(0x80151798) - 24;
            mem_w16(0x80151798, (u16)n);
            if ((s16)n < 0)
                mem_w16(0x80151798, 0);
        }
        return;
    }
    s32 y;
    if (mem_s16(0x801599E0) != 5) {
        if (mem_s16(0x801599E2) == 0)  // first frame: restart the panel
            mem_w16(0x80151798, 0);
        s32 s = mem_s16(0x80151798);
        if (s < 239) {
            mem_w16(0x80151798, (u16)(s + 24));
            if ((s16)(s + 24) >= 240) {  // fully open: hold, show the text, play the landing sound
                mem_w16(0x80151798, 239);
                mem_w16(0x801599D4, 0);
                host_sfx(1037);  // sfx_play (0x80015DC0)
            }
        }
        y = 180;
    } else {
        y = 16;
        if (mem_s16(0x801599E2) > 0)
            mem_w16(0x801599D4, 0);
    }
    mem_w16(0x801599DA, (u16)y);  // the text record's y
    gfx = *dl;
    if (mem_s16(0x801599E0) != 5) {
        u32 g = gfx;
        u32 s = mem_u16(0x80151798);
        mem_w32(g + 0, 0xFA000000);  // G_SETPRIMCOLOR 0, 0, 0, 128
        mem_w32(g + 4, 128);
        mem_w32(g + 40, 0xE7000000);  // G_RDPPIPESYNC
        gfx = g + 48;
        mem_w32(g + 8, 0xE200001C);   // G_SETOTHERMODE_L render mode 0x00504240
        mem_w32(g + 12, 0x00504240);
        mem_w32(g + 16, 0xFCFFFFFF);  // G_SETCOMBINE G_CC_PRIMITIVE
        mem_w32(g + 20, 0xFFFDF6FB);
        mem_w32(g + 24, 0xE3000A01);  // G_SETOTHERMODE_H G_CYC_1CYCLE
        mem_w32(g + 28, 0);
        mem_w32(g + 44, 0);
        mem_w32(g + 32, 0xF6000318 | ((s + 240) & 0x3FF) << 14);  // G_FILLRECT lrx s + 240, lry 198
        mem_w32(g + 36, ((239 - s) & 0x3FF) << 14 | 0x2C8);        // ulx 239 - s, uly 178
    }
    if (mem_s16(0x801599D4) != -1)
        hud_text_dl(&gfx, 0x801599D4);
    *dl = gfx;
    s32 age = mem_s16(0x801599E2);
    if (age < 3)
        mem_w16(0x801599E2, (u16)(age + 1));
    else
        mem_w16(0x801599E0, 0xFFFF);  // the name is dropped
}

// N64 0x800E8CFC: each frame, unless the layer is marked drawn (0x80159AF0): builds this frame's half of the list
// (0x801589D0 + 2048 * buf, buf 0x8015179A) with the banner and, while 0x80159AF2 >= 0, the second text record
// (marking the layer drawn); hides the node (display record 0x80158904, bit 0x80) when nothing was drawn, shows it
// otherwise; ends the list with G_ENDDL, publishes it in 0x80158900 and flips buf. While marked drawn it only hides the
// node when the HUD is hidden. Then clears 0x8003EFB0. Returns 0.
// No Mercy: results_page_draw (0x800DBD40). results_text_draw is written inline here (same behaviour).
s32 results_page_draw() {
    if (mem_u16(0x80159AF0) == 0) {
        u32 gfx = 0x801589D0 + ((u32)mem_u8(0x8015179A) << 11);
        results_page_text(&gfx);
        if (mem_s16(0x80159AF2) >= 0) {  // the second record is on (No Mercy's results_text_draw)
            u32 g = gfx;
            mem_w16(0x80159AF0, 1);  // the layer is drawn
            hud_text_dl(&g, 0x801599E4);
            gfx = g;
        }
        if (gfx == 0x801589D0 + ((u32)mem_u8(0x8015179A) << 11)) {
            u32 disp = mem_u32(0x80158904);
            mem_w32(disp, mem_u32(disp) | 0x80);  // nothing drawn: hide the node
        } else {
            u32 disp = mem_u32(0x80158904);
            mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
        }
        u32 p = gfx;
        u32 buf = mem_u8(0x8015179A);
        mem_w32(p, 0xDF000000);  // G_ENDDL
        mem_w32(p + 4, 0);
        mem_w8(0x8015179A, (u8)(buf + 1));
        mem_w32(0x80158900, 0x801589D0 + (buf << 11));  // publish this frame's list
        mem_w8(0x8015179A, (u8)((buf + 1) & 1));
    } else if (match_hud_hidden()) {
        u32 disp = mem_u32(0x80158904);
        mem_w32(disp, mem_u32(disp) | 0x80);
    }
    mem_w32(0x8003EFB0, 0);  // ? main segment word, meaning unknown (No Mercy's 0x80045978)
    return 0;
}

}  // namespace vpw2
