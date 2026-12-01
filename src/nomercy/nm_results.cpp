// The match's screen-space text layer: the name banner a run-in ally shows (banner_text_set, nm_hud.cpp), a second text
// record, and the 2 KB double-buffered display list they are drawn into each frame. The "results" names come from the
// symbol file; the code itself is the banner layer. Static port from the ASM, not yet run against a recording.
#include "nm_results.h"
#include "nm_strings.h"
#include "nm_libultra.h"
#include "nm_main_attires.h"
#include "nm_main_boot.h"

namespace nm {

namespace {

enum : u32 {
    A_BANNER_SLIDE = 0x80144818,  // s16: the banner panel's half-width, 0..239, 24 pixels a frame
    A_LIST_BUF = 0x8014481A,      // u8: which half of the display list is built this frame (0 / 1)
    A_LIST_NODE = 0x801520B0,     // the layer's node (node_init kind 5); +0x14 its display record, +0x9C its matrix
    A_LIST_NODE_DISP = 0x801520C4,  // u32: node +0x14, the display record (bit 0x80 of its first word hides it)
    A_LIST_NODE_19 = 0x801520C9,  // u8: node +0x19
    A_LIST_NODE_MTX = 0x8015214C, // f32[16]: node +0x9C, view * projection
    A_LIST_CUR = 0x801520C0,      // u32: the list built last frame (cleared by match_texts_free)
    A_LISTS = 0x80152190,         // two 2048-byte display lists
    A_LAYER_1 = 0x80153190,       // s16: cleared by results_screen_build (meaning unknown)
    // Banner text record (hud_text_dl's layout):
    A_BANNER_REC = 0x80153194,    // s16: -1 hidden, 0 drawn
    A_BANNER_REC_2 = 0x80153196,  // s16: 1
    A_BANNER_X = 0x80153198,      // s16: 240 (screen centre)
    A_BANNER_Y = 0x8015319A,      // s16: 180, or 16 for name 0x2000
    A_BANNER_TEXT = 0x8015319C,   // u32: the text made by text_create (banner_text_set)
    A_BANNER_NAME = 0x801531A0,   // s16: the name shown, -1 none; 0x2000 draws only the text, high on screen
    A_BANNER_AGE = 0x801531A2,    // s16: frames since banner_text_set last asked for it (0..3)
    // Second text record:
    A_TEXT_B_REC = 0x801531A4,    // s16: -1 hidden
    A_TEXT_B_2 = 0x801531A6,      // s16: 1
    A_TEXT_B_X = 0x801531A8,      // s16: 240
    A_TEXT_B_Y = 0x801531AA,      // s16: 140
    A_TEXT_B_TEXT = 0x801531AC,   // u32: its text
    A_TEXT_B_C = 0x801531B0,      // u8: 0
    A_LAYER_DRAWN = 0x801532B0,   // s16: set by results_text_draw; while set results_page_draw stops building the list
    A_TEXT_B_SHOW = 0x801532B2,   // s16: -1 off; >= 0 results_text_draw draws the second record
    A_45978 = 0x80045978,         // u32 (main segment): cleared by results_page_draw (meaning unknown)
    A_SLOT_NAME_BANK = 0x800A8958,  // u32[]: a slot's name bank for string_get
};

const u32 kGfxEndDl = 0xDF000000;  // G_ENDDL

}  // namespace

// N64 0x800DB654: resets the banner: no name (0x801531A0 = -1), record hidden, drawn at (240, 180), no text.
void results_text_init() {
    mem_w16(A_BANNER_NAME, 0xFFFF);
    mem_w16(A_BANNER_REC, 0xFFFF);
    mem_w16(A_BANNER_REC_2, 1);
    mem_w16(A_BANNER_X, 240);
    mem_w16(A_BANNER_Y, 180);
    mem_w32(A_BANNER_TEXT, 0);
}

// N64 0x800DB698: releases the banner's text (0x8015319C) if there is one; the pointer is left as it is.
void results_text_free() {
    u32 text = mem_u32(A_BANNER_TEXT);
    if (text)
        host_text_release(text);  // text_release (0x8000A1BC, main segment)
}

// N64 0x800DB6C0: draws the name banner into *dl, once a frame.
// Shown (name >= 0, not 0x2000): on its first frame (age 0) the panel restarts at width 0, then widens 24 pixels a
//   frame; the frame it would pass 239 it is held at 239, the text record is shown and sfx 137 plays. Text y 180.
//   Draws the panel (translucent black, x 239-s .. 240+s, y 178..198), then the text.
// Name 0x2000: text at y 16, shown from age 1 on, no panel.
// Either way the age counts 0..3; at 3 the name is dropped (-1) unless banner_text_set asked again (it sets age 1).
// Not shown (name < 0): while the panel is open, draws it (y 178..206) and narrows it 24 pixels a frame to 0.
void results_page_text(u32 *dl) {
    u32 gfx;
    if (mem_s16(A_BANNER_NAME) < 0) {
        s32 s = mem_s16(A_BANNER_SLIDE);
        if (s > 0) {
            gfx = *dl;
            hud_quad_dl(&gfx, (s16)(239 - s), 178, (s16)(s + 240), 206);
            *dl = gfx;
            u32 n = (u32)mem_u16(A_BANNER_SLIDE) - 24;
            mem_w16(A_BANNER_SLIDE, (u16)n);
            if ((s16)n < 0)
                mem_w16(A_BANNER_SLIDE, 0);
        }
        return;
    }
    s32 y;
    if (mem_s16(A_BANNER_NAME) != 0x2000) {
        if (mem_s16(A_BANNER_AGE) == 0)
            mem_w16(A_BANNER_SLIDE, 0);
        s32 s = mem_s16(A_BANNER_SLIDE);
        if (s < 239) {
            mem_w16(A_BANNER_SLIDE, (u16)(s + 24));
            if ((s16)(s + 24) >= 240) {
                mem_w16(A_BANNER_SLIDE, 239);
                mem_w16(A_BANNER_REC, 0);
                host_sfx(137);  // sfx_play (0x800173C0)
            }
        }
        y = 180;
    } else {
        y = 16;
        if (mem_s16(A_BANNER_AGE) > 0)
            mem_w16(A_BANNER_REC, 0);
    }
    mem_w16(A_BANNER_Y, (u16)y);
    gfx = *dl;
    if (mem_s16(A_BANNER_NAME) != 0x2000) {
        u32 s = mem_u16(A_BANNER_SLIDE);
        hud_quad_dl(&gfx, (s16)(239 - s), 178, (s16)(s + 240), 198);
    }
    if (mem_s16(A_BANNER_REC) != -1)
        hud_text_dl(&gfx, A_BANNER_REC);
    *dl = gfx;
    s32 age = mem_s16(A_BANNER_AGE);
    if (age < 3)
        mem_w16(A_BANNER_AGE, (u16)(age + 1));
    else
        mem_w16(A_BANNER_NAME, 0xFFFF);
}

// N64 0x800DB954: resets the second text record (hidden, at (240, 140), no text) and turns it off (0x801532B2 = -1,
// 0x801532B0 = 0).
void results_text_init_b() {
    mem_w16(A_TEXT_B_2, 1);
    mem_w16(A_TEXT_B_X, 240);
    mem_w16(A_TEXT_B_Y, 140);
    mem_w16(A_TEXT_B_REC, 0xFFFF);
    mem_w32(A_TEXT_B_TEXT, 0);
    mem_w8(A_TEXT_B_C, 0);
    mem_w16(A_TEXT_B_SHOW, 0xFFFF);
    mem_w16(A_LAYER_DRAWN, 0);
}

// N64 0x800DB9A8: releases the second record's text (0x801531AC) if there is one; the pointer is left as it is.
void results_text_free_b() {
    u32 text = mem_u32(A_TEXT_B_TEXT);
    if (text)
        host_text_release(text);  // text_release (0x8000A1BC, main segment)
}

// N64 0x800DB9D0: while the second record is on (0x801532B2 >= 0), marks the layer drawn (0x801532B0 = 1) and draws
// the record into *dl.
void results_text_draw(u32 *dl) {
    if (mem_s16(A_TEXT_B_SHOW) < 0)
        return;
    mem_w16(A_LAYER_DRAWN, 1);
    u32 gfx = *dl;
    hud_text_dl(&gfx, A_TEXT_B_REC);
    *dl = gfx;
}

// N64 0x800DBA28: copies a slot's name (roster_name_id, bank from the word table 0x800A8958) to buf; the address of the
// terminator (str_copy's result).
u32 text_for_id(u32 buf, s16 slot) {
    s32 name = (s16)roster_name_id(slot);
    u32 bank = mem_u32(A_SLOT_NAME_BANK + 4u * (u32)(s32)slot);
    return str_copy(buf, string_get(name, (s32)bank));
}

// N64 0x800DBB88: builds the layer: palette 1, node 0x801520B0 (kind 5, at the origin) attached and in the draw list,
// its matrix a 480 x 240 screen (guOrthoF 0..480, 0..240, -1..10 under a view from (0, 240, -1) toward (0, 240, 0),
// up (0, -1, 0)), its display record hidden at depth -5000 / 100 (+0x24 / +0x20, guess), both lists ended empty, then
// both text records reset.
void results_screen_build() {
    tex_pal_load(1);
    node_init(A_LIST_NODE, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(A_LIST_NODE, 0);
    draw_list_add_unique(A_LIST_NODE);
    f32 proj[16], view[16], m[16];
    mtx_mul4(proj, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(view, proj, m);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(A_LIST_NODE_MTX + 4 * i, m[i]);
    u32 disp = mem_u32(A_LIST_NODE_DISP);
    mem_w8(A_LIST_NODE_19, 1);
    mem_w32(disp, mem_u32(disp) | 0x80);
    mem_wf32(mem_u32(A_LIST_NODE_DISP) + 36, -5000.0f);  // 0xC59C4000
    mem_wf32(mem_u32(A_LIST_NODE_DISP) + 32, 100.0f);
    for (u32 i = 0; i < 2; i++) {
        mem_w32(A_LISTS + 2048 * i, kGfxEndDl);
        mem_w32(A_LISTS + 2048 * i + 4, 0);
    }
    mem_w16(A_LAYER_1, 0);
    results_text_init();
    results_text_init_b();
}

// N64 0x800DBD10: at match end: drops the current list (0x801520C0 = 0), releases both texts, then all texts
// (texts_free, main segment).
void match_texts_free() {
    mem_w32(A_LIST_CUR, 0);
    results_text_free();
    results_text_free_b();
    texts_free();
}

// N64 0x800DBD40: each frame, unless the layer is marked drawn (0x801532B0): builds this frame's half of the list
// (0x80152190 + 2048 * buf) with the banner and the second record, hides the node when nothing was drawn (shows it
// otherwise), ends the list with G_ENDDL, publishes it in 0x801520C0 and flips buf. While marked drawn it only hides
// the node when the HUD is hidden (match_hud_hidden: g_frame_bits & 2). Then clears 0x80045978. Returns 0.
s32 results_page_draw() {
    if (mem_u16(A_LAYER_DRAWN) == 0) {
        u32 gfx = A_LISTS + ((u32)mem_u8(A_LIST_BUF) << 11);
        results_page_text(&gfx);
        results_text_draw(&gfx);
        if (gfx == A_LISTS + ((u32)mem_u8(A_LIST_BUF) << 11)) {
            u32 disp = mem_u32(A_LIST_NODE_DISP);
            mem_w32(disp, mem_u32(disp) | 0x80);
        } else {
            u32 disp = mem_u32(A_LIST_NODE_DISP);
            mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
        }
        u32 p = gfx;
        u32 buf = mem_u8(A_LIST_BUF);
        mem_w32(p, kGfxEndDl);
        mem_w32(p + 4, 0);
        mem_w8(A_LIST_BUF, (u8)(buf + 1));
        mem_w32(A_LIST_CUR, A_LISTS + (buf << 11));
        mem_w8(A_LIST_BUF, (u8)((buf + 1) & 1));
    } else if (match_hud_hidden()) {
        u32 disp = mem_u32(A_LIST_NODE_DISP);
        mem_w32(disp, mem_u32(disp) | 0x80);
    }
    mem_w32(A_45978, 0);
    return 0;
}

}  // namespace nm
