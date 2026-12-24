// wt_hud_panels.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_hud_panels.cpp; checked against
// the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x80095B80: frees the HUD's memory, in this order:
// - node_free_buffers: the five nodes at 0x800EBEB0 (220 apart).
// - ptr_pair_free: the 11 pairs at 0x800EC300.
// - sprite_free (40-byte sprites): 3 + 3 (0x800EC518, 0x800EC590); 2 x (10 + 10) (0x800EC980, 0x800ECCA0, 400
//   apart); 2 + 2 (0x800ED190, 0x800ED1E0); 7 + 7 (0x800ED3F8, 0x800ED510); 7 + 7 (0x800ED7F0, 0x800ED908);
//   3 + 3 (0x800EDD98, 0x800EDE10: the banner's sprites).
// - ptr_pair_free: 21 pairs at 0x800EE200; sprite_free x 4 at 0x800EE2A8; pairs 0x800EE6F0, 0x800EEB08,
//   0x800EEB10; 5 at 0x800EEFC8; 8 at 0x800EF810.
// - For each of 4 slots: sprite_free at 0x800EE6F8, 0x800EF400, 0x800EEB18, 0x800EEBB8, 0x800EEFF0, 0x800EF850
//   (+ 40 slot); when the word 0x800EFC68[slot] is set, node_free_buffers on node 0x800EF8F8 + 220 slot and
//   text_release on that word.
// - Then texts_free.
// Revenge: hud_free_nodes (0x80094424). What differs:
// - Sprites are 40 bytes (Revenge 44) and freed by sprite_free.
// - The first loop frees five nodes as Revenge does, but there is no caption node, no heap blocks and no 19
//   caption pairs.
// - Other counts and tables throughout (7 + 7 twice, 3 + 3 banner sprites, 21 / 5 / 8 pairs).
// - Six sprites a slot, plus a per-slot name node and text released when set.
// - Ends with texts_free.
void hud_free_nodes() {
    for (u32 i = 0; i < 5; i++)
        node_free_buffers(A_HUD_CLOCK_NODES + 220 * i);
    for (u32 i = 0; i < 11; i++)
        ptr_pair_free(A_DIGIT_GLYPHS + 8 * i);
    for (u32 i = 0; i < 3; i++) {
        sprite_free(A_HUD_PIN_SPRITES + 40 * i);
        sprite_free(A_HUD_PIN_SHADOW_SPRITES + 40 * i);
    }
    for (u32 k = 0; k < 2; k++) {
        for (u32 i = 0; i < 10; i++) {
            sprite_free(A_CO_SPRITES + 400 * k + 40 * i);
            sprite_free(A_CO_SHADOW_SPRITES + 400 * k + 40 * i);
        }
    }
    for (u32 i = 0; i < 2; i++) {
        sprite_free(A_HUD_MSG_SPRITES + 40 * i);
        sprite_free(A_HUD_MSG_SHADOW_SPRITES + 40 * i);
    }
    for (u32 i = 0; i < 7; i++) {
        sprite_free(A_RESULT_MSG_SPRITES + 40 * i);
        sprite_free(A_RESULT_MSG_SHADOW_SPRITES + 40 * i);
    }
    for (u32 i = 0; i < 7; i++) {
        sprite_free(A_CLOCK_EVENT_SPRITES + 40 * i);
        sprite_free(A_CLOCK_EVENT_LAYER_SPRITES + 40 * i);
    }
    for (u32 i = 0; i < 3; i++) {
        sprite_free(A_INTRO_BANNER_SPRITES + 40 * i);
        sprite_free(A_INTRO_BANNER_SHADOW_SPRITES + 40 * i);
    }
    for (u32 i = 0; i < 21; i++)
        ptr_pair_free(A_HITS_LEFT_PAIRS + 8 * i);
    for (u32 i = 0; i < 4; i++)
        sprite_free(A_HITS_LEFT_SPRITES + 40 * i);
    ptr_pair_free(A_FRAME_PAIR);
    ptr_pair_free(A_BADGE_SPECIAL_PAIR);
    ptr_pair_free(A_BADGE_EMPTY_PAIR);
    for (u32 i = 0; i < 5; i++)
        ptr_pair_free(A_MARK_PAIRS + 8 * i);
    for (u32 i = 0; i < 8; i++)
        ptr_pair_free(A_HUD_PAIRS_EF810 + 8 * i);
    for (u32 i = 0; i < 4; i++) {
        sprite_free(A_FRAME_SPRITES + 40 * i);
        sprite_free(A_BAR_SPRITES + 40 * i);
        sprite_free(A_BADGE_SPECIAL_SPRITES + 40 * i);
        sprite_free(A_BADGE_EMPTY_SPRITES + 40 * i);
        sprite_free(A_MARK_SPRITES + 40 * i);
        sprite_free(A_HUD_SPRITES_EF850 + 40 * i);
        // u32[4] at 0x800EFC68: a loaded text per slot (text_release frees it).
        if (mem_u32(A_SLOT_TEXTS + 4 * i) != 0) {
            node_free_buffers(A_SLOT_TEXT_NODES + 220 * i);
            text_release(mem_u32(A_SLOT_TEXTS + 4 * i));
        }
    }
    texts_free();
}

// N64 0x80095AF4: the HUD's per-frame draw.
// - Unless `paused`: the messages (only with two panels, u8 0x800EFE80), the pin count / count-out / pop-ups
//   (hud_counts_tick) and the match-start banner (hud_banner_play).
// - Then the main panels (hud_panels_draw) when u8 0x80061FEE is 0 and the panels are on (s16 0x800EFE88), else
//   hud_panels_hide.
// Revenge: hud_draw_all (0x800942F0).
void hud_draw_all(s16 paused) {
    if (paused == 0) {
        if (mem_u8(A_HUD_PANEL_COUNT) == 2)  // the HUD panel count
            hud_message_banner_tick();
        hud_counts_tick();
        hud_banner_play();
    }
    // u8 0x80061FEE: ? an option that turns the panels off; s16 0x800EFE88: panels on
    if (mem_u8(A_OPT_HUD_OFF) == 0 && mem_s16(A_PANELS_ON) != 0)
        hud_panels_draw();
    else
        hud_panels_hide();
}

// Static helper (no N64 address of its own; static here): the compiler's inline f64 -> u32 conversion as
// hud_panels_draw has it (cvt.w.d with the rounding mode set to toward zero). A value the s32 conversion rejects is
// converted less 2^31 with the top bit set, or gives 0xFFFFFFFF if that fails too; a negative result gives
// 0xFFFFFFFF. The f64 twin of hud_panel_f32_to_u32 (wt_hud_draw.cpp).
static u32 hud_main_f64_to_u32(f64 v) {
    if (!(v > -2147483649.0 && v < 2147483648.0)) {  // cvt.w.d raised invalid / overflow
        f64 less = v - 2147483648.0;
        if (!(less > -2147483649.0 && less < 2147483648.0))
            return 0xFFFFFFFFu;
        return (u32)(s32)less | 0x80000000u;
    }
    s32 r = (s32)v;
    if (r < 0)
        return 0xFFFFFFFFu;
    return (u32)r;
}

// Static helper (no N64 address of its own; Revenge's panels_bar_channel): one colour channel of the spirit bar,
// sqrt((f32)((f64)(f32)level / divisor)) * 255.0f converted to u32 and kept to its low byte (cvt.s.w, cvt.d.s,
// div.d, cvt.s.d, sqrt.s, mul.s). The divisor is a division here (Revenge multiplies by its reciprocal).
static u32 hud_main_bar_channel(s32 level, f64 divisor) {
    f32 root = sqrtf_n64((f32)((f64)(f32)level / divisor));  // sqrt.s inline
    return hud_panel_f32_to_u32(root * 255.0f) & 0xFF;
}

// Static helper (no N64 address of its own; Revenge's panels_mark_blend): moves a channel toward `target` while
// the rise / fall marker runs: channel * (1.0 - fade) in double plus target * fade in single, low byte kept.
static u32 hud_main_blend(u32 channel, f32 fade, f32 target) {
    f32 toward = target * fade;
    f64 keep = 1.0 - (f64)fade;
    return hud_main_f64_to_u32((f64)channel * keep + (f64)toward) & 0xFF;
}

// N64 0x80095F20: lays out the HUD panels. Each panel has a 12-byte record at 0x800EE350: byte +0 its place
// (0-3), +1..+3 cleared, s16 +8 / +10 its x / y from the s16 tables 0x800E664C / 0x800E6654 by place & 3.
// Each panel's node (0x800EE380, 220 apart; sprites 0x800EE6F8, 40 apart) is drawn there at anchors 0,
// scale 1, opaque white.
// Revenge: hud_layout (0x800948B4). The panel count is a u8 here (lbu 0x800EFE80; a u16 in Revenge), the
// sprites are 40 bytes apart (44 there), and nothing follows the hud_text call: no palette byte set to 20
// and no slots-in-play word cleared.
// - Under 3 panels the places are 1 (record 0) and 3 (record 1); else panel i takes place i.
void hud_layout() {
    u8 count = mem_u8(A_HUD_PANEL_COUNT);  // u8: the number of HUD panels
    if (count < 3) {
        mem_w8(A_PANEL_SLOTS, 1);  // record 0's place
        mem_w8(0x800EE35C, 3);  // record 1's place
    } else {
        for (s32 i = 0; i < count; i++)
            mem_w8(A_PANEL_SLOTS + 12 * i, (u8)i);
    }
    for (s32 i = 0; i < mem_u8(A_HUD_PANEL_COUNT); i++) {  // the count is read again each pass
        u32 rec = A_PANEL_SLOTS + 12 * i;
        u32 place = mem_u8(rec) & panel_flags::Place;
        s16 x = mem_s16(0x800E664C + 2 * place);  // x by place
        s16 y = mem_s16(0x800E6654 + 2 * place);  // y by place
        mem_w16(rec + 8, (u16)x);
        mem_w16(rec + 10, (u16)y);
        mem_w8(rec + 1, 0);
        mem_w8(rec + 2, 0);
        mem_w8(rec + 3, 0);
        hud_text(A_FRAME_NODES + 220 * i, A_FRAME_SPRITES + 40 * i, mem_s16(rec + 8), mem_s16(rec + 10), 0.0f, 0.0f, 1.0f,
                 1.0f, 255, 255, 255, 255);
    }
}

// N64 0x800960A0: draws the wrestler panels each frame, for each of the u8 0x800EFE80 panels (records 0x800EE350,
// 12 bytes: +0 flags (bits 0-1 the place, 0x40 rising, 0x80 falling), +1 blink counter, +2 bounce phase, +3 marker
// frames left, +4 s16 spirit shown, +6 s16 SPECIAL frames left, +8 / +10 s16 x / y).
// Revenge: hud_panels_draw (0x80094A9C) (a missed pairing). What differs:
// - No palette step, no spirit copy (0x80075468), no half colour for a slot out of play, no marker of an
//   illegal man allowed into the ring and no frame counter.
// - The bar colour divides by 40.0 / 60.0 (Revenge multiplies by 0.025 / 0.0166...).
// - Only spirit 100 shows the badge (the SPECIAL badge, at the record's x + 42, y + 7); any other spirit hides
//   it. The empty-badge branch of Revenge is still in the code but unreachable (see below).
// - The bar is at the record's (x + 43, y + 3), length spirit / 2.0f + bounce in f32.
// - A hidden controller marker (node 0x800EEC58) is drawn (0.75 x 0.5) at x from s16 0x800E6644 by place, y - 3, and
//   shown with the frame (node 0x800EE380) and the bar; Revenge tests the frame there and draws its marker 2 x 1.
// - The hits-left panel: one digit table (0x800EE200) for every place, bound into the sprite with sprite_pair_bind;
//   a count of 0 shows digit 0 (only a negative count hides it); drawn at 2.0 x 2.0, anchors (0, 0.5), x from
//   s16 0x800E6608 by place, y + 6.
// The steps, per slot:
// - The spirit (hud_spirit_value -> +4, SPECIAL frames -> +6); on a change, the rise (0x40) or fall (0x80)
//   marker for 6 frames.
// - Bar colour: under 40, (0, sqrt(v / 40), sqrt((40 - v) / 40)) x 255; else (sqrt((v - 40) / 60),
//   sqrt((100 - v) / 60), 0) x 255; while a marker runs, blended toward (255, 223, 191) rising or (64, 64, 127)
//   falling by frames left / 6, and the frames left count down (the marker bits cleared at 0).
// - Bounce: period (100 - v) * 0.5 + 3 (5 at 100); offset 0-10 rising over 15 % of it, falling over 85 %; the
//   phase advances while no marker runs.
// - Badge (node 0x800EE798, sprites 0x800EEB18): at spirit 100, shown and drawn scaled by the bounce; the bar's
//   bounce is then 10; under 150 SPECIAL frames it blinks (period from the u8 table 0x800E665C by frames / 60).
// - Bar (node 0x800EF090, sprites 0x800EF400).
// - Controller marker (node 0x800EEC58, sprites 0x800EEFF0), when hidden; the frame and bar are shown with it.
// - Hits-left panel (node 0x800EDE90, sprites 0x800EE2A8), on a change of strike_combo_hits_left (kept as an s8
//   at 0x800EE348 + slot).
void hud_panels_draw() {
    // 0x800EFE80: u8, the HUD panel count
    for (s32 slot = 0; slot < (s32)mem_u8(A_HUD_PANEL_COUNT); slot++) {
        u32 rec = A_PANEL_SLOTS + 12 * slot;
        u32 node_off = 220 * slot;   // nodes are 220 bytes apart
        u32 sprite_off = 40 * slot;  // sprites are 40 bytes apart (44 in Revenge)

        // The spirit and its rise / fall marker.
        s16 spirit_before = mem_s16(rec + 4);
        u32 red, green, blue = 0;
        if (hud_spirit_value((s8)slot, rec + 4, rec + 6) != 0) {
            s16 spirit_now = mem_s16(rec + 4);
            if (spirit_before != spirit_now) {
                if (spirit_before < spirit_now)
                    mem_w8(rec, (u8)(mem_u8(rec) | panel_flags::SpiritRising));
                else
                    mem_w8(rec, (u8)(mem_u8(rec) | panel_flags::SpiritFalling));
                mem_w8(rec + 3, 6);
            }
        }

        // Bar colour.
        s32 spirit = mem_s16(rec + 4);
        if (spirit < 40) {
            red = 0;
            green = hud_main_bar_channel(spirit, 40.0);
            blue = hud_main_bar_channel(40 - spirit, 40.0);
        } else {
            red = hud_main_bar_channel(spirit - 40, 60.0);
            green = hud_main_bar_channel(100 - spirit, 60.0);
        }
        u8 flags = mem_u8(rec);
        if (flags & panel_flags::SpiritMarker) {
            u8 frames_left = mem_u8(rec + 3);
            f32 fade = (f32)((f64)(f32)frames_left / 6.0);
            if (flags & panel_flags::SpiritRising) {
                red = hud_main_blend(red, fade, 255.0f);
                green = hud_main_blend(green, fade, 223.0f);
                blue = hud_main_blend(blue, fade, 191.0f);
            } else {
                red = hud_main_blend(red, fade, 64.0f);
                green = hud_main_blend(green, fade, 64.0f);
                blue = hud_main_blend(blue, fade, 127.0f);
            }
            mem_w8(rec + 3, (u8)(frames_left - 1));
            if ((u8)(frames_left - 1) == 0)
                mem_w8(rec, (u8)(mem_u8(rec) & (u8)~panel_flags::SpiritMarker));  // the marker is over
        }

        // Bounce.
        spirit = mem_s16(rec + 4);
        u8 marking = mem_u8(rec) & panel_flags::SpiritMarker;
        s32 period = 5;
        if (spirit < 100)
            period = (s16)(s32)((f64)(100 - spirit) * 0.5 + 3.0);  // trunc.w.d
        u8 phase = mem_u8(rec + 2);
        f64 period_double = (f64)period;
        f64 rise = period_double * 0.15;  // f64 0x800E6958
        s32 bounce;
        if ((f64)phase <= rise)
            bounce = (s16)(s32)((f64)((s32)phase * 10) / rise);
        else
            bounce = (s16)(s32)((f64)((period - (s32)phase) * 10) / (period_double * 0.85));  // f64 0x800E6960
        if (marking == 0) {
            mem_w8(rec + 2, (u8)(phase + 1));
            if (period < (s32)(u8)(phase + 1))
                mem_w8(rec + 2, 0);
        }

        // Badge: the SPECIAL badge at spirit 100, else hidden. +0x14 of a node: its display word pointer.
        u32 badge = A_BADGE_NODES + node_off;
        if (mem_s16(rec + 4) == 100) {
            u32 display = mem_u32(badge + 20);
            mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
            // (unreachable in the original: the spirit is tested for 100 again, and its else branch draws the empty
            //  badge, sprites 0x800EEBB8, at x + 43, y, anchors 0.47 / 0, scale (1.1 - bounce x 0.02,
            //  bounce x 0.02 + 0.7), and sets the bounce to 0 - Revenge's spirit-0 badge.)
            f64 grow = (f64)bounce;
            // 0x800E6968: f32 0.47 (0x3EF0A3D7); 0x800E6970 0.03, 0x800E6978 1.2, 0x800E6980 0.015, 0x800E6988 0.6
            hud_text(badge, A_BADGE_SPECIAL_SPRITES + sprite_off, (s16)(mem_s16(rec + 8) + 42), (s16)(mem_s16(rec + 10) + 7), 0.47f,
                     0.5f, (f32)(grow * 0.03 + 1.2), (f32)(grow * 0.015 + 0.6), 255, 255, 255, 255);
            bounce = 10;
            if (mem_s16(rec + 6) < 150) {  // SPECIAL running out: blink
                if (mem_u8(rec + 1) == 0) {
                    display = mem_u32(badge + 20);
                    mem_w32(display, mem_u32(display) | node_display::Hidden);
                }
                u8 blink = mem_u8(rec + 1);
                s32 blink_step = (s32)mem_s16(rec + 6) / 60;
                mem_w8(rec + 1, (u8)(blink + 1));
                // 0x800E665C: u8 blink period by SPECIAL frames left / 60, 2 s steps at 30 Hz (1, 3, 3)
                if ((s32)mem_u8(0x800E665C + (u32)blink_step) < (s32)(u8)(blink + 1))
                    mem_w8(rec + 1, 0);
            }
        } else {
            u32 display = mem_u32(badge + 20);
            mem_w32(display, mem_u32(display) | node_display::Hidden);
        }

        // Spirit bar.
        {
            f32 length = (f32)(s32)mem_s16(rec + 4) / 2.0f + (f32)bounce;
            hud_text(A_BAR_NODES + node_off, A_BAR_SPRITES + sprite_off, (s16)(mem_s16(rec + 8) + 43),
                     (s16)(mem_s16(rec + 10) + 3), 0.5f, 0.0f, length, 4.0f, (u8)red, (u8)green, (u8)blue, 255);
        }

        // The controller marker, when hidden: drawn, then shown with the frame and the bar.
        u32 marker = A_MARK_NODES + node_off;
        if (mem_u32(mem_u32(marker + 20)) & node_display::Hidden) {
            // 0x800E6644: s16 marker x by place (142, 142, 316, 316)
            hud_text(marker, A_MARK_SPRITES + sprite_off, mem_s16(0x800E6644 + 2 * (mem_u8(rec) & panel_flags::Place)),
                     (s16)(mem_s16(rec + 10) - 3), 0.0f, 0.0f, 0.75f, 0.5f, 255, 255, 255, 255);
            u32 display = mem_u32(marker + 20);
            mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
            display = mem_u32(A_FRAME_NODES + node_off + 20);  // the panel frame (hud_layout drew it)
            mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
            display = mem_u32(A_BAR_NODES + node_off + 20);  // the bar
            mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
        }

        // The hits-left panel.
        if (strike_combo_hits_left((s16)slot) != (s32)mem_s8(A_HITS_LEFT_SHOWN + slot)) {
            u32 hits_node = A_HITS_LEFT_NODES + node_off;
            s32 hits = strike_combo_hits_left((s16)slot);
            mem_w8(A_HITS_LEFT_SHOWN + slot, (u8)hits);  // the count shown
            if (hits < 0) {
                u32 display = mem_u32(hits_node + 20);
                mem_w32(display, mem_u32(display) | node_display::Hidden);
            } else {
                u32 sprite = A_HITS_LEFT_SPRITES + sprite_off;
                sprite_pair_bind(sprite, A_HITS_LEFT_PAIRS + 8 * (u32)hits);  // the digit images, 8 bytes each
                if (mem_u32(mem_u32(hits_node + 20)) & node_display::Hidden) {
                    // 0x800E6608: s16 x by place (142, 142, 308, 308)
                    hud_text(hits_node, sprite, mem_s16(0x800E6608 + 2 * (mem_u8(rec) & panel_flags::Place)), (s16)(mem_s16(rec + 10) + 6),
                             0.0f, 0.5f, 2.0f, 2.0f, 255, 255, 255, 255);
                    u32 display = mem_u32(hits_node + 20);
                    mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
                }
            }
        }
    }
}
}  // namespace wt
