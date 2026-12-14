// rv_hud_layout.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud_layout.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x80095BF0: hides each panel's badge, frame, bar, marker and hits-left nodes and forgets the hits-left count
// shown (0x800E9D38), for each of the 0x800EB0AA panels.
// No Mercy: hud_panels_hide (0x800DFE38). Loops over the panel count (No Mercy always 4); the fifth node is the
// hits-left panel (No Mercy's 0x801551AC); clears the hits-left byte.
void hud_panels_hide() {
    for (u32 i = 0; i < mem_u16(A_HUD_PANEL_COUNT); i++) {
        layout_node_hide(A_BADGE_NODES + 0x14 + 220 * i);  // 0x800EA27C: badge
        layout_node_hide(A_FRAME_NODE_DISP + 220 * i);            // frame
        layout_node_hide(A_BAR_NODE_DISP + 220 * i);            // spirit bar
        layout_node_hide(A_MARK_NODE_DISP + 220 * i);            // marker
        layout_node_hide(A_HITS_LEFT_NODE_DISP + 220 * i);            // hits-left panel
        mem_w8(A_HITS_LEFT_SHOWN + i, 0);                         // hits-left count shown
    }
}

// N64 0x80096210: the HUD's per-frame tick of the pin count, the count-out digits, the result message and a
// second pop-up message.
// No Mercy: hud_counts_tick (0x800E0304). What differs:
// - Sprites are 44 bytes (No Mercy 52) and the pop-ups take four separate addresses.
// - The result message (kinds 0-6) is a node pair animated by hud_popup_animate (y 42.0, its own step 0x800E91D0,
//   a sound on step 6) instead of hud_message_show.
// - A second pop-up (0x800E9448, hud_timed_popup_animate, sounds on steps 6 and 78) replaces the falls / survival /
//   elimination panel counters, which are not here.
// The steps:
// - Step 1, pin count (0x800E80C4 > 0): shows node 0x800E7DF8 and its shadow 0x800E7ED8 and animates them
//   (hud_popup_animate, y 10.0); when over the count clears, else the step 0x800E80C6 counts up. Hidden with the HUD.
// - Step 2, count-out (0x800E8B1A): from 10 the tens digit (nodes 0x800E80C8 / 0x800E8280), from 1 the ones
//   digit (0x800E81A4 / 0x800E835C), x from 0x800E2B1C by 0x800E8B1C / 0x800E8B1E; when the ones digit is over the
//   count clears and the step 0x800E8B18 goes to -1, else it counts up. Hidden with the HUD.
// - Step 3, result message: 0x800E91CE counts down; at 0 a pending kind 0-6 (0x800E91CC) is animated (nodes
//   0x800E8DA0 / 0x800E8E80); its step 0x800E91D0 counts up each frame; when over, both nodes hide and the kind
//   goes to -1.
// - Step 4, second pop-up 0x800E9448 (>= 0): nodes 0x800E91D8 / 0x800E92B8 animated by hud_timed_popup_animate
//   with step 0x800E944A; when over, both hide and the index goes to -1.
void hud_counts_tick() {
    // Step 1: the pin count.
    if ((u8)match_hud_hidden()) {
        layout_node_hide(A_HUD_PIN_NODE_DISP);
        layout_node_hide(A_HUD_PIN_SHADOW_NODE_DISP);  // pin count shadow node's display record
    } else {
        s16 pin_count = mem_s16(A_HUD_PIN_COUNT);
        if (pin_count > 0) {
            layout_node_show(A_HUD_PIN_NODE_DISP);
            layout_node_show(A_HUD_PIN_SHADOW_NODE_DISP);
            if (hud_popup_animate(A_HUD_PIN_NODE, A_HUD_PIN_SPRITES_BY_COUNT + 44u * (u32)(s32)pin_count, A_HUD_PIN_SHADOW_NODE,
                            A_HUD_PIN_SHADOW_SPRITES_BY_COUNT + 44u * (u32)(s32)pin_count, 10.0f, mem_s16(A_HUD_PIN_STEP), 0) == 0)
                mem_w16(A_HUD_PIN_STEP, (u16)(mem_u16(A_HUD_PIN_STEP) + 1));
            else
                mem_w16(A_HUD_PIN_COUNT, 0);
        }
    }

    // Step 2: the count-out digits.
    if ((u8)match_hud_hidden()) {
        for (u32 i = 0; i < 2; i++) {
            layout_node_hide(A_CO_NODE_DISP + 220 * i);  // digit node's display record (node 0x800E80C8)
            layout_node_hide(A_CO_SHADOW_NODE_DISP + 220 * i);  // its shadow (node 0x800E8280)
        }
    } else {
        s16 countout_count = mem_s16(A_CO_COUNT);
        if (countout_count >= 10) {
            layout_node_show(A_CO_NODE_DISP);
            layout_node_show(A_CO_SHADOW_NODE_DISP);
            s32 digit = mem_s16(A_CO_DIGIT);
            f32 x = (f32)(s32)mem_u16(A_CO_DIGIT_X + 2u * (u32)(s32)mem_s16(A_CO_XSEL));  // digit x table by 0x800E8B1C
            hud_countout_digit_popup(A_CO_NODES, A_CO_SPRITES + 44u * (u32)digit, A_CO_SHADOW_NODES,
                                     A_CO_SHADOW_SPRITES + 44u * (u32)digit, x, mem_s16(A_CO_STEP), countout_count);
            countout_count = mem_s16(A_CO_COUNT);
        }
        if (countout_count > 0) {
            layout_node_show(A_CO_ONES_NODE_DISP);
            layout_node_show(A_CO_ONES_SHADOW_NODE_DISP);
            s32 digit = mem_s16(A_CO_DIGIT + 2);
            f32 x = (f32)(s32)mem_u16(A_CO_DIGIT_X + 2u * (u32)(s32)mem_s16(A_CO_XSEL_ONES));
            u16 step;
            if (hud_countout_digit_popup(A_CO_ONES_NODE, A_CO_ONES_SPRITES + 44u * (u32)digit, A_CO_ONES_SHADOW_NODE,
                                         A_CO_ONES_SHADOW_SPRITES + 44u * (u32)digit, x, mem_s16(A_CO_STEP),
                                         countout_count) != 0) {
                step = 0xFFFF;
                mem_w16(A_CO_COUNT, 0);
            } else {
                step = (u16)(mem_u16(A_CO_STEP) + 1);
            }
            mem_w16(A_CO_STEP, step);
        }
    }

    // Step 3: the result message.
    s16 delay = mem_s16(A_RESULT_MSG_DELAY);
    if (delay > 0) {
        mem_w16(A_RESULT_MSG_DELAY, (u16)(delay - 1));
    } else {
        s32 over = 0;
        u16 kind = mem_u16(A_RESULT_MSG_KIND);
        if (kind < 7) {
            layout_node_show(0x800E8DB4);  // message node's display record (node 0x800E8DA0)
            layout_node_show(0x800E8E94);  // its shadow (node 0x800E8E80)
            s32 kind_index = (s16)kind;
            over = hud_popup_animate(A_RESULT_MSG_NODE, A_RESULT_MSG_SPRITES + 44u * (u32)kind_index, A_RESULT_MSG_SHADOW_NODE, A_RESULT_MSG_SHADOW_SPRITES + 44u * (u32)kind_index, 42.0f,
                               mem_s16(A_RESULT_MSG_STEP), 1);
            if (mem_s16(A_RESULT_MSG_STEP) == 6) {
                s16 sound_id = mem_s16(0x800E2B64 + 2 * (s32)mem_s16(A_RESULT_MSG_KIND));  // sound by kind
                if (sound_id > 0)
                    audio_sfx_start(sfx_play(sound_id), 30);
            }
        }
        mem_w16(A_RESULT_MSG_STEP, (u16)(mem_u16(A_RESULT_MSG_STEP) + 1));  // the message's step (counts up even with no kind)
        if (over != 0) {
            layout_node_hide(0x800E8DB4);
            layout_node_hide(0x800E8E94);
            mem_w16(A_RESULT_MSG_KIND, result_msg::None);
        }
    }

    // Step 4: the second pop-up.
    s16 popup = mem_s16(A_CLOCK_EVENT);
    if (popup >= 0) {
        layout_node_show(0x800E91EC);  // node 0x800E91D8's display record
        layout_node_show(0x800E92CC);  // node 0x800E92B8's display record
        if (hud_timed_popup_animate(A_CLOCK_EVENT_NODE, A_CLOCK_EVENT_SPRITES + 44u * (u32)(s32)popup, A_CLOCK_EVENT_LAYER_NODE,
                        A_CLOCK_EVENT_LAYER_SPRITES + 44u * (u32)(s32)popup, mem_s16(A_CLOCK_EVENT_STEP)) == 0) {
            s16 step = mem_s16(A_CLOCK_EVENT_STEP);
            if (step == 6 || step == 78)
                host_sfx(mem_s16(A_CLOCK_EVENT_SOUNDS + 2 * (s32)mem_s16(A_CLOCK_EVENT)));  // sound by index
            mem_w16(A_CLOCK_EVENT_STEP, (u16)(mem_u16(A_CLOCK_EVENT_STEP) + 1));
        } else {
            layout_node_hide(0x800E91EC);
            layout_node_hide(0x800E92CC);
            mem_w16(A_CLOCK_EVENT, 0xFFFF);
        }
    }
}

}  // namespace revenge
