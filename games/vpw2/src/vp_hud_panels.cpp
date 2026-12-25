// vp_hud_panels.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud_panels.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800EC684: the HUD's per-frame entry.
// No Mercy: hud_draw_all (0x800DE58C).
// - `skip` does not end the function: it skips only the first part (No Mercy returns at once) and, in the panels
//   case, picks hud_panels_show over hud_panels_draw.
// - The hud_caption_tick call (below 3 slots) is new.
// - The 0x8015B7D0 / 0x8015D780 block is No Mercy's hud_message_tick (0x800DDAB4), inline here.
// - The clock-panel test is g_match_type 0x8000 (No Mercy 0x2000000).
// - There is no hud_entrance_tick before hud_messages_play.
// - First part, unless the low half of `skip` is set: with fewer than 3 slots in use (0x8015D788) runs
//   hud_caption_tick, then hud_counts_tick, then, while the s16 0x8015B7D0 is not negative, counts it up and, if the
//   word 0x8015D780 is not 0x801517A0, sets it to -1, clears 0x8016C014 and sets 0x8016C018 (panels on) to 1.
// - Then always: hides the node at word 0x8015C884, and
//   - g_match_type 0x8000: hides the panels and, if the first is showing, the five clock glyphs (words 0x80159CB4,
//     220 apart);
//   - HUD hidden (match_hud_hidden): hides the panels;
//   - otherwise, while byte 0x800A4052 is 0 and 0x8016C018 is set: hud_panels_draw(0) if the low half of `skip` is
//     0, else hud_panels_show; else hides the panels; then straight to the tail.
// - In the first two cases the node at 0x8015C884 shows while frame counter 0x80159B00 & 0xC (12 frames of 16).
// - Tail: hud_messages_play, then the counter 0x80159B00 counts up.
void hud_draw_all(s32 skip) {
    if ((u16)skip == 0) {
        if (mem_u16(A_HUD_PANEL_COUNT) < 3)  // slots in use (No Mercy's 0x80158E98)
            hud_caption_tick();
        hud_counts_tick();
        s16 timer = mem_s16(A_MSG_REFRESH_TIMER);
        if (timer >= 0) {
            u32 msg_ptr = mem_u32(A_MSG_PTR);  // cleared by hud_free_nodes
            mem_w16(A_MSG_REFRESH_TIMER, (u16)(timer + 1));
            if (msg_ptr != A_MSG_REFRESH_SCRIPT) {
                mem_w16(A_MSG_REFRESH_TIMER, (u16)-1);
                mem_w16(A_PLAY_LOCK, 0);
                mem_w16(A_PANELS_ON, 1);  // panels on (tested below; No Mercy's 0x801594DC)
            }
        }
    }
    {
        u32 node = mem_u32(0x8015C884);  // blink node (No Mercy's word 0x801555EC)
        mem_w32(node, mem_u32(node) | 0x80);
    }
    if (g_match_type & match_type::Demo) {
        hud_panels_hide();
        if (!(mem_u32(mem_u32(A_HUD_CLOCK_NODE_DISP)) & 0x80)) {
            for (u32 i = 0; i < 5; i++) {
                u32 node = mem_u32(A_HUD_CLOCK_NODE_DISP + 220 * i);  // clock glyph hide words
                mem_w32(node, mem_u32(node) | 0x80);
            }
        }
    } else if (match_hud_hidden()) {
        hud_panels_hide();
        if (g_match_type & match_type::Demo)  // the original tests it again (cannot be set here)
            goto tail;
    } else {
        if (mem_u8(A_OPT_HUD_OFF) == 0 && mem_s16(A_PANELS_ON) != 0) {  // panels off byte / panels on
            if ((u16)skip == 0)
                hud_panels_draw(0);
            else
                hud_panels_show();
        } else {
            hud_panels_hide();
        }
        goto tail;
    }
    if (mem_u16(0x80159B00) & 0xC) {
        u32 node = mem_u32(0x8015C884);
        mem_w32(node, mem_u32(node) & ~0x80u);
    }
tail:
    hud_messages_play();
    mem_w16(0x80159B00, (u16)(mem_u16(0x80159B00) + 1));  // hud_draw_all's frame counter
}

// N64 0x800EC85C: frees the HUD's memory.
// No Mercy: hud_free_nodes (0x800DE6EC). Different set:
// - no 4 x 3 digit panel nodes;
// - new: the node at 0x80159B10 (with word 0x80159B20 cleared), the three heap_free'd pointers, 18 pairs (No Mercy
//   3 + 3 sprites there), 15 + 15 sprites (No Mercy 12 pairs), 20 pairs at 0x8015D138 and 4 sprites at 0x8015D1D8
//   (No Mercy two entrance title sprites), the rules-0x10000 32 pairs, and the tail (clears, node hides, 4 sprites);
// - 2 pairs at 0x8015C318 (No Mercy 4);
// - the last per-slot sprite is one fixed address (No Mercy steps the name sprite by 52);
// - no hud_msg_quads_free at the end.
// In this order:
// - the five clock glyph nodes (0x80159CA0, 220 apart) with node_free_buffers;
// - 11 pairs at 0x8015A0F0 with ptr_pair_free;
// - clears word 0x80159B20 and frees the node at 0x80159B10;
// - frees and clears the three heap pointers at 0x80159BEC;
// - 18 pairs at 0x80159BF8;
// - sprites 3 + 3 (0x8015A308, 0x8015A3A8), 2 x (10 + 10) (0x8015A7C0, 0x8015ABD0, 520 apart), 15 + 15 (0x8015B1B0,
//   0x8015B4C0);
// - 20 pairs at 0x8015D138; 4 sprites at 0x8015D1D8;
// - the panel pairs (4 at 0x8015BB78), the two panel templates (0x8015BB98), the 20 palettes (0x8015BBA8);
// - pairs 0x8015C090 / 98 / A0; 2 pairs at 0x8015C318;
// - with g_match_rules 0x10000, 16 + 16 pairs (0x8015C768, 0x8015C7E8);
// - the six panel sprites of each of 4 slots (frame, 0x8015CCF8, three at 0x8015C0A8 / 0x8015C178 / 0x8015C248,
//   marker) and the sprite at 0x8015C950 once a slot;
// - then clears 0x8015D780 / 0x8015D784 and, for 4 slots, hides the node at word 0x8015D2C4 and frees the sprite at
//   0x8015D620.
void hud_free_nodes() {
    for (u32 i = 0; i < 5; i++)
        node_free_buffers(A_HUD_CLOCK_NODES + 220 * i);  // clock glyph nodes
    for (u32 i = 0; i < 11; i++)
        ptr_pair_free(A_DIGIT_GLYPHS + 8 * i);
    mem_w32(A_HUD_CAPTION_NODE_DL, 0);
    node_free_buffers(A_HUD_CAPTION_NODE);
    for (u32 i = 0; i < 3; i++) {
        heap_free(mem_u32(A_HUD_CAPTION_BUFS + 4 * i));
        mem_w32(A_HUD_CAPTION_BUFS + 4 * i, 0);
    }
    for (u32 i = 0; i < 18; i++)
        ptr_pair_free(A_HUD_CAPTION_GLYPHS + 8 * i);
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
    for (u32 i = 0; i < 15; i++) {
        sprite_free(A_CLOCK_EVENT_SPRITES + 52 * i);
        sprite_free(A_CLOCK_EVENT_LAYER_SPRITES + 52 * i);
    }
    for (u32 i = 0; i < 20; i++)
        ptr_pair_free(A_BLOWS_PAIRS + 8 * i);
    for (u32 i = 0; i < 4; i++)
        sprite_free(A_BLOWS_SPRITES + 52 * i);
    for (u32 i = 0; i < 4; i++)
        ptr_pair_free(A_PANEL_PAIRS + 8 * i);  // each slot's panel image / palette
    for (u32 i = 0; i < 2; i++)
        ptr_pair_free(A_PANEL_TEMPLATES + 8 * i);  // the two panel templates
    for (u32 i = 0; i < 20; i++)
        ptr_pair_free(A_PALETTES + 8 * i);  // panel palettes
    ptr_pair_free(A_BADGE_SPECIAL_ALT_PAIR);
    ptr_pair_free(A_BADGE_SPECIAL_PAIR);
    ptr_pair_free(A_BADGE_EMPTY_PAIR);
    for (u32 i = 0; i < 2; i++)
        ptr_pair_free(A_HUD_ICON_PAIRS + 8 * i);
    if (g_match_rules & match_rules::PointRule) {
        for (u32 i = 0; i < 16; i++) {
            ptr_pair_free(A_MARK_PAIRS_SLOT0 + 8 * i);
            ptr_pair_free(A_MARK_PAIRS_OTHERS + 8 * i);
        }
    }
    for (u32 i = 0; i < 4; i++) {
        sprite_free(A_FRAME_SPRITES + 52 * i);  // panel frame
        sprite_free(A_BAR_SPRITES + 52 * i);
        sprite_free(A_BADGE_SPECIAL_ALT_SPRITES + 52 * i);
        sprite_free(A_BADGE_SPECIAL_SPRITES + 52 * i);
        sprite_free(A_BADGE_EMPTY_SPRITES + 52 * i);
        sprite_free(A_MARK_SPRITES + 52 * i);  // marker
        // ? the same address every pass (the asm reloads the constant; No Mercy steps its name sprite by 52)
        sprite_free(A_BLINK_SPRITE);
    }
    mem_w32(A_MSG_PTR, 0);  // compared with 0x801517A0 by hud_draw_all
    mem_w16(A_MSG_FILE_BASE, 0);
    for (u32 i = 0; i < 4; i++) {
        u32 node = mem_u32(0x8015D2C4 + 220 * i);
        mem_w32(node, mem_u32(node) | 0x80);
        sprite_free(A_MSG_SPRITES + 52 * i);
    }
}

// N64 0x800ECC58: copies the panel image for the slot's side into the slot's own image buffer (pair 0x8015BB78 +
// 8 slot, +0, past an 8-byte header): from template (0x8015BB98, by panel place >> 1), past its own 8-byte header.
// The length is archive file 970's unpacked size less 8 (file_lookup; nothing is read from the file here). The place
// byte (slot record 0x8015B7D8 + 12 slot, +0) is not masked.
// No Mercy: hud_panel_copy_template (0x800DEA00). No difference found beyond the file id (970, No Mercy 840) and
// addresses.
void hud_panel_copy_template(u8 slot) {
    u32 info[4];
    file_lookup(info, 970);
    info[2] -= 8;
    u32 to = mem_u32(A_PANEL_PAIRS + 8u * slot) + 8;
    u32 from = mem_u32(A_PANEL_TEMPLATES + 8u * (u32)(mem_u8(A_PANEL_SLOTS + 12u * slot) >> 1)) + 8;
    for (u32 i = 0; i < info[2] >> 2; i++) {
        mem_w32(to, mem_u32(from));
        from += 4;
        to += 4;
    }
}

// N64 0x800ECD08: places the panels.
// No Mercy: hud_slots_layout (0x800DEAB0).
// - The place choice is by slot count (< 3: 1, 3 for slots 0 / 1 only), not by g_match_type 0x1000 / 0x28000.
// - No name draw (No Mercy draws the name at 0.95 x 0.6).
// - The marker has a new g_match_rules 0x10000 variant (other x table, y 32, anchors 0.5, two byte writes, hidden).
// - The place of each slot (record byte +0, records 0x8015B7D8, 12 bytes): with fewer than 3 slots in use
//   (u16 0x8015D788) slot 0 -> 1 and slot 1 -> 3, otherwise slot i -> i.
// - Then for each slot: clears bytes +1 to +3, sets x / y (+8 / +10) from the u16 tables 0x80151EB0 / 0x80151EB8 by
//   place & 3, draws the panel frame there (node 0x8015B808, sprite 0x8015BC48; anchors 0, scale 1, white), marks the
//   palette as none (20, 0x8015BD18), then the marker (node 0x8015C328, sprite 0x8015C698, scale 2 x 1, white):
//   - without g_match_rules 0x10000 at x 0x80151E64[place & 3] and the frame's y, anchors 0;
//   - with it at x 0x80151E6C[place & 3], y 32, anchors 0.5, then clears byte 0x8015C86C + slot, sets
//     0x8015C868 + slot to 0xFF and hides the marker node.
// - Last, clears the word 0x8015D786.
void hud_slots_layout() {
    if (mem_u16(A_HUD_PANEL_COUNT) < 3) {
        mem_w8(A_PANEL_SLOTS, 1);       // slot 0 place
        mem_w8(A_PANEL_SLOTS + 12, 3);  // slot 1 place
    } else {
        for (u32 i = 0; i < mem_u16(A_HUD_PANEL_COUNT); i++)
            mem_w8(A_PANEL_SLOTS + 12 * i, (u8)i);
    }
    for (u32 i = 0; i < mem_u16(A_HUD_PANEL_COUNT); i++) {
        u32 rec = A_PANEL_SLOTS + 12 * i;
        mem_w8(rec + 1, 0);
        mem_w8(rec + 2, 0);
        mem_w8(rec + 3, 0);
        mem_w16(rec + 8, mem_u16(0x80151EB0 + 2 * (mem_u8(rec) & 3)));   // frame x
        mem_w16(rec + 10, mem_u16(0x80151EB8 + 2 * (mem_u8(rec) & 3)));  // frame y
        HudTextStyle style;
        style.x = (s16)mem_u16(rec + 8);
        style.y = (s16)mem_u16(rec + 10);
        style.anchor_x = 0.0f;
        style.anchor_y = 0.0f;
        style.scale_x = 1.0f;
        style.scale_y = 1.0f;
        style.r = style.g = style.b = style.a = 255;
        hud_text(A_FRAME_NODES + 220 * i, A_FRAME_SPRITES + 52 * i, &style);  // panel frame
        mem_w8(A_PALETTE_NOW + i, 20);  // palette copied in: none
        if (!(g_match_rules & match_rules::PointRule)) {
            style.x = (s16)mem_u16(0x80151E64 + 2 * (mem_u8(rec) & 3));
            style.y = (s16)mem_u16(rec + 10);
            style.anchor_x = 0.0f;
            style.anchor_y = 0.0f;
            style.scale_x = 2.0f;
            style.scale_y = 1.0f;
            style.r = style.g = style.b = style.a = 255;
            hud_text(A_MARK_NODES + 220 * i, A_MARK_SPRITES + 52 * i, &style);  // marker
        } else {
            style.x = (s16)mem_u16(A_MARKER_X_POINT_RULE + 2 * (mem_u8(rec) & 3));
            style.y = 32;
            style.anchor_x = 0.5f;
            style.anchor_y = 0.5f;
            style.scale_x = 2.0f;
            style.scale_y = 1.0f;
            style.r = style.g = style.b = style.a = 255;
            hud_text(A_MARK_NODES + 220 * i, A_MARK_SPRITES + 52 * i, &style);
            mem_w8(A_MARK_POP + i, 0);
            mem_w8(A_MARK_SHOWN + i, 0xFF);
            u32 node = mem_u32(A_MARK_NODE_DISP + 220 * i);  // the marker node's hide word (node + 0x14)
            mem_w32(node, mem_u32(node) | 0x80);
        }
    }
    mem_w16(A_HUD_SLOTS_IN_PLAY, 0);  // No Mercy's slots-in-play word (0x80158E96)
}

// File-local helpers of hud_panels_draw (No Mercy's anonymous-namespace helpers of nm_hud_panels.cpp, renamed so they
// cannot collide with whatever the other hud_panels group defines; the integrator may merge them).

// A display node's hide word holds a pointer to the node's display record; bit 0x80 of its first word hides it.
static void panels_node_hide(u32 word) {
    u32 node = mem_u32(word);
    mem_w32(node, mem_u32(node) | 0x80);
}
static void panels_node_show(u32 word) {
    u32 node = mem_u32(word);
    mem_w32(node, mem_u32(node) & ~0x80u);
}

// trunc.w.s with the compiler's unsigned fix-up (values from 2^31 have it subtracted and bit 31 set).
static u32 panels_f32_to_u32(f32 value) {
    if (2147483648.0f <= value)
        return (u32)(s32)(value - 2147483648.0f) | 0x80000000u;
    return (u32)(s32)value;
}
// The same for a double (trunc.w.d).
static u32 panels_f64_to_u32(f64 value) {
    if (2147483648.0 <= value)
        return (u32)(s32)(value - 2147483648.0) | 0x80000000u;
    return (u32)(s32)value;
}

// sqrtf((f32)((f64)(f32)level * scale)) * 255.0f: one colour channel of the spirit bar (cvt.s.w, cvt.d.s, mul.d,
// cvt.s.d, sqrtf, mul.s).
static u32 panels_bar_channel(s32 level, f64 scale) {
    return panels_f32_to_u32(sqrtf_n64((f32)((f64)(f32)level * scale)) * 255.0f);
}

// Moves a channel toward `target` as the spirit marker runs: (channel & 0xFF) * (1.0 - progress) in double plus
// progress * target in single, converted to double for the add.
static u32 panels_mark_blend(u32 channel, f32 progress, f32 target) {
    f32 toward = progress * target;
    f64 keep = 1.0 - (f64)progress;
    return panels_f64_to_u32((f64)(s32)(channel & 0xFF) * keep + (f64)toward);
}

// N64 0x800ED020: draws the wrestler panels each frame.
// No Mercy: hud_panels_draw (0x800DEDE0).
// - Palette choice: the triple threat / elimination test is g_match_type 0x400 (not 0xC000) and there is no
//   guest-referee (0x80000) adjustment in either branch.
// - The badge has no misc_flags 0x800 case and the spirit-100 (finisher-mode)
//   badge picks between two sprites by meter_flags 8.
// - Only the bar node is re-shown with the frame (No Mercy also shows the name).
// - The marker section is different: no result-up or 0x800A8968 tests, the cage-top / ladder-prize blink (g_match_type
//   0x110000) is replaced by a g_match_rules 0x10000 texture pop-in, and a strike-exchange count indicator is new.
// Panel slot records are 12 bytes at 0x8015B7D8 (u8 +0 the place in bits 0-1 and the spirit marker in bits 6-7,
// +1 badge blink counter, +2 bounce phase, +3 marker frames left, s16 +4 the spirit shown, +6 the
// finisher-mode frames left); 0x8015D788 (u16) panels in use.
// - Step 1, palettes:
//   - With 3 or more panels: the slots in play (wrestlers_status_bits & 0xF) are saved to 0x8015D786 on a change;
//     each slot's palette is, with g_match_type 0x400, controller word (0x800A24B0) * 2 + in-play bit, else
//     (place & 2) + in-play bit + 2.
//   - With 1-2 panels: (place & 2) + 3.
//   - +10 (or | 0xD with 1-2 panels) while SPECIAL (meter_flags 2) or at spirit 100, on bounce phases 0-1 only.
//   - A changed palette is copied in (8 words).
// - Step 2, per slot: the spirit (hud_spirit_value), its rise / fall marker (6 frames), the copy at 0x800A3178, the
//   bar colour (blue-green-red by sqrt, blended toward a flash colour while the marker runs, halved for a slot out
//   of play with 3+ panels), the bounce, the badge (spirit 100, finisher mode: its badge, one of
//   two sprites by meter_flags 8, blinking under 150 frames left; spirit 0: the empty badge; else hidden) and the
//   spirit bar.
// - Step 3: the frame node shown again (with the bar) if it was hidden.
// - Step 4, marker (node 0x8015C328): under the point rule (g_match_rules 0x10000), the wrestler's points
//   (+0x30C, -1 for an empty slot: hidden) as a texture, with a 60-frame pop-in each time they change;
//   otherwise the marker of an illegal man allowed into the ring (illegal_man_may_be_in_ring), on 8 frames of 16
//   (counter
//   0x80159B04 & 8 clear).
// - Step 5, strike-exchange count (node 0x8015CDC8): while the slot is in state 0x5A its aux_timer (blows left)
//   picks the texture; drawn when it changes to a positive value and the node was hidden; hidden at 0 or below.
// - Last, the counter 0x80159B04 counts up.
void hud_panels_draw(s32 unused) {
    (void)unused;  // a0 is never read
    if (mem_u16(A_HUD_PANEL_COUNT) >= 3) {
        u32 in_play = wrestlers_status_bits() & 0xF;
        if (in_play != mem_u16(A_HUD_SLOTS_IN_PLAY))
            mem_w16(A_HUD_SLOTS_IN_PLAY, (u16)in_play);  // slots in play last seen (No Mercy's A_SLOTS_IN)
        for (u32 slot = 0; slot < mem_u16(A_HUD_PANEL_COUNT); slot++) {
            u32 rec = A_PANEL_SLOTS + 12 * slot;  // panel slot record
            s32 in_play_bit = (s32)in_play >> slot & 1;
            s32 palette;
            if (g_match_type & match_type::Elimination)  // controller word (No Mercy's A_CONTROLLER)
                palette = in_play_bit | (s32)((u32)mem_s32(A_SLOT_PAD_IN + 4 * slot) << 1);
            else
                palette = ((s32)(mem_u8(rec) & 2) | in_play_bit) + 2;
            if (mem_u8(rec + 2) < 2) {  // bounce phase 0-1: flash
                if (is_special((s32)slot))  // meter_flags & 2: SPECIAL (No Mercy's is_special)
                    palette += 10;
                else if (mem_s16(rec + 4) == 100)
                    palette += 10;
            }
            // Copy the palette (pair +4, 8 words) over the slot's panel palette when it changed.
            u8 palette_id = (u8)palette;
            if (palette_id != mem_u8(A_PALETTE_NOW + slot)) {  // palette now (No Mercy's A_PALETTE_NOW)
                u32 from = mem_u32(A_PALETTES + 8u * palette_id + 4);  // palettes (No Mercy's A_PALETTES)
                u32 to = mem_u32(A_PANEL_PAIRS + 8u * slot + 4);         // panel pairs (No Mercy's A_PANEL_PAIRS)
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
                if (is_special((s32)slot))
                    palette = side | 0xD;
                else if (mem_s16(rec + 4) == 100)
                    palette = side | 0xD;
            }
            u8 palette_id = (u8)palette;
            if (palette_id != mem_u8(A_PALETTE_NOW + slot)) {
                u32 from = mem_u32(A_PALETTES + 8u * palette_id + 4);
                u32 to = mem_u32(A_PANEL_PAIRS + 8u * slot + 4);
                for (u32 k = 0; k < 8; k++)
                    mem_w32(to + 4 * k, mem_u32(from + 4 * k));
                mem_w8(A_PALETTE_NOW + slot, (u8)palette);
            }
        }
    }

    for (u32 slot = 0; slot < mem_u16(A_HUD_PANEL_COUNT); slot++) {
        u32 rec = A_PANEL_SLOTS + 12 * slot;
        u32 spirit_addr = rec + 4;
        u32 node_off = 220 * slot, sprite_off = 52 * slot;

        // The spirit and its rise / fall marker.
        s16 before = (s16)mem_u16(spirit_addr);
        if (hud_spirit_value((s32)slot, spirit_addr, rec + 6)) {
            s16 now = mem_s16(spirit_addr);
            if (now != before) {
                mem_w8(rec, (u8)(mem_u8(rec) | (before < now ? 0x40 : 0x80)));
                mem_w8(rec + 3, 6);
            }
        }
        // The spirit shown, for other code (No Mercy's A_SPIRIT_COPY).
        mem_w8(0x800A3178 + slot, (u8)mem_u16(spirit_addr));

        // Bar colour: blue to green below 40, green to red from 40.
        u32 red, green, blue;
        s32 spirit = mem_s16(spirit_addr);
        if (spirit < 40) {
            red = 0;
            green = panels_bar_channel(spirit, 0.025);
            blue = panels_bar_channel(40 - mem_s16(spirit_addr), 0.025);
        } else {
            red = panels_bar_channel(spirit - 40, 0.016666666666666666);
            green = panels_bar_channel(100 - mem_s16(spirit_addr), 0.016666666666666666);
            blue = 0;
        }
        u8 flags = mem_u8(rec);
        if (flags & 0xC0) {
            f32 progress = (f32)((f64)(f32)(s32)mem_u8(rec + 3) * 0.16666666666666666);
            if (flags & 0x40) {  // rose: toward (255, 223, 191)
                red = panels_mark_blend(red, progress, 255.0f);
                green = panels_mark_blend(green, progress, 223.0f);
                blue = panels_mark_blend(blue, progress, 191.0f);
            } else {  // fell: toward (64, 64, 127)
                red = panels_mark_blend(red, progress, 64.0f);
                green = panels_mark_blend(green, progress, 64.0f);
                blue = panels_mark_blend(blue, progress, 127.0f);
            }
            mem_w8(rec + 3, (u8)(mem_u8(rec + 3) - 1));
            if (mem_u8(rec + 3) == 0)
                mem_w8(rec, mem_u8(rec) & 0x3F);
        }
        // Out of play: half colour.
        if (mem_u16(A_HUD_PANEL_COUNT) >= 3 && !((mem_u16(A_HUD_SLOTS_IN_PLAY) >> slot) & 1)) {
            red = (red & 0xFF) >> 1;
            green = (green & 0xFF) >> 1;
            blue = (blue & 0xFF) >> 1;
        }

        // Bounce: period (100 - spirit) * 0.5 + 3 (5 at 100); rises over the first 15 % and falls over the rest.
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
        if (!(mem_u8(rec) & 0xC0)) {  // the phase advances only while no marker runs
            mem_w8(rec + 2, (u8)(mem_u8(rec + 2) + 1));
            if ((s16)period_raw < (s32)mem_u8(rec + 2))
                mem_w8(rec + 2, 0);
        }

        // Badge (node 0x8015BD20, hide word 0x8015BD34).
        HudTextStyle style;
        s16 shown = mem_s16(rec + 4);
        if (shown == 100 || shown == 0) {
            style.x = (s16)mem_u16(0x80151EC0 + 2 * (mem_u8(rec) & 3));  // badge x by place (No Mercy's A_BADGE_X)
            style.y = (s16)mem_u16(0x80151EE0 + 2 * (mem_u8(rec) & 3));  // badge y by place (No Mercy's A_BADGE_Y)
            style.r = style.g = style.b = style.a = 255;
            panels_node_show(A_BADGE_NODE_DISP + node_off);
            if (mem_s16(rec + 4) == 100) {
                // The finisher-mode badge, centred, 2 down; the sprite by meter_flags & 8.
                u32 sprite = is_special_alt_badge((s32)slot) ? A_BADGE_SPECIAL_ALT_SPRITES + sprite_off : A_BADGE_SPECIAL_SPRITES + sprite_off;
                f64 bounce_double = (f64)(s16)bounce;
                style.y = (s16)(style.y + 2);
                style.anchor_x = 0.5f;
                style.anchor_y = 0.5f;
                style.scale_x = (f32)(bounce_double * 0.04 + 1.4);
                style.scale_y = (f32)(bounce_double * 0.02 + 0.8);
                hud_text(A_BADGE_NODES + node_off, sprite, &style);
                bounce = 10;
                if (mem_s16(rec + 6) < 150) {  // under 150 finisher-mode frames left: blink
                    if (mem_u8(rec + 1) == 0)
                        panels_node_hide(A_BADGE_NODE_DISP + node_off);
                    s16 seconds_left = (s16)(mem_s16(rec + 6) / 60);
                    mem_w8(rec + 1, (u8)(mem_u8(rec + 1) + 1));
                    if (mem_u8(0x80151EE8 + (u32)(s32)seconds_left) < mem_u8(rec + 1))  // blink rate by frames / 60
                        mem_w8(rec + 1, 0);
                }
            } else {
                // Empty badge, 5 up, scaled by the bounce.
                f64 scale_step = (f64)(s16)bounce * 0.02;
                bounce = 0;
                style.anchor_y = 0.0f;
                style.y = (s16)(style.y - 5);
                style.anchor_x = 0.47f;  // 0x3EF0A3D7
                style.scale_x = (f32)(scale_step + 1.1);
                style.scale_y = (f32)(scale_step + 0.7);
                hud_text(A_BADGE_NODES + node_off, A_BADGE_EMPTY_SPRITES + sprite_off, &style);
            }
        } else {
            panels_node_hide(A_BADGE_NODE_DISP + node_off);
        }

        // Spirit bar (node 0x8015C988, sprite 0x8015CCF8): length (spirit + bounce) * 0.5 + 5, height 4.
        style.x = (s16)mem_u16(0x80151EC0 + 2 * (mem_u8(rec) & 3));
        style.y = (s16)mem_u16(0x80151EE0 + 2 * (mem_u8(rec) & 3));
        style.x = (s16)(mem_u16(0x80151EC0 + 2 * (mem_u8(rec) & 3)) - mem_u16(0x80151EC8 + 2 * (mem_u8(rec) & 3)));  // - bar dx
        style.anchor_y = 0.0f;
        style.anchor_x = mem_f32(0x80151ED0 + 4 * (mem_u8(rec) & 3));  // bar anchor by place (No Mercy's A_BAR_ANCHOR)
        f32 length = (f32)(mem_s16(spirit_addr) + (s16)bounce) * 0.5f;
        style.r = (u8)red;
        style.g = (u8)green;
        style.scale_y = 4.0f;
        style.b = (u8)blue;
        style.a = 255;
        style.scale_x = (f32)((f64)length + 5.0);
        hud_text(A_BAR_NODES + node_off, A_BAR_SPRITES + sprite_off, &style);

        // Show the bar again if the panel frame (hide word 0x8015B81C) was hidden, and the frame.
        u32 frame_hide = mem_u32(A_FRAME_NODE_DISP + node_off);
        u32 frame_word = mem_u32(frame_hide);
        if (frame_word & 0x80) {
            mem_w32(frame_hide, frame_word & ~0x80u);
            panels_node_show(A_BAR_NODE_DISP + node_off);
        }

        // Marker (node 0x8015C328, hide word 0x8015C33C; sprite 0x8015C698).
        if (!(g_match_rules & match_rules::PointRule)) {
            // Marker of an illegal man allowed into the ring: 8 frames of 16.
            if (!(mem_u32(0x80159B04) & 8) && illegal_man_may_be_in_ring((s32)slot))
                panels_node_show(A_MARK_NODE_DISP + node_off);
            else
                panels_node_hide(A_MARK_NODE_DISP + node_off);
        } else {
            // The point rule (g_match_rules 0x10000): the wrestler's points (Wrestler +0x30C, -1 for an empty
            // slot) as a texture, popped in on a change.
            s8 last = mem_s8(A_MARK_SHOWN + slot);
            if (last != wrestler_points((s32)slot)) {
                s32 points = wrestler_points((s32)slot);  // the original calls it again
                mem_w8(A_MARK_SHOWN + slot, (u8)points);
                if ((s8)points >= 0) {
                    if (slot == 0) {
                        // ? slot 0 has its own table (0x8015C768) and re-reads the byte; slots 1-3 share 0x8015C7E8.
                        u32 pair = A_MARK_PAIRS_SLOT0 + 8 * (s32)mem_s8(A_MARK_SHOWN);
                        mem_w32(0x8015C6B8, mem_u32(pair));      // sprite +32: texture
                        mem_w32(0x8015C6BC, mem_u32(pair + 4));  // sprite +36: palette
                        texture_load(A_MARK_SPRITES, 0, 0);
                        mem_w32(0x8015C6B8, 0);
                        mem_w32(0x8015C6BC, 0);
                    } else {
                        u32 pair = A_MARK_PAIRS_OTHERS + 8 * (s32)(s8)points;
                        u32 sprite = A_MARK_SPRITES + sprite_off;
                        mem_w32(sprite + 32, mem_u32(pair));
                        mem_w32(sprite + 36, mem_u32(pair + 4));
                        texture_load(sprite, 0, 0);
                        mem_w32(sprite + 32, 0);
                        mem_w32(sprite + 36, 0);
                    }
                }
                mem_w8(A_MARK_POP + slot, 60);  // pop-in frames left
            }
            if (mem_s8(A_MARK_SHOWN + slot) < 0) {
                panels_node_hide(A_MARK_NODE_DISP + node_off);
            } else {
                panels_node_show(A_MARK_NODE_DISP + node_off);
                u8 pop_left = mem_u8(A_MARK_POP + slot);
                if (pop_left != 0) {
                    mem_w8(A_MARK_POP + slot, (u8)(pop_left - 1));
                    if ((u8)(pop_left - 1) != 0) {
                        style.scale_x = 1.5f;
                        style.scale_y = 1.0f;
                        if (mem_u8(A_MARK_POP + slot) & 8)  // blinks off 8 frames of 16
                            panels_node_hide(A_MARK_NODE_DISP + node_off);
                    } else {
                        style.scale_x = 1.0f;
                        style.scale_y = 0.75f;
                    }
                    style.r = style.g = style.b = 255;
                    style.y = 32;
                    style.anchor_x = 0.5f;
                    style.anchor_y = 0.3f;  // 0x3E99999A
                    style.a = 255;
                    style.x = (s16)mem_u16(A_MARKER_X_POINT_RULE + 2 * (mem_u8(rec) & 3));  // marker x by place
                    hud_text(A_MARK_NODES + node_off, A_MARK_SPRITES + sprite_off, &style);
                }
            }
        }

        // Strike-exchange count (node 0x8015CDC8, hide word 0x8015CDDC; sprite 0x8015D1D8): grapple_strikes_blows_left is the
        // slot's aux_timer (blows left) while in state 0x5A (grapple strikes, attacker), else -1.
        if (grapple_strikes_blows_left((s32)slot) != mem_s8(A_BLOWS_SHOWN + slot)) {
            s32 n = grapple_strikes_blows_left((s32)slot);  // the original calls it again
            mem_w8(A_BLOWS_SHOWN + slot, (u8)n);
            s32 blows_left = (s8)n;
            if (blows_left <= 0) {
                panels_node_hide(A_BLOWS_NODE_DISP + node_off);
            } else {
                // Left-hand panels (place 0-1) use table 0x8015D130, right-hand 0x8015D180, by the count.
                u32 pair = ((mem_u8(rec) & 3) < 2 ? 0x8015D130 : 0x8015D180) + 8 * blows_left;
                u32 sprite = A_BLOWS_SPRITES + sprite_off;
                mem_w32(sprite + 32, mem_u32(pair));
                mem_w32(sprite + 36, mem_u32(pair + 4));
                texture_load(sprite, 0, 0);
                mem_w32(sprite + 32, 0);
                mem_w32(sprite + 36, 0);
                if (mem_u32(mem_u32(A_BLOWS_NODE_DISP + node_off)) & 0x80) {  // drawn only when it was hidden
                    style.x = (s16)mem_u16(0x80151E4C + 2 * (mem_u8(rec) & 3));
                    style.y = (s16)mem_u16(0x80151E54 + 2 * (mem_u8(rec) & 3));
                    style.r = style.g = style.b = 255;
                    style.anchor_x = 0.0f;
                    style.anchor_y = 0.0f;
                    style.scale_x = 1.0f;
                    style.scale_y = 1.0f;
                    style.a = 255;
                    hud_text(A_BLOWS_NODES + node_off, A_BLOWS_SPRITES + sprite_off, &style);
                    panels_node_show(A_BLOWS_NODE_DISP + node_off);
                }
            }
        }
    }
    mem_w32(0x80159B04, mem_u32(0x80159B04) + 1);  // the panels' frame counter (No Mercy's A_PANEL_FRAME)
}

}  // namespace vpw2
