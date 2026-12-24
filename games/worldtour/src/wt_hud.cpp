// wt_hud.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_hud.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x80092AA0: binds an already loaded texture to a sprite record: the (image, palette) pointer pair at `xy` is
// put in it for one texture_load_bind call, then cleared again.
// Revenge: sprite_pair_bind (0x8009075C). No difference found.
void sprite_pair_bind(u32 sprite, u32 pair) {
    mem_w32(sprite + 24, mem_u32(pair));
    mem_w32(sprite + 28, mem_u32(pair + 4));
    texture_load_bind(sprite, 0, 0);
    mem_w32(sprite + 24, 0);
    mem_w32(sprite + 28, 0);
}

// N64 0x800974C8: hides the pin count number and its shadow unless a count of 3 is up, then calls the empty
// hud_cue_stub; does nothing at all when the number is already hidden.
// Revenge: hud_count_hide (0x80096018). An already hidden number returns at once (no cue call); otherwise
// hud_cue_stub() is called unconditionally (Revenge: hud_count_reset only when the display kind byte is 1).
void hud_count_hide() {
    // the pin count node's display word pointer (node 0x800EC358 +0x14; Revenge A_HUD_PIN_NODE_DISP)
    u32 disp = mem_u32(A_HUD_PIN_NODE_DISP);
    u32 disp_flags = mem_u32(disp);
    if (disp_flags & node_display::Hidden)  // already hidden
        return;
    if (mem_s16(A_HUD_PIN_COUNT) < 3) {  // the pin count shown (Revenge A_HUD_PIN_COUNT)
        mem_w32(disp, disp_flags | node_display::Hidden);
        u32 shadow_disp = mem_u32(0x800EC44C);  // the shadow node's display word pointer (node 0x800EC438 +0x14)
        mem_w32(shadow_disp, mem_u32(shadow_disp) | node_display::Hidden);
    }
    hud_cue_stub();
}

// N64 0x80097530: shows pin count 1-3: its sound (72 + count), the number (white, alpha 15) and its red
// shadow, and unhides both; then the empty hud_count_show_n(1). Nothing at all once the result is shown.
// Revenge: hud_count_show (0x8009608C).
// - The sound is 72 + count directly (Revenge: an s16 table).
// - Sprites are 40 bytes apart, indexed from count 1 (base - 40).
// - The number and its shadow are unhidden here (clear 0x80 in both display words).
// - The closing hud_count_show_n(1) does nothing here (Revenge: starts count display kind 1).
// - Count out of 1-3, or the same count already up: only hud_count_show_n(1). A hidden number counts as no
//   count up.
void hud_count_show(s16 count) {
    if (mem_s16(A_RESULT_SHOWN))  // the result is shown (Revenge A_RESULT_SHOWN)
        return;
    if (count > 0 && count < 4) {
        if (mem_u32(mem_u32(A_HUD_PIN_NODE_DISP)) & node_display::Hidden)  // number node hidden
            mem_w16(A_HUD_PIN_COUNT, 0);  // the pin count shown
        if (mem_s16(A_HUD_PIN_COUNT) != count) {
            host_sfx((s16)(count + 72));
            mem_w16(A_HUD_PIN_COUNT, (u16)count);
            mem_w16(A_HUD_PIN_STEP, 0);  // the count display's step (Revenge A_HUD_PIN_STEP)
            s16 shown = mem_s16(A_HUD_PIN_COUNT);
            // 0x800EC358: the pin count node; 0x800EC518: its 40-byte sprites by count (from 1)
            hud_text(A_HUD_PIN_NODE, A_HUD_PIN_SPRITES + shown * 40 - 40, 240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 15);
            shown = mem_s16(A_HUD_PIN_COUNT);
            // 0x800EC438: the shadow node; 0x800EC590: its sprites by count (from 1)
            hud_text(A_HUD_PIN_SHADOW_NODE, A_HUD_PIN_SHADOW_SPRITES + shown * 40 - 40, 240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 255, 0, 0, 0);
            u32 disp = mem_u32(A_HUD_PIN_NODE_DISP);  // number node: shown
            mem_w32(disp, mem_u32(disp) & ~(u32)node_display::Hidden);
            u32 shadow_disp = mem_u32(A_HUD_PIN_SHADOW_NODE + 20);  // shadow node 0x800EC44C: shown
            mem_w32(shadow_disp, mem_u32(shadow_disp) & ~(u32)node_display::Hidden);
        }
    }
    hud_count_show_n(1);
}

// N64 0x80097CB0: shows count-out number 1-20: its sound (48 + n) when the count changes, then one digit (in
// the ones place, x from table entry 2) under 10, or two; then the empty hud_count_show_n(6). Nothing at all
// once the result is shown.
// Revenge: hud_countout_number (0x80096854).
// - The sound is 48 + n directly (Revenge: an s16 table).
// - The step word 0x800ECFC0 is cleared inside the place loop (each place) and in the under-10 path, not
//   once after storing the count.
// - In the two-digit loop each place is redrawn only when the stored ONES digit (0x800ECFCA) differs from the
//   new ones digit, for both places (Revenge compares each place's own stored digit): a tens change with the
//   same ones digit (never happens counting up one at a time) would not redraw.
// - Sprites are 40 bytes apart and 400 per place (Revenge 44 / 440); nodes 220 apart as in Revenge.
// - The closing hud_count_show_n(6), on every path but the result-shown one, does nothing here (Revenge: starts
//   count display kind 6).
// The steps:
// - Tens and ones are kept as s8 on the stack.
// - Under 10: hides both place 0 nodes, then, when the ones digit changed, draws it at place 1 with x entry 2
//   and shows place 1.
// - Else, per place: redraws (see above), then shows the place.
void hud_countout_number(s16 n) {
    if (mem_s16(A_RESULT_SHOWN))  // the result is shown (Revenge A_RESULT_SHOWN)
        return;
    if (n > 0 && n < 21) {
        if (n != mem_s16(A_CO_COUNT))  // the count-out number shown (Revenge A_CO_COUNT)
            host_sfx((s16)(n + 48));
        s8 digit[2];
        digit[0] = (s8)WT_DIV(n, 10);
        s8 ones = (s8)WT_REM(n, 10);
        mem_w16(A_CO_COUNT, (u16)n);
        if (digit[0] > 0) {
            digit[1] = ones;
            for (s32 i = 0; i < 2; i++) {
                mem_w16(A_CO_STEP, 0);  // the count display's step (Revenge A_CO_STEP)
                // ? compares the ones place's stored digit with the ones digit for both places (asm: lh 2(s6))
                if (mem_s16(A_CO_DIGIT + 2) != digit[1]) {
                    // s16[2]: the digit shown per place (Revenge A_CO_DIGIT)
                    mem_w16(A_CO_DIGIT + 2 * i, (u16)(s16)digit[i]);
                    s16 shown = mem_s16(A_CO_DIGIT + 2 * i);
                    mem_w16(A_CO_XSEL + 2 * i, (u16)i);  // s16[2]: the x table entry of each place (Revenge A_CO_XSEL)
                    // u16 x per entry (table 0x800E6514), converted as unsigned through f32
                    s16 x = (s16)(s32)(f32)(u32)mem_u16(A_CO_DIGIT_X + 2 * mem_s16(A_CO_XSEL + 2 * i));
                    // 0x800EC610: digit nodes (220 apart); 0x800EC980: their sprites (400 per place, 40 per digit)
                    hud_text(A_CO_NODES + 220 * i, A_CO_SPRITES + 400 * i + shown * 40, x, 12,
                             0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 0);
                    shown = mem_s16(A_CO_DIGIT + 2 * i);
                    x = (s16)(s32)(f32)(u32)mem_u16(A_CO_DIGIT_X + 2 * mem_s16(A_CO_XSEL + 2 * i));
                    // 0x800EC7C8: shadow nodes; 0x800ECCA0: their sprites
                    hud_text(A_CO_SHADOW_NODES + 220 * i, A_CO_SHADOW_SPRITES + 400 * i + shown * 40, x, 12,
                             0.5f, 0.0f, 1.0f, 1.0f, 255, 0, 0, 0);
                }
                u32 disp = mem_u32(A_CO_NODES + 220 * i + 20);  // digit node display word: shown
                mem_w32(disp, mem_u32(disp) & ~(u32)node_display::Hidden);
                u32 shadow_disp = mem_u32(A_CO_SHADOW_NODES + 220 * i + 20);  // shadow node display word: shown
                mem_w32(shadow_disp, mem_u32(shadow_disp) & ~(u32)node_display::Hidden);
            }
        } else {
            digit[1] = ones;
            u32 disp = mem_u32(0x800EC624);  // place 0 digit node (0x800EC610 +0x14): hidden
            mem_w32(disp, mem_u32(disp) | node_display::Hidden);
            u32 shadow_disp = mem_u32(0x800EC7DC);  // place 0 shadow node (0x800EC7C8 +0x14): hidden
            mem_w32(shadow_disp, mem_u32(shadow_disp) | node_display::Hidden);
            mem_w16(A_CO_STEP, 0);  // the count display's step
            if (mem_s16(A_CO_DIGIT_ONES) != digit[1]) {  // the ones place's digit shown
                mem_w16(A_CO_DIGIT_ONES, (u16)(s16)digit[1]);
                mem_w16(A_CO_XSEL_ONES, 2);  // place 1 uses x entry 2
                s16 shown = mem_s16(A_CO_DIGIT_ONES);
                s16 x = (s16)(s32)(f32)(u32)mem_u16(0x800E6518);  // x table entry 2
                // place 1 digit node 0x800EC6EC (0x800EC610 + 220), sprites 0x800EC980 + 400
                hud_text(A_CO_ONES_NODE, A_CO_SPRITES + shown * 40 + 400, x, 12, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 0);
                shown = mem_s16(A_CO_DIGIT_ONES);
                x = (s16)(s32)(f32)(u32)mem_u16(A_CO_DIGIT_X + 2 * mem_s16(A_CO_XSEL_ONES));
                // place 1 shadow node 0x800EC8A4 (0x800EC7C8 + 220), sprites 0x800ECCA0 + 400
                hud_text(A_CO_ONES_SHADOW_NODE, A_CO_SHADOW_SPRITES + shown * 40 + 400, x, 12, 0.5f, 0.0f, 1.0f, 1.0f, 255, 0, 0, 0);
                u32 ones_disp = mem_u32(A_CO_ONES_NODE_DISP);  // place 1 digit node display word: shown
                mem_w32(ones_disp, mem_u32(ones_disp) & ~(u32)node_display::Hidden);
                u32 ones_shadow_disp = mem_u32(0x800EC8B8);  // place 1 shadow node display word: shown
                mem_w32(ones_shadow_disp, mem_u32(ones_shadow_disp) & ~(u32)node_display::Hidden);
            }
        }
    }
    hud_count_show_n(6);
}

// N64 0x800A0C9C: the spirit meter values for a slot: the s16 at `value` and the s16 at `timer` (N64
// addresses). While SPECIAL: 100 and the SPECIAL timer; otherwise spirit (shown as 99 at 100 or more) and 0.
// Returns whether flags_hi 0x100 is set.
// Revenge: hud_spirit_value (0x800BFB20).
// - SPECIAL is flags_lo 0x1000 (Revenge flags_lo 0x80000); the returned bit is flags_hi 0x100 (Revenge 0x400).
// - Spirit at 0 or below is shown as it is: no "1 unless spirit empty" case.
// - Spirit is read with lh (Revenge lhu).
s32 hud_spirit_value(s8 slot, u32 value, u32 timer) {
    if ((u32)slot >= 4) WT_UNDECOMPILED("hud_spirit_value: slot out of range");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    if (w->flags_lo & flags_lo::Special) {  // SPECIAL; asm: (flags_hi & 0) || (flags_lo & 0x1000)
        mem_w16(value, 100);
        mem_w16(timer, (u16)spirit_update(w, 4));  // op 4: the SPECIAL timer
    } else {
        if (w->spirit >= 100)
            mem_w16(value, 99);
        else
            mem_w16(value, (u16)w->spirit);
        mem_w16(timer, 0);
    }
    // asm: (flags_hi & 0x100) || (flags_lo & 0); Revenge's DamageExchanged bit is 0x400
    if (w->flags_hi & flags_hi::DamageExchanged)
        return 1;
    return 0;
}

// N64 0x80097BF4: clears the count-out digits: unless the ones digit's node is already hidden, sets both digit
// values to -1 and hides both digit nodes and their shadows when the count (s16 0x800ECFC2) has not reached its end
// (20 when u8 0x80061FE6 is 1, else 10); then calls hud_cue_stub.
// Revenge: hud_countout_hide (0x8009678C). What differs:
// - The whole function is skipped while digit node 1 (0x800EC6EC) is hidden; there is no per-node hidden test,
//   each digit node and its shadow are hidden unconditionally.
// - The count is not cleared.
// - hud_cue_stub is called unconditionally instead of hud_count_reset for the count-out caption.
// - Digit nodes 0x800EC610 / shadows 0x800EC7C8, 220 apart; digit values s16[2] at 0x800ECFC8.
void hud_countout_hide() {
    if (mem_u32(mem_u32(A_CO_ONES_NODE_DISP)) & node_display::Hidden)  // digit node 1 (0x800EC6EC) display word: hidden
        return;
    s32 end = 10;
    if (mem_u8(A_CO_TWENTY_FLAG) == 1)  // count-out option: 1 = the 20 count
        end = 20;
    if (mem_s16(A_CO_COUNT) < end) {  // the count-out number shown
        for (u32 i = 0; i < 2; i++) {
            u32 disp = mem_u32(A_CO_NODES + 220 * i + 20);  // digit node i's display record
            mem_w16(A_CO_DIGIT + 2 * i, 0xFFFF);              // digit value i = -1
            mem_w32(disp, mem_u32(disp) | node_display::Hidden);
            u32 shadow_disp = mem_u32(A_CO_SHADOW_NODES + 220 * i + 20);  // shadow node i's display record
            mem_w32(shadow_disp, mem_u32(shadow_disp) | node_display::Hidden);
        }
    }
    hud_cue_stub();
}

// N64 0x80098194: picks the result banner for a fall by its cause bits (s16 0x800ED628: 0 pinfall, 1 submission,
// 2 count-out, 3 TKO, 4 time limit, 5 double count-out, 6 draw) when none is set yet, with a cue for hud_count_show_n;
// when the match is over (g_match_result bit 0x100000) sets two flags and hides the five clock nodes.
// Revenge: hud_result_message (0x80096CC0). What differs:
// - No early return on a "result shown" flag: the banner is picked only while its kind is negative, and the
//   match-over part runs either way.
// - Bits, in order: 0x2000 -> 0, 0x1000 -> 1, 0x10000 -> 2, 0x8000 -> 3, 0x4000 -> 4, 0xE0000 -> 5, 0x800 -> 6
//   (and delay 0); cues 3, 5, 7, 11, 11, 7, 11 go to hud_count_show_n, which is empty here (Revenge
//   passes 10, not 11, for the TKO, time limit and draw).
// - The match-over test reads g_match_result, not the argument.
// - The clock nodes are 0x800EBEB0 + 220 i; the hidden test is node 0's only, after the two flags are set.
void hud_result_message(u32 cause) {
    if (mem_s16(A_RESULT_MSG_KIND) < 0) {  // banner kind not set yet
        s16 cue = 0;  // ? the original leaves this stack halfword unset when no bit matches and passes it anyway
                      // (hud_count_show_n ignores it)
        mem_w16(A_RESULT_MSG_DELAY, 30);  // banner delay
        mem_w16(A_RESULT_MSG_STEP, 0);   // banner step
        if (cause & result_cause::Pinfall) {
            mem_w16(A_RESULT_MSG_KIND, result_msg::PinFall);  // pinfall
            cue = 3;
        } else if (cause & result_cause::Submission) {
            mem_w16(A_RESULT_MSG_KIND, result_msg::Submit);  // submission
            cue = 5;
        } else if (cause & result_cause::CountOut) {
            mem_w16(A_RESULT_MSG_KIND, result_msg::CountOut);  // count-out
            cue = 7;
        } else if (cause & result_cause::Tko) {
            mem_w16(A_RESULT_MSG_KIND, result_msg::Tko);  // TKO
            cue = 11;
        } else if (cause & result_cause::TimeUp) {
            mem_w16(A_RESULT_MSG_KIND, result_msg::TimeUp);  // time limit
            cue = 11;
        } else if (cause & 0xE0000) {
            mem_w16(A_RESULT_MSG_KIND, result_msg::DoubleCountOut);  // double count-out
            cue = 7;
        } else if (cause & result_cause::Draw) {
            mem_w16(A_RESULT_MSG_KIND, result_msg::Draw);  // draw
            mem_w16(A_RESULT_MSG_DELAY, 0);  // no delay
            cue = 11;
        }
        hud_count_show_n(cue);
    }
    if (mem_u32(A_MATCH_RESULT) & result_cause::MatchOver) {  // match over
        mem_w16(A_RESULT_SHOWN, 1);
        mem_w16(A_PLAY_LOCK, 1);
        if (mem_u32(mem_u32(A_HUD_CLOCK_NODES + 20)) & node_display::Hidden)  // clock node 0 hidden
            return;
        for (u32 i = 0; i < 5; i++) {
            u32 disp = mem_u32(A_HUD_CLOCK_NODES + 220 * i + 20);  // clock node i's display record
            mem_w32(disp, mem_u32(disp) | node_display::Hidden);
        }
    }
}

// N64 0x800970FC: draws the match clock (up to 60 minutes) as five glyphs, rebuilding those that changed, and runs
// the clock's timed-event list. Nothing while the result is shown (s16 0x800EFE84).
// Revenge: hud_clock_draw (0x80095CB0) (a missed pairing). No match_hud_hidden test; a re-shown clock calls
// hud_intro_banner_start (Revenge's hud_intro_banner_start) every time, not only at 0:00.
// - Timed events: list set u8 0x80061FE0, cursor s16 0x800E6668; per set, u32 pointers to the event bytes
//   (0x800E6588), the minute bytes (0x800E65B8) and the second bytes (0x800E65E8). When the event at the cursor is
//   >= 0 and its minute and second equal the clock: the event into s16 0x800EDA20 (-1 when the s16 sound table
//   0x800E655C has a negative entry for it), its step 0x800EDA22 cleared, and the cursor advanced.
// - Minutes over 60 show as 60:00.
// - When the first glyph node (0x800EBEB0) is hidden: forgets the five drawn glyphs (0x800EFE90, -1), shows the
//   five nodes and calls hud_intro_banner_start.
// - Glyphs: minute tens, minute units, ':' (10), second tens, second units; each that changed is rebuilt
//   (hud_image_build, images 0x800EC300, 8 bytes each) at x = u16 table 0x800E6508[i], y = 208.
void hud_clock_draw(s16 seconds, s16 minutes) {
    if (mem_s16(A_RESULT_SHOWN) != 0)  // the result is shown
        return;
    s32 minute = minutes;
    s32 second = seconds;
    u32 event_set = mem_u8(0x80061FE0);
    s16 cursor = mem_s16(0x800E6668);
    u32 event_at = mem_u32(0x800E6588 + 4 * event_set) + (u32)(s32)cursor;
    s8 event = mem_s8(event_at);
    if (event >= 0 && mem_s8(mem_u32(0x800E65B8 + 4 * event_set) + (u32)(s32)cursor) == minute &&
        mem_s8(mem_u32(0x800E65E8 + 4 * event_set) + (u32)(s32)cursor) == second) {
        mem_w16(A_CLOCK_EVENT, (u16)(s16)event);  // the timed pop-up showing
        mem_w16(A_CLOCK_EVENT_STEP, 0);                // its step
        s8 reloaded = mem_s8(event_at);        // reloaded by the original
        if (mem_s16(A_CLOCK_EVENT_SOUNDS + 2 * (s32)reloaded) < 0)  // its sound
            mem_w16(A_CLOCK_EVENT, 0xFFFF);
        mem_w16(0x800E6668, (u16)(s16)(cursor + 1));
    }
    if (minute >= 61) {
        minute = 60;
        second = 0;
    }
    // 0x800EBEB0: the five glyph nodes, 220 bytes apart (+0x14: the display word pointer); 0x800EFE90: s8[5], the
    // glyphs drawn
    if (mem_u32(mem_u32(A_HUD_CLOCK_NODES + 20)) & node_display::Hidden) {
        for (u32 i = 0; i < 5; i++) {  // unrolled in the original
            mem_w8(0x800EFE90 + i, 0xFF);
            u32 display = mem_u32(A_HUD_CLOCK_NODES + 220 * i + 20);
            mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
        }
        hud_intro_banner_start();
    }
    s8 glyph[5];
    glyph[0] = (s8)WT_DIV(WT_REM(minute, 100), 10);
    glyph[1] = (s8)WT_REM(minute, 10);
    glyph[2] = 10;  // ':'
    glyph[3] = (s8)WT_DIV(WT_REM(second, 100), 10);
    glyph[4] = (s8)WT_REM(second, 10);
    for (u32 i = 0; i < 5; i++) {
        if (mem_s8(0x800EFE90 + i) != glyph[i]) {
            mem_w8(0x800EFE90 + i, (u8)glyph[i]);
            hud_image_build(A_HUD_CLOCK_NODES + 220 * i, A_DIGIT_GLYPHS + (u32)((s32)mem_s8(0x800EFE90 + i) * 8),
                            (f32)(s32)mem_u16(0x800E6508 + 2 * i), 208.0f);
        }
    }
}

// N64 0x80098360: starts HUD message `kind` (0 rope break, 1 near fall; 2 and up do nothing).
// Revenge: hud_message_show (0x80096E34). Sprite records 40 bytes apart (44 in Revenge), both sprite indexes
// re-read the kept kind, and the node and its shadow are shown (hidden bit cleared) after drawing.
// - Keeps the kind (0x800ED230).
// - When the message node 0x800ECFD0 is hidden: clears its step (0x800ED232) and draws it (sprites 0x800ED190)
//   at (240, 10), anchors 0.5 / 0, scale 1, white at alpha 15, and its shadow 0x800ED0B0 (sprites 0x800ED1E0)
//   in (0, 87, 255) at alpha 0; then shows both.
void hud_message_show(s16 kind) {
    if (kind >= 2)
        return;
    mem_w16(A_HUD_MSG_KIND, (u16)kind);  // the message kind (Revenge's A_HUD_MSG_KIND)
    // 0x800ECFE4: node 0x800ECFD0 +0x14, its display word pointer
    if (!(mem_u32(mem_u32(A_HUD_MSG_NODE_DISP)) & node_display::Hidden))
        return;
    mem_w16(A_HUD_MSG_STEP, 0);  // the message step
    hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255,
             15);
    hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 0, 87, 255, 0);
    u32 display = mem_u32(A_HUD_MSG_NODE_DISP);
    mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
    u32 shadow_display = mem_u32(A_HUD_MSG_SHADOW_NODE_DISP);  // shadow 0x800ED0B0 +0x14
    mem_w32(shadow_display, mem_u32(shadow_display) & ~(u32)node_display::Hidden);
}

// N64 0x800984C4: one frame of the HUD message banner (started by hud_message_show).
// Revenge: hud_count_message_tick (0x80096FE8), its banner half. What differs:
// - The step is not tested for -1 and the nodes are not shown here (a hidden node stops it); no match_hud_hidden
//   test.
// - Scale 1.5 x 1.5 (2.0 x 1.5); sprites 40 bytes apart (44).
// - Steps 15-23 tint the shadow opaque instead of fading it (see below).
// Draws the message node 0x800ECFD0 (sprites 0x800ED190) and its shadow 0x800ED0B0 (sprites 0x800ED1E0), 40-byte
// sprites by the kind s16 0x800ED230, y 130, anchors (0.5, -0.2), scale 1.5 x 1.5, by the step s16 0x800ED232.
// - Nothing while the message node is hidden; otherwise the step counts up.
// - Steps 0-11: slide the node in alone.
// - Steps 12-14: fade the shadow in (white, alpha 60 step - 625).
// - Steps 15-23: tint the shadow (705 - 30 step, 555 - 20 step, 255) opaque.
// - Steps 24-41: the shadow (0, 87, 255) opaque.
// - Steps 42-62: the shadow fades out by step 50 (alpha 1515 - 30 step, 0 from 51) and is drawn before the node,
//   which fades at 759 - 12 step.
// - From 63: both are hidden.
void hud_message_banner_tick() {
    u32 display = mem_u32(A_HUD_MSG_NODE_DISP);  // node 0x800ECFD0 +0x14: its display word pointer
    u32 display_flags = mem_u32(display);
    if (display_flags & node_display::Hidden)  // no message up
        return;
    s16 step = mem_s16(A_HUD_MSG_STEP);
    // 0x800E69CC .. 0x800E69F0: f32 -0.2 (0xBE4CCCCD), one copy per call
    if (step < 12) {
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), (s16)(540 - 25 * step), 130, 0.5f, -0.2f,
                 1.5f, 1.5f, 255, 255, 255, 255);
    } else if (step < 15) {
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255,
                 255, 255);
        s32 step_now = mem_s16(A_HUD_MSG_STEP);
        hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255,
                 255, (u8)(step_now * 60 - 625));
    } else if (step < 24) {
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255,
                 255, 255);
        s32 step_now = mem_s16(A_HUD_MSG_STEP);
        hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f,
                 (u8)(705 - step_now * 30), (u8)(555 - step_now * 20), 255, 255);
    } else if (step < 42) {
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255,
                 255, 255);
        hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 0, 87, 255,
                 255);
    } else if (step < 63) {
        if (step < 51)
            hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 0, 87,
                     255, (u8)(1515 - step * 30));
        else
            hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 0, 87,
                     255, 0);
        s32 step_now = mem_s16(A_HUD_MSG_STEP);
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255,
                 255, (u8)(759 - step_now * 12));
    } else {
        mem_w32(display, display_flags | node_display::Hidden);  // over: both hidden
        u32 shadow_display = mem_u32(A_HUD_MSG_SHADOW_NODE_DISP);  // shadow 0x800ED0B0 +0x14
        mem_w32(shadow_display, mem_u32(shadow_display) | node_display::Hidden);
    }
    mem_w16(A_HUD_MSG_STEP, (u16)(mem_s16(A_HUD_MSG_STEP) + 1));
}

// N64 0x80098ACC: does nothing with its cue number (fall result 3 / 5 / 7 / 11, rope break 8, near fall 2, pin count
// 1, count-out 6, hold 4 ...).
// Revenge: hud_count_show_n (0x8009786C) (a missed pairing, by the cue numbers: Revenge's count display
// kinds, but 11 for its 10). Empty here: World Tour has no count display caption.
void hud_count_show_n(s32 cue) {
    (void)cue;
}

// N64 0x80098AD4: the rope break: hud_count_show_n(8), HUD message 0 and sound 70.
// Revenge: hud_rope_break_message (0x8009791C) (a missed pairing). The count display (kind 8) is the empty
// hud_count_show_n here; the sound is 70 (78 in Revenge).
void hud_rope_break_message() {
    hud_count_show_n(8);
    hud_message_show(hud_msg::RopeBreak);
    host_sfx(70);  // sfx_play
}

// N64 0x80098B04: the near fall: hud_count_show_n(2), HUD message 1 and sound 76.
// Revenge: hud_near_fall_message (0x800979CC) (a missed pairing). The count display (kind 2) is the empty
// hud_count_show_n here, and sound 76 is added (Revenge plays none).
void hud_near_fall_message() {
    hud_count_show_n(2);
    hud_message_show(hud_msg::NearFall);
    host_sfx(76);  // sfx_play
}

// N64 0x80098B34: hud_count_show_n(1). No callers found.
// Revenge: hud_count_show_1 (0x80097A74) (a missed pairing): the pin count's count display, empty here.
void hud_count_show_1() {
    hud_count_show_n(1);
}

// N64 0x80098B54: hud_count_show_n(6). No callers found.
// Revenge: hud_count_show_6 (0x80097B14) (a missed pairing): the count-out's count display, empty here.
void hud_count_show_6() {
    hud_count_show_n(6);
}

// N64 0x800A7C38: returns the opponent index (Wrestler.opponent, +0x343, s8) of wrestler slot `slot`.
// The slot arrives as an s16 (sll/sra 16); the result is the sign-extended byte.
// Revenge: wrestler_opponent_slot (0x800A90FC).
s32 wrestler_opponent_slot(s16 slot) {
    // the original does not check the slot
    if ((u32)slot >= 4) WT_UNDECOMPILED("wrestler_opponent_slot: wrestler slot out of range");
    return g_wrestlers[slot].opponent;
}

// N64 0x80098B74: does nothing (called where Revenge turns the HUD count display off).
// Revenge: hud_count_reset (0x80097BB4). Empty here: Revenge clears the count display kind and sets its timer.
void hud_cue_stub() {
}

// N64 0x800992F0: builds the name plates of the 4 slots.
// - No page shown (s16 0x800F0130 = -1).
// - Each slot's page at 0x800F00A0 + 36 x slot holds three 12-byte text records (+0 s16 -1 hidden, +2 s16 1,
//   +4 / +6 x / y from the s16 tables 0x800E6698 / 0x800E66A0, +8 text).
// - A filled slot (g_roster_slots > 0) gets its name text in the third record (roster_name_text(roster, costume
//   0x80061838[slot]) loaded with text_create kind 264) and no text in the first two.
// - An empty slot gets no text in any.
void hud_names_init() {
    mem_w16(A_BANNER_NAME, (u16)banner_name::None);  // the page shown: none
    for (s32 slot = 0; slot < 4; slot++) {
        u32 page = A_BANNER_PAGES + 36 * slot;
        for (s32 i = 0; i < 3; i++) {
            u32 rec = page + 12 * i;
            s16 x = mem_s16(0x800E6698 + 2 * i);  // s16[3] line x
            s16 y = mem_s16(0x800E66A0 + 2 * i);  // s16[3] line y
            mem_w16(rec + 0, (u16)text_palette::Hidden);
            mem_w16(rec + 2, 1);
            mem_w16(rec + 4, (u16)x);
            mem_w16(rec + 6, (u16)y);
        }
        s32 roster = mem_s32(A_ROSTER_SLOTS + 4 * slot);
        if (roster > 0) {
            mem_w32(page + 8, 0);
            mem_w32(page + 20, 0);
            // u32[4] at 0x80061838: the costume per slot
            u32 name = roster_name_text(roster, mem_u32(A_SLOT_BANK_IN + 4 * slot));
            mem_w32(page + 32, text_create(name, 264));
        } else {
            for (s32 i = 0; i < 3; i++)
                mem_w32(page + 12 * i + 8, 0);
        }
    }
}

// N64 0x8009943C: releases the text of every name plate record (4 pages of 3 records at 0x800F00A0, text at
// +8) that has one. The pointers are not cleared.
void hud_names_free() {
    for (u32 page = A_BANNER_PAGES; page != A_BANNER_NAME; page += 36) {
        for (s32 i = 0; i < 3; i++) {
            u32 text = mem_u32(page + 12 * i + 8);
            if (text != 0)
                text_release(text);
        }
    }
}

// N64 0x800996CC: shows name plate page `page` (s16 0x800F0130): when it changes, the old page's three records
// are hidden (+0 = -1) if one was shown, the new page is stored and its age (s16 0x800F0132) restarts at 0.
// Revenge: banner_text_set (0x80097E34). Medium confidence.
void hud_names_show(s16 page) {
    s16 shown = mem_s16(A_BANNER_NAME);
    if (page == shown)
        return;
    if (shown >= 0) {
        u32 rec = A_BANNER_PAGES + 36 * shown;
        for (s32 i = 0; i < 3; i++)
            mem_w16(rec + 12 * i, (u16)text_palette::Hidden);
    }
    mem_w16(A_BANNER_NAME, (u16)page);
    mem_w16(A_BANNER_AGE, 0);  // the page's age
}

}  // namespace wt
