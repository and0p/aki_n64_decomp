// wt_hud_bars.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_hud_bars.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x80094CAC: plays the match-start banner on four image quads (nodes 0x800EDA28 / 0x800EDBE0 and
// 0x800EDB04 / 0x800EDCBC, 220 apart; sprites 40 bytes apart). Not the health / spirit bars its name says.
// - Frame counter s16 0x800EDE88 (negative: nothing). It counts up by one each frame until frame 45.
// - Frame 0: sounds 0 and 69.
// - Frames 0-5: clears the slide speed f32 0x800EFE8C; quads 0 (white) and 2 (red) shrink in from scale
//   3.0 - 0.33 * frame, alpha 95 + 32 * frame.
// - Frames 6-8: both at scale 1.5, opaque, quad 2 white.
// - Frames 9-17: quad 2 fades from white back to red (green / blue 525 - 30 * frame).
// - Frames 18-32: quad 0 white, quad 2 red.
// - Frames 33-44: the slide speed grows by slide_frame = frame - 33 a frame; quads 0 / 2 (white / red) slide left
//   to x = 240 - slide_frame * speed and quads 1 / 3 slide right to x = 240 + slide_frame * speed, all at
//   alpha 127.
// - Frame 45 on: hides the four quads (display record flag 0x80), sets the counter to -1, clears s16 0x800EFE86
//   and sets s16 0x800EFE88 to 1.
// Revenge: hud_banner_play (0x80091DF4). The same role (the banner that opens the match and then lets the panels
// draw), a different sequence: Revenge cross-fades four quads at a fixed place over 24 frames (sounds 2 and 76 at
// frame 16); here two quads zoom in, flash and split into four that slide apart over 45 frames, with a speed
// global Revenge does not have.
void hud_banner_play() {
    // 0x800EDE88: s16, the banner's frame counter.
    if (mem_s16(A_INTRO_BANNER_STEP) < 0)
        return;
    if (mem_s16(A_INTRO_BANNER_STEP) == 0) {
        host_sfx(0);   // sfx_play (0x8000D978)
        host_sfx(69);  // sfx_play
    }
    s32 frame = mem_s16(A_INTRO_BANNER_STEP);
    if (frame < 6) {
        mem_wf32(0x800EFE8C, 0.0f);  // f32: the slide speed of frames 33-44
        // Constant 0.33 (f64) at 0x800E6948.
        f32 scale = (f32)(3.0 - (f64)frame * 0.33);
        hud_text(A_INTRO_BANNER_NODES, A_INTRO_BANNER_SPRITES, 240, 100, 0.5f, 0.5f, scale, scale, 255, 255, 255,
                 (u8)(frame * 32 + 95));
        frame = mem_s16(A_INTRO_BANNER_STEP);
        // Constant 0.33 (f64) at 0x800E6950.
        scale = (f32)(3.0 - (f64)frame * 0.33);
        hud_text(A_INTRO_BANNER_SHADOW_NODES, A_INTRO_BANNER_SHADOW_SPRITES, 240, 100, 0.5f, 0.5f, scale, scale, 255, 0, 0, (u8)(frame * 32 + 95));
    } else if (frame < 9) {
        hud_text(A_INTRO_BANNER_NODES, 0x800EDDC0, 240, 100, 0.5f, 0.5f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(A_INTRO_BANNER_SHADOW_NODES, 0x800EDE38, 240, 100, 0.5f, 0.5f, 1.5f, 1.5f, 255, 255, 255, 255);
    } else if (frame < 18) {
        hud_text(A_INTRO_BANNER_NODES, 0x800EDDC0, 240, 100, 0.5f, 0.5f, 1.5f, 1.5f, 255, 255, 255, 255);
        u8 fade = (u8)(525 - mem_s16(A_INTRO_BANNER_STEP) * 30);
        hud_text(A_INTRO_BANNER_SHADOW_NODES, 0x800EDE38, 240, 100, 0.5f, 0.5f, 1.5f, 1.5f, 255, fade, fade, 255);
    } else if (frame < 33) {
        hud_text(A_INTRO_BANNER_NODES, 0x800EDDC0, 240, 100, 0.5f, 0.5f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(A_INTRO_BANNER_SHADOW_NODES, 0x800EDE38, 240, 100, 0.5f, 0.5f, 1.5f, 1.5f, 255, 0, 0, 255);
    } else if (frame < 45) {
        f32 slide_frame = (f32)(frame - 33);
        f32 speed = mem_f32(0x800EFE8C) + slide_frame;
        f32 x = 240.0f - slide_frame * speed;
        mem_wf32(0x800EFE8C, speed);
        hud_text(A_INTRO_BANNER_NODES, 0x800EDDC0, (s16)(s32)x, 100, 0.5f, 0.5f, 1.5f, 1.5f, 255, 255, 255, 127);
        slide_frame = (f32)(mem_s16(A_INTRO_BANNER_STEP) - 33);
        x = 240.0f - slide_frame * mem_f32(0x800EFE8C);
        hud_text(A_INTRO_BANNER_SHADOW_NODES, 0x800EDE38, (s16)(s32)x, 100, 0.5f, 0.5f, 1.5f, 1.5f, 255, 0, 0, 127);
        slide_frame = (f32)(mem_s16(A_INTRO_BANNER_STEP) - 33);
        x = slide_frame * mem_f32(0x800EFE8C) + 240.0f;
        hud_text(A_INTRO_BANNER_NODE_1, 0x800EDDE8, (s16)(s32)x, 100, 0.5f, 0.5f, 1.5f, 1.5f, 255, 255, 255, 127);
        slide_frame = (f32)(mem_s16(A_INTRO_BANNER_STEP) - 33);
        x = slide_frame * mem_f32(0x800EFE8C) + 240.0f;
        hud_text(A_INTRO_BANNER_SHADOW_NODE_1, 0x800EDE60, (s16)(s32)x, 100, 0.5f, 0.5f, 1.5f, 1.5f, 255, 0, 0, 127);
    } else {
        // The end: hide the four quads (display record flag 0x80), in the original's order 0, 2, 1, 3.
        u32 disp = mem_u32(A_INTRO_BANNER_NODES + 20);
        mem_w32(disp, mem_u32(disp) | node_display::Hidden);
        disp = mem_u32(A_INTRO_BANNER_SHADOW_NODES + 20);
        mem_w32(disp, mem_u32(disp) | node_display::Hidden);
        disp = mem_u32(A_INTRO_BANNER_NODE_1 + 20);  // read as 0x800EDA28 + 240
        mem_w32(disp, mem_u32(disp) | node_display::Hidden);
        disp = mem_u32(A_INTRO_BANNER_SHADOW_NODE_1 + 20);  // read as 0x800EDBE0 + 240
        mem_w32(disp, mem_u32(disp) | node_display::Hidden);
        mem_w16(A_INTRO_BANNER_STEP, 0xFFFF);  // the counter: -1, the banner done
        mem_w16(A_PLAY_LOCK, 0);       // s16, cleared when the banner ends (Revenge's 0x800F9A9C)
        mem_w16(A_PANELS_ON, 1);       // s16, set when the banner ends (Revenge's 0x800F9AFA, panels on)
        return;
    }
    mem_w16(A_INTRO_BANNER_STEP, (u16)(mem_u16(A_INTRO_BANNER_STEP) + 1));
}

// N64 0x800935E8: one frame of a count-out digit's pop-up (the tens or ones digit; `count` the count-out number).
// - node / sprite: the digit; shadow / shadow_sprite: its coloured shadow.
// - Returns 1 when the digit node is hidden or the pop-up has ended (both nodes hidden), else 0.
// Revenge: hud_countout_digit_popup (0x80091108). What differs:
// - Always placed at (x, 16): no test of a caption flag and no x - 160.
// - The 20-count option is u8 0x80061FE6 == 1.
// - Scale 1.2 (f32 0x800E68B8..), not 1.5.
// - Frames 6-29: the shadow keeps alpha 255 and tints by 255 - (255 - c) / 24 * (step - 6) per channel.
// - Frames 30..span+29: the shadow fades with the digit (same alpha), in its colour; the fade rate 255 / span is
//   converted signed (no unsigned fix-up), and the alpha's f32 -> u32 conversion gives 0xFFFFFFFF for negatives.
// - The shadow's colour: under the 20 count red from 19, yellow 16-18, else teal (0, 255, 175); under 10, red from
//   9, yellow 6-8. The hold `span` is 28 frames (counts below 15 / 5, and 20 / 10), 58 (15-17 / 5-7) or 88.
s32 hud_countout_digit_popup(u32 node, u32 sprite, u32 shadow, u32 shadow_sprite, f32 x, s16 step, s16 count) {
    s32 result = 1;
    u8 red = 0, green = 255, blue = 175;
    s32 n = count;
    s32 span;
    if (mem_u8(A_CO_TWENTY_FLAG) == 1) {  // count-out option: 1 = the 20 count
        if (n >= 19) {
            red = 255;
            green = 0;
            blue = 0;
        } else if (n >= 16) {
            red = 255;
            blue = 0;
        }
        if (n < 15 || n == 20)
            span = 28;
        else if (n < 18)
            span = 58;
        else
            span = 88;
    } else {
        if (n >= 9) {
            red = 255;
            green = 0;
            blue = 0;
        } else if (n >= 6) {
            red = 255;
            blue = 0;
        }
        if (n < 5 || n == 10)
            span = 28;
        else if (n < 8)
            span = 58;
        else
            span = 88;
    }
    if (mem_u32(mem_u32(node + 20)) & node_display::Hidden)  // the digit node hidden
        return result;
    result = 0;
    s32 frame = step;
    s16 left = (s16)(s32)x;
    s16 top = (s16)(s32)16.0f;
    if (frame < 6) {
        hud_text(node, sprite, left, top, 0.5f, 0.0f, 1.2f, 1.2f, 255, 255, 255, 255);
        hud_text(shadow, shadow_sprite, left, top, 0.5f, 0.0f, 1.2f, 1.2f, 255, 255, 255, 255);
        return result;
    }
    if (frame < 30) {
        hud_text(node, sprite, left, top, 0.5f, 0.0f, 1.2f, 1.2f, 255, 255, 255, 255);
        s32 tint_step = frame - 6;
        s32 tint_red = 255 - WT_DIV(255 - red, 24) * tint_step;
        s32 tint_green = 255 - WT_DIV(255 - green, 24) * tint_step;
        s32 tint_blue = 255 - WT_DIV(255 - blue, 24) * tint_step;
        hud_text(shadow, shadow_sprite, left, top, 0.5f, 0.0f, 1.2f, 1.2f, (u8)tint_red, (u8)tint_green,
                 (u8)tint_blue, 255);
        return result;
    }
    if (frame < span + 30) {
        f32 fade_rate = (f32)WT_DIV(255, span);
        f32 fade_frame = (f32)(frame - 30);
        u32 digit_alpha = hud_panel_f32_to_u32(255.0f - fade_frame * fade_rate);
        hud_text(node, sprite, left, top, 0.5f, 0.0f, 1.2f, 1.2f, 255, 255, 255, (u8)digit_alpha);
        u32 shadow_alpha = hud_panel_f32_to_u32(255.0f - fade_frame * fade_rate);
        hud_text(shadow, shadow_sprite, left, top, 0.5f, 0.0f, 1.2f, 1.2f, red, green, blue, (u8)shadow_alpha);
        return result;
    }
    hud_text(node, sprite, left, top, 0.5f, 0.0f, 1.2f, 1.2f, 255, 255, 255, 0);
    hud_text(shadow, shadow_sprite, left, top, 0.5f, 0.0f, 1.2f, 1.2f, red, green, blue, 0);
    u32 disp = mem_u32(node + 20);
    mem_w32(disp, mem_u32(disp) | node_display::Hidden);
    disp = mem_u32(shadow + 20);
    mem_w32(disp, mem_u32(disp) | node_display::Hidden);
    result = 1;
    return result;
}

}  // namespace wt
