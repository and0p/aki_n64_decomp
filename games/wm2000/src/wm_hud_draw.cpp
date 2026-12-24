// wm_hud_draw.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud_draw.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800E34C4: writes a paletted image at (x, y) into the list at *dl; the cursor is advanced by what it wrote.
// No Mercy: dl_sprite (0x800DB420). No difference found.
// - Loads its 16-colour palette `tlut` (G_SETTIMG, G_SETTILE tile 7 at TMEM 0x100, G_LOADTLUT 16 colours).
// - dl_textured_rect on the texels at image + 8 (image +0 / +1: width - 1 / height - 1, u8).
// - Then G_RDPPIPESYNC.
void dl_sprite(u32 *dl, u32 image, u32 tlut, f32 x, f32 y) {
    u32 start = *dl;
    dl_put(start, 0xFD100000, tlut - 0x80000000u);  // G_SETTIMG RGBA16 width 1: the palette (physical address)
    dl_put(start + 8, 0xE8000000, 0);               // G_RDPTILESYNC
    dl_put(start + 16, 0xF5000100, 0x07000000);     // G_SETTILE tile 7, TMEM 0x100
    dl_put(start + 24, 0xE6000000, 0);              // G_RDPLOADSYNC
    dl_put(start + 32, 0xF0000000, 0x0703C000);     // G_LOADTLUT tile 7, 16 colours
    dl_put(start + 40, 0xE7000000, 0);              // G_RDPPIPESYNC
    u32 cur = start + 48;
    s32 width = mem_u8(image) + 1, height = mem_u8(image + 1) + 1;
    dl_textured_rect(&cur, image + 0x80000008u, 2, 0, width, height, 128, 16, 0, 0, mem_u8(image),
                     mem_u8(image + 1) + 1, x, y);
    dl_put(cur, 0xE7000000, 0);  // G_RDPPIPESYNC
    *dl = cur + 8;
}

// N64 0x800E40A8: writes a paletted text image item into the list at *dl as a point-filtered textured rectangle;
// nothing when item +0 is -1.
// No Mercy: hud_text_dl (0x800DBE60). No difference found (the palette table is 0x8014C7D0, the 0.5 at 0x8014F2D8).
// - The item: s16 +0 palette index into 0x8014C7D0; s16 +2 alignment (x -= image width * align * 0.5); s16 +4 x;
//   s16 +6 y; u32 +8 the image (+4 texels, s16 +12 / +14 / +16 sizes passed to dl_textured_rect; +16 the width).
// - Writes the combine / render mode / cycle, loads the palette, opaque black primitive, white environment, point
//   filtering and no perspective; the textured rectangle; then restores perspective and bilinear filtering.
void hud_text_dl(u32 *dl, u32 item) {
    if (mem_s16(item) == -1)
        return;
    u32 start = *dl;
    u32 image = mem_u32(item + 8);
    s32 align = mem_s16(item + 2);
    dl_put(start, 0xFC5196A3, 0x112CFE7F);       // G_SETCOMBINE
    dl_put(start + 8, 0xE200001C, 0x0F0A7008);   // G_SETOTHERMODE_L render mode 0x0F0A7008
    dl_put(start + 16, 0xE3000A01, 0);           // G_SETOTHERMODE_H G_CYC_1CYCLE
    u32 tlut = mem_u32(0x8014C7D0 + 4u * (u32)(s32)mem_s16(item));  // u32[]: palettes (No Mercy's 0x80144800)
    dl_put(start + 24, 0xFD100000, tlut - 0x80000000u);  // G_SETTIMG: the palette
    dl_put(start + 32, 0xE8000000, 0);           // G_RDPTILESYNC
    dl_put(start + 40, 0xF5000100, 0x07000000);  // G_SETTILE tile 7, TMEM 0x100
    dl_put(start + 48, 0xE6000000, 0);           // G_RDPLOADSYNC
    dl_put(start + 56, 0xF0000000, 0x0703C000);  // G_LOADTLUT tile 7, 16 colours
    dl_put(start + 64, 0xE7000000, 0);           // G_RDPPIPESYNC
    dl_put(start + 72, 0xFA000000, 0x000000FF);  // G_SETPRIMCOLOR 0, 0, 0, 255
    dl_put(start + 80, 0xFB000000, 0xFFFFFFFF);  // G_SETENVCOLOR white
    dl_put(start + 88, 0xE3001201, 0);           // G_SETOTHERMODE_H G_TF_POINT
    dl_put(start + 96, 0xE3000C00, 0);           // G_SETOTHERMODE_H G_TP_NONE
    u32 cur = start + 104;
    f32 half = (f32)((f64)align * 0.5);  // f64 0.5 at 0x8014F2D8
    f32 x = (f32)mem_s16(item + 4) - (f32)mem_s16(image + 16) * half;
    f32 y = (f32)mem_s16(item + 6);
    dl_textured_rect(&cur, mem_u32(image + 4) - 0x80000000u, 2, 0, mem_s16(image + 12), mem_s16(image + 14), 64, 32,
                     0, 0, mem_s16(image + 16), mem_s16(image + 14), x, y);
    dl_put(cur, 0xE7000000, 0);                // G_RDPPIPESYNC
    dl_put(cur + 8, 0xE3000C00, 0x00080000);   // G_SETOTHERMODE_H G_TP_PERSP
    dl_put(cur + 16, 0xE3001201, 0x00002000);  // G_SETOTHERMODE_H G_TF_BILERP
    *dl = cur + 24;
}

// N64 0x800E457C: finds the palette entry (16 u16 colours at the pointer sprite +36) with the highest 5-bit channel
// (first found on ties), skipping 0xFFFF entries, and writes its colour as RGB888 to out +32..34, each non-zero byte
// raised by 7; all 255 when no channel of any counted entry is above 0.
// No Mercy: hud_palette_brightest_rgb (0x800DC5A8). Entries equal to 0xFFFF are skipped here; No Mercy counts them.
void hud_palette_brightest_rgb(u32 sprite, u32 out) {
    s32 best = 0;
    s32 entry = -1;
    u32 entry_addr = mem_u32(sprite + 36);
    for (u32 i = 0; i < 16; i++) {
        u32 color = mem_u16(entry_addr);
        entry_addr += 2;
        if (color == 0xFFFF)
            continue;
        for (u32 component = 0; component < 3; component++) {
            // s8[3] channel shifts at 0x8014CC24 (No Mercy's A_RGB_SHIFTS); srav uses the shift's low 5 bits
            s32 level = (s32)(color >> (mem_s8(A_RGB_SHIFTS + component) & 31)) & 0x1F;
            if (best < level) {
                best = level;
                entry = (s32)i;
            }
        }
    }
    if ((s8)entry < 0) {
        for (u32 component = 0; component < 3; component++)
            mem_w8(out + 32 + component, 255);
        return;
    }
    u32 color = mem_u16(mem_u32(sprite + 36) + 2u * (u32)(s32)(s8)entry);
    mem_w8(out + 32, (u8)((color >> 8) & 0xF8));
    mem_w8(out + 33, (u8)((color >> 3) & 0xF8));
    mem_w8(out + 34, (u8)((color << 2) & 0xF8));
    for (u32 component = 0; component < 3; component++) {
        u8 byte = mem_u8(out + 32 + component);
        if (byte)
            mem_w8(out + 32 + component, (u8)(byte + 7));
    }
}

// N64 0x800E4350: allocates a HUD sprite.
// No Mercy: hud_sprite_alloc (0x800DC260). The tail is No Mercy's hud_rect_dl written inline (same commands).
// - sprite_init, bytes +0 / +1 / +2 = 1 / 2 / 4, mesh_part_alloc (4 vertices, 24, 24 commands).
// - Writes its fixed list at +28: [mode 2: G_TT_IA16 / other non-zero: G_TF_POINT], flat shading, G_VTX 4 vertices
//   from +20, G_TRI2 (0,1,2) (2,1,3), G_RDPPIPESYNC, smooth shading, [mode 2: G_TT_RGBA16 / other non-zero:
//   G_TF_BILERP], G_ENDDL.
// - Sets the size to 1 x 1 and writes the per-frame list at +24: render mode 0x0F0A4000, G_CC_SHADE, G_CYC_1CYCLE,
//   a branch to the fixed list (or G_ENDDL when there is none).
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

// N64 0x800E4684: sets a message quad's texture.
// No Mercy: hud_msg_quad_set_texture (0x800DC75C).
// - Calls texture_load_bind, as No Mercy does (this game has no separate texture_load).
// - No Mercy's hud_palette_strongest_channel and tex_header are written inline here (same behaviour).
// Steps:
// - Loads texture (u16 rec +4 + 1, rec +4) into the sprite.
// - Picks the colour channel (0 red, 1 green, 2 blue: shifts from the s8 table 0x8014CC24) holding the highest 5-bit
//   value in its 16-entry palette (+36, skipping 0xFFFF entries, ties keep the first).
// - Stores the palette's brightest colour in rec +32..34 (hud_palette_brightest_rgb).
// - Turns the palette into intensity / alpha from that channel (tlut_channel_to_ia16) and writes the textured
//   header over the start of the sprite's per-frame list (+24).
void hud_msg_quad_set_texture(u32 sprite, u32 rec) {
    u16 file = mem_u16(rec + 4);
    texture_load_bind(sprite, (s16)(file + 1), (s16)file);
    // No Mercy's hud_palette_strongest_channel, inline.
    s32 best = 0;
    u32 channel = 0;
    u32 entry_addr = mem_u32(sprite + 36);  // the 16-entry 5551 palette
    for (u32 i = 0; i < 16; i++) {
        u32 color = mem_u16(entry_addr);
        entry_addr += 2;
        if (color == 0xFFFF)
            continue;
        for (u32 j = 0; j < 3; j++) {
            s32 level = (s32)(color >> mem_s8(A_RGB_SHIFTS + j)) & 0x1F;  // shifts per channel (No Mercy's 0x80144C1C)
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

// N64 0x800E4A38: sets up the four HUD message quads (the 36-byte records at 0x80158628 that hud_messages_play
// plays), as VPW2's hud_layout_init / No Mercy's hud_layout_init (with the node built inline), then allocates the
// shared fifth sprite 0x801586B8.
// - Each quad: no frames left, targets x 240 / y 120 / alpha 0, at x 240.0 / y 120.0 / alpha 0, scales 2.4 / 1.8,
//   tint white.
// - Its sprite: A_MSG_SPRITES + 52 n, hud_sprite_alloc mode 2.
// - Its screen node: 0x801581E8 + 220 n, kind 5, on the draw list, with view x ortho: guLookAtF eye
//   (0, 240, -1) at (0, 240, 0) up (0, -1, 0) times guOrthoF 0-480 x 0-240, near -1, far 10; node +0x19 = 1.
// - The node's entry is hidden (bit 0x80) with +0x24 -5000 and +0x20 100.
// No Mercy: hud_layout_init (0x800DCA68).
void hud_layout_init() {
    for (u32 i = 0; i < 4; i++) {
        u32 quad = A_MSG_SLOTS + 36u * i;  // the quad record (No Mercy's A_MSG_SLOTS)
        mem_w16(quad + 8, 240);       // target x
        mem_w8(quad + 6, 0);          // frames left
        mem_w16(quad + 4, 0);         // palette file id (its texture is the next file)
        mem_w32(quad + 12, 0);        // alpha 0.0f
        mem_wf32(quad + 16, 240.0f);  // x
        mem_w8(quad + 7, 0);          // target alpha
        mem_w16(quad + 10, 120);      // target y
        mem_w8(quad + 32, 255);       // tint r, g, b
        mem_w8(quad + 33, 255);
        mem_w8(quad + 34, 255);
        mem_wf32(quad + 20, 120.0f);  // y
        mem_wf32(quad + 24, 2.4f);    // x scale (0x4019999A)
        mem_wf32(quad + 28, 1.8f);    // y scale (0x3FE66666)
        hud_sprite_alloc(A_MSG_SPRITES + 52u * i, 2);
        u32 node = A_MSG_NODES + 220u * i;  // the quad's node (No Mercy's A_MSG_NODES)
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
    hud_sprite_alloc(A_MSG_SHARED_SPRITE, 2);  // the shared fifth sprite (hud_messages_play's red quads)
}
}  // namespace wm2000
