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

// N64 0x80093D18: one frame of a two-part result pop-up: `node` / `sprite` drawn white, `shadow_node` /
// `shadow_sprite` in (111, 0, 31), anchors 0.5 / -0.2 (f32 0x800E68D8..), scale 1.5, by `step`. Returns 1 when the
// node is hidden (nothing drawn) or the pop-up is over (both hidden then), else 0.
// - 0-7: the two slide in from the sides at y 90: x = 35 x step - 36 and 516 - 35 x step.
// - 8-12: x = 240 -/+ the u8 table 0x800E6658[step] (the bounce), y 90.
// - 13-14: both at (240, 90).
// - 15-16: they part: (282 - 3 x step, 132 - 3 x step) and (212 + 2 x step, 48 + 3 x step).
// - 17-20: the node at (237, 88), the shadow at (243, 92), both white.
// - 21-29: the shadow fades from white to (591 - 16 x step, 885 - 30 x step, 780 - 25 x step).
// - 30-53: the shadow in (111, 0, 31).
// - 54-56: both at alpha 5115 - 90 x step (low byte).
// - 57 on: both at alpha 0, both hidden, returns 1.
s32 hud_popup_slide_animate(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, s16 step) {
    s32 over = 1;  // sp+76
    // +20: the node's display word pointer
    if (mem_u32(mem_u32(node + 20)) & node_display::Hidden)
        return over;
    over = 0;
    if (step < 8) {
        s32 slide = step * 35;
        hud_text(node, sprite, (s16)(slide - 36), 90, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, (s16)(516 - slide), 90, 0.5f, -0.2f, 1.5f, 1.5f, 111, 0, 31, 255);
    } else if (step < 13) {
        // u8 bounce offsets by step (0x800E6658, read from step 8)
        hud_text(node, sprite, (s16)(240 - mem_u8(0x800E6658 + step)), 90, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255,
                 255);
        hud_text(shadow_node, shadow_sprite, (s16)(mem_u8(0x800E6658 + step) + 240), 90, 0.5f, -0.2f, 1.5f, 1.5f,
                 111, 0, 31, 255);
    } else if (step < 15) {
        hud_text(node, sprite, 240, 90, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 90, 0.5f, -0.2f, 1.5f, 1.5f, 111, 0, 31, 255);
    } else if (step < 17) {
        s32 offset = step * 3;
        hud_text(node, sprite, (s16)(282 - offset), (s16)(132 - offset), 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, (s16)(step * 2 + 212), (s16)(offset + 48), 0.5f, -0.2f, 1.5f, 1.5f, 111,
                 0, 31, 255);
    } else if (step < 21) {
        hud_text(node, sprite, 237, 88, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 243, 92, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
    } else if (step < 30) {
        hud_text(node, sprite, 237, 88, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 243, 92, 0.5f, -0.2f, 1.5f, 1.5f, (u8)(591 - step * 16),
                 (u8)(885 - step * 30), (u8)(780 - step * 25), 255);
    } else if (step < 54) {
        hud_text(node, sprite, 237, 88, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 243, 92, 0.5f, -0.2f, 1.5f, 1.5f, 111, 0, 31, 255);
    } else if (step < 57) {
        u8 alpha = (u8)(5115 - step * 90);
        hud_text(node, sprite, 237, 88, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, alpha);
        hud_text(shadow_node, shadow_sprite, 243, 92, 0.5f, -0.2f, 1.5f, 1.5f, 111, 0, 31, alpha);
    } else {
        hud_text(node, sprite, 237, 88, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 0);
        hud_text(shadow_node, shadow_sprite, 243, 92, 0.5f, -0.2f, 1.5f, 1.5f, 111, 0, 31, 0);
        u32 display = mem_u32(node + 20);
        mem_w32(display, mem_u32(display) | node_display::Hidden);
        u32 shadow_display = mem_u32(shadow_node + 20);
        mem_w32(shadow_display, mem_u32(shadow_display) | node_display::Hidden);
        over = 1;
    }
    return over;
}

// N64 0x800944F8: animates the timed pop-up message: a node and its shadow at (240, 194), anchors 0.5 / 0.5,
// scale 1.2, by `step`. Returns 1 when the node is already hidden or the pop-up is over (both hidden then),
// else 0.
// Revenge: hud_timed_popup_animate (0x80091748). No difference found (the 1.2 is read from 0x800E6920..0x800E6940).
// - 0-5: both white, alpha 95 + 32 x step.
// - 6-8: both opaque white.
// - 9-17: the shadow tints from white to red (green and blue 525 - 30 x step, low byte).
// - 18-77: the shadow opaque red.
// - 78-80: the shadow opaque white again; 81-89 tints to red again (2685 - 30 x step); 90-119 opaque red.
// - 120-122: both fade (alpha 11055 - 90 x step, low byte), the shadow red.
// - 123 on: both at alpha 0 (the shadow red), both hidden, returns 1.
s32 hud_timed_popup_animate(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, s16 step) {
    // +20: the node's display word pointer (0x80: hidden)
    if (mem_u32(mem_u32(node + 20)) & node_display::Hidden)
        return 1;
    s32 frame = step;
    const f32 half = 0.5f;
    const f32 scale = 1.2f;  // 0x3F99999A, from 0x800E6920 (one copy per branch)
    if (frame < 6) {
        u8 alpha = (u8)(frame * 32 + 95);
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, alpha);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 255, 255, alpha);
    } else if (frame < 9) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
    } else if (frame < 18) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        u8 tint = (u8)(525 - frame * 30);  // reloads step after the first call
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, tint, tint, 255);
    } else if (frame < 78) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, 255);
    } else if (frame < 81) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
    } else if (frame < 90) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        u8 tint = (u8)(2685 - frame * 30);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, tint, tint, 255);
    } else if (frame < 120) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, 255);
    } else if (frame < 123) {
        u8 alpha = (u8)(11055 - frame * 90);
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, alpha);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, alpha);
    } else {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 0);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, 0);
        u32 display = mem_u32(node + 20);
        mem_w32(display, mem_u32(display) | node_display::Hidden);
        u32 shadow_display = mem_u32(shadow_node + 20);
        mem_w32(shadow_display, mem_u32(shadow_display) | node_display::Hidden);
        return 1;
    }
    return 0;
}

// N64 0x80094B78: puts up two node pairs (0x800EDA28 / 0x800EDBE0, 220 bytes apart) at (240, 100), anchors and
// scale 0.5, both shown but drawn at alpha 0: the node white with sprites from 0x800EDD98, the shadow red with
// sprites from 0x800EDE10 (40 bytes apart); then clears 0x800EDE88. (The intro banner start, despite the name.)
// Revenge: hud_intro_banner_start (0x80091CB4). Sprite records are 40 bytes apart (44 in Revenge); otherwise no
// difference found.
void hud_intro_banner_start() {
    for (u32 i = 0; i < 2; i++) {
        u32 node = A_INTRO_BANNER_NODES + 220 * i;
        u32 shadow_node = A_INTRO_BANNER_SHADOW_NODES + 220 * i;
        u32 display = mem_u32(node + 20);  // node +0x14: its display word pointer
        mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
        u32 shadow_display = mem_u32(shadow_node + 20);
        mem_w32(shadow_display, mem_u32(shadow_display) & ~(u32)node_display::Hidden);
        hud_text(node, A_INTRO_BANNER_SPRITES + 40 * i, 240, 100, 0.5f, 0.5f, 0.5f, 0.5f, 255, 255, 255, 0);
        hud_text(shadow_node, A_INTRO_BANNER_SHADOW_SPRITES + 40 * i, 240, 100, 0.5f, 0.5f, 0.5f, 0.5f, 255, 0, 0, 0);
    }
    mem_w16(A_INTRO_BANNER_STEP, 0);  // s16, cleared with the pairs (Revenge's A_INTRO_BANNER_STEP)
}

// N64 0x800952EC: builds every HUD node, sprite and texture for the match, then lays out the panels.
// - The panel count (u8 0x800EFE80) = `wrestler_count`; texts_init (heap buffers and files 1, 2 ... for the
//   HUD text); s16 0x800EFE84 = 0, 0x800EFE86 = 1, 0x800EFE88 = 0.
// - Five image nodes 0x800EBEB0 (220 apart) by hud_node_init; eleven texture pairs 0x800EC300 (8 apart) from files
//   633.. with palette 632.
// - Pin count: three sprite pairs 0x800EC518 / 0x800EC590 (files 649.. / 645.., palettes 648 / 644) and nodes
//   0x800EC438, 0x800EC358.
// - Count-out digits: two digits of ten sprite pairs 0x800EC980 / 0x800ECCA0 (400 apart per digit; files 662.. /
//   652..) and nodes 0x800EC7C8 / 0x800EC610 (220 apart).
// - Messages: two sprite pairs 0x800ED190 / 0x800ED1E0 (file table 0x800E65FC + 1 / itself, palettes 629 / 628,
//   channel 2), nodes 0x800ED0B0, 0x800ECFD0.
// - Result message: seven sprite pairs 0x800ED3F8 / 0x800ED510 (file tables 0x800E652C / 0x800E651C), nodes
//   0x800ED318, 0x800ED238; kind 0x800ED628 = -1, timer 0x800ED62A = 0.
// - Second pop-up: seven sprite pairs 0x800ED7F0 / 0x800ED908 (file table 0x800E654C, textured only where the entry
//   is >= 0), nodes 0x800ED710, 0x800ED630; index 0x800EDA20 = -1.
// - Banner: three sprite pairs 0x800EDD98 / 0x800EDE10 (file table 0x800E6600), nodes 0x800EDBE0, 0x800EDCBC,
//   0x800EDA28, 0x800EDB04; its counter 0x800EDE88 = -1.
// - 21 texture pairs 0x800EE200 (files 672.., palette 693); four sprites 0x800EE2A8 with nodes 0x800EDE90 and bytes
//   0x800EE348 = -1.
// - Texture pairs 0x800EE6F0 (631 / 630), 0x800EEB08 (2872 / 2871), 0x800EEB10 (2874 / 2873); five at 0x800EEFC8
//   from the s16 table 0x800E6630 (file + 1 / file); eight at 0x800EF810 (files 619.., palette 627).
// - Per wrestler panel i (0-3): sprite 0x800EE6F8 bound to 0x800EE6F0, node 0x800EE380; sprite 0x800EF400, nodes
//   0x800EF090 and 0x800EE798; sprites 0x800EEB18 (bound to 0x800EEB08) and 0x800EEBB8 (bound to 0x800EEB10);
//   sprite 0x800EEFF0, node 0x800EEC58, and when the slot holds a wrestler the sprite is bound to the pair
//   0x800EEFC8 + 8 x its g_slot_pad; sprite 0x800EF850, node 0x800EF4A0; byte 0x800EF8F0 + i = -1; node 0x800EF8F8
//   initialised (kind 5) only; word 0x800EFC68 + 4i = 0. Sprites 40 apart, nodes 220 apart.
// - hud_layout.
void hud_init(u8 wrestler_count) {
    mem_w8(A_HUD_PANEL_COUNT, wrestler_count);  // u8: the HUD panel count
    texts_init();
    mem_w16(A_RESULT_SHOWN, 0);
    mem_w16(A_PLAY_LOCK, 1);
    mem_w16(A_PANELS_ON, 0);  // s16: panels on (set when the banner ends)
    for (u32 node = A_HUD_CLOCK_NODES; node < 0x800EC2FC; node += 220)
        hud_node_init(node);
    for (s32 i = 0; i < 11; i++)
        tex_pal_load(A_DIGIT_GLYPHS + 8 * i, (s16)(633 + i), 632);
    // The pin count.
    for (s32 i = 0; i < 3; i++) {
        hud_sprite_alloc(A_HUD_PIN_SPRITES + 40 * i);
        hud_sprite_set_texture(A_HUD_PIN_SPRITES + 40 * i, (s16)(649 + i), 648, 0);
        hud_sprite_alloc(A_HUD_PIN_SHADOW_SPRITES + 40 * i);
        hud_sprite_set_texture(A_HUD_PIN_SHADOW_SPRITES + 40 * i, (s16)(645 + i), 644, 0);
    }
    hud_node_build(A_HUD_PIN_SHADOW_NODE);
    hud_node_build(A_HUD_PIN_NODE);
    // The count-out digits (tens, ones).
    u32 shadow_node = A_CO_SHADOW_NODES;
    u32 sprites = A_CO_SPRITES;
    u32 shadow_sprites = A_CO_SHADOW_SPRITES;
    for (u32 node = A_CO_NODES; node < A_CO_SHADOW_NODES; node += 220) {
        for (s32 i = 0; i < 10; i++) {
            hud_sprite_alloc(sprites + 40 * i);
            hud_sprite_set_texture(sprites + 40 * i, (s16)(662 + i), 648, 0);
            hud_sprite_alloc(shadow_sprites + 40 * i);
            hud_sprite_set_texture(shadow_sprites + 40 * i, (s16)(652 + i), 644, 0);
        }
        hud_node_build(shadow_node);
        hud_node_build(node);
        sprites += 400;
        shadow_sprites += 400;
        shadow_node += 220;
    }
    // The rope break / near fall messages: s16 file numbers at 0x800E65FC (2).
    for (s32 i = 0; i < 2; i++) {
        hud_sprite_alloc(A_HUD_MSG_SPRITES + 40 * i);
        hud_sprite_alloc(A_HUD_MSG_SHADOW_SPRITES + 40 * i);
        hud_sprite_set_texture(A_HUD_MSG_SPRITES + 40 * i, (s16)(mem_s16(0x800E65FC + 2 * i) + 1), 629, 2);
        hud_sprite_set_texture(A_HUD_MSG_SHADOW_SPRITES + 40 * i, mem_s16(0x800E65FC + 2 * i), 628, 2);
    }
    hud_node_build(A_HUD_MSG_SHADOW_NODE);
    hud_node_build(A_HUD_MSG_NODE);
    // The result message: s16 file numbers at 0x800E652C / 0x800E651C (7 each).
    for (s32 i = 0; i < 7; i++) {
        hud_sprite_alloc(A_RESULT_MSG_SPRITES + 40 * i);
        hud_sprite_set_texture(A_RESULT_MSG_SPRITES + 40 * i, mem_s16(0x800E652C + 2 * i), 648, 0);
        hud_sprite_alloc(A_RESULT_MSG_SHADOW_SPRITES + 40 * i);
        hud_sprite_set_texture(A_RESULT_MSG_SHADOW_SPRITES + 40 * i, mem_s16(0x800E651C + 2 * i), 644, 0);
    }
    hud_node_build(A_RESULT_MSG_SHADOW_NODE);
    hud_node_build(A_RESULT_MSG_NODE);
    mem_w16(A_RESULT_MSG_KIND, result_msg::None);  // s16: the result message kind
    mem_w16(A_RESULT_MSG_DELAY, 0);       // s16: its delay
    // The second pop-up: s16 file numbers at 0x800E654C (7; negative: no texture).
    for (s32 i = 0; i < 7; i++) {
        hud_sprite_alloc(A_CLOCK_EVENT_SPRITES + 40 * i);
        hud_sprite_alloc(A_CLOCK_EVENT_LAYER_SPRITES + 40 * i);
        s16 file = mem_s16(0x800E654C + 2 * i);
        if (file >= 0) {
            hud_sprite_set_texture(A_CLOCK_EVENT_SPRITES + 40 * i, (s16)(file + 1), 648, 0);
            hud_sprite_set_texture(A_CLOCK_EVENT_LAYER_SPRITES + 40 * i, mem_s16(0x800E654C + 2 * i), 644, 0);
        }
    }
    hud_node_build(A_CLOCK_EVENT_LAYER_NODE);
    hud_node_build(A_CLOCK_EVENT_NODE);
    mem_w16(A_CLOCK_EVENT, 0xFFFF);  // s16: the second pop-up's index, -1 none
    // The match-start banner: s16 file numbers at 0x800E6600 (3).
    for (s32 i = 0; i < 3; i++) {
        hud_sprite_alloc(A_INTRO_BANNER_SPRITES + 40 * i);
        hud_sprite_set_texture(A_INTRO_BANNER_SPRITES + 40 * i, (s16)(mem_s16(0x800E6600 + 2 * i) + 1), 648, 0);
        hud_sprite_alloc(A_INTRO_BANNER_SHADOW_SPRITES + 40 * i);
        hud_sprite_set_texture(A_INTRO_BANNER_SHADOW_SPRITES + 40 * i, mem_s16(0x800E6600 + 2 * i), 644, 0);
    }
    hud_node_build(A_INTRO_BANNER_SHADOW_NODES);
    hud_node_build(A_INTRO_BANNER_SHADOW_NODE_1);
    hud_node_build(A_INTRO_BANNER_NODES);
    hud_node_build(A_INTRO_BANNER_NODE_1);
    mem_w16(A_INTRO_BANNER_STEP, 0xFFFF);  // s16: the banner's frame counter, -1 off
    for (s32 i = 0; i < 21; i++)
        tex_pal_load(A_HITS_LEFT_PAIRS + 8 * i, (s16)(672 + i), 693);
    for (s32 i = 0; i < 4; i++) {
        hud_sprite_alloc(A_HITS_LEFT_SPRITES + 40 * i);
        hud_node_build(A_HITS_LEFT_NODES + 220 * i);
        mem_w8(A_HITS_LEFT_SHOWN + i, 0xFF);  // s8 per panel: -1
    }
    tex_pal_load(A_FRAME_PAIR, 631, 630);
    tex_pal_load(A_BADGE_SPECIAL_PAIR, 2872, 2871);
    tex_pal_load(A_BADGE_EMPTY_PAIR, 2874, 2873);
    for (u32 i = 0; i < 5; i++) {
        s16 file = mem_s16(0x800E6630 + 2 * i);  // s16 palette file numbers (the texture is the next file)
        tex_pal_load(A_MARK_PAIRS + 8 * i, (s16)(file + 1), file);
    }
    for (s32 i = 0; i < 8; i++)
        tex_pal_load(A_HUD_PAIRS_EF810 + 8 * i, (s16)(619 + i), 627);
    // The four wrestler panels.
    for (s32 i = 0; i < 4; i++) {
        hud_sprite_alloc(A_FRAME_SPRITES + 40 * i);
        node_set_xy(A_FRAME_SPRITES + 40 * i, A_FRAME_PAIR);
        hud_node_build(A_FRAME_NODES + 220 * i);
        hud_sprite_alloc(A_BAR_SPRITES + 40 * i);
        hud_node_build(A_BAR_NODES + 220 * i);
        hud_node_build(A_BADGE_NODES + 220 * i);
        hud_sprite_alloc(A_BADGE_SPECIAL_SPRITES + 40 * i);
        node_set_xy(A_BADGE_SPECIAL_SPRITES + 40 * i, A_BADGE_SPECIAL_PAIR);
        hud_sprite_alloc(A_BADGE_EMPTY_SPRITES + 40 * i);
        node_set_xy(A_BADGE_EMPTY_SPRITES + 40 * i, A_BADGE_EMPTY_PAIR);
        hud_sprite_alloc(A_MARK_SPRITES + 40 * i);
        hud_node_build(A_MARK_NODES + 220 * i);
        if (mem_s32(A_ROSTER_SLOTS + 4 * i) > 0)  // the slot holds a wrestler: its controller's pair
            node_set_xy(A_MARK_SPRITES + 40 * i, A_MARK_PAIRS + 8 * mem_s32(A_SLOT_PAD + 4 * i));
        hud_sprite_alloc(A_HUD_SPRITES_EF850 + 40 * i);
        hud_node_build(0x800EF4A0 + 220 * i);
        mem_w8(0x800EF8F0 + i, 0xFF);  // s8 per panel: -1
        node_init(A_SLOT_TEXT_NODES + 220 * i, 5, 0.0f, 0.0f, 0.0f);
        mem_w32(A_SLOT_TEXTS + 4 * i, 0);  // u32 per panel: cleared
    }
    hud_layout();
}
}  // namespace wt
