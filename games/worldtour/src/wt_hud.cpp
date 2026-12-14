// wt_hud.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_hud.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x80092AA0: binds a node's texture with the offset pair at `xy` for one texture_load_bind call,
// then clears the offset again.
// Revenge: node_set_xy (0x8009075C). No difference found.
void node_set_xy(u32 node, u32 xy) {
    mem_w32(node + 24, mem_u32(xy));
    mem_w32(node + 28, mem_u32(xy + 4));
    texture_load_bind(node, 0, 0);
    mem_w32(node + 24, 0);
    mem_w32(node + 28, 0);
}

// N64 0x800974C8: hides the pin count number and its shadow unless a count of 3 is up, then calls the empty
// hud_cue_stub; does nothing at all when the number is already hidden.
// Revenge: hud_count_hide (0x80096018). An already hidden number returns at once (no cue call); otherwise
// hud_cue_stub() is called unconditionally (Revenge: hud_count_reset only when the display kind byte is 1).
void hud_count_hide() {
    u32 disp = mem_u32(A_HUD_PIN_NODE_DISP);  // the pin count node's display word pointer (node 0x800EC358 +0x14; Revenge A_HUD_PIN_NODE_DISP)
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
// - Ends with hud_count_show_n(1) instead of hud_count_show_n(1).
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
// - Ends with hud_count_show_n(6) instead of hud_count_show_n(6), on every path but the result-shown one.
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
                    mem_w16(A_CO_DIGIT + 2 * i, (u16)(s16)digit[i]);  // s16[2]: the digit shown per place (Revenge A_CO_DIGIT)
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
    if (w->flags_hi & flags_hi::DamageExchanged)  // asm: (flags_hi & 0x100) || (flags_lo & 0); Revenge's DamageExchanged bit is 0x400
        return 1;
    return 0;
}

// N64 0x80097BF4: clears the count-out digits: unless the ones digit's node is already hidden, sets both digit
// values to -1 and hides both digit nodes and their shadows when the count (s16 0x800ECFC2) has not reached its end
// (20 when u8 0x80061FE6 is 1, else 10); then calls hud_cue_stub.
// Revenge: hud_countout_show (0x8009678C). What differs:
// - The whole function is skipped while digit node 1 (0x800EC6EC) is hidden; there is no per-node hidden test,
//   each digit node and its shadow are hidden unconditionally.
// - The count is not cleared.
// - hud_cue_stub is called unconditionally instead of hud_count_reset for the count-out caption.
// - Digit nodes 0x800EC610 / shadows 0x800EC7C8, 220 apart; digit values s16[2] at 0x800ECFC8.
void hud_countout_show() {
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
//   (and delay 0); cues 3, 5, 7, 11, 11, 7, 11 go to hud_count_show_n (an empty function) instead of
//   hud_count_show_n.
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

}  // namespace wt
