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
// No Mercy: hud_message_tick (0x800DDAB4) is the wrong pair: this is No Mercy's hud_panels_show (0x800DFDCC), whose
// third node set (the name nodes, 0x80155B64) has no counterpart here; the next function, 0x800E9164, is already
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
//   (texture_load, tint channel 0, textured header written inline) where No Mercy adds a file base (0x80158E94) and
//   loads the quad's own sprite.
// - No save / zero / restore of the main-segment word No Mercy holds at 0 during the script (0x80047EB0).
// - Part 1: each of the four message quads (36-byte records at 0x80158628) with frames left (+6) moves 1/steps of
//   the way to its targets: x, y and alpha in single precision, the scales in double. Alpha 0 hides its node
//   (0x801581E8 + 220 n); otherwise it is drawn (hud_text at x, y, anchors 0.5, its scales and alpha) and shown.
//   The frame count drops by one and the quad counts as active.
// - Part 2: the message script at A_MSG_PTR (u32 words, ended by 0): while the word's quad (bits 31-30) is idle:
//   a move (any of bits 0x070000FF): frames from bits 26-24 (n: 0 jumps there now, else 4n - 3), alpha bits 7-0,
//   x = bits 23-16 times 2, y bits 15-8; bit 28 restarts the x scale at 4.0, bit 29 the y scale at 3.0; the word is
//   kept in quad +0;
//   a sound (bits 29-27 all set): sfx_play(bits 21-8); bit 22 sets that voice's volume to 30;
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
            // volume to 30 with audio_sfx_start.
            s32 voice = sfx_play((s32)((cmd << 10) >> 18));
            if (mem_u32(mem_u32(A_MSG_PTR)) & 0x00400000)
                audio_sfx_start(voice, 30);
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
    if (mem_s16(A_HUD_CAPTIONS_ON) != 0) {  // ? unknown flag (VPW2's 0x8016C016): the digit drawn high, unshifted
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

}  // namespace wm2000
