// The match HUD and name font, ported from the ASM and IDA drafts. Unvalidated, and nothing in the match logic calls these:
// the logic reports HUD events through host_hud, since drawing is reimplemented. They record what the N64 code does with
// its node and bitmap memory. Calls into main-segment drawing and text code go through host_hud too.
#include "nm_strings.h"

namespace nm {

// N64 0x800DCC74: shows a HUD message record; the first one wins.
void hud_message_show(u32 message) {
    if (!mem_u32(0x80158E90)) {
        mem_w32(0x80158E90, message);
        mem_w16(0x80158E94, 0);
    }
}

// N64 0x800E14A8: the message for a hold or submission.
void hud_submission_message() { hud_message_show(0x801448BC); }

// N64 0x800E14C8: the near-fall message (a pin broken at two).
void hud_near_fall_message() { hud_message_show(0x801448E4); }

// N64 0x800E1520: the message when the prize is grabbed (ladder match).
void hud_ladder_message() { hud_message_show(0x80144AC0); }

// N64 0x800DDA6C: refreshes the HUD message on a change.
void hud_message_refresh() {
    if (mem_s16(0x80154632) != mem_s16(0x80154634)) {
        mem_w16(0x80154634, mem_u16(0x80154632));
        hud_message_show(0x80144890);
        mem_w16(0x80154630, 0);
    }
}

// N64 0x800DC85C: writes a HUD text quad's four vertices for `sprite` (size at +8 / +10, vertices at +20, its texture
// at +24, copied to `node` +16 when given).
void hud_text(u32 node, u32 sprite, const HudTextStyle *st) {
    u32 v = mem_u32(sprite + 20);
    s32 w = mem_s16(sprite + 8), h = mem_s16(sprite + 10);
    f32 sw = (f32)w * st->scale_x, sh = (f32)h * st->scale_y;
    u16 s1 = (u16)(32 * w - 16), t1 = (u16)(32 * h - 16);
    s16 left = (s16)(s32)((f32)st->x - sw * st->anchor_x);
    s16 top = (s16)(s32)((f32)st->y - sh * st->anchor_y);
    s16 right = (s16)(s32)((f64)st->x + (f64)sw * (1.0 - (f64)st->anchor_x));
    s16 bottom = (s16)(s32)((f64)st->y + (f64)sh * (1.0 - (f64)st->anchor_y));
    const s16 xs[4] = {left, left, right, right};
    const s16 ys[4] = {top, bottom, top, bottom};
    const u16 ss[4] = {48, 48, s1, s1};
    const u16 ts[4] = {48, t1, 48, t1};
    for (u32 i = 0; i < 4; i++) {
        u32 p = v + 16 * i;
        mem_w16(p, (u16)xs[i]);
        mem_w16(p + 2, (u16)ys[i]);
        mem_w16(p + 4, 0);
        mem_w16(p + 6, 0);
        mem_w16(p + 8, ss[i]);
        mem_w16(p + 10, ts[i]);
        mem_w8(p + 12, st->r);
        mem_w8(p + 13, st->g);
        mem_w8(p + 14, st->b);
        mem_w8(p + 15, st->a);
    }
    if (node)
        mem_w32(node + 16, mem_u32(sprite + 24));
}

// N64 0x800E0158: hides the pin count, unless a count of 3 is up.
void hud_count_hide() {
    u32 a = mem_u32(0x8015379C);
    u32 v = mem_u32(a);
    if (!(v & 0x80) && mem_s16(0x80153A84) < 3) {
        mem_w32(a, v | 0x80);
        u32 b = mem_u32(0x8015387C);
        mem_w32(b, mem_u32(b) | 0x80);
    }
}

// N64 0x800E01A4: shows pin count 1-3: its sound, the number and its shadow.
void hud_count_show(s32 count) {
    if (mem_s16(0x801594D0) || (u16)(count - 1) >= 3)
        return;
    if (mem_u32(mem_u32(0x8015379C)) & 0x80)
        mem_w16(0x80153A84, 0);
    if (mem_s16(0x80153A84) == count)
        return;
    host_sfx(mem_s16(0x80144C1E + 2u * (u32)count));
    HudTextStyle st = {240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 15};
    mem_w16(0x80153A84, (u16)count);
    mem_w16(0x80153A86, 0);
    hud_text(0x80153788, 0x80153914 + 52u * (u32)count, &st);
    st.g = 0;
    st.b = 0;
    st.a = 0;
    hud_text(0x80153868, 0x801539B4 + 52u * (u32)mem_s16(0x80153A84), &st);
}

// N64 0x800E0F14: hides the count-out digits, unless the count has reached its end (10, or 20 with rule value 2).
void hud_countout_show() {
    s32 end = mem_s8(0x800A9462) == 2 ? 20 : 10;
    if (mem_s16(0x80154622) < end) {
        for (u32 i = 0; i < 2; i++) {
            mem_w16(0x80154628 + 2 * i, 0xFFFF);
            u32 a = mem_u32(0x80153A9C + 220 * i);
            if (!(mem_u32(a) & 0x80)) {
                mem_w32(a, mem_u32(a) | 0x80);
                u32 b = mem_u32(0x80153C54 + 220 * i);
                mem_w32(b, mem_u32(b) | 0x80);
            }
        }
    }
    mem_w16(0x80154622, 0);
}

// N64 0x800E0FB4: shows count-out 1-20: its sound, then one large digit under 10 or two.
void hud_countout_number(s32 n) {
    if (mem_s16(0x801594D0) || (u16)(n - 1) >= 0x14)
        return;
    s32 c = (s16)n;
    if (mem_s16(0x80154622) != c)
        host_sfx(mem_s16(0x80144C32 + 2u * (u32)c));
    mem_w16(0x80154622, (u16)n);
    mem_w16(0x80154620, 0);
    s32 tens = c / 10, ones = c - 10 * tens;
    HudTextStyle st = {0, 12, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 0};
    if (tens <= 0) {
        u32 a = mem_u32(0x80153A9C), b = mem_u32(0x80153C54);
        mem_w32(a, mem_u32(a) | 0x80);
        mem_w32(b, mem_u32(b) | 0x80);
        if (mem_s16(0x8015462A) != ones) {
            mem_w16(0x8015462A, (u16)ones);
            mem_w16(0x80154626, 2);
            st.x = (s16)mem_u16(0x80144B64); // 400
            hud_text(0x80153B64, 0x80154008 + 52u * (u32)ones, &st);
            st.g = 0; // shadow: red
            st.b = 0;
            hud_text(0x80153D1C, 0x80154418 + 52u * (u32)ones, &st);
            u32 c1 = mem_u32(0x80153B78), c2 = mem_u32(0x80153D30);
            mem_w32(c1, mem_u32(c1) & ~0x80u);
            mem_w32(c2, mem_u32(c2) & ~0x80u);
        }
        return;
    }
    const s32 digit[2] = {tens, ones};
    for (u32 i = 0; i < 2; i++) {
        if (mem_s16(0x80154628 + 2 * i) != digit[i]) {
            mem_w16(0x80154628 + 2 * i, (u16)digit[i]);
            mem_w16(0x80154624 + 2 * i, (u16)i);
            st.x = (s16)mem_u16(0x80144B60 + 2 * i); // 383, 416
            hud_text(0x80153A88 + 220 * i, 0x80153E00 + 520 * i + 52u * (u32)digit[i], &st);
            st.g = 0; // shadow: red; never restored, so a redrawn tens digit leaves the ones digit's first draw red too
            st.b = 0;
            hud_text(0x80153C40 + 220 * i, 0x80154210 + 520 * i + 52u * (u32)digit[i], &st);
        }
        u32 a = mem_u32(0x80153A9C + 220 * i), b = mem_u32(0x80153C54 + 220 * i);
        mem_w32(a, mem_u32(a) & ~0x80u);
        mem_w32(b, mem_u32(b) & ~0x80u);
    }
}

// N64 0x800E07EC: resets the entrance title.
void hud_entrance_reset() { mem_w8(0x80157F5C, 0xFF); }

// N64 0x800DC818: sets a node's texture offset for one bind (texture_load_bind, main segment).
void node_set_xy(u32 node, u32 xy) {
    mem_w32(node + 32, mem_u32(xy));
    mem_w32(node + 36, mem_u32(xy + 4));
    host_hud("texture_load_bind", 0, 0);
    mem_w32(node + 32, 0);
    mem_w32(node + 36, 0);
}

// N64 0x800E07FC: shows a run-in title 0-11, with a sound for the first four.
void hud_entrance_title(s32 title) {
    s32 t = (s16)title;
    if (t == mem_s8(0x80157F5C) || t >= 12)
        return;
    mem_w8(0x80157F5C, (u8)title);
    if (t < 4) {
        host_sfx(mem_s16(0x80144C28 + 2u * (u32)t));
        if (t == 0)
            host_sfx(70);
    }
    node_set_xy(0x80157E10, 0x80157CD0 + 8u * (u32)(s32)mem_s8(0x80157F5C));
    u32 a = mem_u32(0x80157D44), b = mem_u32(0x80157E5C);
    mem_w32(a, mem_u32(a) & ~0x80u);
    mem_w32(b, mem_u32(b) & ~0x80u);
}

// N64 0x800DB8AC: sets or clears the banner text; text_create and text_release are the host's. The handle
// text_create returns is kept at 0x8015319C (text_release is passed it), so create and release alternate.
void banner_text_set(s32 name, s32 bank) {
    if (mem_s16(0x801531A0) == (s16)name) {
        if (mem_s16(0x801531A0) >= 0)
            mem_w16(0x801531A2, 1);
        return;
    }
    mem_w16(0x80153194, 0xFFFF);
    mem_w16(0x801531A2, 0);
    if (mem_u32(0x8015319C)) {
        mem_w16(0x801531A0, 4096);
        host_text_release(mem_u32(0x8015319C));
        mem_w32(0x8015319C, 0);
    } else {
        mem_w16(0x801531A0, (u16)name);
        mem_w32(0x8015319C, host_text_create(string_get_a((s16)name, (s16)bank), 48));
    }
}

// N64 0x800E12F8: the message for a fall by its cause bits (pin, count-out 0x20000, 0x680000 and so on).
void hud_result_message(u32 cause) {
    if (mem_s16(0x801594D0))
        return;
    mem_w16(0x8015462E, 30);
    s32 kind = -2;
    if (cause & 0x8000)
        kind = 4;
    else if (cause & 0x20000)
        kind = 7;
    else if (cause & 0x680000)
        kind = 2;
    else if (cause & 0x100000)
        kind = 5;
    else if (cause & 0x1000) {
        mem_w16(0x8015462C, 6);
        mem_w16(0x8015462E, 0);
    } else if (cause & 0x4000)
        mem_w16(0x8015462C, 0);
    else if (cause & 0x2000)
        kind = 1;
    else if (cause & 0x10000)
        kind = 3;
    if (kind != -2)
        mem_w16(0x8015462C, (u16)kind);
    u32 result = mem_u32(0x800A10EC);
    if (result & 0x400) {
        if (mem_s16(0x8015462C) == 0 && (cause & 0x1000)) {
            mem_w16(0x8015462C, 6);
            mem_w16(0x8015462E, 0);
        }
        if ((g_match_rules & 0x100000) && !(result & 1)) {
            hud_message_show(0x80144AF4);
            mem_w16(0x8015462C, 0xFFFF);
        }
        mem_w16(0x801594D0, 1);
        mem_w16(0x801594D4, 1);
    }
}

// N64 0x800DFED0: draws the match clock (up to 60 minutes): five glyphs, hud_box_build (main segment) for those changed.
void hud_clock_draw(s32 seconds, s32 minutes) {
    s32 m = (s16)minutes, s = (s16)seconds;
    if (m >= 61) {
        m = 60;
        s = 0;
    }
    if (mem_u32(mem_u32(0x801532F4)) & 0x80) {
        for (u32 i = 0; i < 5; i++) {
            mem_w8(0x801532C8 + i, 0xFF);
            u32 a = mem_u32(0x801532F4 + 220 * i);
            mem_w32(a, mem_u32(a) & ~0x80u);
        }
    }
    if (m == 0 && s == 0 && !mem_s16(0x80154632))
        hud_message_refresh();
    const s8 glyph[5] = {(s8)(m % 100 / 10), (s8)(m % 10), 10, (s8)(s % 100 / 10), (s8)(s % 10)};
    for (u32 i = 0; i < 5; i++) {
        if (mem_s8(0x801532C8 + i) != glyph[i]) {
            mem_w8(0x801532C8 + i, (u8)glyph[i]);
            // hud_box_build(0x801532E0 + 220 * i, 0x80153730 + 8 * glyph, x = (f32)u16 table 0x80144B54[i] = 204/219/232/245/260, y = 208.0f)
            host_hud("hud_box_build", (s32)i, glyph[i]);
        }
    }
}

// N64 0x800E15E0: one bit of a 1-bit font bitmap (160 pixels a row).
static u8 font_bit(u32 font, s32 x, s32 y) {
    return mem_u8(font + 4 + (u32)((160 * y + x) / 8)) & (u8)(128 >> (x & 7));
}

// N64 0x800E161C: a character's index in the font's list (0x80144820), 0 when absent.
static u8 font_char_index(u8 c) {
    for (u32 i = 0; mem_u8(0x80144820 + i); i++)
        if (mem_u8(0x80144820 + i) == c)
            return (u8)i;
    return 0;
}

// N64 0x800E1540: sets one 4-bit pixel of a CI4 texture (size bits at +6, +7; not on a 256-wide one).
static void font_glyph_draw(u32 tex, s32 x, s32 y, u8 colour) {
    s32 w = 1 << mem_u8(tex + 6), h = 1 << mem_u8(tex + 7);
    if (x < 0 || w < x || y < 0 || h < y || mem_u16(tex + 2) == 256)
        return;
    u32 p = tex + 8 + (u32)((y * w + x) / 2);
    if (x & 1)
        mem_w8(p, (u8)((mem_u8(p) & ~15) | (colour & 15)));
    else
        mem_w8(p, (u8)((mem_u8(p) & ~240) | ((colour & 15) << 4)));
}

// The font bitmap's address, one 10 x 16 cell a character.
static const u32 kNameFont = 0x801556B8 + 566 * 4;

// The ink's columns in a character's cell, drawing it when `tex` is given.
static s32 font_cell(u32 tex, s32 x, u8 c, s32 *first) {
    s32 last = 0, low = 5;
    u8 i = font_char_index(c);
    s32 cx = 10 * (i & 0xF), cy = i & 0xF0;
    for (s32 row = 0; row < 16; row++) {
        for (s32 col = 0; col < 10; col++) {
            if (font_bit(kNameFont, cx + col, cy + row)) {
                if (tex)
                    font_glyph_draw(tex, x + col, row, 15);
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
s32 font_char_width(u8 c) {
    s32 low, high = font_cell(0, 0, c, &low);
    return low + high + 2;
}

// N64 0x800E1658: draws a character at x; the next x.
s32 font_char_draw(u32 tex, s32 x, u8 c) {
    s32 low, high = font_cell(tex, x, c, &low);
    return x + low + high + 2;
}

// N64 0x800E1830: builds a wrestler's name text, centred in its bitmap (52 across).
void name_text_build(s32 slot) {
    if (roster_name_id(slot) <= 0)
        return;
    const u32 buf = 0x801532D0;
    u32 end = str_copy(buf, string_get(roster_name_id(slot), roster_name_bank(slot)));
    mem_w8(end, 0);
    s32 width = 0;
    for (u32 p = buf; mem_u8(p); p++)
        width += font_char_width(mem_u8(p));
    s32 x = 52 - width / 2;
    u32 tex = mem_u32(0x801556B8 + 8u * (u32)slot + 286 * 4);
    for (u32 p = buf; mem_u8(p); p++)
        x = font_char_draw(tex, x, mem_u8(p));
}

// N64 0x800E1930: resets a name bitmap (1040 bytes from 0x801578C0) and builds the text.
void name_text_load(s32 slot) {
    u32 to = mem_u32(0x801556B8 + 8u * (u32)slot + 286 * 4);
    for (u32 i = 0; i < 1040; i++)
        mem_w8(to + i, mem_u8(0x801578C0 + i));
    name_text_build(slot);
}

namespace {

enum : u32 {
    A_RESULT_FALLS = 0x80159218,    // s32[4]: falls each slot has won (nm_frame.cpp result_falls)
    A_ENTRANT_COUNT = 0x80159210,   // s32: entrants in the list (nm_frame.cpp)
    A_ENTRANT_NEXT = 0x80159214,    // s32: the next entrant
    A_TALLY_WINS_A = 0x800A3DC2,    // u8: slot 0's fall tally +0x02, wins in column A (result_stats_record)
    A_TALLY_WINS_B = 0x800A3DD6,    // u8: slot 0's fall tally +0x16, wins in column B
};

}  // namespace

// N64 0x800ED8F8: the opponent slot (+0x08) of wrestler `slot`, for camera_update and camera_frame_all. Revenge's
// version read byte +0x363; here it is the opponent field (name kept from Revenge).
s32 wrestler_byte_363(s32 slot) {
    return g_wrestlers[slot].opponent;
}

// N64 0x800EE130: two slot masks for hud_panels_draw, built from slot 3 down by shifting left: bits 4-7 (slot + 4)
// the loaded wrestlers in state 0xC4 (CageTopClimbOver), bits 0-3 (slot) those in 0xBD (LadderReachForPrize) at
// step 3.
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

// N64 0x800EE5D8: bit `slot` set for each loaded wrestler with flags8c 0x800 (set at the end of a cut under a guest
// referee, state_2F_bleeding). For hud_panels_draw.
u16 slots_flag8c_800() {
    u32 bits = 0;
    u32 bit = 1;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id != -1 && (w->flags8c & 0x800))
            bits |= bit;
        bit <<= 1;
    }
    return (u16)bits;
}

// N64 0x800EE640: bit `slot` set for each loaded wrestler on the cage wall (location 0x400). Called by the main
// segment's 0x8001BDDC. The name is wrong: location 0x400 is the cage wall, not a turnbuckle.
u16 slots_on_turnbuckle() {
    u32 bits = 0;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        if (w->location & 0x400)
            bits |= 1u << i;
    }
    return (u16)bits;
}

// N64 0x800EE69C: the first loaded wrestler (slot 0 up) on the cage wall (location 0x400) whose pos is in ring zone 2
// (ring_zone_of): 2 when it is in state 0xC5 (CageEscape), else 1; 0 when there is none. Called by the main segment's
// 0x8001BDDC.
s32 slots_positions() {
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        if (!(w->location & 0x400))
            continue;
        if (ring_zone_of(&w->pos) != 2)
            continue;
        if (w->state != state::CageEscape)
            return 1;
        return 2;
    }
    return 0;
}

// N64 0x80116130: status bits over the loaded wrestlers for the HUD and camera: bit 6 + slot for one out of the
// fall (end_flags 0x01); otherwise for a legal man (flags_e9 0x10) bit `slot`, plus the shared bit 0x10 when any such
// one has flags80 0xC0 and the shared bit 0x20 when any is on the floor (location 0x04).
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
        if (w->end_flags & 1) {
            bits |= out_bit;
        } else if (w->flags_e9 & 0x10) {
            bits |= bit;
            if (w->flags80 & 0xC0)
                bits |= 0x10;
            if (w->location & 4)
                bits |= 0x20;
        }
        bit <<= 1;
    }
    return (u16)bits;
}

// N64 0x801161E8: whether wrestler `slot`'s health reads low (1) or not (0), for camera_update. In a ground hold
// (state 0x49, GroundHoldDefender) the region the opponent's move works on (its MoveRecord hit_kind +0x0C as the index)
// below 10.0 (double compare, constant 0x80150A80); otherwise wrestler_health_eff below 25.
s32 hud_health_value(s32 slot) {
    Wrestler *w = &g_wrestlers[slot];
    if (w->state == state::GroundHoldDefender) {
        const Wrestler *o = &g_wrestlers[w->opponent];
        s32 r = mem_s8(o->move + 0x0C);  // lb: MoveRecord.hit_kind, no bounds check in the asm
        if (r < 0 || r > 4)
            NM_UNPORTED("hud_health_value: hit_kind outside region[0..4] (asm reads the neighbouring field)");
        return ((f64)w->region[r] < 10.0) ? 1 : 0;  // cvt.d.s, c.lt.d
    }
    return wrestler_health_eff(w) < 25 ? 1 : 0;
}

// N64 0x801162C8: bit `slot` (built from slot 3 down) for each loaded legal man (flags_e9 0x10) that is not flagged
// flags_e9 0x08. No caller. Returned as a byte.
u8 team_status_bits() {
    u32 bits = 0;
    for (s32 i = 3; i >= 0; i--) {
        const Wrestler *w = &g_wrestlers[i];
        bits <<= 1;
        if (w->roster_id == -1)
            continue;
        if (w->flags_e9 & 8)
            continue;
        if (w->flags_e9 & 0x10)
            bits |= 1;
    }
    return (u8)bits;
}

// N64 0x80117F14: the falls slot `slot` has won (s32 at 0x80159218 + 4 x slot), for hud_draw_panels. The same read as
// nm_frame.cpp's file-local result_falls.
s32 slot_stat(s32 slot) {
    return mem_s32(A_RESULT_FALLS + 4u * (u32)slot);
}

// N64 0x80119240: slot 0's wins in both columns of the fall tallies (0x800A3DC0 + 0x02 and + 0x16, bytes; see
// result_stats_record), for hud_draw_panels.
s32 falls_total() {
    return (s32)mem_u8(A_TALLY_WINS_A) + (s32)mem_u8(A_TALLY_WINS_B);
}

// N64 0x80119258: wrestlers left for hud_draw_panels. With teams (g_match_type 0x4000000): team_size - team_member,
// less one when `slot` is not the legal man (flags_e9 0x10). Otherwise the entrants not yet in (0x80159210 -
// 0x80159214) plus the loaded legal men.
s32 falls_left(s32 slot) {
    if (g_match_type & 0x4000000) {
        const Wrestler *w = &g_wrestlers[slot];
        return (s32)w->team_size - (s32)w->team_member - ((w->flags_e9 & 0x10) == 0 ? 1 : 0);
    }
    s32 n = 0;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        n += (w->flags_e9 & 0x10) != 0 ? 1 : 0;
    }
    return mem_s32(A_ENTRANT_COUNT) - mem_s32(A_ENTRANT_NEXT) + n;
}

// N64 0x8011D328: the spirit meter for hud_panels_draw: the s16 at `value` and the s16 at `timer` (N64 addresses: the
// caller's HUD slot record, +4 and +6); returns whether flags_ee 0x10 is set (meaning not known). SPECIAL (flags_ee
// 0x04): 100 and spirit_timer. Otherwise spirit, shown as 99 at 100 or more, and as 1 at 0 or below unless the empty
// mode (flags_ee 0x01) is on; the timer 0.
s32 hud_spirit_value(s32 slot, u32 value, u32 timer) {
    const Wrestler *w = &g_wrestlers[slot];
    if (w->flags_ee & 4) {
        mem_w16(value, 100);
        mem_w16(timer, (u16)w->spirit_timer);
    } else {
        mem_w16(value, (u16)w->spirit);
        s32 s = (s16)w->spirit;  // lhu, then sll / sra 16
        if (s >= 100) {
            mem_w16(value, 99);
            mem_w16(timer, 0);
        } else if (s > 0) {
            mem_w16(timer, 0);
        } else if (w->flags_ee & 1) {
            mem_w16(timer, 0);
        } else {
            mem_w16(value, 1);
            mem_w16(timer, 0);
        }
    }
    return (w->flags_ee & 0x10) != 0 ? 1 : 0;
}

// N64 0x8011D3C0: 1 when wrestler `slot` has a stored special (flags_ee 0x02), for hud_panels_draw.
s32 is_special(s32 slot) {
    return (g_wrestlers[slot].flags_ee & 2) != 0 ? 1 : 0;
}

}  // namespace nm
