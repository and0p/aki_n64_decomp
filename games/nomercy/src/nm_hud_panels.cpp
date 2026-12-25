// The HUD's per-frame entry (hud_draw_all), the wrestler panels (frame, palette, spirit bar, badge, apron / climb marker)
// and freeing the HUD's memory. Node words hold a pointer to a display node whose first word's bit 0x80 hides it.
#include "nm_hud_panels.h"
#include "nm_main_texdl.h"

namespace nm {

namespace {

enum : u32 {
    // Panel slot records, 12 bytes a slot (one per wrestler slot, 0x80158E98 of them):
    //   u8 +0 the panel place in bits 0-1 (0 top left, 1 bottom left, 2 top right, 3 bottom right; bit 1 = right side)
    //         and the spirit marker in bits 6-7 (0x40 rose, 0x80 fell); +1 the badge blink counter; +2 the bounce
    //         phase; +3 the marker's frames left (6); s16 +4 the spirit shown, +6 the finisher-mode frames left
    //         (both written by hud_spirit_value); s16 +8 / +10 the panel frame's x / y (hud_slots_layout).
    A_SLOT = 0x80154638,
    SLOT_BLINK = 1, SLOT_PHASE = 2, SLOT_MARK = 3, SLOT_SPIRIT = 4, SLOT_TIMER = 6, SLOT_X = 8, SLOT_Y = 10,
    // Pointer pairs (8 bytes): +0 an image buffer, +4 a 16-colour palette (8 words).
    // Nodes, 220 bytes a slot; each node's hide word is at +0x14.
    // Sprites, 52 bytes a slot.
    // u16 / f32 tables by panel place (0-3), in the overlay's data.
    A_FRAME_X = 0x80144BD0,    // 48, 48, 335, 335
    A_FRAME_Y = 0x80144BD8,    // 20, 203, 20, 203
    A_NAME_X = 0x80144BE0,     // 45, 45, 332, 332
    A_NAME_Y = 0x80144BE8,     // 35, 194, 35, 194
    A_MARK_X = 0x80144B78,     // 142, 142, 276, 276
    A_BADGE_X = 0x80144BF0,    // 106, 106, 373, 373
    A_BAR_DX = 0x80144BF8,     // 29, 29, -26, -26 (the bar's x = badge x - this)
    A_BAR_ANCHOR = 0x80144C00, // f32 0.0, 0.0, 1.0, 1.0 (right-hand bars grow leftwards)
    A_BADGE_Y = 0x80144C10,    // 28, 211, 28, 211
    A_BLINK_RATE = 0x80144C18, // u8 by finisher-mode frames left / 60: 1, 3, 3
    // Other globals.
    A_SPIRIT_COPY = 0x800A84F0, // u8 [slot]: the spirit shown, for other code
    A_HUD_FRAME = 0x801532C0,   // u16: hud_draw_all's frame counter
    A_PANEL_FRAME = 0x801532C4, // u32: hud_panels_draw's frame counter
    A_BLINK_NODE_WORD = 0x801555EC, // hide word of a node hud_draw_all blinks while the panels are hidden
};

u32 slot_rec(u32 slot) { return A_SLOT + 12u * slot; }

void node_hide(u32 word) {
    u32 n = mem_u32(word);
    mem_w32(n, mem_u32(n) | 0x80);
}
void node_show(u32 word) {
    u32 n = mem_u32(word);
    mem_w32(n, mem_u32(n) & ~0x80u);
}

// trunc.w.s with the compiler's unsigned fix-up (values from 2^31 have it subtracted and bit 31 set).
u32 f32_to_u32(f32 f) {
    if (2147483648.0f <= f)
        return (u32)(s32)(f - 2147483648.0f) | 0x80000000u;
    return (u32)(s32)f;
}
// The same for a double (trunc.w.d).
u32 f64_to_u32(f64 d) {
    if (2147483648.0 <= d)
        return (u32)(s32)(d - 2147483648.0) | 0x80000000u;
    return (u32)(s32)d;
}

// sqrtf((f32)((f64)(f32)v * k)) * 255.0f: one colour channel of the spirit bar (cvt.s.w, cvt.d.s, mul.d, cvt.s.d,
// sqrt.s, mul.s).
u32 bar_channel(s32 v, f64 k) { return f32_to_u32(sqrtf_n64((f32)((f64)(f32)v * k)) * 255.0f); }

// Moves a channel toward `target` as the spirit marker runs: c * (1 - t) + t * target, the product in double, the
// target term in single.
u32 mark_blend(u32 c, f32 t, f32 target) {
    f32 tt = t * target;
    f64 keep = 1.0 - (f64)t;
    return f64_to_u32((f64)(s32)(c & 0xFF) * keep + (f64)tt);
}

// Copies palette `index` (8 words, pair +4) over the slot's panel palette when it changed.
void panel_palette_set(u32 slot, s32 index) {
    u8 i = (u8)index;
    if (i == mem_u8(A_PALETTE_NOW + slot))
        return;
    u32 from = mem_u32(A_PALETTES + 8u * i + 4);
    u32 to = mem_u32(A_PANEL_PAIRS + 8u * slot + 4);
    for (u32 k = 0; k < 8; k++)
        mem_w32(to + 4 * k, mem_u32(from + 4 * k));
    mem_w8(A_PALETTE_NOW + slot, (u8)index);
}

}  // namespace

// N64 0x800DE58C: the HUD's per-frame entry, nothing unless the low half of `skip` is 0. Runs hud_counts_tick and
// hud_message_tick, hides the node at word 0x801555EC, then:
//  - the attract demo (g_match_type 0x2000000): hides the panels and, if the first is showing, the five clock
//    glyphs (words 0x801532F4, 220 apart);
//  - HUD hidden (match_hud_hidden): hides the panels;
//  - otherwise draws the panels (hud_panels_draw) while byte 0x800A9469 is 0 and 0x801594DC is set, else hides them
//    and goes straight to the tail.
// In the first two cases the node at 0x801555EC shows while frame counter 0x801532C0 & 0xC (12 frames of 16).
// Tail: hud_entrance_tick, hud_messages_play, then the counter 0x801532C0 counts up.
void hud_draw_all(s32 skip) {
    if ((u16)skip)
        return;
    hud_counts_tick();
    hud_message_tick();
    node_hide(A_BLINK_NODE_WORD);
    if (g_match_type & match_type::Demo) {
        hud_panels_hide();
        if (!(mem_u32(mem_u32(A_HUD_CLOCK_NODE_DISP)) & 0x80)) {
            for (u32 i = 0; i < 5; i++)
                node_hide(A_HUD_CLOCK_NODE_DISP + 220 * i);
        }
    } else if (match_hud_hidden()) {
        hud_panels_hide();
        if (g_match_type & match_type::Demo)  // the original tests it again (cannot be set here)
            goto tail;
    } else {
        if (mem_u8(A_OPT_HUD_OFF) == 0 && mem_s16(A_PANELS_ON) != 0)
            hud_panels_draw(0);
        else
            hud_panels_hide();
        goto tail;
    }
    if (mem_u16(A_HUD_FRAME) & 0xC)
        node_show(A_BLINK_NODE_WORD);
tail:
    hud_entrance_tick();
    hud_messages_play();
    mem_w16(A_HUD_FRAME, (u16)(mem_u16(A_HUD_FRAME) + 1));
}

// N64 0x800DE6EC: frees the HUD's memory, in this order:
// - With node_free_buffers: the digit panel nodes (4 slots x 3 digits, 0x80157F60, 660 / 220 apart) and the five
//   clock glyph nodes (0x801532E0).
// - With ptr_pair_free: the 11 digit glyph pairs (0x80153730).
// - Then sprites (sprite_free) and pairs: pin count and shadow (3 + 3: 0x80153948, 0x801539E8); count-out tens / ones
//   and their shadows (2 x 10: 0x80153E00, 0x80154210, 520 apart); 12 pairs at 0x80157CD0; the entrance title
//   sprites (0x80157E10, 0x80157F28); the panel pairs (4 at 0x801549D8); the two panel templates (0x801549F8); the
//   20 palettes (0x80154A08); three pairs at 0x80154EF0; 4 pairs at 0x80155178; the seven panel sprites of each of
//   4 slots (frame, bar, three badges, marker, name); the sprite at 0x801556B8.
// - Then hud_msg_quads_free.
void hud_free_nodes() {
    for (u32 slot = 0; slot < 4; slot++)
        for (u32 digit_index = 0; digit_index < 3; digit_index++)
            node_free_buffers(660 * slot + A_PANEL_NODES + 220 * digit_index);
    for (u32 i = 0; i < 5; i++)
        node_free_buffers(A_HUD_CLOCK_NODES + 220 * i);
    for (u32 i = 0; i < 11; i++)
        ptr_pair_free(A_DIGIT_GLYPHS + 8 * i);
    for (u32 i = 0; i < 3; i++) {
        sprite_free(A_HUD_PIN_SPRITES + 52 * i);
        sprite_free(A_HUD_PIN_SHADOW_SPRITES + 52 * i);
    }
    for (u32 k = 0; k < 2; k++) {
        for (u32 i = 0; i < 10; i++) {
            sprite_free(520 * k + A_CO_SPRITES + 52 * i);
            sprite_free(520 * k + A_CO_SHADOW_SPRITES + 52 * i);
        }
    }
    for (u32 i = 0; i < 12; i++)
        ptr_pair_free(A_ENTRANCE_TITLE_PAIRS + 8 * i);
    sprite_free(A_ENTRANCE_TITLE_SPRITE);
    sprite_free(A_ENTRANCE_FIXED_SPRITE);
    for (u32 i = 0; i < 4; i++)
        ptr_pair_free(A_PANEL_PAIRS + 8 * i);
    for (u32 i = 0; i < 2; i++)
        ptr_pair_free(A_PANEL_TEMPLATES + 8 * i);
    for (u32 i = 0; i < 20; i++)
        ptr_pair_free(A_PALETTES + 8 * i);
    ptr_pair_free(A_BADGE_8C_PAIR);
    ptr_pair_free(A_BADGE_SPECIAL_PAIR);
    ptr_pair_free(A_BADGE_EMPTY_PAIR);
    for (u32 i = 0; i < 4; i++)
        ptr_pair_free(A_HUD_ICON_PAIRS + 8 * i);
    for (u32 i = 0; i < 4; i++) {
        sprite_free(A_FRAME_SPRITES + 52 * i);
        sprite_free(A_BAR_SPRITES + 52 * i);
        sprite_free(A_BADGE_8C_SPRITES + 52 * i);
        sprite_free(A_BADGE_SPECIAL_SPRITES + 52 * i);
        sprite_free(A_BADGE_EMPTY_SPRITES + 52 * i);
        sprite_free(A_MARK_SPRITES + 52 * i);
        sprite_free(A_NAME_SPRITES + 52 * i);
    }
    sprite_free(A_BLINK_SPRITE);
    hud_msg_quads_free();
}

// N64 0x800DEA00: copies the panel image for the slot's side into the slot's own image buffer (pair 0x801549D8 +
// 8 slot, +0, past an 8-byte header): from template (0x801549F8, by panel place >> 1: 0 left, 1 right), past its own
// 8-byte header. The length is archive file 840's unpacked size less 8 (file_lookup; nothing is read from the file
// here). The place byte is not masked, so a set spirit marker bit (0x40 / 0x80) would index past the two templates.
void hud_panel_copy_template(u8 slot) {
    u32 info[4];
    file_lookup(info, 840);
    info[2] -= 8;
    u32 to = mem_u32(A_PANEL_PAIRS + 8u * slot) + 8;
    u32 from = mem_u32(A_PANEL_TEMPLATES + 8u * (u32)(mem_u8(slot_rec(slot)) >> 1)) + 8;
    for (u32 i = 0; i < info[2] >> 2; i++) {
        mem_w32(to, mem_u32(from));
        from += 4;
        to += 4;
    }
}

// N64 0x800DEAB0: places the panels.
// - The place of each slot (record byte +0): singles (g_match_type 0x1000; 2 and 3 are the ringside / run-in allies) slots 0-3 -> 1, 3,
//   2, 0; triple threat / handicap (0x28000) -> 0, 1, 3, 2; otherwise slot i -> i (0x80158E98 slots).
// - Then for each slot: clears bytes +1 to +3, sets x / y (+8 / +10) from 0x80144BD0 / 0x80144BD8, draws the panel
//   frame there (scale 1), the name at 0x80144BE0 / 0x80144BE8 scaled 0.95 x 0.6, marks the palette as none
//   (20), and the marker at x 0x80144B78, the frame's y, scaled 2 x 1 (anchors 0, colour white).
// - Last, clears the slots-in-play word 0x80158E96.
void hud_slots_layout() {
    if (g_match_type & match_type::Singles) {
        mem_w8(slot_rec(0), 1);
        mem_w8(slot_rec(1), 3);
        mem_w8(slot_rec(2), 2);
        mem_w8(slot_rec(3), 0);
    } else if (g_match_type & (match_type::TripleThreat | match_type::Handicap)) {
        mem_w8(slot_rec(1), 1);
        mem_w8(slot_rec(2), 3);
        mem_w8(slot_rec(0), 0);
        mem_w8(slot_rec(3), 2);
    } else {
        for (u32 i = 0; i < mem_u16(A_HUD_PANEL_COUNT); i++)
            mem_w8(slot_rec(i), (u8)i);
    }
    for (u32 i = 0; i < mem_u16(A_HUD_PANEL_COUNT); i++) {
        u32 rec = slot_rec(i);
        mem_w8(rec + 1, 0);
        mem_w8(rec + 2, 0);
        mem_w8(rec + 3, 0);
        mem_w16(rec + SLOT_X, mem_u16(A_FRAME_X + 2 * (mem_u8(rec) & 3)));
        mem_w16(rec + SLOT_Y, mem_u16(A_FRAME_Y + 2 * (mem_u8(rec) & 3)));
        HudTextStyle style;
        style.x = (s16)mem_u16(rec + SLOT_X);
        style.y = (s16)mem_u16(rec + SLOT_Y);
        style.anchor_x = 0.0f;
        style.anchor_y = 0.0f;
        style.scale_x = 1.0f;
        style.scale_y = 1.0f;
        style.r = style.g = style.b = style.a = 255;
        hud_text(A_FRAME_NODES + 220 * i, A_FRAME_SPRITES + 52 * i, &style);
        // The name keeps the first call's anchors and colour.
        style.x = (s16)mem_u16(A_NAME_X + 2 * (mem_u8(rec) & 3));
        style.y = (s16)mem_u16(A_NAME_Y + 2 * (mem_u8(rec) & 3));
        style.scale_x = 0.95f;  // 0x3F733333
        style.scale_y = 0.6f;   // 0x3F19999A
        hud_text(A_NAME_NODES + 220 * i, A_NAME_SPRITES + 52 * i, &style);
        mem_w8(A_PALETTE_NOW + i, 20);
        style.x = (s16)mem_u16(A_MARK_X + 2 * (mem_u8(rec) & 3));
        style.y = (s16)mem_u16(rec + SLOT_Y);
        style.anchor_x = 0.0f;
        style.anchor_y = 0.0f;
        style.scale_x = 2.0f;
        style.scale_y = 1.0f;
        style.r = style.g = style.b = style.a = 255;
        hud_text(A_MARK_NODES + 220 * i, A_MARK_SPRITES + 52 * i, &style);
    }
    mem_w16(A_HUD_SLOTS_IN_PLAY, 0);
}

// N64 0x800DEDE0: draws the wrestler panels each frame (`unused` is never read).
// - Step 1, palettes. With 3 or more panels: the slots in play (wrestlers_status_bits & 0xF) are saved to 0x80158E96
//   on a change, and each slot's palette is: elimination / triple threat (g_match_type 0xC000) its controller word
//   (0x800A6028) * 2 + its in-play bit, less 2 in a guest-referee match (0x80000) when the word is above 0;
//   otherwise (place & 2) + in-play bit + 2, but 0 for controller word 1 in a guest-referee match. With 1-2
//   panels: (place & 2) + 3. Either way +10 (or 0xD with the side bit, 1-2 panels) while SPECIAL (is_special) or
//   the spirit is 100, on the bounce phases 0-1 only: the panel flashes. A changed palette is copied in (8 words).
// - Step 2, per slot: the spirit (hud_spirit_value -> +4, the finisher-mode frames left -> +6). When it returns nonzero
//   and the value moved, the marker bit is set (0x40 rose, 0x80 fell) for 6 frames. The value goes to
//   0x800A84F0[slot].
//   Bar colour: below 40, (0, sqrt(v / 40), sqrt((40 - v) / 40)) x 255 (blue to green); from 40,
//   (sqrt((v - 40) / 60), sqrt((100 - v) / 60), 0) x 255 (green to red). While the marker runs it is blended by
//   frames left / 6 toward (255, 223, 191) on a rise or (64, 64, 127) on a fall; the bits clear when it ends.
//   With 3+ panels a slot out of play is drawn at half colour.
// - Step 3, bounce: period (100 - v) * 0.5 + 3 (5 at 100); the offset (0-10) rises over the first 15 % of the
//   period and falls over the rest. The phase (+2) advances only while no marker runs, back to 0 past the period.
// - Step 4, badge (node 0x80154B80):
//   - misc_flags 0x800 (slots_beaten) shows sprite 0x80154F08 scaled by the bounce, 5 up;
//   - else spirit 100 (finisher mode) shows 0x80154FD8 centred, 2 down, and under 150 frames left blinks off one
//     frame in every 2 / 4 (table 0x80144C18 by frames / 60: 1, 3, 3);
//   - else spirit 0 shows 0x801550A8; else hidden.
//   The spirit-100 badge makes the bar's bounce 10; the other two make it 0.
// - Step 5, spirit bar (node 0x801556F0, sprite 0x80155A60): length (spirit + bounce) * 0.5 + 5, height 4, in the
//   colour.
// - Step 6: the panel frame, name and bar nodes are shown if the frame was hidden.
// - Step 7, marker (node 0x80155198): hidden while a result is up (0x801594D0). Cage / ladder (g_match_type
//   0x110000): shown 2 frames in 6 (counter 0x801532C4 % 6 >= 4) while the slot reaches for the prize or climbs over
//   the cage top (slots_in_state_c4 bit slot or slot + 4). Otherwise shown on 8 frames of 16 (counter & 8 clear)
//   while illegal_man_may_be_in_ring and s16 0x800A8968 is below 10.
// - Last, the counter 0x801532C4 counts up.
void hud_panels_draw(s32 unused) {
    (void)unused;
    if (mem_u16(A_HUD_PANEL_COUNT) >= 3) {
        u32 in_play = wrestlers_status_bits() & 0xF;
        if (in_play != mem_u16(A_HUD_SLOTS_IN_PLAY))
            mem_w16(A_HUD_SLOTS_IN_PLAY, (u16)in_play);
        for (u32 slot = 0; slot < mem_u16(A_HUD_PANEL_COUNT); slot++) {
            u32 rec = slot_rec(slot);
            u32 type_bits = g_match_type;
            s32 in_play_bit = ((s32)in_play >> slot) & 1;
            s32 palette;
            if (type_bits & (match_type::Elimination | match_type::TripleThreat)) {
                s32 controller = mem_s32(A_SLOT_PAD_IN + 4 * slot);
                s32 base = in_play_bit | (s32)((u32)controller << 1);
                palette = base;
                if ((type_bits & match_type::GuestReferee) && controller > 0)
                    palette = base - 2;
            } else {
                s32 base = (s32)(mem_u8(rec) & 2) | in_play_bit;
                palette = base + 2;
                if (mem_s32(A_SLOT_PAD_IN + 4 * slot) == 1)
                    palette = (type_bits & match_type::GuestReferee) ? 0 : base + 2;
            }
            if (mem_u8(rec + SLOT_PHASE) < 2) {
                if (is_special((s32)slot))
                    palette += 10;
                else if (mem_s16(rec + SLOT_SPIRIT) == 100)
                    palette += 10;
            }
            panel_palette_set(slot, palette);
        }
    } else {
        for (u32 slot = 0; slot < mem_u16(A_HUD_PANEL_COUNT); slot++) {
            u32 rec = slot_rec(slot);
            s32 side = mem_u8(rec) & 2;
            s32 palette = side + 3;
            if (mem_u8(rec + SLOT_PHASE) < 2) {
                if (is_special((s32)slot))
                    palette = side | 0xD;
                else if (mem_s16(rec + SLOT_SPIRIT) == 100)
                    palette = side | 0xD;
            }
            panel_palette_set(slot, palette);
        }
    }

    for (u32 slot = 0; slot < mem_u16(A_HUD_PANEL_COUNT); slot++) {
        u32 rec = slot_rec(slot);
        u32 spirit = rec + SLOT_SPIRIT;
        u32 node_off = 220 * slot, sprite_off = 52 * slot;

        // The spirit and its rise / fall marker.
        s16 before = (s16)mem_u16(spirit);
        if (hud_spirit_value((s32)slot, spirit, rec + SLOT_TIMER)) {
            s16 now = mem_s16(spirit);
            if (now != before) {
                mem_w8(rec, (u8)(mem_u8(rec) | (before < now ? 0x40 : 0x80)));
                mem_w8(rec + SLOT_MARK, 6);
            }
        }
        mem_w8(A_SPIRIT_COPY + slot, (u8)mem_u16(spirit));

        // Bar colour.
        u32 red, green, blue;
        s32 level = mem_s16(spirit);
        if (level < 40) {
            red = 0;
            green = bar_channel(level, 0.025);
            blue = bar_channel(40 - mem_s16(spirit), 0.025);
        } else {
            red = bar_channel(level - 40, 0.016666666666666666);
            green = bar_channel(100 - mem_s16(spirit), 0.016666666666666666);
            blue = 0;
        }
        u8 rec_flags = mem_u8(rec);
        if (rec_flags & 0xC0) {
            f32 fade = (f32)((f64)(f32)(s32)mem_u8(rec + SLOT_MARK) * 0.16666666666666666);
            if (rec_flags & 0x40) {
                red = mark_blend(red, fade, 255.0f);
                green = mark_blend(green, fade, 223.0f);
                blue = mark_blend(blue, fade, 191.0f);
            } else {
                red = mark_blend(red, fade, 64.0f);
                green = mark_blend(green, fade, 64.0f);
                blue = mark_blend(blue, fade, 127.0f);
            }
            mem_w8(rec + SLOT_MARK, (u8)(mem_u8(rec + SLOT_MARK) - 1));
            if (mem_u8(rec + SLOT_MARK) == 0)
                mem_w8(rec, mem_u8(rec) & 0x3F);
        }
        if (mem_u16(A_HUD_PANEL_COUNT) >= 3 && !((mem_u16(A_HUD_SLOTS_IN_PLAY) >> slot) & 1)) {
            red = (red & 0xFF) >> 1;
            green = (green & 0xFF) >> 1;
            blue = (blue & 0xFF) >> 1;
        }

        // Bounce.
        s32 period_raw;
        if (mem_s16(spirit) < 100)
            period_raw = (s32)((f64)(100 - mem_s16(spirit)) * 0.5 + 3.0);
        else
            period_raw = 5;
        s16 period = (s16)period_raw;
        f64 period_double = (f64)period;
        f64 denominator = period_double * 0.15;
        u8 phase = mem_u8(rec + SLOT_PHASE);
        s32 numerator;
        if ((f64)(s32)phase <= denominator) {
            numerator = (s32)phase * 5;
        } else {
            denominator = period_double * 0.85;
            numerator = (period - (s32)phase) * 5;
        }
        s32 bounce = (s32)((f64)(numerator * 2) / denominator);
        if (!(mem_u8(rec) & 0xC0)) {
            mem_w8(rec + SLOT_PHASE, (u8)(mem_u8(rec + SLOT_PHASE) + 1));
            if ((s16)period_raw < (s32)mem_u8(rec + SLOT_PHASE))
                mem_w8(rec + SLOT_PHASE, 0);
        }

        // Badge.
        HudTextStyle style;
        style.x = (s16)mem_u16(A_BADGE_X + 2 * (mem_u8(rec) & 3));
        style.y = (s16)mem_u16(A_BADGE_Y + 2 * (mem_u8(rec) & 3));
        style.r = style.g = style.b = style.a = 255;
        if (((u32)slots_beaten() >> slot) & 1) {
            f64 grow = (f64)(s16)bounce * 0.02;
            node_show(A_BADGE_NODES + 0x14 + node_off);
            bounce = 0;
            style.anchor_x = 0.47f;  // 0x3EF0A3D7
            style.anchor_y = 0.0f;
            style.y = (s16)(style.y - 5);
            style.scale_x = (f32)(grow + 1.1);
            style.scale_y = (f32)(grow + 0.7);
            hud_text(A_BADGE_NODES + node_off, A_BADGE_8C_SPRITES + sprite_off, &style);
        } else {
            s16 slot_spirit = mem_s16(rec + SLOT_SPIRIT);
            if (slot_spirit == 100 || slot_spirit == 0) {
                node_show(A_BADGE_NODES + 0x14 + node_off);
                if (mem_s16(rec + SLOT_SPIRIT) == 100) {
                    f64 bounce_double = (f64)(s16)bounce;
                    style.y = (s16)(style.y + 2);
                    style.anchor_x = 0.5f;
                    style.anchor_y = 0.5f;
                    style.scale_x = (f32)(bounce_double * 0.04 + 1.4);
                    style.scale_y = (f32)(bounce_double * 0.02 + 0.8);
                    hud_text(A_BADGE_NODES + node_off, A_BADGE_SPECIAL_SPRITES + sprite_off, &style);
                    bounce = 10;
                    if (mem_s16(rec + SLOT_TIMER) < 150) {
                        if (mem_u8(rec + SLOT_BLINK) == 0)
                            node_hide(A_BADGE_NODES + 0x14 + node_off);
                        s16 seconds_left = (s16)(mem_s16(rec + SLOT_TIMER) / 60);
                        mem_w8(rec + SLOT_BLINK, (u8)(mem_u8(rec + SLOT_BLINK) + 1));
                        if (mem_u8(A_BLINK_RATE + (u32)(s32)seconds_left) < mem_u8(rec + SLOT_BLINK))
                            mem_w8(rec + SLOT_BLINK, 0);
                    }
                } else {
                    f64 grow = (f64)(s16)bounce * 0.02;
                    bounce = 0;
                    style.anchor_y = 0.0f;
                    style.y = (s16)(style.y - 5);
                    style.anchor_x = 0.47f;  // 0x3EF0A3D7
                    style.scale_x = (f32)(grow + 1.1);
                    style.scale_y = (f32)(grow + 0.7);
                    hud_text(A_BADGE_NODES + node_off, A_BADGE_EMPTY_SPRITES + sprite_off, &style);
                }
            } else {
                node_hide(A_BADGE_NODES + 0x14 + node_off);
            }
        }

        // Spirit bar.
        u32 place = mem_u8(rec) & 3;
        style.x = (s16)mem_u16(A_BADGE_X + 2 * place);
        style.y = (s16)mem_u16(A_BADGE_Y + 2 * place);
        style.x = (s16)(mem_u16(A_BADGE_X + 2 * place) - mem_u16(A_BAR_DX + 2 * place));
        style.anchor_y = 0.0f;
        style.anchor_x = mem_f32(A_BAR_ANCHOR + 4 * place);
        f32 length = (f32)(mem_s16(spirit) + (s16)bounce) * 0.5f;
        style.scale_y = 4.0f;
        style.r = (u8)red;
        style.g = (u8)green;
        style.b = (u8)blue;
        style.a = 255;
        style.scale_x = (f32)((f64)length + 5.0);
        hud_text(A_BAR_NODES + node_off, A_BAR_SPRITES + sprite_off, &style);

        // Show the panel if it was hidden.
        u32 frame = mem_u32(A_FRAME_NODES + 0x14 + node_off);
        u32 frame_word = mem_u32(frame);
        if (frame_word & 0x80) {
            mem_w32(frame, frame_word & ~0x80u);
            node_show(A_NAME_NODES + 0x14 + node_off);
            node_show(A_BAR_NODES + 0x14 + node_off);
        }

        // The marker: the illegal man may be in the ring, or (cage / ladder) the slot climbs.
        bool show = false;
        if (mem_s16(A_RESULT_SHOWN) == 0) {
            if (!(g_match_type & (match_type::Cage | match_type::Ladder))) {
                if (!(mem_u32(A_PANEL_FRAME) & 8) && illegal_man_may_be_in_ring((s32)slot) &&
                    mem_s16(A_ARENA_ID) < arena_id::FirstBackstage)
                    show = true;
            } else {
                if (((u32)slots_in_state_c4() & 0xFFFF) & (17u << slot)) {
                    if (mem_u32(A_PANEL_FRAME) % 6 >= 4)
                        show = true;
                }
            }
        }
        if (show)
            node_show(A_MARK_NODES + 0x14 + node_off);
        else
            node_hide(A_MARK_NODES + 0x14 + node_off);
    }
    mem_w32(A_PANEL_FRAME, mem_u32(A_PANEL_FRAME) + 1);
}

}  // namespace nm
