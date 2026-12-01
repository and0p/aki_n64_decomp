// vp_hud_bars.cpp: see README.md. Ported by difference from src/nomercy/nm_hud_bars.cpp; checked against the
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
// No Mercy: hud_draw_bars (0x800DCC9C). No difference found (identical machine code but the addresses).
void hud_draw_bars() {
    s32 active = 0;
    for (u32 i = 0; i < 4; i++) {
        u32 q = 0x8015D6F0 + 36 * i;  // the quad record (No Mercy's A_MSG_SLOTS)
        u8 steps = mem_u8(q + 6);
        if (!steps)
            continue;
        f32 x = mem_f32(q + 16);
        mem_wf32(q + 16, x + ((f32)mem_s16(q + 8) - x) / (f32)(s32)steps);
        f32 y = mem_f32(q + 20);
        mem_wf32(q + 20, y + ((f32)mem_s16(q + 10) - y) / (f32)(s32)mem_u8(q + 6));
        f32 a = mem_f32(q + 12);
        mem_wf32(q + 12, a + ((f32)(s32)mem_u8(q + 7) - a) / (f32)(s32)mem_u8(q + 6));
        f64 sx = (f64)mem_f32(q + 24);
        mem_wf32(q + 24, (f32)(sx + (2.0 - sx) / (f64)(s32)mem_u8(q + 6)));
        f64 sy = (f64)mem_f32(q + 28);
        mem_wf32(q + 28, (f32)(sy + (1.5 - sy) / (f64)(s32)mem_u8(q + 6)));
        if (mem_f32(q + 12) == 0.0f) {
            u32 rec = mem_u32(0x8015D2B0 + 220 * i + 20);  // the node's display record: bit 0x80 hides it
            mem_w32(rec, mem_u32(rec) | 0x80);
        } else {
            HudTextStyle st;
            st.x = (s16)(s32)mem_f32(q + 16);
            st.y = (s16)(s32)mem_f32(q + 20);
            st.anchor_x = 0.5f;
            st.anchor_y = 0.5f;
            st.scale_x = mem_f32(q + 24);
            st.scale_y = mem_f32(q + 28);
            // The original's float -> unsigned conversion: from 2^31 up, converted less 2^31 with the top bit set.
            f32 af = mem_f32(q + 12);
            u32 au;
            if (2147483648.0f <= af)
                au = (u32)(s32)(af - 2147483648.0f) | 0x80000000u;
            else
                au = (u32)(s32)af;
            st.a = (u8)au;
            st.r = mem_u8(q + 32);
            st.g = mem_u8(q + 33);
            st.b = mem_u8(q + 34);
            hud_text(0x8015D2B0 + 220 * i, 0x8015D620 + 52 * i, &st);
            u32 rec = mem_u32(0x8015D2B0 + 220 * i + 20);
            mem_w32(rec, mem_u32(rec) & ~0x80u);
        }
        active++;
        mem_w8(q + 6, (u8)(mem_u8(q + 6) - 1));
    }

    if (!mem_u32(0x8015D780))  // the next command word of the message playing (No Mercy's A_MSG_PTR)
        return;
    u16 saved = mem_u16(0x8003FDB0);  // No Mercy's A_SFX_HOLD (0x80047EB0)
    mem_w16(0x8003FDB0, 0);
    for (;;) {
        u32 p = mem_u32(0x8015D780);
        u32 cmd = mem_u32(p);
        if (!cmd || mem_u8(0x8015D6F0 + 36 * (cmd >> 30) + 6))
            break;
        u32 s = cmd >> 30;
        u32 q = 0x8015D6F0 + 36 * s;
        if (cmd & 0x070000FF) {
            // A move.
            u8 n = (u8)((cmd >> 24) & 7);
            mem_w8(q + 6, n);
            if (n)
                mem_w8(q + 6, (u8)((n - 1) * 4 + 1));
            mem_w8(q + 7, (u8)mem_u32(mem_u32(0x8015D780)));
            u32 p2 = mem_u32(0x8015D780);
            mem_w16(q + 8, (u16)(mem_u8(p2 + 1) << 1));
            mem_w16(q + 10, mem_u8(p2 + 2));
            if (mem_u32(p2) & 0x10000000)
                mem_wf32(q + 24, 4.0f);
            if (mem_u32(mem_u32(0x8015D780)) & 0x20000000)
                mem_wf32(q + 28, 3.0f);
            if (!mem_u8(q + 6)) {
                mem_wf32(q + 12, (f32)(s32)mem_u8(q + 7));
                mem_wf32(q + 16, (f32)mem_s16(q + 8));
                mem_wf32(q + 20, (f32)mem_s16(q + 10));
            }
            u32 p3 = mem_u32(0x8015D780);
            u32 word = mem_u32(p3);
            mem_w32(0x8015D780, p3 + 4);
            mem_w32(q + 0, word);
            continue;
        }
        if ((cmd & 0x38000000) == 0x38000000) {
            // A sound: sfx_play bits 21-8; bit 22 of the word at the message pointer then sets the returned voice's
            // volume to 30 with audio_sfx_start.
            s32 voice = sfx_play((s32)((cmd << 10) >> 18));
            if (mem_u32(mem_u32(0x8015D780)) & 0x00400000)
                audio_sfx_start(voice, 30);
        } else {
            // A texture change: hide the quad first, load it the frame it is hidden.
            u32 rec = mem_u32(0x8015D2B0 + 220 * s + 20);
            u32 flags = mem_u32(rec);
            if (!(flags & 0x80)) {
                mem_w32(rec, flags | 0x80);
                break;
            }
            u16 file = (u16)((cmd << 8) >> 16);
            mem_w16(q + 4, file);
            if (mem_u32(p) & 0x08000000)
                mem_w16(q + 4, (u16)(file + mem_u16(0x8015D784)));  // No Mercy's A_MSG_SPRITE_BASE
            hud_quad_reset(0x8015D620 + 52 * s, q);
        }
        mem_w32(0x8015D780, mem_u32(0x8015D780) + 4);
    }
    mem_w16(0x8003FDB0, saved);
    if (mem_u32(mem_u32(0x8015D780)) == 0 && active == 0)
        mem_w32(0x8015D780, 0);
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
    HudTextStyle st = {240, (s16)(s32)y, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255, 255};  // -0.2f: 0xBE4CCCCD
    s32 t = (s16)step;
    if (t < 6) {
        st.a = (u8)(t * 32 + 95);
        st.scale_x = (f32)(7.0 - (f64)t);  // double 0x80154828
        hud_text(node, sprite, &st);
        st.g = 0;
        st.b = 0;
        hud_text(shadow, shadow_sprite, &st);
        u32 rec = mem_u32(node + 20);
        mem_w32(rec, mem_u32(rec) | 0x80);  // hide the node
        rec = mem_u32(shadow + 20);
        mem_w32(rec, mem_u32(rec) & ~0x80u);  // show the shadow
        return done;
    }
    if (t < 9) {
        hud_text(node, sprite, &st);
        st.g = 0;
        st.b = 0;
        hud_text(shadow, shadow_sprite, &st);
    } else if (t < 18) {
        hud_text(node, sprite, &st);
        st.g = 0;
        st.b = 0;
        st.a = (u8)~(30 * (t - 9));
        hud_text(shadow, shadow_sprite, &st);
    } else {
        if (t < 24) {
            // alpha stays 255
        } else if (t < 27) {
            st.a = (u8)~(90 * (t - 24));
        } else {
            st.a = 0;
            done = 1;
        }
        hud_text(node, sprite, &st);
        st.g = 0;
        st.b = 0;
        if (t < 27)
            st.a = 0;
        hud_text(shadow, shadow_sprite, &st);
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
// hud_message_tick.
// No Mercy: hud_message_tick (0x800DDAB4). Not the same function: No Mercy's counts the message timer 0x80154630 and
// clears match_a +0x454 / sets +0x45C when the message slot moves on; this one only clears node hide bits. Closest No
// Mercy function: hud_panels_show (0x800DFDCC), which shows three lists (0x8015467C, 0x80155B64, 0x80155704); this one
// shows only the first two's equivalents (0x8015B81C, 0x8015C99C), not 0x8015C33C (No Mercy's 0x80155704).
void hud_message_tick() {
    for (u32 i = 0; i < 4; i++) {
        u32 n = mem_u32(0x8015B81C + 220 * i);
        mem_w32(n, mem_u32(n) & 0xFFFFFF7Fu);
        n = mem_u32(0x8015C99C + 220 * i);
        mem_w32(n, mem_u32(n) & 0xFFFFFF7Fu);
    }
}

// N64 0x800EA370: one frame of a count-out digit's pop-up (hud_draw_panels: the tens and ones digits, `count` the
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
// No Mercy: hud_panel_3 (0x800DD5F4). New here: while the s16 0x8016C016 is non-zero the digit is drawn at (x, 52)
// instead of (x - 160, 16). The count-out setting is read from 0x800A4050 (No Mercy 0x800A9462).
s32 hud_panel_3(const u32 *nodes, f32 x, s32 step, s32 count) {
    u32 node = nodes[0], sprite = nodes[1], shadow = nodes[2], shadow_sprite = nodes[3];
    u8 r = 0, g = 255, b = 175;
    f32 left = x, y;
    if (mem_s16(0x8016C016) != 0) {  // ? unknown flag: the digit drawn high, unshifted
        y = 52.0f;
    } else {
        y = 16.0f;
        left = x - 160.0f;
    }
    s32 n = (s16)count;
    s32 span;
    if (mem_s8(0x800A4050) == 2) {  // count-out setting: 20 counts (No Mercy's 0x800A9462)
        if (n >= 19) {
            r = 255;
            g = 0;
            b = 0;
        } else if (n >= 16) {
            r = 255;
            g = 255;
            b = 0;
        }
        if (n < 15 || n == 20)
            span = 28;
        else if (n < 18)
            span = 58;
        else
            span = 88;
    } else {
        if (n >= 9) {
            r = 255;
            g = 0;
            b = 0;
        } else if (n >= 6) {
            r = 255;
            g = 255;
            b = 0;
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
    HudTextStyle st = {(s16)(s32)left, (s16)(s32)y, 0.5f, 0.0f, 1.5f, 1.5f, 255, 255, 255, 255};
    s32 t = (s16)step;
    if (t < 3) {
        st.a = 0;
        hud_text(node, sprite, &st);
        st.a = 255;
        hud_text(shadow, shadow_sprite, &st);
        return 0;
    }
    if (t < 30) {
        hud_text(node, sprite, &st);
        s32 k = t - 3;
        st.r = (u8)~((255 - r) / 24 * k);
        st.g = (u8)~((255 - g) / 24 * k);
        st.b = (u8)~((255 - b) / 24 * k);
        f32 a = 255.0f - (f32)k * 9.0f;
        // f32 -> u32 as the original converts it (values from 2^31 have 2^31 taken off, then the top bit set).
        st.a = (u8)(a >= 2147483648.0f ? ((u32)(s32)(a - 2147483648.0f) | 0x80000000u) : (u32)(s32)a);
        hud_text(shadow, shadow_sprite, &st);
        return 0;
    }
    if (t < span + 30) {
        u32 per = 255u / (u32)span;
        f64 d = (f64)(s32)per;
        if ((s32)per < 0)
            d = d + 4294967296.0;  // double 0x80154830: the unsigned conversion
        f32 rate = (f32)d;
        f32 a = 255.0f - (f32)(t - 30) * rate;
        st.a = (u8)(a >= 2147483648.0f ? ((u32)(s32)(a - 2147483648.0f) | 0x80000000u) : (u32)(s32)a);
        hud_text(node, sprite, &st);
        st.r = r;
        st.g = g;
        st.b = b;
        st.a = 0;
        hud_text(shadow, shadow_sprite, &st);
        return 0;
    }
    st.a = 0;
    hud_text(node, sprite, &st);
    st.r = r;
    st.g = g;
    st.b = b;
    hud_text(shadow, shadow_sprite, &st);
    u32 rec = mem_u32(node + 20);
    mem_w32(rec, mem_u32(rec) | 0x80);  // hide the digit
    rec = mem_u32(shadow + 20);
    mem_w32(rec, mem_u32(rec) | 0x80);  // and its shadow
    return 1;
}

}  // namespace vpw2
