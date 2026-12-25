// vp_hud.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800E9544: writes the four vertices of a HUD sprite's quad (text, panel frame, badge, bar) for
// `sprite` (size at +8 / +10, vertices at +20, display list at +24, copied to `node` +16 when given), through the
// vertex writer vtx_set_xy: top-left, bottom-left, top-right, bottom-right, texture coordinates 48 .. 32 * size - 16,
// all four in the style's colour.
// No Mercy: hud_text (0x800DC85C). Each vertex is written by a call to vtx_set_xy (0x80010778) where No Mercy writes
// the 16 bytes inline; the bytes written, the float operations and their order are the same.
void hud_text(u32 node, u32 sprite, const HudTextStyle *style) {
    s32 width = mem_s16(sprite + 8), height = mem_s16(sprite + 10);
    u32 verts = mem_u32(sprite + 20);
    f32 scaled_width = (f32)width * style->scale_x;
    f32 scaled_height = (f32)height * style->scale_y;
    s16 left = (s16)(s32)((f32)style->x - scaled_width * style->anchor_x);                      // trunc.w.s
    s16 top = (s16)(s32)((f32)style->y - scaled_height * style->anchor_y);                      // trunc.w.s
    s16 right = (s16)(s32)((f64)style->x + (f64)scaled_width * (1.0 - (f64)style->anchor_x));   // cvt.d.w + mul.d, trunc.w.d
    s16 bottom = (s16)(s32)((f64)style->y + (f64)scaled_height * (1.0 - (f64)style->anchor_y)); // cvt.d.w + mul.d, trunc.w.d
    s16 tex_right = (s16)(32 * width - 16), tex_bottom = (s16)(32 * height - 16);
    vtx_set_xy(verts, left, top, 48, 48, style->r, style->g, style->b, style->a);
    vtx_set_xy(verts + 16, left, bottom, 48, (u16)tex_bottom, style->r, style->g, style->b, style->a);
    vtx_set_xy(verts + 32, right, top, (u16)tex_right, 48, style->r, style->g, style->b, style->a);
    vtx_set_xy(verts + 48, right, bottom, (u16)tex_right, (u16)tex_bottom, style->r, style->g, style->b, style->a);
    if (node)
        mem_w32(node + 16, mem_u32(sprite + 24));
}

// N64 0x800EE774: hides the pin count (its number and shadow nodes, flag 0x80), unless a count of 3 is up; then, when
// the caption on screen (0x80159C92) is the pin-count one (1), clears it.
// No Mercy: hud_count_hide (0x800E0158). Adds the caption check and hud_caption_clear call at the end (run whether
// or not the count was hidden); No Mercy has no caption.
void hud_count_hide() {
    u32 disp = mem_u32(A_HUD_PIN_NODE_DISP);  // the count number's node (No Mercy 0x8015379C)
    u32 flags = mem_u32(disp);
    if (!(flags & 0x80) && mem_s16(A_HUD_PIN_COUNT) < 3) {  // the count shown (No Mercy 0x80153A84)
        mem_w32(disp, flags | 0x80);
        u32 shadow_disp = mem_u32(A_HUD_PIN_SHADOW_NODE_DISP);  // its shadow's node
        mem_w32(shadow_disp, mem_u32(shadow_disp) | 0x80);
    }
    if (mem_s8(A_HUD_CAPTION_KIND) == hud_caption::PinCount)  // the caption shown: the pin count's
        hud_caption_clear();          // clears the caption
}

// N64 0x800EE7E8: shows pin count 1-3: its sound, the number (white) and its shadow (red, alpha 0); then shows
// caption 1 (the pin count). Nothing at all while the match HUD is held (0x8016C010).
// No Mercy: hud_count_show (0x800E01A4). Every path past the 0x8016C010 check, a count outside 1-3 and a count
// already shown included, ends with hud_caption_show(1, 0) (the caption); No Mercy returns without it.
void hud_count_show(s16 count) {
    if (mem_s16(A_RESULT_SHOWN))  // the HUD held (No Mercy 0x801594D0)
        return;
    if ((u16)(count - 1) < 3) {
        if (mem_u32(mem_u32(A_HUD_PIN_NODE_DISP)) & 0x80)  // number hidden: forget the count shown
            mem_w16(A_HUD_PIN_COUNT, 0);
        s32 n = count;
        if (mem_s16(A_HUD_PIN_COUNT) != n) {
            host_sfx(mem_s16(A_PIN_COUNT_SFX + 2 * n));  // the count's sound, by count
            HudTextStyle style = {240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 15};
            mem_w16(A_HUD_PIN_COUNT, (u16)count);
            mem_w16(A_HUD_PIN_STEP, 0);
            hud_text(A_HUD_PIN_NODE, A_HUD_PIN_SPRITES_BY_COUNT + 52 * n, &style);
            style.g = 0;  // shadow: red, alpha 0
            style.b = 0;
            style.a = 0;
            hud_text(A_HUD_PIN_SHADOW_NODE, A_HUD_PIN_SHADOW_SPRITES_BY_COUNT + 52 * (s32)mem_s16(A_HUD_PIN_COUNT), &style);
        }
    }
    hud_caption_show(hud_caption::PinCount, 0);  // caption 1: the pin count
}

// N64 0x800EEE7C: hides the count-out digits (both pairs of nodes, flag 0x80; the digits shown set to -1), unless the
// count has reached its end (10, or 20 with rule byte 0x800A4050 = 2); clears the count shown; then, when the caption
// on screen is the count-out one (6), clears it.
// No Mercy: hud_countout_hide (0x800E0F14). Adds the caption check and hud_caption_clear call at the end (after the
// count is cleared, on every path).
void hud_countout_hide() {
    s32 end = mem_s8(A_COUNTOUT_OPTION) == countout::Twenty ? 20 : 10;  // the count-out length rule (No Mercy 0x800A9462)
    if (mem_s16(A_CO_COUNT) < end) {               // the count shown (No Mercy 0x80154622)
        for (u32 i = 0; i < 2; i++) {
            mem_w16(A_CO_DIGIT + 2 * i, 0xFFFF);  // digit i shown: none
            u32 disp = mem_u32(A_CO_NODE_DISP + 220 * i);
            if (!(mem_u32(disp) & 0x80)) {
                mem_w32(disp, mem_u32(disp) | 0x80);
                u32 shadow_disp = mem_u32(A_CO_SHADOW_NODE_DISP + 220 * i);
                mem_w32(shadow_disp, mem_u32(shadow_disp) | 0x80);
            }
        }
    }
    mem_w16(A_CO_COUNT, 0);
    if (mem_s8(A_HUD_CAPTION_KIND) == hud_caption::CountOut)  // the caption shown: the count-out's
        hud_caption_clear();          // clears the caption
}

// N64 0x800EEF44: shows count-out 1-20. Nothing at all while the match HUD is held.
// - Its sound plays when the count changes.
// - Then one large digit under 10, or two (white, shadow red; alpha 0).
// - Then shows caption 6 (the count-out).
// No Mercy: hud_countout_number (0x800E0FB4). Every path past the 0x8016C010 check, a count outside 1-20 included,
// ends with hud_caption_show(6, 0) (the caption); No Mercy returns without it.
void hud_countout_number(s16 n) {
    if (mem_s16(A_RESULT_SHOWN))  // the HUD held
        return;
    if ((u16)(n - 1) < 20) {
        s32 count = n;
        if (mem_s16(A_CO_COUNT) != count)
            host_sfx(mem_s16(0x8015203A + 2 * count));  // the count's sound, by count
        HudTextStyle style = {0, 12, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 0};  // x set per digit below
        mem_w16(A_CO_COUNT, (u16)n);
        mem_w16(A_CO_STEP, 0);
        s8 digit[2];
        digit[0] = (s8)(count / 10);                       // mult 0x66666667, sra 2
        digit[1] = (s8)(count - 10 * (count / 10));
        if (digit[0] > 0) {
            for (u32 i = 0; i < 2; i++) {
                s32 digit_value = digit[i];
                if (mem_s16(A_CO_DIGIT + 2 * i) != digit_value) {  // digit i shown
                    mem_w16(A_CO_DIGIT + 2 * i, (u16)digit_value);
                    mem_w16(A_CO_XSEL + 2 * i, (u16)i);
                    style.x = (s16)mem_u16(A_CO_DIGIT_X + 2 * i);  // digit i's x (No Mercy 0x80144B60: 383, 416)
                    hud_text(A_CO_NODES + 220 * i, A_CO_SPRITES + 520 * i + 52 * (s32)mem_s16(A_CO_DIGIT + 2 * i), &style);
                    style.g = 0;  // shadow: red; never restored, so a redrawn tens digit leaves the ones digit's first draw red too
                    style.b = 0;
                    hud_text(A_CO_SHADOW_NODES + 220 * i, A_CO_SHADOW_SPRITES + 520 * i + 52 * (s32)mem_s16(A_CO_DIGIT + 2 * i), &style);
                }
                u32 disp = mem_u32(A_CO_NODE_DISP + 220 * i);
                mem_w32(disp, mem_u32(disp) & ~0x80u);
                u32 shadow_disp = mem_u32(A_CO_SHADOW_NODE_DISP + 220 * i);
                mem_w32(shadow_disp, mem_u32(shadow_disp) & ~0x80u);
            }
        } else {
            // One digit: hide the two-digit pair's first nodes, draw the large single digit.
            u32 disp = mem_u32(A_CO_NODE_DISP);
            mem_w32(disp, mem_u32(disp) | 0x80);
            u32 shadow_disp = mem_u32(A_CO_SHADOW_NODE_DISP);
            mem_w32(shadow_disp, mem_u32(shadow_disp) | 0x80);
            s32 ones = digit[1];
            if (mem_s16(A_CO_DIGIT_ONES) != ones) {
                style.x = (s16)mem_u16(0x80151C04);  // the single digit's x (No Mercy 0x80144B64: 400)
                mem_w16(A_CO_DIGIT_ONES, (u16)ones);
                mem_w16(A_CO_XSEL_ONES, 2);
                hud_text(A_CO_ONES_NODE, A_CO_ONES_SPRITES + 52 * ones, &style);
                style.g = 0;  // shadow: red
                style.b = 0;
                hud_text(A_CO_ONES_SHADOW_NODE, A_CO_ONES_SHADOW_SPRITES + 52 * (s32)mem_s16(A_CO_DIGIT_ONES), &style);
                u32 ones_disp = mem_u32(A_CO_ONES_NODE_DISP);
                mem_w32(ones_disp, mem_u32(ones_disp) & ~0x80u);
                u32 ones_shadow_disp = mem_u32(A_CO_ONES_SHADOW_NODE_DISP);
                mem_w32(ones_shadow_disp, mem_u32(ones_shadow_disp) & ~0x80u);
            }
        }
    }
    hud_caption_show(hud_caption::CountOut, 0);  // caption 6: the count-out
}

// N64 0x800EF294: the message for a fall by its cause bits. Nothing while the HUD is already held.
// - Sets the message kind (0x8015AFEC) and its delay (0x8015AFEE, 30, or 0 for 0x800).
// - Shows the matching caption (0x4000 and 0x8000: 10, 0xD0000 and 0x20000: 7, 0x800: 10, 0x2000: 3, 0x1000: 5).
// - With bit 0x100000 of the word at 0x8009D5DC, holds the match HUD (0x8016C010 and 0x8016C014 to 1).
// No Mercy: hud_result_message (0x800E12F8).
// - The cause bits and kinds differ (No Mercy 0x8000: 4, 0x20000: 7, 0x680000: 2, 0x100000: 5, 0x1000: 6 with
//   delay 0, 0x4000: 0, 0x2000: 1, 0x10000: 3; here 0x4000: 4, 0xD0000: 2, 0x20000: 5, 0x800: 6 with delay 0,
//   0x2000: 0, 0x1000: 1, 0x8000: 3).
// - Here each case also shows a caption through hud_caption_show (none when no bit matched).
// - No Mercy's tail (on result word 0x800A10EC bit 0x400: the 0x1000 fixup, hud_message_show with g_match_rules
//   0x100000, then hold the HUD) is replaced by one test of 0x8009D5DC bit 0x100000 that holds the HUD; there is no
//   hud_message_show call.
void hud_result_message(u32 cause) {
    if (mem_s16(A_RESULT_SHOWN))  // the HUD held
        return;
    mem_w16(A_RESULT_MSG_DELAY, 30);  // the message delay
    s32 caption = -1;
    if (cause & result_cause::TimeUp) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::TimeUp);
        caption = hud_caption::OtherFall;
    } else if (cause & 0xD0000) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::CountOut);
        caption = hud_caption::CountOutFall;
    } else if (cause & result_cause::DoubleCountOut) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::DoubleCountOut);
        caption = hud_caption::CountOutFall;
    } else if (cause & result_cause::Draw) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::Draw);
        mem_w16(A_RESULT_MSG_DELAY, 0);
        caption = hud_caption::OtherFall;
    } else if (cause & result_cause::Pinfall) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::PinFall);
        caption = hud_caption::PinFall;
    } else if (cause & result_cause::Submission) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::Submit);
        caption = hud_caption::SubmitFall;
    } else if (cause & result_cause::Tko) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::Tko);
        caption = hud_caption::OtherFall;
    }
    if ((s16)caption >= 0)
        hud_caption_show((s16)caption, 0);
    if (mem_u32(A_RESULT_CAUSE) & result_cause::MatchOver) {  // the match is over
        mem_w16(A_RESULT_SHOWN, 1);  // hold the HUD
        mem_w16(A_PLAY_LOCK, 1);
    }
}

// N64 0x800FB740: the opponent slot (+0x0C) of wrestler `slot`, for the camera. Revenge's version reads its
// opponent field too (s8 +0x353).
// No Mercy: wrestler_opponent_slot (0x800ED8F8). No difference found.
s32 wrestler_opponent_slot(s32 slot) {
    return g_wrestlers[slot].opponent;
}

// N64 0x801284C8: status bits over the loaded wrestlers (+0x18 not -1) for the HUD and camera:
// - Bit 6 + slot for one out of the fall (end_flags 0x01).
// - Otherwise for a legal man (role_flags 0x08) bit `slot`, plus the shared bit 0x10 when any such one has byte +0x72
//   bits 0x03 and the shared bit 0x20 when any has place_action_flags 0x20.
// No Mercy: wrestlers_status_bits (0x80116130).
// - The legal-man bit is role_flags 0x08 (No Mercy 0x10).
// - Bit 0x10 comes from byte +0x72 & 0x03 (No Mercy action_flags 0xC0) and bit 0x20 from place_action_flags 0x20 (No
//   Mercy location 0x04).
u16 wrestlers_status_bits() {
    u32 bits = 0;
    u32 bit = 1;
    u32 out_bit = 64;
    for (s32 i = 0; i < 4; i++, out_bit <<= 1) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1) {  // no wrestler in the slot (No Mercy's roster_id)
            bit <<= 1;
            continue;
        }
        if (w->end_flags & end_flags::Out) {
            bits |= out_bit;
        } else if (w->role_flags & role_flags::Legal) {
            bits |= bit;
            if (w->hold_flags & hold_flags::InHold)
                bits |= 0x10;
            if (w->place_action_flags & place_action_flags::OnFloor)
                bits |= 0x20;
        }
        bit <<= 1;
    }
    return (u16)bits;
}

// N64 0x80128580: whether wrestler `slot`'s health reads low (1) or not (0), for the camera.
// - In state 0x4C (held in a ground hold): the region the opponent's move works on (its MoveRecord
//   byte +0x0C as the index into the f32 array at +0x2A4) below 10.0 (double compare, constant 0x80157040).
// - Otherwise: wrestler_health_eff below 25.
// No Mercy: wrestler_health_low (0x801161E8). The state tested is 0x4C (No Mercy 0x49); the region array is at +0x2A4.
s32 wrestler_health_low(s32 slot) {
    Wrestler *w = &g_wrestlers[slot];
    if (w->state == state::GroundHoldDefender) {  // held in a ground hold (No Mercy 0x49)
        s32 o = w->opponent;
        if ((u32)o >= 4)
            VP_UNDECOMPILED("wrestler_health_low: opponent slot outside 0..3 (the original does not check)");
        const Wrestler *attacker = &g_wrestlers[o];
        s32 region = mem_s8(attacker->move + 0x0C);  // lb: the region hit; the original does not check it
        if (region < 0 || region > 4)
            VP_UNDECOMPILED("wrestler_health_low: region index outside 0..4 (the original reads past the array)");
        return ((f64)wf<f32>(w, 0x2A4 + 4 * region) < 10.0) ? 1 : 0;  // cvt.d.s, c.lt.d
    }
    return wrestler_health_eff(w) < 25 ? 1 : 0;
}

// N64 0x80130C68: the spirit meter for the HUD panels: writes the s16 at `value` and the s16 at `timer` (N64
// addresses).
// - Finisher mode (meter_flags 0x04): 100 and spirit_timer.
// - Otherwise spirit, shown as 99 at 100 or more, and as 1 at 0 or below unless meter_flags 0x01 is on; the timer 0.
// - Returns whether meter_flags 0x10 is set.
// No Mercy: hud_spirit_value (0x8011D328). No difference found.
s32 hud_spirit_value(s32 slot, u32 value, u32 timer) {
    const Wrestler *w = &g_wrestlers[slot];
    if (w->meter_flags & meter_flags::FinisherMode) {
        mem_w16(value, 100);
        mem_w16(timer, (u16)w->spirit_timer);
    } else {
        mem_w16(value, (u16)w->spirit);
        s32 spirit = (s16)w->spirit;  // lhu, then sll / sra 16
        if (spirit >= 100) {
            mem_w16(value, 99);
            mem_w16(timer, 0);
        } else if (spirit > 0) {
            mem_w16(timer, 0);
        } else if (w->meter_flags & meter_flags::SpiritEmpty) {
            mem_w16(timer, 0);
        } else {
            mem_w16(value, 1);
            mem_w16(timer, 0);
        }
    }
    return (w->meter_flags & meter_flags::DamageExchanged) != 0 ? 1 : 0;
}

// N64 0x800EE37C: draws the match clock (up to 60 minutes).
// - First, a timed event table: at 0:00 its cursors (0x80152030 / 0x80152031) are reset, and the unused halfword
//   0x80152032 (element 0 of the pin count sounds) cleared; unless rules
//   0x10000, 0x8016C010 or the HUD is hidden, when the clock reaches the next entry's time (minutes / seconds tables
//   by 0x8009C1C0) the entry's value is started in 0x8015B7CC (step 0x8015B7CE = 0; hud_counts_tick draws it).
// - At 0:00 (after the clamp to 60:00) with 0x8015B7D2 zero and 0x8015B7D4 non-zero, the message refresh
//   (0x8015B7D4 = 0, message 0x801517A0, 0x8015B7D0 = 0) runs inline.
// - Then five glyphs (tens and ones of minutes, colon 10, tens and ones of seconds) into the boxes
//   0x80159CA0 + 220 * i, hud_image_build for those changed.
// No Mercy: hud_clock_draw (0x800DFED0).
// - New here: the timed-event block at the start (none in No Mercy).
// - The message refresh No Mercy calls (hud_message_refresh, hud_message_show) is written inline.
// - hud_image_build is called with the glyph box, the glyph's image (0x8015A0F0 + 8 * glyph), x from the u16 table
//   0x80151BF4 and y 208.
void hud_clock_draw(s16 seconds, s16 minutes) {
    s32 minute = minutes, second = seconds;
    if (minute == 0 && second == 0) {  // 0:00: restart the timed-event table
        mem_w8(0x80152030, 0);
        mem_w8(0x80152031, 0);
        mem_w16(A_PIN_COUNT_SFX, 0);
    }
    if (!(g_match_rules & match_rules::PointRule) && mem_s16(A_RESULT_SHOWN) == 0 && !match_hud_hidden()) {
        // A table of timed events, chosen by the time-limit option 0x8009C1C0 (No Mercy has none): per option, s8
        // lists of the event to start (0x80151CB0[set], -1 ends it), its minute (0x80151D94[set]) and second
        // (0x80151E00[set]). The event and second lists are indexed by 0x80152030, the minute list by 0x80152031.
        // Events 4-14 come at 5, 10, ... 55 minutes; 0-3 at 5:00, 1:00, 0:30 and 0:10 before the limit. Limits 3-12
        // share one list: 4-13 at entries 0-9, then 0-3 at 10-13; s8 0x80151CF0[set] is how many of 4-13 are used
        // (0 for limit 12, which uses all ten).
        s32 set = mem_s8(A_TIME_LIMIT);
        s32 entry = mem_s8(0x80152030);
        s32 value = mem_s8(mem_u32(0x80151CB0 + 4 * set) + entry);
        if (value >= 0) {
            s32 minute_entry = mem_s8(0x80152031);
            if (mem_s8(mem_u32(0x80151D94 + 4 * set) + minute_entry) == minute &&
                mem_s8(mem_u32(0x80151E00 + 4 * set) + entry) == second) {
                mem_w8(0x80152031, (u8)(minute_entry + 1));
                mem_w16(A_CLOCK_EVENT, (u16)value);  // start the event (hud_counts_tick draws it)
                mem_w16(A_CLOCK_EVENT_STEP, 0);           // its step
                mem_w8(0x80152030, (u8)(entry + 1));
                if ((s8)(entry + 1) == mem_s8(0x80151CF0 + set))
                    mem_w8(0x80152030, 10);  // on to the time-left events
            }
        }
    }
    if ((s16)minutes >= 61) {
        minutes = 60;
        seconds = 0;
    }
    if (mem_u32(mem_u32(A_HUD_CLOCK_NODE_DISP)) & 0x80) {  // the first glyph's node hidden: force a redraw and show all five
        for (u32 i = 0; i < 5; i++) {
            mem_w8(0x80159B08 + i, 0xFF);
            u32 disp = mem_u32(A_HUD_CLOCK_NODE_DISP + 220 * i);
            mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
        }
    }
    if (minutes == 0 && seconds == 0 && mem_s16(A_MSG_REFRESH_VALUE) == 0) {
        // No Mercy's hud_message_refresh (0x8015B7D2 / 0x8015B7D4 its 0x80154632 / 0x80154634), inline.
        s16 shown = mem_s16(A_MSG_REFRESH_VALUE);
        if (mem_s16(A_MSG_REFRESH_SHOWN) != 0) {
            mem_w16(A_MSG_REFRESH_SHOWN, (u16)shown);
            if (mem_u32(A_MSG_PTR) == 0) {  // No Mercy's hud_message_show: the first message wins
                mem_w32(A_MSG_PTR, A_MSG_REFRESH_SCRIPT);
                mem_w16(A_MSG_FILE_BASE, 0);
            }
            mem_w16(A_MSG_REFRESH_TIMER, 0);
        }
    }
    minute = minutes;
    second = seconds;
    const s8 glyph[5] = {(s8)(minute % 100 / 10), (s8)(minute % 10), 10, (s8)(second % 100 / 10), (s8)(second % 10)};
    for (u32 i = 0; i < 5; i++) {
        if (mem_s8(0x80159B08 + i) != glyph[i]) {
            mem_w8(0x80159B08 + i, (u8)glyph[i]);
            hud_image_build(A_HUD_CLOCK_NODES + 220 * i, A_DIGIT_GLYPHS + 8 * (s32)glyph[i],
                          (f32)(s32)mem_u16(0x80151BF4 + 2 * i), 208.0f);
        }
    }
}

// N64 0x800EA7F4: draws one step of a timed HUD event: two text sprites, nodes[0] with sprite nodes[1] and
// nodes[2] (its shadow / second layer) with sprite nodes[3], at (240, 194), anchors 0.5, scale 1.2, white.
// - Returns 1 at once if the first node is hidden.
// - By `step`:
//   - 0-5: both fade in (alpha 95 + 32 x step);
//   - 6-8: both full;
//   - 9-17: the second's green and blue drop by 30 a step from 255;
//   - 18-77: the second is red (green, blue 0);
//   - 78-80: both white again;
//   - 81-89: the second fades to red again;
//   - 90-119: red;
//   - 120-122: both fade out (alpha 255 - 90 x (step - 120)) with the second red;
//   - from 123: both drawn at alpha 0 and hidden, and 1 is returned.
// - Returns 0 otherwise.
s32 hud_clock_event_draw(const u32 *nodes, s32 step) {
    u32 node_a = nodes[0];
    u32 sprite_a = nodes[1];
    u32 node_b = nodes[2];
    u32 sprite_b = nodes[3];
    if (mem_u32(mem_u32(node_a + 20)) & 0x80)  // the first node's entry is hidden
        return 1;
    HudTextStyle text_style = {240, 194, 0.5f, 0.5f, 1.2f, 1.2f, 255, 255, 255, 255};  // 1.2f: 0x3F99999A
    s32 step_index = (s16)step;
    if (step_index < 6) {
        text_style.a = (u8)(step_index * 32 + 95);
        hud_text(node_a, sprite_a, &text_style);
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 9) {
        hud_text(node_a, sprite_a, &text_style);
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 18) {
        hud_text(node_a, sprite_a, &text_style);
        u8 green_blue = (u8)~((step_index - 9) * 30);
        text_style.g = green_blue;
        text_style.b = green_blue;
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 78) {
        hud_text(node_a, sprite_a, &text_style);
        text_style.g = 0;
        text_style.b = 0;
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 81) {
        hud_text(node_a, sprite_a, &text_style);
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 90) {
        hud_text(node_a, sprite_a, &text_style);
        u8 green_blue = (u8)~((step_index - 81) * 30);
        text_style.g = green_blue;
        text_style.b = green_blue;
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 120) {
        hud_text(node_a, sprite_a, &text_style);
        text_style.g = 0;
        text_style.b = 0;
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    if (step_index < 123) {
        text_style.a = (u8)~((step_index - 120) * 90);
        hud_text(node_a, sprite_a, &text_style);
        text_style.g = 0;
        text_style.b = 0;
        hud_text(node_b, sprite_b, &text_style);
        return 0;
    }
    text_style.a = 0;
    hud_text(node_a, sprite_a, &text_style);
    text_style.g = 0;
    text_style.b = 0;
    hud_text(node_b, sprite_b, &text_style);
    u32 entry = mem_u32(node_a + 20);
    mem_w32(entry, mem_u32(entry) | 0x80);
    entry = mem_u32(node_b + 20);
    mem_w32(entry, mem_u32(entry) | 0x80);
    return 1;
}

// Inlined in match_hud_init (no N64 address of its own): after texture_load, picks the colour channel (0 red,
// 1 green, 2 blue: shifts from the s8 table 0x80152018) holding the highest 5-bit value in the sprite's 16-entry
// palette (+36; 0xFFFF entries skipped, ties keep the first), tints the palette by it (tlut_channel_to_ia16) and writes
// the header of the sprite's per-frame list (+24): render mode 0x00504240, combiner 0xFC121824 / 0xFF33FFFF,
// G_CYC_1CYCLE. (The same pick as hud_msg_quad_set_texture at 0x800E9418, without its brightest-colour store.)
void hud_sprite_tint(u32 sprite) {
    s32 best = 0;
    u32 channel = 0;
    u32 pal = mem_u32(sprite + 36);
    for (u32 entry = 0; entry < 16; entry++) {
        u16 color = mem_u16(pal);
        pal += 2;
        if (color == 0xFFFF)
            continue;
        for (u32 k = 0; k < 3; k++) {
            s32 level = ((s32)color >> (mem_s8(A_RGB_SHIFTS + k) & 31)) & 0x1F;
            if (best < level) {
                best = level;
                channel = k;
            }
        }
    }
    tlut_channel_to_ia16(mem_u32(sprite + 36), (u8)channel);
    u32 dl = mem_u32(sprite + 24);
    mem_w32(dl, 0xE200001C);  // G_SETOTHERMODE_L render mode 0x00504240
    mem_w32(dl + 4, 0x00504240);
    mem_w32(dl + 8, 0xFC121824);  // G_SETCOMBINE
    mem_w32(dl + 12, 0xFF33FFFF);
    mem_w32(dl + 16, 0xE3000A01);  // G_SETOTHERMODE_H G_CYC_1CYCLE
    mem_w32(dl + 20, 0);
}

// Inlined in match_hud_init (no N64 address of its own; the same sequence as pause_menu_init / text_layer_build):
// a screen node (kind 5, at the origin) with a display record, on the draw list, its matrix guLookAtF eye (0, 240, -1)
// at (0, 240, 0) up (0, -1, 0) times guOrthoF 0..480 x 0..240, -1..10; byte +0x19 = 1, its display record (+0x14)
// hidden (bit 0x80 of the first word) with +0x24 -5000 and +0x20 100.
void hud_screen_node(u32 node) {
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(node, 0);
    draw_list_add_unique(node);
    f32 proj[16], view[16], product[16];
    mtx_ortho(proj, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(view, proj, product);  // the original writes the product straight into the node's matrix (node + 156)
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 156 + 4 * i, product[i]);
    u32 disp = mem_u32(node + 20);  // node + 0x14: the display record
    mem_w8(node + 25, 1);           // node + 0x19
    mem_w32(disp, mem_u32(disp) | 0x80);
    mem_wf32(mem_u32(node + 20) + 36, -5000.0f);  // 0xC59C4000
    mem_wf32(mem_u32(node + 20) + 32, 100.0f);
}

// Inlined in match_hud_init (no N64 address of its own): binds a loaded texture record {texture, palette} to a
// sprite: copies the two words to sprite +32 / +36, texture_load(sprite, 0, 0), then clears them again.
void hud_sprite_bind(u32 sprite, u32 rec) {
    mem_w32(sprite + 32, mem_u32(rec));
    mem_w32(sprite + 36, mem_u32(rec + 4));
    texture_load(sprite, 0, 0);
    mem_w32(sprite + 32, 0);
    mem_w32(sprite + 36, 0);
}

// N64 0x800EF834: caption 8, then queues the message whose script pointer is the word at 0x80151BD4 (sprite base 0),
// unless a message is playing (0x8015D780) or the match HUD is hidden.
void hud_rope_break_message() {
    hud_caption_show(hud_caption::RopeBreak, 0);
    if (mem_u32(A_MSG_PTR) != 0)
        return;
    if (match_hud_hidden())
        return;
    if (mem_u32(A_MSG_PTR) == 0) {
        mem_w32(A_MSG_PTR, mem_u32(0x80151BD4));
        mem_w16(A_MSG_FILE_BASE, 0);
    }
}

// N64 0x800EF898: caption 2, then queues the message whose script pointer is the word at 0x80151BD8 (sprite base 0),
// unless a message is playing (0x8015D780) or the match HUD is hidden.
void hud_near_fall_message() {
    hud_caption_show(hud_caption::NearFall, 0);
    if (mem_u32(A_MSG_PTR) != 0)
        return;
    if (match_hud_hidden())
        return;
    if (mem_u32(A_MSG_PTR) == 0) {
        mem_w32(A_MSG_PTR, mem_u32(0x80151BD8));
        mem_w16(A_MSG_FILE_BASE, 0);
    }
}

// N64 0x80128660: a bit per wrestler slot (bit i for slot i): present (+0x18 not -1), without
// role_flags 0x04 and with role_flags 0x08.
u8 slots_human_legal_mask() {
    u32 bits = 0;
    for (s32 i = 3; i >= 0; i--) {
        Wrestler *w = &g_wrestlers[i];
        bits <<= 1;
        if (w->roster_id == -1)
            continue;
        u8 flags = w->role_flags;
        if (flags & role_flags::CpuControlled)
            continue;
        if (flags & role_flags::Legal)
            bits |= 1;
    }
    return (u8)(bits & 0xFF);
}

// N64 0x80130D00: whether the wrestler in `slot` has meter_flags bit 0x02 (the SPECIAL state, by the
// HUD's use).
s32 is_special(s32 slot) {
    if ((u32)slot >= 4) VP_UNDECOMPILED("slot out of range");  // the original does not check
    return (g_wrestlers[slot].meter_flags & meter_flags::Special) != 0;
}

// N64 0x800E8948: the caption for wrestler slot `slot` (text from the slot's character, roster_name_id, and `id`).
// Called from the camera code with the halfword 0x800A44D0 + 2 x slot as `id`.
// - Asked again for the slot already shown (0x801599E0): marks it as wanted (0x801599E2 = 1) when that slot is
//   valid.
// - For another slot: clears 0x801599D4 (-1) and 0x801599E2; then
//   - a caption already made (0x801599DC) is freed first, with 0x801599E0 set to 4 (no slot), and this call does
//     no more;
//   - otherwise the slot is recorded and the caption made (text_create, flags 48).
void hud_slot_name_text(s16 slot, s16 id) {
    s16 shown_slot = mem_s16(A_BANNER_NAME);
    if (shown_slot == slot) {
        if (shown_slot >= 0)
            mem_w16(A_BANNER_AGE, 1);
        return;
    }
    u32 text = mem_u32(A_BANNER_TEXT);
    mem_w16(A_BANNER_REC, 0xFFFF);
    mem_w16(A_BANNER_AGE, 0);
    if (text != 0) {
        mem_w16(A_BANNER_NAME, banner_name::Released);
        text_release(text);
        mem_w32(A_BANNER_TEXT, 0);
    } else {
        mem_w16(A_BANNER_NAME, (u16)slot);
        s16 character = roster_name_id(slot);
        u32 name_text = string_get_a(character, id);
        mem_w32(A_BANNER_TEXT, text_create(name_text, 48));
    }
}

// N64 0x800EF8FC: caption 1 (the pin count's).
void hud_caption_pin_count() {
    hud_caption_show(hud_caption::PinCount, 0);
}

// N64 0x800EF91C: caption 6 (the count-out's).
void hud_caption_count_out() {
    hud_caption_show(hud_caption::CountOut, 0);
}

// N64 0x800EF93C: caption 6 (the count-out's), then, unless a message is playing (0x8015D780) or the match HUD is
// hidden, queues a message: for n = 0 the script the word at 0x80151BDC points to (sprite base 0), otherwise the one
// at 0x80151BE8 with sprite base (n - 1) * 4.
void hud_points_message_kind1(s16 n) {
    hud_caption_show(hud_caption::CountOut, 0);
    if (n == 0) {
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        if (match_hud_hidden())
            return;
        if (mem_u32(A_MSG_PTR) == 0) {
            mem_w32(A_MSG_PTR, mem_u32(0x80151BDC));
            mem_w16(A_MSG_FILE_BASE, 0);
        }
    } else {
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        if (match_hud_hidden())
            return;
        u32 script = mem_u32(0x80151BE8);
        if (mem_u32(A_MSG_PTR) == 0) {
            mem_w32(A_MSG_PTR, script);
            mem_w16(A_MSG_FILE_BASE, (u16)((s32)(s16)(n - 1) << 2));
        }
    }
}

// N64 0x800EFA0C: shows a HUD message. First hud_caption_show(8, 0); then, when no message is playing (0x8015D780 is
// 0) and the HUD is not hidden, starts the message script from the pointer at 0x80151BE0 (n 0) or 0x80151BEC (n != 0),
// with the script's texture offset 0x8015D784 at 0 (n 0) or (n - 1) x 4.
void hud_points_message_kind2(s16 n) {
    hud_caption_show(hud_caption::RopeBreak, 0);
    if (n == 0) {
        if (mem_u32(A_MSG_PTR) != 0)  // a message already playing (No Mercy's A_MSG_PTR): the first one wins
            return;
        if (match_hud_hidden() != 0)
            return;
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        mem_w32(A_MSG_PTR, mem_u32(0x80151BE0));  // the script for n 0
        mem_w16(A_MSG_FILE_BASE, 0);
    } else {
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        if (match_hud_hidden() != 0)
            return;
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        mem_w32(A_MSG_PTR, mem_u32(0x80151BEC));  // the script for n > 0
        mem_w16(A_MSG_FILE_BASE, (u16)((u32)(s32)(s16)(n - 1) << 2));  // (n - 1) x 4: the texture id offset
    }
}

// N64 0x800EFADC: as hud_points_message_kind2 with the other pair of scripts: hud_caption_show(8, 0), then, when no
// message is
// playing and the HUD is not hidden, the script from the pointer at 0x80151BE4 (n 0) or 0x80151BF0 (n != 0), with
// 0x8015D784 at 0 or (n - 1) x 4.
void hud_points_message_kind0(s16 n) {
    hud_caption_show(hud_caption::RopeBreak, 0);
    if (n == 0) {
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        if (match_hud_hidden() != 0)
            return;
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        mem_w32(A_MSG_PTR, mem_u32(0x80151BE4));  // the script for n 0
        mem_w16(A_MSG_FILE_BASE, 0);
    } else {
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        if (match_hud_hidden() != 0)
            return;
        if (mem_u32(A_MSG_PTR) != 0)
            return;
        mem_w32(A_MSG_PTR, mem_u32(0x80151BF0));  // the script for n > 0
        mem_w16(A_MSG_FILE_BASE, (u16)((u32)(s32)(s16)(n - 1) << 2));  // (n - 1) x 4: the texture id offset
    }
}

// N64 0x800EFBAC: clears the caption: when a caption is shown (the s8 at 0x80159C92 non-zero), sets it to 0 and the
// byte at 0x80159C8C to 120.
void hud_caption_clear() {
    if (mem_s8(A_HUD_CAPTION_KIND) != hud_caption::None) {
        mem_w8(A_HUD_CAPTION_KIND, hud_caption::None);
        mem_w8(A_HUD_CAPTION_TIMER, 120);  // ? a caption timer or fade value
    }
}

// N64 0x800EFBD4: unless `kind` is 2, shows message 9 (the round caption, as vp_frame.cpp calls it) with the s16 at
// 0x8015B7D2.
void point_rule_caption(s16 kind) {
    if (kind != 2)
        hud_caption_show(hud_caption::Start, mem_s16(A_MSG_REFRESH_VALUE));
}

// N64 0x800FBEF8: under rule 0x10000, unless the byte at 0x80175791 has 0x0C: a pending misc_flags
// 0x1800 request goes to point_rule_caption (0x1800: 0, 0x1000: 2, 0x800: 1) and is cleared.
void point_rule_caption_check(Wrestler *w) {
    if (!(g_match_rules & match_rules::PointRule))
        return;
    if (mem_u8(0x80175791) & (match_flags1::RoundTimeUp | match_flags1::NextRound))
        return;
    u16 request = w->misc_flags & (misc_flags::PointsCaption | misc_flags::PointsLow);
    if (request == 0)
        return;
    s32 kind;
    if (request == (misc_flags::PointsCaption | misc_flags::PointsLow)) {
        kind = 0;
    } else {
        // The original reads +0x60 as one 32-bit word (pose_flags and misc_flags) and masks the low half.
        u32 word = (u32)w->pose_flags << 16 | w->misc_flags;
        kind = ((word & (misc_flags::PointsCaption | misc_flags::PointsLow)) == misc_flags::PointsLow) ? 2 : 1;
    }
    point_rule_caption(kind);
    w->misc_flags &= (u16)~(misc_flags::PointsCaption | misc_flags::PointsLow);
}

// N64 0x800EF3BC: the caption's per-frame update. Nothing once flag 0x80 is set and the slide is 0.
// - While a caption kind (0x80159C92) is up its timer (0x80159C8C) runs down; at 0 the next entry of the kind's
//   sequence (pointer table 0x80151F7C, s16 entries, -1 loops to the start, 0 ends the caption through
//   hud_caption_clear) gives the glyph (low byte + 88, halved), its time (byte table by kind at 0x80151FE8) and
//   its row (y 80 for glyphs below 5, else 111).
// - The node (0x80159B24) is hidden with the match HUD.
// - The slide (0x80159C8E) eases toward 128 while a caption is up and falls by 20 once it is gone, then the node
//   is hidden and flag 0x80 (0x80159C8A) set.
// - Every frame: a 3-frame cycle picks the image word for 0x80159B20 (table 0x80159BEC) and the box is built at
//   x = 480 - slide, y = the row.
void hud_caption_tick() {
    if ((mem_u16(A_HUD_CAPTION_FLAGS) & hud_caption_flags::Parked) && mem_s16(A_HUD_CAPTION_SLIDE) <= 0)  // slid out and parked
        return;
    s32 timer = mem_s8(A_HUD_CAPTION_TIMER);  // the entry's frames left
    if (timer > 0) {
        mem_w8(A_HUD_CAPTION_TIMER, (u8)(timer - 1));
        if ((s8)(timer - 1) == 0) {
            u32 next_step = (u32)mem_u8(A_HUD_CAPTION_STEP) + 1;  // the entry index
            // the kind's sequence pointer
            u32 sequence_slot = A_HUD_CAPTION_SEQS + 4 * (s32)mem_s8(A_HUD_CAPTION_KIND);
            s16 next_entry = mem_s16(mem_u32(sequence_slot) + 2 * (s32)(s8)next_step);
            mem_w8(A_HUD_CAPTION_STEP, (u8)next_step);
            if (next_entry == -1)  // end of the sequence: loop to the start
                mem_w8(A_HUD_CAPTION_STEP, 0);
            s32 caption_step = mem_s8(A_HUD_CAPTION_STEP);
            s16 entry = mem_s16(mem_u32(sequence_slot) + 2 * caption_step);
            if (entry != 0) {
                s32 glyph = (s32)(s8)(entry + 88) / 2;  // truncating halve (sra after adding the sign bit)
                // the kind's frame counts
                u32 frame_table = mem_u32(A_HUD_CAPTION_FRAMES + 4 * (s32)mem_s8(A_HUD_CAPTION_KIND));
                mem_w8(A_HUD_CAPTION_GLYPH, (u8)glyph);
                mem_w8(A_HUD_CAPTION_TIMER, mem_u8(frame_table + caption_step));
                if (glyph < 5)
                    mem_w16(A_HUD_CAPTION_Y, 80);   // the row (y)
                else
                    mem_w16(A_HUD_CAPTION_Y, 111);
            } else {
                hud_caption_clear();  // entry 0: ends the caption
            }
        }
    }
    if (match_hud_hidden()) {
        u32 display = mem_u32(A_HUD_CAPTION_NODE_DISP);  // the caption node's display record
        mem_w32(display, mem_u32(display) | 0x80);
    } else {
        u32 display = mem_u32(A_HUD_CAPTION_NODE_DISP);
        mem_w32(display, mem_u32(display) & ~0x80u);
    }
    if (mem_s8(A_HUD_CAPTION_KIND) != hud_caption::None) {
        // slide in: half the distance left to 128 each frame
        s32 slide = mem_s16(A_HUD_CAPTION_SLIDE);
        s32 remaining = 128 - slide;
        if (remaining < 2)
            mem_w16(A_HUD_CAPTION_SLIDE, 128);
        else
            mem_w16(A_HUD_CAPTION_SLIDE, (u16)(slide + remaining / 2));
    } else {
        // slide out by 20 a frame; once below 20, park it hidden
        s32 slide = mem_s16(A_HUD_CAPTION_SLIDE);
        if (slide >= 20) {
            mem_w16(A_HUD_CAPTION_SLIDE, (u16)(slide - 20));
        } else {
            u32 display = mem_u32(A_HUD_CAPTION_NODE_DISP);
            mem_w16(A_HUD_CAPTION_SLIDE, 0);
            mem_w16(A_HUD_CAPTION_FLAGS, hud_caption_flags::Parked);
            mem_w32(display, mem_u32(display) | 0x80);
        }
    }
    u16 buffer_index = mem_u16(A_HUD_CAPTION_BUF_INDEX);  // the 3-frame image cycle
    s32 next_index = (s16)(buffer_index + 1);
    mem_w16(A_HUD_CAPTION_BUF_INDEX, (u16)next_index);
    // the image word for this frame
    mem_w32(A_HUD_CAPTION_NODE_DL, mem_u32(A_HUD_CAPTION_BUFS + 4 * (s32)(s16)buffer_index));
    mem_w16(A_HUD_CAPTION_BUF_INDEX, (u16)(next_index - next_index / 3 * 3));
    s32 glyph = mem_s8(A_HUD_CAPTION_GLYPH);
    hud_image_build(A_HUD_CAPTION_NODE, A_HUD_CAPTION_GLYPHS + 8 * glyph, (f32)(480 - mem_s16(A_HUD_CAPTION_SLIDE)), (f32)mem_s16(A_HUD_CAPTION_Y));
}

}  // namespace vpw2
