// vp_hud_bars.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud_bars.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800E9A18: plays HUD messages (the name is World Tour's; it draws no bars). Two parts:
//  1. Each of the four message quads (36-byte records at 0x8015D6F0) with frames left (+6) moves 1/steps of the way
//     to its targets: x, y and alpha in single precision, the scales in double toward 2.0 / 1.5 (doubles 0x80154818 /
//     0x80154820). Alpha 0 hides its node (0x8015D2B0 + 220 n); otherwise it is drawn (hud_text at x, y, anchors 0.5,
//     its scales, tint and alpha, sprite 0x8015D620 + 52 n) and shown. The frame count drops by one and the quad
//     counts as active.
//  2. The message script at 0x8015D780 (u32 words, ended by 0): while the word's quad (bits 31-30) is idle, with
//     0x8003FDB0 zeroed for the duration:
//     - a move (any of bits 0x070000FF): frames from bits 26-24 (n: 0 jumps there now, else 4n - 3), alpha bits 7-0,
//       x = bits 23-16 times 2, y bits 15-8; bit 28 restarts the x scale at 4.0, bit 29 the y scale at 3.0;
//     - a sound (bits 29-27 all set): sfx_play(bits 21-8); bit 22 sets that voice's volume to 30;
//     - otherwise a texture change: bits 23-8 the file id (+ 0x8015D784 with bit 27), loaded only once the quad's node
//       is hidden: a shown node is hidden instead and the script waits for the next frame.
//     With the script at its end and no quad active, the message is cleared.
// No Mercy: hud_messages_play (0x800DCC9C). No difference found (identical machine code but the addresses).
void hud_messages_play() {
    s32 active = 0;
    for (u32 i = 0; i < 4; i++) {
        u32 quad = A_MSG_SLOTS + 36 * i;  // the quad record (No Mercy's A_MSG_SLOTS)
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
        mem_wf32(quad + 24, (f32)(scale_x + (2.0 - scale_x) / (f64)(s32)mem_u8(quad + 6)));
        f64 scale_y = (f64)mem_f32(quad + 28);
        mem_wf32(quad + 28, (f32)(scale_y + (1.5 - scale_y) / (f64)(s32)mem_u8(quad + 6)));
        if (mem_f32(quad + 12) == 0.0f) {
            u32 rec = mem_u32(A_MSG_NODES + 220 * i + 20);  // the node's display record: bit 0x80 hides it
            mem_w32(rec, mem_u32(rec) | 0x80);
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
            style.r = mem_u8(quad + 32);
            style.g = mem_u8(quad + 33);
            style.b = mem_u8(quad + 34);
            hud_text(A_MSG_NODES + 220 * i, A_MSG_SPRITES + 52 * i, &style);
            u32 rec = mem_u32(A_MSG_NODES + 220 * i + 20);
            mem_w32(rec, mem_u32(rec) & ~0x80u);
        }
        active++;
        mem_w8(quad + 6, (u8)(mem_u8(quad + 6) - 1));
    }

    if (!mem_u32(A_MSG_PTR))  // the next command word of the message playing (No Mercy's A_MSG_PTR)
        return;
    u16 saved_greyscale = mem_u16(A_TLUT_GREYSCALE);  // No Mercy's A_SFX_HOLD (0x80047EB0)
    mem_w16(A_TLUT_GREYSCALE, 0);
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
            u32 rec = mem_u32(A_MSG_NODES + 220 * slot + 20);
            u32 flags = mem_u32(rec);
            if (!(flags & 0x80)) {
                mem_w32(rec, flags | 0x80);
                break;
            }
            u16 file = (u16)((cmd << 8) >> 16);
            mem_w16(quad + 4, file);
            if (mem_u32(cmd_ptr) & 0x08000000)
                mem_w16(quad + 4, (u16)(file + mem_u16(A_MSG_FILE_BASE)));  // No Mercy's A_MSG_SPRITE_BASE
            hud_msg_quad_set_texture(A_MSG_SPRITES + 52 * slot, quad);
        }
        mem_w32(A_MSG_PTR, mem_u32(A_MSG_PTR) + 4);
    }
    mem_w16(A_TLUT_GREYSCALE, saved_greyscale);
    if (mem_u32(mem_u32(A_MSG_PTR)) == 0 && active == 0)
        mem_w32(A_MSG_PTR, 0);
}

// N64 0x800EA0BC: one frame of a two-node pop-up (nodes = {node, its sprite, shadow node, its sprite}, as No Mercy's
// pin-count number and its red shadow). Both nodes hidden: over, returns 1. Otherwise it draws both at x 240, y `y`
// (truncated), anchors 0.5 / -0.2, scale 2.0 x 1.5, the shadow with g = b = 0, by `step`:
//   0-5   the shadow is shown (the node hidden), x scale 7 - step, alpha 95 + 32 * step;
//   6-8   the node is shown (the shadow hidden), opaque;
//   9-17  the same, the hidden shadow's alpha 255 - 30 * (step - 9);
//   18-23 the same, the shadow's alpha 0;
//   24-26 the node fades: alpha 255 - 90 * (step - 24);
//   27+   alpha 0, both hidden, returns 1.
// Returns 0 while it runs. A node's display record is the word at node +20; bit 0x80 of its first word hides it.
// No Mercy: hud_name_plate (0x800DD340). No difference found (the 7.0 double is at 0x80154828 here).
s32 hud_name_plate(const u32 *nodes, f32 y, s32 step) {
    u32 node = nodes[0], sprite = nodes[1], shadow = nodes[2], shadow_sprite = nodes[3];
    if ((mem_u32(mem_u32(node + 20)) & 0x80) && (mem_u32(mem_u32(shadow + 20)) & 0x80))
        return 1;
    s32 done = 0;
    HudTextStyle style = {240, (s16)(s32)y, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255, 255};  // -0.2f: 0xBE4CCCCD
    s32 frame = (s16)step;
    if (frame < 6) {
        style.a = (u8)(frame * 32 + 95);
        style.scale_x = (f32)(7.0 - (f64)frame);  // double 0x80154828
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        hud_text(shadow, shadow_sprite, &style);
        u32 rec = mem_u32(node + 20);
        mem_w32(rec, mem_u32(rec) | 0x80);  // hide the node
        rec = mem_u32(shadow + 20);
        mem_w32(rec, mem_u32(rec) & ~0x80u);  // show the shadow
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
            u32 rec = mem_u32(node + 20);
            mem_w32(rec, mem_u32(rec) | 0x80);  // hide the node
            rec = mem_u32(shadow + 20);
            mem_w32(rec, mem_u32(rec) | 0x80);  // hide the shadow
            return done;
        }
    }
    u32 rec = mem_u32(node + 20);
    mem_w32(rec, mem_u32(rec) & ~0x80u);  // show the node
    rec = mem_u32(shadow + 20);
    mem_w32(rec, mem_u32(rec) | 0x80);  // hide the shadow
    return done;
}

// N64 0x800EE284: shows two of the panel nodes: clears the hide bit (0x80) of the display nodes whose words are at
// 0x8015B81C and 0x8015C99C (+220 for each of four slots). These are two of the five node lists hud_panels_hide
// (0x800EE2D8) hides; the other three stay hidden. It is the counterpart of No Mercy's hud_panels_show, not of
// hud_panels_show.
// No Mercy: hud_message_tick (0x800DDAB4). Not the same function:
// - No Mercy's counts the message timer 0x80154630 and clears match_a +0x454 / sets +0x45C when the message slot
//   moves on; this one only clears node hide bits.
// - Closest No Mercy function: hud_panels_show (0x800DFDCC), which shows three lists (0x8015467C, 0x80155B64,
//   0x80155704); this one shows only the first two's equivalents (0x8015B81C, 0x8015C99C), not 0x8015C33C (No
//   Mercy's 0x80155704).
void hud_panels_show() {
    for (u32 i = 0; i < 4; i++) {
        u32 disp = mem_u32(A_FRAME_NODE_DISP + 220 * i);
        mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
        disp = mem_u32(A_BAR_NODE_DISP + 220 * i);
        mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
    }
}

// N64 0x800EA370: one frame of a count-out digit's pop-up (hud_counts_tick: the tens and ones digits, `count` the
// count-out number). nodes = {digit node, its sprite, shadow node, its sprite}. The digit node hidden: returns 1.
// The shadow's colour warns of the end: under the 20 count (0x800A4050 == 2) red from 19, yellow 16-18, else teal
// (0, 255, 175); under 10, red from 9, yellow 6-8. The hold `span` is 28 frames (counts below 15 / 5, and the last,
// 20 / 10), 58 (15-17 / 5-7) or 88 (the others). Drawn at x - 160, y 16 (or at x, y 52 while 0x8016C016 is set),
// anchors 0.5 / 0, scale 1.5, by `step`:
//   0-2          the digit invisible (alpha 0), the shadow opaque white;
//   3-29         the digit opaque white; the shadow tints from white to its colour ((255 - c) / 24 a frame) and
//                fades (255 - 9 * (step - 3));
//   30-span+29   the digit fades (255 - (step - 30) * (255 / span)), the shadow its colour at alpha 0;
//   later        both at alpha 0, both hidden, returns 1.
// Returns 0 while it runs.
// No Mercy: hud_countout_digit_popup (0x800DD5F4).
// - New here: while the s16 0x8016C016 is non-zero the digit is drawn at (x, 52) instead of (x - 160, 16).
// - The count-out setting is read from 0x800A4050 (No Mercy 0x800A9462).
s32 hud_countout_digit_popup(const u32 *nodes, f32 x, s32 step, s32 count) {
    u32 node = nodes[0], sprite = nodes[1], shadow = nodes[2], shadow_sprite = nodes[3];
    u8 red = 0, green = 255, blue = 175;
    f32 left = x, y;
    if (mem_s16(A_HUD_CAPTIONS_ON) != 0) {  // ? unknown flag: the digit drawn high, unshifted
        y = 52.0f;
    } else {
        y = 16.0f;
        left = x - 160.0f;
    }
    s32 n = (s16)count;
    s32 span;
    if (mem_s8(A_COUNTOUT_OPTION) == countout::Twenty) {  // count-out setting: 20 counts (No Mercy's 0x800A9462)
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
        u32 per_frame = VP_DIVU(255u, (u32)span);
        f64 rate_double = (f64)(s32)per_frame;
        if ((s32)per_frame < 0)
            rate_double = rate_double + 4294967296.0;  // double 0x80154830: the unsigned conversion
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
    u32 rec = mem_u32(node + 20);
    mem_w32(rec, mem_u32(rec) | 0x80);  // hide the digit
    rec = mem_u32(shadow + 20);
    mem_w32(rec, mem_u32(rec) | 0x80);  // and its shadow
    return 1;
}

// N64 0x8002122C: builds the match's object models, render nodes and model records (called from match_setup
// between ring_build and barrier_update). Not a HUD builder: the name comes from an older pairing that the overlay
// already calls it by.
// No Mercy: hud_init (0x800DDB10) is a wrong pairing; the code is No Mercy's arena_props_build (0x80023E9C,
// nm_main_object_models.cpp). Against that: 7 scenery models in fixed order with no context / Start-button
// alternatives; the rings / pools / meshes / textures come before the effect quad; the effect frames go through
// tex_pair_load and tlut_channel_to_ia16; 4 objects with 92-byte records and no +0x20..+0x28 clear, every object node
// built and all bound to model 0x80087598 (No Mercy model 0); the last node group sets its vertex list inline
// (node_attach_display and the record words) where No Mercy calls node_set_vtx_dl.
// - scenery_object x 7 into 0x800873A0 / 9C / A4 / A8 / 94 / 90 / 98;
// - four vertex rings 0x80089350 (36 bytes); four pools 0x80089470 (64 Vtx / 32 commands) and from each a mesh
//   0x800893E0 of file 6726; four textures 0x80089420 (files 6745 / 6744);
// - the effect quad at 0x80088EC0 (x, y -40..40, s 16..1007, t 1008..15, colour 0, 0, 0, 255);
// - its 26 frames into 0x80088F00 (file 2270 + i, palette 2257 + i for i < 12, else 2269), each palette tinted
//   (tlut_channel_to_ia16 channel 1);
// - objects 0-3: node 0x80087020 + 220 i (kind 3, origin) bound to 0x80087598 / 0x8008739C, on the draw list,
//   hidden; model record A_OBJ_MODELS + 92 i cleared; effect state 0x80087CA0 + 1544 i and debris 0x80088FD0 + i = 0;
// - four nodes 0x80088FE0 bound the same way, hidden, s8 0x80088FD4 + 2 i = -1;
// - the small quad 0x80089C30 (x -28..28, y -26..26, s / t 7..487), texture pairs 0x80089820 (2328 / 2327) and
//   0x80089828 (2330 / 2329), their display lists 0x80089830 / 0x80089A30;
// - four nodes 0x800894B0 drawing that quad with the first list (hidden, record f32 +36 = -2000.0),
//   s8 0x80089C71 + 2 i = -1.
void arena_props_build() {
    // The scenery models (No Mercy's 0x80084DF0 display-list slots).
    mem_w32(0x800873A0, scenery_object(0x80087638, 0x80047C0C, 0x80047C14, 2));
    mem_w32(0x8008739C, scenery_object(0x80087598, 0x80047C0C, 0x80047C10, 2));
    mem_w32(0x800873A4, scenery_object(0x800873B8, 0x80047C18, 0x80047C20, 3));
    mem_w32(0x800873A8, scenery_object(0x80087458, 0x80047C28, 0x80047C30, 3));
    mem_w32(0x80087394, scenery_object(0x80087600, 0x80047C48, 0x80047C4C, 1));
    mem_w32(0x80087390, scenery_object(0x80087530, 0x80047C40, 0x80047C44, 2));
    mem_w32(0x80087398, scenery_object(0x800874F8, 0x80047C38, 0x80047C3C, 1));

    for (u32 i = 0; i < 4; i++)
        vtx_ring_init(0x80089350 + 36 * i);  // No Mercy A_RINGS
    for (u32 i = 0; i < 4; i++) {
        gfx_pool_alloc(0x80089470 + 16 * i, 64, 32);                // No Mercy A_POOLS (36 / 22 there)
        mesh_load(0x800893E0 + 16 * i, 0x80089470 + 16 * i, 6726);  // No Mercy A_MESHES (file 28 there)
    }
    for (u32 i = 0; i < 4; i++)
        tex_file_load(0x80089420 + 20 * i, 6745, 6744);  // No Mercy A_TEXES (40 / 39 there)

    // The effect sprite's quad (No Mercy A_FX_VTX).
    vtx_set_xy(0x80088EC0 + 0, -40, -40, 16, 1008, 0, 0, 0, 255);
    vtx_set_xy(0x80088EC0 + 16, 40, -40, 1007, 1008, 0, 0, 0, 255);
    vtx_set_xy(0x80088EC0 + 32, -40, 40, 16, 15, 0, 0, 0, 255);
    vtx_set_xy(0x80088EC0 + 48, 40, 40, 1007, 15, 0, 0, 0, 255);

    // Its 26 frames (No Mercy A_FX_TEX): {image, palette} pairs; file ids from (0x08DE0000 + i << 16) >> 16.
    for (u32 i = 0; i < 26; i++) {
        const s16 file = (s16)(0x8DE + i);
        const s16 pal = (i < 12) ? (s16)(0x8D1 + i) : (s16)2269;
        tex_pair_load(0x80088F00 + 8 * i, file, pal);
        tlut_channel_to_ia16(mem_u32(0x80088F04 + 8 * i), 1);
    }

    // The objects' nodes and model records.
    for (u32 i = 0; i < 4; i++) {
        const u32 node = 0x80087020 + 220 * i;  // the objects' render nodes (No Mercy A_OBJ_NODES)
        node_init(node, 3, 0.0f, 0.0f, 0.0f);
        node_bind_model_ex(node, 0x80087598, mem_u32(0x8008739C), 0);  // node_bind_model_ex
        draw_list_add_unique(node);
        const u32 rec = mem_u32(node + 20);
        mem_w32(rec, mem_u32(rec) | 0x80);
        const u32 m = A_OBJ_MODELS + 92 * i;
        mem_w8(m + 0x0, 0);
        mem_w8(m + 0x3, 0xFF);
        mem_w8(m + 0x2, 0xFF);
        mem_w32(m + 0x10, 0);
        mem_w32(m + 0x14, 0);
        mem_w32(m + 0x18, 0);
        mem_wf32(m + 0x4, 0.0f);
        mem_wf32(m + 0x8, 0.0f);
        mem_wf32(m + 0xC, 0.0f);
        mem_w8(0x80088FD0 + i, 0);         // the object's debris pick (No Mercy A_OBJ_DEBRIS)
        mem_w8(0x80087CA0 + 1544 * i, 0);  // the object's effect state, +0 buffer (No Mercy A_FX_STATE)
    }

    // Four nodes drawing the same model (No Mercy A_Q_NODES, model 22 there).
    for (u32 i = 0; i < 4; i++) {
        const u32 node = 0x80088FE0 + 220 * i;
        node_init(node, 3, 0.0f, 0.0f, 0.0f);
        node_bind_model_ex(node, 0x80087598, mem_u32(0x8008739C), 0);  // node_bind_model_ex
        draw_list_add_unique(node);
        const u32 rec = mem_u32(node + 20);
        mem_w32(rec, mem_u32(rec) | 0x80);
        mem_w8(0x80088FD4 + 2 * i, 0xFF);  // s8, 2 apart (No Mercy A_Q_NODE_B; meaning unknown)
    }

    // The small quad (No Mercy A_R_VTX / A_R_TEX / A_R_DL).
    const u32 vtx = 0x80089C30;
    vtx_set_xy(vtx + 0, -28, -26, 7, 487, 0, 0, 0, 255);
    vtx_set_xy(vtx + 16, 28, -26, 487, 487, 0, 0, 0, 255);
    vtx_set_xy(vtx + 32, -28, 26, 7, 7, 0, 0, 0, 255);
    vtx_set_xy(vtx + 48, 28, 26, 487, 7, 0, 0, 0, 255);
    tex_pair_load(0x80089820, 2328, 2327);
    tex_pair_load(0x80089828, 2330, 2329);
    dl_textured_quad(0x80089820, 0x80089830, vtx);
    dl_textured_quad(0x80089828, 0x80089830 + 512, vtx);

    // Four nodes drawing it (No Mercy A_R_NODES); node_set_vtx_dl inlined.
    for (u32 i = 0; i < 4; i++) {
        const u32 node = 0x800894B0 + 220 * i;
        node_init(node, 3, 0.0f, 0.0f, 0.0f);
        mem_w8(node + 26, 0);
        mem_w32(node + 12, vtx);
        node_attach_display(node, 4);
        u32 rec = mem_u32(node + 20);
        mem_w32(rec + 0, 1);
        mem_w16(rec + 44, 4);  // the vertex count
        mem_w16(rec + 46, 0);
        mem_w32(rec + 48, vtx);
        mem_w32(rec + 52, 0x80089830);  // the first display list
        draw_list_add_unique(node);
        rec = mem_u32(node + 20);
        mem_w32(rec, mem_u32(rec) | 0x80);
        mem_wf32(mem_u32(node + 20) + 36, -2000.0f);  // 0xC4FA0000
        mem_w8(0x80089C71 + 2 * i, 0xFF);  // s8, 2 apart (No Mercy A_R_NODE_B; anim_quad_show's shown byte)
    }
}

}  // namespace vpw2
