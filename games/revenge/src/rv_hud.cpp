// rv_hud.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x8009075C: binds a node's texture with the offset pair at `xy` for one texture_load_bind call
// (main segment), then clears the offset again.
// No Mercy: node_set_xy (0x800DC818). The offset pair is at node +24 / +28 (No Mercy +32 / +36); the bind is
// a direct texture_load_bind(node, 0, 0) call.
void node_set_xy(u32 node, u32 xy) {
    mem_w32(node + 24, mem_u32(xy));
    mem_w32(node + 28, mem_u32(xy + 4));
    texture_load_bind(node, 0, 0);
    mem_w32(node + 24, 0);
    mem_w32(node + 28, 0);
}

// N64 0x80096018: hides the pin count number and its shadow, unless a count of 3 is up; then ends the
// count display (hud_count_reset) when it is showing kind 1 (the pin count).
// No Mercy: hud_count_hide (0x800E0158). Adds the hud_count_reset call when the display kind byte
// 0x800F99B4 is 1.
void hud_count_hide() {
    u32 disp = mem_u32(A_HUD_PIN_NODE_DISP);
    u32 disp_flags = mem_u32(disp);
    if (!(disp_flags & 0x80) && mem_s16(A_HUD_PIN_COUNT) < 3) {
        mem_w32(disp, disp_flags | 0x80);
        u32 shadow_disp = mem_u32(A_HUD_PIN_SHADOW_NODE_DISP);  // the pin count shadow node's display word (node 0x800E7ED8 +0x14)
        mem_w32(shadow_disp, mem_u32(shadow_disp) | 0x80);
    }
    if (mem_s8(A_HUD_CAPTION_KIND) == hud_caption::PinCount)  // the count display's kind (set by hud_count_show_n)
        hud_count_reset();
}

// N64 0x8009608C: shows pin count 1-3: its sound, the number (white, alpha 15) and its red shadow; then
// starts count display kind 1 (hud_count_show_n). Nothing at all once the result is shown.
// No Mercy: hud_count_show (0x800E01A4). hud_text takes its place, anchors, scales and colour as arguments
// (no style record); sprites are 44 bytes apart (No Mercy 52); and every path but the result-shown one ends
// with hud_count_show_n(1).
// - Count out of 1-3, or the same count already up: only hud_count_show_n(1).
// - A hidden number counts as no count up.
void hud_count_show(s16 count) {
    if (mem_s16(A_RESULT_SHOWN))
        return;
    if ((u16)(count - 1) < 3) {
        if (mem_u32(mem_u32(A_HUD_PIN_NODE_DISP)) & 0x80)
            mem_w16(A_HUD_PIN_COUNT, 0);
        if (mem_s16(A_HUD_PIN_COUNT) != count) {
            host_sfx(mem_s16(0x800E2D8E + 2 * count));  // s16 sound per count (index 1-3)
            mem_w16(A_HUD_PIN_COUNT, (u16)count);
            mem_w16(A_HUD_PIN_STEP, 0);
            // 0x800E7DF8: the pin count node; 0x800E7F8C: its sprites by count
            hud_text(A_HUD_PIN_NODE, A_HUD_PIN_SPRITES_BY_COUNT + 44 * count, 240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 15);
            // 0x800E7ED8: the shadow node; 0x800E8014: its sprites by count
            s16 shown = mem_s16(A_HUD_PIN_COUNT);
            hud_text(A_HUD_PIN_SHADOW_NODE, A_HUD_PIN_SHADOW_SPRITES_BY_COUNT + 44 * shown, 240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 255, 0, 0, 0);
        }
    }
    hud_count_show_n(hud_caption::PinCount);
}

// N64 0x8009678C: hides the count-out digits and their shadows, unless the count has reached its end (20
// when the byte at 0x8007F0D1 is 1, else 10); clears the count; then ends the count display
// (hud_count_reset) when it is showing kind 6 (the count-out).
// No Mercy: hud_countout_show (0x800E0F14).
// - The end test reads u8 0x8007F0D1 == 1 (No Mercy's A_COUNTOUT_OPTION == Twenty).
// - Digit nodes 0x800E80C8 / shadows 0x800E8280, 220 apart.
// - Adds the hud_count_reset call.
void hud_countout_show() {
    s32 end = 10;
    if (mem_u8(A_CO_TWENTY_FLAG) == 1)  // count-out rule option (No Mercy's A_COUNTOUT_OPTION, 1 = twenty)
        end = 20;
    if (mem_s16(A_CO_COUNT) < end) {
        for (u32 i = 0; i < 2; i++) {
            mem_w16(A_CO_DIGIT + 2 * i, 0xFFFF);
            u32 disp = mem_u32(A_CO_NODE_DISP + 220 * i);  // digit node i's display word (node 0x800E80C8 + 220 i, +0x14)
            u32 disp_flags = mem_u32(disp);
            if (!(disp_flags & 0x80)) {
                mem_w32(disp, disp_flags | 0x80);
                u32 shadow_disp = mem_u32(A_CO_SHADOW_NODE_DISP + 220 * i);  // shadow node i's display word (node 0x800E8280)
                mem_w32(shadow_disp, mem_u32(shadow_disp) | 0x80);
            }
        }
    }
    mem_w16(A_CO_COUNT, 0);
    if (mem_s8(A_HUD_CAPTION_KIND) == hud_caption::CountOut)  // the count display's kind (set by hud_count_show_n)
        hud_count_reset();
}

// N64 0x80096854: shows count-out 1-20: its sound, then one digit (in the ones place, x from table entry 2)
// under 10, or two; then starts count display kind 6 (hud_count_show_n). Nothing at all once the result is
// shown.
// No Mercy: hud_countout_number (0x800E0FB4).
// - hud_text takes the colour as arguments, so each shadow is drawn red (255, 0, 0, 0) and each number white
//   (255, 255, 255, 0): No Mercy's left-over red style is not here.
// - The x of a digit is the u16 table 0x800E2B1C indexed by the digit's place word (0x800E8B1C), passed through
//   f32 (cvt.s.w / trunc.w.s); the shadow's x is re-read through the place word.
// - Sprites are 44 bytes apart and 440 per place (No Mercy 52 / 520).
// - Out of 1-20 still calls hud_count_show_n(6).
// The steps:
// - The sound plays when the count changes (s16 table 0x800E2D96).
// - Tens and ones are kept as s8 on the stack.
// - Under 10: hides both digit 0 nodes, draws the ones digit at place 1 with x entry 2 when it changed,
//   and shows place 1.
// - Else, per place: redraws a changed digit, then shows the place.
void hud_countout_number(s16 n) {
    if (mem_s16(A_RESULT_SHOWN))
        return;
    if ((u16)(n - 1) < 20) {
        s32 number = n;
        if (mem_s16(A_CO_COUNT) != number)
            host_sfx(mem_s16(0x800E2D96 + 2 * number));  // s16 sound per count (index 1-20)
        mem_w16(A_CO_COUNT, (u16)n);
        mem_w16(A_CO_STEP, 0);
        s32 tens_full = number / 10;
        s8 digit[2];
        digit[0] = (s8)tens_full;
        digit[1] = (s8)(number - tens_full * 10);
        if (digit[0] > 0) {
            for (u32 i = 0; i < 2; i++) {
                s32 digit_value = digit[i];
                if (mem_s16(A_CO_DIGIT + 2 * i) != digit_value) {
                    u32 place = A_CO_XSEL + 2 * i;  // s16[2]: the x table entry of each place (No Mercy's A_CO_XSEL)
                    mem_w16(A_CO_DIGIT + 2 * i, (u16)digit_value);
                    mem_w16(place, (u16)i);
                    s32 shown = mem_s16(A_CO_DIGIT + 2 * i);
                    s16 x = (s16)(s32)(f32)(s32)mem_u16(A_CO_DIGIT_X + 2 * (s32)(s16)i);  // u16 x per place
                    // 0x800E80C8: digit nodes; 0x800E8438: their sprites by place and digit
                    hud_text(A_CO_NODES + 220 * i, A_CO_SPRITES + 440 * i + 44 * shown, x, 12,
                             0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 0);
                    shown = mem_s16(A_CO_DIGIT + 2 * i);
                    x = (s16)(s32)(f32)(s32)mem_u16(A_CO_DIGIT_X + 2 * mem_s16(place));
                    // 0x800E8280: shadow nodes; 0x800E87A8: their sprites by place and digit
                    hud_text(A_CO_SHADOW_NODES + 220 * i, A_CO_SHADOW_SPRITES + 440 * i + 44 * shown, x, 12,
                             0.5f, 0.0f, 1.0f, 1.0f, 255, 0, 0, 0);
                }
                u32 disp = mem_u32(A_CO_NODE_DISP + 220 * i);
                mem_w32(disp, mem_u32(disp) & ~0x80u);
                u32 shadow_disp = mem_u32(A_CO_SHADOW_NODE_DISP + 220 * i);
                mem_w32(shadow_disp, mem_u32(shadow_disp) & ~0x80u);
            }
        } else {
            u32 disp = mem_u32(A_CO_NODE_DISP);  // place 0 digit and shadow: hidden
            mem_w32(disp, mem_u32(disp) | 0x80);
            u32 shadow_disp = mem_u32(A_CO_SHADOW_NODE_DISP);
            mem_w32(shadow_disp, mem_u32(shadow_disp) | 0x80);
            s32 ones = digit[1];
            if (mem_s16(A_CO_DIGIT + 2) != ones) {
                mem_w16(A_CO_DIGIT + 2, (u16)ones);
                u16 x_raw = mem_u16(0x800E2B20);  // x table entry 2
                mem_w16(A_CO_XSEL_ONES, 2);           // place 1 uses x entry 2
                s16 x = (s16)(s32)(f32)(s32)x_raw;
                // place 1 digit node 0x800E81A4 (0x800E80C8 + 220), sprites 0x800E85F0 (0x800E8438 + 440)
                hud_text(A_CO_ONES_NODE, A_CO_ONES_SPRITES + 44 * ones, x, 12, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 0);
                s32 shown = mem_s16(A_CO_DIGIT + 2);
                x = (s16)(s32)(f32)(s32)mem_u16(A_CO_DIGIT_X + 2 * mem_s16(A_CO_XSEL_ONES));
                // place 1 shadow node 0x800E835C (0x800E8280 + 220), sprites 0x800E8960 (0x800E87A8 + 440)
                hud_text(A_CO_ONES_SHADOW_NODE, A_CO_ONES_SHADOW_SPRITES + 44 * shown, x, 12, 0.5f, 0.0f, 1.0f, 1.0f, 255, 0, 0, 0);
                u32 ones_disp = mem_u32(A_CO_ONES_NODE_DISP);
                mem_w32(ones_disp, mem_u32(ones_disp) & ~0x80u);
                u32 ones_shadow_disp = mem_u32(A_CO_ONES_SHADOW_NODE_DISP);
                mem_w32(ones_shadow_disp, mem_u32(ones_shadow_disp) & ~0x80u);
            }
        }
    }
    hud_count_show_n(hud_caption::CountOut);
}

// N64 0x80096CC0: the message for a fall by its cause bits, with the count display kind that goes with it;
// when the match is over (A_RESULT_CAUSE bit 0x100000) marks the result shown and hides the clock's five
// nodes.
// No Mercy: hud_result_message (0x800E12F8).
// - A different order and set of bits, and a direct kind per bit: 0x4000 -> 4, 0x800 -> 6 (no delay),
//   0x2000 -> 0, 0x1000 -> 1, 0x8000 -> 3, 0xD0000 -> 2, 0x20000 -> 5; each also starts a count display kind
//   (10, 10, 3, 5, 10, 7, 7).
// - Clears the s16 at 0x800E91D0.
// - No pin/draw rewrite and no survival message at match end; instead the clock nodes are hidden.
void hud_result_message(u32 cause) {
    if (mem_s16(A_RESULT_SHOWN))
        return;
    mem_w16(A_RESULT_MSG_DELAY, 30);
    mem_w16(A_RESULT_MSG_STEP, 0);  // s16 after A_RESULT_MSG_DELAY
    s32 caption_kind = -1;
    if (cause & result_cause::TimeUp) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::TimeUp);
        caption_kind = hud_caption::OtherFall;
    } else if (cause & result_cause::Draw) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::Draw);
        mem_w16(A_RESULT_MSG_DELAY, 0);
        caption_kind = hud_caption::OtherFall;
    } else if (cause & result_cause::Pinfall) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::PinFall);
        caption_kind = hud_caption::PinFall;
    } else if (cause & result_cause::Submission) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::Submit);
        caption_kind = hud_caption::SubmitFall;
    } else if (cause & result_cause::Tko) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::Tko);
        caption_kind = hud_caption::OtherFall;
    } else if (cause & 0xD0000) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::CountOut);
        caption_kind = hud_caption::CountOutFall;
    } else if (cause & result_cause::DoubleCountOut) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::DoubleCountOut);
        caption_kind = hud_caption::CountOutFall;
    }
    if ((s16)caption_kind >= 0)
        hud_count_show_n((s16)caption_kind);
    if (mem_u32(A_RESULT_CAUSE) & result_cause::MatchOver) {  // match over
        u32 clock_flags = mem_u32(mem_u32(A_HUD_CLOCK_NODE_DISP));  // read before the two stores, as the asm does
        mem_w16(A_RESULT_SHOWN, 1);
        mem_w16(A_PLAY_LOCK, 1);  // s16 set with A_RESULT_SHOWN (where No Mercy sets A_PLAY_LOCK)
        if (!(clock_flags & 0x80)) {
            for (u32 i = 0; i < 5; i++) {
                u32 disp = mem_u32(A_HUD_CLOCK_NODE_DISP + 220 * i);
                mem_w32(disp, mem_u32(disp) | 0x80);
            }
        }
    }
}

// N64 0x800A90FC: the opponent slot (s8 +0x353) of wrestler `slot`.
// No Mercy: wrestler_opponent_slot (0x800ED8F8). No difference found (the field is an s8 at +0x353 here).
s32 wrestler_opponent_slot(s16 slot) {
    if ((u32)slot >= 4)
        RV_UNDECOMPILED("wrestler_opponent_slot: slot out of range");  // the original does not check
    return g_wrestlers[slot].opponent;
}

// N64 0x800AD730: for the HUD: the strike combo hits left of wrestler `slot` (s16 table 0x800EB420) when it
// has header trait bit 0 (the 64-bit trait word at attrs +56, low word +60 bit 0) and is in state 0x4B
// (strike_combo), else -1.
// No Mercy: slots_in_state_c4 (0x800EE130). Not the same function: that one builds slot masks of wrestlers in
// states 0xC4 / 0xBD; the call-graph pairing is wrong.
s32 hud_combo_hits_left(s16 slot) {
    if ((u32)slot >= 4)
        RV_UNDECOMPILED("hud_combo_hits_left: slot out of range");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    // the high trait word (attrs +56) is read and masked with 0 too; it adds nothing
    if (!(mem_u32(w->attrs + 60) & 1))
        return -1;
    if (w->state != state::StrikeExchangeAttacker)  // 0x4B
        return -1;
    return mem_s16(A_COMBO_HITS_LEFT + 2 * slot);  // s16[4]: strike combo hits left per slot
}

// N64 0x80095CB0: draws the match clock (up to 60 minutes): five glyphs, hud_image_build for those changed.
// No Mercy: hud_clock_draw (0x800DFED0).
// - Revenge returns at once while the result is shown or the HUD is hidden.
// - It first runs a timed-event list (below).
// - On the frame the clock node is re-shown it calls hud_intro_banner_start at 0:00 (only then), where No Mercy
//   calls hud_message_refresh at 0:00 every frame.
// The steps:
// - Timed events: list set 0x8007F0D0 (u8), cursor 0x800E2D8C (s16). When the set's event byte at the cursor is
//   >= 0 and its minute and second bytes equal the clock, stores the event in 0x800E9448 (-1 when the s16 table
//   0x800E2B78 has a negative entry for it), clears 0x800E944A and advances the cursor.
// - Minutes over 60 show as 60:00.
// - When the clock node is hidden (disp bit 0x80): forgets the five drawn glyphs (0xFF) and shows all five nodes;
//   at 0:00 then calls hud_intro_banner_start.
// - Glyphs: minute tens, minute units, ':' (10), second tens, second units; each that changed is rebuilt at
//   x = u16 table 0x800E2B10[i], y = 208.
void hud_clock_draw(s16 seconds, s16 minutes) {
    if (mem_s16(A_RESULT_SHOWN) != 0)
        return;
    if ((u8)match_hud_hidden() != 0)  // the asm tests the low byte only
        return;
    // ? timed-event list keyed on the clock; what the events are is not known. 0x800E9448 / 0x800E944A sit just
    //   before the hud_intro_banner_start nodes (0x800E9450).
    u32 event_set = mem_u8(0x8007F0D0);
    s16 cursor = mem_s16(0x800E2D8C);
    s8 event = mem_s8(mem_u32(0x800E2B84 + event_set * 4) + (u32)(s32)cursor);
    if (event >= 0 && mem_s8(mem_u32(0x800E2BB4 + event_set * 4) + (u32)(s32)cursor) == minutes &&
        mem_s8(mem_u32(0x800E2BD4 + event_set * 4) + (u32)(s32)cursor) == seconds) {
        mem_w16(A_CLOCK_EVENT, (u16)event);
        mem_w16(A_CLOCK_EVENT_STEP, 0);
        s8 reloaded_event = mem_s8(mem_u32(0x800E2B84 + event_set * 4) + (u32)(s32)cursor);  // reloaded by the original
        if (mem_s16(A_CLOCK_EVENT_SOUNDS + (u32)((s32)reloaded_event * 2)) < 0)
            mem_w16(A_CLOCK_EVENT, 0xFFFF);
        mem_w16(0x800E2D8C, (u16)(cursor + 1));
    }
    s32 minute = minutes, second = seconds;
    if (minute >= 61) {
        minute = 60;
        second = 0;
    }
    if (mem_u32(mem_u32(A_HUD_CLOCK_NODE_DISP)) & 0x80) {
        for (u32 i = 0; i < 5; i++) {
            mem_w8(0x800E77B8 + i, 0xFF);  // drawn glyph cache
            u32 disp = mem_u32(A_HUD_CLOCK_NODE_DISP + 220 * i);
            mem_w32(disp, mem_u32(disp) & ~0x80u);
        }
        if ((u16)minute == 0 && (u16)second == 0)
            hud_intro_banner_start();
    }
    s8 glyph[5];
    glyph[0] = (s8)((s16)(minute % 100) / 10);
    glyph[1] = (s8)(minute % 10);
    glyph[2] = 10;  // ':'
    glyph[3] = (s8)((s16)(second % 100) / 10);
    glyph[4] = (s8)(second % 10);
    for (u32 i = 0; i < 5; i++) {
        if (mem_s8(0x800E77B8 + i) != glyph[i]) {
            mem_w8(0x800E77B8 + i, (u8)glyph[i]);
            // nodes 0x800E7950 (stride 220), glyph images 0x800E7DA0 (8 bytes each)
            hud_image_build(A_HUD_CLOCK_NODES + 220 * i, A_DIGIT_GLYPHS + (u32)((s32)glyph[i] * 8),
                            (f32)(s32)mem_u16(0x800E2B10 + 2 * i), 208.0f);
        }
    }
}

// N64 0x800B83CC: whether wrestler `slot`'s health reads low (1) or not (0), for camera_update.
// No Mercy: wrestler_health_low (0x801161E8). The hold test is state 0x3D (61), not 0x49; the value tested is the
// signed byte at +0x34C indexed by the opponent's move_params[0xA] (an s8), compared with 10 as an integer, instead
// of the region f32 indexed by the MoveRecord's hit_kind compared as a double. The other branch is the same
// (wrestler_health_eff below 25).
s32 wrestler_health_low(s16 slot) {
    if ((u32)slot >= 4) RV_UNDECOMPILED("wrestler_health_low: slot out of range");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    if (w->state == state::GroundHoldDefender) {  // 0x3D
        s8 opponent_slot = w->opponent;
        if ((u32)opponent_slot >= 4) RV_UNDECOMPILED("wrestler_health_low: opponent slot out of range");  // the original does not check
        s8 region = (s8)g_wrestlers[opponent_slot].move_params[0xA];  // lb +0x396: the region the opponent's move works on
        // ? The original reads the byte at w + 0x34C + region with no check; the condition bytes are +0x34C..+0x350.
        if ((u32)region >= 5) RV_UNDECOMPILED("wrestler_health_low: region index out of range");
        return w->region[(s32)region] < 10 ? 1 : 0;
    }
    return (s16)wrestler_health_eff(w) < 25 ? 1 : 0;
}

// N64 0x800BFB20: the spirit meter for hud_panels_draw: the s16 at `value` and the s16 at `timer` (N64 addresses).
// No Mercy: hud_spirit_value (0x8011D328). Same shape.
// - The bits are flags_lo 0x80000 / 0x20000 and flags_hi 0x400 (No Mercy flags_ee 0x04 / 0x01 / 0x10).
// - The SPECIAL timer comes from wrestler_spirit_tick op 4 (a per-slot table) instead of a record field.
// The steps:
// - SPECIAL (flags_lo 0x80000): 100, and the timer spirit_update(w, 0, 4) returns.
// - Otherwise: spirit, shown as 99 at 100 or more, and as 1 at 0 or below unless flags_lo 0x20000 is set; the
//   timer 0.
// - Returns whether flags_hi 0x400 is set.
u8 hud_spirit_value(s8 slot, u32 value, u32 timer) {
    if ((u32)slot >= 4) RV_UNDECOMPILED("hud_spirit_value: slot out of range");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    if (w->flags_lo & flags_lo::FinisherMode) {  // (flags_hi & 0) || (flags_lo & 0x80000)
        mem_w16(value, 100);
        mem_w16(timer, (u16)spirit_update(w, nullptr, 4));
    } else {
        u16 spirit_bits = (u16)w->spirit;  // lhu
        mem_w16(value, spirit_bits);
        s16 spirit = (s16)spirit_bits;
        if (spirit >= 100) {
            mem_w16(value, 99);
            mem_w16(timer, 0);
        } else if (spirit > 0) {
            mem_w16(timer, 0);
        } else if (w->flags_lo & flags_lo::SpiritEmpty) {  // (flags_hi & 0) || (flags_lo & 0x20000)
            mem_w16(timer, 0);
        } else {
            mem_w16(value, 1);
            mem_w16(timer, 0);
        }
    }
    return (w->flags_hi & flags_hi::DamageExchanged) ? 1 : 0;  // (flags_hi & 0x400) || (flags_lo & 0)
}

}  // namespace revenge
