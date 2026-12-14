// The HUD message player (four animated message quads driven by a script of command words), the pin-count and
// count-out number animations, the message timer and the match HUD's set-up (0x800DCC9C-0x800DE588).
// Static decomp from the asm and IDA drafts, not yet run against a recording.
#include "nm_hud_bars.h"
#include "nm_hud_draw.h"
#include "nm_hud_layout.h"
#include "nm_hud_panels.h"  // hud_slots_layout
#include "nm_libultra.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_hands_sfx.h"
#include "nm_main_texdl.h"

namespace nm {

namespace {

enum : u32 {
    A_MSG_SLOTS = 0x80158E00,     // 4 quad records of 36 bytes (below; hud_layout_init sets them up from +4)
};

// A message quad record (A_MSG_SLOTS + 36 * slot).
enum : u32 {
    MQ_CMD = 0,        // u32: the last move command taken
    MQ_FILE = 4,       // u16: texture file id of the quad's sprite (palette file = this, texture = this + 1)
    MQ_STEPS = 6,      // u8: frames left of the current move, 0 idle
    MQ_ALPHA_TO = 7,   // u8: target alpha
    MQ_X_TO = 8,       // s16: target x
    MQ_Y_TO = 10,      // s16: target y
    MQ_ALPHA = 12,     // f32: alpha (0: the node is hidden)
    MQ_X = 16,         // f32
    MQ_Y = 20,         // f32
    MQ_SCALE_X = 24,   // f32: eases toward 2.0
    MQ_SCALE_Y = 28,   // f32: eases toward 1.5
    MQ_RGB = 32,       // u8[3]: tint (hud_msg_quad_set_texture stores the palette's brightest colour)
};

// The original's float -> unsigned conversion: values from 2^31 up are converted less 2^31 with the top bit set.
u32 f32_to_u32(f32 f) {
    if (2147483648.0f <= f)
        return (u32)(s32)(f - 2147483648.0f) | 0x80000000u;
    return (u32)(s32)f;
}

// A render node's display record (+20) hide bit.
void node_flag_hide(u32 node) {
    u32 rec = mem_u32(node + 20);
    mem_w32(rec, mem_u32(rec) | 0x80);
}
void node_flag_show(u32 node) {
    u32 rec = mem_u32(node + 20);
    mem_w32(rec, mem_u32(rec) & ~0x80u);
}
bool node_hidden(u32 node) { return (mem_u32(mem_u32(node + 20)) & 0x80) != 0; }

}  // namespace

// N64 0x800DCC9C: plays HUD messages (the name is World Tour's; it draws no bars). Two parts:
//  1. Each of the four message quads with frames left (MQ_STEPS) moves 1/steps of the way to its targets: x, y and
//     alpha in single precision, the scales in double toward 2.0 / 1.5 (doubles 0x8014E180 / 0x8014E188). Alpha 0
//     hides its node; otherwise it is drawn (hud_text at x, y, anchors 0.5, its scales, tint and alpha) and shown.
//     The frame count drops by one and the quad counts as active.
//  2. The message script at 0x80158E90 (u32 words, ended by 0): while the word's quad (bits 31-30) is idle, with
//     0x80047EB0 zeroed for the duration:
//     - a move (any of bits 0x070000FF): frames from bits 26-24 (n: 0 jumps there now, else 4n - 3), alpha bits 7-0,
//       x = bits 23-16 times 2, y bits 15-8; bit 28 restarts the x scale at 4.0, bit 29 the y scale at 3.0;
//     - a sound (bits 29-27 all set): sfx_play(bits 21-8); bit 22 sets that voice's volume to 30;
//     - otherwise a texture change: bits 23-8 the file id (+ 0x80158E94 with bit 27), loaded only once the quad's node
//       is hidden: a shown node is hidden instead and the script waits for the next frame.
//     With the script at its end and no quad active, the message is cleared.
// Messages: 0x80144890 (hud_message_refresh), 0x801448BC (a hold), 0x801448E4 (near fall), ...
void hud_messages_play() {
    s32 active = 0;
    for (u32 i = 0; i < 4; i++) {
        u32 quad = A_MSG_SLOTS + 36 * i;
        u8 steps = mem_u8(quad + MQ_STEPS);
        if (!steps)
            continue;
        f32 x = mem_f32(quad + MQ_X);
        mem_wf32(quad + MQ_X, x + ((f32)mem_s16(quad + MQ_X_TO) - x) / (f32)(s32)steps);
        f32 y = mem_f32(quad + MQ_Y);
        mem_wf32(quad + MQ_Y, y + ((f32)mem_s16(quad + MQ_Y_TO) - y) / (f32)(s32)mem_u8(quad + MQ_STEPS));
        f32 alpha = mem_f32(quad + MQ_ALPHA);
        mem_wf32(quad + MQ_ALPHA,
                 alpha + ((f32)(s32)mem_u8(quad + MQ_ALPHA_TO) - alpha) / (f32)(s32)mem_u8(quad + MQ_STEPS));
        f64 scale_x = (f64)mem_f32(quad + MQ_SCALE_X);
        mem_wf32(quad + MQ_SCALE_X, (f32)(scale_x + (2.0 - scale_x) / (f64)(s32)mem_u8(quad + MQ_STEPS)));
        f64 scale_y = (f64)mem_f32(quad + MQ_SCALE_Y);
        mem_wf32(quad + MQ_SCALE_Y, (f32)(scale_y + (1.5 - scale_y) / (f64)(s32)mem_u8(quad + MQ_STEPS)));
        if (mem_f32(quad + MQ_ALPHA) == 0.0f) {
            node_flag_hide(A_MSG_NODES + 220 * i);
        } else {
            HudTextStyle style;
            style.x = (s16)(s32)mem_f32(quad + MQ_X);
            style.y = (s16)(s32)mem_f32(quad + MQ_Y);
            style.anchor_x = 0.5f;
            style.anchor_y = 0.5f;
            style.scale_x = mem_f32(quad + MQ_SCALE_X);
            style.scale_y = mem_f32(quad + MQ_SCALE_Y);
            style.a = (u8)f32_to_u32(mem_f32(quad + MQ_ALPHA));
            style.r = mem_u8(quad + MQ_RGB);
            style.g = mem_u8(quad + MQ_RGB + 1);
            style.b = mem_u8(quad + MQ_RGB + 2);
            hud_text(A_MSG_NODES + 220 * i, A_MSG_SPRITES + 52 * i, &style);
            node_flag_show(A_MSG_NODES + 220 * i);
        }
        active++;
        mem_w8(quad + MQ_STEPS, (u8)(mem_u8(quad + MQ_STEPS) - 1));
    }

    if (!mem_u32(A_MSG_PTR))
        return;
    u16 saved_greyscale = mem_u16(A_TLUT_GREYSCALE);
    mem_w16(A_TLUT_GREYSCALE, 0);
    for (;;) {
        u32 script = mem_u32(A_MSG_PTR);
        u32 cmd = mem_u32(script);
        if (!cmd || mem_u8(A_MSG_SLOTS + 36 * (cmd >> 30) + MQ_STEPS))
            break;
        u32 quad_index = cmd >> 30;
        u32 quad = A_MSG_SLOTS + 36 * quad_index;
        if (cmd & 0x070000FF) {
            // A move.
            u8 n = (u8)((cmd >> 24) & 7);
            mem_w8(quad + MQ_STEPS, n);
            if (n)
                mem_w8(quad + MQ_STEPS, (u8)((n - 1) * 4 + 1));
            mem_w8(quad + MQ_ALPHA_TO, (u8)mem_u32(mem_u32(A_MSG_PTR)));
            u32 cmd_ptr = mem_u32(A_MSG_PTR);
            mem_w16(quad + MQ_X_TO, (u16)(mem_u8(cmd_ptr + 1) << 1));
            mem_w16(quad + MQ_Y_TO, mem_u8(cmd_ptr + 2));
            if (mem_u32(cmd_ptr) & 0x10000000)
                mem_wf32(quad + MQ_SCALE_X, 4.0f);
            if (mem_u32(mem_u32(A_MSG_PTR)) & 0x20000000)
                mem_wf32(quad + MQ_SCALE_Y, 3.0f);
            if (!mem_u8(quad + MQ_STEPS)) {
                mem_wf32(quad + MQ_ALPHA, (f32)(s32)mem_u8(quad + MQ_ALPHA_TO));
                mem_wf32(quad + MQ_X, (f32)mem_s16(quad + MQ_X_TO));
                mem_wf32(quad + MQ_Y, (f32)mem_s16(quad + MQ_Y_TO));
            }
            u32 taken_ptr = mem_u32(A_MSG_PTR);
            u32 word = mem_u32(taken_ptr);
            mem_w32(A_MSG_PTR, taken_ptr + 4);
            mem_w32(quad + MQ_CMD, word);
            continue;
        }
        if ((cmd & 0x38000000) == 0x38000000) {
            // A sound: sfx_play (0x800173C0) bits 21-8; bit 22 of the word at the message pointer then sets the
            // returned voice's volume to 30 with audio_sfx_start (0x80027A50).
            s32 voice = sfx_play((s32)((cmd << 10) >> 18));
            if (mem_u32(mem_u32(A_MSG_PTR)) & 0x00400000)
                audio_sfx_start(voice, 30);
        } else {
            // A texture change: hide the quad first, load it the frame it is hidden.
            u32 rec = mem_u32(A_MSG_NODES + 220 * quad_index + 20);
            u32 disp_flags = mem_u32(rec);
            if (!(disp_flags & 0x80)) {
                mem_w32(rec, disp_flags | 0x80);
                break;
            }
            u16 file = (u16)((cmd << 8) >> 16);
            mem_w16(quad + MQ_FILE, file);
            if (mem_u32(script) & 0x08000000)
                mem_w16(quad + MQ_FILE, (u16)(file + mem_u16(A_MSG_FILE_BASE)));
            hud_msg_quad_set_texture(A_MSG_SPRITES + 52 * quad_index, quad);
        }
        mem_w32(A_MSG_PTR, mem_u32(A_MSG_PTR) + 4);
    }
    mem_w16(A_TLUT_GREYSCALE, saved_greyscale);
    if (mem_u32(mem_u32(A_MSG_PTR)) == 0 && active == 0)
        mem_w32(A_MSG_PTR, 0);
}

// N64 0x800DD340: one frame of the pin count's pop-up (hud_counts_tick, y 10.0f; the name is a guess from call
// graphs): nodes = {number node, its sprite, shadow node, its sprite}.
// - Both nodes hidden: over, returns 1.
// - Otherwise it draws both at x 240, anchors 0.5 / -0.2, scale 2.0 x 1.5, the shadow in red (g = b = 0), by `step`:
//   0-5   the shadow is shown (the number hidden), x scale 7 - step, alpha 95 + 32 * step: it narrows in;
//   6-8   the number is shown (the shadow hidden), opaque;
//   9-17  the same, the hidden shadow's alpha 255 - 30 * (step - 9);
//   18-23 the same, the shadow's alpha 0;
//   24-26 the number fades: alpha 255 - 90 * (step - 24);
//   27+   alpha 0, both hidden, returns 1.
// Returns 0 while it runs.
s32 hud_name_plate(const u32 *nodes, f32 y, s32 step) {
    u32 node = nodes[0], sprite = nodes[1], shadow = nodes[2], shadow_sprite = nodes[3];
    if (node_hidden(node) && node_hidden(shadow))
        return 1;
    s32 done = 0;
    HudTextStyle style = {240, (s16)(s32)y, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255, 255};  // -0.2f: 0xBE4CCCCD
    s32 frame = (s16)step;
    if (frame < 6) {
        style.a = (u8)(frame * 32 + 95);
        style.scale_x = (f32)(7.0 - (f64)frame);  // double 0x8014E190
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        hud_text(shadow, shadow_sprite, &style);
        node_flag_hide(node);
        node_flag_show(shadow);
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
    } else {
        if (frame < 24) {
            // alpha stays 255
        } else if (frame < 27) {
            style.a = (u8)~(90 * (frame - 24));
        } else {
            style.a = 0;
            done = 1;
        }
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        if (frame < 27)
            style.a = 0;
        hud_text(shadow, shadow_sprite, &style);
        if (done) {
            node_flag_hide(node);
            node_flag_hide(shadow);
            return done;
        }
    }
    node_flag_show(node);
    node_flag_hide(shadow);
    return done;
}

// N64 0x800DD5F4: one frame of a count-out digit's pop-up (hud_counts_tick: the tens and ones digits, `count` the
// count-out number; the name is World Tour's). nodes = {digit node, its sprite, shadow node, its sprite}.
// - The shadow's colour warns of the end: under the 20 count (0x800A9462 == 2) red from 19, yellow 16-18, else teal
//   (0, 255, 175); under 10, red from 9, yellow 6-8.
// - The hold `span` is 28 frames (counts below 15 / 5, and the last, 20 / 10), 58 (15-17 / 5-7) or 88 (the others).
// - The digit node hidden: returns 1.
// - Drawn at x - 160, y 16, anchors 0.5 / 0, scale 1.5, by `step`:
//   0-2          the digit invisible (alpha 0), the shadow opaque white;
//   3-29         the digit opaque white; the shadow tints from white to its colour ((255 - c) / 24 a frame) and
//                fades (255 - 9 * (step - 3));
//   30-span+29   the digit fades (255 - (step - 30) * (255 / span)), the shadow its colour at alpha 0;
//   later        both at alpha 0, both hidden, returns 1.
// Neither node's visibility changes while it runs. Returns 0 while it runs.
s32 hud_countout_digit_popup(const u32 *nodes, f32 x, s32 step, s32 count) {
    u32 node = nodes[0], sprite = nodes[1], shadow = nodes[2], shadow_sprite = nodes[3];
    u8 red = 0, green = 255, blue = 175;
    f32 left = x - 160.0f;
    s32 n = (s16)count;
    s32 span;
    if (mem_s8(A_COUNTOUT_OPTION) == countout::Twenty) {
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
    if (node_hidden(node))
        return 1;
    HudTextStyle style = {(s16)(s32)left, (s16)(s32)16.0f, 0.5f, 0.0f, 1.5f, 1.5f, 255, 255, 255, 255};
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
        s32 tint_step = frame - 3;
        style.r = (u8)~((255 - red) / 24 * tint_step);
        style.g = (u8)~((255 - green) / 24 * tint_step);
        style.b = (u8)~((255 - blue) / 24 * tint_step);
        style.a = (u8)f32_to_u32(255.0f - (f32)tint_step * 9.0f);
        hud_text(shadow, shadow_sprite, &style);
        return 0;
    }
    if (frame < span + 30) {
        u32 fade_per_frame = NM_DIVU(255u, (u32)span);
        f64 fade_wide = (f64)(s32)fade_per_frame;
        if ((s32)fade_per_frame < 0)
            fade_wide = fade_wide + 4294967296.0;  // double 0x8014E198: the unsigned conversion
        f32 fade_rate = (f32)fade_wide;
        style.a = (u8)f32_to_u32(255.0f - (f32)(frame - 30) * fade_rate);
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
    node_flag_hide(node);
    node_flag_hide(shadow);
    return 1;
}

// N64 0x800DDAB4: the message timer (0x80154630, started at 0 by hud_message_refresh): while it runs it counts up;
// as soon as the message slot 0x80158E90 no longer points at the start of message 0x80144890 (it has started
// playing, or another message holds the slot) it stops (-1) and sets match_a +0x454 = 0, +0x45C = 1.
void hud_message_tick() {
    s32 timer = mem_s16(A_MSG_REFRESH_TIMER);
    if (timer < 0)
        return;
    mem_w16(A_MSG_REFRESH_TIMER, (u16)(timer + 1));
    if (mem_u32(A_MSG_PTR) == A_MSG_REFRESH_SCRIPT)
        return;
    mem_w16(A_MSG_REFRESH_TIMER, 0xFFFF);
    mem_w16(A_PLAY_LOCK, 0);
    mem_w16(A_PANELS_ON, 1);
}

// N64 0x800DDB10: builds the match HUD, with 0x80047EB0 zeroed until the end:
//  - 0x80158E98 = panels (u8), overridden by g_match_type: 0x6000 (tag / elimination) 4; else 0x28000 3,
//    0x11000 2, then +1 for 0x80000 (guest referee). match_a +0x454 / +0x45C = 1 / 0 when +0x458 is 0, else 0 / 1;
//    match_a +0x450, the pin count 0x80153A84 and the count-out 0x80154622 cleared;
//  - 12 nodes from 0x80157F60 (4 x 3, 220 bytes apart) hidden, the bytes 0x801589B0[12] = -1; the 5 clock glyph
//    nodes from 0x801532E0; the clock glyph textures 0x80153730[11] (files 732-742, palette 731);
//  - pin count digits 1-3: sprites 0x80153948 (files 748-750, palette 747) and shadows 0x801539E8 (744-746 / 743),
//    nodes 0x80153868 / 0x80153788;
//  - count-out digits 0-9, twice (tens and ones, 520 bytes apart): sprites 0x80153E00 (files 772 + 2k, palette
//    771 + 2k) and shadows 0x80154210 (752 + 2k / 751 + 2k), nodes 0x80153C40 / 0x80153A88 (+220);
//  - the HUD counters 0x80154620 / 22 / 2C / 30 / 32 / 34 = -1, 0x8015462E = 0;
//  - the run-in titles: textures 0x80157CD0[12] (files 1090 + 2k, palette 1089 + 2k), sprites 0x80157F28 and
//    0x80157E10 with nodes 0x80157E48 / 0x80157D30, title 0x80157F5C = -1, slide 0x80157F5D = 110, showing entries
//    0 and 11;
//  - per-slot textures 0x801549D8[4] cleared, 0x801549F8 / 0x80154A00 (files 840 / 841, palette 828), 20 palettes
//    0x80154A08 (file 0, palettes from the s16 table 0x80144B98), 0x80154EF0 / F8 / F00 (843 / 842, 847 / 846,
//    849 / 848), 4 more at 0x80155178 from the u16 table 0x80144B70 (g_match_type 0x2000000: ironman on the clock)
//    or 0x80144B68 (file v + 1, palette v);
//  - sprite 0x801556B8 / node 0x801555D8 with entry 0x80155180, drawn once at (64, 24), scale 2 x 1;
//  - per slot i: sprite 0x80154AA8 + 52i, its texture 0x801549D8 + 8i: files 840 / 829 unless 0x800A4038[i] > 0, then
//    by the byte tables 0x80144BC0 (8, 0, 2, 4, 6) and 0x80144BC8 (9, 1, 3, 5, 7) at 0x800A6028[i] (+832): with type
//    0x11000 slot 0 from BC0 (palette 812), the others BC8 (816); with 0xC000 slots 0-1 BC0, 2-3 BC8, the palette
//    0x80144B98[2 * 0x800A6028[i]]; else slots 0-1 BC0 (813), 2-3 BC8 (817). (A guess: the player markers.) Then
//    nodes 0x80154668, 0x801556F0, 0x80154B80, 0x80155198 (+220i), sprites 0x80155A60, and 0x80154F08 / 0x80154FD8 /
//    0x801550A8 bound to 0x80154EF0 / F8 / F00, and 0x80155508 bound to 0x80155188 under types 0x110000 (cage,
//    ladder), else to 0x80155178 when 0x800A4038[i] > 0;
//  - the name font: file 918 to 0x80155F90, 916 to 0x80156860, 917 (the blank name bitmap) to 0x801578C0 and to
//    0x80156880 + 1040i for each slot, whose entry 0x80155B30 + 8i = {bitmap, 0x80156860}, node 0x80155B50 + 220i,
//    sprite 0x80155EC0 + 52i;
//  - hud_slots_layout, hud_layout_init, 0x80047EB0 restored, then each slot's name text.
void hud_init(s32 panels) {
    u16 saved_greyscale = mem_u16(A_TLUT_GREYSCALE);
    u32 type_bits = g_match_type;
    mem_w16(A_TLUT_GREYSCALE, 0);
    mem_w16(A_HUD_PANEL_COUNT, (u16)(u8)panels);
    if (type_bits & (match_type::Tag | match_type::Elimination)) {
        mem_w16(A_HUD_PANEL_COUNT, 4);
    } else {
        if (type_bits & (match_type::TripleThreat | match_type::Handicap))
            mem_w16(A_HUD_PANEL_COUNT, 3);
        else if (type_bits & (match_type::Singles | match_type::Cage))
            mem_w16(A_HUD_PANEL_COUNT, 2);
        if (g_match_type & match_type::GuestReferee)
            mem_w16(A_HUD_PANEL_COUNT, (u16)(mem_u16(A_HUD_PANEL_COUNT) + 1));
    }
    if (mem_u32(A_AREA_RELOADING) == 0) {
        mem_w16(A_PLAY_LOCK, 1);
        mem_w16(A_PANELS_ON, 0);
    } else {
        mem_w16(A_PLAY_LOCK, 0);
        mem_w16(A_PANELS_ON, 1);
    }
    mem_w16(A_RESULT_SHOWN, 0);
    mem_w16(A_HUD_PIN_COUNT, 0);
    mem_w16(A_CO_COUNT, 0);

    for (u32 i = 0; i < 4; i++) {
        for (u32 j = 0; j < 3; j++) {
            u32 node = A_PANEL_NODES + 660 * i + 220 * j;
            hud_node_init(node, 32);
            node_flag_hide(node);
            mem_w8(A_PANEL_DIGIT_CACHE + 3 * i + j, 0xFF);
        }
    }
    for (u32 k = 0; k < 5; k++)
        hud_node_init(A_HUD_CLOCK_NODES + 220 * k, 32);
    for (u32 k = 0; k < 11; k++)
        tex_pair_load(A_DIGIT_GLYPHS + 8 * k, (s16)(732 + k), 731);
    for (u32 k = 0; k < 3; k++) {
        hud_sprite_alloc(A_HUD_PIN_SPRITES + 52 * k, 2);
        hud_sprite_set_texture(A_HUD_PIN_SPRITES + 52 * k, (s16)(748 + k), 747, 16);
        hud_sprite_alloc(A_HUD_PIN_SHADOW_SPRITES + 52 * k, 2);
        hud_sprite_set_texture(A_HUD_PIN_SHADOW_SPRITES + 52 * k, (s16)(744 + k), 743, 16);
    }
    hud_node_build(A_HUD_PIN_SHADOW_NODE);
    hud_node_build(A_HUD_PIN_NODE);
    for (u32 place = 0; place < 2; place++) {
        for (u32 k = 0; k < 10; k++) {
            u32 sprite = A_CO_SPRITES + 520 * place + 52 * k;
            hud_sprite_alloc(sprite, 2);
            hud_sprite_set_texture(sprite, (s16)(772 + 2 * k), (s16)(771 + 2 * k), 16);
            u32 shadow_sprite = A_CO_SHADOW_SPRITES + 520 * place + 52 * k;
            hud_sprite_alloc(shadow_sprite, 2);
            hud_sprite_set_texture(shadow_sprite, (s16)(752 + 2 * k), (s16)(751 + 2 * k), 16);
        }
        hud_node_build(A_CO_SHADOW_NODES + 220 * place);
        hud_node_build(A_CO_NODES + 220 * place);
    }
    mem_w16(A_CO_COUNT, 0xFFFF);
    mem_w16(A_CO_STEP, 0xFFFF);
    mem_w16(A_RESULT_MSG_KIND, result_msg::None);
    mem_w16(A_RESULT_MSG_DELAY, 0);
    mem_w16(A_MSG_REFRESH_TIMER, 0xFFFF);
    mem_w16(A_MSG_REFRESH_VALUE, 0xFFFF);
    mem_w16(A_MSG_REFRESH_SHOWN, 0xFFFF);
    for (u32 k = 0; k < 12; k++)
        tex_pair_load(A_ENTRANCE_TITLE_PAIRS + 8 * k, (s16)(1090 + 2 * k), (s16)(1089 + 2 * k));
    hud_sprite_alloc(A_ENTRANCE_FIXED_SPRITE, 1);
    hud_node_build(A_ENTRANCE_FIXED_NODE);
    hud_sprite_alloc(A_ENTRANCE_TITLE_SPRITE, 1);
    hud_node_build(A_ENTRANCE_TITLE_NODE);
    mem_w8(A_ENTRANCE_TITLE, (u8)entrance_title::None);
    mem_w8(A_TITLE_SLIDE, 110);
    node_set_xy(A_ENTRANCE_TITLE_SPRITE, A_ENTRANCE_TITLE_PAIRS);
    node_set_xy(A_ENTRANCE_FIXED_SPRITE, 0x80157D28);
    for (u32 k = 0; k < 32; k += 8) {
        mem_w32(A_PANEL_PAIRS + k, 0);
        mem_w32(0x801549DC + k, 0);
    }
    tex_pair_load(A_PANEL_TEMPLATES, 840, 828);
    tex_pair_load(0x80154A00, 841, 828);
    for (u32 k = 0; k < 20; k++) {
        mem_w32(A_PALETTES + 8 * k, 0);
        tex_pair_load(A_PALETTES + 8 * k, 0, mem_s16(0x80144B98 + 2 * k));
    }
    tex_pair_load(A_BADGE_8C_PAIR, 843, 842);
    tex_pair_load(A_BADGE_SPECIAL_PAIR, 847, 846);
    tex_pair_load(A_BADGE_EMPTY_PAIR, 849, 848);
    // B70: 910, 908, 912, 914; B68: 910, 906, 912, 914
    const u32 table = (g_match_type & match_type::Demo) ? 0x80144B70 : 0x80144B68;
    for (u32 k = 0; k < 4; k++) {
        u16 palette = mem_u16(table + 2 * k);
        tex_pair_load(A_HUD_ICON_PAIRS + 8 * k, (s16)(palette + 1), (s16)palette);
    }
    hud_sprite_alloc(A_BLINK_SPRITE, 1);
    hud_node_build(0x801555D8);
    node_set_xy(A_BLINK_SPRITE, 0x80155180);
    HudTextStyle style = {64, 24, 0.0f, 0.0f, 2.0f, 1.0f, 255, 255, 255, 255};
    hud_text(0x801555D8, A_BLINK_SPRITE, &style);

    for (u32 i = 0; i < 4; i++) {
        hud_sprite_alloc(A_FRAME_SPRITES + 52 * i, 1);
        s32 file = 840, palette = 829;
        if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0) {
            u32 slot_type_bits = g_match_type;
            u32 who = mem_u32(A_SLOT_PAD_IN + 4 * i);
            if (slot_type_bits & (match_type::Singles | match_type::Cage)) {
                if (i != 0) {
                    palette = 816;
                    file = (s8)mem_u8(who + 0x80144BC8) + 832;
                } else {
                    palette = 812;
                    file = (s8)mem_u8(mem_u32(A_SLOT_PAD_IN) + 0x80144BC0) + 832;
                }
            } else if (slot_type_bits & (match_type::Elimination | match_type::TripleThreat)) {
                file = (s8)mem_u8(who + (i < 2 ? 0x80144BC0 : 0x80144BC8)) + 832;
                palette = mem_u16(0x80144B98 + (mem_u32(A_SLOT_PAD_IN + 4 * i) << 2));
            } else if (i < 2) {
                palette = 813;
                file = (s8)mem_u8(who + 0x80144BC0) + 832;
            } else {
                palette = 817;
                file = (s8)mem_u8(who + 0x80144BC8) + 832;
            }
        }
        u32 pair = A_PANEL_PAIRS + 8 * i;
        tex_pair_load(pair, (s16)file, (s16)palette);
        node_set_xy(A_FRAME_SPRITES + 52 * i, pair);
        hud_node_build(A_FRAME_NODES + 220 * i);
        hud_sprite_alloc(A_BAR_SPRITES + 52 * i, 1);
        hud_node_build(A_BAR_NODES + 220 * i);
        hud_node_build(A_BADGE_NODES + 220 * i);
        hud_sprite_alloc(A_BADGE_8C_SPRITES + 52 * i, 0);
        node_set_xy(A_BADGE_8C_SPRITES + 52 * i, A_BADGE_8C_PAIR);
        hud_sprite_alloc(A_BADGE_SPECIAL_SPRITES + 52 * i, 0);
        node_set_xy(A_BADGE_SPECIAL_SPRITES + 52 * i, A_BADGE_SPECIAL_PAIR);
        hud_sprite_alloc(A_BADGE_EMPTY_SPRITES + 52 * i, 0);
        node_set_xy(A_BADGE_EMPTY_SPRITES + 52 * i, A_BADGE_EMPTY_PAIR);
        hud_node_build(A_MARK_NODES + 220 * i);
        if (!(g_match_type & (match_type::Cage | match_type::Ladder))) {
            hud_sprite_alloc(A_MARK_SPRITES + 52 * i, 1);
            if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0)
                node_set_xy(A_MARK_SPRITES + 52 * i, A_HUD_ICON_PAIRS);
        } else {
            hud_sprite_alloc(A_MARK_SPRITES + 52 * i, 1);
            node_set_xy(A_MARK_SPRITES + 52 * i, 0x80155188);
        }
    }

    // The original's four file records on its stack (sp+40, +56, +72, +88).
    u32 info_a[4], info_b[4], info_c[4], info_d[4];
    file_read(info_a, 918, 0x80155F90);
    file_read(info_b, 916, 0x80156860);
    file_read(info_c, 917, A_NAME_BITMAP_BLANK);
    for (u32 i = 0; i < 4; i++) {
        u32 bitmap = 0x80156880 + 1040 * i;
        file_read(info_d, 917, bitmap);
        mem_w32(0x80155B30 + 8 * i, bitmap);
        mem_w32(0x80155B34 + 8 * i, 0x80156860);
        hud_node_build(A_NAME_NODES + 220 * i);
        hud_sprite_alloc(A_NAME_SPRITES + 52 * i, 1);
        node_set_xy(A_NAME_SPRITES + 52 * i, 0x80155B30 + 8 * i);
    }
    hud_slots_layout();
    hud_layout_init();
    mem_w16(A_TLUT_GREYSCALE, saved_greyscale);
    for (u32 i = 0; i < 4; i++)
        name_text_build((s16)i);
}

}  // namespace nm
