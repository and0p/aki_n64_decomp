// wt_hud_layout.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_hud_layout.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800976E8: the HUD's per-frame tick of the pin count, the count-out digits, the result message and a
// second pop-up message.
// - Step 1, pin count (s16 0x800EC608 > 0): node 0x800EC358 and its shadow 0x800EC438 animated by hud_popup_animate
//   (y 10.0, step s16 0x800EC60A, flag 0) with sprites count - 1; the step counts up until it reports done.
// - Step 2, count-out (s16 0x800ECFC2): from 10 the tens digit (nodes 0x800EC610 / 0x800EC7C8, digit s16
//   0x800ECFC8, x from the u16 table 0x800E6514 by s16 0x800ECFC4); then, while the ones digit (s16 0x800ECFCA) is
//   >= 0, the ones digit (nodes 0x800EC6EC / 0x800EC8A4, sprites 10 further on, x by s16 0x800ECFC6); both by
//   hud_countout_digit_popup with step s16 0x800ECFC0, which counts up until the ones digit reports done.
// - Step 3, result message: s16 0x800ED62A counts down; at 0 a kind (u16 0x800ED628) 0-3 is shown by
//   hud_popup_animate (y 42.0, flag 1; sound on step 6) and 4-6 by hud_popup_slide_animate (sound on step 13),
//   nodes 0x800ED238 / 0x800ED318, both unhidden first; sounds from the s16 table 0x800E653C by kind. The step
//   s16 0x800ED62C counts up each frame; when the pop-up reports done both nodes hide and the kind goes to -1.
// - Step 4, second pop-up (s16 0x800EDA20 >= 0): nodes 0x800ED630 / 0x800ED710 unhidden and animated by
//   hud_timed_popup_animate with step s16 0x800EDA22; sounds on steps 6 and 78 from the s16 table 0x800E655C;
//   when done both hide and the index goes to -1.
// Revenge: hud_counts_tick (0x80096210). What differs:
// - No match_hud_hidden check anywhere: nothing is hidden with the HUD, and the pin count / count-out nodes are
//   not unhidden here.
// - The pin count indexes its sprites by count - 1 (40-byte sprites) and is not cleared when done.
// - The ones digit is drawn while its digit (0x800ECFCA) is >= 0, not while the count is > 0, and when done
//   nothing is cleared: only an unfinished popup advances the step.
// - The result message picks hud_popup_animate (kinds 0-3) or hud_popup_slide_animate (kinds 4-6) and plays its
//   sound with sfx_play alone (no > 0 test, no audio_sfx_start); a kind of 7 or more leaves the done flag
//   uninitialised.
// - The second pop-up plays its sound on step 6 or 78 (the same as Revenge).
void hud_counts_tick() {
    // Step 1: the pin count.
    s16 pin_count = mem_s16(A_HUD_PIN_COUNT);
    if (pin_count > 0) {
        if (hud_popup_animate(A_HUD_PIN_NODE, A_HUD_PIN_SPRITES + 40 * (pin_count - 1), A_HUD_PIN_SHADOW_NODE,
                        A_HUD_PIN_SHADOW_SPRITES + 40 * (pin_count - 1), 10.0f, mem_s16(A_HUD_PIN_STEP), 0) == 0)
            mem_w16(A_HUD_PIN_STEP, (u16)(mem_s16(A_HUD_PIN_STEP) + 1));
    }

    // Step 2: the count-out digits.
    s16 countout_count = mem_s16(A_CO_COUNT);
    if (countout_count >= 10) {
        s32 digit = mem_s16(A_CO_DIGIT);
        // u16 table at 0x800E6514: digit x positions (converted as unsigned).
        f32 x = (f32)(u32)mem_u16(A_CO_DIGIT_X + 2 * mem_s16(A_CO_XSEL));
        hud_countout_digit_popup(A_CO_NODES, A_CO_SPRITES + 40 * digit, A_CO_SHADOW_NODES, A_CO_SHADOW_SPRITES + 40 * digit, x,
                    mem_s16(A_CO_STEP), countout_count);
    }
    s16 ones_digit = mem_s16(A_CO_DIGIT_ONES);
    if (ones_digit >= 0) {
        f32 x = (f32)(u32)mem_u16(A_CO_DIGIT_X + 2 * mem_s16(A_CO_XSEL_ONES));
        if (hud_countout_digit_popup(A_CO_ONES_NODE, A_CO_SPRITES + 40 * ones_digit + 400, A_CO_ONES_SHADOW_NODE,
                                     A_CO_SHADOW_SPRITES + 40 * ones_digit + 400, x,
                        mem_s16(A_CO_STEP), mem_s16(A_CO_COUNT)) == 0)
            mem_w16(A_CO_STEP, (u16)(mem_s16(A_CO_STEP) + 1));
    }

    // Step 3: the result message.
    s16 delay = mem_s16(A_RESULT_MSG_DELAY);
    if (delay > 0) {
        mem_w16(A_RESULT_MSG_DELAY, (u16)(delay - 1));
    } else {
        s32 done = 0;  // ? uninitialised in the original (sp+44) when the kind is 7 or more
        u16 kind = mem_u16(A_RESULT_MSG_KIND);
        if (kind < 4) {
            u32 disp = mem_u32(A_RESULT_MSG_NODE + 20);
            mem_w32(disp, mem_u32(disp) & ~(u32)node_display::Hidden);  // unhide the message node
            disp = mem_u32(A_RESULT_MSG_SHADOW_NODE + 20);
            mem_w32(disp, mem_u32(disp) & ~(u32)node_display::Hidden);  // and its shadow
            s32 kind_index = mem_s16(A_RESULT_MSG_KIND);
            done = hud_popup_animate(A_RESULT_MSG_NODE, A_RESULT_MSG_SPRITES + 40 * kind_index, A_RESULT_MSG_SHADOW_NODE,
                                     A_RESULT_MSG_SHADOW_SPRITES + 40 * kind_index, 42.0f,
                               mem_s16(A_RESULT_MSG_STEP), 1);
            if (mem_s16(A_RESULT_MSG_STEP) == 6)
                host_sfx(mem_s16(0x800E653C + 2 * mem_s16(A_RESULT_MSG_KIND)));  // sfx_play, sound by kind
        } else if (kind < 7) {
            u32 disp = mem_u32(A_RESULT_MSG_NODE + 20);
            mem_w32(disp, mem_u32(disp) & ~(u32)node_display::Hidden);
            disp = mem_u32(A_RESULT_MSG_SHADOW_NODE + 20);
            mem_w32(disp, mem_u32(disp) & ~(u32)node_display::Hidden);
            s32 kind_index = mem_s16(A_RESULT_MSG_KIND);
            done = hud_popup_slide_animate(A_RESULT_MSG_NODE, A_RESULT_MSG_SPRITES + 40 * kind_index,
                                           A_RESULT_MSG_SHADOW_NODE, A_RESULT_MSG_SHADOW_SPRITES + 40 * kind_index,
                               mem_s16(A_RESULT_MSG_STEP));
            if (mem_s16(A_RESULT_MSG_STEP) == 13)
                host_sfx(mem_s16(0x800E653C + 2 * mem_s16(A_RESULT_MSG_KIND)));  // sfx_play, sound by kind
        }
        mem_w16(A_RESULT_MSG_STEP, (u16)(mem_s16(A_RESULT_MSG_STEP) + 1));  // the message's step (counts up even with no kind)
        if (done != 0) {
            u32 disp = mem_u32(A_RESULT_MSG_NODE + 20);
            mem_w32(disp, mem_u32(disp) | node_display::Hidden);
            disp = mem_u32(A_RESULT_MSG_SHADOW_NODE + 20);
            mem_w32(disp, mem_u32(disp) | node_display::Hidden);
            mem_w16(A_RESULT_MSG_KIND, result_msg::None);  // no message
        }
    }

    // Step 4: the second pop-up.
    if (mem_s16(A_CLOCK_EVENT) >= 0) {
        u32 disp = mem_u32(A_CLOCK_EVENT_NODE + 20);
        mem_w32(disp, mem_u32(disp) & ~(u32)node_display::Hidden);
        disp = mem_u32(A_CLOCK_EVENT_LAYER_NODE + 20);
        mem_w32(disp, mem_u32(disp) & ~(u32)node_display::Hidden);
        s32 popup = mem_s16(A_CLOCK_EVENT);
        if (hud_timed_popup_animate(A_CLOCK_EVENT_NODE, A_CLOCK_EVENT_SPRITES + 40 * popup, A_CLOCK_EVENT_LAYER_NODE, A_CLOCK_EVENT_LAYER_SPRITES + 40 * popup,
                                    mem_s16(A_CLOCK_EVENT_STEP)) == 0) {
            s16 step = mem_s16(A_CLOCK_EVENT_STEP);
            if (step == 6) {
                host_sfx(mem_s16(A_CLOCK_EVENT_SOUNDS + 2 * mem_s16(A_CLOCK_EVENT)));  // sfx_play, sound by index
                step = mem_s16(A_CLOCK_EVENT_STEP);
            } else if (step == 78) {
                host_sfx(mem_s16(A_CLOCK_EVENT_SOUNDS + 2 * mem_s16(A_CLOCK_EVENT)));
                step = mem_s16(A_CLOCK_EVENT_STEP);
            }
            mem_w16(A_CLOCK_EVENT_STEP, (u16)(step + 1));
        } else {
            disp = mem_u32(A_CLOCK_EVENT_NODE + 20);
            mem_w32(disp, mem_u32(disp) | node_display::Hidden);
            disp = mem_u32(A_CLOCK_EVENT_LAYER_NODE + 20);
            mem_w32(disp, mem_u32(disp) | node_display::Hidden);
            mem_w16(A_CLOCK_EVENT, 0xFFFF);
        }
    }
}

}  // namespace wt
