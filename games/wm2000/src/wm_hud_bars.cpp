// wm_hud_bars.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud_bars.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800E53C4: one frame of a number pop-up: nodes = {number node, its sprite, shadow node, its sprite}.
// No Mercy: hud_name_plate (0x800DD340). No difference found (the 7.0 is the f64 at 0x8014F2F8).
// - Both nodes hidden (display record bit 0x80): over, returns 1.
// - Otherwise it draws both at x 240, y (s32)y, anchors 0.5 / -0.2, scale 2.0 x 1.5, the shadow with g = b = 0, by
//   `step`:
//   0-5   x scale 7 - step, alpha 95 + 32 * step; the number hidden, the shadow shown;
//   6-8   opaque; then the number shown, the shadow hidden (so for every step below 27);
//   9-17  the shadow's alpha 255 - 30 * (step - 9);
//   18-23 the shadow's alpha 0;
//   24-26 the number's alpha 255 - 90 * (step - 24), the shadow's 0;
//   27+   alpha 0, both hidden, returns 1.
// Returns 0 while it runs.
s32 hud_name_plate(const u32 *nodes, f32 y, s32 step) {
    u32 node = nodes[0], shadow = nodes[2];
    u32 sprite = nodes[1], shadow_sprite = nodes[3];
    if ((mem_u32(mem_u32(node + 0x14)) & 0x80) && (mem_u32(mem_u32(shadow + 0x14)) & 0x80))
        return 1;
    s32 done = 0;
    HudTextStyle style = {240, (s16)(s32)y, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255, 255};  // -0.2f: 0xBE4CCCCD
    s32 frame = (s16)step;
    if (frame < 6) {
        style.a = (u8)(frame * 32 + 95);
        style.scale_x = (f32)(7.0 - (f64)frame);
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        hud_text(shadow, shadow_sprite, &style);
        u32 disp = mem_u32(node + 0x14);
        mem_w32(disp, mem_u32(disp) | 0x80);  // hide the number
        disp = mem_u32(shadow + 0x14);
        mem_w32(disp, mem_u32(disp) & ~0x80u);  // show the shadow
        return done;
    }
    if (frame < 9) {
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 18) {
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        style.a = (u8)~(30 * (frame - 9));
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 27) {
        if (frame >= 24)
            style.a = (u8)~(90 * (frame - 24));
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        style.a = 0;
        hud_text(shadow, shadow_sprite, &style);
    } else {
        style.a = 0;
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        hud_text(shadow, shadow_sprite, &style);
        done = 1;
        u32 disp = mem_u32(node + 0x14);
        mem_w32(disp, mem_u32(disp) | 0x80);  // hide the number
        disp = mem_u32(shadow + 0x14);
        mem_w32(disp, mem_u32(disp) | 0x80);  // hide the shadow
        return done;
    }
    u32 disp = mem_u32(node + 0x14);
    mem_w32(disp, mem_u32(disp) & ~0x80u);  // show the number
    disp = mem_u32(shadow + 0x14);
    mem_w32(disp, mem_u32(disp) | 0x80);  // hide the shadow
    return done;
}

// N64 0x800E9110: shows the HUD panels: clears the hide bit (0x80) of the display records of two node sets, four
// slots each (220-byte nodes, the record pointer at +0x14): 0x80156A90 (+0x14 = 0x80156AA4, by the address shift
// No Mercy's panel frame nodes A_FRAME_NODES) and 0x80157B18 (+0x14 = 0x80157B2C, No Mercy's spirit bar nodes
// A_BAR_NODES).
// No Mercy: hud_message_tick (0x800DDAB4). Not the same function: this is No Mercy's hud_panels_show (0x800DFDCC),
// whose third node set (the name nodes, 0x80155B64) has no counterpart here; the next function, 0x800E9164, is already
// named hud_panels_hide.
void hud_panels_show() {
    for (u32 i = 0; i < 4; i++) {
        u32 frame_disp = mem_u32(A_FRAME_NODE_DISP + 220u * i);
        mem_w32(frame_disp, mem_u32(frame_disp) & ~0x80u);
        u32 bar_disp = mem_u32(A_BAR_NODE_DISP + 220u * i);
        mem_w32(bar_disp, mem_u32(bar_disp) & ~0x80u);
    }
}

// N64 0x800E4C94: plays HUD messages (the name is World Tour's; it draws no bars). Two parts:
// No Mercy: hud_messages_play (0x800DCC9C). What differs:
// - The scales ease toward 2.4 / 1.8 (No Mercy 2.0 / 1.5).
// - Bit 0x08000000 of a quad's last move word draws it with the shared fifth sprite 0x801586B8 in red (255, 0, 0)
//   instead of its own sprite and tint; in a texture change the same bit loads the texture into that shared sprite
//   (texture_load_bind, tint channel 0, textured header written inline) where No Mercy adds a file base (0x80158E94)
//   and loads the quad's own sprite.
// - No save / zero / restore of the main-segment word No Mercy holds at 0 during the script (0x80047EB0).
// - Part 1: each of the four message quads (36-byte records at 0x80158628) with frames left (+6) moves 1/steps of
//   the way to its targets: x, y and alpha in single precision, the scales in double. Alpha 0 hides its node
//   (0x801581E8 + 220 n); otherwise it is drawn (hud_text at x, y, anchors 0.5, its scales and alpha) and shown.
//   The frame count drops by one and the quad counts as active.
// - Part 2: the message script at A_MSG_PTR (u32 words, ended by 0): while the word's quad (bits 31-30) is idle:
//   a move (any of bits 0x070000FF): frames from bits 26-24 (n: 0 jumps there now, else 4n - 3), alpha bits 7-0,
//   x = bits 23-16 times 2, y bits 15-8; bit 28 restarts the x scale at 4.0, bit 29 the y scale at 3.0; the word is
//   kept in quad +0;
//   a sound (bits 29-27 all set): sfx_play(bits 21-8); bit 22 sets that voice's reverb to 30;
//   otherwise a texture change: bits 23-8 the file id, loaded only once the quad's node is hidden: a shown node is
//   hidden instead and the script waits for the next frame.
// - With the script at its end and no quad active, the message is cleared.
void hud_messages_play() {
    s32 active = 0;
    for (u32 i = 0; i < 4; i++) {
        u32 quad = A_MSG_SLOTS + 36 * i;
        u8 steps = mem_u8(quad + 6);
        if (!steps)
            continue;
        f32 x = mem_f32(quad + 16);
        mem_wf32(quad + 16, x + ((f32)mem_s16(quad + 8) - x) / (f32)(s32)steps);
        f32 y = mem_f32(quad + 20);
        mem_wf32(quad + 20, y + ((f32)mem_s16(quad + 10) - y) / (f32)(s32)mem_u8(quad + 6));
        f32 alpha = mem_f32(quad + 12);
        mem_wf32(quad + 12, alpha + ((f32)(s32)mem_u8(quad + 7) - alpha) / (f32)(s32)mem_u8(quad + 6));
        f64 scale_x = (f64)mem_f32(quad + 24);
        mem_wf32(quad + 24, (f32)(scale_x + (2.4 - scale_x) / (f64)(s32)mem_u8(quad + 6)));  // double 0x8014F2E8
        f64 scale_y = (f64)mem_f32(quad + 28);
        mem_wf32(quad + 28, (f32)(scale_y + (1.8 - scale_y) / (f64)(s32)mem_u8(quad + 6)));  // double 0x8014F2F0
        if (mem_f32(quad + 12) == 0.0f) {
            u32 disp = mem_u32(A_MSG_NODES + 220 * i + 20);  // the node's display record: bit 0x80 hides it
            mem_w32(disp, mem_u32(disp) | 0x80);
        } else {
            HudTextStyle style;
            style.x = (s16)(s32)mem_f32(quad + 16);
            style.y = (s16)(s32)mem_f32(quad + 20);
            style.anchor_x = 0.5f;
            style.anchor_y = 0.5f;
            style.scale_x = mem_f32(quad + 24);
            style.scale_y = mem_f32(quad + 28);
            // The original's float -> unsigned conversion: from 2^31 up, converted less 2^31 with the top bit set.
            f32 alpha_now = mem_f32(quad + 12);
            u32 alpha_bits;
            if (2147483648.0f <= alpha_now)
                alpha_bits = (u32)(s32)(alpha_now - 2147483648.0f) | 0x80000000u;
            else
                alpha_bits = (u32)(s32)alpha_now;
            style.a = (u8)alpha_bits;
            u32 sprite;
            if (mem_u32(quad + 0) & 0x08000000) {  // the shared sprite, in red
                sprite = A_MSG_SHARED_SPRITE;
                style.r = 255;
                style.g = 0;
                style.b = 0;
            } else {
                style.r = mem_u8(quad + 32);
                style.g = mem_u8(quad + 33);
                sprite = A_MSG_SPRITES + 52 * i;
                style.b = mem_u8(quad + 34);
            }
            hud_text(A_MSG_NODES + 220 * i, sprite, &style);
            u32 disp = mem_u32(A_MSG_NODES + 220 * i + 20);
            mem_w32(disp, mem_u32(disp) & ~0x80u);
        }
        active++;
        mem_w8(quad + 6, (u8)(mem_u8(quad + 6) - 1));
    }

    if (!mem_u32(A_MSG_PTR))  // the next command word of the message playing
        return;
    for (;;) {
        u32 cmd_ptr = mem_u32(A_MSG_PTR);
        u32 cmd = mem_u32(cmd_ptr);
        if (!cmd || mem_u8(A_MSG_SLOTS + 36 * (cmd >> 30) + 6))
            break;
        u32 slot = cmd >> 30;
        u32 quad = A_MSG_SLOTS + 36 * slot;
        if (cmd & 0x070000FF) {
            // A move.
            u8 n = (u8)((cmd >> 24) & 7);
            mem_w8(quad + 6, n);
            if (n)
                mem_w8(quad + 6, (u8)((n - 1) * 4 + 1));
            mem_w8(quad + 7, (u8)mem_u32(mem_u32(A_MSG_PTR)));
            u32 move_ptr = mem_u32(A_MSG_PTR);
            mem_w16(quad + 8, (u16)(mem_u8(move_ptr + 1) << 1));
            mem_w16(quad + 10, mem_u8(move_ptr + 2));
            if (mem_u32(move_ptr) & 0x10000000)
                mem_wf32(quad + 24, 4.0f);
            if (mem_u32(mem_u32(A_MSG_PTR)) & 0x20000000)
                mem_wf32(quad + 28, 3.0f);
            if (!mem_u8(quad + 6)) {
                mem_wf32(quad + 12, (f32)(s32)mem_u8(quad + 7));
                mem_wf32(quad + 16, (f32)mem_s16(quad + 8));
                mem_wf32(quad + 20, (f32)mem_s16(quad + 10));
            }
            u32 word_ptr = mem_u32(A_MSG_PTR);
            u32 word = mem_u32(word_ptr);
            mem_w32(A_MSG_PTR, word_ptr + 4);
            mem_w32(quad + 0, word);
            continue;
        }
        if ((cmd & 0x38000000) == 0x38000000) {
            // A sound: sfx_play bits 21-8; bit 22 of the word at the message pointer then sets the returned voice's
            // base reverb to 30 with sfx_reverb_set.
            s32 voice = sfx_play((s32)((cmd << 10) >> 18));
            if (mem_u32(mem_u32(A_MSG_PTR)) & 0x00400000)
                sfx_reverb_set(voice, 30);
        } else {
            // A texture change: hide the quad first, load it the frame it is hidden.
            u32 disp = mem_u32(A_MSG_NODES + 220 * slot + 20);
            u32 flags = mem_u32(disp);
            if (!(flags & 0x80)) {
                mem_w32(disp, flags | 0x80);
                break;
            }
            u16 file = (u16)((cmd << 8) >> 16);
            mem_w16(quad + 4, file);
            if (mem_u32(cmd_ptr) & 0x08000000) {
                // Into the shared sprite: load, tint by channel 0, textured header (as hud_msg_quad_set_texture's).
                texture_load_bind(A_MSG_SHARED_SPRITE, (s16)(file + 1), (s16)file);
                tlut_channel_to_ia16(mem_u32(A_MSG_SHARED_SPRITE + 36), 0);
                u32 frame_list = mem_u32(A_MSG_SHARED_SPRITE + 24);
                mem_w32(frame_list, 0xE200001C);  // G_SETOTHERMODE_L render mode 0x00504240
                mem_w32(frame_list + 4, 0x00504240);
                mem_w32(frame_list + 8, 0xFC121824);  // G_SETCOMBINE (texture x shade)
                mem_w32(frame_list + 12, 0xFF33FFFF);
                mem_w32(frame_list + 16, 0xE3000A01);  // G_SETOTHERMODE_H G_CYC_1CYCLE
                mem_w32(frame_list + 20, 0);
            } else {
                hud_msg_quad_set_texture(A_MSG_SPRITES + 52 * slot, quad);
            }
        }
        mem_w32(A_MSG_PTR, mem_u32(A_MSG_PTR) + 4);
    }
    if (mem_u32(mem_u32(A_MSG_PTR)) == 0 && active == 0)
        mem_w32(A_MSG_PTR, 0);
}

// N64 0x800E5678: one frame of a count-out digit's pop-up (hud_counts_tick: the tens and ones digits, `count` the
// count-out number). nodes = {digit node, its sprite, shadow node, its sprite}. The digit node hidden: returns 1.
// No Mercy: hud_countout_digit_popup (0x800DD5F4). What differs:
// - While the s16 0x80166E66 is non-zero the digit is drawn at (x, 52) instead of (x - 160, 16) (as VPW2).
// - The 20-count setting is the u8 0x8009F29B == 1 (No Mercy: s8 0x800A9462 == 2).
// - The shadow's colour warns of the end: under the 20 count red from 19, yellow 16-18, else teal (0, 255, 175);
//   under 10, red from 9, yellow 6-8. The hold `span` is 28 frames (counts below 15 / 5, and the last, 20 / 10),
//   58 (15-17 / 5-7) or 88 (the others). Anchors 0.5 / 0, scale 1.5, by `step`:
//   0-2          the digit invisible (alpha 0), the shadow opaque white;
//   3-29         the digit opaque white; the shadow tints from white to its colour ((255 - c) / 24 a frame) and
//                fades (255 - 9 * (step - 3));
//   30-span+29   the digit fades (255 - (step - 30) * (255 / span)), the shadow its colour at alpha 0;
//   later        both at alpha 0, both hidden, returns 1.
// Returns 0 while it runs.
s32 hud_countout_digit_popup(const u32 *nodes, f32 x, s32 step, s32 count) {
    u32 node = nodes[0], sprite = nodes[1], shadow = nodes[2], shadow_sprite = nodes[3];
    u8 red = 0, green = 255, blue = 175;
    f32 left = x, y;
    if (mem_s16(A_HUD_CAPTIONS_ON) != 0) {  // captions on: the digit drawn lower, unshifted
        y = 52.0f;
    } else {
        y = 16.0f;
        left = x - 160.0f;
    }
    s32 n = (s16)count;
    s32 span;
    if (mem_u8(A_HUD_CO_TWENTY) == 1) {  // ? the count-out setting: 20 counts (No Mercy reads 0x800A9462 == 2)
        if (n >= 19) {
            red = 255;
            green = 0;
            blue = 0;
        } else if (n >= 16) {
            red = 255;
            green = 255;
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
            green = 255;
            blue = 0;
        }
        if (n < 5 || n == 10)
            span = 28;
        else if (n < 8)
            span = 58;
        else
            span = 88;
    }
    if (mem_u32(mem_u32(node + 20)) & 0x80)  // the digit node is hidden
        return 1;
    HudTextStyle style = {(s16)(s32)left, (s16)(s32)y, 0.5f, 0.0f, 1.5f, 1.5f, 255, 255, 255, 255};
    s32 frame = (s16)step;
    if (frame < 3) {
        style.a = 0;
        hud_text(node, sprite, &style);
        style.a = 255;
        hud_text(shadow, shadow_sprite, &style);
        return 0;
    }
    if (frame < 30) {
        hud_text(node, sprite, &style);
        s32 elapsed = frame - 3;
        style.r = (u8)~((255 - red) / 24 * elapsed);
        style.g = (u8)~((255 - green) / 24 * elapsed);
        style.b = (u8)~((255 - blue) / 24 * elapsed);
        f32 alpha = 255.0f - (f32)elapsed * 9.0f;
        // f32 -> u32 as the original converts it (values from 2^31 have 2^31 taken off, then the top bit set).
        style.a = (u8)(alpha >= 2147483648.0f ? ((u32)(s32)(alpha - 2147483648.0f) | 0x80000000u) : (u32)(s32)alpha);
        hud_text(shadow, shadow_sprite, &style);
        return 0;
    }
    if (frame < span + 30) {
        u32 per_frame = WM_DIVU(255u, (u32)span);
        f64 rate_double = (f64)(s32)per_frame;
        if ((s32)per_frame < 0)
            rate_double = rate_double + 4294967296.0;  // double 0x8014F300: the unsigned conversion
        f32 rate = (f32)rate_double;
        f32 alpha = 255.0f - (f32)(frame - 30) * rate;
        style.a = (u8)(alpha >= 2147483648.0f ? ((u32)(s32)(alpha - 2147483648.0f) | 0x80000000u) : (u32)(s32)alpha);
        hud_text(node, sprite, &style);
        style.r = red;
        style.g = green;
        style.b = blue;
        style.a = 0;
        hud_text(shadow, shadow_sprite, &style);
        return 0;
    }
    style.a = 0;
    hud_text(node, sprite, &style);
    style.r = red;
    style.g = green;
    style.b = blue;
    hud_text(shadow, shadow_sprite, &style);
    u32 disp = mem_u32(node + 20);
    mem_w32(disp, mem_u32(disp) | 0x80);  // hide the digit
    disp = mem_u32(shadow + 20);
    mem_w32(disp, mem_u32(disp) | 0x80);  // and its shadow
    return 1;
}

// N64 0x800E5AFC: draws one step of a timed HUD event: two text sprites, nodes[0] with sprite nodes[1] and nodes[2]
// (its shadow / second layer) with sprite nodes[3], at (240, 194), anchors 0.5, scale 1.2, white. As Revenge's
// hud_timed_popup_animate / VPW2's 0x800EA7F4.
// - Returns 1 at once if the first node is hidden (its display word bit 0x80).
// - By `step`:
//   - 0-5: both fade in (alpha 95 + 32 x step);
//   - 6-8: both full;
//   - 9-17: the second's green and blue drop by 30 a step from 255;
//   - 18-77: the second is red (green, blue 0);
//   - 78-80: both white again;
//   - 81-89: the second fades to red again;
//   - 90-119: red;
//   - 120-122: both fade out (alpha 255 - 90 x (step - 120)), the second red;
//   - 123 on: both at alpha 0 (the second red), both hidden, returns 1.
// - Returns 0 while it runs.
s32 hud_timed_popup_animate(const u32 *nodes, s32 step) {
    u32 node = nodes[0], sprite = nodes[1];
    u32 shadow = nodes[2], shadow_sprite = nodes[3];
    if (mem_u32(mem_u32(node + 20)) & 0x80)
        return 1;
    HudTextStyle style = {240, 194, 0.5f, 0.5f, 1.2f, 1.2f, 255, 255, 255, 255};  // 1.2f: 0x3F99999A
    s32 frame = (s16)step;
    if (frame < 6) {
        style.a = (u8)(frame * 32 + 95);
        hud_text(node, sprite, &style);
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 9) {
        hud_text(node, sprite, &style);
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 18) {
        hud_text(node, sprite, &style);
        u8 tint = (u8)~(30 * (frame - 9));
        style.g = tint;
        style.b = tint;
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 78) {
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 81) {
        hud_text(node, sprite, &style);
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 90) {
        hud_text(node, sprite, &style);
        u8 tint = (u8)~(30 * (frame - 81));
        style.g = tint;
        style.b = tint;
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 120) {
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 123) {
        style.a = (u8)~(90 * (frame - 120));
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        hud_text(shadow, shadow_sprite, &style);
    } else {
        style.a = 0;
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        hud_text(shadow, shadow_sprite, &style);
        u32 entry = mem_u32(node + 20);
        mem_w32(entry, mem_u32(entry) | 0x80);
        entry = mem_u32(shadow + 20);
        mem_w32(entry, mem_u32(entry) | 0x80);
        return 1;
    }
    return 0;
}

// N64 0x800E5D30: builds the match HUD (the job of No Mercy's hud_init, 0x800DDB10; the group gives no pairing). The
// argument the caller passes is never read: the panel count comes from a table instead.
// - Panel count 0x801586F2 = u8 table 0x8014CC28 by the s32 at 0x8009D990; result-shown, 0x80166E68, the pin count
//   and the count-out cleared, 0x80166E64 = 1.
// - The clock: five glyph nodes 0x80155470 (+220) built with an empty image at x 32 and hidden at -3000; eleven
//   glyph textures 0x801558C0 (files 1095-1105, palette 1094). 0x80166E66 = 1 when the panel count is under 3 and
//   the byte 0x8009E996 is 0, else 0.
// - The caption: bytes / halfwords 0x80155464-0x8015546B reset (0x80155468 = 111); node 0x801552E0 built at x 192
//   and hidden at -3000; its buffer at +0x10 freed; 0x80155462 = 128; three 2560-byte buffers 0x801553BC[3];
//   0x80155460 = 0; nineteen caption textures 0x801553C8 (files 1283 + 2k, palette 1282 + 2k), their palettes
//   greyed (0x8000BA34) when A_TLUT_GREYSCALE is 1.
// - Pin count 1-3: sprites 0x80155AD8 (files 1111-1113 / 1110) and shadows 0x80155B78 (1107-1109 / 1106), each
//   tinted to its palette's brightest channel with an inline display list; screen nodes A_HUD_PIN_SHADOW_NODE and
//   A_HUD_PIN_NODE.
// - Count-out digits 0-9, twice (tens, ones; 520 bytes apart): sprites A_CO_SPRITES (files 1135 + 2k / 1134 + 2k)
//   and shadows A_CO_SHADOW_SPRITES (1115 + 2k / 1114 + 2k), tinted the same way; nodes A_CO_SHADOW_NODES and
//   A_CO_NODES (+220).
// - Counters: count-out count / step -1, 0x801567BC 0, result message none (-1), delay 0.
// - Two sprites each at 0x80156988 / 0x801569F0 (+52), textured from the s16 tables 0x8014CA00 / 0x8014CA04 when
//   the first is not negative; nodes 0x801568A8 and 0x801567C8; 0x80156A58 / 0x80156A5C = -1.
// - Run-in titles: twelve textures 0x80157F58 (files 1383 + 2k, palette 1382 + 2k); sprites 0x801581B0 / 0x80158098
//   with nodes 0x801580D0 / 0x80157FB8; title -1, slide 110; the title sprite shows entry 0, the fixed one entry 11.
// - Panel textures: 0x80156E00[4] cleared, 0x80156E20 / 28 (files 1180 / 1181, palette 1170), 20 palettes
//   0x80156E30 (file 0, palettes from the s16 table 0x8014CA9C), 0x80157318 / 20 / 28 (1183 / 1182, 1185 / 1184,
//   1187 / 1186), four at 0x801575A0 from the u16 table 0x8014CA8C (file v + 1, palette v).
// - Sprite 0x80157AE0 on node 0x80157A00 with entry 0x801575A8, drawn once at (64, 24), scale 2 x 1.
// - Per slot i: sprite 0x80156ED0 + 52i on texture 0x80156E00 + 8i: files 1180 / 1171 unless the slot's s32 at
//   0x8009B0C0 is above 0 (No Mercy's A_SLOT_ROSTER_IN), then file 1174 + the s8 tables 0x8014CAC4 / 0x8014CACC at
//   the slot's A_SLOT_PAD_IN, its palette by g_match_type: 0x100 slot 0 1154, others 1158; 0x400 the s16 table
//   0x8014CA9C at pad * 4; otherwise 1155 (slots 0-1) / 1159 (2-3). Nodes 0x80156A90, 0x80157B18 (sprite
//   A_BAR_SPRITES), A_BADGE_NODES (+220i); badge sprites 0x80157330 / 0x80157400 / A_BADGE_EMPTY_SPRITES (+52i) on
//   0x80157318 / 20 / 28; sprite 0x80157930 + 52i with node 0x801575C0 + 220i: with g_match_type 0x20000 on entry
//   0x801575B0 + 8 (i / 2), else on 0x801575A0 when the slot's 0x8009B0C0 word is above 0.
// - hud_slots_layout, then 0x800E4A38 (No Mercy's hud_layout_init by its pseudocode).
// No Mercy: hud_init (0x800DDB10).
void hud_init(s32 panels) {
    (void)panels;  // ? the original never reads a0

    // The screen node set-up the original repeats inline for every HUD node (No Mercy's hud_node_build): kind 5 at
    // the origin, the draw list, a 480 x 240 screen matrix (guOrthoF 0..480, 0..240, -1..10, scale 1, under
    // a view from (0, 240, -1) toward (0, 240, 0), up (0, -1, 0)) written straight into node +156, node +0x19 = 1,
    // its display record hidden (0x80) at +0x24 -5000 (0xC59C4000) and +0x20 100.
    auto build_screen_node = [](u32 node) {
        node_init(node, 5, 0.0f, 0.0f, 0.0f);
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        f32 ortho[16], view[16], view_ortho[16];  // the original's sp+64 / sp+128
        mtx_mul4(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
        mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
        mtx_mul(view, ortho, view_ortho);  // the original writes the product straight into node +156
        for (u32 m = 0; m < 16; m++)
            mem_wf32(node + 156 + 4u * m, view_ortho[m]);
        mem_w8(node + 25, 1);
        u32 display = mem_u32(node + 20);
        mem_w32(display, mem_u32(display) | 0x80);
        mem_wf32(mem_u32(node + 20) + 36, -5000.0f);
        mem_wf32(mem_u32(node + 20) + 32, 100.0f);
    };

    // The sprite tint the original repeats inline after each pin / count-out texture_load_bind (No Mercy's
    // hud_sprite_set_texture tail): the palette entry (16 u16 at sprite +36, 0xFFFF skipped) with the highest 5-bit
    // channel (shifts from the s8 table 0x8014CC24) picks the channel tlut_channel_to_ia16 converts with; then three
    // display-list commands at sprite +24.
    auto tint_sprite = [](u32 sprite) {
        s32 best = 0;
        s32 best_channel = 0;
        u32 tlut = mem_u32(sprite + 36);
        for (u32 k = 0; k < 16; k++) {
            u16 colour = mem_u16(tlut);
            tlut += 2;
            if (colour == 0xFFFF)
                continue;
            for (s32 channel = 0; channel < 3; channel++) {
                s32 value = ((s32)colour >> mem_s8(A_RGB_SHIFTS + (u32)channel)) & 0x1F;
                if (best < value) {
                    best = value;
                    best_channel = channel;
                }
            }
        }
        tlut_channel_to_ia16(mem_u32(sprite + 36), (u8)best_channel);
        u32 dl = mem_u32(sprite + 24);
        mem_w32(dl + 0, 0xE200001C);  // G_SETOTHERMODE_L
        mem_w32(dl + 4, 0x00504240);
        mem_w32(dl + 8, 0xFC121824);  // G_SETCOMBINE
        mem_w32(dl + 12, 0xFF33FFFF);
        mem_w32(dl + 16, 0xE3000A01);  // G_SETOTHERMODE_H
        mem_w32(dl + 20, 0);
    };

    // panel count from the u8 table 0x8014CC28 by the s32 at 0x8009D990 (No Mercy's match kind?)
    u8 panel_count = mem_u8(0x8014CC28 + (u32)mem_s32(A_MATCH_KIND));
    mem_w16(A_RESULT_SHOWN, 0);
    mem_w16(A_PLAY_LOCK, 1);  // ? No Mercy's hud_init sets its play-lock / panels-on words around here
    mem_w16(A_PANELS_ON, 0);
    mem_w16(A_HUD_PIN_COUNT, 0);
    mem_w16(A_CO_COUNT, 0);
    mem_w16(A_HUD_PANEL_COUNT, panel_count);

    // the clock's five glyph nodes (No Mercy's A_HUD_CLOCK_NODES)
    for (u32 k = 0; k < 5; k++) {
        u32 node = A_HUD_CLOCK_NODES + 220 * k;
        node_init(node, 5, 0.0f, 0.0f, 0.0f);
        hud_image_build(node, 0, (f32)32.0, 0.0f);  // x: the f64 32.0 at 0x8014F308 (cvt.s.d)
        node_tree_update(node);
        u32 display = mem_u32(node + 20);
        mem_w32(display, mem_u32(display) | 0x80);
        mem_wf32(mem_u32(node + 20) + 36, -3000.0f);  // 0xC53B8000
    }
    // the clock glyph textures (No Mercy's A_DIGIT_GLYPHS)
    for (u32 k = 0; k < 11; k++)
        tex_pair_load(A_DIGIT_GLYPHS + 8 * k, (s16)(1095 + k), 1094);

    if (mem_u16(A_HUD_PANEL_COUNT) < 3 && mem_u8(A_OPT_CAPTIONS_OFF) == 0)
        mem_w16(A_HUD_CAPTIONS_ON, 1);
    else
        mem_w16(A_HUD_CAPTIONS_ON, 0);

    // the caption (0x8015546A: the caption shown, as hud_count_hide reads it)
    mem_w8(A_HUD_CAPTION_TIMER, 0);
    mem_w8(A_HUD_CAPTION_STEP, 0);
    mem_w16(A_HUD_CAPTION_SLIDE, 0);
    mem_w16(A_HUD_CAPTION_Y, 111);
    mem_w8(A_HUD_CAPTION_KIND, hud_caption::None);
    mem_w8(A_HUD_CAPTION_GLYPH, 0);
    node_init(A_HUD_CAPTION_NODE, 5, 0.0f, 0.0f, 0.0f);
    hud_image_build(A_HUD_CAPTION_NODE, 0, 192.0f, 0.0f);
    node_tree_update(A_HUD_CAPTION_NODE);
    {
        u32 display = mem_u32(A_HUD_CAPTION_NODE_DISP);  // node 0x801552E0 +20
        mem_w32(display, mem_u32(display) | 0x80);
        mem_wf32(mem_u32(A_HUD_CAPTION_NODE_DISP) + 36, -3000.0f);  // 0xC53B8000
    }
    {
        u32 buffer = mem_u32(A_HUD_CAPTION_NODE_DL);  // node 0x801552E0 +16
        mem_w16(A_HUD_CAPTION_FLAGS, hud_caption_flags::Parked);
        heap_free(buffer);  // frees it (heap free, by its pseudocode)
        mem_w32(A_HUD_CAPTION_NODE_DL, 0);
    }
    for (u32 k = 0; k < 3; k++)
        mem_w32(A_HUD_CAPTION_BUFS + 4 * k, heap_alloc(2560));
    mem_w16(A_HUD_CAPTION_BUF_INDEX, 0);
    for (u32 k = 0; k < 19; k++) {
        tex_pair_load(A_HUD_CAPTION_GLYPHS + 8 * k, (s16)(1283 + 2 * k), (s16)(1282 + 2 * k));
        if (mem_u16(A_TLUT_GREYSCALE) == 1)
            tlut_greyscale(mem_u32(0x801553CC + 8 * k), 16);  // greys the pair's palette (16 colours)
    }

    // pin count 1-3: the number sprites and their shadows (No Mercy's A_HUD_PIN_SPRITES / A_HUD_PIN_SHADOW_SPRITES)
    for (u32 k = 0; k < 3; k++) {
        u32 sprite = A_HUD_PIN_SPRITES + 52 * k;
        hud_sprite_alloc(sprite, 2);
        texture_load_bind(sprite, (s16)(1111 + k), 1110);
        tint_sprite(sprite);
        u32 shadow = A_HUD_PIN_SHADOW_SPRITES + 52 * k;
        hud_sprite_alloc(shadow, 2);
        texture_load_bind(shadow, (s16)(1107 + k), 1106);
        tint_sprite(shadow);
    }
    build_screen_node(A_HUD_PIN_SHADOW_NODE);
    build_screen_node(A_HUD_PIN_NODE);

    // count-out digits 0-9, tens then ones
    for (u32 place = 0; place < 2; place++) {
        for (u32 k = 0; k < 10; k++) {
            u32 sprite = A_CO_SPRITES + 520 * place + 52 * k;
            hud_sprite_alloc(sprite, 2);
            texture_load_bind(sprite, (s16)(1135 + 2 * k), (s16)(1134 + 2 * k));
            tint_sprite(sprite);
            u32 shadow = A_CO_SHADOW_SPRITES + 520 * place + 52 * k;
            hud_sprite_alloc(shadow, 2);
            texture_load_bind(shadow, (s16)(1115 + 2 * k), (s16)(1114 + 2 * k));
            tint_sprite(shadow);
        }
        build_screen_node(A_CO_SHADOW_NODES + 220 * place);
        build_screen_node(A_CO_NODES + 220 * place);
    }

    mem_w16(A_CO_COUNT, 0xFFFF);
    mem_w16(A_CO_STEP, 0xFFFF);
    mem_w16(A_HUD_MSG_INDEX, hud_msg::RopeBreak);
    mem_w16(A_RESULT_MSG_KIND, result_msg::None);  // none
    mem_w16(A_RESULT_MSG_DELAY, 0);

    for (u32 k = 0; k < 2; k++) {
        u32 first = A_CLOCK_EVENT_SPRITES + 52 * k;
        u32 second = A_CLOCK_EVENT_LAYER_SPRITES + 52 * k;
        hud_sprite_alloc(first, 0);
        hud_sprite_alloc(second, 0);
        s16 file = mem_s16(0x8014CA00 + 2 * k);
        if (file >= 0) {
            texture_load_bind(first, (s16)(file + 1), file);
            u16 second_file = mem_u16(0x8014CA04 + 2 * k);
            texture_load_bind(second, (s16)(second_file + 1), (s16)second_file);
        }
    }
    build_screen_node(A_CLOCK_EVENT_LAYER_NODE);
    build_screen_node(A_CLOCK_EVENT_NODE);
    // (the original stores these two between node 0x801567C8's +0x24 and +0x20 writes)
    mem_w16(A_CLOCK_EVENT, 0xFFFF);
    mem_w16(A_MSG_REFRESH_TIMER, 0xFFFF);

    // run-in titles (No Mercy's A_ENTRANCE_TITLE_PAIRS)
    for (u32 k = 0; k < 12; k++)
        tex_pair_load(A_ENTRANCE_TITLE_PAIRS + 8 * k, (s16)(1383 + 2 * k), (s16)(1382 + 2 * k));
    hud_sprite_alloc(A_ENTRANCE_FIXED_SPRITE, 1);  // the fixed sprite
    build_screen_node(A_ENTRANCE_FIXED_NODE);    // its node (A_ENTRANCE_FIXED_NODE_DISP is +0x14)
    hud_sprite_alloc(A_ENTRANCE_TITLE_SPRITE, 1);  // the title sprite
    build_screen_node(A_ENTRANCE_TITLE_NODE);    // its node
    {
        u32 image = mem_u32(A_ENTRANCE_TITLE_PAIRS);  // title entry 0
        u32 palette = mem_u32(0x80157F5C);
        mem_w8(A_ENTRANCE_TITLE, entrance_title::None);  // none
        mem_w8(A_TITLE_SLIDE, 110);
        mem_w32(A_ENTRANCE_TITLE_SPRITE_IMAGE, image);  // the title sprite +32 / +36
        mem_w32(A_ENTRANCE_TITLE_SPRITE_PALETTE, palette);
        texture_load_bind(A_ENTRANCE_TITLE_SPRITE, 0, 0);
    }
    {
        u32 image = mem_u32(0x80157FB0);  // title entry 11
        u32 palette = mem_u32(0x80157FB4);
        mem_w32(A_ENTRANCE_TITLE_SPRITE_IMAGE, 0);
        mem_w32(A_ENTRANCE_TITLE_SPRITE_PALETTE, 0);
        mem_w32(0x801581D0, image);  // the fixed sprite +32 / +36
        mem_w32(0x801581D4, palette);
        texture_load_bind(A_ENTRANCE_FIXED_SPRITE, 0, 0);
        mem_w32(0x801581D0, 0);
        mem_w32(0x801581D4, 0);
    }

    // panel textures
    for (u32 k = 0; k < 32; k += 8) {
        mem_w32(A_PANEL_PAIRS + k, 0);
        mem_w32(A_PANEL_PAIR_PALETTE + k, 0);
    }
    tex_pair_load(A_PANEL_TEMPLATES, 1180, 1170);
    tex_pair_load(0x80156E28, 1181, 1170);
    for (u32 k = 0; k < 20; k++) {
        mem_w32(A_PALETTES + 8 * k, 0);
        tex_pair_load(A_PALETTES + 8 * k, 0, mem_s16(0x8014CA9C + 2 * k));
    }
    tex_pair_load(A_BADGE_SPECIAL_SHORT_PAIR, 1183, 1182);
    tex_pair_load(A_BADGE_SPECIAL_PAIR, 1185, 1184);
    tex_pair_load(A_BADGE_EMPTY_PAIR, 1187, 1186);
    for (u32 k = 0; k < 4; k++) {
        u16 palette = mem_u16(0x8014CA8C + 2 * k);
        tex_pair_load(A_HUD_ICON_PAIRS + 8 * k, (s16)(palette + 1), (s16)palette);
    }

    // sprite 0x80157AE0 on node 0x80157A00 with entry 0x801575A8, drawn once
    hud_sprite_alloc(A_BLINK_SPRITE, 1);
    build_screen_node(0x80157A00);
    mem_w32(0x80157B00, mem_u32(0x801575A8));  // the sprite +32 / +36
    mem_w32(0x80157B04, mem_u32(0x801575AC));
    texture_load_bind(A_BLINK_SPRITE, 0, 0);
    mem_w32(0x80157B00, 0);
    mem_w32(0x80157B04, 0);
    {
        HudTextStyle style = {64, 24, 0.0f, 0.0f, 2.0f, 1.0f, 255, 255, 255, 255};
        hud_text(0x80157A00, A_BLINK_SPRITE, &style);
    }

    for (u32 i = 0; i < 4; i++) {
        u32 pair = A_PANEL_PAIRS + 8 * i;
        hud_sprite_alloc(A_FRAME_SPRITES + 52 * i, 1);
        s32 file = 1180, palette = 1171;
        if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0) {  // the slot's roster word (No Mercy's A_SLOT_ROSTER_IN)
            u32 type_bits = g_match_type;
            if (type_bits & match_type::Singles) {
                if (i == 0) {
                    file = (s16)((s8)mem_u8(0x8014CAC4 + (u32)mem_s32(A_SLOT_PAD_IN)) + 1174);
                    palette = 1154;
                } else {
                    file = (s16)((s8)mem_u8(0x8014CACC + (u32)mem_s32(A_SLOT_PAD_IN + 4 * i)) + 1174);
                    palette = 1158;
                }
            } else if (type_bits & match_type::Elimination) {
                s32 pad = mem_s32(A_SLOT_PAD_IN + 4 * i);
                u32 table = i < 2 ? 0x8014CAC4 : 0x8014CACC;
                file = (s16)((s8)mem_u8(table + (u32)pad) + 1174);
                palette = mem_s16(0x8014CA9C + (u32)(pad << 2));
            } else if (i < 2) {
                file = (s16)((s8)mem_u8(0x8014CAC4 + (u32)mem_s32(A_SLOT_PAD_IN + 4 * i)) + 1174);
                palette = 1155;
            } else {
                file = (s16)((s8)mem_u8(0x8014CACC + (u32)mem_s32(A_SLOT_PAD_IN + 4 * i)) + 1174);
                palette = 1159;
            }
        }
        tex_pair_load(pair, (s16)file, (s16)palette);
        u32 frame_sprite = A_FRAME_SPRITES + 52 * i;
        mem_w32(frame_sprite + 32, mem_u32(pair));
        mem_w32(frame_sprite + 36, mem_u32(pair + 4));
        texture_load_bind(frame_sprite, 0, 0);
        mem_w32(frame_sprite + 32, 0);
        mem_w32(frame_sprite + 36, 0);
        build_screen_node(A_FRAME_NODES + 220 * i);  // No Mercy's A_FRAME_NODES
        hud_sprite_alloc(A_BAR_SPRITES + 52 * i, 1);
        build_screen_node(A_BAR_NODES + 220 * i);  // No Mercy's bar nodes
        build_screen_node(A_BADGE_NODES + 220 * i);

        // the three badge sprites, each bound to its pair
        u32 badge = A_BADGE_SPECIAL_SHORT_SPRITES + 52 * i;
        hud_sprite_alloc(badge, 0);
        mem_w32(badge + 32, mem_u32(A_BADGE_SPECIAL_SHORT_PAIR));
        mem_w32(badge + 36, mem_u32(0x8015731C));
        texture_load_bind(badge, 0, 0);
        mem_w32(badge + 32, 0);
        mem_w32(badge + 36, 0);
        badge = A_BADGE_SPECIAL_SPRITES + 52 * i;
        hud_sprite_alloc(badge, 0);
        mem_w32(badge + 32, mem_u32(A_BADGE_SPECIAL_PAIR));
        mem_w32(badge + 36, mem_u32(0x80157324));
        texture_load_bind(badge, 0, 0);
        mem_w32(badge + 32, 0);
        mem_w32(badge + 36, 0);
        badge = A_BADGE_EMPTY_SPRITES + 52 * i;
        hud_sprite_alloc(badge, 0);
        mem_w32(badge + 32, mem_u32(A_BADGE_EMPTY_PAIR));
        mem_w32(badge + 36, mem_u32(0x8015732C));
        texture_load_bind(badge, 0, 0);
        mem_w32(badge + 32, 0);
        mem_w32(badge + 36, 0);

        // the marker sprite (No Mercy's A_MARK_SPRITES)
        u32 mark = A_MARK_SPRITES + 52 * i;
        if (!(g_match_type & match_type::Cage)) {
            hud_sprite_alloc(mark, 1);
            build_screen_node(A_MARK_NODES + 220 * i);
            if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0) {
                mem_w32(mark + 32, mem_u32(A_HUD_ICON_PAIRS));
                mem_w32(mark + 36, mem_u32(0x801575A4));
                texture_load_bind(mark, 0, 0);
                mem_w32(mark + 32, 0);
                mem_w32(mark + 36, 0);
            }
        } else {
            hud_sprite_alloc(mark, 1);
            build_screen_node(A_MARK_NODES + 220 * i);
            u32 entry = 0x801575B0 + 8 * (i >> 1);
            mem_w32(mark + 32, mem_u32(entry));
            mem_w32(mark + 36, mem_u32(entry + 4));
            texture_load_bind(mark, 0, 0);
            mem_w32(mark + 32, 0);
            mem_w32(mark + 36, 0);
        }
    }
    hud_slots_layout();
    hud_layout_init();  // No Mercy's hud_layout_init, by its pseudocode
}
}  // namespace wm2000
