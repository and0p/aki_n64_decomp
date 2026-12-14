// wt_results.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_results.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800994C0: draws the name banner into *dl, once a frame.
// - Shown (name s16 0x800F0130 >= 0): age (s16 0x800F0132) 0 restarts the panel half-width s16 0x800E66A8 at 0;
//   it widens 24 a frame; the frame it would reach 240 it is held at 239, the name's third text record
//   (0x800F00A0 + 36 name + 24) is shown (+0 = 0) and sfx 1042 plays. The age counts up to 64. Draws the panel
//   (hud_quad_dl: x 239-w .. 240+w, y from s16 0x800E66A4 - 2 to + 26), then the name's three text records
//   (12 bytes each) that are not -1.
// - Not shown: while the panel is open, draws it and narrows it 24 a frame to 0.
// Revenge: results_page_text (0x80097BE0). Three text records per name (36 bytes, Revenge one) and the third is
// the one revealed; the age stops at 64 and the name is never dropped (Revenge drops it at age 3); sound 1042
// (Revenge 1040); the panel is drawn by hud_quad_dl with its y taken from 0x800E66A4 (Revenge inline, y 178..206).
void results_page_text(u32 *dl) {
    s16 name = mem_s16(A_BANNER_NAME);
    if (name >= 0) {
        s16 age = mem_s16(A_BANNER_AGE);
        if (age == 0)
            mem_w16(0x800E66A8, 0);  // the panel's half-width
        s16 half_width = mem_s16(0x800E66A8);
        if (half_width < 239) {
            half_width = (s16)(half_width + 24);
            if (half_width >= 240) {
                mem_w16(0x800F00B8 + 36 * name, text_palette::Normal);  // show the name's third text record (+0 = palette 0)
                mem_w16(0x800E66A8, 239);
                host_sfx(1042);  // sfx_play (0x8000D978)
                half_width = mem_s16(0x800E66A8);
                age = mem_s16(A_BANNER_AGE);
            }
        }
        if (age < 64)
            mem_w16(A_BANNER_AGE, (u16)(age + 1));
        s16 y = mem_s16(0x800E66A4);  // the panel's y
        u32 cursor = *dl;
        mem_w16(0x800E66A8, (u16)half_width);
        hud_quad_dl(&cursor, (s16)(239 - half_width), (s16)(y - 2), (s16)(half_width + 240), (s16)(y + 26));
        for (u32 i = 0; i < 3; i++) {
            u32 rec = A_BANNER_PAGES + 36 * name + 12 * i;
            if (mem_s16(rec) != text_palette::Hidden)
                hud_text_dl(&cursor, rec);
        }
        *dl = cursor;
        return;
    }
    s16 half_width = mem_s16(0x800E66A8);
    if (half_width <= 0)
        return;
    s16 y = mem_s16(0x800E66A4);
    u32 cursor = *dl;
    hud_quad_dl(&cursor, (s16)(239 - half_width), (s16)(y - 2), (s16)(half_width + 240), (s16)(y + 26));
    *dl = cursor;
    half_width = (s16)(half_width - 24);
    mem_w16(0x800E66A8, (u16)half_width);
    if (half_width < 0)
        mem_w16(0x800E66A8, 0);
}

// N64 0x8009A108: at match start, builds the screen-space text layer (node 0x800EFEA0, 480 x 240 ortho, hidden)
// with three 4 KB display lists, then sets the name plates and the results texts up.
// - Node 0x800EFEA0 (kind 5, at the origin) attached and in the draw list.
// - Its matrix (+156, 0x800EFF3C): mtx_mul of a view from (0, 240, -1) toward (0, 240, 0), up (0, -1, 0), and
//   an ortho 0..480, 0..240, -1..10 (scale 1).
// - Byte +0x19 = 1; display record hidden, +0x24 = -5000.0, +0x20 = 100.0.
// - Three display lists (pointers at 0x800EFF80), each ended empty (F3D G_ENDDL 0xB8000000, 0); s16 0x800EFF8C = 0.
// - hud_names_init, results_text_init.
// Revenge: text_layer_build (0x800982AC). No texts_init first; 4096-byte lists (Revenge 8192) ended with the F3D
// G_ENDDL; the two text records and the string buffer are not set up inline: hud_names_init and
// results_text_init are called instead.
void text_layer_build() {
    const u32 node = A_TEXT_LAYER_NODE;  // the text layer node
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(node, 0);
    draw_list_add_unique(node);
    f32 ortho[16], view[16], product[16];
    mtx_ortho(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_lookat(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(view, ortho, product);  // the original's third argument is node + 156 (0x800EFF3C) itself
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 156 + 4 * i, product[i]);
    mem_w8(node + 25, 1);  // node +0x19
    u32 display = mem_u32(node + 20);
    mem_w32(display, mem_u32(display) | node_display::Hidden);  // hidden
    mem_wf32(mem_u32(node + 20) + 36, -5000.0f);  // f32 at 0x800E6A94
    mem_wf32(mem_u32(node + 20) + 32, 100.0f);
    for (u32 i = 0; i < 3; i++) {
        u32 list = heap_alloc(4096);
        mem_w32(A_TEXT_LAYER_DLS + 4 * i, list);  // the text layer's display lists
        mem_w32(list + 4, 0);
        mem_w32(list, 0xB8000000);  // G_ENDDL (F3D)
    }
    mem_w16(0x800EFF8C, 0);  // s16 after the list pointers (Revenge's text-layer-drawn flag, 0x800EB1BC)
    hud_names_init();
    results_text_init();
}

// N64 0x8009A2F0: each frame, builds the results text list.
// - Draws the page text and the second text record into the list of the current index (s8 0x800E66AC, table
//   0x800EFF80).
// - Hides the node 0x800EFEA0 when nothing was drawn (shows it otherwise).
// - Ends the list, publishes it in the node's list word (+16) and steps the index modulo 3.
// Revenge: results_page_draw (0x80098560). What differs:
// - No "drawn" flag: the list is built every frame, and there is no match_hud_hidden path.
// - The second record is drawn by results_text_draw (which itself tests the s16 0x800F01BA >= 0).
// - The list ends with the F3D G_ENDDL 0xB8000000.
// - The index is an s8 stepped with a signed modulo; nothing is returned (the original leaves the list pointer in v0).
void results_page_draw() {
    u32 cursor = mem_u32(A_TEXT_LAYER_DLS + 4 * mem_s8(0x800E66AC));  // this frame's list
    results_page_text(&cursor);
    results_text_draw(&cursor);
    s8 list_index = mem_s8(0x800E66AC);
    u32 entry = A_TEXT_LAYER_DLS + 4 * list_index;
    u32 display = mem_u32(A_TEXT_LAYER_NODE + 20);  // the results text node's display record
    if (cursor == mem_u32(entry))
        mem_w32(display, mem_u32(display) | node_display::Hidden);
    else
        mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
    s8 next_index = (s8)((s8)(list_index + 1) % 3);
    mem_w32(cursor + 4, 0);
    mem_w32(cursor, 0xB8000000);  // G_ENDDL (F3D)
    mem_w32(A_TEXT_LAYER_NODE + 16, mem_u32(entry));  // the node's list
    mem_w8(0x800E66AC, (u8)next_index);
}

}  // namespace wt
