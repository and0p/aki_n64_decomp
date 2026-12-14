// vp_hud_layout.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud_layout.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800EE2D8: hides the panels: sets the hide bit (0x80) of the display nodes whose words are at 0x8015BD34,
// 0x8015B81C, 0x8015C99C, 0x8015C33C and 0x8015CDDC (+220 for each of four slots), and clears byte 0x8015D2A8 + slot.
// No Mercy: hud_panels_hide (0x800DFE38). Each slot also zeroes the byte 0x8015D2A8 + slot, which No Mercy does not.
void hud_panels_hide() {
    for (u32 i = 0; i < 4; i++) {
        u32 disp = mem_u32(A_BADGE_NODE_DISP + 220 * i);  // No Mercy 0x80154B94
        mem_w32(disp, mem_u32(disp) | 0x80);
        disp = mem_u32(A_FRAME_NODE_DISP + 220 * i);  // No Mercy 0x8015467C
        mem_w32(disp, mem_u32(disp) | 0x80);
        disp = mem_u32(A_BAR_NODE_DISP + 220 * i);  // No Mercy 0x80155B64
        mem_w32(disp, mem_u32(disp) | 0x80);
        disp = mem_u32(A_MARK_NODE_DISP + 220 * i);  // No Mercy 0x80155704
        mem_w32(disp, mem_u32(disp) | 0x80);
        disp = mem_u32(A_BLOWS_NODE_DISP + 220 * i);  // No Mercy 0x801551AC
        mem_w32(disp, mem_u32(disp) | 0x80);
        mem_w8(A_BLOWS_SHOWN + i, 0);  // ? a per-slot byte cleared with the panels (not in No Mercy's version)
    }
}

// N64 0x800EE954: the HUD's per-frame tick. With the HUD hidden (match_hud_hidden) it hides the pin count and the
// count-out digits; otherwise:
//  1. A pin count up (0x8015A444 > 0): shows its number and shadow and steps their animation (hud_name_plate,
//     y 10.0f); when it is over the count is cleared, else the step 0x8015A446 counts up.
//  2. A count-out up (0x8015AFE2): from 10 the tens digit is shown and animated (hud_countout_digit_popup, its
//     result unused); from 1 the ones digit; when the ones digit's animation is over the count is cleared and the
//     step 0x8015AFE0 set to -1, else it counts up.
// Then, hidden or not:
//  3. The result message: 0x8015AFEE counts down; at 0 a pending message 0-6 (0x8015AFEC) is shown from 0x80151B9C,
//     or 0x80151BB8 under g_match_type 0x400, and the kind set to -1.
//  4. Unless rules 0x10000: a timed event started by hud_clock_draw (0x8015B7CC >= 0) is shown and stepped
//     (hud_clock_event_draw); at its step 6 its sound 0x80151C48[event] plays, at step 78 0x80151C68[event] (when
//     0x80151C48[event] >= 0); when it is over both nodes are hidden and the event is set to -1.
// No Mercy: hud_counts_tick (0x800E0304). Parts 1-2 as No Mercy. Part 3: kinds 0-6 (No Mercy 0-7), the alternative
// table under g_match_type 0x400 (No Mercy 0x4000, which also maps kinds 0-3 and 5 to one message), hud_message_show
// inline. No Mercy's parts 4-5 (falls panels: hud_panel_positions / hud_panel_update) are not here; part 4 above is
// new.
void hud_counts_tick() {
    if (match_hud_hidden()) {
        u32 disp = mem_u32(A_HUD_PIN_NODE_DISP);  // the pin count's display record (node 0x8015A148 + 0x14)
        mem_w32(disp, mem_u32(disp) | 0x80);
        disp = mem_u32(A_HUD_PIN_SHADOW_NODE_DISP);  // its shadow's (node 0x8015A228 + 0x14)
        mem_w32(disp, mem_u32(disp) | 0x80);
    } else {
        s32 count = mem_s16(A_HUD_PIN_COUNT);
        if (count > 0) {
            u32 disp = mem_u32(A_HUD_PIN_NODE_DISP);
            mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
            disp = mem_u32(A_HUD_PIN_SHADOW_NODE_DISP);
            mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
            const u32 nodes[4] = {A_HUD_PIN_NODE, A_HUD_PIN_SPRITES_BY_COUNT + 52u * (u32)count, A_HUD_PIN_SHADOW_NODE,
                                  A_HUD_PIN_SHADOW_SPRITES_BY_COUNT + 52u * (u32)count};
            if (hud_name_plate(nodes, 10.0f, mem_s16(A_HUD_PIN_STEP)) == 0)
                mem_w16(A_HUD_PIN_STEP, (u16)(mem_u16(A_HUD_PIN_STEP) + 1));
            else
                mem_w16(A_HUD_PIN_COUNT, 0);
        }
    }

    if (match_hud_hidden()) {
        for (u32 i = 0; i < 2; i++) {
            u32 disp = mem_u32(A_CO_NODE_DISP + 220 * i);  // count-out digit i's display record
            mem_w32(disp, mem_u32(disp) | 0x80);
            disp = mem_u32(A_CO_SHADOW_NODE_DISP + 220 * i);  // its shadow's
            mem_w32(disp, mem_u32(disp) | 0x80);
        }
    } else {
        s32 count_out = mem_s16(A_CO_COUNT);
        if (count_out >= 10) {  // the tens digit
            u32 disp = mem_u32(A_CO_NODE_DISP);
            mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
            disp = mem_u32(A_CO_SHADOW_NODE_DISP);
            mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
            s32 digit = mem_s16(A_CO_DIGIT);
            const u32 nodes[4] = {A_CO_NODES, A_CO_SPRITES + 52u * (u32)digit, A_CO_SHADOW_NODES,
                                  A_CO_SHADOW_SPRITES + 52u * (u32)digit};
            f32 x = (f32)(s32)mem_u16(A_CO_DIGIT_X + 2u * (u32)(s32)mem_s16(A_CO_XSEL));
            hud_countout_digit_popup(nodes, x, mem_s16(A_CO_STEP), count_out);
            count_out = mem_s16(A_CO_COUNT);
        }
        if (count_out > 0) {  // the ones digit
            u32 disp = mem_u32(A_CO_ONES_NODE_DISP);
            mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
            disp = mem_u32(A_CO_ONES_SHADOW_NODE_DISP);
            mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
            s32 digit = mem_s16(A_CO_DIGIT_ONES);
            const u32 nodes[4] = {A_CO_ONES_NODE, A_CO_ONES_SPRITES + 52u * (u32)digit, A_CO_ONES_SHADOW_NODE,
                                  A_CO_ONES_SHADOW_SPRITES + 52u * (u32)digit};
            f32 x = (f32)(s32)mem_u16(A_CO_DIGIT_X + 2u * (u32)(s32)mem_s16(A_CO_XSEL_ONES));
            u16 step;
            if (hud_countout_digit_popup(nodes, x, mem_s16(A_CO_STEP), count_out) != 0) {
                step = 0xFFFF;
                mem_w16(A_CO_COUNT, 0);
            } else {
                step = (u16)(mem_u16(A_CO_STEP) + 1);
            }
            mem_w16(A_CO_STEP, step);
        }
    }

    s32 delay = mem_s16(A_RESULT_MSG_DELAY);
    if (delay > 0) {
        mem_w16(A_RESULT_MSG_DELAY, (u16)(delay - 1));
    } else {
        u16 kind = mem_u16(A_RESULT_MSG_KIND);
        if (kind < 7) {
            u32 table = (g_match_type & match_type::Elimination) ? 0x80151BB8 : 0x80151B9C;
            u32 message = mem_u32(table + 4u * (u32)(s32)(s16)kind);
            if (mem_u32(A_MSG_PTR) == 0) {  // No Mercy's hud_message_show: the first message wins
                mem_w32(A_MSG_PTR, message);
                mem_w16(A_MSG_FILE_BASE, 0);
            }
            mem_w16(A_RESULT_MSG_KIND, result_msg::None);
        }
    }

    if (!(g_match_rules & match_rules::PointRule)) {
        s32 event = mem_s16(A_CLOCK_EVENT);  // the timed event hud_clock_draw started
        if (event >= 0) {
            u32 disp = mem_u32(0x8015B004);  // node 0x8015AFF0 + 0x14
            mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
            disp = mem_u32(0x8015B0E4);  // node 0x8015B0D0 + 0x14
            mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
            const u32 nodes[4] = {A_CLOCK_EVENT_NODE, A_CLOCK_EVENT_SPRITES + 52u * (u32)event,
                                  A_CLOCK_EVENT_LAYER_NODE, A_CLOCK_EVENT_LAYER_SPRITES + 52u * (u32)event};
            if (hud_clock_event_draw(nodes, mem_s16(A_CLOCK_EVENT_STEP)) == 0) {
                s32 sound = mem_s16(0x80151C48 + 2 * event);
                if (sound >= 0) {
                    s32 event_step = mem_s16(A_CLOCK_EVENT_STEP);
                    if (event_step == 6) {
                        sfx_bank1_play((s16)sound);  // ? a sound / voice start (main segment), id from 0x80151C48[event]
                    } else if (event_step == 78) {
                        sfx_bank1_play(mem_s16(0x80151C68 + 2 * event));  // ? the second one, from 0x80151C68[event]
                    }
                }
                mem_w16(A_CLOCK_EVENT_STEP, (u16)(mem_u16(A_CLOCK_EVENT_STEP) + 1));
            } else {  // over: hide both and end the event
                disp = mem_u32(0x8015B004);
                mem_w32(disp, mem_u32(disp) | 0x80);
                u32 layer_disp = mem_u32(0x8015B0E4);
                mem_w16(A_CLOCK_EVENT, 0xFFFF);
                mem_w32(layer_disp, mem_u32(layer_disp) | 0x80);
            }
        }
    }
}

}  // namespace vpw2
