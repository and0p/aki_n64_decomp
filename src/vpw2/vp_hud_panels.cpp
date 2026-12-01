// vp_hud_panels.cpp: see README.md. Ported by difference from src/nomercy/nm_hud_panels.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800EC684: the HUD's per-frame entry. Unless the low half of `skip` is set: with fewer than 3 slots in use
// (0x8015D788) runs func_800EF3BC, then hud_draw_panels, then, while the s16 0x8015B7D0 is not negative, counts it
// up and, if the word 0x8015D780 is not 0x801517A0, sets it to -1, clears 0x8016C014 and sets 0x8016C018 (panels
// on) to 1. Then always: hides the node at word 0x8015C884, and
//  - g_match_type 0x8000: hides the panels and, if the first is showing, the five clock glyphs (words 0x80159CB4,
//    220 apart);
//  - HUD hidden (match_hud_hidden): hides the panels;
//  - otherwise, while byte 0x800A4052 is 0 and 0x8016C018 is set: hud_panels_draw(0) if the low half of `skip` is 0,
//    else hud_message_tick; else hides the panels; then straight to the tail.
// In the first two cases the node at 0x8015C884 shows while frame counter 0x80159B00 & 0xC (12 frames of 16).
// Tail: hud_draw_bars, then the counter 0x80159B00 counts up.
// No Mercy: hud_draw_all (0x800DE58C). `skip` does not end the function: it skips only the first part (No Mercy
// returns at once) and, in the panels case, picks hud_message_tick over hud_panels_draw. The func_800EF3BC call
// (below 3 slots) and the 0x8015B7D0 / 0x8015D780 block are new; hud_message_tick is not called every frame; the
// clock-panel test is g_match_type 0x8000 (No Mercy 0x2000000); there is no hud_entrance_tick before hud_draw_bars.
void hud_draw_all(s32 skip) {
    if ((u16)skip == 0) {
        if (mem_u16(0x8015D788) < 3)  // slots in use (No Mercy's 0x80158E98)
            func_800EF3BC();
        hud_draw_panels();
        s16 c = mem_s16(0x8015B7D0);
        if (c >= 0) {
            u32 p = mem_u32(0x8015D780);  // cleared by hud_free_nodes
            mem_w16(0x8015B7D0, (u16)(c + 1));
            if (p != 0x801517A0) {
                mem_w16(0x8015B7D0, (u16)-1);
                mem_w16(0x8016C014, 0);
                mem_w16(0x8016C018, 1);  // panels on (tested below; No Mercy's 0x801594DC)
            }
        }
    }
    {
        u32 n = mem_u32(0x8015C884);  // blink node (No Mercy's word 0x801555EC)
        mem_w32(n, mem_u32(n) | 0x80);
    }
    if (g_match_type & 0x8000) {
        hud_panels_hide();
        if (!(mem_u32(mem_u32(0x80159CB4)) & 0x80)) {
            for (u32 i = 0; i < 5; i++) {
                u32 n = mem_u32(0x80159CB4 + 220 * i);  // clock glyph hide words
                mem_w32(n, mem_u32(n) | 0x80);
            }
        }
    } else if (match_hud_hidden()) {
        hud_panels_hide();
        if (g_match_type & 0x8000)  // the original tests it again (cannot be set here)
            goto tail;
    } else {
        if (mem_u8(0x800A4052) == 0 && mem_s16(0x8016C018) != 0) {  // panels off byte / panels on
            if ((u16)skip == 0)
                hud_panels_draw(0);
            else
                hud_message_tick();
        } else {
            hud_panels_hide();
        }
        goto tail;
    }
    if (mem_u16(0x80159B00) & 0xC) {
        u32 n = mem_u32(0x8015C884);
        mem_w32(n, mem_u32(n) & ~0x80u);
    }
tail:
    hud_draw_bars();
    mem_w16(0x80159B00, (u16)(mem_u16(0x80159B00) + 1));  // hud_draw_all's frame counter
}

// N64 0x800EC85C: frees the HUD's memory, in this order: the five clock glyph nodes (0x80159CA0, 220 apart) with
// node_free_buffers; 11 pairs at 0x8015A0F0 with ptr_pair_free; clears word 0x80159B20 and frees the node at
// 0x80159B10; frees and clears the three heap pointers at 0x80159BEC; 18 pairs at 0x80159BF8; sprites 3 + 3
// (0x8015A308, 0x8015A3A8), 2 x (10 + 10) (0x8015A7C0, 0x8015ABD0, 520 apart), 15 + 15 (0x8015B1B0, 0x8015B4C0);
// 20 pairs at 0x8015D138; 4 sprites at 0x8015D1D8; the panel pairs (4 at 0x8015BB78), the two panel templates
// (0x8015BB98), the 20 palettes (0x8015BBA8); pairs 0x8015C090 / 98 / A0; 2 pairs at 0x8015C318; with g_match_rules
// 0x10000, 16 + 16 pairs (0x8015C768, 0x8015C7E8); the six panel sprites of each of 4 slots (frame, 0x8015CCF8, three
// at 0x8015C0A8 / 0x8015C178 / 0x8015C248, marker) and the sprite at 0x8015C950 once a slot; then clears 0x8015D780 /
// 0x8015D784 and, for 4 slots, hides the node at word 0x8015D2C4 and frees the sprite at 0x8015D620.
// No Mercy: hud_free_nodes (0x800DE6EC). Different set: no 4 x 3 digit panel nodes; new the node at 0x80159B10 (with
// word 0x80159B20 cleared), the three heap_free'd pointers, 18 pairs (No Mercy 3 + 3 sprites there), 15 + 15 sprites
// (No Mercy 12 pairs), 20 pairs at 0x8015D138 and 4 sprites at 0x8015D1D8 (No Mercy two entrance title sprites), the
// rules-0x10000 32 pairs, and the tail (clears, node hides, 4 sprites); 2 pairs at 0x8015C318 (No Mercy 4). The last
// per-slot sprite is one fixed address (No Mercy steps the face sprite by 52). No hud_hide_all at the end.
void hud_free_nodes() {
    for (u32 i = 0; i < 5; i++)
        node_free_buffers(0x80159CA0 + 220 * i);  // clock glyph nodes
    for (u32 i = 0; i < 11; i++)
        ptr_pair_free(0x8015A0F0 + 8 * i);
    mem_w32(0x80159B20, 0);
    node_free_buffers(0x80159B10);
    for (u32 i = 0; i < 3; i++) {
        heap_free(mem_u32(0x80159BEC + 4 * i));
        mem_w32(0x80159BEC + 4 * i, 0);
    }
    for (u32 i = 0; i < 18; i++)
        ptr_pair_free(0x80159BF8 + 8 * i);
    for (u32 i = 0; i < 3; i++) {
        sprite_free(0x8015A308 + 52 * i);
        sprite_free(0x8015A3A8 + 52 * i);
    }
    for (u32 k = 0; k < 2; k++) {
        for (u32 i = 0; i < 10; i++) {
            sprite_free(520 * k + 0x8015A7C0 + 52 * i);
            sprite_free(520 * k + 0x8015ABD0 + 52 * i);
        }
    }
    for (u32 i = 0; i < 15; i++) {
        sprite_free(0x8015B1B0 + 52 * i);
        sprite_free(0x8015B4C0 + 52 * i);
    }
    for (u32 i = 0; i < 20; i++)
        ptr_pair_free(0x8015D138 + 8 * i);
    for (u32 i = 0; i < 4; i++)
        sprite_free(0x8015D1D8 + 52 * i);
    for (u32 i = 0; i < 4; i++)
        ptr_pair_free(0x8015BB78 + 8 * i);  // each slot's panel image / palette
    for (u32 i = 0; i < 2; i++)
        ptr_pair_free(0x8015BB98 + 8 * i);  // the two panel templates
    for (u32 i = 0; i < 20; i++)
        ptr_pair_free(0x8015BBA8 + 8 * i);  // panel palettes
    ptr_pair_free(0x8015C090);
    ptr_pair_free(0x8015C098);
    ptr_pair_free(0x8015C0A0);
    for (u32 i = 0; i < 2; i++)
        ptr_pair_free(0x8015C318 + 8 * i);
    if (g_match_rules & 0x10000) {
        for (u32 i = 0; i < 16; i++) {
            ptr_pair_free(0x8015C768 + 8 * i);
            ptr_pair_free(0x8015C7E8 + 8 * i);
        }
    }
    for (u32 i = 0; i < 4; i++) {
        sprite_free(0x8015BC48 + 52 * i);  // panel frame
        sprite_free(0x8015CCF8 + 52 * i);
        sprite_free(0x8015C0A8 + 52 * i);
        sprite_free(0x8015C178 + 52 * i);
        sprite_free(0x8015C248 + 52 * i);
        sprite_free(0x8015C698 + 52 * i);  // marker
        // ? the same address every pass (the asm reloads the constant; No Mercy steps its face sprite by 52)
        sprite_free(0x8015C950);
    }
    mem_w32(0x8015D780, 0);  // compared with 0x801517A0 by hud_draw_all
    mem_w16(0x8015D784, 0);
    for (u32 i = 0; i < 4; i++) {
        u32 n = mem_u32(0x8015D2C4 + 220 * i);
        mem_w32(n, mem_u32(n) | 0x80);
        sprite_free(0x8015D620 + 52 * i);
    }
}

// N64 0x800ECC58: copies the panel image for the slot's side into the slot's own image buffer (pair 0x8015BB78 +
// 8 slot, +0, past an 8-byte header): from template (0x8015BB98, by panel place >> 1), past its own 8-byte header.
// The length is archive file 970's unpacked size less 8 (file_lookup; nothing is read from the file here). The place
// byte (slot record 0x8015B7D8 + 12 slot, +0) is not masked.
// No Mercy: hud_portrait_load (0x800DEA00). No difference found beyond the file id (970, No Mercy 840) and addresses.
void hud_portrait_load(u8 slot) {
    u32 info[4];
    file_lookup(info, 970);
    info[2] -= 8;
    u32 to = mem_u32(0x8015BB78 + 8u * slot) + 8;
    u32 from = mem_u32(0x8015BB98 + 8u * (u32)(mem_u8(0x8015B7D8 + 12u * slot) >> 1)) + 8;
    for (u32 i = 0; i < info[2] >> 2; i++) {
        mem_w32(to, mem_u32(from));
        from += 4;
        to += 4;
    }
}

// N64 0x800ECD08: places the panels. The place of each slot (record byte +0, records 0x8015B7D8, 12 bytes): with
// fewer than 3 slots in use (u16 0x8015D788) slot 0 -> 1 and slot 1 -> 3, otherwise slot i -> i. Then for each slot:
// clears bytes +1 to +3, sets x / y (+8 / +10) from the u16 tables 0x80151EB0 / 0x80151EB8 by place & 3, draws the
// panel frame there (node 0x8015B808, sprite 0x8015BC48; anchors 0, scale 1, white), marks the palette as none (20,
// 0x8015BD18), then the marker (node 0x8015C328, sprite 0x8015C698, scale 2 x 1, white): without g_match_rules
// 0x10000 at x 0x80151E64[place & 3] and the frame's y, anchors 0; with it at x 0x80151E6C[place & 3], y 32, anchors
// 0.5, then clears byte 0x8015C86C + slot, sets 0x8015C868 + slot to 0xFF and hides the marker node.
// Last, clears the word 0x8015D786.
// No Mercy: hud_slots_layout (0x800DEAB0). The place choice is by slot count (< 3: 1, 3 for slots 0 / 1 only), not
// by g_match_type 0x1000 / 0x28000; no second panel part (No Mercy's 0.95 x 0.6 "face" draw); the marker has a new
// g_match_rules 0x10000 variant (other x table, y 32, anchors 0.5, two byte writes, hidden).
void hud_slots_layout() {
    if (mem_u16(0x8015D788) < 3) {
        mem_w8(0x8015B7D8, 1);       // slot 0 place
        mem_w8(0x8015B7D8 + 12, 3);  // slot 1 place
    } else {
        for (u32 i = 0; i < mem_u16(0x8015D788); i++)
            mem_w8(0x8015B7D8 + 12 * i, (u8)i);
    }
    for (u32 i = 0; i < mem_u16(0x8015D788); i++) {
        u32 r = 0x8015B7D8 + 12 * i;
        mem_w8(r + 1, 0);
        mem_w8(r + 2, 0);
        mem_w8(r + 3, 0);
        mem_w16(r + 8, mem_u16(0x80151EB0 + 2 * (mem_u8(r) & 3)));   // frame x
        mem_w16(r + 10, mem_u16(0x80151EB8 + 2 * (mem_u8(r) & 3)));  // frame y
        HudTextStyle st;
        st.x = (s16)mem_u16(r + 8);
        st.y = (s16)mem_u16(r + 10);
        st.anchor_x = 0.0f;
        st.anchor_y = 0.0f;
        st.scale_x = 1.0f;
        st.scale_y = 1.0f;
        st.r = st.g = st.b = st.a = 255;
        hud_text(0x8015B808 + 220 * i, 0x8015BC48 + 52 * i, &st);  // panel frame
        mem_w8(0x8015BD18 + i, 20);  // palette copied in: none
        if (!(g_match_rules & 0x10000)) {
            st.x = (s16)mem_u16(0x80151E64 + 2 * (mem_u8(r) & 3));
            st.y = (s16)mem_u16(r + 10);
            st.anchor_x = 0.0f;
            st.anchor_y = 0.0f;
            st.scale_x = 2.0f;
            st.scale_y = 1.0f;
            st.r = st.g = st.b = st.a = 255;
            hud_text(0x8015C328 + 220 * i, 0x8015C698 + 52 * i, &st);  // marker
        } else {
            st.x = (s16)mem_u16(0x80151E6C + 2 * (mem_u8(r) & 3));
            st.y = 32;
            st.anchor_x = 0.5f;
            st.anchor_y = 0.5f;
            st.scale_x = 2.0f;
            st.scale_y = 1.0f;
            st.r = st.g = st.b = st.a = 255;
            hud_text(0x8015C328 + 220 * i, 0x8015C698 + 52 * i, &st);
            mem_w8(0x8015C86C + i, 0);
            mem_w8(0x8015C868 + i, 0xFF);
            u32 n = mem_u32(0x8015C33C + 220 * i);  // the marker node's hide word (node + 0x14)
            mem_w32(n, mem_u32(n) | 0x80);
        }
    }
    mem_w16(0x8015D786, 0);  // No Mercy's slots-in-play word (0x80158E96)
}

// File-local helpers of hud_panels_draw (No Mercy's anonymous-namespace helpers of nm_hud_panels.cpp, renamed so they
// cannot collide with whatever the other hud_panels group defines; the integrator may merge them).

// A display node's hide word holds a pointer to the node's display record; bit 0x80 of its first word hides it.
static void panels_node_hide(u32 word) {
    u32 n = mem_u32(word);
    mem_w32(n, mem_u32(n) | 0x80);
}
static void panels_node_show(u32 word) {
    u32 n = mem_u32(word);
    mem_w32(n, mem_u32(n) & ~0x80u);
}

// trunc.w.s with the compiler's unsigned fix-up (values from 2^31 have it subtracted and bit 31 set).
static u32 panels_f32_to_u32(f32 f) {
    if (2147483648.0f <= f)
        return (u32)(s32)(f - 2147483648.0f) | 0x80000000u;
    return (u32)(s32)f;
}
// The same for a double (trunc.w.d).
static u32 panels_f64_to_u32(f64 d) {
    if (2147483648.0 <= d)
        return (u32)(s32)(d - 2147483648.0) | 0x80000000u;
    return (u32)(s32)d;
}

// sqrtf((f32)((f64)(f32)v * k)) * 255.0f: one colour channel of the spirit bar (cvt.s.w, cvt.d.s, mul.d, cvt.s.d,
// sqrtf, mul.s).
static u32 panels_bar_channel(s32 v, f64 k) {
    return panels_f32_to_u32(sqrtf_n64((f32)((f64)(f32)v * k)) * 255.0f);
}

// Moves a channel toward `target` as the spirit marker runs: (c & 0xFF) * (1.0 - t) in double plus t * target in
// single, converted to double for the add.
static u32 panels_mark_blend(u32 c, f32 t, f32 target) {
    f32 tt = t * target;
    f64 keep = 1.0 - (f64)t;
    return panels_f64_to_u32((f64)(s32)(c & 0xFF) * keep + (f64)tt);
}

// N64 0x800ED020: draws the wrestler panels each frame. Panel slot records are 12 bytes at 0x8015B7D8 (u8 +0 the
// place in bits 0-1 and the spirit marker in bits 6-7, +1 badge blink counter, +2 bounce phase, +3 marker frames left,
// s16 +4 the spirit shown, +6 the SPECIAL frames left); 0x8015D788 (u16) panels in use.
// 1. Palettes. With 3 or more panels: the slots in play (wrestlers_status_bits & 0xF) are saved to 0x8015D786 on a
//    change; each slot's palette is, with g_match_type 0x400, controller word (0x800A24B0) * 2 + in-play bit, else
//    (place & 2) + in-play bit + 2. With 1-2 panels: (place & 2) + 3. +10 (or | 0xD with 1-2 panels) while SPECIAL
//    (flags_ee 2) or at spirit 100, on bounce phases 0-1 only. A changed palette is copied in (8 words).
// 2. Per slot: the spirit (hud_spirit_value), its rise / fall marker (6 frames), the copy at 0x800A3178, the bar
//    colour (blue-green-red by sqrt, blended toward a flash colour while the marker runs, halved for a slot out of
//    play with 3+ panels), the bounce, the badge (spirit 100: the SPECIAL badge, one of two sprites by flags_ee 8,
//    blinking under 150 frames left; spirit 0: the empty badge; else hidden) and the spirit bar.
// 3. The frame node shown again (with the bar) if it was hidden.
// 4. Marker (node 0x8015C328): with g_match_rules 0x10000, a 60-frame pop-in of a texture picked by the wrestler's
//    word +0x30C (while s16 +0x18 is not -1) each time that value changes; otherwise the apron-walk marker on 8
//    frames of 16 (counter 0x80159B04 & 8 clear) while apron_walk_dpad.
// 5. Strike-exchange count (node 0x8015CDC8): while the slot is in state 0x5A its aux_timer (blows left) picks the
//    texture; drawn when it changes to a positive value and the node was hidden; hidden at 0 or below.
// Last, the counter 0x80159B04 counts up.
// No Mercy: hud_panels_draw (0x800DEDE0). Palette choice: the triple threat / elimination test is g_match_type 0x400
// (not 0xC000) and there is no guest-referee (0x80000) adjustment in either branch. The badge has no flags8c 0x800
// case and the SPECIAL badge picks between two sprites by flags_ee 8. Only the bar node is re-shown with the frame
// (No Mercy also shows the second panel part). The marker section is different: no result-up or 0x800A8968 tests, the
// cage / ladder climb blink (g_match_type 0x110000) is replaced by a g_match_rules 0x10000 texture pop-in, and a
// strike-exchange count indicator is new.
void hud_panels_draw(s32 unused) {
    (void)unused;  // a0 is never read
    if (mem_u16(0x8015D788) >= 3) {
        u32 in_play = wrestlers_status_bits() & 0xF;
        if (in_play != mem_u16(0x8015D786))
            mem_w16(0x8015D786, (u16)in_play);  // slots in play last seen (No Mercy's A_SLOTS_IN)
        for (u32 s = 0; s < mem_u16(0x8015D788); s++) {
            u32 r = 0x8015B7D8 + 12 * s;  // panel slot record
            s32 bit = (s32)in_play >> s & 1;
            s32 pal;
            if (g_match_type & 0x400)
                pal = bit | (s32)((u32)mem_s32(0x800A24B0 + 4 * s) << 1);  // controller word (No Mercy's A_CONTROLLER)
            else
                pal = ((s32)(mem_u8(r) & 2) | bit) + 2;
            if (mem_u8(r + 2) < 2) {  // bounce phase 0-1: flash
                if (func_80130D00((s32)s))  // flags_ee & 2: SPECIAL (No Mercy's is_special)
                    pal += 10;
                else if (mem_s16(r + 4) == 100)
                    pal += 10;
            }
            // Copy the palette (pair +4, 8 words) over the slot's panel palette when it changed.
            u8 i = (u8)pal;
            if (i != mem_u8(0x8015BD18 + s)) {  // palette now (No Mercy's A_PALETTE_NOW)
                u32 from = mem_u32(0x8015BBA8 + 8u * i + 4);  // palettes (No Mercy's A_PALETTES)
                u32 to = mem_u32(0x8015BB78 + 8u * s + 4);    // panel pairs (No Mercy's A_PANEL_PAIRS)
                for (u32 k = 0; k < 8; k++)
                    mem_w32(to + 4 * k, mem_u32(from + 4 * k));
                mem_w8(0x8015BD18 + s, (u8)pal);
            }
        }
    } else {
        for (u32 s = 0; s < mem_u16(0x8015D788); s++) {
            u32 r = 0x8015B7D8 + 12 * s;
            s32 side = mem_u8(r) & 2;
            s32 pal = side + 3;
            if (mem_u8(r + 2) < 2) {
                if (func_80130D00((s32)s))
                    pal = side | 0xD;
                else if (mem_s16(r + 4) == 100)
                    pal = side | 0xD;
            }
            u8 i = (u8)pal;
            if (i != mem_u8(0x8015BD18 + s)) {
                u32 from = mem_u32(0x8015BBA8 + 8u * i + 4);
                u32 to = mem_u32(0x8015BB78 + 8u * s + 4);
                for (u32 k = 0; k < 8; k++)
                    mem_w32(to + 4 * k, mem_u32(from + 4 * k));
                mem_w8(0x8015BD18 + s, (u8)pal);
            }
        }
    }

    for (u32 s = 0; s < mem_u16(0x8015D788); s++) {
        u32 r = 0x8015B7D8 + 12 * s;
        u32 spirit = r + 4;
        u32 node_off = 220 * s, sprite_off = 52 * s;

        // The spirit and its rise / fall marker.
        s16 before = (s16)mem_u16(spirit);
        if (hud_spirit_value((s32)s, spirit, r + 6)) {
            s16 now = mem_s16(spirit);
            if (now != before) {
                mem_w8(r, (u8)(mem_u8(r) | (before < now ? 0x40 : 0x80)));
                mem_w8(r + 3, 6);
            }
        }
        mem_w8(0x800A3178 + s, (u8)mem_u16(spirit));  // the spirit shown, for other code (No Mercy's A_SPIRIT_COPY)

        // Bar colour: blue to green below 40, green to red from 40.
        u32 red, green, blue;
        s32 v = mem_s16(spirit);
        if (v < 40) {
            red = 0;
            green = panels_bar_channel(v, 0.025);
            blue = panels_bar_channel(40 - mem_s16(spirit), 0.025);
        } else {
            red = panels_bar_channel(v - 40, 0.016666666666666666);
            green = panels_bar_channel(100 - mem_s16(spirit), 0.016666666666666666);
            blue = 0;
        }
        u8 flags = mem_u8(r);
        if (flags & 0xC0) {
            f32 t = (f32)((f64)(f32)(s32)mem_u8(r + 3) * 0.16666666666666666);
            if (flags & 0x40) {  // rose: toward (255, 223, 191)
                red = panels_mark_blend(red, t, 255.0f);
                green = panels_mark_blend(green, t, 223.0f);
                blue = panels_mark_blend(blue, t, 191.0f);
            } else {  // fell: toward (64, 64, 127)
                red = panels_mark_blend(red, t, 64.0f);
                green = panels_mark_blend(green, t, 64.0f);
                blue = panels_mark_blend(blue, t, 127.0f);
            }
            mem_w8(r + 3, (u8)(mem_u8(r + 3) - 1));
            if (mem_u8(r + 3) == 0)
                mem_w8(r, mem_u8(r) & 0x3F);
        }
        if (mem_u16(0x8015D788) >= 3 && !((mem_u16(0x8015D786) >> s) & 1)) {  // out of play: half colour
            red = (red & 0xFF) >> 1;
            green = (green & 0xFF) >> 1;
            blue = (blue & 0xFF) >> 1;
        }

        // Bounce: period (100 - v) * 0.5 + 3 (5 at 100); rises over the first 15 % and falls over the rest.
        s32 period_raw;
        if (mem_s16(spirit) < 100)
            period_raw = (s32)((f64)(100 - mem_s16(spirit)) * 0.5 + 3.0);
        else
            period_raw = 5;
        s16 period = (s16)period_raw;
        f64 periodd = (f64)period;
        f64 den = periodd * 0.15;
        u8 phase = mem_u8(r + 2);
        s32 num;
        if ((f64)(s32)phase <= den) {
            num = (s32)phase * 5;
        } else {
            den = periodd * 0.85;
            num = (period - (s32)phase) * 5;
        }
        s32 bounce = (s32)((f64)(num * 2) / den);
        if (!(mem_u8(r) & 0xC0)) {  // the phase advances only while no marker runs
            mem_w8(r + 2, (u8)(mem_u8(r + 2) + 1));
            if ((s16)period_raw < (s32)mem_u8(r + 2))
                mem_w8(r + 2, 0);
        }

        // Badge (node 0x8015BD20, hide word 0x8015BD34).
        HudTextStyle st;
        s16 sv = mem_s16(r + 4);
        if (sv == 100 || sv == 0) {
            st.x = (s16)mem_u16(0x80151EC0 + 2 * (mem_u8(r) & 3));  // badge x by place (No Mercy's A_BADGE_X)
            st.y = (s16)mem_u16(0x80151EE0 + 2 * (mem_u8(r) & 3));  // badge y by place (No Mercy's A_BADGE_Y)
            st.r = st.g = st.b = st.a = 255;
            panels_node_show(0x8015BD34 + node_off);
            if (mem_s16(r + 4) == 100) {
                // SPECIAL badge, centred, 2 down; the sprite by flags_ee & 8.
                u32 sprite = func_80130D34((s32)s) ? 0x8015C0A8 + sprite_off : 0x8015C178 + sprite_off;
                f64 b = (f64)(s16)bounce;
                st.y = (s16)(st.y + 2);
                st.anchor_x = 0.5f;
                st.anchor_y = 0.5f;
                st.scale_x = (f32)(b * 0.04 + 1.4);
                st.scale_y = (f32)(b * 0.02 + 0.8);
                hud_text(0x8015BD20 + node_off, sprite, &st);
                bounce = 10;
                if (mem_s16(r + 6) < 150) {  // under 150 SPECIAL frames left: blink
                    if (mem_u8(r + 1) == 0)
                        panels_node_hide(0x8015BD34 + node_off);
                    s16 q = (s16)(mem_s16(r + 6) / 60);
                    mem_w8(r + 1, (u8)(mem_u8(r + 1) + 1));
                    if (mem_u8(0x80151EE8 + (u32)(s32)q) < mem_u8(r + 1))  // blink rate by frames / 60
                        mem_w8(r + 1, 0);
                }
            } else {
                // Empty badge, 5 up, scaled by the bounce.
                f64 k = (f64)(s16)bounce * 0.02;
                bounce = 0;
                st.anchor_y = 0.0f;
                st.y = (s16)(st.y - 5);
                st.anchor_x = 0.47f;  // 0x3EF0A3D7
                st.scale_x = (f32)(k + 1.1);
                st.scale_y = (f32)(k + 0.7);
                hud_text(0x8015BD20 + node_off, 0x8015C248 + sprite_off, &st);
            }
        } else {
            panels_node_hide(0x8015BD34 + node_off);
        }

        // Spirit bar (node 0x8015C988, sprite 0x8015CCF8): length (spirit + bounce) * 0.5 + 5, height 4.
        st.x = (s16)mem_u16(0x80151EC0 + 2 * (mem_u8(r) & 3));
        st.y = (s16)mem_u16(0x80151EE0 + 2 * (mem_u8(r) & 3));
        st.x = (s16)(mem_u16(0x80151EC0 + 2 * (mem_u8(r) & 3)) - mem_u16(0x80151EC8 + 2 * (mem_u8(r) & 3)));  // - bar dx
        st.anchor_y = 0.0f;
        st.anchor_x = mem_f32(0x80151ED0 + 4 * (mem_u8(r) & 3));  // bar anchor by place (No Mercy's A_BAR_ANCHOR)
        f32 len = (f32)(mem_s16(spirit) + (s16)bounce) * 0.5f;
        st.r = (u8)red;
        st.g = (u8)green;
        st.scale_y = 4.0f;
        st.b = (u8)blue;
        st.a = 255;
        st.scale_x = (f32)((f64)len + 5.0);
        hud_text(0x8015C988 + node_off, 0x8015CCF8 + sprite_off, &st);

        // Show the bar again if the panel frame (hide word 0x8015B81C) was hidden, and the frame.
        u32 frame = mem_u32(0x8015B81C + node_off);
        u32 fw = mem_u32(frame);
        if (fw & 0x80) {
            mem_w32(frame, fw & ~0x80u);
            panels_node_show(0x8015C99C + node_off);
        }

        // Marker (node 0x8015C328, hide word 0x8015C33C; sprite 0x8015C698).
        if (!(g_match_rules & 0x10000)) {
            // Apron-walk marker: 8 frames of 16.
            if (!(mem_u32(0x80159B04) & 8) && apron_walk_dpad((s32)s))
                panels_node_show(0x8015C33C + node_off);
            else
                panels_node_hide(0x8015C33C + node_off);
        } else {
            // ? g_match_rules 0x10000: a texture pop-in picked by func_801286C0 (Wrestler +0x30C while s16 +0x18 is
            // not -1, else -1); what the value means is not known.
            s8 last = mem_s8(0x8015C868 + s);
            if (last != func_801286C0((s32)s)) {
                s32 n = func_801286C0((s32)s);  // the original calls it again
                mem_w8(0x8015C868 + s, (u8)n);
                if ((s8)n >= 0) {
                    if (s == 0) {
                        // ? slot 0 has its own table (0x8015C768) and re-reads the byte; slots 1-3 share 0x8015C7E8.
                        u32 pair = 0x8015C768 + 8 * (s32)mem_s8(0x8015C868);
                        mem_w32(0x8015C6B8, mem_u32(pair));      // sprite +32: texture
                        mem_w32(0x8015C6BC, mem_u32(pair + 4));  // sprite +36: palette
                        texture_load(0x8015C698, 0, 0);
                        mem_w32(0x8015C6B8, 0);
                        mem_w32(0x8015C6BC, 0);
                    } else {
                        u32 pair = 0x8015C7E8 + 8 * (s32)(s8)n;
                        u32 spr = 0x8015C698 + sprite_off;
                        mem_w32(spr + 32, mem_u32(pair));
                        mem_w32(spr + 36, mem_u32(pair + 4));
                        texture_load(spr, 0, 0);
                        mem_w32(spr + 32, 0);
                        mem_w32(spr + 36, 0);
                    }
                }
                mem_w8(0x8015C86C + s, 60);  // pop-in frames left
            }
            if (mem_s8(0x8015C868 + s) < 0) {
                panels_node_hide(0x8015C33C + node_off);
            } else {
                panels_node_show(0x8015C33C + node_off);
                u8 t = mem_u8(0x8015C86C + s);
                if (t != 0) {
                    mem_w8(0x8015C86C + s, (u8)(t - 1));
                    if ((u8)(t - 1) != 0) {
                        st.scale_x = 1.5f;
                        st.scale_y = 1.0f;
                        if (mem_u8(0x8015C86C + s) & 8)  // blinks off 8 frames of 16
                            panels_node_hide(0x8015C33C + node_off);
                    } else {
                        st.scale_x = 1.0f;
                        st.scale_y = 0.75f;
                    }
                    st.r = st.g = st.b = 255;
                    st.y = 32;
                    st.anchor_x = 0.5f;
                    st.anchor_y = 0.3f;  // 0x3E99999A
                    st.a = 255;
                    st.x = (s16)mem_u16(0x80151E6C + 2 * (mem_u8(r) & 3));  // marker x by place
                    hud_text(0x8015C328 + node_off, 0x8015C698 + sprite_off, &st);
                }
            }
        }

        // Strike-exchange count (node 0x8015CDC8, hide word 0x8015CDDC; sprite 0x8015D1D8): func_8010CF88 is the
        // slot's aux_timer (blows left) while in state 0x5A (grapple strikes, attacker), else -1.
        if (func_8010CF88((s32)s) != mem_s8(0x8015D2A8 + s)) {
            s32 n = func_8010CF88((s32)s);  // the original calls it again
            mem_w8(0x8015D2A8 + s, (u8)n);
            s32 c = (s8)n;
            if (c <= 0) {
                panels_node_hide(0x8015CDDC + node_off);
            } else {
                // Left-hand panels (place 0-1) use table 0x8015D130, right-hand 0x8015D180, by the count.
                u32 pair = ((mem_u8(r) & 3) < 2 ? 0x8015D130 : 0x8015D180) + 8 * c;
                u32 spr = 0x8015D1D8 + sprite_off;
                mem_w32(spr + 32, mem_u32(pair));
                mem_w32(spr + 36, mem_u32(pair + 4));
                texture_load(spr, 0, 0);
                mem_w32(spr + 32, 0);
                mem_w32(spr + 36, 0);
                if (mem_u32(mem_u32(0x8015CDDC + node_off)) & 0x80) {  // drawn only when it was hidden
                    st.x = (s16)mem_u16(0x80151E4C + 2 * (mem_u8(r) & 3));
                    st.y = (s16)mem_u16(0x80151E54 + 2 * (mem_u8(r) & 3));
                    st.r = st.g = st.b = 255;
                    st.anchor_x = 0.0f;
                    st.anchor_y = 0.0f;
                    st.scale_x = 1.0f;
                    st.scale_y = 1.0f;
                    st.a = 255;
                    hud_text(0x8015CDC8 + node_off, 0x8015D1D8 + sprite_off, &st);
                    panels_node_show(0x8015CDDC + node_off);
                }
            }
        }
    }
    mem_w32(0x80159B04, mem_u32(0x80159B04) + 1);  // the panels' frame counter (No Mercy's A_PANEL_FRAME)
}

}  // namespace vpw2
