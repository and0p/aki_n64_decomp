// vp_hud.cpp: see README.md. Ported by difference from src/nomercy/nm_hud.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800E9544: writes a HUD text quad's four vertices for `sprite` (size at +8 / +10, vertices at +20, its texture
// at +24, copied to `node` +16 when given), through the vertex writer vtx_set_xy: top-left, bottom-left, top-right,
// bottom-right, texture coordinates 48 .. 32 * size - 16, all four in the style's colour.
// No Mercy: hud_text (0x800DC85C). Each vertex is written by a call to vtx_set_xy (0x80010778) where No Mercy writes
// the 16 bytes inline; the bytes written, the float operations and their order are the same.
void hud_text(u32 node, u32 sprite, const HudTextStyle *st) {
    s32 w = mem_s16(sprite + 8), h = mem_s16(sprite + 10);
    u32 v = mem_u32(sprite + 20);
    f32 sw = (f32)w * st->scale_x;
    f32 sh = (f32)h * st->scale_y;
    s16 left = (s16)(s32)((f32)st->x - sw * st->anchor_x);                         // trunc.w.s
    s16 top = (s16)(s32)((f32)st->y - sh * st->anchor_y);                          // trunc.w.s
    s16 right = (s16)(s32)((f64)st->x + (f64)sw * (1.0 - (f64)st->anchor_x));      // cvt.d.w + mul.d, trunc.w.d
    s16 bottom = (s16)(s32)((f64)st->y + (f64)sh * (1.0 - (f64)st->anchor_y));     // cvt.d.w + mul.d, trunc.w.d
    s16 s1 = (s16)(32 * w - 16), t1 = (s16)(32 * h - 16);
    vtx_set_xy(v, left, top, 48, 48, st->r, st->g, st->b, st->a);
    vtx_set_xy(v + 16, left, bottom, 48, (u16)t1, st->r, st->g, st->b, st->a);
    vtx_set_xy(v + 32, right, top, (u16)s1, 48, st->r, st->g, st->b, st->a);
    vtx_set_xy(v + 48, right, bottom, (u16)s1, (u16)t1, st->r, st->g, st->b, st->a);
    if (node)
        mem_w32(node + 16, mem_u32(sprite + 24));
}

// N64 0x800EE774: hides the pin count (its number and shadow nodes, flag 0x80), unless a count of 3 is up; then, when
// the caption on screen (0x80159C92) is the pin-count one (1), clears it.
// No Mercy: hud_count_hide (0x800E0158). Adds the caption check and func_800EFBAC call at the end (run whether or not
// the count was hidden); No Mercy has no caption.
void hud_count_hide() {
    u32 a = mem_u32(0x8015A15C);  // the count number's node (No Mercy 0x8015379C)
    u32 v = mem_u32(a);
    if (!(v & 0x80) && mem_s16(0x8015A444) < 3) {  // the count shown (No Mercy 0x80153A84)
        mem_w32(a, v | 0x80);
        u32 b = mem_u32(0x8015A23C);  // its shadow's node
        mem_w32(b, mem_u32(b) | 0x80);
    }
    if (mem_s8(0x80159C92) == 1)  // the caption shown: the pin count's
        func_800EFBAC();          // clears the caption
}

// N64 0x800EE7E8: shows pin count 1-3: its sound, the number (white) and its shadow (red, alpha 0); then shows
// caption 1 (the pin count). Nothing at all while the match HUD is held (0x8016C010).
// No Mercy: hud_count_show (0x800E01A4). Every path past the 0x8016C010 check, a count outside 1-3 and a count
// already shown included, ends with func_800EF698(1, 0) (the caption); No Mercy returns without it.
void hud_count_show(s16 count) {
    if (mem_s16(0x8016C010))  // the HUD held (No Mercy 0x801594D0)
        return;
    if ((u16)(count - 1) < 3) {
        if (mem_u32(mem_u32(0x8015A15C)) & 0x80)  // number hidden: forget the count shown
            mem_w16(0x8015A444, 0);
        s32 c = count;
        if (mem_s16(0x8015A444) != c) {
            host_sfx(mem_s16(0x80152032 + 2 * c));  // the count's sound, by count
            HudTextStyle st = {240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 15};
            mem_w16(0x8015A444, (u16)count);
            mem_w16(0x8015A446, 0);
            hud_text(0x8015A148, 0x8015A2D4 + 52 * c, &st);
            st.g = 0;  // shadow: red, alpha 0
            st.b = 0;
            st.a = 0;
            hud_text(0x8015A228, 0x8015A374 + 52 * (s32)mem_s16(0x8015A444), &st);
        }
    }
    func_800EF698(1, 0);  // caption 1: the pin count
}

// N64 0x800EEE7C: hides the count-out digits (both pairs of nodes, flag 0x80; the digits shown set to -1), unless the
// count has reached its end (10, or 20 with rule byte 0x800A4050 = 2); clears the count shown; then, when the caption
// on screen is the count-out one (6), clears it.
// No Mercy: hud_countout_show (0x800E0F14). Adds the caption check and func_800EFBAC call at the end (after the count
// is cleared, on every path).
void hud_countout_show() {
    s32 end = mem_s8(0x800A4050) == 2 ? 20 : 10;  // the count-out length rule (No Mercy 0x800A9462)
    if (mem_s16(0x8015AFE2) < end) {               // the count shown (No Mercy 0x80154622)
        for (u32 i = 0; i < 2; i++) {
            mem_w16(0x8015AFE8 + 2 * i, 0xFFFF);  // digit i shown: none
            u32 a = mem_u32(0x8015A45C + 220 * i);
            if (!(mem_u32(a) & 0x80)) {
                mem_w32(a, mem_u32(a) | 0x80);
                u32 b = mem_u32(0x8015A614 + 220 * i);
                mem_w32(b, mem_u32(b) | 0x80);
            }
        }
    }
    mem_w16(0x8015AFE2, 0);
    if (mem_s8(0x80159C92) == 6)  // the caption shown: the count-out's
        func_800EFBAC();          // clears the caption
}

// N64 0x800EEF44: shows count-out 1-20: its sound (when the count changes), then one large digit under 10 or two
// (white, shadow red; alpha 0), and shows caption 6 (the count-out). Nothing at all while the match HUD is held.
// No Mercy: hud_countout_number (0x800E0FB4). Every path past the 0x8016C010 check, a count outside 1-20 included,
// ends with func_800EF698(6, 0) (the caption); No Mercy returns without it.
void hud_countout_number(s16 n) {
    if (mem_s16(0x8016C010))  // the HUD held
        return;
    if ((u16)(n - 1) < 20) {
        s32 c = n;
        if (mem_s16(0x8015AFE2) != c)
            host_sfx(mem_s16(0x8015203A + 2 * c));  // the count's sound, by count
        HudTextStyle st = {0, 12, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 0};  // x set per digit below
        mem_w16(0x8015AFE2, (u16)n);
        mem_w16(0x8015AFE0, 0);
        s8 digit[2];
        digit[0] = (s8)(c / 10);                       // mult 0x66666667, sra 2
        digit[1] = (s8)(c - 10 * (c / 10));
        if (digit[0] > 0) {
            for (u32 i = 0; i < 2; i++) {
                s32 d = digit[i];
                if (mem_s16(0x8015AFE8 + 2 * i) != d) {  // digit i shown
                    mem_w16(0x8015AFE8 + 2 * i, (u16)d);
                    mem_w16(0x8015AFE4 + 2 * i, (u16)i);
                    st.x = (s16)mem_u16(0x80151C00 + 2 * i);  // digit i's x (No Mercy 0x80144B60: 383, 416)
                    hud_text(0x8015A448 + 220 * i, 0x8015A7C0 + 520 * i + 52 * (s32)mem_s16(0x8015AFE8 + 2 * i), &st);
                    st.g = 0;  // shadow: red; never restored, so a redrawn tens digit leaves the ones digit's first draw red too
                    st.b = 0;
                    hud_text(0x8015A600 + 220 * i, 0x8015ABD0 + 520 * i + 52 * (s32)mem_s16(0x8015AFE8 + 2 * i), &st);
                }
                u32 a = mem_u32(0x8015A45C + 220 * i);
                mem_w32(a, mem_u32(a) & ~0x80u);
                u32 b = mem_u32(0x8015A614 + 220 * i);
                mem_w32(b, mem_u32(b) & ~0x80u);
            }
        } else {
            // One digit: hide the two-digit pair's first nodes, draw the large single digit.
            u32 a = mem_u32(0x8015A45C);
            mem_w32(a, mem_u32(a) | 0x80);
            u32 b = mem_u32(0x8015A614);
            mem_w32(b, mem_u32(b) | 0x80);
            s32 ones = digit[1];
            if (mem_s16(0x8015AFEA) != ones) {
                st.x = (s16)mem_u16(0x80151C04);  // the single digit's x (No Mercy 0x80144B64: 400)
                mem_w16(0x8015AFEA, (u16)ones);
                mem_w16(0x8015AFE6, 2);
                hud_text(0x8015A524, 0x8015A9C8 + 52 * ones, &st);
                st.g = 0;  // shadow: red
                st.b = 0;
                hud_text(0x8015A6DC, 0x8015ADD8 + 52 * (s32)mem_s16(0x8015AFEA), &st);
                u32 c1 = mem_u32(0x8015A538);
                mem_w32(c1, mem_u32(c1) & ~0x80u);
                u32 c2 = mem_u32(0x8015A6F0);
                mem_w32(c2, mem_u32(c2) & ~0x80u);
            }
        }
    }
    func_800EF698(6, 0);  // caption 6: the count-out
}

// N64 0x800EF294: the message for a fall by its cause bits: sets the message kind (0x8015AFEC) and its delay
// (0x8015AFEE, 30, or 0 for 0x800) and shows the matching caption (0x4000 and 0x8000: 10, 0xD0000 and 0x20000: 7,
// 0x800: 10, 0x2000: 3, 0x1000: 5); with bit 0x100000 of the word at 0x8009D5DC, holds the match HUD (0x8016C010 and
// 0x8016C014 to 1). Nothing while the HUD is already held.
// No Mercy: hud_result_message (0x800E12F8). The cause bits and kinds differ (No Mercy 0x8000: 4, 0x20000: 7,
// 0x680000: 2, 0x100000: 5, 0x1000: 6 with delay 0, 0x4000: 0, 0x2000: 1, 0x10000: 3; here 0x4000: 4, 0xD0000: 2,
// 0x20000: 5, 0x800: 6 with delay 0, 0x2000: 0, 0x1000: 1, 0x8000: 3); here each case also shows a caption through
// func_800EF698 (none when no bit matched). No Mercy's tail (on result word 0x800A10EC bit 0x400: the 0x1000 fixup,
// hud_message_show with g_match_rules 0x100000, then hold the HUD) is replaced by one test of 0x8009D5DC bit 0x100000
// that holds the HUD; there is no hud_message_show call.
void hud_result_message(u32 cause) {
    if (mem_s16(0x8016C010))  // the HUD held
        return;
    mem_w16(0x8015AFEE, 30);  // the message delay
    s32 caption = -1;
    if (cause & 0x4000) {
        mem_w16(0x8015AFEC, 4);
        caption = 10;
    } else if (cause & 0xD0000) {
        mem_w16(0x8015AFEC, 2);
        caption = 7;
    } else if (cause & 0x20000) {
        mem_w16(0x8015AFEC, 5);
        caption = 7;
    } else if (cause & 0x800) {
        mem_w16(0x8015AFEC, 6);
        mem_w16(0x8015AFEE, 0);
        caption = 10;
    } else if (cause & 0x2000) {
        mem_w16(0x8015AFEC, 0);
        caption = 3;
    } else if (cause & 0x1000) {
        mem_w16(0x8015AFEC, 1);
        caption = 5;
    } else if (cause & 0x8000) {
        mem_w16(0x8015AFEC, 3);
        caption = 10;
    }
    if ((s16)caption >= 0)
        func_800EF698((s16)caption, 0);
    if (mem_u32(0x8009D5DC) & 0x100000) {  // ? a match-setup word; what bit 0x100000 means is not known
        mem_w16(0x8016C010, 1);  // hold the HUD
        mem_w16(0x8016C014, 1);
    }
}

// N64 0x800FB740: the opponent slot (+0x0C) of wrestler `slot`, for the camera. The name is Revenge's (it read
// byte +0x363 there).
// No Mercy: wrestler_byte_363 (0x800ED8F8). No difference found.
s32 wrestler_byte_363(s32 slot) {
    return g_wrestlers[slot].opponent;
}

// N64 0x801284C8: status bits over the loaded wrestlers (+0x18 not -1) for the HUD and camera: bit 6 + slot for one
// out of the fall (end_flags 0x01); otherwise for a legal man (flags_e9 0x08) bit `slot`, plus the shared bit 0x10
// when any such one has byte +0x72 bits 0x03 and the shared bit 0x20 when any has flags5c 0x20.
// No Mercy: wrestlers_status_bits (0x80116130). The legal-man bit is flags_e9 0x08 (No Mercy 0x10); bit 0x10 comes
// from byte +0x72 & 0x03 (No Mercy flags80 0xC0) and bit 0x20 from flags5c 0x20 (No Mercy location 0x04).
u16 wrestlers_status_bits() {
    u32 bits = 0;
    u32 bit = 1;
    u32 out_bit = 64;
    for (s32 i = 0; i < 4; i++, out_bit <<= 1) {
        Wrestler *w = &g_wrestlers[i];
        if (wf<s16>(w, 0x18) == -1) {  // no wrestler in the slot (No Mercy's roster_id)
            bit <<= 1;
            continue;
        }
        if (w->end_flags & 1) {
            bits |= out_bit;
        } else if (w->flags_e9 & 0x08) {
            bits |= bit;
            if (wf<u8>(w, 0x72) & 0x03)
                bits |= 0x10;
            if (w->flags5c & 0x20)
                bits |= 0x20;
        }
        bit <<= 1;
    }
    return (u16)bits;
}

// N64 0x80128580: whether wrestler `slot`'s health reads low (1) or not (0), for the camera. In state 0x4C (No
// Mercy's ground hold, by the pairing) the region the opponent's move works on (its MoveRecord byte +0x0C as the
// index into the f32 array at +0x2A4) below 10.0 (double compare, constant 0x80157040); otherwise wrestler_health_eff
// below 25.
// No Mercy: hud_health_value (0x801161E8). The state tested is 0x4C (No Mercy 0x49); the region array is at +0x2A4.
s32 hud_health_value(s32 slot) {
    Wrestler *w = &g_wrestlers[slot];
    if (w->state == 0x4C) {  // ? the ground hold (No Mercy's GroundHoldDefender, 0x49); not checked here
        s32 o = w->opponent;
        if ((u32)o >= 4)
            VP_UNPORTED("hud_health_value: opponent slot outside 0..3 (the original does not check)");
        const Wrestler *ow = &g_wrestlers[o];
        s32 r = mem_s8(ow->move + 0x0C);  // lb: MoveRecord.hit_kind, the region; the original does not check it
        if (r < 0 || r > 4)
            VP_UNPORTED("hud_health_value: region index outside 0..4 (the original reads past the array)");
        return ((f64)wf<f32>(w, 0x2A4 + 4 * r) < 10.0) ? 1 : 0;  // cvt.d.s, c.lt.d
    }
    return wrestler_health_eff(w) < 25 ? 1 : 0;
}

// N64 0x80130C68: the spirit meter for the HUD panels: writes the s16 at `value` and the s16 at `timer` (N64
// addresses); returns whether flags_ee 0x10 is set. SPECIAL (flags_ee 0x04): 100 and spirit_timer. Otherwise spirit,
// shown as 99 at 100 or more, and as 1 at 0 or below unless flags_ee 0x01 is on; the timer 0.
// No Mercy: hud_spirit_value (0x8011D328). No difference found.
s32 hud_spirit_value(s32 slot, u32 value, u32 timer) {
    const Wrestler *w = &g_wrestlers[slot];
    if (w->flags_ee & 4) {
        mem_w16(value, 100);
        mem_w16(timer, (u16)w->spirit_timer);
    } else {
        mem_w16(value, (u16)w->spirit);
        s32 s = (s16)w->spirit;  // lhu, then sll / sra 16
        if (s >= 100) {
            mem_w16(value, 99);
            mem_w16(timer, 0);
        } else if (s > 0) {
            mem_w16(timer, 0);
        } else if (w->flags_ee & 1) {
            mem_w16(timer, 0);
        } else {
            mem_w16(value, 1);
            mem_w16(timer, 0);
        }
    }
    return (w->flags_ee & 0x10) != 0 ? 1 : 0;
}

// N64 0x800EE37C: draws the match clock (up to 60 minutes): five glyphs (tens and ones of minutes, colon 10, tens and
// ones of seconds) into the boxes 0x80159CA0 + 220 * i, hud_box_build for those changed. Before that, a timed event
// table: at 0:00 its cursors (0x80152030 / 0x80152031 / 0x80152032) are reset; unless rules 0x10000, 0x8016C010 or
// the HUD is hidden, when the clock reaches the next entry's time (minutes / seconds tables by 0x8009C1C0) the entry's
// value is started in 0x8015B7CC (step 0x8015B7CE = 0; hud_draw_panels draws it). At 0:00 (after the clamp to 60:00)
// with 0x8015B7D2 zero and 0x8015B7D4 non-zero, the message refresh (0x8015B7D4 = 0, message 0x801517A0, 0x8015B7D0 = 0) runs inline.
// No Mercy: hud_clock_draw (0x800DFED0). New here: the timed-event block at the start (none in No Mercy). The
// message refresh No Mercy calls (hud_message_refresh, hud_message_show) is written inline; hud_box_build is called
// with the glyph box, the glyph's image (0x8015A0F0 + 8 * glyph), x from the u16 table 0x80151BF4 and y 208.
void hud_clock_draw(s16 seconds, s16 minutes) {
    s32 m = minutes, s = seconds;
    if (m == 0 && s == 0) {  // 0:00: restart the timed-event table
        mem_w8(0x80152030, 0);
        mem_w8(0x80152031, 0);
        mem_w16(0x80152032, 0);
    }
    if (!(g_match_rules & 0x10000) && mem_s16(0x8016C010) == 0 && !match_hud_hidden()) {
        // ? A table of timed events, chosen by the s8 0x8009C1C0 (No Mercy has none): per set, s8 lists of the value
        // to start (0x80151CB0[set]), its minute (0x80151D94[set]) and second (0x80151E00[set]), and its length
        // (s8 0x80151CF0[set]). The value and second lists are indexed by 0x80152030, the minute list by 0x80152031.
        s32 set = mem_s8(0x8009C1C0);
        s32 idx = mem_s8(0x80152030);
        s32 value = mem_s8(mem_u32(0x80151CB0 + 4 * set) + idx);
        if (value >= 0) {
            s32 j = mem_s8(0x80152031);
            if (mem_s8(mem_u32(0x80151D94 + 4 * set) + j) == m &&
                mem_s8(mem_u32(0x80151E00 + 4 * set) + idx) == s) {
                mem_w8(0x80152031, (u8)(j + 1));
                mem_w16(0x8015B7CC, (u16)value);  // start the event (hud_draw_panels draws it)
                mem_w16(0x8015B7CE, 0);           // its step
                mem_w8(0x80152030, (u8)(idx + 1));
                if ((s8)(idx + 1) == mem_s8(0x80151CF0 + set))
                    mem_w8(0x80152030, 10);  // ? past the last entry
            }
        }
    }
    if ((s16)minutes >= 61) {
        minutes = 60;
        seconds = 0;
    }
    if (mem_u32(mem_u32(0x80159CB4)) & 0x80) {  // the first glyph's node hidden: force a redraw and show all five
        for (u32 i = 0; i < 5; i++) {
            mem_w8(0x80159B08 + i, 0xFF);
            u32 a = mem_u32(0x80159CB4 + 220 * i);
            mem_w32(a, mem_u32(a) & 0xFFFFFF7Fu);
        }
    }
    if (minutes == 0 && seconds == 0 && mem_s16(0x8015B7D2) == 0) {
        // No Mercy's hud_message_refresh (0x8015B7D2 / 0x8015B7D4 its 0x80154632 / 0x80154634), inline.
        s16 shown = mem_s16(0x8015B7D2);
        if (mem_s16(0x8015B7D4) != 0) {
            mem_w16(0x8015B7D4, (u16)shown);
            if (mem_u32(0x8015D780) == 0) {  // No Mercy's hud_message_show: the first message wins
                mem_w32(0x8015D780, 0x801517A0);
                mem_w16(0x8015D784, 0);
            }
            mem_w16(0x8015B7D0, 0);
        }
    }
    m = minutes;
    s = seconds;
    const s8 glyph[5] = {(s8)(m % 100 / 10), (s8)(m % 10), 10, (s8)(s % 100 / 10), (s8)(s % 10)};
    for (u32 i = 0; i < 5; i++) {
        if (mem_s8(0x80159B08 + i) != glyph[i]) {
            mem_w8(0x80159B08 + i, (u8)glyph[i]);
            hud_box_build(0x80159CA0 + 220 * i, 0x8015A0F0 + 8 * (s32)glyph[i],
                          (f32)(s32)mem_u16(0x80151BF4 + 2 * i), 208.0f);
        }
    }
}

}  // namespace vpw2
