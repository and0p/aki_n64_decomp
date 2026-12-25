// wm_hud.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_hud.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800E47B0: writes a HUD text quad's four vertices for `sprite` (size at +8 / +10, vertex buffer at +20)
// through vtx_set_xy, then copies the sprite's display list (+24) to `node` +16 when a node is given.
// No Mercy: hud_text (0x800DC85C). Each vertex is written by a call to vtx_set_xy (0x8000FDE4, main segment) where
// No Mercy writes the 16 bytes inline; the values, the float operations and their order are the same.
void hud_text(u32 node, u32 sprite, const HudTextStyle *style) {
    s32 width = mem_s16(sprite + 8), height = mem_s16(sprite + 10);
    u32 verts = mem_u32(sprite + 20);
    f32 scaled_width = (f32)width * style->scale_x;
    f32 scaled_height = (f32)height * style->scale_y;
    s16 left = (s16)(s32)((f32)style->x - scaled_width * style->anchor_x);                      // trunc.w.s
    s16 top = (s16)(s32)((f32)style->y - scaled_height * style->anchor_y);                      // trunc.w.s
    s16 right = (s16)(s32)((f64)style->x + (f64)scaled_width * (1.0 - (f64)style->anchor_x));   // mul.d, trunc.w.d
    s16 bottom = (s16)(s32)((f64)style->y + (f64)scaled_height * (1.0 - (f64)style->anchor_y)); // mul.d, trunc.w.d
    s16 s_far = (s16)(32 * width - 16), t_far = (s16)(32 * height - 16);
    vtx_set_xy(verts, left, top, 48, 48, style->r, style->g, style->b, style->a);
    vtx_set_xy(verts + 16, left, bottom, 48, (u16)t_far, style->r, style->g, style->b, style->a);
    vtx_set_xy(verts + 32, right, top, (u16)s_far, 48, style->r, style->g, style->b, style->a);
    vtx_set_xy(verts + 48, right, bottom, (u16)s_far, (u16)t_far, style->r, style->g, style->b, style->a);
    if (node)
        mem_w32(node + 16, mem_u32(sprite + 24));
}

// N64 0x800E91E4: draws the match clock (up to 60 minutes): five glyphs, hud_image_build (main segment) for those
// changed.
// No Mercy: hud_clock_draw (0x800DFED0).
// - Calls match_hud_hidden first unless the result is shown, and ignores what it returns (No Mercy has no call).
// - The 0:00 message is shown only on the frame the clock nodes are re-shown, and inline (message record
//   0x8014C7F0 into A_MSG_PTR when it is free, then 0x80156A5C cleared either way), where No Mercy calls
//   hud_message_refresh at 0:00 on every frame while its refresh value is 0.
// The steps:
// - Minutes over 60 show as 60:00.
// - When the clock's first node is hidden (disp bit 0x80): forgets the five drawn glyphs (0xFF) and shows all five
//   nodes; at 0:00 then puts up the message.
// - Glyphs: minute tens, minute units, ':' (10), second tens, second units; each that changed is rebuilt at
//   x = u16 table 0x8014C9EC[i], y = 208.
void hud_clock_draw(s16 seconds, s16 minutes) {
    if (!mem_s16(A_RESULT_SHOWN))
        match_hud_hidden();  // ? the return value (v0) is not used; the call has no effect the code keeps
    s32 minute = minutes, second = seconds;
    if (minute >= 61) {
        minute = 60;
        second = 0;
    }
    if (mem_u32(mem_u32(0x80155484)) & 0x80) {  // the first clock node's display flags (No Mercy A_HUD_CLOCK_NODE_DISP)
        for (u32 i = 0; i < 5; i++) {
            mem_w8(0x801552D4 + i, 0xFF);  // drawn glyph cache
            u32 disp = mem_u32(0x80155484 + 220 * i);
            mem_w32(disp, mem_u32(disp) & ~0x80u);
        }
        if ((u16)minute == 0 && (u16)second == 0) {
            // No Mercy's hud_message_refresh inline, without its value check: queues the message when none is playing;
            // the refresh timer 0x80156A5C starts at 0 whether or not the message was taken (as No Mercy's)
            if (!mem_u32(A_MSG_PTR))
                mem_w32(A_MSG_PTR, A_MSG_REFRESH_SCRIPT);  // the message record shown at 0:00
            mem_w16(A_MSG_REFRESH_TIMER, 0);
        }
    }
    s8 glyph[5];
    glyph[0] = (s8)((s16)(minute % 100) / 10);
    glyph[1] = (s8)(minute % 10);
    glyph[2] = 10;  // ':'
    glyph[3] = (s8)((s16)(second % 100) / 10);
    glyph[4] = (s8)(second % 10);
    for (u32 i = 0; i < 5; i++) {
        if (mem_s8(0x801552D4 + i) != glyph[i]) {
            mem_w8(0x801552D4 + i, (u8)glyph[i]);
            // nodes 0x80155470 (stride 220), glyph images 0x801558C0 (8 bytes each)
            hud_image_build(A_HUD_CLOCK_NODES + 220 * i, A_DIGIT_GLYPHS + (u32)((s32)glyph[i] * 8),
                            (f32)(s32)mem_u16(0x8014C9EC + 2 * i), 208.0f);
        }
    }
}

// N64 0x800E9490: hides the pin count (its number and shadow nodes, flag 0x80), unless a count of 3 is up; then, when
// the caption on screen (0x8015546A) is the pin-count one (1), clears it.
// No Mercy: hud_count_hide (0x800E0158). Adds the caption check and hud_caption_clear call at the end (run
// whether or not the count was hidden); No Mercy has no caption.
void hud_count_hide() {
    u32 disp = mem_u32(A_HUD_PIN_NODE_DISP);
    u32 flags = mem_u32(disp);
    if (!(flags & 0x80) && mem_s16(A_HUD_PIN_COUNT) < 3) {
        mem_w32(disp, flags | 0x80);
        u32 shadow_disp = mem_u32(0x80155A0C);  // the shadow node's display flags (A_HUD_PIN_SHADOW_NODE + 0x14)
        mem_w32(shadow_disp, mem_u32(shadow_disp) | 0x80);
    }
    if (mem_s8(A_HUD_CAPTION_KIND) == hud_caption::PinCount)  // the caption shown: the pin count's
        hud_caption_clear();          // clears the caption
}

// N64 0x800E9504: shows pin count 1-3: its sound, the number (white) and its shadow (red, alpha 0); then shows
// caption 1 (the pin count).
// No Mercy: hud_count_show (0x800E01A4). Every path past the result-shown check, a count outside 1-3 and a count
// already shown included, ends with hud_caption_show(1) (the caption); No Mercy returns without it.
void hud_count_show(s16 count) {  // the asm uses the argument's low 16 bits (andi 0xFFFF, sll/sra 16, sh)
    if (mem_s16(A_RESULT_SHOWN))
        return;
    if ((u16)(count - 1) < 3) {
        if (mem_u32(mem_u32(A_HUD_PIN_NODE_DISP)) & 0x80)
            mem_w16(A_HUD_PIN_COUNT, 0);
        s32 n = (s16)count;
        if (mem_s16(A_HUD_PIN_COUNT) != n) {
            host_sfx(mem_s16(0x8014CC2E + 2 * (u32)n));  // s16 table 0x8014CC30, by count from 1
            HudTextStyle style = {240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 15};
            mem_w16(A_HUD_PIN_COUNT, (u16)(s16)count);
            mem_w16(A_HUD_PIN_STEP, 0);
            hud_text(A_HUD_PIN_NODE, A_HUD_PIN_SPRITES_BY_COUNT + 52 * (u32)n, &style);
            style.g = 0;  // shadow: red, alpha 0
            style.b = 0;
            style.a = 0;
            hud_text(A_HUD_PIN_SHADOW_NODE, A_HUD_PIN_SHADOW_SPRITES_BY_COUNT + 52 * (u32)(s32)mem_s16(A_HUD_PIN_COUNT),
                     &style);
        }
    }
    hud_caption_show(hud_caption::PinCount);  // caption 1: the pin count
}

// N64 0x800E9B60: resets the entrance title (-1: none).
// No Mercy: hud_entrance_reset (0x800E07EC). No difference found.
void hud_entrance_reset() { mem_w8(A_ENTRANCE_TITLE, (u8)entrance_title::None); }

// N64 0x800E9B70: shows a run-in title 0-11 (a new one only), with a sound for the first four: binds the title
// sprite's texture to the title's (image, palette) pointer pair and shows the title and fixed nodes.
// No Mercy: hud_entrance_title (0x800E07FC). No extra sound 70 for title 0. No Mercy's sprite_pair_bind is inline here
// (texture_load_bind, 0x8000BBAC, on sprite 0x80158098 with the pair from 0x80157F58).
void hud_entrance_title(s32 title_id) {
    s32 title = (s16)title_id;
    if (title == mem_s8(A_ENTRANCE_TITLE) || title >= 12)
        return;
    mem_w8(A_ENTRANCE_TITLE, (u8)title_id);
    if (title < 4)
        host_sfx(mem_s16(0x8014CC38 + 2 * (u32)title));  // s16 table 0x8014CC38: the first four titles' sounds
    u32 pair = A_ENTRANCE_TITLE_PAIRS + 8 * (u32)(s32)mem_s8(A_ENTRANCE_TITLE);  // (image, palette) pointer pairs
    mem_w32(A_ENTRANCE_TITLE_SPRITE_IMAGE, mem_u32(pair));      // the title sprite (0x80158098) +32 / +36
    mem_w32(A_ENTRANCE_TITLE_SPRITE_PALETTE, mem_u32(pair + 4));
    texture_load_bind(A_ENTRANCE_TITLE_SPRITE, 0, 0);
    u32 title_disp = mem_u32(A_ENTRANCE_TITLE_NODE_DISP);  // the title node's display flags (No Mercy A_ENTRANCE_TITLE_NODE_DISP)
    mem_w32(A_ENTRANCE_TITLE_SPRITE_IMAGE, 0);
    mem_w32(A_ENTRANCE_TITLE_SPRITE_PALETTE, 0);
    mem_w32(title_disp, mem_u32(title_disp) & ~0x80u);
    u32 fixed_disp = mem_u32(A_ENTRANCE_FIXED_NODE_DISP);
    mem_w32(fixed_disp, mem_u32(fixed_disp) & ~0x80u);
}

// N64 0x800E9D8C: hides the count-out digits (both pairs of nodes, flag 0x80; the digits shown set to -1), unless the
// count has reached its end (10, or 20 with rule byte 0x8009F29B = 1); clears the count shown; then, when the caption
// on screen is the count-out one (6), clears it.
// No Mercy: hud_countout_hide (0x800E0F14).
// - The 20-count test reads the u8 at 0x8009F29B against 1 (No Mercy: its count-out option s8 against 2).
// - Adds the caption check and hud_caption_clear call at the end (after the count is cleared, on every path).
void hud_countout_hide() {
    s32 count_end = 10;
    if (mem_u8(A_HUD_CO_TWENTY) == 1)  // ? the count-out rule byte (not A_COUNTOUT_OPTION 0x8009E98C); 1: count to 20
        count_end = 20;
    if (mem_s16(A_CO_COUNT) < count_end) {
        for (u32 i = 0; i < 2; i++) {
            mem_w16(A_CO_DIGIT + 2 * i, 0xFFFF);
            u32 disp = mem_u32(A_CO_NODE_DISP + 220 * i);
            u32 flags = mem_u32(disp);
            if (!(flags & 0x80)) {
                mem_w32(disp, flags | 0x80);
                u32 shadow_disp = mem_u32(A_CO_SHADOW_NODE_DISP + 220 * i);
                mem_w32(shadow_disp, mem_u32(shadow_disp) | 0x80);
            }
        }
    }
    mem_w16(A_CO_COUNT, 0);
    if (mem_s8(A_HUD_CAPTION_KIND) == hud_caption::CountOut)  // the caption shown: the count-out's
        hud_caption_clear();          // clears the caption
}

// N64 0x800E9E54: shows count-out 1-20: its sound, then one large digit under 10 or two; then shows caption 6 (the
// count-out).
// No Mercy: hud_countout_number (0x800E0FB4). Every path past the result-shown check, a number outside 1-20 included,
// ends with hud_caption_show(6) (the caption); No Mercy returns without it. The digits and nodes are laid out as No
// Mercy's (the single digit is drawn in the second node pair, x from the third entry of the x table).
// - The two-digit path: for tens then units, redraws the digit and its shadow when it changed, then shows both nodes.
// - The one-digit path: hides the first pair, redraws the units digit when it changed (and shows its pair then only).
void hud_countout_number(s16 count) {
    if (mem_s16(A_RESULT_SHOWN))
        return;
    if ((u16)(count - 1) < 20) {
        s32 number = count;
        if (mem_s16(A_CO_COUNT) != number)
            host_sfx(mem_s16(0x8014CC42 + 2 * (u32)number));  // s16 table 0x8014CC44, by count from 1
        HudTextStyle style = {0, 12, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 0};  // x set before each draw
        mem_w16(A_CO_COUNT, (u16)count);
        mem_w16(A_CO_STEP, 0);
        s8 digit[2];
        digit[0] = (s8)(number / 10);
        digit[1] = (s8)(number - 10 * (number / 10));
        if (digit[0] > 0) {
            for (u32 i = 0; i < 2; i++) {
                if (mem_s16(A_CO_DIGIT + 2 * i) != digit[i]) {
                    mem_w16(A_CO_DIGIT + 2 * i, (u16)(s16)digit[i]);
                    mem_w16(A_CO_XSEL + 2 * i, (u16)i);  // digit position (No Mercy A_CO_XSEL)
                    style.x = (s16)mem_u16(A_CO_DIGIT_X + 2 * i);  // u16 x table
                    hud_text(A_CO_NODES + 220 * i, A_CO_SPRITES + 520 * i + 52 * (u32)(s32)mem_s16(A_CO_DIGIT + 2 * i),
                             &style);
                    // shadow: red; never restored, so a redrawn tens digit leaves the units digit's draw red too
                    style.g = 0;
                    style.b = 0;
                    hud_text(A_CO_SHADOW_NODES + 220 * i,
                             A_CO_SHADOW_SPRITES + 520 * i + 52 * (u32)(s32)mem_s16(A_CO_DIGIT + 2 * i), &style);
                }
                u32 disp = mem_u32(A_CO_NODE_DISP + 220 * i);
                mem_w32(disp, mem_u32(disp) & ~0x80u);
                u32 shadow_disp = mem_u32(A_CO_SHADOW_NODE_DISP + 220 * i);
                mem_w32(shadow_disp, mem_u32(shadow_disp) & ~0x80u);
            }
        } else {
            u32 disp = mem_u32(A_CO_NODE_DISP);
            mem_w32(disp, mem_u32(disp) | 0x80);
            u32 shadow_disp = mem_u32(A_CO_SHADOW_NODE_DISP);
            mem_w32(shadow_disp, mem_u32(shadow_disp) | 0x80);
            if (mem_s16(A_CO_DIGIT + 2) != digit[1]) {
                style.x = (s16)mem_u16(0x8014C9FC);  // the x table's third entry: the single digit
                mem_w16(A_CO_DIGIT + 2, (u16)(s16)digit[1]);
                mem_w16(A_CO_XSEL_ONES, 2);  // digit position 2 (No Mercy A_CO_XSEL + 2)
                hud_text(A_CO_NODES + 220, A_CO_ONES_SPRITES + 52 * (u32)(s32)digit[1], &style);
                style.g = 0;  // shadow: red
                style.b = 0;
                hud_text(A_CO_SHADOW_NODES + 220, A_CO_ONES_SHADOW_SPRITES + 52 * (u32)(s32)mem_s16(A_CO_DIGIT + 2),
                         &style);
                u32 ones_disp = mem_u32(A_CO_NODE_DISP + 220);
                mem_w32(ones_disp, mem_u32(ones_disp) & ~0x80u);
                u32 ones_shadow_disp = mem_u32(A_CO_SHADOW_NODE_DISP + 220);
                mem_w32(ones_shadow_disp, mem_u32(ones_shadow_disp) & ~0x80u);
            }
        }
    }
    hud_caption_show(hud_caption::CountOut);  // caption 6: the count-out
}

// N64 0x800EA1A0: the message for a fall by its cause bits: sets the result message kind and its delay (30 frames,
// 0 for kind 6), shows the matching caption, and on a match-over result (bit 0x100000) holds the HUD.
// No Mercy: hud_result_message (0x800E12F8).
// - The cause bits and kinds are this game's: 0x4000 -> 4, 0xD0000 -> 2, 0x20000 -> 5, 0x800 -> 6 (delay 0),
//   0x2000 -> 0, 0x1000 -> 1, 0x8000 -> 3; nothing matched leaves the kind as it was.
// - Each case also picks a caption (10, 7, 7, 10, 3, 5, 10), shown through hud_caption_show; No Mercy has no caption.
// - On match over there is no draw override and no survival-rules message (No Mercy has both).
void hud_result_message(u32 cause) {
    if (mem_s16(A_RESULT_SHOWN))
        return;
    mem_w16(A_RESULT_MSG_DELAY, 30);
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
        hud_caption_show((s16)caption);
    if (mem_u32(A_RESULT_CAUSE) & result_cause::MatchOver) {  // the match is over
        mem_w16(A_RESULT_SHOWN, 1);
        mem_w16(A_PLAY_LOCK, 1);  // No Mercy's A_PLAY_LOCK
    }
}

// N64 0x800F7A58: the opponent slot (Wrestler.opponent, +0x41B) of wrestler `slot`.
// No Mercy: wrestler_opponent_slot (0x800ED8F8). No difference found.
s8 wrestler_opponent_slot(s16 slot) {
    if ((u32)slot >= 4) WM_UNDECOMPILED("wrestler_opponent_slot: slot out of range");  // the original does not check
    return g_wrestlers[slot].opponent;
}

// N64 0x80122C88: status bits over the loaded wrestlers for the HUD and camera:
// No Mercy: wrestlers_status_bits (0x80116130). The legal-man bit is role_flags 0x08 (No Mercy 0x10), the shared
// "in a hold" bit 0x10 tests +0x58 & 0x03 (holding / held; No Mercy action_flags 0xC0), and the floor test is location
// 0x20 (No Mercy 0x04).
// - A slot not loaded (+0x02 == -1, No Mercy's roster_id) is skipped.
// - One out of the fall (end_flags 0x01): bit 6 + slot.
// - Otherwise a legal man (role_flags 0x08): bit `slot`, plus the shared bit 0x10 when any such one is holding or
//   held (+0x58 & 0x03) and the shared bit 0x20 when any is on the floor (place_action_flags 0x20).
u16 wrestlers_status_bits() {
    u32 bits = 0;      // a1
    u32 bit = 1;       // t0
    u32 out_bit = 64;  // a3
    for (s16 i = 0; i < 4; i++, out_bit <<= 1) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1) {  // not loaded (No Mercy's roster_id)
            bit <<= 1;
            continue;
        }
        if (w->end_flags & end_flags::Out) {
            bits |= out_bit;
        } else if (w->role_flags & role_flags::Legal) {
            bits |= bit;
            if (w->hold_flags & hold_flags::InHold)  // holding (0x01) or held (0x02)
                bits |= 0x10;
            if (w->place_action_flags & place_action_flags::OnFloor)
                bits |= 0x20;
        }
        bit <<= 1;
    }
    return (u16)bits;
}

// N64 0x80122D68: whether wrestler `slot`'s health reads low (1) or not (0), for camera_update.
// No Mercy: wrestler_health_low (0x801161E8). The held state is 0x4C here; the region health read is an s8 byte
// at +0x414 + hit_region compared as an integer below 10 (No Mercy: an f32 at +0x2C4 + 4 * hit_region, as f64 < 10.0).
// - Held (state 0x4C): the opponent's move record hit_region (+0x0C, s8) indexes the s8 bytes at +0x414; below 10.
// - Otherwise: wrestler_health_eff below 25.
s32 wrestler_health_low(s32 slot) {
    if ((u32)(s16)slot >= 4) WM_UNDECOMPILED("wrestler_health_low: slot out of range");  // the original does not check
    Wrestler *w = &g_wrestlers[(s16)slot];
    if (w->state == state::GroundHoldDefender) {  // held
        s32 opp_slot = w->opponent;
        if ((u32)opp_slot >= 4) WM_UNDECOMPILED("wrestler_health_low: opponent out of range");  // the original does not check
        const Wrestler *o = &g_wrestlers[opp_slot];
        s32 hit_region = mem_s8(o->move + 0x0C);  // lb: MoveRecord.hit_region, no bounds check in the asm
        s32 region;
        u32 region_offset = 0x414u + (u32)hit_region;
        if (hit_region >= 0 && hit_region <= 4) {
            region = (s8)((const u8 *)w)[region_offset];  // per-region health bytes (+0x414 .. +0x418), single bytes
        } else {
            // ? The asm reads the byte at w + 0x414 + hit_region with no check (offset 0x394..0x493, always inside
            // this record); read it in N64 byte order from a swapped copy.
            u8 swapped[sizeof(Wrestler)];
            std::memcpy(swapped, w, sizeof(Wrestler));
            swap_runs(swapped, kWrestlerSwap, (int)(sizeof(kWrestlerSwap) / sizeof(kWrestlerSwap[0])));
            region = (s8)swapped[region_offset];
        }
        return region < 10 ? 1 : 0;  // slti
    }
    return (s16)wrestler_health_eff(w) < 25 ? 1 : 0;
}

// N64 0x800E38C8: sets the name banner to wrestler slot `index`'s name (called from the camera code). As VPW2's
// hud_slot_name_text / Revenge's banner_text_set.
// - The same slot as the one up (s16 A_BANNER_NAME) again: the age (A_BANNER_AGE) is set to 1 when that slot is not
//   negative.
// - A different slot: A_BANNER_REC = -1 and the age 0; then
//   - when a text is still made (A_BANNER_REC + 8) it is released (text_release) and the name set to 4, so the name
//     is made on a later call;
//   - otherwise the slot is kept and the text made: text_create(string_get_a(roster_name_id(slot), value), 0x8030).
// - `value` is the slot's attire bank (the caller passes A_MODEL_BANK[slot]), as VPW2's `id`.
// No Mercy: banner_text_set (0x800DB8AC).
void banner_text_set(s32 index, s32 value) {
    s16 slot = (s16)index;
    s16 shown = mem_s16(A_BANNER_NAME);  // the slot whose name is up
    if (shown == slot) {
        if (shown >= 0)
            mem_w16(A_BANNER_AGE, 1);
        return;
    }
    u32 text = mem_u32(A_BANNER_REC + 8);  // the banner's text handle
    mem_w16(A_BANNER_REC, 0xFFFF);
    mem_w16(A_BANNER_AGE, 0);
    if (text != 0) {
        mem_w16(A_BANNER_NAME, banner_name::Released);  // released: no slot
        text_release(text);
        mem_w32(A_BANNER_REC + 8, 0);
    } else {
        mem_w16(A_BANNER_NAME, (u16)index);
        s16 character = roster_name_id(slot);
        u32 name = string_get_a(character, (s16)value);
        mem_w32(A_BANNER_REC + 8, text_create(name, 0x8030));
    }
}

// N64 0x800EA658: shows caption 8 (hud_caption_show's body inlined with kind 8), sets the message index 0x801567BC
// to 0, and, when no message is queued (A_MSG_PTR 0) and the HUD is not hidden, queues the message whose script
// pointer is the word at 0x8014C9E4 + 4 * index.
// No Mercy: hud_rope_break_message (0x800E14A8).
void hud_rope_break_message() {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {
        hud_caption_clear();  // clears the caption
    } else {
        u32 entry = mem_u32(0x8014CBB4);  // 0x8014CB94 + 4 * 8
        mem_w8(A_HUD_CAPTION_KIND, hud_caption::RopeBreak);
        mem_w8(A_HUD_CAPTION_STEP, 0);
        u32 glyphs = mem_u32(0x8014CC18);  // 0x8014CBF8 + 4 * 8
        s32 half = (s8)(mem_u8(entry + 1) - 2) / 2;
        mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
        mem_w8(A_HUD_CAPTION_TIMER, mem_u8(glyphs));
        mem_w16(A_HUD_CAPTION_Y, (half < 5) ? 80 : 111);
        mem_w16(A_HUD_CAPTION_FLAGS, 0);
    }
    mem_w16(A_HUD_MSG_INDEX, hud_msg::RopeBreak);  // the message index (stored in a delay slot: on both paths below)
    if (mem_u32(A_MSG_PTR) != 0)
        return;
    if ((s8)match_hud_hidden() != 0)  // the asm tests the low byte (sll 24)
        return;
    u32 script = mem_u32(A_HUD_MSG_SCRIPTS + 4 * mem_s16(A_HUD_MSG_INDEX));  // read before the second check
    if (mem_u32(A_MSG_PTR) == 0)
        mem_w32(A_MSG_PTR, script);
}

// N64 0x800EA74C: shows caption 2 (hud_caption_show's body inlined with kind 2), sets the message index 0x801567BC
// to 1, and, when no message is queued (A_MSG_PTR 0) and the HUD is not hidden, queues the message whose script
// pointer is the word at 0x8014C9E4 + 4 * index (the near-fall message).
// No Mercy: hud_near_fall_message (0x800E14C8).
void hud_near_fall_message() {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {
        hud_caption_clear();  // clears the caption
    } else {
        u32 entry = mem_u32(0x8014CB9C);  // 0x8014CB94 + 4 * 2
        mem_w8(A_HUD_CAPTION_KIND, hud_caption::NearFall);
        mem_w8(A_HUD_CAPTION_STEP, 0);
        u32 glyphs = mem_u32(0x8014CC00);  // 0x8014CBF8 + 4 * 2
        s32 half = (s8)(mem_u8(entry + 1) - 2) / 2;
        mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
        mem_w8(A_HUD_CAPTION_TIMER, mem_u8(glyphs));
        mem_w16(A_HUD_CAPTION_Y, (half < 5) ? 80 : 111);
        mem_w16(A_HUD_CAPTION_FLAGS, 0);
    }
    mem_w16(A_HUD_MSG_INDEX, hud_msg::NearFall);  // the message index (stored in a delay slot: on both paths below)
    if (mem_u32(A_MSG_PTR) != 0)
        return;
    if ((s8)match_hud_hidden() != 0)  // the asm tests the low byte (sll 24)
        return;
    u32 script = mem_u32(A_HUD_MSG_SCRIPTS + 4 * mem_s16(A_HUD_MSG_INDEX));  // read before the second check
    if (mem_u32(A_MSG_PTR) == 0)
        mem_w32(A_MSG_PTR, script);
}

// N64 0x800F9CCC: a bit per slot (bit i for slot i) of the loaded wrestlers (+0x02 not -1) in state 0xB5
// (cage climb).
// No Mercy: slots_in_state_c4 (0x800EE130). Medium confidence.
u8 slots_in_state_b5() {
    s32 bits = 0;
    for (s16 i = 3; i >= 0; i--) {
        bits = bits << 1;
        Wrestler *wrestler = &g_wrestlers[i];
        if (wrestler->roster_id != -1 && wrestler->state == state::CageTopClimbOver)  // 0xB5 cage climb
            bits = bits | 1;
    }
    return (u8)bits;
}

// N64 0x8012AEF4: the spirit meter for hud_panels_draw: the s16 at `value` and the s16 at `timer` (N64 addresses,
// the caller's HUD slot record +4 / +6). No Mercy's hud_spirit_value (0x8011D328) in shape; the group pairs none.
// - Finisher mode (meter_flags 0x04): 100, and the finisher's timer from spirit_update mode 4.
// - Otherwise the spirit, shown as 99 at 100 or more, as 1 at 0 or below unless meter_flags 0x01; the timer 0.
// - Returns whether meter_flags 0x10 is set.
// No Mercy: hud_spirit_value (0x8011D328).
s32 hud_spirit_value(s32 slot, u32 value, u32 timer) {
    s32 slot_index = (s8)slot;
    // The original does not check the slot.
    if ((u32)slot_index >= 4) WM_UNDECOMPILED("hud_spirit_value: slot out of range");
    Wrestler *w = &g_wrestlers[slot_index];
    if (w->meter_flags & meter_flags::FinisherMode) {
        mem_w16(value, 100);
        mem_w16(timer, (u16)spirit_update(w, nullptr, 4));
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
    return (g_wrestlers[slot_index].meter_flags & meter_flags::DamageExchanged) != 0 ? 1 : 0;
}

// N64 0x8012B008: 1 when wrestler `slot` has a stored special (meter_flags 0x02), for hud_panels_draw. No Mercy's
// is_special (0x8011D3C0) in shape; the group pairs none.
// No Mercy: is_special (0x8011D3C0).
s32 is_special(s32 slot) {
    s32 slot_index = (s8)slot;
    // The original does not check the slot.
    if ((u32)slot_index >= 4) WM_UNDECOMPILED("is_special: slot out of range");
    return (g_wrestlers[slot_index].meter_flags & meter_flags::Special) != 0 ? 1 : 0;
}

// N64 0x800EA5A8: shows caption `kind` (the s8 low byte of the argument). With the s16 at 0x80166E66 zero the
// caption is cleared instead (hud_caption_clear).
// - Otherwise: 0x8015546A = kind, 0x80155465 = 0; the kind's entry in the word table 0x8014CB94 gives a byte at
//   +1, (s8)(byte - 2) / 2 (rounded toward zero) goes to 0x8015546B; the first byte of the kind's entry in the
//   word table 0x8014CBF8 goes to 0x80155464; the s16 at 0x80155468 is 80 when the halved value is below 5, else
//   111; the s16 at 0x80155462 is cleared.
void hud_caption_show(s32 kind) {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {  // ? a caption-enable s16 (also moves the HUD digits in wm_hud_bars)
        hud_caption_clear();  // clears the caption
        return;
    }
    s32 index = (s8)kind;  // sll 24 / sra 22: the low byte, sign-extended, times 4
    u32 entry = mem_u32(A_HUD_CAPTION_SEQS + 4 * index);  // per-kind record pointer
    mem_w8(A_HUD_CAPTION_KIND, (u8)kind);  // the caption shown
    mem_w8(A_HUD_CAPTION_STEP, 0);
    u32 glyphs = mem_u32(A_HUD_CAPTION_FRAMES + 4 * index);  // per-kind byte sequence pointer
    s32 half = (s8)(mem_u8(entry + 1) - 2) / 2;  // srl 31 / addu / sra 1: truncating halve
    mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
    mem_w8(A_HUD_CAPTION_TIMER, mem_u8(glyphs));
    mem_w16(A_HUD_CAPTION_Y, (half < 5) ? 80 : 111);
    mem_w16(A_HUD_CAPTION_FLAGS, 0);
}

// N64 0x800EA844: shows caption 1 (hud_caption_show's body inlined with kind 1).
void hud_caption_pin_count() {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {
        hud_caption_clear();  // clears the caption
        return;
    }
    u32 entry = mem_u32(0x8014CB98);  // 0x8014CB94 + 4 * 1
    mem_w8(A_HUD_CAPTION_KIND, hud_caption::PinCount);
    mem_w8(A_HUD_CAPTION_STEP, 0);
    u32 glyphs = mem_u32(0x8014CBFC);  // 0x8014CBF8 + 4 * 1
    s32 half = (s8)(mem_u8(entry + 1) - 2) / 2;
    mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
    mem_w8(A_HUD_CAPTION_TIMER, mem_u8(glyphs));
    mem_w16(A_HUD_CAPTION_Y, (half < 5) ? 80 : 111);
    mem_w16(A_HUD_CAPTION_FLAGS, 0);
}

// N64 0x800EA8E4: shows caption 6 (hud_caption_show's body inlined with kind 6).
void hud_caption_count_out() {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {
        hud_caption_clear();  // clears the caption
        return;
    }
    u32 entry = mem_u32(0x8014CBAC);  // 0x8014CB94 + 4 * 6
    mem_w8(A_HUD_CAPTION_KIND, hud_caption::CountOut);
    mem_w8(A_HUD_CAPTION_STEP, 0);
    u32 glyphs = mem_u32(0x8014CC10);  // 0x8014CBF8 + 4 * 6
    s32 half = (s8)(mem_u8(entry + 1) - 2) / 2;
    mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
    mem_w8(A_HUD_CAPTION_TIMER, mem_u8(glyphs));
    mem_w16(A_HUD_CAPTION_Y, (half < 5) ? 80 : 111);
    mem_w16(A_HUD_CAPTION_FLAGS, 0);
}

// N64 0x800EA984: clears the caption: when one is shown (s8 0x8015546A non-zero), sets it to 0 and the byte at
// 0x80155464 to 120.
void hud_caption_clear() {
    if (mem_s8(A_HUD_CAPTION_KIND) != hud_caption::None) {
        mem_w8(A_HUD_CAPTION_KIND, hud_caption::None);
        mem_w8(A_HUD_CAPTION_TIMER, 120);
    }
}

// N64 0x800EA2C8: the caption's per-frame update. Nothing once flag 0x80 (u16 0x80155462) is set and the slide
// (s16 0x80155466) is 0 or less.
// No Mercy: hud_panel_positions (0x800E0A0C). Not the same function: this is VPW2's hud_caption_tick (0x800EF3BC). It
// takes no argument and draws no panel digits.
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
