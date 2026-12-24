// vp_hud_draw.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud_draw.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800E8544: draws a paletted image at (x, y) into the list at *dl: loads its 16-colour palette `tlut`
// (G_SETTIMG, G_SETTILE tile 7 at TMEM 0x100, G_LOADTLUT 16 colours), then dl_textured_rect (main segment) on the
// texels at image + 8 (image +0 / +1: width - 1 / height - 1, u8), then G_RDPPIPESYNC. The cursor is advanced by what
// it wrote.
// No Mercy: dl_sprite (0x800DB420). No difference found (identical machine code but the dl_textured_rect address).
void dl_sprite(u32 *dl, u32 image, u32 tlut, f32 x, f32 y) {
    u32 start = *dl;
    mem_w32(start + 0, 0xFD100000);  // G_SETTIMG RGBA16 width 1: the palette (physical address)
    mem_w32(start + 4, tlut - 0x80000000u);
    mem_w32(start + 8, 0xE8000000);  // G_RDPTILESYNC
    mem_w32(start + 12, 0);
    mem_w32(start + 16, 0xF5000100);  // G_SETTILE tile 7, TMEM 0x100
    mem_w32(start + 20, 0x07000000);
    mem_w32(start + 24, 0xE6000000);  // G_RDPLOADSYNC
    mem_w32(start + 28, 0);
    mem_w32(start + 32, 0xF0000000);  // G_LOADTLUT tile 7, 16 colours
    mem_w32(start + 36, 0x0703C000);
    mem_w32(start + 40, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(start + 44, 0);
    u32 cursor = start + 48;
    s32 last_col = mem_u8(image), last_row = mem_u8(image + 1);
    dl_textured_rect(&cursor, image + 0x80000008u, 2, 0, last_col + 1, last_row + 1, 128, 16, 0, 0, last_col,
                     last_row + 1, x, y);
    mem_w32(cursor, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cursor + 4, 0);
    *dl = cursor + 8;
}

// N64 0x800E8E4C: draws a text item into the list at *dl, nothing when item +0 is -1. The item: s16 +0 palette index
// into 0x80151780, s16 +2 alignment (x -= image width * align * 0.5: 0 left, 1 centred, 2 right), s16 +4 x, s16 +6 y,
// u32 +8 the image (+4 texels, s16 +12 / +14 / +16 sizes passed to dl_textured_rect; +16 is the width used to align).
// Writes the combine / render mode / cycle, loads the palette, white environment, opaque black primitive, point
// filtering and no perspective, the textured rectangle, then restores perspective and bilinear filtering.
// No Mercy: hud_text_dl (0x800DBE60). No difference found (identical machine code but the palette table 0x80151780,
// the 0.5 constant 0x80154800 and the dl_textured_rect address).
void hud_text_dl(u32 *dl, u32 item) {
    if (mem_s16(item) == -1)
        return;
    u32 start = *dl;
    u32 image = mem_u32(item + 8);
    s32 align = mem_s16(item + 2);
    mem_w32(start + 0, 0xFC5196A3);  // G_SETCOMBINE
    mem_w32(start + 4, 0x112CFE7F);
    mem_w32(start + 8, 0xE200001C);  // G_SETOTHERMODE_L render mode 0x0F0A7008
    mem_w32(start + 12, 0x0F0A7008);
    mem_w32(start + 16, 0xE3000A01);  // G_SETOTHERMODE_H G_CYC_1CYCLE
    mem_w32(start + 20, 0);
    u32 tlut = mem_u32(0x80151780 + 4 * mem_s16(item));  // the palettes by index (No Mercy's 0x80144800)
    mem_w32(start + 24, 0xFD100000);  // G_SETTIMG: the palette
    mem_w32(start + 28, tlut - 0x80000000u);
    mem_w32(start + 32, 0xE8000000);  // G_RDPTILESYNC
    mem_w32(start + 36, 0);
    mem_w32(start + 40, 0xF5000100);  // G_SETTILE tile 7, TMEM 0x100
    mem_w32(start + 44, 0x07000000);
    mem_w32(start + 48, 0xE6000000);  // G_RDPLOADSYNC
    mem_w32(start + 52, 0);
    mem_w32(start + 56, 0xF0000000);  // G_LOADTLUT tile 7, 16 colours
    mem_w32(start + 60, 0x0703C000);
    mem_w32(start + 64, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(start + 68, 0);
    mem_w32(start + 72, 0xFA000000);  // G_SETPRIMCOLOR 0, 0, 0, 255
    mem_w32(start + 76, 0x000000FF);
    mem_w32(start + 80, 0xFB000000);  // G_SETENVCOLOR white
    mem_w32(start + 84, 0xFFFFFFFF);
    mem_w32(start + 88, 0xE3001201);  // G_SETOTHERMODE_H G_TF_POINT
    mem_w32(start + 92, 0);
    mem_w32(start + 96, 0xE3000C00);  // G_SETOTHERMODE_H G_TP_NONE
    mem_w32(start + 100, 0);
    u32 cursor = start + 104;
    f32 half = (f32)((f64)align * 0.5);  // double constant 0x80154800
    f32 x = (f32)mem_s16(item + 4) - (f32)mem_s16(image + 16) * half;
    f32 y = (f32)mem_s16(item + 6);
    dl_textured_rect(&cursor, mem_u32(image + 4) - 0x80000000u, 2, 0, mem_s16(image + 12), mem_s16(image + 14), 64, 32,
                     0, 0, mem_s16(image + 16), mem_s16(image + 14), x, y);
    mem_w32(cursor, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cursor + 4, 0);
    mem_w32(cursor + 8, 0xE3000C00);  // G_SETOTHERMODE_H G_TP_PERSP
    mem_w32(cursor + 12, 0x00080000);
    mem_w32(cursor + 16, 0xE3001201);  // G_SETOTHERMODE_H G_TF_BILERP
    mem_w32(cursor + 20, 0x00002000);
    *dl = cursor + 24;
}

// N64 0x800E931C: finds the palette entry (sprite +36) with the highest 5-bit channel (first found on ties; channel
// shifts from the s8 table 0x80152018) and writes its colour as RGB888 to out +32..34, each non-zero byte raised by 7;
// all 255 when every channel of every entry is 0. Not a height.
// No Mercy: hud_palette_brightest_rgb (0x800DC5A8). No difference found (identical machine code but the shift
// table, No Mercy's 0x80144C1C).
void hud_palette_brightest_rgb(u32 sprite, u32 out) {
    s32 best = 0;
    s32 entry = -1;
    u32 color_ptr = mem_u32(sprite + 36);  // the sprite's palette
    for (u32 i = 0; i < 16; i++, color_ptr += 2) {
        u32 color = mem_u16(color_ptr);
        for (u32 channel = 0; channel < 3; channel++) {
            s32 level = (s32)(color >> mem_s8(A_RGB_SHIFTS + channel)) & 0x1F;
            if (best < level) {
                best = level;
                entry = (s32)i;
            }
        }
    }
    if ((s8)entry < 0) {
        for (u32 channel = 0; channel < 3; channel++)
            mem_w8(out + 32 + channel, 255);
        return;
    }
    u32 color = mem_u16(mem_u32(sprite + 36) + 2 * (u32)(s8)entry);
    mem_w8(out + 32 + 0, (u8)((color >> 8) & 0xF8));
    mem_w8(out + 32 + 1, (u8)((color >> 3) & 0xF8));
    mem_w8(out + 32 + 2, (u8)((color << 2) & 0xF8));
    for (u32 channel = 0; channel < 3; channel++) {
        u8 component = mem_u8(out + 32 + channel);
        if (component)
            mem_w8(out + 32 + channel, (u8)(component + 7));
    }
}

// N64 0x800E90F0: allocates a HUD sprite.
// - sprite_init, bytes +0 / +1 / +2 = 1 / 2 / 4, mesh_part_alloc (4 vertices, 24, 24 commands).
// - Writes its fixed list at +28: [mode 2: G_TT_IA16 / other non-zero: G_TF_POINT], flat shading, G_VTX 4 vertices
//   from +20, G_TRI2 (0,1,2) (2,1,3), G_RDPPIPESYNC, smooth shading, [mode 2: G_TT_RGBA16 / other non-zero:
//   G_TF_BILERP], G_ENDDL.
// - Sets the size to 1 x 1 and writes the per-frame list at +24: render mode 0x0F0A4000, G_CC_SHADE, G_CYC_1CYCLE,
//   a branch to the fixed list (or G_ENDDL when there is none).
// No Mercy: hud_sprite_alloc (0x800DC260). The tail is No Mercy's hud_rect_dl written inline (same commands).
void hud_sprite_alloc(u32 sprite, u16 mode) {
    sprite_init(sprite);
    mem_w8(sprite + 0, 1);
    mem_w8(sprite + 2, 4);
    mem_w8(sprite + 1, 2);
    mesh_part_alloc(sprite, mem_s8(sprite + 2), 24, 24);
    u32 cursor = mem_u32(sprite + 28);  // the fixed list
    if (mode != 0) {
        if (mode == 2) {
            mem_w32(cursor, 0xE3001001);  // G_SETOTHERMODE_H G_TT_IA16
            mem_w32(cursor + 4, 0x0000C000);
        } else {
            mem_w32(cursor, 0xE3001201);  // G_SETOTHERMODE_H G_TF_POINT
            mem_w32(cursor + 4, 0);
        }
        cursor += 8;
    }
    mem_w32(cursor, 0xD9DFFFFF);  // G_GEOMETRYMODE clear G_SHADING_SMOOTH
    mem_w32(cursor + 4, 0);
    cursor += 8;
    u32 vtx = cursor;
    mem_w32(vtx, 0x01004008);  // G_VTX 4 vertices to slot 0
    cursor += 8;
    mem_w32(vtx + 4, virt_to_phys(mem_u32(sprite + 20)));
    mem_w32(cursor, 0x06000204);  // G_TRI2 (0,1,2) (2,1,3)
    mem_w32(cursor + 4, 0x00040206);
    mem_w32(cursor + 8, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cursor + 12, 0);
    mem_w32(cursor + 16, 0xD9FFFFFF);  // G_GEOMETRYMODE set G_SHADING_SMOOTH
    mem_w32(cursor + 20, 0x00200000);
    cursor += 24;
    if (mode != 0) {
        if (mode == 2) {
            mem_w32(cursor, 0xE3001001);  // G_SETOTHERMODE_H G_TT_RGBA16
            mem_w32(cursor + 4, 0x00008000);
        } else {
            mem_w32(cursor, 0xE3001201);  // G_SETOTHERMODE_H G_TF_BILERP
            mem_w32(cursor + 4, 0x00002000);
        }
        cursor += 8;
    }
    mem_w32(cursor, 0xDF000000);  // G_ENDDL
    mem_w32(cursor + 4, 0);
    // No Mercy's hud_rect_dl: the per-frame list (the +24 pointer is not advanced).
    u32 frame_list = mem_u32(sprite + 24);
    mem_w16(sprite + 8, 1);
    mem_w16(sprite + 10, 1);
    mem_w32(frame_list, 0xE200001C);  // G_SETOTHERMODE_L render mode 0x0F0A4000
    mem_w32(frame_list + 4, 0x0F0A4000);
    mem_w32(frame_list + 8, 0xFCFFFFFF);  // G_SETCOMBINE G_CC_SHADE
    mem_w32(frame_list + 12, 0xFFFE793C);
    mem_w32(frame_list + 16, 0xE3000A01);  // G_SETOTHERMODE_H G_CYC_1CYCLE
    mem_w32(frame_list + 20, 0);
    if (mem_u32(sprite + 28)) {
        mem_w32(frame_list + 24, 0xDE010000);  // G_DL branch to the fixed list
        mem_w32(frame_list + 28, mem_u32(sprite + 28) - 0x80000000u);
    } else {
        mem_w32(frame_list + 24, 0xDF000000);  // G_ENDDL
        mem_w32(frame_list + 28, 0);
    }
}

// N64 0x800E9418: sets a message quad's texture:
// - Loads texture (u16 rec +4 + 1, rec +4) into the sprite.
// - Picks the colour channel (0 red, 1 green, 2 blue: shifts from the s8 table 0x80152018) holding the highest 5-bit
//   value in its 16-entry palette (+36, skipping 0xFFFF entries, ties keep the first).
// - Stores the palette's brightest colour in rec +32..34 (hud_palette_brightest_rgb).
// - Turns the palette into intensity / alpha from that channel (tlut_channel_to_ia16) and writes the textured
//   header over the start of the sprite's per-frame list (+24).
// No Mercy: hud_msg_quad_set_texture (0x800DC75C).
// - Calls texture_load where No Mercy calls texture_load_bind (texture_load + material_dl_build).
// - No Mercy's hud_palette_strongest_channel and tex_header are written inline here (same behaviour).
void hud_msg_quad_set_texture(u32 sprite, u32 rec) {
    u16 file = mem_u16(rec + 4);
    texture_load(sprite, (s16)(file + 1), (s16)file);
    // No Mercy's hud_palette_strongest_channel, inline.
    s32 best = 0;
    u32 channel = 0;
    u32 color_ptr = mem_u32(sprite + 36);  // the 16-entry 5551 palette
    for (u32 i = 0; i < 16; i++, color_ptr += 2) {
        u32 color = mem_u16(color_ptr);
        if (color == 0xFFFF)
            continue;
        for (u32 j = 0; j < 3; j++) {
            s32 level = (s32)(color >> mem_s8(A_RGB_SHIFTS + j)) & 0x1F;  // shifts 11 / 6 / 1 (No Mercy's 0x80144C1C)
            if (best < level) {
                best = level;
                channel = j;
            }
        }
    }
    hud_palette_brightest_rgb(sprite, rec);
    tlut_channel_to_ia16(mem_u32(sprite + 36), (u8)channel);
    // No Mercy's tex_header, inline.
    u32 frame_list = mem_u32(sprite + 24);
    mem_w32(frame_list, 0xE200001C);  // G_SETOTHERMODE_L render mode 0x00504240
    mem_w32(frame_list + 4, 0x00504240);
    mem_w32(frame_list + 8, 0xFC121824);  // G_SETCOMBINE (texture x shade)
    mem_w32(frame_list + 12, 0xFF33FFFF);
    mem_w32(frame_list + 16, 0xE3000A01);  // G_SETOTHERMODE_H G_CYC_1CYCLE
    mem_w32(frame_list + 20, 0);
}

// N64 0x800E97CC: sets up the four HUD message quads (the 36-byte records at 0x8015D6F0 that hud_messages_play plays).
// - Each quad: no frames left, targets x 240 / y 120 / alpha 0, at x 240.0 / y 120.0 / alpha 0, scales 2.4 / 1.8,
//   tint white.
// - Its sprite: 0x8015D620 + 52 n, hud_sprite_alloc mode 2.
// - Its screen node: 0x8015D2B0 + 220 n, kind 5, on the draw list, with view x ortho: guLookAtF eye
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
        mtx_ortho(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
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
}  // namespace vpw2
