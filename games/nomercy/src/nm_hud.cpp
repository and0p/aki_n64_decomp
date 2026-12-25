// The match HUD and name font, decompiled from the ASM and IDA drafts. Unvalidated, and nothing in the match logic calls these:
// the logic reports HUD events through host_hud, since drawing is reimplemented. They record what the N64 code does with
// its node and bitmap memory. Calls into main-segment drawing and text code go through host_hud too.
#include "nm_strings.h"

namespace nm {

// N64 0x800DCC74: shows a HUD message record; the first one wins.
void hud_message_show(u32 message) {
    if (!mem_u32(A_MSG_PTR)) {
        mem_w32(A_MSG_PTR, message);
        mem_w16(A_MSG_FILE_BASE, 0);
    }
}

// N64 0x800E14A8: the rope-break message (a pin or a ground hold broken at the ropes).
void hud_rope_break_message() { hud_message_show(0x801448BC); }

// N64 0x800E14C8: the near-fall message (a pin broken at two).
void hud_near_fall_message() { hud_message_show(0x801448E4); }

// N64 0x800E1520: the message when the prize is grabbed (ladder match).
void hud_ladder_message() { hud_message_show(0x80144AC0); }

// N64 0x800DDA6C: refreshes the HUD message on a change.
void hud_message_refresh() {
    if (mem_s16(A_MSG_REFRESH_VALUE) != mem_s16(A_MSG_REFRESH_SHOWN)) {
        mem_w16(A_MSG_REFRESH_SHOWN, mem_u16(A_MSG_REFRESH_VALUE));
        hud_message_show(A_MSG_REFRESH_SCRIPT);
        mem_w16(A_MSG_REFRESH_TIMER, 0);
    }
}

// N64 0x800DC85C: writes the four vertices of a HUD sprite's quad (text, panel frame, badge, bar) for `sprite` (size at
// +8 / +10, vertices at +20, its display list at +24, copied to `node` +16 when given).
void hud_text(u32 node, u32 sprite, const HudTextStyle *style) {
    u32 verts = mem_u32(sprite + 20);
    s32 width = mem_s16(sprite + 8), height = mem_s16(sprite + 10);
    f32 scaled_width = (f32)width * style->scale_x, scaled_height = (f32)height * style->scale_y;
    u16 s_far = (u16)(32 * width - 16), t_far = (u16)(32 * height - 16);
    s16 left = (s16)(s32)((f32)style->x - scaled_width * style->anchor_x);
    s16 top = (s16)(s32)((f32)style->y - scaled_height * style->anchor_y);
    s16 right = (s16)(s32)((f64)style->x + (f64)scaled_width * (1.0 - (f64)style->anchor_x));
    s16 bottom = (s16)(s32)((f64)style->y + (f64)scaled_height * (1.0 - (f64)style->anchor_y));
    const s16 xs[4] = {left, left, right, right};
    const s16 ys[4] = {top, bottom, top, bottom};
    const u16 s_coords[4] = {48, 48, s_far, s_far};
    const u16 t_coords[4] = {48, t_far, 48, t_far};
    for (u32 i = 0; i < 4; i++) {
        u32 vert = verts + 16 * i;
        mem_w16(vert, (u16)xs[i]);
        mem_w16(vert + 2, (u16)ys[i]);
        mem_w16(vert + 4, 0);
        mem_w16(vert + 6, 0);
        mem_w16(vert + 8, s_coords[i]);
        mem_w16(vert + 10, t_coords[i]);
        mem_w8(vert + 12, style->r);
        mem_w8(vert + 13, style->g);
        mem_w8(vert + 14, style->b);
        mem_w8(vert + 15, style->a);
    }
    if (node)
        mem_w32(node + 16, mem_u32(sprite + 24));
}

// N64 0x800E0158: hides the pin count, unless a count of 3 is up.
void hud_count_hide() {
    u32 disp = mem_u32(A_HUD_PIN_NODE_DISP);
    u32 disp_flags = mem_u32(disp);
    if (!(disp_flags & 0x80) && mem_s16(A_HUD_PIN_COUNT) < 3) {
        mem_w32(disp, disp_flags | 0x80);
        u32 shadow_disp = mem_u32(0x8015387C);
        mem_w32(shadow_disp, mem_u32(shadow_disp) | 0x80);
    }
}

// N64 0x800E01A4: shows pin count 1-3: its sound, the number and its shadow.
void hud_count_show(s32 count) {
    if (mem_s16(A_RESULT_SHOWN) || (u16)(count - 1) >= 3)
        return;
    if (mem_u32(mem_u32(A_HUD_PIN_NODE_DISP)) & 0x80)
        mem_w16(A_HUD_PIN_COUNT, 0);
    if (mem_s16(A_HUD_PIN_COUNT) == count)
        return;
    host_sfx(mem_s16(0x80144C1E + 2u * (u32)count));
    HudTextStyle style = {240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 15};
    mem_w16(A_HUD_PIN_COUNT, (u16)count);
    mem_w16(A_HUD_PIN_STEP, 0);
    hud_text(A_HUD_PIN_NODE, A_HUD_PIN_SPRITES_BY_COUNT + 52u * (u32)count, &style);
    style.g = 0;
    style.b = 0;
    style.a = 0;
    hud_text(A_HUD_PIN_SHADOW_NODE, A_HUD_PIN_SHADOW_SPRITES_BY_COUNT + 52u * (u32)mem_s16(A_HUD_PIN_COUNT), &style);
}

// N64 0x800E0F14: hides the count-out digits, unless the count has reached its end (10, or 20 with rule value 2).
void hud_countout_hide() {
    s32 end = mem_s8(A_COUNTOUT_OPTION) == countout::Twenty ? 20 : 10;
    if (mem_s16(A_CO_COUNT) < end) {
        for (u32 i = 0; i < 2; i++) {
            mem_w16(A_CO_DIGIT + 2 * i, 0xFFFF);
            u32 disp = mem_u32(A_CO_NODE_DISP + 220 * i);
            if (!(mem_u32(disp) & 0x80)) {
                mem_w32(disp, mem_u32(disp) | 0x80);
                u32 shadow_disp = mem_u32(A_CO_SHADOW_NODE_DISP + 220 * i);
                mem_w32(shadow_disp, mem_u32(shadow_disp) | 0x80);
            }
        }
    }
    mem_w16(A_CO_COUNT, 0);
}

// N64 0x800E0FB4: shows count-out 1-20: its sound, then one large digit under 10 or two.
void hud_countout_number(s32 n) {
    if (mem_s16(A_RESULT_SHOWN) || (u16)(n - 1) >= 0x14)
        return;
    s32 number = (s16)n;
    if (mem_s16(A_CO_COUNT) != number)
        host_sfx(mem_s16(0x80144C32 + 2u * (u32)number));
    mem_w16(A_CO_COUNT, (u16)n);
    mem_w16(A_CO_STEP, 0);
    s32 tens = number / 10, ones = number - 10 * tens;
    HudTextStyle style = {0, 12, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 0};
    if (tens <= 0) {
        u32 disp = mem_u32(A_CO_NODE_DISP), shadow_disp = mem_u32(A_CO_SHADOW_NODE_DISP);
        mem_w32(disp, mem_u32(disp) | 0x80);
        mem_w32(shadow_disp, mem_u32(shadow_disp) | 0x80);
        if (mem_s16(0x8015462A) != ones) {
            mem_w16(0x8015462A, (u16)ones);
            mem_w16(0x80154626, 2);
            style.x = (s16)mem_u16(0x80144B64); // 400
            hud_text(0x80153B64, A_CO_ONES_SPRITES + 52u * (u32)ones, &style);
            style.g = 0; // shadow: red
            style.b = 0;
            hud_text(0x80153D1C, A_CO_ONES_SHADOW_SPRITES + 52u * (u32)ones, &style);
            u32 ones_disp = mem_u32(0x80153B78), ones_shadow_disp = mem_u32(0x80153D30);
            mem_w32(ones_disp, mem_u32(ones_disp) & ~0x80u);
            mem_w32(ones_shadow_disp, mem_u32(ones_shadow_disp) & ~0x80u);
        }
        return;
    }
    const s32 digit[2] = {tens, ones};
    for (u32 i = 0; i < 2; i++) {
        if (mem_s16(A_CO_DIGIT + 2 * i) != digit[i]) {
            mem_w16(A_CO_DIGIT + 2 * i, (u16)digit[i]);
            mem_w16(A_CO_XSEL + 2 * i, (u16)i);
            style.x = (s16)mem_u16(A_CO_DIGIT_X + 2 * i); // 383, 416
            hud_text(A_CO_NODES + 220 * i, A_CO_SPRITES + 520 * i + 52u * (u32)digit[i], &style);
            // shadow: red; never restored, so a redrawn tens digit leaves the ones digit's first draw red too
            style.g = 0;
            style.b = 0;
            hud_text(A_CO_SHADOW_NODES + 220 * i, A_CO_SHADOW_SPRITES + 520 * i + 52u * (u32)digit[i], &style);
        }
        u32 disp = mem_u32(A_CO_NODE_DISP + 220 * i), shadow_disp = mem_u32(A_CO_SHADOW_NODE_DISP + 220 * i);
        mem_w32(disp, mem_u32(disp) & ~0x80u);
        mem_w32(shadow_disp, mem_u32(shadow_disp) & ~0x80u);
    }
}

// N64 0x800E07EC: resets the entrance title.
void hud_entrance_reset() { mem_w8(A_ENTRANCE_TITLE, (u8)entrance_title::None); }

// N64 0x800DC818: binds an already loaded texture to a sprite record: the pointer pair at `pair` (image, palette) goes
// to +32 / +36 for one texture_load_bind(sprite, 0, 0), then both are zeroed.
void sprite_pair_bind(u32 node, u32 pair) {
    mem_w32(node + 32, mem_u32(pair));
    mem_w32(node + 36, mem_u32(pair + 4));
    host_hud("texture_load_bind", 0, 0);
    mem_w32(node + 32, 0);
    mem_w32(node + 36, 0);
}

// N64 0x800E07FC: shows a run-in title 0-11, with a sound for the first four.
void hud_entrance_title(s32 title) {
    s32 title_id = (s16)title;
    if (title_id == mem_s8(A_ENTRANCE_TITLE) || title_id >= 12)
        return;
    mem_w8(A_ENTRANCE_TITLE, (u8)title);
    if (title_id < 4) {
        host_sfx(mem_s16(0x80144C28 + 2u * (u32)title_id));
        if (title_id == 0)
            host_sfx(70);
    }
    sprite_pair_bind(A_ENTRANCE_TITLE_SPRITE, A_ENTRANCE_TITLE_PAIRS + 8u * (u32)(s32)mem_s8(A_ENTRANCE_TITLE));
    u32 title_disp = mem_u32(A_ENTRANCE_TITLE_NODE_DISP), fixed_disp = mem_u32(A_ENTRANCE_FIXED_NODE_DISP);
    mem_w32(title_disp, mem_u32(title_disp) & ~0x80u);
    mem_w32(fixed_disp, mem_u32(fixed_disp) & ~0x80u);
}

// N64 0x800DB8AC: sets or clears the banner text; text_create and text_release are the host's. The handle
// text_create returns is kept at 0x8015319C (text_release is passed it), so create and release alternate.
void banner_text_set(s32 name, s32 bank) {
    if (mem_s16(A_BANNER_NAME) == (s16)name) {
        if (mem_s16(A_BANNER_NAME) >= 0)
            mem_w16(A_BANNER_AGE, 1);
        return;
    }
    mem_w16(A_BANNER_REC, 0xFFFF);
    mem_w16(A_BANNER_AGE, 0);
    if (mem_u32(A_BANNER_TEXT)) {
        mem_w16(A_BANNER_NAME, (u16)banner_name::Released);
        host_text_release(mem_u32(A_BANNER_TEXT));
        mem_w32(A_BANNER_TEXT, 0);
    } else {
        mem_w16(A_BANNER_NAME, (u16)name);
        mem_w32(A_BANNER_TEXT, host_text_create(string_get_a((s16)name, (s16)bank), 48));
    }
}

// N64 0x800E12F8: the message for a fall by its cause bits (pin, count-out 0x20000, 0x680000 and so on).
void hud_result_message(u32 cause) {
    if (mem_s16(A_RESULT_SHOWN))
        return;
    mem_w16(A_RESULT_MSG_DELAY, 30);
    s32 kind = -2;
    if (cause & result_cause::TimeUp)
        kind = result_msg::TimeUp;
    else if (cause & result_cause::Dq)
        kind = result_msg::Dq;
    else if (cause & 0x680000)
        kind = result_msg::CountOut;
    else if (cause & result_cause::DoubleCountOut)
        kind = result_msg::DoubleCountOut;
    else if (cause & result_cause::Draw) {
        mem_w16(A_RESULT_MSG_KIND, result_msg::Draw);
        mem_w16(A_RESULT_MSG_DELAY, 0);
    } else if (cause & result_cause::Pinfall)
        mem_w16(A_RESULT_MSG_KIND, result_msg::PinFall);
    else if (cause & result_cause::Submission)
        kind = result_msg::Submit;
    else if (cause & result_cause::Tko)
        kind = result_msg::Tko;
    if (kind != -2)
        mem_w16(A_RESULT_MSG_KIND, (u16)kind);
    u32 result = mem_u32(A_RESULT_CAUSE);
    if (result & result_cause::MatchOver) {
        if (mem_s16(A_RESULT_MSG_KIND) == result_msg::PinFall && (cause & result_cause::Draw)) {
            mem_w16(A_RESULT_MSG_KIND, result_msg::Draw);
            mem_w16(A_RESULT_MSG_DELAY, 0);
        }
        if ((g_match_rules & match_rules::Survival) && !(result & result_cause::Slot0Won)) {
            hud_message_show(0x80144AF4);
            mem_w16(A_RESULT_MSG_KIND, result_msg::None);
        }
        mem_w16(A_RESULT_SHOWN, 1);
        mem_w16(A_PLAY_LOCK, 1);
    }
}

// N64 0x800DFED0: draws the match clock (up to 60 minutes): five glyphs, hud_image_build (main segment) for those
// changed.
void hud_clock_draw(s32 seconds, s32 minutes) {
    s32 minute = (s16)minutes, second = (s16)seconds;
    if (minute >= 61) {
        minute = 60;
        second = 0;
    }
    if (mem_u32(mem_u32(A_HUD_CLOCK_NODE_DISP)) & 0x80) {
        for (u32 i = 0; i < 5; i++) {
            mem_w8(0x801532C8 + i, 0xFF);
            u32 disp = mem_u32(A_HUD_CLOCK_NODE_DISP + 220 * i);
            mem_w32(disp, mem_u32(disp) & ~0x80u);
        }
    }
    if (minute == 0 && second == 0 && !mem_s16(A_MSG_REFRESH_VALUE))
        hud_message_refresh();
    const s8 glyph[5] = {(s8)(minute % 100 / 10), (s8)(minute % 10), 10, (s8)(second % 100 / 10), (s8)(second % 10)};
    for (u32 i = 0; i < 5; i++) {
        if (mem_s8(0x801532C8 + i) != glyph[i]) {
            mem_w8(0x801532C8 + i, (u8)glyph[i]);
            // hud_image_build(0x801532E0 + 220 * i, 0x80153730 + 8 * glyph,
            //                 x = (f32)u16 table 0x80144B54[i] = 204/219/232/245/260, y = 208.0f)
            host_hud("hud_image_build", (s32)i, glyph[i]);
        }
    }
}

// N64 0x800E15E0: one bit of a 1-bit font bitmap (160 pixels a row).
static u8 font_bit(u32 font, s32 x, s32 y) {
    return mem_u8(font + 4 + (u32)((160 * y + x) / 8)) & (u8)(128 >> (x & 7));
}

// N64 0x800E161C: a character's index in the font's list (0x80144820), 0 when absent.
static u8 font_char_index(u8 character) {
    for (u32 i = 0; mem_u8(0x80144820 + i); i++)
        if (mem_u8(0x80144820 + i) == character)
            return (u8)i;
    return 0;
}

// N64 0x800E1540: sets one 4-bit pixel of a CI4 texture (size bits at +6, +7; not on a CI8 one, +2 == 256).
static void tex_ci4_pixel_set(u32 tex, s32 x, s32 y, u8 colour) {
    s32 width = 1 << mem_u8(tex + 6), height = 1 << mem_u8(tex + 7);
    if (x < 0 || width < x || y < 0 || height < y || mem_u16(tex + 2) == 256)
        return;
    u32 texel = tex + 8 + (u32)((y * width + x) / 2);
    if (x & 1)
        mem_w8(texel, (u8)((mem_u8(texel) & ~15) | (colour & 15)));
    else
        mem_w8(texel, (u8)((mem_u8(texel) & ~240) | ((colour & 15) << 4)));
}

// The font bitmap's address, one 10 x 16 cell a character.
static const u32 kNameFont = A_BLINK_SPRITE + 566 * 4;

// The ink's columns in a character's cell, drawing it when `tex` is given.
static s32 font_cell(u32 tex, s32 x, u8 character, s32 *first) {
    s32 last = 0, low = 5;
    u8 index = font_char_index(character);
    s32 cell_x = 10 * (index & 0xF), cell_y = index & 0xF0;
    for (s32 row = 0; row < 16; row++) {
        for (s32 col = 0; col < 10; col++) {
            if (font_bit(kNameFont, cell_x + col, cell_y + row)) {
                if (tex)
                    tex_ci4_pixel_set(tex, x + col, row, 15);
                if (col < low)
                    low = col;
                if (last < col)
                    last = col;
            }
        }
    }
    *first = low;
    return last;
}

// N64 0x800E175C: a character's width: its first and last inked columns added, plus 2.
s32 font_char_width(u8 character) {
    s32 low, high = font_cell(0, 0, character, &low);
    return low + high + 2;
}

// N64 0x800E1658: draws a character at x; the next x.
s32 font_char_draw(u32 tex, s32 x, u8 character) {
    s32 low, high = font_cell(tex, x, character, &low);
    return x + low + high + 2;
}

// N64 0x800E1830: draws a slot's name into its name bitmap (128 x 16, 4-bit), centred on column 52.
void name_text_build(s32 slot) {
    if (roster_name_id(slot) <= 0)
        return;
    const u32 text = 0x801532D0;
    u32 end = str_copy(text, string_get(roster_name_id(slot), roster_name_bank(slot)));
    mem_w8(end, 0);
    s32 width = 0;
    for (u32 cursor = text; mem_u8(cursor); cursor++)
        width += font_char_width(mem_u8(cursor));
    s32 x = 52 - width / 2;
    u32 tex = mem_u32(A_BLINK_SPRITE + 8u * (u32)slot + 286 * 4);
    for (u32 cursor = text; mem_u8(cursor); cursor++)
        x = font_char_draw(tex, x, mem_u8(cursor));
}

// N64 0x800E1930: resets a name bitmap (1040 bytes from 0x801578C0) and builds the text.
void name_text_load(s32 slot) {
    u32 bitmap = mem_u32(A_BLINK_SPRITE + 8u * (u32)slot + 286 * 4);
    for (u32 i = 0; i < 1040; i++)
        mem_w8(bitmap + i, mem_u8(A_NAME_BITMAP_BLANK + i));
    name_text_build(slot);
}

namespace {

enum : u32 {
    A_TALLY_WINS_A = 0x800A3DC2,    // u8: slot 0's fall tally +0x02, wins in column A (result_stats_record)
    A_TALLY_WINS_B = 0x800A3DD6,    // u8: slot 0's fall tally +0x16, wins in column B
};

}  // namespace

// N64 0x800ED8F8: the opponent slot (+0x08) of wrestler `slot`, for camera_update and camera_frame_pair. Revenge's
// version reads its opponent field too (s8 +0x353).
s32 wrestler_opponent_slot(s32 slot) {
    return g_wrestlers[slot].opponent;
}

// N64 0x800EE130: two slot masks for hud_panels_draw, built from slot 3 down by shifting left:
// - Bits 4-7 (slot + 4): the loaded wrestlers in state 0xC4 (CageTopClimbOver).
// - Bits 0-3 (slot): those in 0xBD (LadderReachForPrize) at step 3.
u16 slots_in_state_c4() {
    u32 bits = 0;
    for (s32 i = 3; i >= 0; i--) {
        const Wrestler *w = &g_wrestlers[i];
        bits <<= 1;
        if (w->roster_id != -1 && w->state == state::CageTopClimbOver)
            bits |= 1;
    }
    for (s32 i = 3; i >= 0; i--) {
        const Wrestler *w = &g_wrestlers[i];
        bits <<= 1;
        if (w->roster_id != -1 && w->state == state::LadderReachForPrize && w->state_step == 3)
            bits |= 1;
    }
    return (u16)bits;
}

// N64 0x800EE594: bit `slot` set for each loaded slot (roster_id != -1). For camera_update / camera_target(_b).
u16 slots_in_use() {
    u32 bits = 0;
    u32 bit = 1;
    for (s32 i = 0; i < 4; i++) {
        if (g_wrestlers[i].roster_id != -1)
            bits |= bit;
        bit <<= 1;
    }
    return (u16)bits;
}

// N64 0x800EE5D8: bit `slot` set for each loaded wrestler with misc_flags 0x800 (Beaten: a give-up that was not a
// fall, a TKO stop, or the end of a cut under a guest referee). For hud_panels_draw.
u16 slots_beaten() {
    u32 bits = 0;
    u32 bit = 1;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id != -1 && (w->misc_flags & misc_flags::Beaten))
            bits |= bit;
        bit <<= 1;
    }
    return (u16)bits;
}

// N64 0x800EE640: bit `slot` set for each loaded wrestler on the cage wall (location 0x400). Called by the main
// segment's 0x8001BDDC.
u16 slots_on_cage_wall() {
    u32 bits = 0;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        if (w->location & location::CageWall)
            bits |= 1u << i;
    }
    return (u16)bits;
}

// N64 0x800EE69C: the first loaded wrestler (slot 0 up) on the cage wall (location 0x400) whose pos is in ring zone 2
// (ring_zone_of): 2 when it is in state 0xC5 (CageEscape), else 1; 0 when there is none. Called by the main segment's
// 0x8001BDDC.
s32 cage_wall_climber_near() {
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        if (!(w->location & location::CageWall))
            continue;
        if (ring_zone_of(&w->pos) != ring_side::Near)
            continue;
        if (w->state != state::CageEscape)
            return 1;
        return 2;
    }
    return 0;
}

// N64 0x80116130: status bits over the loaded wrestlers for the HUD and camera:
// - One out of the fall (end_flags 0x01): bit 6 + slot.
// - Otherwise a legal man (role_flags 0x10): bit `slot`, plus the shared bit 0x10 when any such one has action_flags
//   0xC0 and the shared bit 0x20 when any is on the floor (location 0x04).
u16 wrestlers_status_bits() {
    u32 bits = 0;
    u32 bit = 1;
    u32 out_bit = 64;
    for (s32 i = 0; i < 4; i++, out_bit <<= 1) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1) {
            bit <<= 1;
            continue;
        }
        if (w->end_flags & end_flags::Out) {
            bits |= out_bit;
        } else if (w->role_flags & role_flags::Legal) {
            bits |= bit;
            if (w->action_flags & action_flags::InHold)
                bits |= 0x10;
            if (w->location & location::OnFloor)
                bits |= 0x20;
        }
        bit <<= 1;
    }
    return (u16)bits;
}

// N64 0x801161E8: whether wrestler `slot`'s health reads low (1) or not (0), for camera_update.
// - In a ground hold (state 0x49, GroundHoldDefender): the region the opponent's move works on (its MoveRecord
//   hit_region +0x0C as the index) below 10.0 (double compare, constant 0x80150A80).
// - Otherwise: wrestler_health_eff below 25.
s32 wrestler_health_low(s32 slot) {
    Wrestler *w = &g_wrestlers[slot];
    if (w->state == state::GroundHoldDefender) {
        const Wrestler *o = &g_wrestlers[w->opponent];
        s32 hit_region = mem_s8(o->move + 0x0C);  // lb: MoveRecord.hit_region, no bounds check in the asm
        f32 health;
        if (hit_region >= 0 && hit_region <= 4) {
            health = w->region[hit_region];
        } else {
            // Not reached: o->move only ever points into g_movesets (copied from file 495) or the generic table
            // (file 494), and every record of both files has hit_region 0..4. The asm (0x80116258-0x80116270) reads
            // the word at the wrestler + 0x2C4 + 4 * hit_region with no check: for -128..127 that is offset 0xC4..0x4C0,
            // inside g_wrestlers (this or the next record, read here in N64 byte order) or, past slot 3, plain RDRAM.
            const u32 base = A_WRESTLERS;
            u32 addr = wrestler_n64_addr(w) + 0x2C4u + 4u * (u32)hit_region;
            if (addr - base < 4u * 856u) {
                u8 rec[856];
                std::memcpy(rec, &g_wrestlers[(addr - base) / 856u], 856);
                swap_runs(rec, kWrestlerSwap, (int)(sizeof(kWrestlerSwap) / sizeof(kWrestlerSwap[0])));
                const u8 *bytes = rec + (addr - base) % 856u;
                u32 bits = (u32)bytes[0] << 24 | (u32)bytes[1] << 16 | (u32)bytes[2] << 8 | bytes[3];
                std::memcpy(&health, &bits, 4);
            } else {
                health = mem_f32(addr);
            }
        }
        return ((f64)health < 10.0) ? 1 : 0;  // cvt.d.s, c.lt.d
    }
    return wrestler_health_eff(w) < 25 ? 1 : 0;
}

// N64 0x801162C8: bit `slot` (built from slot 3 down) for each loaded legal man (role_flags 0x10) that is not flagged
// role_flags 0x08. No caller. Returned as a byte.
u8 team_status_bits() {
    u32 bits = 0;
    for (s32 i = 3; i >= 0; i--) {
        const Wrestler *w = &g_wrestlers[i];
        bits <<= 1;
        if (w->roster_id == -1)
            continue;
        if (w->role_flags & role_flags::CpuControlled)
            continue;
        if (w->role_flags & role_flags::Legal)
            bits |= 1;
    }
    return (u8)bits;
}

// N64 0x80117F14: the falls slot `slot` has won (s32 at 0x80159218 + 4 x slot), for hud_counts_tick. The same read as
// nm_frame.cpp's file-local result_falls.
s32 slot_stat(s32 slot) {
    return mem_s32(A_FALLS_WON + 4u * (u32)slot);
}

// N64 0x80119240: slot 0's wins in both columns of the fall tallies (0x800A3DC0 + 0x02 and + 0x16, bytes; see
// result_stats_record), for hud_counts_tick.
s32 falls_total() {
    return (s32)mem_u8(A_TALLY_WINS_A) + (s32)mem_u8(A_TALLY_WINS_B);
}

// N64 0x80119258: wrestlers left for hud_counts_tick.
// - With teams (g_match_type 0x4000000): team_end - team_member, less one when `slot` is not the legal man
//   (role_flags 0x10).
// - Otherwise: the entrants not yet in (0x80159210 - 0x80159214) plus the loaded legal men.
s32 falls_left(s32 slot) {
    if (g_match_type & match_type::LineUps) {
        const Wrestler *w = &g_wrestlers[slot];
        return (s32)w->team_end - (s32)w->team_member - ((w->role_flags & role_flags::Legal) == 0 ? 1 : 0);
    }
    s32 n = 0;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        n += (w->role_flags & role_flags::Legal) != 0 ? 1 : 0;
    }
    return mem_s32(A_ENTRANT_COUNT) - mem_s32(A_ENTRANT_NEXT) + n;
}

// N64 0x8011D328: the spirit meter for hud_panels_draw: the s16 at `value` and the s16 at `timer` (N64 addresses: the
// caller's HUD slot record, +4 and +6).
// - Finisher mode (meter_flags 0x04): 100 and spirit_timer.
// - Otherwise: spirit, shown as 99 at 100 or more, and as 1 at 0 or below unless the empty mode (meter_flags 0x01) is
//   on; the timer 0.
// - Returns whether meter_flags 0x10 is set (DamageExchanged: apply_damage ran with it on either side this frame).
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

// N64 0x8011D3C0: 1 when wrestler `slot` is in SPECIAL (meter_flags 0x02), for hud_panels_draw.
s32 is_special(s32 slot) {
    return (g_wrestlers[slot].meter_flags & meter_flags::Special) != 0 ? 1 : 0;
}

}  // namespace nm
