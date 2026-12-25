// wm_hud_panels.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud_panels.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// Panel slot records, 12 bytes a slot at 0x80156A60 (No Mercy 0x80154638): u8 +0 the panel place in bits 0-1 and
// the spirit marker in bits 6-7 (0x40 rose, 0x80 fell); +1 the badge blink counter; +2 the bounce phase; +3 the
// marker's frames left (6); s16 +4 the spirit shown, +6 the SPECIAL frames left (both written by hud_spirit_value,
// No Mercy's hud_spirit_value); s16 +8 / +10 the panel frame's x / y (hud_slots_layout).
// static here (No Mercy keeps the same helper in its file's anonymous namespace; no N64 address of its own).
static u32 panel_slot_rec(u32 slot) { return 0x80156A60u + 12u * slot; }

// Sets / clears bit 0x80 (hidden) of the display word a node's hide-word pointer points to. static (No Mercy's
// node_hide / node_show helpers; the original writes them inline).
static void panel_node_hide(u32 word) {
    u32 n = mem_u32(word);
    mem_w32(n, mem_u32(n) | 0x80);
}
static void panel_node_show(u32 word) {
    u32 n = mem_u32(word);
    mem_w32(n, mem_u32(n) & ~0x80u);
}

// trunc.w.s with the compiler's unsigned fix-up (values from 2^31 have it subtracted and bit 31 set). static.
static u32 panel_f32_to_u32(f32 f) {
    if (2147483648.0f <= f)
        return (u32)(s32)(f - 2147483648.0f) | 0x80000000u;
    return (u32)(s32)f;
}
// The same for a double (trunc.w.d). static.
static u32 panel_f64_to_u32(f64 d) {
    if (2147483648.0 <= d)
        return (u32)(s32)(d - 2147483648.0) | 0x80000000u;
    return (u32)(s32)d;
}

// sqrtf((f32)((f64)(f32)v * k)) * 255.0f: one colour channel of the spirit bar (cvt.s.w, cvt.d.s, mul.d, cvt.s.d,
// sqrtf, mul.s). static.
static u32 panel_bar_channel(s32 v, f64 k) { return panel_f32_to_u32(sqrtf_n64((f32)((f64)(f32)v * k)) * 255.0f); }

// Moves a channel toward `target` as the spirit marker runs: (f64)(c & 0xFF) * (1.0 - t) + (f64)(t * target).
// static.
static u32 panel_mark_blend(u32 c, f32 t, f32 target) {
    f32 tt = t * target;
    f64 keep = 1.0 - (f64)t;
    return panel_f64_to_u32((f64)(s32)(c & 0xFF) * keep + (f64)tt);
}

// Copies palette `index` (pair 0x80156E30 + 8 index, its +4 word: 8 words) over the slot's panel palette (pair
// 0x80156E00 + 8 slot, +4) when it differs from the one noted in A_PALETTE_NOW. static (the original has the copy
// inline in both loops).
static void panel_palette_set(u32 slot, s32 index) {
    u8 i = (u8)index;
    if (i == mem_u8(A_PALETTE_NOW + slot))
        return;
    u32 from = mem_u32(0x80156E34u + 8u * i);     // palette i's colours (No Mercy A_PALETTES + 4)
    u32 to = mem_u32(A_PANEL_PAIR_PALETTE + 8u * slot);    // the slot's panel palette (No Mercy A_PANEL_PAIRS + 4)
    for (u32 k = 0; k < 8; k++)
        mem_w32(to + 4 * k, mem_u32(from + 4 * k));
    mem_w8(A_PALETTE_NOW + slot, (u8)index);
}

// N64 0x800E7844: the HUD's per-frame entry. Unless the low half of `skip` is set: steps the caption image
// (hud_caption_tick, with fewer than 3 panels), runs hud_counts_tick and the opening-message timer; then hides the
// node at word 0x80157A14 and draws or hides the panels; last hud_entrance_tick, hud_messages_play and the frame
// counter 0x801552D0.
// No Mercy: hud_draw_all (0x800DE58C). Differences:
// - The skip test now covers only the first part (No Mercy returns at once).
// - hud_caption_tick is called here (with fewer than 3 panels); No Mercy has no such call.
// - No Mercy's hud_message_tick is inline (timer 0x80156A5C, message 0x8014C7F0, then 0x80166E64 = 0 and the
//   panels-on word 0x80166E68 = 1).
// - No attract-demo branch (No Mercy hides the panels and the clock under match_type::Demo).
// - With the panels on but `skip` set it calls 0x800E9110 (named hud_panels_show, which shows the frame and bar
//   nodes) instead of hud_panels_draw.
// Steps:
// - Skip clear: hud_caption_tick when 0x801586F2 < 3; hud_counts_tick; while the s16 timer 0x80156A5C is not
//   negative it counts up, and once A_MSG_PTR is no longer 0x8014C7F0 it goes to -1, 0x80166E64 = 0 and
//   0x80166E68 = 1.
// - Hides the node at word 0x80157A14.
// - HUD hidden (match_hud_hidden): hides the panels; the 0x80157A14 node shows while 0x801552D0 & 0xC.
// - Otherwise, with option byte A_OPT_HUD_OFF 0 and 0x80166E68 set: hud_panels_draw(0) (skip clear) or
//   0x800E9110 (skip set); else hides the panels.
void hud_draw_all(s32 skip) {
    if ((u16)skip == 0) {
        if (mem_u16(A_HUD_PANEL_COUNT) < 3)
            hud_caption_tick();
        hud_counts_tick();
        s16 timer = mem_s16(A_MSG_REFRESH_TIMER);  // No Mercy A_MSG_REFRESH_TIMER
        if (timer >= 0) {
            mem_w16(A_MSG_REFRESH_TIMER, (u16)(timer + 1));
            if (mem_u32(A_MSG_PTR) != A_MSG_REFRESH_SCRIPT) {  // No Mercy A_MSG_REFRESH_SCRIPT
                mem_w16(A_MSG_REFRESH_TIMER, 0xFFFF);
                mem_w16(A_PLAY_LOCK, 0);  // No Mercy A_PLAY_LOCK
                mem_w16(A_PANELS_ON, 1);  // No Mercy A_PANELS_ON
            }
        }
    }
    panel_node_hide(0x80157A14);  // No Mercy A_BLINK_NODE_WORD
    if ((u8)match_hud_hidden()) {
        hud_panels_hide();
        if (mem_u16(0x801552D0) & 0xC)  // No Mercy A_HUD_FRAME
            panel_node_show(0x80157A14);
    } else if (mem_u8(A_OPT_HUD_OFF) == 0 && mem_s16(A_PANELS_ON) != 0) {
        if ((u16)skip == 0)
            hud_panels_draw(0);
        else
            hud_panels_show();  // ? 0x800E9110 shows the frame and bar nodes of 4 slots (No Mercy's hud_panels_show by its code)
    } else {
        hud_panels_hide();
    }
    hud_entrance_tick();
    hud_messages_play();
    mem_w16(0x801552D0, (u16)(mem_u16(0x801552D0) + 1));
}

// N64 0x800E79AC: frees the HUD's memory, in this order:
// No Mercy: hud_free_nodes (0x800DE6EC). Largely the same list at this game's addresses, with these differences:
// - No panel digit nodes (4 x 3).
// - New: the node 0x801552E0 (its word 0x801552F0 cleared first), three heap blocks (words 0x801553BC,
//   heap_free) and 19 pairs at 0x801553C8.
// - Two more sprite pairs at 0x80156988 / 0x801569F0.
// - The panel sprites are six per slot (frame, bar, two SPECIAL badges, empty badge, marker) plus 0x80157AE0, freed
//   four times; there is no name sprite.
// - The message nodes / sprites are freed inline (No Mercy's hud_msg_quads_free, without its file-base clear), then
//   the sprite at 0x801586B8.
// The order:
// - node_free_buffers: the five clock glyph nodes (0x80155470, 220 apart).
// - ptr_pair_free: the 11 digit glyph pairs (0x801558C0).
// - Word 0x801552F0 = 0, node_free_buffers(0x801552E0).
// - heap_free (heap free) on the three words at 0x801553BC (not cleared).
// - ptr_pair_free: 19 pairs at 0x801553C8.
// - sprite_free: pin count 1-3 and shadows (0x80155AD8, 0x80155B78); count-out tens / ones and shadows (2 x 10,
//   A_CO_SPRITES / A_CO_SHADOW_SPRITES, 520 apart); 2 + 2 at 0x80156988 / 0x801569F0.
// - ptr_pair_free: 12 entrance title pairs (0x80157F58); sprite_free 0x80158098, 0x801581B0; ptr_pair_free: the 4
//   panel pairs (0x80156E00), 2 templates (0x80156E20), 20 palettes (0x80156E30), 0x80157318 / 20 / 28, 4 pairs
//   at 0x801575A0.
// - Per slot (4): sprite_free frame (0x80156ED0), bar (A_BAR_SPRITES), 0x80157330, 0x80157400,
//   A_BADGE_EMPTY_SPRITES, marker (0x80157930), and 0x80157AE0 (the same sprite each time).
// - A_MSG_PTR = 0; for the 4 message nodes (hide words 0x801581FC, 220 apart): hidden, then the sprite
//   (A_MSG_SPRITES + 52 i) freed. Last sprite_free(0x801586B8).
void hud_free_nodes() {
    for (u32 i = 0; i < 5; i++)
        node_free_buffers(A_HUD_CLOCK_NODES + 220 * i);  // clock glyph nodes (No Mercy A_HUD_CLOCK_NODES)
    for (u32 i = 0; i < 11; i++)
        ptr_pair_free(A_DIGIT_GLYPHS + 8 * i);  // digit glyphs (No Mercy A_DIGIT_GLYPHS)
    mem_w32(A_HUD_CAPTION_NODE_DL, 0);
    node_free_buffers(A_HUD_CAPTION_NODE);  // ? a node No Mercy's list does not have (its +0x10 word cleared first)
    for (u32 i = 0; i < 3; i++)
        heap_free(mem_u32(A_HUD_CAPTION_BUFS + 4 * i));  // heap free; the words are not cleared
    for (u32 i = 0; i < 19; i++)
        ptr_pair_free(A_HUD_CAPTION_GLYPHS + 8 * i);
    for (u32 i = 0; i < 3; i++) {
        sprite_free(A_HUD_PIN_SPRITES + 52 * i);  // pin count 1-3 (A_HUD_PIN_SPRITES_BY_COUNT + 52)
        sprite_free(A_HUD_PIN_SHADOW_SPRITES + 52 * i);  // their shadows (A_HUD_PIN_SHADOW_SPRITES_BY_COUNT + 52)
    }
    for (u32 k = 0; k < 2; k++) {
        for (u32 i = 0; i < 10; i++) {
            sprite_free(520 * k + A_CO_SPRITES + 52 * i);
            sprite_free(520 * k + A_CO_SHADOW_SPRITES + 52 * i);
        }
    }
    for (u32 i = 0; i < 2; i++) {
        sprite_free(A_CLOCK_EVENT_SPRITES + 52 * i);
        sprite_free(A_CLOCK_EVENT_LAYER_SPRITES + 52 * i);
    }
    for (u32 i = 0; i < 12; i++)
        ptr_pair_free(A_ENTRANCE_TITLE_PAIRS + 8 * i);  // entrance title pairs (No Mercy A_ENTRANCE_TITLE_PAIRS)
    sprite_free(A_ENTRANCE_TITLE_SPRITE);  // No Mercy A_ENTRANCE_TITLE_SPRITE
    sprite_free(A_ENTRANCE_FIXED_SPRITE);  // No Mercy A_ENTRANCE_FIXED_SPRITE
    for (u32 i = 0; i < 4; i++)
        ptr_pair_free(A_PANEL_PAIRS + 8 * i);  // panel image / palette pairs (No Mercy A_PANEL_PAIRS)
    for (u32 i = 0; i < 2; i++)
        ptr_pair_free(A_PANEL_TEMPLATES + 8 * i);  // panel templates (No Mercy A_PANEL_TEMPLATES)
    for (u32 i = 0; i < 20; i++)
        ptr_pair_free(A_PALETTES + 8 * i);  // palettes (No Mercy A_PALETTES)
    ptr_pair_free(A_BADGE_SPECIAL_SHORT_PAIR);
    ptr_pair_free(A_BADGE_SPECIAL_PAIR);
    ptr_pair_free(A_BADGE_EMPTY_PAIR);
    for (u32 i = 0; i < 4; i++)
        ptr_pair_free(A_HUD_ICON_PAIRS + 8 * i);  // No Mercy A_HUD_ICON_PAIRS
    for (u32 i = 0; i < 4; i++) {
        sprite_free(A_FRAME_SPRITES + 52 * i);         // panel frame
        sprite_free(A_BAR_SPRITES + 52 * i);       // spirit bar
        sprite_free(A_BADGE_SPECIAL_SHORT_SPRITES + 52 * i);         // SPECIAL badge (meter_flags 0x08)
        sprite_free(A_BADGE_SPECIAL_SPRITES + 52 * i);         // SPECIAL badge
        sprite_free(A_BADGE_EMPTY_SPRITES + 52 * i);
        sprite_free(A_MARK_SPRITES + 52 * i);         // marker
        sprite_free(A_BLINK_SPRITE);                   // ? the same sprite on each of the four passes
    }
    mem_w32(A_MSG_PTR, 0);
    for (u32 i = 0; i < 4; i++) {
        panel_node_hide(0x801581FCu + 220 * i);  // message node hide words (No Mercy A_MSG_NODES + 0x14)
        sprite_free(A_MSG_SPRITES + 52 * i);
    }
    sprite_free(A_MSG_SHARED_SPRITE);  // the message quads' shared fifth sprite (not in No Mercy's list)
}

// N64 0x800E7D54: copies the panel image for the slot's side into the slot's own image buffer.
// No Mercy: hud_panel_copy_template (0x800DEA00). File 1180 where No Mercy has 840.
// - Destination: pair 0x80156E00 + 8 slot, +0, past an 8-byte header.
// - Source: the template (pair 0x80156E20 by panel place >> 1), past its own 8-byte header.
// - Length: archive file 1180's unpacked size less 8 (file_lookup only for the size).
// - The place byte is not masked, so a set spirit marker bit (0x40 / 0x80) would index past the two templates.
void hud_panel_copy_template(u8 slot) {
    u32 file_info[4];
    file_lookup(file_info, 1180);
    file_info[2] -= 8;
    u32 to = mem_u32(A_PANEL_PAIRS + 8u * slot) + 8;
    u32 from = mem_u32(A_PANEL_TEMPLATES + 8u * (u32)(mem_u8(panel_slot_rec(slot)) >> 1)) + 8;
    for (u32 i = 0; i < file_info[2] >> 2; i++) {
        mem_w32(to, mem_u32(from));
        from += 4;
        to += 4;
    }
}

// N64 0x800E7E04: places the panels.
// No Mercy: hud_slots_layout (0x800DEAB0). Differences:
// - The places come from the panel count, not the match type: with fewer than 3 panels slot 0 -> 1 and
//   slot 1 -> 3, else slot i -> i.
// - No second part (name) is drawn.
// - The marker is drawn at the slot's y with x from 0x8014CA94, scaled 2 x 1; in match type 0x20000 a second
//   marker is drawn with node 0x80157778 and sprite 0x80157998 (the marker arrays' entry slot + 2).
// Steps:
// - Places (record byte +0) as above.
// - Then for each slot: clears bytes +1 to +3, sets x / y (+8 / +10) from u16 tables 0x8014CAD4 / 0x8014CADC by
//   place, draws the panel frame there (node 0x80156A90, sprite 0x80156ED0; scale 1, anchors 0, white), marks the
//   palette as none (20), and the marker(s).
// - Last, clears the slots-in-play word A_HUD_SLOTS_IN_PLAY.
void hud_slots_layout() {
    if (mem_u16(A_HUD_PANEL_COUNT) < 3) {
        mem_w8(panel_slot_rec(0), 1);
        mem_w8(panel_slot_rec(1), 3);
    } else {
        for (u32 i = 0; i < mem_u16(A_HUD_PANEL_COUNT); i++)
            mem_w8(panel_slot_rec(i), (u8)i);
    }
    for (u32 i = 0; i < mem_u16(A_HUD_PANEL_COUNT); i++) {
        u32 rec = panel_slot_rec(i);
        mem_w8(rec + 1, 0);
        mem_w8(rec + 2, 0);
        mem_w8(rec + 3, 0);
        mem_w16(rec + 8, mem_u16(0x8014CAD4u + 2 * (mem_u8(rec) & 3)));   // frame x by place
        mem_w16(rec + 10, mem_u16(0x8014CADCu + 2 * (mem_u8(rec) & 3)));  // frame y by place
        HudTextStyle style;
        style.x = (s16)mem_u16(rec + 8);
        style.y = (s16)mem_u16(rec + 10);
        style.anchor_x = 0.0f;
        style.anchor_y = 0.0f;
        style.scale_x = 1.0f;
        style.scale_y = 1.0f;
        style.r = style.g = style.b = style.a = 255;
        hud_text(A_FRAME_NODES + 220 * i, A_FRAME_SPRITES + 52 * i, &style);  // panel frame (No Mercy A_FRAME_NODES / A_FRAME_SPRITES)
        mem_w8(A_PALETTE_NOW + i, 20);
        // The marker: x from the u16 table 0x8014CA94 by place (No Mercy A_MARK_X), the slot's y, scale 2 x 1.
        style.x = (s16)mem_u16(0x8014CA94u + 2 * (mem_u8(rec) & 3));
        style.y = (s16)mem_u16(rec + 10);
        style.anchor_x = 0.0f;
        style.anchor_y = 0.0f;
        style.scale_x = 2.0f;
        style.scale_y = 1.0f;
        style.r = style.g = style.b = style.a = 255;
        hud_text(A_MARK_NODES + 220 * i, A_MARK_SPRITES + 52 * i, &style);  // marker node / sprite
        if (g_match_type & match_type::Cage) {
            // ? a second marker from the same arrays two entries on (node 0x801575C0 + 440, sprite 0x80157930 + 104)
            style.x = (s16)mem_u16(0x8014CA94u + 2 * (mem_u8(rec) & 3));
            style.y = (s16)mem_u16(rec + 10);
            style.anchor_x = 0.0f;
            style.anchor_y = 0.0f;
            style.scale_x = 2.0f;
            style.scale_y = 1.0f;
            style.r = style.g = style.b = style.a = 255;
            hud_text(0x80157778u + 220 * i, 0x80157998u + 52 * i, &style);
        }
    }
    mem_w16(A_HUD_SLOTS_IN_PLAY, 0);
}

// N64 0x800E8140: draws the wrestler panels each frame (`unused` is never read).
// No Mercy: hud_panels_draw (0x800DEDE0). Differences beyond the addresses:
// - Palettes with 3+ panels test match type 0x400 only (controller word * 2 + in-play bit, no guest-referee
//   adjustment) and otherwise (place & 2 | bit) + 2 with no controller test.
// - No slots_beaten badge.
// - The spirit-100 badge sprite is 0x80157330 or 0x80157400 by is_finisher_mode_short (meter_flags 0x08).
// - The frame show un-hides the frame and bar (no name part).
// - The marker has no result-shown or arena test; in match type 0x20000 (No Mercy 0x110000) it shows on
//   frames % 6 < 4 through the node two entries on (0x80157778), the slot's own marker hidden when not climbing.
// - The frame counter 0x801552D2 is a u16.
// Steps:
// - Step 1, palettes. With 3 or more panels: the slots in play (wrestlers_status_bits & 0xF) are saved to
//   A_HUD_SLOTS_IN_PLAY on a change; palette = match type 0x400: (controller word A_SLOT_PAD_IN << 1) | in-play
//   bit, else ((place & 2) | in-play bit) + 2. With 1-2 panels: (place & 2) + 3. +10 (or (place & 2) | 0xD with
//   1-2 panels) while is_special (meter_flags 0x02, No Mercy is_special) or spirit 100, on bounce phases 0-1 only.
// - Step 2, per slot: the spirit (hud_spirit_value -> +4, the SPECIAL frames left -> +6); when it returns nonzero and
//   the value moved, the marker bit (0x40 rose, 0x80 fell) for 6 frames; the value to byte 0x8009D9C8[slot].
//   Bar colour as No Mercy's (sqrt tables, 40 breakpoint), blended toward (255, 223, 191) / (64, 64, 127) while the
//   marker runs; with 3+ panels a slot out of play at half colour.
// - Step 3, bounce: period (100 - v) * 0.5 + 3 (5 at 100); the phase advances while no marker runs.
// - Step 4, badge (node 0x80156FA8): spirit 100 shows the SPECIAL badge centred, 2 down, bounce 10, blinking under
//   150 frames left (table 0x8014CB0C by frames / 60); spirit 0 shows the empty badge 5 up, bounce 0; else hidden.
// - Step 5, spirit bar (node 0x80157B18, A_BAR_SPRITES): length (spirit + bounce) * 0.5 + 5, height 4.
// - Step 6, frame (node 0x80156A90) and bar shown if the frame was hidden; the marker as above.
// - Last, the counter 0x801552D2 counts up.
void hud_panels_draw(s32 unused) {
    (void)unused;
    if (mem_u16(A_HUD_PANEL_COUNT) >= 3) {
        u32 in_play = wrestlers_status_bits() & 0xF;
        if (in_play != mem_u16(A_HUD_SLOTS_IN_PLAY))
            mem_w16(A_HUD_SLOTS_IN_PLAY, (u16)in_play);
        for (u32 slot = 0; slot < mem_u16(A_HUD_PANEL_COUNT); slot++) {
            u32 rec = panel_slot_rec(slot);
            s32 in_play_bit = ((s32)in_play >> slot) & 1;
            s32 palette;
            if (g_match_type & match_type::Elimination)
                palette = in_play_bit | (s32)((u32)mem_s32(A_SLOT_PAD_IN + 4 * slot) << 1);
            else
                palette = ((s32)(mem_u8(rec) & 2) | in_play_bit) + 2;
            if (mem_u8(rec + 2) < 2) {
                if ((u8)is_special((s8)slot))
                    palette += 10;
                else if (mem_s16(rec + 4) == 100)
                    palette += 10;
            }
            panel_palette_set(slot, palette);
        }
    } else {
        for (u32 slot = 0; slot < mem_u16(A_HUD_PANEL_COUNT); slot++) {
            u32 rec = panel_slot_rec(slot);
            s32 side = mem_u8(rec) & 2;
            s32 palette = side + 3;
            if (mem_u8(rec + 2) < 2) {
                if ((u8)is_special((s8)slot))
                    palette = side | 0xD;
                else if (mem_s16(rec + 4) == 100)
                    palette = side | 0xD;
            }
            panel_palette_set(slot, palette);
        }
    }

    for (u32 slot = 0; slot < mem_u16(A_HUD_PANEL_COUNT); slot++) {
        u32 rec = panel_slot_rec(slot);
        u32 spirit_addr = rec + 4;
        u32 node_off = 220 * slot, sprite_off = 52 * slot;

        // The spirit and its rise / fall marker.
        s16 before = (s16)mem_u16(spirit_addr);
        if ((u8)hud_spirit_value((s8)slot, spirit_addr, rec + 6)) {
            s16 now = mem_s16(spirit_addr);
            if (now != before) {
                mem_w8(rec, (u8)(mem_u8(rec) | (before < now ? 0x40 : 0x80)));
                mem_w8(rec + 3, 6);
            }
        }
        // the spirit shown, for other code (No Mercy A_SPIRIT_COPY)
        mem_w8(0x8009D9C8u + slot, (u8)mem_u16(spirit_addr));

        // Bar colour.
        u32 red, green, blue;
        s32 level = mem_s16(spirit_addr);
        if (level < 40) {
            red = 0;
            green = panel_bar_channel(level, 0.025);
            blue = panel_bar_channel(40 - mem_s16(spirit_addr), 0.025);
        } else {
            red = panel_bar_channel(level - 40, 0.016666666666666666);
            green = panel_bar_channel(100 - mem_s16(spirit_addr), 0.016666666666666666);
            blue = 0;
        }
        u8 rec_flags = mem_u8(rec);
        if (rec_flags & 0xC0) {
            f32 fade = (f32)((f64)(f32)(s32)mem_u8(rec + 3) * 0.16666666666666666);
            if (rec_flags & 0x40) {
                red = panel_mark_blend(red, fade, 255.0f);
                green = panel_mark_blend(green, fade, 223.0f);
                blue = panel_mark_blend(blue, fade, 191.0f);
            } else {
                red = panel_mark_blend(red, fade, 64.0f);
                green = panel_mark_blend(green, fade, 64.0f);
                blue = panel_mark_blend(blue, fade, 127.0f);
            }
            mem_w8(rec + 3, (u8)(mem_u8(rec + 3) - 1));
            if (mem_u8(rec + 3) == 0)
                mem_w8(rec, mem_u8(rec) & 0x3F);
        }
        if (mem_u16(A_HUD_PANEL_COUNT) >= 3 && !((mem_u16(A_HUD_SLOTS_IN_PLAY) >> slot) & 1)) {
            red = (red & 0xFF) >> 1;
            green = (green & 0xFF) >> 1;
            blue = (blue & 0xFF) >> 1;
        }

        // Bounce.
        s32 period_raw;
        if (mem_s16(spirit_addr) < 100)
            period_raw = (s32)((f64)(100 - mem_s16(spirit_addr)) * 0.5 + 3.0);
        else
            period_raw = 5;
        s16 period = (s16)period_raw;
        f64 period_double = (f64)period;
        f64 denominator = period_double * 0.15;
        u8 phase = mem_u8(rec + 2);
        s32 numerator;
        if ((f64)(s32)phase <= denominator) {
            numerator = (s32)phase * 5;
        } else {
            denominator = period_double * 0.85;
            numerator = (period - (s32)phase) * 5;
        }
        s32 bounce = (s32)((f64)(numerator * 2) / denominator);
        if (!(mem_u8(rec) & 0xC0)) {
            mem_w8(rec + 2, (u8)(mem_u8(rec + 2) + 1));
            if ((s16)period_raw < (s32)mem_u8(rec + 2))
                mem_w8(rec + 2, 0);
        }

        // Badge (node 0x80156FA8 + 220 slot, hide word +0x14).
        HudTextStyle style;
        s16 slot_spirit = mem_s16(spirit_addr);
        if (slot_spirit == 100 || slot_spirit == 0) {
            style.x = (s16)mem_u16(0x8014CAE4u + 2 * (mem_u8(rec) & 3));  // badge x by place (No Mercy A_BADGE_X)
            style.y = (s16)mem_u16(0x8014CB04u + 2 * (mem_u8(rec) & 3));  // badge y by place (No Mercy A_BADGE_Y)
            style.r = style.g = style.b = style.a = 255;
            panel_node_show(A_BADGE_NODES + 0x14 + node_off);
            if (mem_s16(spirit_addr) == 100) {
                u32 sprite = (u8)is_finisher_mode_short((s8)slot) ? A_BADGE_SPECIAL_SHORT_SPRITES + sprite_off : A_BADGE_SPECIAL_SPRITES + sprite_off;
                f64 bounce_double = (f64)(s16)bounce;
                style.y = (s16)(style.y + 2);
                style.anchor_x = 0.5f;
                style.anchor_y = 0.5f;
                style.scale_x = (f32)(bounce_double * 0.04 + 1.4);
                style.scale_y = (f32)(bounce_double * 0.02 + 0.8);
                hud_text(A_BADGE_NODES + node_off, sprite, &style);
                bounce = 10;
                if (mem_s16(rec + 6) < 150) {
                    if (mem_u8(rec + 1) == 0)
                        panel_node_hide(A_BADGE_NODES + 0x14 + node_off);
                    s16 seconds_left = (s16)(mem_s16(rec + 6) / 60);
                    mem_w8(rec + 1, (u8)(mem_u8(rec + 1) + 1));
                    if (mem_u8(0x8014CB0Cu + (u32)(s32)seconds_left) < mem_u8(rec + 1))  // blink rate (No Mercy A_BLINK_RATE)
                        mem_w8(rec + 1, 0);
                }
            } else {
                f64 grow = (f64)(s16)bounce * 0.02;
                style.anchor_x = 0.47f;  // 0x3EF0A3D7
                style.anchor_y = 0.0f;
                bounce = 0;
                style.y = (s16)(style.y - 5);
                style.scale_x = (f32)(grow + 1.1);
                style.scale_y = (f32)(grow + 0.7);
                hud_text(A_BADGE_NODES + node_off, A_BADGE_EMPTY_SPRITES + sprite_off, &style);
            }
        } else {
            panel_node_hide(A_BADGE_NODES + 0x14 + node_off);
        }

        // Spirit bar.
        u32 place = mem_u8(rec) & 3;
        style.x = (s16)mem_u16(0x8014CAE4u + 2 * place);
        style.y = (s16)mem_u16(0x8014CB04u + 2 * place);
        style.x = (s16)(mem_u16(0x8014CAE4u + 2 * place) - mem_u16(0x8014CAECu + 2 * place));  // badge x - bar dx
        style.anchor_x = mem_f32(0x8014CAF4u + 4 * place);  // f32 by place (No Mercy A_BAR_ANCHOR)
        style.anchor_y = 0.0f;
        f32 length = (f32)(mem_s16(spirit_addr) + (s16)bounce) * 0.5f;
        style.scale_y = 4.0f;
        style.r = (u8)red;
        style.g = (u8)green;
        style.b = (u8)blue;
        style.a = 255;
        style.scale_x = (f32)((f64)length + 5.0);
        hud_text(A_BAR_NODES + node_off, A_BAR_SPRITES + sprite_off, &style);  // bar node (No Mercy A_BAR_NODES)

        // Show the panel frame and bar if the frame was hidden, then the marker.
        bool cage = (g_match_type & match_type::Cage) != 0;  // No Mercy tests 0x110000 (cage / ladder) here
        // frame node hide word (No Mercy A_FRAME_NODE_DISP)
        u32 frame_hide_addr = mem_u32(A_FRAME_NODE_DISP + node_off);
        u32 frame_hide_word = mem_u32(frame_hide_addr);
        if (frame_hide_word & 0x80) {
            mem_w32(frame_hide_addr, frame_hide_word & ~0x80u);
            panel_node_show(A_BAR_NODE_DISP + node_off);  // bar node hide word
        }
        if (!cage) {
            if (!(mem_u16(0x801552D2) & 8) && (u8)illegal_man_may_be_in_ring((s8)slot))
                panel_node_show(A_MARK_NODE_DISP + node_off);  // marker node hide word
            else
                panel_node_hide(A_MARK_NODE_DISP + node_off);
        } else {
            if (((u32)(u8)slots_in_state_b5() >> slot) & 1) {
                if ((u16)(mem_u16(0x801552D2) % 6) < 4)
                    panel_node_show(0x8015778Cu + node_off);  // ? the marker node two entries on (as hud_slots_layout's second marker)
                else
                    panel_node_hide(0x8015778Cu + node_off);
            } else {
                panel_node_hide(A_MARK_NODE_DISP + node_off);
                panel_node_hide(0x8015778Cu + node_off);
            }
        }
    }
    mem_w16(0x801552D2, (u16)(mem_u16(0x801552D2) + 1));  // the panels' frame counter (No Mercy A_PANEL_FRAME, a u32 there)
}

}  // namespace wm2000
