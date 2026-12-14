// Declarations for nm_hud_draw.cpp: the HUD's sprite records, their display lists and the four layout slots
// (0x800DB420-0x800DCC70). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void dl_sprite(u32 *dl, u32 image, u32 tlut, f32 x, f32 y);
void hud_quad_dl(u32 *dl, s32 ulx, s32 uly, s32 lrx, s32 lry);
void hud_text_dl(u32 *dl, u32 item);
void hud_node_init(u32 node, u32 x);
void hud_rect_dl(u32 sprite);
void hud_sprite_alloc(u32 sprite, u16 mode);
void hud_node_build(u32 node);
u8 hud_palette_strongest_channel(u32 sprite);
void hud_palette_brightest_rgb(u32 sprite, u32 out);
void hud_sprite_set_texture(u32 sprite, s16 a1, s16 a2, u8 channel);
void hud_msg_quad_set_texture(u32 sprite, u32 rec);
void hud_layout_init();
void hud_msg_quads_free();

// Main-segment callees: the nm_main_*.h headers and nm_libultra.h (included by the .cpp).

}  // namespace nm
