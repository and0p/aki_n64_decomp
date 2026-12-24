// rv_hud_bars.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud_bars.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x80091108: one frame of a count-out digit's pop-up (the tens or ones digit; `count` the count-out number).
// No Mercy: hud_countout_digit_popup (0x800DD5F4).
// - The four nodes come as four arguments (not an array), x / step / count on the stack.
// - The place is (x, 52) while 0x800F9AA2 is set, else (x - 160, 16).
// - The 20 count is byte 0x8007F0D1 == 1 (not the count-out option 0x8007EF2C, where 2 is twenty).
// - The first phase is frames 0-5 with both the digit and the shadow opaque white.
// - The shadow tints and fades over frames 6-29 by 10 alpha a frame.
// - The hide at the end sets the display flags directly.
// node / sprite: the digit; shadow / shadow_sprite: its coloured shadow.
// - The shadow's colour warns of the end: under the 20 count red from 19, yellow 16-18, else teal (0, 255, 175);
//   under 10, red from 9, yellow 6-8.
// - The hold `span` is 28 frames (counts below 15 / 5, and the last, 20 / 10), 58 (15-17 / 5-7) or 88 (the others).
// - The digit node hidden: returns 1.
// - Drawn at anchors 0.5 / 0, scale 1.5, by `step`:
//   0-5          the digit and the shadow opaque white;
//   6-29         the digit opaque white; the shadow tints from white to its colour (~((255 - c) / 24 * (step - 6)))
//                and fades (255 - 10 * (step - 6));
//   30-span+29   the digit fades (255 - (step - 30) * (255 / span)), the shadow its colour at alpha 0;
//   later        both at alpha 0, both hidden, returns 1.
// Returns 0 while it runs.
s32 hud_countout_digit_popup(u32 node, u32 sprite, u32 shadow, u32 shadow_sprite, f32 x, s16 step, s16 count) {
    s32 result = 1;
    u8 red = 0, green = 255, blue = 175;
    f32 y;
    if (mem_s16(A_HUD_CAPTIONS_ON) != 0) {  // 0x800F9AA2: s16, set: the HUD count display is on (hud_count_show_n)
        y = 52.0f;
    } else {
        y = 16.0f;
        x = x - 160.0f;
    }
    s32 n = count;
    s32 span;
    if (mem_u8(A_CO_TWENTY_FLAG) == 1) {  // 1: the 20 count (No Mercy reads its option, 0x800A9462)
        if (n >= 19) {
            red = 255;
            green = 0;
            blue = 0;
        } else if (n >= 16) {
            red = 255;
            green = 255;
            blue = 0;
        }
        if (n < 15 || n == 20) {
            span = 28;
        } else {
            span = 88;
            if (n < 18)
                span = 58;
        }
    } else {
        if (n >= 9) {
            red = 255;
            green = 0;
            blue = 0;
        } else if (n >= 6) {
            red = 255;
            green = 255;
            blue = 0;
        }
        if (n < 5 || n == 10) {
            span = 28;
        } else {
            span = 88;
            if (n < 8)
                span = 58;
        }
    }
    if (mem_u32(mem_u32(node + 20)) & 0x80)  // the digit node hidden
        return result;
    result = 0;
    s32 frame = step;
    if (frame < 6) {
        s16 left = (s16)(s32)x;
        s16 top = (s16)(s32)y;
        hud_text(node, sprite, left, top, 0.5f, 0.0f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow, shadow_sprite, left, top, 0.5f, 0.0f, 1.5f, 1.5f, 255, 255, 255, 255);
        return result;
    }
    if (frame < 30) {
        s16 left = (s16)(s32)x;
        s16 top = (s16)(s32)y;
        hud_text(node, sprite, left, top, 0.5f, 0.0f, 1.5f, 1.5f, 255, 255, 255, 255);
        s32 tint_step = frame - 6;
        s32 tint_red = (s32)(~((255 - red) / 24 * tint_step) & 0xFF);
        s32 tint_green = (s32)(~((255 - green) / 24 * tint_step) & 0xFF);
        s32 tint_blue = (s32)(~((255 - blue) / 24 * tint_step) & 0xFF);
        f32 alpha = 255.0f - (f32)tint_step * 10.0f;
        s32 shadow_alpha = (s32)(hud_popup_f32_to_u32(alpha) & 0xFF);
        hud_text(shadow, shadow_sprite, left, top, 0.5f, 0.0f, 1.5f, 1.5f, tint_red, tint_green, tint_blue, shadow_alpha);
        return result;
    }
    if (frame < span + 30) {
        u32 fade_per_frame = RV_DIVU(255u, (u32)span);
        f64 fade_wide = (f64)(s32)fade_per_frame;
        if ((s32)fade_per_frame < 0)
            fade_wide = fade_wide + 4294967296.0;  // double 0x800E4028: the unsigned conversion
        f32 fade_rate = (f32)fade_wide;
        f32 alpha = 255.0f - (f32)(frame - 30) * fade_rate;
        s16 left = (s16)(s32)x;
        s16 top = (s16)(s32)y;
        s32 digit_alpha = (s32)(hud_popup_f32_to_u32(alpha) & 0xFF);
        hud_text(node, sprite, left, top, 0.5f, 0.0f, 1.5f, 1.5f, 255, 255, 255, digit_alpha);
        hud_text(shadow, shadow_sprite, (s16)(s32)x, (s16)(s32)y, 0.5f, 0.0f, 1.5f, 1.5f, red, green, blue, 0);
        return result;
    }
    s16 left = (s16)(s32)x;
    s16 top = (s16)(s32)y;
    hud_text(node, sprite, left, top, 0.5f, 0.0f, 1.5f, 1.5f, 255, 255, 255, 0);
    hud_text(shadow, shadow_sprite, left, top, 0.5f, 0.0f, 1.5f, 1.5f, red, green, blue, 0);
    u32 disp = mem_u32(node + 20);
    mem_w32(disp, mem_u32(disp) | 0x80);
    disp = mem_u32(shadow + 20);
    result = 1;
    mem_w32(disp, mem_u32(disp) | 0x80);
    return result;
}

// N64 0x80091DF4: plays a 24-frame HUD banner on four image quads (nodes 0x800E9450 + 220 i, sprites 0x800E97C0 +
// 44 i, i = 0..3).
// No Mercy: hud_messages_play (0x800DCC9C). Not the same function: No Mercy's runs a message script on four quads;
// this one is a fixed cross-fade sequence (the pairing by call graph is wrong).
// - All drawn at (240, 100), anchors 0.5 / 0.5, scale 2.0 x 1.5, white.
// - Frame counter 0x800E9870 (s16; negative: nothing). Advances the counter by one each frame until frame 24.
// - Frame 16: sounds 2 and 76.
// - Frames 0-3: quad 2 fades in (63 a frame), quad 3 drawn at alpha 0.
// - Frames 4-5: quad 2 fades out, quad 3 fades in (127 a frame).
// - Frames 6-7: quad 2 at alpha 0, quad 3 fades out, quad 0 fades in.
// - Frames 8-9: quad 3 at alpha 0, quad 0 fades out, quad 1 fades in.
// - Frames 10-19: quad 1 opaque, quad 0 at alpha 0.
// - Frames 20-23: quad 1 fades out (63 a frame), quad 0 at alpha 0.
// - Frame 24 on: hides all four quads, clears 0x800F9A9C, sets the counter to -1 and 0x800F9AFA to 1 (which lets
//   hud_draw_all draw the panels).
void hud_banner_play() {
    // 0x800E9870: s16, the banner's frame counter.
    if (mem_s16(A_INTRO_BANNER_STEP) < 0)
        return;
    if (mem_s16(A_INTRO_BANNER_STEP) == 16) {
        sfx_play(2);
        sfx_play(76);
    }
    s32 frame = mem_s16(A_INTRO_BANNER_STEP);
    s32 fade;
    if (frame < 4) {
        fade = frame * 63;
        hud_text(A_INTRO_BANNER_SHADOW_NODES, A_INTRO_BANNER_SHADOW_SPRITES, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, fade & 0xFF);
        hud_text(0x800E96E4, 0x800E9844, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, 0);
    } else if (frame < 6) {
        fade = (frame - 4) * 127;
        hud_text(A_INTRO_BANNER_SHADOW_NODES, A_INTRO_BANNER_SHADOW_SPRITES, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, (255 - fade) & 0xFF);
        hud_text(0x800E96E4, 0x800E9844, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, fade & 0xFF);
    } else if (frame < 8) {
        fade = (frame - 6) * 127;
        hud_text(A_INTRO_BANNER_SHADOW_NODES, A_INTRO_BANNER_SHADOW_SPRITES, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, 0);
        hud_text(0x800E96E4, 0x800E9844, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, (255 - fade) & 0xFF);
        hud_text(A_INTRO_BANNER_NODES, A_INTRO_BANNER_SPRITES, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, fade & 0xFF);
    } else if (frame < 10) {
        fade = (frame - 8) * 127;
        hud_text(0x800E96E4, 0x800E9844, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, 0);
        hud_text(A_INTRO_BANNER_NODES, A_INTRO_BANNER_SPRITES, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, (255 - fade) & 0xFF);
        hud_text(0x800E952C, 0x800E97EC, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, fade & 0xFF);
    } else if (frame < 20) {
        hud_text(0x800E952C, 0x800E97EC, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, 255);
        hud_text(A_INTRO_BANNER_NODES, A_INTRO_BANNER_SPRITES, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, 0);
    } else if (frame < 24) {
        fade = (frame - 20) * 63;
        hud_text(0x800E952C, 0x800E97EC, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, (255 - fade) & 0xFF);
        hud_text(A_INTRO_BANNER_NODES, A_INTRO_BANNER_SPRITES, 240, 100, 0.5f, 0.5f, 2.0f, 1.5f, 255, 255, 255, 0);
    } else {
        // The end: hide the four quads (display record flag 0x80), in the original's order 0, 2, 1, 3.
        u32 disp = mem_u32(A_INTRO_BANNER_NODES + 20);
        mem_w32(disp, mem_u32(disp) | 0x80);
        disp = mem_u32(A_INTRO_BANNER_SHADOW_NODES + 20);
        mem_w32(disp, mem_u32(disp) | 0x80);
        disp = mem_u32(0x800E952C + 20);
        mem_w32(disp, mem_u32(disp) | 0x80);
        u32 last_disp = mem_u32(0x800E96E4 + 20);
        u32 last_flags = mem_u32(last_disp);
        mem_w16(A_PLAY_LOCK, 0);       // 0x800F9A9C: s16, cleared when the banner ends
        mem_w16(A_INTRO_BANNER_STEP, 0xFFFF);  // the counter: -1, the banner done
        mem_w16(A_PANELS_ON, 1);       // 0x800F9AFA: s16, the panels may be drawn (hud_draw_all)
        mem_w32(last_disp, last_flags | 0x80);
        return;
    }
    mem_w16(A_INTRO_BANNER_STEP, (u16)(mem_u16(A_INTRO_BANNER_STEP) + 1));
}

// N64 0x80011BB4: sets up the loose objects' models: eleven scenery objects and six
// one-part ones from the tables at 0x80036D40-0x80036DE0, a 64-byte quad of four vertices (0x8005B218), 26 texture /
// palette pairs (0x8005B220, files 999-1024 with palettes 986-997, then 998) with each palette turned to IA16 from
// channel 1, then two sets of four render nodes (0x8005A3C0 and 0x8005A730, 220 bytes each), both kind 3 and bound
// to the first object, their display records flagged 0x80. With the first set it clears the four object model
// records (A_OBJ_MODELS, 92 bytes: +0 = 0, +2 / +3 = -1, +4..+C = 0.0, +10..+18 = 0), the byte 0x8005AAAC + 16 i and
// gives each three 512-byte buffers (0x8005AAA0 + 16 i); with the second it sets the byte pairs 0x80070478 + 2 i to
// (-1, 2).
// No Mercy: arena_props_build (0x80023E9C). The same job with more models and objects; the ring, pool and small-quad
// groups there are not here.
void arena_props_build() {
    mem_w32(0x8005AAE0, scenery_object(0x8005AAE8, 0x80036D40, 0x80036D44, 2));
    mem_w32(0x8005AB40, scenery_object(0x8005AB48, 0x80036D40, 0x80036D48, 2));
    mem_w32(0x8005ABA0, scenery_object(0x8005ABA8, 0x80036D4C, 0x80036D54, 3));
    mem_w32(0x8005AC2C, scenery_object(0x8005AC30, 0x80036D5C, 0x80036D64, 3));
    mem_w32(0x8005ACB4, scenery_object(0x8005ACB8, 0x80036D6C, 0x80036D74, 3));
    mem_w32(0x8005AD3C, scenery_object(0x8005AD40, 0x80036D7C, 0x80036D84, 3));
    mem_w32(0x8005ADC4, scenery_object(0x8005ADC8, 0x80036D94, 0x80036D9C, 3));
    mem_w32(0x8005AE4C, scenery_object(0x8005AE50, 0x80036D8C, 0x80036D90, 2));
    mem_w32(0x8005AEA8, scenery_object(0x8005AEB0, 0x80036DA4, 0x80036DB4, 7));
    mem_w32(0x8005AFE4, scenery_object(0x8005AFE8, 0x80036DC4, 0x80036DCC, 3));
    mem_w32(0x8005B06C, scenery_object(0x8005B070, 0x80036DC4, 0x80036DD4, 3));
    // Six one-part objects (44-byte part records from 0x8005B110), one file, palettes s16[6] at 0x80036DE0.
    for (u32 i = 0; i < 6; i++)
        mem_w32(0x8005B0F8 + 4 * i, scenery_object(0x8005B110 + 44 * i, 0x80036DDC, 0x80036DE0 + 2 * i, 1));

    // A quad of four vertices (+-40), texture coordinates 16..1007 by 15..1008, black, alpha 255.
    const u32 quad = heap_alloc(64);
    mem_w32(0x8005B218, quad);
    vtx_set_xy(quad, -40, -40, 16, 1008, 0, 0, 0, 255);
    vtx_set_xy(quad + 16, 40, -40, 1007, 1008, 0, 0, 0, 255);
    vtx_set_xy(quad + 32, -40, 40, 16, 15, 0, 0, 0, 255);
    vtx_set_xy(quad + 48, 40, 40, 1007, 15, 0, 0, 0, 255);

    // 26 texture / palette pairs (8 bytes each from 0x8005B220).
    for (u32 i = 0; i < 26; i++) {
        const u32 pair = 0x8005B220 + 8 * i;
        if (i < 12)
            tex_pair_load(pair, (s16)(999 + i), (s16)(986 + i));
        else
            tex_pair_load(pair, (s16)(999 + i), 998);
        tlut_channel_to_ia16(mem_u32(0x8005B224 + 8 * i), 1);
    }

    // The four object nodes and their model records.
    for (u32 i = 0; i < 4; i++) {
        const u32 node = 0x8005A3C0 + 220 * i;
        node_init(node, 3, 0.0f, 0.0f, 0.0f);
        node_bind_model_ex(node, 0x8005AAE8, mem_u32(0x8005AAE0), 0);
        draw_list_add_unique(node);
        const u32 disp = mem_u32(node + 20);
        mem_w32(disp, mem_u32(disp) | 0x80);
        const u32 obj = A_OBJ_MODELS + 92 * i;
        mem_w8(obj + 0x0, 0);
        mem_w8(obj + 0x3, 0xFF);
        mem_w8(obj + 0x2, 0xFF);
        mem_w32(obj + 0x10, 0);
        mem_w32(obj + 0x14, 0);
        mem_w32(obj + 0x18, 0);
        mem_wf32(obj + 0x4, 0.0f);
        mem_wf32(obj + 0x8, 0.0f);
        mem_wf32(obj + 0xC, 0.0f);
        mem_w8(0x8005AAAC + 16 * i, 0);  // u8 in a 16-byte record per object
        for (u32 j = 0; j < 3; j++)
            mem_w32(0x8005AAA0 + 16 * i + 4 * j, heap_alloc(512));  // three 512-byte buffers per object
    }

    // A second set of four nodes on the same object.
    for (u32 i = 0; i < 4; i++) {
        const u32 node = 0x8005A730 + 220 * i;
        node_init(node, 3, 0.0f, 0.0f, 0.0f);
        node_bind_model_ex(node, 0x8005AAE8, mem_u32(0x8005AAE0), 0);
        draw_list_add_unique(node);
        const u32 disp = mem_u32(node + 20);
        mem_w32(disp, mem_u32(disp) | 0x80);
        mem_w8(0x80070478 + 2 * i, 0xFF);  // byte pair per node: (-1, 2)
        mem_w8(0x80070479 + 2 * i, 2);
    }
}

// N64 0x80091748: animates the second pop-up message: a node and its shadow at (240, 194), anchors 0.5 / 0.5,
// scale 1.2, by `step`. Returns 1 when the node is hidden or the pop-up is over (both hidden then), else 0.
// - 0-5: both white, alpha 95 + 32 x step.
// - 6-8: both opaque white.
// - 9-17: the shadow tints from white to red (green and blue ~(30 x (step - 9))).
// - 18-77: the shadow opaque red.
// - 78-80: the shadow opaque white again; 81-89 tints to red again; 90-119 opaque red.
// - 120-122: both fade (alpha ~(90 x (step - 120))), the shadow red.
// - 123 on: both at alpha 0 (the shadow red), both hidden, returns 1.
s32 hud_timed_popup_animate(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, s16 step) {
    // +20: the node's display word pointer (0x80: hidden)
    if (mem_u32(mem_u32(node + 20)) & 0x80)
        return 1;
    s32 frame = step;
    const f32 half = 0.5f;
    const f32 scale = 1.2f;  // 0x3F99999A
    if (frame < 6) {
        u8 alpha = (u8)(frame * 32 + 95);
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, alpha);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 255, 255, alpha);
    } else if (frame < 9) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
    } else if (frame < 18) {
        u8 tint = (u8)~(30 * (frame - 9));
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, tint, tint, 255);
    } else if (frame < 78) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, 255);
    } else if (frame < 81) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
    } else if (frame < 90) {
        u8 tint = (u8)~(30 * (frame - 81));
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, tint, tint, 255);
    } else if (frame < 120) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, 255);
    } else if (frame < 123) {
        u8 alpha = (u8)~(90 * (frame - 120));
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, alpha);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, alpha);
    } else {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 0);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, 0);
        u32 display = mem_u32(node + 20);
        mem_w32(display, mem_u32(display) | 0x80);
        u32 shadow_display = mem_u32(shadow_node + 20);
        mem_w32(shadow_display, mem_u32(shadow_display) | 0x80);
        return 1;
    }
    return 0;
}

// N64 0x80091CB4: puts up two node pairs (0x800E9450 / 0x800E9608, 220 bytes apart) at (240, 100), anchors and
// scale 0.5, both shown but drawn at alpha 0: the node white with sprites from 0x800E97C0, the shadow red with
// sprites from 0x800E9818 (44 bytes apart); then clears 0x800E9870.
void hud_intro_banner_start() {
    for (u32 i = 0; i < 2; i++) {
        u32 node = A_INTRO_BANNER_NODES + 220 * i;
        u32 shadow = A_INTRO_BANNER_SHADOW_NODES + 220 * i;
        u32 display = mem_u32(0x800E9464 + 220 * i);  // node +0x14: its display word pointer
        mem_w32(display, mem_u32(display) & ~0x80u);
        u32 shadow_display = mem_u32(0x800E961C + 220 * i);  // shadow +0x14
        mem_w32(shadow_display, mem_u32(shadow_display) & ~0x80u);
        hud_text(node, A_INTRO_BANNER_SPRITES + 44 * i, 240, 100, 0.5f, 0.5f, 0.5f, 0.5f, 255, 255, 255, 0);
        hud_text(shadow, A_INTRO_BANNER_SHADOW_SPRITES + 44 * i, 240, 100, 0.5f, 0.5f, 0.5f, 0.5f, 255, 0, 0, 0);
    }
    mem_w16(A_INTRO_BANNER_STEP, 0);  // s16, cleared with the pairs (read elsewhere)
}
}  // namespace revenge
