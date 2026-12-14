// The match HUD's per-frame tick (pin count and count-out animations, the result message, the falls panels), the
// entrance title slide and the digit panels. Static decomp from the ASM, not yet run against a recording. Node words
// hold a pointer to a display node whose first word's bit 0x80 hides it; hud_image_build (main segment) goes to host_hud.
#include "nm_hud_layout.h"

namespace nm {

namespace {

enum : u32 {
    // Pin count (1-3) number and its shadow: node words and their sprites (52 bytes each, indexed by the count).
    // Count-out digits: two nodes a digit (220 apart), the tens digit's sprites, then the ones digit's.
    // The result message (hud_result_message sets them).
    A_MSG_TABLE = 0x80144B14,  // u32[8] message records
    A_MSG_TABLE_ELIM = 0x80144B34,
    // Digit panels: up to four slots of three digits, 660 bytes a slot, 220 a digit node.
    A_PANEL_X = 0x80144B80,      // u16 table of x / y positions (see hud_panel_positions)
    // Entrance title.
    A_TITLE_DRAWN = 0x80144C30,  // s8: the offset last drawn
};

void node_hide(u32 word) {
    u32 n = mem_u32(word);
    mem_w32(n, mem_u32(n) | 0x80);
}

void node_show(u32 word) {
    u32 n = mem_u32(word);
    mem_w32(n, mem_u32(n) & ~0x80u);
}

// hud_image_build (0x8000FA54, main segment): sets digit node `node` to glyph 0x80153730 + 8 * digit at (x, y).
// Drawing is the host's; x and y are passed to the original as floats and only named here.
void box_build(u32 node, s32 digit, f32 x, f32 y) {
    (void)x;
    (void)y;
    host_hud("hud_image_build", (s32)node, digit);
}

}  // namespace

// N64 0x800DFDCC: shows the panels: clears the hide bit of the nodes whose words are at 0x8015467C, 0x80155B64 and
// 0x80155704 (+220 for each of four slots). The nodes at 0x80154B94 and 0x801551AC (hidden by hud_panels_hide) stay
// hidden.
void hud_panels_show() {
    for (u32 i = 0; i < 4; i++) {
        node_show(A_FRAME_NODE_DISP + 220 * i);
        node_show(A_NAME_NODE_DISP + 220 * i);
        node_show(A_BAR_NODE_DISP + 220 * i);
    }
}

// N64 0x800DFE38: hides the panels: sets the hide bit of the nodes at 0x80154B94, 0x8015467C, 0x80155B64, 0x80155704
// and 0x801551AC (+220 for each of four slots).
void hud_panels_hide() {
    for (u32 i = 0; i < 4; i++) {
        node_hide(0x80154B94 + 220 * i);
        node_hide(A_FRAME_NODE_DISP + 220 * i);
        node_hide(A_NAME_NODE_DISP + 220 * i);
        node_hide(A_BAR_NODE_DISP + 220 * i);
        node_hide(0x801551AC + 220 * i);
    }
}

// N64 0x800E0304: the HUD's per-frame tick. With the HUD hidden (match_hud_hidden) it hides the pin count and the
// count-out digits; otherwise:
// - Step 1, a pin count up (0x80153A84 > 0, set by hud_count_show): shows its number and shadow and steps their
//   animation (hud_name_plate, y 10.0f); when it is over the count is cleared, else the step 0x80153A86 counts up.
// - Step 2, a count-out up (0x80154622): from 10 the tens digit is shown and animated (hud_countout_digit_popup, its
//   result unused); from 1 the ones digit; when the ones digit's animation is over the count is cleared and the step
//   0x80154620 set to -1, else it counts up.
// Then, hidden or not:
// - Step 3, the result message: 0x8015462E counts down; at 0 a pending message 0-7 (0x8015462C, kinds as
//   hud_result_message sets them) is shown from 0x80144B14, or 0x80144B34 under elimination (g_match_type 0x4000:
//   kinds 0-3 and 5 all 0x80144A60), and the kind set to -1.
// - Step 4, rules 0x80000 (falls counted): the falls per slot (slot_stat) into hud_panel_positions: four slots under
//   g_match_type 0x9000, else two sides (slots 0 + 1, 2 + 3).
// - Step 5, rules 0x100000: falls_total into hud_panel_update; else under elimination (0x4000) falls_left: per slot
//   into hud_panel_positions with 0x4000000, else slot 0's into hud_panel_update.
void hud_counts_tick() {
    // The original's s16[4] at sp+32. On the rules 0x80000 path under g_match_type 0x4000 without 0x9000 only [0] and
    // [1] are written but hud_panel_positions reads four: [2] and [3] are then whatever the stack held (zero here).
    s16 values[4] = {0, 0, 0, 0};

    if (match_hud_hidden()) {
        node_hide(A_HUD_PIN_NODE + 0x14);
        node_hide(A_HUD_PIN_SHADOW_NODE + 0x14);
    } else {
        s32 pin_count = mem_s16(A_HUD_PIN_COUNT);
        if (pin_count > 0) {
            node_show(A_HUD_PIN_NODE + 0x14);
            node_show(A_HUD_PIN_SHADOW_NODE + 0x14);
            const u32 nodes[4] = {A_HUD_PIN_NODE, A_HUD_PIN_SPRITES_BY_COUNT + 52u * (u32)pin_count,
                                  A_HUD_PIN_SHADOW_NODE, A_HUD_PIN_SHADOW_SPRITES_BY_COUNT + 52u * (u32)pin_count};
            if (hud_name_plate(nodes, 10.0f, mem_s16(A_HUD_PIN_STEP)) == 0)
                mem_w16(A_HUD_PIN_STEP, (u16)(mem_u16(A_HUD_PIN_STEP) + 1));
            else
                mem_w16(A_HUD_PIN_COUNT, 0);
        }
    }

    if (match_hud_hidden()) {
        for (u32 i = 0; i < 2; i++) {
            node_hide(A_CO_NODES + 0x14 + 220 * i);
            node_hide(A_CO_SHADOW_NODES + 0x14 + 220 * i);
        }
    } else {
        s32 countout_count = mem_s16(A_CO_COUNT);
        if (countout_count >= 10) {
            node_show(A_CO_NODES + 0x14);
            node_show(A_CO_SHADOW_NODES + 0x14);
            s32 digit = mem_s16(A_CO_DIGIT);
            const u32 nodes[4] = {A_CO_NODES, A_CO_SPRITES + 52u * (u32)digit, A_CO_SHADOW_NODES,
                                  A_CO_SHADOW_SPRITES + 52u * (u32)digit};
            f32 x = (f32)(s32)mem_u16(A_CO_DIGIT_X + 2u * (u32)(s32)mem_s16(A_CO_XSEL));
            hud_countout_digit_popup(nodes, x, mem_s16(A_CO_STEP), countout_count);
            countout_count = mem_s16(A_CO_COUNT);
        }
        if (countout_count > 0) {
            node_show(A_CO_NODES + 0x14 + 220);
            node_show(A_CO_SHADOW_NODES + 0x14 + 220);
            s32 digit = mem_s16(A_CO_DIGIT + 2);
            const u32 nodes[4] = {A_CO_NODES + 220, A_CO_ONES_SPRITES + 52u * (u32)digit, A_CO_SHADOW_NODES + 220,
                                  A_CO_ONES_SHADOW_SPRITES + 52u * (u32)digit};
            f32 x = (f32)(s32)mem_u16(A_CO_DIGIT_X + 2u * (u32)(s32)mem_s16(A_CO_XSEL + 2));
            u16 step;
            if (hud_countout_digit_popup(nodes, x, mem_s16(A_CO_STEP), countout_count) != 0) {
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
        if (kind < 8) {
            u32 table = (g_match_type & match_type::Elimination) ? A_MSG_TABLE_ELIM : A_MSG_TABLE;
            hud_message_show(mem_u32(table + 4u * (u32)(s32)(s16)kind));
            mem_w16(A_RESULT_MSG_KIND, result_msg::None);
        }
    }

    if (g_match_rules & match_rules::FallsCounted) {
        if (g_match_type & (match_type::Singles | match_type::TripleThreat)) {
            for (u32 i = 0; i < 4; i++)
                values[i] = (s16)slot_stat((s32)i);
        } else {
            for (u32 i = 0; i < 2; i++) {
                s32 a = slot_stat((s32)(2 * i));
                s32 b = slot_stat((s32)(2 * i + 1));
                values[i] = (s16)(a + b);
            }
        }
        hud_panel_positions(values);
    }

    if (g_match_rules & match_rules::Survival) {
        hud_panel_update((s16)falls_total());
    } else if (g_match_type & match_type::Elimination) {
        if (g_match_type & match_type::LineUps) {
            for (u32 i = 0; i < 4; i++)
                values[i] = (s16)falls_left((s32)i);
            hud_panel_positions(values);
        } else {
            hud_panel_update((s16)falls_left(0));
        }
    }
}

// N64 0x800E08C4: slides the entrance title (hud_entrance_title) each frame. Its offset is 0x80157F5D.
// - No title up (0x80157F5C < 0): the offset moves toward 110 (off screen right) by 1 + a quarter of the distance,
//   hiding both nodes (words 0x80157D44, 0x80157E5C) once there.
// - A title up: it moves left by a quarter less 1 while above 0 (new = pos + 1 - pos / 4), coming to rest at 7
//   (x 377) from 110; any offset 4-7 is stable and 1-3 climb to 4.
// - When the offset changed since the last draw (0x80144C30) both texts are placed at x 370 + offset: sprite
//   0x80157F28 on node 0x80157E48 at y 190, sprite 0x80157E10 on node 0x80157D30 at y 186, left-anchored,
//   bottom-anchored, white.
void hud_entrance_tick() {
    if (mem_s8(A_ENTRANCE_TITLE) < 0) {
        s32 pos = mem_s8(A_TITLE_SLIDE);
        if (pos < 110) {
            s32 distance = 110 - pos;
            if (distance < 0)
                distance += 3;
            mem_w8(A_TITLE_SLIDE, (u8)(pos + 1 + (distance >> 2)));
        } else {
            node_hide(A_ENTRANCE_TITLE_NODE_DISP);
            mem_w8(A_TITLE_SLIDE, 110);
            node_hide(A_ENTRANCE_FIXED_NODE_DISP);
        }
    } else {
        u8 pos = mem_u8(A_TITLE_SLIDE);
        if ((s8)pos > 0)
            mem_w8(A_TITLE_SLIDE, (u8)(pos + 1 - ((s8)pos >> 2)));
    }

    s32 pos = mem_s8(A_TITLE_SLIDE);
    if (pos == mem_s8(A_TITLE_DRAWN))
        return;
    HudTextStyle style = {(s16)(pos + 370), 190, 0.0f, 1.0f, 1.0f, 1.0f, 255, 255, 255, 255};
    mem_w8(A_TITLE_DRAWN, (u8)pos);
    hud_text(A_ENTRANCE_FIXED_NODE, A_ENTRANCE_FIXED_SPRITE, &style);
    style.y = (s16)(u16)(style.y - 4);
    hud_text(A_ENTRANCE_TITLE_NODE, A_ENTRANCE_TITLE_SPRITE, &style);
}

// N64 0x800E0A0C: draws a two-digit number (0-99, clamped) for each slot from `values` (an s16 array): four slots
// under elimination (g_match_type 0x4000), three under 0x8000, else two. A negative value hides that slot's two digit
// nodes. The ones digit is at x, the tens 14 to its left; x and y come from the u16 table 0x80144B80:
//  0x4000: x {163, 163, 311, 311}, y {34, 185, 34, 185} (0x80144B90)
//  0x8000: x {163, 163, 311},      y {34, 185, 185}     (0x80144B88)
//  else:   x {163, 311},           y 185                (0x80144B8A)
// A digit node is rebuilt (hud_image_build) only when its digit changed (cache 0x801589B0, 3 a slot). With the HUD
// hidden or the panels off (0x801594DC == 0) all four slots' three digit nodes are hidden instead.
void hud_panel_positions(const s16 *values) {
    if (match_hud_hidden() || mem_s16(A_PANELS_ON) == 0) {
        for (u32 slot = 0; slot < 4; slot++)
            for (u32 digit_index = 0; digit_index < 3; digit_index++)
                node_hide(A_PANEL_NODES + 0x14 + 660 * slot + 220 * digit_index);
        return;
    }
    u32 count = 4;
    if (!(g_match_type & match_type::Elimination))
        count = (g_match_type & match_type::TripleThreat) ? 3 : 2;
    for (u32 k = 0; k < count; k++) {
        s32 remaining = values[k];
        if (remaining < 0) {
            for (u32 digit_index = 0; digit_index < 2; digit_index++)
                node_hide(A_PANEL_NODES + 0x14 + 660 * k + 220 * digit_index);
            continue;
        }
        if (remaining >= 100)
            remaining = 99;
        s32 x, y;
        if (g_match_type & match_type::Elimination) {
            x = mem_u16(A_PANEL_X + 2 * k);
            y = mem_u16(0x80144B90 + 2 * k);
        } else if (g_match_type & match_type::TripleThreat) {
            x = mem_u16(A_PANEL_X + 2 * k);
            y = mem_u16(0x80144B88 + 2 * k);
        } else {
            x = mem_u16(A_PANEL_X + 4 * k);
            y = mem_u16(0x80144B8A);
        }
        y = (s16)y;
        for (u32 digit_index = 0; digit_index < 2; digit_index++) {
            s32 number = (s16)remaining;
            s32 tens = number / 10;
            s32 digit = number - 10 * tens;
            u32 cache = A_PANEL_DIGIT_CACHE + 3 * k + digit_index;
            if (mem_s8(cache) != (s8)digit) {
                mem_w8(cache, (u8)digit);
                box_build(A_PANEL_NODES + 660 * k + 220 * digit_index, (s8)digit, (f32)(s16)x, (f32)y);
            }
            remaining = tens;
            x -= 14;
        }
        for (u32 digit_index = 0; digit_index < 2; digit_index++)
            node_show(A_PANEL_NODES + 0x14 + 660 * k + 220 * digit_index);
    }
}

// N64 0x800E0D20: draws one three-digit number (0-999, clamped) in slot 0's digit nodes: ones at x 243, tens 229,
// hundreds 215, y 18. Each digit node is rebuilt (hud_image_build) only when its digit changed (cache 0x801589B0). A
// negative value hides the three nodes; with the HUD hidden or the panels off (0x801594DC == 0) all four slots' three
// digit nodes are hidden.
void hud_panel_update(s32 value) {
    if (match_hud_hidden() || mem_s16(A_PANELS_ON) == 0) {
        for (u32 slot = 0; slot < 4; slot++)
            for (u32 digit_index = 0; digit_index < 3; digit_index++)
                node_hide(A_PANEL_NODES + 0x14 + 660 * slot + 220 * digit_index);
        return;
    }
    s32 remaining = value;
    if ((s16)remaining < 0) {
        for (u32 digit_index = 0; digit_index < 3; digit_index++)
            node_hide(A_PANEL_NODES + 0x14 + 220 * digit_index);
        return;
    }
    if ((s16)remaining >= 1000)
        remaining = 999;
    s32 x = 243;
    for (u32 digit_index = 0; digit_index < 3; digit_index++) {
        s32 number = (s16)remaining;
        s32 tens = number / 10;
        s32 digit = number - 10 * tens;
        u32 cache = A_PANEL_DIGIT_CACHE + digit_index;
        if (mem_s8(cache) != (s8)digit) {
            mem_w8(cache, (u8)digit);
            box_build(A_PANEL_NODES + 220 * digit_index, (s8)digit, (f32)(s16)x, 18.0f);
        }
        remaining = tens;
        x -= 14;
    }
    for (u32 digit_index = 0; digit_index < 3; digit_index++)
        node_show(A_PANEL_NODES + 0x14 + 220 * digit_index);
}

// N64 0x800E144C: empty.
void nullsub_hud_a() {}

// N64 0x800E14E8: empty.
void nullsub_hud_b() {}

// N64 0x800E1510: empty.
void nullsub_hud_c() {}

}  // namespace nm
