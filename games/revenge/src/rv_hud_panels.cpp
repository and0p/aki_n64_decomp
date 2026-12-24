// rv_hud_panels.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud_panels.cpp; checked against
// the machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800942F0: the HUD's per-frame entry.
// No Mercy: hud_draw_all (0x800DE58C). What differs:
// - The ticks run before the blink-node hide and only when not skipped (No Mercy returns at once).
// - hud_count_message_tick runs first while the panel count is below 3 (No Mercy: hud_message_tick, always).
// - No ironman / demo branch: the clock glyphs are hidden in the HUD-hidden branch instead.
// - No hud_entrance_tick; the banner (hud_banner_play) runs with the ticks.
// - The frame counter is a u32 and counts even when skipped.
// Steps:
// - Unless the low half of `skip` is set: the routine at 0x80096FE8 while fewer than 3 panels, hud_counts_tick and
//   the banner (hud_banner_play).
// - Then always: hides the blink node (display record at word 0x800EAB8C).
// - With the HUD hidden (match_hud_hidden): hides the panels and, if the first clock glyph shows, the five clock
//   glyphs, and shows the blink node while frame counter 0x800E77B0 & 0xC.
// - Otherwise: draws the panels while byte A_OPT_HUD_OFF is 0 and 0x800F9AFA is set, else hides them.
// - The counter 0x800E77B0 counts up.
void hud_draw_all(s32 skip) {
    if ((u16)skip == 0) {
        if (mem_u16(A_HUD_PANEL_COUNT) < 3)
            hud_count_message_tick();
        hud_counts_tick();
        hud_banner_play();
    }
    u32 blink = mem_u32(0x800EAB8C);  // 0x800EAB8C: the blink node's display record (No Mercy's word 0x801555EC)
    mem_w32(blink, mem_u32(blink) | 0x80);
    if ((u8)match_hud_hidden()) {
        hud_panels_hide();
        if (!(mem_u32(mem_u32(A_HUD_CLOCK_NODE_DISP)) & 0x80)) {
            for (u32 i = 0; i < 5; i++) {
                u32 rec = mem_u32(A_HUD_CLOCK_NODE_DISP + 220 * i);
                mem_w32(rec, mem_u32(rec) | 0x80);
            }
        }
        if (mem_u32(0x800E77B0) & 0xC) {  // 0x800E77B0: u32, the HUD frame counter (No Mercy's 0x801532C0)
            u32 blink_rec = mem_u32(0x800EAB8C);
            mem_w32(blink_rec, mem_u32(blink_rec) & 0xFFFFFF7F);
        }
    } else if (mem_u8(A_OPT_HUD_OFF) == 0 && mem_s16(A_PANELS_ON) != 0) {  // 0x800F9AFA: set when the banner ends
        hud_panels_draw();
    } else {
        hud_panels_hide();
    }
    mem_w32(0x800E77B0, mem_u32(0x800E77B0) + 1);
}

// N64 0x80094424: frees the HUD's memory, in this order:
// - node_free_buffers: the five clock glyph nodes (0x800E7950, 220 apart).
// - ptr_pair_free: the 11 pairs at 0x800E7DA0 (No Mercy: the digit glyphs).
// - Clears word 0x800E77D0 and frees the node at 0x800E77C0 (node_free_buffers).
// - heap_free: the three pointers at 0x800E789C.
// - ptr_pair_free: the 19 pairs at 0x800E78A8.
// - sprite_free (sprites 44 bytes apart): 3 + 3 (0x800E7FB8, 0x800E8040: pin count and shadow); 2 x (10 + 10)
//   (0x800E8438, 0x800E87A8, 440 apart: count-out digits and shadows); 2 + 2 (0x800E8CE8, 0x800E8D40); 7 + 7
//   (0x800E8F60, 0x800E9098); 2 + 2 (0x800E9398, 0x800E93F0); 2 + 2 (0x800E97C0, 0x800E9818: the banner's four).
// - ptr_pair_free: 20 pairs at 0x800E9BE8; then sprite_free x 4 at 0x800E9C88; then pairs: the 4 panel pairs
//   (0x800EA0E0), the 2 panel templates (0x800EA100), 20 at 0x800EA110 (palettes), 0x800EA5D8, 0x800EA5E0, 2 at
//   0x800EA748.
// - For each of 4 slots: sprite_free at 0x800EA1B0, 0x800EAFF8, 0x800EA5E8, 0x800EA698, 0x800EAAC8 (+ 44 slot), and
//   the sprite at 0x800EAC58 (the same one each time).
// No Mercy: hud_free_nodes (0x800DE6EC). No panel digit nodes; a node, three heap blocks and 19 pairs No Mercy does
// not have; sprites 44 bytes apart (No Mercy 52); different counts and tables; five panel sprites a slot and the
// fixed sprite freed inside the slot loop (four times); no hud_msg_quads_free at the end.
void hud_free_nodes() {
    for (u32 i = 0; i < 5; i++)
        node_free_buffers(A_HUD_CLOCK_NODES + 220 * i);  // the clock glyph nodes (A_HUD_CLOCK_NODE_DISP - 20)
    for (u32 i = 0; i < 11; i++)
        ptr_pair_free(A_DIGIT_GLYPHS + 8 * i);
    mem_w32(A_HUD_CAPTION_NODE_DL, 0);  // ? word 0x800E77D0 (inside the node at 0x800E77C0) cleared before it is freed
    node_free_buffers(A_HUD_CAPTION_NODE);
    for (u32 i = 0; i < 3; i++)
        heap_free(mem_u32(A_HUD_CAPTION_BUFS + 4 * i));
    for (u32 i = 0; i < 19; i++)
        ptr_pair_free(A_HUD_CAPTION_GLYPHS + 8 * i);
    for (u32 i = 0; i < 3; i++) {
        sprite_free(A_HUD_PIN_SPRITES + 44 * i);
        sprite_free(A_HUD_PIN_SHADOW_SPRITES + 44 * i);
    }
    for (u32 k = 0; k < 2; k++) {
        for (u32 i = 0; i < 10; i++) {
            sprite_free(440 * k + A_CO_SPRITES + 44 * i);
            sprite_free(440 * k + A_CO_SHADOW_SPRITES + 44 * i);
        }
    }
    for (u32 i = 0; i < 2; i++) {
        sprite_free(A_HUD_MSG_SPRITES + 44 * i);
        sprite_free(A_HUD_MSG_SHADOW_SPRITES + 44 * i);
    }
    for (u32 i = 0; i < 7; i++) {
        sprite_free(A_RESULT_MSG_SPRITES + 44 * i);
        sprite_free(A_RESULT_MSG_SHADOW_SPRITES + 44 * i);
    }
    for (u32 i = 0; i < 2; i++) {
        sprite_free(A_CLOCK_EVENT_SPRITES + 44 * i);
        sprite_free(A_CLOCK_EVENT_LAYER_SPRITES + 44 * i);
    }
    for (u32 i = 0; i < 2; i++) {
        sprite_free(A_INTRO_BANNER_SPRITES + 44 * i);
        sprite_free(A_INTRO_BANNER_SHADOW_SPRITES + 44 * i);
    }
    for (u32 i = 0; i < 20; i++)
        ptr_pair_free(A_HITS_LEFT_PAIRS + 8 * i);
    for (u32 i = 0; i < 4; i++)
        sprite_free(A_HITS_LEFT_SPRITES + 44 * i);
    for (u32 i = 0; i < 4; i++)
        ptr_pair_free(A_PANEL_PAIRS + 8 * i);  // the slots' panel images
    for (u32 i = 0; i < 2; i++)
        ptr_pair_free(A_PANEL_TEMPLATES + 8 * i);  // the two panel templates
    for (u32 i = 0; i < 20; i++)
        ptr_pair_free(A_PALETTES + 8 * i);
    ptr_pair_free(A_BADGE_SPECIAL_PAIR);
    ptr_pair_free(A_BADGE_EMPTY_PAIR);
    for (u32 i = 0; i < 2; i++)
        ptr_pair_free(A_HUD_ICON_PAIRS + 8 * i);
    for (u32 i = 0; i < 4; i++) {
        sprite_free(A_FRAME_SPRITES + 44 * i);
        sprite_free(A_BAR_SPRITES + 44 * i);
        sprite_free(A_BADGE_SPECIAL_SPRITES + 44 * i);
        sprite_free(A_BADGE_EMPTY_SPRITES + 44 * i);
        sprite_free(A_MARK_SPRITES + 44 * i);
        sprite_free(A_BLINK_SPRITE);  // ? the same sprite each pass, as the original does
    }
}

// N64 0x80094804: copies the panel image for the slot's side into the slot's own image buffer (pair 0x800EA0E0 +
// 8 slot, past an 8-byte header) from the template (pairs 0x800EA100, by the slot's panel place >> 1: 0 left,
// 1 right), past its own 8-byte header. The length is archive file 638's size less 8 (file_lookup; nothing is read
// from the file here).
// No Mercy: hud_panel_copy_template (0x800DEA00). File 638 (No Mercy 840); the place byte is +0 of the 12-byte
// per-slot HUD record at 0x800E9D40; the pair tables are at Revenge's addresses.
void hud_panel_copy_template(u8 slot) {
    u32 info[4];
    file_lookup(info, 638);
    info[2] -= 8;
    u8 place = mem_u8(A_PANEL_SLOTS + 12 * slot);  // 0x800E9D40: per-slot HUD record, 12 bytes; +0 the panel place
    u32 to = mem_u32(A_PANEL_PAIRS + 8u * slot) + 8;
    u32 from = mem_u32(A_PANEL_TEMPLATES + 8u * (u32)(place >> 1)) + 8;
    for (u32 i = 0; i < info[2] >> 2; i++) {
        mem_w32(to, mem_u32(from));
        from += 4;
        to += 4;
    }
}

// Static helper (no N64 address of its own; No Mercy's nm_hud_panels.cpp keeps node_hide / node_show in an
// anonymous namespace): sets / clears the hide bit 0x80 of the display record whose pointer is at `word`.
static void panels_node_hide(u32 word) {
    u32 rec = mem_u32(word);
    mem_w32(rec, mem_u32(rec) | 0x80);
}
static void panels_node_show(u32 word) {
    u32 rec = mem_u32(word);
    mem_w32(rec, mem_u32(rec) & ~0x80u);
}

// Static helper (No Mercy's f32_to_u32 / f64_to_u32): trunc.w.s / trunc.w.d with the compiler's unsigned fix-up
// (values from 2^31 have it subtracted and bit 31 set).
static u32 panels_f32_to_u32(f32 value) {
    if (2147483648.0f <= value)
        return (u32)(s32)(value - 2147483648.0f) | 0x80000000u;
    return (u32)(s32)value;
}
static u32 panels_f64_to_u32(f64 value) {
    if (2147483648.0 <= value)
        return (u32)(s32)(value - 2147483648.0) | 0x80000000u;
    return (u32)(s32)value;
}

// Static helper (No Mercy's bar_channel): sqrtf((f32)((f64)(f32)level * scale)) * 255.0f, one colour channel of the
// spirit bar (cvt.s.w, cvt.d.s, mul.d, cvt.s.d, sqrtf, mul.s, unsigned truncation).
static u32 panels_bar_channel(s32 level, f64 scale) {
    return panels_f32_to_u32(sqrtf_n64((f32)((f64)(f32)level * scale)) * 255.0f);
}

// Static helper (No Mercy's mark_blend): moves a channel toward `target` as the spirit marker runs:
// (channel & 0xFF) * (1 - fade) in double plus fade * target in single.
static u32 panels_mark_blend(u32 channel, f32 fade, f32 target) {
    f32 toward = fade * target;
    f64 keep = 1.0 - (f64)fade;
    return panels_f64_to_u32((f64)(s32)(channel & 0xFF) * keep + (f64)toward);
}

// N64 0x80094A9C: draws the wrestler panels each frame.
// No Mercy: hud_panels_draw (0x800DEDE0). What differs:
// - No argument; the in-play bits come from wrestlers_status_bits.
// - Palette rule by g_match_type bit 0x04000000 only (no guest-referee or controller-1 cases).
// - The out-of-play half colour is a double multiply by 0.5.
// - No slots_beaten badge; the empty badge's x scale shrinks with the bounce.
// - The bar sits at the badge's x, anchored 0.5, length spirit * 0.5 + bounce (no + 5).
// - The marker is drawn here (scale 2 x 1) when the frame is first shown, and shows only by illegal_man_may_be_in_ring
//   and the counter's bit 8 (no result, cage / ladder or arena tests).
// - A new hits-left panel (hud_combo_hits_left) per slot.
// - Step 1, palettes. With 3 or more panels: the slots in play (wrestlers_status_bits & 0xF) saved to 0x800EB0A8 on a
//   change; each slot's palette is, under g_match_type 0x04000000, its controller word (0x8007E8C0) * 2 | in-play
//   bit, else (place & 2 | in-play bit) + 2. With 1-2 panels: (place & 2) + 3. +10 (1-2 panels: side | 0xD) while
//   SPECIAL (is_special) or spirit 100, on bounce phases 0-1 only. A changed palette is copied in
//   (8 words, from the pointer at 0x800EA114 + 8 x palette to the pointer at 0x800EA0E4 + 8 x slot).
// - Step 2, per slot (records 0x800E9D40, 12 bytes): the spirit (hud_spirit_value -> +4, SPECIAL frames -> +6),
//   the rise / fall marker (0x40 / 0x80, 6 frames), the u8 copy at 0x80075468; bar colour from square roots
//   (40 / 100 breakpoints), blended toward (255, 223, 191) / (64, 64, 127) while the marker runs; half colour for
//   an out-of-play slot with 3+ panels.
// - Step 3, bounce: period (100 - v) * 0.5 + 3 (5 at 100), offset 0-10 over 15 % / 85 % of it; the phase (+2)
//   advances while no marker runs.
// - Step 4, badge (node 0x800EA268): spirit 100 shows the SPECIAL badge (0x800EA5E8), 2 down, scaled by the
//   bounce, blinking under 150 SPECIAL frames (table 0x800E2C6C); spirit 0 shows the empty badge (0x800EA698),
//   5 up; else hidden. SPECIAL makes the bar's bounce 10, empty 0.
// - Step 5, spirit bar (node 0x800EAC88, sprite 0x800EAFF8).
// - Step 6: a hidden frame (word 0x800E9D84) is shown with the bar, and the marker (node 0x800EA758) drawn.
// - Step 7, marker shown while bit 8 of the counter 0x800E77B4 is clear and illegal_man_may_be_in_ring.
// - Step 8, hits-left panel (node 0x800E9878, sprite 0x800E9C88): on a change of hud_combo_hits_left (kept at
//   0x800E9D38), a positive count binds its digit image (left / right tables 0x800E9BE0 / 0x800E9C30) and, if the
//   panel is hidden, draws and shows it; zero or less hides it.
// - Last, the counter 0x800E77B4 counts up.
void hud_panels_draw() {
    const u32 kPalettes = 0x800EA114;     // palette pointers, 8 bytes apart (No Mercy's A_PALETTES + 4)
    const u32 kSpiritCopy = 0x80075468;   // u8 [slot]: the spirit shown (No Mercy's A_SPIRIT_COPY)
    const u32 kBadgeX = 0x800E2C5C;       // s16 by place (No Mercy's A_BADGE_X)
    const u32 kBadgeY = 0x800E2C64;       // s16 by place (No Mercy's A_BADGE_Y)
    const u32 kBlinkRate = 0x800E2C6C;    // u8 by SPECIAL frames left / 60 (No Mercy's A_BLINK_RATE)
    const u32 kMarkX = 0x800E2C0C;        // s16 by place (No Mercy's A_MARK_X)
    const u32 kHitsX = 0x800E2BF8;        // s16 by place: the hits-left panel's x
    const u32 kHitsY = 0x800E2C00;        // s16 by place: the hits-left panel's y
    const u32 kPanelFrame = 0x800E77B4;   // u32: this function's frame counter (No Mercy's A_PANEL_FRAME)

    // Step 1: palettes.
    if (mem_u16(A_HUD_PANEL_COUNT) >= 3) {
        u32 in_play = wrestlers_status_bits() & 0xF;
        if (in_play != mem_u16(A_HUD_SLOTS_IN_PLAY))
            mem_w16(A_HUD_SLOTS_IN_PLAY, (u16)in_play);
        for (u32 slot = 0; slot < mem_u16(A_HUD_PANEL_COUNT); slot++) {
            u32 rec = A_PANEL_SLOTS + 12 * slot;
            s32 palette;
            // The asm reads g_match_type's upper halfword (lhu) and tests 0x400 of it.
            if (g_match_type & match_type::Elimination)
                palette = (((s32)in_play >> slot) & 1) | (mem_s32(A_SLOT_PAD_IN + 4 * slot) << 1);
            else
                palette = ((mem_u8(rec) & 2) | (((s32)in_play >> slot) & 1)) + 2;
            if (mem_u8(rec + 2) < 2) {
                if ((u8)is_special((s8)slot))
                    palette += 10;
                else if (mem_s16(rec + 4) == 100)
                    palette += 10;
            }
            if ((u8)palette != mem_u8(A_PALETTE_NOW + slot)) {
                u32 from = mem_u32(kPalettes + 8 * (u32)(u8)palette);
                u32 to = mem_u32(A_PANEL_PAIRS_PALETTE + 8 * slot);
                for (u32 k = 0; k < 8; k++)
                    mem_w32(to + 4 * k, mem_u32(from + 4 * k));
                mem_w8(A_PALETTE_NOW + slot, (u8)palette);
            }
        }
    } else {
        for (u32 slot = 0; slot < mem_u16(A_HUD_PANEL_COUNT); slot++) {
            u32 rec = A_PANEL_SLOTS + 12 * slot;
            s32 side = mem_u8(rec) & 2;
            s32 palette = side + 3;
            if (mem_u8(rec + 2) < 2) {
                if ((u8)is_special((s8)slot))
                    palette = side | 0xD;
                else if (mem_s16(rec + 4) == 100)
                    palette = side | 0xD;
            }
            if ((u8)palette != mem_u8(A_PALETTE_NOW + slot)) {
                u32 from = mem_u32(kPalettes + 8 * (u32)(u8)palette);
                u32 to = mem_u32(A_PANEL_PAIRS_PALETTE + 8 * slot);
                for (u32 k = 0; k < 8; k++)
                    mem_w32(to + 4 * k, mem_u32(from + 4 * k));
                mem_w8(A_PALETTE_NOW + slot, (u8)palette);
            }
        }
    }

    for (u32 slot = 0; slot < mem_u16(A_HUD_PANEL_COUNT); slot++) {
        u32 rec = A_PANEL_SLOTS + 12 * slot;
        u32 node_off = 220 * slot, sprite_off = 44 * slot;

        // Step 2: the spirit and its rise / fall marker.
        s16 before = (s16)mem_u16(rec + 4);
        if ((u8)hud_spirit_value((s8)slot, rec + 4, rec + 6)) {
            s16 now = mem_s16(rec + 4);
            if (now != before) {
                mem_w8(rec, (u8)(mem_u8(rec) | (before < now ? 0x40 : 0x80)));
                mem_w8(rec + 3, 6);
            }
        }
        mem_w8(kSpiritCopy + slot, (u8)mem_u16(rec + 4));

        // Bar colour.
        u32 red, green, blue;
        s32 level = mem_s16(rec + 4);
        if (level < 40) {
            red = 0;
            green = panels_bar_channel(level, 0.025);
            blue = panels_bar_channel(40 - mem_s16(rec + 4), 0.025);
        } else {
            red = panels_bar_channel(level - 40, 0.016666666666666666);
            green = panels_bar_channel(100 - mem_s16(rec + 4), 0.016666666666666666);
            blue = 0;
        }
        u8 rec_flags = mem_u8(rec);
        if (rec_flags & 0xC0) {
            f32 fade = (f32)((f64)(f32)(s32)mem_u8(rec + 3) * 0.16666666666666666);
            if (rec_flags & 0x40) {
                red = panels_mark_blend(red, fade, 255.0f);
                green = panels_mark_blend(green, fade, 223.0f);
                blue = panels_mark_blend(blue, fade, 191.0f);
            } else {
                red = panels_mark_blend(red, fade, 64.0f);
                green = panels_mark_blend(green, fade, 64.0f);
                blue = panels_mark_blend(blue, fade, 127.0f);
            }
            mem_w8(rec + 3, (u8)(mem_u8(rec + 3) - 1));
            if (mem_u8(rec + 3) == 0)
                mem_w8(rec, mem_u8(rec) & 0x3F);
        }
        if (mem_u16(A_HUD_PANEL_COUNT) >= 3 && !((mem_u16(A_HUD_SLOTS_IN_PLAY) >> slot) & 1)) {
            red = panels_f64_to_u32((f64)(s32)(red & 0xFF) * 0.5);
            green = panels_f64_to_u32((f64)(s32)(green & 0xFF) * 0.5);
            blue = panels_f64_to_u32((f64)(s32)(blue & 0xFF) * 0.5);
        }

        // Step 3: bounce.
        s32 period_raw;
        if (mem_s16(rec + 4) < 100)
            period_raw = (s32)((f64)(100 - mem_s16(rec + 4)) * 0.5 + 3.0);
        else
            period_raw = 5;
        f64 period_double = (f64)(s16)period_raw;
        f64 denominator = period_double * 0.15;
        u8 phase = mem_u8(rec + 2);
        s32 numerator;
        if ((f64)(s32)phase <= denominator) {
            numerator = (s32)phase * 5;
        } else {
            denominator = period_double * 0.85;
            numerator = ((s16)period_raw - (s32)phase) * 5;
        }
        s32 bounce = (s32)((f64)(numerator * 2) / denominator);
        if (!(mem_u8(rec) & 0xC0)) {
            mem_w8(rec + 2, (u8)(mem_u8(rec + 2) + 1));
            if ((s16)period_raw < (s32)mem_u8(rec + 2))
                mem_w8(rec + 2, 0);
        }

        // Step 4: badge.
        s16 badge_spirit = mem_s16(rec + 4);
        if (badge_spirit == 100 || badge_spirit == 0) {
            panels_node_show(A_BADGE_NODES + 0x14 + node_off);
            u32 place = mem_u8(rec) & 3;
            if (mem_s16(rec + 4) == 100) {
                f64 bounce_double = (f64)(s16)bounce;
                f64 grow_x = bounce_double * 0.03;
                f64 grow_y = bounce_double * 0.015;
                hud_text(A_BADGE_NODES + node_off, A_BADGE_SPECIAL_SPRITES + sprite_off,  // the SPECIAL badge sprites
                         mem_s16(kBadgeX + 2 * place), (s16)(mem_u16(kBadgeY + 2 * place) + 2),
                         0.47f /* 0x3EF0A3D7 */, 0.5f, (f32)(grow_x + 1.2), (f32)(grow_y + 0.6), 255, 255, 255, 255);
                bounce = 10;
                if (mem_s16(rec + 6) < 150) {
                    if (mem_u8(rec + 1) == 0)
                        panels_node_hide(A_BADGE_NODES + 0x14 + node_off);
                    s16 seconds_left = (s16)((s16)mem_u16(rec + 6) / 60);
                    mem_w8(rec + 1, (u8)(mem_u8(rec + 1) + 1));
                    if (mem_u8(kBlinkRate + (u32)(s32)seconds_left) < mem_u8(rec + 1))
                        mem_w8(rec + 1, 0);
                }
            } else {
                f64 grow = (f64)(s16)bounce * 0.02;
                hud_text(A_BADGE_NODES + node_off, A_BADGE_EMPTY_SPRITES + sprite_off,  // the empty badge sprites
                         mem_s16(kBadgeX + 2 * place), (s16)(mem_u16(kBadgeY + 2 * place) - 5),
                         0.47f /* 0x3EF0A3D7 */, 0.0f, (f32)(1.1 - grow), (f32)(grow + 0.7), 255, 255, 255, 255);
                bounce = 0;
            }
        } else {
            panels_node_hide(A_BADGE_NODES + 0x14 + node_off);
        }

        // Step 5: spirit bar.
        {
            u32 place = mem_u8(rec) & 3;
            f32 length = (f32)(s32)mem_s16(rec + 4) * 0.5f + (f32)(s32)(s16)bounce;
            hud_text(A_BAR_NODES + node_off, A_BAR_SPRITES + sprite_off,  // bar node / sprites
                     mem_s16(kBadgeX + 2 * place), mem_s16(kBadgeY + 2 * place), 0.5f, 0.0f, length, 4.0f,
                     (u8)red, (u8)green, (u8)blue, 255);
        }

        // Step 6: show the frame (and bar) if it was hidden, and draw the marker.
        u32 frame = mem_u32(A_FRAME_NODE_DISP + node_off);  // the frame node's display record (node 0x800E9D70)
        u32 frame_word = mem_u32(frame);
        if (frame_word & 0x80) {
            mem_w32(frame, frame_word & ~0x80u);
            panels_node_show(A_BAR_NODE_DISP + node_off);  // the bar node's display record
            hud_text(A_MARK_NODES + node_off, A_MARK_SPRITES + sprite_off,  // marker node / sprites
                     mem_s16(kMarkX + 2 * (mem_u8(rec) & 3)), mem_s16(rec + 10), 0.0f, 0.0f, 2.0f, 1.0f,
                     255, 255, 255, 255);
        }

        // Step 7: the marker of an illegal man allowed into the ring, 8 frames in 16.
        if (!(mem_u32(kPanelFrame) & 8) && (u8)illegal_man_may_be_in_ring((s8)slot))
            panels_node_show(A_MARK_NODE_DISP + node_off);
        else
            panels_node_hide(A_MARK_NODE_DISP + node_off);

        // Step 8: the hits-left panel.
        if ((s16)hud_combo_hits_left((s16)slot) != mem_s8(A_HITS_LEFT_SHOWN + slot)) {
            s16 hits = hud_combo_hits_left((s16)slot);
            mem_w8(A_HITS_LEFT_SHOWN + slot, (u8)hits);
            s8 count = (s8)hits;
            if (count > 0) {
                // Left-hand panels (place 0-1) use the table at 0x800E9BE0, right-hand ones 0x800E9C30.
                u32 pair = ((mem_u8(rec) & 3) < 2 ? 0x800E9BE0u : 0x800E9C30u) + 8 * (u32)(s32)count;
                u32 sprite = A_HITS_LEFT_SPRITES + sprite_off;
                mem_w32(sprite + 24, mem_u32(pair));
                mem_w32(sprite + 28, mem_u32(pair + 4));
                texture_load_bind(sprite, 0, 0);
                mem_w32(sprite + 24, 0);
                mem_w32(sprite + 28, 0);
                if (mem_u32(mem_u32(A_HITS_LEFT_NODE_DISP + node_off)) & 0x80) {
                    u32 place = mem_u8(rec) & 3;
                    hud_text(A_HITS_LEFT_NODES + node_off, A_HITS_LEFT_SPRITES + sprite_off, mem_s16(kHitsX + 2 * place),
                             mem_s16(kHitsY + 2 * place), 0.0f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 255);
                    panels_node_show(A_HITS_LEFT_NODE_DISP + node_off);
                }
            } else {
                panels_node_hide(A_HITS_LEFT_NODE_DISP + node_off);
            }
        }
    }
    mem_w32(kPanelFrame, mem_u32(kPanelFrame) + 1);
}

// Helpers with no N64 address of their own (No Mercy's node_hide / node_show): sets / clears the hide bit 0x80 of
// the display record whose pointer is at `word`.
void layout_node_hide(u32 word) {
    u32 n = mem_u32(word);
    mem_w32(n, mem_u32(n) | 0x80);
}
void layout_node_show(u32 word) {
    u32 n = mem_u32(word);
    mem_w32(n, mem_u32(n) & ~0x80u);
}

// N64 0x800948B4: lays out the HUD panels. Each panel has a 12-byte record at 0x800E9D40: byte +0 its place
// (0-3), +1..+3 cleared, s16 +8 / +10 its x / y from the tables 0x800E2C4C / 0x800E2C54 by place & 3. Each
// panel's frame node (0x800E9D70, 220 apart; sprites 0x800EA1B0, 44 apart) is drawn there at anchors 0,
// scale 1, opaque white, and its A_PALETTE_NOW byte set to 20; then A_HUD_SLOTS_IN_PLAY is cleared.
// - Under 3 panels the places are 1 (record 0) and 3 (record 1); else panel i takes place i.
// No Mercy: hud_slots_layout (0x800DEAB0).
void hud_layout() {
    u16 count = mem_u16(A_HUD_PANEL_COUNT);
    if (count < 3) {
        mem_w8(A_PANEL_SLOTS, 1);
        mem_w8(0x800E9D4C, 3);
    } else if (count != 0) {
        for (u32 i = 0; i < mem_u16(A_HUD_PANEL_COUNT); i++)
            mem_w8(A_PANEL_SLOTS + 12 * i, (u8)i);
    }
    for (u32 i = 0; i < mem_u16(A_HUD_PANEL_COUNT); i++) {
        u32 rec = A_PANEL_SLOTS + 12 * i;
        mem_w8(rec + 1, 0);
        mem_w8(rec + 2, 0);
        mem_w8(rec + 3, 0);
        mem_w16(rec + 8, mem_u16(0x800E2C4C + 2 * (mem_u8(rec) & 3)));  // x by place
        u16 top = mem_u16(0x800E2C54 + 2 * (mem_u8(rec) & 3));           // y by place
        mem_w16(rec + 10, top);
        hud_text(A_FRAME_NODES + 220 * i, A_FRAME_SPRITES + 44 * i, mem_s16(rec + 8), (s16)top, 0.0f, 0.0f, 1.0f, 1.0f, 255,
                 255, 255, 255);
        mem_w8(A_PALETTE_NOW + i, 20);
    }
    mem_w16(A_HUD_SLOTS_IN_PLAY, 0);
}
}  // namespace revenge
