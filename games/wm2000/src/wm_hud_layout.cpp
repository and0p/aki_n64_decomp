// wm_hud_layout.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud_layout.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800E9164: hides the HUD panels: sets the hide bit 0x80 in the display word each of four node
// pointers (0x80156FBC, 0x80156AA4, 0x80157B2C, 0x801575D4, +220 for each of four slots) points at.
// No Mercy: hud_panels_hide (0x800DFE38). Four nodes a slot, not five (No Mercy's fifth, 0x801551AC, has no
// counterpart here). By offset from the node arrays the four look like No Mercy's badge (A_BADGE_NODES + 0x14),
// frame, name and bar nodes, in that order (unchecked).
void hud_panels_hide() {
    for (u32 i = 0; i < 4; i++) {
        u32 display = mem_u32(0x80156FBC + 220 * i);  // A_BADGE_NODES + 0x14 (No Mercy 0x80154B94)
        mem_w32(display, mem_u32(display) | 0x80);
        display = mem_u32(A_FRAME_NODE_DISP + 220 * i);  // No Mercy A_FRAME_NODE_DISP?
        mem_w32(display, mem_u32(display) | 0x80);
        display = mem_u32(A_BAR_NODE_DISP + 220 * i);  // No Mercy A_NAME_NODE_DISP?
        mem_w32(display, mem_u32(display) | 0x80);
        display = mem_u32(A_MARK_NODE_DISP + 220 * i);  // No Mercy A_BAR_NODE_DISP?
        mem_w32(display, mem_u32(display) | 0x80);
    }
}

// N64 0x800E9C50: slides the entrance title each frame. Its offset is A_TITLE_SLIDE.
// No Mercy: hud_entrance_tick (0x800E08C4). Both texts are drawn at y 190 (No Mercy draws the second 4 higher,
// at 186); the first drawn is node 0x80157FB8 (its display word 0x80157FCC is the one hidden first) and the
// second node 0x801580D0 (A_ENTRANCE_FIXED_NODE_DISP's node), the other way round from No Mercy's names.
// - No title up (A_ENTRANCE_TITLE < 0): the offset moves toward 110 by 1 + a quarter of the distance; once there
//   both nodes are hidden (display words 0x80157FCC and A_ENTRANCE_FIXED_NODE_DISP) and the offset set to 110.
// - A title up: while above 0 it moves by 1 - a quarter of itself (new = pos + 1 - pos / 4).
// - When the offset differs from the last drawn one (0x8014CC40), both texts are drawn at x 370 + offset, y 190,
//   anchor (0, 1), scale 1, white: sprite 0x80158098 on node 0x80157FB8, then sprite 0x801581B0 on node
//   0x801580D0.
void hud_entrance_tick() {
    if (mem_s8(A_ENTRANCE_TITLE) < 0) {
        s32 pos = mem_s8(A_TITLE_SLIDE);
        if (pos < 110) {
            s32 distance = 110 - pos;
            if (distance < 0)
                distance += 3;
            mem_w8(A_TITLE_SLIDE, (u8)(pos + 1 + (distance >> 2)));
        } else {
            // node 0x80157FB8's display word (No Mercy A_ENTRANCE_TITLE_NODE_DISP?)
            u32 display = mem_u32(A_ENTRANCE_TITLE_NODE_DISP);
            mem_w32(display, mem_u32(display) | 0x80);
            display = mem_u32(A_ENTRANCE_FIXED_NODE_DISP);
            mem_w8(A_TITLE_SLIDE, 110);
            mem_w32(display, mem_u32(display) | 0x80);
        }
    } else {
        u8 pos = mem_u8(A_TITLE_SLIDE);
        if ((s8)pos > 0)
            mem_w8(A_TITLE_SLIDE, (u8)(pos + 1 - ((s8)pos >> 2)));
    }

    s32 pos = mem_s8(A_TITLE_SLIDE);
    if (pos == mem_s8(0x8014CC40))  // the offset last drawn (No Mercy A_TITLE_DRAWN)
        return;
    HudTextStyle style = {(s16)(pos + 370), 190, 0.0f, 1.0f, 1.0f, 1.0f, 255, 255, 255, 255};
    mem_w8(0x8014CC40, (u8)pos);
    hud_text(A_ENTRANCE_TITLE_NODE, A_ENTRANCE_TITLE_SPRITE, &style);
    hud_text(A_ENTRANCE_FIXED_NODE, A_ENTRANCE_FIXED_SPRITE, &style);  // the same style: y stays 190
}

// N64 0x800E966C: the HUD's per-frame tick (pin count, count-out digits, result message, timed event).
// No Mercy: hud_counts_tick (0x800E0304). What differs (as VPW2's):
// - The result message kinds are 0-6 (No Mercy 0-7), the second table is taken under g_match_type 0x400 (No Mercy
//   0x4000, whose table also maps kinds 0-3 and 5 to one message), and hud_message_show is inline (the message is
//   queued only when none is playing; no file base is stored).
// - No Mercy's falls panels (hud_panel_positions / hud_panel_update) are not here; the timed event (step 4) is new.
// With the HUD hidden (match_hud_hidden, low byte) it hides the pin count and the count-out digits; otherwise:
// - Step 1, a pin count up (A_HUD_PIN_COUNT > 0): shows its number and shadow and steps their animation
//   (hud_name_plate, y 10.0f); when it is over the count is cleared, else the step A_HUD_PIN_STEP counts up.
// - Step 2, a count-out up (A_CO_COUNT): from 10 the tens digit is shown and animated (hud_countout_digit_popup at
//   x from the u16 table 0x8014C9F8, its result unused); from 1 the ones digit; when the ones digit's animation is
//   over the count is cleared and the step A_CO_STEP set to -1, else it counts up.
// Then, hidden or not:
// - Step 3, the result message: A_RESULT_MSG_DELAY counts down; at 0 a pending message 0-6 (A_RESULT_MSG_KIND) is
//   queued from 0x8014C9AC, or 0x8014C9C8 under g_match_type 0x400, and the kind set to -1.
// - Step 4: a timed event (0x80156A58 >= 0) is shown and stepped (hud_timed_popup_animate); while it runs, at its
//   step 6 or 78 a sound 0x8014CA08[event] plays when that value is negative; when it is over both nodes are hidden
//   and the event is set to -1.
void hud_counts_tick() {
    if ((u8)match_hud_hidden() != 0) {
        u32 display = mem_u32(A_HUD_PIN_NODE_DISP);  // the pin count's display record
        mem_w32(display, mem_u32(display) | 0x80);
        display = mem_u32(A_HUD_PIN_SHADOW_NODE + 0x14);  // its shadow's
        mem_w32(display, mem_u32(display) | 0x80);
    } else {
        s32 count = mem_s16(A_HUD_PIN_COUNT);
        if (count > 0) {
            u32 display = mem_u32(A_HUD_PIN_NODE_DISP);
            mem_w32(display, mem_u32(display) & 0xFFFFFF7Fu);
            display = mem_u32(A_HUD_PIN_SHADOW_NODE + 0x14);
            mem_w32(display, mem_u32(display) & 0xFFFFFF7Fu);
            const u32 nodes[4] = {A_HUD_PIN_NODE, A_HUD_PIN_SPRITES_BY_COUNT + 52u * (u32)count, A_HUD_PIN_SHADOW_NODE,
                                  A_HUD_PIN_SHADOW_SPRITES_BY_COUNT + 52u * (u32)count};
            if (hud_name_plate(nodes, 10.0f, mem_s16(A_HUD_PIN_STEP)) == 0)
                mem_w16(A_HUD_PIN_STEP, (u16)(mem_u16(A_HUD_PIN_STEP) + 1));
            else
                mem_w16(A_HUD_PIN_COUNT, 0);
        }
    }

    if ((u8)match_hud_hidden() != 0) {
        for (u32 i = 0; i < 2; i++) {
            u32 display = mem_u32(A_CO_NODE_DISP + 220 * i);  // count-out digit i's display record
            mem_w32(display, mem_u32(display) | 0x80);
            display = mem_u32(A_CO_SHADOW_NODE_DISP + 220 * i);  // its shadow's
            mem_w32(display, mem_u32(display) | 0x80);
        }
    } else {
        s32 count_out = mem_s16(A_CO_COUNT);
        if (count_out >= 10) {  // the tens digit
            u32 display = mem_u32(A_CO_NODE_DISP);
            mem_w32(display, mem_u32(display) & 0xFFFFFF7Fu);
            display = mem_u32(A_CO_SHADOW_NODE_DISP);
            mem_w32(display, mem_u32(display) & 0xFFFFFF7Fu);
            s32 digit = mem_s16(A_CO_DIGIT);
            const u32 nodes[4] = {A_CO_NODES, A_CO_SPRITES + 52u * (u32)digit, A_CO_SHADOW_NODES,
                                  A_CO_SHADOW_SPRITES + 52u * (u32)digit};
            // x from the u16 table 0x8014C9F8, indexed by the s16 0x801567B4 (No Mercy's A_CO_XSEL)
            f32 x = (f32)(s32)mem_u16(A_CO_DIGIT_X + 2u * (u32)(s32)mem_s16(A_CO_XSEL));
            hud_countout_digit_popup(nodes, x, mem_s16(A_CO_STEP), count_out);
            count_out = mem_s16(A_CO_COUNT);
        }
        if (count_out > 0) {  // the ones digit
            u32 display = mem_u32(A_CO_NODE_DISP + 220);
            mem_w32(display, mem_u32(display) & 0xFFFFFF7Fu);
            display = mem_u32(A_CO_SHADOW_NODE_DISP + 220);
            mem_w32(display, mem_u32(display) & 0xFFFFFF7Fu);
            s32 digit = mem_s16(A_CO_DIGIT + 2);
            const u32 nodes[4] = {A_CO_NODES + 220, A_CO_ONES_SPRITES + 52u * (u32)digit, A_CO_SHADOW_NODES + 220,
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
            u32 table = (g_match_type & match_type::Elimination) ? 0x8014C9C8 : 0x8014C9AC;  // the message tables
            u32 message = mem_u32(table + 4u * (u32)(s32)(s16)kind);
            if (mem_u32(A_MSG_PTR) == 0)  // No Mercy's hud_message_show: the first message wins
                mem_w32(A_MSG_PTR, message);
            mem_w16(A_RESULT_MSG_KIND, result_msg::None);  // none pending (-1)
        }
    }

    s32 event = mem_s16(A_CLOCK_EVENT);  // the timed event (VPW2's A_CLOCK_EVENT)
    if (event >= 0) {
        u32 display = mem_u32(0x801567DC);  // node 0x801567C8 + 0x14
        mem_w32(display, mem_u32(display) & 0xFFFFFF7Fu);
        display = mem_u32(0x801568BC);  // node 0x801568A8 + 0x14
        mem_w32(display, mem_u32(display) & 0xFFFFFF7Fu);
        const u32 nodes[4] = {A_CLOCK_EVENT_NODE, A_CLOCK_EVENT_SPRITES + 52u * (u32)event, A_CLOCK_EVENT_LAYER_NODE,
                              A_CLOCK_EVENT_LAYER_SPRITES + 52u * (u32)event};
        if (hud_timed_popup_animate(nodes, mem_s16(0x80156A5A)) == 0) {  // the event's step (VPW2's A_CLOCK_EVENT_STEP)
            s32 sound = mem_s16(0x8014CA08 + 2 * mem_s16(A_CLOCK_EVENT));
            // The original calls sfx_play only when the table value is negative (bgez skips). The image's table
            // holds -1, -1 for events 0 and 1, and sfx_play ignores a negative id, so this never sounds.
            if (sound < 0) {
                s32 event_step = mem_s16(0x80156A5A);
                if (event_step == 6 || event_step == 78)
                    host_sfx(sound);  // sfx_play (0x80015C24), the negative table value as the id
            }
            mem_w16(0x80156A5A, (u16)(mem_u16(0x80156A5A) + 1));
        } else {  // over: hide both and end the event
            display = mem_u32(0x801567DC);
            mem_w32(display, mem_u32(display) | 0x80);
            u32 layer_display = mem_u32(0x801568BC);
            u32 layer_flags = mem_u32(layer_display);
            mem_w16(A_CLOCK_EVENT, 0xFFFF);
            mem_w32(layer_display, layer_flags | 0x80);
        }
    }
}

// N64 0x800EA2C8: the caption's per-frame update. Nothing once flag 0x80 (u16 0x80155462) is set and the slide
// (s16 0x80155466) is 0 or less.
// No Mercy: hud_panel_positions (0x800E0A0C) is the wrong pairing: this is VPW2's hud_caption_tick (0x800EF3BC).
// It takes no argument and draws no panel digits.
// - While a caption kind (s8 0x8015546A) is up its timer (s8 0x80155464) runs down; at 0 the next entry of the
//   kind's sequence (pointer table 0x8014CB94, s16 entries, -1 loops to the start, 0 ends the caption through
//   hud_caption_clear) gives the glyph ((entry - 2) as a byte, halved), its time (byte table by kind at 0x8014CBF8) and
//   its row (y 80 for glyphs below 5, else 111, s16 0x80155468).
// - The node (0x801552E0) is hidden with the match HUD, shown otherwise.
// - The slide eases toward 128 while a caption is up and falls by 20 once it is gone, then the node is hidden and
//   the flags set to 0x80.
// - Every frame: a 3-frame cycle (u16 0x80155460) picks the image word for node +0x10 (table 0x801553BC) and the
//   node is built (hud_image_build) with glyph image 0x801553C8 + 8 x glyph at x = 480 - slide, y = the row.
void hud_caption_tick() {
    if ((mem_u16(A_HUD_CAPTION_FLAGS) & hud_caption_flags::Parked) && mem_s16(A_HUD_CAPTION_SLIDE) <= 0)  // slid out and parked
        return;
    s32 timer = mem_s8(A_HUD_CAPTION_TIMER);  // the entry's frames left
    if (timer > 0) {
        mem_w8(A_HUD_CAPTION_TIMER, (u8)(timer - 1));
        if ((s8)(timer - 1) == 0) {
            u32 next_step = (u32)mem_u8(A_HUD_CAPTION_STEP) + 1;  // the entry index
            s32 kind = mem_s8(A_HUD_CAPTION_KIND);
            u32 sequence_slot = A_HUD_CAPTION_SEQS + 4 * kind;  // the kind's sequence pointer
            s16 next_entry = mem_s16(mem_u32(sequence_slot) + 2 * (s32)(s8)next_step);
            mem_w8(A_HUD_CAPTION_STEP, (u8)next_step);
            if (next_entry == -1)  // end of the sequence: loop to the start
                mem_w8(A_HUD_CAPTION_STEP, 0);
            s32 caption_step = mem_s8(A_HUD_CAPTION_STEP);
            s16 entry = mem_s16(mem_u32(sequence_slot) + 2 * caption_step);
            if (entry != 0) {
                s32 glyph = (s32)(s8)(entry - 2) / 2;  // truncating halve (sra after adding the sign bit)
                u32 frame_table = mem_u32(A_HUD_CAPTION_FRAMES + 4 * kind);  // the kind's frame counts
                mem_w8(A_HUD_CAPTION_GLYPH, (u8)glyph);
                mem_w8(A_HUD_CAPTION_TIMER, mem_u8(frame_table + caption_step));
                if (glyph < 5)
                    mem_w16(A_HUD_CAPTION_Y, 80);  // the row (y)
                else
                    mem_w16(A_HUD_CAPTION_Y, 111);
            } else {
                hud_caption_clear();  // ends the caption (VPW2's hud_caption_clear: kind 0, timer 120)
            }
        }
    }
    if ((u8)match_hud_hidden() != 0) {
        u32 display = mem_u32(A_HUD_CAPTION_NODE_DISP);  // the caption node's display record (node +0x14)
        mem_w32(display, mem_u32(display) | 0x80);
    } else {
        u32 display = mem_u32(A_HUD_CAPTION_NODE_DISP);
        mem_w32(display, mem_u32(display) & 0xFFFFFF7Fu);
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
            u32 display_flags = mem_u32(display);
            mem_w16(A_HUD_CAPTION_SLIDE, 0);
            mem_w16(A_HUD_CAPTION_FLAGS, hud_caption_flags::Parked);  // parked
            mem_w32(display, display_flags | 0x80);
        }
    }
    u16 buffer_index = mem_u16(A_HUD_CAPTION_BUF_INDEX);  // the 3-frame image cycle
    s32 next_index = (s16)(buffer_index + 1);
    u32 image_word = mem_u32(A_HUD_CAPTION_BUFS + 4 * (s32)(s16)buffer_index);
    mem_w16(A_HUD_CAPTION_BUF_INDEX, (u16)next_index);
    mem_w32(A_HUD_CAPTION_NODE_DL, image_word);  // node +0x10: the image word for this frame
    mem_w16(A_HUD_CAPTION_BUF_INDEX, (u16)(next_index - next_index / 3 * 3));
    s32 glyph = mem_s8(A_HUD_CAPTION_GLYPH);
    hud_image_build(A_HUD_CAPTION_NODE, A_HUD_CAPTION_GLYPHS + 8 * glyph, (f32)(480 - mem_s16(A_HUD_CAPTION_SLIDE)),
                    (f32)mem_s16(A_HUD_CAPTION_Y));
}

}  // namespace wm2000
